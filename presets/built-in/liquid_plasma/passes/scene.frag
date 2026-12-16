#version 450
layout(location = 0) out vec4 out_color;
layout(push_constant) uniform Frame {
    vec2 u_resolution; vec2 u_mouse; vec2 u_gamepad_left; vec2 u_gamepad_right;
    float u_time; float u_delta; float u_bass; float u_mid;
    float u_treble; float u_energy; float u_beat;
};
float field(vec2 p) {
    p += u_gamepad_left * 0.15;
    vec2 q = vec2(sin(p.x + u_time), cos(p.y - u_time));
    return sin(p.x + q.x * u_mid) + cos(p.y + q.y * u_mid);
}
void main() {
    vec2 p=(gl_FragCoord.xy*2.0-u_resolution)/u_resolution.y;
    float f=field(p)+field(p+field(p)*0.35);
    vec3 c=0.5+0.5*cos(vec3(0.0,2.0,4.0)+f*2.0-u_time*0.3);
    out_color=vec4(c*(0.35+u_energy*0.6+u_beat*0.25),1.0);
}
