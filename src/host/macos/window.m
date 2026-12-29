#import <AppKit/AppKit.h>
#include "../wheel.h"

// All fullscreen entry points belong to AppKit. GLFW retains its delegate.
// A failed system transition may omit the matching did-enter/exit event.
static NSArray *screenObservers;
static NSTimeInterval transitioningUntil;
static BOOL resizePending, needsLayout, compactActive;
static BOOL transitioning(void) {
    return transitioningUntil > NSProcessInfo.processInfo.systemUptime;
}
int eg_mac_full(void *handle) {
    NSWindow *window=(__bridge NSWindow *)handle;
    return (window.styleMask & NSWindowStyleMaskFullScreen) || transitioning();
}
void eg_mac_toggle(void *handle) {
    NSWindow *window=(__bridge NSWindow *)handle;
    if (!transitioning() && !(window.collectionBehavior & NSWindowCollectionBehaviorFullScreenNone))
        [window toggleFullScreen:nil];
}
void eg_mac_compact(void *handle, int width, int height) {
    NSWindow *window=(__bridge NSWindow *)handle;
    static NSWindowCollectionBehavior normal;
    static NSSize normalMax;
    static BOOL resizable, zoom;
    if (!window || (!width && !compactActive)) return;
    resizePending=NO;
    needsLayout=YES;
    if (width) {
        if (!compactActive) {
            normal=window.collectionBehavior;
            normalMax=window.contentMaxSize;
            resizable=(window.styleMask & NSWindowStyleMaskResizable)!=0;
            zoom=[window standardWindowButton:NSWindowZoomButton].enabled;
        }
        compactActive=YES;
        window.collectionBehavior=NSWindowCollectionBehaviorFullScreenNone |
                                  NSWindowCollectionBehaviorFullScreenDisallowsTiling;
        window.styleMask &= ~NSWindowStyleMaskResizable;
        window.contentMinSize=NSMakeSize(width,height);
        window.contentMaxSize=window.contentMinSize;
        [window standardWindowButton:NSWindowZoomButton].enabled=NO;
    } else {
        compactActive=NO;
        window.contentMaxSize=normalMax;
        if (resizable) window.styleMask |= NSWindowStyleMaskResizable;
        window.collectionBehavior=normal;
        [window standardWindowButton:NSWindowZoomButton].enabled=zoom;
    }
}
int eg_mac_layout_changed(void) {
    BOOL changed=needsLayout;
    needsLayout=NO;
    return changed;
}
static void observeScreen(NSWindow *window) {
    NSNotificationCenter *center=NSNotificationCenter.defaultCenter;
    for (id observer in screenObservers) [center removeObserver:observer];
    screenObservers=nil;
    compactActive=NO;
    transitioningUntil=0;
    needsLayout=YES;
    if (!window) return;
    NSMutableArray *tokens=[NSMutableArray array];
    for (NSString *name in @[NSWindowWillEnterFullScreenNotification,NSWindowWillExitFullScreenNotification,
            NSWindowDidEnterFullScreenNotification,NSWindowDidExitFullScreenNotification]) {
        [tokens addObject:[center addObserverForName:name object:window queue:nil usingBlock:^(NSNotification *note) {
            BOOL starting=[note.name isEqual:NSWindowWillEnterFullScreenNotification] ||
                          [note.name isEqual:NSWindowWillExitFullScreenNotification];
            transitioningUntil=starting ? NSProcessInfo.processInfo.systemUptime+5 : 0;
            // Our empty toolbar only expands the windowed traffic-light hit
            // region. AppKit otherwise pins a blank 66-point strip over Search.
            if ([note.name isEqual:NSWindowWillEnterFullScreenNotification]) {
                NSWindow *owner=note.object;
                owner.toolbar=nil;
            }
            resizePending=NO;
            needsLayout=YES;
        }]];
    }
    screenObservers=tokens;
}

// Keep AppKit's buttons and tracking areas. Convert through the window's
// coordinates so neither the orientation nor the origin of the native
// titlebar view is assumed. The system owns placement in full screen.
void eg_window_buttons(void *handle, int compact, int header) {
    NSWindow *window = (__bridge NSWindow *)handle;
    if (!window || eg_mac_full(handle)) return;
    NSView *content = window.contentView;
    if (!content || NSHeight(content.bounds) < 80) return;
    // The titlebar hit region must contain the entire row, including the
    // lower half of each standard button. Keep the full-size content visible.
    if (!window.toolbar) {
        NSToolbar *bar = [[NSToolbar alloc] initWithIdentifier:@"EargasmWindowControls"];
        if (@available(macOS 11.0, *)) {
            window.toolbarStyle = NSWindowToolbarStyleUnified;
            window.titlebarSeparatorStyle = NSTitlebarSeparatorStyleNone;
        }
        window.toolbar = bar;
        [window layoutIfNeeded];
    }
    NSWindowButton roles[] = {NSWindowCloseButton, NSWindowMiniaturizeButton, NSWindowZoomButton};
    CGFloat top = NSMaxY([content convertRect:content.bounds toView:nil]);
    for (int i=0; i<3; ++i) {
        NSButton *button = [window standardWindowButton:roles[i]];
        NSView *host = button.superview;
        if (!host || button.hidden) continue;
        NSPoint center = NSMakePoint(compact ? 23+20*i : 30+23*i, top-header);
        center = [host convertPoint:center fromView:nil];
        NSRect frame = button.frame;
        NSRect visible = NSIntersectionRect(host.visibleRect,host.bounds);
        if (NSHeight(visible)<NSHeight(frame) || NSWidth(visible)<NSWidth(frame)) continue;
        CGFloat x = round(center.x - NSWidth(frame)/2);
        CGFloat y = round(center.y - NSHeight(frame)/2);
        y = MAX(NSMinY(visible),MIN(y,NSMaxY(visible)-NSHeight(frame)));
        if (x != frame.origin.x || y != frame.origin.y) [button setFrameOrigin:NSMakePoint(x,y)];
    }
}

