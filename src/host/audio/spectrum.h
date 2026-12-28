#pragma once
#include <math.h>
#include <stdint.h>
#include <stdatomic.h>

// Callback-owned third-octave bandpass filters. Combine channel powers only after
// filtering so stereo content cannot cancel. Publish a complete window together.
typedef struct {
    float b, a1, a2, z1[2], z2[2], power, level;
} SpectrumBand;
static SpectrumBand spectrum_filters[24];
static unsigned spectrum_rate, spectrum_count;
typedef struct {
    float bands[24], beat, onset;
} SpectrumFrame;
static atomic_ullong spectrum_words[4], spectrum_sequence;
static float spectrum_bass, spectrum_floor, spectrum_beat, spectrum_onset;
static unsigned spectrum_hold;
_Static_assert(ATOMIC_LLONG_LOCK_FREE==2,"Spectrum publication requires lock-free 64-bit stores");

// Single writer. Sequentially consistent atomic words prevent a torn
// window even if the device publishes during a read. Never wait in audio.
static void spectrum_publish(const uint64_t words[4]) {
    atomic_fetch_add(&spectrum_sequence,1);
    for (int i=0;i<4;i++) atomic_store(&spectrum_words[i],words[i]);
    atomic_fetch_add(&spectrum_sequence,1);
}

static SpectrumFrame spectrum_snapshot(void) {
    uint64_t words[4], sequence;
    do {
        sequence=atomic_load(&spectrum_sequence);
        for (int i=0;i<4;i++) words[i]=atomic_load(&spectrum_words[i]);
    } while ((sequence&1) || sequence!=atomic_load(&spectrum_sequence));
    SpectrumFrame frame={0};
    for (int i=0;i<24;i++) frame.bands[i]=((words[i/8]>>(8*(i%8)))&255)/255.f;
    frame.beat=(words[3]&255)/255.f;
    frame.onset=((words[3]>>8)&255)/255.f;
    return frame;
}

static void spectrum_octaves(const SpectrumFrame *frame,float bands[8]) {
    for (int i=0;i<8;i++) {
        const float *v=frame->bands+3*i;
        bands[i]=fmaxf(v[0],fmaxf(v[1],v[2]));
    }
}

static inline void spectrum_read(float bands[8]) {
    SpectrumFrame frame=spectrum_snapshot();
    spectrum_octaves(&frame,bands);
}

static void spectrum_reset(unsigned rate) {
    spectrum_rate=rate;
    spectrum_count=0;
    spectrum_bass=spectrum_floor=spectrum_beat=spectrum_onset=0;
    spectrum_hold=0;
    spectrum_publish((uint64_t[4]){0});
    for (int i=0;i<24;i++) {
        // Three centers around each legacy octave. Q = 1/(2^(1/6)-2^(-1/6)). Skip centers at or above Nyquist.
        double hz=64*exp2((i-1)/3.0);
        SpectrumBand band={0};
        if (rate>2*hz) {
            double w=6.283185307179586*hz/rate;
            double alpha=sin(w)*.1157816651690337;
            band.b=(float)(alpha/(1+alpha));
            band.a1=(float)(-2*cos(w)/(1+alpha));
            band.a2=(float)((1-alpha)/(1+alpha));
        }
        spectrum_filters[i]=band;
    }
}

static void spectrum_process(const float *pcm,unsigned frames,unsigned rate,int reset,int muted) {
    if (muted || !rate) {
        if (spectrum_rate) spectrum_reset(0);
        return;
    }
    if (reset || rate!=spectrum_rate) spectrum_reset(rate);
    // Fixed 10 ms integration, independent of the device callback size.
    unsigned window=rate>=100 ? rate/100 : 1;
    while (frames) {
        unsigned n=window-spectrum_count;
        if (n>frames) n=frames;
        uint64_t words[4]={0};
        float bass=0, flux=0;
        for (int i=0;i<24;i++) {
            SpectrumBand *f=&spectrum_filters[i];
            for (unsigned j=0;j<n;j++) for (int c=0;c<2;c++) {
                float x=f->b*pcm[2*j+c];
                float y=x+f->z1[c];
                f->z1[c]=f->z2[c]-f->a1*y;
                f->z2[c]=-x-f->a2*y;
                f->power+=y*y;
            }
            if (spectrum_count+n==window) {
                // Compress the stereo RMS for quiet passages and let peaks
                // decay over several windows. Suppress subnormal filter tails.
                float rms=sqrtf(f->power/(2*window));
                float level=log1pf(32*rms)/logf(33);
                float delta=fmaxf(0,level-f->level);
                flux+=delta*delta;
                if (i<6) bass=fmaxf(bass,level);
                f->level=fminf(1,fmaxf(level,.86f*f->level));
                words[i/8]|=(uint64_t)(f->level*255+.5f)<<(8*(i%8));
                f->power=0;
                for (int c=0;c<2;c++) {
                    if (fabsf(f->z1[c])<1e-20f) f->z1[c]=0;
                    if (fabsf(f->z2[c])<1e-20f) f->z2[c]=0;
                }
            }
        }
        pcm+=2*n;
        frames-=n;
        spectrum_count+=n;
        if (spectrum_count==window) {
            // Detect bass attacks against both the previous peak and the
            // local floor. A refractory period rejects ringing. Retain
            // short events across UI frames, including at low frame rates.
            float rise=bass-fmaxf(spectrum_bass,spectrum_floor);
            if (spectrum_hold) spectrum_hold--;
            if (!spectrum_hold && rise>.045f+.12f*spectrum_floor && bass>.10f) {
                spectrum_beat=fminf(1,5*rise);
                spectrum_hold=16;
            } else spectrum_beat*=.92f;
            spectrum_bass=fmaxf(bass,.93f*spectrum_bass);
            spectrum_floor+=.035f*(bass-spectrum_floor);
            spectrum_onset=fmaxf(.85f*spectrum_onset,fminf(1,fmaxf(0,flux-.04f)*.8f));
            words[3]=(uint64_t)(255*spectrum_beat+.5f) |
                     ((uint64_t)(255*spectrum_onset+.5f)<<8);
            spectrum_publish(words);
            spectrum_count=0;
        }
    }
}
