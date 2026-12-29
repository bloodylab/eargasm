// The session bus and the application pump run on the same thread.
#include <gio/gio.h>
#include <string.h>
#include <unistd.h>
#define ROOT "/org/mpris/MediaPlayer2"
#define BASE "org.mpris.MediaPlayer2"
#define PLAYER BASE ".Player"
#define FIELD(x,t) "<property name='" x "' type='" t "' access='read'/>"
#define CALL(x) "<method name='" x "'/>"
static const char xml[] =
    "<node><interface name='" BASE "'>"
    CALL("Raise") CALL("Quit")
    FIELD("Identity","s") FIELD("DesktopEntry","s") FIELD("CanQuit","b")
    FIELD("CanRaise","b") FIELD("HasTrackList","b") FIELD("SupportedUriSchemes","as")
    FIELD("SupportedMimeTypes","as")
    "</interface><interface name='" PLAYER "'>"
    CALL("Play") CALL("Pause") CALL("PlayPause") CALL("Next") CALL("Previous") CALL("Stop")
    "<method name='Seek'><arg name='Offset' type='x' direction='in'/></method>"
    "<method name='SetPosition'><arg name='TrackId' type='o' direction='in'/><arg name='Position' type='x' direction='in'/></method>"
    "<signal name='Seeked'><arg name='Position' type='x'/></signal>"
    FIELD("Metadata","a{sv}") FIELD("PlaybackStatus","s") FIELD("Position","x")
    FIELD("Rate","d") FIELD("MinimumRate","d") FIELD("MaximumRate","d")
    FIELD("CanPlay","b") FIELD("CanPause","b") FIELD("CanControl","b")
    FIELD("CanGoNext","b") FIELD("CanGoPrevious","b") FIELD("CanSeek","b")
    "</interface></node>";

static GDBusConnection *bus;
static char *title, *artist;
static int playback, action;
static double speed=1, position, duration, requested;
static gint64 reference;
static guint serial;
static char track_path[80]=ROOT "/track0";

// Desktop sessions and logind can each initiate automatic suspend. Acquire
// both asynchronously. A pause can arrive while either reply is in flight.
#define PORTAL "org.freedesktop.portal.Desktop"
#define NOTIFICATIONS "org.freedesktop.Notifications"
static gboolean awake, asking_portal, asking_login;
static int idle_fd=-1;
static char *suspend_request;
static void release_portal(void) {
    if (!suspend_request) return;
    g_dbus_connection_call(bus,PORTAL,suspend_request,"org.freedesktop.portal.Request",
        "Close",NULL,NULL,G_DBUS_CALL_FLAGS_NONE,3000,NULL,NULL,NULL);
    g_clear_pointer(&suspend_request,g_free);
}
static void portal_result(GObject *source,GAsyncResult *result,gpointer data) {
    (void)data;
    asking_portal=FALSE;
    GVariant *answer=g_dbus_connection_call_finish(G_DBUS_CONNECTION(source),result,NULL);
    if (!answer) return;
    g_variant_get(answer,"(o)",&suspend_request);
    g_variant_unref(answer);
    if (!awake) release_portal();
}
static void inhibit_suspend(void) {
    if (!bus || !awake || asking_portal || suspend_request) return;
    asking_portal=TRUE;
    GVariantBuilder options;
    g_variant_builder_init(&options,G_VARIANT_TYPE_VARDICT);
    g_variant_builder_add(&options,"{sv}","reason",g_variant_new_string("Playing audio"));
    // Keep waiting for the handle even if a dialog outlives playback. Losing
    // the reply would leave the desktop holding a request we cannot close.
    g_dbus_connection_call(bus,PORTAL,"/org/freedesktop/portal/desktop",
        "org.freedesktop.portal.Inhibit","Inhibit",g_variant_new("(sua{sv})","",4u,&options),
        G_VARIANT_TYPE("(o)"),G_DBUS_CALL_FLAGS_NONE,G_MAXINT,NULL,portal_result,NULL);
}
static void login_result(GObject *source,GAsyncResult *result,gpointer data) {
    (void)data;
    asking_login=FALSE;
    GUnixFDList *fds=NULL;
    GVariant *answer=g_dbus_connection_call_with_unix_fd_list_finish(
        G_DBUS_CONNECTION(source),&fds,result,NULL);
    if (answer && fds && awake) {
        int index;
        g_variant_get(answer,"(h)",&index);
        if (index>=0 && index<g_unix_fd_list_get_length(fds))
            idle_fd=g_unix_fd_list_get(fds,index,NULL);
    }
    g_clear_object(&fds);
    g_clear_pointer(&answer,g_variant_unref);
}
static void system_bus(GObject *source,GAsyncResult *result,gpointer data) {
    (void)source;(void)data;
    GDBusConnection *system=g_bus_get_finish(result,NULL);
    if (system) g_dbus_connection_set_exit_on_close(system,FALSE);
    if (system && awake) {
        g_dbus_connection_call_with_unix_fd_list(system,"org.freedesktop.login1",
            "/org/freedesktop/login1","org.freedesktop.login1.Manager","Inhibit",
            g_variant_new("(ssss)","idle","Eargasm","Playing audio","block"),
            G_VARIANT_TYPE("(h)"),G_DBUS_CALL_FLAGS_NONE,3000,NULL,NULL,login_result,NULL);
    } else asking_login=FALSE;
    g_clear_object(&system);
}
void eg_linux_awake(int wanted) {
    if (awake==!!wanted) return;
    awake=!!wanted;
    if (!awake) {
        release_portal();
        if (idle_fd>=0) close(idle_fd);
        idle_fd=-1;
        return;
    }
    inhibit_suspend();
    if (!asking_login) {
        asking_login=TRUE;
        g_bus_get(G_BUS_TYPE_SYSTEM,NULL,system_bus,NULL);
    }
}

