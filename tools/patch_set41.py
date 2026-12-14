"""0.41: the set follows the track audio/tracks/set1.mp3."""
import sys
P = r"D:\Python1\DiscoDust\source\club.cpp"
s = open(P, encoding="utf-8").read()


def rep(old, new, count=1):
    global s
    n = s.count(old)
    if n != count:
        sys.exit(f"expected {count}x, found {n}: {old[:90]!r}")
    s = s.replace(old, new)


# --- shader: darkness to the centre, converging rings, floor countdown, smoke, white flash
SETCODE = r'''
const string setCode=R"(
uniform vec4 setL,setM;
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
 if(setL.x<=0.&&setL.y<0.&&setL.w<=0.&&setM.x<=0.)return c;
 float r=length(w.xy),spot=1.-smoothstep(setM.y,setM.y+2.5,r),ring=0.;
 for(int i=0;i<3;i++){float R=40.*(1.-fract(setL.z+float(i)/3.)),b=(r-R)/1.4;ring+=exp(-b*b)*smoothstep(0.,5.,R-setM.y*.5);}
 ring*=setM.z;
 float low=flr?1.:1.-smoothstep(.2,2.4,w.z);
 vec3 o=mix(c,c*(.035+1.25*spot+.9*ring*(.4+.6*low))+ring*low*vec3(.95,.2,.62)*.18,setL.x);
 if(setL.y>=0.){int n=int(setL.y+.5);vec2 q=w.xy/1.6+vec2(0.,1.);float d;
  if(n>=10)d=min(setDigit(q+vec2(1.45,0.),n/10),setDigit(q-vec2(.45,0.),n-n/10*10));else d=setDigit(q+vec2(.5,0.),n);
  o+=vec3(1.,.22,.5)*(exp(-d*d*80.)*1.6+exp(-d*d*6.)*.35)*(.6+.4*setL.x);}
 if(setM.x>0.){float t=setM.w,nz=setNoise(w.xy*.22+vec2(t*.13,-t*.07))*.6+setNoise(w.xy*.6-vec2(t*.21,t*.05))*.4;
  float f=setM.x*(flr?1.:1.-.75*smoothstep(0.,2.8,w.z))*(.45+.75*nz);
  o=mix(o,vec3(.16,.13,.2)*(.5+1.2*spot+.6*ring),clamp(f,0.,.85));}
 return o+setL.w*vec3(1.,.97,.92);}
)";'''
lines = s.split("\n")
assert lines[192] == ')";', lines[192]
lines.insert(193, SETCODE)
s = "\n".join(lines)
rep('shadowCode+R"(', 'shadowCode+setCode+R"(', 2)
rep('a*=1.-.66*djOcclusion(vec3(p,0));frag=vec4(a,1);',
    'a*=1.-.66*djOcclusion(vec3(p,0));a=setLight(a,vec3(p,0.),true);frag=vec4(a,1);')
rep('if(actor==2)albedo*=1.-.81*djOcclusion(world);frag=vec4(albedo,k);',
    'if(actor==2)albedo*=1.-.81*djOcclusion(world);albedo=setLight(albedo,world,false);frag=vec4(albedo,k);')
rep('frag=vec4(c*led*1.5+c*.07,1.);return;}', 'frag=vec4(setLight(c*led*1.5+c*.07,world,false),1.);return;}')

# --- guest fields: height in the air, undead state
rep('trip=0,mount=-1;int tripKind=0;};', 'trip=0,mount=-1;int tripKind=0;float air=0,airV=0,ut=0;int undead=0;};')

