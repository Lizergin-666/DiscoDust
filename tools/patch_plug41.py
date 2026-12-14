"""0.41: shovel and portal plug per docs/STORY.md 'Решения по лопате и пробке' (points 1-7)."""
import sys
P = r"D:\Python1\DiscoDust\source\club.cpp"
s = open(P, encoding="utf-8").read()


def rep(old, new, count=1):
    global s
    n = s.count(old)
    if n != count:
        sys.exit(f"expected {count}x, found {n}: {old[:90]!r}")
    s = s.replace(old, new)


# guest remembers the portal it crawls out of
rep("float air=0,airV=0,ut=0;int undead=0;};", "float air=0,airV=0,ut=0;int undead=0,door=-1;};")
rep("float portalFill[8]={};bool shovelOn=false;float scoopT=-1;int scoopTotal=0;",
    "float portalFill[8]={};bool shovelOn=false;float scoopT=-1,equipT=0;int scoopTotal=0;")

# 6: exit rate x (1 - fill); from 70% they only crawl; 100% none
rep("if(!inside){door=rng()%8;if(stage!=RIDGE){for(int k=0;k<10&&portalFill[door]>=1;k++)door=rng()%8;if(portalFill[door]>=1&&rnd()>.12f)return;}",
    "if(!inside){door=rng()%8;if(stage!=RIDGE){for(int k=0;k<10&&rnd()<portalFill[door];k++)door=rng()%8;if(rnd()<portalFill[door])return;}")
rep(" if(door>=0&&stage!=RIDGE&&portalFill[door]>.45f)guests.back().ut=3.5f*portalFill[door];",
    """ if(door>=0&&stage!=RIDGE&&portalFill[door]>.3f){auto& g=guests.back();g.door=door;g.ut=portalFill[door]>=.7f?10.f:3.5f*portalFill[door];
 if(portalFill[door]>=.7f)for(auto& o:guests)if(&o!=&g&&o.door==door&&o.ut>0){g.ut+=o.ut;}}""")

# 5: mass of bodies in a 3 m circle at the mouth, 60 = full
rep("""// Bodies across each portal mouth: twelve per cell on average seal it.
void updatePortals(){
 for(int i=0;i<8;i++){const V& q=portalAt[i];V n=q.x>0?V{-1,0,0}:q.x<0?V{1,0,0}:V{0,-1,0},l=cross(Z,n);float sum=0;
 for(float d:{1.f,2.f})for(float s:{-1.4f,0.f,1.4f})sum+=terrain[cell(q+n*d+l*s)].layers;
 portalFill[i]=sat(sum/6/12.f);}}""",
    """// Plug: mass of bodies in a 3 m circle at each portal mouth; 60 bodies fill it.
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
 V out=(V{0,0,0}-m);out.z=0;out=out.unit();Guest g{};g.p={r.p.x,r.p.y,.2f};g.type=r.type;g.seed=r.seed;g.angle=rnd(0,6.28f);toss(g,out*3.f,2.f);}""")

# 1 + 4: sector 100 degrees, radius 1.6 m, up to 5 bodies thrown 3 m in ~0.4 s; live ones shoved 1.5 m and stunned 0.5 s
rep(" if(f<.15f||f>2.1f||s>1.05f)continue;", " float dd=sqrtf(f*f+s*s);if(dd>1.6f||f<dd*cosf(50*pi/180))continue;")
rep(" toss(g,u*rnd(5.6f,7.f)+l*rnd(-1.1f,1.1f),rnd(3.6f,4.6f));}\n scoopTotal+=taken;return taken;}",
    """ toss(g,u*rnd(6.6f,7.6f)+l*rnd(-.8f,.8f),rnd(2.f,2.6f));}
 for(auto& e:guests){if(e.undead||e.air>0)continue;V d=e.p-hero;d.z=0;float f=dot3(d,u),dd=d.len();
 if(dd<=1.6f&&f>=dd*cosf(50*pi/180)){V p=e.p+u*1.5f;p.x=clamp(p.x,-35.f,35.f);p.y=clamp(p.y,-25.f,26.f);e.p=p;e.ut=max(e.ut,.5f);}}
 scoopTotal+=taken;return taken;}""")

