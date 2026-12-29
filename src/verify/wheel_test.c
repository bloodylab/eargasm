#include <stddef.h>
// Exercise the GLFW path with a deterministic clock, including on macOS.
#include <assert.h>
static double now;
static double GetTime(void) { return now; }
#define EG_TEST_GLFW_WHEEL
#include "../host/wheel.h"

int main(void) {
    wheel_callback(NULL,0,1);
    wheel_callback(NULL,0,2);
    wheel_callback(NULL,10,0);
    assert(!eg_wheel_direct() && eg_wheel()==114);
    wheel_callback(NULL,0,-.25);
    assert(eg_wheel_direct() && eg_wheel()==-9.5);
    now=.12;
    wheel_callback(NULL,0,-1);
    assert(eg_wheel_direct() && eg_wheel()==-38);
    now=.3;
    wheel_callback(NULL,0,1);
    assert(!eg_wheel_direct() && eg_wheel()==38);
    wheel_callback(NULL,0,NAN);
    wheel_callback(NULL,0,INFINITY);
    assert(!eg_wheel_ready());
    wheel_callback(NULL,0,10000);
    assert(eg_wheel()==32768 && !eg_wheel_ready());
}
