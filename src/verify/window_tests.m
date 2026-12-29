#import <AppKit/AppKit.h>
#include <assert.h>

void eg_window_buttons(void *, int, int);
void eg_mac_compact(void *, int, int);

NSRect eg_resize_frame(NSRect, NSSize, NSPoint, int, int, NSEventModifierFlags);

void eg_resize_monitor(void *);
int eg_wheel_ready(void);
int eg_wheel_direct(void);
double eg_wheel(void);

void eg_mac_wheel(NSEvent *);

static void send_wheel(CGScrollEventUnit unit,int y,int x) {
    CGEventRef wheel=CGEventCreateScrollWheelEvent(NULL,unit,2,y,x);
    assert(wheel);
    eg_mac_wheel([NSEvent eventWithCGEvent:wheel]);
    CFRelease(wheel);
}

static void wheel_cases(NSWindow *window) {
    eg_resize_monitor((__bridge void *)window);
    send_wheel(kCGScrollEventUnitPixel,-7,0);
    send_wheel(kCGScrollEventUnitPixel,-7,0);
    send_wheel(kCGScrollEventUnitPixel,0,50);
    assert(eg_wheel_ready() && eg_wheel_direct());
    assert(eg_wheel()==-14 && !eg_wheel_ready() && !eg_wheel_direct());
    send_wheel(kCGScrollEventUnitLine,2,0);
    assert(!eg_wheel_direct() && eg_wheel()==76);
    send_wheel(kCGScrollEventUnitPixel,13,0);
    eg_resize_monitor(NULL);
    assert(!eg_wheel_ready() && eg_wheel()==0);
}

static void resize_cases(void) {
    NSRect original=NSMakeRect(-1200,120,980,740);
    NSSize minimum=NSMakeSize(840,590);
    for (int x=-1;x<=1;x++) for (int y=-1;y<=1;y++) {
        if (!x && !y) continue;
        NSRect shrunk=eg_resize_frame(original,minimum,NSMakePoint(-400*x,-400*y),x,y,0);
        assert(NSWidth(shrunk)==(x ? 840 : 980) && NSHeight(shrunk)==(y ? 590 : 740));
        assert(x<0 ? NSMaxX(shrunk)==NSMaxX(original) : NSMinX(shrunk)==NSMinX(original));
        assert(y<0 ? NSMaxY(shrunk)==NSMaxY(original) : NSMinY(shrunk)==NSMinY(original));
        NSPoint drag=NSMakePoint(90*x,70*y);
        NSRect center=eg_resize_frame(original,minimum,drag,x,y,NSEventModifierFlagOption);
        assert(NSMidX(center)==NSMidX(original) && NSMidY(center)==NSMidY(original));
        assert(NSWidth(center)==(x ? 1160 : 980) && NSHeight(center)==(y ? 880 : 740));
        NSRect ratio=eg_resize_frame(original,minimum,drag,x,y,NSEventModifierFlagShift);
        assert(fabs(NSWidth(ratio)*740-NSHeight(ratio)*980)<=490);
    }
    NSRect mini=eg_resize_frame(original,NSMakeSize(510,126),NSMakePoint(-900,700),1,-1,0);
    assert(NSWidth(mini)==510 && NSHeight(mini)==126);
}

// Moving a button outside the native titlebar can leave it visible but inert.
int main(void) {
    @autoreleasepool {
        [NSApplication sharedApplication];
        resize_cases();
        NSWindow *window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,1240,792)
            styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskResizable | NSWindowStyleMaskClosable |
                      NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskFullSizeContentView
            backing:NSBackingStoreBuffered defer:NO];
        wheel_cases(window);
        window.titleVisibility = NSWindowTitleHidden;
        window.titlebarAppearsTransparent = YES;
        void *handle = (__bridge void *)window;
        window.collectionBehavior = NSWindowCollectionBehaviorFullScreenPrimary;
        NSSize maximum = window.contentMaxSize;
        eg_mac_compact(handle,0,0);
        const NSSize shapes[] = {{510,126},{360,474},{360,390},{510,258}};
        for (int n=0; n<4; n++) {
            NSSize shape = shapes[n];
            [window setContentSize:shape];
            eg_mac_compact(handle,shape.width,shape.height);
            eg_mac_compact(handle,shape.width,shape.height);
            assert(window.collectionBehavior & NSWindowCollectionBehaviorFullScreenNone);
            assert(!(window.styleMask & NSWindowStyleMaskResizable));
            assert(![window standardWindowButton:NSWindowZoomButton].enabled);
            assert(NSEqualSizes(window.contentMinSize,shape));
            assert(NSEqualSizes(window.contentMaxSize,shape));
            eg_mac_compact(handle,0,0);
            assert(NSEqualSizes(window.contentMaxSize,maximum));
            assert(window.styleMask & NSWindowStyleMaskResizable);
            assert(window.collectionBehavior == NSWindowCollectionBehaviorFullScreenPrimary);
        }
        const NSWindowButton roles[] = {NSWindowCloseButton,NSWindowMiniaturizeButton,NSWindowZoomButton};
        const int widths[] = {1240,840,510,1140};
        for (int j=0; j<4; j++) {
            int w = widths[j], compact = w < 1050, cy = w < 840 ? 25 : 28;
            [window setContentSize:NSMakeSize(w,w < 840 ? 126 : 640)];
            [window layoutIfNeeded];
            eg_window_buttons((__bridge void *)window,compact,cy);
            NSView *content = window.contentView;
            NSView *root = content.superview;
            CGFloat y = NSMaxY([content convertRect:content.bounds toView:nil]) - cy;
            for (int i=0; i<3; i++) {
                CGFloat x = compact ? 23+20*i : 30+23*i;
                for (int dy=-4; dy<=4; dy+=4) {
                    assert([root hitTest:NSMakePoint(x,y+dy)] == [window standardWindowButton:roles[i]]);
                }
            }
            // The transparent toolbar must leave the app's own controls clickable.
            assert([root hitTest:NSMakePoint(255,y)] == content);
        }
    }
}
