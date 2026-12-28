// The atlas includes different amounts of transparent space around each
// symbol. Cache its ink bounds once, in source pixels, before GPU upload.
static Rectangle icon_ink[128], glyph_ink[2][900];
static void fallback_fonts(void) {
    if (fonts[0].texture.id) return;
    int codes[900], n = 0;
    for (int i = 32; i < 127; ++i) codes[n++] = i;
    for (int i = 160; i < 264; ++i) codes[n++] = i;
    for (int i = 7840; i <= 7929; ++i) codes[n++] = i;
    const int extra[] = {8211,8212,8216,8217,8220,8221,8226,8230};
    for (unsigned i=0; i<sizeof extra/sizeof *extra; ++i) codes[n++]=extra[i];
    for (int i = 0; i < 2; ++i) {
        fonts[i] = LoadFontEx(i ? "assets/bold.ttf" : "assets/body.ttf", 52, codes, n);
        SetTextureFilter(fonts[i].texture, TEXTURE_FILTER_BILINEAR);
    }

    for (int face=0;face<2;face++) {
        Font f=fonts[face];
        for (int i=0;i<f.glyphCount && i<900;i++) {
            GlyphInfo g=f.glyphs[i];
            if (!g.image.data) continue;
            Rectangle ink=GetImageAlphaBorder(g.image,0.3f);
            ink.x+=g.offsetX;
            ink.y+=g.offsetY;
            glyph_ink[face][i]=ink;
        }
    }
}
static Texture2D control_atlas(const char *file) {
    Image image=LoadImage(file);
    if (!image.data) return (Texture2D){0};
    for (int i=0;i<image.width/64 && i<128;i++) {
        Image cell=ImageFromImage(image,(Rectangle){64*i,0,64,64});
        icon_ink[i]=GetImageAlphaBorder(cell,0.3f);
        UnloadImage(cell);
    }
    Texture2D atlas=LoadTextureFromImage(image);
    UnloadImage(image);
    return atlas;
}
static void control_symbol(int id,float cx,float cy,float size,Color tint) {
    if (id<0 || id>=128 || id>=icons.width/64) return;
    Rectangle ink=icon_ink[id];
    float left=cx-(ink.x+ink.width*0.5f)*size/64;
    float top=cy-(ink.y+ink.height*0.5f)*size/64;
    DrawTexturePro(icons,(Rectangle){64*id,0,64,64},(Rectangle){left,top,size,size},(Vector2){0},0,tint);
}
#include "typography.h"
// Fallback when no system font backend is available. Bounds follow the same
// glyph offsets and advances as DrawTextEx, excluding transparent padding.
static Rectangle caption_bounds(const char *s,int face) {
    Font f=fonts[face];
    float left=1e6f,top=1e6f,right=0,bottom=0,pen=0;
    while (*s) {
        int bytes;
        int cp=GetCodepointNext(s,&bytes);
        int k=GetGlyphIndex(f,cp);
        if (k<0 || k>=900) return (Rectangle){0};
        Rectangle r=glyph_ink[face][k];
        if (cp!=' ' && r.width>0 && r.height>0) {
            left=fminf(left,pen+r.x);
            right=fmaxf(right,pen+r.x+r.width);
            top=fminf(top,r.y);
            bottom=fmaxf(bottom,r.y+r.height);
        }
        pen+=f.glyphs[k].advanceX ? f.glyphs[k].advanceX : f.recs[k].width;
        s+=bytes;
    }
    return right>left ? (Rectangle){left,top,right-left,bottom-top} : (Rectangle){0};
}
static int needs_shaping(const char *s,size_t n);
void eg_label(const char *p,size_t n,int x,int y,int px,int bold,uint32_t color,int width);
void eg_caption(const char *p,size_t n,int id,int x,int y,int w,int h,int px,int face,int center,uint32_t color) {
    if (!n || w<=0 || h<=0) return;
    const char *s=cstring(p,n);
    face=face!=0;
    if (native_caption(s,n,id,x,y,w,h,px,face,center,rgba(color))) return;
    if (center<0) center=0;
    fallback_fonts();
    // Dynamic option values include translated device names. Keep the
    // requested size and let the normal label renderer shape or ellipsize.
    if (!center && id<0 && *s && (needs_shaping(s,n) ||
            MeasureTextEx(fonts[face],s,px*1.28f,0).x>w)) {
        eg_label(p,n,x,y+(h-px)/2,px,face,color,w);
        return;
    }
    Rectangle ink=caption_bounds(s,face);
    if (ink.width<=0 || ink.height<=0) return;
    float symbol=(id>=0 && id<128) ? icon_ink[id].width*20/64 : 0;
    float prefix=symbol>0 ? symbol+8 : 0;
    float available=w-prefix-(center ? 12 : 0);
    if (available<=0) return;
    float scale=fminf((float)px*1.28f/fonts[face].baseSize,available/ink.width);
    float left=x+(center ? (w-prefix-ink.width*scale)*0.5f : 0);
    float middle=y+h*0.5f;
    if (symbol>0) control_symbol(id,left+symbol*0.5f,middle,20,rgba(color));
    Vector2 origin={left+prefix-ink.x*scale,middle-(ink.y+ink.height*0.5f)*scale};
    DrawTextEx(fonts[face],s,origin,scale*fonts[face].baseSize,0,rgba(color));
}
