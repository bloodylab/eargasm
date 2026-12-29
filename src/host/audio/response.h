#pragma once
#include <math.h>
#include <string.h>

// Main-thread follower. The fast envelope draws the spectrum. A slower
// reference captures the local loudness so a new attack stands out even
// on a quiet master. No timers run in silence or while paused.
typedef struct {
    float levels[8], reference[8], envelope[8], transient, drive, phase;
} VisualResponse;

static void follow_bands(VisualResponse *s,const float bands[8],float dt) {
    dt=fminf(.05f,fmaxf(0,dt));
    float attack=1-expf(-dt*55), release=1-expf(-dt*16), average=1-expf(-dt*2.8f);
    // Ease into a transient without changing the amount of travel.
    float ease=1-expf(-dt*26);
    float drive=0, motion=0;
    for (int i=0;i<8;i++) {
        float v=bands[i], ref=s->reference[i];
        float rise=fmaxf(0,v-ref);
        float target=fminf(1,(v+.85f*rise)/(.26f+1.55f*ref));
        s->reference[i]+=average*(v-ref);
        float env=s->envelope[i];
        s->envelope[i]=env+(env<target ? attack : release)*(target-env);
        float x=s->levels[i]+ease*(s->envelope[i]-s->levels[i]);
        s->levels[i]=x<.001f ? 0 : x;
        motion+=s->levels[i];
        float impact=rise/(.20f+ref);
        drive=fmaxf(drive,impact*(i<3 ? 1.f : .45f));
    }
    drive=fminf(1,drive);
    s->transient+=(drive>s->transient ? attack : release)*(drive-s->transient);
    s->drive+=ease*(s->transient-s->drive);
    if (s->drive<.001f) s->drive=0;
    s->phase+=dt*(.70f*motion+3.4f*s->drive);
    if (s->phase>=6.283185307f) s->phase-=6.283185307f;
}

typedef struct {
    float detail[24], history[32][4], previous[4], beat, onset;
    double elapsed, distance;
} SceneResponse;

static float scene_follow(float value,float target,float attack,float release) {
    value+=(target>value ? attack : release)*(target-value);
    return value<.001f ? 0 : value;
}

static void follow_scene(SceneResponse *s,const float bands[24],float beat,float onset,float dt) {
    float attack=1-expf(-dt*60), release=1-expf(-dt*14);
    float row[4]={0};
    for (int i=0;i<24;i++) {
        float v=scene_follow(s->detail[i],bands[i],attack,release);
        s->detail[i]=v;
        int range=i<6 ? 0 : i<16 ? 1 : 2;
        row[range]=fmaxf(row[range],v);
    }
    s->beat=scene_follow(s->beat,beat,attack,release);
    s->onset=scene_follow(s->onset,onset,attack,release);
    row[3]=s->beat;
    // One world-space clock for the ridges and water. A beat nudges the
    // camera without tying forward speed to the number of active bands.
    s->distance+=dt*(.60+.09*s->beat);

    // Sample at 30 Hz, interpolating across frame boundaries. Keep rows
    // contiguous for a single uniform upload in newest-first order.
    s->elapsed+=dt;
    while (s->elapsed>=1.0/30) {
        s->elapsed-=1.0/30;
        float t=1-(float)(s->elapsed/dt);
        memmove(s->history+1,s->history,31*sizeof s->history[0]);
        for (int i=0;i<4;i++) s->history[0][i]=s->previous[i]+t*(row[i]-s->previous[i]);
    }
    memcpy(s->previous,row,sizeof row);
}