// AppKit's modal edge tracking blocks the renderer inside sendEvent:.
// Queue the latest requested frame and apply it before Blood measures the
// window. No nested input polling or drawing from an AppKit callback.
static id resizeMonitor;
static NSRect requestedFrame;


NSRect eg_resize_frame(NSRect start, NSSize minimum, NSPoint delta, int horizontal, int vertical, NSEventModifierFlags flags) {
    BOOL centered=(flags & NSEventModifierFlagOption)!=0;
    CGFloat factor=centered ? 2 : 1;
    CGFloat w=NSWidth(start), h=NSHeight(start);
    CGFloat dw=factor*horizontal*delta.x, dh=factor*vertical*delta.y;
    if ((flags & NSEventModifierFlagShift) && w>0 && h>0) {
        CGFloat scale=1+(fabs(dw)*h>fabs(dh)*w ? dw/w : dh/h);
        scale=MAX(scale,MAX(minimum.width/w,minimum.height/h));
        dw=w*(scale-1);
        dh=h*(scale-1);
    }
    NSRect result=start;
    result.size.width=MAX(minimum.width,round(w+dw));
    result.size.height=MAX(minimum.height,round(h+dh));
    if (centered || !horizontal) result.origin.x+=round((w-NSWidth(result))/2);
    else if (horizontal<0) result.origin.x=NSMaxX(start)-NSWidth(result);
    if (centered || !vertical) result.origin.y+=round((h-NSHeight(result))/2);
    else if (vertical<0) result.origin.y=NSMaxY(start)-NSHeight(result);
    return result;
}

static BOOL canResize(NSWindow *window) {
    return (window.styleMask & NSWindowStyleMaskResizable) &&
           !eg_mac_full((__bridge void *)window) && !window.attachedSheet;
}

void eg_resize_apply(void *handle) {
    if (!resizePending) return;
    resizePending=NO;
    NSWindow *window=(__bridge NSWindow *)handle;
    if (!canResize(window)) return;
    NSRect next=[window constrainFrameRect:requestedFrame toScreen:window.screen];
    if (!NSEqualRects(next,window.frame)) [window setFrame:next display:NO];
}

// AppKit supplies acceleration and momentum in logical points. Read
// these before GLFW converts precise input to wheel ticks.
void eg_mac_wheel(NSEvent *event) {
    BOOL precise=event.hasPreciseScrollingDeltas;
    collect_wheel(event.scrollingDeltaY*(precise ? 1. : 38.),precise);
}

void eg_resize_monitor(void *handle) {
    eg_wheel();
    observeScreen((__bridge NSWindow *)handle);
    if (resizeMonitor) {
        [NSEvent removeMonitor:resizeMonitor];
        resizeMonitor=nil;
    }
    resizePending=NO;
    if (!handle) return;
    __weak NSWindow *owner=(__bridge NSWindow *)handle;
    __block NSRect original=NSZeroRect;
    __block NSPoint down=NSZeroPoint;
    __block int horizontal=0,vertical=0;
    NSEventMask mask=NSEventMaskScrollWheel|NSEventMaskLeftMouseDown|NSEventMaskLeftMouseUp|NSEventMaskLeftMouseDragged;
    resizeMonitor=[NSEvent addLocalMonitorForEventsMatchingMask:mask handler:^NSEvent *(NSEvent *event) {
        NSWindow *window=owner;
        if (!window) return event;
        if (event.type==NSEventTypeScrollWheel) {
            // Some synthetic and accessibility scroll events have only a
            // screen location. Never consume a wheel over another window.
            BOOL ours=event.window==window;
            if (!event.window && window.isVisible) {
                ours=[NSWindow windowNumberAtPoint:event.locationInWindow
                    belowWindowWithWindowNumber:0]==window.windowNumber;
            }
            if (ours && !window.attachedSheet) eg_mac_wheel(event);
            return event;
        }
        if (event.type==NSEventTypeLeftMouseDown) {
            horizontal=vertical=0;
            // Keep native double-click zoom, titlebar buttons and content
            // gestures. AppKit also delivers hits just outside the frame.
            if (event.window!=window || event.clickCount>1 || !canResize(window) ||
                (event.modifierFlags & NSEventModifierFlagControl)) return event;
            original=window.frame;
            down=[window convertPointToScreen:event.locationInWindow];
            CGFloat x=down.x-NSMinX(original),y=down.y-NSMinY(original);
            CGFloat w=NSWidth(original),h=NSHeight(original);
            if (MIN(x,w-x)>5 && MIN(y,h-y)>5) return event;
            horizontal=x<=14 ? -1 : x>=w-14 ? 1 : 0;
            vertical=y<=14 ? -1 : y>=h-14 ? 1 : 0;
            return nil;
        }
        if (!horizontal && !vertical) return event;
        if (!canResize(window)) {
            horizontal=vertical=0;
            return event;
        }
        NSPoint point=event.window ? [event.window convertPointToScreen:event.locationInWindow] : event.locationInWindow;
        NSPoint delta=NSMakePoint(point.x-down.x,point.y-down.y);
        requestedFrame=eg_resize_frame(original,window.contentMinSize,delta,horizontal,vertical,event.modifierFlags);
        resizePending=YES;
        if (event.type==NSEventTypeLeftMouseUp) horizontal=vertical=0;
        return nil;
    }];
}
