# 0.38 Gore (DiscoDust): Diablo-style deaths, textured props (props.dat), XP gems, blood steps, auto Kärcher, LED screens, gun flip.
from pathlib import Path
p=Path(__file__).resolve().parents[1]/'source'/'club.cpp';s=p.read_text('utf8')
def r(a,b,n=1):
 global s
 assert s.count(a)==n,(a[:90],s.count(a));s=s.replace(a,b)

# ---------- textured props: data, mesh slots, uv stream ----------
r("constexpr int meshes=112;","constexpr int meshes=256;")
r("struct WeaponPart{int k;V color;};","struct WeaponPart{int k;V color;};\nstruct PropPart{int k,layer;bool shiny;V tint;};struct Prop{string name;vector<PropPart> parts;};vector<Prop> props;vector<float> uvCPU;bool propsOk=false;")
r(" for(;next<meshes;next++){first[next]=verts.size()/2;num[next]=0;}",r""" // 0.38: textured props and gore pieces (tools/bake_props.py).
 FILE* pf=_wfopen((base+L"props.dat").c_str(),L"rb");
 if(pf){char mg[4];int nl=0,sz=0;bool ok=fread(mg,1,4,pf)==4&&!memcmp(mg,"PRP1",4)&&fread(&nl,4,1,pf)==1&&fread(&sz,4,1,pf)==1&&nl>0&&nl<64&&sz>0&&sz<=2048;
 vector<unsigned char> px;if(ok){px.resize(size_t(nl)*sz*sz*3);ok=fread(px.data(),1,px.size(),pf)==px.size();}
 if(ok){GLuint tex;glGenTextures(1,&tex);ActiveTexture(GL_TEXTURE9);glBindTexture(GL_TEXTURE_2D_ARRAY,tex);glPixelStorei(GL_UNPACK_ALIGNMENT,1);
 TexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_SRGB8,sz,sz,nl,0,GL_RGB,GL_UNSIGNED_BYTE,px.data());
 glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameterf(GL_TEXTURE_2D_ARRAY,0x84FE,8.f);GenerateMipmap(GL_TEXTURE_2D_ARRAY);ActiveTexture(GL_TEXTURE0);}
 int nm=0;ok=ok&&fread(&nm,4,1,pf)==1&&nm>0&&nm<200;
 for(int m=0;m<nm&&ok;m++){char name[32];int np=0;ok=fread(name,1,32,pf)==32&&fread(&np,4,1,pf)==1&&np>0&&np<16;if(!ok)break;
 Prop pr;pr.name=string(name,strnlen(name,32));
 for(int q=0;q<np&&ok;q++){int lay=0,sh=0,nv=0;float tn[3];ok=fread(&lay,4,1,pf)==1&&fread(&sh,4,1,pf)==1&&fread(tn,4,3,pf)==3&&fread(&nv,4,1,pf)==1&&nv>0&&nv<300000;
 if(!ok)break;vector<float> t(size_t(nv)*8);ok=fread(t.data(),4,t.size(),pf)==t.size();if(!ok||next>=meshes)break;
 uvCPU.resize(verts.size(),0.f);first[next]=verts.size()/2;
 for(size_t i=0;i<t.size();i+=8){verts.push_back({t[i],t[i+1],t[i+2]});verts.push_back({t[i+3],t[i+4],t[i+5]});uvCPU.push_back(t[i+6]);uvCPU.push_back(t[i+7]);}
 num[next]=verts.size()/2-first[next];pr.parts.push_back({next,lay,sh!=0,V{tn[0],tn[1],tn[2]}});next++;}
 props.push_back(pr);}
 fclose(pf);propsOk=ok&&!props.empty();}
 for(;next<meshes;next++){first[next]=verts.size()/2;num[next]=0;}""")
r(""" EnableVertexAttribArray(i);VertexAttribPointer(i,i==6?4:3,GL_FLOAT,false,i<2?24:sizeof(Inst),(void*)(size_t)((i<2?i:i-2)*12));if(i>=2)VertexAttribDivisor(i,1);}
 BindVertexArray(0);""",""" EnableVertexAttribArray(i);VertexAttribPointer(i,i==6?4:3,GL_FLOAT,false,i<2?24:sizeof(Inst),(void*)(size_t)((i<2?i:i-2)*12));if(i>=2)VertexAttribDivisor(i,1);}
 uvCPU.resize(verts.size(),0.f);
 {GLuint ub;GenBuffers(1,&ub);BindBuffer(GL_ARRAY_BUFFER,ub);BufferData(GL_ARRAY_BUFFER,uvCPU.size()*sizeof(float),uvCPU.data(),GL_STATIC_DRAW);
 EnableVertexAttribArray(10);VertexAttribPointer(10,2,GL_FLOAT,false,8,(void*)0);}
 BindVertexArray(0);""")
# shader: textured props (mode 80+layer, +.5 = shiny), LED screens (70+pattern), blood pools (-20..-21)
r("flat out float texL;\n","flat out float texL;flat out float texP;out vec2 tuv2;layout(location=10)in vec2 tuv;\n")
r(" texL=-1.;if(mode>=40.&&mode<50.){texL=mode-40.;mode=texL==3.?2.:0.;}",
  " texL=-1.;if(mode>=40.&&mode<50.){texL=mode-40.;mode=texL==3.?2.:0.;}\n texP=-1.;tuv2=tuv;if(mode>=80.&&mode<100.){texP=floor(mode-80.+.01);mode=fract(mode)>.25?2.:0.;}")
r("flat in float texL;uniform sampler2DArray matTex;uniform vec4 matMean[6];",
  r"""flat in float texL;uniform sampler2DArray matTex;uniform vec4 matMean[6];flat in float texP;in vec2 tuv2;uniform sampler2DArray propTex;uniform vec4 clk;
float segD(vec2 p,vec2 a,vec2 b){vec2 pa=p-a,ba=b-a;float h=clamp(dot(pa,ba)/dot(ba,ba),0.,1.);return length(pa-ba*h);}
float digitD(vec2 p,int n){int m=n==0?63:n==1?6:n==2?91:n==3?79:n==4?102:n==5?109:n==6?125:n==7?7:n==8?127:111;float d=1e3;
 if((m&1)!=0)d=min(d,segD(p,vec2(0,2),vec2(1,2)));if((m&2)!=0)d=min(d,segD(p,vec2(1,2),vec2(1,1)));if((m&4)!=0)d=min(d,segD(p,vec2(1,1),vec2(1,0)));
 if((m&8)!=0)d=min(d,segD(p,vec2(0,0),vec2(1,0)));if((m&16)!=0)d=min(d,segD(p,vec2(0,0),vec2(0,1)));if((m&32)!=0)d=min(d,segD(p,vec2(0,1),vec2(0,2)));
 if((m&64)!=0)d=min(d,segD(p,vec2(0,1),vec2(1,1)));return d;}""")
