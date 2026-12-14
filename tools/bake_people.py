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
BODIES=[('Boss_3000',0),('Prisoner_3000',0),('Granny_3000',1),('Jackie_3000',1),('Girlscout_3000',1),('Ortiz_3000',0)]  # 0.38: hero The Boss + enemies (Mixamo)
def bake(item):
 name,sex=item;tmp=Path(tempfile.mkdtemp(prefix='ppl_',dir=game))
 env=dict(os.environ,BAKE_BODY=name,BAKE_SEX=str(sex))
 code=(game/'source'/'bake.py').read_text('utf8').replace("Path.home()/'Downloads'/","Path(%r)/"%str(src))
 (tmp/'b.py').write_text(code,'utf8')
 log=open(tmp/'log.txt','w')
 subprocess.run([sys.executable,'b.py'],cwd=tmp,env=env,check=True,stdout=log,stderr=subprocess.STDOUT)
 subprocess.run([sys.executable,str(here/'bake_moves.py'),str(src),mix],cwd=tmp,env=dict(env,BAKE_OUT='moves.dat'),check=True,stdout=log,stderr=subprocess.STDOUT)
 subprocess.run([sys.executable,str(here/'bake_far.py'),str(src),mix],cwd=tmp,env=env,check=True,stdout=log,stderr=subprocess.STDOUT)
 c=(tmp/'club.dat').read_bytes();m=(tmp/'moves.dat').read_bytes();f=(tmp/'far.dat').read_bytes()
 nv,ni=struct.unpack_from('<ii',c,0);near=8+ni*2+236*nv*20+236*15*12
 log.close();shutil.rmtree(tmp,ignore_errors=True);print(name,'near',nv,'crowd',struct.unpack_from('<i',c,near)[0],'far',struct.unpack_from('<i',f,0)[0],flush=True)
 return struct.pack('<i',sex)+c[:near]+c[near:]+m+f
with ThreadPoolExecutor(int(os.environ.get('BAKE_JOBS','3'))) as ex:parts=list(ex.map(bake,BODIES))
with open('people.dat','wb') as out:
 out.write(b'PPL1'+struct.pack('<i',len(parts)))
 for p in parts:out.write(p)
print('people.dat',sum(map(len,parts))//1048576,'MB')
