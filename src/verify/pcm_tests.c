// Offline only. No raylib linkage, no sound device.
// clang -std=c17 -O2 -Ivendor/include src/verify/pcm_tests.c -lm -o target/pcm-tests
#include <assert.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include "raylib.h"
#include "../host/audio/pcm.h"
#include "../host/audio/spectrum.h"
#include "../host/audio/response.h"
#include "equalizer_tests.h"

static Mixer mix;
static atomic_int flush, close_gate, probe, meter, preset;
static void process(void *out,unsigned frames) { mix_pcm(&mix,out,frames); }
static void fade_out(void) {}
static const char *cstring(const char *p,size_t n) { assert(n==strlen(p)); return p; }
#include "../host/audio/transport.h"

typedef struct { unsigned pos, frames, rate; int tone; float level; } Source;
static Source a,b;
static int locked,expect_close;
void eg_audio_lock(void) { assert(!locked); locked=1; }
void eg_audio_unlock(void) { assert(locked); locked=0; }
unsigned eg_audio_rate(void) { return 48000; }
int eg_open_sink(int index) { (void)index; return 0; }
bool IsAudioDeviceReady(void) { return true; }
void InitAudioDevice(void) { assert(0); }
void CloseAudioDevice(void) { assert(expect_close && !locked); expect_close=0; }
void SetAudioStreamBufferSizeDefault(int size) { (void)size; }
void AttachAudioMixedProcessor(AudioCallback callback) { (void)callback; }
void DetachAudioMixedProcessor(AudioCallback callback) { (void)callback; }
Music LoadMusicStream(const char *path) {
    assert(!locked);
    Source *s=*path=='a' ? &a : &b;
    s->pos=0;
    return (Music){.ctxData=s,.frameCount=s->frames,.stream={.channels=2,.sampleRate=s->rate}};
}
bool IsMusicValid(Music music) { return music.frameCount!=0; }
void UnloadMusicStream(Music music) { (void)music; assert(!locked); }
void SeekMusicStream(Music music,float time) {
    assert(!locked);
    ((Source *)music.ctxData)->pos=(unsigned)roundf(time*music.stream.sampleRate);
}
unsigned eg_pcm_read(Music music,float *dst,unsigned count) {
    assert(!locked);
    Source *s=music.ctxData;
    assert(count<=s->frames-s->pos);
    for (unsigned i=0;i<count;i++,s->pos++) {
        float v=s->tone ? sin(6.283185307179586*440*s->pos/s->rate) : s->level;
        dst[2*i]=v;
        dst[2*i+1]=-v;
    }
    return count;
}

static float out[2*100000];
#include "scene_tests.h"
static void render(unsigned frames) {
    assert(frames<=100000);
    memset(out,0,sizeof(float)*2*frames);
    eg_audio_lock();
    process(out,frames);
    eg_audio_unlock();
    for (unsigned i=0;i<frames;i++) assert(out[2*i]==-out[2*i+1]);
}
static void reset(unsigned frames,unsigned rate) {
    eg_stop();
    mix=(Mixer){.rate=48000,.speed=1,.pitch=1};
    a=(Source){.frames=frames,.rate=rate,.level=.25f};
    b=(Source){.frames=5000,.rate=48000,.level=-.5f};
}

