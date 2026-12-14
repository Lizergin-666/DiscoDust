# Bake textured props and gore pieces into props.dat (CC0: Poly Haven models, OpenGameArt "3D dungeon debris" gibs/bones).
# D:/Blender/blender.exe -b --factory-startup -P tools/bake_props.py -- <polyhaven dir> <gibs dir> <out props.dat>
#   polyhaven dir: <asset>/<asset>.gltf (+textures/*_diff_1k.jpg); gibs dir: gibs_1/..., sb/dungeon_debris_-_skull_and_bones_2/...
# Layout: 'PRP1', int layers, int size; layers*size*size*3 RGB (rows top-down);
#   int models; per model: char name[32]; int parts; per part: int layer (-1 none), int shiny, float tint[3], int nverts, nverts*(pos3,nor3,uv2) floats.
# Model space: metres, z up, x = longest horizontal axis, origin at the bottom centre.
import bpy,bmesh,sys,os,struct,math,random,mathutils,glob
a=sys.argv[sys.argv.index('--')+1:];PH,GIBS,OUT=a[:3];SF=a[3] if len(a)>3 else None
import tempfile;TMP=tempfile.mkdtemp(prefix='props_')
SIZE=512
layers=[];layer_of={}
def layer(path):
    if path in layer_of:return layer_of[path]
    img=bpy.data.images.load(path);img.scale(SIZE,SIZE)
    px=list(img.pixels[:]);rows=[]
    for y in range(SIZE-1,-1,-1):  # Blender rows are bottom-up
        r=px[y*SIZE*4:(y+1)*SIZE*4];rows.append(bytes(int(max(0,min(1,r[i+c]))*255+.5) for i in range(0,SIZE*4,4) for c in range(3)))
    layers.append(b''.join(rows));layer_of[path]=len(layers)-1;return layer_of[path]
models=[]
def clear():bpy.ops.wm.read_factory_settings(use_empty=True)
def mat_info(m,tex_override=None,skip=()):
    if m is None:return None
    if any(m.name.startswith(s) for s in skip):return 'skip'
    img=None;tint=(1,1,1);shiny=0
    if m.use_nodes:
        for n in m.node_tree.nodes:
            if n.type=='BSDF_PRINCIPLED':
                bc=n.inputs['Base Color'];shiny=int(n.inputs['Metallic'].default_value>.5 or n.inputs['Roughness'].default_value<.3)
                if not bc.is_linked:tint=tuple(bc.default_value[:3])
                else:
                    def find_img(node,depth=0):
                        if node.type=='TEX_IMAGE' and node.image:return node.image
                        if depth>3:return None
                        for i in node.inputs:
                            for l in i.links:
                                r=find_img(l.from_node,depth+1)
                                if r:return r
                    img=find_img(bc.links[0].from_node)
            if n.type=='TEX_IMAGE' and n.image and img is None and 'diff' in n.image.name.lower():img=n.image
    lay=-1
    if tex_override:lay=layer(tex_override)
    elif img is not None:
        p=bpy.path.abspath(img.filepath)
        if not os.path.exists(p) and (img.packed_file or img.has_data):
            # glb: the texture is packed in the file; write it out once.
            p=os.path.join(TMP,'%d.png'%(abs(hash(img.name))));img.filepath_raw=p;img.file_format='PNG';img.save()
        if os.path.exists(p):lay=layer(p)
    if lay>=0 and tex_override is None:tint=(1,1,1)
    return (lay,shiny,tint)
