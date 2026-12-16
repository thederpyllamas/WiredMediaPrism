#version 450
layout(location=0) out vec4 out_color;
layout(push_constant) uniform Frame {
 vec2 u_resolution; vec2 u_mouse; vec2 u_gamepad_left; vec2 u_gamepad_right;
 float u_time; float u_delta; float u_bass; float u_mid; float u_treble; float u_energy; float u_beat;
};
void main(){
 vec2 p=(gl_FragCoord.xy*2.-u_resolution)/u_resolution.y;
 p+=u_gamepad_left*.12;
 vec2 g=fract(p*(10.+u_mid*4.)+.5)-.5;
 float grid=smoothstep(.02,.0,min(abs(g.x),abs(g.y)));
 float moire=sin(p.x*20.+p.y*12.+u_time)*sin(p.y*20.-p.x*8.-u_time);
 vec3 c=vec3(grid*.8+abs(moire)*u_energy);
 c*=.5+.5*cos(vec3(0,2.1,4.2)+u_treble+u_beat);
 out_color=vec4(c,1.);
}
