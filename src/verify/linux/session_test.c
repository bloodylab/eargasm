// Run with scripts/check-linux-session. Both buses refer to a private daemon.
#include <gio/gio.h>
#include <poll.h>
#include <unistd.h>
#include <string.h>

extern void eg_connect(void);
extern int eg_linux_command(void);
extern void eg_linux_awake(int);
extern void eg_alert(const char *,size_t,const char *,size_t);
extern void eg_media(const char *,size_t,const char *,size_t,int,double,double,double,int);

#define INPUT(type) "<arg type='" type "' direction='in'/>"
#define OUTPUT(type) "<arg type='" type "' direction='out'/>"
static const char endpoints[] =
    "<node><interface name='org.freedesktop.portal.Inhibit'>"
    "<method name='Inhibit'>" INPUT("s") INPUT("u") INPUT("a{sv}") OUTPUT("o") "</method>"
    "</interface><interface name='org.freedesktop.portal.Request'><method name='Close'/></interface>"
    "<interface name='org.freedesktop.Notifications'>"
    "<method name='Notify'>" INPUT("s") INPUT("u") INPUT("s") INPUT("s") INPUT("s")
    INPUT("as") INPUT("a{sv}") INPUT("i") OUTPUT("u") "</method></interface>"
    "<interface name='org.freedesktop.login1.Manager'>"
    "<method name='Inhibit'>" INPUT("s") INPUT("s") INPUT("s") INPUT("s") OUTPUT("h") "</method>"
    "</interface></node>";

static int notices, held, released, logins, seeked_count;
static int lock_reader=-1;
static GDBusMethodInvocation *delayed_portal;

static void receive(GDBusConnection *c,const gchar *sender,const gchar *path,
        const gchar *iface,const gchar *name,GVariant *args,GDBusMethodInvocation *reply,gpointer data) {
    (void)c;(void)sender;(void)path;(void)data;
    if (!strcmp(name,"Notify")) {
        const char *song,*band;
        g_variant_get_child(args,3,"&s",&song);
        g_variant_get_child(args,4,"&s",&band);
        g_assert_cmpstr(song,==,"Song");
        g_assert_cmpstr(band,==,"A &amp; B");
        notices++;
        g_dbus_method_invocation_return_value(reply,g_variant_new("(u)",1));
    } else if (!strcmp(name,"Close")) {
        released++;
        g_dbus_method_invocation_return_value(reply,NULL);
    } else if (!strcmp(iface,"org.freedesktop.login1.Manager")) {
        // The inhibitor must be kept open while playing. Observe the remote
        // close from the read end of a pipe, without accessing host internals.
        int pipe_fds[2];
        g_assert_cmpint(pipe(pipe_fds),==,0);
        lock_reader=pipe_fds[0];
        GUnixFDList *list=g_unix_fd_list_new();
        int idx=g_unix_fd_list_append(list,pipe_fds[1],NULL);
        g_assert_cmpint(idx,>=,0);
        close(pipe_fds[1]);
        g_dbus_method_invocation_return_value_with_unix_fd_list(reply,g_variant_new("(h)",idx),list);
        g_object_unref(list);
        logins++;
    } else {
        guint flags;
        g_variant_get_child(args,1,"u",&flags);
        g_assert_cmpint(flags,==,4);
        held++;
        if (held==2) delayed_portal=reply;
        else g_dbus_method_invocation_return_value(reply,g_variant_new("(o)","/mock/session"));
    }
}

static void signal_seek(GDBusConnection *c,const gchar *sender,const gchar *path,
        const gchar *iface,const gchar *name,GVariant *args,gpointer data) {
    (void)c;(void)sender;(void)path;(void)data;(void)iface;(void)name;
    gint64 at;
    g_variant_get(args,"(x)",&at);
    g_assert_cmpint(at,==,4500000);
    seeked_count++;
}

static gboolean lock_closed(void) {
    struct pollfd fd={.fd=lock_reader,.events=POLLIN};
    g_assert_cmpint(poll(&fd,1,0),>=,0);
    return (fd.revents&POLLHUP)!=0;
}

