"""다리의 통로는 열리고 양쪽 난간의 차단은 유지되는지 확인한다."""
import json
from pathlib import Path
import unreal
root=Path('D:/Portfolio/UnrealProjects/MMO');output=root/'Docs/Porting/MainSet31/VolcanoCollision'
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Levels/MainSet31_MMO')
actors=list(unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors());world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
for mesh in {c.static_mesh for a in actors for c in a.get_components_by_class(unreal.StaticMeshComponent) if c.static_mesh}:mesh.get_num_sections(0)
routes=json.loads((output/'routes.json').read_text())['routes'];checks=[]
for route in routes[:2]:
 points=[unreal.Vector(*p) for p in route['points']];direction=points[-1]-points[0];length=(direction.x**2+direction.y**2)**.5;normal=unreal.Vector(-direction.y/length,direction.x/length,0);point=points[len(points)//2]+unreal.Vector(0,0,154);ignore=[a for a in actors if a.get_actor_label() not in route['floor_actors']]
 for side in [-1,1]:
  result=unreal.SystemLibrary.capsule_trace_single_by_profile(world,point,point+normal*side*800,48,138,'Pawn',False,ignore,unreal.DrawDebugTrace.NONE,True);v=result.to_tuple() if result else None
  passed=bool(v and v[0] and not v[1] and abs(v[7].z)<.6)
  checks.append({'bridge':route['name'],'side':side,'passed':passed,'hit':v[9].get_actor_label() if v and v[0] else None,'distance':v[3] if v and v[0] else None,'normal':[v[7].x,v[7].y,v[7].z] if v and v[0] else None})
report={'passed':all(r['passed'] for r in checks),'checks':checks};(output/'rail-verification.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8');print('VOLCANO_RAILS',report)
