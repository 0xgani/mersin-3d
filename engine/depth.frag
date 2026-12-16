#version 300 es
precision highp float;
precision highp int;
precision highp sampler2DArray;
precision highp sampler2DShadow;
flat in int m;
in vec2 coord;
uniform sampler2D leaves;
void main(){
 if(m==27&&texture(leaves,coord).a<.31)discard;
 if(m==20)discard;
 if(m==35 && floor(coord.y*.25)==3. && abs(fract(coord.x)-.5)<.4725 &&
    abs(fract(coord.y*5.)-.5)>.082)discard;
}
