"""복원한 이동 클립을 별도 임포트하고 기존 플레이어 골격에 연결한다."""
from pathlib import Path
import unreal

folder = '/Game/Ported/TestLevel/RunLoopRepair'
blueprint = unreal.load_asset('/Game/Ported/TestLevel/BP_Seoyoon')
defaults = unreal.get_default_object(blueprint.generated_class())
previous = defaults.get_editor_property('_runAnimation')
assert previous
previous_mesh = defaults.mesh.get_editor_property('skeletal_mesh_asset')
assert previous_mesh
manager = unreal.InterchangeManager.get_interchange_manager_scripted()
source = unreal.InterchangeManager.create_source_data(str(Path(unreal.Paths.project_dir()).resolve()/'Import/UnityTestLevel/Seoyoon_RunLoop.glb'))
parameters = unreal.ImportAssetParameters()
parameters.set_editor_property('is_automated', True)
parameters.set_editor_property('replace_existing', True)
assert manager.import_asset(folder, source, parameters)
assets = [unreal.load_asset(path) for path in unreal.EditorAssetLibrary.list_assets(folder)]
animations = [asset for asset in assets if isinstance(asset, unreal.AnimSequence)]
meshes = [asset for asset in assets if isinstance(asset, unreal.SkeletalMesh)]
assert len(animations) >= 3
assert len(meshes) == 1
animation = next(asset for asset in animations if 'run_stabilized' in asset.get_name().lower())
idle_animation = next(asset for asset in animations if 'idle' in asset.get_name().lower())
jump_animation = next(asset for asset in animations if 'jumpstart' in asset.get_name().lower())
mesh = meshes[0]
mesh.set_editor_property('materials', previous_mesh.get_editor_property('materials'))
mesh.set_editor_property('physics_asset', None)
defaults.mesh.set_skeletal_mesh_asset(mesh)
defaults.set_editor_property('_idleAnimation', idle_animation)
defaults.set_editor_property('_runAnimation', animation)
defaults.set_editor_property('_jumpAnimation', jump_animation)
unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
for asset in assets:
    unreal.EditorAssetLibrary.save_loaded_asset(asset)
unreal.EditorAssetLibrary.save_loaded_asset(blueprint)
print('이전 이동 클립:', previous.get_path_name())
print('복원 이동 클립:', animation.get_path_name())
print('복원 클립 골격 메시:', mesh.get_path_name())
