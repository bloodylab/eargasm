#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE
#elif defined(__linux__) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif
// Fixed-width C ABI for raylib resources. No pointers survive a borrow from Blood.
#include "raylib.h"
#include "accounts.h"
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
uint64_t eg_day(void) { return (uint64_t)time(NULL)/86400; }
// Resolve the next local occurrence using the timezone rules for that date.
double eg_until(int minute) {
    time_t now=time(NULL);
    struct tm local;
#ifdef _WIN32
    if (localtime_s(&local,&now)) return 0;
#else
    if (!localtime_r(&now,&local)) return 0;
#endif
    if (minute<=local.tm_hour*60+local.tm_min) ++local.tm_mday;
    local.tm_hour=minute/60;
    local.tm_min=minute%60;
    local.tm_sec=0;
    local.tm_isdst=-1;
    time_t end=mktime(&local);
    return end>now ? difftime(end,now) : 0;
}
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdatomic.h>
#ifndef _WIN32
#include "cli_install.h"
#include "update_path.h"
#endif
#ifdef _WIN32
__declspec(dllimport) void __stdcall Sleep(unsigned long ms);
void eg_wait(int ms) { Sleep(ms); }
#else
#include <time.h>
void eg_wait(int ms) { struct timespec delay = {ms/1000,(ms%1000)*1000000L}; nanosleep(&delay,NULL); }
#endif

static Font fonts[2];
static Texture2D icons, flag_atlas;
static bool flags_attempted;
#ifdef __APPLE__
#include <objc/message.h>
#include <objc/runtime.h>
static void dock_icon(void) {
    id (*get)(id,SEL)=(id (*)(id,SEL))objc_msgSend;
    id (*init)(id,SEL,id)=(id (*)(id,SEL,id))objc_msgSend;
    id (*str)(id,SEL,const char *)=(id (*)(id,SEL,const char *))objc_msgSend;
    id app=get((id)objc_getClass("NSApplication"),sel_registerName("sharedApplication"));
    id path=str((id)objc_getClass("NSString"),sel_registerName("stringWithUTF8String:"),"assets/eargasm.png");
    id img=get((id)objc_getClass("NSImage"),sel_registerName("alloc"));
    img=init(img,sel_registerName("initWithContentsOfFile:"),path);
    if (img) {
        ((void (*)(id,SEL,id))objc_msgSend)(app,sel_registerName("setApplicationIconImage:"),img);
        ((void (*)(id,SEL))objc_msgSend)(img,sel_registerName("release"));
    }
}
#endif
static Shader shader;
static int params, style;
static FilePathList dropped;
static char scratch[16384];
static const char *cstring(const char *p, size_t n) {
    if (!n || n >= sizeof scratch || memchr(p, 0, n)) return "";
    memcpy(scratch, p, n);
    scratch[n] = 0;
    return scratch;
}
static int palette;
static uint32_t accent=0xff4057ff;
static int brightness(uint32_t c) {
    return (int)(((c>>24)*299 + (c>>16&255)*587 + (c>>8&255)*114)/1000);
}
void eg_accent(uint32_t color) { accent=color; }
#include "artwork.h"
#include "video.h"
#include "palette.h"
void eg_album(const char *p,size_t n,int variant) {
    AlbumLight next=cached_light(cstring(p,n),variant);
    album_set(next,GetTime());
}
int eg_album_step(int motion) { return album_step(GetTime(),motion); }
void eg_theme(int mode,int save) {
    static int limit;
    palette=mode;
    if (limit!=save) { limit=save; SetTargetFPS(save ? 30 : 0); }
}
static Color rgba(uint32_t c) {
    if (palette==6 && (c==0xff4057ff || c==0xff93aeff || c==0xff6174ff)) {
        Color out = GetColor(accent);
        int light = brightness(accent);
        if (light < 148) {
            int k = 148 - light, span = 255 - light;
            out.r += (255-out.r)*k/span;
            out.g += (255-out.g)*k/span;
            out.b += (255-out.b)*k/span;
        }
        return out;
    }
    if (palette==6 && c==0xfffffeff) return (Color){24,15,20,255};
    if (palette==5 && album_ready) {
        Color ink=album_light.highlight;
        switch (c) {
            case 0xff4057ff: case 0xff6174ff: return ink;
            case 0xff93aeff: return album_mix(ink,WHITE,.24f);
            case 0xfffffeff: return (Color){20,14,20,255};
            case 0xff405732: ink.a=50; return ink;
            case 0x37151eff: case 0x30161eff: case 0x241318ff:
                return album_mix(GetColor(0x121115ff),ink,.16f);
            case 0x141215ff: case 0x191419ff: case 0x211c21ff:
            case 0x282328ff: case 0x2a252aff: case 0x3a2831ff:
                return album_mix(GetColor(c),album_light.dominant,.08f);
            case 0x0a090bff: return album_mix(GetColor(c),album_light.secondary,.045f);
        }
        if ((c>>8)==0x080308) {
            Color wash=album_mix(GetColor(c),album_light.dominant,.12f);
            wash.a=(unsigned char)c;
            return wash;
        }
    }
    if (palette==1) {
        switch(c) {
            case 0x0a090bff: c=0xfff8f6ff; break;
            case 0xfff3ecff: c=0x29121aff; break;
            case 0xb5a9aeff: case 0x91868eff: c=0x705461ff; break;
            case 0xff93aeff: case 0xff4057ff: c=0xb40036ff; break;
            case 0x141215ff: case 0x191419ff: case 0x211c21ff: c=0xffeaeaff; break;
            case 0x2a252aff: case 0x3a2831ff: c=0xe6bfc7ff; break;
            case 0x37151eff: case 0x30161eff: case 0x241318ff: c=0xffd6dfff; break;
            case 0x282328ff: case 0x1e1b1fff: case 0x332e34ff: case 0x41343aff: case 0x2b2429ff: c=0xf3dfe2ff; break;
        }
    } else if (palette>=2 && palette<=4) {
        static const uint32_t accents[]={0xff8a36ff,0xa88affff,0x24d3bdff};
        if (c==0xff4057ff || c==0xff93aeff || c==0xff6174ff) c=accents[palette-2];
    }
    return (Color){c >> 24, c >> 16, c >> 8, c};
}