static void buffered_seeks(void) {
    static uint8_t bytes[4*PCM_CAPACITY];
    for (size_t i=0;i<sizeof bytes;i+=4) {
        bytes[i+1]=32;
        bytes[i+3]=224;
    }
    reset(48000,48000);
    assert(!eg_stream_seek(0));
    assert(eg_stream_load(20) && !eg_stream_seek(0));
    assert(eg_stream_write(bytes,sizeof bytes)==sizeof bytes);
    assert(eg_pump(1,1,0,1)==1);
    // At 52,008 frames, retaining 4,008 history frames leaves exactly one
    // second to overwrite. Fill it with the opposite polarity after wrap.
    render(52008);
    assert(history(stream_pcm)==48000);
    for (size_t i=0;i<sizeof bytes;i+=4) {
        bytes[i+1]=192;
        bytes[i+3]=64;
    }
    assert(eg_stream_write(bytes,sizeof bytes)==4*48000);
    unsigned written=stream_pcm->written;
    int epoch=atomic_load(&flush);
    assert(!eg_stream_seek(.99999f) && !eg_stream_seek(4));
    assert(!eg_stream_seek(-1) && !eg_stream_seek(NAN) && !eg_stream_seek(INFINITY));
    assert(atomic_load(&flush)==epoch && mix.armed && stream_pcm->position==52008);
    // Rewind exactly to retained. The next refill must see a full ring.
    assert(eg_stream_seek(1) && eg_time(0)==1 && stream_pcm->written==written);
    assert(!mix.armed && atomic_load(&flush)==epoch+1 && eg_stream_write(bytes,4)==0);
    assert(eg_pump(1,1,0,1)==1);
    render(1);
    assert(out[0]==.25f && stream_pcm->position==48001);
    assert(eg_stream_seek(3) && eg_pump(1,1,0,1)==1);
    render(1);
    assert(out[0]==-.5f && stream_pcm->position==144001);
    assert(eg_stream_write(bytes,4*2000)==4*2000 && stream_pcm->written==written+2000);
    assert(eg_stream_seek(3.75f) && eg_stream_pending());
    assert(eg_stream_write(bytes,4*8192)==4*8192 && !eg_stream_pending());
    assert(eg_pump(1,1,0,1)==1);
    eg_pause(1);
    assert(eg_stream_seek(3.7f) && eg_stream_seek(3.8f) && mix.paused);
    render(256);
    assert(out[0]==0 && fabsf(eg_time(0)-3.8f)<.00003f);
    eg_stream_end();
    float length=eg_time(1);
    assert(eg_prepare("a",1,0) && !eg_stream_seek(3.9f) && mix.next);
    assert(!eg_unprepare() && eg_stream_seek(3.9f));
    assert(eg_time(1)==length && stream_pcm->written==stream_pcm->end);
    assert(eg_stream_write(bytes,4)==0);
    eg_pause(0);
    assert(eg_pump(1,1,0,1)==1);
    render(8000);
    assert(out[0]==-.5f && eg_time(0)==length && eg_pump(1,1,0,1)==0);

    // The write cursor is exclusive. A new deck (including an output
    // replacement) must never retain samples from the previous decoder.
    assert(eg_stream_load(86400) && !eg_stream_seek(0));
    eg_seek(86399);
    assert(eg_stream_write(bytes,48000*4)==48000*4);
    assert(!eg_stream_seek(86400) && eg_stream_seek(86399.75f));
    assert(eg_time(0)==86399.75f && stream_pcm->end==UINT32_MAX);
    eg_seek(1);
    assert(!eg_stream_seek(1) && !eg_stream_seek(86399.75f));
    assert(eg_load("a",1,0) && !eg_stream_seek(0));
    eg_stop();
}

