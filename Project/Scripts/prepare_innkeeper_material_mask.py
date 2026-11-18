"""원본 정점·UV·골격을 보존하고 머리와 피부를 구분하는 정점 마스크만 추가한다."""
import bpy,json,hashlib,math,sys
import numpy as np
from pathlib import Path
from mathutils import Vector
from mathutils.bvhtree import BVHTree
ROOT=Path('D:/Portfolio/UnrealProjects/MMO');WORK=ROOT/'Import/InnkeeperTextureRepair';OUT=ROOT/'Docs/Characters/NPCAnimation/HairRepair'
WORK.mkdir(parents=True,exist_ok=True);OUT.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.open_mainfile(filepath=str(ROOT/'Import/NPCAnimation/Innkeeper-rigged.blend'))
mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH')
rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE');rig.data.pose_position='REST'
bvh=BVHTree.FromPolygons([v.co for v in mesh.data.vertices],[list(p.vertices) for p in mesh.data.polygons])
def smooth(a,b,v):
    t=min(1,max(0,(v-a)/(b-a)));return t*t*(3-2*t)
c=mesh.data.color_attributes.new(name='HairSurface',type='FLOAT_COLOR',domain='POINT')
for i,(x,y,z) in enumerate(v.co for v in mesh.data.vertices):
    line=float(np.interp(x,[-.16,-.12,-.105,-.085,-.055,-.025,.025,.06,.09,.11,.16],[1.709,1.712,1.745,1.777,1.811,1.835,1.834,1.813,1.778,1.718,1.709]))
    line=line*(1-smooth(-.045,.015,y))+1.715*smooth(-.045,.015,y)
    line=line*(1-smooth(.035,.10,y))+1.640*smooth(.035,.10,y)
    hair=smooth(.002,.005,z-line) if z>1.6 else 0
    if -.060<x<-.012 and 1.762<z<1.842 and y<-.085:
        hit,_,_,_=bvh.ray_cast(Vector((-x,-.4,z)),Vector((0,1,0)))
        center=float(np.interp(z,[1.762,1.768,1.780,1.794,1.809,1.824,1.842],[-.048,-.043,-.035,-.031,-.027,-.027,-.033]))
        if hit is not None:
            hair=max(hair,smooth(.008,.012,hit.y-y)*(1-smooth(.009,.013,abs(x-center))))
    if abs(x)>.11 and 0<y<.12:
        hair*=smooth(1.712,1.722,z)
    skin=0.0
    if -.075<x<-.005 and y<-.06:
        skin=smooth(1.775,1.784,z)*(1-smooth(1.828,1.84,z))
    if abs(x)>.11 and -.03<y<.095:
        skin=max(skin,smooth(1.65,1.66,z)*(1-smooth(1.72,1.735,z)))
    c.data[i].color=(hair,skin,0,0)
