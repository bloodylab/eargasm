#version 330
in vec2 fragTexCoord;
out vec4 finalColor;
uniform vec4 params; // logical dimensions, phase, filtered audio peak
uniform vec2 style;  // artwork index, corner radius

float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx)*vec3(.1031,.1030,.0973));
    q += dot(q,q.yzx+33.33);
    return fract((q.x+q.y)*q.z);
}
mat2 spin(float a) { return mat2(cos(a),-sin(a),sin(a),cos(a)); }

// A band of continuous, perspective-compressed threads. Derivatives filter
// the tight folds instead of sampling dozens of polylines per fragment.
vec3 silk(vec2 p, float t, float shift) {
    float x = p.x;
    float a = sin(3.4*x + .69*t + shift);
    float b = cos(5.3*x - .52*t + shift);
    float top = .30*a + .12*b + .06*sin(8.*x+t);
    float bot = -.23*b + .10*sin(4.5*x-.7*t) - .18;
    float d = bot-top;
    float u = .5 + (p.y - .5*(top+bot))*d/(d*d + .00008);
    float v = clamp(u,0.,1.);
    float edge = min(abs(p.y-top),abs(p.y-bot));
    float inner = smoothstep(-.005,.005,.5*abs(d) - abs(p.y-.5*(top+bot))) * smoothstep(.002,.023,abs(d));
    float phase = (v + .14*sin(3.1*v+3.*x+t*.3))*155.;
    float pix = max(fwidth(phase), 155./(params.y*max(abs(d),.001)));
    float thread = pow(.5+.5*cos(phase),6.) * (1.-smoothstep(.7,3.8,pix));
    float gloss = pow(.5+.5*sin(7.*x+v*5.-t*.62),5.);
    float light = (.15+.85*pow(1.-v,3.)) * (.44+gloss);
    vec3 c = mix(vec3(.24,.001,.022),vec3(1.,.026,.061),light);
    c += vec3(.9,.26,.23)*pow(light,3.);
    c *= inner*(.75+thread*.75);
    c += vec3(.97,.016,.06)*(.50*exp(-edge*38.)+.44*exp(-edge*240.));
    c += vec3(.8,.43,.33)*exp(-edge*270.)*(.25+pow(.5+.5*sin(7.*x-t*.62),5.));
    return c;
}
void main() {
    vec2 uv=fragTexCoord;
    vec2 size=params.xy;
    float t=params.z*.56, level=params.w, aspect=size.x/size.y;
    vec2 p=(uv-.5)*vec2(aspect,1.);
    bool wide=aspect>1.45;
    if (wide) p.x -= aspect*.215;
    p.y /= 1.+level*.07;
    vec3 c=vec3(.055,.014,.026);
    float r=length(p);
    c += vec3(.34,.003,.035)*exp(-r*r*1.65);
    vec2 q=spin(.24+.08*sin(t*.4))*p;
    c+=silk(q*1.11+vec2(.13,.01),t*.85,2.4)*.50;
    c+=silk(q,t,0.);
    c+=silk(q*vec2(.88,1.1)+vec2(.72,-.09),t*.91,4.1)*.52;
    float seed=mod(style.x,6.);
    if (seed==1. || seed==4.) {
        vec2 z=spin(-.48)*p;
        float radius=length(z*vec2(.94,1.12));
        float angle=atan(z.y,z.x);
        float s=radius + .045*sin(4.*angle+t+radius*8.)+.026*cos(7.*angle-t*.72);
        float orb=exp(-abs(s-.32)*12.);
        float ribs=.45+.55*pow(.5+.5*sin(260.*s+t*2.),3.);
        c=vec3(.075,.018,.052)+vec3(.95,.22,.46)*orb*ribs+vec3(.94,.56,.45)*exp(-abs(s-.32)*62.);
        c+=vec3(.42,.03,.01)*exp(-dot(z+.4,z+.4)*4.);
    } else if (seed==2. || seed==5.) {
        float v=q.y+.1*sin(6.*q.x+t)+.06*cos(12.*q.x-t);
        float shine=exp(-abs(v)*5.);
        c=vec3(.022,.035,.074)+vec3(.24,.17,.55)*shine;
        c+=vec3(.6,.4,.83)*pow(.5+.5*sin(v*205.+8.*q.x),4.)*shine;
        c+=vec3(.94,.57,.53)*exp(-abs(v)*23.);
    }
    if(seed>=3.) c=mix(c.bgr,c.grb,.52);
    vec2 dust=uv*size/32.+vec2(0.,t*.11);
    vec2 cell=floor(dust);
    float fleck=hash(cell);
    vec2 speck=fract(dust)-.18-.64*vec2(fleck,hash(cell+7.));
    c+=vec3(1.,.53,.39)*smoothstep(.70,1.,fleck)*exp(-length(speck)*40.);
    if(wide) c=mix(vec3(.079,.029,.045)+vec3(.074,0.,.013)*uv.y,c,smoothstep(.15,.64,uv.x));
    c+=(hash(floor(uv*size*2.))-.5)*.032;
    vec2 corner=abs((uv-.5)*size)-size*.5+style.y;
    float sdf=length(max(corner,0.))+min(max(corner.x,corner.y),0.)-style.y;
    finalColor=vec4(c,1.-smoothstep(-.7,.3,sdf));
}
