#version 330
in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec4 geometry;    // sleeve origin, side and platter angle
uniform vec3 resonance;   // scene, audio-driven phase and transient strength
uniform vec4 environment; // logical viewport, light strength, texture origin

vec3 art(vec2 uv) {
    uv = clamp(uv, .002, .998);
    if (environment.w > .5) uv.y=1.-uv.y;
    return texture(texture0,uv).rgb;
}
float sq(float x) { return x*x; }
float mask(float d, float aa) { return 1.-smoothstep(-aa,aa,d); }
float jacket(vec2 p) {
    vec2 d=abs(p-.5)-.482;
    return min(max(d.x,d.y),0.)+length(max(d,0.))-.018;
}
vec3 vinyl(vec2 p, float r, float aa) {
    float a=geometry.w;
    vec2 v=mat2(cos(a),-sin(a),sin(a),cos(a))*p;
    vec2 n=p/max(r,.001);
    float beam=abs(dot(n,vec2(.56,-.82849)));
    float shine=pow(min(1.,beam),24.)+.24*pow(abs(n.x),48.);
    float ring=r*geometry.z;
    float groove=cos(ring*2.8+.4*v.x)*clamp(1.35-aa*geometry.z,0.,1.);
    float track=.5+.5*cos(r*105.+.9*sin(r*56.));
    float light=(.035+.026*track+.018*groove)+shine*(.41+.082*groove+.11*track);
    light+=.24*exp(-sq((r-.456)/.004))+.085*exp(-sq((r-.439)/.002));
    light+=.015*cos(atan(v.y,v.x)*3.)*shine;
    vec3 surface=vec3(.024,.022,.030)+vec3(.94,.95,1.)*light;
    if (r<.18) {
        surface=mix(surface,art(.5+v/.318)*.93,mask(r-.159,aa));
        surface=mix(surface,vec3(.015),mask(r-.012,aa));
        surface+=.20*exp(-sq((r-.014)/.002));
    }
    return surface;
}
uniform vec4 lowBands, highBands;
uniform float preview;

// The main thread uploads one coherent audio snapshot for every pass.
uniform vec4 history[32],detail[6];
uniform vec3 primary, secondary;
uniform vec4 optics; // atmosphere, composition, intensity, quality
uniform vec2 setting; // picture aspect, fractional history offset
uniform sampler2D picture;

float energyAt(float x) {
    float bin=clamp(x*23.,0.,23.);
    int a=int(bin), b=min(23,a+1);
    return mix(detail[a/4][a%4],detail[b/4][b%4],fract(bin))*optics.z;
}
vec4 past(float row) {
    float t=clamp(row-setting.y,0.,31.);
    return mix(history[int(t)],history[min(31,int(t)+1)],fract(t))*optics.z;
}
float hash(vec2 p) {
    vec3 n=fract(p.xyx*vec3(.1031,.1030,.0973));
    n+=dot(n,n.yzx+33.33);
    return fract((n.x+n.y)*n.z);
}
vec3 sky(vec2 uv,vec2 q,vec3 base) {
    if (optics.x==2.) return vec3(0.);
    if (optics.x==3. && setting.x>0.) {
        float a=environment.x/(environment.y*setting.x);
        vec2 st=(uv-.5)*vec2(min(a,1.),min(1./a,1.))+.5;
        return texture(picture,st).rgb*(.12+.34*environment.z);
    }
    if (optics.x==1.) {
        // Low spatial frequencies from a fixed grid of jacket colors.
        vec2 u=smoothstep(vec2(.0),vec2(1.),uv);
        vec3 top=mix(art(vec2(.2,.2)),art(vec2(.8,.2)),u.x);
        vec3 bottom=mix(art(vec2(.2,.8)),art(vec2(.8,.8)),u.x);
        return mix(base,mix(top,bottom,u.y),.46*environment.z);
    }
    float d=length(q-vec2(.33*sin(resonance.y*(resonance.x==4.?.2:.18)),-.16));
    return base+primary*(.065+.04*resonance.z)*exp(-d*d*2.)*environment.z;
}

