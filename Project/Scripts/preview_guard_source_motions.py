import bpy, json, math
from pathlib import Path
from mathutils import Vector
root=Path(r'D:/Portfolio/UnrealProjects/MMO')
out=root/'Docs/Combat/GuardPlan/SourcePreview';out.mkdir(parents=True,exist_ok=True)
names=['Great Sword Blocking','Great Sword Blocking Idle','Great Sword Walk','Great Sword Strafe','Great Sword Kick','Great Sword Side Kick']
report=[]
for index,name in enumerate(names):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(Path(r'D:/Portfolio/UnrealProjects/Animations')/(name+'.fbx')))
    rigs=[o for o in bpy.context.scene.objects if o.type=='ARMATURE']
    rig=rigs[0]
    action=rig.animation_data.action
    start,end=map(int,action.frame_range)
    scene=bpy.context.scene
    fps=scene.render.fps/scene.render.fps_base
    keys=[b.name for b in rig.pose.bones if any(t in b.name for t in ['Hips','Spine','Neck','Head','Shoulder','Arm','Hand','UpLeg','Leg','Foot','ToeBase']) and not any(t in b.name for t in ['Index','Thumb','Middle','Ring','Pinky','End'])]
    samples=[]
    for frame in range(start,end+1):
        scene.frame_set(frame)
        positions={k:list(rig.matrix_world@rig.pose.bones[k].head) for k in keys}
        samples.append(positions)
    frame=start+int((end-start)*(.45 if index<4 else .5))
    if index>=4:
        feet=[k for k in keys if k.endswith('Foot')]
        if feet:
            peak=max(range(len(samples)),key=lambda i:max(samples[i][k][2] for k in feet))
            frame=start+peak
    scene.frame_set(frame)
    meshes=[o for o in scene.objects if o.type=='MESH']
    deps=bpy.context.evaluated_depsgraph_get()
    coords=[o.evaluated_get(deps).matrix_world@Vector(c) for o in meshes for c in o.evaluated_get(deps).bound_box]
    lo=Vector([min(c[i] for c in coords) for i in range(3)]);hi=Vector([max(c[i] for c in coords) for i in range(3)])
    center=(lo+hi)*.5
    height=hi.z-lo.z
    for obj in meshes:
        obj.data.materials.clear()
        mat=bpy.data.materials.get('Preview') or bpy.data.materials.new('Preview')
        mat.diffuse_color=(.53,.59,.67,1);mat.use_nodes=True
        bs=mat.node_tree.nodes.get('Principled BSDF');bs.inputs['Base Color'].default_value=(.53,.59,.67,1);bs.inputs['Roughness'].default_value=.72
        obj.data.materials.append(mat)
        for poly in obj.data.polygons: poly.material_index=0
    bpy.ops.object.camera_add(location=center+Vector((height*1.35,-height*2.3,height*.7)))
    camera=bpy.context.object;camera.rotation_euler=(center-camera.location).to_track_quat('-Z','Y').to_euler();camera.data.type='ORTHO';camera.data.ortho_scale=max(height*1.3,(hi-lo).length*1.05);scene.camera=camera
    for position,power in [((height*2,-height*2,height*3),1000),((-height*2,-height,height*1.5),600)]:
        bpy.ops.object.light_add(type='AREA',location=center+Vector(position));light=bpy.context.object;light.data.energy=power;light.data.shape='DISK';light.data.size=height*2
    scene.world=bpy.data.worlds.new('World');scene.world.use_nodes=True;scene.world.node_tree.nodes['Background'].inputs[0].default_value=(.045,.06,.09,1);scene.world.node_tree.nodes['Background'].inputs[1].default_value=.6
    scene.render.engine='CYCLES';scene.cycles.samples=12;scene.cycles.use_denoising=True
    scene.render.resolution_x=512;scene.render.resolution_y=512;scene.render.resolution_percentage=100
    scene.render.filepath=str(out/(str(index)+'.png'));scene.render.image_settings.file_format='PNG'
    bpy.ops.render.render(write_still=True)
    entry={'name':name,'fps':fps,'start':start,'end':end,'seconds':(end-start)/fps,'pose_frame':frame,'meshes':[o.name for o in meshes],'bones':keys,'parents':{k:(rig.pose.bones[k].parent.name if rig.pose.bones[k].parent else None) for k in keys},'samples':samples}
    report.append(entry)
    (out/'clips.json').write_text(json.dumps(report,ensure_ascii=False),encoding='utf-8')
    print('GUARD_SOURCE_PREVIEW',name,entry['seconds'],flush=True)