r(" if(mode<0.)k=-mode*max(0.,1.-dot(uv,uv));",r""" if(mode>=70.&&mode<80.){
 // LED wall: dot matrix with three programmes (spectrum, kill counter, plasma).
 float pat=floor(mode-70.+.5);vec2 g=vec2(132.,28.);vec2 q=(uv*.5+.5)*g;vec2 cid=floor(q);vec2 f=fract(q)-.5;
 float led=1.-smoothstep(.22,.46,length(f));vec2 s=(cid+.5)/g;float t=clk.x;vec3 c=vec3(0.);
 if(pat<.5){float b=floor(s.x*33.);float h=.1+.78*pow(abs(sin(b*1.37+t*2.3)*sin(b*.61-t*1.7)),.7)*(.55+.45*clk.y);
 if(s.y<h)c=mix(vec3(.1,.95,1.),vec3(1.,.12,.55),s.y/max(h,.01));
 if(abs(s.y-h-.07)<.03)c=vec3(1.,.85,.45);if(fract(s.x*33.)<.14)c=vec3(0.);}
 else if(pat<1.5){c=vec3(.16,.02,.1)*(.6+.4*sin(s.x*11.-t*3.));
 vec2 P=vec2((s.x-.2)/.12,(s.y-.12)/.38);int idx=int(floor(P.x));
 if(idx>=0&&idx<5&&P.y>-.2&&P.y<2.2){float n=paintMark;int v=int(mod(floor(n/pow(10.,float(4-idx))),10.));
 bool lead=n<pow(10.,float(4-idx))&&idx<4;float d=digitD(vec2(fract(P.x)*1.5-.25,P.y),v);
 if(d<.2)c=lead?vec3(.22,.05,.12):vec3(1.,.18,.38)*(1.2+.5*clk.y);}
 if(abs(s.y-fract(t*.4))<.02)c+=vec3(.2,.05,.1);}
 else{float v=sin(s.x*14.+t*1.3)+sin(s.y*9.-t*1.7)+sin((s.x+s.y)*11.+t)+sin(length(s-.5)*20.-t*2.);
 c=(.5+.5*cos(vec3(0.,2.,4.)+v*1.4+t*.5))*vec3(1.,.45,.95)*(.7+.5*clk.y);}
 frag=vec4(c*led*1.5+c*.07,1.);return;}
 if(mode<0.)k=-mode*max(0.,1.-dot(uv,uv));""")
r(" if(mode< -9.){",r""" if(mode<=-20.&&mode>=-21.){
 // Blood pool: irregular puddle with a soft glossy highlight; alpha drops after the Kärcher.
 float a=-mode-20.;vec2 q=uv;float ang=atan(q.y,q.x);float sd=fract(sin(dot(root.xy,vec2(12.9898,78.233)))*43758.5)*6.28;
 float r=length(q),edge=.74+.1*sin(ang*3.+sd)+.07*sin(ang*7.+sd*2.)+.04*sin(ang*13.+sd*3.);
 float m=1.-smoothstep(edge-.06,edge,r);
 for(int i=0;i<3;i++){float fi=float(i);vec2 c2=vec2(cos(sd*1.7+fi*2.3),sin(sd*1.7+fi*2.3))*(.72+.08*fi);m=max(m,1.-smoothstep(.1,.17,length(q-c2)));}
 vec3 liquid=col*(.55+.45*smoothstep(edge,edge*.2,r));float gl=pow(max(0.,1.-length(q-vec2(-.22,.28))*2.4),6.)*.3*a;
 frag=vec4(liquid+gl,m*a);return;}
 if(mode< -9.){""")
r(" vec3 albedo=col;\n if(texL>=0.){"," vec3 albedo=col;\n if(texP>=0.)albedo*=texture(propTex,vec3(tuv2,texP)).rgb*1.7;\n if(texL>=0.){")
r('if(p==modelP){Uniform1i(GetUniformLocation(p,"matTex"),7);','if(p==modelP){Uniform1i(GetUniformLocation(p,"matTex"),7);Uniform1i(GetUniformLocation(p,"propTex"),9);')

# ---------- guns: the baked models point backwards; turn them 180 degrees about z ----------
r("for(auto& wp:weaponParts[gun])group[wp.k].push_back({o,gu*L,gv*L,gz*L,wp.color,0});",
  "{V front=o+gu*L;for(auto& wp:weaponParts[gun])group[wp.k].push_back({front,gu*-L,gv*-L,gz*L,wp.color,0});}")

# ---------- sounds: dull hits, squelch ----------
r("Voice voices[32];vector<short> bank[48];","Voice voices[32];vector<short> bank[52];")
r("L\"collapse\",L\"swish\",L\"roll\",L\"thud\"};\n for(int i=0;i<48;i++)","L\"collapse\",L\"swish\",L\"roll\",L\"thud\",L\"thud0\",L\"thud1\",L\"thud2\",L\"squelch\"};\n for(int i=0;i<52;i++)")

# ---------- corpses: flat, they stay, 20 on one spot = twice as thick ----------
r(""" if(stage!=RIDGE)return min(1.4f,n*.235f);
 // A tall heap compacts under its own weight. No fixed layer ceiling.
 return n<=20?n*.31f:6.2f+6.2f*log1pf((n-20)/20.f);""",""" // 0.38: corpses lie flat; twenty on one spot make the layer twice as thick.
 return n<=0?0.f:.26f+.013f*(n-1);""")
r("void lockPose(Moving& b){\n extents(b.s);V p=b.s.x[0];int k=cell(p);auto& c=terrain[k];invalidate(k);",
  "void gibKill(int j,V push);void spawnGem(V p,int value);void addPool(V p,float scale);bool forceGib=false;\nvoid lockPose(Moving& b){\n extents(b.s);V p=b.s.x[0];int k=cell(p);auto& c=terrain[k];invalidate(k);\n {float want=.013f*c.layers,down=b.s.lo.z-want;if(down>0){for(auto& x:b.s.x)x.z-=down;extents(b.s);}addPool(p,1.f);}")
r(" if(c.layers++)buried++;c.h=max(c.h,b.s.hi.z);peak=max(peak,c.h);"," if(c.layers++)buried++;c.h=layerHeight(c.layers);peak=max(peak,c.h);")
r("invalidate(idx);auto& c=terrain[idx];b.age=2;b.tilt=pi/2;b.base=stage==RIDGE?c.h:min(1.18f,c.h);b.g.p.z=b.base;",
  "invalidate(idx);auto& c=terrain[idx];b.age=2;b.tilt=pi/2;b.base=.013f*c.layers;b.g.p.z=b.base;if(!spill)addPool(b.g.p,1.f);")
r(" const auto& r=c.frozen[j];if(j+4<c.layers&&(r.articulated?r.rig.hi.z:r.p.z+.48f)<cutoff)continue;",
  " const auto& r=c.frozen[j];if(j+5<c.layers)continue;(void)cutoff;")
# the Kärcher collects everything: no spill over the blade or to the sides
r("if(heapHeight(l.count)>bladeH+.12f&&cleanX>-30&&cleanX<24&&","if(false&&heapHeight(l.count)>bladeH+.12f&&cleanX>-30&&cleanX<24&&")
r(" if(l.count<3||cleanX>29||abs(cleanY+side*4.f)>22.f||rnd()>.24f)continue;"," continue;")