// Project successive rows of the spectrum into a vanishing point. Invert
// the floor projection to visit only the ridges near this fragment.
vec3 tide(vec2 q,vec3 base,float aa) {
    float t=resonance.y, y=q.y-.07;
    float x=abs(q.x);
    vec3 sun=mix(secondary,vec3(1.,.84,.77),.57);
    float shaft=exp(-x*4.5);
    float fog=exp(-abs(y)*8.);
    vec3 c=base+primary*(.16+.30*shaft)*fog+sun*.16*shaft*exp(-abs(y)*20.);
    if (preview<0.) {
        vec2 st=q*vec2(123.,123.);
        float star=hash(floor(st));
        float twinkle=.7+.3*sin(t*.4+31.*star);
        c+=sun*smoothstep(.982,1.,star)*exp(-length(fract(st)-.5)*9.)*twinkle*(1.-smoothstep(-.35,.0,y));
        return c;
    }
    if (y<-.11 || x>2.4) return c;
    float pos=sqrt(max(0.,y)*1.45);
    // The preview and shader-only layout move their rows out from the
    // horizon. The full scene projects a persistent world-space mesh.
    float travel=fract(t*(30./6.28318530718));
    float start=max(0.,floor(pos*32.-travel)-3.);
    float edge=smoothstep(.04,.65,x);
    float mid=.28*exp(-sq(x*4.));
    float flow=.015*sin(8.*q.x+t*.6)+.01*cos(q.x*20.-t*.3);
    float fine=energyAt(x*.9);
    float peak=0.,shine=0.;
    for(int j=0;j<13;j++) {
        float i=start+float(j)+travel;
        if(i>32.) break;
        float z=i/32.;
        // New samples enter at the horizon, matching the mesh in tide.vs.
        vec4 v=past(31.*z);
        float shape=.5+.5*sin(7.*x+z*9.-t*1.3);
        float ridge=(.031+.052*v.x+.038*v.w)*shape+.023*v.y*cos(x*21.+9.*z-t*1.3);
        ridge+=.018*(v.z+fine)*sin(56.*x+z*13.-t);
        float lift=(edge*ridge+flow)*(.22+.78*z);
        float distance=y-(.69*z*z-lift);
        float thickness=max(aa*1.35,.00068+.00054*z);
        float line=exp(-abs(distance)/thickness);
        float farFade=smoothstep(.0,.13,z);
        peak=max(peak,line*farFade*(.57+mid+.36*v.w+.22*v.y));
        shine=max(shine,exp(-abs(distance)*97.)*farFade*(.22+.25*v.x));
    }
    float reflectLight=shaft*(.44+.56*sq(sin(125.*q.y+sin(q.y*28.+t))));
    vec3 ink=mix(primary,sun,.18+.63*shaft);
    vec3 sea=base*.66+ink*(peak+shine*.62)+sun*reflectLight*.34*exp(-max(0.,y)*5.);
    return mix(c,sea,smoothstep(-.05,.05,y));
}

vec3 curtains(vec2 q,vec3 base) {
    float phase=resonance.y*.38;
    float f=energyAt(abs(q.x)*.76);
    vec3 c=base;
    for(int j=0;j<3;j++) {
        float i=float(j);
        float u=q.x+.078*sin(q.x*8.+phase+i)+.18*q.y;
        float wave=.16*sin(u*4.-phase+i*1.3)+.046*cos(u*10.+phase)+.10*i-.11;
        float y=q.y-wave-.024*f;
        float comb=.56+.25*cos(u*116.+i)+.18*sin(u*275.-i);
        float curtain=exp(-abs(y)*(y<0.?4.5:23.));
        vec3 tint=mix(primary,secondary,clamp(.27*i+.35+.29*sin(u*3.),0.,1.));
        c+=tint*curtain*(.16+.30*comb+.28*f)+mix(tint,vec3(1.),.43)*.35*exp(-abs(y)*95.);
    }
    return c;
}

