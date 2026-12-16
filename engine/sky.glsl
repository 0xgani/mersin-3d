uniform vec3 sun,eye,ambientColor,directColor,horizon,skyWeights;
uniform float time,haze,dark;
uniform sampler2D skyDay,skyGold,skyDusk;
const float PI=3.14159265;
float hash(vec2 p){
 vec3 a=fract(p.xyx*.1031);
 a+=dot(a,a.yzx+33.33);
 return fract((a.x+a.y)*a.z);
}
float noise(vec2 p){
 vec2 i=floor(p),a=fract(p);a=a*a*(3.-2.*a);
 return mix(mix(hash(i),hash(i+vec2(1,0)),a.x),mix(hash(i+vec2(0,1)),hash(i+1.),a.x),a.y);
}
vec3 sky(vec3 ray){
 float angle=length(sun-ray);
 float az=atan(ray.x,-ray.z)-atan(sun.x,-sun.z);
 vec2 uv=vec2(.60+az*.159155,clamp(1.-asin(clamp(ray.y,0.,1.))*.63662,.001,.999));
 vec3 tex=textureLod(skyDay,uv,0.).rgb*skyWeights.x
        +textureLod(skyGold,uv,0.).rgb*skyWeights.y
        +textureLod(skyDusk,uv,0.).rgb*skyWeights.z;
 vec3 c=(exp2(tex*9.)-1.)*.125;
 c*=vec3(.30,.53,.87)*skyWeights.x+vec3(1.04,.88,.71)*skyWeights.y+vec3(.57,.51,.78)*skyWeights.z;
 c=mix(c,vec3(.002,.004,.018)+vec3(.014,.025,.052)*c,dark);
 c=mix(horizon,c,smoothstep(-.025,.13,ray.y)*.85+.15);
 vec2 field=ray.xz*660./(.68+ray.y);
 float star=step(.996,hash(floor(field)))*(1.-smoothstep(.08,.46,length(fract(field)-.5)));
 c+=dark*star*smoothstep(.04,.38,ray.y)*.64;
 return c+directColor*(.0016/(.00054+angle*angle)+.16*exp(-angle*5.)+28.*(1.-smoothstep(.006,.009,angle)));
}
vec3 air(vec3 color,vec3 p,vec3 dir){
 float dist=length(p-eye);
 float a=1.-exp(-haze*dist*exp(-max(p.y-20.,0.)*.0018));
 vec3 mist=horizon*(.74+.23*dir.y)+directColor*.24*pow(max(0.,dot(dir,sun)),6.);
 return mix(color,mist,a);
}
vec3 grade(vec3 x){
 x=max(vec3(.0),x-.0025)*mix(.83,1.2,dark);
 vec3 y=pow(clamp(x*(2.51*x+.03)/(x*(2.43*x+.59)+.14),.0,1.),vec3(.4545));
 return vec3(.014,.019,.028)+vec3(.985,.978,.966)*mix(vec3(dot(y,vec3(.22,.71,.07))),y,1.07);
}

// The perspective camera spans 31 cm to 32.5 km. Interpolate reciprocal
// clip W before taking the log so large ground and water triangles agree
// with detail meshes. The orthographic sun pass keeps hardware depth.
float cameraDepth(float distanceZ){
 return log2(1.+distanceZ)/log2(32501.);
}
float sceneDepth(float planeY,vec2 rayY){
 // Interpolated W can differ by a few bits between overlapping strips.
 // Intersect the shared plane analytically so GL_LESS gives stable ties.
 float dy=rayY.x*gl_FragCoord.y+rayY.y;
 float distanceZ=1./gl_FragCoord.w;
 if(planeY> -1e5 && abs(dy)>.00001){
   float hit=(planeY-eye.y)/dy;
   if(hit>0.)distanceZ=hit;
 }
 return cameraDepth(distanceZ);
}
