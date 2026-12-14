"""0.50 part 2: riser glow as own brightness (not white), blood and body clean-up settings."""
import sys
P = r"D:\Python1\DiscoDust\source\club.cpp"
s = open(P, encoding="utf-8").read()


def rep(a, b):
    global s
    if s.count(a) != 1:
        sys.exit(f"{s.count(a)}x: " + a[:100])
    s = s.replace(a, b)


# glow: hit value >= 2 means "own light" (brighter body in its colours), below 1 is the white hit flash
rep("if(hitF>0.)albedo=mix(albedo,vec3(1.7,1.66,1.6),hitF);",
    "if(hitF>=2.){float g=hitF-2.;albedo=albedo*(1.+1.6*g)+vec3(.05,.09,.13)*g;}else if(hitF>0.)albedo=mix(albedo,vec3(1.7,1.66,1.6),hitF);")
rep("instHit=max(hitGlow(g.hitAt),g.undead?(g.undead==1?.2f+.2f*sat(g.ut/3.5f):.22f)+.06f*sinf(clockT*5+g.seed):0.f);",
    "{float hf=hitGlow(g.hitAt);instHit=hf>0||!g.undead?hf:2.f+(g.undead==1?.45f+.35f*sat(g.ut/3.5f):.55f)+.12f*sinf(clockT*5+g.seed);}")

# settings: blood 3 s / forever, bodies 10 s / forever
rep("float roomEcho=.45f,", "bool bloodFade=false,bodyFade=false;float roomEcho=.45f,")
rep("const vector<int> secRows[]={{0,1,2},{13,6,7,8,9,14,15,16},{10,11,12},{3,4,5,17}};",
    "const vector<int> secRows[]={{0,1,2},{13,6,7,8,9,14,15,16},{10,11,12},{3,4,5,17,18,19}};")
rep(" case 17:return L\"СКОРОСТЬ МОНСТРОВ",
    " case 18:return L\"КРОВЬ   <   \"+wstring(bloodFade?L\"исчезает за 3 с\":L\"остаётся\")+L\"   >\";\n"
    " case 19:return L\"ТЕЛА   <   \"+wstring(bodyFade?L\"исчезают через 10 с вместе с кровью\":L\"остаются\")+L\"   >\";\n case 17:return L\"СКОРОСТЬ МОНСТРОВ")
rep("if(row==17)step(monsterSpeed,.2f,2.f,.1f);", "if(row==17)step(monsterSpeed,.2f,2.f,.1f);if(row==18)bloodFade=!bloodFade;if(row==19)bodyFade=!bodyFade;")
rep('roomEcho,weaponEcho,roomSizeV,monsterSpeed);fclose(f);}',
    'roomEcho,weaponEcho,roomSizeV,monsterSpeed);fprintf(f,"clean %d %d' + chr(92) + 'n",bloodFade?1:0,bodyFade?1:0);fclose(f);}')
rep("monsterSpeed=clamp(r4,.2f,2.f);}", "monsterSpeed=clamp(r4,.2f,2.f);}\n int c1,c2;if(fscanf(f,\" clean %d %d\",&c1,&c2)==2){bloodFade=c1;bodyFade=c2;}")

# blood life
rep("float twitch(const Guest& g){", "float bloodLife(){return bloodFade?3.f:bodyFade?10.f:1e9f;}\nfloat twitch(const Guest& g){", )
rep(" if(m.age>19||(cleanX<36", " if(m.age>min(bloodLife(),bloodFade||bodyFade?1e9f:19.f)||(cleanX<36")
rep("add(0,m.p,d*r*1.46f,cross(Z,d)*r*.54f,Z,m.color,-10.f-.84f*sat((19-m.age)*.45f));}",
    "add(0,m.p,d*r*1.46f,cross(Z,d)*r*.54f,Z,m.color,-10.f-.84f*sat(((bloodFade||bodyFade?bloodLife():19.f)-m.age)*(bloodFade?1.2f:.45f)));}")
rep(" for(auto& q:pools)q.age+=dt;",
    " for(auto& q:pools)q.age+=dt;\n if(bloodFade||bodyFade){float L=bloodLife();pools.erase(remove_if(pools.begin(),pools.end(),[&](const Pool& q){return q.age>L;}),pools.end());}")
rep(" for(auto& q:pools)if(visible(q.p,2)){float r=q.size*sqrtf(sat(q.age/2.2f));if(r<.02f)continue;",
    " for(auto& q:pools)if(visible(q.p,2)){float r=q.size*sqrtf(sat(q.age/2.2f));if(bloodFade||bodyFade)r*=sat((bloodLife()-q.age)/(bloodFade?1.f:2.f));if(r<.02f)continue;")

# bodies: lying corpses and gore pieces go after 10 s
rep("struct GoreBit{V p,ax,ay,az;int model;V tint;};", "struct GoreBit{V p,ax,ay,az;int model;V tint;float at=clockT;};")
rep("int sealedPortals(){", r"""// 0.50: "bodies vanish after 10 s" setting. Corpses older than 10 s leave the piles, gore pieces too.
void fadeBodies(){
 static float next=0;if(!bodyFade||clockT<next)return;next=clockT+.25f;
 for(int k=0;k<int(terrain.size());k++){auto& c=terrain[k];bool ch=false;
 for(int r=int(c.frozen.size())-1;r>=0;r--)if(clockT-c.frozen[r].settledAt>10){c.frozen.erase(c.frozen.begin()+r);if(c.layers>0){if(--c.layers)buried--;}ch=true;}
 if(ch){c.h=stage==RIDGE?0.f:layerHeight(c.layers);if(stage==RIDGE)for(auto& q:c.frozen)c.h=max(c.h,q.rig.hi.z);
 if(!c.frozen.empty()){auto& b=c.frozen.back();c.top.g={b.p,{},b.type,b.seed,b.yaw,1};}invalidate(k);}}
 gore.erase(remove_if(gore.begin(),gore.end(),[](const GoreBit& g){return clockT-g.at>10;}),gore.end());}
int sealedPortals(){""")
rep(" gearTick(dt);goreTick(dt);", " gearTick(dt);goreTick(dt);fadeBodies();")

# test for the clean-up settings
rep(' if(testing&&strstr(args,"--testmixer")){', r''' if(testing&&strstr(args,"--testclean")){
 beginMode(FIGHT);crowdStop=true;guests.clear();bloodFade=true;bodyFade=true;
 for(int i=0;i<20;i++){Body b;b.g={V{rnd(-4,4),rnd(-4,4),0},{},int(rng()%10),rnd(0,6.28f),rnd(0,6.28f),1};land(b);}
 stains.push_back({V{1,1,0},0,.5f,0,0x5c0b1c});pools.push_back({V{1,1,0},0,1,1});
 int before=0;for(auto& c:terrain)before+=int(c.frozen.size());
 for(int i=0;i<480;i++)step(1.f/120);if(!stains.empty()||!pools.empty())return 250;
 int mid=0;for(auto& c:terrain)mid+=int(c.frozen.size());if(mid<before||before==0)return 251;
 for(int i=0;i<1200;i++)step(1.f/120);int after=0;for(auto& c:terrain)after+=int(c.frozen.size());
 log<<"clean bodies "<<before<<" -> "<<mid<<" -> "<<after<<endl;bloodFade=bodyFade=false;return after==0?0:252;}
 if(testing&&strstr(args,"--testmixer")){''')
open(P, "w", encoding="utf-8").write(s)
print("patched")
