#version 330
// Only active during an explicit Like or Unlike. Use the same icon atlas as
// the resting glyph so the last animated frame meets the static one.
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform vec4 cells; // centers of the outline and filled glyphs in texels
uniform vec3 beat;  // phase, scale, liked
uniform vec3 ink;
out vec4 finalColor;

void main() {
    vec2 p = (fragTexCoord-.5)*2.;
    vec2 q = p/beat.y;
    float t = beat.x;
    vec2 texel = 1./vec2(textureSize(texture0,0));
    vec2 delta = clamp(q*64.,vec2(-30.),vec2(30.));
    float line = texture(texture0,(cells.xy+delta)*texel).a;
    float solid = texture(texture0,(cells.zw+delta)*texel).a;
    float mask = 1.-step(.47,max(abs(q.x),abs(q.y)));
    float fill = smoothstep(.10,.48,t+.22*q.y);
    if (beat.z < .5) fill = 1.-smoothstep(.10,.68,t+.22*q.y);
    vec3 color = mix(ink,fragColor.rgb,fill);
    float alpha = mix(line,solid,fill)*mask;

    if (beat.z > .5) {
        // Six short tapered glints drift outwards once, with a quiet afterglow.
        float travel = smoothstep(.18,.95,t);
        float envelope = smoothstep(.18,.4,t)*(1.-smoothstep(.4,.96,t));
        float r = length(p);
        float angle = mod(atan(p.y,p.x+.00001)+.18,1.04719755)-.52359878;
        vec2 ray = vec2(cos(angle),sin(angle))*r;
        ray.x -= .60+.25*travel;
        ray.x = max(0.,abs(ray.x)-.055*envelope);
        float d = length(ray);
        float aa = max(.01,.65*fwidth(d));
        float spark = (1.-smoothstep(.038-aa,.038+aa,d))*envelope;
        float glow = .20*envelope*exp(-6.*r*r);
        color = mix(color,fragColor.rgb,(1.-alpha)*envelope);
        alpha += (1.-alpha)*max(glow,spark);
    }
    finalColor = vec4(color,alpha);
}
