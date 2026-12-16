#version 450
layout(location=0) out vec4 out_color;
layout(push_constant) uniform Frame {
 vec2 u_resolution; vec2 u_mouse; vec2 u_gamepad_left; vec2 u_gamepad_right;
 float u_time; float u_delta; float u_bass; float u_mid; float u_treble; float u_energy; float u_beat;
};
void main(){
 vec2 p=(gl_FragCoord.xy*2.-u_resolution)/u_resolution.y;
 float r=length(p);
 float ribbon=sin(p.x*12.+sin(p.y*5.+u_time)*2.+u_mid*3.);
 float line=smoothstep(.06,.0,abs(p.y-ribbon*.12-u_treble*.03));
 vec3 c=.5+.5*cos(vec3(0,2.1,4.2)+r*8.-u_time+u_bass);
 out_color=vec4(c*(.12+line*(.5+u_energy)+u_beat*.25),1.);
}
