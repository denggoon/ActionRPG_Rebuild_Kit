"""현재 NPC의 정점·재질을 보존하고 체형에 맞춘 대기·인사용 골격을 만든다."""
import bpy,json,math
import numpy as np
from pathlib import Path
from mathutils import Vector
root=Path('D:/Portfolio/UnrealProjects/MMO')
profiles={
 'Blacksmith':dict(hip=.49,chest=.68,neck=.81,head=.86,shoulder=.18,elbow=.33,wrist=.45,armz=.75,drop=.07,leg=.09),
 'Guard':dict(hip=.49,chest=.68,neck=.79,head=.85,shoulder=.16,elbow=.25,wrist=.33,armz=.74,drop=.10,leg=.085),
 'Market':dict(hip=.47,chest=.65,neck=.78,head=.85,shoulder=.14,elbow=.26,wrist=.35,armz=.72,drop=.01,leg=.065),
 'Innkeeper':dict(hip=.47,chest=.66,neck=.79,head=.85,shoulder=.18,elbow=.33,wrist=.45,armz=.73,drop=.02,leg=.075),
 'Child':dict(hip=.50,chest=.64,neck=.74,head=.81,shoulder=.105,elbow=.18,wrist=.25,armz=.68,drop=.18,leg=.055),
}
report={}
for name,p in profiles.items():
    bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete(use_global=False)
    bpy.ops.import_scene.gltf(filepath=str(root/'Import/NPCAnimation'/f'{name}.glb'))
    mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH')
    bpy.ops.object.select_all(action='DESELECT'); mesh.select_set(True); bpy.context.view_layer.objects.active=mesh
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    h=max(v.co.z for v in mesh.data.vertices); mesh.name='SK_'+name
    points={'Hips':(0,0,p['hip']),'Spine':(0,0,p['hip']+.07),'Spine1':(0,0,(p['hip']+p['chest'])/2+.025),'Spine2':(0,0,p['chest']), 'Neck':(0,0,p['neck']),'Head':(0,0,p['head']),'HeadTop_End':(0,0,.98)}
    parents={'Spine':'Hips','Spine1':'Spine','Spine2':'Spine1','Neck':'Spine2','Head':'Neck','HeadTop_End':'Head'}
    for side,s in [('Left',1),('Right',-1)]:
        points.update({side+'Shoulder':(s*.06,0,p['armz']),side+'Arm':(s*p['shoulder'],0,p['armz']),side+'ForeArm':(s*p['elbow'],0,p['armz']-p['drop']*.5),side+'Hand':(s*p['wrist'],0,p['armz']-p['drop']),side+'HandEnd':(s*(p['wrist']+.035),0,p['armz']-p['drop']-.025),side+'UpLeg':(s*p['leg'],0,p['hip']),side+'Leg':(s*p['leg'],-.012,.245 if name!='Child' else .22),side+'Foot':(s*p['leg'],0,.065),side+'ToeBase':(s*p['leg'],-.07,.025),side+'ToeEnd':(s*p['leg'],-.13,.025)})
        for child,parent in [('Shoulder','Spine2'),('Arm','Shoulder'),('ForeArm','Arm'),('Hand','ForeArm'),('HandEnd','Hand'),('UpLeg','Hips'),('Leg','UpLeg'),('Foot','Leg'),('ToeBase','Foot'),('ToeEnd','ToeBase')]: parents[side+child]=parent if parent in ['Spine2','Hips'] else side+parent
    arm=bpy.data.objects.new('Rig_'+name,bpy.data.armatures.new('Rig_'+name)); bpy.context.collection.objects.link(arm); bpy.context.view_layer.objects.active=arm; arm.select_set(True); mesh.select_set(False)
    bpy.ops.object.mode_set(mode='EDIT')
    for key,co in points.items():
        b=arm.data.edit_bones.new(key); b.head=Vector(co)*h
        children=[k for k,v in parents.items() if v==key]
        tail=points[children[0]] if children else (co[0],co[1],co[2]+.025)
        b.tail=Vector(tail)*h
        if key in parents: b.parent=arm.data.edit_bones[parents[key]]
    bpy.ops.object.mode_set(mode='OBJECT')
    mesh.select_set(True)
    method='anatomical_envelopes'
    # 팔·몸통·다리의 영향 범위를 나눠 인접한 다른 부위가 옷을 끌어당기지 않게 한다.
    bones=[b for b in arm.data.bones if not b.name.endswith(('End','_End'))]
    for b in bones:
        if b.name not in mesh.vertex_groups: mesh.vertex_groups.new(name=b.name)
    missing=0
    for v in mesh.data.vertices:
        weights=[(mesh.vertex_groups[g.group].name,g.weight) for g in v.groups if mesh.vertex_groups[g.group].name in arm.data.bones and g.weight>.00001]
        if not weights:
            missing+=1; distances=[]
            side='Left' if v.co.x>=0 else 'Right'
            if abs(v.co.x)>h*(.17 if name=='Child' else .145) and v.co.z>h*(.43 if name=='Child' else .60):
                allowed=[side+'Arm',side+'ForeArm',side+'Hand']
            elif v.co.z>h*(p['neck']-.03): allowed=['Neck','Head']
            elif v.co.z>h*(p['hip']+.02): allowed=['Hips','Spine','Spine1','Spine2']
            elif v.co.z>h*(p['hip']-.06): allowed=['Hips','Spine',side+'UpLeg']
            else: allowed=[side+'UpLeg',side+'Leg',side+'Foot',side+'ToeBase']
            for b in bones:
                if b.name not in allowed: continue
                a=b.head_local; d=b.tail_local-a; t=max(0,min(1,(v.co-a).dot(d)/max(d.length_squared,1e-8)))
                distances.append(((v.co-a-d*t).length,b.name))
            distances.sort(); weights=[(key,1/max(d,.008)**4) for d,key in distances[:3]]
        if name!='Child':
            arm_factor=max(0,min(1,(abs(v.co.x)/h-.095)/.105))*max(0,min(1,(v.co.z/h-.55)/.12))
            weighted=[]
            for b in bones:
                a=b.head_local; d=b.tail_local-a; t=max(0,min(1,(v.co-a).dot(d)/max(d.length_squared,1e-8)))
                distance=(v.co-a-d*t).length
                is_arm=any(word in b.name for word in ['Shoulder','Arm','Hand'])
                factor=arm_factor if is_arm else 1-arm_factor
                weighted.append((max(.0001,factor)/max(distance,.008)**4,b.name))
            weighted.sort(reverse=True); weights=[(key,value) for value,key in weighted[:4]]
        # 얼굴과 투구는 목 관절 위에서 하나의 단단한 덩어리로 유지한다.
        if v.co.z>h*(p['neck']+.025): weights=[('Head',1)]
        if name=='Child' and .48<v.co.z<1.04 and abs(v.co.x)<(.32 if v.co.z>.82 else .48):
            # 스커트 둘레에 같은 다리 혼합을 써서 앉을 때 좌우 천이 갈라지지 않게 한다.
            amount=max(0,min(.95,(1.04-v.co.z)/.30))
            weights=[('Hips',1-amount),('LeftUpLeg',amount*.5),('RightUpLeg',amount*.5)]
        total=sum(w for _,w in weights)
        for g in mesh.vertex_groups: g.remove([v.index]) if any(x.group==g.index for x in v.groups) else None
        for key,w in weights: mesh.vertex_groups[key].add([v.index],w/total,'REPLACE')
    if not any(m.type=='ARMATURE' for m in mesh.modifiers):
        mod=mesh.modifiers.new('NPC 골격','ARMATURE'); mod.object=arm
    mesh.parent=arm
    bpy.context.view_layer.objects.active=mesh
    bpy.ops.object.vertex_group_limit_total(limit=4); bpy.ops.object.vertex_group_normalize_all(lock_active=False)
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'Import/NPCAnimation'/f'{name}-rigged.blend'))
    bpy.ops.object.select_all(action='DESELECT'); mesh.select_set(True); arm.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(root/'Import/NPCAnimation'/f'SK_{name}.fbx'),use_selection=True,object_types={'MESH','ARMATURE'},add_leaf_bones=False,bake_anim=False,axis_forward='-Y',axis_up='Z',apply_unit_scale=True,path_mode='STRIP')
    report[name]={'height':h,'vertices':len(mesh.data.vertices),'fallback_vertices':missing,'method':method,'bones':{b.name:list(b.head_local) for b in arm.data.bones}}
(root/'Docs/Characters/NPCAnimation/rigging.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('NPC_RIGGING_OK')
