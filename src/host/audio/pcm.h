// Stereo source frames. Only the UI writes [written, retained + CAPACITY).
// The callback owns the playhead and grain cursors. The device mutex publishes
// written and snapshots retained. A stalled producer never advances the clock.
#pragma once
#include <math.h>
#include <stdint.h>

enum { PCM_CAPACITY=131072, PCM_MASK=PCM_CAPACITY-1 };
typedef struct { float l,r; } Stereo;
typedef struct {
    Stereo samples[PCM_CAPACITY];
    unsigned rate, start, written, end;
    double position, origin, step;
    uint64_t ticks;
    double grain, previous, stride;
    unsigned phase, hop;
    int buffering;
} PCM;

typedef struct {
    PCM *current, *tail, *next;
    unsigned rate;
    float speed, pitch, volume, fade, reserve_gain;
    uint64_t overlap;
    double duration;
    int paused, armed, changed;
} Mixer;

static unsigned history(const PCM *p) {
    // At most two 12 ms hops at double speed, plus 6 ms search.
    unsigned pos=(unsigned)p->position, keep=p->rate/12+8;
    return pos-p->start>keep ? pos-keep : p->start;
}

static int ready(PCM *p) {
    if (p->written==p->end) return 1;
    unsigned ahead=p->written-(unsigned)p->position;
    // Hysteresis prevents a train of tiny bursts after an underrun.
    if (ahead < p->rate/(p->buffering ? 6 : 16)+8) {
        p->buffering=1;
        return 0;
    }
    p->buffering=0;
    return 1;
}

// Fade down before exhausting the interpolation/search reserve. Real EOF
// is fully buffered and never attenuated, even at a gapless boundary.
static float headroom(const PCM *p) {
    if (p->written==p->end) return 1;
    double playable=p->written-p->position-(p->rate/16+8);
    return (float)fmax(0,fmin(1,playable/(p->step*384)));
}

static Stereo blend(Stereo a,Stereo b,float t) {
    return (Stereo){a.l+(b.l-a.l)*t,a.r+(b.r-a.r)*t};
}

static Stereo sample_at(const PCM *p,double at) {
    if (at>=p->end-1) return p->samples[(p->end-1)&PCM_MASK];
    unsigned i=(unsigned)at;
    return blend(p->samples[i&PCM_MASK],p->samples[(i+1)&PCM_MASK],(float)(at-i));
}

// WSOLA. Choose one offset for both channels, including anti-phase audio.
// A bounded coarse search and local refinement compare 32 stereo pairs per
// candidate. Search once per hop, never on the normal speed/pitch path.
static double align_grain(const PCM *p) {
    double span=p->hop*p->stride;
    double hi=fmax(p->start,p->end-2*span);
    double target=fmin(p->position,hi), radius=p->rate*.006;
    double low=fmax(p->start,target-radius), high=fmin(hi,target+radius);
    double best=target, error=HUGE_VAL, step=fmax(1,radius/64);
    Stereo ref[32];
    for (int j=0;j<32;j++) ref[j]=sample_at(p,p->previous+j*span/32);
    for (int pass=0;pass<2;pass++) {
        for (double at=low;at<=high;at+=step) {
            double diff=(at-target)/radius;
            double score=1e-5*diff*diff;
            for (int j=0;j<32 && score<error;j++) {
                Stereo s=sample_at(p,at+j*span/32);
                float l=s.l-ref[j].l,r=s.r-ref[j].r;
                score+=l*l+r*r;
            }
            if (score<error) { error=score; best=at; }
        }
        low=fmax(low,best-step);
        high=fmin(high,best+step);
        step=fmax(.25,step/16);
    }
    return best;
}

static void clock_rate(PCM *p,const Mixer *m) {
    double step=(double)p->rate*m->speed/m->rate;
    if (step!=p->step) {
        p->origin=p->position;
        p->ticks=0;
        p->step=step;
    }
}

static uint64_t remaining(const PCM *p) {
    return (uint64_t)ceil((p->end-p->position)/p->step-1e-8);
}

static Stereo render_frame(PCM *p,const Mixer *m) {
    double stride=(double)p->rate*m->pitch/m->rate;
    Stereo s;
    if (stride==p->step) {
        p->hop=0;
        s=sample_at(p,p->position);
    } else {
        if (!p->hop || stride!=p->stride) {
            p->hop=(m->rate*12+500)/1000;
            p->stride=stride;
            p->phase=0;
            p->previous=p->grain=p->position;
        } else if (p->phase==p->hop) {
            p->phase=0;
            p->previous=p->grain;
            p->grain=align_grain(p);
        }
        float t=(float)p->phase++/p->hop;
        s=blend(sample_at(p,p->previous),sample_at(p,p->grain),t*t*(3-2*t));
        p->previous+=stride;
        p->grain+=stride;
    }
    // Derive from the integer device clock to avoid accumulated rounding
    // pushing a boundary one frame late (e.g. 44.1 kHz on a 48 kHz sink).
    p->position=p->origin+(++p->ticks)*p->step;
    if (p->position>=p->end-1e-8) p->position=p->end;
    return s;
}

static void mix_pcm(Mixer *m,float *out,unsigned frames) {
    if (!m->current || m->paused || !m->armed) return;
    clock_rate(m->current,m);
    if (m->tail) clock_rate(m->tail,m);
    if (m->next) clock_rate(m->next,m);
    for (unsigned i=0;i<frames;i++,out+=2) {
        if (m->tail && m->tail->position>=m->tail->end) m->tail=NULL;
        if (m->next && !m->tail && !m->changed) {
            uint64_t left=remaining(m->current);
            if (left<=m->overlap && left<remaining(m->next)) {
                if (!ready(m->current) || !ready(m->next)) break;
                m->tail=left ? m->current : NULL;
                // Measure progress in outgoing source frames so that a tempo
                // edit during a transition never jumps the gain curve.
                m->duration=m->current->end-m->current->position;
                m->current=m->next;
                m->next=NULL;
                m->changed=1;
            }
        }
        PCM *p=m->current;
        if (p->position>=p->end || !ready(p) || (m->tail && !ready(m->tail))) break;
        float safe=headroom(p);
        if (m->tail) safe=fminf(safe,headroom(m->tail));
        m->reserve_gain=fminf(safe,m->reserve_gain+1.f/384);
        Stereo sample=render_frame(p,m);
        if (m->tail) {
            float t=m->duration ? 1.f-(float)((m->tail->end-m->tail->position)/m->duration) : m->fade;
            Stereo old=render_frame(m->tail,m);
            float a=sqrtf(1-t),b=sqrtf(t);
            sample=(Stereo){a*old.l+b*sample.l,a*old.r+b*sample.r};
        }
        out[0]+=m->volume*m->reserve_gain*sample.l;
        out[1]+=m->volume*m->reserve_gain*sample.r;
    }
}
