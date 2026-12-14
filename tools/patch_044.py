"""0.44: settings (volumes, strobe, flash), shovel plough, glowing risers without jitter, smooth animation
(blend of neighbouring baked frames), white hit flash, no hero doubling at the cursor, no blue hero reveal."""
import re, sys
P = r"D:\Python1\DiscoDust\source\club.cpp"
s = open(P, encoding="utf-8").read()


def rep(old, new, count=1):
    global s
    n = s.count(old)
    if n != count:
        sys.exit(f"expected {count}x, found {n}: {old[:100]!r}")
    s = s.replace(old, new)


# ---------- instance data: blend to the next baked frame, white hit flash
rep("struct Inst{V o,a,b,c,rgb;float kind;V fit{};};", "struct Inst{V o,a,b,c,rgb;float kind;V fit{};float blend=0,hit=0;};\nfloat animFrac=0,instHit=0;")
rep("struct Dancer{GLuint va;int nv,ni;", "struct Dancer{GLuint va,vb=0;int nv,ni;")
rep("GenBuffers(1,&vb);BindBuffer(GL_ARRAY_BUFFER,vb);BufferData(GL_ARRAY_BUFFER,data.size()*2,data.data(),GL_STATIC_DRAW);",
    "GenBuffers(1,&vb);BindBuffer(GL_ARRAY_BUFFER,vb);BufferData(GL_ARRAY_BUFFER,data.size()*2,data.data(),GL_STATIC_DRAW);d.vb=vb;", 3)
rep("VertexAttribDivisor(9,1);", "VertexAttribDivisor(9,1);EnableVertexAttribArray(13);VertexAttribPointer(13,2,GL_FLOAT,false,sizeof(Inst),(void*)76);VertexAttribDivisor(13,1);", 5)

# vertex shader: mix with the next frame; flat hit value
rep("uniform int skinBase,skinNV;uniform sampler2D skinUV;flat out float texS;out vec2 suv;",
    "uniform int skinBase,skinNV;uniform sampler2D skinUV;flat out float texS;out vec2 suv;\nlayout(location=11)in vec3 pos2;layout(location=12)in vec3 nor2;layout(location=13)in vec2 anim;flat out float hitF;")
rep(" vec3 w=o+mat3(a,b,c)*pos;w.z+=", " vec3 P=anim.x>0.?mix(pos,pos2,anim.x):pos;hitF=anim.y;\n vec3 w=o+mat3(a,b,c)*P;w.z+=")
rep("mat3(normalize(a),normalize(b),normalize(c))*nor)", "mat3(normalize(a),normalize(b),normalize(c))*(anim.x>0.?mix(nor,nor2,anim.x):nor))")
rep("uniform sampler2DArray skinTex;uniform vec4 clk;", "uniform sampler2DArray skinTex;uniform vec4 clk;flat in float hitF;")
rep("albedo=setLight(albedo,world,false);frag=vec4(albedo,k);", "albedo=setLight(albedo,world,false);if(hitF>0.)albedo=mix(albedo,vec3(1.7,1.66,1.6),hitF);frag=vec4(albedo,k);")

# frame selection keeps the fraction; next frame inside each clip
rep("int bodyFrame(const Guest& g){", r"""// Clips in people.dat: loops and one-shots. Drawing blends frame i with nextFrame(i) by animFrac.
int nextFrame(int i){
 static const int loops[][2]={{0,60},{60,90},{90,118},{118,138},{168,200},{236,272},{272,288},{288,318}},once[][2]={{200,236},{318,348},{348,376},{376,412}};
 for(auto& r:loops)if(i>=r[0]&&i<r[1])return r[0]+(i-r[0]+1)%(r[1]-r[0]);
 for(auto& r:once)if(i>=r[0]&&i<r[1])return min(i+1,r[1]-1);
 return i;}
int cyc(int start,int n,float t){float f=fmodf(t,float(n));if(f<0)f+=n;animFrac=f-floorf(f);return start+int(f)%n;}
int lin(int start,int n,float x){x=clamp(x,0.f,float(n-1));animFrac=x-floorf(x);return start+int(x);}
int bodyFrame(const Guest& g){
 animFrac=0;""")