static void scene_palette(float primary[3],float secondary[3]) {
    Color a=rgba(0xff4057ff),b=palette ? album_mix(a,WHITE,.38f) : GetColor(0xff7962ff);
    if (palette==5 && album_ready) { a=album_light.dominant; b=album_light.secondary; }
    primary[0]=a.r/255.f; primary[1]=a.g/255.f; primary[2]=a.b/255.f;
    secondary[0]=b.r/255.f; secondary[1]=b.g/255.f; secondary[2]=b.b/255.f;
}

extern void eg_menus(void *);
void eg_geometry(int x,int y,int w,int h) {
    if (w<840 || h<590 || w>16384 || h>16384) return;
    for (int i=0;i<GetMonitorCount();i++) {
        Vector2 start=GetMonitorPosition(i);
        if (x>=start.x && y>=start.y && x+200<=start.x+GetMonitorWidth(i) && y+100<=start.y+GetMonitorHeight(i)) {
            SetWindowSize(w,h);
            SetWindowPosition(x,y);
            return;
        }
    }
}
int eg_coordinate(int axis) {
    Vector2 origin=GetWindowPosition();
    return (int)(axis ? origin.y : origin.x);
}
#include "window.h"
void eg_window(int op) {
    if (op==32) SetWindowState(FLAG_WINDOW_HIDDEN);
    if (op==25) MinimizeWindow();
    if (op==26) { if (IsWindowMaximized()) RestoreWindow(); else MaximizeWindow(); }
}
// A drag begins only on unclaimed chrome. Global coordinates avoid
// feeding a moving window's changing local cursor coordinates back into it.
int eg_drag_frame(int allowed) {
    static int moving, resizing, dx, dy;
    int x=GetMouseX(),y=GetMouseY(),w=GetScreenWidth(),h=GetScreenHeight();
    if (!IsMouseButtonDown(0) || !IsWindowFocused() || eg_fullscreen()) {
        moving=resizing=0;
        return 0;
    }
    int pressed=IsMouseButtonPressed(0);
    if (!moving && !resizing && !pressed) return 0;
    Vector2 pos=GetWindowPosition();
    int sx=(int)pos.x+x, sy=(int)pos.y+y;
#ifdef __APPLE__
    if (pressed && allowed) {
        id (*get)(id,SEL)=(id (*)(id,SEL))objc_msgSend;
        id app=get((id)objc_getClass("NSApplication"),sel_registerName("sharedApplication"));
        id event=get(app,sel_registerName("currentEvent"));
        long type=((long(*)(id,SEL))objc_msgSend)(event,sel_registerName("type"));
        if ((type==1 || type==6) && get(event,sel_registerName("window"))==(id)GetWindowHandle()) {
            moving=resizing=0;
            ((void(*)(id,SEL,id))objc_msgSend)((id)GetWindowHandle(),sel_registerName("performWindowDragWithEvent:"),event);
            return 1;
        }
    }
    typedef struct { double x, y; } Point;
    Point cursor=((Point(*)(id,SEL))objc_msgSend)((id)objc_getClass("NSEvent"),sel_registerName("mouseLocation"));
    sx=(int)cursor.x; sy=-(int)cursor.y;
#endif
    if (pressed) {
        resizing=0;
#ifndef __APPLE__
        resizing=x>w-12 && y>h-12 && !IsWindowMaximized();
#else
        (void)w; (void)h;
#endif
        moving=allowed && !resizing;
        dx=sx-(int)pos.x; dy=sy-(int)pos.y;
    }
    if (moving && ((int)pos.x!=sx-dx || (int)pos.y!=sy-dy)) SetWindowPosition(sx-dx,sy-dy);
    if (resizing && x>0 && y>0) SetWindowSize(x+5,y+5);
    return moving || resizing;
}
// Keep the stdout stream reserved for machine-readable diagnostics.
#ifdef _WIN32
__declspec(dllimport) void __stdcall OutputDebugStringA(const char *);
#endif
static void log_diagnostic(int level, const char *format, va_list args) {
    (void)level;
#ifdef _WIN32
    // A GUI process may have no console. Do not pass CRT-owned stream
    // objects across the different runtime libraries in a cross-build.
    char message[1024] = {0};
    if (vsnprintf(message,sizeof message,format,args) < 0) return;
    message[sizeof message-1]=0;
    OutputDebugStringA(message);
#else
    vfprintf(stderr,format,args);
    fputc('\n',stderr);
#endif
}
#ifdef __APPLE__
#include "rlgl.h"
// Rotate streaming buffers so a shader change does not wait on the previous draw.
static rlRenderBatch streaming;
extern void eg_resize_monitor(void *);
extern void eg_resize_apply(void *);
#endif
int eg_open(void) {
    SetTraceLogCallback(log_diagnostic);
    SetTraceLogLevel(LOG_WARNING);
    unsigned flags=FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIGHDPI | FLAG_WINDOW_ALWAYS_RUN;
#ifndef __APPLE__
    flags |= FLAG_VSYNC_HINT | FLAG_WINDOW_UNDECORATED;
#endif
    SetConfigFlags(flags);
    InitWindow(1240, 792, "Eargasm");
    if (!IsWindowReady()) return 0;
    eg_menus(GetWindowHandle());
    SetWindowMinSize(840, 590);
#ifdef __APPLE__
    streaming=rlLoadRenderBatch(16,1024);
    rlSetRenderBatchActive(&streaming);
    eg_resize_monitor(GetWindowHandle());
#endif
    SetExitKey(KEY_NULL);
    SetTargetFPS(0);
    return 1;
}
#include "controls.h"
// A failed raylib shader can still own a table of uniform locations.
static void release_shader(Shader *program) {
    if (program->id || program->locs) UnloadShader(*program);
    *program=(Shader){0};
}

