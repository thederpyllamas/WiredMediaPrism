#version 450
layout(location = 0) out vec4 out_color;
layout(push_constant) uniform Frame {
    vec2 u_resolution;
    vec2 u_mouse;
    vec2 u_gamepad_left;
    vec2 u_gamepad_right;
    float u_time;
    float u_delta;
    float u_bass;
    float u_mid;
    float u_treble;
    float u_energy;
    float u_beat;
};
void main() {
    vec2 p = (gl_FragCoord.xy * 2.0 - u_resolution) / u_resolution.y;
    p += u_mouse * 0.08;
    float r = length(p);
    float a = atan(p.y, p.x);
    float folds = 6.0 + floor(u_gamepad_right.y * 4.0);
    a = mod(a, 6.28318 / folds);
    a = abs(a - 3.14159 / folds);
    p = r * vec2(cos(a), sin(a));
    float line = sin(24.0 * p.x + u_bass * 5.0);
    vec3 c = 0.5 + 0.5 * cos(vec3(0.0, 2.0, 4.0) + r * 9.0 - u_time + u_treble);
    out_color = vec4(c * (0.2 + 0.8 * smoothstep(0.45, 0.0, abs(line))), 1.0);
}
