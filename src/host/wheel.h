// The event pump may deliver several callbacks per frame, including a final
// zero-delta momentum event. Drain their vertical distance exactly once.
#include <math.h>
#include <stdbool.h>

static double wheelPoints;
static bool wheelDirect;

static void collect_wheel(double points, bool direct) {
    if (!isfinite(points) || points==0) return;
    wheelPoints=fmax(-32768.,fmin(32768.,wheelPoints+points));
    wheelDirect=wheelPoints!=0 && (wheelDirect || direct);
}

int eg_wheel_ready(void) { return wheelPoints!=0; }
int eg_wheel_direct(void) { return wheelDirect; }
double eg_wheel(void) {
    double value=wheelPoints;
    wheelPoints=0;
    wheelDirect=false;
    return value;
}

#if !defined(__APPLE__) || defined(EG_TEST_GLFW_WHEEL)
typedef struct GLFWwindow GLFWwindow;
typedef void (*WheelCallback)(GLFWwindow *,double,double);
extern GLFWwindow *glfwGetCurrentContext(void);
extern WheelCallback glfwSetScrollCallback(GLFWwindow *,WheelCallback);

static double directUntil;
static void wheel_callback(GLFWwindow *window,double x,double y) {
    (void)window;
    (void)x;
    // GLFW has no device type. Preserve fractional input through whole
    // steps in the same gesture, without changing later mouse-wheel ticks.
    if (!isfinite(y) || y==0) return;
    double now=GetTime();
    if (trunc(y)!=y) directUntil=now+.15;
    collect_wheel(y*38.,now<directUntil);
}
#endif
