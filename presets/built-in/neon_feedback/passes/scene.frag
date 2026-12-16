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
    p += u_gamepad_left * 0.12;
    float r = length(p);
    float a = atan(p.y, p.x) + u_time * 0.08 + u_gamepad_right.x;
    float folds = sin(r * 18.0 - u_time * 2.0 + u_bass * 4.0);
    vec3 neon = 0.55 + 0.45 * cos(vec3(0.0, 2.1, 4.2) + a * 3.0 + r * 7.0 - u_treble);
    float trail = exp(-7.0 * abs(folds)) * u_energy;
    out_color = vec4(neon * (0.24 + trail + u_beat * 0.35), 1.0);
}

