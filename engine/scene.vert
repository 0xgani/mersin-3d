#version 300 es
precision highp float;
precision highp int;
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec2 uv;
layout(location=3) in vec4 color;
layout(location=4) in uvec2 type;
uniform highp sampler2D bones;
uniform mat4 vp;
uniform float time;
out vec3 P,N,C;
out vec2 coord;
flat out int m;
flat out float planeY;
void main(){
 m=int(type.x);
 P=position;N=normal;
 if(type.y!=0u){
   ivec2 p=ivec2((type.y%64u)*4u,type.y/64u);
   mat4 T=mat4(texelFetch(bones,p,0),texelFetch(bones,p+ivec2(1,0),0),
               texelFetch(bones,p+ivec2(2,0),0),texelFetch(bones,p+ivec2(3,0),0));
   P=(T*vec4(position,1.)).xyz;
   N=mat3(T)*normal;
 }
 coord=uv;C=color.bgr;
 // Planar decks, road segments, paving and roofs can share an exact height.
 planeY=type.y==0u && abs(normal.y)==1. &&
        (m==2||m==13||m==19||m==21||m==22||m==33) ? position.y : -1e5;
 if(m==14||m==27)P.xz+=vec2(.04,.017)*sin(1.8*time+.48*P.x+.38*P.z+P.y*.74);
 gl_Position=vp*vec4(P,1.);
}
