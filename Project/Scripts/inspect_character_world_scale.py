"""현재 레벨의 사람형 배치와 플레이어 기본 크기를 저장 없이 비교한다."""
import json
from pathlib import Path
import unreal

actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
rows = []
keywords = ['seoyoon','서윤','guard','innkeeper','village','girl','boy','blacksmith','merchant','market','dwarf','child','npc','위드','weed']
for actor in actors:
    components = actor.get_components_by_class(unreal.MeshComponent)
    meshes = []
    for component in components:
        asset = None
        if isinstance(component, unreal.StaticMeshComponent):
            asset = component.static_mesh
        elif isinstance(component, unreal.SkeletalMeshComponent):
            asset = component.skeletal_mesh_asset
        if asset:
            meshes.append({'component': component.get_name(), 'asset': asset.get_path_name(),
                           'world_scale': list(component.get_world_scale().to_tuple())})
    description = actor.get_actor_label()+' '+json.dumps(meshes,ensure_ascii=False)
    if any(keyword in description.lower() for keyword in keywords):
        origin, extent = actor.get_actor_bounds(False)
        rows.append({'name': actor.get_name(), 'label': actor.get_actor_label(), 'class': actor.get_class().get_path_name(),
                     'location': list(actor.get_actor_location().to_tuple()), 'scale': list(actor.get_actor_scale3d().to_tuple()),
                     'bounds_origin': list(origin.to_tuple()), 'bounds_extent': list(extent.to_tuple()), 'height': extent.z*2, 'meshes': meshes})
mode = unreal.load_asset('/Game/Ported/TestLevel/BP_TestLevelGameMode')
mode_default = unreal.get_default_object(mode.generated_class())
pawn_class = mode_default.get_editor_property('default_pawn_class')
pawn = unreal.get_default_object(pawn_class)
mesh = pawn.get_component_by_class(unreal.SkeletalMeshComponent)
capsule = pawn.get_component_by_class(unreal.CapsuleComponent)
player = {'class': pawn_class.get_path_name(), 'actor_scale': list(pawn.get_actor_scale3d().to_tuple()),
          'mesh_scale': list(mesh.get_editor_property('relative_scale3d').to_tuple()), 'mesh_location': list(mesh.get_editor_property('relative_location').to_tuple()),
          'mesh': mesh.skeletal_mesh_asset.get_path_name(), 'capsule_radius': capsule.get_unscaled_capsule_radius(),
          'capsule_half_height': capsule.get_unscaled_capsule_half_height()}
try:
    bounds = mesh.skeletal_mesh_asset.get_bounds()
    player['mesh_bounds'] = {'origin': list(bounds.origin.to_tuple()), 'extent': list(bounds.box_extent.to_tuple())}
except Exception as error:
    player['bounds_note'] = str(error)
output = Path(unreal.Paths.project_dir())/'Docs/Characters/Scale'
output.mkdir(parents=True,exist_ok=True)
(output/'inspection.json').write_text(json.dumps({'player':player,'characters':rows},ensure_ascii=False,indent=2),encoding='utf-8')
print('CHARACTER_WORLD_SCALE_INSPECTED', player, len(rows))
