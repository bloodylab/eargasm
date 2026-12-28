// Fixed sample count, independent of source resolution. Ignore transparent
// pixels and cluster in 3-bit RGB bins before choosing representative colors.
typedef struct { Color dominant, secondary, highlight; } AlbumLight;
static AlbumLight album_light, album_from, album_target;
static double album_start;
static bool album_ready, album_changing;

static Color album_mix(Color a,Color b,float t) {
    return (Color){a.r+(b.r-a.r)*t+.5f,a.g+(b.g-a.g)*t+.5f,a.b+(b.b-a.b)*t+.5f,255};
}
static Color album_lift(Color c,float floor_value) {
    float y=.2126f*c.r+.7152f*c.g+.0722f*c.b;
    return y>=floor_value ? c : album_mix(c,WHITE,(floor_value-y)/(255-y));
}
static AlbumLight generated_light(int variant) {
    static const unsigned inks[][3]={
        {0xe51635ff,0xff7962ff,0xff4057ff},{0xf53e84ff,0xff986eff,0xff659eff},
        {0x8061dbff,0xff9288ff,0xab87ffff},{0x156c87ff,0x68c8ffff,0x40b8ffff},
        {0x496baaff,0x92cabaff,0x80beffff},{0x8879bdff,0x8befcfff,0xae94ffff}
    };
    const unsigned *rgb=inks[(unsigned)variant%6];
    return (AlbumLight){GetColor(rgb[0]),GetColor(rgb[1]),album_lift(GetColor(rgb[2]),170)};
}
static AlbumLight extract_light(Image image,AlbumLight fallback) {
    struct Bin { int count,r,g,b; } bins[512]={0};
    int side=image.width<image.height ? image.width : image.height;
    int top=0;
    for (int y=0;y<32;y++) for (int x=0;x<32;x++) {
        Color c=GetImageColor(image,(image.width-side)/2+(2*x+1)*side/64,
                                   (image.height-side)/2+(2*y+1)*side/64);
        if (c.a<192) continue;
        int idx=(c.r>>5)*64+(c.g>>5)*8+(c.b>>5);
        struct Bin *bin=&bins[idx];
        bin->r+=c.r; bin->g+=c.g; bin->b+=c.b;
        if (++bin->count>bins[top].count) top=idx;
    }
    struct Bin b=bins[top];
    if (!b.count) return fallback;
    Color main={b.r/b.count,b.g/b.count,b.b/b.count,255};
    Color other=album_mix(main,WHITE,.38f),bright=main;
    float contrast=0,chroma=0;
    for (int i=0;i<512;i++) {
        b=bins[i];
        if (!b.count) continue;
        Color c={b.r/b.count,b.g/b.count,b.b/b.count,255};
        float weight=sqrtf(b.count);
        float distance=(abs(c.r-main.r)+abs(c.g-main.g)+abs(c.b-main.b))*weight;
        float saturation=(fmaxf(c.r,fmaxf(c.g,c.b))-fminf(c.r,fminf(c.g,c.b)))*sqrtf(weight);
        if (distance>contrast) { contrast=distance; other=c; }
        if (saturation>chroma) { chroma=saturation; bright=c; }
    }
    // Keep colored text bright on dark surfaces, with dark ink on filled buttons.
    return (AlbumLight){album_lift(main,78),album_lift(other,108),album_lift(bright,170)};
}
static AlbumLight cached_light(const char *path,int variant) {
    static struct { char path[ART_PATH_CAP]; AlbumLight colors; } cache[ART_CACHE_SLOTS];
    static unsigned cursor;
    AlbumLight fallback=generated_light(variant);
    if (!*path || strlen(path)>=ART_PATH_CAP) return fallback;
    for (int i=0;i<ART_CACHE_SLOTS;i++) if (!strcmp(path,cache[i].path)) return cache[i].colors;
    Image image=art_load_static_image(path);
    if (!image.data) return fallback;
    AlbumLight result=extract_light(image,fallback);
    UnloadImage(image);
    unsigned slot=cursor++%ART_CACHE_SLOTS;
    strcpy(cache[slot].path,path);
    cache[slot].colors=result;
    return result;
}
static void album_set(AlbumLight next,double now) {
    album_from=album_ready ? album_light : next;
    album_target=next;
    album_light=album_from;
    album_start=now;
    album_changing=album_ready && (ColorToInt(album_from.dominant)!=ColorToInt(next.dominant) ||
        ColorToInt(album_from.secondary)!=ColorToInt(next.secondary) ||
        ColorToInt(album_from.highlight)!=ColorToInt(next.highlight));
    album_ready=true;
}
static bool album_step(double now,bool motion) {
    if (!album_changing) return false;
    float t=(float)((now-album_start)/.9);
    if (!motion || t>=1) {
        album_light=album_target;
        album_changing=false;
    } else {
        t=t*t*(3-2*t);
        album_light.dominant=album_mix(album_from.dominant,album_target.dominant,t);
        album_light.secondary=album_mix(album_from.secondary,album_target.secondary,t);
        album_light.highlight=album_mix(album_from.highlight,album_target.highlight,t);
    }
    return true;
}
