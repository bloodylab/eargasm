#version 330
// All visible placeholders share one continuous band in screen coordinates.
// The crest travels completely outside the viewport before the next cycle.
in vec4 fragColor;
uniform vec3 sweep;
out vec4 finalColor;
void main() {
    vec2 uv = gl_FragCoord.xy / sweep.xy;
    float distance = (uv.x - 0.18 * uv.y) - mix(-0.56, 1.38, sweep.z);
    float crest = 1.0 - smoothstep(0.0, 0.34, abs(distance));
    finalColor = vec4(fragColor.rgb, 0.087 + 0.105 * crest * crest);
}
