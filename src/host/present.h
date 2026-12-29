static bool fastScroll;
void eg_scroll_pacing(int active) { fastScroll=active!=0; }

#ifdef __APPLE__
#include <mach/mach_time.h>
#endif
static bool text_cursor;
void eg_text_cursor(void) { text_cursor=true; }

void eg_present(void) {
    static bool was_text;
    if (text_cursor!=was_text) SetMouseCursor(text_cursor ? MOUSE_CURSOR_IBEAM : MOUSE_CURSOR_DEFAULT);
    was_text=text_cursor;
    text_cursor=false;
    EndDrawing();
#ifdef __APPLE__
    // On ProMotion, the OpenGL swap interval can alternate between short
    // and long frames. Pace submissions against an absolute host deadline.
    static uint64_t deadline, interval, ticks;
    static long maximum;
    static int monitor = -1;
    int index=GetCurrentMonitor();
    if (!ticks || monitor!=index) {
        monitor=index;
        id window=(id)GetWindowHandle();
        id (*get)(id,SEL)=(id (*)(id,SEL))objc_msgSend;
        long (*rate)(id,SEL)=(long (*)(id,SEL))objc_msgSend;
        id screen=get(window,sel_registerName("screen"));
        maximum=rate(screen,sel_registerName("maximumFramesPerSecond"));
        if (maximum<30 || maximum>240) maximum=60;
        mach_timebase_info_data_t info;
        mach_timebase_info(&info);
        ticks=(1000000000ULL*info.denom)/info.numer;
    }
    // Increase the cadence only while a list moves. The normal clock and
    // the user's 30 Hz limit remain independent of the display maximum.
    long cap=fastScroll ? 120 : 60;
    uint64_t step=ticks/(maximum<cap ? maximum : cap);
    if (interval!=step) {
        interval=step;
        deadline=0;
    }
    uint64_t now=mach_absolute_time();
    if (!deadline || deadline+interval<=now) deadline=now;
    else mach_wait_until(deadline);
    deadline+=interval;
#endif
}
