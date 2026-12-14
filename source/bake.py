from pathlib import Path
import zipfile,json,struct,re
a,b=[zipfile.ZipFile(Path.home()/'Downloads'/('Universal '+n+'[Standard].zip')) for n in ['Animation Library','Base Characters']]
def read(z,s):
 return z.read(next(n for n in z.namelist() if n.endswith(s)))
g=read(a,'UAL1_Standard.glb')
l=struct.unpack_from('<I',g,12)[0]
A=json.loads(g[20:20+l]);B=json.loads(read(b,'_Male_FullBody.gltf'))

import numpy as np
def acc(d,buf,i):
 e=d['accessors'][i];v=d['bufferViews'][e['bufferView']];n={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}[e['type']]
 return np.frombuffer(buf,{5121:'u1',5123:'<u2',5125:'<u4',5126:'<f4'}[e['componentType']],e['count']*n,v.get('byteOffset',0)+e.get('byteOffset',0)).reshape(-1,n)
def part(name):
 base=next(n[:-5] for n in b.namelist() if n.endswith(name+'.gltf') and 'Origin' not in n)
 return json.loads(b.read(base+'.gltf')),b.read(base+'.bin')
ab=g[28+l:]

def mat(q,t):
 x,y,z,w=q/np.linalg.norm(q)
 return np.array([[1-2*(y*y+z*z),2*(x*y-w*z),2*(x*z+w*y),t[0]],[2*(x*y+w*z),1-2*(x*x+z*z),2*(y*z-w*x),t[1]],[2*(x*z-w*y),2*(y*z+w*x),1-2*(x*x+y*y),t[2]],[0,0,0,1]],np.float32)
def pose(d,anim=None,time=0):
 channels={}
 if anim:
  for c in anim['channels']:
   tar=c['target'];path=tar['path'];name=A['nodes'][tar['node']]['name']
   if path!='rotation' and not (path=='translation' and name=='pelvis'):continue
   sm=anim['samplers'][c['sampler']];ts=acc(A,ab,sm['input'])[:,0];vs=acc(A,ab,sm['output'])
   j=min(len(ts)-1,np.searchsorted(ts,time));i=max(0,j-1);f=(time-ts[i])/max(1e-6,ts[j]-ts[i]) if j!=i else 0
   v=vs[i]*(1-f)+vs[j]*f*(-1 if path=='rotation' and vs[i]@vs[j]<0 else 1)
   if path=='translation':v=v-np.array(A['nodes'][tar['node']]['translation'])
   channels[name,path]=v
 out={}
 def rec(i,parent):
  node=d['nodes'][i];n=node['name'];q=channels.get((n,'rotation'),node.get('rotation',[0,0,0,1]));t=np.array(node.get('translation',[0,0,0]))+channels.get((n,'translation'),0)
  out[n]=parent@mat(q,t)
  for child in node.get('children',[]):rec(child,out[n])
 for i in d['scenes'][0]['nodes']:rec(i,np.eye(4,dtype='f'))
 return out
# Bodies: Mixamo characters (Brian, Megan), exported by tools/mix_export.py, driven by the Quaternius rig poses.
import os
MESH=Path(os.environ.get('BAKE_MESH','D:/Python1/_moved_from_c/Downloads/mixamo/bodies'))
BODY=('Brian_9000','Megan_9000')
if os.environ.get('BAKE_BODY'):BODY=(os.environ['BAKE_BODY'],)*2   # tools/bake_people.py: one extra character
SEXES=[int(c) for c in os.environ.get('BAKE_SEX','01')]
MAPB={'Hips':'pelvis','Spine':'spine_01','Spine1':'spine_02','Spine2':'spine_03','Neck':'neck_01','Head':'Head'}
for s_,t_ in (('Left','l'),('Right','r')):
 MAPB.update({s_+'Shoulder':'clavicle_'+t_,s_+'Arm':'upperarm_'+t_,s_+'ForeArm':'lowerarm_'+t_,s_+'Hand':'hand_'+t_,s_+'UpLeg':'thigh_'+t_,s_+'Leg':'calf_'+t_,s_+'Foot':'foot_'+t_,s_+'ToeBase':'ball_'+t_})
 for f_ in ('Thumb','Index','Middle','Ring','Pinky'):
  for k_ in (1,2,3):MAPB[s_+'Hand'+f_+str(k_)]=f_.lower()+'_0%d_'%k_+t_
DIRS=dict(MAPB)
for s_,t_ in (('Left','l'),('Right','r')):
 DIRS[s_+'Toe_End']='ball_leaf_'+t_
 for f_ in ('Thumb','Index','Middle','Ring','Pinky'):DIRS[s_+'Hand'+f_+'4']=f_.lower()+'_04_leaf_'+t_
