#version 330
// The plane is indexed from the horizon towards the camera. Its columns
// follow the view frustum, so detail stays evenly distributed on screen.
in vec3 vertexPosition;
uniform vec4 view;   // screen dimensions, center of the stage in pixels
uniform vec4 sea;    // projection scale, time, response gain, subframe
uniform vec4 history[32];
uniform vec4 detail[6];
uniform vec2 lens;
out vec3 world;
out vec2 screen;
out vec3 surface;

// Smooth the rolling rows before projection. A one-row transient otherwise
// becomes a cliff that can hide an entire ridge in a single frame.
vec4 swellAt(int i) {
    return (history[max(0,i-2)]+4.*history[max(0,i-1)]+6.*history[i]
        +4.*history[min(31,i+1)]+history[min(31,i+2)])*(1./16.);
}

void main() {
    float row=vertexPosition.z+.5;
    float inv=.048+row*row*1.74;
    float z=1./inv;
    float sx=(vertexPosition.x+.5)*view.x;
    float u=(sx-view.z)/sea.x;
    float x=u*z*lens.x;
    float t=sea.y;
    float h=clamp(31.*row-sea.w,0.,31.);
    vec4 sound=mix(swellAt(int(h)),swellAt(min(31,int(h)+1)),fract(h))*sea.z;
    float bin=clamp(abs(u)*16.,0.,23.);
    int a=int(bin),b=min(23,a+1);
    float band=mix(detail[a/4][a%4],detail[b/4][b%4],fract(bin))*sea.z;
    float phase=z*.97+t*.37;
    float river=abs(x+.13*sin(phase*.62)+.04*cos(phase*1.2));
    float bank=smoothstep(.30,1.70,river);
    float broad=.5+.5*sin(2.5*x+.8*sin(phase*1.6)+phase);
    float ridge=.5+.5*sin(4.6*x-2.8*phase+.86*sin(3.*x+phase));
    float fold=.5+.5*cos(9.*x+phase*5.);
    float swell=.11+.22*broad+.19*ridge+.055*fold;
    swell+=.25*sound.x+.13*sound.w+.11*sound.y*ridge+.09*band*fold;
    float water=.003*sin(11.*z+t*.89+x*4.)+.002*sin(x*17.-z*8.-t*.71);
    float height=mix(water,swell,bank)*smoothstep(.0,.13,row)*(1.-smoothstep(.84,1.,row));
    float v=(.72-height)*inv+lens.y;
    float sy=view.w+v*sea.x;
    world=vec3(x,height,z);
    surface=vec3(bank,sound.w,band);
    screen=vec2(u,v);
    gl_Position=vec4((vec2(sx,sy)/view.xy*2.-1.)*vec2(1.,-1.)*z,0.,z);
}
