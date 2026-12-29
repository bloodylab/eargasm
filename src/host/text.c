// Keep platform headers isolated from the graphics ABI.
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#ifdef __APPLE__
#include <CoreText/CoreText.h>
#include <math.h>

// Keep just the last edited line on the UI thread. Core Text indexes UTF-16
// code units, while the editor exchanges offsets in the original UTF-8 bytes.
static struct {
    char bytes[1024];
    size_t count;
    int pixels;
    CFStringRef text;
    CTLineRef line;
    double shift;
} input;

static int shape_input(const char *s,size_t n,int pixels) {
    if (!n || n>sizeof input.bytes) return 0;
    if (input.pixels==pixels && input.count==n && !memcmp(input.bytes,s,n)) return 1;
    CFStringRef text=CFStringCreateWithBytes(NULL,(const UInt8 *)s,n,kCFStringEncodingUTF8,false);
    if (!text) return 0;
    CTFontRef font=CTFontCreateUIFontForLanguage(kCTFontUIFontSystem,pixels,NULL);
    if (!font) { CFRelease(text); return 0; }
    const void *key=kCTFontAttributeName, *value=font;
    CFDictionaryRef attrs=CFDictionaryCreate(NULL,&key,&value,1,&kCFTypeDictionaryKeyCallBacks,&kCFTypeDictionaryValueCallBacks);
    CFRelease(font);
    if (!attrs) { CFRelease(text); return 0; }
    CFAttributedStringRef styled=CFAttributedStringCreate(NULL,text,attrs);
    CFRelease(attrs);
    if (!styled) { CFRelease(text); return 0; }
    CTLineRef line=CTLineCreateWithAttributedString(styled);
    CFRelease(styled);
    if (!line) { CFRelease(text); return 0; }
    if (input.line) CFRelease(input.line);
    if (input.text) CFRelease(input.text);
    memcpy(input.bytes,s,n);
    input.count=n;
    input.pixels=pixels;
    input.text=text;
    input.line=line;
    // Trailing whitespace on a right-to-left line lies left of its pen.
    input.shift=fmax(0,-CTLineGetOffsetForStringIndex(line,CFStringGetLength(text),NULL));
    return 1;
}

double eg_input_width(const char *s,size_t n,int pixels,double *shift) {
    if (!shape_input(s,n,pixels)) return 0;
    *shift=input.shift;
    return CTLineGetTypographicBounds(input.line,NULL,NULL,NULL);
}

double eg_input_offset(const char *s,size_t n,int pixels,size_t at) {
    if (at>n || !shape_input(s,n,pixels)) return 0;
    CFIndex index=0;
    for (size_t i=0;i<at;i++) {
        unsigned char c=s[i];
        if ((c&0xc0)!=0x80) index+=c>=0xf0 ? 2 : 1;
    }
    if (index<CFStringGetLength(input.text))
        index=CFStringGetRangeOfComposedCharactersAtIndex(input.text,index).location;
    return input.shift+CTLineGetOffsetForStringIndex(input.line,index,NULL);
}

size_t eg_input_index(const char *s,size_t n,int pixels,double x) {
    if (!shape_input(s,n,pixels)) return 0;
    CGFloat hit=x-input.shift;
    CFIndex index=CTLineGetStringIndexForPosition(input.line,CGPointMake(hit,0));
    if (index<=0) return 0;
    if (index>=CFStringGetLength(input.text)) return n;
    CFRange cluster=CFStringGetRangeOfComposedCharactersAtIndex(input.text,index);
    if (index!=cluster.location) {
        CGFloat a=CTLineGetOffsetForStringIndex(input.line,cluster.location,NULL);
        CGFloat b=CTLineGetOffsetForStringIndex(input.line,cluster.location+cluster.length,NULL);
        index=cluster.location+(fabs(hit-a)<fabs(hit-b) ? 0 : cluster.length);
    }
    CFIndex bytes=0;
    CFStringGetBytes(input.text,CFRangeMake(0,index),kCFStringEncodingUTF8,0,false,NULL,0,&bytes);
    return (size_t)bytes;
}
#else
#ifdef _WIN32
#include "windows/text.h"
#include "windows/accounts.h"
#else
#include "linux/text.h"
#endif
int eg_raster(const char *s, int length, int px, int bold, int width, int height, unsigned char *rgba) {
    return platform_text(s,length,px,bold,width,height,rgba);
}
#endif
