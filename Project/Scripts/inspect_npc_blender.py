"""내보낸 NPC의 좌표와 골격을 별도 Blender에서 점검한다."""
import bpy, json
from pathlib import Path
from mathutils import Vector
root=Path('D:/Portfolio/UnrealProjects/MMO')
bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete(use_global=False)
report={}
for i,name in enumerate(['MixamoReference','Blacksmith','Guard','Market','Innkeeper','Child']):
    before=set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=str(root/'Import/NPCAnimation'/f'{name}.glb'))
    objects=set(bpy.data.objects)-before
    meshes=[o for o in objects if o.type=='MESH']
    vertices=[o.matrix_world@v.co for o in meshes for v in o.data.vertices]
    report[name]={'bounds':[[min(v[k] for v in vertices),max(v[k] for v in vertices)] for k in range(3)],'meshes':[(o.name,len(o.data.vertices)) for o in meshes]}
    for o in objects:
        if o.type=='ARMATURE':
            report[name]['bones']={b.name:[list(o.matrix_world@b.head_local),list(o.matrix_world@b.tail_local)] for b in o.data.bones}
    # 전체 모습을 같은 크기로 비교한다.
    for o in objects:
        if not o.parent: o.location.x+=i*2.5
(root/'Docs/Characters/NPCAnimation/blender-inspection.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
bpy.ops.object.camera_add(location=(6,-15,3))
camera=bpy.context.object; camera.rotation_euler=(Vector((6,0,1))-camera.location).to_track_quat('-Z','Y').to_euler(); camera.data.type='ORTHO'; camera.data.ortho_scale=16
scene=bpy.context.scene; scene.camera=camera
scene.render.engine='BLENDER_WORKBENCH'; scene.display.shading.light='STUDIO'; scene.display.shading.color_type='MATERIAL'
scene.render.resolution_x=2200; scene.render.resolution_y=650; scene.render.resolution_percentage=100
scene.render.filepath=str(root/'Docs/Characters/NPCAnimation/source-lineup.png')
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Import/NPCAnimation/source-inspection.blend'))
bpy.ops.render.render(write_still=True)