PREF={'Hips':'Spine','Spine2':'Neck','LeftHand':'LeftHandMiddle1','RightHand':'RightHandMiddle1'}
def body(female,bind,low=False):
 z=np.load(MESH/((os.environ['BAKE_BODY_LOW'] if low and os.environ.get('BAKE_BODY_LOW') else BODY[female])+'.npz'))
 names=[re.sub(r'mixamorig[0-9]*:','',str(x)) for x in z['bones']];par=z['parent']
 H=z['head'].astype('f8');p=z['pos'].astype('f8')
 k=bind['Head'][1,3]/H[names.index('Head'),1];H*=k;p*=k   # match the rig's head height
 A=[np.eye(3)]*len(names)
 for i,n in enumerate(names):
  if n not in MAPB:continue
  kids=[c for c in range(len(names)) if par[c]==i and names[c] in DIRS]
  if n in PREF and PREF[n] in names:kids=[names.index(PREF[n])]
  if kids:A[i]=align(H[kids[0]]-H[i],bind[DIRS[names[kids[0]]]][:3,3]-bind[MAPB[n]][:3,3])
 return z,names,par,H,p,A
def align(a,b):
 a=a/np.linalg.norm(a);b=b/np.linalg.norm(b);v=np.cross(a,b);c=float(a@b)
 if c<-.9999:return -np.eye(3)
 K=np.array([[0,-v[2],v[1]],[v[2],0,-v[0]],[-v[1],v[0],0]]);return np.eye(3)+K+K@K/(1+c)
def drive(pm,bind,names,par,H,A):
 # World delta of each Quaternius bone, applied along the Mixamo hierarchy (forward kinematics).
 R=[None]*len(names);P=[None]*len(names)
 s=H[names.index('Hips'),1]/bind['pelvis'][1,3]
 for i,n in enumerate(names):
  R[i]=pm[MAPB[n]][:3,:3]@bind[MAPB[n]][:3,:3].T@A[i] if n in MAPB else (R[par[i]] if par[i]>=0 else np.eye(3))
  P[i]=H[i]+s*(pm['pelvis'][:3,3]-bind['pelvis'][:3,3]) if par[i]<0 else P[par[i]]+R[par[i]]@(H[i]-H[par[i]])
 return np.stack([np.column_stack((R[i],P[i]-R[i]@H[i])) for i in range(len(names))])
UALN={'pelvis':'Hips','neck_01':'Neck','Head':'Head'}
for s_,t_ in (('Left','l'),('Right','r')):
 for a_,b_ in (('upperarm','Arm'),('lowerarm','ForeArm'),('hand','Hand'),('thigh','UpLeg'),('calf','Leg'),('foot','Foot')):UALN[a_+'_'+t_]=s_+b_