# --- set timeline, after addGuest
SETBLOCK = r'''
// 0.41: the set follows the track audio/tracks/set1.mp3. Times measured on the master: drop 0:30.49, second wave 1:30.74 (crash),
// break 2:01.47 (bass stops), second drop 3:33.35, end of the music 5:04.4.
namespace cueT{constexpr float DROP1=30.49f,WAVE2=90.74f,FALL=121.47f,RISE=140.f,SMOKE=190.f,LIFT=205.f,SOUL=213.35f,FINISH=304.4f;}
bool setOn=false,setAudio=false,setOpen=false;float setT=0,setPrev=0,setRingPh=0,setPend=0,setRiseAcc=0;
float setU[8]={0,-1,0,0,0,5,0,0};
float ease01(float x){x=sat(x);return x*x*(3-2*x);}
wstring trackPath(){wchar_t p[MAX_PATH];GetModuleFileNameW(nullptr,p,MAX_PATH);wstring d(p);return d.substr(0,d.find_last_of(L"\\")+1)+L"audio\\tracks\\set1.mp3";}
void setHalt(){if(setAudio){mciSendStringW(L"pause set1",nullptr,0,nullptr);setAudio=false;}}
void setPlay(){
 if(!setOpen){wstring c=L"open \""+trackPath()+L"\" type mpegvideo alias set1";
 if(mciSendStringW(c.c_str(),nullptr,0,nullptr)!=0)return;
 mciSendStringW(L"set set1 time format milliseconds",nullptr,0,nullptr);setOpen=true;}
 wstring c=L"play set1 from "+to_wstring(int(setT*1000));setAudio=mciSendStringW(c.c_str(),nullptr,0,nullptr)==0;}
// Two thirds of a wave drop from the ceiling onto the floor, the rest run out of the portals.
void setSpawn(int n){
 for(int i=0;i<n&&guests.size()<520;i++){addGuest();if(i%3==2)continue;auto& g=guests.back();
 V q{};for(int k=0;k<10;k++){q={rnd(-31,31),rnd(-21,23),0};if(V{q.x-hero.x,q.y-hero.y,0}.len()>7)break;}
 g.p=q;g.air=rnd(5.5f,9.5f);g.airV=-rnd(0,3);}}
// The top body of a random pile leaves the heap and becomes a guest again.
bool raiseCorpse(int state){
 for(int tries=0;tries<400;tries++){
 int k=rng()%(NX*NY);auto& c=terrain[k];if(!c.layers||c.frozen.empty())continue;
 int at=0;for(int j=1;j<int(c.frozen.size());j++)if(c.frozen[j].rig.hi.z>c.frozen[at].rig.hi.z)at=j;
 RestPose r=c.frozen[at];c.frozen.erase(c.frozen.begin()+at);
 if(--c.layers)buried--;
 c.h=0;for(auto& q:c.frozen)if(q.rig.hi.z>c.h){c.h=q.rig.hi.z;c.top.g={q.p,{},q.type,q.seed,q.yaw,1};}
 invalidate(k);
 Guest g{};g.p={r.p.x,r.p.y,0};g.type=r.type;g.seed=r.seed;g.angle=r.yaw;g.life=r.type==0?3:1;g.undead=state;
 guests.push_back(g);burst(V{r.p.x,r.p.y,r.rig.hi.z+.1f},0xe8dcc8,7);
 return true;}
 return false;}
int undeadCount(int state){int n=0;for(auto& g:guests)n+=state?g.undead==state:g.undead!=0;return n;}
void setTick(float dt){
 using namespace cueT;
 setPrev=setT;
 if(setAudio){wchar_t b[64]={};float m=-1;if(mciSendStringW(L"status set1 position",b,64,nullptr)==0)m=float(_wtof(b))/1000.f;setT=m>0?m:setT+dt;}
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
 glows.push_back({c,0,.9f,3.4f,0xfff6e0,1.f});burst(c,0xfff6e0,4);g.undead=0;g.airV=0;g.ut=0;}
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
 auto strobe=[&](float a){return fmodf((t-a)*13,1.f)<.45f?.85f:0.f;};
 if(t<DROP1){dark=.93f*ease01(t/9);count=min(30.f,ceilf(DROP1-t));ring=1;spotR=6.5f-2.5f*sat(t/DROP1);}
 else if(t<DROP1+1.3f)flash=strobe(DROP1);
 if(t>WAVE2-10&&t<WAVE2){dark=.62f*sat((t-WAVE2+10)/2);count=ceilf(WAVE2-t);ring=.8f;}
 else if(t>=WAVE2&&t<WAVE2+1.3f)flash=strobe(WAVE2);
 if(t>=FALL&&t<SOUL){dark=.42f*sat((t-FALL)/3)+.2f*sat((t-RISE)/(LIFT-RISE));if(t>LIFT){dark=.55f;ring=.6f;spotR=7;}}
 if(t>=SMOKE&&t<SOUL+10)smoke=.75f*sat((t-SMOKE)/8)*(t>SOUL?1-sat((t-SOUL)/8):1.f);
 if(t>=SOUL&&t<SOUL+1.5f)flash=1.3f*expf(-(t-SOUL)*3.2f);
 float u[8]={dark,count,setRingPh,flash,smoke,spotR,ring,clockT};memcpy(setU,u,sizeof u);}
void beginMode(Stage s);void music();
void startSet(){beginMode(FIGHT);guests.clear();setOn=true;setT=setPrev=setRingPh=setPend=setRiseAcc=0;spawnCD=0;
 float u[8]={0,30,0,0,0,6.5f,1,0};memcpy(setU,u,sizeof u);music();}
'''
anchor = " guests.push_back({p,{},look,rnd(0,6.28),rnd(0,6.28),look==0?3:1});\n}\n"
rep(anchor, anchor + SETBLOCK)

