#version 330
// All geometry and light positions use logical pixels. The sampling grid
// stays independent of the window's backing scale.
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform vec4 rect;
uniform vec4 scene; // viewport, phase, level
uniform vec4 optics; // radius, material, cursor
uniform vec4 tint; // accent, appearance (-1 adaptive, 0 dark, 1 light)
uniform vec4 primary; // dominant, transmission scale
uniform vec4 secondary; // secondary, blur scale
out vec4 finalColor;

vec3 atmosphere(vec2 uv) {
    vec2 p = uv - .5;
    float t = scene.z*.16;
    float d = p.y + .31*sin(3.9*p.x+t) - .18*cos(1.7*p.y-t*.6);
    float strand = exp(-9.*abs(d)) + .5*exp(-19.*abs(d+.105));
    float glow = exp(-6.*dot(p-vec2(.45,-.29),p-vec2(.45,-.29)));
    float halo = exp(-12.*dot(p+vec2(.50,.29),p+vec2(.50,.29)));
    float light = strand*(.045+.08*abs(p.x)) + glow*.095 + halo*.09;
    if (tint.a<0.) {
        vec3 illumination = primary.rgb*(.18*glow+.065*strand)
                          + secondary.rgb*(.17*halo+.046*strand);
        return fragColor.rgb + illumination*(1.+min(scene.w,.6)*.38);
    }
    vec3 dye = tint.rgb*vec3(.78,.66,.82);
    // A broad secondary reflection keeps the material legible where no
    // artwork is present. It follows the same clock as the primary glow.
    vec2 lobe = p - vec2(-.37+.09*sin(t),.27+.13*cos(t));
    vec3 pearl = vec3(.067,.041,.105)*exp(-14.*dot(lobe,lobe));
    // Broad pools of light give clear surfaces something to refract even
    // without wallpaper. Keep the middle of the library dark for reading.
    vec2 flare = p-vec2(.36,-.37);
    pearl += vec3(.12,.026,.046)*exp(-12.*dot(flare,flare));
    float sweep = p.y+.21*cos(4.2*p.x+t*.3)-.045;
    pearl += vec3(.048,.014,.026)*exp(-28.*sweep*sweep);
    return fragColor.rgb + (vec3(.014,.014,.021)+pearl)*(1.-tint.a)
        + (dye - tint.a*.86)*light*(1.16+min(scene.w,.6)*.55);
}

vec3 frost(vec2 point, float spread) {
    vec2 uv = vec2(point.x,scene.y-point.y)/scene.xy;
    // Modal sheets need stronger diffusion to hide text behind them.
    // Fractional offsets fold two adjacent texels into one filtered fetch.
    if (secondary.w==0.) return texture(texture0,uv).rgb;
    if (spread > 10.) {
        // Pair adjacent taps in each dimension and split the center tap.
        // The 7x7 kernel becomes 16 bilinear reads at quarter resolution.
        const float k[4] = float[4](.165,.335,.335,.165);
        const float delta[4] = float[4](-2.29697,-.602985,.602985,2.29697);
        vec2 texel = secondary.w/vec2(textureSize(texture0,0));
        vec3 soft = vec3(0.);
        for (int y=0;y<4;y++) for (int x=0;x<4;x++)
            soft += texture(texture0,uv+vec2(delta[x],delta[y])*texel).rgb*k[x]*k[y];
        return soft;
    }
    vec2 r = spread*secondary.w/scene.xy;
    vec3 c = texture(texture0,uv).rgb*.2;
    c += .125*(texture(texture0,uv+vec2(r.x,0)).rgb + texture(texture0,uv-vec2(r.x,0)).rgb
             + texture(texture0,uv+vec2(0,r.y)).rgb + texture(texture0,uv-vec2(0,r.y)).rgb);
    c += .075*(texture(texture0,uv+r).rgb + texture(texture0,uv-r).rgb
             + texture(texture0,uv+vec2(r.x,-r.y)).rgb + texture(texture0,uv+vec2(-r.x,r.y)).rgb);
    return c;
}

