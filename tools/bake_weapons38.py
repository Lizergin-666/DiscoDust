# 0.38: weapons from Sketchfab (Free Standard) + the Quaternius shotgun (CC0) into weapons.dat.
# D:/Blender/blender.exe -b --factory-startup -P tools/bake_weapons38.py -- <previous weapons.dat> <sketchfab GLB dir> <out weapons.dat> [flip mask]
# Per weapon: int parts; per part: float rgb[3], int ntri, ntri*3*(pos3,nor3) floats.
# Model space: barrel along +X (muzzle at x=1), length 1, z up, rear end at x=0, z=0 at the bbox centre.
import bpy,bmesh,sys,os,struct,mathutils
a=sys.argv[sys.argv.index('--')+1:];Q,K,OUT=a[:3];FLIP=int(a[3]) if len(a)>3 else 0
PICK=[('k','blaster.glb'),('k','ak.glb'),('old','2'),('k','grenade.glb'),('k','flamer.glb'),('k','rocket.glb')]
def colour_of(mat,uv,img_cache):
    if not mat or not mat.use_nodes:return (0.5,0.5,0.5)
    bsdf=next((n for n in mat.node_tree.nodes if n.type=='BSDF_PRINCIPLED'),None)
    if not bsdf:return (0.5,0.5,0.5)
    inp=bsdf.inputs['Base Color']
    def find_img(node,depth=0):
        if node.type=='TEX_IMAGE' and node.image:return node.image
        if depth>3:return None
        for i in node.inputs:
            for l in i.links:
                r=find_img(l.from_node,depth+1)
                if r:return r
    src_img=find_img(inp.links[0].from_node) if inp.is_linked else None
    if src_img and uv is not None:
        img=src_img
        if img.name not in img_cache:img_cache[img.name]=(img.size[0],img.size[1],list(img.pixels))
        w,h,px=img_cache[img.name];x=min(w-1,max(0,int((uv.x%1)*w)));y=min(h-1,max(0,int((uv.y%1)*h)));i=(y*w+x)*4
        return tuple(px[i:i+3])
    return tuple(inp.default_value[:3])
out=open(OUT,'wb');out.write(struct.pack('<i',len(PICK)))
import struct as _st
def old_weapon(i):
    # Reuse a weapon from the previous weapons.dat (the Quaternius shotgun, CC0).
    b=open(Q,'rb').read();o=4
    for w in range(_st.unpack_from('<i',b,0)[0]):
        st=o;n=_st.unpack_from('<i',b,o)[0];o+=4
        for _ in range(n):t=_st.unpack_from('<3fi',b,o)[3];o+=16+t*72
        if w==i:return b[st:o]
for slot,(src,fn) in enumerate(PICK):
    if src=='old':out.write(old_weapon(int(fn)));print('WEAPON old slot',fn);continue
    bpy.ops.wm.read_factory_settings(use_empty=True)
    path=os.path.join(Q if src=='q' else K,fn)
    if src=='q':bpy.ops.import_scene.fbx(filepath=path)
    else:bpy.ops.import_scene.gltf(filepath=path)
    tris=[];cache={}
    for o in [o for o in bpy.context.scene.objects if o.type=='MESH' and any(sl.material for sl in o.material_slots)]:  # skip helper spheres without material
        dg=bpy.context.evaluated_depsgraph_get();me=o.evaluated_get(dg).to_mesh()
        bm=bmesh.new();bm.from_mesh(me);bmesh.ops.triangulate(bm,faces=bm.faces);uvl=bm.loops.layers.uv.active
        M=o.matrix_world
        for f in bm.faces:
            ps=[M@v.co for v in f.verts]
            uv=None
            if uvl:uv=sum((l[uvl].uv for l in f.loops),mathutils.Vector((0,0)))/3
            mat=o.material_slots[f.material_index].material if o.material_slots else None
            tris.append((ps,colour_of(mat,uv,cache)))
        bm.free()
    pts=[p for t in tris for p in t[0]]
    mn=mathutils.Vector([min(p[i] for p in pts) for i in range(3)]);mx=mathutils.Vector([max(p[i] for p in pts) for i in range(3)])
    ext=mx-mn;L=max(range(3),key=lambda i:ext[i])
    up=2 if L!=2 else 1;side=3-L-up
    if src=='k' and L!=1 and ext[1]<ext[side]:up=1;side=3-L-up  # glTF import is Z-up after conversion
    c=(mn+mx)/2;length=ext[L]
    # Quaternius muzzles point to -X, Kenney blasters to +Y (checked on rendered side views).
    sgn=-1 if src=='q' else 1
    if FLIP>>slot&1:sgn=-sgn
    def tf(p):
        x=(sgn*(p[L]-c[L]))/length+.5;y=(p[side]-c[side])/length;z=(p[up]-c[up])/length
        return mathutils.Vector((x,y*sgn,z))
    # At most 12 colours per weapon (each colour is one mesh slot in the game).
    from collections import Counter
    fine=Counter(tuple(round(v*8)/8 for v in col) for _,col in tris)
    pal=[c for c,_ in fine.most_common(12)]
    def near(col):return min(pal,key=lambda c:sum((a-b)**2 for a,b in zip(c,col)))
    parts={}
    for ps,col in tris:
        q=[tf(p) for p in ps];n=(q[1]-q[0]).cross(q[2]-q[0])
        if n.length<1e-12:continue
        n.normalize();key=near(col)
        parts.setdefault(key,[]).append((q,n))
    out.write(struct.pack('<i',len(parts)))
    for col,ts in parts.items():
        lin=[max(0,v)*(1.6 if src=="q" else 1.) for v in col]  # Quaternius greys are very dark in linear space
        out.write(struct.pack('<3fi',*lin,len(ts)))
        for q,n in ts:
            for v in q:out.write(struct.pack('<6f',v.x,v.y,v.z,n.x,n.y,n.z))
    print('WEAPON',fn,'tris',len(tris),'parts',len(parts),'height/len',round(ext[up]/length,3))
out.close()
