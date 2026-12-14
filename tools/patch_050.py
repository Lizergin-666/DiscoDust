"""0.50: live mixer with reverb (room echo, weapon echo, room size), ceiling filter live,
hero ring twice as big, monster speed setting."""
import sys
P = r"D:\Python1\DiscoDust\source\club.cpp"
s = open(P, encoding="utf-8").read()
B = chr(92)


def rep(a, b):
    global s
    if s.count(a) != 1:
        sys.exit(f"{s.count(a)}x: " + a[:100])
    s = s.replace(a, b)


rep("#include <iostream>\n", "#include <iostream>\n#include \"mixer.h\"\n")
rep("bool ceilingSound=true;", "bool ceilingSound=true;float roomEcho=.45f,weaponEcho=.6f,roomSizeV=.7f,monsterSpeed=1;\n"
    "void applyAudio(){mix::roomSend=roomEcho;mix::weaponSend=weaponEcho;mix::roomSize=roomSizeV;mix::ceiling=ceilingSound;}\n")

# hero ring twice as big
rep("const float HERO_RING=.45f;", "const float HERO_RING=.9f;")
rep("for(int i=0;i<32;i++){float a=i*.19635f;", "for(int i=0;i<48;i++){float a=i*.1309f;")

# monster speed
rep("e.v=d.unit()*((e.type==0?2.15f:", "e.v=d.unit()*monsterSpeed*((e.type==0?2.15f:")
rep("float base=stage==RIDGE?4.55f*(akMode()?1.5f:1.f):e.v.len();", "float base=stage==RIDGE?4.55f*monsterSpeed*(akMode()?1.5f:1.f):e.v.len();")

# track playback through the mixer
rep("void setHalt(){if(setAudio){", "void setHalt(){if(mix::running){mix::trackPlay=false;setAudio=false;return;}if(setAudio){")
rep("void setPlay(){\n", "void setPlay(){\n if(mix::running){if(!mix::trackReady)return;mix::trackPos=(long long)(setT*mix::SR);mix::musicGain=volMusic;mix::trackPlay=true;setAudio=true;return;}\n")
rep(" if(setAudio){wchar_t b[64]={};float m=-1;if(mciSendStringW(L\"status set1 position\",b,64,nullptr)==0)m=float(_wtof(b))/1000.f;setT=m>0?m:setT+dt;}",
    " if(mix::running&&!setAudio&&mix::trackReady&&setOn&&stage==FIGHT&&sound&&!pauseGame&&!testing&&!freezeScene)setPlay();\n"
    " if(setAudio&&mix::running)setT=float(mix::trackPos.load())/mix::SR;\n"
    " else if(setAudio){wchar_t b[64]={};float m=-1;if(mciSendStringW(L\"status set1 position\",b,64,nullptr)==0)m=float(_wtof(b))/1000.f;setT=m>0?m:setT+dt;}")

# sounds: dry weapon files when the mixer runs; cue goes to the mixer
rep(" for(int i=0;i<52;i++){bank[i].clear();FILE* f=ceilingSound?_wfopen(",
    " for(int i=0;i<52;i++){bank[i].clear();FILE* f=mix::running?_wfopen((base+L\"audio/dry/\"+names[i]+L\".wav\").c_str(),L\"rb\"):nullptr;\n if(!f)f=!mix::running&&ceilingSound?_wfopen(")
# the mixer path must not touch the old voices: move the check before the voice loop
rep("void cue(int k,float gain){\n if(testing||!sound||stage==BENCH)return;\n for(auto &v:voices){",
    "void cue(int k,float gain){\n if(testing||!sound||stage==BENCH)return;\n if(mix::running){int count=int(bank[k].size());if(!count)return;bool weapon=k<=2||(k>=4&&k<=7)||(k>=34&&k<=36);\n"
    " gain*=weapon?volShots:(k>=24&&k<=33)||(k>=16&&k<=19)?volZombie:volFx;if(gain>=.001f)mix::play(bank[k],gain,weapon?weaponEcho:roomEcho);return;}\n for(auto &v:voices){")

# start the mixer before the bank loads; decode the dry track in the background
rep("setup();loadClub();loadBank();loadSettings();",
    "setup();loadClub();if(!testing&&mix::start()){wchar_t p[MAX_PATH];GetModuleFileNameW(nullptr,p,MAX_PATH);wstring d(p);d=d.substr(0,d.find_last_of(L\"" + B + B + "\")+1)+L\"audio" + B + B + "tracks" + B + B + "set1_dry.mp3\";\n"
    " std::thread([d]{vector<short> t;if(mix::decode(d,t)){mix::track.swap(t);mix::trackReady=true;}}).detach();}\n loadBank();loadSettings();applyAudio();")

