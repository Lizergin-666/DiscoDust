// DISCO MORTIS / club study. C++17, Windows, OpenGL compatibility 3.3
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <wincodec.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <algorithm>
#include <cmath>
#include <vector>
#include <string>
#include <random>
#include <cstdio>
#include <chrono>
#include <map>
#include <memory>
#include <array>
#include <fstream>
#include <iostream>
#include "mixer.h"
using namespace std;
extern "C" { __declspec(dllexport) DWORD NvOptimusEnablement=1; __declspec(dllexport) int AmdPowerXpressRequestHighPerformance=1; }
using Clock=chrono::steady_clock;
constexpr float pi=3.14159265f;
mt19937 rng(666);
float rnd(float a=0,float b=1){return a+(b-a)*(rng()/4294967296.f);}
float sat(float x){return clamp(x,0.f,1.f);}
struct V{
 float x=0,y=0,z=0;
 V operator+(V v)const{return{x+v.x,y+v.y,z+v.z};}
 V operator-(V v)const{return{x-v.x,y-v.y,z-v.z};}
 V operator*(float f)const{return{x*f,y*f,z*f};}
 V& operator+=(V v){return *this=*this+v;}
 float len()const{return sqrtf(x*x+y*y+z*z);}
 V unit()const{return *this*(1/max(.00001f,len()));}
};
V cross(V a,V b){return {a.y*b.z-b.y*a.z,a.z*b.x-b.z*a.x,a.x*b.y-b.x*a.y};}
V Z{0,0,1},X{1,0,0},Y{0,1,0};
V dir(float a){return {cosf(a),sinf(a),0};}
int width=1600,height=900;HWND win;HDC dc;bool quit=false,testing=false,full=false;
constexpr float defaultTilt=50.64825f;
float heading=0,elevation=defaultTilt,cs=1,sn=0,slope=.82f,scaleY=.774f;
bool turning=false;int grabX=0,grabY=0;
struct Lens {bool perspective=true,parallax=false,shadow=true;float fov=28,blur=.48f,mist=.45f,dark=.58f,rim=.65f,amount=.55f;} lens;
bool classic=false,drawer=false;int dragLens=-1;
float edgeTurn=0,turnRate=0,trackZ=0,trackSpeed=0,footSpeed=0,paceDJ=0;bool autoEdge=true;
V glide;float invDist=0,focusDepth=0,sizeLift=0;
// Camera modes: 0 top (classic), 1 over the shoulder, 2 first person.
float aimPitch=0,aimPitchGoal=0,bright=1.15f,gammaV=1.12f,satV=1.05f;bool settingsOpen=false;bool materials=false;float matMean[6][3]={};int aimMode=0;bool godMode=true;V smoothHit{};bool smoothInit=false;double slotFlash=0;std::wstring slotNote;wstring slotLabel(int);int slotsOpen=0;// 1 save, 2 load
constexpr int SLOTS=5;
float heapLOD=9,topZoom=1,chaseDist=9,shoulderDist=3.9f,fpFov=80;V camPan;bool camLocked=false;
bool laserOn=false,hoverOn=false;V laserA,laserB,hoverPos,muzzle,cursorHit;float mouseSens=1;
bool hidePile=false,hideGuests=false,guestVoices=false,aimLock=false;V lockPos;float heroGrade=0;int camMode=0;float camDist=4.5f;float lookYaw=0,lookPitch=-.1f;bool fpsView=false,hudOff=false;
float VP[16],IVP[16],projScale=1;V eyePos,eyeDir{1,0,0};
void mulMat(const float*a,const float*b,float*o){for(int c=0;c<4;c++)for(int w=0;w<4;w++){float t=0;for(int k=0;k<4;k++)t+=a[k*4+w]*b[c*4+k];o[c*4+w]=t;}}
void invMat(const float*m,float*o){
 float v[16];
 v[0]=m[5]*m[10]*m[15]-m[5]*m[11]*m[14]-m[9]*m[6]*m[15]+m[9]*m[7]*m[14]+m[13]*m[6]*m[11]-m[13]*m[7]*m[10];
 v[4]=-m[4]*m[10]*m[15]+m[4]*m[11]*m[14]+m[8]*m[6]*m[15]-m[8]*m[7]*m[14]-m[12]*m[6]*m[11]+m[12]*m[7]*m[10];
 v[8]=m[4]*m[9]*m[15]-m[4]*m[11]*m[13]-m[8]*m[5]*m[15]+m[8]*m[7]*m[13]+m[12]*m[5]*m[11]-m[12]*m[7]*m[9];
 v[12]=-m[4]*m[9]*m[14]+m[4]*m[10]*m[13]+m[8]*m[5]*m[14]-m[8]*m[6]*m[13]-m[12]*m[5]*m[10]+m[12]*m[6]*m[9];
 v[1]=-m[1]*m[10]*m[15]+m[1]*m[11]*m[14]+m[9]*m[2]*m[15]-m[9]*m[3]*m[14]-m[13]*m[2]*m[11]+m[13]*m[3]*m[10];
 v[5]=m[0]*m[10]*m[15]-m[0]*m[11]*m[14]-m[8]*m[2]*m[15]+m[8]*m[3]*m[14]+m[12]*m[2]*m[11]-m[12]*m[3]*m[10];
 v[9]=-m[0]*m[9]*m[15]+m[0]*m[11]*m[13]+m[8]*m[1]*m[15]-m[8]*m[3]*m[13]-m[12]*m[1]*m[11]+m[12]*m[3]*m[9];
 v[13]=m[0]*m[9]*m[14]-m[0]*m[10]*m[13]-m[8]*m[1]*m[14]+m[8]*m[2]*m[13]+m[12]*m[1]*m[10]-m[12]*m[2]*m[9];
 v[2]=m[1]*m[6]*m[15]-m[1]*m[7]*m[14]-m[5]*m[2]*m[15]+m[5]*m[3]*m[14]+m[13]*m[2]*m[7]-m[13]*m[3]*m[6];
 v[6]=-m[0]*m[6]*m[15]+m[0]*m[7]*m[14]+m[4]*m[2]*m[15]-m[4]*m[3]*m[14]-m[12]*m[2]*m[7]+m[12]*m[3]*m[6];
 v[10]=m[0]*m[5]*m[15]-m[0]*m[7]*m[13]-m[4]*m[1]*m[15]+m[4]*m[3]*m[13]+m[12]*m[1]*m[7]-m[12]*m[3]*m[5];
 v[14]=-m[0]*m[5]*m[14]+m[0]*m[6]*m[13]+m[4]*m[1]*m[14]-m[4]*m[2]*m[13]-m[12]*m[1]*m[6]+m[12]*m[2]*m[5];
 v[3]=-m[1]*m[6]*m[11]+m[1]*m[7]*m[10]+m[5]*m[2]*m[11]-m[5]*m[3]*m[10]-m[9]*m[2]*m[7]+m[9]*m[3]*m[6];
 v[7]=m[0]*m[6]*m[11]-m[0]*m[7]*m[10]-m[4]*m[2]*m[11]+m[4]*m[3]*m[10]+m[8]*m[2]*m[7]-m[8]*m[3]*m[6];
 v[11]=-m[0]*m[5]*m[11]+m[0]*m[7]*m[9]+m[4]*m[1]*m[11]-m[4]*m[3]*m[9]-m[8]*m[1]*m[7]+m[8]*m[3]*m[5];
 v[15]=m[0]*m[5]*m[10]-m[0]*m[6]*m[9]-m[4]*m[1]*m[10]+m[4]*m[2]*m[9]+m[8]*m[1]*m[6]-m[8]*m[2]*m[5];
 float det=m[0]*v[0]+m[1]*v[4]+m[2]*v[8]+m[3]*v[12];det=abs(det)<1e-12f?0:1/det;
 for(int i=0;i<16;i++)o[i]=v[i]*det;}
void clipOf(V p,float c[4]){for(int w=0;w<4;w++)c[w]=VP[w]*p.x+VP[4+w]*p.y+VP[8+w]*p.z+VP[12+w];}
void buildView(V eye,V look,float fov,float aspect){
 V f=look.unit(),side=cross(Z,f).unit(),up=cross(f,side);
 auto d=[](V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;};
 float view[16]={side.x,up.x,-f.x,0, side.y,up.y,-f.y,0, side.z,up.z,-f.z,0, -d(side,eye),-d(up,eye),d(f,eye),1};
 float nr=.05f,fr=240,t=1/tanf(fov*pi/360);
 float proj[16]={t/aspect,0,0,0, 0,t,0,0, 0,0,(fr+nr)/(nr-fr),-1, 0,0,2*fr*nr/(nr-fr),0};
 mulMat(proj,view,VP);invMat(VP,IVP);eyePos=eye;eyeDir=f;projScale=t;}
void axes(bool active){
 float t=active?(heading+edgeTurn+(!classic&&lens.parallax?glide.x*4.4f*lens.amount:0))*pi/180:0;
 cs=cosf(t);sn=sinf(t);
 slope=active&&elevation!=defaultTilt?1/tanf(elevation*pi/180):.82f;
 if(active&&!classic&&lens.parallax&&glide.y!=0)slope=1/tanf(clamp(elevation+glide.y*2.6f*lens.amount,25.f,88.f)*pi/180);
 scaleY=slope==.82f?.774f:1/sqrtf(1+slope*slope);
}
V localXY(V v){return {cs*v.x+sn*v.y,-sn*v.x+cs*v.y,v.z};}
V worldXY(V v){return {cs*v.x-sn*v.y,sn*v.x+cs*v.y,v.z};}
V projectXY(V v){V p=localXY(v);return {p.x,p.y-slope*p.z};}
V cam;float cw=20,ch=14,clockT=0,beat=0;bool fx=true,overview=false;
float eyeDepth(V p){return ((p.y-cam.y)*slope+p.z)*scaleY;}
V screenPoint(V v){if(fpsView){float c[4];clipOf(v,c);if(c[3]<.05f)return {1e4f,1e4f};return {c[0]/c[3]*cw,-c[1]/c[3]*ch};}
 V p=localXY(v);float w=max(.03f,1-invDist*eyeDepth(p));return {(p.x-cam.x)/w,(p.y-slope*p.z-cam.y)/w};}
V planePoint(float x,float y,float z){
 if(fpsView){float a[4],b[4],nx=x/cw,ny=-y/ch;
 for(int w=0;w<4;w++){a[w]=IVP[w]*nx+IVP[4+w]*ny-IVP[8+w]+IVP[12+w];b[w]=IVP[w]*nx+IVP[4+w]*ny+IVP[8+w]+IVP[12+w];}
 V n0={a[0]/a[3],a[1]/a[3],a[2]/a[3]},f0={b[0]/b[3],b[1]/b[3],b[2]/b[3]};
 float t=abs(n0.z-f0.z)<1e-5f?60.f:(n0.z-z)/(n0.z-f0.z);if(t<0)t=60;return n0+(f0-n0)*min(t,1.f);}
 float w=(1-invDist*scaleY*z*(1+slope*slope))/max(.02f,1+invDist*scaleY*slope*y);
 return worldXY({cam.x+x*w,cam.y+y*w+slope*z,z});}
const int cyan=0x46fff2,pink=0xff2475,gold=0xffbd54,ink=0x151425,steel=0x9295ae,ivory=0xfff3d9;
#define API_LIST(A) \
A(PFNGLCREATESHADERPROC,CreateShader) A(PFNGLSHADERSOURCEPROC,ShaderSource) A(PFNGLCOMPILESHADERPROC,CompileShader) \
A(PFNGLGETSHADERIVPROC,GetShaderiv) A(PFNGLGETSHADERINFOLOGPROC,GetShaderInfoLog) A(PFNGLCREATEPROGRAMPROC,CreateProgram) \
A(PFNGLATTACHSHADERPROC,AttachShader) A(PFNGLLINKPROGRAMPROC,LinkProgram) A(PFNGLGETPROGRAMIVPROC,GetProgramiv) \
A(PFNGLUSEPROGRAMPROC,UseProgram) A(PFNGLGETUNIFORMLOCATIONPROC,GetUniformLocation) A(PFNGLUNIFORM4FPROC,Uniform4f) \
A(PFNGLGENBUFFERSPROC,GenBuffers) A(PFNGLBINDBUFFERPROC,BindBuffer) A(PFNGLBUFFERDATAPROC,BufferData) \
A(PFNGLENABLEVERTEXATTRIBARRAYPROC,EnableVertexAttribArray) A(PFNGLDISABLEVERTEXATTRIBARRAYPROC,DisableVertexAttribArray) A(PFNGLVERTEXATTRIBPOINTERPROC,VertexAttribPointer) \
A(PFNGLDRAWELEMENTSINSTANCEDBASEVERTEXPROC,DrawElementsInstancedBaseVertex) A(PFNGLGENERATEMIPMAPPROC,GenerateMipmap) A(PFNGLTEXIMAGE3DPROC,TexImage3D) A(PFNGLVERTEXATTRIBDIVISORPROC,VertexAttribDivisor) A(PFNGLDRAWARRAYSINSTANCEDPROC,DrawArraysInstanced) \
A(PFNGLACTIVETEXTUREPROC,ActiveTexture) A(PFNGLUNIFORM1IPROC,Uniform1i) A(PFNGLUNIFORMMATRIX4FVPROC,UniformMatrix4fv) A(PFNGLGENFRAMEBUFFERSPROC,GenFramebuffers) A(PFNGLBINDFRAMEBUFFERPROC,BindFramebuffer) A(PFNGLFRAMEBUFFERTEXTURE2DPROC,FramebufferTexture2D) A(PFNGLCHECKFRAMEBUFFERSTATUSPROC,CheckFramebufferStatus) A(PFNGLGENVERTEXARRAYSPROC,GenVertexArrays) A(PFNGLBINDVERTEXARRAYPROC,BindVertexArray)
#define DECL(t,n) t n;
API_LIST(DECL)
GLuint shader(GLenum type,const char* src){
 GLuint s=CreateShader(type);ShaderSource(s,1,&src,0);CompileShader(s);GLint ok;GetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){char err[4096]={};GetShaderInfoLog(s,4095,0,err);throw string(err);}return s;
}
GLuint program(const char* v,const char* f){
 GLuint p=CreateProgram();AttachShader(p,shader(GL_VERTEX_SHADER,v));AttachShader(p,shader(GL_FRAGMENT_SHADER,f));LinkProgram(p);GLint ok;GetProgramiv(p,GL_LINK_STATUS,&ok);if(!ok)throw string("Shader link error");return p;}
GLuint floorP,modelP,vao,ib;
struct Inst{V o,a,b,c,rgb;float kind;V fit{};float blend=0,hit=0;};
float animFrac=0,instHit=0;
bool couture=true,showroom=false;
int pickLook=10;float turn=0;int galCat=0,galPick=0;float galZoom=1;V weaponLo[6],weaponHi[6];
constexpr int meshes=256;
// Weapon models: each colour part of each weapon is one mesh (index >= 11).
struct WeaponPart{int k;V color;float kind=0;};
// 0.40: real textures of weapons (guns.dat) and people (skins.dat), JPEG blobs decoded by WIC into one array on unit 10.
vector<string> skinJpeg;int gunLayers=0;GLuint skinUVTex=0;int skinBase[6+3*6];
struct PropPart{int k,layer;bool shiny;V tint;};struct Prop{string name;vector<PropPart> parts;V lo{1e9f,1e9f,1e9f},hi{-1e9f,-1e9f,-1e9f};};vector<Prop> props;vector<float> uvCPU;bool propsOk=false;vector<WeaponPart> weaponParts[6];bool weaponModels=false;
float gunScale=2,gunDrop=.08f,gunDropOf[6]={.08f,.08f,.035f,.08f,.08f,.065f};
const float weaponLen[6]={.42f,1.f,1.f,1.05f,.86f,.86f},weaponGrip[6]={.2f,.3f,.24f,.3f,.3f,.3f},weaponLift[6]={.0f,.08f,.02f,.06f,.06f,.06f};
bool depthStyle=true;vector<Inst> core;vector<Inst> group[meshes];int first[meshes],num[meshes];
vector<V> meshCPU;
// Shadow depth and screen-space ambient occlusion. GL 3.3 compatibility.
int lights=3,previousLights=3;
bool crowdStop=false,freezeScene=false,softHigh=false;
constexpr int shadowSize=1536;
GLuint secondDepth,secondFBO;
GLuint depthProgram,aoProgram,shadowFBO,lightDepth,viewDepth;
int depthW=0,depthH=0;
float lampX,lampY,focusX,focusY,coverage;
const string shadowCode=R"(
uniform sampler2DShadow depthMap,fillDepth;
uniform vec4 sun,origin;
float sampleLight(sampler2DShadow mapTex,vec2 lamp,vec3 pos,float bias){
 if(origin.w<.5)return 1.;
 float w=1.-pos.z/64.;
 if(w<.18)return 1.;
 vec2 st=(pos.xy-origin.xy-pos.z*lamp)/(2.*origin.z*w)+.5;
 vec2 edge=abs(st-.5);
 if(max(edge.x,edge.y)>.497)return 1.;
 float z=.5-(pos.z-bias)/(180.*w);
 float penumbra=clamp(1.1/origin.z,.035,.095);
 float radius=penumbra/(2.*origin.z);
 float sum=0.;
 if(sun.z>.5){
 for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++){
 float weight=float((2-abs(i))*(2-abs(j)));
 sum+=weight*texture(mapTex,vec3(st+vec2(i,j)*radius,z));}
 sum*=.0625;
 }else{
 vec2 h=vec2(.65,.28)*radius,k=vec2(-h.y,h.x);
 sum=.25*(texture(mapTex,vec3(st+h,z))+texture(mapTex,vec3(st-h,z))+
 texture(mapTex,vec3(st+k,z))+texture(mapTex,vec3(st-k,z)));
 }
 return sum;
}
float castShadow(vec3 pos,float bias){
 if(origin.w<.5)return 1.;
 float key=sampleLight(depthMap,sun.xy,pos,bias);
 if(sun.z<.5)return key;
 vec2 other=vec2(-.78*sin(sun.w*.39+1.2),.53+.28*cos(sun.w*.6));
 return mix(key,sampleLight(fillDepth,other,pos,bias),.34);
}
uniform sampler2D djMap;uniform vec4 dj;
float djOcclusion(vec3 w){
 if(dj.w<.5)return 0.;
 vec3 q=w-dj.xyz;
 vec2 uv=(q.xy-vec2(-.46,-.86)*q.z)/8.+.5;
 if(q.z>2.6||q.z< -4.5||any(greaterThan(abs(uv-.5),vec2(.475))))return 0.;
 float oc=0.;
 for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++){
 float h=(.5-texture(djMap,uv+vec2(i,j)/192.).r)*10.;
 oc+=smoothstep(.015,.12,h-q.z)*float((2-abs(i))*(2-abs(j)));}
 float contact=.74*(1.-smoothstep(.07,.72,length(q.xy-vec2(.04,.08))))*(1.-smoothstep(.22,1.15,abs(q.z)));
 return max(contact,oc/16.*smoothstep(-4.5,-.6,q.z));
}
float cone(vec3 p){
 vec2 q=p.xy-vec2(10.*sin(sun.w*.43),7.*cos(sun.w*.57));
 return 1.-smoothstep(9.,31.,length(q));
}
)";

const string setCode=R"(
uniform vec4 setL,setM,muz;
float setSeg(vec2 p,vec2 a,vec2 b){vec2 pa=p-a,ba=b-a;float h=clamp(dot(pa,ba)/dot(ba,ba),0.,1.);return length(pa-ba*h);}
float setDigit(vec2 p,int n){int m=n==0?63:n==1?6:n==2?91:n==3?79:n==4?102:n==5?109:n==6?125:n==7?7:n==8?127:111;float d=1e3;
 if((m&1)!=0)d=min(d,setSeg(p,vec2(0,2),vec2(1,2)));if((m&2)!=0)d=min(d,setSeg(p,vec2(1,2),vec2(1,1)));if((m&4)!=0)d=min(d,setSeg(p,vec2(1,1),vec2(1,0)));
 if((m&8)!=0)d=min(d,setSeg(p,vec2(0,0),vec2(1,0)));if((m&16)!=0)d=min(d,setSeg(p,vec2(0,0),vec2(0,1)));if((m&32)!=0)d=min(d,setSeg(p,vec2(0,1),vec2(0,2)));
 if((m&64)!=0)d=min(d,setSeg(p,vec2(0,1),vec2(1,1)));return d;}
float setHash(vec2 i){return fract(sin(dot(i,vec2(127.1,311.7)))*43758.5);}
float setNoise(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);
 return mix(mix(setHash(i),setHash(i+vec2(1,0)),f.x),mix(setHash(i+vec2(0,1)),setHash(i+vec2(1,1)),f.x),f.y);}
// setL: darkness, countdown number (<0 none), ring phase, white flash. setM: smoke, spot radius, ring strength, time.
vec3 setLight(vec3 c,vec3 w,bool flr){
 // Muzzle flash: a warm point light at the barrel lights everybody close by, also in the dark.
 vec3 mz=vec3(0.);if(muz.w>0.){float d=length(w-muz.xyz);mz=c*muz.w*vec3(1.,.72,.38)*2.2/(1.+d*d*.3);}
 if(setL.x<=0.&&setL.y<0.&&setL.w<=0.&&setM.x<=0.)return c+mz;
 float r=length(w.xy),spot=1.-smoothstep(setM.y,setM.y+2.5,r),ring=0.;
 for(int i=0;i<3;i++){float R=40.*(1.-fract(setL.z+float(i)/3.)),b=(r-R)/1.4;ring+=exp(-b*b)*smoothstep(0.,5.,R-setM.y*.5);}
 ring*=setM.z;
 float low=flr?1.:1.-smoothstep(.2,2.4,w.z);
 vec3 o=mix(c,c*(.035+1.25*spot+.9*ring*(.4+.6*low))+ring*low*vec3(.95,.2,.62)*.18,setL.x);
 if(setL.y>=0.){int n=int(setL.y+.5);vec2 q=vec2(w.x,-w.y)/1.6+vec2(0.,1.);float d;
  if(n>=10)d=min(setDigit(q+vec2(1.45,0.),n/10),setDigit(q-vec2(.45,0.),n-n/10*10));else d=setDigit(q+vec2(.5,0.),n);
  o+=vec3(1.,.22,.5)*(exp(-d*d*80.)*1.6+exp(-d*d*6.)*.35)*(.6+.4*setL.x);}
 if(setM.x>0.){float t=setM.w,nz=setNoise(w.xy*.22+vec2(t*.13,-t*.07))*.6+setNoise(w.xy*.6-vec2(t*.21,t*.05))*.4;
  float f=setM.x*(flr?1.:1.-.7*smoothstep(0.,2.8,w.z))*(.15+1.25*nz*nz);
  o=mix(o,vec3(.40,.35,.50)*(.45+1.1*spot+.6*ring),clamp(f,0.,.8));}
 return o+mz+setL.w*vec3(1.,.97,.92);}
)";
void initShadow(){
 depthProgram=program(R"(#version 330
 layout(location=0)in vec3 pos;
 layout(location=8)in vec3 rest;layout(location=9)in vec3 fit;
 layout(location=2)in vec3 o;layout(location=3)in vec3 a;
 layout(location=4)in vec3 b;layout(location=5)in vec3 c;
 uniform vec4 sun,origin;layout(location=6)in vec4 tint;
uniform sampler2D bones;
mat3x4 joint(int i,int row){
 int k=i*3;
 return mat3x4(texelFetch(bones,ivec2(k,row),0),texelFetch(bones,ivec2(k+1,row),0),texelFetch(bones,ivec2(k+2,row),0));
}
mat3x4 skinPose(vec3 q,float code){
 int row=int(-code-1000.0);
 float x=abs(q.y),h=q.z;int j=q.y>0.?1:0;
 bool female=b.x>.5;
 int l=0,r=0;float w=0.;
 if(h<1.05){
 float knee=female?.53:.519;
 if(h<.73){l=8+j;r=6+j;w=smoothstep(knee-.085,knee+.085,h);}
 else {l=6+j;r=0;w=smoothstep(.84,1.015,h);}
 }else if(x>(female?.12:.151)&&h>1.29&&h<1.57){
 float elbow=female?.414:.472;
 if(x<.32){r=2+j;w=smoothstep(female?.119:.15,female?.218:.27,x);}
 else {l=2+j;r=4+j;w=smoothstep(elbow-.065,elbow+.065,x);}
 }else {r=1;w=smoothstep(female?1.43:1.47,female?1.53:1.58,h);}
 mat3x4 m=joint(l,row);
 if(w>0.)m=m*(1.-w)+joint(r,row)*w;
 return m;
}
 void main(){
 vec3 p=o+mat3(a,b,c)*pos;p.z+=(rest.x>0.?fit.y:fit.x)*(1.-smoothstep(1900.,8600.,rest.y));
 if(tint.w<=-1000.)p=vec4(pos*.0001,1.)*skinPose(pos*.0001,tint.w);
 gl_Position=vec4((p.xy-origin.xy-p.z*sun.xy)/origin.z,-p.z/90.,1.-p.z/64.);
 })",R"(#version 330
 void main(){})");
 aoProgram=program(R"(#version 330
 out vec2 uv;
 void main(){vec2 v=vec2(gl_VertexID==1?3:-1,gl_VertexID==2?3:-1);uv=v*.5+.5;gl_Position=vec4(v,0,1);})",
 R"(#version 330
 uniform sampler2D imageDepth;
 uniform vec4 lensA,lensB;uniform vec4 orbit;uniform vec4 view,params;
 in vec2 uv;out vec4 result;
 // Depth along the eye axis in world units, with an analytic floor at z=0.
 float at(vec2 q){
 float d=texture(imageDepth,q).r;
 float floorY=(q.y*2.-1.)*view.w;
 float z=(d>.99999?orbit.z*orbit.w*floorY:(.5-d)*600.);
 return z/max(.03,1.+lensA.x*z);
 }
 void main(){
 vec2 pixel=params.xy; float size=params.z;
 float z=at(uv);
 vec2 plus=vec2(at(uv+vec2(pixel.x,0)),at(uv+vec2(0,pixel.y)))-z;
 vec2 minus=z-vec2(at(uv-vec2(pixel.x,0)),at(uv-vec2(0,pixel.y)));
 vec2 slope=mix(plus,minus,lessThan(abs(minus),abs(plus)))/size;
 vec3 norm=normalize(vec3(-clamp(slope,vec2(-4),vec2(4)),1.));
 float acc=0.;
 int count=params.w>.5?16:10;
 const mat2 spiral=mat2(-.737369,.67549,-.67549,-.737369);
 vec2 t=vec2(.93,.36756);
 for(int i=0;i<16;i++){
 if(i>=count)break;
 float fraction=(float(i)+.75)/float(count);
 float radius=max(1.5,.69*fraction*fraction/size);
 vec2 delta=round(t*radius);t=spiral*t;
 float dz=at(uv+delta*pixel)-z;
 vec3 rel=vec3(delta*size,dz);
 float d=length(rel);
 float nearWeight=1.-smoothstep(.15,1.12,d);
 acc+=max(0.,dot(norm,rel)/max(.001,d)-.095)*nearWeight;
 }
 float shade=clamp(2.3*acc/float(count),0.,.52);
 result=vec4(0.,0.,.014,shade);
 })");
 for(int pass=0;pass<2;pass++){
 glGenTextures(1,&lightDepth);glBindTexture(GL_TEXTURE_2D,lightDepth);
 glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,shadowSize,shadowSize,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
 for(auto key:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,key,GL_LINEAR);
 for(auto key:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,key,GL_CLAMP_TO_EDGE);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
 GenFramebuffers(1,&shadowFBO);BindFramebuffer(GL_FRAMEBUFFER,shadowFBO);
 FramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,lightDepth,0);
 glDrawBuffer(GL_NONE);glReadBuffer(GL_NONE);
 if(CheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw string("Shadow framebuffer unavailable");
 BindFramebuffer(GL_FRAMEBUFFER,0);
 if(pass==0){secondDepth=lightDepth;secondFBO=shadowFBO;}}
 glGenTextures(1,&viewDepth);glBindTexture(GL_TEXTURE_2D,viewDepth);
 for(auto key:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,key,GL_NEAREST);
 for(auto key:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,key,GL_CLAMP_TO_EDGE);
 glBindTexture(GL_TEXTURE_2D,0);
}
void lampUniforms(GLuint p){Uniform1i(GetUniformLocation(p,"bones"),3);
 if(p!=depthProgram)Uniform1i(GetUniformLocation(p,"fillDepth"),1);
 Uniform4f(GetUniformLocation(p,"sun"),lampX,lampY,softHigh?1:0,clockT);
 Uniform4f(GetUniformLocation(p,"origin"),focusX,focusY,coverage,(lights&1)?1:0);
}
GLuint plate;
bool quartet=true,metalFloor=true;
int clip=1,detailed=0;
constexpr int BASEF=236,CLIMBF=236,SLIDEF=272,CRAWLF=288,TRIPF=318,SLIPF=348,STANDF=376,FRAMES=412;
constexpr float TRIPT=2.6f;bool farLOD=true;
struct Dancer{GLuint va,vb=0;int nv,ni;vector<Inst> poses[FRAMES];V anchors[FRAMES][15];V shoes[FRAMES][2];} dancers[6+3*6];
// Bodies 0/1 are Brian and Megan (club.dat). Bodies 2.. come from people.dat: near, crowd, far mesh each.
int extraBodies=0,bodySex[8]={0,1};
Dancer& meshOf(int body,int lod){return body<2?dancers[body+2*lod]:dancers[6+3*(body-2)+lod];}
int bodyOf(int look){
 // Boss, Prisoner, Granny, Jackie, Girlscout, Ortiz are bodies 2..7 (people.dat). The DJ and staff stay Brian/Megan.
 // 0.38: body 2 is the hero The Boss; enemies Prisoner, Ortiz (male) and Granny, Jackie, Girlscout (female).
 static const int want[12]={3,4,7,3,5,6,7,3,4,7,2,0};
 int sex=look==1||look==4||look==5||look==8,b=want[look<0||look>11?0:look];
 return b>=2&&b-2<extraBodies&&bodySex[b]==sex?b:sex;}
void uploadMesh(Dancer& d,const vector<unsigned short>& ix,const vector<short>& data,bool shoes){
 if(shoes)for(int f=0;f<FRAMES;f++)for(int side=0;side<2;side++){
 float bottom=1e3;V sum{};int count=0;
 for(int pass=0;pass<2;pass++)for(int i=0;i<d.nv;i++){
 auto pt=&data[(size_t(f)*d.nv+i)*10];
 if(pt[8]>2000||int(pt[7]>0)!=side)continue;
 float z=pt[2]*.0001f;
 if(!pass)bottom=min(bottom,z);
 else if(z<bottom+.038f){sum+=V{pt[0]*.0001f,pt[1]*.0001f,0};count++;}}
 V q=count?sum*(1.f/count):d.anchors[f][13+side];q.z=count?bottom:0;d.shoes[f][side]=q;}
 GenVertexArrays(1,&d.va);BindVertexArray(d.va);
 GLuint vb,eb;GenBuffers(1,&eb);BindBuffer(GL_ELEMENT_ARRAY_BUFFER,eb);
 BufferData(GL_ELEMENT_ARRAY_BUFFER,ix.size()*2,ix.data(),GL_STATIC_DRAW);
 GenBuffers(1,&vb);BindBuffer(GL_ARRAY_BUFFER,vb);BufferData(GL_ARRAY_BUFFER,data.size()*2,data.data(),GL_STATIC_DRAW);d.vb=vb;
 for(int i:{0,1,7}){EnableVertexAttribArray(i);VertexAttribPointer(i,i==7?1:3,GL_SHORT,false,20,(void*)(size_t)(i==7?12:i*6));}
 EnableVertexAttribArray(8);VertexAttribPointer(8,3,GL_SHORT,false,20,(void*)14);
 BindBuffer(GL_ARRAY_BUFFER,ib);
 EnableVertexAttribArray(9);VertexAttribPointer(9,3,GL_FLOAT,false,sizeof(Inst),(void*)64);VertexAttribDivisor(9,1);EnableVertexAttribArray(13);VertexAttribPointer(13,2,GL_FLOAT,false,sizeof(Inst),(void*)76);VertexAttribDivisor(13,1);
 for(int i=2;i<=6;i++){EnableVertexAttribArray(i);VertexAttribPointer(i,i==6?4:3,GL_FLOAT,false,sizeof(Inst),(void*)(size_t)((i-2)*12));VertexAttribDivisor(i,1);}}
// The DJ alone has one streamed pose. All crowd meshes stay immutable.
GLuint djVA,djVB; vector<short> neutral,posed,jog;vector<Inst> djDraw;int heroDancer=0;bool bossHero=false;// 0.38: the hero is body 2 of people.dat (The Boss)
GLuint boneTex;vector<float> boneRows;
// 0.40: JPEG -> RGBA 2048x2048 through Windows Imaging Component (no extra libraries).
bool decodeJPEG(const string& blob,int size,vector<unsigned char>& out){
 static IWICImagingFactory* wic=nullptr;
 if(!wic){CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&wic))))return false;}
 IWICStream* st=nullptr;IWICBitmapDecoder* dec=nullptr;IWICBitmapFrameDecode* fr=nullptr;IWICBitmapScaler* sc=nullptr;IWICFormatConverter* cv=nullptr;bool ok=false;
 if(SUCCEEDED(wic->CreateStream(&st))&&SUCCEEDED(st->InitializeFromMemory((BYTE*)blob.data(),DWORD(blob.size())))&&
    SUCCEEDED(wic->CreateDecoderFromStream(st,nullptr,WICDecodeMetadataCacheOnDemand,&dec))&&SUCCEEDED(dec->GetFrame(0,&fr))&&
    SUCCEEDED(wic->CreateBitmapScaler(&sc))&&SUCCEEDED(sc->Initialize(fr,size,size,WICBitmapInterpolationModeFant))&&
    SUCCEEDED(wic->CreateFormatConverter(&cv))&&SUCCEEDED(cv->Initialize(sc,GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom))){
  out.resize(size_t(size)*size*4);ok=SUCCEEDED(cv->CopyPixels(nullptr,size*4,UINT(out.size()),out.data()));}
 for(IUnknown* u:{(IUnknown*)cv,(IUnknown*)sc,(IUnknown*)fr,(IUnknown*)dec,(IUnknown*)st})if(u)u->Release();
 return ok;}
// skins.dat: per-vertex texture coordinates of the people (near + crowd meshes) and their JPEG textures.
void loadSkins(){
 fill(begin(skinBase),end(skinBase),-1);
 vector<float> table;int skinLayers=0;
 wchar_t path[2048];GetModuleFileNameW(nullptr,path,2048);wstring dir(path);dir.resize(dir.find_last_of(wchar_t(92))+1);
 if(FILE* q=_wfopen((dir+L"skins.dat").c_str(),L"rb")){char mg[4];int nt=0;bool ok=fread(mg,1,4,q)==4&&!memcmp(mg,"SKN1",4)&&fread(&nt,4,1,q)==1&&nt>=0&&nt<40;
  for(int i=0;i<nt&&ok;i++){int n=0;ok=fread(&n,4,1,q)==1&&n>0&&n<(32<<20);if(!ok)break;string b(n,0);ok=fread(&b[0],1,n,q)==size_t(n);if(ok)skinJpeg.push_back(b);}
  if(ok)skinLayers=nt;
  int nb=0;ok=ok&&fread(&nb,4,1,q)==1&&nb>0&&nb<=6;
  for(int b=0;b<nb&&ok;b++)for(int lod=0;lod<2&&ok;lod++){int nv=0;ok=fread(&nv,4,1,q)==1&&nv>0&&nv<32000;if(!ok)break;
   vector<float> t(size_t(nv)*3);ok=fread(t.data(),4,t.size(),q)==t.size();if(!ok)break;
   int di=6+3*b+lod;if(b>=extraBodies||dancers[di].nv!=nv)continue;   // the mesh in people.dat must match
   skinBase[di]=int(table.size()/4);
   for(int v=0;v<nv;v++){table.push_back(t[v*3]);table.push_back(1-t[v*3+1]);table.push_back(t[v*3+2]>=0?t[v*3+2]+gunLayers:-1.f);table.push_back(0);}}
  fclose(q);if(!ok){fill(begin(skinBase),end(skinBase),-1);table.clear();skinJpeg.resize(gunLayers);}}
 if(!table.empty()){int rows=int((table.size()/4+4095)/4096);table.resize(size_t(rows)*4096*4,-1.f);
  glGenTextures(1,&skinUVTex);ActiveTexture(GL_TEXTURE11);glBindTexture(GL_TEXTURE_2D,skinUVTex);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,4096,rows,0,GL_RGBA,GL_FLOAT,table.data());
  for(auto k:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,k,GL_NEAREST);}
 // One sRGB DXT1 texture array: weapon layers first, then people.
 const int S=2048;int nl=int(skinJpeg.size());
 if(nl){vector<unsigned char> all(size_t(nl)*S*S*4),px;
  for(int i=0;i<nl;i++){if(decodeJPEG(skinJpeg[i],S,px))memcpy(&all[size_t(i)*S*S*4],px.data(),px.size());else memset(&all[size_t(i)*S*S*4],128,size_t(S)*S*4);}
  GLuint tex;glGenTextures(1,&tex);ActiveTexture(GL_TEXTURE10);glBindTexture(GL_TEXTURE_2D_ARRAY,tex);glPixelStorei(GL_UNPACK_ALIGNMENT,1);
  TexImage3D(GL_TEXTURE_2D_ARRAY,0,0x8C4C/*COMPRESSED_SRGB_S3TC_DXT1*/,S,S,nl,0,GL_RGBA,GL_UNSIGNED_BYTE,all.data());
  if(glGetError()){TexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_SRGB8_ALPHA8,S,S,nl,0,GL_RGBA,GL_UNSIGNED_BYTE,all.data());}
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameterf(GL_TEXTURE_2D_ARRAY,0x84FE,8.f);GenerateMipmap(GL_TEXTURE_2D_ARRAY);}
 ActiveTexture(GL_TEXTURE0);skinJpeg.clear();skinJpeg.shrink_to_fit();
}
void loadClub(){
 wchar_t file[MAX_PATH];GetModuleFileNameW(nullptr,file,MAX_PATH);
 wstring dir=wstring(file).substr(0,wstring(file).find_last_of(L"\\")+1);
 auto openFile=[&](const wchar_t* name){return _wfopen((dir+name).c_str(),L"rb");};
 FILE* f=openFile(L"club.dat");if(!f)throw string("Missing club.dat");
 auto read=[&](void* p,size_t n){if(fread(p,1,n,f)!=n)throw string("Incomplete club data");};
 for(int dn=0;dn<4;dn++){auto& d=dancers[dn];
 read(&d.nv,4);read(&d.ni,4);
 if(d.nv<1||d.nv>32000||d.ni<1||d.ni>150000)throw string("Bad mesh");
 vector<unsigned short> ix(d.ni);read(ix.data(),ix.size()*2);
 vector<short> data(BASEF*d.nv*10);read(data.data(),data.size()*2);read(d.anchors,BASEF*15*sizeof(V));
 {// Climb and slide frames for the crowd meshes. Without moves.dat they reuse crouch and roll.
 int k=int(&d-dancers);data.resize(size_t(FRAMES)*d.nv*10);bool ok=false;
 if(k>=2){FILE* m=openFile(L"moves.dat");
 if(m){int nv=0,n=0;long skip=0;
 for(int s=0;s<=k-2&&!ok;s++){fseek(m,skip,SEEK_SET);
 if(fread(&nv,4,1,m)!=1||fread(&n,4,1,m)!=1)break;
 if(s<k-2){skip+=8+long(n)*nv*20+long(n)*15*12;continue;}
 ok=nv==d.nv&&n==FRAMES-BASEF&&fread(&data[size_t(BASEF)*d.nv*10],2,size_t(n)*nv*10,m)==size_t(n)*nv*10&&fread(d.anchors[BASEF],12*15,n,m)==size_t(n);}
 fclose(m);}}
 if(!ok)for(int i=BASEF;i<FRAMES;i++){int src=i>=SLIDEF&&i<CRAWLF?200+(i-SLIDEF)*2:168+(i-BASEF)%32;
 copy_n(&data[size_t(src)*d.nv*10],d.nv*10,&data[size_t(i)*d.nv*10]);memcpy(d.anchors[i],d.anchors[src],sizeof(d.anchors[i]));}}
 // Average the lowest sole vertices per side in each baked animation.
 for(int f=0;f<FRAMES;f++)for(int side=0;side<2;side++){
 float bottom=1e3;V sum{};int count=0;
 for(int pass=0;pass<2;pass++)for(int i=0;i<d.nv;i++){
 auto pt=&data[(f*d.nv+i)*10];
 if(pt[8]>2000||int(pt[7]>0)!=side)continue;
 float z=pt[2]*.0001f;
 if(!pass)bottom=min(bottom,z);
 else if(z<bottom+.038f){sum+=V{pt[0]*.0001f,pt[1]*.0001f,0};count++;}}
 V q=count?sum*(1.f/count):d.anchors[f][13+side];q.z=count?bottom:0;d.shoes[f][side]=q;}
 GenVertexArrays(1,&d.va);BindVertexArray(d.va);
 GLuint vb,eb;GenBuffers(1,&eb);BindBuffer(GL_ELEMENT_ARRAY_BUFFER,eb);
 BufferData(GL_ELEMENT_ARRAY_BUFFER,ix.size()*2,ix.data(),GL_STATIC_DRAW);
 GenBuffers(1,&vb);BindBuffer(GL_ARRAY_BUFFER,vb);BufferData(GL_ARRAY_BUFFER,data.size()*2,data.data(),GL_STATIC_DRAW);d.vb=vb;
 for(int i:{0,1,7}){EnableVertexAttribArray(i);VertexAttribPointer(i,i==7?1:3,GL_SHORT,false,20,(void*)(size_t)(i==7?12:i*6));}
 EnableVertexAttribArray(8);VertexAttribPointer(8,3,GL_SHORT,false,20,(void*)14);
 BindBuffer(GL_ARRAY_BUFFER,ib);
 EnableVertexAttribArray(9);VertexAttribPointer(9,3,GL_FLOAT,false,sizeof(Inst),(void*)64);VertexAttribDivisor(9,1);EnableVertexAttribArray(13);VertexAttribPointer(13,2,GL_FLOAT,false,sizeof(Inst),(void*)76);VertexAttribDivisor(13,1);
 for(int i=2;i<=6;i++){EnableVertexAttribArray(i);VertexAttribPointer(i,i==6?4:3,GL_FLOAT,false,sizeof(Inst),(void*)(size_t)((i-2)*12));VertexAttribDivisor(i,1);}
 if(&d==dancers){
 neutral.assign(data.begin()+139*d.nv*10,data.begin()+140*d.nv*10);posed=neutral;jog.assign(data.begin()+140*d.nv*10,data.begin()+168*d.nv*10);
 GenVertexArrays(1,&djVA);BindVertexArray(djVA);BindBuffer(GL_ELEMENT_ARRAY_BUFFER,eb);
 GenBuffers(1,&djVB);BindBuffer(GL_ARRAY_BUFFER,djVB);
 BufferData(GL_ARRAY_BUFFER,posed.size()*2,posed.data(),GL_STREAM_DRAW);
 for(int i:{0,1,7}){EnableVertexAttribArray(i);VertexAttribPointer(i,i==7?1:3,GL_SHORT,false,20,(void*)(size_t)(i==7?12:i*6));}
 EnableVertexAttribArray(8);VertexAttribPointer(8,3,GL_SHORT,false,20,(void*)14);
 BindBuffer(GL_ARRAY_BUFFER,ib);
 EnableVertexAttribArray(9);VertexAttribPointer(9,3,GL_FLOAT,false,sizeof(Inst),(void*)64);VertexAttribDivisor(9,1);EnableVertexAttribArray(13);VertexAttribPointer(13,2,GL_FLOAT,false,sizeof(Inst),(void*)76);VertexAttribDivisor(13,1);
 for(int i=2;i<=6;i++){EnableVertexAttribArray(i);VertexAttribPointer(i,i==6?4:3,GL_FLOAT,false,sizeof(Inst),(void*)(size_t)((i-2)*12));VertexAttribDivisor(i,1);}
 }
 }
 fclose(f);
 {FILE* g=openFile(L"far.dat");
 for(int sex=0;sex<2;sex++){auto& d=dancers[4+sex];auto& low=dancers[2+sex];
 memcpy(d.anchors,low.anchors,sizeof(d.anchors));memcpy(d.shoes,low.shoes,sizeof(d.shoes));
 int nv=0,ni=0;vector<unsigned short> ix;vector<short> data;
 bool ok=g&&fread(&nv,4,1,g)==1&&fread(&ni,4,1,g)==1&&nv>0&&nv<32000&&ni>0&&ni<150000;
 if(ok){ix.resize(ni);data.resize(size_t(FRAMES)*nv*10);
 ok=fread(ix.data(),2,ni,g)==size_t(ni)&&fread(data.data(),2,data.size(),g)==data.size();}
 if(!ok){d.va=low.va;d.nv=low.nv;d.ni=low.ni;farLOD=false;continue;}
 d.nv=nv;d.ni=ni;GenVertexArrays(1,&d.va);BindVertexArray(d.va);
 GLuint vb,eb;GenBuffers(1,&eb);BindBuffer(GL_ELEMENT_ARRAY_BUFFER,eb);
 BufferData(GL_ELEMENT_ARRAY_BUFFER,ix.size()*2,ix.data(),GL_STATIC_DRAW);
 GenBuffers(1,&vb);BindBuffer(GL_ARRAY_BUFFER,vb);BufferData(GL_ARRAY_BUFFER,data.size()*2,data.data(),GL_STATIC_DRAW);d.vb=vb;
 for(int i:{0,1,7}){EnableVertexAttribArray(i);VertexAttribPointer(i,i==7?1:3,GL_SHORT,false,20,(void*)(size_t)(i==7?12:i*6));}
 EnableVertexAttribArray(8);VertexAttribPointer(8,3,GL_SHORT,false,20,(void*)14);
 BindBuffer(GL_ARRAY_BUFFER,ib);
 EnableVertexAttribArray(9);VertexAttribPointer(9,3,GL_FLOAT,false,sizeof(Inst),(void*)64);VertexAttribDivisor(9,1);EnableVertexAttribArray(13);VertexAttribPointer(13,2,GL_FLOAT,false,sizeof(Inst),(void*)76);VertexAttribDivisor(13,1);
 for(int i=2;i<=6;i++){EnableVertexAttribArray(i);VertexAttribPointer(i,i==6?4:3,GL_FLOAT,false,sizeof(Inst),(void*)(size_t)((i-2)*12));VertexAttribDivisor(i,1);}}
 if(g)fclose(g);}
 if(farLOD){FILE* q=openFile(L"people.dat");char tag[4];int cnt=0;
 if(q&&fread(tag,1,4,q)==4&&!memcmp(tag,"PPL1",4)&&fread(&cnt,4,1,q)==1)
 for(int b=0;b<cnt&&b<6;b++){int sex=0;bool ok=fread(&sex,4,1,q)==1;
 for(int lod=0;lod<3&&ok;lod++){auto& d=dancers[6+3*b+lod];int nv=0,ni=0;
 ok=fread(&nv,4,1,q)==1&&fread(&ni,4,1,q)==1&&nv>0&&nv<32000&&ni>0&&ni<150000;if(!ok)break;
 vector<unsigned short> ix(ni);vector<short> data(size_t(FRAMES)*nv*10);size_t base=lod==2?FRAMES:BASEF;
 ok=fread(ix.data(),2,ni,q)==size_t(ni)&&fread(data.data(),2,base*nv*10,q)==base*nv*10;
 if(ok&&lod<2)ok=fread(d.anchors,12*15,BASEF,q)==BASEF;
 if(ok&&lod==1){int nv2=0,n=0;ok=fread(&nv2,4,1,q)==1&&fread(&n,4,1,q)==1&&nv2==nv&&n==FRAMES-BASEF&&fread(&data[size_t(BASEF)*nv*10],2,size_t(n)*nv*10,q)==size_t(n)*nv*10&&fread(d.anchors[BASEF],12*15,n,q)==size_t(n);}
 if(!ok)break;
 if(lod==0)for(int i=BASEF;i<FRAMES;i++){int src=i>=SLIDEF&&i<CRAWLF?200+(i-SLIDEF)*2:168+(i-BASEF)%32;
 copy_n(&data[size_t(src)*nv*10],nv*10,&data[size_t(i)*nv*10]);memcpy(d.anchors[i],d.anchors[src],sizeof(d.anchors[i]));}
 if(lod==2){auto& low=dancers[6+3*b+1];memcpy(d.anchors,low.anchors,sizeof(d.anchors));memcpy(d.shoes,low.shoes,sizeof(d.shoes));}
 d.nv=nv;d.ni=ni;uploadMesh(d,ix,data,lod<2);
 if(b==0&&lod==0&&sex==0){
 // 0.38: the hero (aimed arms, jog) is The Boss from people.dat instead of Brian.
 heroDancer=6;neutral.assign(data.begin()+139*nv*10,data.begin()+140*nv*10);posed=neutral;jog.assign(data.begin()+140*nv*10,data.begin()+168*nv*10);
 GLuint heb;GenVertexArrays(1,&djVA);BindVertexArray(djVA);GenBuffers(1,&heb);BindBuffer(GL_ELEMENT_ARRAY_BUFFER,heb);
 BufferData(GL_ELEMENT_ARRAY_BUFFER,ix.size()*2,ix.data(),GL_STATIC_DRAW);
 GenBuffers(1,&djVB);BindBuffer(GL_ARRAY_BUFFER,djVB);BufferData(GL_ARRAY_BUFFER,posed.size()*2,posed.data(),GL_STREAM_DRAW);
 for(int i:{0,1,7}){EnableVertexAttribArray(i);VertexAttribPointer(i,i==7?1:3,GL_SHORT,false,20,(void*)(size_t)(i==7?12:i*6));}
 EnableVertexAttribArray(8);VertexAttribPointer(8,3,GL_SHORT,false,20,(void*)14);
 BindBuffer(GL_ARRAY_BUFFER,ib);
 EnableVertexAttribArray(9);VertexAttribPointer(9,3,GL_FLOAT,false,sizeof(Inst),(void*)64);VertexAttribDivisor(9,1);EnableVertexAttribArray(13);VertexAttribPointer(13,2,GL_FLOAT,false,sizeof(Inst),(void*)76);VertexAttribDivisor(13,1);
 for(int i=2;i<=6;i++){EnableVertexAttribArray(i);VertexAttribPointer(i,i==6?4:3,GL_FLOAT,false,sizeof(Inst),(void*)(size_t)((i-2)*12));VertexAttribDivisor(i,1);}}}
 if(!ok)break;bodySex[2+b]=sex;extraBodies=b+1;}
 if(q)fclose(q);}
 loadSkins();
 BindVertexArray(0);
 f=openFile(L"plate.bmp");if(!f)throw string("Missing plate.bmp");
 unsigned char header[54];read(header,54);unsigned int offset;memcpy(&offset,header+10,4);fseek(f,offset,SEEK_SET);
 vector<unsigned char> img(1024*1024*3);read(img.data(),img.size());fclose(f);
 glGenTextures(1,&plate);ActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,plate);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,1024,1024,0,GL_BGR,GL_UNSIGNED_BYTE,img.data());
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 GenerateMipmap(GL_TEXTURE_2D);
 glGenTextures(1,&boneTex);ActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,boneTex);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,30,16384,0,GL_RGBA,GL_FLOAT,nullptr);
 for(auto k:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,k,GL_NEAREST);
 ActiveTexture(GL_TEXTURE0);
}
// Clips in people.dat: loops and one-shots. Drawing blends frame i with nextFrame(i) by animFrac.
int nextFrame(int i){
 static const int loops[][2]={{0,60},{60,90},{90,118},{118,138},{168,200},{236,272},{272,288},{288,318}},once[][2]={{200,236},{318,348},{348,376},{376,412}};
 for(auto& r:loops)if(i>=r[0]&&i<r[1])return r[0]+(i-r[0]+1)%(r[1]-r[0]);
 for(auto& r:once)if(i>=r[0]&&i<r[1])return min(i+1,r[1]-1);
 return i;}
int cyc(int start,int n,float t){float f=fmodf(t,float(n));if(f<0)f+=n;animFrac=f-floorf(f);return start+int(f)%n;}
int lin(int start,int n,float x){x=clamp(x,0.f,float(n-1));animFrac=x-floorf(x);return start+int(x);}
void peoplePass(bool mainView){
 if(mainView){
 glStencilMask(255);glClearStencil(0);glClear(GL_STENCIL_BUFFER_BIT);
 glEnable(GL_STENCIL_TEST);glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);}

 GLint curP=0;glGetIntegerv(GL_CURRENT_PROGRAM,&curP);GLint locB=GetUniformLocation(curP,"skinBase"),locN=GetUniformLocation(curP,"skinNV");
 auto skinFor=[&](int di){if(locB>=0){Uniform1i(locB,skinUVTex?skinBase[di]:-1);Uniform1i(locN,max(1,dancers[di].nv));}};
 for(auto& d:dancers){
 BindVertexArray(d.va);skinFor(int(&d-dancers));
 for(int i=0;i<FRAMES;i++){auto& v=d.poses[i];if(v.empty())continue;
 BindBuffer(GL_ARRAY_BUFFER,ib);BufferData(GL_ARRAY_BUFFER,v.size()*sizeof(Inst),v.data(),GL_STREAM_DRAW);
 // Frame 138 is the pile rig. Only visible living fragments bypass focus blur.
 if(mainView)glStencilFunc(GL_ALWAYS,i==138?0:1,1);
 // Shadow LOD: corpses cast their shadow with the coarse mesh.
 int di=int(&d-dancers);
 int fi=di==2||di==3?di+2:di>=6&&(di-6)%3==1?di+1:-1;
 if(!mainView&&i==138&&farLOD&&fi>=0&&dancers[fi].va){auto& c=dancers[fi];BindVertexArray(c.va);BindBuffer(GL_ARRAY_BUFFER,ib);
 DrawElementsInstancedBaseVertex(GL_TRIANGLES,c.ni,GL_UNSIGNED_SHORT,0,v.size(),i*c.nv);BindVertexArray(d.va);continue;}
 int nx=nextFrame(i);
 if(d.vb&&nx!=i&&i!=138){int base=min(i,nx);size_t o0=size_t(i-base)*d.nv*20,o1=size_t(nx-base)*d.nv*20;
 BindBuffer(GL_ARRAY_BUFFER,d.vb);
 VertexAttribPointer(0,3,GL_SHORT,false,20,(void*)o0);VertexAttribPointer(1,3,GL_SHORT,false,20,(void*)(o0+6));
 VertexAttribPointer(7,1,GL_SHORT,false,20,(void*)(o0+12));VertexAttribPointer(8,3,GL_SHORT,false,20,(void*)(o0+14));
 EnableVertexAttribArray(11);EnableVertexAttribArray(12);
 VertexAttribPointer(11,3,GL_SHORT,false,20,(void*)o1);VertexAttribPointer(12,3,GL_SHORT,false,20,(void*)(o1+6));
 DrawElementsInstancedBaseVertex(GL_TRIANGLES,d.ni,GL_UNSIGNED_SHORT,0,v.size(),base*d.nv);
 VertexAttribPointer(0,3,GL_SHORT,false,20,(void*)0);VertexAttribPointer(1,3,GL_SHORT,false,20,(void*)6);
 VertexAttribPointer(7,1,GL_SHORT,false,20,(void*)12);VertexAttribPointer(8,3,GL_SHORT,false,20,(void*)14);
 DisableVertexAttribArray(11);DisableVertexAttribArray(12);BindBuffer(GL_ARRAY_BUFFER,ib);}
 else DrawElementsInstancedBaseVertex(GL_TRIANGLES,d.ni,GL_UNSIGNED_SHORT,0,v.size(),i*d.nv);
 }
 }
 if(!djDraw.empty()){
 skinFor(heroDancer);
 BindVertexArray(djVA);BindBuffer(GL_ARRAY_BUFFER,ib);
 BufferData(GL_ARRAY_BUFFER,sizeof(Inst),djDraw.data(),GL_STREAM_DRAW);
 // Draw the covered pixels against scene depth before the actual DJ writes depth.
 if(mainView&&false){
 glStencilFunc(GL_ALWAYS,1,1);glDepthMask(0);glDepthFunc(GL_GREATER);
 Uniform1i(GetUniformLocation(modelP,"revealDJ"),1);
 DrawElementsInstancedBaseVertex(GL_TRIANGLES,dancers[heroDancer].ni,GL_UNSIGNED_SHORT,0,1,0);
 Uniform1i(GetUniformLocation(modelP,"revealDJ"),0);
 glDepthFunc(GL_LESS);glDepthMask(1);}
 DrawElementsInstancedBaseVertex(GL_TRIANGLES,dancers[heroDancer].ni,GL_UNSIGNED_SHORT,0,1,0);
 }
 if(mainView)glDisable(GL_STENCIL_TEST);
 if(locB>=0)Uniform1i(locB,-1);
 BindVertexArray(vao);
}
void batch(int k){
 auto& v=group[k];if(v.empty())return;
 BindBuffer(GL_ARRAY_BUFFER,ib);
 BufferData(GL_ARRAY_BUFFER,v.size()*sizeof(Inst),v.data(),GL_STREAM_DRAW);
 DrawArraysInstanced(GL_TRIANGLES,first[k],num[k],v.size());
}
void shadows(bool fill=false){
 glBindTexture(GL_TEXTURE_2D,0);
 BindFramebuffer(GL_FRAMEBUFFER,fill?secondFBO:shadowFBO);glViewport(0,0,shadowSize,shadowSize);
 glDepthMask(1);glEnable(GL_DEPTH_TEST);glClear(GL_DEPTH_BUFFER_BIT);glDisable(GL_BLEND);
 UseProgram(depthProgram);lampUniforms(depthProgram);
 if(fill)Uniform4f(GetUniformLocation(depthProgram,"sun"),-.78f*sinf(clockT*.39f+1.2f),.53f+.28f*cosf(clockT*.6f),0,0);
 glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(1.45f,2.5f);
 for(int k:{1,2,3,6,7,8,9,10})batch(k);peoplePass(false);
 glDisable(GL_POLYGON_OFFSET_FILL);BindFramebuffer(GL_FRAMEBUFFER,0);
}
void copySceneDepth(){
 glBindTexture(GL_TEXTURE_2D,viewDepth);
 if(width!=depthW||height!=depthH){
 depthW=width;depthH=height;
 glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,width,height,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);}
 glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,0,0,width,height);}
void ambient(){
 copySceneDepth();
 glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
 glDisable(GL_DEPTH_TEST);glDepthMask(0);UseProgram(aoProgram);Uniform4f(GetUniformLocation(aoProgram,"lensA"),invDist,0,0,0);
 Uniform4f(GetUniformLocation(aoProgram,"orbit"),cs,sn,slope,scaleY);Uniform4f(GetUniformLocation(aoProgram,"view"),cam.x,cam.y,cw,-ch);
 Uniform4f(GetUniformLocation(aoProgram,"params"),1.f/width,1.f/height,2*cw/width,softHigh?1:0);
 glDrawArrays(GL_TRIANGLES,0,3);
 glBindTexture(GL_TEXTURE_2D,lightDepth);UseProgram(modelP);
}


int quiet=1;
float iceTime=0;bool relief=true,djShadow=true,playView=false;
GLuint reliefTex,maskTex,maskFBO,maskP;V djOrigin;
int djFrame=-1;
GLuint blurP,colorGrab;int colorW=0,colorH=0;
void focusPass(){
 if(!playView||classic||lens.blur<.005f||overview||fpsView)return;
 ActiveTexture(GL_TEXTURE0);
 if(!(lights&2))copySceneDepth();
 glBindTexture(GL_TEXTURE_2D,viewDepth);
 ActiveTexture(GL_TEXTURE6);glBindTexture(GL_TEXTURE_2D,colorGrab);
 if(colorW!=width||colorH!=height){colorW=width;colorH=height;
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,width,height,0,GL_RGB,GL_UNSIGNED_BYTE,nullptr);}
 glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,0,0,width,height);
 glEnable(GL_STENCIL_TEST);glStencilFunc(GL_EQUAL,0,1);glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);
 glDisable(GL_BLEND);glDepthMask(0);glDisable(GL_DEPTH_TEST);UseProgram(blurP);
 Uniform1i(GetUniformLocation(blurP,"scene"),6);Uniform1i(GetUniformLocation(blurP,"dep"),0);
 Uniform4f(GetUniformLocation(blurP,"opt"),invDist,focusDepth,lens.blur,slope*scaleY*ch);
 Uniform4f(GetUniformLocation(blurP,"pix"),1.f/width,1.f/height,height/1080.f,0);
 glDrawArrays(GL_TRIANGLES,0,3);glDisable(GL_STENCIL_TEST);ActiveTexture(GL_TEXTURE0);}
void setup(){
#define GET(t,n) n=(t)wglGetProcAddress("gl" #n);if(!n)throw string("OpenGL 3.3 required");
 API_LIST(GET)
 auto interval=(BOOL(WINAPI*)(int))wglGetProcAddress("wglSwapIntervalEXT");if(interval)interval(testing?0:1);
 initShadow();
 {// Material textures (unit 7).
 wchar_t path[2048];GetModuleFileNameW(nullptr,path,2048);wstring base(path);base.resize(base.find_last_of(wchar_t(92))+1);
 FILE* t=_wfopen((base+L"textures.dat").c_str(),L"rb");int n=0,sz=0;
 if(t&&fread(&n,4,1,t)==1&&fread(&sz,4,1,t)==1&&n>0&&n<=6&&sz>0&&sz<=2048){
 vector<unsigned char> px(size_t(n)*sz*sz*3);bool ok=true;
 for(int i=0;i<n&&ok;i++){ok=fread(matMean[i],4,3,t)==3&&fread(&px[size_t(i)*sz*sz*3],1,size_t(sz)*sz*3,t)==size_t(sz)*sz*3;}
 if(ok){GLuint tex;glGenTextures(1,&tex);ActiveTexture(GL_TEXTURE7);glBindTexture(GL_TEXTURE_2D_ARRAY,tex);
 glPixelStorei(GL_UNPACK_ALIGNMENT,1);TexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_SRGB8,sz,sz,n,0,GL_RGB,GL_UNSIGNED_BYTE,px.data());
 glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameterf(GL_TEXTURE_2D_ARRAY,0x84FE,8.f);GenerateMipmap(GL_TEXTURE_2D_ARRAY);ActiveTexture(GL_TEXTURE0);materials=true;
 for(int i=0;i<n;i++)for(int c=0;c<3;c++)matMean[i][c]=powf(matMean[i][c],2.2f);}}
 if(t)fclose(t);}
 glGenTextures(1,&colorGrab);glBindTexture(GL_TEXTURE_2D,colorGrab);
 for(int k:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,k,GL_LINEAR);
 for(int k:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,k,GL_CLAMP_TO_EDGE);
 blurP=program(R"(#version 330
 out vec2 uv;void main(){vec2 v=vec2(gl_VertexID==1?3:-1,gl_VertexID==2?3:-1);uv=.5+.5*v;gl_Position=vec4(v,0,1);})",R"(#version 330
 uniform sampler2D dep,scene;uniform vec4 opt,pix;in vec2 uv;out vec4 result;
 float depthAt(vec2 v){float d=texture(dep,v).x;float z=d>.99999?(1.-2.*v.y)*opt.w:(.5-d)*600.;return z/max(.03,1.+opt.x*z);}
 void main(){
 vec3 col=texture(scene,uv).rgb;float z=depthAt(uv);
 float farBlur=opt.z*smoothstep(1.6,10.,opt.y-z);
 if(farBlur<.015){result=vec4(col,1);return;}
 vec2 stepUV=pix.xy*pix.z*farBlur*6.5;
 vec3 sum=col;float weight=1.;
 vec2 off=vec2(1,0);
 for(int i=0;i<12;i++){
 vec2 v=uv+off*stepUV*sqrt((.5+float(i))/12.);
 float w=1.-smoothstep(.25,1.7,depthAt(v)-z);
 sum+=texture(scene,v).rgb*w;weight+=w;
 off=mat2(-.73737,.67549,-.67549,-.73737)*off;
 }result=vec4(sum/weight,1);})");
 glGenTextures(1,&reliefTex);ActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,reliefTex);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,92,68,0,GL_RGBA,GL_FLOAT,nullptr);
 for(auto k:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,k,GL_LINEAR);
 for(auto k:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,k,GL_CLAMP_TO_EDGE);
 ActiveTexture(GL_TEXTURE0);
 glGenTextures(1,&maskTex);glBindTexture(GL_TEXTURE_2D,maskTex);
 glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,192,192,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
 for(auto k:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,k,GL_NEAREST);
 GenFramebuffers(1,&maskFBO);BindFramebuffer(GL_FRAMEBUFFER,maskFBO);
 FramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,maskTex,0);
 glDrawBuffer(GL_NONE);glReadBuffer(GL_NONE);
 if(CheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw string("DJ shadow framebuffer unavailable");
 BindFramebuffer(GL_FRAMEBUFFER,0);glBindTexture(GL_TEXTURE_2D,0);
 maskP=program(R"(#version 330
 layout(location=8)in vec3 rest;layout(location=9)in vec3 fit;
 layout(location=0) in vec3 pos;layout(location=2) in vec3 o;
 layout(location=3) in vec3 a;layout(location=4) in vec3 b;layout(location=5) in vec3 c;
 uniform vec4 view;
 void main(){vec3 w=o+mat3(a,b,c)*pos;w.z+=(rest.x>0.?fit.y:fit.x)*(1.-smoothstep(1900.,8600.,rest.y));
 float z=w.z-view.z;
 gl_Position=vec4((w.xy-view.xy-vec2(-.46,-.86)*z)/4.,-z/5.,1.);})",R"(#version 330
 void main(){})");
 floorP=program(R"(#version 330
out vec2 uv;
void main(){uv=vec2(gl_VertexID==1?3:-1,gl_VertexID==2?3:-1);gl_Position=vec4(uv,0,1);})",
(string("#version 330\n")+shadowCode+setCode+R"(
uniform mat4 ivp;uniform int fp;in vec2 uv;out vec4 frag;uniform vec4 lensA,lensB;uniform vec4 orbit;uniform vec4 view,clk;uniform int deep;uniform sampler2D armor,terrainTex;uniform int reliefOn;uniform int iced;
float hash(vec2 p){vec3 k=fract(p.xyx*.1031);k+=dot(k,k.yzx+33.33);return fract((k.x+k.y)*k.z);}
void main(){
 float pw=1.+lensA.x*orbit.w*orbit.z*uv.y*view.w;
 vec2 p=mat2(orbit.x,orbit.y,-orbit.y,orbit.x)*(view.xy+uv*view.zw/max(.03,pw));float t=clk.x;
 if(fp!=0){vec4 n0=ivp*vec4(uv,-1.,1.),f0=ivp*vec4(uv,1.,1.);n0/=n0.w;f0/=f0.w;
 if(n0.z<=f0.z+1e-5){frag=vec4(.016,.011,.028,1.);return;}
 p=mix(n0.xy,f0.xy,n0.z/(n0.z-f0.z));
 if(max(abs(p.x)-38.,abs(p.y)-30.)>0.){frag=vec4(.016,.011,.028,1.);return;}}
 vec2 tile=abs(fract(p*.5)-.5)*2.;float edge=min(tile.x,tile.y);
 float grain=hash(floor(p*45.));float wet=hash(floor(p*.5+.5));
 float sm=sin(p.x*2.+p.y*.45)+sin(p.y*6.+p.x*1.7);
 float rim=min(32.-abs(p.x),min(23.-p.y,p.y+23.));
 vec3 a=vec3(.052,.045,.092)*(.67+wet*.52+grain*.21);
 vec3 red=vec3(1.,.035,.23),blue=vec3(.015,.63,.99);
 float r=length(p);float ang=atan(p.y,p.x);
 a+=vec3(.57,.32,.12)*(.38*exp(-abs(r-10.)*19.)+.23*exp(-abs(r-10.32)*22.)+.19*exp(-abs(r-4.)*28.));
 a+=vec3(.21,.11,.044)*step(.94,fract(ang*12.7324))*step(9.,r)*step(r,10.);
 float k=clk.z*(.7+.3*wet);
 if(clk.z>.5){
 for(int i=0;i<4;i++){
 float j=float(i); vec2 center=vec2(14.*cos(t*.76+j*1.57),16.*sin(t*.51+j*1.57)-4.);
 float d=length((p-center)*vec2(1.,.76));
 a+=mix(blue,red,mod(j,2.))*(.12+.074*clk.y)*exp(-d*d*.047);
 }
 }
 if(clk.w>.5){
 vec3 arm=texture(armor,p*.5).rgb;
 float polish=1.-arm.g;
 a*=.66+.43*arm.r+.19*arm.b-.23*arm.g;
 }
 a*=.48+.52*smoothstep(.006,.032,edge);a+=vec3(.06)*step(edge,.048)*step(.032,edge);
 a+=vec3(.86,.46,.11)*(exp(-abs(rim)*15.)*.9+exp(-abs(rim)*2.)*.19);
 if(rim<-.2){
 float lounge=smoothstep(-11.,-.3,rim);
 a*=.20+.49*lounge;
 a+=vec3(.022,.008,.027)*lounge;
 a+=vec3(.26,.063,.041)*exp(-abs(rim+4.25)*8.);
 }
 a*=1.-.19*dot(uv,uv);
 if(origin.w>.5){
 vec3 w=vec3(p,0.);float s=castShadow(w,.006);
 a+=vec3(.052,.037,.072)*cone(w)*(.68+.32*clk.y);
 a*=mix(.47,1.,s);}
 if(reliefOn==1){
 vec2 t=(p+vec2(36,27))/vec2(73.6,54.4);
 float mass=texture(terrainTex,t).r;
 float cast=texture(terrainTex,t+vec2(-.023,-.019)).r;
 a*=1.-.52*smoothstep(.045,1.45,mass+.5*cast);
 if(deep==1){
 vec2 towardLight=normalize(-.88*orbit.xy+.55*vec2(-orbit.y,orbit.x))/vec2(73.6,54.4);
 float shade=max(texture(terrainTex,t+towardLight*1.6).r-1.25,
 max(texture(terrainTex,t+towardLight*3.4).r-2.65,texture(terrainTex,t+towardLight*5.6).r-4.4));
 if(lensB.x>.5){
 for(int i=1;i<=8;i++){
 float d=1.5*float(i);
 shade=max(shade,texture(terrainTex,t+towardLight*d).r-.63*d);}
 a*=1.-.72*smoothstep(-.36,1.65,shade);
 }else if(lensB.w<.5)a*=1.-.52*smoothstep(-.15,1.85,shade);
 }}
 a*=1.-.66*djOcclusion(vec3(p,0));a=setLight(a,vec3(p,0.),true);frag=vec4(a,1);
})").c_str());
 modelP=program(R"(#version 330
uniform int revealDJ;
layout(location=0)in vec3 pos;layout(location=1)in vec3 nor;layout(location=7)in float zone;layout(location=8)in vec3 rest;
layout(location=2)in vec3 o;layout(location=3)in vec3 a;layout(location=4)in vec3 b;
layout(location=5)in vec3 c;layout(location=6)in vec4 tint;
uniform sampler2D bones;
mat3x4 joint(int i,int row){
 int k=i*3;
 return mat3x4(texelFetch(bones,ivec2(k,row),0),texelFetch(bones,ivec2(k+1,row),0),texelFetch(bones,ivec2(k+2,row),0));
}
mat3x4 skinPose(vec3 q,float code){
 int row=int(-code-1000.0);
 float x=abs(q.y),h=q.z;int j=q.y>0.?1:0;
 bool female=b.x>.5;
 int l=0,r=0;float w=0.;
 if(h<1.05){
 float knee=female?.53:.519;
 if(h<.73){l=8+j;r=6+j;w=smoothstep(knee-.085,knee+.085,h);}
 else {l=6+j;r=0;w=smoothstep(.84,1.015,h);}
 }else if(x>(female?.12:.151)&&h>1.29&&h<1.57){
 float elbow=female?.414:.472;
 if(x<.32){r=2+j;w=smoothstep(female?.119:.15,female?.218:.27,x);}
 else {l=2+j;r=4+j;w=smoothstep(elbow-.065,elbow+.065,x);}
 }else {r=1;w=smoothstep(female?1.43:1.47,female?1.53:1.58,h);}
 mat3x4 m=joint(l,row);
 if(w>0.)m=m*(1.-w)+joint(r,row)*w;
 return m;
}
uniform mat4 vp;uniform int fp;uniform int deep;layout(location=9)in vec3 fit;flat out float paintMark;flat out vec3 root;uniform vec4 lensA,lensB;uniform vec4 orbit;uniform vec4 view,clk,sun,origin;flat out float fade;flat out int actor;out vec3 world;out vec3 localPos;flat out float fabric;out vec3 col;out vec2 uv;flat out float mode;
flat out float texL;flat out float texP;out vec2 tuv2;layout(location=10)in vec2 tuv;
uniform int skinBase,skinNV;uniform sampler2D skinUV;flat out float texS;out vec2 suv;
layout(location=11)in vec3 pos2;layout(location=12)in vec3 nor2;layout(location=13)in vec2 anim;flat out float hitF;
void main(){
 vec3 P=anim.x>0.?mix(pos,pos2,anim.x):pos;hitF=anim.y;
 vec3 w=o+mat3(a,b,c)*P;w.z+=(rest.x>0.?fit.y:fit.x)*(1.-smoothstep(1900.,8600.,rest.y));vec3 sn;root=o;paintMark=fit.z;
 if(tint.w==-8.)w=pos.y<0.?(pos.x<0.?o:a):(pos.x<0.?b:c);
 if(tint.w<=-1000.){mat3x4 m=skinPose(pos*.0001,tint.w);w=vec4(pos*.0001,1.)*m;sn=vec4(nor,0.)*m;}world=w;
 vec2 q=mat2(orbit.x,-orbit.y,orbit.y,orbit.x)*w.xy;
 float dep=(orbit.z*(q.y-view.y)+w.z)*orbit.w;
 gl_Position=vec4((q-vec2(0.,w.z*orbit.z)-view.xy)/view.zw,-dep/300.,1.-lensA.x*dep);
 if(fp!=0)gl_Position=vp*vec4(w,1.);
 if(revealDJ!=0)gl_Position.z-=.54/300.;
 localPos=pos;mode=tint.w<=-1000.?0.:tint.w;
 if(mode>=100.){mode-=100.;if(deep==0)gl_Position.z-=1.05/300.;}
 texL=-1.;if(mode>=40.&&mode<50.){texL=mode-40.;mode=texL==3.?2.:0.;}
 texP=-1.;tuv2=tuv;if(mode>=80.&&mode<100.){texP=floor(mode-80.+.01);mode=fract(mode)>.25?2.:0.;}
 texS=-1.;suv=tuv;if(mode<=-500.&&mode>-560.){texS=floor(-mode-500.+.01);mode=0.;}
 fabric=mode>=20.&&mode<60.?mode-19.:0.;
 if(fabric>.5)mode=fabric==2.?2.:0.;
 uv=pos.xy;col=tint.rgb;
 fade=tint.w<=-1000.?o.x:0.;actor=0;if(zone>500.){actor=tint.w<=-1000.?2:(tint.r>.99&&tint.g>.93&&tint.b>.84?3:1);
 int region=int(zone*.001+.5);float detail=(zone-float(region)*1000.)*.01;
 // Texture colour baked as RGB565 (sRGB) in rest.z; clothes take the guest tint with the texture's shading.
 int c565=int(rest.z<0.?rest.z+65536.:rest.z);
 vec3 tex=pow(vec3(float((c565>>11)&31)/31.,float((c565>>5)&63)/63.,float(c565&31)/31.),vec3(2.2));
 // 0.40: the real texture of the character (skins.dat), sampled per pixel in the fragment shader.
 if(skinBase>=0){int vi=skinBase+gl_VertexID%skinNV;vec4 st=texelFetch(skinUV,ivec2(vi%4096,vi/4096),0);if(st.z>=0.){texS=st.z;suv=st.xy;tex=vec3(.59);}}
 localPos=rest*.0001;col=tex*(texS>=0.?1.:region==1?1.25:region==6?1.1:.95);
 // 0.38: real textures of the Mixamo characters; the guest tint only warms them a little.
 if(region==3&&texS<0.)col=mix(tex,tint.rgb*1.1*detail,.12);
 if(region==5&&texS<0.)col=mix(tex,tint.rgb*.85*detail,.1);
 }
 if(mode==0.||mode==2.){
 vec3 n=normalize(tint.w<=-1000.?sn:mat3(normalize(a),normalize(b),normalize(c))*(anim.x>0.?mix(nor,nor2,anim.x):nor));
 vec3 eye=normalize(vec3(-orbit.y*orbit.z,orbit.x*orbit.z,1));
 vec3 L=origin.w>.5?normalize(vec3(sun.xy,1.)-w/64.):normalize(vec3(-.48,-.52,1));
 vec3 baseColor=col;float edge=pow(1.-clamp(dot(n,eye),0.,1.),2.);
 float h=pow(max(dot(n,normalize(L+eye)),0.),mode==2.?15.:34.);
 col*=.44+.63*max(0.,dot(n,L));
 col+=mix(vec3(.98,.045,.21),vec3(.07,.59,1.),.5+.5*n.x)*(.36+.31*clk.y)*(edge+.17);
 col+=vec3(1.,.83,.66)*h*(mode==2.?.91:.21);
 if(mode==2.)col+=.28*vec3(.52,.67,1.)*pow(.5+.5*sin(n.z*18.),3.);
 if(fade>0.){
 // Broad matte values replace moving rim lights and high contrast seams.
 vec3 matte=mix(baseColor,vec3(.25,.205,.285),.42);
 float diffuse=.65+.21*dot(n,normalize(vec3(-.52,.24,.84)));
 col=mix(col,matte*diffuse,fade);
 }
 }
})",(string("#version 330\n")+shadowCode+setCode+R"(
uniform int revealDJ;uniform int deep;flat in float paintMark;flat in vec3 root;uniform vec4 lensA,lensB;uniform vec4 orbit;flat in float fade;flat in int actor;uniform int reliefOn;uniform int iced;uniform sampler2D terrainTex;in vec3 world;in vec3 localPos;flat in float fabric;in vec3 col;in vec2 uv;flat in float mode;out vec4 frag;uniform vec4 eyeW;
flat in float texL;uniform sampler2DArray matTex;uniform vec4 matMean[6];flat in float texP;in vec2 tuv2;uniform sampler2DArray propTex;flat in float texS;in vec2 suv;uniform sampler2DArray skinTex;uniform vec4 clk;flat in float hitF;
float segD(vec2 p,vec2 a,vec2 b){vec2 pa=p-a,ba=b-a;float h=clamp(dot(pa,ba)/dot(ba,ba),0.,1.);return length(pa-ba*h);}
float digitD(vec2 p,int n){int m=n==0?63:n==1?6:n==2?91:n==3?79:n==4?102:n==5?109:n==6?125:n==7?7:n==8?127:111;float d=1e3;
 if((m&1)!=0)d=min(d,segD(p,vec2(0,2),vec2(1,2)));if((m&2)!=0)d=min(d,segD(p,vec2(1,2),vec2(1,1)));if((m&4)!=0)d=min(d,segD(p,vec2(1,1),vec2(1,0)));
 if((m&8)!=0)d=min(d,segD(p,vec2(0,0),vec2(1,0)));if((m&16)!=0)d=min(d,segD(p,vec2(0,0),vec2(0,1)));if((m&32)!=0)d=min(d,segD(p,vec2(0,1),vec2(0,2)));
 if((m&64)!=0)d=min(d,segD(p,vec2(0,1),vec2(1,1)));return d;}
void main(){
 if(revealDJ!=0){
 float t=smoothstep(.06,1.8,world.z-root.z);
 frag=vec4(mix(vec3(.04,.34,.42),vec3(.28,.96,.90),t)*(.87+.13*cos(gl_FragCoord.y*1.55)),1);return;}
 float k=1.;
 if(mode==-8.){if(world.z<.13)discard;
 float h=smoothstep(.1,5.,world.z);
 frag=vec4(mix(vec3(.039,.032,.068),vec3(.125,.102,.143),h),smoothstep(.13,.78,world.z));return;}
 if(mode<=-20.&&mode>=-21.){
 // Blood pool: irregular puddle with a soft glossy highlight; alpha drops after the Kärcher.
 float a=-mode-20.;vec2 q=uv;float ang=atan(q.y,q.x);float sd=fract(sin(dot(root.xy,vec2(12.9898,78.233)))*43758.5)*6.28;
 float r=length(q),edge=.74+.1*sin(ang*3.+sd)+.07*sin(ang*7.+sd*2.)+.04*sin(ang*13.+sd*3.);
 float m=1.-smoothstep(edge-.06,edge,r);
 for(int i=0;i<3;i++){float fi=float(i);vec2 c2=vec2(cos(sd*1.7+fi*2.3),sin(sd*1.7+fi*2.3))*(.72+.08*fi);m=max(m,1.-smoothstep(.1,.17,length(q-c2)));}
 vec3 liquid=col*(.55+.45*smoothstep(edge,edge*.2,r));float gl=pow(max(0.,1.-length(q-vec2(-.22,.28))*2.4),6.)*.3*a;
 frag=vec4(liquid+gl,m*a);return;}
 if(mode< -9.){
 // One irregular brush impression per impact. Keep the streaks aligned.
 vec2 q=uv;float seed=fract(-mode*.1)*13.;
 float u=q.x*.5+.5,v=q.y+.09*sin(5.*u+seed)+.045*sin(17.*u+seed);
 float width=(.11+.55*pow(1.-u,1.65))*(.89+.14*sin(31.*u+seed)+.08*sin(53.*u));
 float dist=abs(v)/max(.04,width);
 float mask=(1.-smoothstep(.69,1.08,dist))*smoothstep(.01,.14,u)*(1.-smoothstep(.61,.99,u));
 mask*=.83+.17*sin(43.*v+u*2.+seed);
 for(int i=1;i<=4;i++){
 float j=float(i),a=mod(j,2.)<1.?1.:-1.;
 float dy=abs(v+a*(.06*j+.15*u+.045*sin(seed+j)));
 mask=max(mask,(1.-smoothstep(.008,.055,dy))*smoothstep(.05,.27,u)*(1.-smoothstep(.48,.98-.04*j,u)));}
 vec3 liquid=col*(.7+.25*u+.08*sin(53.*v));
 if(deep==1)mask*=1.-.91*smoothstep(.13,1.15,texture(terrainTex,(world.xy+vec2(36,27))/vec2(73.6,54.4)).r);
 frag=vec4(liquid,mask*clamp(-mode-10.,0.,.86));return;
 }
 if(mode>=70.&&mode<80.){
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
 frag=vec4(setLight(c*led*1.5+c*.07,world,false),1.);return;}
 if(mode<0.)k=-mode*max(0.,1.-dot(uv,uv));
 if(mode>=3.&&mode<5.)k=(mode-3.)*pow(max(0.,1.-length(uv)),2.);
 if(mode>=5.&&mode<7.)k=(mode-5.)*max(0.,1.-abs(length(uv)-.94)*24.);
 if(mode>=7.)k=(mode-7.)*pow(max(0.,1.-abs(uv.y)),3.)*(mode<7.03?max(0.,1.-uv.x*uv.x):1.);
 if(mode>=60.&&mode<70.){float e=max(abs(uv.x),abs(uv.y));frag=vec4(col*(.55+.45*uv.y),(mode-60.)*(.32+.9*smoothstep(.86,1.,e)+.35*pow(max(0.,sin((uv.x-uv.y)*2.6+world.z*.3)),30.)));return;}
 vec3 albedo=col;
 if(texP>=0.)albedo*=texture(propTex,vec3(tuv2,texP)).rgb*1.7;
 if(texS>=0.)albedo*=texture(skinTex,vec3(suv,texS)).rgb*1.7;
 if(texL>=0.){// Triplanar material detail in world space; tint keeps the scene palette.
 vec3 n=normalize(cross(dFdx(world),dFdy(world)));vec3 bw=pow(abs(n),vec3(4.));bw/=bw.x+bw.y+bw.z;
 float sc=texL==1.?.42:texL==0.?.55:texL==3.?.5:.7;int L=int(texL+.5);
 vec3 t=texture(matTex,vec3(world.yz*sc,texL)).rgb*bw.x+texture(matTex,vec3(world.xz*sc,texL)).rgb*bw.y+texture(matTex,vec3(world.xy*sc,texL)).rgb*bw.z;
 albedo*=clamp(t/max(vec3(.03),matMean[L].rgb),0.,2.6);}
 if(fabric==8.&&((reliefOn==1&&actor==2)||fade>.01)){albedo=col;}else if(fabric==8.){
 vec3 q=localPos;float x=abs(q.x),y=q.y;
 float seam=min(abs(y-.99),abs(y-1.205-.78*x));
 float line=(1.-smoothstep(.005,.012,seam))*step(x,.273)*step(y,1.49);
 float cuff=1.-smoothstep(.007,.014,abs(x-.461));
 float sock=1.-smoothstep(.006,.013,abs(y-.132));
 float pant=(1.-smoothstep(.005,.012,abs(x-(.14+(y-.14)*.087))))*step(.16,y)*step(y,.93);
 albedo+=vec3(.9,.66,.24)*line+vec3(.07,.73,.95)*(cuff*step(1.22,y)+sock+.44*pant);
 albedo*=.95+.05*sin(q.y*175.+q.x*27.);
 }else if(fabric>.5){
 vec3 q=localPos;
 float seam=1.-smoothstep(.02,.07,abs(q.y));
 float freq=max(fwidth(q.z),fwidth(q.y));
 float visibleWeave=1.-smoothstep(.012,.075,freq);
 float crosshatch=cos(84.*q.y+27.*q.z)*cos(84.*q.z-28.*q.y);
 albedo*=.91+.10*q.z+.082*crosshatch*visibleWeave;
 if(fabric<3.5){
 float piping=1.-smoothstep(.021,.07,abs(abs(q.y)-.64+.23*q.z));
 float stripe=1.-smoothstep(.03,.07,abs(q.z+.66));
 float chevron=1.-smoothstep(.025,.071,abs(q.z-.58*abs(q.y)-.05));
 albedo*=1.-.40*seam-.32*stripe;
 if(fabric==1.)albedo+=vec3(.35,.29,.16)*piping;
 if(fabric==2.)albedo+=vec3(.05,.52,.64)*chevron;
 if(fabric==3.)albedo=mix(albedo,vec3(.083,.054,.16),.56*step(.03,q.z)*step(.32,abs(q.y)));
 }else if(fabric==4.){
 albedo*=.87+.13*sin(14.*q.y+q.z*2.)+.09*visibleWeave*sin(44.*q.y+q.z*3.);
 }else if(fabric==5.)albedo*=1.-.38*(1.-smoothstep(.0,.12,abs(q.z-.66)));
 }
 if(origin.w>.5&&(mode==0.||mode==2.)){
 float s=fade>.97?sampleLight(depthMap,sun.xy,world,.014):castShadow(world,.014);
 s=mix(s,.62,fade*.75);
 albedo*=mix(.56,1.,s)*(.97+.08*cone(world));if(sun.z>.5)albedo+=vec3(.035,.048,.066)*s;}
 if(eyeW.w>.5&&actor!=0&&mode==0.){
 vec3 n=normalize(cross(dFdx(world),dFdy(world)));float g=1.-abs(dot(n,normalize(eyeW.xyz-world)));
 if(actor==2)albedo*=1.-.42*smoothstep(.55,.97,g);
 else{albedo+=vec3(.16,.22,.30)*smoothstep(.45,.82,g)*(1.-smoothstep(.86,.98,g));albedo*=1.-.6*smoothstep(.86,.98,g);}}
 vec3 freshCol=albedo;
 if(reliefOn==1&&actor==2){
 vec4 hill=texture(terrainTex,(world.xy+vec2(36,27))/vec2(73.6,54.4));
 float mass=smoothstep(.06,1.30,hill.r);
 float crest=smoothstep(.25,max(2.,hill.a*.91),world.z);
 vec3 normal=normalize(vec3(-hill.gb,1.));
 float key=max(0.,dot(normal,normalize(vec3(-.86,-.55,.70))));
 float luma=dot(albedo,vec3(.24,.65,.11));
 vec3 low=mix(vec3(luma),albedo,.39+.24*crest);
 low=mix(low,vec3(.23,.19,.30),.17);
 low*=mix(vec3(.61,.58,.76),vec3(1.06,.99,.98),crest)*(.62+.68*key);
 float fill=max(0.,dot(normal,normalize(vec3(.58,.83,.24))));
 low+=vec3(.12,.099,.078)*crest*key+vec3(.04,.037,.084)*fill*(.6+.4*crest);
 albedo=mix(albedo*.76,low,mass);
 if(deep==1){
 // Read the pile as one volume. Use a broad high key from camera left,
 // rather than amplifying the contours of each mesh.
 vec2 nearDir=vec2(-orbit.y,orbit.x),rightDir=orbit.xy;
 float facing=dot(normal.xy,nearDir);
 float tilt=dot(normal.xy,rightDir);
 float level=world.z/(world.z+2.5);
 float light=clamp(.43+.62*facing-.58*tilt+.19*normal.z,0.,1.);
 float body=dot(col,vec3(.25,.6,.15));
 vec3 stone=mix(vec3(.078,.071,.121),vec3(.48,.40,.425),level);
 stone*=.46+.76*light;
 stone*=.66+clamp(body,.04,.68);
 stone+=vec3(.045,.038,.026)*light*level;
 float back=smoothstep(.12,.82,-facing);
 stone=mix(stone,stone*.44+vec3(.028,.033,.065),back);
 albedo=mix(albedo,stone,mass*.56);
 float high=smoothstep(.24,1.,world.z/max(2.,hill.a));
 albedo*=mix(.82,1.26,high);
 albedo+=vec3(.08,.065,.048)*high*light;
 float backDrop=hill.r-texture(terrainTex,(world.xy+vec2(36,27))/vec2(73.6,54.4)-nearDir*2.5/vec2(73.6,54.4)).r;
 float edgeGlow=smoothstep(.28,1.55,backDrop)*smoothstep(.45,1.5,world.z)*smoothstep(-.35,.36,facing+.32);
 albedo*=mix(vec3(.77,.81,.93),vec3(1.10,1.07,1.03),high);
 albedo+=vec3(.61,.41,.19)*lensA.w*edgeGlow*(.32+.68*key);
 albedo*=1.-.28*mass*(1.-smoothstep(.0,.95,world.z));
 }
 albedo=mix(freshCol,albedo,clamp(fade/.42,0.,1.));
 }else if(reliefOn==1&&actor==1){
 albedo*=.96;
 }else if(reliefOn==1&&actor==3)albedo=albedo*1.16+vec3(.045,.06,.055);
 if(iced==1&&actor==1){
 float facet=fract(dot(floor(world*5.),vec3(.61,.83,.27)));
 albedo=mix(vec3(.10,.52,.83),vec3(.81,.98,1.),clamp(.24+facet*.25+dot(albedo,vec3(.23,.4,.16)),0.,1.));}
 if(deep==1&&actor==1){
 vec2 t=(root.xy+vec2(36,27))/vec2(73.6,54.4);
 vec2 ray=vec2(-orbit.y,orbit.x)/vec2(73.6,54.4);
 float rise=max(texture(terrainTex,t+ray*1.6).r-.22,
 max(texture(terrainTex,t+ray*3.6).r-.56,texture(terrainTex,t+ray*6.).r-1.12))-root.z;
 float behind=smoothstep(.24,1.95,rise)*smoothstep(.04,.8,orbit.z);
 float footShade=1.-smoothstep(.05,1.,world.z-root.z);
 float top=smoothstep(.5,3.8,root.z);
 float grey=dot(albedo,vec3(.25,.6,.15));
 albedo*=1.-.45*behind;
 albedo*=(1.-.35*footShade)*(1.+.16*top);
 float gap=(lensB.z-dot(root.xy,vec2(-orbit.y,orbit.x)))*orbit.z*orbit.w-root.z*orbit.w+lensB.y;
 float farMix=smoothstep(2.,14.,gap);
 float rear=max(behind,farMix*.85)*(1.-.75*top);
 albedo=mix(albedo,albedo*.82+vec3(.012,.014,.024),lensA.y*rear);
 albedo*=1.-.72*lensA.z*rear;
 if(lensB.x>.5){
 vec2 l=normalize(-.88*orbit.xy+.55*vec2(-orbit.y,orbit.x))/vec2(73.6,54.4);
 float shade=max(texture(terrainTex,t+l*2.).r-1.26,texture(terrainTex,t+l*5.).r-3.15);
 albedo*=1.-.4*smoothstep(.0,1.35,shade-world.z);}

 }
 if(paintMark>.01&&actor!=0){
 // Rest-space stain follows the same cloth vertices through every pose.
 vec2 t=vec2(localPos.y,localPos.z-1.31);
 t.x+=.12*sin(paintMark*17.)+.17*t.y;
 float rough=.026*sin(53.*t.y+19.*t.x)+.018*cos(86.*t.x-45.*t.y);
 float stain=1.-smoothstep(.13,.17,length(t*vec2(.91,.51))+rough);
 float tail=1.-smoothstep(.023,.042,abs(t.x-.065+.05*t.y)+abs(t.y+.21)*.11+rough*.24);
 stain=max(stain,tail*(1.-smoothstep(.32,.49,abs(t.y))));
 vec3 dye=vec3(.34,.013,.033)*(.62+dot(albedo,vec3(.33,.57,.1)));
 albedo=mix(albedo,dye,stain*.9*(1.-.42*fade));}
 if(actor==2)albedo*=1.-.81*djOcclusion(world);albedo=setLight(albedo,world,false);if(hitF>=2.){float g=hitF-2.;albedo=albedo*(1.+1.6*g)+vec3(.05,.09,.13)*g;}else if(hitF>0.)albedo=mix(albedo,vec3(1.7,1.66,1.6),hitF);frag=vec4(albedo,k);
})").c_str());
 GenVertexArrays(1,&vao);BindVertexArray(vao);
 vector<V>& verts=meshCPU;
 auto face=[&](V a,V b,V c,bool smooth=false){V n=cross(b-a,c-a).unit();for(V p:{a,b,c}){verts.push_back(p);verts.push_back(smooth?p:n);}};
 for(int k=0;k<meshes;k++){
 first[k]=verts.size()/2;
 if(k==1){
 for(V n:{X,Y,Z,X*-1,Y*-1,Z*-1}){V a=abs(n.z)>.5?X:Z,b=cross(n,a);face(n-a-b,n+a-b,n+a+b);face(n-a-b,n+a+b,n-a+b);}
 }else if(k==2||k==3){
 int slices=k==2?8:6,rows=k==2?6:3;
 auto pt=[&](int i,int j){float t=pi*(float(j)/rows-.5f);return dir(i*2*pi/slices)*cosf(t)+Z*sinf(t);};
 for(int i=0;i<slices;i++)for(int j=0;j<rows;j++){
 V a=pt(i,j),b=pt(i+1,j),c=pt(i+1,j+1),d=pt(i,j+1);
 if(j>0)face(a,b,c,k==2);if(j<rows-1)face(a,c,d,k==2);}
 }else if(k>=11){
 // Weapon parts are appended after the loop.
 }else if(k>=6){
 // Hand-shaped profiles. Each row is height, front radius, side radius, front offset.
 struct Section{float z,x,y,f;};
 vector<Section> rings;
 if(k==6)rings={{-1,.68,.63,0},{-.6,.71,.61,-.02},{.17,.99,.87,.04},{.58,.98,1,.02},{.83,.74,.95,-.05},{1,.52,.46,0}};
 if(k==7)rings={{-1,.39,.47,.28},{-.69,.77,.8,.11},{-.11,1,.99,.04},{.38,.98,1,-.06},{.87,.72,.78,-.1},{1,.37,.42,-.08}};
 if(k==8)rings={{-1,.65,.67,0},{-.62,1,1,0},{.48,.79,.79,0},{1,.62,.62,0}};
 if(k==9)rings={{-1,.96,.98,-.08},{.03,1.08,1.03,0},{.6,.93,.95,-.15},{1,.42,.48,-.25}};
 if(k==10)rings={{-1,1,1,0},{-.4,1,1,0},{.27,.92,.96,-.04},{1,.47,.8,-.41}};
 int N=k==8?6:10;
 auto vert=[&](int i,int j){auto r=rings[j];float a=(i+.5f)*2*pi/N;return V{r.f+r.x*cosf(a),r.y*sinf(a),r.z};};
 int last=int(rings.size())-1;
 for(int i=0;i<N;i++){
 for(int j=0;j<last;j++){V a=vert(i,j),b=vert(i+1,j),c=vert(i+1,j+1),d=vert(i,j+1);
 face(a,b,c);face(a,c,d);}
 face(vert(i+1,0),vert(i,0),Z*-1);face(vert(i,last),vert(i+1,last),Z);}
 }else{face(X*-1-Y,X-Y,X+Y);face(X*-1-Y,X+Y,Y-X);}
 num[k]=verts.size()/2-first[k];
 if(k==10){// Weapon models.
 wchar_t path[2048];GetModuleFileNameW(nullptr,path,2048);wstring base(path);base.resize(base.find_last_of(wchar_t(92))+1);
 int next=11;FILE* w=nullptr;size_t vbase=verts.size();
 if(FILE* gf=_wfopen((base+L"guns.dat").c_str(),L"rb")){char mg[4];int nt=0;bool ok=fread(mg,1,4,gf)==4&&!memcmp(mg,"GUN1",4)&&fread(&nt,4,1,gf)==1&&nt>=0&&nt<40;
 vector<string> blobs;for(int i=0;i<nt&&ok;i++){int n=0;ok=fread(&n,4,1,gf)==1&&n>0&&n<(32<<20);if(!ok)break;string b(n,0);ok=fread(&b[0],1,n,gf)==size_t(n);blobs.push_back(b);}
 int count=0;ok=ok&&fread(&count,4,1,gf)==1&&count==6;
 for(int g=0;g<6&&ok;g++){int parts=0;ok=fread(&parts,4,1,gf)==1&&parts>0&&parts<64;weaponLo[g]={1e9f,1e9f,1e9f};weaponHi[g]={-1e9f,-1e9f,-1e9f};
 for(int q=0;q<parts&&ok;q++){int lay=0,nv=0;float c[3];ok=fread(&lay,4,1,gf)==1&&fread(c,4,3,gf)==3&&fread(&nv,4,1,gf)==1&&nv>0&&nv<400000&&lay<nt;if(!ok||next>=meshes){ok=false;break;}
 vector<float> t(size_t(nv)*8);ok=fread(t.data(),4,t.size(),gf)==t.size();if(!ok)break;
 uvCPU.resize(verts.size(),0.f);first[next]=verts.size()/2;
 for(size_t i=0;i<t.size();i+=8){weaponLo[g]={min(weaponLo[g].x,t[i]),min(weaponLo[g].y,t[i+1]),min(weaponLo[g].z,t[i+2])};weaponHi[g]={max(weaponHi[g].x,t[i]),max(weaponHi[g].y,t[i+1]),max(weaponHi[g].z,t[i+2])};
 verts.push_back({t[i],t[i+1],t[i+2]});verts.push_back({t[i+3],t[i+4],t[i+5]});uvCPU.push_back(t[i+6]);uvCPU.push_back(t[i+7]);}
 num[next]=verts.size()/2-first[next];weaponParts[g].push_back({next,lay>=0?V{1,1,1}:V{c[0],c[1],c[2]},lay>=0?-500.f-lay:0.f});next++;}}
 fclose(gf);
 if(ok){weaponModels=true;gunLayers=nt;skinJpeg=blobs;}
 else{for(auto& wp:weaponParts)wp.clear();next=11;verts.resize(vbase);uvCPU.resize(verts.size());}}
 if(!weaponModels)w=_wfopen((base+L"weapons.dat").c_str(),L"rb");
 if(w){int count=0;bool ok=fread(&count,4,1,w)==1&&count==6;
 for(int g=0;g<6&&ok;g++){int parts=0;ok=fread(&parts,4,1,w)==1;
 for(int p=0;p<parts&&ok;p++){float c[3];int nt=0;ok=fread(c,4,3,w)==3&&fread(&nt,4,1,w)==1&&nt>0&&nt<100000;if(!ok)break;
 vector<float> t(size_t(nt)*18);ok=fread(t.data(),4,t.size(),w)==t.size();if(!ok||next>=meshes)break;
 first[next]=verts.size()/2;for(size_t i=0;i<t.size();i+=6){if(!p&&weaponParts[g].empty()&&i==0){weaponLo[g]={1e9f,1e9f,1e9f};weaponHi[g]={-1e9f,-1e9f,-1e9f};}weaponLo[g]={min(weaponLo[g].x,t[i]),min(weaponLo[g].y,t[i+1]),min(weaponLo[g].z,t[i+2])};weaponHi[g]={max(weaponHi[g].x,t[i]),max(weaponHi[g].y,t[i+1]),max(weaponHi[g].z,t[i+2])};verts.push_back({t[i],t[i+1],t[i+2]});verts.push_back({t[i+3],t[i+4],t[i+5]});}
 num[next]=verts.size()/2-first[next];weaponParts[g].push_back({next,{c[0],c[1],c[2]}});next++;}}
 fclose(w);weaponModels=ok;}
 // 0.38: textured props and gore pieces (tools/bake_props.py).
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
 for(size_t i=0;i<t.size();i+=8){pr.lo={min(pr.lo.x,t[i]),min(pr.lo.y,t[i+1]),min(pr.lo.z,t[i+2])};pr.hi={max(pr.hi.x,t[i]),max(pr.hi.y,t[i+1]),max(pr.hi.z,t[i+2])};verts.push_back({t[i],t[i+1],t[i+2]});verts.push_back({t[i+3],t[i+4],t[i+5]});uvCPU.push_back(t[i+6]);uvCPU.push_back(t[i+7]);}
 num[next]=verts.size()/2-first[next];pr.parts.push_back({next,lay,sh!=0,V{tn[0],tn[1],tn[2]}});next++;}
 props.push_back(pr);}
 fclose(pf);propsOk=ok&&!props.empty();}
 for(;next<meshes;next++){first[next]=verts.size()/2;num[next]=0;}
 break;}
 }
 GLuint vb;GenBuffers(1,&vb);BindBuffer(GL_ARRAY_BUFFER,vb);BufferData(GL_ARRAY_BUFFER,verts.size()*sizeof(V),verts.data(),GL_STATIC_DRAW);
 GenBuffers(1,&ib);
 for(int i=0;i<=6;i++){if(i==2)BindBuffer(GL_ARRAY_BUFFER,ib);
 EnableVertexAttribArray(i);VertexAttribPointer(i,i==6?4:3,GL_FLOAT,false,i<2?24:sizeof(Inst),(void*)(size_t)((i<2?i:i-2)*12));if(i>=2)VertexAttribDivisor(i,1);}
 uvCPU.resize(verts.size(),0.f);
 {GLuint ub;GenBuffers(1,&ub);BindBuffer(GL_ARRAY_BUFFER,ub);BufferData(GL_ARRAY_BUFFER,uvCPU.size()*sizeof(float),uvCPU.data(),GL_STATIC_DRAW);
 EnableVertexAttribArray(10);VertexAttribPointer(10,2,GL_FLOAT,false,8,(void*)0);}
 BindVertexArray(0);
}
V rgb(int c){return V{float(c>>16&255),float(c>>8&255),float(c&255)}*(1/255.f);}
void add(int k,V p,V a,V b,V c,int col,float kind){group[k].push_back({p,a,b,c,rgb(col),kind});}
void box(V p,float x,float y,float z,int col,float k=0){add(1,p,X*x,Y*y,Z*z,col,k);}
void ball(V p,float x,float y,float z,int col,float k=0,int mesh=2){add(mesh,p,X*x,Y*y,Z*z,col,k);}
void rod(V a,V b,float r,int color,float mat=0,int m=1){
 V d=(b-a)*.5f;if(d.len()<.0001)return;V u=cross(d,abs(d.z)>.95*d.len()?X:Z).unit(),v=cross(d,u).unit();
 add(m,(a+b)*.5f,u*r,v*r,d,color,mat);}
void spot(V p,float r,int col,float amp=.65){add(4,p,X*r,Y*r,Z,col,3+amp);}
void ring(V p,float r,int col,float amp=.8){add(4,p,X*r,Y*r,Z,col,5+amp);}
void glowLine(V a,V b,float r,int col,float alpha){
 V d=(b-a)*.5f,l=worldXY(projectXY(d));add(5,(a+b)*.5f,d,cross(Z,l).unit()*r,Z,col,7+alpha);}
bool visible(V p,float pad=2){if(fpsView){float c[4];clipOf(p,c);return c[3]>-pad&&abs(c[0])<c[3]*1.15f+pad*2.5f&&abs(c[1])<c[3]*1.15f+pad*2.5f;}V q=screenPoint(p);return abs(q.x)<cw+pad*1.8f&&abs(q.y)<ch+pad*1.8f;}
void crown(V p){
 for(int j:{-1,1}){
 V a=p+Z*2.25f-worldXY(Y)*(1.f-scaleY*slope),b;
 V rise=(Z*(slope*scaleY)-worldXY(Y)*scaleY)*.3f;
 b=a+worldXY(X)*(.39f*j)+rise;
 glowLine(a,b,.13,cyan,1.6);glowLine(a+rise,b+rise,.11,ivory,1.35);}
}
void uploadRelief();
void projectDJ(){
 if(djFrame<0||!djShadow||!playView)return;
 auto& d=dancers[heroDancer];auto& v=djDraw.empty()?d.poses[djFrame]:djDraw;if(v.empty())return;
 auto item=v.back();djOrigin=item.o;
 ActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_2D,0);ActiveTexture(GL_TEXTURE0);
 BindFramebuffer(GL_FRAMEBUFFER,maskFBO);glViewport(0,0,192,192);
 glDepthMask(1);glEnable(GL_DEPTH_TEST);glDisable(GL_BLEND);glClear(GL_DEPTH_BUFFER_BIT);
 UseProgram(maskP);Uniform4f(GetUniformLocation(maskP,"view"),djOrigin.x,djOrigin.y,djOrigin.z,0);
 BindVertexArray(djDraw.empty()?d.va:djVA);BindBuffer(GL_ARRAY_BUFFER,ib);BufferData(GL_ARRAY_BUFFER,sizeof(item),&item,GL_STREAM_DRAW);
 DrawElementsInstancedBaseVertex(GL_TRIANGLES,d.ni,GL_UNSIGNED_SHORT,0,1,djDraw.empty()?djFrame*d.nv:0);
 BindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,width,height);BindVertexArray(vao);
 ActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_2D,maskTex);ActiveTexture(GL_TEXTURE0);
}
void setUniforms(GLuint p);
void paint(){
 if(relief&&playView)uploadRelief();
 if(!boneRows.empty()){
 ActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,boneTex);
 glTexSubImage2D(GL_TEXTURE_2D,0,0,0,30,boneRows.size()/120,GL_RGBA,GL_FLOAT,boneRows.data());
 ActiveTexture(GL_TEXTURE0);}
 BindVertexArray(vao);
 // Anchor to the club grid instead of letting the shadow map crawl with every step.
 coverage=max({max(cw,ch)*1.29f,abs(cs)*cw+abs(sn)*ch,abs(sn)*cw+abs(cs)*ch})+1.8f;
 float texel=2*coverage/shadowSize;
 V center=worldXY(cam);focusX=round(center.x/texel)*texel;focusY=round(center.y/texel)*texel;
 lampX=.77f*cosf(clockT*.43f+.86f);lampY=-.64f+.39f*sinf(clockT*.57f);
 projectDJ();if(lights&1){shadows();if(softHigh)shadows(true);}
 ActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,secondDepth);ActiveTexture(GL_TEXTURE0);
 glViewport(0,0,width,height);glDepthMask(1);glClear(GL_DEPTH_BUFFER_BIT);glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);
 glBindTexture(GL_TEXTURE_2D,lightDepth);
 for(auto p:{floorP,modelP}){UseProgram(p);lampUniforms(p);
 bool enabled=playView&&!classic&&!fpsView;
 Uniform1i(GetUniformLocation(p,"fp"),fpsView);
 UniformMatrix4fv(GetUniformLocation(p,p==floorP?"ivp":"vp"),1,GL_FALSE,p==floorP?IVP:VP);
 Uniform4f(GetUniformLocation(p,"lensA"),invDist,enabled?lens.mist:0,enabled?lens.dark:0,enabled?lens.rim:0);
 Uniform4f(GetUniformLocation(p,"lensB"),enabled&&lens.shadow?1:0,focusDepth,cam.y,enabled?1:0);
 Uniform1i(GetUniformLocation(p,"djMap"),5);
 Uniform4f(GetUniformLocation(p,"dj"),djOrigin.x,djOrigin.y,djOrigin.z,(djShadow&&playView&&djFrame>=0)?1.f:0.f);
 Uniform1i(GetUniformLocation(p,"deep"),depthStyle&&relief&&playView);Uniform1i(GetUniformLocation(p,"iced"),iceTime>0);Uniform1i(GetUniformLocation(p,"terrainTex"),4);Uniform1i(GetUniformLocation(p,"reliefOn"),relief&&playView&&!(fpsView&&p==modelP));Uniform4f(GetUniformLocation(p,"eyeW"),eyePos.x,eyePos.y,eyePos.z,fpsView?1.f:0.f);Uniform4f(GetUniformLocation(p,"orbit"),cs,sn,slope,scaleY);Uniform4f(GetUniformLocation(p,"view"),cam.x,cam.y,cw,-ch);
 Uniform4f(GetUniformLocation(p,"clk"),clockT,beat,fx?1:.15,metalFloor?1:0);
 setUniforms(p);
 if(p==modelP){Uniform1i(GetUniformLocation(p,"matTex"),7);Uniform1i(GetUniformLocation(p,"propTex"),9);Uniform1i(GetUniformLocation(p,"skinTex"),10);Uniform1i(GetUniformLocation(p,"skinUV"),11);Uniform1i(GetUniformLocation(p,"skinBase"),-1);for(int i=0;i<6;i++)Uniform4f(GetUniformLocation(p,("matMean["+to_string(i)+"]").c_str()),matMean[i][0],matMean[i][1],matMean[i][2],0);}if(p==floorP)Uniform1i(GetUniformLocation(p,"armor"),2);
 if(p==floorP)glDrawArrays(GL_TRIANGLES,0,3);}
 static vector<int> order;if(order.empty()){order={0,1,2,3,6,7,8,9,10};for(int k=11;k<meshes;k++)if(num[k])order.push_back(k);order.push_back(4);order.push_back(5);}
 for(int k:order){
 if(k==4)peoplePass(true);if(k==4&&(lights&2)&&!fpsView)ambient();
 if((k>=1&&k<=3)||k>=6){glEnable(GL_DEPTH_TEST);glDepthMask(1);glDisable(GL_BLEND);}
 else{glDepthMask(0);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,k?GL_ONE:GL_ONE_MINUS_SRC_ALPHA);
 if(k==4)glEnable(GL_DEPTH_TEST);else glDisable(GL_DEPTH_TEST);}
 if(k==1&&!core.empty()&&depthStyle&&playView&&relief){
 BindBuffer(GL_ARRAY_BUFFER,ib);
 BufferData(GL_ARRAY_BUFFER,core.size()*sizeof(Inst),core.data(),GL_STREAM_DRAW);
 glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
 DrawArraysInstanced(GL_TRIANGLES,first[0],6,core.size());glDisable(GL_BLEND);}
 batch(k);group[k].clear();}
 focusPass();djDraw.clear();for(auto& d:dancers)for(auto& v:d.poses)v.clear();
 glBindTexture(GL_TEXTURE_2D,0);ActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,0);ActiveTexture(GL_TEXTURE0);
 BindVertexArray(0);UseProgram(0);glDepthMask(1);glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
}



enum Stage {RIDGE,MENU,CLUB,FIGHT,BENCH,RESULT,END}; Stage stage=MENU;
bool pauseGame=false,keys[256]={},held=false,autoFire=false,sound=true;
float mouseX=.66,mouseY=.45,age=0,hp=100,inv=0,aim=0,fireCD=0,dashCD=0,cleanCD=0,cleanX=100,cleanY=0,spawnCD=0,foot=0,heroSpeed=0;
V playerLean{},travel{};float playerPhase=0,grade=0;
void gait(V move,float rise,float dt){
 float blend=1-expf(-dt*14);
 travel+=(move-travel)*blend;
 if(travel.len()<.001f)travel={};
 grade+=(clamp(rise*1.85f,-1.f,1.f)-grade)*blend;
 float up=max(0.f,grade),down=max(0.f,-grade);
 V face=dir(aim);
 float forward=move.x*face.x+move.y*face.y;
 float side=abs(move.x*face.y-move.y*face.x);
 float cycle=3.84f-1.15f*max(0.f,-forward)-.86f*side-.95f*up+.18f*down;
 playerPhase=fmodf(playerPhase+min(3.25f,heroSpeed/cycle)*dt,1.f);
 playerLean+=(move*(.026f+.106f*max(0.f,forward)+.14f*up-.085f*down)-playerLean)*blend;
}
int kills=0,gun=0,countGoal=10,combo=0;V hero;
struct Guest{V p,v;int type;float seed,angle;int life;float climb=0,pace=0,phase=0,roll=0,cool=0;V rollDir{};bool crouched=false;float paint=0,sole=-1,vertical=0,trip=0,mount=-1;int tripKind=0;float air=0,airV=0,ut=0;int undead=0,door=-1;float hitAt=-9;};
struct Body{Guest g{};V v;float age=0,base=0,tilt=0,spin=0;int style=0;};
struct Kit {const wchar_t* name;int color;float delay,speed,life,size;};
constexpr Kit kits[]={
 {L"Бластер",0xffe9bf,.20f,42,2.f,.084f},
 {L"Калаш",0xffb043,.083f,141,.62f,.074f},
 {L"Дробовик",0xff7650,.58f,108,.8f,.091f},
 {L"Гранатомёт",0xff5129,1.10f,20,1.6f,.24f},
 {L"Огнемёт",0x5cff3a,.145f,30,1.1f,.22f},
 {L"Ракетница",0xf45bff,.74f,24,1.36f,.165f}};
bool explosive(int id){return id==3||id==5;}
struct Shot{V p,v;float ttl;int color,id;float travel;shared_ptr<int> left{};V from{};bool buried=false;};
struct DropFX{V p,v;float ttl,size,angle;int color;bool chunk;};
struct Stain{V p;float age,size,angle;int color;};
struct Nova{V p;float age,radius;int color;};
// Flipbook explosions (assets/fx, Unity Labs CC0, 5x5 frames) and muzzle flashes.
struct Boom{V p;float age,life,size,spin;int sheet;bool flash;};vector<Boom> booms;
GLuint fxTex[2]={},glowTex=0;float projT=1;
vector<DropFX> drops;vector<Stain> stains;vector<Nova> novas;
// Soft puffs (blood mist, smoke) and screen-space shock waves.
struct Puff{V p,v;float age,life,size,grow,alpha;int color;};vector<Puff> puffs;
struct Wave{V p;float age,life,radius;};vector<Wave> shockwaves;
size_t stainSlot=0;int blood=2;float flash=0;mt19937 visuals(1304);
float noiseFX(){return visuals()/4294967296.f;}
void selectKit(int i){if(gun==i)return;gun=i;flash=0;fireCD=min(fireCD,.14f);}
// 0.37 gear FX: flipbook sprites (own procedural sheets), light flashes, debris.
struct Sprite3{V p,v;float age,life,size,grow,rot,spinRate,alpha;int sheet;float rise;};vector<Sprite3> fxs;
struct Glow{V p;float age,life,size;int color;float amp;};vector<Glow> glows;
struct Debris{V p,v;float ttl,size,angle,spin,len;int color;bool trail;};vector<Debris> debris;
GLuint gearTex[3]={};float shakeAmp=0;
void clearGear();
void clearFX(){booms.clear();drops.clear();stains.clear();novas.clear();puffs.clear();shockwaves.clear();flash=0;fxs.clear();glows.clear();debris.clear();shakeAmp=0;clearGear();}

struct Dust{V p,v;float ttl;int col;};
struct Loot{V p;int type;float life=10;};
struct Plume{V p,d;float age,size;};
vector<Plume> mist,paintFX;
struct Trait{const wchar_t *name,*effect,*hint;int color;};
const Trait perks[]={
 {L"Бит",L"+4% к темпу огня",L"Для всех шести слотов",0xffb754},
 {L"Шаффл",L"+4% к скорости",L"Быстрее по танцполу",0x45e4dc},
 {L"Второе дыхание",L"+8 к запасу здоровья",L"Сразу вернёт 8 HP",0xff5975},
 {L"Синкопа",L"Рывок чаще на 0,12 с",L"Базовая пауза 1,8 с",0xae92ff},
 {L"Браслет",L"+0,35 м к подбору",L"Для всех предметов",0xffc45e},
 {L"Холодный дым",L"+0,3 с заморозки",L"Для бонуса со льдом",0x70d5ff},
 {L"Бэкстейдж",L"+3 HP за предмет",L"До максимума здоровья",0xff8ead},
 {L"На бис",L"+5% к опыту",L"За каждого противника",0x99f6be},
 {L"Передышка",L"Восстановить 12 HP",L"Разовый бонус",0xff8ead},
 {L"Стоп-кадр",L"Заморозить на 2 с",L"Разовый бонус",0x70d5ff},
 {L"Занавес",L"Вызвать уборку",L"Разовый бонус",0xffc45e}};
array<int,8> ranks{};
int lvl=1,xp=0,offer[3]{},pick=0,dropAt=10,bonusIndex=0;
float ice=0,hitSound=0,voiceWait=0;unsigned hitVariant=0,voiceVariant=0;bool choosing=false,queuedSweep=false;
mt19937 draft(154);bool demoProgress=false;
bool runMode(){return stage==RIDGE||stage==FIGHT;}
bool advanceRun(){return runMode()&&(!testing||demoProgress);}
int needXP(){int n=min(12,lvl-1);return (stage==RIDGE?4:1)*(120+120*n+20*n*n);}
float maxHP(){return 100+8*ranks[2];}
void cue(int,float=1.f);void clean();
// 0.43: levels and level-up perks are switched off for now (code kept): no level-up, no perk menu, no level bar.
bool levelsOn=false;
void beginChoice(){
 if(!levelsOn||choosing||xp<needXP()||!advanceRun())return;
 xp-=needXP();lvl++;held=false;choosing=true;pick=0;
 vector<int> fresh,old;
 for(int i=0;i<8;i++)if(ranks[i]<3)(ranks[i]?old:fresh).push_back(i);
 shuffle(old.begin(),old.end(),draft);shuffle(fresh.begin(),fresh.end(),draft);
 vector<int> pool;
 if(!old.empty()&&(fresh.size()<3||draft()%4!=0)){pool.push_back(old.back());old.pop_back();}
 pool.insert(pool.end(),fresh.begin(),fresh.end());pool.insert(pool.end(),old.begin(),old.end());
 for(int i=8;pool.size()<3;i++)pool.push_back(i);
 copy_n(pool.begin(),3,offer);shuffle(offer,offer+3,draft);cue(8);
}
void requestSweep(){if(cleanX<36)queuedSweep=true;else{cleanCD=0;clean();}}
void chooseTrait(int index){
 if(!choosing||index<0||index>=3)return;
 int k=offer[index];if(k<8){ranks[k]++;if(k==2)hp=min(maxHP(),hp+8);}
 else if(k==8)hp=min(maxHP(),hp+12);
 else if(k==9)ice=2;else requestSweep();
 choosing=false;held=false;cue(9);beginChoice();
}
void resetRun(){
 ranks.fill(0);ice=hitSound=voiceWait=0;hitVariant=voiceVariant=0;queuedSweep=choosing=false;lvl=1;xp=bonusIndex=0;dropAt=10;
 draft.seed(testing?154u:GetTickCount());paintFX.clear();mist.clear();}

vector<Guest> guests;vector<Body> falls;vector<Shot> shots;vector<Dust> sparks;vector<Loot> loot;bool lootDrops=false;
constexpr int NX=92,NY=68;// Frozen records never receive forces or animation updates.
struct Skeleton {array<V,15> x{};V lo,hi;float paint=0;};
struct RestPose { V p; float yaw,seed; int type;bool articulated=false;Skeleton rig{};float settledAt=clockT;bool exposed=false; };
struct Cell{vector<RestPose> frozen;Body top;int layers=0;float h=0;};
Cell terrain[NX*NY];int buried=0;
// A separated binomial filter removes individual cell edges without changing collision heights.
void uploadRelief(){
 static float temp[NX*NY],h[NX*NY],data[NX*NY][4];float peakNow=0;
 auto blur=[](const float* a,int k){return (a[-2*k]+4*a[-k]+6*a[0]+4*a[k]+a[2*k])*.0625f;};
 for(int i=0;i<NX*NY;i++){h[i]=terrain[i].h;peakNow=max(peakNow,h[i]);}
 for(int y=0;y<NY;y++)for(int x=2;x<NX-2;x++){int i=y*NX+x;temp[i]=blur(h+i,1);}
 for(int i=2*NX;i<(NY-2)*NX;i++)h[i]=blur(temp+i,NX);
 for(int i=NX+1;i<NX*(NY-1)-1;i++){
 data[i][0]=h[i];data[i][1]=(h[i+1]-h[i-1])*.625f;data[i][2]=(h[i+NX]-h[i-NX])*.625f;data[i][3]=peakNow;}
 // A conservative internal surface closes small holes between buried
 // layers. A single layer never grows a surface. No collision changes.
 core.clear();
 if(depthStyle&&peakNow>.6f){
 static float inner[NX*NY];
 for(int i=0;i<NX*NY;i++){
 float raw=terrain[i].h;
 int layers=terrain[i].layers;
 float thickness=min(raw-.93f,.27f*layers-.84f);
 inner[i]=max(-.76f,min(thickness,h[i]*.78f-.76f));}
 for(int y=0;y<NY-1;y++)for(int x=0;x<NX-1;x++){
 int i=x+y*NX;float a=inner[i],b=inner[i+1],c=inner[i+NX],d=inner[i+NX+1];
 if(max({a,b,c,d})<.06f)continue;
 float u=x*.8f-35.6f,v=y*.8f-26.6f;
 core.push_back({{u,v,a},{u+.8f,v,b},{u,v+.8f,c},{u+.8f,v+.8f,d},{},-8.f});}}
 ActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,reliefTex);
 glTexSubImage2D(GL_TEXTURE_2D,0,0,0,NX,NY,GL_RGBA,GL_FLOAT,data);ActiveTexture(GL_TEXTURE0);
}
int cell(V p){return clamp(int((p.x+36)*1.25),0,NX-1)+NX*clamp(int((p.y+27)*1.25),0,NY-1);}
bool softCamera=false;
float lift=0,liftRate=0,mapLift=0,mapRate=0;
void smoothAxis(float& x,float& rate,float goal,float dt,float limit){
 const float w=5.5f;
 rate+=dt*(w*w*(goal-x)-2*w*rate);
 rate=clamp(rate,-limit,limit);x+=rate*dt;
 if(abs(x-goal)<.0004f&&abs(rate)<.002f){x=goal;rate=0;}
}
int side();bool akMode();extern float waveAge;
void cameraTick(float dt){
 if(runMode()||stage==CLUB){
 float side=sat((abs(hero.x)-13.f)/18.6f);
 float turn=autoEdge&&!overview?copysignf(23*side*side*(3-2*side),hero.x):0.f;
 // On the hill the view turns so the wave always comes from the top of the screen;
 // in the break it already swings to the next side.
 if(stage==RIDGE&&(autoEdge||camLocked)&&!overview)turn=float(::side())*90.f;
 smoothAxis(edgeTurn,turnRate,turn,dt,stage==RIDGE?140.f:29.f);
 smoothAxis(trackZ,trackSpeed,foot,dt,5.f);
 }
 sizeLift+=(.075f*sat(foot/5.f)-sizeLift)*(1-expf(-dt*3.2f));
 if(stage!=RIDGE)return;
 // Normal elevation is decoupled. Rescue framing only near the top margin.
 float halfH=max(18.f,11.8f*width/height)*height/(width*scaleY);
 float baseY=clamp(hero.y-1,-max(1.f,32-halfH),max(1.f,28-halfH));
 float margin=hero.y-baseY+halfH-4.8f;
 float rescue=max(0.f,slope*foot-margin);
 float target=softCamera?min(.65f,.055f*max(0.f,foot-.65f)):0.f;
 smoothAxis(lift,liftRate,max(target,rescue),dt,rescue>lift+.3f?5.f:1.1f);
}
int wave=1,contacts=0;float waveAge=0,peak=0;
int side(){return wave%2?-1:1;}
constexpr float waveDuration=36;
float layerHeight(int n){
 // 0.38: corpses lie flat; twenty on one spot make the layer twice as thick.
 return n<=0?0.f:.26f+.013f*(n-1);
}
float ground(V p){
 if(stage!=RIDGE)return terrain[cell(p)].h;
 float x=clamp((p.x+36)*1.25f-.5f,0.f,NX-1.001f),y=clamp((p.y+27)*1.25f-.5f,0.f,NY-1.001f);
 int i=int(x)+int(y)*NX;x-=int(x);y-=int(y);
 return (1-y)*((1-x)*terrain[i].h+x*terrain[i+1].h)+y*((1-x)*terrain[i+NX].h+x*terrain[i+NX+1].h);
}
void updateSurface();
float pathHeight(V);
void stamp(V a,V b,V c);void stampStructures();
void sprite(V p,float size,float spin,float u0,float v0,float du,float dv,float r,float g,float b,float a);
float standing(const Guest& e){return e.sole<0?ground(e.p):e.sole;}
float followFloor(float current,float target,float& velocity,float dt,float rise=1.82f){
 if(current<0){velocity=0;return target;}
 float d=target-current;
 // Rising is fast so feet never sink into the heap; falling stays soft.
 float desired=clamp(d*(rise>2?14.f:10.f),-3.9f,rise);
 velocity+=clamp(desired-velocity,-dt*(rise>2?30.f:16.f),dt*(rise>2?45.f:12.f));
 if(abs(d)<.002f&&abs(velocity)<.08f){velocity=0;return target;}
 float step=velocity*dt;
 if(step*d>0&&abs(step)>abs(d)){velocity=0;return target;}
 return max(0.f,current+step);
}
// Meet the slope before the front foot touches it. Never step horizontally
// through a vertical face faster than the actor can gain height.
float ledgeSpeed(V p,V dir,float z,float speed){
 if(z<0||speed<=0)return speed;
 float lip=pathHeight(p+dir*.48f);
 float gap=lip-z;
 if(gap<=.16f)return speed;
 float slopeSpeed=1.68f/max(.24f,gap/.48f);
 return min(speed,slopeSpeed)*clamp(1.f-(gap-.53f)*3.8f,0.f,1.f);
}
float smoothHeight(V p){
 // Averages the support envelope over 30 cm so bodies do not read as stair steps.
 float c=pathHeight(p),a=(pathHeight(p+V{.15f,.15f})+pathHeight(p+V{-.15f,.15f})+pathHeight(p+V{.15f,-.15f})+pathHeight(p+V{-.15f,-.15f}))*.25f;
 return max(c-.08f,.45f*c+.55f*a);}
float floorGoal(V p,V d,float z){
 float here=smoothHeight(p);
 float ahead=smoothHeight(p+d*.48f);
 return max(here,min(z+.54f,ahead-.135f));}
void advanceWave(){wave++;waveAge=stage==RIDGE?-2.2f:0.f;spawnCD=0;}
// Kalashnikov mode: picking the AK keeps the current side flowing with double crowd at 1.5x speed.
bool akMode(){return gun==1&&(stage==RIDGE||stage==FIGHT);}

bool dirty[NX*NY];bool rebuild=true;
void invalidate(int i){
 int x=i%NX,y=i/NX;
 for(int b=max(0,y-3);b<=min(NY-1,y+3);++b)
 for(int a=max(0,x-3);a<=min(NX-1,x+3);++a)dirty[b*NX+a]=true;
 rebuild=true;
}
// Particle skeleton with rigid distance constraints and swept-radius limbs.
struct Link {int a,b;float r;};
constexpr Link limb[]={
 {0,1,.216f},{1,2,.192f},{2,2,.207f},{3,4,.142f},
 {3,5,.108f},{5,7,.088f},{4,6,.108f},{6,8,.088f},
 {9,10,.134f},{9,11,.127f},{11,13,.10f},{10,12,.127f},{12,14,.10f}};
constexpr int M=sizeof(limb)/sizeof(Link);
constexpr float radius[]={.216f,.216f,.207f,.142f,.142f,.108f,.108f,.088f,.088f,.134f,.134f,.127f,.127f,.10f,.10f};
struct Constraint{int a,b;float len,stiff;};
constexpr Constraint lengths[]={
 {0,1,.55f,1},{1,2,.333f,1},{0,2,.87f,.76f},{3,4,.508f,1},
 {1,3,.254f,1},{1,4,.254f,1},{2,3,.419f,.86f},{2,4,.419f,.86f},
 {0,3,.606f,1},{0,4,.606f,1},{9,10,.288f,1},{0,9,.144f,.98f},{0,10,.144f,.98f},
 {1,9,.569f,.9f},{1,10,.569f,.9f},{3,9,.56f,.94f},{4,10,.56f,.94f},
 {3,10,.679f,.9f},{4,9,.679f,.9f},
 {3,5,.338f,1},{4,6,.338f,1},{5,7,.334f,1},{6,8,.334f,1},
 {9,11,.415f,1},{10,12,.415f,1},{11,13,.415f,1},{12,14,.415f,1},
 {9,13,.79f,.14f},{10,14,.79f,.14f},{3,7,.59f,.075f},{4,8,.59f,.075f},
 {0,11,.45f,.2f},{0,12,.45f,.2f},{3,11,.92f,.029f},{4,12,.92f,.029f},
 {2,5,.58f,.017f},{2,6,.58f,.017f}};
struct Moving {float hitAt=-9;bool edgeFall=false;V impulse{};int reaction=0;Skeleton s;array<V,15> vel,prev;float age=0,quiet=0;int look=0;float seed=0;};
vector<Moving> active;
bool physical=true,lab=false,sideView=false;
int demoIndex=0;float demoWait=0;
double prof[8]={};Clock::time_point profT;
#define PROF(i) {auto n_=Clock::now();prof[i]+=chrono::duration<double,milli>(n_-profT).count();profT=n_;}
double physicsMS=0;long long physicsCount=0;int maxLive=0;
float dot3(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
Skeleton shape(V p,V up,V lateral,float twist=0){
 Skeleton r;auto& x=r.x;V front=cross(lateral,up);
 x[0]=p;x[1]=p+up*.55f;x[2]=p+up*.883f;
 for(int i=0;i<2;i++){float j=i?1.f:-1.f;
 x[3+i]=x[1]+lateral*(j*.254f);
 x[5+i]=x[3+i]+lateral*(j*.20f)-up*.25f+front*(j*.08f);
 x[7+i]=x[5+i]+front*.25f-up*.16f+lateral*(j*.13f);
 x[9+i]=p+lateral*(j*.144f);
 x[11+i]=x[9+i]-up*.39f+lateral*(.065f*j)+front*(.10f+j*twist);
 x[13+i]=x[11+i]-up*.394f+lateral*(.07f*j)+front*(-.11f+j*twist);}
 return r;
}
void extents(Skeleton& r){
 r.lo=r.hi=r.x[0];
 for(int i=0;i<15;i++){V p=r.x[i];float a=radius[i];
 r.lo={min(r.lo.x,p.x-a),min(r.lo.y,p.y-a),min(r.lo.z,p.z-a)};
 r.hi={max(r.hi.x,p.x+a),max(r.hi.y,p.y+a),max(r.hi.z,p.z+a)};}}
bool femaleLook(int id){return id==1||id==4||id==5||id==8;}
float heightScale(int id){return id==0?1.36f:id==10?1.31f:femaleLook(id)?1.24f:1.19f;}
float widthScale(int id){return id==0?1.73f:id==10?1.56f:femaleLook(id)?1.59f:1.46f;}
int guestFrame(int id,float seed){
 int motion=showroom?clip:stage==CLUB||stage==MENU?1:(id%3==0?3:2);
 const int starts[]={0,60,90,118,168,200},counts[]={60,30,28,20,32,36};
 return cyc(starts[motion],counts[motion],clockT*(motion?30:24)+abs(seed)*4);}
float hitGlow(float at){float t=clockT-at;return t<0||t>.17f?0.f:t<.05f?1.f:1-(t-.05f)/.12f;}
bool bloodFade=false,bodyFade=false;
bool keepBodies();// 0.51: from FALL-5 s to the end of the set nothing disappears (the dead must rise)
float bloodLife(){return keepBodies()?1e9f:bloodFade?3.f:bodyFade?10.f:1e9f;}
float twitch(const Guest& g){float h=sinf(floorf(clockT*9+g.seed*7)*12.9898f+g.seed*78.2f)*43758.5f;return h-floorf(h);}
int bodyFrame(const Guest& g){
 animFrac=0;
 if(g.undead==1)return lin(STANDF,36,sat((g.ut-.9f)/2.6f)*35);
 if(g.undead==2)return cyc(60,30,clockT*24+abs(g.seed)*4);
 if(g.air>0)return TRIPF+9;
 if(stage!=RIDGE&&stage!=FIGHT)return guestFrame(g.type,g.seed);
 if(g.roll>0)return lin(200,36,(1-g.roll/.78f)*36);
 if(g.trip>0){float el=TRIPT-g.trip;int f0=g.tripKind?SLIPF:TRIPF,n0=g.tripKind?28:30;
 if(el<1.f)return lin(f0,n0,el*n0);if(el<1.4f)return f0+n0-1;return lin(STANDF,36,(el-1.4f)/1.2f*36);}
 if(g.mount>0)return cyc(CLIMBF,36,(clockT*1.3f+abs(g.seed))*36);
 if(g.crouched&&g.climb<=.97f)return cyc(CRAWLF,30,(g.phase+abs(g.seed)*.31f)*30);
 if(g.climb>.97f)return cyc(CLIMBF,36,(g.phase+abs(g.seed)*.31f)*36);
 if(g.climb<-.74f)return cyc(SLIDEF,16,clockT*14+abs(g.seed)*5);
 int start=g.crouched?168:(g.type%3==0?118:90);
 int n=g.crouched?32:(g.type%3==0?20:28);
 return cyc(start,n,(g.phase+abs(g.seed)*.31f)*n);}
int rigFull=0,rigCoarse=0;
void rigMesh(const Skeleton& sk,int look,int cloth,float fade=0){
 int sex=femaleLook(look),row=boneRows.size()/120;
 if(row>=16384)return;
 // Distance LOD for corpses: the coarse crowd mesh (150 vertices instead of 892) away from the view centre.
 bool coarse=farLOD&&!lab&&playView&&(fpsView?(sk.x[0]-eyePos).len()>heapLOD*1.4f:(sk.x[0]-hero).len()>heapLOD*topZoom);
 auto& mesh=meshOf(bodyOf(look),lab?0:coarse?2:1);(coarse?rigCoarse:rigFull)++;
 auto& x=sk.x;auto& rest=mesh.anchors[138];
 V up=(x[1]-x[0]).unit(),side=(x[4]-x[3]).unit(),front=cross(side,up).unit();
 side=cross(up,front).unit();
 for(int k=0;k<10;k++){
 int i=k<2?0:k<6?3+k-2:9+k-6;
 V a=front,b=side,c=up,O=x[i],R=rest[i];
 float width=widthScale(look)*.91f;
 if(k==0){a=a*width;b=b*width;c=c*(.55f/(rest[3].z-rest[0].z));}
 else if(k==1){O=x[2];R=rest[2];a=a*width;b=b*width;c=c*heightScale(look);}
 else {
 V axis=x[i+2]-x[i];float length=axis.len();axis=axis.unit();
 V f=front-axis*dot3(front,axis);
 if(f.len()<.15f)f=up-axis*dot3(up,axis);
 a=f.unit()*width;
 if(k<6){b=axis*((k%2?1.f:-1.f)*length/abs(rest[i+2].y-rest[i].y));c=cross(a,b).unit()*width;}
 else{c=axis*(-length/abs(rest[i+2].z-rest[i].z));b=cross(c,a).unit()*width;}
 }
 V t=O-a*R.x-b*R.y-c*R.z;
 for(float v:{a.x,b.x,c.x,t.x,a.y,b.y,c.y,t.y,a.z,b.z,c.z,t.z})boneRows.push_back(v);
 }
 mesh.poses[138].push_back({{fade,0,0},X,{float(sex),1,0},Z,rgb(cloth),-1000.f-row,{0,0,blood?sk.paint:0.f},0.f,instHit});
}
float shove(float distance){
 float t=sat((distance-.85f)/11.4f);return 4.9f-3.85f*t*t*(3-2*t);
}
void drop(Guest g,V push,int style){
 V u=push.len()>.1?push.unit():dir(g.angle),v=cross(Z,u);
 V p=g.p+Z*(.93f+standing(g));
 Moving b;b.hitAt=g.hitAt;b.impulse=push;b.reaction=style;b.s=shape(p,Z,v,sinf(g.seed)*.14f);b.look=g.type;b.seed=g.seed;b.s.paint=g.paint;
 V facing=dir(g.angle),lat=cross(Z,facing);
 auto& pose=meshOf(bodyOf(g.type),1).anchors[bodyFrame(g)];
 for(int i=0;i<15;i++){auto q=pose[i];
 b.s.x[i]=g.p+Z*(standing(g)+q.z*heightScale(g.type))+(facing*q.x-lat*q.y)*widthScale(g.type);}
 p=b.s.x[0];
 for(int i=0;i<15;i++){V r=b.s.x[i]-p;
 if(style==3)b.vel[i]=push+Z*(-1.7f)+u*(r.z*1.1f)+v*(r.z*.68f*sinf(g.seed));
 else b.vel[i]=push*.81f+Z*(style==4?5.75f:style==2?.24f*push.len():.32f)+u*(r.z*(style==4?6.f:style==2?1.12f+.23f*push.len():3.35f))+v*(r.z*1.75f*sinf(g.seed));}
 active.push_back(b);
}
struct Potion{V p;float age;};vector<Potion> potions;
void gibKill(int j,V push);void spawnGem(V p,int value);void addPool(V p,float scale);bool forceGib=false;
void lockPose(Moving& b){
 extents(b.s);V p=b.s.x[0];int k=cell(p);auto& c=terrain[k];invalidate(k);
 {float want=.013f*c.layers,down=b.s.lo.z-want;if(down>0){for(auto& x:b.s.x)x.z-=down;extents(b.s);}addPool(p,1.f);}
 RestPose r{p,0,b.seed,b.look};r.articulated=true;r.rig=b.s;
 c.frozen.push_back(r);c.top.g={p,{},b.look,b.seed,0,1};
 if(c.layers++)buried++;c.h=layerHeight(c.layers);peak=max(peak,c.h);
}
struct Pair{Moving* a;Moving* b;const Skeleton* fixed;int i,j;};
vector<Pair> pairs;
bool overlap(const Skeleton& a,const Skeleton& b){
 return a.hi.x+.06f>b.lo.x&&b.hi.x+.06f>a.lo.x&&a.hi.y+.06f>b.lo.y&&b.hi.y+.06f>a.lo.y&&a.hi.z+.06f>b.lo.z&&b.hi.z+.06f>a.lo.z;
}
void collect(Moving& a,Moving* b,const Skeleton& s){
 if(!overlap(a.s,s))return;
 for(int i=0;i<M;i++){auto l=limb[i];V p=a.s.x[l.a],q=a.s.x[l.b];
 V c=(p+q)*.5f,d=(q-p)*.5f;float e=l.r+.048f;
 // Limb box against the other skeleton's box first: most limbs touch nothing.
 float reach=e+.2f;
 if(c.x+abs(d.x)+reach<s.lo.x||c.x-abs(d.x)-reach>s.hi.x||c.y+abs(d.y)+reach<s.lo.y||c.y-abs(d.y)-reach>s.hi.y||c.z+abs(d.z)+reach<s.lo.z||c.z-abs(d.z)-reach>s.hi.z)continue;
 for(int j=0;j<M;j++){
 auto m=limb[j];V u=s.x[m.a],v=s.x[m.b];float pad=e+m.r;
 if(abs(c.x-(u.x+v.x)*.5f)>pad+abs(d.x)+.5f*abs(u.x-v.x))continue;
 if(abs(c.y-(u.y+v.y)*.5f)>pad+abs(d.y)+.5f*abs(u.y-v.y))continue;
 if(abs(c.z-(u.z+v.z)*.5f)>pad+abs(d.z)+.5f*abs(u.z-v.z))continue;
 pairs.push_back({&a,b,&s,i,j});}}
}
// Parameter pair on two finite line segments (also works for a sphere).
float closest(const Skeleton& a,const Skeleton& b,int i,int j,V& delta,float& t,float& u){
 auto l=limb[i],m=limb[j];V p=a.x[l.a],q=b.x[m.a],d=a.x[l.b]-p,e=b.x[m.b]-q,w=p-q;
 float A=dot3(d,d),B=dot3(d,e),C=dot3(e,e),D=dot3(d,w),E=dot3(e,w),den=A*C-B*B;
 t=den>1e-9f?sat((B*E-C*D)/den):0;
 u=C>1e-9f?sat((B*t+E)/C):0;
 if(A>1e-9f)t=sat((B*u-D)/A);
 delta=w+d*t-e*u;return dot3(delta,delta);
}
void separate(Pair r){
 float t,u;V n;float dd=closest(r.a->s,*r.fixed,r.i,r.j,n,t,u);
 auto l=limb[r.i],m=limb[r.j];float gap=l.r+m.r+.007f;
 if(dd>=gap*gap)return;
 float d=sqrtf(dd);n=d<1e-6f?Z:n*(1/d);
 float k=t*t+(1-t)*(1-t)+(r.b?u*u+(1-u)*(1-u):0);
 V push=n*(min(.085f,gap-d)/k);
 auto& x=r.a->s.x;x[l.a]+=push*(1-t);x[l.b]+=push*t;
 if(r.b){auto& y=r.b->s.x;y[m.a]+=push*(u-1);y[m.b]+=push*(-u);}
}
void solveBones(Moving& b){
 auto& x=b.s.x;
 for(auto l:lengths){
 V d=x[l.b]-x[l.a];float f=d.len();if(f<1e-6f)continue;
 V correction=d*(.5f*l.stiff*(1-l.len/f));x[l.a]+=correction;x[l.b]+=correction*-1;}
 // Keep the legs and arms from folding through the torso.
 for(auto l:{Constraint{11,12,.22f,1},Constraint{13,14,.20f,1},Constraint{2,7,.31f,1},Constraint{2,8,.31f,1},Constraint{0,7,.31f,1},Constraint{0,8,.31f,1},Constraint{0,13,.49f,1},Constraint{0,14,.49f,1},Constraint{1,11,.46f,1},Constraint{1,12,.46f,1}}){
 V d=x[l.b]-x[l.a];float f=d.len();if(f>1e-6f&&f<l.len){V v=d*(.5f*(1-l.len/f));x[l.a]+=v;x[l.b]+=v*-1;}}
}
void simulate(float dt){
 if(active.empty())return;
 auto start=Clock::now();profT=start;
 maxLive=max(maxLive,int(active.size()));
 for(auto& b:active){b.age+=dt;b.prev=b.s.x;
 for(int i=0;i<15;i++){b.vel[i].z-=dt*(b.age>.4f&&i!=0&&i<9?19.f:13.5f);b.s.x[i]+=b.vel[i]*dt;}extents(b.s);}
 pairs.clear();
 for(int i=0;i<int(active.size());i++){
 auto& a=active[i];for(int j=0;j<i;j++)collect(a,&active[j],active[j].s);
 V m=a.s.lo-V{.7f,.7f,0},n=a.s.hi+V{.7f,.7f,0};
 int k=cell(m),endCell=cell(n);
 for(int y=k/NX;y<=endCell/NX;y++)for(int x=k%NX;x<=endCell%NX;x++){
 auto& c=terrain[y*NX+x];if(!c.layers||c.h+.1f<a.s.lo.z)continue;
 for(const auto& r:c.frozen)if(r.rig.hi.z+.1f>=a.s.lo.z&&r.rig.lo.z<=a.s.hi.z+.1f)collect(a,nullptr,r.rig);}
 }
 PROF(7);int iterations=active.size()>48?3:active.size()>24?5:7;
 for(int it=0;it<iterations;it++){
 for(auto& b:active)solveBones(b);
 for(auto& r:pairs)separate(r);
 for(auto& b:active)for(int i=0;i<15;i++){
 auto& x=b.s.x[i];x.x=clamp(x.x,-31.95f,31.95f);x.y=clamp(x.y,-22.9f,22.9f);x.z=max(radius[i],x.z);}
 }
 // Apply contact friction after projection. Idle poses cost no solver iterations.
 for(int i=int(active.size())-1;i>=0;i--){auto& b=active[i];float energy=0;bool contact=false;
 for(int j=0;j<15;j++){
 V v=(b.s.x[j]-b.prev[j])*(1/dt);float speed=v.len();
 if(speed>14)v=v*(14/speed);
 // Initial pose fitting can produce lateral drift before the first step.
 if(b.age<.012f&&b.reaction>=2&&stage!=BENCH){
 float k=b.reaction==3?.08f:.19f;
 v.x=v.x*k+b.impulse.x*(1-k);v.y=v.y*k+b.impulse.y*(1-k);
 v.z=b.reaction==3?min(-.7f,v.z*.2f-1.2f):b.reaction==4?5.35f+v.z*.16f:.18f*b.impulse.len()+v.z*.095f;
 }
 bool touch=b.s.x[j].z<radius[j]+.002f||v.z>b.vel[j].z+.025f;
 if(b.s.x[j].z<radius[j]+.002f){v.x*=.68f;v.y*=.68f;}
 if(touch)contact=true;
 // Supported points lose energy fast; hanging limbs keep sagging under gravity.
 b.vel[j]=v*(b.age<.58f?.989f:touch?.94f:.988f);energy+=dot3(v,v);}
 if(contact&&energy<1.2f)b.quiet+=dt;else b.quiet=0;
 if((b.quiet>.45f&&b.age>1.3f)||(b.age>4.5f&&contact&&energy<10.f)){
 lockPose(b);b=active.back();active.pop_back();}
 }
 physicsMS+=chrono::duration<double,milli>(Clock::now()-start).count();physicsCount++;
}
void demoDrop(int j){
 Moving b;V axis=j==2?Y:X;
 V center={0,(j==0?-.51f:j==1?.51f:0.f),j==2?1.85f:.92f};
 b.look=j==2?5:j==1?6:1;b.s=shape(center,axis,cross(Z,axis));
 for(auto& v:b.vel)v=Z*-.38f;
 active.push_back(b);
}


void land(Body b,bool spill=false){
 int idx=cell(b.g.p);
 // Preserve world x/y. No teleport to a cell centre on the last frame.
 invalidate(idx);auto& c=terrain[idx];b.age=2;b.tilt=pi/2;b.base=.013f*c.layers;b.g.p.z=b.base;if(!spill)addPool(b.g.p,1.f);
 b.spin=0;b.v={};b.g.v={};b.g.climb=0;
 c.frozen.push_back({b.g.p,b.g.angle,b.g.seed,b.g.type});
 auto& r=c.frozen.back();r.rig=shape(r.p+Z*.23f,dir(r.yaw),cross(Z,dir(r.yaw)));r.rig.paint=b.g.paint;extents(r.rig);
 if(c.layers)buried++;c.top=b;c.layers++;c.h=layerHeight(c.layers);peak=max(peak,c.h);}
void burst(V p,int color,int n=10){for(int i=0;i<n&&sparks.size()<1300;i++)
 sparks.push_back({p,dir(rnd(0,6.28))*rnd(1,6)+Z*rnd(1,6),rnd(.17,.57),i%3?color:gold});}
void knock(int i,V push,int style){
 Guest g=guests[i];guests[i]=guests.back();guests.pop_back();
 if(physical&&active.size()<72){drop(g,push,style);return;}
 if(falls.size()>=32){land(falls.front());falls.erase(falls.begin());}
 Body b;b.g=g;b.g.p.z=standing(g);b.style=style;b.v=push+Z*(style==4?5.7f:style==2?.31f*push.len():style==3?-1.2f:.6f);b.spin=rnd(-2.3,2.3);b.g.angle=atan2f(push.y,push.x);falls.push_back(b);}
void toss(Guest g,V push,float up){
 if(falls.size()>=48){land(falls.front());falls.erase(falls.begin());}
 Body b;b.g=g;b.style=2;b.v=push+Z*up;b.spin=rnd(-3,3);falls.push_back(b);}
// 0.38: portals the crowd runs out of (left and right walls, far wall).
bool ceilingSound=true;float roomEcho=.45f,weaponEcho=.6f,roomSizeV=.7f,monsterSpeed=1;
void applyAudio(){mix::roomSend=roomEcho;mix::weaponSend=weaponEcho;mix::roomSize=roomSizeV;mix::ceiling=ceilingSound;}
// 0.46: listen from above the club ceiling (audio/ceiling, set1_ceiling.mp3)
float volMusic=1,volShots=1,volFx=1,volZombie=1,strobeDark=.6f,flashGain=1;bool strobeOn=true;
const float HERO_RING=1.17f;
float portalFill[8]={};bool shovelOn=false;float scoopT=-1,equipT=0;int scoopTotal=0;
const V portalAt[8]={{-34.6f,-14,0},{-34.6f,0,0},{-34.6f,14,0},{34.6f,-14,0},{34.6f,0,0},{34.6f,14,0},{-15,25.8f,0},{15,25.8f,0}};
void addGuest(bool inside=false){
 int edge=rng()%3,look=rng()%10;V p;
 if(inside)p={rnd(-15,15),rnd(-20,1),0};
 int door=-1;
 if(!inside){door=rng()%8;if(stage!=RIDGE){for(int k=0;k<10&&rnd()<portalFill[door];k++)door=rng()%8;if(rnd()<portalFill[door])return;}
 const V& q=portalAt[door];p=q+V{q.x>0?-1.2f:q.x<0?1.2f:rnd(-1.5,1.5),q.y>20?-1.2f:rnd(-1.4,1.4),0};}
 if(stage==RIDGE&&!inside){float best=1e9;V w{};for(auto& q:portalAt)if(q.x*side()>0&&fabsf(q.y-hero.y)<best){best=fabsf(q.y-hero.y);w=q;}
 p={side()*33.f,clamp(w.y+rnd(-1.4,1.4),-21.5f,21.5f)};}
 guests.push_back({p,{},look,rnd(0,6.28),rnd(0,6.28),look==0?3:1});
 if(door>=0&&stage!=RIDGE&&portalFill[door]>.3f){auto& g=guests.back();g.door=door;g.ut=portalFill[door]>=.7f?10.f:3.5f*portalFill[door];
 if(portalFill[door]>=.7f)for(auto& o:guests)if(&o!=&g&&o.door==door&&o.ut>0){g.ut+=o.ut;}}
}
// Plug: mass of bodies in a 3 m circle at each portal mouth; 60 bodies fill it.
V portalMouth(int i){const V& q=portalAt[i];return q+(q.x>0?V{-1.6f,0,0}:q.x<0?V{1.6f,0,0}:V{0,-1.6f,0});}
void updatePortals(){
 for(int i=0;i<8;i++){V m=portalMouth(i);float sum=0;
 int cx=int((m.x+36)*1.25f),cy=int((m.y+27)*1.25f);
 for(int j=max(0,cy-4);j<=min(NY-1,cy+4);j++)for(int k=max(0,cx-4);k<=min(NX-1,cx+4);k++){
 V c{(k+.5f)*.8f-36,(j+.5f)*.8f-27,0};if(V{c.x-m.x,c.y-m.y,0}.len()<=3)sum+=terrain[j*NX+k].layers;}
 portalFill[i]=sat(sum/60.f);}}
// 7: a zombie that breaks out shoves one body of the plug out into the hall.
void toss(Guest g,V push,float up);
void breakOut(int door){V m=portalMouth(door);int k=cell(m);
 for(int t=0;t<9&&terrain[k].frozen.empty();t++)k=cell(m+V{rnd(-2,2),rnd(-2,2),0});
 auto& c=terrain[k];if(c.frozen.empty())return;RestPose r=c.frozen.back();c.frozen.pop_back();if(--c.layers)buried--;c.h=layerHeight(c.layers);invalidate(k);
 V out=(V{0,0,0}-m);out.z=0;out=out.unit();Guest g{};g.p={r.p.x,r.p.y,.2f};g.type=r.type;g.seed=r.seed;g.angle=rnd(0,6.28f);toss(g,out*3.f,2.f);}
// Plough: bodies in front of the blade are carried along ahead of it, like the Kärcher.
void plough(V u){
 V l=cross(Z,u);int moved=0;
 int cx=clamp(int((hero.x+36)*1.25f),0,NX-1),cy=clamp(int((hero.y+27)*1.25f),0,NY-1);
 for(int j=max(0,cy-3);j<=min(NY-1,cy+3);j++)for(int i=max(0,cx-3);i<=min(NX-1,cx+3);i++){int k=j*NX+i;auto& c=terrain[k];
 for(int r=int(c.frozen.size())-1;r>=0&&moved<14;r--){V d=c.frozen[r].p-hero;d.z=0;float f=dot3(d,u),sd=dot3(d,l);
 if(f<.35f||f>1.3f||fabsf(sd)>.85f)continue;
 RestPose b=c.frozen[r];c.frozen.erase(c.frozen.begin()+r);if(--c.layers)buried--;
 c.h=stage==RIDGE?0.f:layerHeight(c.layers);if(stage==RIDGE)for(auto& q:c.frozen)c.h=max(c.h,q.rig.hi.z);invalidate(k);
 V to=hero+u*(1.32f+rnd(0,.18f))+l*clamp(sd,-.8f,.8f);to.z=0;to.x=clamp(to.x,-35.f,35.f);to.y=clamp(to.y,-25.f,26.f);
 V dl=to-b.p;dl.z=0;b.p+=dl;for(auto& x:b.rig.x)x+=dl;extents(b.rig);
 int k2=cell(b.p);auto& c2=terrain[k2];c2.frozen.push_back(b);if(c2.layers)buried++;c2.layers++;
 c2.h=stage==RIDGE?max(c2.h,b.rig.hi.z):layerHeight(c2.layers);c2.top.g={b.p,{},b.type,b.seed,b.yaw,1};invalidate(k2);moved++;}}}
int sealedPortals(){int n=0;for(float f:portalFill)n+=f>=1;return n;}
// The shovel takes up to five top bodies in front of the hero and throws them about four metres ahead.
void toss(Guest g,V push,float up);
int scoop(){
 V u=dir(aim),l=cross(Z,u);int taken=0;
 for(;taken<5;taken++){
 int bk=-1,bi=-1;float bz=-1;
 int cx=clamp(int((hero.x+36)*1.25f),0,NX-1),cy=clamp(int((hero.y+27)*1.25f),0,NY-1);
 for(int j=max(0,cy-3);j<=min(NY-1,cy+3);j++)for(int i=max(0,cx-3);i<=min(NX-1,cx+3);i++){auto& c=terrain[j*NX+i];
 for(int r=0;r<int(c.frozen.size());r++){V d=c.frozen[r].p-hero;d.z=0;float f=dot3(d,u),s=fabsf(dot3(d,l));
 float dd=sqrtf(f*f+s*s);if(dd>1.6f||f<dd*cosf(50*pi/180))continue;if(c.frozen[r].rig.hi.z>bz){bz=c.frozen[r].rig.hi.z;bk=j*NX+i;bi=r;}}}
 if(bk<0)break;
 auto& c=terrain[bk];RestPose r=c.frozen[bi];c.frozen.erase(c.frozen.begin()+bi);if(--c.layers)buried--;
 if(stage!=RIDGE)c.h=layerHeight(c.layers);else{c.h=0;for(auto& q:c.frozen)if(q.rig.hi.z>c.h){c.h=q.rig.hi.z;c.top.g={q.p,{},q.type,q.seed,q.yaw,1};}}
 invalidate(bk);
 Guest g{};g.p={r.p.x,r.p.y,max(.1f,r.rig.lo.z)};g.type=r.type;g.seed=r.seed;g.angle=aim+rnd(-.5f,.5f);g.paint=r.rig.paint;
 toss(g,u*rnd(6.6f,7.6f)+l*rnd(-.8f,.8f),rnd(2.f,2.6f));}
 for(auto& e:guests){if(e.undead||e.air>0)continue;V d=e.p-hero;d.z=0;float f=dot3(d,u),dd=d.len();
 if(dd<=1.6f&&f>=dd*cosf(50*pi/180)){V p=e.p+u*1.5f;p.x=clamp(p.x,-35.f,35.f);p.y=clamp(p.y,-25.f,26.f);e.p=p;e.ut=max(e.ut,.5f);}}
 scoopTotal+=taken;return taken;}

// 0.41: the set follows the track audio/tracks/set1.mp3. Times measured on the master: drop 0:30.49, second wave 1:30.74 (crash),
// break 2:01.47 (bass stops), second drop 3:33.35, end of the music 5:04.4.
namespace cueT{constexpr float DROP1=30.49f,WAVE2=90.74f,FALL=121.47f,RISE=140.f,SMOKE=190.f,LIFT=205.f,SOUL=213.35f,FINISH=304.4f;}
bool setOn=false,setAudio=false,setOpen=false;float setT=0,setPrev=0,setRingPh=0,setPend=0,setRiseAcc=0;
bool keepBodies(){return setOn&&setT>=cueT::FALL-5.f;}
float setU[8]={0,-1,0,0,0,5,0,0};V muzzleP{};float muzzleI=0;
float ease01(float x){x=sat(x);return x*x*(3-2*x);}
wstring trackPath(){wchar_t p[MAX_PATH];GetModuleFileNameW(nullptr,p,MAX_PATH);wstring d(p);return d.substr(0,d.find_last_of(L"\\")+1)+(ceilingSound?L"audio\\tracks\\set1_ceiling.mp3":L"audio\\tracks\\set1.mp3");}
void setHalt(){if(mix::running){mix::trackPlay=false;setAudio=false;return;}if(setAudio){mciSendStringW(L"pause set1",nullptr,0,nullptr);setAudio=false;}}
void setPlay(){
 if(mix::running){if(!mix::trackReady)return;mix::trackPos=(long long)(setT*mix::SR);mix::musicGain=volMusic;mix::trackPlay=true;setAudio=true;return;}
 if(!setOpen){wstring c=L"open \""+trackPath()+L"\" type mpegvideo alias set1";
 if(mciSendStringW(c.c_str(),nullptr,0,nullptr)!=0)return;
 mciSendStringW(L"set set1 time format milliseconds",nullptr,0,nullptr);setOpen=true;}
 wstring c=L"play set1 from "+to_wstring(int(setT*1000));setAudio=mciSendStringW(c.c_str(),nullptr,0,nullptr)==0;
 wstring vc=L"setaudio set1 volume to "+to_wstring(int(clamp(volMusic,0.f,1.f)*1000));mciSendStringW(vc.c_str(),nullptr,0,nullptr);}
// Two thirds of a wave drop from the ceiling onto the floor, the rest run out of the portals.
void setSpawn(int n){
 for(int i=0;i<n&&guests.size()<520;i++){if(i%3==2){addGuest();continue;}addGuest(true);auto& g=guests.back();
 V q{};for(int k=0;k<10;k++){q={rnd(-31,31),rnd(-21,23),0};if(V{q.x-hero.x,q.y-hero.y,0}.len()>7)break;}
 g.p=q;g.air=rnd(5.5f,9.5f);g.airV=-rnd(0,3);}}
// The top body of a random pile leaves the heap and becomes a guest again.
bool raiseCorpse(int state){
 for(int tries=0;tries<400;tries++){
 int k=rng()%(NX*NY);auto& c=terrain[k];if(!c.layers||c.frozen.empty())continue;
 int at=0;for(int j=1;j<int(c.frozen.size());j++)if(c.frozen[j].rig.hi.z>c.frozen[at].rig.hi.z)at=j;
 RestPose r=c.frozen[at];c.frozen.erase(c.frozen.begin()+at);
 if(--c.layers)buried--;
 if(stage!=RIDGE)c.h=layerHeight(c.layers);else{c.h=0;for(auto& q:c.frozen)if(q.rig.hi.z>c.h){c.h=q.rig.hi.z;c.top.g={q.p,{},q.type,q.seed,q.yaw,1};}}
 invalidate(k);
 Guest g{};g.p={r.p.x,r.p.y,0};g.type=r.type;g.seed=r.seed;g.angle=r.yaw;g.life=r.type==0?3:1;g.undead=state;g.sole=ground(g.p);
 guests.push_back(g);burst(V{r.p.x,r.p.y,r.rig.hi.z+.1f},0xe8dcc8,7);
 return true;}
 return false;}
int undeadCount(int state){int n=0;for(auto& g:guests)n+=state?g.undead==state:g.undead!=0;return n;}
void setTick(float dt){
 using namespace cueT;
 setPrev=setT;
 if(mix::running&&!setAudio&&mix::trackReady&&setOn&&stage==FIGHT&&sound&&!pauseGame&&!testing&&!freezeScene)setPlay();
 if(setAudio&&mix::running)setT=float(mix::trackPos.load())/mix::SR;
 else if(setAudio){wchar_t b[64]={};float m=-1;if(mciSendStringW(L"status set1 position",b,64,nullptr)==0)m=float(_wtof(b))/1000.f;setT=m>0?m:setT+dt;}
 else setT+=dt;
 if(setT<setPrev)setPrev=setT;
 float t=setT;auto hit=[&](float c){return setPrev<c&&t>=c;};
 setRingPh+=dt*(t<DROP1?.3f+.9f*sat(t/DROP1)*sat(t/DROP1):(t>WAVE2-10&&t<WAVE2)?.9f:.35f);
 if(hit(DROP1)){setPend+=170;cue(36,1);shakeAmp=min(1.3f,shakeAmp+.8f);}
 if(hit(WAVE2)){setPend+=260;cue(36,1);shakeAmp=min(1.3f,shakeAmp+.8f);}
 // 2:02: the bass stops and everybody drops dead where they stand.
 if(hit(FALL)){setPend=0;while(!guests.empty())knock(int(guests.size())-1,dir(rnd(0,6.28f))*1.2f,1);cue(44,1);}
 // 3:25: everybody who got up, plus fresh bodies from the piles, is lifted like a puppet.
 if(hit(LIFT)){for(auto& g:guests)if(g.undead){g.undead=3;g.ut=0;}
 for(int n=undeadCount(3);n<200;n++)if(!raiseCorpse(3))break;cue(5,.9f);}
 // 3:33: the soul flash, then they drop and run again.
 if(hit(SOUL)){for(auto& g:guests)if(g.undead==3){V c=g.p+Z*(standing(g)+g.air+1.3f);
 glows.push_back({c,0,1.1f,4.2f,0xfff6e0,.6f});burst(c,0xfff6e0,4);g.undead=0;g.airV=0;g.ut=0;}
 setPend+=120;cue(41,1);cue(6,1);shakeAmp=min(1.3f,shakeAmp+1.f);}
 if(!crowdStop){
 float rate=(t>DROP1+2&&t<75)?3.f:(t>WAVE2+2&&t<FALL-3)?5.f:(t>SOUL+3&&t<FINISH-4)?6.f:0.f;
 spawnCD-=dt;if(rate>0&&spawnCD<=0&&guests.size()<500){addGuest();spawnCD=1/rate;}
 if(setPend>=1){int k=min(int(setPend),max(1,int(dt*160)));setSpawn(k);setPend-=k;}
 if(t>RISE&&t<LIFT){float k=sat((t-RISE)/(LIFT-RISE));setRiseAcc+=dt*(.3f+5.f*k*k);
 int up=undeadCount(0);while(setRiseAcc>=1){setRiseAcc-=1;if(up<200&&raiseCorpse(1))up++;}}}
 for(auto& g:guests){
 if(g.air>0&&g.undead!=3){g.airV-=22*dt;g.air+=g.airV*dt;if(g.air<=0){g.air=0;g.airV=0;}}
 if(!g.undead)continue;
 g.ut+=dt;g.v={};
 if(g.undead==1&&g.ut>3.4f){g.undead=2;g.ut=0;}
 if(g.undead==3){float goal=1.3f+2.2f*ease01((t-LIFT)/7.f)+.25f*sinf(clockT*1.7f+g.seed*3);
 g.air+=(goal-g.air)*min(1.f,dt*1.2f);g.angle+=dt*.25f*(g.seed>3?1:-1);}}
 if(t>LIFT&&t<SOUL)shakeAmp=max(shakeAmp,.1f+.25f*sat((t-LIFT)/8));
 // Light: x darkness, y countdown, z ring phase, w flash; then smoke, spot radius, ring strength, time.
 float dark=0,count=-1,flash=0,smoke=0,ring=0,spotR=4.5f;
 auto strobe=[&](float a){return strobeOn&&fmodf((t-a)*13,1.f)<.45f?.6f:0.f;};
 if(t<DROP1){dark=.93f*ease01(t/9);count=min(30.f,ceilf(DROP1-t));ring=1;spotR=6.5f-2.5f*sat(t/DROP1);}
 else if(t<DROP1+1.3f)flash=strobe(DROP1);
 if(t>WAVE2-10&&t<WAVE2){dark=.62f*sat((t-WAVE2+10)/2);count=ceilf(WAVE2-t);ring=.8f;}
 else if(t>=WAVE2&&t<WAVE2+1.3f)flash=strobe(WAVE2);
 if(t>=FALL&&t<SOUL){dark=.42f*sat((t-FALL)/3)+.2f*sat((t-RISE)/(LIFT-RISE));if(t>LIFT){dark=.55f;ring=.6f;spotR=7;}}
 if(t>=SMOKE&&t<SOUL+10)smoke=.75f*sat((t-SMOKE)/8)*(t>SOUL?1-sat((t-SOUL)/8):1.f);
 if(t>=SOUL&&t<SOUL+1.f)flash=.385f*expf(-(t-SOUL)*5.f);
 // After the soul flash: 32 beats of strobe from above on the beat grid (0.4751 s, measured on the master); between hits the room is 60% darker.
 if(strobeOn&&t>=SOUL+1.f&&t<SOUL+1.f+32*.4751f){float ph=fmodf((t-213.375f)/.4751f,1.f),k=expf(-ph*.4751f*22.f);dark=strobeDark*(1-k);flash=.18f*k;spotR=0;}
 float u[8]={dark,count,setRingPh,flash,smoke,spotR,ring,clockT};memcpy(setU,u,sizeof u);}
void setUniforms(GLuint p){bool on=setOn&&stage==FIGHT&&playView;Uniform4f(GetUniformLocation(p,"setL"),on?setU[0]:0,on?setU[1]:-1,setU[2],on?setU[3]:0);
 Uniform4f(GetUniformLocation(p,"setM"),on?setU[4]:0,setU[5],setU[6],setU[7]);
 Uniform4f(GetUniformLocation(p,"muz"),muzzleP.x,muzzleP.y,muzzleP.z,playView?muzzleI*flashGain:0);}
void beginMode(Stage s);void music();
void startSet(){beginMode(FIGHT);guests.clear();setOn=true;setT=setPrev=setRingPh=setPend=setRiseAcc=0;spawnCD=0;
 float u[8]={0,30,0,0,0,6.5f,1,0};memcpy(setU,u,sizeof u);music();}
vector<double> samples;string gpu;float meanFPS=0,p99=0,fps=0;int benchW=0,benchH=0;bool benchFX;
// Each lane carries the count of the full stack, with explicit poses on its surface.
struct Load {int count=0;array<Body,9> poses{};};
Load load[11];int pushed=0,spilled=0,removed=0,collected=0;
int overTop=0;
constexpr float bladeH=2.76f;
float heapHeight(int n){return min(4.6f,.26f+.16f*min(18,n)+.038f*max(0,n-18));}
struct Slide{Body b;V from,to;float t;bool overhead=false;float duration,arc,spin;};
vector<Slide> slide;
void clearLoad(){overTop=0;for(auto& l:load)l=Load{};pushed=spilled=removed=collected=0;}
void scatter(Body b,V start,int side,bool over){
 float duration=rnd(.48f,.88f),out=rnd(1.15f,5.1f);
 V dest=start+V{rnd(-1.85f,3.55f),over?rnd(-4.6f,4.6f):side*out};
 dest.x=clamp(dest.x,-33.f,33.f);dest.y=clamp(dest.y,-23.f,23.f);
 dest.z=ground(dest);float spin=rnd(2.f,10.f)*(rnd()<.5f?-1.f:1.f);
 slide.push_back({b,start,dest,0,over,duration,rnd(.55f,1.6f)+(over?.72f:0.f),spin});
}
// A sweep can remove support from a neighbouring cell. Wake touched poses
// from the bottom up, once, in small batches behind the passing machine.
vector<int> edgeCells;bool queuedCell[NX*NY]{};int wakeCount=0;
void markCut(int idx){
 int x=idx%NX,y=idx/NX;
 float cx=(x+.5f)*.8f-36,cy=(y+.5f)*.8f-27;
 if(abs(cy-cleanY)<1.4f)return;
 for(int j=max(0,y-3);j<=min(NY-1,y+3);j++)
 for(int i=max(0,x-3);i<=min(NX-1,x+3);i++){
 int k=j*NX+i;auto& c=terrain[k];
 if(!c.layers||abs(c.top.g.p.y-cleanY)<=3.57f)continue;
 bool wake=false;
 for(auto& r:c.frozen){
 auto& s=r.rig;
 if(s.hi.x<cx-1.45f||s.lo.x>cx+1.45f||s.hi.y<cy-1.45f||s.lo.y>cy+1.45f)continue;
 if(s.x[0].z<.26f&&s.x[1].z<.26f)continue;
 r.exposed=wake=true;}
 if(wake&&!queuedCell[k]){edgeCells.push_back(k);queuedCell[k]=true;}
 }}
void relaxEdge(){
 int budget=min(3,40-int(active.size()));
 for(int n=0;n<int(edgeCells.size())&&budget>0;){
 int k=edgeCells[n];auto& c=terrain[k];
 if(cleanX<36&&(k%NX+.5f)*.8f-36>cleanX-1.8f){++n;continue;}
 int at=-1;float z=1e6;
 for(int j=0;j<c.layers;j++)if(c.frozen[j].exposed&&c.frozen[j].rig.lo.z<z){z=c.frozen[j].rig.lo.z;at=j;}
 if(at<0){queuedCell[k]=false;edgeCells[n]=edgeCells.back();edgeCells.pop_back();continue;}
 auto& r=c.frozen[at];Moving b{};b.s=r.rig;b.look=r.type;b.seed=r.seed;b.edgeFall=true;
 for(auto& v:b.vel)v=Z*-.18f;
 active.push_back(b);wakeCount++;budget--;
 c.frozen.erase(c.frozen.begin()+at);
 if(--c.layers)buried--;
 c.h=0;
 for(auto& q:c.frozen)if(q.rig.hi.z>c.h){c.h=q.rig.hi.z;c.top.g={q.p,{},q.type,q.seed,q.yaw,1};}
 invalidate(k);
 }}
void shovel(float dt){
 relaxEdge();
 for(int i=int(slide.size())-1;i>=0;--i){
 auto& a=slide[i];a.t+=dt/a.duration;float u=sat(a.t);
 a.b.g.p=a.from*(1-u)+a.to*u+Z*(4*a.arc*u*(1-u));
 a.b.g.angle+=dt*a.spin;
 if(u>=1){land(a.b,true);spilled++;slide[i]=slide.back();slide.pop_back();}
 }
 if(cleanX>=36)return;
 float old=cleanX;cleanX+=13*dt;
 // The two forward rows and the swept strip are sampled continuously.
 for(int i=cell({old-.18f,0})%NX;i<=cell({cleanX+1.72f,0})%NX;i++)
 for(int j=0;j<NY;j++){
 int idx=i+j*NX;auto& c=terrain[idx];if(!c.layers)continue;
 Body top=c.top;float y=top.g.p.y-cleanY;
 if(abs(y)>3.57f||top.g.p.x>cleanX+1.72f||top.g.p.x<old-.22f)continue;
 int lane=clamp(int(round(y/.66f))+5,0,10);
 auto& l=load[lane];int q=c.layers;
 markCut(idx);collected+=q;buried-=q-1;c=Cell{};invalidate(idx);
 for(int n=0;n<min(q,9);n++)l.poses[(l.count+n)%9]=top;
 l.count+=q;pushed+=q;
 }
 // A crowded blade feeds material towards the two ends.
 if(int((old+36)*4)!=int((cleanX+36)*4)){
 for(int h=0;h<11;h++){
 int lane=h%2?5+(h+1)/2:5-h/2;auto& l=load[lane];
 if(l.count<=0)continue;
 int side=lane<5?-1:lane>5?1:((int((cleanX+36)*4)&1)?1:-1);
 Body b=l.poses[(l.count-1)%9];
 if(false&&heapHeight(l.count)>bladeH+.12f&&cleanX>-30&&cleanX<24&&
    rnd()<.105f){
 float y=clamp(cleanY+(lane-5)*.64f,-22.f,22.f);
 float x=cleanX+1.72f;
 scatter(b,{x,y+rnd(-.28f,.28f),heapHeight(l.count)},side,true);
 l.count--;pushed--;overTop++;continue;
 }
 if(lane==0||lane==10){
 continue;
 scatter(b,{cleanX+1.9f,cleanY+side*3.16f,.71f},side,false);
 l.count--;pushed--;
 }else{
 auto& other=load[lane+side];
 if(l.count>=other.count+3){other.poses[other.count%9]=b;other.count++;l.count--;}
 }
 }}
 if(cleanX>=36){removed+=pushed;pushed=0;for(auto& l:load)l=Load{};}
}
void reset(Stage s){setOn=false;shovelOn=false;scoopT=-1;scoopTotal=0;for(float& f:portalFill)f=0;setHalt();edgeCells.clear();fill(begin(queuedCell),end(queuedCell),false);wakeCount=0;edgeTurn=turnRate=trackZ=trackSpeed=footSpeed=paceDJ=0;crowdStop=false;drawer=false;dragLens=-1;glide={};invDist=0;resetRun();showroom=false;freezeScene=false;
 lift=liftRate=mapLift=mapRate=0;active.clear();pairs.clear();maxLive=0;physicsMS=0;physicsCount=0;lab=false;sideView=false;demoIndex=0;demoWait=0;
 clearLoad();slide.clear();fill(begin(dirty),end(dirty),true);rebuild=true;
 if(s==BENCH)rng.seed(666);stage=s;pauseGame=false;held=false;autoFire=false;overview=false;age=clockT=kills=gun=buried=0;hp=100;
 playerLean=travel={};playerPhase=grade=sizeLift=0;foot=heroSpeed=spawnCD=dashCD=fireCD=cleanCD=inv=0;cleanX=100;hero={0,-16,0};aim=1.57;
 clearFX();guests.clear();falls.clear();shots.clear();sparks.clear();loot.clear();samples.clear();fill(begin(terrain),end(terrain),Cell{});
 countGoal=s==BENCH?100:s==MENU?20:10;
 for(int i=0;i<countGoal;i++){addGuest(true);if(s==MENU)guests.back().p.x=rnd(-2,16);}
 wave=1;waveAge=peak=0;contacts=0;
 if(s==RIDGE){hero={0,0};guests.clear();gun=2;autoFire=true;aim=pi;
 for(int j=0;j<18;j++){addGuest();guests.back().p.x=-34.f-j*.045f;}}
 if(s==CLUB)gun=2;
 if(s==FIGHT){gun=2;guests.clear();for(int i=0;i<14;i++)addGuest();}
 if(s==BENCH){benchW=width;benchH=height;benchFX=fx;hero.y=-10;
 for(int i=0;i<1000;i++){Body b;b.g={{rnd(-16,16),rnd(-19,0)}, {},int(rng()%10),rnd(0,6),rnd(0,6),1};land(b);}}
}
V walk(){if(fpsView){V f=dir(lookYaw),r={-sinf(lookYaw),cosf(lookYaw),0};return (r*float(keys['D']-keys['A'])+f*float(keys['W']-keys['S'])).unit();}
 return worldXY(V{float(keys['D']-keys['A']),float(keys['S']-keys['W'])}).unit();}
void bound(V& p){p.x=clamp(p.x,-31.6f,31.6f);p.y=clamp(p.y,-22.4f,22.6f);}
// Short original synth cues. Separate voices leave the looping beat uninterrupted.
struct Voice {HWAVEOUT out=nullptr;WAVEHDR h={};short buf[132300]={};};
Voice voices[32];vector<short> bank[52];
void loadBank(){
 wchar_t path[2048];GetModuleFileNameW(nullptr,path,2048);wstring base(path);base.resize(base.find_last_of(wchar_t(92))+1);
 const wchar_t* names[]={L"snap",L"drive",L"slam",L"pickup",L"launch",L"ion",L"flare",L"burst",L"level",L"choose",L"ice",L"sweep",L"hit",L"impact0",L"impact1",L"impact2",L"voice0",L"voice1",L"voice2",L"voice3",
 L"step0",L"step1",L"step2",L"step3",L"growl0",L"growl1",L"growl2",L"growl3",L"growl4",L"growl5",L"growl6",L"growl7",L"growl8",L"growl9",
 L"gren",L"grendull",L"bomb",L"pop",L"ignite",L"flame",L"shield",L"shatter",L"clank",L"girder",L"collapse",L"swish",L"roll",L"thud",L"thud0",L"thud1",L"thud2",L"squelch"};
 for(int i=0;i<52;i++){bank[i].clear();FILE* f=mix::running?_wfopen((base+L"audio/dry/"+names[i]+L".wav").c_str(),L"rb"):nullptr;
 if(!f)f=!mix::running&&ceilingSound?_wfopen((base+L"audio/ceiling/"+names[i]+L".wav").c_str(),L"rb"):nullptr;
 if(!f)f=_wfopen((base+L"audio/"+names[i]+L".wav").c_str(),L"rb");if(!f)continue;
 char head[44];if(fread(head,1,44,f)==44&&!memcmp(head,"RIFF",4)&&!memcmp(head+36,"data",4)){
 bank[i].resize(132300);auto n=fread(bank[i].data(),2,132300,f);bank[i].resize(n);}fclose(f);}
}
void cue(int k,float gain){
 if(testing||!sound||stage==BENCH)return;
 if(mix::running){int count=int(bank[k].size());if(!count)return;bool weapon=k<=2||(k>=4&&k<=7)||(k>=34&&k<=36);
 gain*=weapon?volShots:(k>=24&&k<=33)||(k>=16&&k<=19)?volZombie:volFx;if(gain>=.001f)mix::play(bank[k],gain,weapon?weaponEcho:roomEcho);return;}
 for(auto &v:voices){
 if(!v.out){WAVEFORMATEX f={WAVE_FORMAT_PCM,1,44100,88200,2,16,0};
 if(waveOutOpen(&v.out,WAVE_MAPPER,&f,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){v.out=nullptr;return;}}
 if(v.h.dwFlags&WHDR_INQUEUE)continue;
 if(v.h.dwFlags&WHDR_PREPARED)waveOutUnprepareHeader(v.out,&v.h,sizeof(v.h));
 int count=int(bank[k].size());if(count==0)return;
 gain*=(k<=2||(k>=4&&k<=7)||(k>=34&&k<=36))?volShots:(k>=24&&k<=33)||(k>=16&&k<=19)?volZombie:volFx;
 if(gain<.001f)return;
 if(fabsf(gain-1)<.001f)memcpy(v.buf,bank[k].data(),2*count);else for(int i=0;i<count;i++)v.buf[i]=short(clamp(bank[k][i]*gain,-32767.f,32767.f));
 v.h={};v.h.lpData=(LPSTR)v.buf;v.h.dwBufferLength=count*2;
 waveOutPrepareHeader(v.out,&v.h,sizeof(v.h));waveOutWrite(v.out,&v.h,sizeof(v.h));break;}
}
void clean(){if(cleanCD<=0){cue(11);clearLoad();cleanX=-35;cleanY=hero.y;cleanCD=12;}}
float altitude(float height){return .7f+.3f/(1+.24f*max(0.f,height));}
float hill(float h,float rise,bool npc){
 // Dead zone ~11 degrees, then ~-30% at 30 degrees and ~-50% at 45 degrees uphill.
 float climb=max(0.f,rise-.12f);
 return altitude(h)*(1.f+.42f*sat((-rise-.08f)*1.8f))*max(.24f,1.f/(1+(npc?2.6f:1.7f)*climb));}
void splatter(V p,V force,bool dead,int id){
 if(!blood)return;
 bool big=explosive(id)||id==2;
 V a=dir(atan2f(force.y,force.x)+(noiseFX()-.5f)*.57f);
 float size=(dead?(big?1.24f:.91f):.53f)*(.83f+.34f*noiseFX());
 if(paintFX.size()<160)paintFX.push_back({p,a,0,size});
 if(blood==2&&dead&&noiseFX()<(big?.27f:.07f))for(int i=0;i<2&&drops.size()<420;i++)
 drops.push_back({p,dir(noiseFX()*6.28f)*3.4f+Z*4.f,1.5f,.12f,noiseFX()*6,0x6b0a1b,true});
}
void advanceFX(float dt){
 flash=max(0.f,flash-dt);
 for(int i=int(puffs.size())-1;i>=0;--i){auto& q=puffs[i];q.age+=dt;q.p+=q.v*dt;q.v=q.v*expf(-dt*3.5f);if(q.age>=q.life){q=puffs.back();puffs.pop_back();}}
 for(int i=int(shockwaves.size())-1;i>=0;--i){auto& w=shockwaves[i];w.age+=dt;if(w.age>=w.life){w=shockwaves.back();shockwaves.pop_back();}}
 for(int i=int(booms.size())-1;i>=0;i--){auto& b=booms[i];b.age+=dt;b.p.z+=dt*(b.flash?0:.55f);if(b.age>=b.life){b=booms.back();booms.pop_back();}}
 for(int i=int(novas.size())-1;i>=0;i--){if((novas[i].age+=dt)>.44f){novas[i]=novas.back();novas.pop_back();}}
 for(int i=int(stains.size())-1;i>=0;i--){auto& m=stains[i];m.age+=dt;
 if(m.age>min(bloodLife(),bloodFade||bodyFade?1e9f:19.f)||(cleanX<36&&abs(m.p.x-cleanX)<1.2&&abs(m.p.y-cleanY)<3.65)){m=stains.back();stains.pop_back();}}
 for(int i=int(drops.size())-1;i>=0;--i){auto& f=drops[i];f.angle+=dt*10;f.v.z-=dt*18;f.p+=f.v*dt;
 if(f.p.z<=0||(f.ttl-=dt)<=0){f=drops.back();drops.pop_back();}}
 for(int i=int(mist.size())-1;i>=0;--i){auto& m=mist[i];m.age+=dt;m.p+=Z*dt*.56f;
 if(m.age>.17f){m=mist.back();mist.pop_back();}}
 for(int i=int(paintFX.size())-1;i>=0;--i){auto& f=paintFX[i];f.age+=dt;
 if(f.age>=.18f){
 V p=f.p+f.d*(f.size*.92f);p.z=.016f;
 Stain m{p,0,f.size,atan2f(f.d.y,f.d.x),noiseFX()<.4f?0x5c0b1c:0x740d21};
 if(stains.size()<240)stains.push_back(m);else stains[stainSlot++%240]=m;
 f=paintFX.back();paintFX.pop_back();}}
}
void transferPaint(int j,V forward){
 int next=-1;float best=4.5f;
 const auto& a=guests[j];
 for(int i=0;i<int(guests.size());i++)if(i!=j){
 auto& b=guests[i];V v=b.p-a.p;
 float along=v.x*forward.x+v.y*forward.y;
 float across=abs(v.x*forward.y-v.y*forward.x);
 if(along<.10f||along>3.6f||across>.59f+.08f*along||abs(standing(b)-standing(a))>1.35f)continue;
 float score=along+across*1.8f;
 if(score<best){next=i;best=score;}}
 if(next>=0){auto& g=guests[next];g.paint=.65f+.33f*abs(sinf(g.seed*5.16f));}}
void hitGuest(int j,int id,V push,int damage){
 auto& e=guests[j];e.hitAt=clockT;V p=e.p;bool dead=(e.life-=damage)<=0;
 if(blood&&id==2)transferPaint(j,push.unit());
 splatter(p+Z*(standing(e)+1.08f),push,dead,id);
 if(blood){// Exit-wound spray: a fan of fine droplets, a red mist and a thin wisp of smoke.
 V c=p+Z*(standing(e)+1.1f),u=push.len()>.1f?push.unit():dir(e.angle+pi);u.z=0;u=u.unit();V side=cross(Z,u);
 int n=dead?16:9;if(id==2)n+=8;
 for(int i=0;i<n&&drops.size()<420;i++){float a=(noiseFX()-.5f)*1.1f,sp=2.5f+5.5f*noiseFX();
 drops.push_back({c+u*.15f,(u*cosf(a)+side*sinf(a))*sp+Z*(.5f+2.2f*noiseFX()),.35f+.35f*noiseFX(),.022f+.026f*noiseFX(),0,noiseFX()<.5f?0x8c0d1e:0x6b0816,false});}
 if(puffs.size()<160){
 puffs.push_back({c+u*.2f,u*1.8f+Z*.25f,0,.6f,.25f,1.6f,.85f,0x9a1426});
 puffs.push_back({c+u*.35f+side*.1f,u*2.8f+Z*.4f,0,.45f,.18f,1.2f,.7f,0xb81c30});
 puffs.push_back({c,u*.6f+Z*.6f,0,.9f,.2f,1.3f,.28f,0xb0aaa6});}
 // Gibs: shotgun and explosives tear pieces off.
 if(dead&&(id==2||explosive(id))&&blood==2)for(int i=0;i<(explosive(id)?6:3)&&drops.size()<420;i++){float a=(noiseFX()-.5f)*2.2f;
 drops.push_back({c+Z*(noiseFX()-.5f)*.5f,(u*cosf(a)+side*sinf(a))*(3.5f+4*noiseFX())+Z*(2.5f+3*noiseFX()),1.6f,.06f+.06f*noiseFX(),noiseFX()*6,noiseFX()<.6f?0x7a1420:0xb5675a,true});}}
 bool gib=dead&&(forceGib||id==4||explosive(id)||(id==2&&(p-hero).len()<5.5f));
 if(hitSound<=0){if(gib)cue(13+(hitVariant++%3));else cue(48+(hitVariant++%3),.85f);hitSound=.076f;}
 if(dead&&voiceWait<=0){
 unsigned choice=(femaleLook(e.type)?1:0)+2*(voiceVariant++%2);
 if(guestVoices)cue(16+choice);voiceWait=.33f+.045f*(voiceVariant%3);}
 if(!dead)return;
 if(advanceRun())xp+=(e.type==0?40:20)*(100+5*ranks[7])/100;
 if(advanceRun()&&noiseFX()<.06f&&potions.size()<40)potions.push_back({V{p.x,p.y,0}+dir(noiseFX()*6.28f)*.6f,0});
 // Pistol and AK: the runner keeps going a little; shotgun throws back half as hard as before.
 if(id==0||id==1){V run=e.v;run.z=0;push=run*.9f+push*.12f;}else if(id==2)push=push*.5f;
 if(gib)gibKill(j,push);else knock(j,push,explosive(id)?4:id==2?2:(id==1||id==4)?3:1);kills++;
 // Bonus drops are off until a new design (0.24.1); code kept for later.
 if(advanceRun()&&lootDrops&&kills>=dropAt){
 dropAt=kills+(stage==RIDGE?26:13)+int(draft()%8);
 int item=bonusIndex%2==0?6+(bonusIndex/2)%3:(gun+1+int(draft()%5))%6;
 ++bonusIndex;
 V where=p;bound(where);
 for(int i=1;i<=32;i++){
 bool close=false;for(auto& l:loot)if(fabsf(where.x-l.p.x)<3.6f&&fabsf(where.y-l.p.y)<2.5f){close=true;break;}
 if(!close)break;
 float a=i*2.4f,radius=3.7f+i*.19f;where=p+V{cosf(a)*radius,sinf(a)*radius,0};bound(where);}
 loot.push_back({where,item});}
}
void nova(const Shot& b){
 float radius=b.id==3?5.3f:3.7f;
 if(novas.size()<16)novas.push_back({b.p,0,radius,b.color});
 if(booms.size()<40){booms.push_back({b.p+Z*.6f,0,.16f,radius*.62f,rnd(0,6.28f),1,true});
 booms.push_back({b.p+Z*.4f,0,.24f,radius*.38f,rnd(0,6.28f),1,true});}
 if(shockwaves.size()<8)shockwaves.push_back({b.p+Z*.3f,0,.55f,radius*1.9f});
 if(stains.size()<600)stains.push_back({V{b.p.x,b.p.y,0.f},0,radius*.42f,rnd(0,6.28f),0x1c1414});
 for(int i=0;i<10&&puffs.size()<160;i++){V u=dir(i*.63f+rnd(0,.4f));
 puffs.push_back({b.p+u*.3f,u*(5.f+3*noiseFX())+Z*.3f,0,.7f,.3f,1.4f,.22f,0x8d8580});}
 burst(b.p,b.color,fx?50:14);cue(7);
 for(int j=int(guests.size())-1;j>=0;--j){
 V d=guests[j].p-b.p;d.z=0;float distance=d.len();
 if(distance>=radius)continue;
 float dz=standing(guests[j])+1-b.p.z;
 distance=sqrtf(distance*distance+dz*dz*.56f);if(distance>radius)continue;
 V axis=d.len()>.42f?d.unit():V{b.v.x,b.v.y,0}.unit();
 hitGuest(j,b.id,axis*(5.4f+(1-distance/radius)*6.1f),4);}
}
void fireKit(V source,V delta){
 const auto& kit=kits[gun];cue(gun>=3?gun+1:gun);
 if(!explosive(gun)){muzzleP=source+dir(aim)*.7f;muzzleI=gun==1?1.f:gun==4?.8f:.65f;}fireCD=kit.delay/(1+.04f*ranks[0]);flash=.085f;
 if(booms.size()<60)booms.push_back({source+dir(aim)*.62f,0,gun==2||gun==3?.075f:.05f,gun==2?.62f:gun==3?.85f:gun==1?.42f:.36f,rnd(0,6.28f),1,true});
 float distance=max(.75f,V{delta.x,delta.y}.len());
 // A whole fan shares five distinct contacts, not five per trail.
 shared_ptr<int> left=gun==2?make_shared<int>(5):nullptr;
 for(int j=gun==2?-3:0;j<=(gun==2?3:0);j++){
 V d=dir(aim+j*.098f);float slope=delta.z/distance;if(gun==1)slope=max(0.f,slope);
 shots.push_back({source,(d+Z*slope)*kit.speed,kit.life,kit.color,gun,explosive(gun)?distance:999.f,left,source});}
}
void drawFX(){
 if((stage==FIGHT||stage==RIDGE)&&!fpsView)for(int i=0;i<64;i++){float a=i*.09817f;spot(hero+V{cosf(a),sinf(a),0}*HERO_RING+Z*(foot+.03f),.06f,inv>0?0xff4060:0x7fe6ff,.55f);}
 for(auto& m:stains)if(visible(m.p)){
 V d=dir(m.angle);float r=m.size*(.6f+.4f*sat(m.age*6));
 add(0,m.p,d*r*1.46f,cross(Z,d)*r*.54f,Z,m.color,-10.f-.84f*sat(((bloodFade||bodyFade?bloodLife():19.f)-m.age)*(bloodFade?1.2f:.45f)));}
 for(auto& f:paintFX){
 float t=f.age/.18f;V p=f.p+f.d*(t*f.size);p.z*=1-t*t;
 V side=cross(Z,f.d);
 for(int j=-2;j<=2;j++){V a=p+side*(j*.095f*t)+Z*(.15f*sinf(j*5.f)*t);
 rod(a-f.d*(f.size*(.28f+.19f*cosf(j*4.f))*t),a+f.d*.08f,.032f*(1.3f-t*.6f),j%2?0x9f1224:0xc3222f,1,3);}}
 for(auto& m:mist){float t=m.age/.17f;
 spot(m.p,.09f+.23f*t,0xadb0b5,.22f*(1-t));}
 for(auto& f:drops)if(visible(f.p)){
 if(f.chunk){V d=dir(f.angle)*f.size;
 add(3,f.p,d*1.3f,cross(Z,d)*.68f,Z*f.size*.83f,f.color,0);}
 else rod(f.p,f.p-f.v*.032f,f.size,f.color,1,3);}
 for(auto& a:novas){
 float t=a.age/.44f,r=a.radius*(1-(1-t)*(1-t));
 float k=sat(1-t*2.2f);spot(a.p,.6f+r*.9f,0xffc27a,1.6f*k*k);spot(a.p,.3f+r*.4f,0xfff1d0,1.8f*k*k*k);}
}
void slopeMotion(Guest& e,V towards,float base,float dt){
 if(e.trip>0){
 // Mixamo trip/slip, a short lie on the heap, then stand up. Only the first moment carries momentum.
 e.trip=max(0.f,e.trip-dt);float el=TRIPT-e.trip;e.crouched=false;e.roll=0;
 e.v=el<.55f?(e.tripKind?towards*-.9f:towards*1.5f)*(1-el/.55f):V{};e.pace=0;return;}
 float h=ground(e.p);
 h=pathHeight(e.p);float delta=pathHeight(e.p+towards*.67f)-h;
 float grade=.65f*delta+.35f*(h-pathHeight(e.p-towards*.52f));
 e.climb+=(clamp(grade*1.95f,-.8f,1.f)-e.climb)*min(1.f,dt*10);
 e.crouched=e.climb>(e.crouched?.23f:.53f);
 float target=base*hill(h,grade,true)/(1+.23f*max(0.f,e.climb));
 if(e.pace<=0)e.pace=target;
 e.pace+=clamp(target-e.pace,-dt*14.f,dt*(grade<0?10.f:7.f));
 e.cool=max(0.f,e.cool-dt);
 if(delta<-.67f&&e.climb<-.32f&&e.pace>2.8f&&e.cool<=0&&h>.75f){
 if(rnd(0,1)<.35f){e.trip=TRIPT;e.tripKind=1;e.cool=4;return;}
 e.roll=.78f;e.cool=2.6f;e.rollDir=towards;}
 // Rough steep ground trips a climber now and then.
 if(e.climb>.55f&&e.cool<=0&&e.roll<=0&&rnd(0,1)<dt*.07f){e.trip=TRIPT;e.tripKind=0;e.cool=5;return;}
 if(e.roll>0){
 e.roll=max(0.f,e.roll-dt);e.crouched=false;
 e.v=e.rollDir*(min(5.6f,e.pace)+.5f*sinf(pi*e.roll/.78f));
 }else e.v=towards*e.pace;
 if(e.roll<=0)e.v=towards*ledgeSpeed(e.p,towards,e.sole,e.pace);
 e.phase=fmodf(e.phase+e.v.len()*dt/(e.climb>.97f?.95f:e.crouched?.8f:3.65f),1.f);
}
void pickups(float dt){
 if(queuedSweep&&cleanX>=36){queuedSweep=false;requestSweep();}
 for(int i=int(loot.size())-1;i>=0;--i){
 auto& l=loot[i];l.life-=dt;
 if(l.life<=.0002f){loot.erase(loot.begin()+i);continue;}
 if((hero-l.p).len()>1.25f+.35f*ranks[4])continue;
 int t=l.type;loot.erase(loot.begin()+i);
 hp=min(maxHP(),hp+3*ranks[6]);cue(t==8?10:3);
 if(t<6)selectKit(t);
 else if(t==6){Shot blast{hero+Z*(foot+1),X,0,0xffb450,3,0};nova(blast);}
 else if(t==7)requestSweep();else ice=2+.3f*ranks[5];
 burst(hero+Z*foot,cyan,8);
 }}

// ===== 0.37 Снаряжение: граната, кассета, фугас, напалм, стекло, мост, каток =====
enum {G_FRAG,G_CLUSTER,G_BOMB,G_NAPALM,G_GLASS,G_BRIDGE,G_ROLLER,GEARS,G_BOMBLET=100};
enum {S_GREN=34,S_DULL,S_BOMB,S_POP,S_IGNITE,S_FLAME,S_SHIELD,S_SHATTER,S_CLANK,S_GIRDER,S_COLLAPSE,S_SWISH,S_ROLL,S_THUD};
struct GearKit{const wchar_t *name,*hint;int color;float recharge;int charges;};
const GearKit gearKits[GEARS]={
 {L"Граната",L"глухой хлопок, 4,5 м",0x9fd35a,3.5f,3},
 {L"Кассета",L"раскрывается: 8 бомбочек",0xffc040,9.f,2},
 {L"Фугас",L"огромный взрыв, 9 м",0xff5a2a,16.f,1},
 {L"Напалм",L"огонь течёт вниз по горе",0xff8a1e,12.f,2},
 {L"Стекло",L"стена 8 м на 25 с",0x8fe9ff,20.f,1},
 {L"Мост",L"металл, от тебя до курсора",0xb8c4d6,5.f,2},
 {L"Каток",L"шипастый вал по толпе",0xd9dde6,14.f,1}};
int gearSel=0,gearLeft[GEARS];float gearT[GEARS];
struct Thrown{V p,v;int kind;float fuse,age,spin;bool landed;};vector<Thrown> thrown;
struct Fire{V p,v;float age,life,size;bool flow;};vector<Fire> fires;
struct Glass{V a,b;float h,age,life,hp;};vector<Glass> walls;
struct Span{V a,b;float hp,born;bool alive;};
struct Bridge{vector<Span> s;float age;};vector<Bridge> bridges;
struct Roller{V p,v,axis;float age,rot,hitCD,rollCD;};vector<Roller> rollers;
map<unsigned,float> burning;float girderCD=0,thudCD=0;
unsigned burnKey(const Guest& g){unsigned k;memcpy(&k,&g.seed,4);return k;}
void clearGore();
void clearGear(){clearGore();thrown.clear();fires.clear();walls.clear();bridges.clear();rollers.clear();burning.clear();
 for(int i=0;i<GEARS;i++){gearLeft[i]=gearKits[i].charges;gearT[i]=0;}fill(begin(dirty),end(dirty),true);rebuild=true;}
void shake(V p,float power){float d=(p-hero).len();shakeAmp=min(1.3f,shakeAmp+power/(1+d*.1f));}
V shakeOffset(){float a=shakeAmp*shakeAmp*.32f;return V{sinf(clockT*83)*a,cosf(clockT*67)*a,sinf(clockT*59)*a*.5f};}
void soundAt(V p,int k,float base=1){float d=(p-hero).len();cue(k,clamp(base*(1.15f-d/48.f),.22f,1.f));}
void addSprite(V p,V v,float delay,float life,float size,float grow,int sheet,float alpha=1,float rise=0){
 if(fxs.size()>=900)return;fxs.push_back({p,v,-delay,life,size,grow,noiseFX()*6.28f,(noiseFX()-.5f)*1.1f,alpha,sheet,rise});}
void dirtyLine(V a,V b){V d=b-a;int n=int(V{d.x,d.y}.len()/.4f)+1;for(int i=0;i<=n;i++){V q=a+d*(float(i)/n);invalidate(cell(q));}}
void shatter(Glass& g){V d=g.b-g.a;soundAt((g.a+g.b)*.5f,S_SHATTER);
 for(int i=0;i<44&&debris.size()<420;i++){V q=g.a+d*noiseFX()+Z*(pathHeight(g.a+d*.5f)+noiseFX()*g.h);
 debris.push_back({q,dir(noiseFX()*6.28f)*(1+3*noiseFX())+Z*(1+3*noiseFX()),1.3f+noiseFX(),.05f+.07f*noiseFX(),noiseFX()*6,(noiseFX()-.5f)*25,0,noiseFX()<.5f?0xbff6ff:0x6fd8ee,false});}
 g.life=-1;}
void breakSpan(Span& sp){
 if(!sp.alive)return;sp.alive=false;dirtyLine(sp.a,sp.b);
 V d=sp.b-sp.a,side=cross(Z,d).unit();
 for(int k=-1;k<=1;k++)if(debris.size()<420)debris.push_back({(sp.a+sp.b)*.5f+side*(.75f*k),V{noiseFX()-.5f,noiseFX()-.5f,0}*2.f+Z*(1.5f+noiseFX()),2.4f,.09f,atan2f(d.y,d.x),(noiseFX()-.5f)*4,V{d.x,d.y}.len()*.5f,0x8d97a8,false});
 burst((sp.a+sp.b)*.5f,0xffd27a,16);
 if(girderCD<=0){soundAt(sp.a,S_COLLAPSE,.9f);girderCD=.35f;}}
void damageStructs(V p,float radius,int power){
 for(auto& g:walls){V d=g.b-g.a;float t=clamp(dot3(p-g.a,d)/max(.01f,dot3(d,d)),0.f,1.f);V q=g.a+d*t;q.z=p.z;
 if((q-p).len()<radius*.8f){g.hp-=power==2?99.f:power==1?5.f:1.5f;if(g.hp<=0)shatter(g);}}
 for(auto& b:bridges)for(auto& sp:b.s)if(sp.alive){V m=(sp.a+sp.b)*.5f;if((m-p).len()<radius*.75f){sp.hp-=power==2?99.f:power==1?7.f:2.5f;if(sp.hp<=0)breakSpan(sp);}}}
// Explosion: flash, staggered fireball lobes, rising smoke (a mushroom for the heavy bomb), dust ring, debris with trails.
void detonate(V p,float radius,int power){
 float s=radius;
 if(glows.size()<60)glows.push_back({p+Z*.7f,0,power==2?.42f:.2f,s*(power==2?2.4f:1.7f),0xfff1cf,1.f});
 if(novas.size()<16)novas.push_back({p,0,s*1.2f,0xff9a3c});
 int lobes=power==2?16:power==1?7:3;
 for(int i=0;i<lobes;i++){V o=V{noiseFX()-.5f,noiseFX()-.5f,noiseFX()*.7f}*(s*.5f);
 addSprite(p+o+Z*(.25f+.25f*s*noiseFX()),o*1.1f+Z*(.7f+.8f*noiseFX()),i*.03f*noiseFX(),.75f+.45f*noiseFX()+.3f*power,s*(.45f+.25f*noiseFX()),s*(.85f+.35f*noiseFX()),0);}
 int cloud=power==2?24:power==1?10:3;
 for(int i=0;i<cloud;i++){float h=noiseFX();V o=V{noiseFX()-.5f,noiseFX()-.5f,0}*(s*.55f);
 float up=power==2?2.f+5.f*h:.7f+1.3f*h;
 addSprite(p+o+Z*(.4f+h*s*.25f),o*.35f+Z*up,.18f+.45f*noiseFX(),(power==2?7.f:3.4f)+2*noiseFX(),s*(.45f+.3f*noiseFX()),s*(1.3f+.7f*noiseFX())*(power==2?1.25f:1.f),1,power==2?.9f:.75f,power==2?-.32f:0);}
 if(power==2)for(int i=0;i<12;i++){V d=dir(i*.5236f+noiseFX()*.3f);
 addSprite(p+Z*9.f+d*1.8f,d*1.7f+Z*.5f,1.f+.3f*noiseFX(),7.f,3.f,7.5f,1,.85f);
 addSprite(p+Z*(3.f+5.f*noiseFX()),Z*1.2f,.6f+.5f*noiseFX(),6.f,2.f,4.f,1,.8f);}
 int ring=power==2?22:power?11:4;
 for(int i=0;i<ring&&puffs.size()<220;i++){V u=dir(i*6.283f/ring+noiseFX()*.3f);
 puffs.push_back({p+u*.4f+Z*.15f,u*(power==2?12.f:6.5f)*(.8f+.4f*noiseFX()),0,1.1f+power*.5f,.4f,s*.42f,.38f,0x8a7e74});}
 int nd=power==2?44:power?18:5;
 for(int i=0;i<nd&&debris.size()<420;i++){float a=noiseFX()*6.28f,up=.4f+noiseFX();
 debris.push_back({p+Z*.25f,dir(a)*(2.5f+6.5f*noiseFX())*(power==2?1.7f:1.f)+Z*(4.5f+7*up)*(power==2?1.45f:1.f),1.4f+noiseFX(),(.05f+.09f*noiseFX())*(power==2?1.6f:1.f),a,(noiseFX()-.5f)*20,0,noiseFX()<.5f?0x2a2220:0x4a3b33,power>0&&noiseFX()<.45f});}
 burst(p+Z*.3f,0xffb050,fx?(power==2?80:power?36:12):10);
 if(power&&shockwaves.size()<3)shockwaves.push_back({p+Z*.3f,0,power==2?.9f:.55f,s*(power==2?1.6f:1.3f)});
 if(stains.size()<600)stains.push_back({V{p.x,p.y,0.f},0,s*.42f,rnd(0,6.28f),0x140f0f});
 shake(p,power==2?1.1f:power?.42f:.12f);
 float d=(p-hero).len();
 // Frag grenades thud (dull) unless close; the heavy bomb is the full blast; bomblets pop.
 if(power==2)soundAt(p,S_BOMB);else if(power==1)soundAt(p,d<8?S_GREN:S_DULL);else soundAt(p,S_POP,.75f);
 for(int j=int(guests.size())-1;j>=0;--j){
 V q=guests[j].p-p;q.z=0;float dist=q.len();if(dist>=radius)continue;
 float dz=standing(guests[j])+1-p.z;dist=sqrtf(dist*dist+dz*dz*.5f);if(dist>radius)continue;
 V axis=q.len()>.3f?q.unit():dir(noiseFX()*6.28f);float f=1-dist/radius;
 hitGuest(j,3,axis*(power==2?7.f+11*f:4.5f+6*f)+Z*(power==2?3.f:1.f),power==0&&f<.35f?2:9);}
 damageStructs(p,radius,power);
}
V useTarget(){
 if(fpsView){V o=eyePos,d=eyeDir;for(float t=1;t<45;t+=.2f){V q=o+d*t;float h=pathHeight(q);if(q.z<=h){q.z=h;return q;}}
 V q=o+d*45;q.z=pathHeight(q);return q;}
 float sx=(mouseX*2-1)*cw,sy=(mouseY*2-1)*ch;
 for(float z=18;z>0;z-=.06f){V q=planePoint(sx,sy,z);if(pathHeight(q)>=z){q.z=z;return q;}}
 V q=planePoint(sx,sy,0);q.z=0;return q;}
void placeGlass(V t){
 V d=t-hero;d.z=0;V n=d.len()>.1f?d.unit():dir(aim),along=cross(Z,n);
 if(walls.size()>=3)shatter(walls.front());
 walls.erase(remove_if(walls.begin(),walls.end(),[](const Glass& g){return g.life<0;}),walls.end());
 Glass g{t-along*4.f,t+along*4.f,2.9f,0,25.f,12.f};g.a.z=g.b.z=0;walls.push_back(g);soundAt(t,S_SHIELD,.9f);
 for(int i=0;i<10&&puffs.size()<220;i++)puffs.push_back({g.a+(g.b-g.a)*(i/9.f)+Z*(pathHeight(t)+.1f),n*(noiseFX()-.5f)*2,0,.8f,.3f,1.1f,.3f,0x9fe8ff});}
bool buildBridge(V from,V to){
 V d=to-from;float len=V{d.x,d.y}.len();if(len<2.f)return false;
 if(len>30.f){to=from+V{d.x,d.y,0}*(30.f/len);to.z=pathHeight(to);len=30.f;}
 if(bridges.size()>=4){for(auto& sp:bridges.front().s)breakSpan(sp);bridges.erase(bridges.begin());}
 Bridge b;b.age=0;int n=max(2,int(ceilf(len/1.6f)));
 for(int i=0;i<n;i++){V a=from+(to-from)*(float(i)/n),c=from+(to-from)*(float(i+1)/n);b.s.push_back({a,c,8.f,.07f*i,true});}
 bridges.push_back(b);return true;}
void launchRoller(){
 if(rollers.size()>=3)rollers.erase(rollers.begin());
 V f=dir(aim);Roller r{hero+f*2.4f+Z*(foot+.9f),f*8.f,cross(Z,f),0,0,0,0};rollers.push_back(r);soundAt(hero,S_THUD,.8f);}
bool useGearAt(V t){
 if(!runMode())return false;int g=gearSel;if(gearLeft[g]<=0)return false;bound(t);
 V a=hero+Z*(foot+1.6f)+dir(aim)*.4f;
 if(g<=G_NAPALM){
 float dist=V{t.x-a.x,t.y-a.y}.len(),T=clamp(.5f+dist/14.f,.6f,1.6f);
 V v=(t-a)*(1/T);v.z+=9.f*T;
 thrown.push_back({a,v,g,g==G_FRAG?1.9f:g==G_CLUSTER?T*.7f:9.f,0,noiseFX()*6,false});cue(S_SWISH,.55f);}
 else if(g==G_GLASS)placeGlass(t);
 else if(g==G_BRIDGE){if(!buildBridge(hero+Z*foot,t))return false;}
 else launchRoller();
 gearLeft[g]--;return true;}
void useGear(){if(!pauseGame&&!choosing)useGearAt(useTarget());}
void spillNapalm(V p,V v){
 soundAt(p,S_IGNITE);soundAt(p,S_FLAME,.7f);shake(p,.18f);
 if(glows.size()<60)glows.push_back({p+Z*.5f,0,.35f,4.f,0xffa040,.9f});
 for(int i=0;i<5;i++)addSprite(p+V{noiseFX()-.5f,noiseFX()-.5f,0}*1.5f+Z*.4f,Z*1.5f,i*.05f,.9f,1.f,2.6f,0,.9f);
 V flat{v.x,v.y,0};
 for(int i=0;i<48&&fires.size()<320;i++){float a=noiseFX()*6.28f;
 fires.push_back({p+dir(a)*(.3f*noiseFX()),dir(a)*(1.f+3.5f*noiseFX())+flat*.3f,0,6.5f+4*noiseFX(),.75f+.5f*noiseFX(),true});}}
void gearTick(float dt){
 if(!runMode())return;
 shakeAmp=max(0.f,shakeAmp-dt*2.2f);girderCD-=dt;thudCD-=dt;
 for(int g=0;g<GEARS;g++)if(gearLeft[g]<gearKits[g].charges){if((gearT[g]+=dt)>=gearKits[g].recharge){gearT[g]=0;gearLeft[g]++;}}else gearT[g]=0;
 // Thrown items: arc, bounce off glass and the heap, roll downhill.
 for(int i=int(thrown.size())-1;i>=0;--i){auto& t=thrown[i];t.age+=dt;t.spin+=dt*13;
 t.v.z-=18*dt;V np=t.p+t.v*dt;
 for(auto& w:walls){V d=w.b-w.a;V n=cross(Z,d).unit();float s0=dot3(t.p-w.a,n),s1=dot3(np-w.a,n);
 if((s0>0)==(s1>0))continue;float along=dot3(np-w.a,d)/dot3(d,d);float top=pathHeight(w.a+d*clamp(along,0.f,1.f))+w.h;
 if(along<0||along>1||np.z>top)continue;
 t.v=t.v-n*(2*dot3(t.v,n));t.v=t.v*.45f;np=t.p;cue(S_CLANK,.25f);break;}
 float h=pathHeight(np);bool boom=t.age>9;
 if(np.z<h){np.z=h;
 if(t.kind==G_FRAG){if(!t.landed&&thudCD<=0){soundAt(np,S_CLANK,.3f);thudCD=.1f;}t.landed=true;
 t.v.z=fabsf(t.v.z)*.28f;t.v.x*=.55f;t.v.y*=.55f;}
 else boom=true;}
 if(t.landed){V g{pathHeight(np+X*.3f)-pathHeight(np-X*.3f),pathHeight(np+Y*.3f)-pathHeight(np-Y*.3f),0};t.v+=g*(-14.f*dt);t.v.x*=expf(-dt*1.5f);t.v.y*=expf(-dt*1.5f);}
 t.p=np;bound(t.p);
 if(t.kind==G_FRAG&&t.age>=t.fuse)boom=true;
 if(t.kind==G_CLUSTER&&t.age>=t.fuse){
 // Opens in the air: eight bomblets fan out and pop where they land.
 V base=t.v*.35f;Thrown c=t;
 for(int k=0;k<8;k++){Thrown b{c.p,base+dir(k*.785f+noiseFX()*.4f)*(3.5f+2.5f*noiseFX())+Z*(1.5f+noiseFX()),G_BOMBLET,9,0,noiseFX()*6,false};thrown.push_back(b);}
 burst(c.p,0xffc040,14);soundAt(c.p,S_POP,.45f);thrown[i]=thrown.back();thrown.pop_back();continue;}
 if(boom){Thrown c=t;thrown[i]=thrown.back();thrown.pop_back();
 if(c.kind==G_FRAG)detonate(c.p,4.5f,1);else if(c.kind==G_BOMB)detonate(c.p,9.f,2);
 else if(c.kind==G_BOMBLET)detonate(c.p,2.7f,0);else if(c.kind==G_NAPALM)spillNapalm(c.p,c.v);}}
 // Napalm: blobs flow down the slope, burn and set guests on fire.
 static float heat[72*54];fill(begin(heat),end(heat),0.f);
 for(int i=int(fires.size())-1;i>=0;--i){auto& f=fires[i];f.age+=dt;
 if(f.age>=f.life){fires[i]=fires.back();fires.pop_back();continue;}
 if(f.flow){V g{pathHeight(f.p+X*.35f)-pathHeight(f.p-X*.35f),pathHeight(f.p+Y*.35f)-pathHeight(f.p-Y*.35f),0};
 f.v+=g*(-20.f*dt);f.v=f.v*expf(-dt*(1.2f+.3f*f.age));f.p+=f.v*dt;bound(f.p);
 if(f.v.len()<.2f&&f.age>2.5f)f.flow=false;}
 f.p.z=pathHeight(f.p)+.03f;
 int c=clamp(int(f.p.x+36),0,71)+72*clamp(int(f.p.y+27),0,53);heat[c]=max(heat[c],f.size*sat((f.life-f.age)/1.5f));
 if(fx&&noiseFX()<dt*.35f)addSprite(f.p+Z*.9f,Z*1.3f,0,2.4f,.5f,2.2f,1,.45f);}
 if(!fires.empty())for(auto& e:guests){int c=clamp(int(e.p.x+36),0,71)+72*clamp(int(e.p.y+27),0,53);
 if(heat[c]>.35f&&fabsf(standing(e)-pathHeight(e.p))<1.2f){unsigned k=burnKey(e);if(!burning.count(k))burning[k]=1.6f+.9f*noiseFX();}}
 // Burning guests panic, drip fire that spreads to neighbours, then drop.
 if(!burning.empty()){
 for(auto& b:burning)b.second-=dt;
 for(int j=int(guests.size())-1;j>=0;--j){auto it=burning.find(burnKey(guests[j]));if(it==burning.end())continue;auto& e=guests[j];
 e.p+=dir(e.seed*7+clockT*3.1f)*(2.2f*dt);
 if(noiseFX()<dt*2.f&&fires.size()<320)fires.push_back({e.p,{},0,1.4f,.55f,false});
 if(it->second<=0){V push=dir(e.angle)*2.f;burning.erase(it);hitGuest(j,0,push,99);}}
 for(auto it=burning.begin();it!=burning.end();)if(it->second<-3.f)it=burning.erase(it);else ++it;}
 // Glass walls hold the crowd back (stacked climbers can top them).
 for(int i=int(walls.size())-1;i>=0;--i){auto& w=walls[i];w.age+=dt;if(w.age>=w.life&&w.life>0)shatter(w);
 if(w.life<0){walls.erase(walls.begin()+i);continue;}
 V d=w.b-w.a;float L2=dot3(d,d);V n=cross(Z,d).unit();
 auto hold=[&](V& p,float z){float along=dot3(p-w.a,d)/L2;if(along<-.04f||along>1.04f)return;
 float top=pathHeight(w.a+d*clamp(along,0.f,1.f))+w.h;if(z>top-.35f)return;
 float sd=dot3(p-w.a,n);if(fabsf(sd)<.45f){float side=sd<0?-1.f:1.f;p+=n*(side*.45f-sd);}};
 for(auto& e:guests){V q=e.p;hold(q,standing(e));e.p.x=q.x;e.p.y=q.y;}
 V hq=hero;hold(hq,foot);hero.x=hq.x;hero.y=hq.y;}
 // Bridges: spans appear one by one, bullets and blasts break them.
 for(int bi=int(bridges.size())-1;bi>=0;--bi){auto& b=bridges[bi];float prev=b.age;b.age+=dt;bool any=false;
 for(auto& sp:b.s){if(sp.alive)any=true;if(prev<sp.born&&b.age>=sp.born){dirtyLine(sp.a,sp.b);if(int(sp.born/.07f+.5f)%2==0)soundAt(sp.a,S_CLANK,.5f);}}
 if(!any){bridges.erase(bridges.begin()+bi);continue;}}
 if(!bridges.empty())for(auto& sh:shots){if(explosive(sh.id)||sh.ttl<=0)continue;V a=sh.p-sh.v*dt,bb=sh.p;
 for(auto& b:bridges)for(auto& sp:b.s){if(!sp.alive||b.age<sp.born)continue;
 V m=(sp.a+sp.b)*.5f;if((m-bb).len()>3.f&&(m-a).len()>3.f)continue;
 for(int k=0;k<=4;k++){V q=a+(bb-a)*(k*.25f);V d=sp.b-sp.a;float t=clamp(dot3(q-sp.a,d)/dot3(d,d),0.f,1.f);V c=sp.a+d*t;
 if(V{q.x-c.x,q.y-c.y}.len()<.8f&&q.z>c.z-.7f&&q.z<c.z+.3f){sp.hp-=sh.id==4?2.f:sh.id==2?.6f:1.f;sh.ttl=0;burst(q,0xffe0a0,5);
 if(girderCD<=0){soundAt(q,S_GIRDER,.6f);girderCD=.12f;}if(sp.hp<=0)breakSpan(sp);break;}}
 if(sh.ttl<=0)break;}}
 // Roller: rolls downhill and along its push, crushing everything in its width.
 for(int i=int(rollers.size())-1;i>=0;--i){auto& r=rollers[i];r.age+=dt;r.hitCD-=dt;r.rollCD-=dt;
 V g{pathHeight(r.p+X*.5f)-pathHeight(r.p-X*.5f),pathHeight(r.p+Y*.5f)-pathHeight(r.p-Y*.5f),0};
 r.v+=g*(-14.f*dt);float sp=V{r.v.x,r.v.y}.len();
 if(sp<5.f&&sp>.01f)r.v=r.v*(5.f/sp);if(sp>15.f)r.v=r.v*(15.f/sp);sp=V{r.v.x,r.v.y}.len();
 r.p.x+=r.v.x*dt;r.p.y+=r.v.y*dt;float h=pathHeight(r.p)+.9f;r.p.z+=(h-r.p.z)*min(1.f,dt*10);
 V f=V{r.v.x,r.v.y,0}.unit();r.axis=cross(Z,f);r.rot+=sp*dt/.9f;
 if(r.rollCD<=0){soundAt(r.p,S_ROLL,.7f);r.rollCD=2.6f;}
 if(fx&&noiseFX()<dt*12&&puffs.size()<220)puffs.push_back({r.p-f*.6f-Z*.8f,f*-1.f+Z*.5f,0,.7f,.3f,1.f,.3f,0x8a7e74});
 for(int j=int(guests.size())-1;j>=0;--j){auto& e=guests[j];V q=e.p-r.p;q.z=0;
 if(fabsf(dot3(q,r.axis))<1.75f&&fabsf(dot3(q,f))<1.15f&&fabsf(standing(e)+.9f-r.p.z)<1.9f){
 forceGib=true;hitGuest(j,2,f*(9.f+sp)+Z*3.f,99);forceGib=false;if(r.hitCD<=0){soundAt(r.p,S_THUD,.7f);r.hitCD=.18f;}}}
 for(auto& w:walls){V d=w.b-w.a;float along=dot3(r.p-w.a,d)/dot3(d,d);if(along>-.1f&&along<1.1f&&fabsf(dot3(r.p-w.a,cross(Z,d).unit()))<1.f)shatter(w);}
 if(r.age>9||fabsf(r.p.x)>35||fabsf(r.p.y)>26){for(int k=0;k<8&&puffs.size()<220;k++)puffs.push_back({r.p-Z*.5f,dir(k*.8f)*4,0,1.f,.4f,1.6f,.4f,0x8a7e74});
 soundAt(r.p,S_THUD);rollers.erase(rollers.begin()+i);}}
 // FX lifetimes.
 for(int i=int(fxs.size())-1;i>=0;--i){auto& q=fxs[i];q.age+=dt;if(q.age<0)continue;q.p+=q.v*dt;q.v=q.v*expf(-dt*1.6f);q.v.z+=q.rise*dt;
 if(q.age>=q.life){fxs[i]=fxs.back();fxs.pop_back();}}
 for(int i=int(glows.size())-1;i>=0;--i)if((glows[i].age+=dt)>=glows[i].life){glows[i]=glows.back();glows.pop_back();}
 for(int i=int(debris.size())-1;i>=0;--i){auto& d=debris[i];d.ttl-=dt;d.v.z-=18*dt;d.p+=d.v*dt;d.angle+=d.spin*dt;
 float h=pathHeight(d.p);if(d.p.z<h){d.p.z=h;d.v=d.v*.3f;d.v.z=fabsf(d.v.z);d.spin*=.4f;d.trail=false;}
 if(d.trail&&fx&&noiseFX()<dt*30)addSprite(d.p,Z*.3f,0,.9f,.18f,.7f,1,.5f);
 if(d.ttl<=0){debris[i]=debris.back();debris.pop_back();}}
}
void drawGear(){
 if(!runMode())return;
 for(auto& t:thrown){V a=dir(t.spin),b=cross(Z,a);float k=t.kind==G_BOMB?2.4f:t.kind==G_NAPALM?1.6f:t.kind==G_CLUSTER?1.3f:t.kind==G_BOMBLET?.6f:1.f;
 int col=t.kind==G_BOMBLET?0xffc040:gearKits[t.kind].color;
 add(2,t.p,a*(.1f*k),b*(.1f*k),(Z*cosf(t.spin*.7f)+a*sinf(t.spin*.7f))*(.13f*k),t.kind==G_FRAG?0x3c5a2a:col,2);
 if(t.kind==G_FRAG&&fmodf(t.age,.3f)<.12f)spot(t.p,.5f,0xff3030,1.2f);
 if(t.kind==G_NAPALM)spot(t.p,.8f,0xff8a1e,.9f);}
 int lit=0;for(auto& f:fires)if((lit++&1)==0&&lit<180&&visible(f.p))spot(f.p,1.1f+1.2f*f.size,0xff7420,.55f*sat((f.life-f.age)/1.5f)*sat(f.age*4));
 for(auto& w:walls){V d=w.b-w.a,n=cross(Z,d).unit();float rise=sat(w.age*3),fade=sat((w.life-w.age)*2);
 for(int k=0;k<8;k++){V c=w.a+d*((k+.5f)/8);float base=pathHeight(c)-.15f,hh=w.h*rise;
 add(4,c+Z*(base+hh*.5f),d*(.5f/8*1.02f),Z*(hh*.5f),n*.05f,w.hp<4&&fmodf(clockT,.2f)<.1f?0xffffff:0x8fe9ff,60.f+.6f*fade);
 if(k<7)rod(w.a+d*((k+1)/8.f)+Z*base,w.a+d*((k+1)/8.f)+Z*(base+hh),.035f,0xbfefff,2);}
 for(float z:{0.f,1.f}){V a=w.a+Z*(pathHeight(w.a)-.15f+z*w.h*rise),b=w.b+Z*(pathHeight(w.b)-.15f+z*w.h*rise);rod(a,b,.05f,0x6fd8ee,2);}}
 for(auto& b:bridges)for(auto& sp:b.s){if(!sp.alive||b.age<sp.born)continue;
 float grow=sat((b.age-sp.born)*7);V d=(sp.b-sp.a)*grow,side=cross(Z,d).unit(),a=sp.a,c=sp.a+d;
 // Modular truss: deck plate, two rails, diagonals and cross ties.
 V m=(a+c)*.5f;add(1,m-Z*.06f,d*.5f,side*.78f,Z*.06f,0x343a46,0);for(int k=1;k<4;k++)rod(a+d*(k*.25f)-side*.76f+Z*.01f,a+d*(k*.25f)+side*.76f+Z*.01f,.025f,0x6f7889,2);
 for(int k=-1;k<=1;k+=2){V o=side*(.78f*k);
 rod(a+o,c+o,.05f,0x9aa4b6,2);rod(a+o+Z*1.05f,c+o+Z*1.05f,.045f,0xb8c4d6,2);
 rod(a+o,c+o+Z*1.05f,.03f,0x8d97a8,2);rod(a+o+Z*1.05f,a+o,.035f,0x8d97a8,2);
 rod(a+o-Z*.06f,m+o-Z*.55f,.035f,0x6f7889,2);rod(m+o-Z*.55f,c+o-Z*.06f,.035f,0x6f7889,2);}
 rod(a-side*.78f,a+side*.78f,.04f,0x8d97a8,2);
 if(sp.hp<4&&fmodf(clockT+sp.born,.5f)<.1f)spot(m,.9f,0xffb040,.6f);}
 for(auto& r:rollers){V f=V{r.v.x,r.v.y,0}.unit();
 add(2,r.p,r.axis*1.65f,f*.8f,Z*.8f,0x4a4f5c,2);
 for(int ring=0;ring<5;ring++)for(int k=0;k<8;k++){float a=r.rot+k*.785f+ring*.39f;V rad=f*cosf(a)+Z*sinf(a),q=r.p+r.axis*(-1.3f+ring*.65f);
 rod(q+rad*.72f,q+rad*1.2f,.045f,0xd9dde6,2);}
 for(int k=-1;k<=1;k+=2)add(2,r.p+r.axis*(1.62f*k),r.axis*.08f,f*.88f,Z*.88f,0xff5a2a,1);}
 for(auto& d:debris){if(!visible(d.p))continue;V a=dir(d.angle);
 if(d.len>0){V e=a*d.len+Z*(sinf(d.angle*2.3f)*d.len*.5f);rod(d.p-e,d.p+e,d.size,d.color,2);}
 else add(1,d.p,a*d.size,cross(Z,a)*(d.size*.7f),Z*(d.size*.6f),d.color,d.color==0xbff6ff||d.color==0x6fd8ee?2:0);}
}
void drawGearSprites(){
 // Premultiplied flipbooks: smoke under fire, fire, then flames.
 glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
 auto frame=[](float t,float& u,float& v){int fr=min(63,max(0,int(t*64)));u=(fr%8)*.125f;v=1-(fr/8+1)*.125f;};
 for(int sheet:{1,0}){if(!gearTex[sheet])continue;glBindTexture(GL_TEXTURE_2D,gearTex[sheet]);glBegin(GL_QUADS);
 for(auto& q:fxs)if(q.sheet==sheet&&q.age>=0){float t=q.age/q.life,u,v;frame(t,u,v);
 float a=q.alpha*(sheet==1?sat(q.age*4)*(1-t*t):1.f);
 float big=sheet==0?1.4f:1.25f;sprite(q.p,big*(q.size+(q.grow-q.size)*(1-(1-t)*(1-t))),q.rot+q.spinRate*q.age,u,v,.125f,.125f,a,a,a,a);}
 glEnd();}
 if(gearTex[2]&&(!fires.empty()||!burning.empty())){glBindTexture(GL_TEXTURE_2D,gearTex[2]);glBlendFunc(GL_ONE,GL_ONE);glBegin(GL_QUADS);
 int n=0;for(auto& f:fires){if(!visible(f.p))continue;float k=sat((f.life-f.age)/1.5f)*sat(f.age*5),sz=(.45f+.6f*f.size)*k;if(sz<.05f)continue;
 float u,v;frame(fmodf(f.age*.9f+f.size*3,1.f),u,v);sprite(f.p+Z*(sz*.42f),sz,0,u,v,.125f,.125f,.6f,.6f,.6f,.7f);if(++n>400)break;}
 for(auto& e:guests){if(burning.empty())break;if(!burning.count(burnKey(e)))continue;V b=e.p+Z*standing(e);
 for(int k=0;k<2;k++){float u,v;frame(fmodf(clockT*.8f+e.seed+k*.37f,1.f),u,v);sprite(b+Z*(.75f+.55f*k),1.5f-.4f*k,0,u,v,.125f,.125f,1,1,1,1);}}
 glEnd();}
 glBindTexture(GL_TEXTURE_2D,glowTex);glBlendFunc(GL_SRC_ALPHA,GL_ONE);glBegin(GL_QUADS);
 for(auto& g:glows){float t=g.age/g.life;auto c=rgb(g.color);sprite(g.p,g.size*(.7f+.6f*t),0,0,0,1,1,c.x,c.y,c.z,min(1.f,g.amp*flashGain)*(1-t)*(1-t));}
 for(auto& e:guests)if(e.undead&&e.undead<3&&visible(e.p)){V b=e.p+Z*(standing(e)+1.f);float k=e.undead==1?1.f:.65f,fl=.85f+.15f*sinf(clockT*4+e.seed);
 sprite(b,2.3f,0,0,0,1,1,.62f,.9f,1.f,.34f*k*fl);sprite(b,1.1f,0,0,0,1,1,.9f,.97f,1.f,.25f*k*fl);
 for(int j=0;j<5;j++)sprite(b+Z*(1.f+.85f*j),1.5f+.55f*j,0,0,0,1,1,.6f,.85f,1.f,.15f*k*fl*(1-j*.18f));}
 glEnd();glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
}
// Structures in the support map: bridge decks are walkable (and climbable by the crowd).
void stampStructures(){
 for(auto& b:bridges)for(auto& sp:b.s){if(!sp.alive||b.age<sp.born)continue;V d=sp.b-sp.a,side=cross(Z,d).unit()*.8f;
 V a0=sp.a-side,a1=sp.a+side,b0=sp.b-side,b1=sp.b+side;stamp(a0,b0,b1);stamp(a0,b1,a1);}}

// ===== 0.38 Gore: pieces, pools, XP gems, blood under the feet, the Kärcher =====
int propId(const char* n){for(int i=0;i<int(props.size());i++)if(props[i].name==n)return i;return -1;}
void propAt(int id,V o,V ax,V ay,V az,V tint={1,1,1}){
 if(id<0||id>=int(props.size()))return;
 for(auto& pp:props[id].parts){float kind=pp.layer>=0?80.f+pp.layer+(pp.shiny?.5f:0.f):(pp.shiny?2.f:0.f);
 group[pp.k].push_back({o,ax,ay,az,V{pp.tint.x*tint.x,pp.tint.y*tint.y,pp.tint.z*tint.z},kind});}}
void propYaw(int id,V o,float yaw,float s,V tint={1,1,1}){V f=dir(yaw);propAt(id,o,f*s,cross(Z,f)*s,Z*s,tint);}
struct Gib{V p,v,ax,ay,az,spin;int model;float s,age;V tint;};vector<Gib> gibs;
struct GoreBit{V p,ax,ay,az;int model;V tint;float at=clockT;};vector<GoreBit> gore;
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
// 0.50: "bodies vanish after 10 s" setting. Corpses older than 10 s leave the piles, gore pieces too.
void fadeBodies(){
 static float next=0;if(!bodyFade||keepBodies()||clockT<next)return;next=clockT+.25f;
 for(int k=0;k<int(sizeof(terrain)/sizeof(terrain[0]));k++){auto& c=terrain[k];bool ch=false;
 for(int r=int(c.frozen.size())-1;r>=0;r--)if(clockT-c.frozen[r].settledAt>10){c.frozen.erase(c.frozen.begin()+r);if(c.layers>0){if(--c.layers)buried--;}ch=true;}
 if(ch){c.h=stage==RIDGE?0.f:layerHeight(c.layers);if(stage==RIDGE)for(auto& q:c.frozen)c.h=max(c.h,q.rig.hi.z);
 if(!c.frozen.empty()){auto& b=c.frozen.back();c.top.g={b.p,{},b.type,b.seed,b.yaw,1};}invalidate(k);}}
 gore.erase(remove_if(gore.begin(),gore.end(),[](const GoreBit& g){return clockT-g.at>10;}),gore.end());}
void goreTick(float dt){
 if(stage==MENU||stage==BENCH)return;
 for(auto& q:pools)q.age+=dt;
 if(bloodFade||bodyFade){float L=bloodLife();pools.erase(remove_if(pools.begin(),pools.end(),[&](const Pool& q){return q.age>L;}),pools.end());}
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
 // Health potions: picked up by walking over them (+25 HP), they wait 40 s.
 for(int i=int(potions.size())-1;i>=0;--i){auto& q=potions[i];q.age+=dt;
 if(V{hero.x-q.p.x,hero.y-q.p.y}.len()<1.1f&&hp<maxHP()){hp=min(maxHP(),hp+25);cue(10,.6f);burst(q.p+Z*.5f,0xff3050);potions[i]=potions.back();potions.pop_back();continue;}
 if(q.age>40){potions[i]=potions.back();potions.pop_back();}}
 if(!runMode())return;
 // The Kärcher comes by itself once a minute, straight along the hero's row.
 if(cleanX>=36&&!crowdStop&&!setOn){karcherT+=dt;if(karcherT>=60){karcherT=0;cleanCD=0;clean();}}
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
 for(auto& q:pools)if(visible(q.p,2)){float r=q.size*sqrtf(sat(q.age/2.2f));if(bloodFade||bodyFade)r*=sat((bloodLife()-q.age)/(bloodFade?1.f:2.f));if(r<.02f)continue;
 add(0,q.p+Z*.012f,X*r,Y*r,Z,0x5a0812,-20.f-.92f*q.wash);}
 for(auto& g:gore)if(visible(g.p,1))propAt(g.model,g.p,g.ax,g.ay,g.az,g.tint);
 for(auto& g:gibs)propAt(g.model,g.p,g.ax*g.s,g.ay*g.s,g.az*g.s,g.tint);
 {int pi_=propId("potion");for(auto& q:potions){if(!visible(q.p,1))continue;float h=pathHeight(q.p),bob=.12f+.06f*sinf(clockT*3+q.p.x);
 V at=q.p+Z*(h+bob);if(pi_>=0)propYaw(pi_,at,clockT*1.2f+q.p.y,1.5f);else add(3,at+Z*.25f,X*.15f,Y*.15f,Z*.25f,0xff2040,1);
 spot(V{q.p.x,q.p.y,h+.03f},.9f,0xff2848,.55f+.25f*sinf(clockT*5+q.p.x));}}
 for(auto& m:gems){float a=clockT*5+m.value;V f=dir(a)*.11f,sd=cross(Z,dir(a))*.11f;
 add(3,m.p,f,sd,Z*.2f,0xff1a3a,1);spot(m.p-Z*(m.p.z-pathHeight(m.p)-.02f),.45f,0xff2040,.9f);}
}
void drawGemGlow(){
 if((gems.empty()&&potions.empty())||!glowTex)return;
 glBindTexture(GL_TEXTURE_2D,glowTex);glBlendFunc(GL_SRC_ALPHA,GL_ONE);glBegin(GL_QUADS);
 for(auto& m:gems)sprite(m.p,.55f+.1f*sinf(clockT*9+m.value),0,0,0,1,1,1.f,.15f,.25f,.8f);
 for(auto& q:potions)sprite(q.p+Z*(pathHeight(q.p)+.45f),.8f+.1f*sinf(clockT*4+q.p.x),0,0,0,1,1,1.f,.2f,.3f,.45f);
 glEnd();glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);}
void clearGore(){gibs.clear();gore.clear();pools.clear();gems.clear();potions.clear();carriedGuests=0;heroCarried=false;karcherT=0;}
void step(float dt){profT=Clock::now();
 if(turning||choosing)return;
 ice=max(0.f,ice-dt);hitSound=max(0.f,hitSound-dt);voiceWait=max(0.f,voiceWait-dt);
 clockT+=dt;if(!crowdStop)age+=dt;beat=expf(-5*fmodf(clockT*2.2f,1));
 if(stage==MENU||showroom)return;
 if(lab){
 if(demoIndex<3&&(demoWait-=dt)<=0&&active.empty()){demoDrop(demoIndex++);demoWait=1.1f;}
 simulate(dt);return;}
 if(stage==BENCH){
 countGoal=age<10?100:age<20?250:500;
 if(age>=30){stage=RESULT;if(!samples.empty()){sort(samples.begin(),samples.end());double sum=0;for(double f:samples)sum+=f;meanFPS=1000*samples.size()/sum;p99=samples[size_t(.99*samples.size())];}return;}
 if(floorf(age*22)>floorf((age-dt)*22)&&!guests.empty()){
 int j=rng()%guests.size();V p=guests[j].p+Z*(standing(guests[j])+1);V kick=dir(rnd(0,6.28))*5;
 bool blast=int(age*22)%8==0;
 splatter(p,kick,true,blast?3:1);
 if(blast)novas.push_back({p,0,4.f,kits[3].color});
 knock(j,kick,2);}
 }
 if(!crowdStop){
 if(stage==RIDGE){
 if(!akMode()){waveAge+=dt;if(waveAge>=26&&guests.empty())advanceWave();}
 spawnCD-=dt;
 if((akMode()||(waveAge>=0&&waveAge<26))&&spawnCD<=0&&guests.size()<(akMode()?1000u:500u)){addGuest();spawnCD=1.f/(akMode()?16.8f:8.4f);}
 }
 else if(stage==FIGHT){if(!setOn)spawnCD-=dt;if(!setOn)if(spawnCD<=0&&guests.size()<(akMode()?1000u:500u)){addGuest();spawnCD=(akMode()?.5f:1.f)/min(18.f,2.5f+age*.077f);}}
 else while(int(guests.size())<countGoal)addGuest(true);}
 if(setOn&&stage==FIGHT)setTick(dt);
 advanceFX(dt);muzzleI=max(0.f,muzzleI-dt*16);dashCD-=dt;fireCD-=dt;inv-=dt;cleanCD-=dt;
 aimPitch+=(aimPitchGoal-aimPitch)*(1-expf(-dt*12));
 if(runMode()||stage==CLUB){
 static float stepT=0,growlT=0;static int stepK=0;
 // Hero footsteps: one boot step per stride, quieter on the top camera.
 if(heroSpeed>1.f&&!turning){stepT-=dt*heroSpeed/7.6f;if(stepT<=0){stepT=.3f;cue(20+(stepK++%4),fpsView?.55f:.35f);bloodStep();}}else stepT=0;
 // Zombie growls: only some guests growl, volume falls with distance from the hero.
 growlT-=dt;if(growlT<=0&&!guests.empty()&&!crowdStop&&ice<=0){
 growlT=rnd(.25f,.6f)*max(.35f,1.f-guests.size()/400.f);
 auto& g=guests[rng()%guests.size()];
 if(int(abs(g.seed)*1000)%5<2){float d=(g.p-hero).len();float gain=.95f*powf(sat(1-d/32.f),2.f);
 if(gain>.04f)cue(24+int(abs(g.seed)*7919)%10,gain);}}}
 PROF(0);if(runMode()||stage==CLUB)updateSurface();if(runMode())updatePortals();PROF(1);
 V move=stage==BENCH?V{}:walk();float h=ground(hero);heroSpeed=move.len()*7.6f*altitude(h)*(shovelOn&&runMode()?.8f:1.f);
 if(shovelOn&&runMode()&&move.len()>.1f)plough(move.unit());
 if(stage==RIDGE||stage==FIGHT||stage==CLUB){
 float rise=(pathHeight(hero+move*.66f)-pathHeight(hero-move*.30f))*.67f;
 heroGrade+=((move.len()>.01f?rise:0.f)-heroGrade)*min(1.f,dt*8);
 float down=sat(-rise*2.f);
 V face=dir(aim);
 float along=dot3(face,move);
 float speedFactor=.84f+.16f*max(0.f,along)-.14f*max(0.f,-along);
 bool freeRun=stage==FIGHT;// 0.51: running over corpses on the dance floor costs no speed
 float desired=move.len()*7.6f*speedFactor*(freeRun?1.f:hill(pathHeight(hero),rise,false)*(1+.10f*down))*(1+.04f*ranks[1])*(shovelOn?.8f:1.f);
 if(move.len()<.01f)paceDJ=0;
 paceDJ+=clamp(desired-paceDJ,-dt*32,dt*42);
 heroSpeed=freeRun?paceDJ:ledgeSpeed(hero,move,foot,paceDJ);
 gait(move,rise,dt);
 }
 V wanted=lens.parallax&&!classic&&!overview?localXY(move)*sat(heroSpeed/6.f):V{};
 glide+=(wanted-glide)*(1-expf(-dt*(move.len()>.1f?3.6f:2.9f)));
 if(glide.len()<.0003f)glide={};
 hero+=move*(heroSpeed*dt);bound(hero);if(stage!=BENCH){
 float target=floorGoal(hero,move,foot);
 foot=followFloor(foot,target,footSpeed,dt);}
 cameraTick(dt);
 if(stage==RIDGE)smoothAxis(mapLift,mapRate,max(0.f,peak-4.f),dt,3.f);
 V hand=stage==BENCH?hero+Z*(1.2f+foot):hero+Z*(1.42f+foot)+dir(aim)*.55f,target=planePoint((mouseX*2-1)*cw,(mouseY*2-1)*ch,1);
 float best=1e6;
 hoverOn=false;
 if(stage==RIDGE&&!fpsView&&aimMode==0){
 // Steady aim: direction comes only from the cursor on the plane at gun height, so the beam never jumps sideways.
 // Guests standing on that line get the barrel tilted to them (pitch only).
 V pp=planePoint((mouseX*2-1)*cw,(mouseY*2-1)*ch,hand.z);V u=pp-hand;u.z=0;float far_=max(.5f,u.len());u=u.unit();
 target=hand+u*far_;cursorHit=pp;float nearest=1e9;
 for(auto& e:guests){V c=e.p+Z*(standing(e)+1);V q=c-hand;float along=q.x*u.x+q.y*u.y;if(along<.4f||along>30)continue;
 float off=fabsf(q.x*u.y-q.y*u.x);if(off>.55f||along>=nearest)continue;
 bool blocked=false;for(float t=.08f;t<.95f&&!blocked;t+=.06f){V w=hand+q*t;blocked=w.z<pathHeight(w)-.1f;}
 if(!blocked){nearest=along;target=hand+u*along+Z*(c.z-hand.z);}}
 }
 if(stage==RIDGE&&!fpsView&&aimMode!=0){
 // The guest under the cursor is a target only with a clear line over the heap.
 float score=1.65f;
 for(auto& e:guests){V u=e.p+Z*(standing(e)+1);
 float off=(screenPoint(u)-V{(mouseX*2-1)*cw,(mouseY*2-1)*ch}).len();if(off>=score)continue;
 V d=u-hand;bool blocked=false;for(float t=.08f;t<.95f&&!blocked;t+=.05f){V q=hand+d*t;blocked=q.z<pathHeight(q)-.1f;}
 if(!blocked){score=off;hoverOn=true;hoverPos=u;best=V{d.x,d.y}.len();}}
 {// Walk down the cursor's view line until it meets the floor or the heap.
 float sx=(mouseX*2-1)*cw,sy=(mouseY*2-1)*ch;cursorHit=planePoint(sx,sy,0);
 for(float z=14;z>0;z-=.06f){V q=planePoint(sx,sy,z);if(pathHeight(q)>=z){cursorHit=q;cursorHit.z=z;break;}}}
 if(aimMode==1){// Surface point, softened so the beam glides instead of hopping between bodies.
 if(!smoothInit||(smoothHit-cursorHit).len()>6){smoothHit=cursorHit;smoothInit=true;}
 smoothHit=smoothHit+(cursorHit-smoothHit)*(1-expf(-dt*9));cursorHit=smoothHit;}
 target=hoverOn&&aimMode==2?hoverPos:cursorHit;
 }
 aimLock=false;
 if(fpsView){
 // The mouse only turns the camera. Aim locks on the best guest in front of the hero
 // (cone of ~35 degrees around the view, clear line over the heap).
 float bestScore=1e9;target=hand+dir(lookYaw)*12;
 for(auto& e:guests){V c=e.p+Z*(standing(e)+1);V d=c-hand;float dist=V{d.x,d.y}.len();
 if(dist<.6f||dist>28)continue;
 float a=atan2f(d.y,d.x)-lookYaw,off=fabsf(atan2f(sinf(a),cosf(a)));if(off>.62f)continue;
 bool blocked=false;for(float t=.15f;t<.96f&&!blocked;t+=.08f){V q=hand+d*t;blocked=q.z<pathHeight(q)-.15f;}
 if(blocked)continue;
 float score=off*14+dist*.35f;if(score<bestScore){bestScore=score;target=c;aimLock=true;best=dist;}}
 lockPos=target;}
 if(autoFire&&!held&&!fpsView&&stage==RIDGE&&!hoverOn){
 V u=(target-hand);u.z=0;u=u.unit();
 for(auto& e:guests){V q=e.p-hand;q.z=0;float along=q.x*u.x+q.y*u.y;if(along<0||along>26)continue;
 float off=fabsf(q.x*u.y-q.y*u.x);if(off<.7f)best=min(best,along);}}
 if(autoFire&&!held&&!fpsView&&stage!=RIDGE&&!hoverOn){for(auto& e:guests){float d=(e.p-hero).len();if(d<best){best=d;target=e.p+Z*(standing(e)+1);}}}
 V delta=target-hand;{V dh=target-hero;dh.z=0;if(dh.len()>.9f)aim=atan2f(dh.y,dh.x);}
 aimPitchGoal=clamp(atan2f(delta.z,max(.3f,V{delta.x,delta.y}.len())),-.85f,.75f);
 laserOn=!fpsView&&(stage==RIDGE||stage==FIGHT);
 if(laserOn){
 // Thin red beam: ends on the target, or where the heap would stop the shot.
 V u=delta.unit();float reach=aimMode==0&&!hoverOn?30.f:delta.len(),t=.2f;
 for(;t<reach-.15f;t+=.1f){V q=hand+u*t;if(q.z<pathHeight(q)-.05f)break;}
 laserA=hand;laserB=hand+u*min(t,reach);}
 if(shovelOn&&runMode()){float was=scoopT;equipT-=dt;if(scoopT<0&&held&&equipT<=0){scoopT=0;cue(45,.7f);}
 if(scoopT>=0){scoopT+=dt;if(was<.25f&&scoopT>=.25f&&scoop())cue(47,.8f);if(scoopT>.6f)scoopT=-1;}}
 if(!shovelOn&&(held||(autoFire&&(fpsView?aimLock:best<(stage==RIDGE?8.4f:26.f))))&&fireCD<=0&&stage!=BENCH){
 fireKit(hand,delta);
 }
 pickups(dt);PROF(2);
 shovel(dt);PROF(3);
 static int head[80*64],link[4096];static float mountTo[4096];fill(begin(head),end(head),-1);
 auto wantsUp=[&](const Guest& e){return e.trip<=0&&e.roll<=0&&(e.climb>.55f||((hero-e.p).len()<6.f&&foot-standing(e)>.9f));};
 for(int i=0;i<int(guests.size());i++){
 auto& e=guests[i];mountTo[i]=-1;if(i>=4096||crowdStop||ice>0||e.undead||e.air>0)continue;V d=hero-e.p;float dist=d.len();
 if(stage==FIGHT||stage==RIDGE){
 e.v=d.unit()*monsterSpeed*((e.type==0?2.15f:3.1f+.19f*e.type)*min(1.27f,1+age*.002f)*(akMode()?1.5f:1.f));
 if(e.ut>0&&!e.undead){e.ut-=dt;e.v=e.v*(e.door>=0?.1f:.05f);if(e.ut<=0&&e.door>=0){breakOut(e.door);e.door=-1;}}
 if(stage==RIDGE||stage==FIGHT){
 float base=stage==RIDGE?4.55f*monsterSpeed*(akMode()?1.5f:1.f):e.v.len();slopeMotion(e,d.unit(),base,dt);}
 if(e.mount>0)e.v=e.v*.45f;
 e.p+=e.v*dt;if(e.v.len()>.05f)e.angle=atan2f(e.v.y,e.v.x);
 if(stage==RIDGE&&dist<.75&&inv<=0&&abs(standing(e)-foot)<1.2f){contacts++;inv=.57;if(advanceRun()&&!godMode){hp-=8;if(hp<=0){stage=END;return;}}}
 if(stage==FIGHT&&dist<.75&&inv<=0){inv=.57;if(!godMode){hp-=10;if(hp<=0){stage=END;return;}}}
 }else{e.angle=e.seed+.55f*sinf(clockT*2+e.seed);e.v=dir(e.angle)*1.8f;
 if(stage==BENCH)e.p+=dir(clockT+e.seed)*(dt*1.7f);}
 V& p=e.p;p.x=clamp(p.x,-35.f,35.f);p.y=clamp(p.y,-25.f,26.f);
 int k=40+int(floorf(p.x))+80*(32+int(floorf(p.y)));
 for(int row=-80;row<=80;row+=80)for(int col=-1;col<=1;col++)for(int j=head[k+row+col];j>=0;j=link[j]){
 auto& o=guests[j];V q=p-o.p;float len=q.len();
 float dz=standing(e)-standing(o);
 // Stacked guests do not shove each other sideways.
 if(fabsf(dz)<.85f&&len<.81&&len>.0001){V diff=q*(min(.0125f,(.81f-len)*.22f)/len);p+=diff;o.p+=diff*-1;}
 if(stage==RIDGE&&len<.6f){
 V ti=hero-p,tj=hero-o.p;
 if(wantsUp(e)&&-(q.x*ti.x+q.y*ti.y)>0&&dz<.5f)mountTo[i]=max(mountTo[i],standing(o)+1.3f);
 if(wantsUp(o)&&(q.x*tj.x+q.y*tj.y)>0&&dz>-.5f)mountTo[j]=max(mountTo[j],standing(e)+1.3f);}}
 link[i]=head[k];head[k]=i;
 }
 // 0.44: personal circle (a quarter of the hero's height). Zombies touch it and bite, never step inside.
 if(stage==FIGHT||stage==RIDGE)for(auto& e:guests){if(e.undead||e.air>0||fabsf(standing(e)-foot)>1.2f)continue;
 V q=e.p-hero;q.z=0;float l=q.len(),R=HERO_RING+.27f;if(l<R){V u=l>.001f?q*(1/l):dir(e.seed);e.p.x=hero.x+u.x*R;e.p.y=hero.y+u.y*R;}}
 PROF(4);if(stage!=BENCH)for(int i=0;i<int(guests.size());i++){auto& e=guests[i];if(e.undead)continue;
 float goal=floorGoal(e.p,crowdStop||ice>0?V{}:e.v.unit(),max(0.f,e.sole));
 float top=i<4096?mountTo[i]:-1.f;
 e.mount=top>goal+.3f&&top<pathHeight(e.p)+4.f?top:-1.f;
 if(e.mount>0)goal=e.mount;
 // Losing the guest underneath drops a climber hard enough to trip.
 if(e.sole-goal>1.6f&&e.trip<=0&&stage==RIDGE){e.trip=TRIPT;e.tripKind=0;}
 e.sole=followFloor(e.sole,goal,e.vertical,dt,6.5f);}
 gearTick(dt);goreTick(dt);fadeBodies();
 float fastest=0;for(auto& b:shots)fastest=max(fastest,kits[b.id].speed);
 int passes=max(1,int(ceilf(fastest*dt/.35f)));float sdt=dt/passes;
 for(int pass=0;pass<passes;pass++){
 for(int i=int(shots.size())-1;i>=0;i--){Shot& b=shots[i];
 if(b.left&&!*b.left){shots[i]=shots.back();shots.pop_back();continue;}
 float speed=kits[b.id].speed;
 if(b.id<3&&fx&&mist.size()<144&&int(age*120)%3==0)mist.push_back({b.p,b.v,0,1});
 float moveTime=min(sdt,b.travel/speed);b.p+=b.v*moveTime;b.travel-=moveTime*speed;b.ttl-=sdt;
 if(explosive(b.id)){
 bool boom=b.travel<.001f||b.ttl<=0||b.p.z<ground(b.p);
 if(!boom)for(auto& e:guests){V diff=e.p-b.p;diff.z+=standing(e)+1;if(diff.len()<.67f){boom=true;break;}}
 if(boom){nova(b);shots[i]=shots.back();shots.pop_back();}continue;}
 V forward=V{b.v.x,b.v.y,0}.unit();
 int pierced=0;
 while(b.ttl>0){
 int next=-1;float nearest=10;
 for(int j=0;j<int(guests.size());j++){auto& e=guests[j];V q=e.p-b.p;q.z=0;
 if(q.len()>=(b.id==4?.73f:.54f))continue;
 float z=standing(e);
 if(b.p.z>=z+2.2f||b.p.z<=z-.25f)continue;
 float d=q.x*forward.x+q.y*forward.y;
 if(d<nearest){nearest=d;next=j;}}
 if(next<0)break;
 bool gone=guests[next].life<=3;
 hitGuest(next,b.id,forward*(b.id==2?shove(min(.12f,kits[2].life-b.ttl)*speed):b.id==0?2.8f:b.id==1?1.6f:.48f),b.id==1?max(1,guests[next].life):b.id==2||b.id==4?3:1);
 if(b.id==1){++pierced;continue;}
 if(b.id==4){burst(b.p,b.color,9);if(novas.size()<16)novas.push_back({b.p,0,1.33f,b.color});}
 if(!b.left||--*b.left==0||!gone)b.ttl=0;
 }
 {bool inside=stage==RIDGE&&!explosive(b.id)&&b.ttl>0&&b.p.z<pathHeight(b.p)-.05f&&b.p.z>.15f&&b.p.z<ground(b.p)+.6f;bool entered=inside&&!b.buried;b.buried=inside;
 if(entered){
 // Into the heap: a splash of blood; only the AK goes on through.
 splatter(b.p+Z*.05f,V{-b.v.x,-b.v.y,0}.unit()*1.5f,false,b.id);
 if(blood==2&&drops.size()<420)for(int q=0;q<3;q++)drops.push_back({b.p+Z*.05f,dir(noiseFX()*6.28f)*2.2f+Z*(2.5f+2*noiseFX()),1.1f,.08f,noiseFX()*6,0x7a0c1e,true});
 if(b.id!=1)b.ttl=0;}}
 if(stage!=RIDGE&&b.id!=1&&b.ttl>0&&b.p.z<ground(b.p)){auto& c=terrain[cell(b.p)];if(c.layers){invalidate(cell(b.p));burst(b.p,gold);c.frozen.pop_back();
 if(--c.layers==0)c=Cell{};else{buried--;c.h=0;for(auto& r:c.frozen)c.h=max(c.h,r.articulated?r.rig.hi.z:r.p.z+.235f);
 auto& r=c.frozen.back();c.top.g.p=r.p;c.top.g.angle=r.yaw;c.top.g.seed=r.seed;c.top.g.type=r.type;c.top.base=r.p.z;}}b.ttl=0;}
 if(stage==RIDGE&&b.id!=1&&b.ttl>0&&b.p.z<ground(b.p)-.12f){
   // Keep the test ridge intact. Repeated impacts must not erase the slope.
   burst(b.p,cyan,3);b.ttl=0;
 }
 if(b.ttl<=0){shots[i]=shots.back();shots.pop_back();}}
 }
 PROF(5);simulate(dt);PROF(6);
 for(int i=int(falls.size())-1;i>=0;i--){auto& b=falls[i];b.age+=dt;
 // Slide only while in motion. Lower poses are never moved by a new contact.
 if(b.age<.66f&&stage==RIDGE){
 int k=cell(b.g.p),pick=k;
 for(int j:{k-1,k+1,k-NX,k+NX})if(j>=0&&j<NX*NY&&terrain[j].h+1.1f<terrain[pick].h)pick=j;
 if(pick!=k){V d=V{(pick%NX+.5f)*.8f-36,(pick/NX+.5f)*.8f-27,b.g.p.z}-b.g.p;b.v+=d.unit()*(12*dt);}
 }
 b.v.z-=dt*15;b.g.p+=b.v*dt;bound(b.g.p);
 b.g.angle+=dt*b.spin;b.spin*=max(0.f,1-dt*(b.age>.5f?18:3));b.tilt=(pi*.5f)*sat(b.age*(b.style==1?3.6f:2.55f));
 float f=terrain[cell(b.g.p)].h;if(stage!=RIDGE)f=min(1.18f,f);
 if(b.g.p.z<=f){
 b.g.p.z=f;b.v.z=0;
 float drag=max(0.f,1-dt*(b.age>.56f?21:4));b.v.x*=drag;b.v.y*=drag;
 if(b.age>.73f&&b.v.len()<.035f&&abs(b.spin)<.035f){land(b);falls[i]=falls.back();falls.pop_back();}
 }}
 beginChoice();
 for(int i=int(sparks.size())-1;i>=0;i--){auto& s=sparks[i];s.p+=s.v*dt;s.v.z-=dt*13;s.ttl-=dt;if(s.ttl<0){s=sparks.back();sparks.pop_back();}}
}


const int looks[]={0xfa73a7,0xadc9fa,0x251f35,0xffc026,0x8f38fa,0x76f199,0xf83e38,0xfaf5ea,0x237afa,0x713bad};
// Exorcist lift: back arched, head thrown back, arms and legs hanging like a puppet's; the shake grows toward the soul flash.
Skeleton hangPose(const Guest& g){
 float h=standing(g)+g.air,sh=.012f+.05f*sat((setT-cueT::LIFT)/8.f);
 V u=dir(g.angle),lat=cross(Z,u);float back=.42f+.06f*sinf(clockT*1.3f+g.seed),hb=back+.55f;
 V up=(Z*cosf(back)-u*sinf(back)).unit(),pel=g.p+Z*(h+1.f);
 Skeleton r;auto& x=r.x;x[0]=pel;x[1]=pel+up*.55f;x[2]=x[1]+(Z*cosf(hb)-u*sinf(hb))*.333f;
 for(int i=0;i<2;i++){float j=i?1.f:-1.f,sw=.06f*sinf(clockT*1.1f+g.seed+i);
 x[3+i]=x[1]+lat*(j*.254f)-up*.02f;x[5+i]=x[3+i]-Z*.29f+lat*(j*.03f)+u*sw;x[7+i]=x[5+i]-Z*.27f+u*(sw*1.4f);
 x[9+i]=pel+lat*(j*.144f);x[11+i]=x[9+i]-Z*.39f+u*(.05f+j*.02f);x[13+i]=x[11+i]-Z*.394f-u*.06f;}
 for(int i=0;i<15;i++){float a=clockT*31+i*1.7f+g.seed*5;x[i]+=V{sinf(a),cosf(a*1.3f),sinf(a*.7f)}*sh;}
 extents(r);r.paint=g.paint;return r;}
// At rest a limb can extend across a cell border. Sample the drawn geometry,
 // not just the centre of the coarse gameplay column.
constexpr int SUB=16,SW=NX*SUB,SH=NY*SUB;
float contact[SH][SW];
constexpr int GX=SW/4,GY=SH/4;
float surface20[GY][GX];
float pathHeight(V p){
 // A rolling support envelope bridges small gaps between adjacent meshes.
 float x=(p.x+36)*5-.5f,y=(p.y+27)*5-.5f;
 int ix=int(x),iy=int(y);float best=0;
 for(int j=max(0,iy-3);j<=min(GY-1,iy+3);j++)
 for(int i=max(0,ix-3);i<=min(GX-1,ix+3);i++){
 float h=surface20[j][i];if(h<=best)continue;
 float dx=x-i,dy=y-j;
 best=max(best,h-.32f*max(0.f,sqrtf(dx*dx+dy*dy)-.94f));}
 return best;
}
float support(V center,V u,V v){
 float best=0;
 int ix=int((center.x+36)*20),iy=int((center.y+27)*20);
 for(int j=max(0,iy-5);j<=min(SH-1,iy+5);j++)
 for(int i=max(0,ix-5);i<=min(SW-1,ix+5);i++){
 float z=contact[j][i];if(z<=best)continue;
 float x=(i+.5f)*.05f-36-center.x,y=(j+.5f)*.05f-27-center.y;
 if(abs(x*u.x+y*u.y)<.209f&&abs(x*v.x+y*v.y)<.134f)best=z;
 }
 return best;
}
int testedFeet=0,below=0;float minGap=100;
void taper(V a,V b,float r,int color){
 V d=(b-a).unit();if(d.len()<.9f)return;
 V x=cross(d,abs(d.z)>.92f?X:Z).unit();
 add(8,(a+b)*.5f,x*r,cross(d,x)*r,(b-a)*.55f,color,24);}
int trimColor(int i){return i==10||i==1||i==2||i==8?cyan:i==3||i==7?gold:0xff5783;}
void outfit(V hips,V neck,V head,V f,V side,V up,float broad,int id,int cloth,int skin,bool detail){
 int accent=trimColor(id);float w=id==1||id==4||id==5?.9f:1.f;
 int hair=id==10?0x302239:id==1?0xf6bf64:id==4?0xff3c87:id==5?0x13bbc5:id==6?0xe04c28:0x301b38;
 add(6,(hips+neck)*.5f,f*(.19f*w),side*(broad*1.08f*w),(neck-hips)*.59f,cloth,id==1||id==8?21:id%3==0?22:20);
 add(7,head,f*.181,side*.17,up*.224,skin,0);
 add(1,hips+up*.088,f*.166,side*(.211*w),up*.045,ink,0);
 if(id!=2&&id!=8)add(9,head+up*.157-f*.026,f*.20,side*.194,up*.132,hair,23);
 if(id==8)ball(head+up*.04,.283,.283,.29,steel,2,3);
 if(id==4||id==1||id==5)ball(head-f*.206+up*.155,.15,.144,.168,hair,0,3);
 if(id==3||id==7){rod(head+up*.19,head+up*.43,.166,ink);add(3,head+up*.21,f*.30,side*.28,up*.04,accent,2);}
 if(id==6)add(9,head+up*.23,f*.215,side*.054,up*.161,0xff7026,23);
 if(id==0)for(float j:{-1,1})add(3,neck-f*.25+side*(j*.31f),f*.119,side*.242,(up+side*(j*.6f))*.36,0xfa9fcc,2);
 if(id==1||id==5){add(1,neck-up*.226-f*.225,f*.094,side*.165,up*.222,0x381e52,0);
 add(1,neck-up*.226-f*.33,f*.015,side*.139,up*.04,accent,1);}
 if(id==10||id==2){
 for(float j:{-1,1})add(3,head+side*(j*.184f),f*.123,side*.064,up*.127,accent,1);
 rod(head+up*.261-side*.155,head+up*.261+side*.155,.03,ink);}
 if(!detail)return;
 add(1,neck+up*.011,f*.131,side*.143,up*.055,accent,2);
 for(float j:{-1,1}){
 V eye=head+f*.166+side*(.079f*j)+up*.014;
 add(1,eye,f*.023,side*.077,up*.045,ink,0);
 add(1,eye+f*.026+up*.014,f*.006,side*.052,up*.009,accent,1);
 if(id==10||id==2)rod(neck+side*(j*.20f),hips+side*(j*.095f)+f*.16,.035,ink);
 }
 add(3,head+f*.177-up*.034,f*.047,side*.04,up*.061,skin,0);
 add(1,head+f*.165-up*.10,f*.012,side*.052,up*.01,0x672f37,0);
 add(1,hips+up*.09+f*.171,f*.014,side*.061,up*.039,gold,2);
}
bool mappingContact=false;
V movingSole[2];
struct BoneTurn{
 V pivot,target,k;float m;
 BoneTurn(V a,V b,V c,V d):pivot(a),target(c){
 V i=(b-a).unit(),j=(d-c).unit();k=cross(i,j);m=1/max(.01f,1+dot3(i,j));}
 V turn(V p)const{V v=cross(k,p);return p+v+cross(k,v)*m;}
 V point(V p)const{return target+turn(p-pivot);}
};
V animateDJ(Dancer& d,V u,V v){
 // A stationary DJ reuses the last neutral mesh, even if the aim changes.
 static bool resting=false;static float lastPitch=0;
 if(resting&&travel.len()<.0001f&&fabsf(aimPitch-lastPitch)<.004f)return {};
 resting=travel.len()<.0001f;lastPitch=aimPitch;
 // Pose in aim space. Keep shoulders, head and hands on the original aim clip.
 auto& a=d.anchors[139];float run=sat(travel.len()),f=dot3(travel,u),side=-dot3(travel,v);
 float up=max(0.f,grade)*run,down=max(0.f,-grade)*run;
 float t=2*pi*playerPhase,back=max(0.f,-f);
 // Interpolate the authored jog cycle in aim space. Only the lower body
 // follows it, attenuating the wide original stride without flattening toe-off.
 float drive=sat((f-.12f)/.78f);drive=drive*drive*(3-2*drive)*(1-.72f*up);
 float frame=fmodf(playerPhase*28.f+21.f,28.f);
 int ix=int(frame),iy=(ix+1)%28;float frac=frame-ix;
 V bob{0,.018f*run*sinf(t),run*(-.078f+.021f*cosf(2*t))-.048f*up-.021f*abs(side)};
 bob.z+=drive*(-.093f+.035f*cosf(2*t+.65f)-bob.z);
 for(int j=0;j<2;j++){
 float sign=j?1.f:-1.f;
 float phase=t+(j?pi:0.f);
 float swing=sinf(phase),air=max(0.f,cosf(phase));
 V hip=a[9+j],knee=a[11+j],ankle=a[13+j];
 // Short reverse steps, a wide lateral base, and a higher leading knee on slopes.
 V goal={-.07f+f*swing*(.314f-.096f*up-.074f*back+.03f*down)-.044f*back+sign*.046f*abs(side),
 sign*(.137f+.063f*abs(side))+side*.116f*swing,
 .105f-bob.z+air*(.158f*run+.17f*up-.049f*back-.052f*abs(side))};
 V end=ankle+(goal-ankle)*run;
 float l=(knee-hip).len(),m=(ankle-knee).len();
 V axis=(end-hip).unit();float distance=min((end-hip).len(),l+m-.0001f);
 end=hip+axis*distance;
 float mid=(l*l-m*m+distance*distance)/(2*distance);
 V bend=(knee-hip)-axis*dot3(knee-hip,axis);
 V guide=V{1,sign*.095f+side*.23f,0};
 guide=guide-axis*dot3(guide,axis);
 V joint=hip+axis*mid+(bend.unit()*(1-run)+guide.unit()*run).unit()*sqrtf(max(0.f,l*l-mid*mid));
 BoneTurn thigh(hip,knee,hip,joint),shin(knee,ankle,joint,end);
 float yaw=run*(-sign*.16f+side*.28f),c=cosf(yaw),sn0=sinf(yaw);
 auto shoe=[&](V q){return V{c*q.x-sn0*q.y,sn0*q.x+c*q.y,q.z};};
 float bottom=10;V sum{};int count=0;
 for(int i=0;i<d.nv;i++){
 short* src=&neutral[i*10];if(src[8]>10000||int(src[7]>0)==j)continue;
 auto dst=&posed[i*10];
 float z=src[8]*.0001f;
 float lower=sat((.635f-z)/.183f),toe=sat((.218f-z)/.105f),weight=sat((1.f-z)/.16f);
 for(int k:{0,3}){
 V q{src[k]*.0001f,src[k+1]*.0001f,src[k+2]*.0001f};
 V b=k?thigh.turn(q):thigh.point(q),e=k?shin.turn(q):shin.point(q);
 V point=b+(e-b)*lower;
 if(toe>0)point=point*(1-toe)+(k?shoe(q):end+shoe(q-ankle))*toe;
 point=q+(point-q)*weight;
 if(drive>0){
 auto a=&jog[(ix*d.nv+i)*10+k],b=&jog[(iy*d.nv+i)*10+k];
 V clip{a[0]+(b[0]-a[0])*frac,a[1]+(b[1]-a[1])*frac,a[2]+(b[2]-a[2])*frac};
 clip=clip*.0001f;
 if(!k){
 clip.x=-.054f+(clip.x+.054f)*.526f;
 clip.z+=.09f*sat((z-.16f)/.76f);}
 float blend=drive*sat((.996f-z)/.196f);
 point+=(clip-point)*blend;
 }
 if(k)point=point.unit();
 dst[k]=short(roundf(point.x*10000));dst[k+1]=short(roundf(point.y*10000));dst[k+2]=short(roundf(point.z*10000));
 if(!k&&z<.2f){bottom=min(bottom,point.z);if(q.z<d.shoes[139][1-j].z+.04f){sum+=point;count++;}}
 }}
 V sole=count?sum*(1.f/count):end;sole.z=bottom;
 movingSole[1-j]=sole;
 }
 {// Aim up or down: chest, arms and head bend about the shoulder line.
 V piv=(a[3]+a[4])*.5f;float c=cosf(aimPitch),sn=sinf(aimPitch);
 for(int i=0;i<d.nv;i++){short* src=&neutral[i*10];float z=src[2]*.0001f;
 float hw=sat((z-1.f)/.32f);if(hw<=0)continue;
 // Arms (forward of the chest) take the full angle, chest and head a third of it.
 V q0{src[0]*.0001f,src[1]*.0001f,z};float head=sat(1.f-(q0-a[2]).len()/.26f);
 float w=hw*(.32f+.68f*sat((q0.x-piv.x+.02f)/.14f)*(1.f-head));
 float cc=1+(c-1)*w,ss=sn*w,inv=1/sqrtf(cc*cc+ss*ss);cc*=inv;ss*=inv;
 auto dst=&posed[i*10];
 for(int k:{0,3}){float x=src[k]*.0001f,zz=src[k+2]*.0001f;if(!k){x-=piv.x;zz-=piv.z;}
 float nx=x*cc-zz*ss,nz=x*ss+zz*cc;if(!k){nx+=piv.x;nz+=piv.z;}
 dst[k]=short(roundf(nx*10000));dst[k+1]=src[k+1];dst[k+2]=short(roundf(nz*10000));}}}
 BindBuffer(GL_ARRAY_BUFFER,djVB);BufferData(GL_ARRAY_BUFFER,posed.size()*2,posed.data(),GL_STREAM_DRAW);
 return bob;
}
void person(V p,float a,int id,float stride,float tilt=0,float seed=0,bool asleep=false,bool walking=false,int anim=-1,float mark=0){
 size_t start[meshes];for(int i=1;i<meshes;i++)start[i]=group[i].size();
 bool dj=id==10,staff=id==11;int cloth=dj?0xfdf4df:staff?ink:looks[id],skin=(id%3==1?0xb77555:id%3==2?0x8d513d:0xf7bc92);
 V u=dir(a),v=cross(Z,u),up=Z*cosf(tilt)+u*sinf(tilt),front=u*cosf(tilt)-Z*sinf(tilt);
 float s=id==0?1.14f:1.f;float broad=id==0?.39f:.29f;
 V hips=p+Z*((.87f+.045f*abs(stride))*cosf(tilt)+.23f*sinf(tilt))*s;
 V feet[2];float floors[2]={};
 if(walking&&mappingContact){
 // Shoes stay horizontal as the torso bends. Solve each leg separately.
 float high=0;
 for(int i=0;i<2;i++){
 float j=i?1.f:-1.f;
 feet[i]=p+v*(j*.237f)+u*(.45f*stride*j*(1-.48f*tilt)-.24f*tilt);
 floors[i]=support(feet[i]+u*.073f,u,v);
 high=max(high,floors[i]);}
 float base=max(ground(p),high-.23f);
 if(stage==CLUB||stage==MENU)base+=max(0.f,p.z-ground(p));
 hips.z=base+(.87f-.22f*tilt+.035f*abs(stride))*s;
 for(int i=0;i<2;i++){
 float j=i?1.f:-1.f;
 feet[i].z=max(floors[i]+.084f,hips.z-.91f*s)+.19f*max(0.f,-stride*j);
 }
 }
 V neck=hips+up*(.64f*s),head=neck+up*.23f;
 if(!mappingContact){
 if(!walking&&!staff){
 auto rig=shape(p+Z*(.23f+.74f*cosf(tilt)),up,v,sinf(seed)*.105f);
 rig.paint=mark;rigMesh(rig,id,cloth);return;}
 detailed++;int frame=staff?0:anim>=0?anim:guestFrame(id,seed);
 bool heroClimb=dj&&!showroom&&!classic&&runMode()&&heroGrade>.55f;
 if(dj&&!showroom)frame=heroClimb?CLIMBF+int(fmodf(clockT*1.1f,1.f)*36)%36:139;
 float h=heightScale(id),w=widthScale(id);

 V axis=Z+u*(frame>=200?0.f:tilt*.29f);if(dj&&!showroom)axis+=playerLean;
 bool farMesh=farLOD&&!dj&&!staff&&!showroom&&!lab&&walking&&(fpsView?(p-eyePos).len()>20.f:guests.size()>300&&(p-hero).len()>12.f);
 auto& d=meshOf(bodyOf(id),farMesh?2:heroClimb?1:(showroom||dj||staff||lab||(p-hero).len()<4.f)?0:1);
 if(dj&&!showroom&&!classic){w*=1+sizeLift;h*=1+sizeLift;}
 V bob{};
 if(dj&&!showroom&&!heroClimb){bob=animateDJ(d,u,v);p+=axis*(bob.z*h)-v*(bob.y*w);}
 Inst item={p,u*(w*.0001f),v*(-w*.0001f),axis*(h*.0001f),rgb(cloth),p.z>.01f?100.f:0.f};item.fit.z=blood?mark:0.f;
 item.blend=!dj&&nextFrame(frame)!=frame?animFrac:0.f;item.hit=instHit;animFrac=0;
 if(walking&&!showroom&&!lab&&stage!=BENCH&&stage!=MENU&&frame<200&&!heroClimb&&!farMesh){
 float adjust[2]{};
 for(int leg=0;leg<2;leg++){
 V q=dj?movingSole[leg]:d.shoes[frame][leg];
 V shoe=p+(u*q.x-v*q.y)*w+axis*(q.z*h);
 float floor=support(shoe,u,v);
 float air=max(0.f,(q.z+bob.z)*h);
 float raise=floor>0?.023f:0.f;
 adjust[leg]=floor+raise-shoe.z+air;
 // Keep the swing phase and only lower a planted foot, never stretch a leg across a cliff.
 adjust[leg]=max(adjust[leg],-.23f);}
 // Isolated high contacts bend the planted leg first; the root follows the support envelope.
 float shift=max(0.f,min(adjust[0],adjust[1])-.52f);
 p.z+=shift;item.o=p;
 item.fit.x=max(-.23f,adjust[0]-shift);item.fit.y=max(-.23f,adjust[1]-shift);
 if(testing)for(int i=0;i<2;i++){
 float gap=shift+(i?item.fit.y:item.fit.x)-adjust[i];
 testedFeet++;minGap=min(minGap,gap);if(gap<-.0001f)below++;}
 }
 if(dj){
 auto point=[&](int i){V q=d.anchors[frame][i];return p+(u*q.x-v*q.y)*w+axis*(q.z*h);};
 V ear=point(2);
 {V sh=(point(3)+point(4))*.5f,rl=ear-sh;float fw=dot3(rl,u),hh=dot3(rl,axis),pa=aimPitch*.32f;
 ear=sh+(rl-u*fw-axis*hh)+u*(fw*cosf(pa)-hh*sinf(pa))+axis*(fw*sinf(pa)+hh*cosf(pa));}
 V top=ear+Z*.223;
 for(float j:{-1.f,1.f}){
 V pad=ear+v*(j*.161f);
 add(3,pad,u*.111,v*.061,Z*.132,ink,0);
 add(3,pad+v*(j*.044f),u*.087,v*.041,Z*.099,gold,2);
 add(3,pad+v*(j*.08f),u*.055,v*.014,Z*.058,cyan,1);
 rod(pad+Z*.06,top+v*(j*.112f),.029,ink);}
 rod(top-v*.115,top+v*.115,.033,ink);
 add(1,ear+u*.139+Z*.022,u*.043,v*.152,Z*.043,ink,0);
 add(1,ear+u*.185+Z*.028,u*.008,v*.139,Z*.012,cyan,1);
 if(!showroom){
 auto& kit=kits[gun];
 float pc=cosf(aimPitch),ps=sinf(aimPitch);V shoulder=(point(3)+point(4))*.5f,rel=point(8)-shoulder;
 float fwd=dot3(rel,u),hi=dot3(rel,axis);V lat=rel-u*fwd-axis*hi;
 V hand=shoulder+lat+u*(fwd*pc-hi*ps)+axis*(fwd*ps+hi*pc);
 V gu=u*pc+axis*ps,gz=axis*pc-u*ps;
 float len=gun==0?.47f:gun==1?.92f:gun==2?.9f:gun==3?1.1f:gun==4?.82f:.71f;
 float wide=gun==3?.145f:gun>=4?.12f:.078f;
 hand+=gz*.048f-gu*(flash*.84f);
 if(shovelOn&&runMode()){V w=cross(Z,u).unit(),fu=V{u.x,u.y,0}.unit();float t=scoopT<0?0.f:scoopT;
 float reach=1.15f+(t<.25f?.3f*t/.25f:.3f*(1-sat((t-.25f)/.35f))),lift=t<.25f?-.05f*t/.25f:1.25f*sinf(pi*sat((t-.25f)/.35f));
 V B=V{hero.x,hero.y,foot}+fu*reach+Z*(.1f+lift);float bp=t<.25f?-.12f:.9f*sinf(pi*sat((t-.25f)/.35f));
 V a=(fu*cosf(bp)+Z*sinf(bp)),c=(Z*cosf(bp)-fu*sinf(bp));
 rod(hand,B-a*.2f+c*.05f,.024f,0x5a3f2a,0);
 add(1,B,a*.24f,w*.34f,c*.018f,0xff7a1a,0);add(1,B-a*.23f+c*.06f,a*.02f,w*.34f,c*.07f,0xd85c0e,0);}
 else if(weaponModels&&!weaponParts[gun].empty()){
 // 0.47: guns twice as big; the pistol grip sits in the right hand, the stock ends at the shoulder.
 float L=weaponLen[gun]*gunScale,gp=min(weaponGrip[gun],.46f/L),lf=weaponLift[gun]-(gun==1?gunDrop:gunDropOf[gun]);V o=hand-gu*(L*gp)+gz*(L*lf);V gv=cross(gz,gu);
 {V front=o+gu*L;for(auto& wp:weaponParts[gun])group[wp.k].push_back({front,gu*-L,gv*-L,gz*L,wp.color,wp.kind});}
 len=L*(1-gp);hand+=gz*(L*lf);
 if(gun==4)spot(hand+gu*len,.4f,kit.color,.6f);
 }else{
 add(1,hand+gu*len*.38f,gu*len*.48f,v*wide,gz*wide,ink,0);
 add(1,hand+gu*len*.43f+gz*wide,gu*len*.41f,v*wide*.8f,gz*.028f,kit.color,1);
 if(gun==2||gun==4){for(float side:{-1.f,1.f})rod(hand+v*.09f*side,hand+v*.09f*side+gu*len,.055f,kit.color,gun==4?1:2);}
 if(gun==3||gun==5)rod(hand+gu*len*.68f,hand+gu*len,wide*1.23f,kit.color,2,3);
 if(gun==4)spot(hand+gu*len,.53,kit.color,.86f);}
 muzzle=hand+gu*len;
 if(flash>0){spot(hand+gu*len,1.28,kit.color,flash*18);glowLine(hand+gu*len,hand+gu*(len+.43f),.15f,ivory,flash*21);}}
 }
 if(showroom){auto t=[](V q){return V{q.x,.8944f*q.y-.4472f*q.z,.4472f*q.y+.8944f*q.z};};
 item.o=t(item.o);item.a=t(item.a);item.b=t(item.b);item.c=t(item.c);}
 if(dj&&!heroClimb)djFrame=frame;if(dj&&!showroom&&!heroClimb)djDraw.assign(1,item);else d.poses[frame].push_back(item);return;}
 // Ground contacts now come from the scene depth and light map.
 int m=asleep||overview?3:2;
 bool dressed=couture&&!asleep;
 if(dressed)outfit(hips,neck,head,front,v,up,broad,id,cloth,skin,showroom||lab||dj||(!overview&&(p-hero).len()<8));
 else{
 add(m,hips+up*.34,front*.226,v*broad,up*.45,cloth,id==1?2.f:0.f);
 if(!asleep)add(1,hips+up*.10,front*.224,v*broad*.88,up*.059,dj?cyan:ink,1);
 ball(head,.215,.207,.236,skin,0,m);
 if(!asleep){
 if(id!=2)ball(head+up*.135,.232,.227,.15,dj?ink:id%2?0xf0b23d:0x312031,0,m);
 rod(head+front*.186-v*.2,head+front*.186+v*.2,.051,dj?cyan:ink,1);
 if(id==1||id==5)add(1,neck-up*.24-front*.25,front*.11,v*.205,up*.25,0xed337a,2);
 if(id==3||id==7)rod(head+up*.28,head+up*.50,.21,ink);
 if(id==8)ball(head+up*.13,.32,.32,.32,steel,2,3);
 }
 }
 for(float j:{-1.f,1.f}){
 V thigh=hips+v*(j*.147f);
 V knee=thigh-up*(.394f*s)+front*(.22f*stride*j+.075f)+v*(j*.075f);
 V shoe=thigh-up*(.779f*s-.21f*max(0.f,-stride*j))+front*(.45f*stride*j)+v*(j*(.09f+.16f*sinf(tilt)));
 if(walking){
 int idx=j>0?1:0;shoe=feet[idx];
 V d=shoe-thigh;float reach=d.len();
 V bend=(u-d.unit()*(u.x*d.unit().x+u.y*d.unit().y)).unit();
 float kneeFlex=sqrtf(max(.006f,.215f*s*s-.25f*reach*reach));
 knee=thigh+d*.5f+bend*kneeFlex;
 knee.z=max(knee.z,support(knee,u,v)+.146f);
 if(testing){float gap=shoe.z-.075f-floors[idx];minGap=min(minGap,gap);testedFeet++;if(gap<-.0001f)below++;}
 }
 int pants=(id==4||id==6)?cloth:0x282238;
 if(dressed){
 taper(thigh+up*.035,knee,.151f*s,pants);taper(knee,shoe,.119f*s,pants);
 add(10,shoe+u*.073,u*.172,v*.097,Z*.075,dj?gold:ivory,0);
 if(showroom||dj)add(1,shoe+u*.07-Z*.046,u*.158,v*.092,Z*.024,ink,0);
 }else if(asleep)rod(thigh,shoe,.11,pants);else{
 rod(thigh,knee,.126,pants);rod(knee,shoe,.092,pants);
 if(walking)add(1,shoe+u*.073,u*.172,v*.097,Z*.075,dj?gold:ivory,0);
 else add(1,shoe+front*.073,front*.172,v*.097,up*.075,dj?gold:ivory,0);}
 V arm=neck+v*(j*broad*.9f)-up*.063;
 V elbow=arm+v*(.13f*j)-up*.31-front*(stride*j*.18f);
 V wrist=elbow+front*(.21f-stride*j*.19f)-up*.204;
 if(dj&&!showroom){elbow=arm-up*.21+front*.245;wrist=neck+front*.63-up*.24+v*(.11f*j);}
 else if(tilt>.1)wrist=arm+v*(j*(.55f+.19f*sinf(seed)))-up*(.31f*cosf(seed+j));
 else if(stage!=FIGHT&&stage!=RIDGE&&!staff&&!showroom)wrist=elbow+up*(.55f+.23f*stride*j)+v*(.25f*j);
 if(stage==RIDGE&&!asleep&&tilt>0&&tilt<1&&!dj&&stride!=0){
 float reach=sinf(seed+clockT*10)*j;
 elbow=arm+v*(.16f*j)+front*.28f-up*.16f;
 wrist=elbow+front*.28f+up*(.24f+.30f*reach);}
 if(dressed){
 taper(arm+up*.043,elbow,id==0?.161f:.117f,cloth);
 taper(elbow,wrist,id==0?.119f:.091f,skin);
 ball(wrist,.083,.08,.093,skin,0,3);
 if(id==2||dj||showroom)rod(wrist+(elbow-wrist)*.13,wrist+(elbow-wrist)*.31,.072,trimColor(id),1);
 }else if(asleep)rod(arm,wrist,.092,skin);
 else{rod(arm,elbow,id==0?.154f:.099f,cloth);rod(elbow,wrist,.083,skin);
 if(dj)ball(head+v*(j*.219),.117,.117,.132,cyan,1);
 if(id==0)ball(neck-front*.3+v*(j*.34),.16,.255,.32,0xffa7c1,2,3);
 if(id==2)rod(wrist-Z*.04,wrist+Z*.05,.091,pink,1);}
 }
 if(walking&&(floors[0]>.01f||floors[1]>.01f||p.z>.22f)){
 for(int k:{1,2,3,6,7,8,9,10})for(size_t i=start[k];i<group[k].size();i++)group[k][i].kind+=100;
 }
 if(dj&&!showroom){rod(neck+front*.44-up*.24,neck+front*1.01-up*.24,.097,steel,2);
 if(fireCD>(gun==2?.46f:gun==1?.035f:.11f))spot(p+front+Z*1.23,1.2,gold);}
}

void drawRig(const Skeleton& sk,int look,float fade=0){
 const auto& x=sk.x;int cloth=looks[look],skin=look%3==1?0xb77555:look%3==2?0x8d513d:0xf7bc92;
 int pants=look==4||look==6?cloth:0x282238;
 if(!mappingContact){rigMesh(sk,look,cloth,fade);return;}
 if(couture&&!mappingContact){
 V up=(x[1]-x[0]).unit(),side=(x[4]-x[3]).unit(),front=cross(side,up).unit();
 outfit(x[0],x[1],x[2],front,side,up,.257f,look,cloth,skin,lab);
 for(int i=0;i<2;i++){
 taper(x[3+i],x[5+i],.113,cloth);taper(x[5+i],x[7+i],.09,skin);
 taper(x[9+i],x[11+i],.135,pants);taper(x[11+i],x[13+i],.106,pants);
 ball(x[7+i],.083,.083,.08,skin,0,3);ball(x[13+i],.103,.103,.101,ivory,0,3);}
 return;}
 for(int j=0;j<M;j++){Link m=limb[j];if(j==2)continue;
 int col=j>=8?pants:(j==1||j==5||j==7)?skin:cloth;
 rod(x[m.a],x[m.b],m.r*.78f,col,look==1&&col==cloth?2:0);}
 for(int j=0;j<15;j++){float r=radius[j]*.98f;
 int col=j==2||j==7||j==8?skin:j>=13?ivory:j>=9?pants:cloth;
 ball(x[j],r,r,r,col,look==1&&col==cloth?2:0,j==2?2:3);}
 V side=(x[4]-x[3]).unit(),up=(x[1]-x[0]).unit(),face=cross(side,up).unit();
 if(look!=2)ball(x[2]+up*.083,.163,.16,.14,look%2?0xefae59:0x2d1829,0,3);
 rod(x[2]+face*.156-side*.115,x[2]+face*.156+side*.115,.042,ink);
}
void pile(Cell& c,bool surface=false){
 // Render stored transforms. Skip only deep interior layers. Exposed faces
 // keep their original colours, angles and positions even as the stack grows.
 int k=int(&c-terrain);float low=c.h;
 for(int j:{k-1,k+1,k-NX,k+NX})if(j>=0&&j<NX*NY)low=min(low,terrain[j].h);
 float cutoff=surface?c.h-.95f:low-1.05f;
 for(int j=0;j<c.layers;++j){
 const auto& r=c.frozen[j];if(j+5<c.layers)continue;(void)cutoff;
 if(r.articulated||!mappingContact){
 // Fade only settled meshes. Their object origin is unused by the palette shader.
 float fade=0;
 if(quiet&&playView&&!mappingContact){
 float t=sat((clockT-r.settledAt-.4f)/2.3f);
 float distanceLOD=sat((86.f-1.8f*height/(2.f*ch))/48.f);
 float density=sat((c.h-.35f)/2.4f);
 float strength=quiet==2?1.f:min(.78f,.3f+.34f*density+.14f*distanceLOD);
 fade=strength*t*t*(3-2*t);}
 drawRig(r.rig,r.type,fade);continue;}
 person(r.p,r.yaw,r.type,.43f,pi*.5f,r.seed,true);
 }
}
// Rasterize upward-facing triangles conservatively into 5 cm squares.
void stamp(V a,V b,V c){
 V n=cross(b-a,c-a);if(n.z<=.0000001f)return;
 float dx=-n.x/n.z,dy=-n.y/n.z,margin=.02501f*(abs(dx)+abs(dy));
 float top=max({a.z,b.z,c.z});
 auto edge=[](V p,V q,float x,float y){
 V d=q-p;return d.x*(y-p.y)-d.y*(x-p.x)>=-.02501f*(abs(d.x)+abs(d.y));};
 int x0=max(0,int((36+min({a.x,b.x,c.x}))*20)),x1=min(SW-1,int((36+max({a.x,b.x,c.x}))*20));
 int y0=max(0,int((27+min({a.y,b.y,c.y}))*20)),y1=min(SH-1,int((27+max({a.y,b.y,c.y}))*20));
 for(int j=y0;j<=y1;j++)for(int i=x0;i<=x1;i++){
 if(!dirty[(j/SUB)*NX+i/SUB]||contact[j][i]>=top)continue;
 float x=(i+.5f)*.05f-36,y=(j+.5f)*.05f-27;
 if(edge(a,b,x,y)&&edge(b,c,x,y)&&edge(c,a,x,y))
 contact[j][i]=max(contact[j][i],min(top,a.z+dx*(x-a.x)+dy*(y-a.y)+margin));}
}
void updateSurface(){
 static int wait=0;if(!rebuild||(++wait<4&&!testing))return;wait=0;
 static bool near_[NX*NY];fill(begin(near_),end(near_),false);
 for(int i=0;i<NX*NY;i++)if(dirty[i])for(int y=max(0,i/NX-3);y<=min(NY-1,i/NX+3);y++)for(int x=max(0,i%NX-3);x<=min(NX-1,i%NX+3);x++)near_[y*NX+x]=true;
 for(int i=0;i<NX*NY;i++)if(dirty[i]){
 for(int j=0;j<SUB;j++)fill_n(&contact[(i/NX)*SUB+j][(i%NX)*SUB],SUB,0.f);}
 for(int i=0;i<NX*NY;i++){
 auto& c=terrain[i];if(!c.layers)continue;
 if(!near_[i])continue;
 size_t prior[4];for(int k=0;k<4;k++)prior[k]=group[k].size();mappingContact=true;pile(c,true);mappingContact=false;
 for(int k=1;k<=3;k++)for(size_t m=prior[k];m<group[k].size();m++){
 auto& a=group[k][m];auto world=[&](int idx){
 V t=meshCPU[idx*2];return a.o+a.a*t.x+a.b*t.y+a.c*t.z;};
 for(int v=first[k];v<first[k]+num[k];v+=3)stamp(world(v),world(v+1),world(v+2));
 }
 for(int k=0;k<4;k++)group[k].resize(prior[k]);
 }
 stampStructures();
 for(int k=0;k<NX*NY;k++)if(dirty[k]){
 int x0=k%NX*4,y0=k/NX*4;
 for(int y=y0;y<y0+4;y++)for(int x=x0;x<x0+4;x++){
 float h=0;for(int j=0;j<4;j++)for(int i=0;i<4;i++)
 h=max(h,contact[4*y+j][4*x+i]);
 surface20[y][x]=h;}}
 fill(begin(dirty),end(dirty),false);rebuild=false;
}
void lounge(){
 // Low cabaret tables leave the approach from the south open.
 for(int i=-7;i<=7;i++){
 V p={i*4.35f,25.15f+(i&1)*.42f,0};
 if(!visible(p,4))continue;
 int glow=(i%3)?0xfca752:0xf7517c;
 if(propsOk){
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
 box(p+Y*3.15f+Z*.94f,2.12,.22,.61,0x580f29,materials?42:0);}
 }}
void decor(){
 if(playView&&!lab)lounge();
 float t=clockT;
 for(int i=-31;i<=31;i+=2){
 if(visible({float(i),-25},8)){
 float x=i;int bm=propsOk?propId("barmod"):-1;
 if(bm>=0){propAt(bm,{x,-24.7f,0},X*1.236f,Y*-2.85f,Z*2.66f);box({x,-23.66f,.21},1.01,.052,.068,pink,1);}
 else{
 box({x,-24.7f,1.2},1.02,1.05,1.2,materials?0x3e1e10:0x321b2d,materials?40:0);
 box({x,-24.6f,2.45},1.015,1.14,.105,materials?0x5a3220:0x563632,materials?40:0);
 box({x,-23.624f,2.11},1.01,.049,.044,gold,1);
 box({x,-23.62f,.21},1.01,.052,.068,pink,1);}
 if(propsOk){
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
 }
 }
 for(int j:{-1,1}){
 float x=33.7f*j;
 if(i%6==1||i%6==-1){if(abs(i)<22&&visible({x,float(i)},5)){
 float lk=materials?42:0;
 if(propsOk){for(int s:{-1,1})propYaw(propId("sofa"),{x+.15f*j,float(i)+s*1.02f,0},j>0?pi:0.f,1.12f);}
 else{
 box({x,float(i),.53},.81,1.95,.5,0x941731,lk);
 box({x+.63f*j,float(i),1.18f},.24,2.02,.67,0x700c2b,lk);
 for(int s:{-1,1})box({x,float(i)+s*1.85f,.91},.84,.18,.49,0xac1832,lk);}}}
 }
 }
 for(int j:{-1,1}){
 person({j*6.f,-25.93f,1.66f},1.57f+.19f*sinf(t),11,0);
 for(float y=-22;y<25;y+=11){
 V base={j*35.f,y};if(!visible(base,6))continue;
 for(float q:{-.25f,.25f})rod(base+Y*q,base+Y*q+Z*5,.092,steel,materials?43:2);
 for(int k=0;k<5;k++)rod(base+Z*k+Y*.25,base+Z*(k+1)-Y*.25,.038,steel,materials?43:2);
 spot(base+Z*4.9,3,j>0?pink:cyan,.83);
 }}
 if(materials)for(int i=-34;i<=34;i+=4)if(visible({float(i),-29},6))box({float(i),-29.2f,4.f},2.f,.3f,4.f,0x4a3a36,41);
 if(propsOk){int pt=propId("portal");
 for(int i=0;i<8;i++){const V& q=portalAt[i];if(!visible(q,6))continue;float yaw=i<3?0.f:i<6?pi:-pi*.5f;
 propYaw(pt,q,yaw+pi*.5f,1.f);float pulse=.55f+.45f*sinf(clockT*3+i);
 float fill=runMode()&&stage!=RIDGE?portalFill[i]:0.f;
 spot(q+Z*1.6f+V{q.x>0?-.8f:q.x<0?.8f:0,q.y>20?-.8f:0,0},2.6f,i%2?0x5cff3a:0xa040ff,(.6f+.5f*pulse)*(1-.85f*fill));
 if(fill>.05f)spot(q+V{q.x>0?-2.2f:q.x<0?2.2f:0,q.y>20?-2.2f:0,0}+Z*(ground(q)+.1f),1.5f,fill>=1?0x46ff8c:0xff4060,.2f+.35f*fill);}}
 if(propsOk)for(int s=-1;s<=1;s++){V c={s*20.5f,-27.9f,4.45f};if(!visible(c,10))continue;
 // LED wall: three screens behind the bar (spectrum, kill counter, plasma).
 box(c-Y*.12f,9.75f,.1f,2.15f,0x0b0a12,2);box(c-Y*.02f+Z*2.12f,9.8f,.06f,.05f,gold,1);box(c-Y*.02f-Z*2.12f,9.8f,.06f,.05f,gold,1);
 group[4].push_back({c+Y*.03f,X*9.6f,Z*2.f,Y*-1.f,V{1,1,1},70.f+float(s==0?1:s<0?0:2),V{0,0,float(kills)}});}
 V disco={0,-24.8,4.25};ball(disco,1.11,1.11,1.11,steel,2);
 for(int i=0;i<36;i++){float a=i*2.39996f+t*.87f,z=(i-18)*.055f;V p=disco+dir(a)*sqrtf(1-z*z)*1.115+Z*z;box(p,.073,.073,.072,i%3?ivory:cyan,1);}
 for(int s:{-1,1})for(int i=0;i<3;i++){
 V src={float(s*(7+10*i)),-23.5f,4.7};int c=s<0?0x127bff:0xff084e;
 if(fx){
 float q=fmodf(t+i*2.3f,7.f);
 if(q<2.8)for(int k=0;k<6;k++){V p=src+V{s*sinf(float(k)*4+q)*q,q*(2.7f+k*.6f),q*.3f-2};
 for(int m=0;m<4;m++){V d=p+dir(k*3.7f+m*2.13f+t*.4f)*(q*.76f);
 glowLine(d-X*(1.2f+q),d+X*(1.2f+q),1+q,0xa0b2ef,.016f*sinf(q*1.12f));}}}
 }
}
// ===== Gallery: heroes, monsters, weapons and props, drawn by the game's own shader and lamps =====
const int galHeroes[]={10,11},galMonsters[]={0,1,2,4,5};
int galCount(int c){return c==0?2:c==1?5:c==2?6:int(props.size());}
void galSync(){int n=galCount(galCat);if(n<=0){galPick=0;return;}galPick=(galPick%n+n)%n;if(galCat==0)pickLook=galHeroes[galPick];if(galCat==1)pickLook=galMonsters[galPick];}
wstring galName(){
 if(galCat==0)return pickLook==10?L"The Boss   /   герой":L"Бармен   /   персонал";
 if(galCat==1){const wchar_t* m[]={L"Заключённый",L"Бабуля-спортсменка",L"Ортис",L"Заключённый",L"Джеки",L"Скаутша",L"Ортис",L"Заключённый",L"Бабуля-спортсменка",L"Ортис"};return pickLook<10?m[pickLook]:L"";}
 if(galCat==2)return kits[galPick].name;
 if(galPick>=int(props.size()))return L"";
 static const pair<const char*,const wchar_t*> tr[]={{"sofa",L"Диван"},{"table",L"Стол"},{"stool",L"Табурет"},{"bottle0",L"Бутылка 1"},{"bottle1",L"Бутылка 2"},{"bottle2",L"Бутылка 3"},{"bottle3",L"Бутылка 4"},
  {"goblet0",L"Кубок 1"},{"goblet1",L"Кубок 2"},{"goblet2",L"Кубок 3"},{"karcher",L"Керхер"},{"potion",L"Зелье здоровья"},{"portal",L"Портал"},{"barmod",L"Модуль барной стойки"},
  {"heart",L"Сердце"},{"lungs",L"Лёгкие"},{"hand",L"Кисть"},{"arm",L"Рука"},{"leg",L"Нога"},{"head",L"Голова"},{"bonearm",L"Кость руки"},{"boneleg",L"Кость ноги"},{"pelvis",L"Таз"},
  {"ribcage",L"Грудная клетка"},{"spine",L"Позвоночник"},{"skull",L"Череп"},{"bone",L"Кость"},{"bonepile",L"Куча костей"},{"meat0",L"Мясо 1"},{"meat1",L"Мясо 2"},{"meat2",L"Мясо 3"},{"meat3",L"Мясо 4"}};
 for(auto& t:tr)if(props[galPick].name==t.first)return t.second;
 return wstring(props[galPick].name.begin(),props[galPick].name.end());}
float galSize=0;
void beginMode(Stage s);
void openGallery(){beginMode(CLUB);showroom=true;guests.clear();turn=0;galZoom=1;galSync();}
void colorGrade();
bool toScreen(V p,float& x,float& y,float& unit);
void lineup(){
 float spin=turn+.21f*sinf(clockT*.72f);
 auto t=[](V v){return V{v.x,.8944f*v.y-.4472f*v.z,.4472f*v.y+.8944f*v.z};};
 float bottom=0,top=2.05f,halfW=.5f;
 if(galCat<2){
  galSize=1.8f;
  person({0,0},pi*.5f+spin,pickLook,.12f*sinf(clockT*2),0,0,false,true);
 }else{
  bool gun=galCat==2;int i=galPick;
  V lo=gun?weaponLo[i]:(i<int(props.size())?props[i].lo:V{}),hi=gun?weaponHi[i]:(i<int(props.size())?props[i].hi:V{});
  V e=hi-lo;float ext=max({e.x,e.y,e.z,.01f}),s=1.4f/ext;galSize=gun?ext*weaponLen[i]:ext;
  float a=pi*.5f+spin+clockT*.35f;V f=dir(a),sd=cross(Z,f);V ax=f*s,ay=sd*s,az=Z*s;
  float z0=gun?.5f:0.f;
  V o=(ax*((lo.x+hi.x)*.5f)+ay*((lo.y+hi.y)*.5f))*-1.f+Z*(z0-lo.z*s);
  if(gun){for(auto& wp:weaponParts[i])group[wp.k].push_back({o,ax,ay,az,wp.color,wp.kind});}
  else propAt(i,o,ax,ay,az);
  bottom=z0;top=z0+e.z*s;halfW=.7f;}
 // Frame the model: fit its height and width on screen, then centre it between the tabs and the name bar.
 cw=3.f;cam={0,0};
 for(int pass=0;pass<2;pass++){
  ch=cw*height/width/.774f;
  float x0,y0,u0,x1,y1,u1,xa,ya,ua;cam={0,0};
  V mid=Z*((bottom+top)*.5f);
  toScreen(t(Z*bottom),x0,y0,u0);toScreen(t(Z*top),x1,y1,u1);toScreen(t(mid+X*halfW),xa,ya,ua);
  float sy=fabsf(y1-y0),sx=fabsf(xa)*2;
  if(pass==0){float k=max({sy/(galCat<2?1.02f:1.3f),sx/1.1f,.05f});cw*=k/galZoom;continue;}
  float ym,yn,um;toScreen(t(mid),xa,ym,um);cam={0,1.f};toScreen(t(mid),xa,yn,um);
  float slopeY=yn-ym;cam={0,fabsf(slopeY)>1e-5f?(-.08f-ym)/slopeY:0.f};}
 for(int k=1;k<meshes;k++){if(k==4||k==5)continue;for(auto& a:group[k]){a.o=t(a.o);a.a=t(a.a);a.b=t(a.b);a.c=t(a.c);}}
 paint();
 colorGrade();
}
int loadTGA(const wstring& path,GLuint& tex){
 FILE* f=_wfopen(path.c_str(),L"rb");if(!f)return 0;
 unsigned char h[18];if(fread(h,1,18,f)!=18||h[2]!=2||h[16]!=32){fclose(f);return 0;}
 int w=h[12]|h[13]<<8,hh=h[14]|h[15]<<8;vector<unsigned char> px(size_t(w)*hh*4);
 fseek(f,18+h[0],SEEK_SET);size_t n=fread(px.data(),1,px.size(),f);fclose(f);if(n!=px.size())return 0;
 if(h[17]&32)for(int y=0;y<hh/2;y++)swap_ranges(px.begin()+size_t(y)*w*4,px.begin()+size_t(y+1)*w*4,px.begin()+size_t(hh-1-y)*w*4);
 glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,hh,0,GL_BGRA,GL_UNSIGNED_BYTE,px.data());GenerateMipmap(GL_TEXTURE_2D);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 for(int k:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,k,GL_CLAMP_TO_EDGE);
 glBindTexture(GL_TEXTURE_2D,0);return 1;}
void loadFX(){
 wchar_t path[2048];GetModuleFileNameW(nullptr,path,2048);wstring base(path);base.resize(base.find_last_of(wchar_t(92))+1);
 loadTGA(base+L"assets/fx/Explosion01_5x5.tga",fxTex[0]);loadTGA(base+L"assets/fx/Fireball_8x8.tga",gearTex[0]);loadTGA(base+L"assets/fx/Smoke_8x8.tga",gearTex[1]);loadTGA(base+L"assets/fx/Flame_8x8.tga",gearTex[2]);loadTGA(base+L"assets/fx/Explosion02_5x5.tga",fxTex[1]);
 // Soft round glow for tracers and sparks.
 vector<unsigned char> g(64*64*4);
 for(int y=0;y<64;y++)for(int x=0;x<64;x++){float dx=(x-31.5f)/31.5f,dy=(y-31.5f)/31.5f,r=sat(1-sqrtf(dx*dx+dy*dy));
 unsigned char* p=&g[(y*64+x)*4];p[0]=p[1]=p[2]=255;p[3]=(unsigned char)(255*r*r*(.4f+.6f*r));}
 glGenTextures(1,&glowTex);glBindTexture(GL_TEXTURE_2D,glowTex);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,64,64,0,GL_RGBA,GL_UNSIGNED_BYTE,g.data());
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 for(int k:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,k,GL_CLAMP_TO_EDGE);glBindTexture(GL_TEXTURE_2D,0);}
// World point -> NDC position and NDC size of one world unit (horizontal).
bool toScreen(V p,float& x,float& y,float& unit){
 if(fpsView){float c[4];clipOf(p,c);if(c[3]<.08f)return false;x=c[0]/c[3];y=c[1]/c[3];unit=projScale/c[3]*height/width;}
 else{V q=localXY(p);float w=max(.03f,1-invDist*eyeDepth(q));V sp=screenPoint(p);x=sp.x/cw;y=-sp.y/ch;unit=1/(cw*w);}
 return abs(x)<1.6f&&abs(y)<1.6f;}
void streak(V a,V b,float width,int col,float alpha){
 float ax,ay,au,bx,by,bu;if(!toScreen(a,ax,ay,au)||!toScreen(b,bx,by,bu))return;
 float asp=float(width)/height,dx=(bx-ax)*asp,dy=by-ay,l=max(1e-5f,sqrtf(dx*dx+dy*dy));
 float nx=-dy/l,ny=dx/l;V c=rgb(col);
 float wa=width*au,wb=width*bu;
 glColor4f(c.x,c.y,c.z,0);glTexCoord2f(0,.5f);glVertex2f(ax+nx*wa,ay+ny*wa*asp);glTexCoord2f(1,.5f);glVertex2f(ax-nx*wa,ay-ny*wa*asp);
 glColor4f(c.x,c.y,c.z,alpha);glTexCoord2f(1,.5f);glVertex2f(bx-nx*wb,by-ny*wb*asp);glTexCoord2f(0,.5f);glVertex2f(bx+nx*wb,by+ny*wb*asp);}
void sprite(V p,float size,float spin,float u0,float v0,float du,float dv,float r,float g,float b,float a){
 float x,y,unit;if(!toScreen(p,x,y,unit))return;
 float h=size*unit,asp=float(width)/height,cx=cosf(spin)*h,sx=sinf(spin)*h;
 glColor4f(r,g,b,a);
 glTexCoord2f(u0,v0);glVertex2f(x+(-cx+sx),y+(-sx-cx)*asp);
 glTexCoord2f(u0+du,v0);glVertex2f(x+(cx+sx),y+(sx-cx)*asp);
 glTexCoord2f(u0+du,v0+dv);glVertex2f(x+(cx-sx),y+(sx+cx)*asp);
 glTexCoord2f(u0,v0+dv);glVertex2f(x+(-cx-sx),y+(-sx+cx)*asp);}
void drawSprites(){
 if(lab||showroom||stage==MENU)return;
 glMatrixMode(GL_PROJECTION);glLoadIdentity();glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 glDisable(GL_DEPTH_TEST);glDepthMask(0);glEnable(GL_BLEND);glEnable(GL_TEXTURE_2D);ActiveTexture(GL_TEXTURE0);
 // Explosions: smoke darkens, fire glows.
 for(auto& b:booms)if(!b.flash&&fxTex[b.sheet]){
 glBindTexture(GL_TEXTURE_2D,fxTex[b.sheet]);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glBegin(GL_QUADS);
 int fr=min(24,int(b.age/b.life*25));float t=b.age/b.life;
 sprite(b.p,b.size*(.8f+.45f*t),b.spin,(fr%5)*.2f,1-(fr/5+1)*.2f,.2f,.2f,1,1,1,min(1.f,(1-t)*3.f));glEnd();}
 if(glowTex&&!puffs.empty()){glBindTexture(GL_TEXTURE_2D,glowTex);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glBegin(GL_QUADS);
 for(auto& q:puffs){float t=q.age/q.life;auto c=rgb(q.color);float a=q.alpha*(1-t)*(1-t)*sat(q.age*30);
 sprite(q.p,q.size+(q.grow-q.size)*(1-(1-t)*(1-t)),q.age*.8f,0,0,1,1,c.x,c.y,c.z,a);}glEnd();}
 drawGearSprites();drawGemGlow();
 // Additive: muzzle flashes, bright cores of fresh explosions, tracers, sparks.
 glBlendFunc(GL_SRC_ALPHA,GL_ONE);
 for(auto& b:booms)if(fxTex[1]&&(b.flash||b.age<.25f)){
 glBindTexture(GL_TEXTURE_2D,fxTex[1]);glBegin(GL_QUADS);
 float t=b.flash?b.age/b.life:b.age/.25f;int fr=b.flash?min(3,int(t*4)):min(4,int(t*5));
 sprite(b.p,b.size*(b.flash?.8f+.5f*t:.55f),b.spin,(fr%5)*.2f,.8f,.2f,.2f,1,.92f,.75f,min(1.f,(1-t)*(b.flash?1.f:.8f)*flashGain));glEnd();}
 glBindTexture(GL_TEXTURE_2D,glowTex);glBegin(GL_QUADS);
 for(auto& s:shots)if(s.id<3){V d=s.v*(1/max(1.f,s.v.len()));
 float len=min(2.9f,(s.p-s.from).len());
 for(int k=0;k<5;k++){float a0=len*k/5,a1=len*(k+1)/5,fade=1-k/5.f;
 streak(s.p-d*a1,s.p-d*a0,.16f*(1-.12f*k),s.color,.55f*fade*fade);
 if(k<3)streak(s.p-d*(a1*.55f),s.p-d*(a0*.55f),.05f,0xfff6e0,.95f*fade);}}
 for(auto& s:shots)if(s.id>=3){V d=s.v*(1/max(1.f,s.v.len()));streak(s.p-d*1.6f,s.p,kits[s.id].size*2.4f,s.color,.7f);}
 for(auto& s:sparks)streak(s.p-s.v*.045f,s.p,.09f,s.col,.9f);
 glEnd();
 glDisable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,0);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(1);glColor4f(1,1,1,1);}
GLuint gradeProg=0,gradeTex=0;int gradeW=0,gradeH=0;
void colorGrade(){
 if(fabsf(bright-1)<.005f&&fabsf(gammaV-1)<.005f&&fabsf(satV-1)<.005f&&shockwaves.empty())return;
 if(!gradeProg)gradeProg=program(R"(#version 330
 out vec2 uv;void main(){vec2 v=vec2(gl_VertexID==1?3:-1,gl_VertexID==2?3:-1);uv=v*.5+.5;gl_Position=vec4(v,0,1);})",R"(#version 330
 in vec2 uv;out vec4 frag;uniform sampler2D scene;uniform vec4 g;uniform vec4 wv[4];uniform vec4 px;
 void main(){vec2 q=uv;
 // Shock rings: a thin band refracts the image outward, with a faint bright rim.
 float rim=0.;
 for(int i=0;i<4;i++){if(wv[i].w<=0.)continue;vec2 d=gl_FragCoord.xy-wv[i].xy;float l=length(d),w=max(10.,wv[i].z*.16);
 float b=(l-wv[i].z)/w,band=exp(-b*b*2.5)*sign(-b);q-=normalize(d+1e-4)*band*wv[i].w*w*px.xy*1.4;rim+=exp(-b*b*4.)*wv[i].w*.08;}
 vec3 c=texture(scene,q).rgb*g.x+rim;float l=dot(c,vec3(.25,.6,.15));c=max(vec3(0),mix(vec3(l),c,g.z));frag=vec4(pow(c,vec3(1./g.y)),1);})");
 if(!gradeTex||gradeW!=width||gradeH!=height){if(!gradeTex)glGenTextures(1,&gradeTex);glBindTexture(GL_TEXTURE_2D,gradeTex);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);gradeW=width;gradeH=height;}
 ActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,gradeTex);glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,0,0,width,height);
 glViewport(0,0,width,height);glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);glDepthMask(0);
 BindVertexArray(vao);UseProgram(gradeProg);Uniform1i(GetUniformLocation(gradeProg,"scene"),0);Uniform4f(GetUniformLocation(gradeProg,"g"),bright,gammaV,satV,0);
 for(int i=0;i<4;i++){float a[4]={0,0,0,0};
 if(i<int(shockwaves.size())){auto& w=shockwaves[i];float t=w.age/w.life;V c=screenPoint(w.p),e=screenPoint(w.p+V{w.radius*(1-(1-t)*(1-t)*(1-t)),0,0});
 if(c.x<1e3f){float sx=width/(2*cw),sy=height/(2*ch);a[0]=(c.x+cw)*sx;a[1]=height-(c.y+ch)*sy;a[2]=max(4.f,(e-c).len()*sx);a[3]=(1-t)*(1-t);}}
 Uniform4f(GetUniformLocation(gradeProg,("wv["+to_string(i)+"]").c_str()),a[0],a[1],a[2],a[3]);}
 Uniform4f(GetUniformLocation(gradeProg,"px"),1.f/width,1.f/height,0,0);
 glDrawArrays(GL_TRIANGLES,0,3);
 BindVertexArray(0);UseProgram(0);glBindTexture(GL_TEXTURE_2D,0);glDepthMask(1);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);}
void render(){invDist=0;axes(!lab&&!showroom&&(runMode()||stage==CLUB));iceTime=ice;djFrame=-1;playView=!lab&&!showroom&&stage!=MENU;boneRows.clear();detailed=0;
 if(showroom){lineup();return;}
 cw=overview?max(39.f,24.f*width/height):max(18.f,11.8f*width/height);ch=cw*height/width/scaleY;
 cam=overview?V{0,-3}:V{clamp(hero.x,-max(0.f,36-cw),max(0.f,36-cw)),clamp(hero.y-1,-max(1.f,32-ch),max(1.f,28-ch))};
 if(stage==MENU)cam={0,-18};if(lab){cam={0,sideView?-.54f:0.f};cw=sideView?3.05f:4.1f;ch=cw*height/width/.774f;}
 if(playView&&!overview&&stage!=BENCH){

 // The camera pivot follows the torso all the way to the arena limits.
 V h=localXY(hero);
 float lower=sat((hero.y-12.f)/10.6f);
 float zoom=1+.105f*lower*lower*(3-2*lower);
 cw*=zoom;ch*=zoom;
 if(stage==RIDGE){float back=1+.075f*min(max(0.f,trackZ),8.f);cw*=back;ch*=back;}
 cw*=topZoom;ch*=topZoom;
 float z=trackZ+clamp(foot-trackZ,-.32f,.32f);
 cam={h.x+camPan.x,h.y-slope*(1.09f+z)-(softCamera?lift:0.f)+camPan.y};
 }
 if(playView&&overview&&stage!=BENCH){
 float top=stage==RIDGE?mapLift:0.f;
 cam.y=-3-.5f*slope*top;
 cw=max({cw,35*abs(cs)+26*abs(sn),(35*abs(sn)+29*abs(cs)+3+.5f*slope*top)*scaleY*width/height});
 ch=cw*height/width/scaleY;
 }
 if(playView&&!overview){
 if(lens.parallax&&!classic&&stage!=BENCH)cam+=glide*(.88f*lens.amount);
 focusDepth=eyeDepth(localXY(hero+Z*(foot+1.25f)));
 if(lens.perspective&&!classic){
 float k=tanf(lens.fov*pi/360)/(ch*scaleY);
 invDist=min(k,.54f/max(1.f,focusDepth+2.f));
 }}
 if(playView&&!overview&&shakeAmp>0&&!fpsView){V o=shakeOffset();cam.x+=o.x;cam.y+=o.y;}
 fpsView=camMode>0&&playView&&!overview&&(runMode()||stage==CLUB);
 if(fpsView){
 invDist=0;
 V look={cosf(lookPitch)*cosf(lookYaw),cosf(lookPitch)*sinf(lookYaw),sinf(lookPitch)};
 V flat=dir(lookYaw),right={-sinf(lookYaw),cosf(lookYaw),0};
 V eye=camMode==2?hero+Z*(foot+2.05f)+flat*.22f:hero+Z*(foot+1.9f)-look*shoulderDist+right*1.55f+Z*.3f;
 if(camMode==4){
 // Halo-like: over the hero's left side, distance on the mouse wheel; pulls in when the heap blocks.
 V target=hero+Z*(foot+1.75f);V offset=right*(-.95f)+Z*.15f;float dist=camDist;
 for(int i=1;i<=24;i++){float t=dist*i/24;V q=target+offset*(t/dist)-look*t;if(q.z<pathHeight(q)+.45f){dist=max(1.6f,t-.5f);break;}}
 eye=target+offset*min(1.f,dist/2.f)-look*dist;}
 if(camMode==3){
 // Megabonk-like chase: orbit the hero at 9 m, pull in when the heap blocks the view.
 V target=hero+Z*(foot+1.7f);float dist=chaseDist;
 for(int i=1;i<=24;i++){float t=dist*i/24;V q=target-look*t;if(q.z<pathHeight(q)+.45f){dist=max(2.2f,t-.6f);break;}}
 eye=target-look*dist;}
 eye.z=max(eye.z,pathHeight(eye)+.6f);if(shakeAmp>0)eye+=shakeOffset()*.6f;
 buildView(eye,look,camMode==2?fpFov:camMode>=3?72.f:68.f,float(width)/height);
 V h=localXY(hero);cam={h.x,h.y};cw=ch=30;
 }
 if(stage==MENU&&!lab&&!showroom){
 // 0.48 lobby: the hero faces the camera; a slow sway keeps the shot alive.
 float sway=.1f*sinf(clockT*.35f);V f=dir(aim+.62f+sway);
 V eye=hero+f*6.4f+Z*(foot+1.55f),at=hero+Z*(foot+1.05f);
 V look=(at-eye).unit();fpsView=true;invDist=0;aimPitch=-.55f;
 buildView(eye,look,38.f,float(width)/height);V h=localXY(hero);cam={h.x,h.y};cw=ch=30;}
 if(!lab)decor();
 updateSurface();
 for(auto& c:terrain)if(!hidePile&&c.layers&&visible(c.top.g.p,2.f+c.h*slope))pile(c);
 for(auto& a:slide)person(a.b.g.p,a.b.g.angle,a.b.g.type,.56,pi*.5,a.b.g.seed,true);
 if(cleanX<36){
 for(int i=0;i<11;i++){
 auto& l=load[i];if(!l.count)continue;
 int rows=min(3,1+l.count/5);
 float top=heapHeight(l.count);
 for(int j=0;j<min(9,l.count);j++){
 auto& g=l.poses[(l.count-1-j)%9].g;
 float z=max(.1f,top-.32f*(j/rows)-.11f*(j%rows));
 V pos={cleanX+1.89f+.58f*(j%rows)+.09f*cosf(i+clockT*10),cleanY+(i-5)*.641f,z+.062f*sinf(j+clockT*13)};
 person(pos,g.angle+.44f*sinf(clockT*7+i+j),g.type,.59,pi*.5,g.seed,true);
 }
 if(l.count>9)box({cleanX+2.35f,cleanY+(i-5)*.64f,top*.39f},.83,.33,top*.40f,0x593545);
 }}
 for(auto& b:active)if(visible(b.s.x[0])){instHit=hitGlow(b.hitAt);drawRig(b.s,b.look);instHit=0;}
 for(auto& b:falls)if(visible(b.g.p)&&((instHit=hitGlow(b.g.hitAt)),true))person(b.g.p,b.g.angle,b.g.type,.43f,b.tilt,b.g.seed,b.tilt>=1.5f,false,-1,b.g.paint);
 for(auto& g:guests)if(!hideGuests&&visible(g.p+Z*standing(g))){
 {float hf=hitGlow(g.hitAt);instHit=hf>0||!g.undead?hf:2.f+(g.undead==1?.45f+.35f*sat(g.ut/3.5f):.55f)+.12f*sinf(clockT*5+g.seed);}
 if(g.undead==3){rigMesh(hangPose(g),g.type,looks[g.type]);instHit=0;spot(g.p+Z*(standing(g)+.04f),.95f+.25f*sat((setT-cueT::LIFT)/8),0xbfe2ff,.35f+.5f*sat((setT-cueT::LIFT)/8));continue;}
 float s=sinf(clockT*((stage==FIGHT||stage==RIDGE)?12:6.91)+g.seed),jerk=0;

 person(g.p+Z*(standing(g)+g.air+((stage==FIGHT||stage==RIDGE)?0:.13f*abs(s))),g.angle+jerk,g.type,s,.94f*g.climb,g.seed,false,true,bodyFrame(g),g.paint);instHit=0;
 if(ice>0){V base=g.p+Z*(standing(g)+.06f);
 for(int j=0;j<4;j++){V a=base+dir(j*1.57f)*.41f;
 add(3,a+Z*.44f,X*.18f,Y*.19f,Z*(.56f+.16f*(j%2)),j%2?0x4599db:0x91eaff,2);}}}
 if(!lab&&!(fpsView&&camMode==2))person(hero+Z*foot,aim,10,sinf(clockT*14)*heroSpeed/7.6f,0,0,false,true);
 if(laserOn&&!fpsView&&playView&&stage!=BENCH){
 V a=(muzzle-hero).len()<3?muzzle:laserA;
 glowLine(a,laserB,.05f,0xff2a3a,.75f);spot(laserB,.22f,0xff3040,.95f);
 if(hoverOn){spot(hoverPos-Z*(1-.03f),.62f,0xff3b4a,.95f);spot(hoverPos+Z*.1f,.55f,0xff3b4a,.32f);}}
 drawFX();drawGear();drawGore();
 for(auto& s:shots){if(s.id<3)continue;
 float rad=kits[s.id].size;glowLine(s.p-s.v*(s.id>=3?.083f:.023f),s.p,rad,s.color,1.48);
 if(s.id>=3){ball(s.p,rad,rad,rad,ivory,1,3);spot(s.p,rad*5,s.color,1.29);}
 else spot(s.p,.46,s.color,.69);}
 if(cleanX<36){V p={cleanX,cleanY};int kf=propsOk?propId("karcher"):-1;
 if(kf>=0)propYaw(kf,p-X*1.6f,0,1.5f);else{box(p+Z*1.19,.91,3.2,1.04,0xfcac15);box(p+Z*2.29,.58,2.75,.23,ink);}
 box(p+X*.88+Z*(bladeH*.5f),.14,3.54,bladeH*.5f,steel,2);
 box(p+X*.88+Z*bladeH,.16,3.58,.062,gold,1);
 for(int i=-4;i<=4;i++)box(p+Y*(i*.71f)+Z*2.54,.44,.105,.036,steel,2);
 for(int j=-3;j<=3;j++){V q=p+X+Y*j+Z*.32;ball(q,.72,.72,.31,steel,2);rod(q,q+dir(clockT*14)*.71,.088,cyan,1);}
 spot(p+Z*2.8,2,gold,beat);}
 if(fpsView&&camMode==2){
 V r={-sinf(lookYaw),cosf(lookYaw),0},u=cross(eyeDir,r).unit();if(u.z<0)u=u*-1;
 float kick=sat(1-fireCD*6);V g=eyePos+eyeDir*(.40f-.035f*(1-kick))+r*.16f-u*.15f;
 add(1,g,eyeDir*.15f,r*.022f,u*.028f,0x242231,2);
 add(1,g-eyeDir*.07f-u*.05f,eyeDir*.025f,r*.019f,u*.05f,0x1a1824,2);
 add(1,g+eyeDir*.13f+u*.03f,eyeDir*.02f,r*.006f,u*.006f,kits[gun].color,1);}
 if(lab&&sideView){
 // The GPU palette transforms positions and normals directly into world space.
 // Rotate its y/z rows as well as the platform for the profile camera.
 for(size_t i=0;i<boneRows.size();i+=12)for(int j=0;j<4;j++){
 float &y=boneRows[i+4+j],&z=boneRows[i+8+j],y0=y;
 y=.76f*y0-.649923f*z;z=.649923f*y0+.76f*z;}
 box({0,0,-.086f},4,1.65f,.086f,0x443654);
 box({0,1.65f,-.032f},4,.01,.018,cyan,1);
 // Rotate about the same floor origin, bringing the camera to 10 degrees.
 auto rot=[](V v){return V{v.x,.76f*v.y-.649923f*v.z,.649923f*v.y+.76f*v.z};};
 for(int k:{1,2,3,6,7,8,9,10})for(auto& inst:group[k]){
 inst.o=rot(inst.o);inst.a=rot(inst.a);inst.b=rot(inst.b);inst.c=rot(inst.c);}
 }
 paint();
 drawSprites();
 if(!lab&&!showroom)colorGrade();
}


GLuint fonts[4];float sz=1;int focus=0;vector<double> phase[3];double phaseFPS[3]={},phaseP99[3]={};
void fontInit(){
 for(int i=0;i<4;i++){
 auto font=CreateFontW(-int((i==0?16:i==1?24:i==2?56:14)*sz),0,0,0,i==2?900:600,i==2,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 auto old=SelectObject(dc,font);fonts[i]=glGenLists(512);
 wglUseFontBitmapsW(dc,0,128,fonts[i]);wglUseFontBitmapsW(dc,0x400,256,fonts[i]+128);SelectObject(dc,old);DeleteObject(font);}
}
void color(int c,float a=1){auto p=rgb(c);glColor4f(p.x,p.y,p.z,a);}
void rect(float x,float y,float w,float h,int c,float a=1);
void redDot(float x,float y){
 auto p=rgb(0xff2436);
 // Thin ring with four short ticks around the dot.
 glLineWidth(1.6f);glColor4f(p.x,p.y,p.z,.85f);glBegin(GL_LINE_LOOP);for(int i=0;i<32;i++)glVertex2f(x+12*cosf(i*pi/16),y+12*sinf(i*pi/16));glEnd();
 glBegin(GL_LINES);for(int i=0;i<4;i++){float c=cosf(i*pi/2),q=sinf(i*pi/2);glVertex2f(x+c*15,y+q*15);glVertex2f(x+c*20,y+q*20);}glEnd();glLineWidth(1);glBegin(GL_TRIANGLE_FAN);glColor4f(p.x,p.y,p.z,.42f);glVertex2f(x,y);glColor4f(p.x,p.y,p.z,0);
 for(int i=0;i<=24;i++)glVertex2f(x+11*cosf(i*pi/12),y+11*sinf(i*pi/12));glEnd();
 glBegin(GL_TRIANGLE_FAN);glColor4f(1,.35f,.4f,1);glVertex2f(x,y);glColor4f(p.x,p.y,p.z,.95f);
 for(int i=0;i<=16;i++)glVertex2f(x+3.2f*cosf(i*pi/8),y+3.2f*sinf(i*pi/8));glEnd();}
void rect(float x,float y,float w,float h,int c,float a){
 color(c,a);glBegin(GL_QUADS);glVertex2f(x,y);glVertex2f(x+w,y);glVertex2f(x+w,y+h);glVertex2f(x,y+h);glEnd();}
void txt(float x,float y,wstring str,int c=ivory,int f=0){
 color(c);glRasterPos2f(x,y);for(auto v:str)glCallList(fonts[f]+(v>=1024&&v<1280?v-896:v<128?v:63));}
wstring n(int q){return to_wstring(q);}
wstring dec(double f){wchar_t b[64];swprintf(b,64,L"%.1f",f);return b;}
wstring gpuName(){auto g=gpu.substr(0,gpu.find('/'));if(g.find("NVIDIA ")==0)g.erase(0,7);return wstring(g.begin(),g.end());}
double nowS(){return GetTickCount64()/1000.0;}
int setN();
int rows(){return slotsOpen?SLOTS+1:settingsOpen?setN()+1:stage==MENU?8:pauseGame?5:2;}
wstring settingsPath(){wchar_t p[MAX_PATH];GetModuleFileNameW(nullptr,p,MAX_PATH);wstring d(p);return d.substr(0,d.find_last_of(L"\\")+1)+L"settings.cfg";}
void loadSettings(){if(testing)return;FILE* f=_wfopen(settingsPath().c_str(),L"r");if(!f)return;float v;if(fscanf(f,"mouse %f",&v)==1)mouseSens=clamp(v,.25f,3.f);
 int lk;float hd,el,zm,px,py,b1,g1,s1;if(fscanf(f," cam %d %f %f %f %f %f",&lk,&hd,&el,&zm,&px,&py)==6){camLocked=lk;heading=hd;elevation=clamp(el,25.f,88.f);topZoom=clamp(zm,.5f,2.3f);camPan={clamp(px,-10.f,10.f),clamp(py,-10.f,10.f)};}
 if(fscanf(f," video %f %f %f",&b1,&g1,&s1)==3){bright=clamp(b1,.6f,2.f);gammaV=clamp(g1,.6f,2.2f);satV=clamp(s1,0.f,2.f);}
 int am,gm;if(fscanf(f," aim %d %d",&am,&gm)==2){aimMode=clamp(am,0,2);godMode=gm;}
 float a1,a2,a3,a4,a6,a7;int a5;if(fscanf(f," sound %f %f %f %f %d %f %f",&a1,&a2,&a3,&a4,&a5,&a6,&a7)==7){volMusic=clamp(a1,0.f,1.f);volShots=clamp(a2,0.f,1.5f);volFx=clamp(a3,0.f,1.5f);volZombie=clamp(a4,0.f,1.5f);strobeOn=a5;strobeDark=clamp(a6,0.f,.9f);flashGain=clamp(a7,0.f,2.f);}
 int ce;if(fscanf(f," ceiling %d",&ce)==1)ceilingSound=ce;
 float r1,r2,r3,r4;if(fscanf(f," reverb %f %f %f %f",&r1,&r2,&r3,&r4)==4){roomEcho=clamp(r1,0.f,1.f);weaponEcho=clamp(r2,0.f,1.f);roomSizeV=clamp(r3,0.f,1.f);monsterSpeed=clamp(r4,.2f,2.f);}
 int c1,c2;if(fscanf(f," clean %d %d",&c1,&c2)==2){bloodFade=c1;bodyFade=c2;}
 fclose(f);}
void saveSettings(){if(testing)return;FILE* f=_wfopen(settingsPath().c_str(),L"w");if(!f)return;fprintf(f,"mouse %.2f\n",mouseSens);fprintf(f,"cam %d %.2f %.2f %.3f %.2f %.2f\n",camLocked?1:0,heading,elevation,topZoom,camPan.x,camPan.y);fprintf(f,"video %.2f %.2f %.2f\n",bright,gammaV,satV);fprintf(f,"aim %d %d\n",aimMode,godMode?1:0);fprintf(f,"sound %.2f %.2f %.2f %.2f %d %.2f %.2f\n",volMusic,volShots,volFx,volZombie,strobeOn?1:0,strobeDark,flashGain);fprintf(f,"ceiling %d\n",ceilingSound?1:0);fprintf(f,"reverb %.2f %.2f %.2f %.2f\n",roomEcho,weaponEcho,roomSizeV,monsterSpeed);fprintf(f,"clean %d %d\n",bloodFade?1:0,bodyFade?1:0);fclose(f);}
wstring settingRow(int i){
 auto pc=[](float v){return to_wstring(int(roundf(v*100)))+L"%";};
 switch(i){
 case 0:return L"ЯРКОСТЬ     <   "+pc(bright)+L"   >";case 1:return L"ГАММА       <   "+pc(gammaV)+L"   >";case 2:return L"ЦВЕТ        <   "+pc(satV)+L"   >";
 case 3:return L"МЫШЬ        <   "+pc(mouseSens)+L"   >";
 case 4:return L"ПРИЦЕЛ      <   "+wstring(aimMode==0?L"ровный":aimMode==1?L"по поверхности, плавно":L"по поверхности, точно")+L"   >";
 case 5:return L"БЕССМЕРТИЕ  <   "+wstring(godMode?L"вкл":L"выкл")+L"   >";
 case 6:return L"МУЗЫКА      <   "+pc(volMusic)+L"   >";case 7:return L"ВЫСТРЕЛЫ    <   "+pc(volShots)+L"   >";
 case 8:return L"ЭФФЕКТЫ     <   "+pc(volFx)+L"   >";case 9:return L"ЗОМБИ       <   "+pc(volZombie)+L"   >";
 case 10:return L"СТРОБОСКОП  <   "+wstring(strobeOn?L"вкл":L"выкл")+L"   >";
 case 11:return strobeOn?L"ЗАТЕМНЕНИЕ СТРОБА   <   "+pc(strobeDark)+L"   >":wstring(L"ЗАТЕМНЕНИЕ СТРОБА   (строб выключен)");
 case 14:return L"ЭХО ПОМЕЩЕНИЯ   <   "+pc(roomEcho)+L"   >";case 15:return L"ЭХО ОРУЖИЯ   <   "+pc(weaponEcho)+L"   >";
 case 16:return L"РАЗМЕР ПОМЕЩЕНИЯ   <   "+wstring(roomSizeV<.25f?L"комната":roomSizeV<.5f?L"бар":roomSizeV<.75f?L"клуб":roomSizeV<.95f?L"ангар":L"собор")+L"  "+pc(roomSizeV)+L"   >";
 case 18:return L"КРОВЬ   <   "+wstring(bloodFade?L"исчезает за 3 с":L"остаётся")+L"   >";
 case 19:return L"ТЕЛА   <   "+wstring(bodyFade?L"исчезают через 10 с вместе с кровью":L"остаются")+L"   >";
 case 17:return L"СКОРОСТЬ МОНСТРОВ   <   "+pc(monsterSpeed)+L"   >";
 case 13:return L"СЛУШАТЬ     <   "+wstring(ceilingSound?L"над потолком клуба":L"в зале")+L"   >";
 case 12:return L"ВСПЫШКИ ВЫСТРЕЛОВ И ВЗРЫВОВ   <   "+pc(flashGain)+L"   >";
 default:return L"НАЗАД";}}
void nudgeVideo(int row,int d){
 auto step=[&](float& v,float lo,float hi,float st){v=clamp(roundf((v+st*d)/st)*st,lo,hi);};
 if(row==6){step(volMusic,0,1,.1f);mix::musicGain=volMusic;if(setOpen){wstring vc=L"setaudio set1 volume to "+to_wstring(int(volMusic*1000));mciSendStringW(vc.c_str(),nullptr,0,nullptr);}}
 if(row==7)step(volShots,0,1.5f,.1f);if(row==8)step(volFx,0,1.5f,.1f);if(row==9)step(volZombie,0,1.5f,.1f);
 if(row==14)step(roomEcho,0,1,.05f);if(row==15)step(weaponEcho,0,1,.05f);if(row==16)step(roomSizeV,0,1,.05f);if(row==17)step(monsterSpeed,.2f,2.f,.1f);if(row==18)bloodFade=!bloodFade;if(row==19)bodyFade=!bodyFade;
 if(row>=13&&row<=16)applyAudio();
 if(row==13&&mix::running){ceilingSound=!ceilingSound;applyAudio();}
 else if(row==13){ceilingSound=!ceilingSound;loadBank();if(setOpen){bool was=setAudio;mciSendStringW(L"close set1",nullptr,0,nullptr);setOpen=setAudio=false;if(was)setPlay();}}
 if(row==10)strobeOn=!strobeOn;if(row==11&&strobeOn)step(strobeDark,0,.9f,.1f);if(row==12)step(flashGain,0,2,.1f);
 if(row==0)bright=clamp(roundf((bright+.05f*d)*20)/20,.6f,2.f);
 if(row==1)gammaV=clamp(roundf((gammaV+.05f*d)*20)/20,.6f,2.2f);
 if(row==2)satV=clamp(roundf((satV+.05f*d)*20)/20,0.f,2.f);
 if(row==4)aimMode=(aimMode+3+d)%3;
 if(row==5)godMode=!godMode;
 if(row==3)mouseSens=clamp(roundf((mouseSens+.25f*d)*4)/4,.25f,3.f);
 saveSettings();}
void nudgeSens(int d){mouseSens=clamp(roundf((mouseSens+.25f*d)*4)/4,.25f,3.f);saveSettings();}
float rowStep(){return settingsOpen?40.f:stage==MENU&&!slotsOpen?38.f:60.f;}
int menuScroll=0,settingsSec=-1,tabHover=-1;
// 0.49: lobby tabs. tabX(i) gives the left edge and width; both drawing and clicks use it.
const wchar_t* lobbyTabs[]={L"ИГРАТЬ",L"ОРУЖИЕ",L"ГЕРОЙ",L"ГАЛЕРЕЯ",L"НАСТРОЙКИ"};
float tabW(int i){return i==4?130.f:i==3?110.f:96.f;}
float tabX(int i,float w){float x=w*.5f-310;for(int j=0;j<i;j++)x+=tabW(j)+18;return x;}
int tabAt(float x,float y,float w){if(y<14||y>52)return -1;for(int i=0;i<5;i++){float a=tabX(i,w);if(x>=a&&x<a+tabW(i))return i;}return -1;}
// 0.46: settings are split into sections; each holds rows of settingRow()/nudgeVideo().
const wchar_t* secName[]={L"ИЗОБРАЖЕНИЕ",L"ЗВУК",L"СТРОБ И ВСПЫШКИ",L"УПРАВЛЕНИЕ И ИГРА"};
const vector<int> secRows[]={{0,1,2},{13,6,7,8,9,14,15,16},{10,11,12},{3,4,5,17,18,19}};
int setN(){return settingsSec<0?4:int(secRows[settingsSec].size());}
float menuTop();
int visRows(){if(!settingsOpen)return rows();return clamp(int((height/sz-menuTop()-150)/rowStep()),3,rows());}
void fixScroll(){int v=visRows();if(!settingsOpen){menuScroll=0;return;}menuScroll=clamp(menuScroll,max(0,focus-v+1),focus);menuScroll=clamp(menuScroll,0,rows()-v);}
float menuTop(){return stage==MENU?(slotsOpen||settingsOpen?302:286):stage==RESULT?456:354;}
wstring shadowLabel(){
 return (lights==0?wstring(L"ВЫКЛ"):lights==1?wstring(L"СВЕТ"):lights==2?wstring(L"AO"):wstring(L"СВЕТ + AO"))+(lights?(softHigh?L"   HIGH":L"   STD"):L"");
}
float cardWidth(){return min(300.f,(width/sz-68.f)/3);}
int cardAt(float x,float y){
 float w=cardWidth(),left=width/sz*.5f-(3*w+32)*.5f;
 if(y<height/sz*.5f-112||y>height/sz*.5f+120)return -1;
 for(int i=0;i<3;i++)if(x>=left+i*(w+16)&&x<left+i*(w+16)+w)return i;
 return -1;}
void showChoice(float w,float h){
 rect(0,0,w,h,0x060610,.83);
 float a=cardWidth(),left=w*.5f-(3*a+32)*.5f,y=h*.5f-112;
 txt(left,y-76,L"DISCO MORTIS    /    STRIDE",gold,3);
 txt(left,y-34,L"УРОВЕНЬ "+n(lvl)+L"     /     Выбери один навык",ivory,1);
 for(int i=0;i<3;i++){
 int k=offer[i],rank=k<8?ranks[k]:0;auto& p=perks[k];float x=left+i*(a+16);
 rect(x,y,a,232,pick==i?p.color:0x383148);
 rect(x+2,y+2,a-4,228,pick==i?0x252039:0x141322);
 rect(x,y,a,5,p.color);
 rect(x+18,y+21,32,30,p.color);txt(x+29,y+42,n(i+1),ink);
 txt(x+62,y+42,k>=8?L"БОНУС":rank?L"ПРОДОЛЖЕНИЕ":L"НОВАЯ ВЕТКА",p.color,3);
 txt(x+18,y+91,p.name,ivory,1);txt(x+18,y+126,p.effect,p.color);
 txt(x+18,y+151,p.hint,0xc3bdd4,3);
 if(k<8){for(int j=0;j<3;j++)rect(x+18+j*39,y+190,33,7,j<=rank?p.color:0x453d59,j==rank?.68:1);
 txt(x+a-68,y+200,n(rank+1)+L" / 3",ivory,3);}
 }
 txt(left,y+276,L"1 / 2 / 3     Выбор      |      Стрелки и Enter      |      ЛКМ",ivory);
 txt(left,y+306,L"Время остановлено. Остаток опыта переносится.",0xb6b2ca,3);
}
float coverAt(V p){
 V q=screenPoint(p);float cover=0;
 V ray=planePoint(q.x,q.y,p.z+1.f)-p;ray.z=0;
 if(ray.len()<.01f)return 0;
 for(float z=.1f;z<12;z+=.18f){
 V at=p+ray*z;cover=max(cover,pathHeight(at)-p.z-z);
 if(cover>.5f)break;}
 return sat(cover*2);
}
void badge(float x,float y,int t,float life,float alpha){
 int tint=t<6?kits[t].color:t==6?0xff5848:t==7?gold:cyan;
 glPushMatrix();glTranslatef(x,y,0);glScalef(1.14f,1.14f,1);
 auto arc=[&](float x,float y,float a,float b,int col,float opacity=1.f,float portion=1.f){
 color(col,alpha*opacity);glBegin(GL_TRIANGLE_STRIP);
 for(int j=0;j<=48;j++){float k=2*pi*portion*j/48;float u=sinf(k),v=-cosf(k);
 glVertex2f(x+a*u,y+a*v);glVertex2f(x+b*u,y+b*v);}glEnd();};
 auto bar=[&](float x,float y,float u,float v,float width,int c){
 V n=V{v-y,x-u}.unit()*(width*.5f);color(c,alpha);glBegin(GL_QUADS);
 glVertex2f(x+n.x,y+n.y);glVertex2f(u+n.x,v+n.y);glVertex2f(u-n.x,v-n.y);glVertex2f(x-n.x,y-n.y);glEnd();};
 glBegin(GL_TRIANGLE_FAN);color(tint,.66f*alpha);glVertex2f(0,0);color(tint,0);
 for(int j=0;j<=48;j++)glVertex2f(38*cosf(j*pi/24),38*sinf(j*pi/24));glEnd();
 arc(0,0,0,19,0x090b1b,.96f);arc(0,0,16,17,tint,.55f);arc(0,0,18,20,tint,1,sat(life*.1f));
 arc(0,0,14,15,tint,.16f);
 if(t==8){for(int i=0;i<6;i++){
 V a=dir(i*pi/3+pi*.5f);bar(0,0,a.x*11,a.y*11,2,ivory);
 for(float j:{-1.f,1.f}){V b=a*6+cross(a,Z)*j*3;bar(a.x*9,a.y*9,b.x,b.y,1.6f,tint);}}}
 else if(t==7){bar(-10,3,8,3,6,tint);bar(-6,-2,1,-2,6,ivory);bar(9,-6,9,6,2,ivory);
 for(float x:{-6.f,4.f})arc(x,7,1,3,ivory);}
 else if(t==6){arc(-2,2,0,7,tint);arc(-2,2,5,6,ivory,.9,.22f);bar(0,-4,4,-8,3,ivory);
 for(int i=0;i<5;i++){V a=dir(i*2*pi/5);bar(7+a.x*2,-8+a.y*2,7+a.x*4,-8+a.y*4,1.4,gold);}}
 else if(t==4){arc(0,0,6,8,tint);arc(0,0,0,3,ivory);for(int i=0;i<4;i++){V a=dir(i*pi*.5f);bar(a.x*8,a.y*8,a.x*12,a.y*12,2,ivory);}}
 else if(t==5){bar(-6,0,6,0,8,tint);bar(-5,1,-8,9,4,ivory);bar(6,-6,6,5,3,ivory);
 for(int j=-1;j<=1;j++)bar(9,0,12,4*j,1.3f,tint);}
 else{
 glRotatef(-27,0,0,1);
 if(t==3){bar(-11,0,6,0,5,tint);bar(-5,0,-5,7,3,ivory);bar(6,0,12,0,7,ivory);bar(-10,-5,-10,5,2,ivory);}
 else if(t==2){bar(-11,3,-4,0,5,tint);bar(-5,-2,12,-2,2,ivory);bar(-5,1,12,1,2,ivory);bar(0,3,7,3,2,tint);}
 else if(t==1){bar(-11,2,-4,0,5,tint);bar(-6,0,6,0,5,ivory);bar(5,0,12,0,2,ivory);bar(-4,0,-6,7,3,tint);bar(0,2,3,8,4,tint);}
 else{bar(-8,-2,9,-2,5,ivory);bar(-4,0,-7,9,5,tint);bar(-3,3,2,3,2,ivory);bar(2,0,2,4,2,ivory);}}
 glPopMatrix();
}
void aimMark(float& x,float& y,float w,float h){
 if(!fpsView)return;x=w*.5f;y=h*.5f;float nx,ny,u;
 if(aimLock&&toScreen(lockPos,nx,ny,u)){x=(nx*.5f+.5f)*w;y=(.5f-ny*.5f)*h;
 for(float j:{-1.f,1.f}){rect(x+j*16-1,y-16,2,10,gold);rect(x+j*16-1,y+6,2,10,gold);rect(x-16,y+j*16-1,10,2,gold);rect(x+6,y+j*16-1,10,2,gold);}}}
void lootLabels(float w,float h){
 for(auto& l:loot){
 V p=l.p+Z*(pathHeight(l.p)+.72f);V label=screenPoint(p);
 float x=(.5f+.5f*label.x/cw)*w,y=(.5f+.5f*label.y/ch)*h;
 if(x<0||x>w||y<0||y>h)continue;
 badge(x,y,l.type,l.life,1-.68f*coverAt(p));}
}
bool canOrbit(){return !pauseGame&&!choosing&&!lab&&!showroom&&(runMode()||stage==CLUB);}
// Pan arrows and the lock button sit in a panel left of the globe.
struct CamButton{float x,y,w,h;int id;};
vector<CamButton> camLayout(){float w=width/sz,h=height/sz,cx=w-106-169,y=h-296;
 return {{cx-18,y-48,36,26,0},{cx-18,y+10,36,26,1},{cx-63,y-19,36,26,2},{cx+27,y-19,36,26,3},{cx-75,y+48,150,32,4}};}
void saveSettings();
bool camButtons(float x,float y){
 if(!canOrbit()||fpsView)return false;
 for(auto& b:camLayout())if(x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h){
 if(b.id==4)camLocked=!camLocked;
 else if(!camLocked){V d=b.id==0?V{0,-1}:b.id==1?V{0,1}:b.id==2?V{-1,0}:V{1,0};camPan=camPan+d*.8f;camPan.x=clamp(camPan.x,-10.f,10.f);camPan.y=clamp(camPan.y,-10.f,10.f);}
 saveSettings();return true;}
 return false;}
bool overCam(float x,float y){float w=width/sz,h=height/sz;return canOrbit()&&!fpsView&&x>w-106-251&&x<w-106-87&&y>h-296-70&&y<h-296+96;}
bool overDial(float x,float y){
 return canOrbit()&&abs(x-width/sz+106.f)<82&&abs(y-height/sz+283.f)<83;
}
void drawDial(float w,float h){
 float x=w-106,y=h-296;
 bool hot=turning||overDial(mouseX*w,mouseY*h);
 rect(x-82,y-70,164,166,ink,hot?.96f:.81f);
 txt(x-66,y-51,turning?L"ОБЗОР":L"КАМЕРА",hot?gold:cyan,3);
 txt(x+11,y-51,L"Home",ivory,3);
 auto disk=[](float a,float b,float r,int c){
 color(c);glBegin(GL_TRIANGLE_FAN);glVertex2f(a,b);
 for(int i=0;i<=80;i++)glVertex2f(a+r*cosf(i*pi/40),b+r*sinf(i*pi/40));glEnd();};
 disk(x,y,44,hot?gold:cyan);disk(x,y,42,0x102338);
 glLineWidth(max(1.f,sz));
 for(int k=-2;k<12;k++){
 bool lat=k<3;
 color(k==0?cyan:k==3?gold:0x4198aa);
 glBegin(GL_LINES);V prev;
 for(int i=0;i<=96;i++){
 float a=lat?i*pi/48:(k-3)*2*pi/9,b=lat?k*pi/6:(i/96.f-.5f)*pi;
 V u=localXY({cosf(b)*sinf(a),cosf(b)*cosf(a),sinf(b)});
 V pt={x+42*u.x,y+42*scaleY*(u.y-u.z*slope),u.y*slope+u.z};
 if(i&&prev.z>=0&&pt.z>=0){glVertex2f(prev.x,prev.y);glVertex2f(pt.x,pt.y);}
 prev=pt;}
 glEnd();}
 glLineWidth(1);disk(x,y-42*scaleY*slope,3.1f,gold);
 txt(x-68,y+64,L"Поворот  "+n((360+int(round(heading+edgeTurn)))%360),cyan,3);
 txt(x-68,y+85,L"Наклон   "+dec(elevation),ivory,3);
 // Pan arrows, zoom readout and the lock.
 {float bx=x-251;bool over=overCam(mouseX*w,mouseY*h);rect(bx,y-70,164,166,ink,over?.96f:.81f);
 txt(bx+14,y-51,camLocked?L"ВИД ЗАКРЕПЛЁН":L"СДВИГ",camLocked?gold:cyan,3);
 const wchar_t* marks[]={L"^",L"v",L"<",L">"};
 auto list=camLayout();
 for(auto& b:list){bool on=mouseX*w>=b.x&&mouseX*w<b.x+b.w&&mouseY*h>=b.y&&mouseY*h<b.y+b.h;
 if(b.id<4){rect(b.x,b.y,b.w,b.h,camLocked?0x2a2638:on?gold:0x1d3a52);txt(b.x+13,b.y+19,marks[b.id],camLocked?0x6a6680:on?ink:ivory,3);}
 else{rect(b.x,b.y,b.w,b.h,camLocked?gold:on?cyan:0x1d3a52);txt(b.x+12,b.y+22,camLocked?L"ОТКРЕПИТЬ":L"ЗАФИКСИРОВАТЬ",camLocked||on?ink:ivory,3);}}
 txt(bx+14,y+38,L"Колесо  "+n(int(roundf(100/topZoom)))+L"%",ivory,3);}
 if(hot){rect(x-321,y-150,232,56,ink,.95);txt(x-309,y-129,camLocked?L"Вид закреплён":L"ЛКМ   Тяни для поворота",ivory,3);
 txt(x-309,y-106,camLocked?L"Нажми «Открепить»":L"Home   Исходный вид",gold,3);}
}
float drawerY(){return min(166.f,height/sz-473.f);}
float* control(int j){
 switch(j){case 1:return &lens.fov;case 2:return &lens.blur;case 3:return &lens.mist;case 4:return &lens.dark;case 5:return &lens.rim;case 8:return &lens.amount;default:return nullptr;}}
void toggleMotion(){lens.parallax=!lens.parallax;glide={};}
bool adjust(float x,float y,bool down){
 if(!drawer||!canOrbit())return false;
 float yy=y-drawerY();
 if(dragLens<0&&(x<18||x>405||yy<0||yy>464))return false;
 if(down){
 int j=int(floorf((yy-54)/38));
 if(yy<50&&x>354){drawer=false;return true;}
 if(yy>=408){if(x<199){classic=!classic;glide={};}else{lens=Lens{};classic=false;glide={};}return true;}
 if(j>=0&&j<=8){classic=false;
 if(j==0)lens.perspective=!lens.perspective;
 if(j==6)lens.shadow=!lens.shadow;
 if(j==7)toggleMotion();
 if(control(j)&&x>=184){dragLens=j;SetCapture(win);}}
 }
 if(auto v=control(dragLens)){
 float t=sat((x-201)/137);*v=dragLens==1?20+20*t:t;}
 return true;}
void drawSettings(){
 float y=drawerY();rect(18,y,387,464,0x0a0b18,.96);rect(18,y,387,3,cyan);
 txt(34,y+35,L"F2   ГЛУБИНА",ivory,1);txt(249,y+33,classic?L"0.18":L"0.35",gold);txt(374,y+33,L"X",ivory);
 const wchar_t* labels[]={L"Перспектива",L"Угол обзора",L"Размытие",L"Дымка вдали",L"Дальний план",L"Контровой свет",L"Тень горы",L"F3   Параллакс",L"Сила движения"};
 for(int j=0;j<=8;j++){
 float cy=y+73+38*j;
 int tint=classic?0x88859b:cyan;
 txt(34,cy+6,labels[j],ivory,3);
 if(auto v=control(j)){float k=j==1?(*v-20)/20:*v;
 rect(201,cy-2,137,4,0x444059);rect(201,cy-2,137*k,4,tint);
 rect(197+137*k,cy-7,8,14,tint);txt(348,cy+6,n(int(round(j==1?*v:k*100)))+(j==1?L"°":L"%"),gold,3);
 }else{bool on=j==0?lens.perspective:j==6?lens.shadow:lens.parallax;
 rect(281,cy-13,101,26,on?0x164549:0x342e47);txt(308,cy+6,on?L"ВКЛ":L"ВЫКЛ",on?tint:ivory,3);}}
 rect(32,y+411,162,39,0x422d29);rect(206,y+411,181,39,0x27253c);
 txt(44,y+437,classic?L"F4   К версии 0.38":L"F4   Сравнить 0.18",gold,3);txt(261,y+437,L"Сброс",ivory,3);
}
bool panel();
void hud(){
 if(setAudio&&(!setOn||stage!=FIGHT||pauseGame))setHalt();
 glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,width/sz,height/sz,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 float w=width/sz,h=height/sz;
 if(choosing){showChoice(w,h);return;}
 if(hudOff&&!panel()&&!showroom&&stage!=BENCH){
 if(runMode())lootLabels(w,h);
 float x=mouseX*w,y=mouseY*h;if(!fpsView)redDot(x,y);else if(camMode==2)rect(w*.5f-1,h*.5f-1,3,3,ivory);return;}
 if(runMode()&&!pauseGame)lootLabels(w,h);
 if(!showroom&&stage!=MENU){rect(w-347,151,328,67,ink,.85);
 txt(w-332,175,L"H   Тени    "+shadowLabel(),lights?cyan:gold,3);
 txt(w-332,201,L"J   Свет     K   AO     L   Качество",ivory,3);
 if(freezeScene&&playView){
 rect(w-347,256,328,84,ink,.87);
 txt(w-332,328,quiet==0?L"Z    Детали: все":quiet==1?L"Z    Детали: авто":L"Z    Детали: минимум",quiet?cyan:ivory,3);
 txt(w-332,278,relief?L"U    Рельеф   +":L"U    Рельеф   —",relief?cyan:ivory,3);
 if(canOrbit())txt(w-184,278,depthStyle&&relief?L"P   Объём +":L"P   Объём -",depthStyle&&relief?gold:ivory,3);
 txt(w-332,302,djShadow?L"O    Тень DJ   +":L"O    Тень DJ   -",djShadow?cyan:ivory,3);}
 if(stage!=BENCH){rect(w-347,221,328,32,ink,.78);txt(w-332,243,freezeScene?L"G    Продолжить":L"G    Стоп-кадр",freezeScene?gold:ivory,3);
 if(runMode()&&!pauseGame){
 rect(w-190,221,171,32,crowdStop?gold:0x184247,.98f);
 txt(w-180,243,crowdStop?L"F5   Пустить толпу":L"F5   Стоп толпы",crowdStop?ink:cyan,3);
 if(crowdStop&&!freezeScene){rect(w-347,256,328,32,ink,.78);txt(w-332,278,L"Толпа стоит, Керхер ждёт",gold,3);}}}

 }
 if(showroom&&!pauseGame){
 const wchar_t* names[]={L"Купидон",L"Хром",L"Рейвер",L"Барон",L"Фуксия",L"Лагуна",L"Ирокез",L"Маэстро",L"Диско",L"Индиго",L"Диджей"};
 (void)names;txt(40,54,L"DISCO MORTIS   /   ГАЛЕРЕЯ",gold,1);
 const wchar_t* cats[]={L"Герои",L"Монстры",L"Оружие",L"Предметы"};
 for(int c=0;c<4;c++){rect(40+c*176,72,166,36,c==galCat?cyan:ink,.88f);txt(54+c*176,97,n(c+1)+L"   "+cats[c],c==galCat?ink:ivory,3);}
 txt(40,146,n(fps)+L" FPS",cyan);
 const wchar_t* motions[]={L"Покой",L"Танец",L"Бег",L"Спринт",L"Подъём",L"Кувырок"};
 txt(40,178,(galCat<2?L"X   "+wstring(motions[clip])+L"       ":wstring())+L"I   "+(metalFloor?L"Metal Plate":L"Глянец"),ivory,3);
 rect(0,h-100,w,100,ink,.87);txt(40,h-61,n(galPick+1)+L" / "+n(galCount(galCat))+L"      "+galName()+(galCat>=2?L"      "+dec(galSize)+L" м":wstring()),ivory,1);
 txt(40,h-23,L"1-4   Раздел      Влево / вправо   Модель      A / D   Поворот      Колесо   Ближе / дальше      X   Движение      Y / Esc   В меню");
 return;}
 if(stage==MENU||pauseGame||stage==RESULT||stage==END){
 if(stage==MENU&&!slotsOpen&&!settingsOpen){
 // Lobby: soft left fade instead of a solid panel, tabs on top, cards on the right.
 for(int i=0;i<14;i++)rect(i*40.f,0,40,h,0x05040c,.86f*(1-i/14.f));
 rect(0,0,w,64,0x05040c,.78f);rect(0,63,w,1,0x3a3157);
 for(int i=0;i<5;i++){float a=tabX(i,w);bool on=i==0,hv=i==tabHover;if(on||hv)rect(a,18,tabW(i),30,on?cyan:0x3a3157,on?1.f:.9f);txt(a+10,40,lobbyTabs[i],on?ink:hv?cyan:ivory,3);}
 txt(w-250,40,L"DJ   /   THE BOSS",gold,3);
 float x0=w-420,y0=96;
 rect(x0,y0,380,198,ink,.82f);rect(x0,y0,380,3,pink);
 txt(x0+18,y0+34,L"ОРУЖИЕ",gold,3);txt(x0+18,y0+74,wstring(kits[gun].name),ivory,1);
 txt(x0+18,y0+104,L"1-6 сменить    Q лопата",cyan,3);
 auto bar=[&](float y,const wchar_t* l,float v){txt(x0+18,y,l,ivory,3);rect(x0+150,y-10,200,8,0x2d2a49);rect(x0+150,y-10,200*sat(v),8,kits[gun].color);};
 bar(y0+138,L"Темп",sat(.12f/kits[gun].delay));bar(y0+160,L"Дальность",sat(kits[gun].speed*kits[gun].life/90));bar(y0+182,L"Мощь",sat(kits[gun].size/.24f));
 float y1=h-250;rect(x0,y1,380,170,ink,.82f);rect(x0,y1,380,3,cyan);
 txt(x0+18,y1+34,L"СЕТ ДНЯ",gold,3);txt(x0+18,y1+70,L"BERLIN   /   5:04",ivory,1);
 txt(x0+18,y1+100,L"Дроп на 0:30. В 2:02 все падают.",ivory,3);
 txt(x0+18,y1+124,L"Закрой 8 порталов трупами лопатой.",ivory,3);
 txt(x0+18,y1+148,L"02   НАЧАТЬ СЕТ   /   Enter",cyan,3);
 rect(49,62+44,53,5,pink);
 }else{rect(0,0,w,h,0x04030d,.21);rect(0,0,556,h,0x080611,.91);rect(49,62,53,5,pink);}
 txt(49,103,L"BERLIN     /     SIDE A     /     02:46",gold);
 txt(45,177,L"DISCO MORTIS",ivory,2);
 if(stage==MENU){
 txt(50,225,L"Пластинка на 666 минут. Первый дроп.",ivory,1);
 txt(50,258,L"Все хотят поговорить с диджеем. Лично.",cyan);
 }else if(stage==RESULT){
 txt(50,220,L"ТЕСТ   /   "+n(benchW)+L" x "+n(benchH)+(benchFX?L"   FX+":L"   FX-"),gold,1);
 txt(50,255,gpuName(),ivory,3);
 for(int i=0;i<3;i++)txt(50,294+i*32,n(i==0?100:i==1?250:500)+L" гостей      "+dec(phaseFPS[i])+L" FPS     p99 "+dec(phaseP99[i])+L" мс",cyan);
 txt(50,411,L"Среднее   "+dec(meanFPS)+L" FPS      p99   "+dec(p99)+L" мс");
 }else{
 txt(50,232,pauseGame?L"ПАУЗА":L"СЕТ ОКОНЧЕН",pink,1);
 txt(50,279,L"Время   "+n(age)+L" с       Выбыло   "+n(kills)+L"       На ногах   "+n(guests.size()));}
 const wchar_t* labels[]={L"01     СТЕНА   /   НОВЫЙ РЕЖИМ",L"02     НАЧАТЬ СЕТ",L"03     ОСМОТР КЛУБА",L"04     ТЕСТ ГРАФИКИ   /   30 с",L"",L"06     ЗАГРУЗИТЬ ИГРУ",L"07     ГАЛЕРЕЯ",L"08     ВЫХОД"};
 fixScroll();if(settingsOpen)txt(50,menuTop()-12,settingsSec<0?wstring(L"НАСТРОЙКИ"):L"НАСТРОЙКИ   /   "+wstring(secName[settingsSec]),gold,3);{int v=visRows();
 if(menuScroll>0)txt(360,menuTop()-12,L"выше ещё   (колесо мыши)",cyan,3);
 if(menuScroll+v<rows())txt(360,menuTop()+v*rowStep()+2,L"ниже ещё   (колесо мыши)",cyan,3);}
 for(int i=menuScroll;i<min(rows(),menuScroll+visRows());i++){float st=rowStep(),y=menuTop()+(i-menuScroll)*st;bool active=focus==i;
 rect(50,y,slotsOpen?620:445,st-11,active?cyan:0x242034);txt(70,y+(st<60?25.f:32.f),slotsOpen?(i==SLOTS?wstring(L"НАЗАД"):slotLabel(i)):settingsOpen?(i==setN()?wstring(L"НАЗАД"):settingsSec<0?wstring(secName[i])+L"   >":settingRow(secRows[settingsSec][i])):stage!=MENU&&pauseGame?(i==0?wstring(L"ПРОДОЛЖИТЬ"):i==1?wstring(L"СОХРАНИТЬ"):i==2?wstring(L"ЗАГРУЗИТЬ"):i==3?wstring(L"НАСТРОЙКИ"):wstring(L"В МЕНЮ")):stage==MENU?(i==4?wstring(L"05     НАСТРОЙКИ"):wstring(labels[i])):i?L"В МЕНЮ":pauseGame?L"ПРОДОЛЖИТЬ":L"ЕЩЁ РАЗ",active?ink:ivory);}
 if(slotFlash>nowS())txt(50,menuTop()-18,slotNote,cyan,3);
 else if(slotsOpen)txt(50,menuTop()-18,slotsOpen==1?L"СОХРАНИТЬ   /   выбери слот":L"ЗАГРУЗИТЬ   /   выбери слот",gold,3);
 txt(50,h-112,physical?L"P   Физика суставов   /   T в игре: тест трёх падений":L"P   Простое падение   /   T в игре: тест трёх падений",gold,3);
 txt(50,h-86,L"F11   Полный экран       F9   Эффекты       M   Звук",ivory,3);
 txt(50,h-52,L"BUILD  0.51    /    OPENGL     /    "+n(fps)+L" FPS",cyan,3);
 }else{
 if(slotFlash>nowS())txt(640,200,slotNote,cyan,3);
 rect(19,18,325,98,ink,.84);txt(36,45,stage==CLUB?L"ОСМОТР":stage==BENCH?L"ТЕСТ   "+n(30-int(age))+L" с":L"DJ   /   "+n(kills)+L" KO",gold);
 if(setOn&&stage==FIGHT){using namespace cueT;int sec=int(setT);float t=setT;
 const wchar_t* ph=t<DROP1?L"Свет гаснет":t<FALL?L"Волна":t<RISE?L"Тишина   /   собери оружие":t<LIFT?L"Мёртвые встают":t<SOUL?L"Их поднимает":t<FINISH?L"Второй дроп":L"Трек закончился";
 rect(w*.5f-170,18,340,56,ink,.84);txt(w*.5f-152,42,L"СЕТ   "+n(sec/60)+L":"+(sec%60<10?L"0":L"")+n(sec%60)+L"   /   5:04",gold);txt(w*.5f-152,64,wstring(ph)+L"   /   порталы "+n(sealedPortals())+L"/8",ivory,3);}
 if(runMode()){
 rect(36,53,283,8,0x44233b);rect(36,53,283*sat(hp/maxHP()),8,0xff536d);
 txt(217,45,L"HP "+n(int(hp))+L"/"+n(int(maxHP())),ivory,3);
 if(levelsOn){rect(19,184,325,56,ink,.93);
 txt(34,207,L"УРОВЕНЬ  "+n(lvl),gold);txt(188,207,L"XP  "+n(xp)+L" / "+n(needXP()),cyan,3);
 rect(34,218,285,8,0x2d2a49);rect(34,218,285*sat(float(xp)/needXP()),8,cyan);}
 if(ice>0){rect(w*.5f-78,h-103,156,28,ink,.9);txt(w*.5f-64,h-83,L"ЛЁД     "+dec(ice)+L" с",cyan);}
 }
 txt(36,91,stage==BENCH?L"На полу изначально 1000":lab?L"Tab    Сменить ракурс":stage==CLUB?L"+ / -   Толпа      R   Падения":(shovelOn?wstring(L"Лопата   /   ЛКМ копнуть   Q убрать"):wstring(kits[gun].name)+(autoFire?L"   /   Авто":L"   /   Ручной")),ivory);
 if(!lab&&stage!=BENCH){
 rect(19,119,325,62,ink,.88);
 for(int i=0;i<6;i++){float xx=30+i*51;
 rect(xx,127,45,24,i==gun?kits[i].color:0x27263a);txt(xx+17,145,n(i+1),i==gun?ink:ivory,3);
 if(i==gun)rect(xx,152,45*sat(1-fireCD/kits[i].delay),2,kits[i].color);}
 txt(33,174,stage==CLUB?kits[gun].name:L"1-6   /   Оружие",kits[gun].color,3);
 txt(161,174,blood==2?L"B   Кровь + частицы":blood?L"B   Только кровь":L"B   Кровь выкл.",ivory,3);}
 rect(w-347,18,328,98,ink,.84);txt(w-332,45,n(fps)+L" FPS    "+n(width)+L" x "+n(height)+(fx?L"   FX+":L"   FX-"),cyan);
 txt(w-332,72,gpuName(),ivory,3);txt(w-332,98,L"Гости  "+n(guests.size())+L"    Скрыто  "+n(buried),gold,3);
 if(stage==CLUB||stage==BENCH){
 rect(w*.5f-196,18,392,95,ink,.89);
 txt(w*.5f-180,46,lab?L"ТРИ ПАДЕНИЯ     /     "+n(demoIndex)+L" из 3":physical?L"ФИЗИКА СУСТАВОВ":L"ПРОСТОЕ ПАДЕНИЕ",cyan);
 txt(w*.5f-180,75,L"Активно  "+n(active.size())+L"    CPU  "+dec(physicsMS/max(1LL,physicsCount))+L" мс / шаг",ivory,3);
 if(stage==CLUB)txt(w*.5f-180,99,L"T   Повтор     Tab   Ракурс     B   В клуб",gold,3);
 }
 if(stage==RIDGE){
 float mid=w*.5f;
 rect(mid-201,18,402,99,ink,.91);
 V incoming=localXY(X*side());
 const wchar_t* where=abs(incoming.x)>abs(incoming.y)*scaleY?(incoming.x<0?L"   << СЛЕВА":L"   СПРАВА >>"):(incoming.y<0?L"   СВЕРХУ":L"   СНИЗУ");
 txt(mid-182,45,L"ВОЛНА "+n(wave)+where+(akMode()?wstring(L"    КАЛАШ  БЕЗ ПЕРЕРЫВА"):waveAge<0?wstring(L"    РАЗВОРОТ"):waveAge<26?L"    "+n(int(ceil(26-waveAge)))+L" с":L"    ДОБЕЙ  "+n(guests.size())),akMode()||waveAge>=26?pink:gold);
 txt(mid-182,73,L"Высота "+dec(foot)+L" м    Пик "+dec(peak)+L" м",cyan);
 txt(mid-182,99,(waveAge>=26&&!akMode()?L"Добей всех   ":L"")+wstring(L"N   Смена стороны    Касаний ")+n(contacts),ivory,3);
 rect(mid-201,113,402*sat(waveAge/26),3,pink);
 }
 if(runMode()){rect(w-347,118,328,30,ink,.77);txt(w-332,139,autoEdge?(stage==RIDGE?L"F8   Поворот к волне   ВКЛ":L"F8   Поворот у края   ВКЛ"):(stage==RIDGE?L"F8   Поворот к волне   ВЫКЛ":L"F8   Поворот у края   ВЫКЛ"),ivory,3);}
 if(cleanX<36){rect(w*.5f-174,127,348,34,ink,.84);txt(w*.5f-161,150,L"Вал  "+n(pushed)+L"    Через верх  "+n(overTop),gold);}
 if(stage!=BENCH){
 if(canOrbit()&&!fpsView)drawDial(w,h);
 float x=mouseX*w,y=mouseY*h;
 if(fpsView){if(camMode==2)rect(w*.5f-1,h*.5f-1,3,3,ivory);}
 else if(!turning&&!overDial(x,y)&&!drawer)redDot(x,y);
 rect(18,h-64,min(1290.f,w-36),48,ink,.84);
 txt(30,h-34,L"WASD   Бег    ЛКМ   Огонь    ПКМ   Снаряжение    F   Авто    Пробел   Рывок    C   Клининг "+(cleanCD>0?dec(cleanCD):wstring(L"OK"))+L"    Tab   Обзор    F7   Камера    F6   Скрыть всё    Esc   Пауза",ivory,3);
 // Live minimap: no entrances behind the bar.
 float rx=w-189,ry=h-190;rect(rx,ry,165,120,ink,.76);
 float mapScale=min(77.f/(34*abs(cs)+24*abs(sn)),54.f/(34*abs(sn)+24*abs(cs)));
 auto dot=[&](V v,float size,int shade){V d=localXY(v)*mapScale;
 rect(rx+82+d.x-size/2,ry+60+d.y-size/2,size,size,shade);};
 if(stage==RIDGE)for(auto& c:terrain)if(c.layers>0)dot(c.top.g.p,2.4f,c.layers>=5?gold:0x8f6581);
 rect(rx,ry,165,3,gold);
 for(auto& e:guests)dot(e.p,2.8f,pink);
 dot(hero,6,cyan);}
 if(canOrbit()){
 if(drawer)drawSettings();
 else{rect(19,244,325,34,ink,.92);txt(32,267,L"F2   Глубина",cyan,3);txt(161,267,L"F3   Параллакс "+wstring(classic?L"0.18":lens.parallax?L"ВКЛ":L"ВЫКЛ"),classic?gold:cyan,3);}}
 if(runMode()&&!pauseGame){float left=60-karcherT;
 if(cleanX<36){rect(w*.5f-210,h-110,420,34,ink,.9);txt(w*.5f-196,h-86,heroCarried?wstring(L"КЕРХЕР УВОЗИТ ТЕБЯ"):L"КЕРХЕР   /   унёс  "+n(carriedGuests),heroCarried?pink:gold);}
 else if(left<6){rect(w*.5f-210,h-110,420,34,ink,.9);txt(w*.5f-196,h-86,L"КЕРХЕР ЧЕРЕЗ  "+n(int(ceilf(left)))+L" с   уйди с ряда",fmodf(clockT,.5f)<.25f?pink:gold);}}
 if(runMode()&&!drawer&&!pauseGame){
 rect(19,282,325,82,ink,.9);
 for(int i=0;i<GEARS;i++){float xx=29+i*45.5f;bool on=i==gearSel;
 rect(xx,290,41,24,on?gearKits[i].color:0x27263a);txt(xx+15,308,n(gearLeft[i]),on?ink:gearLeft[i]?ivory:0x6a6880,3);
 if(gearLeft[i]<gearKits[i].charges)rect(xx,315,41*sat(gearT[i]/gearKits[i].recharge),2,gearKits[i].color);}
 txt(30,337,wstring(gearKits[gearSel].name)+L"   /   "+gearKits[gearSel].hint,gearKits[gearSel].color,3);
 txt(30,357,L"E / R   Выбор       ПКМ   Бросить / поставить",ivory,3);}
 }
}
vector<short> audioData;
void music(){
 PlaySoundA(nullptr,0,0);
 if(setOn&&stage==FIGHT&&sound&&!freezeScene&&!testing&&!pauseGame){setPlay();return;}
 setHalt();
 if(!sound||freezeScene||testing||stage==MENU||pauseGame||stage==RESULT||stage==END)return;
 if(audioData.empty()){
 int sr=22000,N=160000;audioData.resize(N+22);
 char* b=(char*)audioData.data();auto put=[&](int i,int x){memcpy(b+i,&x,4);};
 memcpy(b,"RIFF",4);put(4,36+N*2);memcpy(b+8,"WAVEfmt ",8);put(16,16);put(20,65537);put(24,sr);put(28,sr*2);put(32,16*65536+2);memcpy(b+36,"data",4);put(40,N*2);
 mt19937 gen(98);
 for(int i=0;i<N;i++){float t=float(i%10000)/sr,u=float(i%2500)/sr;int k=i/10000;
 float kick=sin(2*pi*(48*t+1.65f*(1-exp(-t*70))))*exp(-12*t);
 float hat=((int(gen()%1000)-500)/500.f)*exp(-u*92)*((i/2500)%4==2?.25f:.09f);
 float bass=sinf(t*2*pi*(k%8==7?73.42f:k%4==3?65.41f:55.f))*sat((t-.1f)*18)*sat((.44f-t)*13);
 audioData[i+22]=short(4700*(kick+hat+.42*bass));}}
 PlaySoundA((LPCSTR)audioData.data(),nullptr,SND_MEMORY|SND_ASYNC|SND_LOOP|SND_NODEFAULT);
}
bool panel(){return stage==MENU||stage==END||stage==RESULT||pauseGame;}
void beginMode(Stage s){focus=0;slotsOpen=0;settingsOpen=false;reset(s);for(auto& v:phase)v.clear();music();}
// ---- Save slots: saves/slotN.sav next to the exe. Settled heap, runners, ragdolls, hero, wave, progress.
wstring slotPath(int i){wchar_t path[2048];GetModuleFileNameW(nullptr,path,2048);wstring b(path);b.resize(b.find_last_of(wchar_t(92))+1);
 b+=testing?L"saves_test":L"saves";CreateDirectoryW(b.c_str(),nullptr);return b+L"\\slot"+to_wstring(i+1)+L".sav";}
struct SlotHead{char magic[4]={'D','M','S','1'};int stage=0,wave=0,kills=0;float age=0;int bodies=0;SYSTEMTIME when{};};
template<class T>void put(FILE* f,const T& v){static_assert(is_trivially_copyable<T>::value,"pod");fwrite(&v,sizeof(T),1,f);}
template<class T>bool get(FILE* f,T& v){return fread(&v,sizeof(T),1,f)==1;}
template<class T>void putVec(FILE* f,const vector<T>& v){int n=v.size();put(f,n);if(n)fwrite(v.data(),sizeof(T),n,f);}
template<class T>bool getVec(FILE* f,vector<T>& v){int n=0;if(!get(f,n)||n<0||n>2000000)return false;v.resize(n);return !n||fread(v.data(),sizeof(T),n,f)==size_t(n);}
bool slotHead(int i,SlotHead& h){FILE* f=_wfopen(slotPath(i).c_str(),L"rb");if(!f)return false;bool ok=get(f,h)&&!memcmp(h.magic,"DMS1",4);fclose(f);return ok;}
bool canSave(){return pauseGame&&(stage==RIDGE||stage==FIGHT||stage==CLUB);}
bool saveSlot(int i){
 if(!canSave())return false;FILE* f=_wfopen(slotPath(i).c_str(),L"wb");if(!f)return false;
 SlotHead h;h.stage=stage;h.wave=wave;h.kills=kills;h.age=age;int bodies=0;for(auto& c:terrain)bodies+=c.layers;h.bodies=bodies;GetLocalTime(&h.when);put(f,h);
 put(f,hero);put(f,foot);put(f,aim);put(f,gun);put(f,hp);put(f,kills);put(f,age);put(f,clockT);put(f,wave);put(f,waveAge);put(f,peak);put(f,spawnCD);
 put(f,autoFire);put(f,edgeTurn);put(f,trackZ);put(f,buried);put(f,countGoal);put(f,lvl);put(f,xp);put(f,ranks);put(f,dropAt);put(f,bonusIndex);put(f,camMode);put(f,crowdStop);
 putVec(f,guests);putVec(f,falls);putVec(f,active);
 for(auto& c:terrain){put(f,c.layers);put(f,c.h);put(f,c.top);putVec(f,c.frozen);}
 bool ok=!ferror(f);fclose(f);return ok;}
bool loadSlot(int i){
 SlotHead h;if(!slotHead(i,h))return false;FILE* f=_wfopen(slotPath(i).c_str(),L"rb");if(!f)return false;get(f,h);
 beginMode(Stage(h.stage));pauseGame=false;slotsOpen=0;settingsOpen=false;bool ok=true;
 ok&=get(f,hero);ok&=get(f,foot);ok&=get(f,aim);ok&=get(f,gun);ok&=get(f,hp);ok&=get(f,kills);ok&=get(f,age);ok&=get(f,clockT);ok&=get(f,wave);ok&=get(f,waveAge);ok&=get(f,peak);ok&=get(f,spawnCD);
 ok&=get(f,autoFire);ok&=get(f,edgeTurn);ok&=get(f,trackZ);ok&=get(f,buried);ok&=get(f,countGoal);ok&=get(f,lvl);ok&=get(f,xp);ok&=get(f,ranks);ok&=get(f,dropAt);ok&=get(f,bonusIndex);ok&=get(f,camMode);ok&=get(f,crowdStop);
 ok&=getVec(f,guests);ok&=getVec(f,falls);ok&=getVec(f,active);
 for(auto& c:terrain){if(!ok)break;ok&=get(f,c.layers);ok&=get(f,c.h);ok&=get(f,c.top);ok&=getVec(f,c.frozen);}
 fclose(f);if(!ok){beginMode(MENU);return false;}
 fill(begin(dirty),end(dirty),true);rebuild=true;fpsView=camMode!=0;return true;}
wstring slotLabel(int i){SlotHead h;if(!slotHead(i,h))return L"СЛОТ "+to_wstring(i+1)+L"     пусто";
 const wchar_t* st=h.stage==RIDGE?L"Стена":h.stage==FIGHT?L"Сет":L"Клуб";wchar_t t[64];swprintf(t,64,L"%02d.%02d %02d:%02d",h.when.wDay,h.when.wMonth,h.when.wHour,h.when.wMinute);
 return L"СЛОТ "+to_wstring(i+1)+L"   "+st+L"   волна "+to_wstring(h.wave)+L"   KO "+to_wstring(h.kills)+L"   "+t;}
void openTab(int i){
 if(i==0){focus=1;return;}
 if(i==4){settingsOpen=true;settingsSec=-1;focus=0;menuScroll=0;return;}
 int g=gun;openGallery();galCat=i==1?2:0;galPick=i==1?g:0;galSync();}
void chooseMenu(){
 if(slotsOpen){if(focus==SLOTS){focus=slotsOpen==1?1:stage==MENU?5:2;slotsOpen=0;return;}
 if(slotsOpen==1){bool ok=saveSlot(focus);slotNote=ok?L"Сохранено в слот "+to_wstring(focus+1):L"Не удалось сохранить";slotFlash=nowS()+2.5;}
 else{SlotHead h;if(!slotHead(focus,h)){slotNote=L"Слот пуст";slotFlash=nowS()+2;return;}int k=focus;if(!loadSlot(k)){slotNote=L"Файл повреждён";slotFlash=nowS()+2.5;}else{slotNote=L"Загружено из слота "+to_wstring(k+1);slotFlash=nowS()+2.5;}}
 return;}
 if(settingsOpen){if(focus==setN()){if(settingsSec>=0){focus=settingsSec;settingsSec=-1;menuScroll=0;}else{settingsOpen=false;focus=stage==MENU?4:3;saveSettings();}}
 else if(settingsSec<0){settingsSec=focus;focus=0;menuScroll=0;}else nudgeVideo(secRows[settingsSec][focus],1);return;}
 if(pauseGame&&stage!=MENU&&focus==1){if(canSave()){slotsOpen=1;focus=0;}else{slotNote=L"Здесь сохранять нельзя";slotFlash=nowS()+2;}return;}
 if(pauseGame&&stage!=MENU&&focus==2){slotsOpen=2;focus=0;return;}
 if(pauseGame&&stage!=MENU&&focus==3){settingsOpen=true;settingsSec=-1;focus=0;menuScroll=0;return;}
 if(pauseGame&&stage!=MENU&&focus==4){beginMode(MENU);return;}
 if(stage==MENU&&focus==5){slotsOpen=2;focus=0;return;}
 if(stage==MENU&&focus==6){openGallery();return;}
 if(stage==MENU){if(focus==7)quit=true;else if(focus==4){settingsOpen=true;settingsSec=-1;focus=0;menuScroll=0;}else if(focus==1)startSet();else beginMode(focus==0?RIDGE:focus==2?CLUB:BENCH);}
 else if(focus==1)beginMode(MENU);else if(pauseGame){pauseGame=false;music();}else if(stage==RESULT)beginMode(BENCH);else startSet();}
RECT old;
void fullscreen(){
 full=!full;if(full){GetWindowRect(win,&old);MONITORINFO info={sizeof(info)};GetMonitorInfo(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&info);
 RECT r=info.rcMonitor;SetWindowLongPtr(win,GWL_STYLE,WS_POPUP|WS_VISIBLE);SetWindowPos(win,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_FRAMECHANGED);}
 else{SetWindowLongPtr(win,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_VISIBLE);SetWindowPos(win,0,old.left,old.top,old.right-old.left,old.bottom-old.top,SWP_FRAMECHANGED|SWP_NOZORDER);}}
void stopDrag(){if(turning)saveSettings();turning=false;if(GetCapture()==win)ReleaseCapture();}
void action(int k){
 if(canOrbit()&&!turning){
 if(k==VK_F6){hudOff=!hudOff;return;}
 if(k==VK_F8){autoEdge=!autoEdge;return;}
 if(k==VK_F7&&!panel()&&!lab&&!showroom&&(runMode()||stage==CLUB)){
 if(camMode==0){lookYaw=aim;lookPitch=-.12f;}
 // Order: top -> chase -> halo -> shoulder -> first person -> top.
 camMode=camMode==0?3:camMode==3?4:camMode==4?1:camMode==1?2:0;overview=false;
 if(camMode==3)lookPitch=-.38f;else if(camMode==4)lookPitch=-.2f;else if(camMode==1)lookPitch=-.12f;
 if(camMode){POINT c={width/2,height/2};ClientToScreen(win,&c);SetCursorPos(c.x,c.y);mouseX=mouseY=.5f;}
 return;}
 if(k==VK_F5&&runMode()){crowdStop=!crowdStop;return;}
 if(k==VK_F2||(drawer&&k==VK_ESCAPE)){drawer=!drawer;held=false;dragLens=-1;if(GetCapture()==win)ReleaseCapture();return;}
 if(k==VK_F3){classic=false;toggleMotion();return;}
 if(k==VK_F4){classic=!classic;glide={};return;}
 }
 if(k==VK_HOME&&canOrbit()){if(camLocked)return;edgeTurn=turnRate=0;stopDrag();glide={};heading=0;elevation=defaultTilt;topZoom=1;camPan={};return;}
 if(turning){if(k==VK_ESCAPE)stopDrag();return;}
 if(choosing){
 if(k>='1'&&k<='3')chooseTrait(k-'1');
 else if(k==VK_LEFT||k==VK_RIGHT)pick=(pick+(k==VK_LEFT?2:1))%3;
 else if(k==VK_RETURN)chooseTrait(pick);
 return;}
 if(k=='Z'&&stage!=BENCH){quiet=(quiet+1)%3;return;}
 if(k=='O'){djShadow=!djShadow;return;}
 if(k=='P'&&canOrbit()){depthStyle=!depthStyle;relief=true;return;}
 if(k=='U'){relief=!relief;return;}

 if(k=='I'){metalFloor=!metalFloor;return;}
 if(showroom&&k=='0'){galCat=0;galPick=0;galSync();clip=0;turn=0;return;}
 if(showroom&&k>='1'&&k<='4'){galCat=k-'1';galPick=0;galSync();turn=0;return;}
 if(showroom&&(k==VK_UP||k==VK_DOWN)){galCat=(galCat+(k==VK_UP?3:1))%4;galPick=0;galSync();turn=0;return;}
 if(showroom&&k=='X'){clip=(clip+1)%6;return;}
 if(k=='Y'&&(stage==MENU||showroom)){if(showroom)beginMode(MENU);else openGallery();return;}
 if(showroom&&!pauseGame){
 if(k==VK_ESCAPE){beginMode(MENU);return;}
 if(k==VK_LEFT||k==VK_RIGHT){galPick+=k==VK_LEFT?-1:1;galSync();}
 if(k=='A'||k=='D')turn+=(k=='A'?-1:1)*pi*.25f;
 if(k!='J'&&k!='K'&&k!='L'&&k!='H'&&k!='G'&&k!=VK_F11&&k!='M')return;
 }
 if(panel()&&settingsOpen&&k==VK_ESCAPE&&settingsSec>=0){focus=settingsSec;settingsSec=-1;menuScroll=0;return;}
 if(panel()&&settingsOpen&&k==VK_ESCAPE){settingsOpen=false;focus=stage==MENU?4:3;saveSettings();return;}
 if(panel()&&slotsOpen&&k==VK_ESCAPE){focus=slotsOpen==1?1:stage==MENU?5:2;slotsOpen=0;return;}
 if(k==VK_ESCAPE){focus=0;held=false;if(stage==MENU)quit=true;else if(stage==BENCH||stage==RESULT||stage==END)beginMode(MENU);else{pauseGame=!pauseGame;music();}return;}
 if(stage!=BENCH&&stage!=RESULT){
 if(k=='H'){if(lights){previousLights=lights;lights=0;}else lights=previousLights;return;}
 if(k=='J'||k=='K'){lights^=k=='J'?1:2;return;}
 if(k=='L'){softHigh=!softHigh;return;}
 if(k=='G'&&!panel()){freezeScene=!freezeScene;if(freezeScene){held=false;PlaySoundA(nullptr,0,0);}else music();return;}
 if(freezeScene&&!panel()&&k!=VK_TAB)return;
 }
 if(k==VK_F11&&stage!=BENCH){fullscreen();return;}
 if(k==VK_F9&&stage!=BENCH)fx=!fx;
 if(k=='M'){sound=!sound;music();}
 if(stage==MENU&&k=='P')physical=!physical;
 
 if(panel()&&settingsOpen&&settingsSec>=0&&focus<setN()&&(k==VK_LEFT||k==VK_RIGHT)){nudgeVideo(secRows[settingsSec][focus],k==VK_RIGHT?1:-1);return;}
 if(panel()&&settingsOpen&&settingsSec<0&&focus<setN()&&k==VK_RIGHT){chooseMenu();return;}
 if(panel()&&settingsOpen&&settingsSec>=0&&k==VK_BACK){focus=settingsSec;settingsSec=-1;menuScroll=0;return;}
 if(panel()){if(k==VK_UP||k==VK_DOWN)focus=(focus+rows()+(k==VK_UP?-1:1))%rows();
 if(k==VK_RETURN)chooseMenu();if(k>='1'&&k<'1'+rows()){focus=k-'1';chooseMenu();}return;}
 if(stage==BENCH)return;
 if(k=='V'&&stage==RIDGE)softCamera=!softCamera;
 if(k=='T'&&(stage==CLUB||stage==RIDGE)){
 physical=true;beginMode(CLUB);guests.clear();lab=true;hero={0,0};return;}
 if(lab){if(k=='B')beginMode(CLUB);if(k==VK_TAB)sideView=!sideView;return;}
 if(runMode()&&(k=='E'||k=='R')){gearSel=(gearSel+(k=='E'?1:GEARS-1))%GEARS;return;}
 if(k>='1'&&k<='6'){shovelOn=false;selectKit(k-'1');return;}
 if((k=='Q'||k=='7')&&runMode()){shovelOn=!shovelOn;scoopT=-1;equipT=.2f;return;}
 if(k>=VK_NUMPAD1&&k<=VK_NUMPAD6){selectKit(k-VK_NUMPAD1);return;}
 if(k=='B'){blood=(blood+1)%3;drops.clear();stains.clear();return;}
 if(k==VK_TAB)overview=!overview;if(k=='F')autoFire=!autoFire;if(k=='C')clean();
 if(k==VK_SPACE&&dashCD<=0){V d=walk();if(d.len()<.1)d=dir(aim);hero+=d*4.65;bound(hero);dashCD=1.8f-.12f*ranks[3];inv=.29;burst(hero,cyan);}
 if(stage==RIDGE){
 if(k=='N'&&!crowdStop)advanceWave();

 }
 if(stage==CLUB){
 if(k==VK_OEM_PLUS||k==VK_ADD)countGoal=min(500,countGoal+50);
 if(k==VK_OEM_MINUS||k==VK_SUBTRACT){countGoal=max(10,countGoal-50);if(int(guests.size())>countGoal)guests.resize(countGoal);}
 if(k=='R')for(int i=0;i<16&&!guests.empty()&&active.size()<48;i++){int j=rng()%guests.size();knock(j,(guests[j].p-hero).unit()*6,i%3);}
 }
}
LRESULT CALLBACK wnd(HWND w,UINT m,WPARAM k,LPARAM l){
 switch(m){
 case WM_MOUSEWHEEL:{bool in=GET_WHEEL_DELTA_WPARAM(k)>0;
 if(panel()&&settingsOpen){int v=visRows();menuScroll=clamp(menuScroll+(in?-1:1),0,max(0,rows()-v));focus=clamp(focus,menuScroll,menuScroll+v-1);return 0;}
 if(showroom){galZoom=clamp(galZoom*(in?1.15f:.87f),.5f,4.f);return 0;}
 if(camMode==4&&fpsView){camDist=clamp(camDist*(in?.86f:1.16f),1.8f,14.f);return 0;}
 if(camMode==3&&fpsView){chaseDist=clamp(chaseDist*(in?.88f:1.14f),3.f,20.f);return 0;}
 if(camMode==1&&fpsView){shoulderDist=clamp(shoulderDist*(in?.88f:1.14f),1.6f,12.f);return 0;}
 if(camMode==2&&fpsView){fpFov=clamp(fpFov+(in?-6.f:6.f),40.f,100.f);return 0;}
 if(!fpsView&&!panel()&&!choosing){topZoom=clamp(topZoom*(in?.9f:1.11f),.5f,2.3f);saveSettings();return 0;}
 return 0;}
 case WM_CLOSE:quit=true;return 0;
 case WM_SIZE:if(LOWORD(l)&&HIWORD(l)){width=LOWORD(l);height=HIWORD(l);sz=clamp(min(width/1152.f,height/720.f),.55f,1.8f);}return 0;
 case WM_GETMINMAXINFO:((MINMAXINFO*)l)->ptMinTrackSize={960,610};return 0;
 case WM_CAPTURECHANGED:dragLens=-1;turning=false;return 0;case WM_CANCELMODE:stopDrag();return 0;case WM_KILLFOCUS:stopDrag();fill(begin(keys),end(keys),false);held=false;if(!choosing&&!testing&&!panel()){if(stage==BENCH)beginMode(MENU);else{pauseGame=true;focus=0;music();}}return 0;
 case WM_KEYDOWN:if(k<256){keys[k]=true;if(!(l&(1LL<<30)))action(k);}return 0;
 case WM_KEYUP:if(k<256)keys[k]=false;return 0;
 case WM_MOUSEMOVE:case WM_LBUTTONDOWN:{
 int px=short(LOWORD(l)),py=short(HIWORD(l));
 mouseX=px/float(width);mouseY=py/float(height);
 if(fpsView&&!turning&&!panel()&&!choosing&&!drawer&&GetForegroundWindow()==w){
 int cx=width/2,cy=height/2;
 if(px!=cx||py!=cy){lookYaw+=(px-cx)*.0024f*mouseSens;lookPitch=clamp(lookPitch-(py-cy)*.0024f*mouseSens,camMode>=3?-1.25f:-1.3f,camMode>=3?.45f:1.f);
 POINT c={cx,cy};ClientToScreen(w,&c);SetCursorPos(c.x,c.y);}
 mouseX=mouseY=.5f;if(m==WM_LBUTTONDOWN)held=true;return 0;}
 if(turning){
 heading=fmodf(heading+(px-grabX)*.65f/sz+3600,360.f);
 elevation=clamp(elevation-(py-grabY)*.32f/sz,25.f,88.f);
 grabX=px;grabY=py;return 0;}
 if(adjust(px/sz,py/sz,m==WM_LBUTTONDOWN)){held=false;return 0;}
 if(m==WM_LBUTTONDOWN&&canOrbit()&&runMode()&&py/sz>=221&&py/sz<253&&px/sz>=width/sz-190&&px/sz<width/sz-19){
 action(VK_F5);held=false;return 0;}
 if(m==WM_LBUTTONDOWN&&canOrbit()&&!drawer&&py/sz>=244&&py/sz<278&&px/sz>=19&&px/sz<=344){action(px/sz<160?VK_F2:VK_F3);held=false;return 0;}
 if(m==WM_LBUTTONDOWN&&camButtons(px/sz,py/sz)){held=false;return 0;}
 if(m==WM_LBUTTONDOWN&&overDial(px/sz,py/sz)){
 held=false;if(camLocked)return 0;
 if(px>width-102*sz&&py<height-340*sz){action(VK_HOME);return 0;}
 turning=true;grabX=px;grabY=py;SetCapture(w);return 0;}
 if(choosing){int idx=cardAt(mouseX*width/sz,mouseY*height/sz);if(idx>=0){pick=idx;if(m==WM_LBUTTONDOWN)chooseTrait(idx);}return 0;}
 if(stage==MENU&&!slotsOpen&&!settingsOpen){int t=tabAt(mouseX*width/sz,mouseY*height/sz,width/sz);tabHover=t;if(t>=0){if(m==WM_LBUTTONDOWN)openTab(t);return 0;}}
 if(panel()){float x=mouseX*width/sz,y=mouseY*height/sz-menuTop();if(x>=50&&x<=495&&y>=0&&y<rowStep()*visRows()&&fmodf(y,rowStep())<rowStep()-11&&int(y/rowStep())+menuScroll<rows()){focus=int(y/rowStep())+menuScroll;if(m==WM_LBUTTONDOWN)chooseMenu();}}
 else if(m==WM_LBUTTONDOWN)held=true;return 0;}
 case WM_RBUTTONDOWN:if(!panel()&&!choosing&&!drawer&&!turning&&!freezeScene)useGear();return 0;
 case WM_LBUTTONUP:if(dragLens>=0){dragLens=-1;ReleaseCapture();}if(turning)stopDrag();held=false;return 0;
 case WM_SETCURSOR:if(LOWORD(l)==HTCLIENT){SetCursor((turning||overDial(mouseX*width/sz,mouseY*height/sz))?LoadCursor(nullptr,IDC_HAND):(drawer||panel()||choosing)?LoadCursor(nullptr,IDC_ARROW):nullptr);return TRUE;}break;
 }return DefWindowProcW(w,m,k,l);
}


void snap(string path){
 vector<unsigned char> buf(width*height*4);glReadPixels(0,0,width,height,GL_BGRA,GL_UNSIGNED_BYTE,buf.data());
 BITMAPFILEHEADER f={};f.bfType=0x4d42;f.bfOffBits=54;f.bfSize=54+buf.size();
 BITMAPINFOHEADER h={};h.biSize=40;h.biWidth=width;h.biHeight=height;h.biPlanes=1;h.biBitCount=32;
 ofstream out(path,ios::binary);out.write((char*)&f,sizeof(f));out.write((char*)&h,sizeof(h));out.write((char*)buf.data(),buf.size());}
double span(Clock::time_point a){return chrono::duration<double>(Clock::now()-a).count();}
void measure(){
 for(int i=0;i<3;i++){auto& v=phase[i];if(v.empty())continue;sort(v.begin(),v.end());double total=0;for(double d:v)total+=d;
 phaseFPS[i]=1000*v.size()/total;phaseP99[i]=v[size_t(.99*v.size())];}}
int WINAPI WinMain(HINSTANCE app,HINSTANCE,LPSTR args,int){
 testing=strstr(args,"--test");ofstream log;if(testing)log.open("check.txt");
 try{
 SetProcessDPIAware();
 WNDCLASSW wc={};wc.hInstance=app;wc.lpfnWndProc=wnd;wc.lpszClassName=L"DiscoMortis02";wc.style=CS_OWNDC;wc.hIcon=LoadIcon(nullptr,IDI_APPLICATION);RegisterClassW(&wc);
 int w=testing?1920:min(1600,GetSystemMetrics(SM_CXSCREEN)-90),h=testing?1080:min(900,GetSystemMetrics(SM_CYSCREEN)-130);
 win=CreateWindowW(wc.lpszClassName,L"DISCO MORTIS   /   0.38   /   Gore",testing?WS_POPUP:WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,w,h,0,0,app,0);
 if(!win)throw string("Window unavailable");dc=GetDC(win);
 PIXELFORMATDESCRIPTOR pf={};pf.nSize=sizeof(pf);pf.nVersion=1;pf.dwFlags=PFD_SUPPORT_OPENGL|PFD_DRAW_TO_WINDOW|PFD_DOUBLEBUFFER;pf.cColorBits=32;pf.cDepthBits=24;pf.cStencilBits=8;
 int f=ChoosePixelFormat(dc,&pf);SetPixelFormat(dc,f,&pf);auto rc=wglCreateContext(dc);if(!wglMakeCurrent(dc,rc))throw string("No OpenGL context");
 gpu=(char*)glGetString(GL_RENDERER);if(testing)log<<gpu<<" "<<width<<"x"<<height<<endl;
 setup();loadClub();if(!testing&&mix::start()){wchar_t p[MAX_PATH];GetModuleFileNameW(nullptr,p,MAX_PATH);wstring d(p);d=d.substr(0,d.find_last_of(L"\\")+1)+L"audio\\tracks\\set1_dry.mp3";
 std::thread([d]{vector<short> t;if(mix::decode(d,t)){mix::track.swap(t);mix::trackReady=true;}}).detach();}
 loadBank();loadSettings();applyAudio();loadFX();fontInit();beginMode(MENU);
 if(testing&&strstr(args,"--testmomentum")){
 beginMode(RIDGE);autoFire=false;guests.clear();spawnCD=100;
 float dt=1.f/120;
 for(int i=0;i<3;i++){
 hero={};paceDJ=0;keys['D']=true;V face=i==0?X:i==1?X*-1:Y;
 for(int j=0;j<60;j++){aim=atan2f(face.y,face.x);step(dt);}
 keys['D']=false;log<<"speed "<<i<<" "<<heroSpeed<<endl;
 if(abs(heroSpeed-(i==0?7.6f:i==1?5.32f:6.384f))>.01f)return 101;}
 for(int i=0;i<4;i++){
 hero={i&1?31.6f:-31.6f,i&2?22.6f:-22.4f};
 for(int j=0;j<250;j++)cameraTick(dt);
 render();hud();snap("corner"+to_string(i)+".bmp");
 float error=screenPoint(hero+Z*1.09f).len();log<<"corner "<<i<<" pivot "<<error<<" yaw "<<edgeTurn<<endl;
 if(error>.1f||abs(edgeTurn)<20)return 102;}
 beginMode(RIDGE);autoFire=false;guests.clear();spawnCD=100;hero={-6,0};autoEdge=false;edgeTurn=0;
 for(int i=-3;i<=3;i++)for(int j=-2;j<=2;j++)for(int k=0;k<9-abs(i)*2;k++){
 Body b{};b.g.p={.8f*i,.8f*j};b.g.type=k;land(b);}
 keys['D']=true;float high=0,up=0,down=0;
 for(int i=0;i<960;i++){float prev=foot;step(dt);up=max(up,foot-prev);down=max(down,prev-foot);high=max(foot,high);if(i%24==0)render();}
 keys['D']=false;log<<"crest "<<high<<" final x "<<hero.x<<" up/tick "<<up<<" down/tick "<<down<<endl;
 autoEdge=true;if(up>.016||down>.034||high<.25f||hero.x<4)return 103;
 beginMode(RIDGE);guests.clear();autoFire=false;hero={0,0};spawnCD=100;
 for(int i=0;i<6;i++){Body b{};b.g.p={0,3.1f};land(b);}
 Moving probe{};probe.s=shape({.05f,3.84f,3.3f},Y,X);probe.look=2;lockPose(probe);
 clean();for(int i=0;i<910;i++)step(dt);
 float endZ=100.f;
 for(auto& c:terrain)for(auto& r:c.frozen)if(r.type==2)endZ=min(endZ,r.rig.x[0].z);
 for(auto& b:active)if(b.look==2)endZ=min(endZ,b.s.x[0].z);
 log<<"cut wake "<<wakeCount<<" height 3.3 -> "<<endZ<<endl;
 if(endZ>1.f)return 104;// 0.38: bodies are laid flat when they settle
 beginMode(FIGHT);hero={};guests.clear();for(int i=-3;i<=3;i++){Guest g{};g.p={i*2.f,-12};g.type=4;guests.push_back(g);}
 lens.blur=0;render();
 vector<unsigned char> img(width*height*4),filtered(img.size()),mask(width*height);
 glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,img.data());
 lens.blur=1;render();glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,filtered.data());
 glReadPixels(0,0,width,height,GL_STENCIL_INDEX,GL_UNSIGNED_BYTE,mask.data());
 int actors=0,changed=0,bg=0;
 for(int i=width*height*6/10;i<width*height;i++){
 int d=abs(img[i*4]-filtered[i*4])+abs(img[i*4+1]-filtered[i*4+1])+abs(img[i*4+2]-filtered[i*4+2]);
 if(mask[i]){actors++;changed+=d>0;}else bg+=d>3;}
 log<<"sharp pixels "<<actors<<" changed "<<changed<<" background changes "<<bg<<" GL "<<glGetError()<<endl;
 return actors<100||changed||bg<100?105:0;}
 if(testing&&strstr(args,"--testfx")){
 // Flipbook explosions, muzzle flashes and tracers in the top and first-person views.
 if(!fxTex[0]||!fxTex[1]||!glowTex)return 71;
 beginMode(RIDGE);autoFire=true;selectKit(1);
 for(int i=0;i<120*8;i++)step(1.f/120);
 render();hud();snap("fx_tracers.bmp");
 selectKit(3);fireCD=0;int t=0;
 while(shockwaves.empty()&&t++<1200)step(1.f/120);
 if(t>=1200)return 72;
 const char* names[]={"fx_boom0.bmp","fx_boom1.bmp","fx_boom2.bmp"};float waits[]={.04f,.25f,.45f};
 for(int k=0;k<3;k++){for(int i=0;i<int(waits[k]*120);i++)step(1.f/120);render();hud();snap(names[k]);}
 action(VK_F7);action(VK_F7);selectKit(2);
 for(int i=0;i<120*2;i++)step(1.f/120);
 for(int i=0;i<200;i++){step(1.f/120);if(find_if(booms.begin(),booms.end(),[](const Boom& b){return b.flash&&b.age<.03f;})!=booms.end())break;}
 render();hud();snap("fx_first.bmp");
 log<<"booms "<<booms.size()<<" gl "<<glGetError()<<endl;return 0;}
 if(testing&&strstr(args,"--testperf")){
 // Big heap + crowd in the chase camera: where the frame time goes.
 beginMode(RIDGE);autoFire=false;crowdStop=true;
 crowdStop=false;autoFire=true;selectKit(1);
 for(int i=0;i<120*90;i++){step(1.f/120);inv=1;hp=100;}
 selectKit(2);crowdStop=true;
 {int total=0,art=0;for(auto& c:terrain){total+=c.layers;for(auto& r:c.frozen)art+=r.articulated;}log<<"heap bodies "<<total<<" articulated "<<art<<" active "<<active.size()<<" guests "<<guests.size()<<" foot "<<foot<<endl;}
 auto timeIt=[&](){for(int i=0;i<3;i++)render();glFinish();auto t0=Clock::now();for(int i=0;i<10;i++){render();glFinish();}return chrono::duration<double,milli>(Clock::now()-t0).count()/10;};
 for(int cm:{0,3,4}){camMode=0;while(camMode!=cm)action(VK_F7);lookYaw=pi*.5f;hero.y-=0;lookPitch=cm==3?-.38f:-.2f;
 double all=timeIt();hideGuests=true;double ng=timeIt();hideGuests=false;hidePile=true;double np=timeIt();hidePile=false;
 int keep=lights;lights=0;double nl=timeIt();lights=keep;
 fill(begin(prof),end(prof),0.);crowdStop=false;
 auto t1=Clock::now();for(int i=0;i<10;i++)step(1.f/120);double st=chrono::duration<double,milli>(Clock::now()-t1).count()/10;crowdStop=true;
 log<<"prof";for(double p:prof)log<<" "<<p/10;log<<" pairs "<<pairs.size()<<endl;
 log<<"cam "<<cm<<" all "<<all<<" noGuests "<<ng<<" noPile "<<np<<" noLights "<<nl<<" step "<<st<<" peak "<<foot<<endl;
 render();snap(("perf"+to_string(cm)+".bmp").c_str());}
 return 0;}
 if(testing&&strstr(args,"--testcamrig")){
 // Pan arrow, wheel zoom, lock, then the 180 degree swing between waves.
 beginMode(RIDGE);autoFire=false;crowdStop=true;
 for(int i=0;i<240;i++)step(1.f/120);
 auto L=camLayout();auto press=[&](int id){for(auto& b:L)if(b.id==id)return camButtons(b.x+b.w*.5f,b.y+b.h*.5f);return false;};
 render();V c0=cam;if(!press(2))return 120;render();V c1=cam;
 if(c1.x>c0.x-.5f)return 121;
 topZoom=1.4f;press(4);if(!camLocked)return 122;
 V before=camPan;press(0);if((camPan-before).len()>.001f)return 123;
 render();hud();snap("camrig.bmp");
 float startTurn=edgeTurn;guests.clear();waveAge=27;crowdStop=false;float t=0;
 while(t<5&&abs(edgeTurn-(-startTurn))>5){step(1.f/120);t+=1.f/120;}
 log<<"pan "<<c1.x-c0.x<<" swing from "<<startTurn<<" to "<<edgeTurn<<" in "<<t<<" s"<<endl;
 camLocked=false;camPan={};topZoom=1;return t<3.2f&&t>1.2f?0:124;}
 if(testing&&strstr(args,"--testwave")){
 // A wave ends only on a full clear; then the turn, then the next side spawns.
 beginMode(RIDGE);autoFire=false;
 for(int i=0;i<120*30;i++){step(1.f/120);inv=1;hp=100;}
 int w1=wave;size_t left=guests.size();
 for(int i=0;i<120*5;i++){step(1.f/120);inv=1;hp=100;}
 if(wave!=w1||guests.empty())return 130;
 guests.clear();step(1.f/120);if(wave!=w1+1||waveAge>=0)return 131;
 for(int i=0;i<120*2;i++)step(1.f/120);size_t during=guests.size();
 for(int i=0;i<120*2;i++)step(1.f/120);
 log<<"wave "<<w1<<" left after 30s "<<left<<" next wave "<<wave<<" spawned during turn "<<during<<" after "<<guests.size()<<endl;
 return during==0&&guests.size()>0?0:132;}
 if(testing&&strstr(args,"--testpitch")){
 beginMode(RIDGE);autoFire=false;crowdStop=true;guests.clear();
 for(int i=0;i<30;i++)step(1.f/120);
 camMode=3;lookYaw=aim+pi*.5f;lookPitch=-.15f;chaseDist=3.2f;
 {float zmin=9,zmax=-9,amin=9,amax=-9;int big=0;for(int i=0;i<dancers[0].nv;i++){short* q=&neutral[i*10];if(q[8]>10000){big++;continue;}zmin=min(zmin,q[2]*.0001f);zmax=max(zmax,q[2]*.0001f);amin=min(amin,q[8]*.0001f);amax=max(amax,q[8]*.0001f);}
 log<<"pos z "<<zmin<<".."<<zmax<<" attr8 "<<amin<<".."<<amax<<" big "<<big<<" nv "<<dancers[0].nv<<" shoulder "<<dancers[0].anchors[139][3].z<<" hand "<<dancers[0].anchors[139][8].x<<","<<dancers[0].anchors[139][8].z<<endl;}
 for(float p:{.7f,0.f,-.8f}){aimPitchGoal=aimPitch=p;travel={.001f,0};render();travel={};render();snap(("pitch"+to_string(int(p*10))+".bmp").c_str());}
 camMode=0;return 0;}
 if(testing&&strstr(args,"--testclean")){
 beginMode(FIGHT);crowdStop=true;guests.clear();bloodFade=true;bodyFade=true;
 for(int i=0;i<20;i++){Body b;b.g={V{rnd(-4,4),rnd(-4,4),0},{},int(rng()%10),rnd(0,6.28f),rnd(0,6.28f),1};land(b);}
 stains.push_back({V{1,1,0},0,.5f,0,0x5c0b1c});pools.push_back({V{1,1,0},0,1,1});
 int before=0;for(auto& c:terrain)before+=int(c.frozen.size());
 for(int i=0;i<480;i++)step(1.f/120);if(!stains.empty()||!pools.empty())return 250;
 int mid=0;for(auto& c:terrain)mid+=int(c.frozen.size());if(mid<before||before==0)return 251;
 for(int i=0;i<1200;i++)step(1.f/120);int after=0;for(auto& c:terrain)after+=int(c.frozen.size());
 {setOn=true;setT=cueT::FALL-4.f;int k0=0;for(int i=0;i<20;i++){Body b;b.g={V{rnd(-4,4),rnd(-4,4),0},{},int(rng()%10),rnd(0,6.28f),rnd(0,6.28f),1};land(b);}
 for(auto& c:terrain)k0+=int(c.frozen.size());for(int i=0;i<1800;i++){step(1.f/120);setT=cueT::FALL-4.f+i/120.f;}int k1=0;for(auto& c:terrain)k1+=int(c.frozen.size());setOn=false;
 log<<"keep window "<<k0<<" -> "<<k1<<endl;if(k1<k0)return 253;}
 log<<"clean bodies "<<before<<" -> "<<mid<<" -> "<<after<<endl;bloodFade=bodyFade=false;return after==0?0:252;}
 if(testing&&strstr(args,"--testmixer")){
 mix::initDSP();wchar_t p[MAX_PATH];GetModuleFileNameW(nullptr,p,MAX_PATH);wstring d(p);d=d.substr(0,d.find_last_of(L"\\")+1);
 vector<short> t;if(!mix::decode(d+L"audio\\tracks\\set1_dry.mp3",t))return 240;mix::track.swap(t);mix::trackReady=true;
 log<<"track frames "<<mix::track.size()/2<<" s "<<mix::track.size()/2/44100<<endl;if(mix::track.size()/2<44100*290)return 241;
 testing=false;bool snd=sound;sound=true;Stage st=stage;stage=FIGHT;loadBank();
 float rs[3]={.0f,.45f,1.f};const char* nm[3]={"mix_dry.wav","mix_mid.wav","mix_big.wav"};
 for(int run=0;run<3;run++){roomEcho=weaponEcho=rs[run];roomSizeV=run==2?1.f:.7f;ceilingSound=true;applyAudio();
 mix::trackPos=(long long)(28*44100);mix::trackPlay=true;vector<short> out;vector<float> buf(2048*2);
 for(int b=0;b<int(10*44100/2048);b++){if(b%20==5)cue(1);if(b==100)cue(36);mix::render(buf.data(),2048);for(float x:buf)out.push_back(short(clamp(x,-1.f,1.f)*32000));}
 FILE* f=fopen(nm[run],"wb");int n=int(out.size())*2;int hdr[11]={0x46464952,36+n,0x45564157,0x20746d66,16,0x00020001,44100,44100*4,0x00100004,0x61746164,n};fwrite(hdr,4,11,f);fwrite(out.data(),2,out.size(),f);fclose(f);
 mix::srcs.clear();}
 testing=true;sound=snd;stage=st;return 0;}
 if(testing&&strstr(args,"--testlobby")){
 beginMode(MENU);gun=1;for(int i=0;i<60;i++)step(1.f/120);render();hud();snap("lobby0.bmp");
 gun=3;tabHover=2;render();hud();snap("lobby1.bmp");tabHover=-1;focus=4;chooseMenu();render();hud();snap("lobby2.bmp");
 beginMode(MENU);openTab(4);if(!settingsOpen)return 230;beginMode(MENU);gun=1;openTab(1);if(!showroom||galCat!=2||galPick!=1)return 231;gun=1;
 beginMode(MENU);openTab(2);if(!showroom||galCat!=0)return 232;beginMode(MENU);openTab(0);if(focus!=1)return 233;
 beginMode(MENU);float W=width/sz;if(tabAt(tabX(3,W)+5,30,W)!=3||tabAt(5,30,W)!=-1)return 234;return 0;}
 if(testing&&strstr(args,"--testguns")){
 beginMode(RIDGE);autoFire=false;crowdStop=true;guests.clear();for(int i=0;i<30;i++)step(1.f/120);
 if(!weaponModels)return 180;
 for(int g=0;g<6;g++)log<<"weapon "<<g<<" lo "<<weaponLo[g].x<<","<<weaponLo[g].y<<","<<weaponLo[g].z<<" hi "<<weaponHi[g].x<<","<<weaponHi[g].y<<","<<weaponHi[g].z<<endl;
 camMode=3;lookYaw=aim+pi*.5f;lookPitch=-.12f;chaseDist=2.6f;
 for(int g=0;g<6;g++){gun=g;aimPitchGoal=aimPitch=0;flash=0;travel={.001f,0};render();travel={};render();snap(("gun"+to_string(g)+".bmp").c_str());}
 if(strstr(args,"--testgrip"))for(int k=0;k<4;k++){gunDrop=.02f+.03f*k;gun=1;render();render();snap(("grip"+to_string(k)+".bmp").c_str());}
 camMode=0;return 0;}
 if(testing&&strstr(args,"--testmat")){
 beginMode(CLUB);if(!materials)return 190;hero={8,-19,0};for(int i=0;i<60;i++)step(1.f/120);
 render();hud();snap("mat_top.bmp");
 camMode=3;lookYaw=-pi*.5f;lookPitch=-.18f;chaseDist=7.f;for(int i=0;i<10;i++)step(1.f/120);render();snap("mat_bar.bmp");
 hero={26,0,0};lookYaw=0;for(int i=0;i<10;i++)step(1.f/120);render();snap("mat_side.bmp");camMode=0;return 0;}
 if(testing&&strstr(args,"--testsettings")){
 beginMode(RIDGE);for(int i=0;i<60;i++)step(1.f/120);pauseGame=true;focus=3;chooseMenu();if(!settingsOpen||settingsSec!=-1)return 140;
 render();hud();snap("settings_sections.bmp");
 focus=0;chooseMenu();if(settingsSec!=0)return 146;focus=0;action(VK_RIGHT);if(bright<1.19f)return 141;render();hud();snap("settings.bmp");
 focus=setN();chooseMenu();if(settingsSec!=-1||focus!=0)return 147;
 focus=1;chooseMenu();if(settingsSec!=1)return 148;float v0=volShots;focus=2;action(VK_LEFT);if(volShots>=v0)return 149;render();hud();snap("settings_sound.bmp");
 action(VK_ESCAPE);if(!settingsOpen||settingsSec!=-1)return 150;
 focus=setN();chooseMenu();if(settingsOpen)return 142;
 beginMode(MENU);focus=4;chooseMenu();if(!settingsOpen||focus!=0)return 144;render();hud();snap("settings_menu.bmp");
 focus=setN();chooseMenu();if(settingsOpen||focus!=4)return 145;return 0;}
 if(testing&&strstr(args,"--testlaser")){
 // The cursor point lands on the floor or the heap exactly under the cursor; the beam starts at the muzzle.
 beginMode(RIDGE);autoFire=false;crowdStop=true;guests.clear();
 for(int y=-5;y<=5;y++)for(int x=-5;x<=5;x++){float h=max(0.f,3.f-.5f*sqrtf(float(x*x+y*y)));
 for(int n=0;n<int(h/.31f);n++){Body b;b.g={V{6.f+x*.8f,4.f+y*.8f,0},{},int(rng()%10),rnd(0,6.28f),rnd(0,6.28f),1};land(b);}}
 for(int i=0;i<30;i++)step(1.f/120);
 float worst=0;int k=0;
 render();V top=V{6,4,pathHeight(V{6,4})};V hs=screenPoint(top);
 for(V m:{V{.62f,.42f},V{.70f,.30f},V{.5f+.5f*hs.x/cw,.5f+.5f*hs.y/ch}}){mouseX=m.x;mouseY=m.y;render();step(1.f/120);render();
 V sp=screenPoint(cursorHit),want{(mouseX*2-1)*cw,(mouseY*2-1)*ch};float err=(sp-want).len();worst=max(worst,err);
 log<<"cursor "<<m.x<<","<<m.y<<" hit z "<<cursorHit.z<<" err "<<err<<" muzzle-hero "<<(muzzle-hero).len()<<endl;
 hud();snap(("laser"+to_string(k++)+".bmp").c_str());}
 return worst<.3f?0:150;}
 if(testing&&strstr(args,"--testroom")){
 // Room full of bodies, nobody running: what does a frame cost and where.
 beginMode(RIDGE);autoFire=false;crowdStop=true;guests.clear();
 for(float y=-21;y<=21;y+=.8f)for(float x=-30;x<=30;x+=.8f){int n=1+int(2.5f*(1+sinf(x*.3f)*cosf(y*.25f)));
 for(int k=0;k<n;k++){Moving m{};m.s=shape({x+rnd(-.2f,.2f),y+rnd(-.2f,.2f),.3f+.3f*k},dir(rnd(0,6.28f)),dir(rnd(0,6.28f)));m.look=int(rng()%10);m.seed=rnd(0,6);lockPose(m);}}
 int total=0;for(auto& c:terrain)total+=c.layers;
 for(int i=0;i<30;i++)step(1.f/120);
 typedef void(APIENTRY*GQ)(GLsizei,GLuint*);typedef void(APIENTRY*BQ)(GLenum,GLuint);typedef void(APIENTRY*EQ)(GLenum);typedef void(APIENTRY*QO)(GLuint,GLenum,unsigned long long*);
 auto genQ=(GQ)wglGetProcAddress("glGenQueries");auto begQ=(BQ)wglGetProcAddress("glBeginQuery");auto endQ=(EQ)wglGetProcAddress("glEndQuery");auto getQ=(QO)wglGetProcAddress("glGetQueryObjectui64v");
 GLuint qid=0;genQ(1,&qid);
 auto cpuGpu=[&](double& cpu){for(int i=0;i<3;i++){render();glFinish();}vector<double> g,c;
 for(int i=0;i<15;i++){auto a0=Clock::now();begQ(0x88BF,qid);render();endQ(0x88BF);c.push_back(chrono::duration<double,milli>(Clock::now()-a0).count());
 unsigned long long ns=0;getQ(qid,0x8866,&ns);g.push_back(ns/1e6);}
 sort(g.begin(),g.end());sort(c.begin(),c.end());cpu=c[7];return g[7];};
 for(int cm:{0,3}){camMode=0;while(camMode!=cm)action(VK_F7);lookYaw=pi*.5f;lookPitch=-.38f;
 double cpu,cpu2,cpu3,cpu4;float keepLOD=heapLOD;heapLOD=1000;double full=cpuGpu(cpu4);heapLOD=keepLOD;double all=cpuGpu(cpu);hidePile=true;double np=cpuGpu(cpu2);hidePile=false;
 int keep=lights;lights=0;double nl=cpuGpu(cpu3);lights=keep;
 log<<"room bodies "<<total<<" cam "<<cm<<" noLOD "<<full<<" frame "<<all<<" (cpu "<<cpu<<") noPile "<<np<<" (cpu "<<cpu2<<") noLights "<<nl<<" (cpu "<<cpu3<<") boneRows "<<endl;
 auto verts=[&](){rigFull=rigCoarse=0;render();return double(rigFull)*dancers[2].nv+double(rigCoarse)*dancers[4].nv;};
 float kl=heapLOD;heapLOD=1000;double v0=verts();int c0=rigFull;heapLOD=kl;double v1=verts();
 log<<"  corpses drawn "<<c0<<" verts full "<<v0/1e6<<"M lod "<<v1/1e6<<"M (x"<<(1+(lights&1)*(1+softHigh))<<" passes) nv "<<dancers[2].nv<<"/"<<dancers[4].nv<<endl;
 render();snap(("room"+to_string(cm)+".bmp").c_str());}
 return 0;}
 if(testing&&strstr(args,"--testsave")){
 beginMode(RIDGE);for(int i=0;i<120*25;i++)step(1.f/120);
 int b0=0;for(auto& c:terrain)b0+=c.layers;size_t g0=guests.size();int k0=kills,w0=wave;V h0=hero;
 pauseGame=true;focus=1;chooseMenu();if(slotsOpen!=1)return 160;focus=2;chooseMenu();if(!slotHead(2,*new SlotHead))return 161;
 render();hud();snap("slots.bmp");
 beginMode(MENU);focus=5;chooseMenu();if(slotsOpen!=2)return 162;focus=2;chooseMenu();
 int b1=0;for(auto& c:terrain)b1+=c.layers;
 log<<"save bodies "<<b0<<"/"<<b1<<" guests "<<g0<<"/"<<guests.size()<<" kills "<<k0<<"/"<<kills<<" wave "<<w0<<"/"<<wave<<" hero "<<(hero-h0).len()<<endl;
 if(stage!=RIDGE||b1!=b0||guests.size()!=g0||kills!=k0||wave!=w0||(hero-h0).len()>.01f)return 163;
 for(int i=0;i<120*5;i++)step(1.f/120);render();hud();snap("loaded.bmp");return 0;}

 if(testing&&strstr(args,"--testgear")){
 auto crowd=[&](V c,int n,float spread){for(int j=0;j<n;j++){Guest g{};g.p=c+V{(j%6-2.5f)*spread,(j/6-2.5f)*spread,0};g.type=1+j%9;g.life=1;g.seed=j*1.37f;guests.push_back(g);}};
 auto setup=[&](bool stop){beginMode(RIDGE);guests.clear();spawnCD=1e9;waveAge=-100;autoFire=false;crowdStop=stop;hero={0,-8,0};aim=pi*.5f;mouseX=.5f;mouseY=.5f;inv=1;hp=100;};
 auto run=[&](float sec,float shotAt,const char* name){bool shot=false;for(float t=0;t<sec;t+=1/120.f){step(1/120.f);inv=1;hp=100;
 if(!shot&&t>=shotAt){render();hud();snap(name);shot=true;}}};
 const char* names[3]={"gear_frag.bmp","gear_cluster.bmp","gear_bomb.bmp"};float snapAt[3]={1.95f,1.35f,1.25f};
 for(int g:{G_FRAG,G_CLUSTER,G_BOMB}){setup(true);crowd({0,0,0},36,.9f);int k0=kills;size_t n0=guests.size();
 gearSel=g;if(!useGearAt({0,0,pathHeight({0,0,0})}))return 180;
 run(4.f,snapAt[g],names[g]);
 log<<"gear "<<g<<" killed "<<(n0-guests.size())<<" kills "<<kills-k0<<" fx "<<fxs.size()<<" debris "<<debris.size()<<endl;
 if(n0-guests.size()<(g==G_BOMB?20u:3u))return 181+g;}
 // Napalm thrown onto the top of a slope runs down into the crowd.
 setup(true);crowd({0,0,0},36,.9f);{size_t n0=guests.size();gearSel=G_NAPALM;useGearAt({0,-2,0});
 run(6.f,1.6f,"gear_napalm.bmp");
 log<<"napalm killed "<<(n0-guests.size())<<" fires "<<fires.size()<<" burning "<<burning.size()<<endl;
 if(n0-guests.size()<4)return 185;}
 // Glass: the crowd piles up behind it, a grenade over the top clears them.
 setup(false);crowd({0,6,0},24,.8f);gearSel=G_GLASS;useGearAt({0,-4,0});
 {int crossed=0;run(5.f,4.9f,"gear_glass.bmp");for(auto& e:guests)if(e.p.y<-4.5f)crossed++;
 log<<"glass walls "<<walls.size()<<" crossed "<<crossed<<" guests "<<guests.size()<<endl;
 if(walls.empty()||crossed>2)return 186;
 size_t n0=guests.size();gearSel=G_FRAG;hero={0,-8,0};useGearAt({0,-2.5f,0});run(3.f,99,"");
 log<<"glass+frag killed "<<(n0-guests.size())<<endl;}
 // Bridge from a raised point down to the floor: walkable, then shot apart.
 setup(true);gearSel=G_BRIDGE;
 if(!buildBridge({0,-8,3},{12,-8,0}))return 187;
 run(2.f,1.9f,"gear_bridge.bmp");
 {float mid=pathHeight({6,-8,0});int alive=0;for(auto& sp:bridges[0].s)alive+=sp.alive;
 log<<"bridge spans "<<alive<<" deck mid "<<mid<<endl;if(mid<1.f)return 188;
 hero={6,-14,0};aim=pi*.5f;selectKit(1);
 for(int i=0;i<120*4;i++){if(i%6==0){V src=hero+Z*1.55f+X*((i/6%9-4)*.8f);shots.push_back({src,Y*kits[1].speed,kits[1].life,kits[1].color,1,999.f,nullptr,src});}step(1/120.f);inv=1;hp=100;}
 int left=0;if(!bridges.empty())for(auto& sp:bridges[0].s)left+=sp.alive;
 run(1.f,.5f,"gear_bridge_hit.bmp");
 log<<"bridge after fire "<<left<<" of "<<alive<<" deck mid "<<pathHeight({6,-8,0})<<endl;if(left>=alive)return 189;}
 // Roller through a crowd.
 setup(true);crowd({0,2,0},36,.9f);{size_t n0=guests.size();gearSel=G_ROLLER;useGearAt({0,0,0});
 run(3.f,.9f,"gear_roller.bmp");log<<"roller killed "<<(n0-guests.size())<<endl;if(n0-guests.size()<8)return 190;}
 // Load: many fires and blasts at once stay cheap.
 setup(true);crowd({0,0,0},36,.9f);
 for(int i=0;i<6;i++){gearLeft[G_BOMB]=gearLeft[G_NAPALM]=1;gearSel=i%2?G_BOMB:G_NAPALM;useGearAt({rnd(-8,8),rnd(-4,8),0});}
 {auto t0=Clock::now();int frames=0;for(int i=0;i<240;i++){step(1/120.f);if(i%2==0){render();frames++;}}glFinish();
 double ms=std::chrono::duration<double,std::milli>(Clock::now()-t0).count()/frames;
 log<<"gear load fx "<<fxs.size()<<" fires "<<fires.size()<<" debris "<<debris.size()<<" "<<ms<<" ms per frame+2 steps"<<endl;}
 return 0;}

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
 // Health potions: pick one up when hurt.
 heroCarried=false;cleanX=100;hero={0,0,0};potions.clear();potions.push_back({V{.5f,0,0},0});potions.push_back({V{3,1,0},0});potions.push_back({V{-3,-1,0},0});
 render();hud();snap("gore_potions.bmp");hp=50;for(int i=0;i<4;i++){step(1/120.f);}
 log<<"potion hp "<<hp<<" left "<<potions.size()<<endl;if(hp<74||potions.size()!=2)return 205;
 // Close looks: portal, Kärcher, bar counter (camera behind the hero).
 int cm0=camMode;camMode=3;
 auto look=[&](V h,float yaw,const char* f){hero=h;aim=yaw;lookYaw=yaw;lookPitch=-.18f;for(int i=0;i<30;i++)cameraTick(1/60.f);render();hud();snap(f);};
 look({-28,0,0},pi,"close_portal.bmp");look({0,-19,0},-pi*.5f,"close_bar.bmp");
 cleanX=-4;cleanY=6;look({4,6,0},pi,"close_karcher.bmp");cleanX=100;camMode=cm0;
 // The club with the new furniture and LED wall; guns point forward.
 overview=false;hero={0,-20,0};run(.2f);render();hud();snap("club_bar.bmp");
 hero={0,21,0};run(.2f);render();hud();snap("club_lounge.bmp");
 hero={30,0,0};run(.2f);render();hud();snap("club_sofas.bmp");
 return 0;}
 if(testing&&strstr(args,"--testspray")){
 for(int id:{0,2,5}){
 beginMode(FIGHT);guests.clear();spawnCD=100;autoFire=false;crowdStop=true;action('1'+id);hero={0,-6,0};
 for(int j=0;j<7;j++){Guest g{};g.p=V{5.f+j*.5f,-6.f+(j%3-1)*.6f};g.type=1+j%9;g.life=1;g.seed=j;guests.push_back(g);}
 aim=0;fireKit(hero+Z*1.4f,{6,0,-.3f});
 {int seen=-1;for(int t=0;t<240;t++){step(1/120.f);if(seen<0&&(!puffs.empty()||!shockwaves.empty()))seen=t;if(seen>=0&&t>=seen+(id==5?14:8))break;}}
 log<<"spray "<<id<<" puffs "<<puffs.size()<<" drops "<<drops.size()<<" waves "<<shockwaves.size()<<endl;
 mouseX=.62f;mouseY=.45f;render();hud();snap(("spray"+to_string(id)+".bmp").c_str());
 if(puffs.empty())return 170;if(id==5&&shockwaves.empty())return 171;}
 return 0;}
 if(testing&&strstr(args,"--testak")){
 beginMode(RIDGE);autoFire=false;selectKit(1);
 for(int i=0;i<120*20;i++){step(1.f/120);inv=1;hp=100;}
 int crowd=int(guests.size());float w0=waveAge;
 guests.clear();for(int i=0;i<12;i++){addGuest(true);guests.back().p=hero+dir(aim)*(2.f+i*1.1f);guests.back().life=3;}
 crowdStop=true;fireKit(hero+Z*(foot+1.2f),dir(aim)*20);int before=int(guests.size());for(int i=0;i<120;i++)step(1.f/120);
 log<<"ak crowd after 20s "<<crowd<<" waveAge "<<w0<<" wave "<<wave<<" line killed "<<before-int(guests.size())<<" of 12"<<endl;return 0;}
 if(testing&&strstr(args,"--teststress")){
 // 2000 guests: render cost with and without the far LOD, chase camera.
 beginMode(RIDGE);action(VK_F7);
 for(int i=0;i<2000;i++){addGuest(true);auto& g=guests.back();g.p={rnd(-30,30),rnd(-22,22),0};}
 for(int i=0;i<30;i++)step(1.f/120);
 double ms[2]={},st=0;
 for(int i=0;i<10;i++)render();
 for(int rep=0;rep<4;rep++)for(int k=0;k<2;k++){farLOD=k==0;glFinish();auto t0=Clock::now();
 for(int i=0;i<10;i++){render();glFinish();}ms[k]+=chrono::duration<double,milli>(Clock::now()-t0).count()/40;
 auto t1=Clock::now();step(1.f/120);st+=chrono::duration<double,milli>(Clock::now()-t1).count()/8;}
 {hideGuests=true;glFinish();auto t0=Clock::now();for(int i=0;i<10;i++){render();glFinish();}hideGuests=false;
 double base=chrono::duration<double,milli>(Clock::now()-t0).count()/10;
 auto t1=Clock::now();for(int i=0;i<10;i++)for(auto& g:guests)if(visible(g.p+Z*standing(g)))person(g.p+Z*standing(g),g.angle,g.type,0,.94f*g.climb,g.seed,false,true,bodyFrame(g),g.paint);
 double cpu=chrono::duration<double,milli>(Clock::now()-t1).count()/10;for(auto& d:dancers)for(auto& v:d.poses)v.clear();
 log<<"render without guests "<<base<<" person() cpu "<<cpu<<endl;}
 farLOD=true;render();snap("stress_far.bmp");farLOD=false;render();snap("stress_low.bmp");farLOD=true;
 log<<"guests "<<guests.size()<<" render ms far "<<ms[0]<<" low "<<ms[1]<<" step ms "<<st<<" gl "<<glGetError()<<endl;return 0;}
 if(testing&&strstr(args,"--testpyramid")){
 // The hero on a tall heap: count guests standing on other guests, chase snapshot at the base.
 beginMode(RIDGE);autoFire=false;
 for(int y=-6;y<=6;y++)for(int x=-6;x<=6;x++){float h=max(0.f,3.6f-.42f*sqrtf(float(x*x+y*y)));
 for(int n=0;n<int(h/.31f);n++){Body b;b.g={hero+V{x*.8f,y*.8f,0},{},int(rng()%10),rnd(0,6.28f),rnd(0,6.28f),1};land(b);}}
 foot=pathHeight(hero);int stacked=0,maxStack=0,tripped=0;float best=0;
 for(int i=0;i<120*25;i++){step(1.f/120);inv=1;hp=100;
 if(i%30==0){int n=0;for(auto& g:guests){n+=g.mount>0;tripped+=g.trip>0;best=max(best,g.mount);}stacked+=n;maxStack=max(maxStack,n);}}
 action(VK_F7);lookYaw=pi;lookPitch=-.42f;for(int i=0;i<6;i++)step(1.f/120);render();hud();snap("pyramid.bmp");
 log<<"peak foot "<<foot<<" stacked max "<<maxStack<<" sum "<<stacked<<" top mount "<<best<<" trips "<<tripped<<" gl "<<glGetError()<<endl;return 0;}
 if(testing&&strstr(args,"--testchase")){
 // Heap in the chase camera: who climbs, who slides, how corpses settle, physics cost.
 beginMode(RIDGE);autoFire=true;selectKit(2);
 int climbing=0,sliding=0,seen=0;
 for(int i=0;i<120*40;i++){step(1.f/120);
 if(i%60==0)for(auto& g:guests){seen++;climbing+=g.climb>.97f;sliding+=g.climb<-.74f;}}
 action(VK_F7);if(camMode!=3)return 91;
 for(int i=0;i<120*2;i++)step(1.f/120);render();hud();snap("chase_heap.bmp");
 lookYaw+=pi;render();hud();snap("chase_back.bmp");
 action(VK_F6);action(VK_F7);lookPitch=-.55f;render();hud();snap("chase_corpses.bmp");
 {double span=0;int n=0;for(auto& c:terrain)for(auto& q:c.frozen)if(q.articulated){span+=q.rig.hi.z-q.rig.lo.z;n++;}log<<"corpses "<<n<<" mean height span "<<span/max(1,n)<<endl;}
 {int k=-1;float bd=1e9;for(int i=0;i<int(guests.size());i++){float dd=(guests[i].p-hero).len();if(dd>2&&dd<bd){bd=dd;k=i;}}
 if(k>=0){crowdStop=true;auto& g=guests[k];for(auto& e:guests)e.climb=1;V d=dir(g.angle);hero=g.p-d*3.2f+cross(Z,d)*1.2f;foot=pathHeight(hero);
 camMode=1;lookYaw=atan2f(g.p.y-hero.y,g.p.x-hero.x);lookPitch=-.25f;for(int f=0;f<4;f++){for(auto& e:guests)e.phase=f*.25f;render();snap(("climb_close"+to_string(f)+".bmp").c_str());}camMode=3;}}
 log<<"peak "<<peak<<" climbing "<<climbing<<" sliding "<<sliding<<" of "<<seen<<" physics ms "<<physicsMS/max(1ll,physicsCount)<<" live max "<<maxLive<<" gl "<<glGetError()<<endl;return 0;}
 if(testing&&strstr(args,"--testviews")){
 // Camera modes: top, shoulder, first person; F6 hides the HUD; W walks along the view.
 beginMode(RIDGE);autoFire=true;
 for(int i=0;i<120*14;i++)step(1.f/120);
 render();hud();snap("view_top.bmp");
 action(VK_F7);if(camMode!=3)return 80;
 for(int i=0;i<3;i++)step(1.f/120);render();hud();snap("view_chase.bmp");
 action(VK_F7);if(camMode!=4)return 86;
 for(int i=0;i<3;i++)step(1.f/120);render();hud();snap("view_halo.bmp");
 camDist=2.2f;render();hud();snap("view_halo_near.bmp");camDist=11;render();hud();snap("view_halo_far.bmp");camDist=4.5f;
 action(VK_F7);if(camMode!=1)return 81;
 for(int i=0;i<3;i++)step(1.f/120);render();hud();snap("view_shoulder.bmp");
 action(VK_F7);if(camMode!=2)return 82;
 render();hud();snap("view_first.bmp");
 lookPitch=-.35f;render();hud();snap("view_first_down.bmp");lookPitch=-.1f;
 action(VK_F6);if(!hudOff)return 83;render();hud();snap("view_first_clean.bmp");
 lookYaw+=pi*.5f;render();hud();snap("view_first_turn.bmp");
 action(VK_F7);action(VK_F7);action(VK_F7);action(VK_F7);if(camMode!=1)return 84;render();hud();snap("view_shoulder_clean.bmp");
 action(VK_F6);action(VK_F7);action(VK_F7);if(camMode!=0||hudOff)return 85;
 action(VK_F7);action(VK_F7);action(VK_F7);
 V start=hero;crowdStop=true;guests.clear();lookYaw=.7f;keys['W']=true;for(int i=0;i<60;i++)step(1.f/120);keys['W']=false;
 V moved=hero-start;float along=(moved.x*cosf(.7f)+moved.y*sinf(.7f))/max(.001f,moved.len());
 log<<"walk along view "<<along<<" dist "<<moved.len()<<" gl "<<glGetError()<<endl;
 return along<.95f?86:0;}
 if(testing&&strstr(args,"--teststop")){
 for(Stage mode:{RIDGE,FIGHT}){
 beginMode(mode);guests.clear();hero={};autoFire=false;aim=0;spawnCD=0;inv=0;autoEdge=false;edgeTurn=0;
 Guest g{};g.type=3;g.life=1;g.p={.35f,0};guests.push_back(g);
 g.p={5,0};guests.push_back(g);action(VK_F5);
 auto pose=bodyFrame(g);keys['A']=true;
 for(int i=0;i<65;i++)step(1.f/120);
 keys['A']=false;
 log<<"stop "<<crowdStop<<" "<<guests.size()<<" x "<<hero.x<<" hp "<<hp<<" wa "<<waveAge<<" age "<<age<<" pose "<<bodyFrame(guests[1])<<"/"<<pose<<" d "<<(guests[1].p-g.p).len()<<endl;
 if(!crowdStop||guests.size()!=2||hero.x>-2||hp!=100||waveAge||age||bodyFrame(guests[1])!=pose||(guests[1].p-g.p).len()>.001)return 96;
 autoFire=true;for(int j=0;j<24;j++)step(1.f/120);autoFire=false;
 if(!kills||active.empty())return 97;
 render();hud();snap("stop.bmp");
 SendMessage(win,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(int(width-110*sz),int(237*sz)));
 if(crowdStop||held)return 98;
 step(1.f/120);
 log<<"mode "<<mode<<" movement "<<hero.x<<" kills "<<kills<<" restarted "<<guests.size()<<" HP "<<hp<<endl;
 if(age<=0||guests.empty()||spawnCD<=0)return 99;}
 return 0;}
 if(testing&&strstr(args,"--testcrowd")){
 float prior=10;
 for(float dist:{1.f,6.f,11.f}){
 beginMode(RIDGE);guests.clear();spawnCD=100;autoFire=false;selectKit(2);aim=0;
 Guest g{};g.p={dist,0};g.type=2;g.life=1;guests.push_back(g);
 fireKit({0,0,1.2f},{dist,0,0});
 for(int i=0;i<50&&!kills;i++)step(1.f/120);
 if((dist<5.f?gore.empty()&&gibs.empty():active.empty())||voiceVariant!=1||hitVariant!=1)return 93;
 if(dist<5.f)continue;// 0.38: point blank tears the body apart, no ragdoll
 float force=active.front().impulse.len();
 log<<"range "<<dist<<" impulse "<<force<<" vertical "<<active.front().vel[0].z<<endl;
 if(force>=prior||force>4.91f)return 94;prior=force;}
 for(int i=0;i<12;i++){Guest g{};g.life=1;guests.push_back(g);hitGuest(0,2,X,3);}
 log<<"burst impacts "<<hitVariant<<" reactions "<<voiceVariant<<endl;
 return hitVariant!=1||voiceVariant!=1||prior>1.8f?95:0;}
 if(testing&&strstr(args,"--testgait")){
 beginMode(FIGHT);guests.clear();hero={0,0};aim=0;spawnCD=100;foot=0;
 for(int j=0;j<9;j++)loot.push_back({{(j-4)*2.65f,3.8f},j});
 render();hud();snap("icons.bmp");loot.clear();
 for(int m=0;m<6;m++){
 travel={};grade=playerPhase=0;V move=m==0?X:m==1?X*-1:m==2?Y:m==3?Y*-1:X;
 float rise=m==4?.52f:m==5?-.52f:0.f;
 heroSpeed=7.6f*hill(0,rise,false);
 for(int j=0;j<90;j++)gait(move,rise,1.f/120);
 float spread=0,high=0;
 for(int j=0;j<16;j++){
 playerPhase=j/16.f;render();
 if(j==3||j==6)snap("move"+to_string(m)+"_"+to_string(j)+".bmp");
 V delta=movingSole[0]-movingSole[1];
 spread=max(spread,abs(delta.x)*1.56f);
 high=max(high,abs(delta.z)*1.31f);
 if((m==0&&j==4&&delta.x>0)||(m==1&&j==4&&delta.x<0))return 90;
 if(m>=2&&m<=3&&abs(delta.y)<.12f)return 91;}
 log<<"mode "<<m<<" stride "<<spread<<" clearance "<<high<<endl;
 if(spread>1.25f||!isfinite(high))return 92;}
 travel=playerLean={};grade=heroSpeed=0;
 for(int i=0;i<16;i++){box({0,1.5f,1.6f},1.9f,.35f,1.6f,0x37183b);render();}
 snap("hidden.bmp");
 log<<"default parallax "<<lens.parallax<<" gl "<<glGetError()<<endl;return 0;}
 if(testing&&strstr(args,"--testlens")){
 beginMode(RIDGE);for(int j=0;j<120*52;j++)step(1.f/120);
 freezeScene=true;render();hud();snap("new.bmp");action(VK_F4);render();hud();snap("classic.bmp");
 if(!classic||invDist!=0)return 85;
 action(VK_F4);action(VK_F2);render();hud();snap("controls.bmp");
 float worst=0;
 for(float a:{25.f,51.f,88.f})for(int i=0;i<360;i+=45)for(float f:{20.f,40.f}){
 heading=i;elevation=a;lens.fov=f;render();
 for(float z:{0.f,1.f,5.f})for(float t:{-.65f,.0f,.65f}){
 V p=planePoint(t*cw,t*ch,z);V err=screenPoint(p)-V{t*cw,t*ch};worst=max(worst,err.len());}}
 log<<"48 camera poses inverse error "<<worst<<" peak "<<peak<<endl;
 action(VK_HOME);action(VK_F2);if(lens.parallax)return 89;action(VK_F3);freezeScene=false;keys['D']=true;for(int j=0;j<90;j++)step(1.f/120);keys['D']=false;render();
 log<<"yaw sine "<<sn<<endl;if(abs(sn)<.001)return 86;
 action(VK_F3);render();log<<"off "<<sn<<" gl "<<glGetError()<<endl;return worst>.001||sn?87:0;}
 if(testing&&strstr(args,"--testdepth")){
 beginMode(RIDGE);for(int j=0;j<120*76;j++){
 if(j==120*37)keys['A']=true;if(j==120*39)keys['A']=false;step(1.f/120);}
 freezeScene=true;
 V center{};float hi=0;
 for(auto& c:terrain)if(c.h>hi){hi=c.h;center=c.top.g.p;center.z=0;}
 for(int i=0;i<26;i++){
 V p=center+dir(i*2*pi/26)*5.2f;
 guests.push_back({p,{},i%10,0.f,i*.23f,1});}
 for(int a:{0,70,180,280}){
 heading=a;int k=kills;float f=foot;
 for(int m=0;m<2;m++){
 depthStyle=m;render();hud();snap(string(m?"new":"old")+to_string(a)+".bmp");
 log<<a<<" deep "<<m<<" core "<<core.size()<<" peak "<<peak<<" GL "<<glGetError()<<endl;
 if(bool(core.size())!=bool(m)||k!=kills||f!=foot)return 81;
 if(glGetError()!=GL_NO_ERROR)return 84;}}
 action('P');if(depthStyle)return 82;action('P');
 beginMode(RIDGE);render();if(!core.empty())return 83;
 // Check that a filled mound lies between a rear point and the camera but
 // not in front of a foreground point, using the actual GL depth buffer.
 heading=0;elevation=31;hero={8,0};guests.clear();lights=0;
 for(int i=-3;i<=3;i++)for(int j=-3;j<=3;j++)for(int t=0;t<17;t++){
 Body b{};b.g.p={.8f*i,.8f*j+.6f};b.g.type=t%10;b.g.angle=t*1.27f;land(b);}
 render();
 auto covered=[](V w){
 V p=screenPoint(w);
 int x=int(width*(.5f+.5f*p.x/cw)),y=int(height*(.5f-.5f*p.y/ch));
 float d=1;glReadPixels(x,y,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&d);
 float q=eyeDepth(localXY(w));return d<.5f-q/(600.f*(1-invDist*q));};
 int rear=0,front=0;
 for(int i=-6;i<=6;i++){rear+=covered({i*.2f,-4.f,1.f});front+=covered({i*.2f,5.f,1.f});}
 log<<"depth probes rear blocked "<<rear<<"/13 front blocked "<<front<<"/13"<<endl;
 hero={0,-4.f};foot=pathHeight(hero);loot.push_back({{-2,-4},8});loot.push_back({{2,5},8});
 render();hud();snap("crest.bmp");
 float occluded=coverAt({0,-4,.72f}),clear=coverAt({0,5,.72f});
 log<<"pickup occlusion "<<occluded<<" front "<<clear<<endl;
 return rear==13&&front==0&&occluded>.5f&&clear<.01f?0:85;}
 if(testing&&strstr(args,"--testorbit")){
 beginMode(RIDGE);for(int i=0;i<2400;i++)step(1.f/120);
 freezeScene=true;render();hud();snap("default.bmp");
 int x=width-int(106*sz),y=height-int(296*sz);
 auto drag=[&](int dx,int dy){
 float start=age;SendMessage(win,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,y));
 if(!turning||held)return false;
 SendMessage(win,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(x+dx,y+dy));step(.1f);
 SendMessage(win,WM_LBUTTONUP,0,MAKELPARAM(x+dx,y+dy));
 return !turning&&start==age;};
 if(!drag(-160,140)||elevation!=25)return 70;
 render();hud();snap("low.bmp");
 if(!drag(-180,-300)||elevation!=88)return 71;
 render();hud();snap("above.bmp");
 if(!drag(-300,200))return 72;
 render();hud();snap("angle.bmp");
 for(int j=0;j<360;j+=15){
 heading=j;axes(true);keys['W']=true;V d=localXY(walk());keys['W']=false;
 if((d+Y).len()>.0001f)return 73;
 V v={5,-9,3};V p=projectXY(v);if((worldXY({p.x,p.y+v.z*slope,v.z})-v).len()>.0001f)return 74;}
 action(VK_HOME);render();if(heading||elevation!=defaultTilt||sn)return 75;
 log<<"24 orientations OK, drag, freeze, reset, 25..88 OK GL "<<glGetError()<<endl;return 0;}
 if(testing&&strstr(args,"--testencore")){
 demoProgress=true;int files=0;for(auto& v:bank)if(!v.empty())files++;
 log<<"WAV "<<files<<endl;if(files!=20)return 40;
 beginMode(RIDGE);int levels=0;
 for(int i=0;i<120*52&&stage==RIDGE;i++){
 // Kite through the first wave instead of standing in the incoming crowd.
 keys['D']=i>=120*7&&i<120*10;
 keys['A']=i>=120*24&&i<120*27;
 step(1.f/120);if(choosing){
 log<<"level "<<lvl<<" time "<<age<<" kills "<<kills<<" overflow "<<xp<<endl;
 if(offer[0]==offer[1]||offer[1]==offer[2]||offer[2]==offer[0])return 41;
 float was=age;step(.1f);if(age!=was)return 42;
 if(levels==1){render();hud();snap("choice.bmp");}
 action('1');levels++;}
 if(i==120*20){render();hud();snap("run.bmp");}}
 keys['D']=keys['A']=false;
 log<<"End of progression probe: kills "<<kills<<" HP "<<hp<<" seconds "<<age<<endl;
 if(levels<2)return 43;
 beginMode(FIGHT);guests.clear();spawnCD=100;loot.clear();hero={0,0};
 for(int i=0;i<9;i++)loot.push_back({{(i%3-1)*6.f,(i/3-1)*5.f+2},i});
 render();hud();snap("chests.bmp");for(int i=0;i<1199;i++)pickups(1.f/120);
 if(loot.size()!=9)return 44;pickups(1.f/120);if(!loot.empty())return 45;
 log<<"9 badges expired at 10 s"<<endl;
 for(int i=0;i<18;i++){Guest e{};e.type=i%10;e.life=1;e.p=dir(i*2*pi/18)*5.f;e.angle=atan2f(-e.p.y,-e.p.x);guests.push_back(e);}
 auto pos=guests[0].p;loot.push_back({hero,8});step(1.f/120);
 for(int i=0;i<180;i++)step(1.f/120);
 if((guests[0].p-pos).len()>.001f)return 46;render();hud();snap("ice.bmp");
 for(int i=0;i<90;i++)step(1.f/120);
 if(ice>0||(guests[0].p-pos).len()<.01f)return 47;
 loot.push_back({hero,7});pickups(.01f);if(cleanX>=36)return 48;
 loot.push_back({hero,6});pickups(.01f);if(!kills)return 49;
 log<<"ice thaw, sweep, blast ok "<<kills<<endl;
 levelsOn=true;beginMode(RIDGE);for(int i=0;i<26;i++){xp=needXP()+7;beginChoice();if(!choosing||xp!=7)return 50;
 int j=0;for(int a=0;a<3;a++)if(offer[a]<8)j=a;chooseTrait(j);}
 int sum=0;for(int k:ranks){sum+=k;if(k>3)return 51;}
 log<<"allocated "<<sum<<" GL "<<glGetError()<<endl;return sum==24?0:52;}
 if(testing&&strstr(args,"--testkits")){
 for(int id=0;id<6;++id){
 beginMode(RIDGE);guests.clear();spawnCD=100;autoFire=false;action('1'+id);
 if(gun!=id)return 30;
 for(int j=0;j<13;j++){Guest g{};g.p=j?V{6,0}+dir(j*pi/6)*2.65f:V{6,0};g.type=1+j%9;g.life=1;g.seed=j;guests.push_back(g);}
 aim=0;fireKit({0,0,1.2f},{6,0,-.2f});selectKit((id+1)%6);
 int hit=-1;float horizontal=0,vertical=0;
 for(int t=0;t<140;t++){step(1/120.f);
 if(kills&&hit<0){hit=t;for(auto& b:active){V v=b.vel[0];horizontal=max(horizontal,V{v.x,v.y}.len());vertical=max(vertical,v.z);}}
 if(hit>=0&&t==hit+13){selectKit(id);render();hud();snap("kit"+to_string(id+1)+".bmp");}}
 log<<"slot "<<id+1<<" first "<<hit<<" kills "<<kills<<" lateral "<<horizontal<<" lift "<<vertical<<" stains "<<stains.size()<<" GL "<<glGetError()<<endl;
 if(hit<0||!kills||stains.empty()||(explosive(id)&&kills<4))return 31;
 bool torn=!gore.empty()||!gibs.empty();
 if(!torn&&(id==1||id==4)&&horizontal>9.f)return 34;// momentum of the run, no extra throw
 if(!torn&&explosive(id)&&horizontal<4.f)return 35;
 if(!torn&&id==2&&(horizontal<1.f||horizontal>5.5f))return 36;
 render();hud();snap("fall"+to_string(id+1)+".bmp");
 }
 beginMode(RIDGE);blood=0;splatter({0,0,1},X,true,2);if(!drops.empty())return 32;
 blood=2;for(int i=0;i<200;i++)splatter({0,0,1},X,true,2);
 int pieces=0;for(auto& f:drops)pieces+=f.chunk;log<<"fragments "<<pieces<<endl;if(!pieces)return 33;
 log<<"fragments "<<drops.size()<<" sprays "<<paintFX.size()<<" decals "<<stains.size()<<endl;return drops.size()>420||paintFX.size()>160||stains.size()>240?33:0;}
 if(testing&&strstr(args,"--teststill")){
 beginMode(RIDGE);guests.clear();spawnCD=100;autoFire=false;
 Body b;b.g.p={.12f,.03f};b.g.angle=.37f;b.g.type=3;b.g.seed=.45;land(b);
 int k=cell(b.g.p);RestPose orig=terrain[k].frozen[0];int changed=0;float drift=0,softMax=0;
 for(int j=0;j<20;j++){
 b.g.p={.12f,.03f};b.g.type=j%10;b.g.seed=j*.28f;b.g.angle=j*.71f;land(b);
 for(int f=0;f<30;f++){foot=terrain[k].h;cameraTick(1.f/120);drift=max(drift,abs(lift));}
 render();auto& r=terrain[k].frozen.front();
 if((r.p-orig.p).len()>0||r.yaw!=orig.yaw||r.type!=orig.type||r.seed!=orig.seed)changed++;
 }
 hud();snap("still.bmp");action('V');
 for(int j=0;j<600;j++){foot=(j/60)%2?6:0;float old=lift;cameraTick(1.f/120);softMax=max(softMax,abs(lift-old));}
 log<<"layers="<<terrain[k].layers<<" moved="<<changed<<" defaultDrift="<<drift<<" softMaxStep="<<softMax<<" GL="<<glGetError()<<endl;
 return changed||drift>.00001||softMax>.01?8:0;}
 if(testing&&strstr(args,"--testfeet")){
 beginMode(RIDGE);render();hud();snap("flat.bmp");
 autoFire=false;guests.clear();spawnCD=100;
 for(int y=-4;y<=4;y++)for(int x=-6;x<=6;x++){
 for(int z=0;z<12-abs(x)*2;z++){
 Body b;b.g.p={x*.8f,y*.8f};b.g.angle=rnd(0,6.28);b.g.type=rng()%10;land(b);}}
 auto mass=[](){int total=0;for(auto& c:terrain)total+=c.layers;return total;};
 int initial=mass();updateSurface();
 Guest up{},down{};up.p={-4,0};down.p={0,0};float minSpeed=10,maxSpeed=0;int low=0,rolls=0;
 for(int i=0;i<310;i++){
 slopeMotion(up,X,4.55f,1/120.f);up.p+=up.v*(1/120.f);minSpeed=min(minSpeed,up.v.len());low+=up.crouched;
 slopeMotion(down,X,4.55f,1/120.f);down.p+=down.v*(1/120.f);maxSpeed=max(maxSpeed,down.v.len());rolls+=down.roll>0;
 }
 log<<"crouch ticks="<<low<<" roll ticks="<<rolls<<" minUp="<<minSpeed<<" maxDown="<<maxSpeed<<endl;

 for(int k=0;k<80;k++){
 hero={-6.f+k*.15f,0};foot=ground(hero);aim=.6f;heroSpeed=6;clockT=k*.053f;
 guests.clear();
 for(int i=0;i<10;i++){Guest g{};g.type=i;g.angle=pi;g.p={5.f-i,-2.f};g.climb=.88f;guests.push_back(g);}
 render();if(k==23||k==40){hud();snap(k==23?"slope.bmp":"summit.bmp");}}
 guests.clear();hero={-.4f,0};foot=ground(hero);aim=.6f;heroSpeed=0;
 djShadow=false;render();hud();snap("topOff.bmp");djShadow=true;render();hud();snap("topOn.bmp");
 hero={2,0};clean();hero.y=6;
 int worst=0;
 for(int i=0;i<780;i++){
 step(1/120.f);int sum=mass()+pushed+int(slide.size())+removed;for(auto& m:active)sum+=m.edgeFall;
 worst=max(worst,abs(sum-initial));
 if(i%15==0)render();
 if(i==333){render();hud();snap("sweep.bmp");}}
 render();hud();snap("after.bmp");
 log<<"feet "<<testedFeet<<" below "<<below<<" min gap "<<minGap<<" initial "<<initial<<" removed "<<removed<<" overhead "<<overTop<<" spilled "<<spilled<<" woken "<<wakeCount<<" remain "<<mass()<<" error "<<worst<<" gl "<<glGetError()<<endl;
 return below||worst||!removed?8:0;}// 0.38: corpses lie flat, no slopes or spills
 if(testing&&strstr(args,"--testridge")){
 action('1');if(stage!=RIDGE)return 5;
 float maxClimb=0,topFoot=0;bool right=false;
 for(int j=0;j<120*82;j++){
 if(j==120*36){log<<"left peak "<<peak<<" kills "<<kills<<" contacts "<<contacts<<endl;render();hud();snap("left.bmp");}
 if(j==120*76){djShadow=false;render();hud();snap("off.bmp");djShadow=true;render();hud();snap("on.bmp");}
 if(j==120*37)keys['A']=true;
 if(j==120*39)keys['A']=false;
 step(1/120.f);topFoot=max(topFoot,foot);
 for(auto& e:guests){maxClimb=max(maxClimb,e.climb);if(wave==2&&e.p.x>31)right=true;}
 if(j==120*52){render();hud();snap("right.bmp");}
 }
 log<<"rig peak="<<maxLive<<" current="<<active.size()<<" ms="<<physicsMS/max(1LL,physicsCount)<<endl;log<<"wave="<<wave<<" right="<<right<<" peak="<<peak<<" climb="<<maxClimb<<" hero="<<topFoot<<" buried="<<buried<<" kills="<<kills<<" GL="<<glGetError()<<endl;
 action('N');if(wave!=4)return 6;
 beginMode(RIDGE);Body stack{};stack.g.p={0,0};for(int i=0;i<2500;i++){stack.g.type=i%10;stack.g.angle=i*.74f;land(stack);stack.g.p={0,0};}
 log<<"stress peak="<<peak<<" buried="<<buried<<endl;
 overview=true;mapLift=peak;render();hud();snap("tall.bmp");overview=false;
 clean();for(int j=0;j<400;j++)step(1/120.f);log<<"swept="<<ground(hero)<<endl;
 return 0;}
 if(testing&&strstr(args,"--testset")){
 startSet();if(!setOn||stage!=FIGHT||!guests.empty())return 301;
 autoFire=true;hero={0,-5,0};
 auto runTo=[&](float t){while(setT<t&&stage==FIGHT)step(1/60.f);};
 auto shot=[&](const char* f){render();hud();snap(f);};
 runTo(12);{guests.clear();for(int i=0;i<8;i++){Guest g{};g.p=hero+dir(aim+i*.8f)*2.5f;g.type=i%10;g.life=1;guests.push_back(g);}muzzleP=hero+Z*1.2f+dir(aim)*.7f;muzzleI=1;shot("set_muzzle.bmp");guests.clear();muzzleI=0;}shot("set_dark.bmp");log<<"t12 dark "<<setU[0]<<" count "<<setU[1]<<" guests "<<guests.size()<<endl;
 if(setU[1]!=19||!guests.empty())return 302;
 runTo(30.6f);shot("set_strobe.bmp");
 runTo(31.6f);{int air=0;for(auto& g:guests)air+=g.air>0;log<<"t31.6 guests "<<guests.size()<<" in air "<<air<<endl;shot("set_rain.bmp");if(guests.size()<100||air<20)return 303;}
 runTo(86);shot("set_count2.bmp");log<<"t86 count "<<setU[1]<<" guests "<<guests.size()<<endl;if(setU[1]!=5)return 304;
 runTo(96);shot("set_wave2.bmp");log<<"t96 guests "<<guests.size()<<endl;
 runTo(123);autoFire=false;shot("set_fall.bmp");log<<"t123 guests "<<guests.size()<<" buried "<<buried<<endl;if(!guests.empty())return 305;
 {auto lay=[&]{int n=0;for(auto& c:terrain)n+=c.layers;return n;};log<<"t123 layers "<<lay()<<" active "<<active.size()<<" falls "<<falls.size()<<endl;
 runTo(141);log<<"t141 layers "<<lay()<<" undead "<<undeadCount(0)<<" kills "<<kills<<endl;runTo(150);log<<"t150 layers "<<lay()<<" undead "<<undeadCount(0)<<" guests "<<guests.size()<<" kills "<<kills<<endl;}
 runTo(175);shot("set_rise.bmp");log<<"t175 undead "<<undeadCount(0)<<" dancing "<<undeadCount(2)<<endl;if(undeadCount(0)<5)return 306;
 runTo(200);shot("set_smoke.bmp");
 runTo(211);shot("set_lift.bmp");log<<"t211 lifted "<<undeadCount(3)<<endl;if(undeadCount(3)<20)return 307;
 runTo(213.45f);shot("set_soul.bmp");
 runTo(216);shot("set_after.bmp");log<<"t216 lifted "<<undeadCount(3)<<" guests "<<guests.size()<<endl;if(undeadCount(3))return 308;
 return 0;}
 if(testing&&strstr(args,"--testshovel")){
 beginMode(FIGHT);guests.clear();crowdStop=true;spawnCD=1e9;hero={-20,0,0};aim=pi;foot=0;
 for(int i=0;i<14;i++){Body b;b.g.p={-18.8f+rnd(0,.7f),rnd(-.6f,.6f),0};b.g.type=i%10;b.g.seed=i;land(b);}
 action('Q');if(!shovelOn)return 401;for(int i=0;i<15;i++)step(1/60.f);
 auto bodiesIn=[&](float x0,float x1){int n=0;for(auto& c:terrain)for(auto& r:c.frozen)if(r.p.x>=x0&&r.p.x<=x1&&fabsf(r.p.y)<2)n++;return n;};
 int before=bodiesIn(-20.f,-17.7f);held=true;
 for(int i=0;i<20;i++)step(1/60.f);log<<"aim "<<aim<<" scoopT "<<scoopT<<" on "<<shovelOn<<" hero "<<hero.x<<","<<hero.y<<endl;held=false;render();hud();snap("shovel_lift.bmp");
 for(int i=0;i<120;i++)step(1/60.f);
 int after=bodiesIn(-20.f,-17.7f),thrown=bodiesIn(-17.69f,-14.f);
 log<<"shovel before "<<before<<" after "<<after<<" thrown "<<thrown<<" total "<<scoopTotal<<endl;
 if(scoopTotal<3||after>=before||thrown<3)return 402;
 render();hud();snap("shovel_after.bmp");
 for(int i=0;i<75;i++){Body b;b.g.p={-33.f+rnd(0,2.f),rnd(-1.6f,1.6f),0};b.g.type=i%10;b.g.seed=i;land(b);}
 updatePortals();log<<"portal fill";for(float f:portalFill)log<<" "<<f;log<<" sealed "<<sealedPortals()<<endl;
 if(portalFill[1]<1)return 403;
 int from=0,slow=0;for(int i=0;i<800;i++){addGuest();}
 for(auto& g:guests)if(g.p.x<-31&&fabsf(g.p.y)<3){from++;slow+=g.ut>0;}
 log<<"spawned "<<guests.size()<<" via sealed portal "<<from<<" slowed "<<slow<<endl;
 if(from>0)return 404;
 for(int i=0,got=0;i<2000&&got<25;i++){V m=portalMouth(1);int k=cell(m+V{rnd(-2.f,2.f),rnd(-2.f,2.f),0});if(!terrain[k].frozen.empty()){terrain[k].frozen.pop_back();terrain[k].layers--;got++;}}
 updatePortals();log<<"plug after digging "<<portalFill[1]<<endl;if(portalFill[1]>=1||portalFill[1]<.5f)return 405;
 guests.clear();hero={-27,0,0};render();hud();snap("portal_sealed.bmp");
 return 0;}
 if(testing&&strstr(args,"--testgallery")){
 beginMode(RIDGE);clearGore();action(VK_F5);if(!crowdStop)return 211;
 karcherT=59.95f;for(int i=0;i<12;i++)step(1.f/120);if(cleanX<36)return 212;
 action(VK_F5);karcherT=59.95f;for(int i=0;i<12;i++)step(1.f/120);if(cleanX>=36)return 213;
 render();hud();snap("stop_hint.bmp");
 beginMode(MENU);focus=6;chooseMenu();if(!showroom||galCat!=0||pickLook!=10)return 214;
 render();hud();snap("gal_hero.bmp");
 action(VK_RIGHT);if(pickLook!=11)return 215;render();hud();snap("gal_staff.bmp");
 action('2');for(int i=0;i<5;i++){clockT=.4f+i;render();hud();snap("gal_monster"+to_string(i)+".bmp");action(VK_RIGHT);}
 if(galPick!=0)return 216;
 action('3');for(int i=0;i<6;i++){render();hud();snap("gal_gun"+to_string(i)+".bmp");action(VK_RIGHT);}
 action('4');int np=galCount(3);if(np<4)return 217;
 for(int i=0;i<np;i++){render();hud();if(i%4==0||props[i].name=="karcher"||props[i].name=="portal"||props[i].name=="potion"||props[i].name=="barmod")snap("gal_prop"+to_string(i)+".bmp");action(VK_RIGHT);}
 SendMessage(win,WM_MOUSEWHEEL,MAKEWPARAM(0,120),0);if(galZoom<=1)return 218;
 action(VK_ESCAPE);if(showroom||stage!=MENU)return 219;
 render();hud();snap("gal_menu.bmp");
 log<<"gallery props "<<np<<" skinUV "<<skinUVTex<<" bases";for(int i=6;i<24;i++)log<<" "<<skinBase[i]<<"/"<<dancers[i].nv;log<<" guns "<<gunLayers<<" GL "<<glGetError()<<endl;return 0;}
 if(testing&&strstr(args,"--testlooks")){
 action('Y');for(int n:{4,5}){clip=n;pickLook=3;clockT=n==4?.23f:.57f;render();hud();snap(n==4?"climb.bmp":"roll.bmp");}action('0');if(pickLook!=10||clip!=0)return 12;
 for(int i:{10,1,4,7}){clip=i==10?0:i%4;clockT=.37f;pickLook=i;render();hud();snap("look"+to_string(i)+".bmp");}
 action('Y');action('1');for(int i=0;i<120*21;i++)step(1.f/120);
 render();hud();snap("set8.bmp");log<<"Quaternius shown "<<detailed<<" poses "<<boneRows.size()/120<<endl;
 beginMode(CLUB);guests.clear();for(int i=0;i<160;++i)addGuest(true);render();hud();snap("crowd.bmp");
 log<<"crowd drawn="<<detailed<<endl;
 if(guests.size()!=160)return 13;
 beginMode(CLUB);guests.clear();hero={0,0};aim=1.57f;render();hud();snap("hero.bmp");int backgroundModels=detailed;
 for(int i=0;i<10;i++){
 Guest g{};g.type=i;g.p={float(i-5),0};g.angle=1.57f;guests.push_back(g);}
 render();log<<"guests drawn="<<detailed-backgroundModels<<endl;if(detailed-backgroundModels!=10)return 14;
 for(int i=9;i>=0;i--)knock(i,{0,1,0},0);
 render();log<<"falling models="<<boneRows.size()/120<<endl;
 if(active.size()!=10||boneRows.size()!=1200)return 15;
 for(int i=0;i<10;i++)if(active[i].look!=9-i)return 16;
 for(int j=0;j<1200;j++)simulate(1.f/120);
 render();int mask=0;for(auto& cell:terrain)for(auto& r:cell.frozen)mask|=1<<r.type;
 log<<"settled identity mask="<<mask<<endl;if(mask!=1023)return 17;
 for(float h:{0.f,2.f,5.f,10.f})log<<h<<"m flat "<<hill(h,0,false)<<" uphill hero "<<hill(h,.45f,false)<<" guest "<<hill(h,.45f,true)<<endl;
 log<<"GL "<<glGetError()<<endl;return 0;}
 if(testing&&strstr(args,"--testshade")){
 beginMode(CLUB);action('T');
 for(int j=0;j<1440;j++)step(1/120.f);
 action('G');
 for(int k=0;k<5;k++){
 lights=min(k,3);softHigh=k==4;render();hud();snap("shadow"+to_string(k)+".bmp");}
 action(VK_TAB);render();hud();snap("side7.bmp");
 log<<"lab GL "<<glGetError()<<" live "<<active.size()<<endl;
 beginMode(RIDGE);for(int j=0;j<36*120;j++)step(1/120.f);
 lights=3;softHigh=false;render();hud();snap("ridge7.bmp");
 beginMode(BENCH);age=24;for(int j=0;j<120;j++)step(1/120.f);
 log<<"same frame "<<guests.size()<<" active "<<active.size()<<endl;
 for(int k=0;k<5;k++){lights=min(k,3);softHigh=k==4;
 for(int i=0;i<10;i++)render();glFinish();auto t=Clock::now();
 for(int i=0;i<160;i++){render();glFinish();}
 double ms=span(t)*1000./160;
 log<<k<<" "<<ms<<" ms "<<1000./ms<<" fps GL "<<glGetError()<<endl;}
 return 0;}
 if(testing&&strstr(args,"--testrig")){
 beginMode(CLUB);action('T');int settled=0;
 for(int j=0;j<1440;j++){step(1/120.f);
 if(active.empty()&&demoIndex>settled){settled=demoIndex;render();hud();snap("pose"+to_string(settled)+".bmp");}
 }
 const Skeleton* poses[3]={};
 for(auto& c:terrain)for(auto& r:c.frozen){poses[r.type==5?2:r.type==6?1:0]=&r.rig;}
 log<<"settled="<<settled<<" live="<<active.size()<<" cpu="<<physicsMS/max(1LL,physicsCount)<<endl;
 if(!poses[0]||!poses[1]||!poses[2])return 8;
 float worst=0;for(int j=0;j<2;j++)for(int a=0;a<M;a++)for(int b=0;b<M;b++){
 V d;float t,u;worst=max(worst,limb[a].r+limb[b].r-sqrtf(closest(*poses[2],*poses[j],a,b,d,t,u)));}
 log<<"hip z "<<poses[0]->x[0].z<<" "<<poses[1]->x[0].z<<" "<<poses[2]->x[0].z<<" overlap "<<worst<<" gl "<<glGetError()<<endl;
 action(VK_TAB);render();hud();snap("side.bmp");
 return worst>.025f?9:0;}
 if(testing&&strstr(args,"--testbench")){
 quartet=strstr(args,"classic")==nullptr;physical=strstr(args,"simple")==nullptr;
 lights=strstr(args,"off")?0:3;softHigh=strstr(args,"high")!=nullptr;
 beginMode(BENCH);auto previous=Clock::now();float rem=0;
 while(stage==BENCH){
 double d=span(previous);previous=Clock::now();if(age>.5){samples.push_back(d*1000);phase[min(2,int(age/10))].push_back(d*1000);}
 rem+=min(.1,d);while(rem>=1.f/120&&stage==BENCH){step(1.f/120);rem-=1.f/120;}
 render();hud();SwapBuffers(dc);glFinish();
 }
 measure();render();hud();snap("results.bmp");
 for(int j=0;j<3;j++)log<<phase[j].size()<<" frames, "<<phaseFPS[j]<<" fps, p99="<<phaseP99[j]<<" ms"<<endl;
 log<<"physics CPU per active tick "<<physicsMS/max(1LL,physicsCount)<<" ms peakLive "<<maxLive<<endl;log<<"mean "<<meanFPS<<" p99 "<<p99<<" err="<<glGetError()<<endl;return 0;}
 if(testing){
 render();hud();snap("menu.bmp");beginMode(CLUB);action('R');
 for(int i=0;i<180;i++)step(1/120.f);
 render();hud();snap("club.bmp");log<<"landed "<<count_if(begin(terrain),end(terrain),[](Cell& c){return c.layers!=0;})<<endl;
 action('C');for(int i=0;i<670;i++)step(1/120.f);
 beginMode(FIGHT);autoFire=true;for(int i=0;i<3000&&stage==FIGHT;i++)step(1/120.f);
 log<<"fight 25s kills="<<kills<<" hp="<<hp<<" active="<<guests.size()<<endl;
 render();hud();snap("fight.bmp");beginMode(BENCH);
 for(int j=0;j<3;j++){age=j*10+.5;for(int i=0;i<100;i++)step(1/120.f);
 for(int i=0;i<6;i++){render();hud();}glFinish();auto t=Clock::now();
 for(int i=0;i<100;i++){step(1/120.f);render();hud();glFinish();}
 log<<guests.size()<<" guests "<<100/span(t)<<" fps offscreen, GL error="<<glGetError()<<endl;}
 snap("mass.bmp");
 beginMode(CLUB);overview=true;render();hud();snap("overview.bmp");
 beginMode(FIGHT);hero={0,-8};clean();Body test;test.g.p={0,-8};land(test);land(test);
 bool high=ground(hero)>.4f;for(int i=0;i<400;i++)step(1/120.f);
 log<<"height map and sweep="<<(high&&ground(hero)==0)<<endl;
 beginMode(BENCH);for(int i=0;i<3650&&stage==BENCH;i++)step(1/120.f);
 log<<"benchmark reaches results="<<(stage==RESULT)<<endl;return 0;}
 ShowWindow(win,SW_SHOW);UpdateWindow(win);if(!testing)fullscreen();auto last=Clock::now(),refresh=last;int frames=0;float acc=0,oldsz=sz;
 while(!quit){
 MSG msg;while(PeekMessageW(&msg,0,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}
 if(quit)break;if(IsIconic(win)){Sleep(70);last=Clock::now();continue;}
 if(oldsz!=sz){for(auto x:fonts)glDeleteLists(x,512);fontInit();oldsz=sz;}
 double dt=span(last);last=Clock::now();
 if(stage==BENCH&&(width!=benchW||height!=benchH))beginMode(MENU);
 if(stage==BENCH&&age>.5){samples.push_back(dt*1000);phase[min(2,int(age/10))].push_back(dt*1000);}
 if(!turning&&!choosing&&!freezeScene&&!pauseGame&&stage!=RESULT&&stage!=END){
 acc+=min(.1,dt);
 while(acc>=1.f/120){step(1.f/120);acc-=1.f/120;
 if(stage==RESULT||stage==END){measure();focus=0;music();acc=0;break;}}}
 render();hud();SwapBuffers(dc);frames++;if(span(refresh)>.5){fps=round(frames/span(refresh));frames=0;refresh=Clock::now();}
 if(panel()||choosing)Sleep(13);
 }
 for(auto& v:voices)if(v.out){waveOutReset(v.out);waveOutUnprepareHeader(v.out,&v.h,sizeof(v.h));waveOutClose(v.out);}PlaySoundA(nullptr,0,0);wglMakeCurrent(0,0);wglDeleteContext(rc);ReleaseDC(win,dc);DestroyWindow(win);
 }catch(string err){if(testing)log<<err<<endl;else MessageBoxA(nullptr,err.c_str(),"Disco Mortis",MB_ICONERROR);return 1;}
 return 0;
}

