import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve()
data=json.loads((root/'Docs/Characters/NPCAnimation/sources.json').read_text(encoding='utf-8'))
names={row['name'] for role in data.values() for row in role['actors']}
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
report=[]
for actor in actors:
    if actor.get_name() in names or isinstance(actor,unreal.SkeletalMeshActor):
        report.append({'name':actor.get_name(),'label':actor.get_actor_label(),'hidden':actor.get_editor_property('hidden'),'editor_hidden':actor.is_hidden_ed(),'transform':str(actor.get_actor_transform()),'tags':[str(x) for x in actor.tags]})
    if actor.get_name()=='StaticMeshActor_181':
        mesh=actor.get_component_by_class(unreal.StaticMeshComponent).static_mesh
        unreal.GLTFExporter.export_to_gltf(mesh,str(root/'Import/NPCAnimation/Chair.glb'),unreal.GLTFExportOptions(),set())
(root/'Docs/Characters/NPCAnimation/actor-flags.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('NPC_ACTOR_FLAGS_OK',report)
