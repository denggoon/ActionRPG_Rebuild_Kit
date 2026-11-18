"""전체 모션을 일정 간격으로 평가해 짧은 면이 긴 가시처럼 늘어나는지 검사한다."""
import bpy,json,numpy as np
from pathlib import Path
root=Path('D:/Portfolio/UnrealProjects/MMO')
report={'passed':True,'sample_interval_seconds':.05,'clips':{}}
for role in ['Blacksmith','Guard','Market','Innkeeper','Child']:
    names=['Sitting'] if role=='Child' else [('FemaleIdle' if role=='Market' else 'MaleIdle'),'Waving','Acknowledging']
    for name in names:
        bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
        bpy.ops.import_scene.gltf(filepath=str(root/'Import/NPCAnimation'/f'{role}_{name}.glb'))
        mesh=next(o for o in bpy.context.scene.objects if o.type=='MESH')
        rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
        action=rig.animation_data.action;start,end=action.frame_range
        edges=np.empty(len(mesh.data.edges)*2,dtype=np.int32);mesh.data.edges.foreach_get('vertices',edges);edges=edges.reshape(-1,2)
        rest=np.empty(len(mesh.data.vertices)*3);mesh.data.vertices.foreach_get('co',rest);rest=rest.reshape(-1,3)
        lengths=np.linalg.norm(rest[edges[:,0]]-rest[edges[:,1]],axis=1)
        samples=0;bad=0;maximum=0.0;worst=None
        for frame in np.arange(start,end+1, max(1,bpy.context.scene.render.fps*.05)):
            bpy.context.scene.frame_set(int(frame),subframe=float(frame%1))
            evaluated=mesh.evaluated_get(bpy.context.evaluated_depsgraph_get())
            points=np.empty(len(evaluated.data.vertices)*3);evaluated.data.vertices.foreach_get('co',points);points=points.reshape(-1,3)
            current=np.linalg.norm(points[edges[:,0]]-points[edges[:,1]],axis=1)
            flagged=(current>lengths*5)&(current>.10)&(lengths<.04)
            count=int(np.count_nonzero(flagged));bad=max(bad,count);samples+=1
            if count:
                index=int(np.argmax(np.where(flagged,current,0)));worst={'frame':float(frame),'edge':edges[index].tolist(),'rest_m':float(lengths[index]),'posed_m':float(current[index])}
            maximum=max(maximum,float(np.max(current-lengths)))
        passed=bad==0
        report['passed'] &= passed
        report['clips'][role+'_'+name]={'passed':passed,'samples':samples,'stretched_short_edges':bad,'maximum_edge_growth_m':maximum,'worst':worst}
        print('RESIDENT_DEFORMATION',role,name,passed,bad,flush=True)
(root/'Docs/Characters/NPCAnimation/mesh-deformation.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('RESIDENT_DEFORMATION_RESULT',report['passed'])