# settings rows
rep("const vector<int> secRows[]={{0,1,2},{13,6,7,8,9},{10,11,12},{3,4,5}};",
    "const vector<int> secRows[]={{0,1,2},{13,6,7,8,9,14,15,16},{10,11,12},{3,4,5,17}};")
rep(" case 13:return L\"СЛУШАТЬ",
    " case 14:return L\"ЭХО ПОМЕЩЕНИЯ   <   \"+pc(roomEcho)+L\"   >\";case 15:return L\"ЭХО ОРУЖИЯ   <   \"+pc(weaponEcho)+L\"   >\";\n"
    " case 16:return L\"РАЗМЕР ПОМЕЩЕНИЯ   <   \"+wstring(roomSizeV<.25f?L\"комната\":roomSizeV<.5f?L\"бар\":roomSizeV<.75f?L\"клуб\":roomSizeV<.95f?L\"ангар\":L\"собор\")+L\"  \"+pc(roomSizeV)+L\"   >\";\n"
    " case 17:return L\"СКОРОСТЬ МОНСТРОВ   <   \"+pc(monsterSpeed)+L\"   >\";\n case 13:return L\"СЛУШАТЬ")
rep(" if(row==13){ceilingSound=!ceilingSound;loadBank();",
    " if(row==14)step(roomEcho,0,1,.05f);if(row==15)step(weaponEcho,0,1,.05f);if(row==16)step(roomSizeV,0,1,.05f);if(row==17)step(monsterSpeed,.2f,2.f,.1f);\n"
    " if(row>=13&&row<=16)applyAudio();\n if(row==13&&mix::running){ceilingSound=!ceilingSound;applyAudio();}\n else if(row==13){ceilingSound=!ceilingSound;loadBank();")
rep("if(row==6){step(volMusic,0,1,.1f);", "if(row==6){step(volMusic,0,1,.1f);mix::musicGain=volMusic;")
# save / load
rep('fprintf(f,"ceiling %d' + B + 'n",ceilingSound?1:0);fclose(f);}',
    'fprintf(f,"ceiling %d' + B + 'n",ceilingSound?1:0);fprintf(f,"reverb %.2f %.2f %.2f %.2f' + B + 'n",roomEcho,weaponEcho,roomSizeV,monsterSpeed);fclose(f);}')
rep(" int ce;if(fscanf(f,\" ceiling %d\",&ce)==1)ceilingSound=ce;",
    " int ce;if(fscanf(f,\" ceiling %d\",&ce)==1)ceilingSound=ce;\n float r1,r2,r3,r4;if(fscanf(f,\" reverb %f %f %f %f\",&r1,&r2,&r3,&r4)==4){roomEcho=clamp(r1,0.f,1.f);weaponEcho=clamp(r2,0.f,1.f);roomSizeV=clamp(r3,0.f,1.f);monsterSpeed=clamp(r4,.2f,2.f);}")

# offline mixer test: renders 10 s around the drop with shots, writes mix_test.wav
rep(' if(testing&&strstr(args,"--testlobby")){', r''' if(testing&&strstr(args,"--testmixer")){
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
 if(testing&&strstr(args,"--testlobby")){''')

# risers glow themselves: brighter body, halo, soft misty light going up
rep("instHit=hitGlow(g.hitAt);", "instHit=max(hitGlow(g.hitAt),g.undead?(g.undead==1?.2f+.2f*sat(g.ut/3.5f):.22f)+.06f*sinf(clockT*5+g.seed):0.f);")
rep(" if(g.undead){float k=g.undead==1?1.f:.45f;spot(g.p+Z*(standing(g)+.05f),1.15f,0x9fe8ff,.25f+.45f*k);}", "")
rep(" glEnd();glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);\n}\n// Structures in the support map",
    " for(auto& e:guests)if(e.undead&&e.undead<3&&visible(e.p)){V b=e.p+Z*(standing(e)+1.f);float k=e.undead==1?1.f:.65f,fl=.85f+.15f*sinf(clockT*4+e.seed);\n"
    " sprite(b,2.3f,0,0,0,1,1,.62f,.9f,1.f,.34f*k*fl);sprite(b,1.1f,0,0,0,1,1,.9f,.97f,1.f,.25f*k*fl);\n"
    " for(int j=0;j<5;j++)sprite(b+Z*(1.f+.85f*j),1.5f+.55f*j,0,0,0,1,1,.6f,.85f,1.f,.15f*k*fl*(1-j*.18f));}\n"
    " glEnd();glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);\n}\n// Structures in the support map")
s = s.replace('L"BUILD  0.49    /', 'L"BUILD  0.50    /')
open(P, "w", encoding="utf-8").write(s)
print("patched")