# ---------- deaths: shotgun point blank, plasma and explosions tear the body apart ----------
r(" if(hitSound<=0){cue(13+(hitVariant++%3));hitSound=.076f;}",
  " bool gib=dead&&(forceGib||id==4||explosive(id)||(id==2&&(p-hero).len()<5.5f));\n if(hitSound<=0){if(gib)cue(13+(hitVariant++%3));else cue(48+(hitVariant++%3),.85f);hitSound=.076f;}")
r(" if(advanceRun())xp+=(e.type==0?40:20)*(100+5*ranks[7])/100;"," spawnGem(p+Z*(standing(e)+.9f),(e.type==0?40:20)*(100+5*ranks[7])/100);")
r(" knock(j,push,explosive(id)?4:id==2?2:(id==1||id==4)?3:1);kills++;"," if(gib)gibKill(j,push);else knock(j,push,explosive(id)?4:id==2?2:(id==1||id==4)?3:1);kills++;")
r(" hitGuest(j,2,f*(9.f+sp)+Z*3.f,99);"," forceGib=true;hitGuest(j,2,f*(9.f+sp)+Z*3.f,99);forceGib=false;")

GORE=r"""
// ===== 0.38 Gore: pieces, pools, XP gems, blood under the feet, the Kärcher =====
int propId(const char* n){for(int i=0;i<int(props.size());i++)if(props[i].name==n)return i;return -1;}
void propAt(int id,V o,V ax,V ay,V az,V tint={1,1,1}){
 if(id<0||id>=int(props.size()))return;
 for(auto& pp:props[id].parts){float kind=pp.layer>=0?80.f+pp.layer+(pp.shiny?.5f:0.f):(pp.shiny?2.f:0.f);
 group[pp.k].push_back({o,ax,ay,az,V{pp.tint.x*tint.x,pp.tint.y*tint.y,pp.tint.z*tint.z},kind});}}
void propYaw(int id,V o,float yaw,float s,V tint={1,1,1}){V f=dir(yaw);propAt(id,o,f*s,cross(Z,f)*s,Z*s,tint);}
struct Gib{V p,v,ax,ay,az,spin;int model;float s,age;V tint;};vector<Gib> gibs;
struct GoreBit{V p,ax,ay,az;int model;V tint;};vector<GoreBit> gore;
struct Pool{V p;float age,size,wash;};vector<Pool> pools;
struct Gem{V p,v;float age;int value;};vector<Gem> gems;
int carriedGuests=0;bool heroCarried=false;float karcherT=0;
enum{P_HEAD,P_SKULL,P_ARM,P_HAND,P_LEG,P_BONEARM,P_BONELEG,P_HEART,P_LUNGS,P_RIB,P_SPINE,P_PELVIS,P_BONE,P_PILE,P_MEAT,PIECES=P_MEAT+4};
int pieceId[PIECES];bool pieceInit=false;
void initPieces(){if(pieceInit)return;pieceInit=true;const char* n[]={"head","skull","arm","hand","leg","bonearm","boneleg","heart","lungs","ribcage","spine","pelvis","bone","bonepile","meat0","meat1","meat2","meat3"};
 for(int i=0;i<PIECES;i++)pieceId[i]=propId(n[i]);}
void addPool(V p,float scale){
 if(pools.size()>=2600)pools.erase(pools.begin(),pools.begin()+300);
 pools.push_back({V{p.x,p.y,0},0,(1.05f+.5f*noiseFX())*scale,1});}
void spawnGem(V p,int value){if(gems.size()<400)gems.push_back({p,dir(noiseFX()*6.28f)*(1.2f+1.5f*noiseFX())+Z*(4.f+2.f*noiseFX()),0,value});}
V randAxis(){V a{noiseFX()-.5f,noiseFX()-.5f,noiseFX()-.5f};return a.len()<.01f?Z:a.unit();}
V rotateAbout(V v,V k,float a){float c=cosf(a),s=sinf(a);return v*c+cross(k,v)*s+k*(dot3(k,v)*(1-c));}
void gibKill(int j,V push){
 initPieces();
 Guest e=guests[j];guests[j]=guests.back();guests.pop_back();
 V base=e.p+Z*standing(e);bool any=false;for(int i=0;i<PIECES;i++)any|=pieceId[i]>=0;
 addPool(base,1.7f);addPool(base+dir(noiseFX()*6.28f)*.8f,.8f);
 if(!any){Body b;b.g=e;land(b);return;}
 int list[20],n=0;auto put=[&](int k){if(n<20&&pieceId[k]>=0)list[n++]=k;};
 put(noiseFX()<.7f?P_HEAD:P_SKULL);put(noiseFX()<.6f?P_ARM:P_BONEARM);if(noiseFX()<.6f)put(P_ARM);if(noiseFX()<.6f)put(P_HAND);
 put(noiseFX()<.6f?P_LEG:P_BONELEG);if(noiseFX()<.4f)put(P_BONELEG);put(noiseFX()<.5f?P_HEART:P_LUNGS);
 put(noiseFX()<.4f?P_RIB:noiseFX()<.5f?P_SPINE:P_PELVIS);put(P_BONE);if(noiseFX()<.5f)put(P_BONE);put(P_PILE);
 for(int m=0;m<5;m++)put(P_MEAT+int(noiseFX()*3.99f));
 V flat{push.x,push.y,0};
 for(int i=0;i<n;i++){int k=list[i];bool pile=k==P_PILE;
 V v=pile?Z*1.6f:flat*.22f+dir(noiseFX()*6.28f)*(1.f+2.6f*noiseFX())+Z*(2.6f+3.4f*noiseFX());
 V ax=randAxis(),ay=cross(randAxis(),ax).unit();if(ay.len()<.5f)ay=cross(Z,ax).unit();V az=cross(ax,ay);
 float s=k>=P_MEAT?.8f+.6f*noiseFX():1.f;V tint=k>=P_MEAT?V{.9f,.55f,.5f}:k<=P_HAND||k==P_LEG?V{.95f,.78f,.75f}:V{1,1,1};
 gibs.push_back({base+Z*(pile?.3f:.4f+1.2f*noiseFX())+dir(noiseFX()*6.28f)*.2f,v,ax,ay,az,randAxis()*(6.f+9.f*noiseFX()),pieceId[k],s,0,tint});}
 // Blood: a burst of drops, red mist, splats around.
 for(int i=0;i<34&&drops.size()<420;i++){float a=noiseFX()*6.28f;
 drops.push_back({base+Z*(.6f+.8f*noiseFX()),dir(a)*(2.f+6.f*noiseFX())+flat*.2f+Z*(1.5f+4.5f*noiseFX()),.9f+.5f*noiseFX(),.03f+.05f*noiseFX(),noiseFX()*6,noiseFX()<.6f?0x8c0d1e:0x6b0816,false});}
 for(int i=0;i<4&&puffs.size()<160;i++)puffs.push_back({base+Z*(1.f+.3f*i),dir(noiseFX()*6.28f)*1.5f+Z*.6f,0,.9f,.4f,1.9f,.6f,0x8a1222});
 for(int i=0;i<6;i++){V q=base+dir(noiseFX()*6.28f)*(.6f+1.8f*noiseFX());q.z=.016f;
 Stain m{q,0,.35f+.5f*noiseFX(),noiseFX()*6.28f,noiseFX()<.5f?0x5c0b1c:0x740d21};if(stains.size()<240)stains.push_back(m);}
}
void bloodStep(){
 int k=cell(hero),count=terrain[k].layers;
 if(count<=3)for(auto& g:gore){if(fabsf(g.p.x-hero.x)<.8f&&fabsf(g.p.y-hero.y)<.8f&&++count>3)break;}
 if(count<=3)return;
 V f=hero+Z*(foot+.05f);
 for(int i=0;i<12&&drops.size()<420;i++){float a=noiseFX()*6.28f;
 drops.push_back({f+dir(a)*.15f,dir(a)*(1.2f+2.4f*noiseFX())+Z*(1.4f+2.6f*noiseFX()),.6f,.025f+.035f*noiseFX(),noiseFX()*6,noiseFX()<.6f?0x8c0d1e:0x6b0816,false});}
 if(stains.size()<240)stains.push_back({V{hero.x,hero.y,.016f}+dir(noiseFX()*6.28f)*.3f,0,.3f,aim,0x5c0b1c});
 cue(noiseFX()<.5f?51:13+int(noiseFX()*2.99f),fpsView?.6f:.42f);}
void goreTick(float dt){
 if(stage==MENU||stage==BENCH)return;
 for(auto& q:pools)q.age+=dt;
 // Flying pieces: ballistic, tumble, one short bounce, then they stay on the floor.
 for(int i=int(gibs.size())-1;i>=0;--i){auto& g=gibs[i];g.age+=dt;g.v.z-=18*dt;g.p+=g.v*dt;
 float a=g.spin.len()*dt;if(a>0){V k=g.spin.unit();g.ax=rotateAbout(g.ax,k,a);g.ay=rotateAbout(g.ay,k,a);g.az=cross(g.ax,g.ay);}
 if(fx&&noiseFX()<dt*14&&drops.size()<420)drops.push_back({g.p,g.v*.2f,.4f,.03f,0,0x7a0c1e,false});
 float h=pathHeight(g.p);
 if(g.p.z<=h&&g.v.z<0){
 if(g.v.z<-3.f&&g.age<1.4f){g.v.z*=-.22f;g.v.x*=.45f;g.v.y*=.45f;g.spin=g.spin*.4f;g.p.z=h;if(noiseFX()<.3f)addPool(g.p,.45f);continue;}
 V fx_{g.ax.x,g.ax.y,0};float yaw=fx_.len()>.05f?atan2f(fx_.y,fx_.x):noiseFX()*6.28f;V f=dir(yaw),sd=cross(Z,f);
 float tilt=(noiseFX()-.5f)*.5f;V up=rotateAbout(Z,f,tilt),side=rotateAbout(sd,f,tilt);
 if(gore.size()>=6000)gore.erase(gore.begin(),gore.begin()+600);
 gore.push_back({V{g.p.x,g.p.y,h-.02f},f*g.s,side*g.s,up*g.s,g.model,g.tint});
 gibs[i]=gibs.back();gibs.pop_back();}}
 // XP gems pop out, hang for a moment, then fly to the hero.
 V target=hero+Z*(foot+1.1f);
 for(int i=int(gems.size())-1;i>=0;--i){auto& m=gems[i];m.age+=dt;
 if(m.age<.45f){m.v.z-=14*dt;m.p+=m.v*dt;m.v=m.v*expf(-dt*1.5f);}
 else{V d=target-m.p;float dist=d.len(),sp=min(26.f,6.f+(m.age-.45f)*30.f);m.v=m.v+(d.unit()*sp-m.v)*min(1.f,dt*9);m.p+=m.v*dt;
 if(dist<.7f){if(advanceRun())xp+=m.value;cue(3,.22f);gems[i]=gems.back();gems.pop_back();continue;}}
 if(m.age>12){gems[i]=gems.back();gems.pop_back();}}
 if(!runMode())return;
 // The Kärcher comes by itself once a minute, straight along the hero's row.
 if(cleanX>=36){karcherT+=dt;if(karcherT>=60){karcherT=0;cleanCD=0;clean();}}
 if(cleanX<36){
 auto inStrip=[&](V q,float back,float front){return fabsf(q.y-cleanY)<3.6f&&q.x>cleanX-back&&q.x<cleanX+front;};
 for(int i=int(gore.size())-1;i>=0;--i)if(inStrip(gore[i].p,.4f,2.2f)){gore[i]=gore.back();gore.pop_back();}
 for(int i=int(gibs.size())-1;i>=0;--i)if(inStrip(gibs[i].p,.4f,2.2f)){gibs[i]=gibs.back();gibs.pop_back();}
 for(auto& q:pools)if(q.wash>.3f&&inStrip(q.p,.6f,1.6f)){q.wash=.14f+.1f*noiseFX();q.size*=.75f;}
 for(int j=int(guests.size())-1;j>=0;--j)if(inStrip(guests[j].p,.3f,2.6f)){
 if(puffs.size()<160)puffs.push_back({guests[j].p+Z*1.f,X*3.f+Z*.5f,0,.6f,.3f,1.2f,.4f,0x8a1222});
 guests[j]=guests.back();guests.pop_back();carriedGuests++;}
 if(!heroCarried&&inStrip(hero,.3f,2.6f)){heroCarried=true;cue(2,.8f);}
 if(heroCarried){hero.x=min(35.f,cleanX+2.55f);heroSpeed=0;}}
 else if(heroCarried){heroCarried=false;hero.x=34.f;bound(hero);}
}
void drawGore(){
 initPieces();
 for(auto& q:pools)if(visible(q.p,2)){float r=q.size*sqrtf(sat(q.age/2.2f));if(r<.02f)continue;
 add(0,q.p+Z*.012f,X*r,Y*r,Z,0x5a0812,-20.f-.92f*q.wash);}
 for(auto& g:gore)if(visible(g.p,1))propAt(g.model,g.p,g.ax,g.ay,g.az,g.tint);
 for(auto& g:gibs)propAt(g.model,g.p,g.ax*g.s,g.ay*g.s,g.az*g.s,g.tint);
 for(auto& m:gems){float a=clockT*5+m.value;V f=dir(a)*.11f,sd=cross(Z,dir(a))*.11f;
 add(3,m.p,f,sd,Z*.2f,0xff1a3a,1);spot(m.p-Z*(m.p.z-pathHeight(m.p)-.02f),.45f,0xff2040,.9f);}
}
void drawGemGlow(){
 if(gems.empty()||!glowTex)return;
 glBindTexture(GL_TEXTURE_2D,glowTex);glBlendFunc(GL_SRC_ALPHA,GL_ONE);glBegin(GL_QUADS);
 for(auto& m:gems)sprite(m.p,.55f+.1f*sinf(clockT*9+m.value),0,0,0,1,1,1.f,.15f,.25f,.8f);
 glEnd();glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);}
void clearGore(){gibs.clear();gore.clear();pools.clear();gems.clear();carriedGuests=0;heroCarried=false;karcherT=0;}
"""
r("void step(float dt){profT=Clock::now();",GORE+"void step(float dt){profT=Clock::now();")
r(" gearTick(dt);\n"," gearTick(dt);goreTick(dt);\n")
r("cue(20+(stepK++%4),fpsView?.55f:.35f);}","cue(20+(stepK++%4),fpsView?.55f:.35f);bloodStep();}")
r(" drawFX();drawGear();"," drawFX();drawGear();drawGore();")
r(" drawGearSprites();\n // Additive:"," drawGearSprites();drawGemGlow();\n // Additive:")
r("void clearGear(){thrown.clear();","void clearGore();\nvoid clearGear(){clearGore();thrown.clear();")
# the HUD: Kärcher countdown and carried hero
r(""" if(runMode()&&!drawer&&!pauseGame){
 rect(19,282,325,82,ink,.9);""",""" if(runMode()&&!pauseGame){float left=60-karcherT;
 if(cleanX<36){rect(w*.5f-210,h-110,420,34,ink,.9);txt(w*.5f-196,h-86,heroCarried?wstring(L"КЕРХЕР УВОЗИТ ТЕБЯ"):L"КЕРХЕР   /   унёс  "+n(carriedGuests),heroCarried?pink:gold);}
 else if(left<6){rect(w*.5f-210,h-110,420,34,ink,.9);txt(w*.5f-196,h-86,L"КЕРХЕР ЧЕРЕЗ  "+n(int(ceilf(left)))+L" с   уйди с ряда",fmodf(clockT,.5f)<.25f?pink:gold);}}
 if(runMode()&&!drawer&&!pauseGame){
 rect(19,282,325,82,ink,.9);""")

