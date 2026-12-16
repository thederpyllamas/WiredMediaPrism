#version 450
layout(location=0) out vec4 out_color;
layout(push_constant) uniform Frame {
 vec2 u_resolution; vec2 u_mouse; vec2 u_gamepad_left; vec2 u_gamepad_right;
 float u_time; float u_delta; float u_bass; float u_mid; float u_treble; float u_energy; float u_beat;
};
void main(){
 vec2 p=(gl_FragCoord.xy*2.-u_resolution)/u_resolution.y;
 vec2 g=p*40.; vec2 id=floor(g); vec2 q=fract(g)-.5;
 float n=fract(sin(dot(id,vec2(27.1,91.7)))*43758.5453);
 q+=vec2(sin(n*6.28+u_time+n),cos(n*6.28-u_time+n))*(.08+u_energy*.15);
 float d=length(q);
 float sparkle=smoothstep(.12,.0,d)*(.25+u_beat*n);
 vec3 c=mix(vec3(.05,.1,.5),vec3(1.,.25,.9),n);
 out_color=vec4(c*sparkle*(1.+u_bass*2.),1.);
}
