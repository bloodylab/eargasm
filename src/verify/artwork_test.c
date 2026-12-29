#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE
#elif defined(__linux__) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif
#include "raylib.h"
#include "../host/artwork.h"
#include <assert.h>
#include <math.h>
#include "../host/palette.h"

static void test_album_light(void) {
    AlbumLight fallback=generated_light(0);
    Image image=GenImageColor(32,32,BLANK);
    assert(ColorToInt(extract_light(image,fallback).highlight)==ColorToInt(fallback.highlight));
    ImageDrawRectangle(&image,0,0,24,32,(Color){32,96,164,255});
    ImageDrawRectangle(&image,24,0,8,32,(Color){255,42,12,255});
    AlbumLight first=extract_light(image,fallback);
    UnloadImage(image);
    assert(first.dominant.b>first.dominant.r && first.secondary.r>first.secondary.b);
    assert(first.highlight.r==255 && first.highlight.g>42);
    album_set(first,0);
    assert(!album_step(0,true));
    album_set(fallback,1);
    assert(album_step(1.45,true));
    assert(abs(2*album_light.dominant.r-first.dominant.r-fallback.dominant.r)<=1);
    Color interrupted=album_light.dominant;
    album_set(first,1.45);
    assert(album_step(1.45,true) && ColorToInt(interrupted)==ColorToInt(album_light.dominant));
    assert(album_step(2.35,true) && !album_step(2.36,true));
    assert(ColorToInt(first.dominant)==ColorToInt(album_light.dominant));
    album_set(fallback,3);
    assert(album_step(3,false) && !album_step(3.1,true));
    assert(ColorToInt(fallback.dominant)==ColorToInt(album_light.dominant));
    for (int i=0;i<256;i+=5) for (int j=0;j<256;j+=5) for (int k=0;k<256;k+=5) {
        Color c=album_lift((Color){i,j,k,255},170);
        assert(.2126*c.r+.7152*c.g+.0722*c.b>=169.49);
    }
}

int main(void) {
    test_album_light();
    eg_art_motion(0);
    art_begin_frame();
    assert(eg_shelf_ready("a",1)==1 && eg_shelf_ready("b",1)==1);
    assert(!eg_shelf_ready("c",1) && eg_art_next()>0);
    art_begin_frame();
    assert(eg_shelf_ready("c",1)==1 && eg_art_next()==0);
    // A repeated album or cached queue row cannot exhaust a frame budget.
    art_begin_frame();
    strcpy(art_cache[0].path,"same");
    for (int i=0;i<80;i++) assert(eg_shelf_ready("same",4)==1);
    assert(eg_shelf_ready("other",5)==1 && art_capacity==ART_CACHE_BASE);
    for (int i=0;i<ART_CACHE_BASE-4;i++) art_cache[i].use=++art_tick;
    assert(eg_shelf_ready("another",7)==1 && art_capacity==ART_CACHE_BASE+1);
    art_close();
    assert(art_capacity==ART_CACHE_BASE);
    eg_art_motion(1);
#ifndef _WIN32
    char dir[] = "target/artwork.XXXXXX";
    assert(mkdtemp(dir));
    char name[256];
    snprintf(name,sizeof name,"%s/cover.gif",dir);
    size_t bytes;
    assert(mkfifo(name,0600)==0);
    assert(!art_read_file(name,ART_MAX_FILE_BYTES,&bytes));
    assert(unlink(name)==0);
    assert(symlink("../../assets/eargasm.png",name)==0);
    assert(!art_read_file(name,ART_MAX_FILE_BYTES,&bytes));
    assert(unlink(name)==0 && rmdir(dir)==0);
    unsigned char *logo=art_read_file("assets/eargasm.png",ART_MAX_FILE_BYTES,&bytes);
    assert(logo && bytes);
    free(logo);
#endif
    // Hand-built 1px red and blue frames, held for 50 and 90 milliseconds.
    unsigned char data[] = {
        'G','I','F','8','9','a', 1,0,1,0,128,0,0, 255,0,0, 0,0,255,
        33,249,4,0,5,0,0,0, 44,0,0,0,0,1,0,1,0,0,2,2,68,1,0,
        33,249,4,0,9,0,0,0, 44,0,0,0,0,1,0,1,0,0,2,2,76,1,0,59
    };
    ArtGifInfo info;
    assert(art_gif_inspect(data,sizeof data,&info)==ART_GIF_ANIMATED);
    assert(info.frames==2 && info.delays[0]==50 && info.delays[1]==90);
    int frames=0;
    Image image=LoadImageAnimFromMemory(".gif",data,sizeof data,&frames);
    assert(image.data && frames==2 && image.width==1 && image.height==1);
    unsigned char *pixels=image.data;
    assert(pixels[0]==255 && pixels[2]==0 && pixels[4]==0 && pixels[6]==255);
    UnloadImage(image);
    assert(art_gif_inspect(data,sizeof data-1,&info)==ART_GIF_REJECT);
    data[7]=8;
    assert(art_gif_inspect(data,sizeof data,&info)==ART_GIF_STATIC);
    data[7]=255;
    assert(art_gif_inspect(data,sizeof data,&info)==ART_GIF_REJECT);
    data[7]=0;
    unsigned char many[4096];
    memcpy(many,data,19);
    for (size_t i=0;i<121;i++) memcpy(many+19+i*23,data+19,23);
    many[19+121*23]=59;
    assert(art_gif_inspect(many,20+121*23,&info)==ART_GIF_STATIC);
    assert(art_gif_target_side(512,512,120)<=186);
    puts("Animated artwork checks passed");
}
