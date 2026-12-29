// Native menus publish command numbers to the Blood event loop. They never
// access a player or mutate the mixer from an OS callback.
#include <stdint.h>
#include <stddef.h>
#include <stdatomic.h>
#include <string.h>
static atomic_int pending;
typedef struct { int command; const char *label, *key; } Entry;
static const Entry entries[] = {
    {0,"Eargasm",""},{36,"Check for Updates...",""},{1,"Settings...",","},{2,"Keyboard Shortcuts",""},{3,"Quit Eargasm","q"},
    {0,"File",""},{4,"Add Music...","o"},{5,"New Playlist","n"},{6,"Search","k"},
    {0,"Playback",""},{7,"Play or Pause",""},{8,"Previous Track",""},{9,"Next Track",""},
    {10,"Shuffle",""},{11,"Repeat",""},{12,"Mute",""},{13,"Sleep Timer",""},
    {0,"View",""},{14,"Home","1"},{15,"Search","2"},{16,"Library","3"},{17,"Discover","4"},
    {18,"Now Playing",""},{19,"Queue","l"},{20,"Lyrics","y"},{21,"Mini Player","m"},
    {22,"Full Screen",""},{23,"Change Stage",""},{24,"Change Backdrop",""},
    {0,"Window",""},{25,"Minimize",""},{26,"Zoom",""},{27,"Show Eargasm",""},
};
#define COUNT (sizeof entries / sizeof *entries)
#ifdef __APPLE__
#include <objc/message.h>
#include <objc/runtime.h>
#define SELNAME(x) sel_registerName(x)
static id object(id obj,const char *op) {
    return ((id(*)(id,SEL))objc_msgSend)(obj,SELNAME(op));
}
static void put(id obj,const char *op,id value) {
    ((void(*)(id,SEL,id))objc_msgSend)(obj,SELNAME(op),value);
}
static void set_number(id obj,const char *op,long value) {
    ((void(*)(id,SEL,long))objc_msgSend)(obj,SELNAME(op),value);
}
static long number(id obj,const char *op) {
    return ((long(*)(id,SEL))objc_msgSend)(obj,SELNAME(op));
}
static id string(const char *s) {
    return ((id(*)(id,SEL,const char *))objc_msgSend)((id)objc_getClass("NSString"),SELNAME("stringWithUTF8String:"),s);
}
static void command(id self,SEL op,id item) {
    (void)self; (void)op;
    pending=(int)number(item,"tag");
}
static id make_menu(const char *label) {
    id menu=object((id)objc_getClass("NSMenu"),"alloc");
    return ((id(*)(id,SEL,id))objc_msgSend)(menu,SELNAME("initWithTitle:"),string(label));
}
static id add(id menu,const char *name,SEL action,const char *key) {
    return ((id(*)(id,SEL,id,SEL,id))objc_msgSend)(menu,SELNAME("addItemWithTitle:action:keyEquivalent:"),string(name),action,string(key));
}
static void release_object(id obj) {
    ((void(*)(id,SEL))objc_msgSend)(obj,SELNAME("release"));
}
static id target, media_center;
static _Atomic double requested_time;
double eg_requested(void) { return atomic_load(&requested_time); }
static long media_action(id self,SEL op,id event) {
    (void)self; (void)op;
    id cmd=object(event,"command");
    if (cmd==object(media_center,"playCommand")) pending=30;
    else if (cmd==object(media_center,"pauseCommand")) pending=31;
    else if (cmd==object(media_center,"nextTrackCommand")) pending=9;
    else if (cmd==object(media_center,"previousTrackCommand")) pending=8;
    else if (cmd==object(media_center,"stopCommand")) pending=33;
    else if (cmd==object(media_center,"changePlaybackPositionCommand")) {
        atomic_store(&requested_time,((double(*)(id,SEL))objc_msgSend)(event,SELNAME("positionTime")));
        pending=34;
    }
    else pending=7;
    return 0;
}
void eg_menus(void *window) {
    id win=window;
    set_number(win,"setStyleMask:",number(win,"styleMask")|(1L<<15));
    set_number(win,"setTitleVisibility:",1);
    set_number(win,"setTitlebarAppearsTransparent:",1);
    id app=object((id)objc_getClass("NSApplication"),"sharedApplication");
    Class handler=objc_getClass("EargasmMenuTarget");
    if (!handler) {
        handler=objc_allocateClassPair(objc_getClass("NSObject"),"EargasmMenuTarget",0);
        class_addMethod(handler,SELNAME("eargasm:"),(IMP)command,"v@:@");
        class_addMethod(handler,SELNAME("media:"),(IMP)media_action,"q@:@");
        objc_registerClassPair(handler);
    }
    if (!target) target=object((id)handler,"new");
    id bar=make_menu(""), menu=nil;
    for (size_t i=0;i<COUNT;i++) {
        Entry e=entries[i];
        if (!e.command) {
            menu=make_menu(e.label);
            put(add(bar,e.label,NULL,""),"setSubmenu:",menu);
            release_object(menu);
            if (!i) {
                add(menu,"About Eargasm",SELNAME("orderFrontStandardAboutPanel:"),"");
                add(menu,"Hide Eargasm",SELNAME("hide:"),"h");
            }
        } else {
            if (e.command==26) {
                add(menu,e.label,SELNAME("performZoom:"),"");
                continue;
            }
            if (e.command==22) {
                id full=add(menu,"Enter Full Screen",SELNAME("toggleFullScreen:"),"f");
                set_number(full,"setKeyEquivalentModifierMask:",(1L<<18)|(1L<<20));
                continue;
            }
            id item=add(menu,e.label,SELNAME("eargasm:"),e.key);
            set_number(item,"setTag:",e.command);
            put(item,"setTarget:",target);
        }
    }
    put(app,"setMainMenu:",bar);
    put(app,"setWindowsMenu:",menu);
    release_object(bar);
}
int eg_popup(void) { return 0; }

