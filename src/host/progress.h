#include "visuals.h"
static Shader progress_shader;
static int progress_low,progress_high,progress_track,progress_wave,progress_rail,progress_thumb;

static void progress_open(void) {
    progress_shader=LoadShader(NULL,"assets/progress.fs");
    progress_wave=GetShaderLocation(progress_shader,"pulse");
    progress_low=GetShaderLocation(progress_shader,"lowBands");
    progress_high=GetShaderLocation(progress_shader,"highBands");
    progress_track=GetShaderLocation(progress_shader,"track");
    progress_rail=GetShaderLocation(progress_shader,"railColor");
    progress_thumb=GetShaderLocation(progress_shader,"thumbColor");
}

static void progress_close(void) {
    release_shader(&progress_shader);
}

static void progress_color(int location,uint32_t color) {
    Color c=rgba(color);
    float value[]={c.r/255.f,c.g/255.f,c.b/255.f,c.a/255.f};
    SetShaderValue(progress_shader,location,value,SHADER_UNIFORM_VEC4);
}

void eg_progress(int x,int y,int width,float head,float phase,float amplitude,int hot,int mode,uint32_t rail,uint32_t thumb) {
    if (width<=0) return;
    float press=0;
    float focus=response_level(x,y,width,16,-2,hot!=0,&press);
    if (progress_wave<0 || !glass.pixel.id) {
        float start=head+fminf(head,4);
        if (start<width) DrawRectangleRounded((Rectangle){x+start,y-1,width-start,2},1,10,rgba(rail));
        if (head>0) DrawRectangleRounded((Rectangle){x,y-1,head,2},1,10,rgba(0xff4057ff));
        if (focus>0) DrawCircleV((Vector2){x+head,y},4,Fade(rgba(thumb),focus));
        return;
    }
    float wave[]={head,phase,amplitude,1.1f+.4f*focus};
    float track[]={width,mode,focus};
    SetShaderValue(progress_shader,progress_wave,wave,SHADER_UNIFORM_VEC4);
    SetShaderValue(progress_shader,progress_track,track,SHADER_UNIFORM_VEC3);
    progress_color(progress_rail,rail);
    if (focus>0) progress_color(progress_thumb,thumb);
    if (mode==2) visual_uniforms(progress_shader,progress_low,progress_high);
    BeginShaderMode(progress_shader);
    DrawTexturePro(glass.pixel,(Rectangle){0,0,1,1},(Rectangle){x-5,y-8,width+10,16},(Vector2){0},0,rgba(0xff4057ff));
    EndShaderMode();
}
