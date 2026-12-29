// Raylib 6.2 exports these operations on all desktop OpenGL backends.
// Snapshots stay on the GPU. Never read a live render target as a sampler.
extern void rlDrawRenderBatchActive(void);
extern void rlBindFramebuffer(unsigned int,unsigned int);
extern void rlBlitFramebuffer(int,int,int,int,int,int,int,int,int);
static struct {
    Shader shader;
    RenderTexture2D backdrop;
    Texture2D pixel;
    int rect,scene,optics,tint,primary,secondary,ready,enabled,illuminate;
    float pointer[2];
} glass;

static void glass_open(void) {
    glass.shader=LoadShader(NULL,"assets/glass.fs");
    glass.rect=GetShaderLocation(glass.shader,"rect");
    glass.scene=GetShaderLocation(glass.shader,"scene");
    glass.optics=GetShaderLocation(glass.shader,"optics");
    glass.tint=GetShaderLocation(glass.shader,"tint");
    glass.primary=GetShaderLocation(glass.shader,"primary");
    glass.secondary=GetShaderLocation(glass.shader,"secondary");
    Image white=GenImageColor(1,1,WHITE);
    glass.pixel=LoadTextureFromImage(white);
    UnloadImage(white);
    glass.ready=glass.pixel.id && glass.rect>=0 && glass.scene>=0 && glass.optics>=0 && glass.tint>=0 && glass.primary>=0 && glass.secondary>=0;
}
static void glass_close(void) {
    if (glass.backdrop.id) UnloadRenderTexture(glass.backdrop);
    if (glass.pixel.id) UnloadTexture(glass.pixel);
    release_shader(&glass.shader);
    memset(&glass,0,sizeof glass);
}
static int glass_accessible(void) {
#ifdef __APPLE__
    static double next;
    static int solid;
    double now=GetTime();
    if (now>=next) {
        id (*get)(id,SEL)=(id (*)(id,SEL))objc_msgSend;
        id workspace=get((id)objc_getClass("NSWorkspace"),sel_registerName("sharedWorkspace"));
        solid=((BOOL (*)(id,SEL))objc_msgSend)(workspace,sel_registerName("accessibilityDisplayShouldReduceTransparency"));
        next=now+1;
    }
    return !solid;
#else
    return 1;
#endif
}
static void lens(float x,float y,float w,float h,int radius,int kind,Color color) {
    float rect[]={x,y,w,h};
    float optics[]={radius,kind,pointer_blocked ? -1000 : glass.pointer[0],pointer_blocked ? -1000 : glass.pointer[1]};
    SetShaderValue(glass.shader,glass.rect,rect,SHADER_UNIFORM_VEC4);
    SetShaderValue(glass.shader,glass.optics,optics,SHADER_UNIFORM_VEC4);
    Texture2D tex=kind ? glass.backdrop.texture : glass.pixel;
    BeginShaderMode(glass.shader);
    DrawTexturePro(tex,(Rectangle){0,0,tex.width,tex.height},(Rectangle){x,y,w,h},(Vector2){0},0,color);
    EndShaderMode();
}
// Render a low-frequency environment once, at quarter resolution. All
// translucent elements in a layer share it, including small buttons.
void eg_glass(int mode,float phase,float level,int covered,int transparency,int blur) {
    int w=GetScreenWidth(),h=GetScreenHeight();
    glass.enabled=mode && glass.ready && w>0 && h>0 && glass_accessible();
    // The adaptive backdrop is opaque and can stay visible without sampling
    // any window content when transparency is disabled.
    glass.illuminate=!covered && glass.ready && w>0 && h>0 && (glass.enabled || palette==5);
    if (!glass.enabled && !glass.illuminate) return;
    int tw=(w+3)/4,th=(h+3)/4;
    if (glass.backdrop.texture.width!=tw || glass.backdrop.texture.height!=th) {
        if (glass.backdrop.id) UnloadRenderTexture(glass.backdrop);
        glass.backdrop=LoadRenderTexture(tw,th);
        if (!IsRenderTextureValid(glass.backdrop)) { glass.enabled=glass.illuminate=0; return; }
        SetTextureFilter(glass.backdrop.texture,TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(glass.backdrop.texture,TEXTURE_WRAP_CLAMP);
    }
    glass.pointer[0]=mode>1 ? GetMouseX() : -1000;
    glass.pointer[1]=mode>1 ? GetMouseY() : -1000;
    Color accentColor=rgba(0xff4057ff),base=rgba(0x0a090bff);
    float scene[]={w,h,mode>1 ? phase : 0,mode>1 ? level : 0};
    float primary[4],secondary[4];
    scene_palette(primary,secondary);
    primary[3]=transparency*.02f;
    secondary[3]=blur*.02f;
    SetShaderValue(glass.shader,glass.primary,primary,SHADER_UNIFORM_VEC4);
    SetShaderValue(glass.shader,glass.secondary,secondary,SHADER_UNIFORM_VEC4);
    float tint[]={accentColor.r/255.f,accentColor.g/255.f,accentColor.b/255.f,palette==5 ? -1.f : (float)(base.g>127)};
    SetShaderValue(glass.shader,glass.scene,scene,SHADER_UNIFORM_VEC4);
    SetShaderValue(glass.shader,glass.tint,tint,SHADER_UNIFORM_VEC4);
    if (covered) return;
    BeginTextureMode(glass.backdrop);
    lens(0,0,tw,th,0,0,base);
    EndTextureMode();
}
static void glass_background(void) {
    if (!glass.illuminate) return;
    Texture2D tex=glass.backdrop.texture;
    DrawTexturePro(tex,(Rectangle){0,0,tex.width,-tex.height},
        (Rectangle){0,0,GetScreenWidth(),GetScreenHeight()},(Vector2){0},0,WHITE);
}
void eg_snapshot(void) {
    if (!glass.enabled) return;
    rlDrawRenderBatchActive();
    rlBindFramebuffer(0x8CA9,glass.backdrop.id); // GL_DRAW_FRAMEBUFFER
    rlBlitFramebuffer(0,0,GetRenderWidth(),GetRenderHeight(),0,0,
        glass.backdrop.texture.width,glass.backdrop.texture.height,0x4000);
    rlBindFramebuffer(0x8CA9,0);
}
void eg_box(int,int,int,int,int,uint32_t);
void eg_material(int x,int y,int w,int h,int radius,uint32_t color,int kind) {
    if (w<=0 || h<=0) return;
    if (!glass.enabled) { eg_box(x,y,w,h,radius,color); return; }
    lens(x,y,w,h,radius,kind,rgba(color));
}
