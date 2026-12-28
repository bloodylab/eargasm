#version 330
// Field coordinates refer to the centers of the first and last logical
// pixels, exactly like pick_accent. A negative hue draws the hue rail.
uniform vec4 bounds;
uniform vec3 display;
out vec4 finalColor;
void main() {
    vec2 p = vec2(gl_FragCoord.x / display.x, display.y - gl_FragCoord.y / display.x);
    vec2 uv = clamp((p - bounds.xy - 0.5) / (bounds.zw - 1.0), 0.0, 1.0);
    float h = display.z < 0.0 ? 6.0 * uv.x : display.z;
    vec3 d = abs(vec3(h) - vec3(0.0, 2.0, 4.0));
    vec3 hue = 1.0 - clamp(min(d, 6.0-d)-1.0, 0.0, 1.0);
    vec3 rgb = display.z < 0.0 ? hue : mix(vec3(1.0), hue, uv.x)*(1.0-uv.y);
    finalColor = vec4(rgb,1.0);
}