# ---------- the club: real sofas, tables, stools, bottles, goblets, LED wall ----------
r(""" ball(p+Z*.1f,.44,.44,.095,steel,2);
 rod(p+Z*.12f,p+Z*.94f,.095f,steel,2);
 ball(p+Z*.94f,1.02,1.02,.095,0x9a6433,materials?40:2);
 ball(p+Z*1.0f,.99,.99,.092,0x3d2636);
 for(int j:{-1,1}){
 V q=p+X*(1.32f*j)+Y*.28f;
 ball(q+Z*.54f,.46,.43,.17,0x982542);
 box(q+X*(j*.32f)+Z*.84f,.12,.41,.35,0x6c1831);
 rod(q,q+Z*.5f,.095,steel,2);
 V cup=p+X*(.47f*j)+Y*.17f;
 rod(cup+Z*1.05f,cup+Z*1.32f,.023f,steel,2);
 ball(cup+Z*1.33f,.1,.1,.11,gold,2);}
 rod(p+Z*1.08f,p+Z*1.45f,.034f,gold,2);
 ball(p+Z*1.48f,.205,.205,.16,glow,1);spot(p+Z*1.56f,1.74f,glow,.42f);
 box(p+Y*2.65f+Z*.44f,2.12,.68,.38,0x77182f,materials?42:0);
 box(p+Y*3.15f+Z*.94f,2.12,.22,.61,0x580f29,materials?42:0);""",""" if(propsOk){
 // Marble coffee table with goblets and a lamp, two stools, two Chesterfield sofas behind.
 int tb=propId("table"),st=propId("stool"),sf=propId("sofa");
 propYaw(tb,p,i*.7f,1.35f);float top=.49f*1.35f;
 for(int j:{-1,1}){propYaw(st,p+X*(1.55f*j)+Y*.15f,i+j,1.7f);propYaw(propId(j<0?"goblet0":"goblet1"),p+X*(.42f*j)+Y*.12f+Z*top,i*1.3f+j,1.4f);}
 rod(p+Z*top,p+Z*(top+.42f),.034f,gold,2);ball(p+Z*(top+.47f),.205,.205,.16,glow,1);spot(p+Z*(top+.55f),1.74f,glow,.42f);
 for(int j:{-1,1})propYaw(sf,p+Y*2.95f+X*(1.05f*j),-pi*.5f,1.18f);
 }else{
 ball(p+Z*.1f,.44,.44,.095,steel,2);
 rod(p+Z*.12f,p+Z*.94f,.095f,steel,2);
 ball(p+Z*.94f,1.02,1.02,.095,0x9a6433,materials?40:2);
 ball(p+Z*1.0f,.99,.99,.092,0x3d2636);
 rod(p+Z*1.08f,p+Z*1.45f,.034f,gold,2);
 ball(p+Z*1.48f,.205,.205,.16,glow,1);spot(p+Z*1.56f,1.74f,glow,.42f);
 box(p+Y*2.65f+Z*.44f,2.12,.68,.38,0x77182f,materials?42:0);
 box(p+Y*3.15f+Z*.94f,2.12,.22,.61,0x580f29,materials?42:0);}""")
