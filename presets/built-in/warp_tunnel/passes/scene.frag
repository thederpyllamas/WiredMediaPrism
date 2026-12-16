#version 450
layout(location=0) out vec4 out_color;
layout(push_constant) uniform Frame {
 vec2 u_resolution; vec2 u_mouse; vec2 u_gamepad_left; vec2 u_gamepad_right;
 float u_time; float u_delta; float u_bass; float u_mid; float u_treble; float u_energy; float u_beat;
};
void main(){
 vec2 p=(gl_FragCoord.xy*2.-u_resolution)/u_resolution.y;
 p+=u_gamepad_right*.08;
 float r=length(p), a=atan(p.y,p.x);
 float z=1./max(r,.05);
 float rings=sin(z*12.-u_time*(1.+u_mid*2.)+sin(a*5.+u_treble));
 float glow=smoothstep(.72,.05,abs(rings))*u_bass;
 vec3 c=.5+.5*cos(vec3(0,2,4)+a*2.+z*.4-u_time);
 out_color=vec4(c*(.15+glow+u_energy*.25+u_beat*.3),1.);
}
