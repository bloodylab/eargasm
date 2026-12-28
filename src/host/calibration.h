#ifndef EG_CALIBRATION_H
#define EG_CALIBRATION_H

#include <math.h>
#include <stdatomic.h>

extern unsigned eg_audio_rate(void);
_Static_assert(ATOMIC_INT_LOCK_FREE == 2, "Calibration needs lock-free unsigned atomics");

// One coherent snapshot per block. Zero means bypass, including at startup.
static atomic_uint eg_curve;
void eg_calibration(int enabled, int balance, int low, int warmth, int middle, int presence, int air) {
    const int db[] = {balance, low, warmth, middle, presence, air};
    unsigned word = 0;
    for (unsigned i = 0; i < 6; ++i) {
        int v = db[i] < -6 ? -6 : db[i] > 6 ? 6 : db[i];
        word |= (unsigned)(v + 6) << (4 * i);
    }
    atomic_store_explicit(&eg_curve, enabled && word != 0x666666u ? word : 0, memory_order_relaxed);
}

// Audio thread only. Parallel low passes split the input into five overlapping
// bands. Summing differences of adjacent gains gives exact unity when flat.
// Only gains change during edits, so filter poles never need interpolation.
static void calibrate(float *stereo, unsigned frames) {
    static unsigned rate, previous, remaining;
    static float pole[4], history[2][4], gain[7] = {1,1,1,1,1,1,1}, target[7], step[7];
    static const float hz[] = {160, 500, 1600, 5000};
    static const float scale[] = {0.501187f,0.562341f,0.630957f,0.707946f,0.794328f,0.891251f,
                                  1,1.122018f,1.258925f,1.412538f,1.584893f,1.778279f,1.995262f};
    unsigned word = atomic_load_explicit(&eg_curve, memory_order_relaxed);
    unsigned current = eg_audio_rate();
    if (current < 8000 || current > 384000) current = 48000;
    if (current != rate) {
        rate = current;
        for (int j = 0; j < 4; ++j) {
            pole[j] = 1 - expf(-6.2831853f * hz[j] / rate);
            history[0][j] = history[1][j] = 0;
        }
    }
    if (word != previous) {
        previous = word;
        unsigned param = word ? word : 0x666666u;
        int balance = (int)(param & 15) - 6;
        // Attenuate only the opposite ear.
        target[0] = scale[balance > 0 ? 6 - balance : 6];
        target[1] = scale[balance < 0 ? 6 + balance : 6];
        for (int i = 2; i < 7; ++i) {
            param >>= 4;
            target[i] = scale[param & 15];
        }
        remaining = rate / 50; // 20 ms, restart from the current gain on rapid edits
        for (int i = 0; i < 7; ++i) step[i] = (target[i] - gain[i]) / remaining;
    }
    if (!word && !remaining) return;
    for (unsigned f = 0; f < frames; ++f) {
        if (remaining) {
            --remaining;
            for (int i = 0; i < 7; ++i) gain[i] = remaining ? gain[i] + step[i] : target[i];
            if (!remaining && !word) {
                for (int j = 0; j < 4; ++j) history[0][j] = history[1][j] = 0;
                return;
            }
        }
        for (int c = 0; c < 2; ++c) {
            float x = *stereo, y = gain[6] * x;
            for (int j = 0; j < 4; ++j) {
                float v = history[c][j] + pole[j] * (x - history[c][j]);
                history[c][j] = fabsf(v) < 1e-20f ? 0 : v;
                y += (gain[j + 2] - gain[j + 3]) * v;
            }
            *stereo++ = gain[c] * y;
        }
    }
}
#endif
