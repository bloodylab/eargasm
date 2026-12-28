// Include after artwork.h. Only the UI thread touches raylib. The worker
// owns libmpv, including initialization, synchronous commands and teardown.
#ifndef EARGASM_VIDEO_H
#define EARGASM_VIDEO_H
#include <stdatomic.h>
#include <math.h>
#include <sys/stat.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#ifdef _WIN32
__declspec(dllimport) int __stdcall MultiByteToWideChar(unsigned int,unsigned long,const char *,int,wchar_t *,int);
__declspec(dllimport) int __stdcall CloseHandle(void *);
__declspec(dllimport) void *__stdcall LoadLibraryExW(const wchar_t *,void *,unsigned long);
__declspec(dllimport) void *__stdcall GetProcAddress(void *,const char *);
__declspec(dllimport) void *__stdcall CreateThread(void *,size_t,unsigned long (__stdcall *)(void *),void *,unsigned long,unsigned long *);
__declspec(dllimport) unsigned long __stdcall WaitForSingleObject(void *,unsigned long);
__declspec(dllimport) unsigned int __stdcall GetDriveTypeW(const wchar_t *);
static void *video_thread;
#else
#include <dlfcn.h>
#include <pthread.h>
static pthread_t video_thread;
#endif

// Stable libmpv client API 2 and render API software parameters.
typedef struct { int type; void *data; } VideoParam;
typedef struct { int id,error; uint64_t reply; void *data; } VideoEvent;
typedef struct {
    unsigned long (*client_api_version)(void);
    void *(*create)(void);
    int (*set_option_string)(void *,const char *,const char *);
    int (*initialize)(void *);
    int (*command)(void *,const char **);
    int (*set_property)(void *,const char *,int,void *);
    int (*get_property)(void *,const char *,int,void *);
    VideoEvent *(*wait_event)(void *,double);
    int (*render_context_create)(void **,void *,VideoParam *);
    uint64_t (*render_context_update)(void *);
    int (*render_context_render)(void *,VideoParam *);
    void (*render_context_free)(void *);
    void (*terminate_destroy)(void *);
} VideoAPI;
static VideoAPI video_api;

static int video_load(void) {
    static int attempted,ok;
    if (attempted) return ok;
    attempted=1;
#ifdef _WIN32
    // LOAD_LIBRARY_SEARCH_APPLICATION_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32
    void *module=LoadLibraryExW(L"libmpv-2.dll",NULL,0xa00);
#define VIDEO_SYMBOL(name) GetProcAddress(module,name)
#else
    const char *paths[]={
#ifdef VIDEO_TEST_LIBRARY
        VIDEO_TEST_LIBRARY,
#elif defined(__APPLE__)
        "/opt/homebrew/lib/libmpv.2.dylib","/usr/local/lib/libmpv.2.dylib",
#else
        "/usr/lib/x86_64-linux-gnu/libmpv.so.2","/usr/lib/aarch64-linux-gnu/libmpv.so.2",
        "/usr/lib64/libmpv.so.2","/usr/lib/libmpv.so.2","/usr/local/lib/libmpv.so.2",
#endif
        NULL};
    void *module=NULL;
    for (int i=0;paths[i] && !module;i++) module=dlopen(paths[i],RTLD_NOW|RTLD_LOCAL);
#define VIDEO_SYMBOL(name) dlsym(module,name)
#endif
    if (!module) return 0;
#define VIDEO_BIND(field) if (!(video_api.field=VIDEO_SYMBOL("mpv_" #field))) return 0
    VIDEO_BIND(client_api_version);
    if ((video_api.client_api_version()>>16)!=2) return 0;
    VIDEO_BIND(create);
    VIDEO_BIND(set_option_string);
    VIDEO_BIND(initialize);
    VIDEO_BIND(command);
    VIDEO_BIND(set_property);
    VIDEO_BIND(get_property);
    VIDEO_BIND(wait_event);
    VIDEO_BIND(render_context_create);
    VIDEO_BIND(render_context_update);
    VIDEO_BIND(render_context_render);
    VIDEO_BIND(render_context_free);
    VIDEO_BIND(terminate_destroy);
#undef VIDEO_BIND
#undef VIDEO_SYMBOL
    return ok=1;
}

typedef struct {
    char path[16384];
    unsigned generation;
    int width,height,playing,quit;
    double time,rate;
} VideoRequest;
static VideoRequest video_request;
static atomic_flag video_lock=ATOMIC_FLAG_INIT;
static void video_enter(void) {
    while (atomic_flag_test_and_set_explicit(&video_lock,memory_order_acquire)) {}
}
static void video_leave(void) { atomic_flag_clear_explicit(&video_lock,memory_order_release); }
// Three buffers rotate between decoder, mailbox and renderer. No lock is
// held during allocation, pixel conversion, upload or any mpv call.
static unsigned char *video_pending,*video_upload;
static unsigned video_ready,video_hidden;
static int video_started;
static Texture2D video_texture;