rep(""" if(g.undead==1){int f=int(sat((g.ut-.9f)/2.6f)*35);if(twitch(g)>.6f)f=max(0,f-5);return STANDF+f;}
 if(g.undead==2){float t=clockT-(twitch(g)>.55f?.18f:0.f);return 60+int(fmodf(t*24+abs(g.seed)*4,30.f));}""",
    """ if(g.undead==1)return lin(STANDF,36,sat((g.ut-.9f)/2.6f)*35);
 if(g.undead==2)return cyc(60,30,clockT*24+abs(g.seed)*4);""")
rep(" if(g.roll>0)return 200+clamp(int((1-g.roll/.78f)*36),0,35);", " if(g.roll>0)return lin(200,36,(1-g.roll/.78f)*36);")
rep(" if(el<1.f)return f0+min(n0-1,int(el*n0));if(el<1.4f)return f0+n0-1;return STANDF+min(35,int((el-1.4f)/1.2f*36));}",
    " if(el<1.f)return lin(f0,n0,el*n0);if(el<1.4f)return f0+n0-1;return lin(STANDF,36,(el-1.4f)/1.2f*36);}")
rep(" if(g.mount>0)return CLIMBF+int(fmodf(clockT*1.3f+abs(g.seed),1.f)*36)%36;", " if(g.mount>0)return cyc(CLIMBF,36,(clockT*1.3f+abs(g.seed))*36);")
rep(" if(g.crouched&&g.climb<=.97f)return CRAWLF+int(fmodf(g.phase+abs(g.seed)*.31f,1.f)*30)%30;", " if(g.crouched&&g.climb<=.97f)return cyc(CRAWLF,30,(g.phase+abs(g.seed)*.31f)*30);")
rep(" if(g.climb>.97f)return CLIMBF+int(fmodf(g.phase+abs(g.seed)*.31f,1.f)*36)%36;", " if(g.climb>.97f)return cyc(CLIMBF,36,(g.phase+abs(g.seed)*.31f)*36);")
rep(" if(g.climb<-.74f)return SLIDEF+int(fmodf(clockT*14+abs(g.seed)*5,16.f));", " if(g.climb<-.74f)return cyc(SLIDEF,16,clockT*14+abs(g.seed)*5);")
rep(" return start+int(fmodf(g.phase+abs(g.seed)*.31f,1.f)*n)%n;}", " return cyc(start,n,(g.phase+abs(g.seed)*.31f)*n);}")
rep(" return starts[motion]+int(fmodf(clockT*(motion?30:24)+abs(seed)*4,counts[motion]));}", " return cyc(starts[motion],counts[motion],clockT*(motion?30:24)+abs(seed)*4);}")

# person(): store blend and hit on the instance
rep(" Inst item={p,u*(w*.0001f),v*(-w*.0001f),axis*(h*.0001f),rgb(cloth),p.z>.01f?100.f:0.f};item.fit.z=blood?mark:0.f;",
    " Inst item={p,u*(w*.0001f),v*(-w*.0001f),axis*(h*.0001f),rgb(cloth),p.z>.01f?100.f:0.f};item.fit.z=blood?mark:0.f;\n item.blend=!dj&&nextFrame(frame)!=frame?animFrac:0.f;item.hit=instHit;animFrac=0;")
rep(" mesh.poses[138].push_back({{fade,0,0},X,{float(sex),1,0},Z,rgb(cloth),-1000.f-row,{0,0,blood?sk.paint:0.f}});",
    " mesh.poses[138].push_back({{fade,0,0},X,{float(sex),1,0},Z,rgb(cloth),-1000.f-row,{0,0,blood?sk.paint:0.f},0.f,instHit});")

# peoplePass: draw each frame together with its next frame
rep(" DrawElementsInstancedBaseVertex(GL_TRIANGLES,d.ni,GL_UNSIGNED_SHORT,0,v.size(),i*d.nv);\n }",
    """ int nx=nextFrame(i);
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
 }""")

