// Take one snapshot per UI frame. All passes see the same response, even
// when the mixer publishes a new block while the stage is drawing.
#include "audio/response.h"
static VisualResponse response;
static SceneResponse scene;
static float quality=1;

static void visual_update(const SpectrumFrame *frame,float dt) {
    float bands[8];
    spectrum_octaves(frame,bands);
    follow_bands(&response,bands,dt);
    follow_scene(&scene,frame->bands,frame->beat,frame->onset,dt);
    response.drive=fmaxf(response.drive,fmaxf(scene.beat,scene.onset));
}

void eg_visual_frame(int mode,float dt) {
    if (mode==0) {
        response=(VisualResponse){0};
        scene=(SceneResponse){0};
        quality=1;
        return;
    }
    if (mode!=1 || !(dt>0)) return; // Hold the last frame on pause.
    dt=fminf(.05f,dt);
    // Reduce work quickly under sustained load, restore it gradually.
    // Time constants are in seconds, independent of the number of draws.
    float target=fminf(1,fmaxf(0,(.040f-dt)/.020f));
    quality+=(target-quality)*(1-expf(-dt*(target<quality ? 4.f : .75f)));
    SpectrumFrame frame=spectrum_snapshot();
    visual_update(&frame,dt);
}

// Deterministic envelopes for offline GPU captures and frame timing.
void eg_visual_sample(int frame) {
    if (frame==0) eg_visual_frame(0,0);
    quality=1;
    SpectrumFrame sample={0};
    for (int i=0;i<24;i++) {
        int age=(frame%30+i)%30;
        sample.bands[i]=(.56f-.05f*(i/3))*expf(-.12f*age);
    }
    sample.beat=expf(-.15f*(frame%30));
    sample.onset=expf(-.3f*(frame%15));
    visual_update(&sample,1.f/60);
}

static void scene_history(Shader shader,int location) {
    if (location>=0) SetShaderValueV(shader,location,scene.history,SHADER_UNIFORM_VEC4,32);
}

static void scene_detail(Shader shader,int location) {
    if (location>=0) SetShaderValueV(shader,location,scene.detail,SHADER_UNIFORM_VEC4,6);
}

static float scene_quality(void) { return quality; }

static void visual_uniforms(Shader program,int low,int high) {
    SetShaderValue(program,low,response.levels,SHADER_UNIFORM_VEC4);
    SetShaderValue(program,high,response.levels+4,SHADER_UNIFORM_VEC4);
}