static int video_path(const char *p,size_t n) {
    if (!p || n<5 || n>=sizeof video_request.path || memchr(p,0,n)) return 0;
    if (memcmp(p+n-4,".mp4",4) && memcmp(p+n-5,".webm",5)) return 0;
    if ((p[0]=='/' || p[0]=='\\') && (p[1]=='/' || p[1]=='\\')) return 0;
#ifdef _WIN32
    if (((p[0]>='A' && p[0]<='Z') || (p[0]>='a' && p[0]<='z')) &&
        p[1]==':' && (p[2]=='/' || p[2]=='\\')) return !memchr(p+2,':',n-2);
    if (p[0]=='/' || p[0]=='\\') return 0;
#endif
    return !memchr(p,':',n);
}

typedef struct { void *player,*render; int loaded,playing,seeking; double rate,last,duration; } VideoPlayer;
static int video_open(VideoPlayer *v,const VideoRequest *r) {
#ifdef _WIN32
    wchar_t file[16384];
    if (!MultiByteToWideChar(65001,8,r->path,-1,file,16384)) return 0;
    wchar_t root[]={file[0],':','\\',0};
    if (GetDriveTypeW(file[1]==':' ? root : NULL)==4) return 0;
    struct _stat64 info;
    if (_wstat64(file,&info) || (info.st_mode&_S_IFMT)!=_S_IFREG) return 0;
#else
    struct stat info;
    if (lstat(r->path,&info) || !S_ISREG(info.st_mode)) return 0;
#endif
    if (!video_load() || !(v->player=video_api.create())) return 0;
    // Force the container, disable external references and prevent libavformat
    // from opening nested protocols. loadfile receives a single local argument.
    const char *options[][2]={
        {"config","no"},{"load-scripts","no"},{"ytdl","no"},{"audio","no"},
        {"sub","no"},{"sub-auto","no"},{"audio-file-auto","no"},{"autoload-files","no"},
        {"access-references","no"},{"ordered-chapters","no"},{"demuxer","lavf"},
        {"demuxer-lavf-format",!strcmp(r->path+strlen(r->path)-5,".webm")?"matroska":"mov"},
        {"demuxer-lavf-o","protocol_whitelist=none"},{"vo","libmpv"},{"hwdec","no"},
        {"pause","yes"},{"keep-open","yes"},{"osd-level","0"},{"terminal","no"}
    };
    for (size_t i=0;i<sizeof options/sizeof options[0];i++)
        if (video_api.set_option_string(v->player,options[i][0],options[i][1])<0) return 0;
    if (video_api.initialize(v->player)<0) return 0;
    VideoParam params[]={{1,"sw"},{0,NULL}};
    if (video_api.render_context_create(&v->render,v->player,params)<0) return 0;
    const char *load[]={"loadfile",r->path,NULL};
    v->last=-1;
    return video_api.command(v->player,load)>=0;
}

static int video_sync(VideoPlayer *v,const VideoRequest *r) {
    void *m=v->player;
    for (;;) {
        int event=video_api.wait_event(m,0)->id;
        if (!event) break;
        if (event==1 || event==7) return -1; // shutdown or end-file
        if (event==8) {
            v->loaded=1;
            video_api.get_property(m,"duration",5,&v->duration);
        }
        if (event==21) v->seeking=0; // playback-restart
    }
    if (!v->loaded) return 0;
    if (r->rate!=v->rate) {
        v->rate=r->rate;
        if (video_api.set_property(m,"speed",5,&v->rate)<0) return -1;
    }
    if (r->playing!=v->playing) {
        int pause=!r->playing;
        if (video_api.set_property(m,"pause",3,&pause)<0) return -1;
        v->playing=r->playing;
    }
    double position;
    if (v->duration>0 && r->time>=v->duration) {
        video_enter();
        video_hidden=r->generation;
        video_leave();
        v->last=-1;
        return 0;
    }
    if (v->seeking) return 0;
    if (video_api.get_property(m,"time-pos",5,&position)<0) return 0;
    // Avoid repeatedly seeking to an unrepresentable sub-frame time on pause.
    if (fabs(position-r->time)>(r->playing ? 0.16 : 0.015) && r->time!=v->last) {
        v->last=r->time;
        if (video_api.set_property(m,"time-pos",5,&v->last)<0) return -1;
        v->seeking=1;
        return 0;
    }
    if (v->last!=r->time) v->last=-1;
    return 1;
}