void main() {
    vec2 uv = fragTexCoord;
    float kind = optics.y;
    if (kind < .5) {
        finalColor = vec4(atmosphere(uv),1.);
        return;
    }
    vec2 size = rect.zw;
    vec2 p = (uv-.5)*size;
    float radius = min(optics.x,min(size.x,size.y)*.5);
    vec2 q = abs(p)-size*.5+radius;
    float d = length(max(q,0.)) + min(max(q.x,q.y),0.)-radius;
    float aa = max(.35,.65*fwidth(d));
    float coverage = 1.-smoothstep(-aa,aa,d);
    if (coverage<=0.) discard;
    vec2 normal = sign(p)*normalize(max(q,vec2(.0001)) +
        (max(q.x,q.y)<0. ? (q.x>q.y ? vec2(1.,0.) : vec2(0.,1.)) : vec2(0.)));
    float depth = max(-d,0.);
    bool pane = kind < 1.5;
    bool red = kind > 2.5 && kind < 3.5;
    bool selected = kind > 3.5 && kind < 4.5;
    bool sheet = kind > 4.5 && kind < 5.5;
    bool player = kind > 5.5;
    vec2 pos = rect.xy+uv*size;
    float light = max(tint.a,0.);
    vec3 base = fragColor.rgb;
    // Selection belongs to the surface underneath it. No separate lens or
    // raised white border for each song, sidebar entry or hovered row.
    if (selected) {
        vec3 fill = base + (1.-light)*(vec3(.026,.028,.032)+.023*(1.-uv.y));
        finalColor = vec4(fill,coverage*.91*fragColor.a);
        return;
    }
    // A circular cross-section bends the scene only near the perimeter.
    // Fade back to the undistorted image at the flat center of the lens.
    float band = min(radius,player ? 15. : pane || sheet ? 11. : 7.);
    float slope = clamp(1.-depth/max(1.,band),0.,1.);
    float bend = slope*slope*(2.-slope);
    vec2 sampleAt = pos - normal*(band*1.12*bend);
    vec3 backdrop = frost(sampleAt,sheet ? 13. : player ? 12. : pane ? 7. : 4.);
    float luminance = dot(backdrop,vec3(.2126,.7152,.0722));
    // Keep a warm backdrop from looking like a selected tab.
    float saturation = pane && size.y <= 52. ? .62 : 1.22;
    vec3 transmitted = mix(vec3(luminance),backdrop,saturation);
    // Keep lettering legible even as bright album covers pass behind it.
    transmitted = mix(transmitted/(1.+1.65*luminance),clamp(transmitted,0.,1.),light);
    float opacity = sheet ? .73 : red ? .94 : player ? .39 : pane ? .26 : .42;
    // Keep a minimum backing
    // under text even at the most transparent setting.
    float limit = sheet ? .40 : red ? .10 : player ? .72 : .82;
    float passThrough = primary.w<=1. ? primary.w*(1.-opacity)
        : mix(1.-opacity,limit,primary.w-1.);
    vec3 body = mix(base,transmitted,passThrough);
    if (!red) body=mix(body,max(body,base*.79),light);
    if (tint.a<0. && !red) body += mix(primary.rgb,secondary.rgb,uv.x)*.036;
    vec2 diff = (pos-optics.zw)/vec2(152.,105.);
    float spot = exp(-dot(diff,diff));
    float lift = player ? .066 : pane ? .033 : sheet ? .060 : red ? .0 : .058;
    vec3 pearl = vec3(.95,.975,1.);
    body += pearl*lift*(1.-light);

    // Reflections change direction around the corners. The inside of the
    // bevel darkens opposite the light before a thin ray returns at the lip.
    float key = max(dot(normal,vec2(-.52,-.854)),0.);
    float fill = max(dot(normal,vec2(.61,.792)),0.);
    float rim = 1.-smoothstep(.15,1.08,depth);
    float shoulder = 4.*bend*(1.-bend);
    float cool = clamp(.5+.5*normal.x,0.,1.);
    vec3 edge = mix(vec3(1.,.945,.94),vec3(.86,.95,1.),cool);
    float reflection = key*key*(.26+.26*(1.-uv.x)) + fill*fill*(.14+.24*uv.x);
    float glint = .064+reflection+.19*spot;
    float sky = clamp(.94-uv.y-.36*(uv.x-.5),0.,1.);
    float coat = (pane ? .021 : .041)*sky*sky + (pane ? .016 : .039)*spot;
    body += pearl*(1.-light)*coat;
    body += edge*shoulder*(.062*key*key+.039*fill*fill+.033*spot);
    body *= 1.-shoulder*(.064+.076*(1.-key))*(1.-.78*light);
    body += edge*bend*(.014+.052*key+.024*fill);
    body = mix(body,edge,clamp(rim*glint,0.,.86));
    body -= light*(.104*rim+.02*bend);
    finalColor = vec4(body,coverage*fragColor.a);
}