def model(female,low):
 d,buf=part('Superhero_'+('Female' if female else 'Male')+'_FullBody')
 bind=pose(d)
 z,names,par,H,p,BA=body(female,bind,low)
 n=z['nor'].astype('f8');w=z['ww'].astype('f8');j=z['wj'].astype(int);col=np.clip(z['col'].astype('f8'),0,1)
 idx=[z['idx'].astype(np.int64)]
 # Regions: 1 skin, 2 shoes, 3 top, 5 bottoms, 6 hair; the game tints 3 and 5 per guest.
 dom=np.array(names)[j[:,0]]
 lum=col@[.3,.59,.11]
 def med(mask):return np.median(col[mask],0) if mask.sum() else np.array([.5,.5,.5])
 skin=med(np.char.find(dom,'Hand')>=0)
 top=med(np.char.startswith(dom,'Spine2'));bot=med(np.char.endswith(dom,'Leg')&~np.char.endswith(dom,'UpLeg'))
 dist=lambda c:np.linalg.norm(col-c,axis=1)
 tag=np.where(dist(top)<dist(bot),3,5)
 tag[np.char.find(dom,'Foot')+np.char.find(dom,'Toe')>-2]=2
 headish=(np.char.startswith(dom,'Head'))|(np.char.startswith(dom,'Neck'))
 tag[headish]=6
 tag[(dist(skin)<.13)|((np.char.find(dom,'Hand')>=0)&(dist(skin)<.25))]=1
 tag[headish&(dist(skin)<.22)]=1
 ref={3:lum[tag==3].mean() if (tag==3).any() else 1,5:lum[tag==5].mean() if (tag==5).any() else 1}
 detail=np.ones(len(p))
 for r_ in (3,5):detail[tag==r_]=lum[tag==r_]/max(ref[r_],.01)
 print('regions',{r_:int((tag==r_).sum()) for r_ in (1,2,3,5,6)},'skin',skin.round(2),'top',top.round(2),'bot',bot.round(2))
 if low and not os.environ.get('BAKE_BODY_LOW'):
  # Cluster the same rest mesh, preserving seams between limbs.
  cell=.055
  key=np.column_stack((np.rint(p/cell),np.where(tag==6,1,0),np.sign(p[:,0])*(p[:,1]<.97)))
  _,remap=np.unique(key,axis=0,return_inverse=True);remap=remap.ravel()
  tri=remap[np.concatenate(idx)].reshape(-1,3)
  tri=tri[(tri[:,0]!=tri[:,1])&(tri[:,1]!=tri[:,2])&(tri[:,0]!=tri[:,2])]
  idx=[tri.flatten()]
  def avg(x):
   return np.stack([np.bincount(remap,weights=c)/np.bincount(remap) for c in x.T],1)
  ref_=np.unique(remap,return_index=True)[1]
  p=avg(p);n=avg(n);n/=np.maximum(np.linalg.norm(n,axis=1)[:,None],.001);col=avg(col);detail=avg(detail[:,None])[:,0]
  j=j[ref_];w=w[ref_];tag=tag[ref_]
  print('LOD',len(p),len(tri))
 # Texture coordinates for the game (people_skin: u, v, texture index or -1), same vertex order.
 with open('skin.bin','ab') as sk:
  uvt=np.column_stack((z['uv'],z['tex'])) if 'uv' in z and len(z['uv'])==len(p) else np.column_stack((np.zeros((len(p),2)),-np.ones(len(p))))
  sk.write(struct.pack('<i',len(p))+uvt.astype('<f4').tobytes())
 ids=np.concatenate(idx).astype('<u2')
 out.write(struct.pack('<ii',len(p),len(ids)));out.write(ids.tobytes())
 c5=np.rint(col*[31,63,31]).astype(int);c565=(c5[:,0]<<11)|(c5[:,1]<<5)|c5[:,2];c565=np.where(c565>32767,c565-65536,c565)
 zone=tag*1000+np.where((tag==3)|(tag==5),np.clip(np.rint(detail*100),0,499),0)
 anchor=[]
 for clip,count in [('Idle_Loop',60),('Dance_Loop',30),('Jog_Fwd_Loop',28),('Sprint_Loop',20),('A_TPose',1),('Pistol_Aim_Neutral',1),('Jog_Fwd_Loop',28),('Crouch_Fwd_Loop',32),('Roll',36)]:
  an=next(x for x in A['animations'] if x['name']==clip)
  for frame in range(count):
   pm=pose(d,an,frame/count*A['accessors'][an['samplers'][0]['input']]['max'][0])
   if clip=='A_TPose':pm=bind
   if 140<=len(anchor)<168:
    upper=pose(d,next(x for x in A['animations'] if x['name']=='Pistol_Aim_Neutral'),0)
    for k in pm:
     if not any(t in k for t in ('thigh','calf','foot','ball','pelvis','root')):pm[k]=upper[k].copy();pm[k][:3,3]+=pm['pelvis'][:3,3]-upper['pelvis'][:3,3]
   tr=drive(pm,bind,names,par,H,BA)
   mix=np.einsum('ij,ijkl->ikl',w,tr[j])
   pts=np.einsum('ijk,ik->ij',mix[:,:,:3],p)+mix[:,:,3]
   norm=np.einsum('ijk,ik->ij',mix[:,:,:3],n);norm/=np.maximum(np.linalg.norm(norm,axis=1)[:,None],1e-6)
   if frame==0:print(female,clip,pts.min(0).round(2),pts.max(0).round(2))
   if clip=='Roll':
    # Keep the travelling root centred. The simulation supplies horizontal motion.
    shift=tr[names.index('Hips')][2,3]+H[names.index('Hips')][2]
    pts[:,2]-=shift
   floor=pts[:,1].min() if clip!='A_TPose' else 0
   pts[:,1]-=floor
   def pt(k,offset=[0,0,0]):
    i=names.index(UALN[k]);v=tr[i][:,:3]@(H[i]+np.array(offset))+tr[i][:,3]
    return [v[2]-(shift if clip=="Roll" else 0),-v[0],v[1]-floor]
   q=[pt('pelvis'),pt('neck_01'),pt('Head',[0,.104,.015])]
   for key in ['upperarm','lowerarm','hand','thigh','calf','foot']:
    for side in ['l','r']:q.append(pt(key+'_'+side))
   anchor.append(q)
   data=np.column_stack((pts[:,[2,0,1]]*[1,-1,1],norm[:,[2,0,1]]*[1,-1,1],zone/10000,p[:,0],p[:,1],c565/10000))
   out.write(np.rint(data*10000).astype('<i2').tobytes())
 out.write(np.array(anchor,dtype='<f4').tobytes())
with open('club.dat','wb') as out:
 for low in (False,True):
  for f in SEXES:model(f,low)
Path('LICENSE-Characters.txt').write_bytes(read(b,'License_Standard.txt'))
Path('LICENSE-Animations.txt').write_bytes(read(a,'License.txt'))

