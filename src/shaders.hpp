#pragma once
// One material atlas and noise field, shared by all world batches.
const char *fullVS = R"(
out vec2 uv;
void main(){
 uv=vec2(gl_VertexID==1?2.:0.,gl_VertexID==2?2.:0.);
 gl_Position=vec4(uv*2.-1.,0.,1.);
})";
const char *skyCommon = R"(
uniform sampler2D grain;
uniform vec3 sun;
uniform float daylight,clockT,wet;
float rnd(vec2 p){return fract(52.982*fract(dot(p,vec2(.06711056,.00583715))));}
float noise(vec2 p){return textureLod(grain,p/256.,0.).r;}
vec3 horizon(){
 return mix(vec3(.22,.18,.33),mix(vec3(1.,.575,.465),vec3(.76,.87,.97),smoothstep(.18,.74,sun.y)),daylight);
}
vec3 sky(vec3 d) {
 float g=max(0.,dot(sun,d));
 float h=max(0.,d.y);
 vec3 top=mix(vec3(.022,.033,.102),mix(vec3(.19,.215,.47),vec3(.09,.4,.77),smoothstep(.12,.6,sun.y)),daylight);
 vec3 c=mix(horizon(),top,1.-exp(-h*4.6));
 c+=vec3(.55,.32,.15)*pow(g,9.)*daylight;
 return c;
}
)";
string skyFS = string(skyCommon) + R"(
uniform mat4 invProj;
uniform vec3 eye;
in vec2 uv; out vec4 frag;
void main(){
 vec4 p=invProj*vec4(uv*2.-1.,.5,1.);
 vec3 d=normalize(p.xyz/p.w-eye);
 vec3 col=sky(d);
 vec2 q=d.xz/(.085+max(0.,d.y))*vec2(2.5,4.2)+clockT*.007;
 float v=.48*noise(q)+.28*noise(q*2.4)+.14*noise(q*6.)+.10*noise(q*16.);
 float clouds=smoothstep(.44,.72,v)*smoothstep(.015,.23,d.y);
 col=mix(col,mix(vec3(.12,.125,.23),mix(vec3(1.,.57,.51),vec3(.34,.345,.52),smoothstep(.5,.77,v)),daylight)+vec3(.49,.6,.54)*smoothstep(.2,.75,sun.y),clouds*.9);
 float a=length(d-sun);
 col+=daylight*(1.-clouds*.72)*(vec3(1.,.72,.35)*(.016/(.018+a*a*14.))+vec3(1.,.95,.78)*(1.-smoothstep(.023,.026,a)));
 col+=step(.9989,rnd(floor(d.xy*800.)))*(1.-daylight)*smoothstep(.1,.5,d.y);
 frag=vec4(col,1.);
})";
const char *mainVS = R"(
layout(location=0) in vec3 point;
layout(location=1) in vec3 normal;
layout(location=2) in vec3 color;
layout(location=3) in float mat;
layout(location=4) in vec2 tc;
layout(location=5) in vec3 offset;
uniform mat4 vp,model;
out vec3 P,N,C;
out vec2 tex;
flat out int id;
void main(){
 P=(model*vec4(point,1.)).xyz+offset;
 N=mat3(model)*normal;
 C=color; id=int(mat+.1); tex=tc;
 gl_Position=vp*vec4(P,1.);
})";
const char *depthFS = R"(void main(){})";
string mainFS = string(skyCommon) + R"(
in vec3 P,N,C;
in vec2 tex;
flat in int id;
out vec4 frag;
uniform sampler2D mirrorTex,font,depthTex;
uniform vec3 eye;
uniform vec2 pixels;
uniform mat4 lightVP;
uniform int reflection,hasShadow,mirrorPass;
uniform float farD;
uniform vec4 headlights;
float hash(vec2 q){return fract(sin(dot(q,vec2(12.93,54.77)))*4387.23);}
float shadow(vec3 n){
 if(hasShadow==0)return 1.;
 vec3 p=(lightVP*vec4(P,1.)).xyz*.5+.5;
 if(max(abs(p.x-.5),abs(p.y-.5))>.499||p.z>1.||p.z<0.)return 1.;
 float bias=.00035+.0011*(1.-clamp(dot(n,sun),0.,1.));
 vec2 ds=1./vec2(textureSize(depthTex,0));
 float s=0.;
 for(int i=0;i<4;i++){
  vec2 off=vec2(i%2,i/2)-.5;
  s+=step(p.z-bias,texture(depthTex,p.xy+off*ds*1.45).r);
 }
 return .25*s;
}
void main(){
 if(mirrorPass==1&&P.y<.045)discard;
 vec3 V=eye-P;
 float dis=length(V);V/=max(dis,.001);
 vec3 n=normalize(N);
 if(dot(n,V)<0.)n=-n;
 vec3 R=reflect(-V,n);
 vec3 c=C;
 float gloss=.035;
 float lit=0.;
 vec2 coord=abs(n.y)>.65?P.xz:(abs(n.x)>.65?P.zy:P.xy);
 float detail=texture(grain,coord*.275).r-.5;
 if(id==21){
   float a=1.-smoothstep(.18,.5,length(tex-.5));frag=vec4(.025,.025,.04,a*.72);return;
 }
 else if(id==22){lit=1.;c=mod(floor(clockT/8.),2.)==1.?vec3(.1,1.,.66):vec3(1.,.08,.07);}
 else if(id==8||id==13){
  if(texture(font,tex).r<.45)discard;
  if(id==8)lit=1.;
 }else if(id==7)lit=1.;
 else if(id==6){
  vec2 a=vec2(coord.x*.435,P.y*.305);
  vec2 s=fract(a);
  float batch=hash(floor(a)+floor(P.xz*.01));
  vec2 t=abs(s-.5);
  float frame=step(.474,t.x)+step(.394,t.y);
  float band=smoothstep(.34,.38,t.y);
  if(frame<.5){
   c=mix(C,vec3(.09,.135,.218),.74)+.08*batch;
   gloss=.5+.22*batch;
   if(batch>.69+.255*daylight){
    c=mix(vec3(1.,.69,.35),vec3(1.,.95,.81),fract(batch*391.))*(.68+.32*s.y);
    lit=.95;
   }else c*=1.-.3*band;
   if(t.x<.009||t.x>.45)c*=.48;
  }else{
   c*=.62+.37*step(.45,s.y);if(t.y<.42)c*=.44;
  }
  c*=.65+.35*smoothstep(0.,20.,P.y);
 }else if(id==4||id==9||id==18){
  bool sea=(id==9);
  vec2 a=P.xz;
  float t=sea?clockT:0.;
  float pools=noise(a*.58);
  float slick=sea?.85:wet*smoothstep(.21,.72,pools+.12*detail);
  float grit=texture(grain,a*.042).g;
  if(!sea){
   c*=.77+grit*.22+detail*.38+pools*.25;
   float lane=abs(mod(a.x+40.,80.)-40.);
   c*=1.-.15*(1.-smoothstep(.05,.4,abs(fract(lane/3.05)-.25)));
   c*=1.-.35*slick;
  }else{
   c*=.85+grit*.35;
   c+=.4*smoothstep(.74,.95,noise(vec2(a.x*.45+t*.4,a.y*.12)));
  }
  vec2 disto=(vec2(noise(a*vec2(2.,5.)+t*.47),grit)-.5);
  disto+=vec2(detail*.52,detail*.31);
  float amount=sea?.052:.011;
  vec3 refl=sky(R);
  if(reflection>0&&mirrorPass==0){
   vec2 here=gl_FragCoord.xy/pixels;
   here+=disto*amount;
   refl=texture(mirrorTex,here).rgb;
   if(reflection>1){
    refl=refl*.5+.25*(texture(mirrorTex,here+vec2(0,.009)).rgb+texture(mirrorTex,here-vec2(0,.009)).rgb);
   }
  }
  float fres=pow(1.-abs(n.y*V.y),3.);
  float reflectivity=sea?.62:(.06+.48*slick)*(.4+.6*fres);
  c=mix(c,refl,reflectivity);
  vec2 ds=P.xz-headlights.xy;
  float ahead=dot(ds,headlights.zw);
  float across=abs(dot(ds,vec2(-headlights.w,headlights.z)));
  c+=vec3(1.,.91,.71)*smoothstep(.0,2.,ahead)*(1.-smoothstep(4.,19.,ahead))*(1.-smoothstep(.7,1.5+ahead*.25,across))*.54;
  float streak=max(0.,dot(normalize(R.xz),normalize(sun.xz)));
  c+=vec3(1.,.58,.21)*pow(streak,110.)*slick*daylight*(.53+detail)*exp(-abs(R.y-sun.y)*4.);
  lit=sea?.53:.25+slick*.33;
 }else if(id==5||id==14){
  vec2 tile=fract(coord*(id==5?.76:1.65));
  float seam=min(min(tile.x,1.-tile.x),min(tile.y,1.-tile.y));
  c*=(.7+.3*smoothstep(.0,.025,seam))*(.9+detail*.3+.1*noise(coord));
  gloss=id==5?.09+wet*.08:.34;
 }else if(id==10)c*=.9+.32*detail+.18*noise(coord*2.);
 else if(id==1)gloss=.36;
 else if(id==2)gloss=.61;
 else if(id==3||id==17)gloss=.72;
 else if(id==11)c*=.85+.35*noise(coord*4.);
 else if(id==12||id==16)c*=.93+.32*detail;
 else if(id==19){ c=mix(c,vec3(.25,.07,.36),tex.y);lit=.96;}
 else c*=.94+.13*detail;
 float sunVis=shadow(n);
 vec3 base=mix(vec3(.31,.34,.55),vec3(.69,.71,.83),daylight)*(.79+.21*n.y);
 float direct=max(0.,dot(n,sun))*sunVis*daylight;
 vec3 sunColor=mix(vec3(1.,.52,.24),vec3(1.,.94,.8),smoothstep(.06,.65,sun.y));
 vec3 col=c*(base+sunColor*direct*.65);
 if(id==1||id==2||id==3||id==6||id==14||id==17){
  vec3 env=sky(R);
  vec2 az=R.xz/(.2+abs(R.y))+.007*P.xz;
  float b=noise(floor(az*2.));
  if(R.y<b*.44-.06){
   env=mix(vec3(.095,.09,.18),horizon()*.57,b);
   env+=step(.91,noise(floor(az*31.)))*vec3(.7,.51,.29);
  }
  env*=smoothstep(-.48,.06,R.y)*.87+.13;
  if(id==3) {
   float lamps=step(.93,noise(floor(az*21.)));
   env+=lamps*vec3(.18,.113,.052)*smoothstep(-.1,.12,R.y);
  }
  col=mix(col,env,gloss*(.57+.43*pow(1.-max(0.,dot(V,n)),3.)));
  col+=pow(max(0.,dot(R,sun)),90.)*sunColor*gloss*2.*daylight*sunVis;
 }
 if(id==14)col+=c*.21;
 if(id==5||id==4){
  vec2 u=mod(P.xz+vec2(40.,0.),vec2(80.,20.));
  float d=length(vec2(abs(u.x-40.)-8.6,u.y-10.));
  col+=vec3(.71,.38,.13)*(1.-daylight*.82)*exp(-d*.36);
 }
 col=mix(col,c*(lit>.9?1.27:1.),lit);
 if(id==17&&dot(n,V)>.0&&dis<1.65)discard;
 float fog=1.-exp(-dis*(.00155+.0006*wet)-pow(dis/farD,4.)*.84);
 if(id==20)fog*=.48;
 if(id==9||id==10)fog*=.56;
 col=mix(col,horizon(),clamp(fog,0.,1.));
 frag=vec4(col,1.);
})";
const char *postFS = R"(
in vec2 uv; out vec4 frag;
uniform sampler2D source,sceneDepth;
uniform int occlusion;
float zAt(vec2 u){return .045/(1.000025-texture(sceneDepth,u).x);}
uniform int aa;
uniform float rain,clockT;
float luma(vec3 a){return dot(a,vec3(.3,.59,.11));}
void main(){
 vec2 p=1./vec2(textureSize(source,0));
 vec3 c=texture(source,uv).rgb;
 if(aa!=0){
  vec3 l=texture(source,uv-vec2(p.x,0)).rgb,r=texture(source,uv+vec2(p.x,0)).rgb;
  vec3 a=texture(source,uv-vec2(0,p.y)).rgb,b=texture(source,uv+vec2(0,p.y)).rgb;
  float h=abs(luma(l-r)),v=abs(luma(a-b));
  vec2 d=normalize(vec2(v,h)+.0001)*p*.58;
  c=mix(c,.5*(texture(source,uv+d).rgb+texture(source,uv-d).rgb),smoothstep(.05,.28,max(h,v))*.62);
 }
 if(occlusion>0){
  // Screen-space contact term. Symmetric pairs reject flat slopes.
  float z=zAt(uv), sum=0.;
  for(int i=0;i<8;i++){
   float a=float(i)*2.4;
   vec2 shift=vec2(cos(a),sin(a))*p*min(42.,(.05+float(i)*.063)/max(.3,z)/p.y);
   vec2 dz=z-vec2(zAt(uv+shift),zAt(uv-shift));
   vec2 mask=smoothstep(vec2(.01),vec2(.28),abs(dz))*(1.-smoothstep(vec2(.52),vec2(1.4),abs(dz)));
   sum+=max(0.,dot(sign(dz),mask));
  }
  c*=1.-min(.29,.051*sum);
 }
 vec3 glow=vec3(0.);
 for(int i=0;i<8;i++){
  vec2 o=vec2(cos(float(i)*2.4),sin(float(i)*2.4));
  vec3 a=texture(source,uv+o*p*(3.+float(i)*1.7)).rgb;
  glow+=a*smoothstep(.76,.98,max(a.x,max(a.y,a.z)));
 }
 c+=glow*.022;
 c=(c-.41)*1.12+.43;
 c=mix(vec3(luma(c)),c,1.12);
 c*=1.-.53*dot(uv-.5,uv-.5);
 if(rain>.0){
  vec2 q=vec2(uv.x+.17*uv.y,uv.y)*vec2(300.,11.);
  float n=fract(sin(floor(q.x)*42.37)*8371.);
  c+=rain*vec3(.28,.34,.41)*step(.94,fract(q.x))*step(.8,fract(q.y+n*33.+clockT*17.))*step(.52,n);
 }
 frag=vec4(c,1.);
})";
const char *uiVS = R"(
layout(location=0) in vec2 point;
layout(location=1) in vec4 color;
layout(location=2) in vec2 tc;
out vec2 uv;out vec4 c;
uniform vec2 size;
void main(){gl_Position=vec4(point/size*vec2(2.,-2.)+vec2(-1.,1.),0.,1.);c=color;uv=tc;})";
const char *uiFS = R"(
in vec2 uv; in vec4 c; out vec4 frag;
uniform sampler2D font;
void main(){frag=vec4(c.rgb,c.a*(uv.x<0.?1.:texture(font,uv).r));})";
