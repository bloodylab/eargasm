// One persistent grid. Its far-to-near index order and back-face culling
// provide occlusion without changing the 2D compositor's depth buffer.
static struct {
    Mesh grid;
    Material material;
    int view,sea,history,detail,primary,secondary,lens;
    bool attempted;
} tide;

static void tide_close(void) {
    if (tide.grid.vaoId) UnloadMesh(tide.grid);
    if (tide.material.maps) UnloadMaterial(tide.material);
    memset(&tide,0,sizeof tide);
}

static bool tide_open(void) {
    if (tide.attempted) return tide.grid.vaoId!=0;
    tide.attempted=true;
    Shader shader=LoadShader("assets/tide.vs","assets/tide.fs");
    tide.view=shader.id ? GetShaderLocation(shader,"view") : -1;
    if (tide.view<0) {
        release_shader(&shader);
        return false;
    }
    tide.material=LoadMaterialDefault();
    tide.material.shader=shader;
    tide.sea=GetShaderLocation(shader,"sea");
    tide.history=GetShaderLocation(shader,"history[0]");
    tide.detail=GetShaderLocation(shader,"detail[0]");
    tide.primary=GetShaderLocation(shader,"primary");
    tide.secondary=GetShaderLocation(shader,"secondary");
    tide.lens=GetShaderLocation(shader,"lens");
    tide.grid=GenMeshPlane(1,1,232,144);
    return tide.grid.vaoId!=0;
}

static void tide_draw(int w,int h,float *geometry,float *primary,float *secondary,float travel,float gain,int layout) {
    const float s=geometry[2];
    float view[]={w,h,geometry[0]+s*.75f,geometry[1]+s*.5f};
    float sea[]={s,travel,gain,(float)(scene.elapsed*30.)};
    float lens[]={layout==4?.76f:1,layout==3?-.03f:.07f};
    Shader program=tide.material.shader;
    rlDrawRenderBatchActive();
    SetShaderValue(program,tide.view,view,SHADER_UNIFORM_VEC4);
    SetShaderValue(program,tide.sea,sea,SHADER_UNIFORM_VEC4);
    SetShaderValue(program,tide.primary,primary,SHADER_UNIFORM_VEC3);
    SetShaderValue(program,tide.secondary,secondary,SHADER_UNIFORM_VEC3);
    SetShaderValue(program,tide.lens,lens,SHADER_UNIFORM_VEC2);
    scene_history(program,tide.history);
    scene_detail(program,tide.detail);
    DrawMesh(tide.grid,tide.material,(Matrix){.m0=1,.m5=1,.m10=1,.m15=1});
}