static GVariant *pending_alert;
static void send_alert(void) {
    if (!bus || !pending_alert) return;
    g_dbus_connection_call(bus,NOTIFICATIONS,"/org/freedesktop/Notifications",NOTIFICATIONS,
        "Notify",pending_alert,NULL,G_DBUS_CALL_FLAGS_NONE,3000,NULL,NULL,NULL);
    g_clear_pointer(&pending_alert,g_variant_unref);
}
void eg_alert(const char *s,size_t n,const char *band,size_t len) {
    if (!g_getenv("DBUS_SESSION_BUS_ADDRESS")) return;
    char *summary=g_utf8_make_valid(n?s:"",n);
    char *name=g_utf8_make_valid(len?band:"",len);
    char *body=g_markup_escape_text(name,-1);
    g_clear_pointer(&pending_alert,g_variant_unref);
    pending_alert=g_variant_ref_sink(g_variant_new("(susssasa{sv}i)",
        "Eargasm",0u,"eargasm",summary,body,NULL,NULL,4000));
    g_free(summary); g_free(name); g_free(body);
    send_alert();
}

static double elapsed(void) {
    double dt=playback==1 ? (g_get_monotonic_time()-reference)/1e6*speed : 0;
    return duration>0 ? CLAMP(position+dt,0,duration) : MAX(position+dt,0);
}
static gboolean can_seek(void) { return playback && duration>0; }
static GVariant *metadata(void) {
    GVariantBuilder b;
    g_variant_builder_init(&b,G_VARIANT_TYPE_VARDICT);
    if (playback) {
        const char *names[]={artist,NULL};
        g_variant_builder_add(&b,"{sv}","mpris:trackid",g_variant_new_object_path(track_path));
        if (duration>0)
            g_variant_builder_add(&b,"{sv}","mpris:length",g_variant_new_int64((gint64)(duration*1e6)));
        g_variant_builder_add(&b,"{sv}","xesam:title",g_variant_new_string(title));
        g_variant_builder_add(&b,"{sv}","xesam:artist",g_variant_new_strv(names,1));
    }
    return g_variant_builder_end(&b);
}
static GVariant *status(void) {
    return g_variant_new_string(playback==1?"Playing":playback==2?"Paused":"Stopped");
}
static GVariant *property(GDBusConnection *c,const gchar *sender,const gchar *path,
        const gchar *iface,const gchar *name,GError **err,gpointer data) {
    (void)c;(void)sender;(void)path;(void)iface;(void)err;(void)data;
    if (!strcmp(name,"Identity")) return g_variant_new_string("Eargasm");
    if (!strcmp(name,"DesktopEntry")) return g_variant_new_string("eargasm");
    if (!strncmp(name,"Supported",9)) return g_variant_new_strv(NULL,0);
    if (!strcmp(name,"HasTrackList")) return g_variant_new_boolean(FALSE);
    if (!strcmp(name,"Metadata")) return metadata();
    if (!strcmp(name,"PlaybackStatus")) return status();
    if (!strcmp(name,"Position")) return g_variant_new_int64((gint64)(elapsed()*1e6));
    if (!strcmp(name,"Rate")) return g_variant_new_double(speed);
    if (!strcmp(name,"MinimumRate")) return g_variant_new_double(0.5);
    if (!strcmp(name,"MaximumRate")) return g_variant_new_double(2);
    if (!strcmp(name,"CanSeek")) return g_variant_new_boolean(can_seek());
    return g_variant_new_boolean(TRUE);
}
static void method(GDBusConnection *c,const gchar *sender,const gchar *path,
        const gchar *iface,const gchar *name,GVariant *args,GDBusMethodInvocation *reply,gpointer data) {
    (void)c;(void)sender;(void)path;(void)iface;(void)data;
    if (!strcmp(name,"Raise")) action=27;
    if (!strcmp(name,"Quit")) action=3;
    if (!strcmp(name,"Play")) action=30;
    if (!strcmp(name,"Pause")) action=31;
    if (!strcmp(name,"PlayPause")) action=7;
    if (!strcmp(name,"Previous")) action=8;
    if (!strcmp(name,"Next")) action=9;
    if (!strcmp(name,"Stop")) action=33;
    if (!strcmp(name,"Seek") && can_seek()) {
        gint64 offset;
        g_variant_get(args,"(x)",&offset);
        requested=CLAMP(elapsed()+offset/1e6,0,duration);
        action=34;
    }
    if (!strcmp(name,"SetPosition") && can_seek()) {
        gint64 at;
        const char *track;
        g_variant_get(args,"(&ox)",&track,&at);
        if (!strcmp(track,track_path) && at>=0 && at/1e6<duration) {
            requested=at/1e6;
            action=34;
        }
    }
    g_dbus_method_invocation_return_value(reply,NULL);
}
static const GDBusInterfaceVTable service={.method_call=method,.get_property=property};
static void acquired(GDBusConnection *c,const char *name,gpointer data) {
    (void)name;(void)data;
    GDBusNodeInfo *node=g_dbus_node_info_new_for_xml(xml,NULL);
    if (!node) return;
    g_dbus_connection_set_exit_on_close(c,FALSE);
    g_set_object(&bus,c);
    inhibit_suspend();
    send_alert();
    for (int i=0;node->interfaces[i];i++)
        g_dbus_connection_register_object(c,ROOT,node->interfaces[i],&service,NULL,NULL,NULL);
    g_dbus_node_info_unref(node);
}
void eg_connect(void) {
    if (g_getenv("DBUS_SESSION_BUS_ADDRESS"))
        g_bus_own_name(G_BUS_TYPE_SESSION,BASE ".eargasm",G_BUS_NAME_OWNER_FLAGS_NONE,acquired,NULL,NULL,NULL,NULL);
}
int eg_linux_command(void) {
    for (int i=0;i<8 && !action;i++) g_main_context_iteration(NULL,FALSE);
    int choice=action;
    action=0;
    return choice;
}
double eg_requested(void) { return requested; }
void eg_media(const char *s,size_t n,const char *band,size_t len,int state,double time,double length,double rate,int seeked) {
    char *next=g_utf8_make_valid(n?s:"",n), *who=g_utf8_make_valid(len?band:"",len);
    gboolean changed=g_strcmp0(title,next)||g_strcmp0(artist,who);
    if (changed)
        g_snprintf(track_path,sizeof track_path,ROOT "/track%u",++serial);
    g_free(title); g_free(artist);
    title=next; artist=who;
    position=time; duration=length; playback=state; speed=state?rate:1; reference=g_get_monotonic_time();
    if (!bus) return;
    if (seeked) g_dbus_connection_emit_signal(bus,NULL,ROOT,PLAYER,"Seeked",
        g_variant_new("(x)",(gint64)(position*1e6)),NULL);
    GVariantBuilder fields;
    g_variant_builder_init(&fields,G_VARIANT_TYPE_VARDICT);
    g_variant_builder_add(&fields,"{sv}","PlaybackStatus",status());
    g_variant_builder_add(&fields,"{sv}","Metadata",metadata());
    g_variant_builder_add(&fields,"{sv}","Rate",g_variant_new_double(speed));
    g_variant_builder_add(&fields,"{sv}","CanSeek",g_variant_new_boolean(can_seek()));
    g_dbus_connection_emit_signal(bus,NULL,ROOT,"org.freedesktop.DBus.Properties","PropertiesChanged",
        g_variant_new("(sa{sv}as)",PLAYER,&fields,NULL),NULL);
}
