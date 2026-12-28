// Only moving or hovered controls occupy a slot. A window resize, scroll or
// navigation retires missing rectangles on the following frame.
typedef struct {
    int x,y,w,h,kind;
    bool used,seen,hot;
    double changed,press;
    float start;
} Response;
static struct {
    Response slots[16];
    double now;
    bool enabled,pressed,moving;
    Shader shader;
    int cells,beat,ink;
} feedback;

static void feedback_open(void) {
    feedback.shader=LoadShader(NULL,"assets/heart.fs");
    feedback.cells=GetShaderLocation(feedback.shader,"cells");
    feedback.beat=GetShaderLocation(feedback.shader,"beat");
    feedback.ink=GetShaderLocation(feedback.shader,"ink");
}
static void feedback_close(void) {
    release_shader(&feedback.shader);
    memset(&feedback,0,sizeof feedback);
}
void eg_feedback_frame(double now,bool enabled,bool pressed) {
    for (int i=0;i<16;i++) {
        Response *s=&feedback.slots[i];
        if (!enabled || !s->seen || now<feedback.now) s->used=false;
        s->seen=false;
    }
    feedback.now=now;
    feedback.enabled=enabled;
    feedback.pressed=pressed;
    feedback.moving=false;
}
int eg_feedback_moving(void) { return feedback.moving; }

static float smooth_unit(double elapsed,double span) {
    float t=(float)fmin(1.0,fmax(0.0,elapsed/span));
    return t*t*(3-2*t);
}
static float approach(Response *s) {
    float t=smooth_unit(feedback.now-s->changed,s->hot ? .115 : .155);
    return s->start+((s->hot ? 1.f : 0.f)-s->start)*t;
}
static float response_level(int x,int y,int w,int h,int kind,bool hot,float *press) {
    if (!feedback.enabled) return hot;
    Response *s=NULL,*vacant=NULL;
    for (int i=0;i<16;i++) {
        Response *slot=&feedback.slots[i];
        if (!slot->used) { vacant=slot; continue; }
        if (slot->x==x && slot->y==y && slot->w==w && slot->h==h && slot->kind==kind) {
            s=slot;
            break;
        }
    }
    if (!s) {
        if (!hot || !vacant) return hot;
        s=vacant;
        *s=(Response){.x=x,.y=y,.w=w,.h=h,.kind=kind,.used=true,.press=-1};
    }
    s->seen=true;
    if (hot!=s->hot) {
        s->start=approach(s);
        s->changed=feedback.now;
        s->hot=hot;
    }
    if (hot && feedback.pressed) s->press=feedback.now;
    double age=feedback.now-s->press;
    if (age<.20) *press=age<.055 ? smooth_unit(age,.055) : 1-smooth_unit(age-.055,.145);
    float level=approach(s);
    if (age<.20 || level!=(float)hot) feedback.moving=true;
    else if (!hot) s->used=false;
    return level;
}

// Resolve both colors in the current palette before blending. Zero is a
// transparent state with the same RGB as the highlighted surface.
float eg_response(int x,int y,int w,int h,int radius,uint32_t base,uint32_t over,int kind,bool hot) {
    if (w<=0 || h<=0) return 1;
    float press=0;
    float t=response_level(x,y,w,h,kind,hot,&press);
    Color color=rgba(over);
    if (base) color=ColorLerp(rgba(base),color,t);
    else color.a=(unsigned char)roundf(color.a*t);
    if (color.a) {
        float inset=press*(kind==4 ? .45f : 1.15f);
        if (glass.enabled && kind) {
            lens(x+inset,y+inset,w-2*inset,h-2*inset,radius,kind,color);
        } else {
            DrawRectangleRounded((Rectangle){x+inset,y+inset,w-2*inset,h-2*inset},
                fminf(1,2.f*radius/(w<h?w:h)),10,color);
        }
    }
    return feedback.enabled ? 1.f+.055f*t-.145f*press : 1.f;
}
void eg_symbol(int id,int x,int y,int size,uint32_t color,float scale) {
    control_symbol(id,x+.5f*size,y+.5f*size,size*scale,rgba(color));
}

// The two atlas cells use independent ink centers. The expanded quad leaves
// room for the accent outside the glyph without growing the hit rectangle.
void eg_heart(int x,int y,int size,int id,float t,float scale,uint32_t outline,uint32_t accentColor) {
    const int line=4,full=5;
    bool liked=id==full;
    if (t>=1 || !feedback.enabled || feedback.beat<0 || feedback.cells<0 || feedback.ink<0) {
        eg_symbol(id,x,y,size,liked ? accentColor : outline,scale);
        return;
    }
    feedback.moving=true;
    Rectangle a=icon_ink[line],b=icon_ink[full];
    float cells[]={64*line+a.x+a.width/2,a.y+a.height/2,64*full+b.x+b.width/2,b.y+b.height/2};
    float beat[]={t,scale,liked ? 1.f : 0.f};
    Color base=rgba(outline);
    float ink[]={base.r/255.f,base.g/255.f,base.b/255.f};
    SetShaderValue(feedback.shader,feedback.cells,cells,SHADER_UNIFORM_VEC4);
    SetShaderValue(feedback.shader,feedback.beat,beat,SHADER_UNIFORM_VEC3);
    SetShaderValue(feedback.shader,feedback.ink,ink,SHADER_UNIFORM_VEC3);
    BeginShaderMode(feedback.shader);
    DrawTexturePro(icons,(Rectangle){0,0,icons.width,icons.height},
        (Rectangle){x-.5f*size,y-.5f*size,2*size,2*size},(Vector2){0},0,rgba(accentColor));
    EndShaderMode();
}

// Fade the handle without smoothing the value or changing the drag region.
void eg_slider_handle(int x,int y,int width,int offset,bool hot,uint32_t color) {
    float press=0;
    float t=response_level(x,y,width,5,-1,hot,&press);
    if (t>0) DrawCircleV((Vector2){x+offset+.5f,y+2.5f},2.5f+3*t-.6f*press,Fade(rgba(color),t));
}
