#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;
uniform vec4 pulse; // played width, sweep 0..1, peak height, stroke radius

uniform vec4 lowBands, highBands;
uniform vec3 track; // total width, style, pointer active
uniform vec4 railColor, thumbColor;

float magnitude(float f) {
    float bands[8] = float[8](lowBands.x,lowBands.y,lowBands.z,lowBands.w,
                             highBands.x,highBands.y,highBands.z,highBands.w);
    float k=clamp(f*7.,0.,7.);
    int i=int(k);
    return mix(bands[i],bands[min(7,i+1)],smoothstep(0.,1.,fract(k)));
}

float bell(float x) { return exp(-x*x); }
float edge(float d,float pixel) { return clamp(.5-d/pixel,0.,1.); }
void main() {
    // The quad is fixed. Fractional coverage moves both ends of the gap
    // and the pointer together, independent of display density.
    float x=fragTexCoord.x*(track.x+10.)-5.;
    float mode=track.y;
    float pixel=max(fwidth(x),.001);
    float y=(fragTexCoord.y-.5)*16.;
    float head=pulse.x;
    float t=clamp(x,0.,head);
    // Anchor each complex to the rail. Only the leading edge advances.
    float u=mod(t+12.,72.)-36.;
    float envelope=smoothstep(0.,8.,t)*smoothstep(6.,16.,head-t);
    float ecg=-.15*bell((u+13.)/3.5)+.25*bell((u+4.)/2.1)-bell(u/2.55)
              +.43*bell((u-4.1)/2.3)-.18*bell((u-13.)/4.5);
    float path=.70*pulse.z*envelope*ecg;
    if (mode>1.5) {
        float band=magnitude(t/max(1.,head));
        path=4.2*band*sin(.39*t)*envelope*min(1.,pulse.z);
    } else if (mode>.5) path=0.;
    float slope=dFdx(path)/pixel;
    float line=length(vec2(x-t,(y-path)*inversesqrt(1.+slope*slope)));
    float stroke=edge(line-pulse.w,pixel)*smoothstep(0.,pulse.w,head);
    // A broad glint shifts the tint without translating the trace.
    float highlight=mode>.5 ? 0. : (.5+.5*cos(.021*t-6.2831853*pulse.y))*envelope*min(1.,pulse.z);
    vec3 ink=mix(fragColor.rgb,vec3(1.),.085*highlight);
    float start=head+min(head,4.);
    float radius=clamp(.5*(track.x-start),0.,1.15+.35*track.z);
    float center=clamp(x,start+radius,max(start+radius,track.x-radius));
    float rest=edge(length(vec2(x-center,y))-radius,pixel)*min(1.,radius/pixel);
    float knob=track.z*edge(length(vec2(x-head,y))-(2.5+1.5*track.z),pixel);
    // Composite in premultiplied form, then return straight alpha to raylib.
    float bg=railColor.a*rest*(1.-stroke);
    float alpha=mix(stroke+bg,1.,knob);
    vec3 rgb=mix(ink*stroke+railColor.rgb*bg,thumbColor.rgb,knob);
    finalColor=vec4(rgb/max(alpha,.00001),alpha);
}