#include "glass.h"
#include "feedback.h"
#include "audio/spectrum.h"
#include "progress.h"
#include "shimmer.h"
#include "calibration.h"
#include "audio/equalizer.h"
#include "eq_plot.h"
int eg_assets(bool prefer_bundle) {
#ifdef __APPLE__
    // CLI arguments have already been resolved against the caller's directory.
    // A folder named assets there must not shadow the installed app's shaders.
    if (prefer_bundle) {
        const char *dir=GetApplicationDirectory();
        if (strstr(dir,".app/Contents/MacOS") &&
            (chdir(dir) || chdir("../Resources"))) return 0;
    }
#else
    if (prefer_bundle) {
        const char *dir=GetApplicationDirectory();
        if (dir && *dir && FileExists(TextFormat("%sassets/body.ttf",dir)) &&
            ChangeDirectory(dir)!=0) return 0;
    }
#endif
    if (!FileExists("assets/body.ttf")) {
        ChangeDirectory(GetApplicationDirectory());
        if (!FileExists("assets/body.ttf")) ChangeDirectory("../Resources");
    }
    if (!FileExists("assets/body.ttf") || !FileExists("assets/liquid.fs")) return 0;
#ifndef __APPLE__
    Image logo=LoadImage("assets/eargasm.png");
    if (logo.data) {
        SetWindowIcon(logo);
        UnloadImage(logo);
    }
#else
    if (!strstr(GetApplicationDirectory(),".app/Contents/MacOS")) dock_icon();
#endif
    icons = control_atlas("assets/icons.png");
    SetTextureFilter(icons, TEXTURE_FILTER_BILINEAR);
    glass_open();
    feedback_open();
    progress_open();
    shimmer_open();
    shader = LoadShader(NULL, "assets/liquid.fs");
    params = GetShaderLocation(shader, "params");
    style = GetShaderLocation(shader, "style");
    return params >= 0 && style >= 0 && icons.id != 0;
}
static int oldw, oldh;
void eg_compact(int yes) {
    if (yes < 0 || yes > 4) return;
    if (yes) {
        if (!oldw) { oldw = GetScreenWidth(); oldh = GetScreenHeight(); }
        const int widths[]={510,360,360,510}, heights[]={126,474,390,258};
        SetWindowMinSize(widths[yes-1],heights[yes-1]);
        SetWindowSize(widths[yes-1],heights[yes-1]);
        SetWindowState(FLAG_WINDOW_TOPMOST);
#ifdef __APPLE__
        // GLFW resets both size limits, so lock only after its size changes.
        eg_mac_compact(GetWindowHandle(),widths[yes-1],heights[yes-1]);
#else
        ClearWindowState(FLAG_WINDOW_RESIZABLE);
#endif
    } else if (oldw) {
#ifdef __APPLE__
        eg_mac_compact(GetWindowHandle(),0,0);
#else
        SetWindowState(FLAG_WINDOW_RESIZABLE);
#endif
        ClearWindowState(FLAG_WINDOW_TOPMOST);
        SetWindowSize(oldw, oldh);
        SetWindowMinSize(840, 590);
        oldw = oldh = 0;
    }
}
#ifdef __APPLE__
static int drawn_width, drawn_height;
#endif
void eg_begin(int header) {
#ifdef __APPLE__
    extern void eg_window_buttons(void *,int,int);
    drawn_width=GetScreenWidth();
    drawn_height=GetScreenHeight();
    eg_window_buttons(GetWindowHandle(),drawn_width<1050,header);
#else
    (void)header;
#endif
    art_begin_frame();
    BeginDrawing();
    ClearBackground(rgba(0x0a090bff));
    glass_background();
}
void eg_box(int x,int y,int w,int h,int radius,uint32_t color) {
    if (w < 1 || h < 1) return;
    if (!radius) DrawRectangle(x,y,w,h,rgba(color));
    else DrawRectangleRounded((Rectangle){x,y,w,h}, fminf(1,2.0f*radius/(w<h?w:h)), 10, rgba(color));
}
static Shader picker;
static bool picker_attempted;
static int picker_bounds = -1, picker_display = -1;
int eg_picker(int x,int y,int w,int h,float hue) {
    if (w < 2 || h < 2) return 0;
    int width = GetScreenWidth(), height = GetScreenHeight(), render_width = GetRenderWidth();
    if (width <= 0 || height <= 0 || render_width <= 0) return 0;
    if (!picker_attempted) {
        picker_attempted = true;
        picker = LoadShader(NULL,"assets/picker.fs");
        if (!picker.id) return 0;
        picker_bounds = GetShaderLocation(picker,"bounds");
        picker_display = GetShaderLocation(picker,"display");
    }
    if (picker_bounds < 0 || picker_display < 0) return 0;
    float bounds[] = {x,y,w,h};
    float display[] = {(float)render_width/width,height,hue};
    SetShaderValue(picker,picker_bounds,bounds,SHADER_UNIFORM_VEC4);
    SetShaderValue(picker,picker_display,display,SHADER_UNIFORM_VEC3);
    BeginShaderMode(picker);
    DrawRectangleRounded((Rectangle){x,y,w,h},fminf(1,24.0f/h),14,WHITE);
    EndShaderMode();
    return 1;
}
int eg_flag(int index,int x,int y) {
    if (index < 0 || index >= 259) return 0;
    if (!flags_attempted) {
        flags_attempted = true;
        flag_atlas = LoadTexture("assets/flags.png");
        if (flag_atlas.id) SetTextureFilter(flag_atlas,TEXTURE_FILTER_BILINEAR);
    }
    if (!flag_atlas.id || flag_atlas.width != 768 || flag_atlas.height != 680) return 0;
    Rectangle cell = {(index % 16)*48,(index / 16)*40,48,40};
    DrawTexturePro(flag_atlas,cell,(Rectangle){x,y,24,20},(Vector2){0},0,WHITE);
    return 1;
}
void eg_icon(int id,int x,int y,int size,uint32_t color) {
    if (id < 0 || id >= icons.width/64) return;
    control_symbol(id,x+size*0.5f,y+size*0.5f,size,rgba(color));
}
static int needs_shaping(const char *s,size_t n) {
    for (size_t i=0;i<n;i++) if ((unsigned char)s[i]>=0xC4) return 1;
    return 0;
}
void eg_system_text(const char *p,size_t n,int x,int cy,int px,int bold,uint32_t color,int width) {
    if (!n || width<=0) return;
    eg_caption(p,n,-1,x,cy-px,width,px*2,px,bold,0,color);
}
int eg_measure(const char *p,size_t n,int px) {
    if (n<sizeof scratch && px>=1 && px<=100) {
        int scale=text_density();
        int w=eg_raster(p,(int)n,px*scale,1,4096,(px*scale*3+1)/2,NULL);
        if (w>0) return (w+scale-1)/scale;
    }
    fallback_fonts();
    return (int)MeasureTextEx(fonts[1],cstring(p,n),px*1.28f,0).x;
}
#include "headline.h"
void eg_label(const char *p,size_t n,int x,int y,int px,int bold,uint32_t color,int width) {
    if (!n || width <= 0) return;
    const char *s = cstring(p,n);
    Label *label=system_label(s,n,px,bold,width);
    if (label) {
        draw_label(label,x,y-px*.10f,rgba(color));
        return;
    }
    fallback_fonts();
    Font f = fonts[bold != 0];
    float sz = px * 1.28f;
    float spacing = px > 30 ? -1.5f : 0;
    float density = 1;
    int large = bold && px > 30 && *s && !needs_shaping(s,n);
    if (large) {
        int screen = GetScreenWidth();
        if (screen > 0) density = fmaxf(1, fminf(4, (float)GetRenderWidth()/screen));
        f = headline_font(s,(int)roundf(sz*density));
        large = headline.texture.id != 0 && f.texture.id == headline.texture.id;
        if (large) sz = f.baseSize/density;
    }
    if (MeasureTextEx(f,s,sz,spacing).x > width) {
        float used = 0;
        int i = 0;
        while (s[i]) {
            int bytes;
            int cp = GetCodepointNext(s+i,&bytes);
            int k = GetGlyphIndex(f,cp);
            used += f.glyphs[k].advanceX * sz/f.baseSize + spacing;
            if (used > width-px || s[i] == '\n') break;
            i += bytes;
        }
        if (i > (int)sizeof scratch - 4) return;
        memcpy(scratch+i,"...",4);
    }
    if (large) draw_headline(f,s,x,y-px*0.14f,density,rgba(color));
    else DrawTextEx(f,s,(Vector2){x,y-px*0.14f},sz,spacing,rgba(color));
}
void eg_art(int x,int y,int w,int h,int variant,float time,float level,float radius) {
    if (w <= 0 || h <= 0) return;
    float a[] = {(float)w,(float)h,time,level};
    float b[] = {(float)variant,radius};
    SetShaderValue(shader,params,a,SHADER_UNIFORM_VEC4);
    SetShaderValue(shader,style,b,SHADER_UNIFORM_VEC2);
    BeginShaderMode(shader);
    // raylib shapes use an atlas subrect. A full-range UV quad keeps shader coordinates local.
    static Texture2D white;
    if (!white.id) {
        Image i = GenImageColor(1,1,WHITE);
        white = LoadTextureFromImage(i);
        UnloadImage(i);
    }
    DrawTexturePro(white,(Rectangle){0,0,1,1},(Rectangle){x,y,w,h},(Vector2){0},0,WHITE);
    EndShaderMode();
}