# reset leaves the set
rep('void reset(Stage s){edgeCells.clear();', 'void reset(Stage s){setOn=false;setHalt();edgeCells.clear();')

# undead frames
rep('int bodyFrame(const Guest& g){\n', '''int bodyFrame(const Guest& g){
 if(g.undead==1){int f=int(sat((g.ut-.9f)/2.6f)*35);if(twitch(g)>.6f)f=max(0,f-5);return STANDF+f;}
 if(g.undead==2){float t=clockT-(twitch(g)>.55f?.18f:0.f);return 60+int(fmodf(t*24+abs(g.seed)*4,30.f));}
 if(g.air>0)return TRIPF+9;
''')

# undead and falling guests do not chase
rep('mountTo[i]=-1;if(i>=4096||crowdStop||ice>0)continue;', 'mountTo[i]=-1;if(i>=4096||crowdStop||ice>0||e.undead||e.air>0)continue;')

# fight spawn and timeline
rep(' else if(stage==FIGHT){spawnCD-=dt;', ' else if(stage==FIGHT){if(!setOn)spawnCD-=dt;if(!setOn)')
rep('''if(spawnCD<=0&&guests.size()<(akMode()?1000u:500u)){addGuest();spawnCD=(akMode()?.5f:1.f)/min(18.f,2.5f+age*.077f);}}
 else while(int(guests.size())<countGoal)addGuest(true);}''',
    '''if(spawnCD<=0&&guests.size()<(akMode()?1000u:500u)){addGuest();spawnCD=(akMode()?.5f:1.f)/min(18.f,2.5f+age*.077f);}}
 else while(int(guests.size())<countGoal)addGuest(true);}
 if(setOn&&stage==FIGHT)setTick(dt);''')

# no automatic Kärcher during the set: the piles are part of it
rep('if(cleanX>=36&&!crowdStop){karcherT+=dt;', 'if(cleanX>=36&&!crowdStop&&!setOn){karcherT+=dt;')

# hanging pose, after looks[]
rep('const int looks[]={0xfa73a7,0xadc9fa,0x251f35,0xffc026,0x8f38fa,0x76f199,0xf83e38,0xfaf5ea,0x237afa,0x713bad};', '''const int looks[]={0xfa73a7,0xadc9fa,0x251f35,0xffc026,0x8f38fa,0x76f199,0xf83e38,0xfaf5ea,0x237afa,0x713bad};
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
 extents(r);r.paint=g.paint;return r;}''')

# draw guests: hanging pose, height in the air, twitches
rep('''for(auto& g:guests)if(!hideGuests&&visible(g.p+Z*standing(g))){
 float s=sinf(clockT*((stage==FIGHT||stage==RIDGE)?12:6.91)+g.seed);
 person(g.p+Z*(standing(g)+((stage==FIGHT||stage==RIDGE)?0:.13f*abs(s))),g.angle,''',
    '''for(auto& g:guests)if(!hideGuests&&visible(g.p+Z*standing(g))){
 if(g.undead==3){rigMesh(hangPose(g),g.type,looks[g.type]);continue;}
 float s=sinf(clockT*((stage==FIGHT||stage==RIDGE)?12:6.91)+g.seed),jerk=g.undead&&twitch(g)>.7f?(twitch(g)-.85f)*1.8f:0.f;
 person(g.p+Z*(standing(g)+g.air+((stage==FIGHT||stage==RIDGE)?0:.13f*abs(s))),g.angle+jerk,''')

# uniforms
rep(''' Uniform4f(GetUniformLocation(p,"clk"),clockT,beat,fx?1:.15,metalFloor?1:0);''',
    ''' Uniform4f(GetUniformLocation(p,"clk"),clockT,beat,fx?1:.15,metalFloor?1:0);
 {bool on=setOn&&stage==FIGHT&&playView;Uniform4f(GetUniformLocation(p,"setL"),on?setU[0]:0,on?setU[1]:-1,setU[2],on?setU[3]:0);
 Uniform4f(GetUniformLocation(p,"setM"),on?setU[4]:0,setU[5],setU[6],setU[7]);}''')

