#version 330
in vec3 world;
in vec2 screen;
in vec3 surface;
uniform vec3 primary,secondary;
uniform vec4 view,sea;
out vec4 finalColor;

float contour(float u,float px) {
    float d=max(.00001,fwidth(u));
    float line=abs(fract(u+.5)-.5)/d;
    return (1.-smoothstep(.0,px,line))*(1.-smoothstep(.32,.68,d));
}

void main() {
    float z=world.z;
    float depth=z+sea.y;
    vec3 n=normalize(cross(dFdx(world),dFdy(world)));
    if(n.y<0.) n=-n;
    // The reflective channel needs a continuous normal across triangles.
    float p=11.*depth+4.*world.x, q=17.*world.x-8.*depth;
    vec3 water=normalize(vec3(-.012*cos(p)-.034*cos(q),1.,-.033*cos(p)+.016*cos(q)));
    n=normalize(mix(water,n,smoothstep(.04,.44,surface.x)));
    vec3 eye=normalize(vec3(0.,.72,0.)-world);
    vec3 light=normalize(vec3(-world.x,.9,5.));
    float rim=pow(1.-clamp(dot(n,eye),0.,1.),3.);
    float gleam=pow(max(0.,dot(n,normalize(light+eye))),14.);
    // Every luminous contour belongs to the terrain. Use 240 lines per
    // travel period so wrapping the clock never changes the projected grid.
    float latitude=depth*(24./6.28318530718)+.21*sin(2.*world.x+.8*depth);
    float crest=contour(latitude,1.65);
    float halo=contour(latitude,5.);
    float thread=contour(world.x*3.2,1.);
    float bank=surface.x;
    float glow=.16+world.y*.82+surface.y*.15+.12*surface.z;
    vec3 red=mix(primary,secondary,clamp(.24+world.y*.7,0.,1.));
    vec3 gold=mix(secondary,vec3(1.,.9,.76),.56);
    vec3 ground=vec3(.035,.008,.024)+primary*(.034+.21*world.y+.07*rim);
    ground+=red*(crest*(.28+glow)+halo*.12+thread*.07+rim*.17)*bank;
    float reflection=exp(-abs(screen.x)*8.)*(1.-.94*bank);
    float shimmer=.5+.5*sin(depth*24.+1.4*sin(depth*13.)+n.x*3.)*(1.-smoothstep(.015,.10,fwidth(z)));
    ground+=gold*reflection*(.19+.29*gleam+.11*crest+.12*shimmer)*min(1.,z*.48);
    ground+=gold*(.12+.16*surface.y)*gleam;
    float fog=smoothstep(3.,21.,z);
    vec3 haze=primary*.28+gold*.55*exp(-abs(screen.x)*6.);
    ground=mix(ground,haze,fog);
    float split=1.-smoothstep(.34,.485,view.z/view.x);
    float fade=1.-split*smoothstep(.48,.82,screen.x);
    float ink=smoothstep(.46,.69,screen.y)*(1.-smoothstep(.13,.5,abs(screen.x)));
    ground*=1.-.81*ink;
    finalColor=vec4(ground,fade*(1.-smoothstep(14.,21.,z)));
}
