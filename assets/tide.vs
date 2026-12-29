#version 330
// The plane is indexed from the horizon towards the camera. Its columns
// follow the view frustum, so detail stays evenly distributed on screen.
in vec3 vertexPosition;
uniform vec4 view;   // screen dimensions, center of the stage in pixels
uniform vec4 sea;    // projection scale, travel, response gain, subframe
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
    // A ridge at fixed world depth approaches the eye as travel increases.
    // The projected grid stays fixed, so no vertices pop in at the near plane.
    float depth=z+sea.y;
    float h=clamp(31.*row-sea.w,0.,31.);
    vec4 sound=mix(swellAt(int(h)),swellAt(min(31,int(h)+1)),fract(h))*sea.z;
    float bin=clamp(abs(u)*16.,0.,23.);
    int a=int(bin),b=min(23,a+1);
    float band=mix(detail[a/4][a%4],detail[b/4][b%4],fract(bin))*sea.z;
    float river=abs(x+.115*sin(.9*depth)+.045*cos(1.7*depth));
    float bank=smoothstep(.23,1.43,river);
    float broad=.5+.5*sin(2.5*x+.8*sin(1.6*depth)+depth);
    float ridge=.5+.5*sin(4.6*x-2.8*depth+.86*sin(3.*x+depth));
    float fold=.5+.5*cos(9.*x+5.*depth);
    float swell=.065+.24*broad+.245*ridge+.055*fold;
    // Sound accents the profile without moving landmarks in reverse.
    swell+=.085*sound.x+.055*sound.w+.075*sound.y*ridge+.06*band*fold;
    float water=.003*sin(11.*depth+x*4.)+.002*sin(x*17.-depth*8.);
    // Higher outer ridges frame the horizon. Keep the central channel
    // low so the near field expands to the sides as well as downwards.
    swell+=.25*smoothstep(.72,2.4,river)*(.3+.7*broad);
    float height=mix(water,swell,bank)*smoothstep(.025,.20,row)*(1.-smoothstep(.86,1.,row));
    float v=(.72-height)*inv+lens.y;
    float sy=view.w+v*sea.x;
    world=vec3(x,height,z);
    surface=vec3(bank,sound.w,band);
    screen=vec2(u,v);
    gl_Position=vec4((vec2(sx,sy)/view.xy*2.-1.)*vec2(1.,-1.)*z,0.,z);
}