# hit flash: stamp the time of the hit, carried into the falling body and the ragdoll
rep("int tripKind=0;float air=0,airV=0,ut=0;int undead=0,door=-1;};", "int tripKind=0;float air=0,airV=0,ut=0;int undead=0,door=-1;float hitAt=-9;};")
rep("struct Moving {bool edgeFall=false;", "struct Moving {float hitAt=-9;bool edgeFall=false;")
rep(" auto& e=guests[j];V p=e.p;bool dead=(e.life-=damage)<=0;", " auto& e=guests[j];e.hitAt=clockT;V p=e.p;bool dead=(e.life-=damage)<=0;")
rep(" Moving b;b.impulse=push;b.reaction=style;", " Moving b;b.hitAt=g.hitAt;b.impulse=push;b.reaction=style;")
rep("float twitch(const Guest& g){", "float hitGlow(float at){float t=clockT-at;return t<0||t>.17f?0.f:t<.05f?1.f:1-(t-.05f)/.12f;}\nfloat twitch(const Guest& g){")
rep(" for(auto& b:active)if(visible(b.s.x[0]))drawRig(b.s,b.look);", " for(auto& b:active)if(visible(b.s.x[0])){instHit=hitGlow(b.hitAt);drawRig(b.s,b.look);instHit=0;}")
rep(" for(auto& b:falls)if(visible(b.g.p))person(b.g.p,", " for(auto& b:falls)if(visible(b.g.p)&&((instHit=hitGlow(b.g.hitAt)),true))person(b.g.p,")
rep(""" if(g.undead==3){rigMesh(hangPose(g),g.type,looks[g.type]);""", """ instHit=hitGlow(g.hitAt);
 if(g.undead==3){rigMesh(hangPose(g),g.type,looks[g.type]);instHit=0;""")
rep(" float s=sinf(clockT*((stage==FIGHT||stage==RIDGE)?12:6.91)+g.seed),jerk=g.undead&&twitch(g)>.7f?(twitch(g)-.85f)*1.8f:0.f;",
    " float s=sinf(clockT*((stage==FIGHT||stage==RIDGE)?12:6.91)+g.seed),jerk=0;\n if(g.undead){float k=g.undead==1?1.f:.45f;spot(g.p+Z*(standing(g)+.05f),1.15f,0x9fe8ff,.25f+.45f*k);}")
# after the guest is drawn
rep("g.angle+jerk,", "g.angle+jerk,", 1)
s = re.sub(r"(person\(g\.p\+Z\*\(standing\(g\)\+g\.air\+[^;]*;)", r"\1instHit=0;", s, count=1)

# risers keep their height: no following the pile relief while getting up or dancing
rep(" PROF(4);if(stage!=BENCH)for(int i=0;i<int(guests.size());i++){auto& e=guests[i];",
    " PROF(4);if(stage!=BENCH)for(int i=0;i<int(guests.size());i++){auto& e=guests[i];if(e.undead)continue;")
rep(" Guest g{};g.p={r.p.x,r.p.y,0};g.type=r.type;g.seed=r.seed;g.angle=r.yaw;g.life=r.type==0?3:1;g.undead=state;",
    " Guest g{};g.p={r.p.x,r.p.y,0};g.type=r.type;g.seed=r.seed;g.angle=r.yaw;g.life=r.type==0?3:1;g.undead=state;g.sole=ground(g.p);")

# ---------- hero: aim from the body centre, dead zone around it; no blue reveal behind others
rep(" V delta=target-hand;aim=atan2f(delta.y,delta.x);",
    " V delta=target-hand;{V dh=target-hero;dh.z=0;if(dh.len()>.9f)aim=atan2f(dh.y,dh.x);}")
rep(" if(mainView){\n glStencilFunc(GL_ALWAYS,1,1);glDepthMask(0);glDepthFunc(GL_GREATER);", " if(mainView&&false){\n glStencilFunc(GL_ALWAYS,1,1);glDepthMask(0);glDepthFunc(GL_GREATER);")