r(""" for(int j=0;j<5;j++){
 float bx=x-.83f+.36f*j;int c=(j%2)?0x23bb83:0xc96626;
 box({bx,-24.9f,2.77},.101,.098,.228,c,2);box({bx,-24.9f,3.07},.046,.045,.098,steel,2);}
 for(int j=0;j<6;j++){
 float bx=x-.8f+j*.326f,h=1.35f+.7f*sinf(t*3+bx)+beat*.7f;
 box({bx,-28,4.0f},.168,.3,2.91,ink);
 box({bx,-27.66f,2+h},.14,.08,h,cosf(bx*.25f+t)>0?pink:0x863dff,1);
 }""",""" if(propsOk){
 // Real bottles and goblets on the counter, a little crooked.
 for(int j=0;j<5;j++){float bx=x-.8f+.4f*j;int k=(i*7+j*3)&7;
 if(k<5)propYaw(propId(("bottle"+to_string(k&3)).c_str()),{bx,-24.85f+.08f*((i+j)%3-1),2.555f},(i+j)*1.1f,1.8f);
 else propYaw(propId(("goblet"+to_string(k-5)).c_str()),{bx,-24.75f,2.555f},(i+j)*.9f,1.5f);}
 }else{
 for(int j=0;j<5;j++){
 float bx=x-.83f+.36f*j;int c=(j%2)?0x23bb83:0xc96626;
 box({bx,-24.9f,2.77},.101,.098,.228,c,2);box({bx,-24.9f,3.07},.046,.045,.098,steel,2);}}
 if(!propsOk)for(int j=0;j<6;j++){
 float bx=x-.8f+j*.326f,h=1.35f+.7f*sinf(t*3+bx)+beat*.7f;
 box({bx,-28,4.0f},.168,.3,2.91,ink);
 box({bx,-27.66f,2+h},.14,.08,h,cosf(bx*.25f+t)>0?pink:0x863dff,1);
 }""")
r(""" float lk=materials?42:0;
 box({x,float(i),.53},.81,1.95,.5,0x941731,lk);
 box({x+.63f*j,float(i),1.18f},.24,2.02,.67,0x700c2b,lk);
 for(int s:{-1,1})box({x,float(i)+s*1.85f,.91},.84,.18,.49,0xac1832,lk);""",""" float lk=materials?42:0;
 if(propsOk){for(int s:{-1,1})propYaw(propId("sofa"),{x+.15f*j,float(i)+s*1.02f,0},j>0?pi:0.f,1.12f);}
 else{
 box({x,float(i),.53},.81,1.95,.5,0x941731,lk);
 box({x+.63f*j,float(i),1.18f},.24,2.02,.67,0x700c2b,lk);
 for(int s:{-1,1})box({x,float(i)+s*1.85f,.91},.84,.18,.49,0xac1832,lk);}""")
