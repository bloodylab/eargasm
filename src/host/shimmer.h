// Vertex geometry comes from the same rounded-rectangle path as solid controls.
// No readback, per-row uniforms, temporary textures or content snapshots.
static struct {
    Shader shader;
    float phase;
    int location, moving, visible;
} skeleton;

static void shimmer_open(void) {
    skeleton.shader = LoadShader(NULL,"assets/shimmer.fs");
    skeleton.location = GetShaderLocation(skeleton.shader,"sweep");
}
static void shimmer_close(void) {
    release_shader(&skeleton.shader);
}
void eg_shimmer_frame(float phase) {
    skeleton.visible=0;
    skeleton.moving=phase>=0 && skeleton.location>=0;
    skeleton.phase=phase;
}
int eg_shimmer_moving(void) { return skeleton.visible && skeleton.moving; }
void eg_shimmer(int x,int y,int w,int h,int radius) {
    if (w<1 || h<1) return;
    Color ink=rgba(0xfff3ecff);
    ink.a=26;
    if (!skeleton.visible && skeleton.moving) {
        float sweep[]={(float)GetRenderWidth(),(float)GetRenderHeight(),fmodf(skeleton.phase,1.8f)/1.8f};
        SetShaderValue(skeleton.shader,skeleton.location,sweep,SHADER_UNIFORM_VEC3);
    }
    skeleton.visible=1;
    if (skeleton.moving) BeginShaderMode(skeleton.shader);
    DrawRectangleRounded((Rectangle){x,y,w,h},fminf(1,2.0f*radius/(w<h?w:h)),10,ink);
    if (skeleton.moving) EndShaderMode();
}