def bake(name,objs,size,tris=0,tex=None,skip=(),lie=False,tint=None):
    """Join objs, decimate to `tris`, scale so the longest side is `size` metres (0 = keep)."""
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs:o.select_set(True)
    bpy.context.view_layer.objects.active=objs[0]
    if len(objs)>1:bpy.ops.object.join()
    o=bpy.context.view_layer.objects.active
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    if tris and len(o.data.polygons)>tris:
        md=o.modifiers.new('d','DECIMATE');md.ratio=tris/max(1,sum(len(p.vertices)-2 for p in o.data.polygons));bpy.ops.object.modifier_apply(modifier='d')
    bm=bmesh.new();bm.from_mesh(o.data);bmesh.ops.triangulate(bm,faces=bm.faces);bm.to_mesh(o.data);bm.free()
    me=o.data;me.calc_loop_triangles()
    try:me.calc_normals_split()
    except Exception:pass
    P=[o.matrix_world@v.co for v in me.vertices]
    mn=mathutils.Vector([min(p[i] for p in P) for i in range(3)]);mx=mathutils.Vector([max(p[i] for p in P) for i in range(3)])
    ext=mx-mn;k=size/max(ext) if size else 1
    # Furniture keeps z up (longest horizontal side along x); gore lies flat: longest along x, shortest up.
    order=sorted(range(3),key=lambda i:-ext[i]) if lie else ([1,0,2] if ext.y>ext.x else [0,1,2])
    R=mathutils.Matrix([[1 if order[r]==col else 0 for col in range(3)] for r in range(3)])
    if R.determinant()<0:R[1]=-R[1]
    c=(mn+mx)/2
    def rot(v):return R@v
    lo=min((R@(p-c)).z for p in P)
    def tf(p):
        q=R@(p-c);q.z-=lo;return q*k
    uvl=me.uv_layers.active.data if me.uv_layers.active else None
    infos=[mat_info(m,tex,skip) for m in me.materials] or [None]
    parts={}
    for t in me.loop_triangles:
        inf=infos[t.material_index] if t.material_index<len(infos) else None
        if inf=='skip':continue
        if inf is None:inf=(layer(tex) if tex else -1,0,(1,1,1))
        if tint:inf=(inf[0],inf[1],tint)
        lst=parts.setdefault(inf,[])
        for li,vi in zip(t.loops,t.vertices):
            p=tf(P[vi]);n=me.loops[li].normal if hasattr(me.loops[li],'normal') else me.vertices[vi].normal
            n=rot((o.matrix_world.to_3x3()@n).normalized())
            u,v=(uvl[li].uv if uvl else (0,0))
            lst.append((p.x,p.y,p.z,n.x,n.y,n.z,u,1-v))
    models.append((name,parts));print('model',name,'tris',sum(len(v) for v in parts.values())//3,'parts',len(parts),'size',[round(v,2) for v in (R@ext)*k])
# ---------- Poly Haven furniture and bar props ----------
def gltf(asset):
    clear();bpy.ops.import_scene.gltf(filepath=f'{PH}/{asset}/{asset}.gltf')
    return [o for o in bpy.context.scene.objects if o.type=='MESH']
bake('sofa',gltf('sofa_02'),0,3000)
bake('table',gltf('coffee_table_round_01'),0,1400)
bake('stool',gltf('metal_stool_02'),0,1400)
names=sorted(o.name for o in gltf('wine_bottles_01'))
for i,nm in enumerate(names):
    objs=gltf('wine_bottles_01');ob=[o for o in objs if o.name==nm]
    bake(f'bottle{i}',ob,0,700,skip=('wine_bottles_01_wine_',))
names=sorted(o.name for o in gltf('brass_goblets'))
for i,nm in enumerate(names):
    objs=gltf('brass_goblets');bake(f'goblet{i}',[o for o in objs if o.name==nm],0,500)
# ---------- 0.38: Sketchfab models (Free Standard / CC BY, see audio/SOURCES.md) ----------
def glb(name):
    clear();bpy.ops.import_scene.gltf(filepath=f'{SF}/{name}.glb')
    return [o for o in bpy.context.scene.objects if o.type=='MESH' and len(o.data.polygons) and any(sl.material for sl in o.material_slots)]
if SF:
    bake('karcher',glb('karcher'),3.0,5000)
    bake('potion',glb('potion'),.42,1600)
    bake('portal',glb('portal'),4.2,7000)
    bake('barmod',glb('bar'),0,1100)
# ---------- gore ----------
FLESH=glob.glob(f'{GIBS}/**/gibs_001_d.png',recursive=True)[0]
BONE=glob.glob(f'{GIBS}/**/bone_1_001_d.png',recursive=True)[0]
SKULL=glob.glob(f'{GIBS}/**/skull_1_001_d.png',recursive=True)[0]
def obj(path):
    clear();bpy.ops.wm.obj_import(filepath=glob.glob(f'{GIBS}/**/{path}',recursive=True)[0])
    return [o for o in bpy.context.scene.objects if o.type=='MESH']
for nm,f,s,t,tx in [('heart','gibs_1_001.obj',.14,400,FLESH),('lungs','gibs_1_002.obj',.30,400,FLESH),('hand','gibs_1_003.obj',.30,300,FLESH),
                    ('arm','gibs_1_004.obj',.62,350,FLESH),('leg','gibs_1_005.obj',.95,400,FLESH),('head','gibs_1_006.obj',.27,600,FLESH),
                    ('bonearm','arm_2_001.obj',.55,400,BONE),('boneleg','leg_2_001.obj',.8,400,BONE),('pelvis','pelvis_2_001.obj',.32,500,BONE),
                    ('ribcage','ribcage_2_001.obj',.42,600,BONE),('spine','spine_2_001.obj',.6,700,BONE),('skull','skull_1_001.obj',.22,263,SKULL),
                    ('bone','bones_1_004.obj',.34,152,BONE),('bonepile','bone_pile_2_002.obj',.62,1200,BONE)]:
    bake(nm,obj(f),s,t,tex=tx,lie=True)
# Raw meat lumps: displaced spheres with the flesh texture, tinted darker red.
random.seed(7)
for i in range(4):
    clear();bpy.ops.mesh.primitive_uv_sphere_add(segments=18,ring_count=12,radius=1)
    o=bpy.context.object;tex=bpy.data.textures.new('n','CLOUDS');tex.noise_scale=.45+.1*i
    d=o.modifiers.new('d','DISPLACE');d.texture=tex;d.strength=.55;bpy.ops.object.modifier_apply(modifier='d')
    o.scale=(1.3+.25*i,.9,.55+.08*i);bpy.ops.object.transform_apply(scale=True)
    bake(f'meat{i}',[o],.22+.05*i,0,tex=FLESH,lie=True,tint=(.75,.32,.3))
f=open(OUT,'wb');f.write(b'PRP1'+struct.pack('<ii',len(layers),SIZE))
for l in layers:f.write(l)
f.write(struct.pack('<i',len(models)))
for name,parts in models:
    f.write(name.encode()[:31].ljust(32,b'\0'));f.write(struct.pack('<i',len(parts)))
    for (lay,shiny,tint),vs in parts.items():
        f.write(struct.pack('<ii3fi',lay,shiny,*tint,len(vs)))
        for v in vs:f.write(struct.pack('<8f',*v))
f.close();print('layers',len(layers),'models',len(models),'bytes',os.path.getsize(OUT))