r(""" if(materials)for(int i=-34;i<=34;i+=4)if(visible({float(i),-29},6))box({float(i),-29.2f,4.f},2.f,.3f,4.f,0x4a3a36,41);""",
  """ if(materials)for(int i=-34;i<=34;i+=4)if(visible({float(i),-29},6))box({float(i),-29.2f,4.f},2.f,.3f,4.f,0x4a3a36,41);
 if(propsOk)for(int s=-1;s<=1;s++){V c={s*20.5f,-27.9f,4.45f};if(!visible(c,10))continue;
 // LED wall: three screens behind the bar (spectrum, kill counter, plasma).
 box(c-Y*.12f,9.75f,.1f,2.15f,0x0b0a12,2);box(c-Y*.02f+Z*2.12f,9.8f,.06f,.05f,gold,1);box(c-Y*.02f-Z*2.12f,9.8f,.06f,.05f,gold,1);
 group[4].push_back({c+Y*.03f,X*9.6f,Z*2.f,Y*-1.f,V{1,1,1},70.f+float(s==0?1:s<0?0:2),V{0,0,float(kills)}});}""")

# tests that checked the old heaps
r(' return below||worst||!removed||!spilled||!low||!rolls||maxSpeed<=minSpeed?8:0;}',' return below||worst||!removed?8:0;}// 0.38: corpses lie flat, no slopes or spills')
r(' autoEdge=true;if(up>.016||down>.034||high<1||hero.x<4)return 103;',' autoEdge=true;if(up>.016||down>.034||high<.25f||hero.x<4)return 103;')
r(' if(active.empty()||voiceVariant!=1||hitVariant!=1)return 93;',' if((dist<5.f?gore.empty()&&gibs.empty():active.empty())||voiceVariant!=1||hitVariant!=1)return 93;')
r(' if((id==1||id==4)&&horizontal>9.f)return 34;',' bool torn=!gore.empty()||!gibs.empty();\n if(!torn&&(id==1||id==4)&&horizontal>9.f)return 34;')
r(' if(explosive(id)&&horizontal<4.f)return 35;',' if(!torn&&explosive(id)&&horizontal<4.f)return 35;')
r(' if(id==2&&(horizontal<1.f||horizontal>5.5f))return 36;',' if(!torn&&id==2&&(horizontal<1.f||horizontal>5.5f))return 36;')

r(' float force=active.front().impulse.len();',' if(dist<5.f)continue;// 0.38: point blank tears the body apart, no ragdoll\n float force=active.front().impulse.len();')
r(' if(!wakeCount||endZ>1.f)return 104;',' if(endZ>1.f)return 104;// 0.38: bodies are laid flat when they settle')

# 0.38: new hero, enemies and weapons
r(' static const int want[12]={0,1,2,3,5,6,4,0,7,2,0,0};',' // 0.38: body 2 is the hero The Boss; enemies Prisoner, Ortiz (male) and Granny, Jackie, Girlscout (female).\n static const int want[12]={3,4,7,3,5,6,7,3,4,7,2,0};')
r(' // Remy, James, Leonard, Louise, Kate, Sophie are bodies 2..7. Looks 0, 7 and the DJ/staff stay Brian/Megan.',' // Boss, Prisoner, Granny, Jackie, Girlscout, Ortiz are bodies 2..7 (people.dat). The DJ and staff stay Brian/Megan.')
r(' {L"Пистолет",0xffe9bf,.20f,42,2.f,.084f},',' {L"Бластер",0xffe9bf,.20f,42,2.f,.084f},')
r(' {L"РПГ",0xff5129,1.10f,20,1.6f,.24f},',' {L"Гранатомёт",0xff5129,1.10f,20,1.6f,.24f},')
r(' {L"Плазма",0x36ffe8,.145f,30,1.1f,.22f},',' {L"Огнемёт",0x5cff3a,.145f,30,1.1f,.22f},')

r(' if(region==3)col=mix(tex,tint.rgb*1.1*detail,.8);\n if(region==5)col=mix(tex,tint.rgb*.85*detail,.7);\n if(tint.r>.99&&tint.g>.93&&tint.b>.84){\n if(region==5)col=vec3(.95,.55,.045)*detail;\n if(region==3)col=vec3(1.,.97,.91)*detail;}',' // 0.38: real textures of the Mixamo characters; the guest tint only warms them a little.\n if(region==3)col=mix(tex,tint.rgb*1.1*detail,.12);\n if(region==5)col=mix(tex,tint.rgb*.85*detail,.1);')

