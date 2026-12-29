// Input fields use the shaped line's origin, including leading spaces.
// The caller clips the viewport and supplies the same origin for hit testing.
#pragma once
enum { INPUT_BYTES=1024 };

#ifdef __APPLE__
extern double eg_input_width(const char *,size_t,int,double *);
extern double eg_input_offset(const char *,size_t,int,size_t);
extern size_t eg_input_index(const char *,size_t,int,double);
#else
// Cache measured prefixes for the current field. The system backends on
// these platforms expose widths, not the caret positions of individual runs.
static struct {
    char text[INPUT_BYTES+1];
    int pixels,rtl,widths[INPUT_BYTES+1];
} prefixes;

static int input_rtl(const char *s) {
    while (*s) {
        int bytes;
        int cp=GetCodepointNext(s,&bytes);
        if (bytes<=0) break;
        if ((cp>=0x590 && cp<0x900) || (cp>=0xfb1d && cp<=0xfdff) || (cp>=0xfe70 && cp<=0xfefc)) return 1;
        if ((cp>='a' && cp<='z') || (cp>='A' && cp<='Z') || (cp>=0xc0 && cp<0x590)) break;
        s+=bytes;
    }
    return 0;
}

static int prefix_width(size_t at) {
    if (!at) return 0;
    int *cached=&prefixes.widths[at];
    if (*cached<0) {
        int px=prefixes.pixels;
        *cached=eg_raster(prefixes.text,(int)at,px,0,1048576,(px*3+1)/2,NULL);
        if (!*cached) {
            fallback_fonts();
            char save=prefixes.text[at];
            prefixes.text[at]=0;
            *cached=(int)roundf(MeasureTextEx(fonts[0],prefixes.text,px*1.28f,0).x);
            prefixes.text[at]=save;
        }
    }
    return *cached;
}

static double eg_input_width(const char *s,size_t n,int pixels,double *shift) {
    *shift=0;
    if (prefixes.pixels!=pixels || strcmp(prefixes.text,s)) {
        memcpy(prefixes.text,s,n+1);
        prefixes.pixels=pixels;
        prefixes.rtl=input_rtl(s);
        memset(prefixes.widths,-1,sizeof prefixes.widths);
    }
    return prefix_width(n);
}

static double eg_input_offset(const char *s,size_t n,int pixels,size_t at) {
    double shift;
    double width=eg_input_width(s,n,pixels,&shift);
    // An isolated Arabic letter can be wider than its joined form.
    double before=fmin(width,prefix_width(at));
    return prefixes.rtl ? width-before : before;
}

static size_t eg_input_index(const char *s,size_t n,int pixels,double x) {
    double shift;
    double width=eg_input_width(s,n,pixels,&shift);
    if (prefixes.rtl) x=width-x;
    if (x<=0) return 0;
    if (x>=width) return n;
    size_t lo=0,hi=n;
    while (lo<hi) {
        size_t mid=(hi+lo)/2;
        while (mid>lo && ((unsigned char)s[mid]&0xc0)==0x80) --mid;
        size_t next=mid+1;
        while (next<n && ((unsigned char)s[next]&0xc0)==0x80) ++next;
        if (2*x<prefix_width(mid)+prefix_width(next)) hi=mid;
        else lo=next;
    }
    return lo;
}
#endif

static const char *input_string(const char *p,size_t n,int px) {
    return n && n<=INPUT_BYTES && px>=1 && px<=100 ? cstring(p,n) : "";
}

int eg_text_width(const char *p,size_t n,int px) {
    const char *s=input_string(p,n,px);
    if (!*s) return 0;
    int scale=text_density();
    double shift;
    return (int)round(eg_input_width(s,n,px*scale,&shift)/scale);
}

int eg_text_x(const char *p,size_t n,int px,uint64_t at) {
    const char *s=input_string(p,n,px);
    if (!*s) return 0;
    if (at>n) at=n;
    while (at && at<n && ((unsigned char)s[at]&0xc0)==0x80) --at;
    int scale=text_density();
    return (int)round(eg_input_offset(s,n,px*scale,at)/scale);
}

uint64_t eg_text_hit(const char *p,size_t n,int px,int x) {
    const char *s=input_string(p,n,px);
    if (!*s) return 0;
    int scale=text_density();
    return eg_input_index(s,n,px*scale,(double)x*scale);
}

void eg_input_text(const char *p,size_t n,int x,int cy,int px,uint32_t color) {
    const char *s=input_string(p,n,px);
    if (!*s) return;
    int scale=text_density();
    double shift=0;
    int width=(int)ceil(eg_input_width(s,n,px*scale,&shift)/scale)+2;
    int height=(px*scale*3+1)/2;
    int limit=LABEL_BYTES/(4*height);
    Label *label=cached_label(s,n,px,0,width,limit<16384 ? limit : 16384);
    if (label) {
        Rectangle ink=label->ink;
        draw_label(label,x+(float)shift/scale,cy-(ink.y+.5f*ink.height)/scale,rgba(color));
    } else {
        fallback_fonts();
        DrawTextEx(fonts[0],s,(Vector2){x,cy-px*.64f},px*1.28f,0,rgba(color));
    }
}