int eg_cover(const char *p,size_t n,int x,int y,int size) {
    if (!n || n >= ART_PATH_CAP) return 0;
    Texture2D tex=art_texture(cstring(p,n));
    if (!tex.id) return 0;
    DrawTextureEx(tex,(Vector2){x,y},0,(float)size/tex.width,WHITE);
    return 1;
}
#include "motion.h"
#include "record.h"
void eg_link(const char *p,size_t n) {
    const char *url=cstring(p,n);
    if (!strncmp(url,"https://",8) && strspn(url,"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-._~:/?=%")==n) OpenURL(url);
}
void eg_shot(const char *p, size_t n) {
    Image im = LoadImageFromScreen();
    ExportImage(im,cstring(p,n));
    UnloadImage(im);
}
int eg_drops(void) {
    if (dropped.paths) UnloadDroppedFiles(dropped);
    dropped=(FilePathList){0};
    if (IsFileDropped()) dropped=LoadDroppedFiles();
    return dropped.count;
}
size_t eg_input(int i,char *out,size_t cap) {
    if (i == -1) {
        size_t used=0;
        for (int c; (c=GetCharPressed()) > 0;) {
            int size;
            const char *utf = CodepointToUTF8(c,&size);
            if (used+size<=cap) { memcpy(out+used,utf,size); used+=size; }
        }
        return used;
    }
    const char *src = i == -2 ? GetClipboardText() :
        (i>=0 && (unsigned)i<dropped.count ? dropped.paths[i] : NULL);
    if (!src || strlen(src)>cap) return 0;
    size_t n = strlen(src);
    memcpy(out,src,n);
    return n;
}
void eg_copy(const char *p,size_t n) { SetClipboardText(cstring(p,n)); }

