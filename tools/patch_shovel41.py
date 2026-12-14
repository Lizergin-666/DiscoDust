"""0.41: snow shovel that throws corpses forward; portals get sealed by piles."""
import sys
P = r"D:\Python1\DiscoDust\source\club.cpp"
s = open(P, encoding="utf-8").read()


def rep(old, new, count=1):
    global s
    n = s.count(old)
    if n != count:
        sys.exit(f"expected {count}x, found {n}: {old[:90]!r}")
    s = s.replace(old, new)


# portal fill must be known by addGuest: globals before it
rep("const V portalAt[8]={", "float portalFill[8]={};bool shovelOn=false;float scoopT=-1;int scoopTotal=0;\nconst V portalAt[8]={")

# sealed portals: pick an open one; one that is sealed lets a monster through only rarely, and slowly
rep(""" else{const V& q=portalAt[rng()%8];p=q+V{q.x>0?-1.2f:q.x<0?1.2f:rnd(-1.5,1.5),q.y>20?-1.2f:rnd(-1.4,1.4),0};}""",
    """ int door=-1;
 if(!inside){door=rng()%8;if(stage!=RIDGE){for(int k=0;k<10&&portalFill[door]>=1;k++)door=rng()%8;if(portalFill[door]>=1&&rnd()>.12f)return;}
 const V& q=portalAt[door];p=q+V{q.x>0?-1.2f:q.x<0?1.2f:rnd(-1.5,1.5),q.y>20?-1.2f:rnd(-1.4,1.4),0};}""")
rep(" guests.push_back({p,{},look,rnd(0,6.28),rnd(0,6.28),look==0?3:1});\n}\n",
    """ guests.push_back({p,{},look,rnd(0,6.28),rnd(0,6.28),look==0?3:1});
 if(door>=0&&stage!=RIDGE&&portalFill[door]>.45f)guests.back().ut=3.5f*portalFill[door];
}
// Pile height across each portal mouth: 1.1 m on average seals it.
void updatePortals(){
 for(int i=0;i<8;i++){const V& q=portalAt[i];V n=q.x>0?V{-1,0,0}:q.x<0?V{1,0,0}:V{0,-1,0},l=cross(Z,n);float sum=0;
 for(float d:{1.f,2.f})for(float s:{-1.4f,0.f,1.4f})sum+=ground(q+n*d+l*s);
 portalFill[i]=sat(sum/6/1.1f);}}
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
 if(f<.15f||f>2.1f||s>1.05f)continue;if(c.frozen[r].rig.hi.z>bz){bz=c.frozen[r].rig.hi.z;bk=j*NX+i;bi=r;}}}
 if(bk<0)break;
 auto& c=terrain[bk];RestPose r=c.frozen[bi];c.frozen.erase(c.frozen.begin()+bi);if(--c.layers)buried--;
 c.h=0;for(auto& q:c.frozen)if(q.rig.hi.z>c.h){c.h=q.rig.hi.z;c.top.g={q.p,{},q.type,q.seed,q.yaw,1};}
 invalidate(bk);
 Guest g{};g.p={r.p.x,r.p.y,max(.1f,r.rig.lo.z)};g.type=r.type;g.seed=r.seed;g.angle=aim+rnd(-.5f,.5f);g.paint=r.rig.paint;
 toss(g,u*rnd(5.6f,7.f)+l*rnd(-1.1f,1.1f),rnd(3.6f,4.6f));}
 scoopTotal+=taken;return taken;}
""")

# knock shares its flying body with the shovel
rep(""" if(falls.size()>=32){land(falls.front());falls.erase(falls.begin());}
 Body b;b.g=g;b.g.p.z=standing(g);b.style=style;""",
    """ if(falls.size()>=32){land(falls.front());falls.erase(falls.begin());}
 Body b;b.g=g;b.g.p.z=standing(g);b.style=style;""")
rep("// 0.38: portals the crowd runs out of", """void toss(Guest g,V push,float up){
 if(falls.size()>=48){land(falls.front());falls.erase(falls.begin());}
 Body b;b.g=g;b.style=2;b.v=push+Z*up;b.spin=rnd(-3,3);falls.push_back(b);}
// 0.38: portals the crowd runs out of""")

# slowed while digging out of a sealed portal
rep("""e.v=d.unit()*((e.type==0?2.15f:3.1f+.19f*e.type)*min(1.27f,1+age*.002f)*(akMode()?1.5f:1.f));""",
    """e.v=d.unit()*((e.type==0?2.15f:3.1f+.19f*e.type)*min(1.27f,1+age*.002f)*(akMode()?1.5f:1.f));
 if(e.ut>0&&!e.undead){e.ut-=dt;e.v=e.v*.16f;}""")

# trigger: the shovel replaces shooting
rep("""if((held||(autoFire&&(fpsView?aimLock:best<(stage==RIDGE?8.4f:26.f))))&&fireCD<=0&&stage!=BENCH){""",
    """if(shovelOn&&runMode()){float was=scoopT;if(scoopT<0&&held){scoopT=0;cue(45,.7f);}
 if(scoopT>=0){scoopT+=dt;if(was<.28f&&scoopT>=.28f&&scoop())cue(47,.8f);if(scoopT>.65f)scoopT=-1;}}
 if(!shovelOn&&(held||(autoFire&&(fpsView?aimLock:best<(stage==RIDGE?8.4f:26.f))))&&fireCD<=0&&stage!=BENCH){""")
rep(" PROF(0);if(runMode()||stage==CLUB)updateSurface();PROF(1);",
    " PROF(0);if(runMode()||stage==CLUB)updateSurface();if(runMode())updatePortals();PROF(1);")

