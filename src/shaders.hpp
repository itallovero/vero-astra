#pragma once
// One material atlas and noise field, shared by all world batches.
const char *fullVS = R"(
out vec2 uv;
void main(){
 uv=vec2(gl_VertexID==1?2.:0.,gl_VertexID==2?2.:0.);
 gl_Position=vec4(uv*2.-1.,0.,1.);
})";
const char *skyCommon = R"(
uniform sampler2D grain,panorama;
vec3 radiance(vec3 d,vec3 lightDir){
 float az=atan(d.x,-d.z)-atan(lightDir.x,-lightDir.z);
 vec2 u=vec2(fract(.600+az*.159155),.5+asin(clamp(d.y,-1.,1.))*.31831);
 vec4 encoded=textureLod(panorama,u,0.);
 vec3 l=encoded.rgb*encoded.a*8.;
 return pow(l/(l+.42),vec3(.455));
}
uniform vec3 sun;
uniform float daylight,clockT,wet;
float rnd(vec2 p){return fract(52.982*fract(dot(p,vec2(.06711056,.00583715))));}
float noise(vec2 p){return textureLod(grain,p/256.,0.).r;}
vec3 horizon(){
 return mix(vec3(.22,.18,.33),mix(vec3(1.,.545,.383),vec3(.76,.87,.97),smoothstep(.18,.74,sun.y)),daylight);
}
vec3 sky(vec3 d) {
 float g=max(0.,dot(sun,d));
 float h=max(0.,d.y);
 vec3 top=mix(vec3(.022,.033,.102),mix(vec3(.125,.275,.59),vec3(.09,.4,.77),smoothstep(.12,.6,sun.y)),daylight);
 vec3 c=mix(horizon(),top,1.-exp(-h*4.6));
 c+=vec3(.52,.25,.12)*pow(g,10.)*daylight;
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
 vec3 hdri=radiance(normalize(vec3(d.x,max(0.,d.y)+1.22,d.z)),sun);
 col=mix(col,hdri*vec3(1.2,.94,1.05),smoothstep(.01,.31,d.y)*daylight*.58);
 float moon=length(d-normalize(vec3(.39,.38,-1.)));
 col+=(1.-daylight)*vec3(.9,.96,1.)*((1.-smoothstep(.028,.03,moon))+.1*exp(-moon*6.));
 float a=length(d-sun);
 col+=daylight*(1.-clouds*.72)*(vec3(1.,.72,.35)*(.016/(.018+a*a*14.))+vec3(1.,.95,.78)*(1.-smoothstep(.035,.038,a)));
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
uniform float clockT;
out vec3 P,N,C;
out vec2 tex;
flat out int id;
void main(){
 P=(model*vec4(point,1.)).xyz+offset;
 N=mat3(model)*normal;
 C=color; id=int(mat+.1); tex=tc;
 if(id==9){
   vec3 phase=vec3(dot(P.xz,vec2(.62,.16)),dot(P.xz,vec2(-.22,.76)),dot(P.xz,vec2(1.37,-.32)))+clockT*vec3(1.38,1.13,1.85);
   float offshore=smoothstep(31.,55.,P.x);
   vec3 size=vec3(.26,.105,.046)*(.34+.66*offshore);
   vec3 slope=size*cos(phase);
   P.y+=dot(size,sin(phase))+.06-.11*offshore;
   N=normalize(vec3(-dot(slope,vec3(.62,-.22,1.37)),1.,-dot(slope,vec3(.16,.76,-.32))));
 }
 if((id==11||id==0)&&offset.y>.1&&point.y<15.&&abs(point.x)<8.&&abs(point.z)<8.){
   float seed=dot(offset.xz,vec2(.26,.73));
   float a=sin(seed)*3.;
   mat2 turn=mat2(cos(a),sin(a),-sin(a),cos(a));
   P.xz=turn*point.xz+offset.xz; N.xz=turn*N.xz;
   P.y=offset.y+point.y*(1.+.18*sin(seed*1.56));
   if(id==11)P.x+=(sin(clockT*1.7+P.z*.59)+.4*sin(clockT*3.1+P.x*1.25))*.032*min(point.y,4.);
 }
 gl_Position=vp*vec4(P,1.);
})";
const char *depthFS = R"(void main(){})";
string mainFS = string(skyCommon) + R"(
in vec3 P,N,C;
in vec2 tex;
flat in int id;
out vec4 frag;
uniform sampler2D mirrorTex,font,depthTex;
uniform sampler2DArray wardrobe,materials;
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
 // Local height derivatives are evaluated before material-dependent flow.
 vec2 rates=vec2(dFdx(detail),dFdy(detail));
 vec3 dx=dFdx(P),dy=dFdy(P);
 vec3 bx=cross(dy,n),by=cross(n,dx);
 if(id==4||id==5||id==10||id==0||id==16||id==12){
   float det=dot(dx,bx);
   vec3 bump=(rates.x*bx+rates.y*by)*sign(det)/max(.000001,abs(det));
   n=normalize(n-clamp(bump,vec3(-20.),vec3(20.))*(id==4?.009:.004));
   R=reflect(-V,n);
 }
 // Orthogonal projections in metres. NormalGL's second axis points up the image.
 vec2 ux=dFdx(coord),uy=dFdy(coord);
 bool topPlane=abs(N.y)>.65;
 bool sidePlane=!topPlane && abs(N.x)>.65;
 float roughness=.78;
 vec3 albedoFactor=vec3(1.);
 int layer=id==4?0:(id==0 && P.x< -8. && P.y>.15)?3:
           (id==25||id==5)?6:id==24?9:id==26?12:-1;
 if(layer>=0 && dis<91.){
    float scale=layer==0?.257:layer==3?.37:layer==9?.585:.46;
    vec2 st=coord*scale;
    vec2 gx=ux*scale,gy=uy*scale;
    vec3 tint=textureGrad(materials,vec3(st,float(layer)),gx,gy).rgb;
    vec3 normal=textureGrad(materials,vec3(st,float(layer+1)),gx,gy).rgb*2.-1.;
    vec3 arm=textureGrad(materials,vec3(st,float(layer+2)),gx,gy).rgb;
    float ao=layer==0?1.:arm.r;
    float fade=1.-smoothstep(47.,90.,dis);
    roughness=mix(.78,arm.g,fade);
    vec3 bump=topPlane?vec3(normal.x,0.,-normal.y):
               sidePlane?vec3(0.,-normal.y,normal.x):vec3(normal.x,-normal.y,0.);
    n=normalize(n+fade*bump*(layer==0?(.29-.22*wet):.73));
    R=reflect(-V,n);
    albedoFactor=mix(vec3(1.),(layer==0?2.15:layer==3?1.92:2.61)*tint*(.46+.54*ao),fade);
    c*=albedoFactor;
 }
 if(id==21){
   float a=1.-smoothstep(.18,.5,length(tex-.5));frag=vec4(.025,.025,.04,a*.72);return;
 }
 else if(id>=30){
    vec4 sampleC=texture(wardrobe,vec3(tex,float(id-30)));
    if(sampleC.a<.32)discard;
    c*=sampleC.rgb;
    if(id<36){
       bool dark=(id==31||id==33);
       c*=dark?vec3(1.17,1.123,1.11):vec3(.91,.841,.79);
    }
    if(id==46 && C.b<.98 && sampleC.b>sampleC.r*1.12)c=sampleC.rgb*.9;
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
  float slick=sea?.85:wet*smoothstep(.29,.77,pools+.1*detail+.21*(.75-roughness));
  float grit=texture(grain,a*.042).g;
  if(!sea){
   c*=.77+grit*.22+detail*.38+pools*.25;
   float lane=abs(mod(a.x+40.,80.)-40.);
   c*=1.-.15*(1.-smoothstep(.05,.4,abs(fract(lane/3.05)-.25)));
   c*=1.-.35*slick;
  }else{
   vec2 ripple=vec2(noise(a*vec2(1.7,4.8)+t*.7),noise(a*vec2(3.5,1.3)-t*.54))-.5;
   n=normalize(n+vec3(ripple.x,0.,ripple.y)*.22);
   R=reflect(-V,n);
   float depth=max(.08,(P.x-31.)*.17+P.y);
   vec3 ray=refract(-V,n,.7502);
   vec2 sand=a+ray.xz*depth/max(.2,-ray.y);
   vec3 bottom=vec3(.92,.84,.57)*(.77+.38*noise(sand*3.)+.13*grit);
   vec3 trans=exp(-depth*vec3(1.5,.55,.42));
   c=mix(mix(vec3(.035,.69,.67),vec3(.028,.267,.401),smoothstep(1.8,8.,depth)),bottom,trans);
   c*=(.25+.75*daylight)*(.83+.36*grit);
   float breaker=sin(a.x*2.7+t*2.4+noise(a*.82)*2.8)*.5+.5;
   float lace=smoothstep(.73,1.3,breaker+noise(a*3.)*.8+detail*.33);
   c+=vec3(.78)*lace*(1.-smoothstep(32.,39.,a.x))*(.31+daylight*.69);
  }
  vec2 disto=(vec2(noise(a*vec2(2.,5.)+t*.47),grit)-.5);
  disto+=vec2(detail*.52,detail*.31);
  float amount=sea?.052:.011;
  vec3 refl=sky(R);
  if(reflection>0&&mirrorPass==0){
   vec2 here=gl_FragCoord.xy/pixels;
   here+=disto*amount+(sea?n.xz*.075:vec2(0));
   refl=texture(mirrorTex,here).rgb;
   if(reflection>1){
    refl=refl*.5+.25*(texture(mirrorTex,here+vec2(0,.009)).rgb+texture(mirrorTex,here-vec2(0,.009)).rgb);
   }
  }
  float fres=pow(1.-abs(n.y*V.y),3.);
  float reflectivity=sea?.055+.79*pow(1.-max(.0,dot(n,V)),3.8):(.027+.51*slick)*(.4+.6*fres);
  c=mix(c,refl,reflectivity);
  if(sea)c+=daylight*vec3(1.,.75,.35)*pow(max(0.,dot(R,sun)),330.)*2.7;
  vec2 ds=P.xz-headlights.xy;
  float ahead=dot(ds,headlights.zw);
  float across=abs(dot(ds,vec2(-headlights.w,headlights.z)));
  c+=vec3(1.,.91,.71)*(1.-.62*daylight)*smoothstep(.0,2.,ahead)*(1.-smoothstep(4.,19.,ahead))*(1.-smoothstep(.7,1.5+ahead*.25,across))*.54;
  float streak=max(0.,dot(normalize(R.xz),normalize(sun.xz)));
  c+=vec3(1.,.58,.21)*pow(streak,110.)*slick*daylight*(.53+detail)*exp(-abs(R.y-sun.y)*4.);
  lit=sea?.53:.25+slick*.33;
 }else if(id==5||id==14){
  vec2 tile=fract(coord*(id==5?.76:1.65));
  float seam=min(min(tile.x,1.-tile.x),min(tile.y,1.-tile.y));
  c*=(.7+.3*smoothstep(.0,.025,seam))*(.9+detail*.3+.1*noise(coord));
  if(id==5 && P.x>8. && P.x<18. && abs(n.y)>.8) {
    // Limestone and basalt waves, laid in staggered rows.
    vec2 q=P.xz*vec2(9.4,10.2);
    q.x+=.5*mod(floor(q.y),2.);
    float stone=noise(floor(q));
    vec2 edge=abs(fract(q)-.5);
    float line=1.-smoothstep(.39,.49,max(edge.x,edge.y));
    float phase=(P.x+.82*sin(.88*P.z+.23*P.x)+.025*stone)*2.65;
    float stripe=smoothstep(-.03,.14,cos(phase));
    if(P.x<8.51 || P.x>14.94)stripe=0.;
    if(abs(P.x-8.36)<.073||abs(P.x-15.07)<.08)stripe=1.;
    vec3 rock=mix(vec3(.832,.829,.789),vec3(.188,.205,.22),stripe);
    rock*=.815+.29*stone+.12*detail;
    rock*=mix(vec3(1.),albedoFactor,.63);
    rock*=mix(.73+.27*line,1.,smoothstep(3.,10.,dis));
    if(P.x>16.2&&P.x<17.91) {
      rock=vec3(.76,.254,.186)*(.95+.28*detail);
      if(abs(P.x-17.05)>.768 || (abs(P.x-17.05)<.042 && mod(P.z,3.)<1.45))rock=vec3(.97,.84,.57);
    }
    c=mix(rock,c, smoothstep(24.,64.,dis)*.8);
  }
  gloss=id==5?.09+wet*.08:.34;
 }else if(id==10)c*=.9+.32*detail+.18*noise(coord*2.);
 else if(id==1)gloss=.42;
 else if(id==2)gloss=.61;
 else if(id==3||id==23||id==17)gloss=.72;
 else if(id==11)c*=.85+.35*noise(coord*4.);
 else if(id==12||id==16)c*=.93+.32*detail;
 else if(id==19){ c=mix(c,vec3(.25,.07,.36),tex.y);lit=.96;}
 else c*=.94+.13*detail;
 float sunVis=shadow(n);
 vec3 base=mix(vec3(.31,.34,.55),vec3(.80,.783,.856),daylight)*(.79+.21*n.y);
 float direct=max(0.,dot(n,sun))*sunVis*daylight;
 vec3 sunColor=mix(vec3(1.,.52,.24),vec3(1.,.94,.8),smoothstep(.06,.65,sun.y));
 vec3 col=c*(base+sunColor*direct*.65);
 if(id==1||id==2||id==3||id==23||id==6||id==14||id==17){
  vec3 env=mix(sky(R),radiance(R,sun),.69*daylight);
  vec2 az=R.xz/(.2+abs(R.y))+.007*P.xz;
  float b=noise(floor(az*2.));
  if(R.y<b*.44-.06){
   env=mix(vec3(.095,.09,.18),horizon()*.57,b);
   env+=step(.91,noise(floor(az*31.)))*vec3(.7,.51,.29);
  }
  env*=smoothstep(-.48,.06,R.y)*.87+.13;
  if((id==1||id==2||id==3||id==23)&&abs(P.x)<13.&&R.x<-.025){
    // Project a reflected view ray onto the hotel frontage across the avenue.
    vec2 hit=P.zy+R.zy*((-12.-P.x)/R.x);
    float bay=floor(hit.x/18.);
    float floors=4.+floor(noise(vec2(bay,3.))*11.);
    vec2 pane=fract(hit/vec2(2.73,3.06));
    float windows=smoothstep(.22,.27,pane.x)*smoothstep(.28,.33,pane.y);
    vec3 wall=mix(vec3(.38,.294,.26),vec3(.135,.161,.21),windows);
    wall+=vec3(.112,.094,.06)*smoothstep(.88,.93,pane.y);
    wall+=windows*vec3(.52,.335,.195)*step(.79,noise(floor(hit/vec2(2.73,3.06))));
    env=mix(env,wall,(1.-smoothstep(floors-1.,floors,hit.y/3.06))*smoothstep(.0,3.,hit.y)*.84);
  }
  if(id==3) {
   float lamps=step(.93,noise(floor(az*21.)));
   env+=lamps*vec3(.18,.113,.052)*smoothstep(-.1,.12,R.y);
  }
  col=mix(col,env,gloss*(.57+.43*pow(1.-max(0.,dot(V,n)),3.)));
  // GGX distribution, Schlick Fresnel and separable visibility.
  vec3 halfV=normalize(V+sun);
  float rough=clamp(.64-gloss*.56+.12*detail,.13,.84);
  float a2=pow(rough,4.);
  float ndh=max(.0,dot(n,halfV)),ndv=max(.001,dot(n,V)),ndl=max(.001,dot(n,sun));
  float D=a2/(3.14159*pow(ndh*ndh*(a2-1.)+1.,2.));
  float k=(rough+1.)*(rough+1.)*.125;
  vec3 f0=id==2?mix(vec3(.04),c*c,.84):vec3(.043);
  vec3 F=f0+(1.-f0)*pow(1.-max(.0,dot(V,halfV)),5.);
  vec3 spec=D*F/(4.*mix(ndv,1.,k)*mix(ndl,1.,k));
  col+=min(vec3(2.1),spec)*sunColor*direct;
 }
 if(layer>=0){
   float a=clamp(roughness-((id==4||id==5)?.31*wet:.0),.17,1.);
   vec3 h=normalize(sun+V);
   float ndh=clamp(dot(n,h),0.,1.);
   float gleam=pow(ndh,4./(a*a))*(1.-a)*direct;
   col+=sunColor*(gleam*.38+.033*daylight*pow(1.-max(dot(n,V),0.),4.));
 }
 if(P.x< -11.7&&P.x> -30.&&P.y<5.45&& (abs(abs(P.z)-39.)<24.||abs(P.z-121.)<24.)){
   float zone=mod(abs(P.z),26.)-13.;
   float stripe=exp(-.32*abs(abs(zone)-8.));
   col+=c*vec3(.35,.36,.41)*(.65+stripe);
 }
 if(id==14)col+=c*.21;
 if(P.x>-13. && P.x<1. && P.y<7. && abs(P.z)<67.) {
    float k=abs(P.z);
    float d=length(vec2(P.x+10.5, max(0.,abs(k-(k<39.?26.:52.))-7.)));
    vec3 lamp=P.z>0.?(k<39.?vec3(.07,.86,1.):vec3(1.,.57,.065)):(k<39.?vec3(.32,.32,1.):vec3(1.,.09,.46));
    col+=lamp*exp(-.35*d)*(.12+.21*(1.-daylight)+.05*wet)*smoothstep(12.,19.,k)*(1.-smoothstep(60.,66.,k));
 }
 if(id>=30) {
   float rim=pow(1.-max(dot(n,V),0.),3.);
   vec3 key=sunColor*max(0.,(dot(n,sun)+.24)/1.24)*daylight*(.25+.75*sunVis);
   vec3 hemi=mix(vec3(.64,.524,.46),vec3(.77,.85,1.),.5+.5*n.y);
   if(id<36)hemi+=vec3(.09,.052,.025);
   col=c*(hemi*(.53+.43*daylight)+key*.49+.096*max(dot(n,V),0.))+.122*sunColor*rim*daylight;
   col-=.58*max(col-.78,vec3(.0));
 }
 if(id==15||id==16||id==1) col+=sunColor*.24*daylight*pow(1.-max(dot(n,V),0.),3.)*max(0.,dot(-V,sun));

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
 frag=vec4(col,id==23?.64:1.);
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
void main(){if(uv.x < -2. && length(uv+vec2(5.,0.))>1.)discard;frag=vec4(c.rgb,c.a*(uv.x<0.?1.:texture(font,uv).r));})";