// Polar coordinates unwrap concentric streams. A bounded number of cells
// per fragment can represent thousands of pin lights at different depths.
vec3 stream(vec2 q,vec3 base,float aa) {
    float r=max(length(q),.025), phase=resonance.y;
    float a=atan(q.y,q.x)/6.2831853;
    vec3 c=base;
    float sparks=0.;
    for(int j=0;j<4;j++) {
        if(j>=2 && optics.w<.35) break;
        float i=float(j);
        float lanes=64.+16.*i;
        float ray=(a+.038*sin(4.*r-phase*.3+i)+.04*i+.055*r)*lanes;
        float z=log(r)*(14.+2.*i)-phase*(2.+.34*i);
        vec2 cell=floor(vec2(ray,z));
        cell.x=mod(cell.x,lanes);
        float seed=hash(cell);
        vec2 pos=fract(vec2(ray,z))-.5+.58*(vec2(seed,hash(cell+14.))-.5);
        float energy=energyAt(seed);
        vec2 d=pos*vec2(1.,.84-.35*min(1.,energy));
        float w=.026+.047*seed+.055*energy+aa*5./r;
        float lum=exp(-dot(d,d)/(w*w));
        float breathe=.62+.38*sin(seed*32.+phase*.82);
        float fade=smoothstep(.13,.5,r)*(1.-smoothstep(.76,1.65,r));
        sparks+=lum*fade*breathe*(.24+.74*seed+energy);
    }
    vec3 ink=mix(primary,secondary,.5+.5*sin(26.*a+2.*r));
    return c+ink*(.18*exp(-sq((r-.4)*3.))+sparks)+vec3(.4,.26,.23)*sq(sparks);
}

vec3 corona(vec2 q,vec3 base,float aa) {
    float r=length(q);
    vec2 n=q/max(r,.001);
    float phase=resonance.y;
    float a=atan(n.y,n.x);
    float bin=energyAt(abs(a)/3.141593);
    float twist=sin(a*9.+phase)+.41*sin(a*22.-phase*.67);
    float v=.58+.24*sin(a*31.+twist*3.+phase)+.18*cos(a*71.+twist*3.);
    float radius=.273+.008*twist+.04*bin+.018*resonance.z;
    float d=r-radius;
    float flash=exp(-abs(d)*24.)*v;
    vec3 amber=mix(secondary,vec3(1.,.76,.49),.5);
    float thread=exp(-abs(d)/max(.002,aa*1.6));
    float glow=exp(-abs(r-.275)*7.);
    return base+primary*(glow*.5+flash*.76)+amber*(thread+.64*flash+.5*exp(-abs(r-.264)*94.));
}

vec3 ripple(vec2 q,vec3 base,float aa) {
    vec2 st=vec2(q.x,(q.y-.08)*1.82);
    float r=length(st), t=resonance.y;
    float theta=atan(st.y,st.x);
    float d=r+.012*sin(theta*6.+t+r*17.)+.005*cos(theta*12.-t*.5);
    vec4 sound=past(d*24.);
    float v=cos(d*57.-t*2.7+sound.x*.92);
    float line=smoothstep(.66,1.,v);
    float light=pow(abs(cos(theta+.68+.15*v)),5.);
    float fade=smoothstep(.17,.33,r)*(1.-smoothstep(.7,1.54,r));
    vec3 ink=mix(primary,secondary,.35+.35*sin(theta*2.));
    return base+ink*fade*(.085+.15*sound.y+line*(.24+light*.64+sound.w*.37))
        +vec3(.77,.58,.47)*light*fade*pow(line,5.)*.46;
}

float spectrum(float t) {
    float bands[8]=float[8](lowBands.x,lowBands.y,lowBands.z,lowBands.w,
                            highBands.x,highBands.y,highBands.z,highBands.w);
    float k=clamp(t*7.,0.,7.);
    int i=int(k);
    return optics.z*mix(bands[i],bands[min(7,i+1)],smoothstep(0.,1.,fract(k)));
}

