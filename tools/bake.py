"""Run in Blender 4.3.2, from repository root. All units in metres, Y up, -Z forward."""
import bpy, numpy as np, struct, json, math
from pathlib import Path
from mathutils import Vector
root=Path('assets/source')
dest=Path("assets/packed");dest.mkdir(exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
def output(name, vertices,triangles):
    print("Baked",name,len(vertices),len(triangles))
    assert max(max(t) for t in triangles)<len(vertices)
    with (dest/name).open('wb') as f:
        f.write(struct.pack('<II',len(vertices),3*len(triangles)))
        for p,n,m,a,b,w in vertices:
            f.write(struct.pack('<3h3b4B',*[round(x*10000) for x in p],*[round(x*126) for x in n],m,a,b,round(255*w)))
        f.write(np.array(triangles,dtype='<u4').tobytes())
def decimate(o,ratio):
    if ratio>=.999:return o.data
    mod=o.modifiers.new('LOD','DECIMATE');mod.ratio=ratio
    deps=bpy.context.evaluated_depsgraph_get()
    mesh=o.evaluated_get(deps).data.copy()
    o.modifiers.remove(mod)
    return mesh
def humanoid():
    f=[];v=[];group=''
    for line in (root/'base.obj').read_text().splitlines():
        if line.startswith('g '):group=line[2:]
        if line.startswith('v '):v.append([float(x) for x in line.split()[1:]])
        if line.startswith('f ') and group=='body':f.append([int(x.split('/')[0])-1 for x in line.split()[1:]][::-1])
    v=np.array(v)
    rig=json.loads((root/'default.mhskel').read_text())
    def space(a):return (a+[0,8.17,0])*[.11,.107,-.107]
    bones=['spine05','spine02','head']+[a+'.'+s for s in 'LR' for a in ['upperleg01','lowerleg01','foot','upperarm01','lowerarm01','wrist']]
    pivots=[space(v[rig['joints'][rig['bones'][b]['head']]].mean(axis=0)) for b in bones]
    (dest/'rest').write_bytes(np.array(pivots,dtype='<f').tobytes())
    w=np.zeros((len(v),15))
    for name,ws in json.loads((root/'default_weights.mhw').read_text())['weights'].items():
        code=3+6*(name.endswith('.R'))
        i=0 if name.startswith(('pelvis','root','spine05','spine04')) else 1 if name.startswith(('spine','breast','shoulder')) else 2
        for k,t in enumerate([('upperleg',),('lowerleg',),('foot','toe'),('upperarm',),('lowerarm',),('finger','metacarpal','wrist')]):
            if name.startswith(t):i=code+k
        for j,a in ws:w[j,i]+=a
    vv=space(v)[:max(map(max,f))+1]
    mesh=bpy.data.meshes.new("Vero.Clothed")
    mesh.from_pydata(vv.tolist(),[],f)
    o=bpy.data.objects.new("Vero",mesh);bpy.context.collection.objects.link(o)
    for i in range(15):
        vg=o.vertex_groups.new(name=bones[i])
        for j in np.where(w[:len(vv),i]>.0001)[0]:vg.add([int(j)],float(w[j,i]),'REPLACE')
    # Tailored shells follow body loops. Inflate separated regions and cut folds across the limb axis.
    mesh.update()
    for j,u in enumerate(mesh.vertices):
        x,y,z=u.co;n=u.normal.copy();major=w[j].argmax()
        arm=major in [6,7,8,12,13,14]
        material=0;thickness=0
        if not arm and y<1.008:
            material=3 if y<.148 else 2
            thickness=.014 if material==3 else .022+.007*math.sin(y*62+z*27)**3+.004*math.sin(y*109+x*41)
            if y<.14: thickness+=.003
        elif (not arm and y<1.508) or (arm and y>1.303):
            material=1
            thickness=.020+.005*math.sin(y*52+x*34+z*21)**3
            # Straight hem and loose fit.
            if not arm:thickness+=.023*max(0,1-abs(y-1.15)*5)
        if material==0 and y>1.57:
            if y>1.713+.38*(-z) or (y>1.607 and z>0):material=4;thickness=.012
            if z<-.09 and 1.568<y<1.606 and abs(x)<.065:material=5
        u.co+=n*thickness
        if material in [1,2]:
            u.co.x*=1+.07*max(0,min(1,(y-1.19)*6))
            if z<-.11 and not arm:u.co.z=-.11+(u.co.z+.11)*.45
        if material==3:u.co.y=max(.006,u.co.y)
        if material==1 and u.co.y<1.05:u.co.z*=1.13
    mesh.update()
    for poly in mesh.polygons:poly.use_smooth=True
    for name,amount in [('human',1),('human-mid',.40),('human-far',.097)]:
        m=decimate(o,amount);m.calc_loop_triangles()
        verts=[]
        for u in m.vertices:
            x,y,z=u.co
            weights=sorted([(g.weight,g.group) for g in u.groups],reverse=True)+[(0,0),(0,0)]
            (w1,a),(w2,b)=weights[:2]
            arm=a in [6,7,8,12,13,14]
            color=0
            if not arm and y<1.014:color=3 if y<.158 else 2
            elif (not arm and y<1.513) or (arm and y>1.31):color=1
            if y>1.71-.37*z or (y>1.592 and z>0):color=4
            if z<-.077 and 1.56<y<1.607 and abs(x)<.071:color=5
            if z<-.121 and 1.60<y<1.631 and abs(x)<.037:color=6
            if y>1.509 and y<1.59 and abs(x)>.074:color=1
            verts.append((u.co,u.normal,color,a,b,w1/max(w1+w2,.0001)))
        output(name,verts,[tuple(t.vertices) for t in m.loop_triangles])
humanoid()
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(Path('build/CarConcept.glb').absolute()))
for name,amount in [('GT',.38),('GT-mid',.15),('GT-far',.045)]:
    result=[];idx=[]
    for o in list(bpy.context.scene.objects):
        if o.type!='MESH' or any(a in o.name.lower() for a in ['emblem','license','logo','wipers','pedal','axle','engine','steering']):continue
        me=decimate(o,amount if len(o.data.vertices)>150 else .99)
        me.calc_loop_triangles()
        matrix=o.matrix_world;nn=matrix.to_3x3().inverted().transposed()
        mapped={}
        for tri in me.loop_triangles:
            mat=me.materials[tri.material_index].name
            channel=next((x for text,x in [('Paint 1',0),('Paint 2',1),('Glass',2),('BrakeLight',3),('Brakelight',3),('Headlight',4),('Signallight',5),('Rim',6),('Tire',7),('Disc',8),('Brake',9),('Mirror',10),('Interior 3',11)] if mat.startswith(text)),12)
            t=[]
            for k in tri.vertices:
                if (k,channel) not in mapped:
                    u=me.vertices[k];x,y,z=matrix@u.co;n=nn@u.normal;n.normalize()
                    # Vehicle-local wheels and animated door groups.
                    part=(1+int(x<0)+2*int(y>0)) if 6<=channel<=9 else 5 if 'Door' in o.name and x<0 else 0
                    mapped[k,channel]=len(result)
                    result.append(((-x,z,y+.09),(-n.x,n.z,n.y),channel,part,0,1))
                t.append(mapped[k,channel])
            idx.append(t)
    output(name,result,idx)
# RGBM radiance atlas, linear space.
img=bpy.data.images.load(str((root/'venice_sunset_1k.hdr').absolute()))
print('HDR',list(img.size))
pixels=np.array(img.pixels[:]).reshape((img.size[1],img.size[0],4))[:,:,:3]
for mode,step in [('day',1),('day-mid',2)]:
    q=pixels[::step,::step]
    print('max',np.unravel_index(q[:,:,0].argmax(),q.shape[:2]))
    rng=np.clip(np.ceil(q.max(axis=2)*255/8),1,255)[:,:,None]
    col=np.clip(255*255*q/(rng*8),0,255)
    (dest/mode).write_bytes(np.concatenate((col,rng),axis=2).astype('uint8').tobytes())

