// Exercise the shader interface without a display or an audio device.
#include "../host/visuals.h"

static int uploads;
void SetShaderValueV(Shader shader,int location,const void *data,int type,int count) {
    (void)shader;
    assert(type==SHADER_UNIFORM_VEC4);
    assert((location==1 && count==32 && data==scene.history) ||
           (location==2 && count==6 && data==scene.detail));
    uploads++;
}

void SetShaderValue(Shader shader,int location,const void *data,int type) {
    (void)shader;
    assert(type==SHADER_UNIFORM_VEC4 && data==response.levels+4*location);
    uploads++;
}

static void scene_tests(void) {
    // All third-octave centers should be distinguishable, even with no
    // energy in the mono sum. Check the extremes of common output rates.
    for (unsigned rate=44100;rate<=96000;rate+=51900) {
        for (int k=0;k<24;k++) {
            double hz=64*exp2((k-1)/3.0);
            for (unsigned j=0;j<rate/4;j++) {
                out[2*j]=.5f*(float)sin(6.28318530718*hz*j/rate);
                out[2*j+1]=-out[2*j];
            }
            spectrum_process(out,rate/4,rate,1,0);
            SpectrumFrame frame=spectrum_snapshot();
            for (int i=0;i<24;i++) if (i!=k) assert(frame.bands[k]>frame.bands[i]+.08f);
        }
    }

    // A treble attack is a transient without a bass beat.
    for (int j=0;j<480;j++) out[2*j]=out[2*j+1]=.5f*sinf(6.2831853f*8192*j/48000);
    spectrum_process(out,480,48000,1,0);
    SpectrumFrame click=spectrum_snapshot();
    assert(click.onset>.5f && click.beat==0);

    for (int j=0;j<48000;j++) out[2*j]=out[2*j+1]=.5f*sinf(6.2831853f*64*j/48000);
    spectrum_process(out,1440,48000,1,0);
    SpectrumFrame hit=spectrum_snapshot();
    assert(hit.beat>.4f && hit.onset>.4f);
    eg_visual_frame(0,0);
    eg_visual_frame(1,1.f/30);
    assert(scene.history[0][3]>.3f && scene.history[1][3]==0);
    SceneResponse held=scene;
    eg_visual_frame(2,.05f);
    assert(!memcmp(&held,&scene,sizeof held));
    spectrum_process(out,48000,48000,0,0);
    SpectrumFrame steady=spectrum_snapshot();
    assert(steady.beat==0 && steady.onset<.02f);
    spectrum_process(out,1,48000,0,1);
    for (int i=0;i<50;i++) eg_visual_frame(1,.05f);
    assert(scene_quality()<.01f);
    for (int i=0;i<24;i++) assert(scene.detail[i]==0);
    for (int i=0;i<32;i++) for (int j=0;j<4;j++) assert(scene.history[i][j]==0);
    for (int i=0;i<300;i++) eg_visual_frame(1,1.f/60);
    assert(scene_quality()>.95f);

    // A half-second of the same signal fills exactly fifteen rows.
    for (int fps=30;fps<=120;fps*=2) {
        eg_visual_frame(0,0);
        SpectrumFrame silent={0};
        for (int i=0;i<fps;i++) visual_update(&silent,1.f/fps);
        assert(fabs(scene.distance-.60)<1e-6);
        for (int i=0;i<fps/2;i++) {
            double before=scene.distance;
            visual_update(&hit,1.f/fps);
            double speed=(scene.distance-before)*fps;
            assert(speed>.60 && speed<=.690001);
        }
        assert(scene.history[14][3]>0 && scene.history[15][3]==0);
        assert(fabsf(scene.history[0][3]-hit.beat)<.001f);
    }
    for (int i=0;i<90;i++) eg_visual_sample(i);
    held=scene;
    for (int i=0;i<90;i++) eg_visual_sample(i);
    assert(!memcmp(&held,&scene,sizeof held) && scene_quality()==1);
    Shader shader={0};
    scene_history(shader,1);
    scene_detail(shader,2);
    scene_history(shader,-1);
    visual_uniforms(shader,0,1);
    assert(uploads==4);
    eg_visual_frame(0,0);
    SceneResponse zero={0};
    assert(!memcmp(&zero,&scene,sizeof zero) && response.drive==0);
}