static void stream_tests(void) {
    static uint8_t bytes[4*(PCM_CAPACITY+1)];
    for (size_t i=0;i<sizeof bytes;i+=4) {
        bytes[i+1]=32; // signed little-endian stereo, +0.25 and -0.25
        bytes[i+3]=224;
    }
    reset(48000,48000);
    assert(!eg_stream_load(0) && !eg_stream_load(86401));
    assert(eg_stream_load(1) && eg_time(1)==1);
    assert(eg_stream_pending() && !eg_prepare("a",1,0));
    assert(eg_pump(1,1,0,1)==1);
    render(1024);
    assert(eg_time(0)==0 && out[0]==0);
    assert(eg_stream_write(bytes,3)==0);
    assert(eg_stream_write(bytes,32003)==32000 && eg_stream_pending());
    assert(eg_stream_write(bytes,32000)==32000 && !eg_stream_pending());
    render(16000);
    float stalled=eg_time(0);
    assert(stalled>.2f && stalled<.3f && out[0]==.25f && out[31998]==0);
    assert(eg_stream_pending() && eg_pump(1,1,0,1)==1);
    render(2048);
    assert(eg_time(0)==stalled);
    eg_pause(1);
    assert(!eg_stream_pending());
    eg_pause(0);
    assert(eg_stream_pending());
    assert(eg_stream_write(bytes,60000)==60000 && !eg_stream_pending());
    assert(eg_pump(1,1,0,1)==1);
    render(1000);
    assert(out[1998]==.25f && eg_time(0)>stalled);
    eg_stream_end();
    assert(!eg_stream_pending() && eg_stream_write(bytes,4)==0);
    assert(eg_time(1)==31000/48000.f);
    render(32000);
    assert(out[0]==.25f && out[63998]==0 && eg_time(0)==eg_time(1));
    assert(eg_pump(1,1,0,1)==0);

    // Fill the ring, play past a one-second estimate, wrap, then hand off.
    assert(eg_stream_load(1));
    assert(eg_stream_write(bytes,sizeof bytes)==4*PCM_CAPACITY);
    assert(eg_stream_write(bytes,4)==0 && eg_pump(1,1,0,1)==1);
    render(96000);
    assert(eg_time(0)==2 && eg_time(1)>2 && out[191998]==.25f);
    for (size_t i=0;i<sizeof bytes;i+=4) {
        bytes[i+1]=192;
        bytes[i+3]=64;
    }
    unsigned free_frames=96000-(48000/12+8);
    assert(eg_stream_write(bytes,sizeof bytes)==4*free_frames);
    assert(eg_stream_write(bytes,4)==0);
    render(60000);
    unsigned boundary=PCM_CAPACITY-96000;
    assert(out[2*(boundary-1)]==.25f && out[2*boundary]==-.5f);
    eg_stream_end();
    assert(eg_prepare("a",1,0));
    unsigned left=boundary+free_frames-60000;
    render(left+1);
    assert(out[2*(left-1)]==-.5f && out[2*left]==.25f);
    assert(eg_pump(1,1,0,1)==2 && !eg_stream_pending());
    assert(eg_stream_write(bytes,sizeof bytes)==0);

    // Seek past the signed 32-bit frame boundary and across a rounded
    // duration. Seeking again after EOF reopens the producer with no old PCM.
    assert(eg_stream_load(86400) && eg_time(1)==86400);
    eg_seek(86399.5f);
    assert(eg_stream_pending() && eg_time(0)==86399.5f);
    assert(eg_stream_write(bytes,192000)==192000);
    assert(eg_pump(1,1,0,1)==1);
    render(28000);
    assert(eg_time(0)>86400 && out[55998]==-.5f);
    eg_stream_end();
    assert(eg_time(1)==86400.5f);
    eg_seek(3.25f);
    assert(eg_stream_pending() && eg_time(0)==3.25f);
    assert(eg_pump(1,1,0,1)==1);
    render(1024);
    assert(eg_time(0)==3.25f && out[0]==0);
    assert(eg_stream_write(bytes,4)==4);
    eg_stream_end();
    render(2);
    assert(out[0]==-.5f && out[2]==0 && eg_pump(1,1,0,1)==0);

    assert(eg_stream_load(60) && eg_pump(1,1,0,1)==1);
    assert(eg_load("a",1,1) && !mix.tail && !eg_stream_pending());
    assert(eg_stream_write(bytes,sizeof bytes)==0 && eg_pump(1,1,0,1)==1);
    render(1);
    assert(out[0]==.25f);
    assert(eg_stream_load(60) && eg_stream_load(30) && eg_time(1)==30);
    eg_stream_end();
    assert(!eg_stream_pending() && eg_pump(1,1,0,1)==0 && eg_time(1)==0);
    assert(eg_stream_load(10));
    eg_stop();
    assert(!eg_stream_pending() && eg_stream_write(bytes,4)==0);
    expect_close=1;
    assert(eg_stream_load(60) && !eg_switch_output(0) && !expect_close);
    assert(!eg_stream_pending() && eg_stream_write(bytes,4)==0);
}