# drawing the shovel in the hands: orange snow blade, wooden handle; scoop then lift-and-throw
rep("if(weaponModels&&!weaponParts[gun].empty()){\n float L=weaponLen[gun];",
    """if(shovelOn&&runMode()){V w=cross(Z,u).unit(),fu=V{u.x,u.y,0}.unit();float t=scoopT<0?0.f:scoopT;
 float reach=1.15f+(t<.28f?.3f*t/.28f:.3f*(1-sat((t-.28f)/.37f))),lift=t<.28f?-.05f*t/.28f:1.25f*sinf(pi*sat((t-.28f)/.37f));
 V B=V{hero.x,hero.y,foot}+fu*reach+Z*(.1f+lift);float bp=t<.28f?-.12f:.9f*sinf(pi*sat((t-.28f)/.37f));
 V a=(fu*cosf(bp)+Z*sinf(bp)),c=(Z*cosf(bp)-fu*sinf(bp));
 rod(hand,B-a*.2f+c*.05f,.024f,0x5a3f2a,0);
 add(1,B,a*.24f,w*.34f,c*.018f,0xff7a1a,0);add(1,B-a*.23f+c*.06f,a*.02f,w*.34f,c*.07f,0xd85c0e,0);}
 else if(weaponModels&&!weaponParts[gun].empty()){
 float L=weaponLen[gun];""")

# portals: glow dims as the pile grows; a green light at the mouth once sealed
rep("""spot(q+Z*1.6f+V{q.x>0?-.8f:q.x<0?.8f:0,q.y>20?-.8f:0,0},2.6f,i%2?0x5cff3a:0xa040ff,.6f+.5f*pulse);}}""",
    """float fill=runMode()&&stage!=RIDGE?portalFill[i]:0.f;
 spot(q+Z*1.6f+V{q.x>0?-.8f:q.x<0?.8f:0,q.y>20?-.8f:0,0},2.6f,i%2?0x5cff3a:0xa040ff,(.6f+.5f*pulse)*(1-.85f*fill));
 if(fill>.05f)spot(q+V{q.x>0?-2.2f:q.x<0?2.2f:0,q.y>20?-2.2f:0,0}+Z*(ground(q)+.1f),1.5f,fill>=1?0x46ff8c:0xff4060,.2f+.35f*fill);}}""")

# keys
rep(" if(k>='1'&&k<='6'){selectKit(k-'1');return;}", " if(k>='1'&&k<='6'){shovelOn=false;selectKit(k-'1');return;}\n if(k=='7'&&runMode()){shovelOn=!shovelOn;scoopT=-1;return;}")
rep("void reset(Stage s){setOn=false;", "void reset(Stage s){setOn=false;shovelOn=false;scoopT=-1;scoopTotal=0;for(float& f:portalFill)f=0;")

# HUD: tool name and sealed portals
rep("wstring(kits[gun].name)+(autoFire?L\"   /   Авто\":L\"   /   Ручной\")",
    "(shovelOn?wstring(L\"Лопата   /   ЛКМ копнуть\"):wstring(kits[gun].name)+(autoFire?L\"   /   Авто\":L\"   /   Ручной\"))")
rep("txt(w*.5f-152,64,ph,ivory,3);}", "txt(w*.5f-152,64,wstring(ph)+L\"   /   порталы \"+n(sealedPortals())+L\"/8\",ivory,3);}")

# test
rep(' if(testing&&strstr(args,"--testgallery")){', r''' if(testing&&strstr(args,"--testshovel")){
 beginMode(FIGHT);guests.clear();crowdStop=true;spawnCD=1e9;hero={-20,0,0};aim=pi;foot=0;
 for(int i=0;i<14;i++){Body b;b.g.p={-21.2f-rnd(0,.7f),rnd(-.6f,.6f),0};b.g.type=i%10;b.g.seed=i;land(b);}
 action('7');if(!shovelOn)return 401;
 auto near=[&](float x0,float x1){int n=0;for(auto& c:terrain)for(auto& r:c.frozen)if(r.p.x>=x0&&r.p.x<=x1&&fabsf(r.p.y)<2)n++;return n;};
 int before=near(-22.3f,-20.f);held=true;
 for(int i=0;i<20;i++)step(1/60.f);held=false;render();hud();snap("shovel_lift.bmp");
 for(int i=0;i<120;i++)step(1/60.f);
 int after=near(-22.3f,-20.f),thrown=near(-28.f,-22.31f);
 log<<"shovel before "<<before<<" after "<<after<<" thrown "<<thrown<<" total "<<scoopTotal<<endl;
 if(scoopTotal<3||after>=before||thrown<3)return 402;
 render();hud();snap("shovel_after.bmp");
 for(int i=0;i<90;i++){Body b;b.g.p={-33.2f+rnd(0,1.6f),rnd(-2.f,2.f),0};b.g.type=i%10;b.g.seed=i;land(b);}
 updatePortals();log<<"portal fill";for(float f:portalFill)log<<" "<<f;log<<" sealed "<<sealedPortals()<<endl;
 if(portalFill[1]<1)return 403;
 int from=0,slow=0;for(int i=0;i<800;i++){addGuest();}
 for(auto& g:guests)if(g.p.x<-31&&fabsf(g.p.y)<3){from++;slow+=g.ut>0;}
 log<<"spawned "<<guests.size()<<" via sealed portal "<<from<<" slowed "<<slow<<endl;
 if(from>40||slow<from)return 404;
 guests.clear();hero={-27,0,0};render();hud();snap("portal_sealed.bmp");
 return 0;}
 if(testing&&strstr(args,"--testgallery")){''')
open(P, "w", encoding="utf-8").write(s)
print("patched")