# ---------- settings: volumes, strobe, flash
rep("float portalFill[8]={};", "float volMusic=1,volShots=1,volFx=1,volZombie=1,strobeDark=.6f,flashGain=1;bool strobeOn=true;\nfloat portalFill[8]={};")
# volume category in cue()
rep(" int count=int(bank[k].size());if(count==0)return;\n if(gain>=.999f)memcpy(v.buf,bank[k].data(),2*count);else for(int i=0;i<count;i++)v.buf[i]=short(bank[k][i]*gain);",
    """ int count=int(bank[k].size());if(count==0)return;
 gain*=(k<=2||(k>=4&&k<=7)||(k>=34&&k<=36))?volShots:(k>=24&&k<=33)||(k>=16&&k<=19)?volZombie:volFx;
 if(gain<.001f)return;
 if(fabsf(gain-1)<.001f)memcpy(v.buf,bank[k].data(),2*count);else for(int i=0;i<count;i++)v.buf[i]=short(clamp(bank[k][i]*gain,-32767.f,32767.f));""")
# music volume on the MCI track
rep(" wstring c=L\"play set1 from \"+to_wstring(int(setT*1000));setAudio=mciSendStringW(c.c_str(),nullptr,0,nullptr)==0;}",
    " wstring c=L\"play set1 from \"+to_wstring(int(setT*1000));setAudio=mciSendStringW(c.c_str(),nullptr,0,nullptr)==0;\n wstring vc=L\"setaudio set1 volume to \"+to_wstring(int(clamp(volMusic,0.f,1.f)*1000));mciSendStringW(vc.c_str(),nullptr,0,nullptr);}")
# strobe switch and darkness, flash gain
rep(" auto strobe=[&](float a){return fmodf((t-a)*13,1.f)<.45f?.6f:0.f;};", " auto strobe=[&](float a){return strobeOn&&fmodf((t-a)*13,1.f)<.45f?.6f:0.f;};")
rep(" if(t>=SOUL+1.f&&t<SOUL+1.f+32*.4751f){float ph=fmodf((t-213.375f)/.4751f,1.f),k=expf(-ph*.4751f*22.f);dark=.6f*(1-k);",
    " if(strobeOn&&t>=SOUL+1.f&&t<SOUL+1.f+32*.4751f){float ph=fmodf((t-213.375f)/.4751f,1.f),k=expf(-ph*.4751f*22.f);dark=strobeDark*(1-k);")
rep("playView?muzzleI:0);}", "playView?muzzleI*flashGain:0);}")
rep(" for(auto& g:glows){float t=g.age/g.life;auto c=rgb(g.color);sprite(g.p,g.size*(.7f+.6f*t),0,0,0,1,1,c.x,c.y,c.z,g.amp*(1-t)*(1-t));}",
    " for(auto& g:glows){float t=g.age/g.life;auto c=rgb(g.color);sprite(g.p,g.size*(.7f+.6f*t),0,0,0,1,1,c.x,c.y,c.z,min(1.f,g.amp*flashGain)*(1-t)*(1-t));}")
rep("sprite(b.p,b.size*(b.flash?.8f+.5f*t:.55f),b.spin,(fr%5)*.2f,.8f,.2f,.2f,1,.92f,.75f,(1-t)*(b.flash?1.f:.8f));",
    "sprite(b.p,b.size*(b.flash?.8f+.5f*t:.55f),b.spin,(fr%5)*.2f,.8f,.2f,.2f,1,.92f,.75f,min(1.f,(1-t)*(b.flash?1.f:.8f)*flashGain));")
# menu rows
rep("settingsOpen?7:", "settingsOpen?14:")
rep("float rowStep(){return stage==MENU&&!slotsOpen&&!settingsOpen?38.f:60.f;}", "float rowStep(){return settingsOpen?40.f:stage==MENU&&!slotsOpen?38.f:60.f;}")
m = re.search(r'settingsOpen\?\(i==0\?L"ЯРКОСТЬ.*?wstring\(L"НАЗАД"\)\)', s)
if not m:
    sys.exit("settings label chain not found")