static void boundary(unsigned overlap) {
    reset(4410,44100);
    assert(eg_load("a",1,0));
    assert(eg_prepare("b",1,overlap/48000.f));
    assert(eg_pump(1,1,0,1)==1);
    render(333);
    render(4800-333-overlap);
    assert(!mix.changed);
    assert(out[2*(4800-333-overlap-1)]==.25f);
    render(1);
    assert(mix.changed && eg_pump(1,1,0,1)==2);
    assert(out[0]==(overlap ? .25f : -.5f));
    assert(fabsf(eg_time(0)*48000-1)<.001f);
    assert(eg_pump(1,1,0,0)==1);
    render(4999);
    for (unsigned j=1;j<5000;j++) {
        float t=j<overlap ? (float)j/overlap : 1;
        assert(fabsf(out[2*(j-1)]-(.25f*sqrtf(1-t)-.5f*sqrtf(t)))<1e-5f);
    }
    assert(eg_pump(1,1,0,1)==0);
}

static void frequency(float speed,int semitones) {
    reset(48000,48000);
    a.tone=1;
    eg_pitch(semitones);
    assert(eg_load("a",1,0));
    unsigned frames=(unsigned)(48000/speed), crossings=0;
    float last=0;
    for (unsigned i=0;i<frames;) {
        assert(eg_pump(1,speed,0,1)==1);
        unsigned n=frames-i<731 ? frames-i : 731;
        render(n);
        for (unsigned j=0;j<n;j++,i++) {
            if (i>=2400 && i<frames-2400 && last<=0 && out[2*j]>0) crossings++;
            last=out[2*j];
        }
    }
    assert(eg_pump(1,speed,0,1)==0);
    float hz=crossings*48000.f/(frames-4800);
    printf("%.2fx %+d semitones -> %.2f Hz\n",speed,semitones,hz);
    assert(fabsf(hz-440*exp2f(semitones/12.f))<4);
}
static void spectrum_silent(void) {
    float bands[8];
    spectrum_read(bands);
    for (int i=0;i<8;i++) assert(bands[i]==0);
}

static void spectrum_tests(void) {
    float bands[8], original[2*257];
    unsigned rates[]={44100,48000,96000};
    for (int r=0;r<3;r++) {
        unsigned rate=rates[r];
        memset(out,0,sizeof out);
        spectrum_process(out,rate/10,rate,0,0);
        spectrum_silent();
        for (int k=0;k<8;k++) {
            // Odd block lengths straddle analysis windows. Compare an
            // inverted stereo pair with a centered signal at the same level.
            for (int phase=0;phase<2;phase++) {
                for (unsigned j=0;j<rate/5;j++) {
                    out[2*j]=.5f*sinf(6.28318530718f*(64<<k)*j/rate);
                    out[2*j+1]=phase ? -out[2*j] : out[2*j];
                }
                memcpy(original,out,sizeof original);
                for (unsigned j=0;j+257<=rate/5;j+=257)
                    spectrum_process(out+2*j,257,rate,j==0,0);
                assert(!memcmp(original,out,sizeof original));
                spectrum_read(bands);
                for (int i=0;i<8;i++) {
                    assert(bands[i]>=0 && bands[i]<=1);
                    if (i!=k) assert(bands[k]>bands[i]+.1f);
                }
                assert(bands[k]>.65f);
                // A flush discards published levels and partial windows.
                spectrum_process(out,1,rate,1,0);
                spectrum_silent();
            }
        }
        spectrum_process(out,rate/6,rate,0,0);
        spectrum_read(bands);
        assert(bands[7]>.65f);
        float loud=bands[7];
        for (unsigned j=0;j<rate/6;j++) {
            float gain=1.f-5.f*j/rate;
            out[2*j]*=gain;
            out[2*j+1]*=gain;
        }
        spectrum_process(out,rate/6,rate,0,0);
        spectrum_read(bands);
        assert(bands[7]>0 && bands[7]<loud-.15f);
        spectrum_process(out,257,rate,0,1);
        spectrum_silent();
        spectrum_process(out,rate/6,rate,0,0);
        memset(out,0,sizeof out);
        spectrum_process(out,rate,rate,0,0);
        spectrum_silent();
    }
}

