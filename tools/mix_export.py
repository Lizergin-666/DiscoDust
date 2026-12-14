# Blender: Mixamo character FBX -> decimated LOD meshes with skin data for source/bake.py.
# D:/Blender/blender.exe -b --factory-startup -P tools/mix_export.py -- <in.fbx> <out_prefix> <target verts...>
# Writes <out_prefix>_<n>.npz: pos, nor (rest, glTF Y-up metres), col (texture colour), uv, tex (texture index, -1 none), texs (png files), idx, wj (bone index x4), ww, bones, parent, head.
import bpy,bmesh,sys,re,numpy as np
def nm(s):return re.sub(r'mixamorig[0-9]*:','',s)
a=sys.argv[sys.argv.index('--')+1:];src,prefix=a[0],a[1];targets=[int(x) for x in a[2:]]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=src)
arm=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
meshes=[o for o in bpy.context.scene.objects if o.type=='MESH']
bpy.ops.object.select_all(action='DESELECT')
for o in meshes:o.select_set(True)
bpy.context.view_layer.objects.active=meshes[0]
if len(meshes)>1:bpy.ops.object.join()
me_obj=bpy.context.view_layer.objects.active
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
def g(v):return (v[0],v[2],-v[1])  # Blender Z-up -> glTF Y-up
M=arm.matrix_world
bones=[nm(b.name) for b in arm.data.bones]
parent=[bones.index(nm(b.parent.name)) if b.parent else -1 for b in arm.data.bones]
head=np.array([g(M@b.head_local) for b in arm.data.bones],np.float32)
# Texture images by material: the image behind Base Color (else Emission, else the first image).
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
    return next((n.image for n in m.node_tree.nodes if n.type=='TEX_IMAGE' and n.image),None)
imgs={};tex_of={};tex_files=[];saved={}
for i,slot in enumerate(me_obj.material_slots):
    img=base_image(slot.material)
    if not img:continue
    imgs[i]=(img.size[0],img.size[1],np.array(img.pixels[:],np.float32).reshape(img.size[1],img.size[0],4))
    if img.name not in saved:
        path=f'{prefix}_tex{len(tex_files)}.png';img.save_render(path);saved[img.name]=len(tex_files);tex_files.append(path)
    tex_of[i]=saved[img.name]
print('materials',len(me_obj.material_slots),'images',list(imgs))
base_verts=len(me_obj.data.vertices)
for T in targets:
    o=me_obj.copy();o.data=me_obj.data.copy();bpy.context.scene.collection.objects.link(o)
    bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
    if T<base_verts:
        md=o.modifiers.new('dec','DECIMATE');md.ratio=T/base_verts;md.use_collapse_triangulate=True
        bpy.ops.object.modifier_apply(modifier='dec')
    bm=bmesh.new();bm.from_mesh(o.data);bmesh.ops.triangulate(bm,faces=bm.faces);bm.to_mesh(o.data);bm.free()
    me=o.data;me.calc_loop_triangles()
    MW=o.matrix_world;R3=MW.to_3x3()
    # One output vertex per (vertex, uv, texture): UV seams split vertices so the game can sample the real texture.
    uvl=me.uv_layers.active.data if me.uv_layers.active else None
    key_of={};src=[];uvs=[];texi=[];col=[];idx=[]
    for t in me.loop_triangles:
        ti=tex_of.get(t.material_index,-1)
        for li,vi in zip(t.loops,t.vertices):
            u,v=(uvl[li].uv if uvl else (0.,0.))
            k=(vi,round(u,5),round(v,5),ti)
            if k not in key_of:
                key_of[k]=len(src);src.append(vi);uvs.append((u,v));texi.append(ti)
                if ti>=0 and t.material_index in imgs:
                    w,h,px=imgs[t.material_index];x=min(w-1,max(0,int((u%1)*w)));y=min(h-1,max(0,int((v%1)*h)));col.append(px[y,x,:3])
                else:col.append((.5,.5,.5))
            idx.append(key_of[k])
    MW=o.matrix_world;R3=MW.to_3x3()
    vp=np.array([g(MW@v.co) for v in me.vertices],np.float32);vn=np.array([g((R3@v.normal).normalized()) for v in me.vertices],np.float32)
    src=np.array(src);nv=len(src);pos=vp[src];nor=vn[src];col=np.array(col,np.float32);cnt=np.ones(nv)
    names={vg.index:nm(vg.name) for vg in o.vertex_groups}
    nb=len(me.vertices);wj0=np.zeros((nb,4),np.int32);ww0=np.zeros((nb,4),np.float32)
    for v in me.vertices:
        gs=sorted(((gr.weight,names[gr.group]) for gr in v.groups if names.get(gr.group) in bones),reverse=True)[:4]
        s_=sum(x for x,_ in gs) or 1
        for k,(wt,nm_) in enumerate(gs):wj0[v.index,k]=bones.index(nm_);ww0[v.index,k]=wt/s_
    wj=wj0[src];ww=ww0[src]
    np.savez(f'{prefix}_{T}.npz',pos=pos,nor=nor,col=col,uv=np.array(uvs,np.float32),tex=np.array(texi,np.int32),texs=np.array(tex_files),idx=np.array(idx,np.int32),wj=wj,ww=ww,bones=np.array(bones),parent=np.array(parent),head=head)
    print('LOD',T,'verts',nv,'(mesh',nb,')','tris',len(idx)//3,'textures',len(tex_files))
