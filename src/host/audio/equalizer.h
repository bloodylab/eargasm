#pragma once
#include <math.h>
#include <stdint.h>
#include <stdatomic.h>

_Static_assert(ATOMIC_LLONG_LOCK_FREE == 2, "EQ requires lock-free snapshots");
static atomic_ullong eq_snapshot;
void eg_equalizer(uint64_t word) {
    atomic_store_explicit(&eq_snapshot,word,memory_order_relaxed);
}

static int eq_half_db(uint64_t word,int i) {
    return word ? (int)((word>>(6*i))&63)-24 : 0;
}

// Stereo topology-preserving state variable bell, Q = sqrt(2). Integrator
// states remain continuous while gain changes. Double precision keeps the
// lowest octave accurate even on high-rate devices.
typedef struct {
    double g, a, target, k, b, m, s[2], t[2];
} EqBell;

static void eq_coefficients(EqBell *f) {
    f->k=.7071067811865475/f->a;
    f->b=1/(1+f->g*(f->g+f->k));
    f->m=f->k*(f->a*f->a-1);
}

static void equalize(float *pcm,unsigned frames,unsigned rate,int reset) {
    static EqBell bank[10];
    static unsigned sample_rate, remaining;
    static uint64_t previous;
    static double trim=1, goal=1, limiter=1, release, wet;
    uint64_t word=atomic_load_explicit(&eq_snapshot,memory_order_relaxed);
    // A flat curve must be bit-transparent, even after calibration boosts.
    if (word==UINT64_C(0x1618618618618618)) word=0;
    if (rate<8000 || rate>384000) rate=48000;
    if (reset || rate!=sample_rate) {
        sample_rate=rate;
        previous=0;
        remaining=0;
        trim=goal=limiter=1;
        wet=0;
        release=1-exp(-1/(.08*rate));
        for (int i=0;i<10;i++) {
            double hz=31.25*(1u<<i);
            bank[i]=(EqBell){.a=1,.target=1,.g=hz<rate*.5 ? tan(3.141592653589793*hz/rate) : 0};
        }
    }
    if (previous!=word) {
        previous=word;
        double boost=1;
        for (int i=0;i<10;i++) {
            EqBell *f=&bank[i];
            f->target=f->g ? pow(10,eq_half_db(word,i)/80.) : 1;
            boost=fmax(boost,f->target*f->target);
        }
        // Reserve the largest boost. Linked peak control catches additional
        // overlap between neighboring bells without shifting the stereo image.
        goal=1/boost;
        remaining=rate/40;
    }
    if (!word && !remaining) return;
    for (unsigned n=0;n<frames;n++,pcm+=2) {
        if (remaining) {
            double blend=1./remaining--;
            trim+=(goal-trim)*blend;
            // Blend out any residual limiter reduction before full bypass.
            wet+=((word ? 1. : 0.)-wet)*blend;
            for (int i=0;i<10;i++) {
                EqBell *f=&bank[i];
                f->a+=(f->target-f->a)*blend;
                eq_coefficients(f);
            }
            if (!remaining && !word) {
                for (int i=0;i<10;i++) for (int c=0;c<2;c++) bank[i].s[c]=bank[i].t[c]=0;
                limiter=1;
                return;
            }
        }
        double x[2]={pcm[0],pcm[1]};
        for (int i=0;i<10;i++) {
            EqBell *f=&bank[i];
            if (!f->g) continue;
            for (int c=0;c<2;c++) {
                double bp=(f->s[c]+f->g*(x[c]-f->t[c]))*f->b;
                double lp=f->t[c]+f->g*bp;
                f->s[c]=2*bp-f->s[c];
                f->t[c]=2*lp-f->t[c];
                x[c]+=f->m*bp;
            }
        }
        double peak=fmax(fabs(x[0]),fabs(x[1]))*trim;
        limiter=fmin(limiter+(1-limiter)*release,peak>1 ? 1/peak : 1);
        for (int c=0;c<2;c++) pcm[c]=(float)(pcm[c]*(1-wet)+x[c]*trim*limiter*wet);
    }
    for (int i=0;i<10;i++) for (int c=0;c<2;c++) {
        if (fabs(bank[i].s[c])<1e-24) bank[i].s[c]=0;
        if (fabs(bank[i].t[c])<1e-24) bank[i].t[c]=0;
    }
}
