"""원본 표면·UV·재질을 보존하고 위드 체형별 골격과 가중치를 만든다."""
import bpy,json,math,heapq,sys
import numpy as np
from pathlib import Path
from mathutils import Vector

root=Path('D:/Portfolio/UnrealProjects/MMO')
source=Path('D:/Portfolio/UnrealProjects/MMO_Unreal/Resources/Models/chr_With')
output=root/'Import/With';output.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.open_mainfile(filepath=str(root/'Import/SecondaryMotion/Seoyoon_Source.blend'))
donor=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
orientations={b.name:(donor.matrix_world@b.matrix_local).to_quaternion().to_matrix().to_4x4() for b in donor.data.bones}
report=json.loads((root/'Docs/Characters/With/rigging-report.json').read_text(encoding='utf-8')) if (root/'Docs/Characters/With/rigging-report.json').exists() else {}
variants=['3_5'] if '--variant=3_5' in sys.argv else ['3_5','4_0','4_3','4_5']
for suffix in variants:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(source/f'SM_Character_{suffix}.fbx'),use_anim=False)
    mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH')
    bpy.context.view_layer.objects.active=mesh;mesh.select_set(True)
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    coords=np.array([v.co[:] for v in mesh.data.vertices]);low=coords.min(0);high=coords.max(0)
    # 현재 PC의 172cm 메시와 같은 단위로 만들고 런타임의 기존 1.6 배율을 유지한다.
    height=172.0;factor=height/(high[2]-low[2])
    for v in mesh.data.vertices:
        v.co=(v.co-Vector((0,0,float(low[2]))))*factor
    verts=np.array([v.co[: ] for v in mesh.data.vertices])/height
    slots={}
    for polygon in mesh.data.polygons:
        for index in polygon.vertices:
            slots[index]=mesh.material_slots[polygon.material_index].material.name.lower()
    # 공간상 가까운 코트 밑단이 손에 붙지 않도록 표면을 따라 잰 거리를 사용한다.
    upper={i for i in slots if 'up' in slots[i]};adj={i:[] for i in upper};weld={}
    for i in upper:
        key=tuple(round(float(c),5) for c in verts[i])
        if key in weld:
            j=weld[key];adj[i].append((j,0));adj[j].append((i,0))
        else:weld[key]=i
    for edge in mesh.data.edges:
        a,b=edge.vertices
        if a in upper and b in upper:
            distance=float(np.linalg.norm(verts[a]-verts[b]));adj[a].append((b,distance));adj[b].append((a,distance))
    def geodesic(seed):
        distances={i:0.0 for i in seed};queue=[(0.0,i) for i in seed];heapq.heapify(queue)
        while queue:
            distance,i=heapq.heappop(queue)
            if distance>distances[i]:continue
            for j,length in adj[i]:
                candidate=distance+length
                if candidate<distances.get(j,float('inf')):
                    distances[j]=candidate;heapq.heappush(queue,(candidate,j))
        return distances
    arm_distance=geodesic([i for i in upper if abs(verts[i,0])>.14 and .4<verts[i,2]<.58])
    body_distance=geodesic([i for i in upper if abs(verts[i,0])<.075 and .38<verts[i,2]<.65])
    face=verts[[i for i in slots if 'face' in slots[i]]]
    neck=float(face[:,2].min())+.035
    shoulder=neck-.055;hip=.448;elbow=(shoulder+.405)*.5
    # 체형별 얼굴/목 경계로 상체를 맞추며 원본 정점은 이동하지 않는다.
    points={'Hips':(0,.005,hip),'Spine02':(0,0,.505),'Spine01':(0,0,.58),'Spine':(0,0,shoulder-.025),'neck':(0,0,neck),'Head':(0,0,neck+.045),'HeadTop_End':(0,0,.97),'headfront':(0,-.10,neck+.08)}
    if suffix=='3_5':
        span=points['Spine'][2]-hip
        points['Spine02']=(0,0,hip+span/3)
        points['Spine01']=(0,0,hip+span*2/3)
    assert all(points[a][2]<points[b][2] for a,b in zip(['Hips','Spine02','Spine01','Spine','neck'],['Spine02','Spine01','Spine','neck','Head'])),suffix
    parents={'Spine02':'Hips','Spine01':'Spine02','Spine':'Spine01','neck':'Spine','Head':'neck','HeadTop_End':'Head','headfront':'Head'}
    for side,s in [('Left',1),('Right',-1)]:
        points.update({side+'Shoulder':(s*.045,0,shoulder),side+'Arm':(s*.105,0,shoulder),side+'ForeArm':(s*.143,-.005,elbow),side+'Hand':(s*.154,-.008,.405),side+'HandEnd':(s*.154,-.012,.352),side+'UpLeg':(s*.075,.005,hip),side+'Leg':(s*.088,-.012,.267),side+'Foot':(s*.092,.015,.102),side+'ToeBase':(s*.093,-.055,.04),side+'ToeEnd':(s*.093,-.095,.035)})
        for child,parent in [('Shoulder','Spine'),('Arm','Shoulder'),('ForeArm','Arm'),('Hand','ForeArm'),('HandEnd','Hand'),('UpLeg','Hips'),('Leg','UpLeg'),('Foot','Leg'),('ToeBase','Foot'),('ToeEnd','ToeBase')]:
            parents[side+child]=parent if parent in ['Spine','Hips'] else side+parent
    arm=bpy.data.objects.new('Armature',bpy.data.armatures.new('With_'+suffix));bpy.context.collection.objects.link(arm)
    bpy.context.view_layer.objects.active=arm;mesh.select_set(False);arm.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    for name,p in points.items():
        bone=arm.data.edit_bones.new(name);position=Vector(p)*height
        children=[n for n,parent in parents.items() if parent==name]
        length=(Vector(points[children[0]])*height-position).length if children else height*.025
        if name in orientations:
            matrix=orientations[name].copy();matrix.translation=position;bone.matrix=matrix;bone.length=max(length,1)
        else:
            bone.head=position;bone.tail=position+Vector((0,0,max(length,1)))
        if name in parents:
            bone.parent=arm.data.edit_bones[parents[name]]
    bpy.ops.object.mode_set(mode='OBJECT')
    ends={name:Vector(points[next((n for n,p in parents.items() if p==name),name)]) for name in points}
    ends['LeftHand']=Vector(points['LeftHandEnd']);ends['RightHand']=Vector(points['RightHandEnd'])
    for name in points:
        mesh.vertex_groups.new(name=name)
    counts={};maximum=0
    def smooth(a,b,x):
        t=max(0,min(1,(x-a)/(b-a)));return t*t*(3-2*t)
    for v,co in zip(mesh.data.vertices,verts):
        x,y,z=map(float,co);side='Left' if x>=0 else 'Right';material=slots[v.index]
        if 'hair' in material or ('face' in material and z>neck+.025):
            weights=[('Head',1)]
        elif 'face' in material:
            t=smooth(neck-.025,neck+.04,z);weights=[('neck',1-t),('Head',t)]
        else:
            arm_amount=smooth(.095,.13,abs(x))*(1-smooth(shoulder-.005,shoulder+.035,z)) if 'up' in material else 0
            if v.index in arm_distance and v.index in body_distance:
                arm_amount=smooth(-.025,.025,body_distance[v.index]-arm_distance[v.index])
            torso=['Hips','Spine02','Spine01','Spine','neck'] if z>hip else ['Hips',side+'UpLeg',side+'Leg',side+'Foot',side+'ToeBase']
            if 'up' in material and z<hip+.035:
                torso=['Hips','Spine02']
            candidates=torso+([side+'Shoulder',side+'Arm',side+'ForeArm',side+'Hand'] if 'up' in material else [])
            weighted=[]
            for name in candidates:
                a=Vector(points[name]);d=ends[name]-a
                t=max(0,min(1,(Vector(co)-a).dot(d)/max(d.length_squared,1e-8)))
                distance=(Vector(co)-a-d*t).length
                is_arm=name.endswith(('Shoulder','Arm','Hand'))
                region=arm_amount if is_arm else 1-arm_amount
                weight=region/max(distance,.009)**4
                weighted.append((weight,name))
            weighted.sort(reverse=True);weights=[(n,w) for w,n in weighted[:4] if w>1e-8]
            # 발등과 장식이 발목 움직임으로 분리되지 않게 발 앞부분을 묶는다.
            if 'lo' in material and z<.09:
                weights=[(side+'Foot',1)]
        total=sum(w for _,w in weights);assert total>0
        maximum=max(maximum,len(weights))
        for name,weight in weights:
            mesh.vertex_groups[name].add([v.index],weight/total,'REPLACE');counts[name]=counts.get(name,0)+1
    mesh.name='SK_With_'+suffix
    mesh.shape_key_add(name='Basis')
    grip=mesh.shape_key_add(name='GuardHandGrip')
    for v,co in zip(mesh.data.vertices,verts):
        hand_weight=sum(g.weight for g in v.groups if mesh.vertex_groups[g.group].name.endswith('Hand'))
        if hand_weight>.65 and co[2]<.385:
            amount=smooth(.385,.348,float(co[2]))
            sign=1 if co[0]>0 else -1
            grip.data[v.index].co+=Vector((-sign*2.5*amount,0.7*amount,5.0*amount))
    modifier=mesh.modifiers.new('위드 골격','ARMATURE');modifier.object=arm;mesh.parent=arm
    bpy.context.scene.unit_settings.system='METRIC';bpy.context.scene.unit_settings.scale_length=.01
    bpy.ops.wm.save_as_mainfile(filepath=str(output/f'With_{suffix}.blend'))
    bpy.ops.object.select_all(action='DESELECT');arm.select_set(True);mesh.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(output/f'SK_With_{suffix}.fbx'),use_selection=True,object_types={'MESH','ARMATURE'},add_leaf_bones=False,bake_anim=False,axis_forward='-Y',axis_up='Z',apply_unit_scale=True,path_mode='STRIP')
    report[suffix]={'height_cm':height,'vertices':len(mesh.data.vertices),'maximum_influences':maximum,'bone_count':len(points),'weighted_vertices':counts,'landmarks':points}
(root/'Docs/Characters/With/rigging-report.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('WITH_RIGGING_COMPLETE')