extern id const MPMediaItemPropertyTitle, MPMediaItemPropertyArtist;
extern id const MPMediaItemPropertyPlaybackDuration, MPNowPlayingInfoPropertyElapsedPlaybackTime;
extern id const MPNowPlayingInfoPropertyPlaybackRate;
static id decimal(double v) {
    return ((id(*)(id,SEL,double))objc_msgSend)((id)objc_getClass("NSNumber"),SELNAME("numberWithDouble:"),v);
}
static id utf8(const char *s,size_t n) {
    id text=object((id)objc_getClass("NSString"),"alloc");
    return ((id(*)(id,SEL,const char *,size_t,long))objc_msgSend)(text,SELNAME("initWithBytes:length:encoding:"),s,n,4);
}
void eg_media(const char *s,size_t n,const char *artist,size_t len,int state,double time,double duration,double rate,int seeked) {
    (void)seeked;
    if (!media_center && !state) return;
    if (!media_center) {
        media_center=object((id)objc_getClass("MPRemoteCommandCenter"),"sharedCommandCenter");
        const char *names[]={"playCommand","pauseCommand","togglePlayPauseCommand","previousTrackCommand","nextTrackCommand",
                             "stopCommand","changePlaybackPositionCommand"};
        for (size_t i=0;i<sizeof names/sizeof *names;i++) {
            id cmd=object(media_center,names[i]);
            ((void(*)(id,SEL,id,SEL))objc_msgSend)(cmd,SELNAME("addTarget:action:"),target,SELNAME("media:"));
        }
    }
    id center=object((id)objc_getClass("MPNowPlayingInfoCenter"),"defaultCenter");
    set_number(object(media_center,"changePlaybackPositionCommand"),"setEnabled:",state && duration>0);
    if (!state) {
        put(center,"setNowPlayingInfo:",nil);
        set_number(center,"setPlaybackState:",3);
        return;
    }
    id title=utf8(s,n), band=utf8(artist,len);
    id keys[]={MPMediaItemPropertyTitle,MPMediaItemPropertyArtist,MPNowPlayingInfoPropertyElapsedPlaybackTime,
               MPNowPlayingInfoPropertyPlaybackRate,MPMediaItemPropertyPlaybackDuration};
    id values[]={title,band,decimal(time),decimal(state==1 ? rate : 0),decimal(duration)};
    id dict=((id(*)(id,SEL,id*,id*,size_t))objc_msgSend)((id)objc_getClass("NSDictionary"),
        SELNAME("dictionaryWithObjects:forKeys:count:"),values,keys,duration>0 ? 5 : 4);
    put(center,"setNowPlayingInfo:",dict);
    set_number(center,"setPlaybackState:",state);
    release_object(title);
    release_object(band);
}
void eg_policy(int tray,int awake) {
    static id status, assertion;
    if (!!status!=tray) {
        id bar=object((id)objc_getClass("NSStatusBar"),"systemStatusBar");
        if (tray) {
            status=((id(*)(id,SEL,double))objc_msgSend)(bar,SELNAME("statusItemWithLength:"),-1.0);
            object(status,"retain");
            put(object(status,"button"),"setTitle:",string("♫"));
            put(object(status,"button"),"setToolTip:",string("Eargasm"));
            id menu=make_menu("Eargasm");
            int commands[]={27,7,8,9,12,3};
            for (size_t j=0;j<sizeof commands/sizeof *commands;j++) {
                for (size_t i=0;i<COUNT;i++) if (entries[i].command==commands[j]) {
                    id item=add(menu,entries[i].label,SELNAME("eargasm:"),"");
                    set_number(item,"setTag:",commands[j]);
                    put(item,"setTarget:",target);
                }
            }
            put(status,"setMenu:",menu);
            release_object(menu);
        } else {
            put(bar,"removeStatusItem:",status);
            release_object(status);
            status=nil;
        }
    }
    if (!!assertion!=awake) {
        id process=object((id)objc_getClass("NSProcessInfo"),"processInfo");
        if (awake) {
            assertion=((id(*)(id,SEL,long,id))objc_msgSend)(process,SELNAME("beginActivityWithOptions:reason:"),1L<<20,string("Playing audio"));
            object(assertion,"retain");
        } else {
            put(process,"endActivity:",assertion);
            release_object(assertion);
            assertion=nil;
        }
    }
}
#elif defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include "windows/cli_install.h"
#include <limits.h>
#include "update_path.h"
static HWND owner;
static int visible;
void eg_alert(const char *s,size_t n,const char *artist,size_t len) {
    if (!visible) return;
    NOTIFYICONDATAW icon={0};
    icon.cbSize=sizeof icon;
    icon.hWnd=owner; icon.uID=1; icon.uFlags=NIF_INFO;
    icon.dwInfoFlags=NIIF_NOSOUND | NIIF_RESPECT_QUIET_TIME;
    if (!MultiByteToWideChar(CP_UTF8,0,s,(int)n,icon.szInfoTitle,63)) lstrcpyW(icon.szInfoTitle,L"Eargasm");
    if (!MultiByteToWideChar(CP_UTF8,0,artist,(int)len,icon.szInfo,255)) lstrcpyW(icon.szInfo,L"Now playing");
    Shell_NotifyIconW(NIM_MODIFY,&icon);
}
static WNDPROC original;
int eg_popup(void);
static LRESULT CALLBACK messages(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    if (msg==WM_APP+10) {
        if (lp==WM_LBUTTONUP) pending=27;
        if (lp==WM_RBUTTONUP) { SetForegroundWindow(hwnd); eg_popup(); }
        return 0;
    }
    if (msg==WM_APPCOMMAND) {
        switch (GET_APPCOMMAND_LPARAM(lp)) {
            case APPCOMMAND_MEDIA_PLAY_PAUSE: pending=7; return TRUE;
            case APPCOMMAND_MEDIA_PREVIOUSTRACK: pending=8; return TRUE;
            case APPCOMMAND_MEDIA_NEXTTRACK: pending=9; return TRUE;
            case APPCOMMAND_MEDIA_PLAY: pending=30; return TRUE;
            case APPCOMMAND_MEDIA_PAUSE: pending=31; return TRUE;
        }
    }
    return CallWindowProcW(original,hwnd,msg,wp,lp);
}
void eg_menus(void *window) {
    owner=(HWND)window;
    original=(WNDPROC)SetWindowLongPtrW(owner,GWLP_WNDPROC,(LONG_PTR)messages);
}
void eg_policy(int tray,int awake) {
    static int held;
    if (held!=awake) {
        SetThreadExecutionState(ES_CONTINUOUS | (awake ? ES_SYSTEM_REQUIRED : 0));
        held=awake;
    }
    if (tray!=visible) {
        NOTIFYICONDATAW icon={0};
        icon.cbSize=sizeof icon;
        icon.hWnd=owner; icon.uID=1; icon.uFlags=NIF_TIP|NIF_MESSAGE|NIF_ICON;
        icon.uCallbackMessage=WM_APP+10;
        icon.hIcon=LoadIconW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(1));
        lstrcpyW(icon.szTip,L"Eargasm");
        Shell_NotifyIconW(tray?NIM_ADD:NIM_DELETE,&icon);
        visible=tray;
    }
}
int eg_popup(void) {
    HMENU root=CreatePopupMenu(), menu=NULL;
    for (size_t i=0;i<COUNT;i++) {
        Entry e=entries[i];
        if (!e.command) {
            menu=CreatePopupMenu();
            AppendMenuA(root,MF_POPUP,(UINT_PTR)menu,e.label);
        } else AppendMenuA(menu,MF_STRING,e.command,e.label);
    }
    POINT p;
    GetCursorPos(&p);
    pending=TrackPopupMenu(root,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y,0,owner,NULL);
    DestroyMenu(root);
    return 1;
}
#else
#include <dlfcn.h>
extern int eg_linux_command(void);
extern void eg_linux_awake(int awake);
static void *gtk, *root;
static int (*iterate)(int);
static void (*popup)(void *,void *,void *,void *,void *,unsigned,unsigned);
static void selected(void *item,void *data) { (void)item; pending=(int)(intptr_t)data; }
void eg_menus(void *window) { (void)window; }
static int load_gtk(void) {
    gtk=dlopen("libgtk-3.so.0",RTLD_NOW|RTLD_LOCAL);
    if (!gtk) return 0;
    int (*init)(int *,char ***)=dlsym(gtk,"gtk_init_check");
    void *(*create)(void)=dlsym(gtk,"gtk_menu_new");
    void *(*new_item)(const char *)=dlsym(gtk,"gtk_menu_item_new_with_label");
    void (*append)(void *,void *)=dlsym(gtk,"gtk_menu_shell_append");
    void (*submenu)(void *,void *)=dlsym(gtk,"gtk_menu_item_set_submenu");
    void (*show)(void *)=dlsym(gtk,"gtk_widget_show_all");
    unsigned long (*listen)(void *,const char *,void (*)(void *,void *),void *,void *,int)=dlsym(gtk,"g_signal_connect_data");
    popup=dlsym(gtk,"gtk_menu_popup");
    iterate=dlsym(gtk,"gtk_main_iteration_do");
    if (!init||!create||!new_item||!append||!submenu||!show||!listen||!popup||!iterate||!init(NULL,NULL)) return 0;
    root=create();
    void *menu=NULL;
    for (size_t i=0;i<COUNT;i++) {
        Entry e=entries[i];
        void *item=new_item(e.label);
        if (!e.command) {
            menu=create();
            append(root,item);
            submenu(item,menu);
        } else {
            append(menu,item);
            listen(item,"activate",selected,(void *)(intptr_t)e.command,NULL,0);
        }
    }
    show(root);
    return 1;
}
int eg_popup(void) {
    if (!root && (gtk || !load_gtk())) return 0;
    popup(root,NULL,NULL,NULL,NULL,0,0);
    return 1;
}
static void tray_menu(void *icon,unsigned button,unsigned time,void *data) {
    (void)icon;(void)data;
    popup(root,NULL,NULL,NULL,NULL,button,time);
}
void eg_policy(int tray,int awake) {
    eg_linux_awake(awake);
    static void *icon;
    if (!icon && tray && (root || (!gtk && load_gtk()))) {
        void *(*create)(const char *)=dlsym(gtk,"gtk_status_icon_new_from_file");
        unsigned long (*listen)(void *,const char *,void (*)(void),void *,void *,int)=dlsym(gtk,"g_signal_connect_data");
        if (create && listen) {
            icon=create("assets/eargasm.png");
            listen(icon,"activate",(void(*)(void))selected,(void *)(intptr_t)27,NULL,0);
            listen(icon,"popup-menu",(void(*)(void))tray_menu,NULL,NULL,0);
        }
    }
    if (icon) {
        void (*visible)(void *,int)=dlsym(gtk,"gtk_status_icon_set_visible");
        if (visible) visible(icon,tray);
    }
}
#endif
#ifndef __linux__
void eg_connect(void) {}
#endif
#ifdef _WIN32
double eg_requested(void) { return 0; }
void eg_media(const char *s,size_t n,const char *artist,size_t len,int state,double time,double duration,double rate,int seeked) {
    (void)s; (void)n; (void)artist; (void)len; (void)state; (void)time; (void)duration; (void)rate; (void)seeked;
}
#endif
int eg_command(void) {
#if defined(__linux__)
    if (root) for (int i=0;i<4;i++) iterate(0);
    if (!pending) return eg_linux_command();
#endif
    return atomic_exchange(&pending,0);
}