static void response_tests(void) {
    const float quiet[8]={0}, tone[8]={.18f}, hit[8]={.59f}, treble[8]={0,0,0,0,0,0,0,.18f};
    const int rates[]={30,60,120,144};
    for (unsigned i=0;i<4;i++) {
        VisualResponse s={0};
        float dt=1.f/rates[i];
        follow_bands(&s,quiet,dt);
        assert(s.phase==0 && s.drive==0);
        for (int j=0;j<rates[i]*3;j++) follow_bands(&s,tone,dt);
        assert(s.levels[0]>.32f && s.levels[0]<.35f && s.drive<.01f);
        for (int j=0;j<rates[i]/20+1;j++) follow_bands(&s,hit,dt);
        assert(s.levels[0]>.65f && s.drive>.46f);
        for (int j=0;j<rates[i]*10;j++) {
            follow_bands(&s,treble,dt);
            assert(s.phase>=0 && s.phase<6.283186f && s.drive>=0 && s.drive<=1);
            for (int k=0;k<8;k++) assert(s.levels[k]>=0 && s.levels[k]<=1);
        }
        assert(s.levels[0]==0 && s.levels[7]>.32f);
        for (int j=0;j<rates[i];j++) follow_bands(&s,quiet,dt);
        float held=s.phase;
        follow_bands(&s,quiet,dt);
        assert(s.levels[7]==0 && s.drive==0 && s.phase==held);
    }
}


int main(void) {
    equalizer_tests();
    spectrum_tests();
    scene_tests();
    response_tests();
    buffered_seeks();
    stream_tests();
    boundary(0);
    boundary(1201);
    // A single device callback straddles the boundary. The first frame
    // of the second song follows the last frame of the first immediately.
    reset(777,48000);
    assert(eg_load("a",1,0) && eg_prepare("b",1,0));
    assert(eg_pump(1,1,0,1)==1);
    render(1024);
    for (unsigned i=0;i<1024;i++) assert(out[2*i]==(i<777 ? .25f : -.5f));
    assert(eg_pump(1,1,0,1)==2 && eg_pump(1,1,0,1)==1);
    assert(fabsf(eg_time(0)*48000-247)<.001f);
    // Tempo changes midway through an automatic fade preserve its gains.
    reset(9600,48000);
    assert(eg_load("a",1,0) && eg_prepare("b",1,.05f));
    assert(eg_pump(1,2,0,1)==1);
    render(3600);
    assert(eg_pump(1,1,0,0)==2);
    render(1);
    assert(fabsf(out[0]+.25f*sqrtf(.5f))<.00001f);
    reset(300000,48000);
    assert(eg_load("a",1,0) && eg_prepare("b",1,0));
    eg_unprepare();
    assert(!mix.next && eg_prepare("b",1,0));
    eg_seek(1);
    assert(!mix.next && eg_time(0)==1);
    assert(eg_pump(1,1,0,1)==1);
    render(50000);
    float stalled=eg_time(0);
    assert(stalled>1 && stalled<2 && out[99998]==0);
    for (int j=1;j<50000;j++) assert(fabsf(out[2*j]-out[2*j-2])<.001f);
    render(500);
    assert(eg_time(0)==stalled);
    for (int i=0;i<180;i++) {
        assert(eg_pump(1,1,0,1)==1);
        render(1000);
        assert(out[1998]==.25f);
    }
    assert(fabsf(eg_time(0)-stalled-3.75f)<.00001f);
    assert(eg_prepare("b",1,0) && eg_load("a",1,0) && !mix.next);
    assert(eg_prepare("b",1,0));
    eg_stop();
    assert(!mix.current && !mix.next && !mix.tail);
    frequency(.5f,0);
    frequency(2,0);
    frequency(1,12);
    frequency(1,-12);
    frequency(1.5f,5);
    frequency(.5f,12);
    frequency(2,-12);
}
