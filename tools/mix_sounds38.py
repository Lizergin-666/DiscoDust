"""0.38: dull body hits and the blood squelch under the feet (Sonniss GDC, royalty-free). py -3 -I tools/mix_sounds38.py <folder with the wavs>
Each sound is cut from its onset; muffled variants are low-passed ("глухие")."""
import sys,glob,subprocess,wave,numpy as np
from pathlib import Path
SR=44100;OUT=Path(__file__).resolve().parents[1]/'audio'
files=glob.glob(sys.argv[1]+'/**/*.wav',recursive=True)
def load(part,length,af=None,pre=.01,skip=0.):
    f=next(p for p in files if part in p)
    raw=subprocess.run(['ffmpeg','-loglevel','error','-i',f]+(['-af',af] if af else [])+['-ac','1','-ar',str(SR),'-f','f32le','-'],capture_output=True).stdout
    x=np.frombuffer(raw,np.float32).astype(np.float64);x-=x.mean()
    on=int(np.argmax(np.abs(x)>.06*np.abs(x).max()))+int(skip*SR);on=max(0,on-int(pre*SR))
    return x[on:on+int(length*SR)]
def norm(x):return x/max(1e-9,np.abs(x).max())
def save(name,x,peak,fade=.35):
    x=x[:132300].copy();n=len(x);fi=int(.003*SR);fo=int(fade*n);x[:fi]*=np.linspace(0,1,fi);x[-fo:]*=np.linspace(1,0,fo)**2
    x*=peak/max(1e-6,np.abs(x).max())
    with wave.open(str(OUT/name),'wb') as w:w.setnchannels(1);w.setsampwidth(2);w.setframerate(SR);w.writeframes((x*32767).astype('<i2').tobytes())
    print(name,round(n/SR,2),'s')
def mix(*parts):
    n=max(len(p) for p,_ in parts);y=np.zeros(n)
    for p,g in parts:y[:len(p)]+=g*norm(p)
    return y
# Ordinary hits: short, dull, low-passed thumps (the old gore splats stay for bodies torn apart).
save('thud0.wav',load('punch_general_body_impact_03',.45,'lowpass=f=1500'),.8)
save('thud1.wav',load('Deep Punch 02',.45,'lowpass=f=1300'),.8)
save('thud2.wav',load('bodyfall_Concrete_Generic_Feet',.5,'lowpass=f=1100'),.8)
# Running over corpses: wet squelch.
save('squelch.wav',load('Squelch Small Thump 03',.6,'highpass=f=120'),.7)