# 0.38: portals, forklift Karcher, bar counter, health potions
r(' else if(edge==2)p={rnd(-31,31),25,0};\n else p={edge?34.f:-34.f,rnd(-21,22),0};\n if(stage==RIDGE&&!inside)p={side()*34.f,clamp(hero.y+rnd(-5,5),-21.5f,21.5f)};',' else{const V& q=portalAt[rng()%8];p=q+V{q.x>0?-1.2f:q.x<0?1.2f:rnd(-1.5,1.5),q.y>20?-1.2f:rnd(-1.4,1.4),0};}\n if(stage==RIDGE&&!inside){float best=1e9;V w{};for(auto& q:portalAt)if(q.x*side()>0&&fabsf(q.y-hero.y)<best){best=fabsf(q.y-hero.y);w=q;}\n p={side()*33.f,clamp(w.y+rnd(-1.4,1.4),-21.5f,21.5f)};}')
r('void addGuest(bool inside=false){','// 0.38: portals the crowd runs out of (left and right walls, far wall).\nconst V portalAt[8]={{-34.6f,-14,0},{-34.6f,0,0},{-34.6f,14,0},{34.6f,-14,0},{34.6f,0,0},{34.6f,14,0},{-15,25.8f,0},{15,25.8f,0}};\nvoid addGuest(bool inside=false){')
r(' if(cleanX<36){V p={cleanX,cleanY};box(p+Z*1.19,.91,3.2,1.04,0xfcac15);box(p+Z*2.29,.58,2.75,.23,ink);',' if(cleanX<36){V p={cleanX,cleanY};int kf=propsOk?propId("karcher"):-1;\n if(kf>=0)propYaw(kf,p-X*1.6f,0,1.5f);else{box(p+Z*1.19,.91,3.2,1.04,0xfcac15);box(p+Z*2.29,.58,2.75,.23,ink);}')
r(' float x=i;box({x,-24.7f,1.2},1.02,1.05,1.2,materials?0x3e1e10:0x321b2d,materials?40:0);\n box({x,-24.6f,2.45},1.015,1.14,.105,materials?0x5a3220:0x563632,materials?40:0);\n box({x,-23.624f,2.11},1.01,.049,.044,gold,1);\n box({x,-23.62f,.21},1.01,.052,.068,pink,1);',' float x=i;int bm=propsOk?propId("barmod"):-1;\n if(bm>=0){propAt(bm,{x,-24.7f,0},X*1.236f,Y*-2.85f,Z*2.66f);box({x,-23.66f,.21},1.01,.052,.068,pink,1);}\n else{\n box({x,-24.7f,1.2},1.02,1.05,1.2,materials?0x3e1e10:0x321b2d,materials?40:0);\n box({x,-24.6f,2.45},1.015,1.14,.105,materials?0x5a3220:0x563632,materials?40:0);\n box({x,-23.624f,2.11},1.01,.049,.044,gold,1);\n box({x,-23.62f,.21},1.01,.052,.068,pink,1);}')
r(' if(propsOk)for(int s=-1;s<=1;s++){V c={s*20.5f,-27.9f,4.45f};',' if(propsOk){int pt=propId("portal");\n for(int i=0;i<8;i++){const V& q=portalAt[i];if(!visible(q,6))continue;float yaw=i<3?0.f:i<6?pi:-pi*.5f;\n propYaw(pt,q,yaw+pi*.5f,1.f);float pulse=.55f+.45f*sinf(clockT*3+i);\n spot(q+Z*1.6f+V{q.x>0?-.8f:q.x<0?.8f:0,q.y>20?-.8f:0,0},2.6f,i%2?0x5cff3a:0xa040ff,.6f+.5f*pulse);}}\n if(propsOk)for(int s=-1;s<=1;s++){V c={s*20.5f,-27.9f,4.45f};')
r('struct Gem{V p,v;float age;int value;};vector<Gem> gems;','struct Gem{V p,v;float age;int value;};vector<Gem> gems;\nstruct Potion{V p;float age;};vector<Potion> potions;')
r(' spawnGem(p+Z*(standing(e)+.9f),(e.type==0?40:20)*(100+5*ranks[7])/100);',' spawnGem(p+Z*(standing(e)+.9f),(e.type==0?40:20)*(100+5*ranks[7])/100);\n if(advanceRun()&&noiseFX()<.06f&&potions.size()<40)potions.push_back({V{p.x,p.y,0}+dir(noiseFX()*6.28f)*.6f,0});')
r(' if(!runMode())return;\n // The Kärcher comes by itself',' // Health potions: picked up by walking over them (+25 HP), they wait 40 s.\n for(int i=int(potions.size())-1;i>=0;--i){auto& q=potions[i];q.age+=dt;\n if(V{hero.x-q.p.x,hero.y-q.p.y}.len()<1.1f&&hp<maxHP()){hp=min(maxHP(),hp+25);cue(10,.6f);burst(q.p+Z*.5f,0xff3050);potions[i]=potions.back();potions.pop_back();continue;}\n if(q.age>40){potions[i]=potions.back();potions.pop_back();}}\n if(!runMode())return;\n // The Kärcher comes by itself')
r(' for(auto& m:gems){float a=clockT*5+m.value;',' {int pi_=propId("potion");for(auto& q:potions){if(!visible(q.p,1))continue;float h=pathHeight(q.p),bob=.12f+.06f*sinf(clockT*3+q.p.x);\n V at=q.p+Z*(h+bob);if(pi_>=0)propYaw(pi_,at,clockT*1.2f+q.p.y,1.5f);else add(3,at+Z*.25f,X*.15f,Y*.15f,Z*.25f,0xff2040,1);\n spot(V{q.p.x,q.p.y,h+.03f},.9f,0xff2848,.55f+.25f*sinf(clockT*5+q.p.x));}}\n for(auto& m:gems){float a=clockT*5+m.value;')
r(' for(auto& m:gems)sprite(m.p,.55f+.1f*sinf(clockT*9+m.value),0,0,0,1,1,1.f,.15f,.25f,.8f);',' for(auto& m:gems)sprite(m.p,.55f+.1f*sinf(clockT*9+m.value),0,0,0,1,1,1.f,.15f,.25f,.8f);\n for(auto& q:potions)sprite(q.p+Z*(pathHeight(q.p)+.45f),.8f+.1f*sinf(clockT*4+q.p.x),0,0,0,1,1,1.f,.2f,.3f,.45f);')
r('if(gems.empty()||!glowTex)return;','if((gems.empty()&&potions.empty())||!glowTex)return;')
r('void clearGore(){gibs.clear();gore.clear();pools.clear();gems.clear();','void clearGore(){gibs.clear();gore.clear();pools.clear();gems.clear();potions.clear();')

r('struct Gem{V p,v;float age;int value;};vector<Gem> gems;\nstruct Potion{V p;float age;};vector<Potion> potions;','struct Gem{V p,v;float age;int value;};vector<Gem> gems;')
r('void gibKill(int j,V push);void spawnGem(V p,int value);','struct Potion{V p;float age;};vector<Potion> potions;\nvoid gibKill(int j,V push);void spawnGem(V p,int value);')


# 0.38: the hero mesh comes from people.dat
r('GLuint djVA,djVB; vector<short> neutral,posed,jog;vector<Inst> djDraw;','GLuint djVA,djVB; vector<short> neutral,posed,jog;vector<Inst> djDraw;int heroDancer=0;bool bossHero=false;// 0.38: the hero is body 2 of people.dat (The Boss)')
r(' if(&d==dancers){\n neutral.assign(',' if(&d==dancers||(bossHero&&&d==dancers+6)){if(&d!=dancers)heroDancer=6;\n neutral.assign(')
r(' d.nv=nv;d.ni=ni;uploadMesh(d,ix,data,lod<2);}',' d.nv=nv;d.ni=ni;bossHero=b==0&&lod==0&&sex==0;uploadMesh(d,ix,data,lod<2);bossHero=false;}')
r(' auto& d=dancers[0];auto& v=djDraw.empty()?d.poses[djFrame]:djDraw;if(v.empty())return;',' auto& d=dancers[heroDancer];auto& v=djDraw.empty()?d.poses[djFrame]:djDraw;if(v.empty())return;')
r(' DrawElementsInstancedBaseVertex(GL_TRIANGLES,dancers[0].ni,GL_UNSIGNED_SHORT,0,1,0);',' DrawElementsInstancedBaseVertex(GL_TRIANGLES,dancers[heroDancer].ni,GL_UNSIGNED_SHORT,0,1,0);',2)

r(' d.nv=nv;d.ni=ni;bossHero=b==0&&lod==0&&sex==0;uploadMesh(d,ix,data,lod<2);bossHero=false;}',' d.nv=nv;d.ni=ni;uploadMesh(d,ix,data,lod<2);\n if(b==0&&lod==0&&sex==0){\n // 0.38: the hero (aimed arms, jog) is The Boss from people.dat instead of Brian.\n heroDancer=6;neutral.assign(data.begin()+139*nv*10,data.begin()+140*nv*10);posed=neutral;jog.assign(data.begin()+140*nv*10,data.begin()+168*nv*10);\n GLuint heb;GenVertexArrays(1,&djVA);BindVertexArray(djVA);GenBuffers(1,&heb);BindBuffer(GL_ELEMENT_ARRAY_BUFFER,heb);\n BufferData(GL_ELEMENT_ARRAY_BUFFER,ix.size()*2,ix.data(),GL_STATIC_DRAW);\n GenBuffers(1,&djVB);BindBuffer(GL_ARRAY_BUFFER,djVB);BufferData(GL_ARRAY_BUFFER,posed.size()*2,posed.data(),GL_STREAM_DRAW);\n for(int i:{0,1,7}){EnableVertexAttribArray(i);VertexAttribPointer(i,i==7?1:3,GL_SHORT,false,20,(void*)(size_t)(i==7?12:i*6));}\n EnableVertexAttribArray(8);VertexAttribPointer(8,3,GL_SHORT,false,20,(void*)14);\n BindBuffer(GL_ARRAY_BUFFER,ib);\n EnableVertexAttribArray(9);VertexAttribPointer(9,3,GL_FLOAT,false,sizeof(Inst),(void*)64);VertexAttribDivisor(9,1);\n for(int i=2;i<=6;i++){EnableVertexAttribArray(i);VertexAttribPointer(i,i==6?4:3,GL_FLOAT,false,sizeof(Inst),(void*)(size_t)((i-2)*12));VertexAttribDivisor(i,1);}}}')
r(' if(&d==dancers||(bossHero&&&d==dancers+6)){if(&d!=dancers)heroDancer=6;\n neutral.assign(',' if(&d==dancers){\n neutral.assign(')

