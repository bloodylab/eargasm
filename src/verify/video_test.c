#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
// Headless integration test. Pass a silent red, blue, green clip (1s each).
#include "raylib.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
__declspec(dllimport) void __stdcall Sleep(unsigned long);
static void eg_wait(int ms) { Sleep(ms); }
#else
static void eg_wait(int ms) {
    struct timespec delay={0,ms*1000000L};
    nanosleep(&delay,NULL);
}
#endif
#include "../host/video.h"

static int color=-1;
static void capture(const unsigned char *p) {
    assert(p[3]==255);
    color=p[0]>180 ? 0 : p[2]>180 ? 2 : p[1]>90 ? 1 : -1;
}
Texture2D LoadTextureFromImage(Image image) {
    capture((unsigned char *)image.data+4*(image.width*image.height/2+image.width/2));
    return (Texture2D){1,image.width,image.height,1,image.format};
}
void UpdateTexture(Texture2D t,const void *data) {
    capture((const unsigned char *)data+4*(t.width*t.height/2+t.width/2));
}
void UnloadTexture(Texture2D t) { assert(t.id); color=-1; }
void DrawTexturePro(Texture2D t,Rectangle src,Rectangle dst,Vector2 origin,float rotation,Color tint) {
    assert(t.id && src.width>0 && dst.height>0 && !origin.x && !rotation && tint.a==255);
}
static void seek_color(const char *file,float time,int expected) {
    for (int i=0;i<300;i++) {
        if (eg_video(file,strlen(file),time,1,0,320,180) && color==expected) return;
        eg_wait(10);
    }
    fprintf(stderr,"at %.2f got %d expected %d\n",time,color,expected);
    abort();
}
int main(int argc,char **argv) {
    assert(!video_path("http://x.mp4",12) && !video_path("//a/b.mp4",9));
    assert(!video_path("x\0x.mp4",7) && !video_path("audio.mp3",9));
    if (argc==1) return 0;
    if (argc==3 && !strcmp(argv[2],"--unavailable")) {
        for (int i=0;i<30;i++) {
            assert(!eg_video(argv[1],strlen(argv[1]),0,1,1,320,180));
            eg_wait(10);
        }
        video_shutdown();
        assert(!video_load());
        return 0;
    }
    seek_color(argv[1],0.2f,0);
    seek_color(argv[1],2.3f,1);
    seek_color(argv[1],1.6f,2);
    eg_wait(550);
    seek_color(argv[1],1.6f,2);
    for (int i=0;i<36;i++) {
        eg_video(argv[1],strlen(argv[1]),1.6f+i*.02f,2,1,320,180);
        eg_wait(10);
    }
    assert(color==1);
    for (int i=0;i<50 && eg_video(argv[1],strlen(argv[1]),4,1,0,320,180);i++) eg_wait(10);
    assert(!eg_video(argv[1],strlen(argv[1]),4,1,0,320,180));
    seek_color(argv[1],0.2f,0);
    eg_video_stop();
    assert(color==-1);
    seek_color(argv[1],0.3f,0);
    video_shutdown();
}
