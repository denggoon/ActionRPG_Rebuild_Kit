"""화산의 표면·빈 통로·막힌 볼록 충돌을 저장 없이 비교한다."""
import json
import math
from pathlib import Path
import unreal
root=Path('D:/Portfolio/UnrealProjects/MMO')
output=root/'Docs/Porting/MainSet31/VolcanoCollision'
output.mkdir(parents=True,exist_ok=True)
after='-VolcanoAfter' in unreal.SystemLibrary.get_command_line()
level=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert level.load_level('/Game/Levels/MainSet31_MMO')
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
actors=list(unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors())
paths=set(json.loads((output/'policy.json').read_text(encoding='utf-8'))['meshes'])
components=[c for a in actors for c in a.get_components_by_class(unreal.StaticMeshComponent) if c.static_mesh and c.static_mesh.get_path_name() in paths and not a.get_editor_property('is_editor_only_actor') and a.get_actor_enable_collision()]
meshes={c.static_mesh for c in components}
for mesh in {c.static_mesh for a in actors for c in a.get_components_by_class(unreal.StaticMeshComponent) if c.static_mesh}:mesh.get_num_sections(0)
def vec(v):return [round(v.x,3),round(v.y,3),round(v.z,3)]
def hit(result):
 if not result:return None
 v=result.to_tuple()
 if not v[0]:return None
 return {'label':v[9].get_actor_label() if v[9] else None,'mesh':v[10].static_mesh.get_name() if isinstance(v[10],unreal.StaticMeshComponent) and v[10].static_mesh else None,'point':vec(v[5]),'normal':vec(v[7]),'overlap':v[1]}
rows=[];positions=set()
for c in components:
 lo,hi=c.get_local_bounds();t=c.get_world_transform();corners=[unreal.MathLibrary.transform_location(t,unreal.Vector(x,y,z)) for x in [lo.x,hi.x] for y in [lo.y,hi.y] for z in [lo.z,hi.z]]
 x0,x1=min(v.x for v in corners),max(v.x for v in corners);y0,y1=min(v.y for v in corners),max(v.y for v in corners)
 spacing=75 if 'bridge' in c.static_mesh.get_name() else 200
 positions|={(x,y) for x in range(math.ceil(x0/spacing)*spacing,int(x1)+1,spacing) for y in range(math.ceil(y0/spacing)*spacing,int(y1)+1,spacing)}
 body=c.static_mesh.get_editor_property('body_setup');nanite=c.static_mesh.get_editor_property('nanite_settings')
 rows.append({'label':c.get_owner().get_actor_label(),'mesh':c.static_mesh.get_path_name(),'trace':str(body.get_editor_property('collision_trace_flag')),'nanite':nanite.enabled,'fallback_relative_error':nanite.fallback_relative_error,'fallback_percent':nanite.fallback_percent_triangles,'simulates':c.is_simulating_physics(),'minimum':[x0,y0,min(v.z for v in corners)],'maximum':[x1,y1,max(v.z for v in corners)]})
labels={r['label'] for r in rows};samples=[];walls=0
for x,y in sorted(positions):
 surface=hit(unreal.SystemLibrary.line_trace_single_by_profile(world,unreal.Vector(x,y,8000),unreal.Vector(x,y,-1500),'Pawn',True,[],unreal.DrawDebugTrace.NONE,True))
 if not surface or surface['label'] not in labels:continue
 if surface['normal'][2]<.75:
  walls+=1;continue
 z=surface['point'][2];start=unreal.Vector(x,y,z+138+16);end=start+unreal.Vector(0,0,.1)
 simple,complex_hit=[hit(unreal.SystemLibrary.capsule_trace_single_by_profile(world,start,end,48.,138.,'Pawn',flag,[],unreal.DrawDebugTrace.NONE,True)) for flag in [False,True]]
 samples.append({'point':[x,y,z],'floor':surface['label'],'mesh':surface['mesh'],'simple':simple,'complex':complex_hit})
report={'after':after,'components':rows,'unique_meshes':len(meshes),'positions':len(positions),'walkable_surface_samples':len(samples),'steep_surface_hits':walls,'clearance_samples':sum(not r['complex'] for r in samples),'false_blocked':sum(bool(r['simple']) and not r['complex'] for r in samples),'samples':samples}
(output/('after.json' if after else 'before.json')).write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('VOLCANO_AUDIT',len(rows),len(meshes),len(positions),len(samples),report['false_blocked'])