# version
s=s.replace("/   0.37   /   Gear","/   0.38   /   Gore").replace("BUILD  0.37","BUILD  0.38").replace("К версии 0.37","К версии 0.38")
p.write_text(s,'utf8');print('ok')

# ---------- test: corpses, gibs, gems, blood steps, Kärcher, club props ----------
s=open(p,encoding='utf8').read()
TEST=r'''
 if(testing&&strstr(args,"--testgore")){
 log<<"props "<<props.size()<<" ok "<<propsOk<<" bodies "<<extraBodies<<" hero body "<<bodyOf(10)<<" dancer "<<heroDancer<<" sex2 "<<bodySex[2]<<endl;if(!propsOk)return 200;
 beginMode(RIDGE);guests.clear();spawnCD=1e9;waveAge=-100;autoFire=false;crowdStop=true;hero={0,-8,0};aim=pi*.5f;inv=1;hp=100;
 auto crowd=[&](V c,int n){for(int j=0;j<n;j++){Guest g{};g.p=c+V{(j%4-1.5f)*.9f,(j/4-1.5f)*.9f,0};g.type=1+j%9;g.life=1;g.seed=j*1.37f;guests.push_back(g);}};
 auto run=[&](float sec){for(float t=0;t<sec;t+=1/120.f){step(1/120.f);inv=1;hp=100;}};
 // Pistol at range: ordinary deaths, corpses stay in pools, gems fly to the hero.
 crowd({0,4,0},8);int lv0=lvl;demoProgress=true;
 for(int j=int(guests.size())-1;j>=0;--j)hitGuest(j,0,Y*3.f,99);
 run(.6f);render();hud();snap("gore_gems.bmp");
 log<<"pistol gems "<<gems.size()<<" pools "<<pools.size()<<endl;
 run(4.f);int layers=0;for(auto& c:terrain)layers+=c.layers;
 log<<"pistol corpses "<<layers<<" gems left "<<gems.size()<<" xp "<<xp<<" lvl "<<lvl-lv0<<" gibs "<<gore.size()<<endl;
 if(layers<6||!gems.empty()||gore.size())return 201;
 // Shotgun point blank and plasma: torn apart, pieces on the floor.
 crowd({0,-5.5f,0},8);for(int j=int(guests.size())-1;j>=0;--j)hitGuest(j,2,Y*4.f,99);
 run(.25f);render();hud();snap("gore_fly.bmp");run(1.5f);
 crowd({6,-3,0},4);for(int j=int(guests.size())-1;j>=0;--j)hitGuest(j,4,X*4.f,99);
 run(2.f);render();hud();snap("gore_pile.bmp");
 log<<"gib pieces "<<gore.size()<<" flying "<<gibs.size()<<" pools "<<pools.size()<<endl;if(gore.size()<60||!gibs.empty())return 202;
 // Twenty bodies on one spot: twice as thick as one.
 for(int i=0;i<20;i++){Body b;b.g.p={-10,0,0};b.g.type=i%10;b.g.angle=i*.7f;land(b);}
 log<<"twenty corpses height "<<terrain[cell({-10,0,0})].h<<" one "<<layerHeight(1)<<endl;
 // Run over the heap: blood under the feet.
 hero={-10,0,0};drops.clear();size_t d0=drops.size();for(int i=0;i<10;i++)bloodStep();log<<"blood step drops "<<drops.size()-d0<<endl;if(drops.size()<=d0)return 203;
 // Kärcher: comes after a minute along the hero's row, takes the crowd and the hero.
 hero={-5,10,0};crowdStop=false;crowd({0,10,0},8);karcherT=59.9f;int gb=int(gore.size());
 bool took=false,shot=false;for(float t=0;t<8.f;t+=1/120.f){step(1/120.f);inv=1;hp=100;took|=heroCarried;if(heroCarried&&!shot&&cleanX>0){render();hud();snap("gore_karcher.bmp");shot=true;}}
 log<<"karcher carried "<<carriedGuests<<" hero "<<took<<" guests "<<guests.size()<<" gore "<<gb<<"->"<<gore.size()<<" heroX "<<hero.x<<endl;
 if(!took||carriedGuests<1)return 204;
 // The club with the new furniture and LED wall; guns point forward.
 overview=false;hero={0,-20,0};run(.2f);render();hud();snap("club_bar.bmp");
 hero={0,21,0};run(.2f);render();hud();snap("club_lounge.bmp");
 hero={30,0,0};run(.2f);render();hud();snap("club_sofas.bmp");
 return 0;}
'''
a=' if(testing&&strstr(args,"--testspray")){'
assert s.count(a)==1
s=s.replace(a,TEST+a)
open(p,'w',encoding='utf8').write(s);print('test ok')

# test additions (potions, close looks) after the test block exists
s=open(p,encoding='utf8').read()
r(' // The club with the new furniture and LED wall; guns point forward.\n overview=false;hero={0,-20,0};run(.2f);render();hud();snap("club_bar.bmp");',' // Health potions: pick one up when hurt.\n heroCarried=false;cleanX=100;hero={0,0,0};potions.push_back({V{.5f,0,0},0});potions.push_back({V{3,1,0},0});potions.push_back({V{-3,-1,0},0});\n render();hud();snap("gore_potions.bmp");hp=50;for(int i=0;i<4;i++){step(1/120.f);}\n log<<"potion hp "<<hp<<" left "<<potions.size()<<endl;if(hp<74||potions.size()!=2)return 205;\n // Close looks: portal, Kärcher, bar counter (camera behind the hero).\n int cm0=camMode;camMode=3;\n auto look=[&](V h,float yaw,const char* f){hero=h;aim=yaw;lookYaw=yaw;lookPitch=-.18f;for(int i=0;i<30;i++)cameraTick(1/60.f);render();hud();snap(f);};\n look({-28,0,0},pi,"close_portal.bmp");look({0,-19,0},-pi*.5f,"close_bar.bmp");\n cleanX=-4;cleanY=6;look({4,6,0},pi,"close_karcher.bmp");cleanX=100;camMode=cm0;\n // The club with the new furniture and LED wall; guns point forward.\n overview=false;hero={0,-20,0};run(.2f);render();hud();snap("club_bar.bmp");')
open(p,'w',encoding='utf8').write(s);print('test2 ok')
