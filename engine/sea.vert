#version 300 es
precision highp float;
layout(location=0) in vec2 grid;
uniform mat4 vp;
uniform vec3 eye;
uniform vec4 bands[10], phases[10], shoreRect;
uniform float strength,time;
uniform bool island;
uniform sampler2D shore;
out vec3 P,normal;
uniform vec4 tracks[4];
out float breaking,depth,wake;
// Evaluate the earlier positions of the moving stern along its circular
// route. The spreading disturbance rides the already displaced surface.
float trail(vec2 p,vec4 track,vec4 vessel){
 vec2 q=p-track.xy;
 float r=track.z;
 if(r==0.||abs(length(q)-r)>15.)return 0.;
 vec2 local=vec2(dot(q,vessel.xy),dot(q,vec2(-vessel.y,vessel.x)));
 float aft=atan(local.y,local.x)*r-.25*vessel.z;
 if(aft<=0.)return 0.;
 float age=aft/track.w;
 float x=abs(length(q)-r-.065*vessel.z*vessel.z/r);
 float edge=x-vessel.w-.315*aft;
 float foam=exp(-edge*edge/(.32+age*.12))+.5*exp(-.24*x*x);
 return foam*smoothstep(0.,1.,aft)*(1.-smoothstep(1.,11.,age));
}
void main(){
 vec2 p=eye.xz+grid;
 vec2 uv=(p-shoreRect.xy)*shoreRect.zw+.5/vec2(textureSize(shore,0));
 float d=any(lessThan(uv,vec2(0.)))||any(greaterThan(uv,vec2(1.)))?255.:textureLod(shore,uv,0.).r*255.;
 float shield=island?1.:mix(.105,1.,smoothstep(270.,384.,length(p-vec2(-8.,-31.))));
 float scale=strength*shield*smoothstep(0.,46.,d)*(1.+.18*exp(-.0011*(d-42.)*(d-42.)));
 P=vec3(p.x,0.,p.y);
 vec3 dx=vec3(1,0,0),dz=vec3(0,0,1);
 float dist=length(grid);
 for(int i=0;i<10;i++){
   vec4 b=bands[i],f=phases[i];
   float k=b.z,amp=b.w*scale*(1.-smoothstep(84.,264.,dist*k));
   float a=k*dot(b.xy,p)-time*f.x+f.y;
   vec2 lateral=b.xy*f.z;
   P+=amp*vec3(lateral.x*cos(a),sin(a),lateral.y*cos(a));
   vec3 slope=k*amp*vec3(-lateral.x*sin(a),cos(a),-lateral.y*sin(a));
   dx+=slope*b.x;dz+=slope*b.y;
 }
 normal=normalize(cross(dz,dx));
 // Horizontal area compression concentrates foam at the steepest crests.
 breaking=1.-(dx.x*dz.z-dx.z*dz.x);
 depth=d;
 wake=trail(P.xz,tracks[0],tracks[1])+trail(P.xz,tracks[2],tracks[3]);
 P.y+=.073*wake;
 gl_Position=vp*vec4(P,1.);
}
