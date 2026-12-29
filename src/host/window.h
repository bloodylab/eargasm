#ifdef __APPLE__
extern int eg_mac_full(void *);
extern void eg_mac_toggle(void *);
extern void eg_mac_compact(void *,int,int);
extern int eg_mac_layout_changed(void);
#endif
int eg_fullscreen(void) {
    if (!IsWindowReady()) return 0;
#ifdef __APPLE__
    return eg_mac_full(GetWindowHandle());
#else
    return IsWindowFullscreen() || IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
#endif
}
void eg_toggle_fullscreen(void) {
#ifdef __APPLE__
    eg_mac_toggle(GetWindowHandle());
#else
    ToggleBorderlessWindowed();
#endif
}

// A press and release can both arrive during glfwWaitEventsTimeout or an
// AppKit Space animation. Sample the press queue once per frame, independently
// of the held state. Text input continues to use the Unicode character queue.
static bool pressedKeys[KEY_KB_MENU+1];
static int read_presses(void) {
    memset(pressedKeys,0,sizeof pressedKeys);
    int any=0;
    for (int key; (key=GetKeyPressed())!=0;) {
        if (key>0 && key<=KEY_KB_MENU) pressedKeys[key]=true;
        any=1;
    }
    return any;
}
bool eg_pressed(int key) {
    return key>0 && key<=KEY_KB_MENU && pressedKeys[key];
}

// Only the foreground layer sees the frame's pointer. Keep the actual input
// intact so a sheet can use the same press, drag and release after painting.
static bool pointer_blocked;
void eg_block_pointer(bool blocked) { pointer_blocked=blocked; }
int eg_pointer_x(void) { return pointer_blocked ? -32768 : GetMouseX(); }
int eg_pointer_y(void) { return pointer_blocked ? -32768 : GetMouseY(); }
bool eg_pointer_press(int button) { return !pointer_blocked && IsMouseButtonPressed(button); }
bool eg_pointer_down(int button) { return !pointer_blocked && IsMouseButtonDown(button); }
bool eg_pointer_up(int button) { return !pointer_blocked && IsMouseButtonReleased(button); }
