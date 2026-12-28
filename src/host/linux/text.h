// The render thread owns this optional PangoCairo bridge. Resolving the
// symbols once keeps installation independent of the desktop's font stack.
#include <dlfcn.h>
#include <limits.h>

typedef struct {
    void *(*surface)(unsigned char *,int,int,int,int);
    void *(*create)(void *);
    int (*status)(void *);
    void (*move)(void *,double,double);
    void (*flush)(void *);
    void (*destroy)(void *);
    void (*free_surface)(void *);
    void *(*layout)(void *);
    void *(*font)(const char *);
    void (*size)(void *,double);
    void (*set_font)(void *,const void *);
    void (*free_font)(void *);
    void (*set_text)(void *,const char *,int);
    void (*single)(void *,int);
    void (*width)(void *,int);
    void (*ellipsis)(void *,int);
    void (*measure)(void *,int *,int *);
    void (*show)(void *,void *);
    void (*unref)(void *);
} LinuxText;

static int load_text(LinuxText *api) {
    void *module=dlopen("libpangocairo-1.0.so.0",RTLD_LAZY|RTLD_LOCAL);
    if (!module) return 0;
#define SYMBOL(slot,name) do { \
    void *symbol=dlsym(module,#name); \
    if (!symbol) { dlclose(module); return 0; } \
    memcpy(&api->slot,&symbol,sizeof symbol); \
} while (0)
    SYMBOL(surface,cairo_image_surface_create_for_data);
    SYMBOL(create,cairo_create);
    SYMBOL(status,cairo_status);
    SYMBOL(move,cairo_move_to);
    SYMBOL(flush,cairo_surface_flush);
    SYMBOL(destroy,cairo_destroy);
    SYMBOL(free_surface,cairo_surface_destroy);
    SYMBOL(layout,pango_cairo_create_layout);
    SYMBOL(font,pango_font_description_from_string);
    SYMBOL(size,pango_font_description_set_absolute_size);
    SYMBOL(set_font,pango_layout_set_font_description);
    SYMBOL(free_font,pango_font_description_free);
    SYMBOL(set_text,pango_layout_set_text);
    SYMBOL(single,pango_layout_set_single_paragraph_mode);
    SYMBOL(width,pango_layout_set_width);
    SYMBOL(ellipsis,pango_layout_set_ellipsize);
    SYMBOL(measure,pango_layout_get_pixel_size);
    SYMBOL(show,pango_cairo_show_layout);
    SYMBOL(unref,g_object_unref);
#undef SYMBOL
    // Register the fallback only for this process, before Pango builds its map.
    int (*add_font)(void *,const unsigned char *)=NULL;
    void *symbol=dlsym(module,"FcConfigAppFontAddFile");
    if (symbol) {
        memcpy(&add_font,&symbol,sizeof symbol);
        add_font(NULL,(const unsigned char *)"assets/rtl.ttf");
    }
    return 1;

}

static int platform_text(const char *s,int length,int px,int bold,int max_width,int height,unsigned char *rgba) {
    enum { ALPHA8=2, END_ELLIPSIS=3, SCALE=1024 };
    static LinuxText api;
    static int loaded;
    if (!s || length<=0 || px<=0 || max_width<=0 || max_width>INT_MAX/SCALE || (rgba && height<=0)) return 0;
    if (!loaded) loaded=load_text(&api)?1:-1;
    if (loaded<0) return 0;
    unsigned char pixel[4]={0};
    void *surface=api.surface(rgba?rgba:pixel,ALPHA8,rgba?max_width:1,rgba?height:1,rgba?4*max_width:4);
    void *context=api.create(surface);
    int w=0,h=0;
    if (!api.status(context)) {
        void *layout=api.layout(context);
        // Minimal fontconfig installations sometimes resolve generic Sans
        // to a monospace face even when a proportional family is present.
        void *font=api.font(bold?
            "Inter,Noto Sans,DejaVu Sans,Liberation Sans,Eargasm RTL,Sans Semi-Bold":
            "Inter,Noto Sans,DejaVu Sans,Liberation Sans,Eargasm RTL,Sans");
        api.size(font,(double)px*SCALE);
        api.set_font(layout,font);
        api.free_font(font);
        api.single(layout,1);
        api.set_text(layout,s,length);
        api.measure(layout,&w,&h);
        // Keep short RTL strings at the left edge of the returned texture.
        if (w>max_width) {
            api.width(layout,max_width*SCALE);
            api.ellipsis(layout,END_ELLIPSIS);
            api.measure(layout,&w,&h);
        }
        if (rgba) {
            api.move(context,0,(height-h)/2);
            api.show(context,layout);
            api.flush(surface);
            if (api.status(context)) w=0;
        }
        api.unref(layout);
    }
    api.destroy(context);
    api.free_surface(surface);
    if (w>max_width) w=max_width;
    // Cairo wrote one coverage byte per pixel at the start of each row.
    // Expand from the right so unread coverage is preserved.
    if (rgba && w>0) for (int y=0;y<height;y++) {
        unsigned char *row=rgba+(size_t)y*max_width*4;
        for (int x=max_width-1;x>=0;x--) {
            row[4*x+3]=row[x];
            row[4*x]=row[4*x+1]=row[4*x+2]=255;
        }
    }
    return w;
}