// Pump the same event path as the application until the assertion is true.
#define WAIT_FOR(condition) do { \
    gint64 deadline=g_get_monotonic_time()+5*G_TIME_SPAN_SECOND; \
    while (!(condition) && g_get_monotonic_time()<deadline) { \
        eg_linux_command(); \
        g_usleep(1000); \
    } \
    g_assert(condition); \
} while (0)

static void register_services(GDBusConnection *c) {
    const char *names[]={"org.freedesktop.portal.Desktop","org.freedesktop.Notifications","org.freedesktop.login1"};
    const char *paths[]={"/org/freedesktop/portal/desktop","/mock/session",
                         "/org/freedesktop/Notifications","/org/freedesktop/login1"};
    GDBusNodeInfo *node=g_dbus_node_info_new_for_xml(endpoints,NULL);
    static const GDBusInterfaceVTable table={.method_call=receive};
    for (size_t i=0;i<G_N_ELEMENTS(paths);i++) {
        guint object=g_dbus_connection_register_object(c,paths[i],node->interfaces[i],&table,NULL,NULL,NULL);
        g_assert_cmpuint(object,>,0);
    }
    g_dbus_node_info_unref(node);
    for (size_t i=0;i<G_N_ELEMENTS(names);i++) {
        GVariant *reply=g_dbus_connection_call_sync(c,"org.freedesktop.DBus","/org/freedesktop/DBus",
            "org.freedesktop.DBus","RequestName",g_variant_new("(su)",names[i],4u),
            G_VARIANT_TYPE("(u)"),G_DBUS_CALL_FLAGS_NONE,3000,NULL,NULL);
        g_assert_nonnull(reply);
        guint result;
        g_variant_get(reply,"(u)",&result);
        g_assert_cmpuint(result,==,1);
        g_variant_unref(reply);
    }
    g_dbus_connection_signal_subscribe(c,NULL,"org.mpris.MediaPlayer2.Player","Seeked",
        "/org/mpris/MediaPlayer2",NULL,0,signal_seek,NULL,NULL);
}

int main(void) {
    g_assert_nonnull(g_getenv("DBUS_SYSTEM_BUS_ADDRESS"));
    g_assert_cmpstr(g_getenv("DBUS_SYSTEM_BUS_ADDRESS"),==,g_getenv("DBUS_SESSION_BUS_ADDRESS"));
    GDBusConnection *c=g_bus_get_sync(G_BUS_TYPE_SESSION,NULL,NULL);
    g_assert_nonnull(c);
    register_services(c);
    // Launch with playback requested before the session bus is ready.
    eg_alert("Song",4,"A & B",5);
    eg_linux_awake(1);
    eg_connect();
    WAIT_FOR(held==1 && notices==1 && logins==1);
    // Unknown duration, duration announcement and buffering are not seeks.
    // A real seek can enter buffering in the same update.
    eg_media("Song",4,"A",1,2,0,0,1,0);
    eg_media("Song",4,"A",1,2,0,10,1,0);
    eg_media("Song",4,"A",1,1,0,10,1,0);
    eg_media("Song",4,"A",1,2,4.5,10,1,1);
    WAIT_FOR(seeked_count==1);
    g_assert_cmpint(released,==,0);
    g_assert_false(lock_closed());
    eg_linux_awake(0);
    WAIT_FOR(released==1 && lock_closed());
    close(lock_reader);
    // Pause before a slow portal responds. Its late handle still needs Close.
    eg_linux_awake(1);
    WAIT_FOR(delayed_portal && logins==2);
    eg_linux_awake(0);
    g_dbus_method_invocation_return_value(delayed_portal,g_variant_new("(o)","/mock/session"));
    WAIT_FOR(released==2 && lock_closed());
    close(lock_reader);
    g_object_unref(c);
    g_print("Linux desktop notification, portal and logind lifecycle, delayed pause and Seeked passed\n");
    return 0;
}
