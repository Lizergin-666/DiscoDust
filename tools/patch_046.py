"""0.46: listen from above the club ceiling (toggle in Settings / Sound)."""
import sys
P = r"D:\Python1\DiscoDust\source\club.cpp"
s = open(P, encoding="utf-8").read()
B = chr(92) * 2


def rep(a, b):
    global s
    if s.count(a) != 1:
        sys.exit("not once: " + a[:90])
    s = s.replace(a, b)


rep("float volMusic=1,", "bool ceilingSound=true;// 0.46: listen from above the club ceiling (audio/ceiling, set1_ceiling.mp3)\nfloat volMusic=1,")
rep('L"audio' + B + 'tracks' + B + 'set1.mp3";}',
    '(ceilingSound?L"audio' + B + 'tracks' + B + 'set1_ceiling.mp3":L"audio' + B + 'tracks' + B + 'set1.mp3");}')
rep(' for(int i=0;i<52;i++){auto f=_wfopen((base+L"audio/"+names[i]+L".wav").c_str(),L"rb");if(!f)continue;',
    ' for(int i=0;i<52;i++){bank[i].clear();FILE* f=ceilingSound?_wfopen((base+L"audio/ceiling/"+names[i]+L".wav").c_str(),L"rb"):nullptr;\n'
    ' if(!f)f=_wfopen((base+L"audio/"+names[i]+L".wav").c_str(),L"rb");if(!f)continue;')
rep("const vector<int> secRows[]={{0,1,2},{6,7,8,9},", "const vector<int> secRows[]={{0,1,2},{13,6,7,8,9},")
rep(' case 12:return L"ВСПЫШКИ',
    ' case 13:return L"СЛУШАТЬ     <   "+wstring(ceilingSound?L"над потолком клуба":L"в зале")+L"   >";\n case 12:return L"ВСПЫШКИ')
rep(" if(row==10)strobeOn=!strobeOn;",
    " if(row==13){ceilingSound=!ceilingSound;loadBank();if(setOpen){bool was=setAudio;mciSendStringW(L\"close set1\",nullptr,0,nullptr);setOpen=setAudio=false;if(was)setPlay();}}\n"
    " if(row==10)strobeOn=!strobeOn;")
rep('volMusic,volShots,volFx,volZombie,strobeOn?1:0,strobeDark,flashGain);fclose(f);}',
    'volMusic,volShots,volFx,volZombie,strobeOn?1:0,strobeDark,flashGain);fprintf(f,"ceiling %d' + chr(92) + 'n",ceilingSound?1:0);fclose(f);}')
rep("strobeOn=a5;strobeDark=clamp(a6,0.f,.9f);flashGain=clamp(a7,0.f,2.f);}",
    "strobeOn=a5;strobeDark=clamp(a6,0.f,.9f);flashGain=clamp(a7,0.f,2.f);}\n int ce;if(fscanf(f,\" ceiling %d\",&ce)==1)ceilingSound=ce;")
s = s.replace('L"BUILD  0.46    /', 'L"BUILD  0.46    /')
open(P, "w", encoding="utf-8").write(s)
print("patched")