vec3 aura(vec2 p,vec3 base,vec3 glow,float aa) {
    vec2 q=p-vec2(.75,.5);
    float r=length(q);
    const float rad=.276;
    // Leave the native-resolution artwork untouched. Only shade the annulus.
    if (r<rad-aa) return art(q/(2.*rad)+.5);
    if (r>.63) return base;

    float angle=atan(q.x,q.y);
    float t=abs(angle)*.318309886;
    float energy=spectrum(t);
    float bass=optics.z*(.55*lowBands.x+.30*lowBands.y+.15*lowBands.z);
    float air=optics.z*.5*(highBands.z+highBands.w);
    float phase=resonance.y;
    float hit=resonance.z;
    // Integer angular harmonics close exactly across the seam. The two
    // counter-rotating folds travel only as sound feeds the phase.
    float fold=sin(3.*angle-phase+1.3*energy);
    float curl=cos(7.*angle+phase+1.4*bass);
    float swell=.35+.029*bass+.032*hit+.035*energy;
    float orbit=swell+(.018+.016*energy)*fold+(.008+.010*air)*curl;
    float d=r-orbit;
    float filament=.020*sin(5.*angle+phase+fold)+.009*curl;
    float fringe=1.-smoothstep(.49,.62,r);
    vec3 fire=mix(primary,secondary,smoothstep(.38,1.,t));
    fire=mix(fire,primary,smoothstep(-.4,.4,q.x)*.58);

    float field=exp(-sq(d*17.));
    float line=.5+.5*cos((d+.65*filament)*245.);
    float ribs=sq(sq(line))*(1.-smoothstep(.003,.010,aa));
    float edge=exp(-abs(d+filament)/max(.0025,aa*1.65));
    float beam=exp(-abs(d)*52.);
    float inner=exp(-abs(r-rad-.012)*130.);
    vec3 light=fire*((.16+.12*bass+.055*hit)*exp(-sq((r-.4)*6.))
              +field*(.13+.14*energy+.145*ribs)+.35*beam+.38*edge);
    light+=vec3(1.,.68,.54)*edge*(.14+.32*beam+.08*hit);
    // Exact 156 spokes around a full circle, with coverage based on
    // physical pixel size. Suppress subpixel ticks in the small previews.
    if (aa<.004 && r>.379) {
        float spoke=abs(fract(angle*(156./6.283185307)+.5)-.5);
        float width=clamp(aa*25./r,.012,.20);
        float ticks=mask(spoke-.122,width);
        float foot=max(.398,orbit+.041);
        float tip=foot+.012+.058*energy+.014*air;
        light+=fire*ticks*(.18+.28*energy)*(1.-smoothstep(.002,.004,aa))
               *smoothstep(foot,foot+.008,r)*mask(r-tip,max(.006,aa*1.6));
    }
    // Roll off high red intensity while preserving the fine coral ridges.
    vec3 c=base+(light/(1.+.50*light))*fringe;
    float sheen=smoothstep(.22,1.,light.r)*fringe;
    c+=vec3(.0,.13,.115)*sheen;
    c+=mix(glow,fire,.7)*.4*inner;
    c+=vec3(.74,.49,.43)*mask(abs(r-rad-.005)-.0008,aa);
    if (r<rad+aa) c=mix(c,art(q/(2.*rad)+.5),mask(r-rad,aa));
    return c;
}

vec3 cascade(vec2 p,vec3 base,vec3 glow,float aa) {
    vec2 q=p-vec2(.75,.5);
    float tx=abs(q.x);
    float f=clamp((tx-.19)*1.6,0.,1.);
    float energy=spectrum(f);
    float bass=optics.z*.5*(lowBands.x+lowBands.y);
    float tip=.16*sin(6.7*q.x+energy*2.7)+.035*cos(17.*q.x-highBands.x*4.);
    float spread=.085+.17*energy+.024*cos(9.*q.x);
    float v=(q.y-tip)/spread;
    float phase=v*26.+3.*sin(v*3.+q.x*6.+4.*bass-resonance.y*.5)+resonance.y;
    float line=pow(max(0.,.5+.5*cos(phase)),6.)*(1.-smoothstep(.006,.013,aa));
    float fade=(1.-smoothstep(.53,.87,tx))*(1.-smoothstep(.35,.52,abs(q.y)));
    vec3 hue=mix(primary,secondary,smoothstep(-.8,.8,q.x));
    base+=curtains(q*1.6,vec3(0.))*.26*fade;
    base+=fade*hue*((.26+.54*line+.8*energy)*exp(-v*v)+.24*exp(-sq(v*.45)));
    base+=fade*vec3(1.,.63,.43)*(.26+energy)*exp(-abs(v)*22.);
    vec2 st=q/.62+.5;
    float d=jacket(st);
    base*=1.-.75*exp(-max(0.,jacket(st-vec2(0.,.04)))*18.);
    return mix(base,art(st)+.22*exp(-abs(d)*geometry.z),mask(d,aa*1.6));
}

