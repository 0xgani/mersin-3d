#version 300 es
precision highp float;
precision highp sampler2DArray;
#include "sky.glsl"
in vec3 P,normal;
in float breaking,depth,wake;
uniform sampler2D reflection;
uniform sampler2DArray normals;
uniform mat4 mirrorVP;
uniform bool island,compact;
uniform float strength;
out vec4 outColor;
void main(){
 gl_FragDepth=cameraDepth(1./gl_FragCoord.w);
 vec3 v=normalize(eye-P);
 vec2 p=P.xz;
 float distanceToEye=length(eye-P);
 vec2 flow=vec2(.04,-.11)*time;
 vec2 chop=texture(normals,vec3(p*.024+flow*.33,0)).rg-.5;
 chop+=texture(normals,vec3(p.yx*.084-flow.yx*.56,7)).gr-.5;
 chop+=texture(normals,vec3(p*.291-flow,6)).rg-.5;
 vec2 wide=texture(normals,vec3(p*.004-flow*.08,7)).rg-.5;
 // Short wind ripples live below the scale of the displaced mesh.
 vec2 capillary=texture(normals,vec3(p*.64+flow*1.3,3)).rg-.5;
 vec2 slope=chop*(.44+.16*strength)+wide*.25+capillary*.31;
 slope+=.042*vec2(noise(p*.38+flow)-.5,noise(p.yx*.76-flow)-.5);
 vec3 n=normalize(normal+vec3(slope.x,0,slope.y));
 vec3 r=reflect(-v,n);
 float fr=.022+.92*pow(1.-max(dot(n,v),0.),5.);
 vec3 skyReflection=grade(sky(r));
 vec3 reflected=skyReflection;
 if(!compact){
  vec4 q=mirrorVP*vec4(p.x,0.,p.y,1.);
  vec2 uv=q.xy/q.w*.5+.5;
  uv+=n.xz*vec2(.15,.25)*min(1.,distanceToEye*.08);
  vec2 edge=min(uv,1.-uv);
  reflected=mix(skyReflection,texture(reflection,clamp(uv,0.,1.)).rgb,smoothstep(.0,.051,min(edge.x,edge.y)));
 }
 float mottle=noise(p*.147)+.51*noise(p*.37+flow);
 float shelf=exp(-depth*(island?.028:.049))*(.58+.53*mottle);
 vec3 body=mix(vec3(.002,.050,.093),vec3(.021,.248,.216),shelf);
 float bright=.44+.53*max(0.,dot(n,sun));
 body*=(ambientColor+directColor*bright*.64)*max(.42,1.+.24*P.y);
 body+=vec3(.015,.121,.092)*max(.0,P.y)*pow(max(.0,dot(-v,sun)),3.)*directColor;
 float spec=pow(max(.0,dot(r,sun)),340.)*5.+.21*pow(max(.0,dot(r,sun)),45.);
 // Reflection silhouettes soften as capillary waves approach subpixel size.
 reflected=mix(reflected,skyReflection,.36*smoothstep(28.,530.,distanceToEye));
 vec3 c=mix(grade(air(body,P,-v)),reflected,fr);
 c+=grade(directColor*spec*.69)*.75;
 float detail=noise(p*1.05+flow*2.)*.5+noise(p*3.48-flow)*.32+noise(p*10.-flow)*.18;
 float foam=smoothstep(.225,.445,breaking+.41*(detail-.52)+.061*P.y);
 foam+=wake*(.24+smoothstep(.34,.61,detail));
 foam+=smoothstep(.56,.94,detail+.19*sin(depth*1.22+time*2.4)+.13*mottle)*(1.-smoothstep(1.,12.,depth));
 c=mix(c,grade(air(vec3(.67,.84,.85)*(ambientColor+directColor*.56),P,-v)),min(1.,foam)*(.58+.42*detail));
 outColor=vec4(c,1.);
}
