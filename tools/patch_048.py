"""0.48: lobby. The main menu shows the hero with his gun in the middle of the club (front camera),
menu cards on the left, weapon and set cards on the right, tabs on top."""
import sys
P = r"D:\Python1\DiscoDust\source\club.cpp"
s = open(P, encoding="utf-8").read()


def rep(a, b):
    global s
    if s.count(a) != 1:
        sys.exit(f"{s.count(a)}x: " + a[:100])
    s = s.replace(a, b)


# camera: front view of the hero, slightly from below, hero a bit right of centre
rep(" if(!lab)decor();\n updateSurface();",
    """ if(stage==MENU&&!lab&&!showroom){
 // 0.48 lobby: the hero faces the camera; a slow sway keeps the shot alive.
 float sway=.12f*sinf(clockT*.35f);V f=dir(aim+sway),r={-f.y,f.x,0};
 V eye=hero+f*3.6f-r*.55f+Z*(foot+1.25f),at=hero-r*.55f+Z*(foot+1.08f);
 V look=(at-eye).unit();fpsView=true;invDist=0;
 buildView(eye,look,38.f,float(width)/height);V h=localXY(hero);cam={h.x,h.y};cw=ch=30;}
 if(!lab)decor();
 updateSurface();""")

# hero idles to the beat in the lobby; keep the gun the player had, AK by default
rep(" if(!lab&&!(fpsView&&camMode==2))person(hero+Z*foot,aim,10,",
    " if(!lab&&!(fpsView&&camMode==2))person(hero+Z*foot,aim,10,")

# right-hand service HUD hidden in the lobby
rep(" if(!showroom){rect(w-347,151,328,67,ink,.85);", " if(!showroom&&stage!=MENU){rect(w-347,151,328,67,ink,.85);")

# lobby layout
rep(" rect(0,0,w,h,0x04030d,.21);rect(0,0,556,h,0x080611,.91);rect(49,62,53,5,pink);",
    """ if(stage==MENU&&!slotsOpen&&!settingsOpen){
 // Lobby: soft left fade instead of a solid panel, tabs on top, cards on the right.
 for(int i=0;i<14;i++)rect(i*40.f,0,40,h,0x05040c,.86f*(1-i/14.f));
 rect(0,0,w,64,0x05040c,.78f);rect(0,63,w,1,0x3a3157);
 const wchar_t* tabs[]={L"ИГРАТЬ",L"ОРУЖИЕ",L"ГЕРОЙ",L"ГАЛЕРЕЯ",L"НАСТРОЙКИ"};float tx=w*.5f-300;
 for(int i=0;i<5;i++){float tw=i==0?96.f:i==4?130.f:i==3?110.f:96.f;if(i==0)rect(tx-10,18,tw,30,cyan);txt(tx,40,tabs[i],i==0?ink:ivory,3);tx+=tw+18;}
 txt(w-250,40,L"DJ   /   THE BOSS",gold,3);
 float x0=w-420,y0=96;
 rect(x0,y0,380,198,ink,.82f);rect(x0,y0,380,3,pink);
 txt(x0+18,y0+34,L"ОРУЖИЕ",gold,3);txt(x0+18,y0+74,wstring(kits[gun].name),ivory,1);
 txt(x0+18,y0+104,L"1–6 сменить    Q лопата",cyan,3);
 auto bar=[&](float y,const wchar_t* l,float v){txt(x0+18,y,l,ivory,3);rect(x0+150,y-10,200,8,0x2d2a49);rect(x0+150,y-10,200*sat(v),8,kits[gun].color);};
 bar(y0+138,L"Темп",sat(.12f/kits[gun].delay));bar(y0+160,L"Дальность",sat(kits[gun].speed*kits[gun].life/90));bar(y0+182,L"Мощь",sat(kits[gun].size/.24f));
 float y1=h-250;rect(x0,y1,380,170,ink,.82f);rect(x0,y1,380,3,cyan);
 txt(x0+18,y1+34,L"СЕТ ДНЯ",gold,3);txt(x0+18,y1+70,L"BERLIN   /   5:04",ivory,1);
 txt(x0+18,y1+100,L"Дроп на 0:30. В 2:02 все падают.",ivory,3);
 txt(x0+18,y1+124,L"Закрой 8 порталов трупами лопатой.",ivory,3);
 txt(x0+18,y1+148,L"02   НАЧАТЬ СЕТ   /   Enter",cyan,3);
 rect(49,62+44,53,5,pink);
 }else{rect(0,0,w,h,0x04030d,.21);rect(0,0,556,h,0x080611,.91);rect(49,62,53,5,pink);}""")
rep(' txt(w-332,315,L"Y    Галерея",gold,1);txt(w-332,348,L"I    Покрытие пола",cyan);\n', "")
s = s.replace('L"BUILD  0.47    /', 'L"BUILD  0.48    /')

# lobby test
rep(""" beginMode(CLUB);for(int i=0;i<30;i++)step(1.f/120);render();snap("lobby0.bmp");beginMode(FIGHT);guests.clear();
 camMode=3;lookYaw=aim+pi;lookPitch=-.05f;chaseDist=3.4f;for(int i=0;i<30;i++)step(1.f/120);render();hud();snap("lobby1.bmp");camMode=0;return 0;}""",
    """ beginMode(MENU);gun=1;for(int i=0;i<60;i++)step(1.f/120);render();hud();snap("lobby0.bmp");
 gun=3;render();hud();snap("lobby1.bmp");focus=4;chooseMenu();render();hud();snap("lobby2.bmp");return 0;}""")
open(P, "w", encoding="utf-8").write(s)
print("patched")