# music: the track instead of the synth loop
rep('''void music(){
 PlaySoundA(nullptr,0,0);''', '''void music(){
 PlaySoundA(nullptr,0,0);
 if(setOn&&stage==FIGHT&&sound&&!freezeScene&&!testing&&!pauseGame){setPlay();return;}
 setHalt();''')

# menu: row 02 starts the set, restart after death too
rep('else beginMode(focus==0?RIDGE:focus==1?FIGHT:focus==2?CLUB:BENCH);}', 'else if(focus==1)startSet();else beginMode(focus==0?RIDGE:focus==2?CLUB:BENCH);}')
rep('else beginMode(stage==RESULT?BENCH:FIGHT);}', 'else if(stage==RESULT)beginMode(BENCH);else startSet();}')

# HUD: stop the track outside the set, show the clock
rep('void hud(){\n', '''void hud(){
 if(setAudio&&(!setOn||stage!=FIGHT||pauseGame))setHalt();
''')

# HUD clock of the set
rep('L"DJ   /   "+n(kills)+L" KO",gold);', """L"DJ   /   "+n(kills)+L" KO",gold);
 if(setOn&&stage==FIGHT){using namespace cueT;int sec=int(setT);float t=setT;
 const wchar_t* ph=t<DROP1?L"Свет гаснет":t<FALL?L"Волна":t<RISE?L"Тишина   /   собери оружие":t<LIFT?L"Мёртвые встают":t<SOUL?L"Их поднимает":t<FINISH?L"Второй дроп":L"Трек закончился";
 rect(w*.5f-170,18,340,56,ink,.84);txt(w*.5f-152,42,L"СЕТ   "+n(sec/60)+L":"+(sec%60<10?L"0":L"")+n(sec%60)+L"   /   5:04",gold);txt(w*.5f-152,64,ph,ivory,3);}""")

# test of the whole timeline without audio
rep(' if(testing&&strstr(args,"--testgallery")){', r""" if(testing&&strstr(args,"--testset")){
 startSet();if(!setOn||stage!=FIGHT||!guests.empty())return 301;
 autoFire=true;hero={0,-5,0};
 auto runTo=[&](float t){while(setT<t&&stage==FIGHT)step(1/60.f);};
 auto shot=[&](const char* f){render();hud();snap(f);};
 runTo(12);shot("set_dark.bmp");log<<"t12 dark "<<setU[0]<<" count "<<setU[1]<<" guests "<<guests.size()<<endl;
 if(setU[1]!=19||!guests.empty())return 302;
 runTo(30.6f);shot("set_strobe.bmp");
 runTo(31.6f);{int air=0;for(auto& g:guests)air+=g.air>0;log<<"t31.6 guests "<<guests.size()<<" in air "<<air<<endl;shot("set_rain.bmp");if(guests.size()<100||air<20)return 303;}
 runTo(86);shot("set_count2.bmp");log<<"t86 count "<<setU[1]<<" guests "<<guests.size()<<endl;if(setU[1]!=5)return 304;
 runTo(96);shot("set_wave2.bmp");log<<"t96 guests "<<guests.size()<<endl;
 runTo(123);shot("set_fall.bmp");log<<"t123 guests "<<guests.size()<<" buried "<<buried<<endl;if(!guests.empty())return 305;
 runTo(175);shot("set_rise.bmp");log<<"t175 undead "<<undeadCount(0)<<" dancing "<<undeadCount(2)<<endl;if(undeadCount(0)<5)return 306;
 runTo(200);shot("set_smoke.bmp");
 runTo(211);shot("set_lift.bmp");log<<"t211 lifted "<<undeadCount(3)<<endl;if(undeadCount(3)<20)return 307;
 runTo(213.45f);shot("set_soul.bmp");
 runTo(216);shot("set_after.bmp");log<<"t216 lifted "<<undeadCount(3)<<" guests "<<guests.size()<<endl;if(undeadCount(3))return 308;
 return 0;}
 if(testing&&strstr(args,"--testgallery")){""")
open(P, "w", encoding="utf-8").write(s)
print("patched")
