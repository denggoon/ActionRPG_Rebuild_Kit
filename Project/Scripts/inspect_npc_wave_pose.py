"""손을 가장 높이 든 순간의 인사 자세를 원본과 비교한다."""
import bpy,json
from pathlib import Path
from mathutils import Vector
root=Path('D:/Portfolio/UnrealProjects/MMO');out=root/'Saved/NpcWaveReview';out.mkdir(exist_ok=True)
report={};scene=bpy.context.scene
for label in ['Source','Market','Innkeeper','Guard','Blacksmith']:
    bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
    bpy.ops.import_scene.gltf(filepath=str(root/'Import/NPCAnimation'/(label+'_Waving.glb')))
    rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
    start,end=rig.animation_data.action.frame_range;best=None
    for i in range(33):
        frame=start+(end-start)*i/32;scene.frame_set(int(frame),subframe=frame%1)
        for side in ['Left','Right']:
            hand=rig.matrix_world@rig.pose.bones[side+'Hand'].matrix.translation
            if best is None or hand.z>best[0]:best=(hand.z,frame,side)
    scene.frame_set(int(best[1]),subframe=best[1]%1)
    bones={name:list(rig.matrix_world@rig.pose.bones[name].matrix.translation) for name in ['Head','Neck','LeftArm','RightArm','LeftForeArm','RightForeArm','LeftHand','RightHand']}
    report[label]={'peak_frame':best[1],'raised_side':best[2],'bones':bones}
    scene.render.engine='BLENDER_WORKBENCH';scene.display.shading.light='STUDIO';scene.display.shading.color_type='MATERIAL'
    scene.render.resolution_x=800;scene.render.resolution_y=900;scene.render.resolution_percentage=100
    for view,location in [('front',(0,-4,1.05)),('oblique',(2.8,-4,1.2))]:
        bpy.ops.object.camera_add(location=location);camera=bpy.context.object;camera.rotation_euler=(Vector((0,0,1.05))-camera.location).to_track_quat('-Z','Y').to_euler();camera.data.type='ORTHO';camera.data.ortho_scale=2.1;scene.camera=camera
        scene.render.filepath=str(out/(label+'-'+view+'.png'));bpy.ops.render.render(write_still=True)
(out/'report.json').write_text(json.dumps(report,indent=2),encoding='utf-8')

