#include "tide.h"
// Album art uses the existing LRU. A generated sleeve is rendered once on
// demand and sampled by both the jacket and the record label.
static struct {
    Shader shader;
    RenderTexture2D sleeve;
    int geometry, environment, resonance, variant, low, high, preview;
    float still;
    int history, detail, primary, secondary, optics, setting, picture;
    float gain, speed, phase, previous;
    double distance, last_distance;
    int light, layout, motion;
    bool attempted;
    Texture2D backdrop;
    char cached[ART_PATH_CAP];
    char path[ART_PATH_CAP];
} record_stage;

static void record_close(void) {
    tide_close();
    if (record_stage.backdrop.id) UnloadTexture(record_stage.backdrop);
    if (record_stage.sleeve.id) UnloadRenderTexture(record_stage.sleeve);
    release_shader(&record_stage.shader);
    memset(&record_stage,0,sizeof record_stage);
}

// Cover textures are square. Keep the original aspect ratio of a stage
// picture in one bounded texture, including a negative cache for missing files.
static Texture2D backdrop_texture(void) {
    if (!strcmp(record_stage.path,record_stage.cached)) return record_stage.backdrop;
    if (record_stage.backdrop.id) UnloadTexture(record_stage.backdrop);
    record_stage.backdrop=(Texture2D){0};
    strcpy(record_stage.cached,record_stage.path);
    if (!record_stage.path[0]) return record_stage.backdrop;
    Image image=art_load_static_image(record_stage.path);
    if (!image.data) return record_stage.backdrop;
    int side=image.width>image.height ? image.width : image.height;
    if (side>2560) {
        float s=2560.f/side;
        ImageResize(&image,(int)fmaxf(1,s*image.width),(int)fmaxf(1,s*image.height));
    }
    record_stage.backdrop=LoadTextureFromImage(image);
    UnloadImage(image);
    if (record_stage.backdrop.id) {
        SetTextureFilter(record_stage.backdrop,TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(record_stage.backdrop,TEXTURE_WRAP_CLAMP);
    }
    return record_stage.backdrop;
}

void eg_atmosphere(const char *p,size_t n,int light,int layout,float gain,float speed,int motion) {
    record_stage.light=light;
    record_stage.layout=layout;
    record_stage.gain=motion?gain:0;
    record_stage.speed=speed;
    record_stage.motion=motion;
    if (light!=3 || !n || n>=ART_PATH_CAP) n=0;
    if (n) memcpy(record_stage.path,p,n);
    record_stage.path[n]=0;
    double advance=scene.distance-record_stage.last_distance;
    record_stage.last_distance=scene.distance;
    if (!motion || advance<0.) record_stage.distance=0.;
    else if (advance<.1) {
        // All longitudinal frequencies in the mesh are multiples of 0.1.
        record_stage.distance=fmod(record_stage.distance+speed*advance,62.83185307179586);
    }
    float delta=response.phase-record_stage.previous;
    record_stage.previous=response.phase;
    if (delta<-3.14f) delta+=6.283185307f;
    if (!motion) record_stage.phase=0;
    else if (delta>0 && delta<1) record_stage.phase+=speed*delta;
}

int eg_record(const char *p,size_t n,int variant,float still,int x,int y,int size,float spin,float strength,int mode,int tile_w,int tile_h) {
    int w=GetScreenWidth(),h=GetScreenHeight();
    if (size<=0 || w<=0 || h<=0) return 0;
    if (!record_stage.attempted) {
        record_stage.attempted=true;
        record_stage.shader=LoadShader(NULL,"assets/record.fs");
        if (!record_stage.shader.id) return 0;
        record_stage.geometry=GetShaderLocation(record_stage.shader,"geometry");
        record_stage.environment=GetShaderLocation(record_stage.shader,"environment");
        record_stage.resonance=GetShaderLocation(record_stage.shader,"resonance");
        record_stage.low=GetShaderLocation(record_stage.shader,"lowBands");
        record_stage.high=GetShaderLocation(record_stage.shader,"highBands");
        record_stage.preview=GetShaderLocation(record_stage.shader,"preview");
        record_stage.history=GetShaderLocation(record_stage.shader,"history[0]");
        record_stage.detail=GetShaderLocation(record_stage.shader,"detail[0]");
        record_stage.primary=GetShaderLocation(record_stage.shader,"primary");
        record_stage.secondary=GetShaderLocation(record_stage.shader,"secondary");
        record_stage.optics=GetShaderLocation(record_stage.shader,"optics");
        record_stage.setting=GetShaderLocation(record_stage.shader,"setting");
        record_stage.picture=GetShaderLocation(record_stage.shader,"picture");
        record_stage.variant=-1;
    }
    if (!record_stage.shader.id || record_stage.geometry<0 || record_stage.environment<0) return 0;
    Texture2D cover={0};
    if (n && n<ART_PATH_CAP) cover=art_texture(cstring(p,n));
    int generated=!cover.id;
    if (generated) {
        if (!record_stage.sleeve.id) {
            record_stage.sleeve=LoadRenderTexture(768,768);
            if (!IsRenderTextureValid(record_stage.sleeve)) return 0;
            SetTextureFilter(record_stage.sleeve.texture,TEXTURE_FILTER_BILINEAR);
        }
        if (record_stage.variant!=variant || record_stage.still!=still) {
            BeginTextureMode(record_stage.sleeve);
            ClearBackground(BLACK);
            eg_art(0,0,768,768,variant,still,0,0);
            EndTextureMode();
            record_stage.variant=variant;
            record_stage.still=still;
        }
        cover=record_stage.sleeve.texture;
    }
    int tile=tile_w>0 && tile_h>0;
    if (tile) { w=tile_w; h=tile_h; }
    float geometry[]={tile ? (w-1.5f*size)*.5f : x,tile ? (h-size)*.5f : y,size,spin};
    if (!tile) motion_geometry(geometry);
    float environment[]={w,h,strength,generated};
    float clock=mode==4 ? (float)record_stage.distance : record_stage.phase;
    float resonance[]={mode,clock,response.drive*record_stage.gain};
    Shader program=record_stage.shader;
    SetShaderValue(program,record_stage.geometry,geometry,SHADER_UNIFORM_VEC4);
    SetShaderValue(program,record_stage.environment,environment,SHADER_UNIFORM_VEC4);
    SetShaderValue(program,record_stage.resonance,resonance,SHADER_UNIFORM_VEC3);
    bool landscape=mode==4 && !tile && record_stage.layout!=1 && record_stage.layout!=2 && tide_open();
    float preview=landscape ? -1.f : (float)tile;
    SetShaderValue(program,record_stage.preview,&preview,SHADER_UNIFORM_FLOAT);
    visual_uniforms(program,record_stage.low,record_stage.high);
    scene_history(program,record_stage.history);
    scene_detail(program,record_stage.detail);
    float primary[3],secondary[3];
    scene_palette(primary,secondary);
    SetShaderValue(program,record_stage.primary,primary,SHADER_UNIFORM_VEC3);
    SetShaderValue(program,record_stage.secondary,secondary,SHADER_UNIFORM_VEC3);
    Texture2D picture={0};
    if (!tile) picture=backdrop_texture();
    float optics[]={tile?0:record_stage.light,record_stage.layout,record_stage.gain,tile?0:scene_quality()};
    float setting[]={picture.id?(float)picture.width/picture.height:0,(float)(scene.elapsed*30.)};
    SetShaderValue(program,record_stage.optics,optics,SHADER_UNIFORM_VEC4);
    SetShaderValue(program,record_stage.setting,setting,SHADER_UNIFORM_VEC2);
    BeginShaderMode(program);
    if (picture.id) SetShaderValueTexture(program,record_stage.picture,picture);
    DrawTexturePro(cover,(Rectangle){0,0,cover.width,cover.height},(Rectangle){tile ? x : 0,tile ? y : 0,w,h},(Vector2){0},0,WHITE);
    EndShaderMode();
    if (landscape) tide_draw(w,h,geometry,primary,secondary,clock,record_stage.gain,record_stage.layout);
    return 1;
}
