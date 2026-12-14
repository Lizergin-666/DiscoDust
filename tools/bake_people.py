# Extra crowd characters (Mixamo, exported by tools/mix_export.py) -> people.dat next to the game.
# Usage (from the game folder): py -3 tools/bake_people.py <folder with Quaternius zips> <folder with Mixamo glb>
# people.dat: 'PPL1', int count; per character: int sex,
#   near:  int nv, int ni, uint16 idx[ni], int16 [236*nv*10], float anchors[236*15*3]
#   crowd: same layout, then moves: int nv, int n, int16 [n*nv*10], float [n*15*3]
#   far:   int nv, int ni, uint16 idx[ni], int16 [412*nv*10]
import sys,os,subprocess,struct,tempfile,shutil
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
here=Path(__file__).resolve().parent;game=here.parent;src=Path(sys.argv[1]).resolve();mix=str(Path(sys.argv[2]).resolve())
# 0.40: near mesh ~4000 and crowd mesh ~1500 vertices, both with UV seams and real textures (tools/mix_export.py ... 4000 1500).
BODIES=[('Boss',0),('Prisoner',0),('Granny',1),('Jackie',1),('Girlscout',1),('Ortiz',0)]
NEAR,LOW='_4000','_1500'
MESHDIR=Path(os.environ.get('BAKE_MESH','D:/Python1/_moved_from_c/Downloads/mixamo/bodies'))
def bake(item):
 name,sex=item;tmp=Path(tempfile.mkdtemp(prefix='ppl_',dir=game))
 env=dict(os.environ,BAKE_BODY=name+NEAR,BAKE_BODY_LOW=name+LOW,BAKE_SEX=str(sex))
 farenv={k:v for k,v in env.items() if k!='BAKE_BODY_LOW'}
 code=(game/'source'/'bake.py').read_text('utf8').replace("Path.home()/'Downloads'/","Path(%r)/"%str(src))
 (tmp/'b.py').write_text(code,'utf8')
 log=open(tmp/'log.txt','w')
 subprocess.run([sys.executable,'b.py'],cwd=tmp,env=env,check=True,stdout=log,stderr=subprocess.STDOUT)
 skin=(tmp/'skin.bin').read_bytes()
 subprocess.run([sys.executable,str(here/'bake_moves.py'),str(src),mix],cwd=tmp,env=dict(env,BAKE_OUT='moves.dat'),check=True,stdout=log,stderr=subprocess.STDOUT)
 subprocess.run([sys.executable,str(here/'bake_far.py'),str(src),mix],cwd=tmp,env=farenv,check=True,stdout=log,stderr=subprocess.STDOUT)
 c=(tmp/'club.dat').read_bytes();m=(tmp/'moves.dat').read_bytes();f=(tmp/'far.dat').read_bytes()
 nv,ni=struct.unpack_from('<ii',c,0);near=8+ni*2+236*nv*20+236*15*12
 log.close();shutil.rmtree(tmp,ignore_errors=True);print(name,'near',nv,'crowd',struct.unpack_from('<i',c,near)[0],'far',struct.unpack_from('<i',f,0)[0],flush=True)
 return struct.pack('<i',sex)+c[:near]+c[near:]+m+f,skin
with ThreadPoolExecutor(int(os.environ.get('BAKE_JOBS','3'))) as ex:res=list(ex.map(bake,BODIES))
parts=[r[0] for r in res]
with open('people.dat','wb') as out:
 out.write(b'PPL1'+struct.pack('<i',len(parts)))
 for p in parts:out.write(p)
print('people.dat',sum(map(len,parts))//1048576,'MB')
# skins.dat: 'SKN1', int textures, per texture int bytes + JPEG (2048 square);
#   int bodies; per body, near then crowd mesh: int nv, nv*(u, v, texture layer or -1) float32 (same vertex order as people.dat).
import numpy as np,io
from PIL import Image
texs=[];out=bytearray()
for (name,sex),(_,skin) in zip(BODIES,res):
 z=np.load(MESHDIR/(name+NEAR+'.npz'));base=len(texs)
 for t in z['texs']:
  im=Image.open(str(MESHDIR/Path(str(t)).name)).convert('RGB').resize((2048,2048),Image.LANCZOS);b=io.BytesIO();im.save(b,'JPEG',quality=90);texs.append(b.getvalue())
 o=0
 for lod in range(2):
  nv=struct.unpack_from('<i',skin,o)[0];a=np.frombuffer(skin,'<f4',nv*3,o+4).reshape(nv,3).copy();o+=4+nv*12
  a[:,2]=np.where(a[:,2]>=0,a[:,2]+base,-1);out+=struct.pack('<i',nv)+a.astype('<f4').tobytes()
with open('skins.dat','wb') as f:
 f.write(b'SKN1'+struct.pack('<i',len(texs)))
 for t in texs:f.write(struct.pack('<i',len(t))+t)
 f.write(struct.pack('<i',len(BODIES))+out)
print('skins.dat',len(texs),'textures',os.path.getsize('skins.dat')//1048576,'MB')
