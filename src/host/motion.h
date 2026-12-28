// Main-thread presentation only. The previous composition is copied once
// before dispatch, never read back to the CPU or sampled while bound.
// View and action codes mirror the two boundary calls in ui/motion.blood.
enum { MOTION_STAGE=1, MOTION_ALBUM=2 };
enum { OPEN_ALBUM=2, SWITCH_SETTINGS=3, SWITCH_PANEL=4, SWITCH_TRACK=5 };
typedef struct { float x,y,side; } Sleeve;
typedef struct { int view,track,panel,tab,visual,w,h; } Scene;
static struct {
    Scene scene;
    Sleeve start,at,goal,source,header;
    RenderTexture2D page,cover,album;
    Rectangle crop;
    double began,span;
    float t,shift;
    int pending,cached;
    bool valid,active,fade,returning,changing,detail;
} motion;

static void motion_close(void) {
    if (motion.page.id) UnloadRenderTexture(motion.page);
    if (motion.cover.id) UnloadRenderTexture(motion.cover);
    if (motion.album.id) UnloadRenderTexture(motion.album);
    memset(&motion,0,sizeof motion);
}

static bool motion_target(RenderTexture2D *target,int w,int h) {
    if (w<1 || h<1) return false;
    if (target->texture.width!=w || target->texture.height!=h) {
        if (target->id) UnloadRenderTexture(*target);
        *target=LoadRenderTexture(w,h);
        if (!IsRenderTextureValid(*target)) return false;
        SetTextureFilter(target->texture,TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(target->texture,TEXTURE_WRAP_CLAMP);
    }
    return IsRenderTextureValid(*target);
}

static bool motion_copy(RenderTexture2D *target,Rectangle r) {
    if (r.width<=0 || r.height<=0) return false;
    const int sw=GetScreenWidth(),sh=GetScreenHeight();
    const int rw=GetRenderWidth(),rh=GetRenderHeight();
    if (sw<=0 || sh<=0 || rw<=0 || rh<=0) return false;
    float sx=(float)rw/sw,sy=(float)rh/sh;
    float scale=fminf(1,fminf(1600/r.width,1000/r.height));
    if (!motion_target(target,lroundf(r.width*scale),lroundf(r.height*scale))) return false;
    rlDrawRenderBatchActive();
    rlBindFramebuffer(0x8CA9,target->id);
    rlBlitFramebuffer(lroundf(r.x*sx),lroundf((sh-r.y-r.height)*sy),
        lroundf((r.x+r.width)*sx),lroundf((sh-r.y)*sy),
        0,0,target->texture.width,target->texture.height,0x4000);
    rlBindFramebuffer(0x8CA9,0);
    return true;
}

// Keep one independent copy for automatic handoffs. Never trigger a load,
// retain an LRU pointer, or advance an animated cover during a transition.
static bool motion_cache(RenderTexture2D *target,const char *file,size_t n,int track) {
    if (track<0 || !motion_target(target,512,512)) return false;
    Texture2D tex={0};
    if (n && n<ART_PATH_CAP) {
        for (int i=0;i<ART_CACHE_SLOTS;i++) {
            if (strlen(art_cache[i].path)==n && !memcmp(file,art_cache[i].path,n)) {
                tex=art_cache[i].tex;
                break;
            }
        }
    }
    BeginTextureMode(*target);
    ClearBackground(BLANK);
    if (tex.id) DrawTexturePro(tex,(Rectangle){0,0,tex.width,tex.height},(Rectangle){0,0,512,512},(Vector2){0},0,WHITE);
    else eg_art(0,0,512,512,track%6,(track%13)*.82f,0,14);
    EndTextureMode();
    return true;
}

static void motion_geometry(float *geometry) {
    if (!motion.active || motion.scene.view!=MOTION_STAGE || motion.detail) return;
    geometry[0]=motion.at.x-motion.at.side*.25f;
    geometry[1]=motion.at.y;
    geometry[2]=motion.at.side;
}

void eg_motion_frame(int view,int track,int x,int y,int size,int panel,int tab,int visual) {
    Scene old=motion.scene,next={view,track,panel,tab,visual,GetScreenWidth(),GetScreenHeight()};
    Sleeve goal={x,y,size};
    motion.scene=next;
    motion.source=(Sleeve){0};
    bool enabled=feedback.enabled && view>=0 && size>0;
    int pending=motion.pending;
    motion.pending=0;
    if (!enabled || !motion.valid || old.w!=next.w || old.h!=next.h) {
        motion.valid=enabled;
        motion.active=false;
        motion.cached=-1;
        motion.at=goal;
        return;
    }
    bool trackChange=track!=old.track;
    if (pending==SWITCH_TRACK && !trackChange) pending=0;
    bool changed=old.view!=view || old.panel!=panel || old.tab!=tab || old.visual!=visual || trackChange;
    if (pending || changed) {
        motion.detail=pending==OPEN_ALBUM && view==MOTION_ALBUM;
        motion.returning=old.view==MOTION_STAGE && view!=MOTION_STAGE && !motion.detail && !trackChange;
        motion.changing=trackChange && !pending && track>=0 && motion.cached==old.track && old.track>=0 && old.view==view;
        motion.fade=pending!=0;
        motion.active=motion.fade || motion.changing || motion.returning || (view==MOTION_STAGE && changed && track>=0);
        motion.start=motion.at;
        motion.goal=goal;
        motion.began=feedback.now;
        motion.span=(motion.returning || motion.detail || (view==MOTION_STAGE && old.view!=MOTION_STAGE)) ? .365 : .245;
        motion.shift=0;
        if (motion.detail) {
            motion.goal=motion.header;
        } else if (pending==SWITCH_SETTINGS && tab!=old.tab) {
            motion.shift=tab>old.tab ? -16 : 16;
            motion.span=.19;
        } else if (pending==SWITCH_PANEL && view!=MOTION_STAGE) motion.shift=panel ? -18 : 18;
        if (view==MOTION_STAGE && (trackChange || visual!=old.visual) && old.view==MOTION_STAGE && motion.at.side==size) {
            motion.start=(Sleeve){x+size*.04f,y+size*.04f,size*.92f};
        }
    }
    if (!motion.active) { motion.at=goal; return; }
    float t=smooth_unit(feedback.now-motion.began,motion.span);
    motion.t=t;
    Sleeve a=motion.start,b=motion.goal;
    motion.at=(Sleeve){a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t-(motion.returning || motion.detail ? 24*t*(1-t) : 0),
        a.side+(b.side-a.side)*t};
    if (t>=1) { motion.active=false; motion.at=goal; }
}

static void motion_layer(Texture2D tex,Rectangle r,float alpha) {
    if (!tex.id || alpha<=0) return;
    DrawTexturePro(tex,(Rectangle){0,0,tex.width,-tex.height},r,(Vector2){0},0,Fade(WHITE,alpha));
}

int eg_motion_album(void) { return motion.active && motion.detail; }

void eg_motion_art(int id,const char *file,size_t n) {
    if (motion.valid && motion.scene.w>0 && motion.scene.h>0 && motion.source.side>0 && !motion_cache(&motion.album,file,n,id)) motion.source.side=0;
}

void eg_motion_source(int x,int y,int size) {
    motion.source=(Sleeve){x,y,size};
}

void eg_motion_finish(int action,int left,int bottom,int album_y,int album_size,const char *file,size_t n) {
    if (!motion.valid || motion.scene.w<=0 || motion.scene.h<=0) return;
    Scene scene=motion.scene;
    if (motion.active) {
        float t=motion.t;
        if (motion.fade) {
            Rectangle r=motion.crop;
            if (motion.shift) BeginScissorMode((int)r.x,(int)r.y,(int)r.width,(int)r.height);
            r.x+=motion.shift*t;
            motion_layer(motion.page.texture,r,(1-t)*(1-t));
            if (motion.shift) EndScissorMode();
        }
        Sleeve s=motion.at;
        if (motion.detail || motion.returning || motion.changing) {
            float alpha=motion.detail ? 1 : motion.changing ? 1-t : fminf(1,(1-t)*4)*fminf(1,t*6);
            if (motion.detail) motion_layer(motion.album.texture,(Rectangle){s.x,s.y,s.side,s.side},alpha);
            else if (motion.cached>=0) motion_layer(motion.cover.texture,(Rectangle){s.x,s.y,s.side,s.side},alpha);
        }
    }
    if ((!motion.active || !motion.changing) && motion.cached!=scene.track) {
        motion.cached=motion_cache(&motion.cover,file,n,scene.track) ? scene.track : -1;
    }
    if (!action) return;
    Rectangle r={0,0,scene.w,scene.h};
    if (action==SWITCH_SETTINGS) r=(Rectangle){left,130,scene.w-left-24,bottom-130};
    if (action==SWITCH_PANEL && scene.view!=MOTION_STAGE) r=(Rectangle){left,0,scene.w-left,scene.h};
    if (action==OPEN_ALBUM) {
        if (motion.source.side<=0) return;
        motion.header=(Sleeve){left,album_y,album_size};
    }
    if (motion_copy(&motion.page,r)) {
        if (action==OPEN_ALBUM) motion.at=motion.source;
        motion.crop=r;
        motion.pending=action;
    }
}

int eg_motion_moving(void) { return motion.active || motion.pending; }
