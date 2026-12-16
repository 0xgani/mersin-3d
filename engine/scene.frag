#version 300 es
precision highp float;
precision highp int;
precision highp sampler2DArray;
precision highp sampler2DShadow;
#include "sky.glsl"
in vec3 P,N,C;
in vec2 coord;
flat in int m;
flat in float planeY;
uniform vec2 rayY;
out vec4 outColor;
uniform sampler2DArray surface;
uniform sampler2DArray normals;
uniform sampler2DArray props;
uniform sampler2DShadow depthMap;

uniform sampler2D sentinel;

uniform sampler2DArray signs;
uniform sampler2D leaves;

uniform mat4 lightVP;
uniform bool mirror,island,compact;

uniform float bias;
float shadow(vec3 p,vec3 n){
 vec3 tc=(lightVP*vec4(p+n*bias,1.)).xyz;
 float edge=max(abs(tc.x),abs(tc.y));
 if(edge>=1.||tc.z< -1.||tc.z>1.)return .74;
 tc.z=.5+.5*tc.z;
 tc.xy=tc.xy*.5+.5;
 tc.z-=bias*.00019;
 float v=0.;
 if(compact){
  const vec2 s4[4]=vec2[4](vec2(-.65,-.25),vec2(.25,-.65),vec2(.65,.25),vec2(-.25,.65));
  for(int i=0;i<4;i++)v+=texture(depthMap,vec3(tc.xy+s4[i]*.0012,tc.z));
  return mix(v*.25,.74,smoothstep(.89,1.,edge));
 }
 const vec2 s[8]=vec2[8](vec2(-.58,-.14),vec2(.12,-.89),vec2(.43,.21),vec2(-.16,.55),vec2(-.61,.69),vec2(.89,-.36),vec2(.54,.8),vec2(-.8,-.62));
 for(int i=0;i<8;i++)v+=texture(depthMap,vec3(tc.xy+s[i]*.00073,tc.z));
 return mix(v*.125,.74,smoothstep(.89,1.,edge));
}
vec3 bump(vec3 n,vec2 uv,vec3 map,float strength){
 vec3 dp1=dFdx(P),dp2=dFdy(P);
 vec2 dt1=dFdx(uv),dt2=dFdy(uv);
 vec3 a=cross(dp2,n),b=cross(n,dp1);
 vec3 t=a*dt1.x+b*dt2.x,bi=a*dt1.y+b*dt2.y;
 float scale=inversesqrt(max(1e-12,max(dot(t,t),dot(bi,bi))));
 return normalize(n+(t*map.x+bi*map.y)*scale*strength);
}
vec3 specular(vec3 n,vec3 v,float rough,vec3 f0){
 vec3 halfRay=normalize(v+sun);
 float nh=max(0.,dot(n,halfRay)),nv=max(.0001,dot(n,v)),nl=max(0.,dot(n,sun)),vh=max(0.,dot(v,halfRay));
 float a=rough*rough,k=.125*(rough+1.)*(rough+1.);
 float d=a*a/(PI*pow(nh*nh*(a*a-1.)+1.,2.)+.000001);
 vec3 f=f0+(1.-f0)*pow(1.-vh,5.);
 return f*(d*.25*nl/((nv*(1.-k)+k)*(nl*(1.-k)+k)));
}
// Intersect the ray through the glass with the floor, ceiling and
// several rows of displays. Dimensions here are in shop-local metres.
vec3 shopInterior(vec3 n,vec3 v){
 vec3 tangent=normalize(cross(vec3(0,1,0),n)+vec3(.0001));
 vec2 ray=-vec2(dot(v,tangent),v.y)/max(.12,dot(v,n));
 vec2 origin=vec2(coord.x,mod(P.y-1.,5.03));
 float ceiling=3.77;
 float baySeed=hash(floor((P.xz-coord.x*tangent.xz)*.93));
 origin.x+=baySeed*6.;
 float z=clamp(((ray.y>0.?ceiling:0.)-origin.y)/(ray.y+.00001),0.,7.);
 vec2 wall=origin+ray*z;
 vec3 light=vec3(1.,.72,.44);
 vec3 room=light*(.38+.29*noise(wall*vec2(1.3,.2)));
 if(z<7.){
   vec2 tile=vec2(wall.x,z);
   if(ray.y>0.){
    vec2 grid=fract(tile/vec2(1.52,1.7))-.5;
    room=light*(.23+6.*(1.-smoothstep(.036,.064,length(grid)))+.14/(.14+length(grid)));
    room*=.64+.36*smoothstep(.0,.038,abs(grid.y));
   }else{
    vec2 seam=abs(fract(tile/.83)-.5);
    room=light*(.24+.18*noise(tile*.89)+.35*exp(-.56*z));
    room*=1.-.24*smoothstep(.46,.5,max(seam.x,seam.y));
   }
 }else{
    room*=.27+.73*smoothstep(0.,.36,fract(wall.x*.26));
    room+=light*1.7*step(.91,fract(wall.y*1.87))*step(wall.y,2.45);
 }
 // Clothes, steel rails and their supports, ordered back to front.
 for(int j=2;j>=0;--j){
    float depth=.89+float(j)*2.29+.95*baySeed;
    if(depth>=z)continue;
    vec2 q=origin+ray*depth;
    q.x+=float(j)*.93;
    float bay=mod(q.x,3.97);
    float section=floor(q.x/3.97)+.5;
    if(hash(vec2(section,j))<.24)continue;
    float height=1.56+.36*hash(vec2(section,j));
    float onRack=abs(bay-1.97);
    if((onRack<1.35&&abs(q.y-height)<.018)||(abs(onRack-1.26)<.018&&q.y<height))
        room=vec3(.086,.071,.069);
    if(onRack>1.18) continue;
    vec2 key=vec2(floor(q.x*6.8),section+float(j));
    float seed=hash(key), fold=fract(q.x*6.8);
    float top=height-.112-.139*abs(fold-.5);
    float hem=height-.98-.4*seed-.086*sin(18.*q.x);
    if(q.y>top&&q.y<height&&abs(fold-.5)<.041)room=vec3(.088,.067,.043);
    if(q.y<hem||q.y>top)continue;
    vec3 fabric=mix(vec3(.038,.047,.069),vec3(.93,.76,.53),smoothstep(.25,.82,seed));
    if(seed<.17)fabric=vec3(.49,.066,.032);
    if(seed>.8)fabric=vec3(.39,.47,.57);
    room=fabric*(.23+.73*sin(PI*fold))*(.29+.77*smoothstep(hem,top,q.y));
 }
 return room*mix(vec3(.87,.66,.54),vec3(1.02,1.05,1.09),baySeed)*(.61+.39*baySeed)*(mix(.32,.85,dark))*(.37+.63*smoothstep(0.,.6,dot(v,n)));
}
void main(){
 gl_FragDepth=sceneDepth(planeY,rayY);
 if(mirror && P.y<-.02)discard;
 vec3 v=normalize(eye-P);

 vec3 n=normalize(N);
 if(dot(v,n)<0.)n=-n;
 vec3 albedo=pow(C,vec3(2.2)),f0=vec3(.038),emission=vec3(0.);
 float ao=1.,rough=.72,env=0.;
 float night=.025+.40*skyWeights.z+.46*dark;
 if(m==27){
  vec4 sampleLeaf=texture(leaves,coord);
  if(sampleLeaf.a<.29)discard;
  albedo*=sampleLeaf.rgb*vec3(.85,1.12,.82);
  emission+=albedo*(.19+directColor*.11);
 }else if(m>=1&&m<=7){
  const float scales[7]=float[7](2.8,3.,3.4,2.55,3.8,1.7,3.3);
  vec2 u=(m==2 && abs(n.y)>.999?P.xz:coord)/scales[m-1];
  vec3 uv=vec3(u,m-1);
  vec3 tex=texture(surface,uv).rgb,arm=texture(props,uv).rgb;
  albedo*=tex*(m==5?1.48:m==3?1.52:m==6?1.3:1.66);
  ao=arm.r;
  rough=clamp(arm.g,.29,1.);
  n=bump(n,u,texture(normals,uv).xyz*2.-1.,m==5?.37:1.18);
  if(m==3||m==4||m==1)albedo*=.68+.44*noise(P.xz*.29+P.y*.23);
 }else if(m==37){
  vec2 u=coord*.41;
  vec3 map=texture(surface,vec3(u,0.)).rgb;
  float grain=dot(map,vec3(.25,.60,.15));
  float patina=noise(P.xz*1.6+P.y*1.23);
  albedo*=vec3(1.,.98,.95)*(.15+grain*1.24)*(.83+.26*patina);
  albedo*=.74+.26*smoothstep(1.,2.,P.y);
  n=bump(n,u,texture(normals,vec3(u,0.)).xyz*2.-1.,.75);
  rough=.87;
 }else if(m==28||m==29){
  float crease=noise(coord*vec2(14.,39.)+vec2(0.,noise(coord*13.)*4.));
  albedo*=.69+.27*crease+.14*noise(coord*181.);
  if(m==29)albedo*=mix(vec3(.38,.4,.52),vec3(1.),smoothstep(-.22,.76,n.y+dot(n,vec3(.24,.21,-.52))));
  rough=.89;
 }else if(m==32){
  // Perforated metal screen with rows of LEDs wrapping around the oval.
  vec2 grid=vec2(P.y*1.52,coord.y);
  float r=length(fract(grid)-.5);
  float pixel=1.-smoothstep(.08,.21,r);
  pixel=mix(pixel,.065,smoothstep(.12,.55,length(fwidth(grid))));
  float pulse=.67+.33*sin(.47*P.y+.52*time+dot(P.xz,vec2(.4,.28)));
  emission=vec3(1.,.045,.18)*pixel*pulse*night*5.;
  albedo*=.89+.14*noise(P.xz*35.+P.y*7.);
  rough=.46;env=.11;
 }else if(m==33){
  vec2 seam=abs(fract(coord/1.15)-.5);
  float stone=noise(coord*.56+noise(coord*1.7));
  albedo*=(.78+.26*stone)*(1.-.26*smoothstep(.491,.5,max(seam.x,seam.y)));
  rough=.24;
 }else if(m==31){
  rough=.28;env=.23;emission=albedo*(.085+.72*directColor);
 }else if(m==30){
  rough=.21;env=.18;albedo*=.24;f0=vec3(.055);
 }else if(m==9||m==23){
  rough=.18;env=.44;albedo*=.38;f0=vec3(.12);
  if(m==23&&abs(n.y)<.1){
    emission+=shopInterior(n,v);
    env=.32;
  }
 }else if(m==10||m==18||m==22){
  rough=m==10?.31:m==18?.19:.55;env=m==18?.16:m==10?.21:.028;
  if(m==10)f0=albedo*.32;
  if(m==18){
   float facing=smoothstep(-.4,.85,n.y);
   albedo*=mix(.49,.86,facing);
   env=.082+.21*facing;
  }
  if(m==22)albedo*=.82+.17*noise(P.xz*2.);
 }else if(m==11||m==24||m==20){
  if(m==20){
   float alpha=texture(signs,vec3(coord.x,1.-fract(coord.y),floor(coord.y))).r;
   if(alpha<.35)discard;
  }
  emission=albedo*(m==11?2.+night*6.:m==20?.57+night*2.85:night*3.6);
 }else if(m==12||m==34){
  // Each edge ends on a complete bay. Balcony doors and the projecting
  // decks use the same integral storeys even for measured building heights.
  bool terrace=m==34;
  vec2 room=floor(coord),s=fract(coord);
  vec2 key=round(C.rb*255.);
  float seed=hash(room+key),design=hash(key);
  float ground=1.-step(1.,room.y);
  vec2 pixel=fwidth(coord);
  float aa=clamp(max(pixel.x,pixel.y)*.6,.002,.16);
  float farView=smoothstep(.16,.65,max(pixel.x,pixel.y));
  float u=abs(s.x-.5);
  float halfWidth=terrace?.375:mix(.243,.365,design);
  float sill=terrace?.039:mix(.224,.311,design);
  sill=mix(sill,.061,ground);
  float lintel=.796;
  float opening=min(halfWidth-u,min(s.y-sill,lintel-s.y));
  float win=smoothstep(-aa,aa,opening);
  float glass=smoothstep(.022-aa,.022+aa,opening);
  float split=terrace?4.:design>.59?3.:2.;
  float mullion=abs(fract((s.x-.5+halfWidth)*split/(2.*halfWidth)+.5)-.5);
  float frame=1.-smoothstep(.016,.036+aa*split,mullion);
  frame*=1.-smoothstep(.026,.15,aa);
  float blind=step(.56,seed)*smoothstep(.79-(seed-.56)*1.37-aa,.8-(seed-.56)*1.37+aa,s.y);
  float slats=cos(260.*s.y)*(1.-smoothstep(.005,.023,pixel.y));
  float curtain=smoothstep(.19,.32,u+.18*hash(key+room.yx)-.05);
  vec3 interior=mix(vec3(.012,.026,.037),vec3(.085,.126,.145),seed);
  interior+=curtain*vec3(.15,.134,.107)*(.9+.1*cos(s.x*125.));
  interior=mix(interior,vec3(.44,.422,.38)*(.92+.08*slats),blind);
  // Paint with subtle plaster grain, inset reveals and projecting sill shadows.
  albedo*=.88+.08*noise(P.xz*.61+P.y*.34)+.075*noise(coord*98.)*(1.-farView);
  float sillMask=1.-smoothstep(halfWidth+.01,halfWidth+.04+aa,u);
  float ledge=sillMask*(1.-smoothstep(.01,.022+aa,abs(s.y-sill+.02)));
  float shadowLine=sillMask*(1.-smoothstep(.015,.047+aa,abs(s.y-sill+.052)));
  albedo*=1.-.4*shadowLine;
  albedo=mix(albedo,vec3(.81,.79,.749),ledge);
  if(ground>.5)albedo*=mix(.33,.84,smoothstep(.0,.07,s.y));
  albedo*=1.-.23*smoothstep(-.038-aa,-.01+aa,opening);
  vec3 joinery=mix(vec3(.062,.072,.075),vec3(.83,.824,.79),step(.29,design));
  vec3 pane=mix(joinery,interior,glass*(1.-frame));
  albedo=mix(albedo,pane,win);
  float shade=1.-smoothstep(.0,.13,1.-s.y);
  albedo*=1.-shade*.31;
  if(terrace){
    albedo*=.69-.24*smoothstep(.31,.98,s.y);
    float distant=smoothstep(175.,265.,length(eye-P));
    float rail=1.-smoothstep(.12,.165+aa,abs(s.y-.18));
    albedo=mix(albedo,vec3(.32,.345,.35),distant*rail);
  }
  float glazing=glass*(1.-frame)*(1.-blind);
  emission=vec3(1.,.60,.29)*glazing*night*step(.68,hash(room+key.gr))*(.31+.96*seed);
  albedo=mix(albedo,pow(C,vec3(2.2))*(terrace?.38:.59),farView);
  rough=mix(.82,.27,glazing);env=glazing*(terrace?.098:.168);
  ao*=.68+.32*smoothstep(0.,1.7,coord.y);
 }else if(m==35){
  float style=floor(coord.y*.25),height=mod(coord.y,4.);
  float edge=abs(fract(coord.x)-.5);
  float upright=smoothstep(.46,.485,edge);
  if(style==3. && upright<.5 && abs(fract(height*5.)-.5)>.082)discard;
  if(style==0.){
    albedo*=.95-.31*smoothstep(.79,.87,height);
    albedo=mix(albedo,vec3(.83,.80,.76),smoothstep(.92,.94,height));
  }else if(style!=3.){
    float rim=max(upright,1.-smoothstep(.016,.038,abs(height-1.)));
    albedo=mix(albedo*.47,vec3(.076,.083,.09),rim);
    rough=.25;env=.31*(1.-rim);
    if(style==4.)albedo*=.61+.36*smoothstep(1.,2.7,height)+.08*noise(P.xz*4.);
  }
 }else if(m==36){
  float band=smoothstep(-.08,.08,sin(coord.x*17.));
  band=mix(band,.5,smoothstep(.05,.3,fwidth(coord.x)));
  albedo=mix(albedo,vec3(.92,.85,.72),band);
 }else if(m==13){
  float grain=texture(surface,vec3(P.xz*.24,6.)).g;
  albedo*=.68+grain*1.16+.26*noise(P.xz*.54);
  float rut=abs(mod(coord.y+.26,3.16)-1.58);
  float wear=exp(-13.*(rut-.79)*(rut-.79));
  albedo*=.72+.21*noise(P.xz*.14)+.13*noise(P.xz*1.72)-.16*wear;
  rough=.75-.19*wear;
  n=bump(n,P.xz,texture(normals,vec3(P.xz*.27,6.)).xyz*2.-1.,.33);
 }else if(m==14||m==19){
  albedo*=.7+.5*noise(P.xz*2.+P.y*.78);
  if(m==14)emission+=albedo*directColor*.17*max(0.,dot(sun,-n));
 }else if(m==15){
  vec2 uv=(P.xz+vec2(20480,24576))/vec2(40960,32768);
  vec3 rgb=texture(sentinel,uv).rgb;
  float roughness=texture(surface,vec3(P.xz*.29,6.)).r;
  albedo=mix(rgb*.56,(vec3(.12,.112,.081)+vec3(.32,.35,.28)*roughness),.47);
  albedo*=.75+.23*noise(P.xz*2.6)+.27*noise(P.xz*.42);
  albedo*=.65+.6*texture(surface,vec3(P.xz*.1,6)).g+.19*noise(P.xz*.095);
 }else if(m==21){
  vec2 u=fract(coord/vec2(1.65,.82));
  float grout=smoothstep(.0,.023,min(u.x,u.y));
  albedo*=.52+.37*grout+.10*noise(coord*1.9)+.065*noise(coord*vec2(1.27,.082));
  rough=.39+.1*noise(coord*.232);
 }else if(m==26){albedo*=.41+.74*noise(coord*vec2(11.,2.));}
 float vis=shadow(P,n);
 float access=1.-.24*(1.-smoothstep(.0,2.2,P.y-1.))*abs(1.-n.y);
 ao*=access;
 vec3 skyLight=ambientColor*(.69+.31*n.y);
 vec3 bounce=vec3(.18,.135,.095)*directColor*(.54-.42*n.y);
 // Sayapark shop lighting and soft reflections of the gallery strips.
 vec2 sp=P.xz-vec2(-1462.43,221.96);
 vec2 saya=vec2(dot(sp,vec2(-.81677,.57696)),dot(sp,vec2(-.57696,-.81677)));
 if(!island && P.y<18. && saya.x> -60. && saya.x<45. && abs(saya.y)<45.){
  bool hall=abs(saya.y)<20. && saya.x<38.;
  bool entry=P.y<6. && ((saya.y>=20. && saya.y<35. && saya.x> -30.) ||
                      (saya.y>=35. && saya.x> -30. && saya.x< -16.));
  if(hall||entry){
   float lamps=.5+.5*cos(saya.x*1.04);
   bounce+=vec3(.44,.36,.29)*(.79+.31*lamps+.17*max(n.y,0.));
   if(m==33 && n.y>.9){
    float distanceToWall=hall?19.7-abs(saya.y):5.-abs(saya.y-30.);
    ao*=.69+.31*smoothstep(0.,2.,abs(distanceToWall));
    if(P.y>11.){
     vec2 offset=saya-vec2(-11.,sign(saya.y)*13.7);
     bounce+=vec3(.82,.49,.21)*exp(-.082*dot(offset,offset));
    }
   }
  }
  if(m==33 && entry && n.y>.9){
   vec3 ray=reflect(-v,n);
   vec2 q=saya+vec2(dot(ray.xz,vec2(-.81677,.57696)),dot(ray.xz,vec2(-.57696,-.81677)))*4.24/max(.01,ray.y);
   float s=sign(q.y-30.);
   float index=round((41.-q.x)/3.1);
   vec2 d=q-vec2(41.-index*3.1,30.+s*1.43);
   float a=s*(mod(index,2.)-.5)*1.1;
   float dist=length(max(abs(mat2(cos(a),sin(a),-sin(a),cos(a))*d)-vec2(1.,.065),0.));
   emission+=vec3(.58,.53,.49)*exp(-7.*dist)*smoothstep(.07,.45,ray.y);
  }
 }
 if(!island && night>.22 && saya.x> -108. && saya.x<108. && saya.y<58. && saya.y> -43.){
  float awning=smoothstep(38.,42.,saya.y)*(1.-smoothstep(50.,58.,saya.y));
  float plaza=smoothstep(44.,54.,saya.x)*(1.-smoothstep(93.,108.,saya.x));
  float pools=.46+.28*cos(saya.y*.45)+.19*cos(saya.x*.45);
  bounce+=vec3(.83,.59,.29)*night*max(awning,plaza)*pools*exp(-.26*abs(P.y-2.));
 }
 // Warm indirect light below the Forum gallery roofs.
 vec2 local=P.xz-vec2(1694.27,-1587.01);
 vec2 mall=vec2(local.x-local.y,local.x+local.y)*.707107;
 if(!island && abs(mall.x-12.)<41. && abs(mall.y+120.)<32. && P.y<16.6)
  bounce+=vec3(.43,.37,.30)*(.82+.18*cos(1.25*P.y));
 if(night>.25&&length(P.xz-vec2(1694.,-1587.))<170.){
  float groundLight=exp(-.23*abs(P.y-2.));
  vec2 street=vec2(.735*P.x+.678*P.z,-.678*P.x+.735*P.z);
  float bulbs=1.-smoothstep(0.,7.,abs(mod(street.x,14.)-7.));
  float windowSide=abs(dot(n,vec3(-.6816,0,.7317)));
  float shop=.18+.75*windowSide+.48*max(n.y,0.);
  bounce+=vec3(.81,.54,.32)*groundLight*(.25+.82*bulbs)*shop;
  if(m==28||m==29)bounce+=vec3(.34,.21,.14)*max(0.,dot(n,normalize(vec3(.51,.73,.22))));
 }
 if(island && night>.23) {
   // Pools of warm uplight on the sea-facing castle walls.
   float ground=exp(-.00016*dot(P.xz,P.xz));
   float pool=.13+1.55*(1.-abs(n.y))*smoothstep(1.3,3.6,P.y)*pow(.5+.5*cos(dot(P.xz,vec2(.33,.25))),3.);
   bounce+=night*vec3(.86,.51,.22)*ground*pool*exp(-.12*abs(P.y-4.));
 }
 if(m==13 && night>.23)bounce+=night*vec3(.5,.27,.12)*pow(max(.0,cos(coord.x*.16)),2.);
 if(m==9&&night>.3)emission+=vec3(.52,.32,.13)*night*step(.78,hash(floor(P.xz+vec2(floor(P.y*.33)))));
 vec3 lit=albedo*(ao*(skyLight+bounce)+vis*directColor*max(dot(n,sun),0.)*(.68+.32*access));
 vec3 r=reflect(-v,n);
 if(env>0.){
  vec3 envCol=mix(horizon*.21,sky(r),smoothstep(-.23,.32,r.y));
  if(m==18||m==30||m==23){
    // Distant building silhouettes attenuate reflections along the horizon.
    float axis=atan(r.z,r.x)+.002*(P.x+P.z);
    float tower=.05+.22*hash(vec2(floor(axis*9.),1.));
    float pane=step(.33,fract(axis*119.))*step(.32,fract(r.y*48.));
    envCol*=mix(vec3(.36,.33,.32)+.23*pane,vec3(1.),smoothstep(tower-.01,tower+.01,r.y+.004*P.y));
  }
  float f=pow(1.-max(0.,dot(n,v)),4.);
  lit+=min(envCol,vec3(2.))*env*(.32+f*.66)*(.49+.51*vis);
 }
 lit+=directColor*vis*specular(n,v,rough,f0);
 outColor=vec4(grade(air(lit+emission,P,-v)),1.);
}