static int video_decode(VideoPlayer *v,const VideoRequest *r,unsigned char **buffer) {
    int sync=video_sync(v,r);
    if (sync<0) return 0;
    if (!sync || !(video_api.render_context_update(v->render)&1)) return 1;
    int size[]={r->width,r->height},block=0;
    size_t stride=4u*r->width,bytes=stride*r->height;
    unsigned char *pixels=realloc(*buffer,bytes);
    if (!pixels) return 0;
    *buffer=pixels;
    VideoParam params[]={{17,size},{18,"rgb0"},{19,&stride},{20,pixels},{12,&block},{0,NULL}};
    if (video_api.render_context_render(v->render,params)<0) return 0;
    for (size_t i=3;i<bytes;i+=4) pixels[i]=255;
    video_enter();
    *buffer=video_pending;
    video_pending=pixels;
    video_ready=r->generation;
    video_hidden=0;
    video_leave();
    return 1;
}

static void video_close_player(VideoPlayer *v) {
    if (v->render) video_api.render_context_free(v->render);
    if (v->player) video_api.terminate_destroy(v->player);
    *v=(VideoPlayer){0};
}

#ifdef _WIN32
static unsigned long __stdcall video_worker(void *arg)
#else
static void *video_worker(void *arg)
#endif
{
    (void)arg;
    unsigned generation=0;
    unsigned char *buffer=NULL;
    VideoPlayer v={0};
    for (;;) {
        video_enter();
        VideoRequest r=video_request;
        video_leave();
        if (r.quit) break;
        if (generation!=r.generation) {
            video_close_player(&v);
            generation=r.generation;
            if (r.path[0] && !video_open(&v,&r)) video_close_player(&v);
        } else if (v.player && !video_decode(&v,&r,&buffer)) {
            video_enter();
            video_hidden=generation;
            video_leave();
            video_close_player(&v);
        }
        eg_wait(v.player ? 8 : 40);
    }
    video_close_player(&v);
    free(buffer);
    return 0;
}

void eg_video_stop(void) {
    video_enter();
    if (video_request.path[0]) {
        ++video_request.generation;
        video_request.path[0]=0;
    }
    video_ready=0;
    video_leave();
    if (video_texture.id) UnloadTexture(video_texture);
    video_texture=(Texture2D){0};
    free(video_upload);
    video_upload=NULL;
}

static void video_shutdown(void) {
    eg_video_stop();
    if (!video_started) return;
    video_enter();
    video_request.quit=1;
    video_leave();
#ifdef _WIN32
    WaitForSingleObject(video_thread,0xffffffff);
    CloseHandle(video_thread);
#else
    pthread_join(video_thread,NULL);
#endif
    free(video_pending);
    video_pending=NULL;
    video_started=0;
    video_ready=video_hidden=0;
    video_request=(VideoRequest){0};
}

int eg_video(const char *path,size_t n,float time,float rate,int playing,int width,int height) {
    if (!video_path(path,n) || !isfinite(time) || time<0 || !isfinite(rate) || rate<=0 ||
        width<1 || height<1) { eg_video_stop(); return 0; }
    if (!video_started) {
#ifdef _WIN32
        video_thread=CreateThread(NULL,0,video_worker,NULL,0,NULL);
        if (!video_thread) return 0;
#else
        if (pthread_create(&video_thread,NULL,video_worker,NULL)) return 0;
#endif
        video_started=1;
    }
    VideoRequest *r=&video_request;
    if (strlen(r->path)!=n || memcmp(r->path,path,n)) eg_video_stop();
    video_enter();
    if (!r->path[0]) {
        memcpy(r->path,path,n);
        r->path[n]=0;
        ++r->generation;
        double scale=fmin(1.0,1280.0/fmax(width,height));
        r->width=16*(int)ceil(width*scale/16);
        r->height=(int)ceil(height*scale);
    }
    r->time=time;
    r->rate=rate;
    r->playing=playing!=0;
    int hidden=video_hidden==r->generation;
    int fresh=video_ready==r->generation;
    if (fresh) {
        unsigned char *old=video_upload;
        video_upload=video_pending;
        video_pending=old;
        video_ready=0;
    }
    video_leave();
    if (fresh) {
        if (video_texture.id) UpdateTexture(video_texture,video_upload);
        else video_texture=LoadTextureFromImage((Image){video_upload,r->width,r->height,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8});
    }
    if (hidden || !video_texture.id) return 0;
    float fit=fminf((float)width/r->width,(float)height/r->height);
    float w=r->width*fit,h=r->height*fit;
    DrawTexturePro(video_texture,(Rectangle){0,0,r->width,r->height},
        (Rectangle){(width-w)/2,(height-h)/2,w,h},(Vector2){0},0,WHITE);
    return 1;
}
#endif
