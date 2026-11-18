"""저장 없이 마을 횡단 캡슐 검사와 충돌 원인 제외 검사를 수행한다."""
import json
from pathlib import Path
import unreal
out=Path('D:/Portfolio/UnrealProjects/MMO/Docs/Porting/MainSet31/CollisionAudit')
level=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
report={}
def row(hit):
 if not hit:return None
 v=hit.to_tuple()
 if not v[0]:return None
 return {'label':v[9].get_actor_label() if v[9] else None,'component':v[10].get_name() if v[10] else None,'distance':round(v[3],2),'overlap':v[1],'point':[round(v[5].x,2),round(v[5].y,2),round(v[5].z,2)]}
for name in ['MainSet14_MMO','MainSet31_MMO']:
 level.load_level('/Game/Levels/'+name)
 world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
 actors=list(editor.get_all_level_actors())
 meshes={c.static_mesh for a in actors for c in a.get_components_by_class(unreal.StaticMeshComponent) if c.static_mesh}
 for mesh in meshes:mesh.get_num_sections(0)
 landscape=[a for a in actors if isinstance(a,unreal.LandscapeProxy)]
 suspects=[a for a in actors if a.get_actor_label().startswith('TOD_Stencil_') or 'Rocky-Mountain-8K-Texture' in a.get_actor_label()]
 results=[]
 for z in [180,230,330,450,600]:
  for axis in ['x','y']:
   for cross in (range(-11000,-999,200) if axis=='x' else range(-18000,-3999,200)):
    starts=[(-18000,cross,z),(-4000,cross,z)] if axis=='x' else [(cross,-11000,z),(cross,-1000,z)]
    start,end=[unreal.Vector(*p) for p in starts]
    for reverse in [False,True]:
     p,q=(end,start) if reverse else (start,end)
     hits=[row(unreal.SystemLibrary.capsule_trace_single_by_profile(world,p,q,30.,50.,'Pawn',False,ignore,unreal.DrawDebugTrace.NONE,True)) for ignore in [landscape,landscape+suspects]]
     if hits[0] or hits[1]:results.append({'start':[p.x,p.y,p.z],'end':[q.x,q.y,q.z],'normal':hits[0],'without_suspects':hits[1]})
 report[name]=results
 print('TARGETED_AUDIT',name,len(results))
(out/'targeted_sweeps.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('TARGETED_DONE')

