# 0.40: weapons with their real textures (Sketchfab, Free Standard) + the Quaternius shotgun (CC0, colours) into guns.dat.
# D:/Blender/blender.exe -b --factory-startup -P tools/bake_guns.py -- <weapons037.dat> <sketchfab GLB dir> <out guns.dat> [flip mask]
# guns.dat: 'GUN1', int textures, per texture int bytes + JPEG (2048 square);
#   int 6; per weapon: int parts; per part: int layer (-1 = plain colour), float rgb[3], int nverts, nverts*(pos3,nor3,uv2) floats.
# Model space as weapons.dat: barrel along +X (muzzle at x=1), length 1, z up, rear end at x=0, z=0 at the bbox centre.
import bpy,bmesh,sys,os,struct,mathutils,tempfile
a=sys.argv[sys.argv.index('--')+1:];Q,K,OUT=a[:3];FLIP=int(a[3]) if len(a)>3 else 0
PICK=[('k','blaster.glb'),('k','ak.glb'),('old','2'),('k','grenade.glb'),('k','flamer.glb'),('k','rocket.glb')]
TMP=tempfile.mkdtemp(prefix='guns_');SIZE=2048
texs=[]
def base_image(m):
    if not m or not m.use_nodes:return None
    def find(node,depth=0):
        if node.type=='TEX_IMAGE' and node.image:return node.image
        if depth>3:return None
        for i in node.inputs:
            for l in i.links:
                r=find(l.from_node,depth+1)
                if r:return r
    bsdf=next((n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED'),None)
    if bsdf:
        for k in ('Base Color','Emission Color'):
            if k in bsdf.inputs and bsdf.inputs[k].is_linked:
                r=find(bsdf.inputs[k].links[0].from_node)
                if r:return r
    return None
def base_colour(m):
    bsdf=next((n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED'),None) if m and m.use_nodes else None
    return tuple(bsdf.inputs['Base Color'].default_value[:3]) if bsdf else (.5,.5,.5)
def save_jpeg(img):
    sc=bpy.context.scene;sc.render.image_settings.file_format='JPEG';sc.render.image_settings.quality=90
    cp=img.copy();cp.scale(SIZE,SIZE);path=os.path.join(TMP,f't{len(texs)}.jpg');cp.save_render(path,scene=sc)
    texs.append(open(path,'rb').read());return len(texs)-1
def old_weapon(i):
    b=open(Q,'rb').read();o=4;parts=[]
    for w in range(struct.unpack_from('<i',b,0)[0]):
        n=struct.unpack_from('<i',b,o)[0];o+=4
        for _ in range(n):
            r,g,bb,t=struct.unpack_from('<3fi',b,o);o+=16
            vs=[struct.unpack_from('<6f',b,o+k*24)+(0.,0.) for k in range(t*3)];o+=t*72
            if w==i:parts.append((-1,(r,g,bb),vs))
    return parts
weapons=[]
for slot,(src,fn) in enumerate(PICK):
    if src=='old':weapons.append(old_weapon(int(fn)));print('WEAPON old slot',fn);continue
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=os.path.join(K,fn))
    tris=[];layer_of={}
    for o in [o for o in bpy.context.scene.objects if o.type=='MESH' and any(sl.material for sl in o.material_slots)]:
        dg=bpy.context.evaluated_depsgraph_get();me=o.evaluated_get(dg).to_mesh()
        bm=bmesh.new();bm.from_mesh(me);bmesh.ops.triangulate(bm,faces=bm.faces);uvl=bm.loops.layers.uv.active
        M=o.matrix_world;R=M.to_3x3()
        for f in bm.faces:
            mat=o.material_slots[f.material_index].material if o.material_slots else None
            img=base_image(mat)
            if img is not None and img.name not in layer_of:layer_of[img.name]=save_jpeg(img)
            lay=layer_of[img.name] if img is not None else -1
            key=(lay,base_colour(mat) if lay<0 else (1.,1.,1.))
            ps=[M@v.co for v in f.verts];ns=[(R@(l.vert.normal if f.smooth else f.normal)).normalized() for l in f.loops]
            uv=[tuple(l[uvl].uv) if uvl else (0.,0.) for l in f.loops]
            tris.append((key,ps,ns,uv))
        bm.free()
    pts=[p for t in tris for p in t[1]]
    mn=mathutils.Vector([min(p[i] for p in pts) for i in range(3)]);mx=mathutils.Vector([max(p[i] for p in pts) for i in range(3)])
    ext=mx-mn;L=max(range(3),key=lambda i:ext[i])
    up=2 if L!=2 else 1;side=3-L-up
    if L!=1 and ext[1]<ext[side]:up=1;side=3-L-up
    c=(mn+mx)/2;length=ext[L];sgn=1
    if FLIP>>slot&1:sgn=-sgn
    def tf(p):return mathutils.Vector(((sgn*(p[L]-c[L]))/length+.5,sgn*(p[side]-c[side])/length,(p[up]-c[up])/length))
    def tn(n):return mathutils.Vector((sgn*n[L],sgn*n[side],n[up]))
    parts={}
    for key,ps,ns,uv in tris:
        q=[tf(p) for p in ps]
        if (q[1]-q[0]).cross(q[2]-q[0]).length<1e-12:continue
        lst=parts.setdefault(key,[])
        for v,n,t in zip(q,ns,uv):m=tn(n);lst.append((v.x,v.y,v.z,m.x,m.y,m.z,t[0],1-t[1]))
    weapons.append([(k[0],k[1],vs) for k,vs in parts.items()])
    print('WEAPON',fn,'tris',len(tris),'parts',len(parts),'textures',len(layer_of))
f=open(OUT,'wb');f.write(b'GUN1'+struct.pack('<i',len(texs)))
for t in texs:f.write(struct.pack('<i',len(t))+t)
f.write(struct.pack('<i',len(weapons)))
for parts in weapons:
    f.write(struct.pack('<i',len(parts)))
    for lay,col,vs in parts:
        f.write(struct.pack('<i3fi',lay,*col,len(vs)))
        for v in vs:f.write(struct.pack('<8f',*v))
f.close();print('guns.dat textures',len(texs),'bytes',os.path.getsize(OUT))
