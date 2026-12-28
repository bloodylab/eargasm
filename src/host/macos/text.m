#import <AppKit/AppKit.h>
#import <CoreText/CoreText.h>

// System shaping handles bidirectional text, combining marks, emoji and font
// fallback. Keep the same optical size and weight throughout the interface.
int eg_raster(const char *s, int length, int px, int bold, int maxWidth, int height, unsigned char *rgba) {
    @autoreleasepool {
        NSString *text = [[NSString alloc] initWithBytes:s length:length encoding:NSUTF8StringEncoding];
        if (!text.length) return 0;
        NSDictionary *attrs = @{
            NSFontAttributeName: [NSFont systemFontOfSize:px weight:bold ? NSFontWeightSemibold : NSFontWeightRegular],
            NSForegroundColorAttributeName: NSColor.whiteColor
        };
        NSAttributedString *value = [[NSAttributedString alloc] initWithString:text attributes:attrs];
        CTLineRef line = CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)value);
        CGFloat width = CTLineGetTypographicBounds(line, NULL, NULL, NULL);
        if (width > maxWidth && rgba) {
            NSAttributedString *mark = [[NSAttributedString alloc] initWithString:@"…" attributes:attrs];
            CTLineRef token = CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)mark);
            CTLineRef clipped = CTLineCreateTruncatedLine(line, maxWidth, kCTLineTruncationEnd, token);
            CFRelease(token);
            CFRelease(line);
            if (!clipped) return 0;
            line = clipped;
        }
        int used = MIN(maxWidth, (int)ceil(width) + (rgba ? 2 : 0));
        if (rgba) {
            CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
            CGContextRef ctx = CGBitmapContextCreate(rgba, maxWidth, height, 8, maxWidth * 4, space,
                kCGBitmapByteOrder32Big | kCGImageAlphaPremultipliedLast);
            CGColorSpaceRelease(space);
            if (!ctx) { CFRelease(line); return 0; }
            CGContextSetTextPosition(ctx, 0, height - px);
            CTLineDraw(line, ctx);
            CGContextRelease(ctx);
            for (int row = 0; row < height; row++) {
                for (int x = 0; x < used; x++) {
                    unsigned char *p = rgba + 4 * (row * maxWidth + x);
                    p[0] = p[1] = p[2] = 255;
                }
            }
        }
        CFRelease(line);
        return used;
    }
}
