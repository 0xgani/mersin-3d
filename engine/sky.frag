#version 300 es
precision highp float;
precision highp int;
precision highp sampler2DArray;
precision highp sampler2DShadow;
#include "sky.glsl"
in vec2 st;
uniform mat4 inv;
out vec4 outColor;
void main(){vec4 p=inv*vec4(st*2.-1.,.00002,1.);outColor=vec4(grade(sky(normalize(p.xyz))),1.);}
