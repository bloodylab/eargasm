// Native shaping for the entire interface. Cache coverage instead of color so
// hovering, selection and theme changes never require new glyph rasterization.
extern int eg_raster(const char *,int,int,int,int,int,unsigned char *);
enum { LABEL_COUNT=256, LABEL_BYTES=16*1024*1024 };
typedef struct {
    Texture2D texture;
    Rectangle ink;
    char *text;
    int px,bold,width,density;
    uint64_t stamp;
} Label;
static Label labels[LABEL_COUNT];
static uint64_t label_stamp;
static size_t label_bytes;

static int text_density(void) {
    int w=GetScreenWidth();
    return w>0 ? (int)fmax(1,fmin(4,round((double)GetRenderWidth()/w))) : 1;
}
static void release_label(Label *it) {
    if (it->texture.id) {
        label_bytes-=(size_t)it->texture.width*it->texture.height*4;
        UnloadTexture(it->texture);
    }
    free(it->text);
    *it=(Label){0};
}

// Raster output is already RGBA. Avoid allocating and converting an entire
// second image just to find the optical bounds of a newly visible label.
static Rectangle label_ink(const unsigned char *pixels,int width,int height) {
    int left=width, right=-1, top=height, bottom=-1;
    for (int y=0;y<height;y++) {
        const unsigned char *row=pixels+y*width*4;
        int x=0;
        while (x<width && row[x*4+3]<=89) x++;
        if (x==width) continue;
        if (x<left) left=x;
        int last=width-1;
        while (last>x && row[last*4+3]<=89) last--;
        if (last>right) right=last;
        if (y<top) top=y;
        bottom=y;
    }
    return right<0 ? (Rectangle){0} : (Rectangle){left,top,right-left+1,bottom-top+1};
}

static Label *cached_label(const char *s,size_t n,int px,int bold,int width,int max_pixels) {
    if (!*s || n>=sizeof scratch || px<1 || px>100 || width<1) return NULL;
    int scale=text_density();
    if (width>max_pixels/scale) width=max_pixels/scale;
    Label *slot=labels;
    for (int i=0;i<LABEL_COUNT;i++) {
        Label *it=&labels[i];
        if (it->px==px && it->bold==bold && it->width==width && it->density==scale &&
            it->text && !strcmp(it->text,s)) {
            it->stamp=++label_stamp;
            return it;
        }
        if (it->stamp < slot->stamp) slot=it;
    }
    int w=width*scale,h=(px*scale*3+1)/2;
    unsigned char *pixels=calloc((size_t)w*h,4);
    if (!pixels) return NULL;
    int used=eg_raster(s,(int)n,px*scale,bold,w,h,pixels);
    if (used<=0 || used>w) { free(pixels); return NULL; }
#ifndef __APPLE__
    // CoreText draws directly into the compact stride.
    if (used<w) for (int row=1;row<h;row++)
        memmove(pixels+row*used*4,pixels+row*w*4,(size_t)used*4);
#endif
    Image image={pixels,used,h,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    Rectangle ink=label_ink(pixels,used,h);
    release_label(slot);
    size_t bytes=(size_t)used*h*4;
    while (label_bytes+bytes>LABEL_BYTES) {
        Label *old=NULL;
        for (int i=0;i<LABEL_COUNT;i++)
            if (labels[i].texture.id && (!old || old->stamp>labels[i].stamp)) old=&labels[i];
        if (!old) break;
        release_label(old);
    }
    Texture2D tex=LoadTextureFromImage(image);
    free(pixels);
    if (!tex.id) return NULL;
    label_bytes+=bytes;
    *slot=(Label){tex,ink,malloc(n+1),px,bold,width,scale,++label_stamp};
    if (slot->text) memcpy(slot->text,s,n+1);
    return slot;
}
static Label *system_label(const char *s,size_t n,int px,int bold,int width) {
    return cached_label(s,n,px,bold,width,4096);
}
static float snap_text(float pos,int scale) { return roundf(pos*scale)/scale; }
static void draw_label(Label *label,float x,float y,Color color) {
    int scale=label->density;
    Vector2 origin={snap_text(x,scale),snap_text(y,scale)};
    DrawTextureEx(label->texture,origin,0,1.f/scale,color);
}
#include "input_text.h"
static int native_caption(const char *s,size_t n,int id,int x,int y,int w,int h,
                          int px,int face,int center,Color color) {
    float symbol=(id>=0 && id<128) ? icon_ink[id].width*20/64 : 0;
    float prefix=symbol>0 ? symbol+8 : 0;
    int available=w-(int)ceilf(prefix)-(center>0 ? 8 : 0);
    Label *label=system_label(s,n,px,face,available);
    if (!label) return 0;
    Rectangle ink=label->ink;
    int scale=label->density;
    float free_space=w-prefix-ink.width/scale;
    float left=x+(center>0 ? free_space*.5f : center<0 ? free_space : 0);
    float middle=y+h*.5f;
    if (symbol>0) control_symbol(id,left+symbol*.5f,middle,20,color);
    draw_label(label,left+prefix-ink.x/scale,middle-(ink.y+.5f*ink.height)/scale,color);
    return 1;
}