void main() {
    vec2 uv=fragTexCoord;
    vec2 p=(uv*environment.xy-geometry.xy)/geometry.z;
    float aa=max(.00035,fwidth(p.x)*.65);
    vec3 glow=art(vec2(.48,.43))*.33+art(vec2(.31,.67))*.24+art(vec2(.67,.54))*.43;
    glow=mix(primary*.36,glow,.62);
    float pool=exp(-.56*(sq(p.x-.68)+sq(p.y-.7)));
    vec3 base=vec3(.044,.037,.052)+environment.z*glow*(.11+.33*pool);
    base+=vec3(.078,.039,.037)*exp(-6.*sq(uv.x-.08)-3.*sq(uv.y-.89));
    base*=1.-.32*smoothstep(.45,1.,uv.x);
    vec2 q=p-vec2(.75,.5);
    base=sky(uv,q,base);
    vec3 color=base;
    float mode=resonance.x;
    bool poster=mode==9. || optics.y==2.;
    if(optics.y==3.) q.y+=.10;
    if(optics.y==4.) q.x*=.76;
    if(mode<4.) p=q+vec2(.75,.5);
    if(mode>=4.) {
        if(mode==4.) color=tide(q,base,aa);
        else if(mode==5.) color=curtains(q,base);
        else if(mode==6.) color=stream(q,base,aa);
        else if(mode==7.) color=corona(q,base,aa);
        else if(mode==8.) color=ripple(q,base,aa);
        else color=curtains(q,base)*.55;
        if(!poster) {
            vec2 center=mode==4.?vec2(0.,-.130):vec2(0.);
            float width=mode==4.?.44:mode==7.?.515:.49;
            if(optics.y==1.) width=.72;
            vec2 st=(vec2(p.x-.75,q.y)-center)/width+.5;
            bool circle=(mode==4. || mode==7. || mode==8.) && optics.y!=1.;
            float d=(circle?length(st-.5)-.5:jacket(st))*width;
            float disk=mask(d,aa);
            if(mode==4. && preview>=0. && optics.y!=1.) disk*=mask(q.y-.07,aa);
            vec3 rim=mix(primary,secondary,.55);
            color+=rim*(.33+.13*resonance.z)*exp(-abs(d)*25.);
            color=mix(color,art(st),disk);
            color+=rim*.32*exp(-abs(d)/max(.001,aa*1.7));
        }
    }
    else if (resonance.x<.5) color=aura(p,base,glow,aa);
    else if (resonance.x<1.5) color=cascade(p,base,glow,aa);
    else if (resonance.x>2.5) {
        vec2 st=p-vec2(.25,0.);
        float d=jacket(st);
        color*=1.-.57*exp(-max(0.,jacket(st-vec2(0.,.04)))*17.);
        color=mix(color,art(st),mask(d,aa));
    }
    else if (p.x>-.36 && p.x<1.88 && p.y>-.36 && p.y<1.46) {
        bool reflected=p.y>1.;
        vec2 st=vec2(p.x,reflected ? 2.-p.y:p.y);
        vec2 center=st-vec2(1.047,.505);
        float r=length(center);
        float d=jacket(st);
        float contact=exp(-sq((p.y-1.)*16.))*exp(-sq((p.x-.61)*1.46));
        base*=1.-.58*contact;
        color=base*(1.-.34*exp(-12.*max(0.,min(jacket(p-vec2(.025,.046)),length(p-vec2(1.06,.544))-.46))));
        if (r<.47) color=mix(color,vinyl(center,r,aa),mask(r-.462,aa));
        color*=1.-.52*exp(-32.*max(0.,d));
        if (d<aa) {
            vec3 printColor=art(st)+.1*exp(-abs(d)*geometry.z*.9);
            printColor+=vec3(.06)*pow(max(0.,1.-st.y),5.)*max(0.,1.-st.x);
            color=mix(color,printColor,mask(d,aa));
        }
        if (reflected) color=mix(base,color,.42*exp(-13.*(p.y-1.)));
    }
    if(poster) color*=.40;
    if(optics.y==1. && mode<4.) {
        vec2 st=q/.79+.5;
        color=mix(color,art(st),mask(jacket(st),aa));
    }
    // Reserve calm ink behind text and the adjacent queue.
    float split=1.-smoothstep(.34,.485,(geometry.x+.75*geometry.z)/environment.x);
    color=mix(color,base*.56,split*smoothstep(.56,.85,p.x-.75));
    if(preview<.5) color*=1.-.52*smoothstep(.92,1.14,p.y);
    float grain=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
    vec2 corner=abs((uv-.5)*environment.xy)-.5*environment.xy+10.;
    float alpha=preview>.5 ? mask(length(max(corner,0.))-10.,.6) : 1.;
    finalColor=vec4(color+(grain-.5)*.010,alpha);
}