# crawling speed ~0.3 m/s inside the plug, stun nearly stops; leaving the plug breaks it a little
rep(" if(e.ut>0&&!e.undead){e.ut-=dt;e.v=e.v*.16f;}",
    " if(e.ut>0&&!e.undead){e.ut-=dt;e.v=e.v*(e.door>=0?.1f:.05f);if(e.ut<=0&&e.door>=0){breakOut(e.door);e.door=-1;}}")

# 2 + 3: swing 0.6 s, toss at 0.25; Q takes/puts away the shovel in 0.2 s; FX moves to F9
rep("if(scoopT<0&&held){scoopT=0;cue(45,.7f);}\n if(scoopT>=0){scoopT+=dt;if(was<.28f&&scoopT>=.28f&&scoop())cue(47,.8f);if(scoopT>.65f)scoopT=-1;}}",
    "equipT-=dt;if(scoopT<0&&held&&equipT<=0){scoopT=0;cue(45,.7f);}\n if(scoopT>=0){scoopT+=dt;if(was<.25f&&scoopT>=.25f&&scoop())cue(47,.8f);if(scoopT>.6f)scoopT=-1;}}")
rep(" if(k=='7'&&runMode()){shovelOn=!shovelOn;scoopT=-1;return;}",
    " if((k=='Q'||k=='7')&&runMode()){shovelOn=!shovelOn;scoopT=-1;equipT=.2f;return;}")
rep(" if(k=='Q'&&stage!=BENCH)fx=!fx;", " if(k==VK_F9&&stage!=BENCH)fx=!fx;")
rep("Q   Эффекты", "F9   Эффекты")
# shovel animation timings follow the 0.6 s swing
rep("float reach=1.15f+(t<.28f?.3f*t/.28f:.3f*(1-sat((t-.28f)/.37f))),lift=t<.28f?-.05f*t/.28f:1.25f*sinf(pi*sat((t-.28f)/.37f));",
    "float reach=1.15f+(t<.25f?.3f*t/.25f:.3f*(1-sat((t-.25f)/.35f))),lift=t<.25f?-.05f*t/.25f:1.25f*sinf(pi*sat((t-.25f)/.35f));")
rep("float bp=t<.28f?-.12f:.9f*sinf(pi*sat((t-.28f)/.37f));", "float bp=t<.25f?-.12f:.9f*sinf(pi*sat((t-.25f)/.35f));")
rep("wstring(L\"Лопата   /   ЛКМ копнуть\")", "wstring(L\"Лопата   /   ЛКМ копнуть   Q убрать\")")

# test follows the new rules
rep("action('7');if(!shovelOn)return 401;", "action('Q');if(!shovelOn)return 401;for(int i=0;i<15;i++)step(1/60.f);")
rep("int after=bodiesIn(-20.f,-17.7f),thrown=bodiesIn(-17.69f,-12.f);", "int after=bodiesIn(-20.f,-17.7f),thrown=bodiesIn(-17.69f,-14.f);")
rep("for(int i=0;i<170;i++){Body b;b.g.p={-33.5f+rnd(0,1.4f),rnd(-1.9f,1.9f),0};", "for(int i=0;i<75;i++){Body b;b.g.p={-33.f+rnd(0,2.f),rnd(-1.6f,1.6f),0};")
rep("if(from>40||slow<from)return 404;", "if(from>0)return 404;\n for(int i=0;i<20;i++){V m=portalMouth(1);int k=cell(m+V{rnd(-2.5f,2.5f),rnd(-2.5f,2.5f),0});if(!terrain[k].frozen.empty()){terrain[k].frozen.pop_back();terrain[k].layers--;}}\n updatePortals();log<<\"plug after digging \"<<portalFill[1]<<endl;if(portalFill[1]>=1||portalFill[1]<.5f)return 405;")
open(P, "w", encoding="utf-8").write(s)
print("patched")
