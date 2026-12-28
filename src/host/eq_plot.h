#pragma once

// The Blood hit targets and all three layers share one log-frequency axis.
void eg_eq_plot(int x,int y,int width,uint64_t word,int selected,bool active,bool live,bool drag,uint32_t ink,uint32_t grid) {
    static float position[10], level[8];
    static double last;
    float dt=(float)(feedback.now-last);
    last=feedback.now;
    bool animate=feedback.enabled && dt>=0 && dt<.25f;
    float ease=animate && !drag ? 1-expf(-dt*23) : 1;
    Color accent_color=rgba(ink), guide=rgba(grid);
    float pitch=width/10.f;
    float bands[8]={0};
    if (live && feedback.enabled) spectrum_read(bands);
    for (int i=0;i<8;i++) {
        level[i]+=(live && animate ? 1-expf(-dt*(bands[i]>level[i] ? 35 : 9)) : 1)*(bands[i]-level[i]);
        if (level[i]<.001f) level[i]=0;
    }
    for (int i=-2;i<=2;i++) DrawLine(x,y+i*36,x+width,y+i*36,Fade(guide,i ? .15f : .45f));
    for (int i=0;i<10;i++) {
        float target=eq_half_db(word,i)*3.f;
        position[i]+=ease*(target-position[i]);
        if (fabsf(position[i]-target)<.05f) position[i]=target;
        else feedback.moving=true;
        float center=x+pitch*(i+.5f);
        DrawLineV((Vector2){center,y-72},(Vector2){center,y+72},Fade(guide,i==selected ? .32f : .1f));
    }
    // Eight measured octaves (64 Hz through 8 kHz), fading to the edges.
    for (int i=0;i<90;i++) {
        int j=i/10;
        float t=(i%10+.5f)*.1f;
        float height=126*((j ? level[j-1] : 0)*(1-t)+(j<8 ? level[j] : 0)*t);
        if (height>1) DrawRectangleGradientV((int)(x+pitch*(.5f+(i+.5f)*.1f)),(int)(y+72-height),
            (int)fmaxf(2,pitch*.065f),(int)height,Fade(accent_color,.38f),Fade(accent_color,.06f));
    }
    Vector2 prev={x+.5f*pitch,y-position[0]};
    for (int i=0;i<9;i++) {
        for (int j=1;j<=24;j++) {
            float t=j/24.f;
            Vector2 point={x+pitch*(i+.5f+t),y-position[i]-(position[i+1]-position[i])*t*t*(3-2*t)};
            DrawLineEx(prev,point,7,Fade(accent_color,.08f));
            DrawLineEx(prev,point,2.6f,accent_color);
            prev=point;
        }
    }
    for (int i=0;i<10;i++) {
        Vector2 point={x+pitch*(i+.5f),y-position[i]};
        if (i==selected) DrawCircleV(point,13,Fade(accent_color,.22f));
        DrawCircleV(point,i==selected ? 8 : 5,accent_color);
        DrawCircleV(point,i==selected ? 4 : 2,rgba(active ? 0x141215ff : 0xfff3ecff));
    }
}