s = s[:m.start()] + "settingsOpen?settingRow(i)" + s[m.end():]
rep("void nudgeVideo(int row,int d){", r'''wstring settingRow(int i){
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
 case 12:return L"ВСПЫШКИ ВЫСТРЕЛОВ И ВЗРЫВОВ   <   "+pc(flashGain)+L"   >";
 default:return L"НАЗАД";}}
void nudgeVideo(int row,int d){
 auto step=[&](float& v,float lo,float hi,float st){v=clamp(roundf((v+st*d)/st)*st,lo,hi);};
 if(row==6){step(volMusic,0,1,.1f);if(setOpen){wstring vc=L"setaudio set1 volume to "+to_wstring(int(volMusic*1000));mciSendStringW(vc.c_str(),nullptr,0,nullptr);}}
 if(row==7)step(volShots,0,1.5f,.1f);if(row==8)step(volFx,0,1.5f,.1f);if(row==9)step(volZombie,0,1.5f,.1f);
 if(row==10)strobeOn=!strobeOn;if(row==11&&strobeOn)step(strobeDark,0,.9f,.1f);if(row==12)step(flashGain,0,2,.1f);''')
rep("if(settingsOpen){if(focus==6){settingsOpen=false;focus=3;}else nudgeVideo(focus,1);return;}", "if(settingsOpen){if(focus==13){settingsOpen=false;focus=3;}else nudgeVideo(focus,1);return;}")
rep("if(panel()&&settingsOpen&&focus<6&&(k==VK_LEFT||k==VK_RIGHT))", "if(panel()&&settingsOpen&&focus<13&&(k==VK_LEFT||k==VK_RIGHT))")
rep("focus=6;chooseMenu();if(settingsOpen)return 142;return 0;}", "focus=13;chooseMenu();if(settingsOpen)return 142;return 0;}")
# save / load
rep('fprintf(f,"aim %d %d\\n",aimMode,godMode?1:0);fclose(f);}',
    'fprintf(f,"aim %d %d\\n",aimMode,godMode?1:0);fprintf(f,"sound %.2f %.2f %.2f %.2f %d %.2f %.2f\\n",volMusic,volShots,volFx,volZombie,strobeOn?1:0,strobeDark,flashGain);fclose(f);}')
rep(" int am,gm;if(fscanf(f,\" aim %d %d\",&am,&gm)==2){aimMode=clamp(am,0,2);godMode=gm;}",
    """ int am,gm;if(fscanf(f," aim %d %d",&am,&gm)==2){aimMode=clamp(am,0,2);godMode=gm;}
 float a1,a2,a3,a4,a6,a7;int a5;if(fscanf(f," sound %f %f %f %f %d %f %f",&a1,&a2,&a3,&a4,&a5,&a6,&a7)==7){volMusic=clamp(a1,0.f,1.f);volShots=clamp(a2,0.f,1.5f);volFx=clamp(a3,0.f,1.5f);volZombie=clamp(a4,0.f,1.5f);strobeOn=a5;strobeDark=clamp(a6,0.f,.9f);flashGain=clamp(a7,0.f,2.f);}""")

# ---------- shovel as a plough: walking with it pushes the bodies ahead, 20% slower
rep("heroSpeed=move.len()*7.6f*altitude(h);", "heroSpeed=move.len()*7.6f*altitude(h)*(shovelOn&&runMode()?.8f:1.f);\n if(shovelOn&&runMode()&&move.len()>.1f)plough(move.unit());")
rep("int sealedPortals(){", r"""// Plough: bodies in front of the blade are carried along ahead of it, like the Kärcher.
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
int sealedPortals(){""")
s = s.replace('L"BUILD  0.43    /', 'L"BUILD  0.44    /')
open(P, "w", encoding="utf-8").write(s)
print("patched")