#include "audio/pcm.h"
static Mixer mix;
// The real-time callback never allocates, locks or enters the Blood runtime.
static _Atomic int preset, meter, close_gate, silent;
static _Atomic int probe, largest_step, probe_peak;
// Offline device test. Measure the actual post-effect samples, then silence
// the output. Do not retain or export a user's audio.
int eg_probe(int op) {
    if (op == 1) {
        atomic_store(&largest_step,0);
        atomic_store(&probe_peak,0);
        atomic_store(&probe,1);
    }
    if (op == 2) return atomic_load(&probe_peak);
    return atomic_load(&largest_step);
}
// The audio thread owns filter history. Changes are published as one
// packed snapshot so an update cannot mix gain and tone from different frames.
static atomic_uint tone, flush;
void eg_tone(int bass,int treble,int room,int db) {
    atomic_store(&tone,(unsigned)(bass+6) | ((unsigned)(treble+6)<<4) |
        ((unsigned)room<<8) | ((unsigned)(db+30)<<10) | (1u<<16));
}
static void process(void *buffer,unsigned frames) {
    mix_pcm(&mix,buffer,frames);
    calibrate(buffer,frames);
    static float low[2], high[2], last[2], gain, smooth_level=1;
    float *pcm=buffer, peak=0;
    int fx=atomic_load(&preset);
    int measure=atomic_load(&probe), closing=atomic_load(&close_gate);
    static float delay[8192][2], air[2];
    static unsigned head, filled, seen;
    unsigned config=atomic_load(&tone), epoch=atomic_load(&flush);
    int room=(config>>8)&3;
    float bass=config ? powf(10,((int)(config&15)-6)/20.f)-1 : 0;
    float treble=config ? powf(10,((int)((config>>4)&15)-6)/20.f)-1 : 0;
    float level=config ? powf(10,((int)((config>>10)&63)-30)/20.f) : 1;
    int reset=epoch!=seen;
    equalize(buffer,frames,mix.rate,reset);
    if (reset) {
        seen=epoch;
        smooth_level=level;
        filled=0;
        for (int j=0;j<2;j++) low[j]=high[j]=air[j]=0;
    }
    float step=0;
    for (unsigned i=0;i<frames;i++,pcm+=2) {
        // About 8 ms at 48 kHz. The cubic has zero slope at both ends.
        gain=fmaxf(0,fminf(1,gain+(closing ? -1.f : 1.f)/384));
        smooth_level+=(level-smooth_level)*.002f;
        float envelope=gain*gain*(3-2*gain);
        float mid=(pcm[0]+pcm[1])*0.5f;
        for (int j=0;j<2;j++) {
            float x=pcm[j];
            low[j]+=0.023f*(x-low[j]);
            high[j]+=0.45f*(x-high[j]);
            if (fx==1) x+=0.7f*low[j];
            if (fx==2) x+=0.5f*(x-high[j]);
            if (fx==3) x-=0.82f*mid;
            if (fx==4) x=0.66f*x+0.34f*mid;
            x=smooth_level*(x+low[j]*bass+(pcm[j]-high[j])*treble);
            if (room) {
                unsigned tap=room*1031+317*j;
                float tail=filled>=tap ? delay[(head-tap)&8191][1-j] : 0;
                air[j]+=.28f*(tail-air[j]);
                delay[head][j]=x+air[j]*(.24f+.13f*room);
                x+=air[j]*(.07f+.05f*room);
            }
            pcm[j]=envelope*fmaxf(-1,fminf(1,x));
            peak=fmaxf(peak,fabsf(pcm[j]));
            if (measure) {
                step=fmaxf(step,fabsf(last[j]-pcm[j]));
                last[j]=pcm[j];
                pcm[j]=0;
            }
        }
        head=(head+1)&8191;
        if (!room) filled=0;
        else if (filled<8192) ++filled;
    }
    if (measure) {
        if (step*1000000>atomic_load(&largest_step)) atomic_store(&largest_step,(int)(step*1000000));
        if (peak*1000>atomic_load(&probe_peak)) atomic_store(&probe_peak,(int)(peak*1000));
    }
    spectrum_process(buffer,frames,mix.rate,reset,measure || mix.volume<=0 || gain==0);
    atomic_store(&meter,(int)(peak*1000));
    if (closing && gain==0) atomic_store(&silent,1);
}
static void fade_out(void) {
    atomic_store(&silent,0);
    atomic_store(&close_gate,1);
    // Never wait indefinitely for a disconnected device.
    for (int i=0; i<55 && !atomic_load(&silent); i++) eg_wait(1);
}
#include "audio/transport.h"
void eg_close(void) {
#ifdef __APPLE__
    eg_resize_monitor(NULL);
    rlSetRenderBatchActive(NULL);
    rlUnloadRenderBatch(streaming);
#endif
    video_shutdown();
    eg_close_audio();
    for (int i=0;i<LABEL_COUNT;i++) release_label(&labels[i]);
    if (dropped.paths) UnloadDroppedFiles(dropped);
    motion_close();
    record_close();
    art_close();
    progress_close();
    feedback_close();
    glass_close();
    shimmer_close();
    release_shader(&picker);
    picker_attempted = false;
    picker_bounds = picker_display = -1;
    release_shader(&shader);
    UnloadTexture(icons);
    if (flag_atlas.id) UnloadTexture(flag_atlas);
    flag_atlas = (Texture2D){0};
    flags_attempted = false;
    if (headline.texture.id) UnloadFont(headline);
    headline=(Font){0};
    if (headline_data) UnloadFileData(headline_data);
    headline_data=NULL;
    for (int i=0;i<2;i++) if (fonts[i].texture.id) UnloadFont(fonts[i]);
    CloseWindow();
}
#ifdef __APPLE__
#include <objc/message.h>
#include <objc/runtime.h>
#endif
extern void glfwWaitEventsTimeout(double timeout);
int eg_hidden(void) {
    if (IsWindowMinimized() || IsWindowHidden()) return 1;
#ifdef __APPLE__
    id window = (id)GetWindowHandle();
    if (window) {
        unsigned long (*send)(id,SEL) = (unsigned long (*)(id, SEL))objc_msgSend;
        // AppKit can resize an occluded window before it becomes visible.
        // Submit one layout at the new size so the first exposed frame
        // does not stretch the old sidebar and native button positions.
        if (drawn_width!=GetScreenWidth() || drawn_height!=GetScreenHeight()) return 0;
        return !(send(window,sel_registerName("occlusionState")) & 2);
    }
#endif
    return 0;
}
void eg_idle(double seconds) {
    glfwWaitEventsTimeout(seconds);
}
int eg_activity(void) {
    int keys=read_presses();
#ifdef __APPLE__
    eg_resize_apply(GetWindowHandle());
    if (eg_mac_layout_changed()) return 1;
#endif
    static int x, y, w, h, focused;
    int mx=GetMouseX(), my=GetMouseY(), width=GetScreenWidth(), height=GetScreenHeight();
    int focus=IsWindowFocused();
    int changed=mx!=x || my!=y || width!=w || height!=h || focus!=focused;
    x=mx; y=my; w=width; h=height; focused=focus;
    return changed || keys || IsMouseButtonDown(0) ||
        IsMouseButtonReleased(0) || IsMouseButtonPressed(1) ||
        GetMouseWheelMove()!=0 || IsFileDropped();
}
void eg_frame(const char *p,size_t n,int halo) {
    Image im=LoadImageFromScreen();
    float sx=(float)im.width/GetScreenWidth(), sy=(float)im.height/GetScreenHeight();
    // The fixed 1240 × 792 QA window centers the ring at (620,347).
    if (halo) {
        ImageCrop(&im,(Rectangle){306*sx,33*sy,628*sx,628*sy});
        ImageResize(&im,628,628);
    } else {
        ImageCrop(&im,(Rectangle){220*sx,78*sy,712*sx,258*sy});
        ImageResize(&im,712,258);
    }
    ExportImage(im,cstring(p,n));
    UnloadImage(im);
}
void eg_show(void) {
    if (IsWindowHidden()) ClearWindowState(FLAG_WINDOW_HIDDEN);
    if (IsWindowMinimized()) RestoreWindow();
    SetWindowFocused();
}
#ifdef __APPLE__
#include <mach/mach_time.h>
#endif
void eg_present(void) {
    EndDrawing();
#ifdef __APPLE__
    // On ProMotion, the OpenGL swap interval can alternate between short
    // and long frames. Pace submissions against an absolute host deadline.
    static uint64_t deadline, interval;
    static int monitor = -1;
    int index=GetCurrentMonitor();
    if (monitor!=index) {
        monitor=index;
        id window=(id)GetWindowHandle();
        id (*get)(id,SEL)=(id (*)(id,SEL))objc_msgSend;
        long (*rate)(id,SEL)=(long (*)(id,SEL))objc_msgSend;
        id screen=get(window,sel_registerName("screen"));
        long hz=rate(screen,sel_registerName("maximumFramesPerSecond"));
        if (hz<30 || hz>60) hz=60;
        mach_timebase_info_data_t info;
        mach_timebase_info(&info);
        interval=(1000000000ULL*info.denom)/(info.numer*hz);
    }
    uint64_t now=mach_absolute_time();
    if (deadline+interval<=now) deadline=now;
    else mach_wait_until(deadline);
    deadline+=interval;
#endif
}