mesh.data.color_attributes.active_color=c
mesh.data.color_attributes.render_color_index=mesh.data.color_attributes.find(c.name)
# 머티리얼 구분값 이외의 원본 데이터는 바이트 단위로 확인한다.
original=mesh.data.materials[0]
positions=np.array([v.co[:] for v in mesh.data.vertices],dtype=np.float32)
uvs=[np.array([d.uv[:] for d in layer.data],dtype=np.float32) for layer in mesh.data.uv_layers]
weights=[[(g.group,g.weight) for g in v.groups] for v in mesh.data.vertices]
report={'vertices':len(mesh.data.vertices),'polygons':len(mesh.data.polygons),'positions_sha256':hashlib.sha256(positions.tobytes()).hexdigest(),'uv_sha256':[hashlib.sha256(u.tobytes()).hexdigest() for u in uvs],'weights_sha256':hashlib.sha256(json.dumps(weights).encode()).hexdigest(),'hair_vertices':sum(d.color[0]>.01 for d in c.data),'skin_vertices':sum(d.color[1]>.01 for d in c.data),'geometry_modified':False}
(OUT/'material-mask.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
bpy.ops.wm.save_as_mainfile(filepath=str(WORK/'Innkeeper-MaterialMask.blend'))
if '--no-preview' in sys.argv:
    print('MATERIAL_MASK_PREPARED',json.dumps(report))
    sys.exit(0)

# 표시용 머티리얼은 게임에서 사용하는 색 보정 수식과 동일하게 구성한다.
material=original.copy();mesh.data.materials[0]=material
nodes=material.node_tree.nodes;links=material.node_tree.links
bsdf=next(n for n in nodes if n.type=='BSDF_PRINCIPLED');source=bsdf.inputs['Base Color'].links[0].from_socket
vc=nodes.new('ShaderNodeVertexColor');vc.layer_name=c.name
sep=nodes.new('ShaderNodeSeparateColor');links.new(source,sep.inputs[0])
mask=nodes.new('ShaderNodeSeparateColor');links.new(vc.outputs['Color'],mask.inputs[0])
def mathnode(op,a,b=None):
    n=nodes.new('ShaderNodeMath');n.operation=op
    for i,value in enumerate([a,b] if b is not None else [a]):
        if hasattr(value,'node'):links.new(value,n.inputs[i])
        else:n.inputs[i].default_value=value
    return n.outputs[0]
def smoothnode(a,b,value):
    n=nodes.new('ShaderNodeMapRange');n.interpolation_type='SMOOTHSTEP';n.clamp=True
    links.new(value,n.inputs['Value']);n.inputs['From Min'].default_value=a;n.inputs['From Max'].default_value=b
    return n.outputs['Result']
r,g,b=sep.outputs[:3]
rg=mathnode('DIVIDE',r,mathnode('MAXIMUM',g,.00001));gb=mathnode('DIVIDE',g,mathnode('MAXIMUM',b,.00001))
peach=mathnode('MULTIPLY',smoothnode(1.15,1.42,rg),smoothnode(1.1,1.4,gb))
peach=mathnode('MULTIPLY',peach,smoothnode(.20,.5,r));factor=mathnode('MULTIPLY',peach,mask.outputs['Red'])
tint=nodes.new('ShaderNodeMixRGB');tint.blend_type='MULTIPLY';tint.inputs[0].default_value=1;links.new(source,tint.inputs[1]);tint.inputs[2].default_value=(.22,.29,.36,1)
mix=nodes.new('ShaderNodeMixRGB');links.new(factor,mix.inputs[0]);links.new(source,mix.inputs[1]);links.new(tint.outputs[0],mix.inputs[2])
dark=mathnode('SUBTRACT',1,smoothnode(.35,.70,r))
restore=mathnode('MULTIPLY',mask.outputs['Green'],dark);restore=mathnode('MULTIPLY',restore,mathnode('SUBTRACT',1,mask.outputs['Red']))
skinmix=nodes.new('ShaderNodeMixRGB');links.new(restore,skinmix.inputs[0]);links.new(mix.outputs[0],skinmix.inputs[1]);skinmix.inputs[2].default_value=(.95,.59,.375,1)
links.new(skinmix.outputs[0],bsdf.inputs['Base Color'])
scene=bpy.context.scene;scene.render.engine='CYCLES';scene.cycles.samples=12;scene.cycles.use_denoising=True
scene.render.resolution_x=900;scene.render.resolution_y=900;scene.render.resolution_percentage=100
scene.world.color=(.28,.28,.28);scene.view_settings.view_transform='Standard';scene.view_settings.look='None';scene.view_settings.exposure=-.6
for loc,energy in [((-2,-3,4),150),((2,-2,2),70),((0,2,3),90)]:
    bpy.ops.object.light_add(type='AREA',location=loc);light=bpy.context.object;light.data.energy=energy;light.data.size=3;light.rotation_euler=(Vector((0,0,1.7))-light.location).to_track_quat('-Z','Y').to_euler()
h=max(v.co.z for v in mesh.data.vertices);center=Vector((0,0,h*.88))
for name,direction in [('Front',(.1,-2,.04)),('Left',(-1,-1.7,.04)),('Right',(1,-1.7,.04)),('Back',(0,2,.04))]:
    bpy.ops.object.camera_add(location=center+Vector(direction)*h);cam=bpy.context.object;cam.rotation_euler=(center-cam.location).to_track_quat('-Z','Y').to_euler();cam.data.type='ORTHO';cam.data.ortho_scale=h*.35;scene.camera=cam
    for label,mat in [('Before',original),('Material',material)]:
        mesh.data.materials[0]=mat;scene.render.filepath=str(OUT/(label+name+'.png'));bpy.ops.render.render(write_still=True)
print('MATERIAL_MASK_PREPARED',json.dumps(report))
