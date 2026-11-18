"""원본 머리 형상과 현재 리깅의 머리 가중치를 저장 없이 비교한다."""
import bpy,json
from pathlib import Path
from mathutils import Vector
root=Path('D:/Portfolio/UnrealProjects/MMO')
out=root/'Saved/InnkeeperHairReview'
out.mkdir(parents=True,exist_ok=True)
results={}
for label in ('Original','Rigged'):
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete(use_global=False)
    if label=='Original':
        bpy.ops.import_scene.gltf(filepath=str(root/'Import/NPCAnimation/Innkeeper.glb'))
    else:
        bpy.ops.wm.open_mainfile(filepath=str(root/'Import/NPCAnimation/Innkeeper-rigged.blend'))
    meshes=[o for o in bpy.context.scene.objects if o.type=='MESH']
    mesh=max(meshes,key=lambda o:len(o.data.vertices))
    points=[mesh.matrix_world@v.co for v in mesh.data.vertices]
    low=min(v.z for v in points)
    high=max(v.z for v in points)
    height=high-low
    non_head=[]
    for vertex,point in zip(mesh.data.vertices,points):
        if point.z>low+height*.88:
            weights=[(mesh.vertex_groups[g.group].name,g.weight) for g in vertex.groups]
            if label=='Rigged' and any(name!='Head' and weight>.0001 for name,weight in weights):
                non_head.append(vertex.index)
    results[label]={'vertices':len(mesh.data.vertices),'head_non_head_weights':len(non_head),'height':height}
    scene=bpy.context.scene
    scene.render.engine='BLENDER_WORKBENCH'
    scene.display.shading.light='STUDIO'
    scene.display.shading.color_type='MATERIAL'
    scene.display.shading.show_shadows=True
    scene.display.shading.show_cavity=True
    scene.render.resolution_x=900
    scene.render.resolution_y=900
    scene.render.resolution_percentage=100
    arm=next((o for o in bpy.context.scene.objects if o.type=='ARMATURE'),None)
    if arm:
        arm.data.pose_position='REST'
    center=Vector((0,0,low+height*.88))
    bpy.ops.object.camera_add(location=center+Vector((height*.10,-height*2,height*.04)))
    camera=bpy.context.object
    camera.rotation_euler=(center-camera.location).to_track_quat('-Z','Y').to_euler()
    camera.data.type='ORTHO'
    camera.data.ortho_scale=height*.35
    scene.camera=camera
    scene.render.filepath=str(out/(label+'.png'))
    bpy.ops.render.render(write_still=True)
    if label=='Original':
        scene.display.shading.color_type='TEXTURE'
        scene.render.filepath=str(out/'OriginalTextured.png')
        bpy.ops.render.render(write_still=True)
(out/'inspection.json').write_text(json.dumps(results,ensure_ascii=False,indent=2),encoding='utf-8')
