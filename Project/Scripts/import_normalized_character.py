"""정규화한 캐릭터를 별도 경로로 임포트하고 플레이어에 연결한다."""
from pathlib import Path
import unreal

folder = "/Game/Ported/TestLevel/SeoyoonNormalized"
manager = unreal.InterchangeManager.get_interchange_manager_scripted()
source = unreal.InterchangeManager.create_source_data(str(Path(unreal.Paths.project_dir()).resolve() / "Import/UnityTestLevel/Seoyoon_Normalized.glb"))
parameters = unreal.ImportAssetParameters()
parameters.set_editor_property("is_automated", True)
parameters.set_editor_property("replace_existing", False)
assert manager.import_asset(folder, source, parameters), "정규화 캐릭터 임포트 실패"
assets = [unreal.load_asset(path) for path in unreal.EditorAssetLibrary.list_assets(folder)]
mesh = next(asset for asset in assets if isinstance(asset, unreal.SkeletalMesh))
mesh.set_editor_property("physics_asset", None)
slots = mesh.get_editor_property("materials")
slot = slots[0]
slot.set_editor_property("material_interface", unreal.load_asset("/Game/Ported/TestLevel/M_SeoyoonSurface"))
slots[0] = slot
mesh.set_editor_property("materials", slots)
blueprint = unreal.load_asset("/Game/Ported/TestLevel/BP_Seoyoon")
defaults = unreal.get_default_object(blueprint.generated_class())
defaults.mesh.set_skeletal_mesh_asset(mesh)
defaults.mesh.set_relative_scale3d(unreal.Vector(1,1,1))
animations = [asset for asset in assets if isinstance(asset, unreal.AnimSequence)]
for property_name, token in (("_idleAnimation", "Idle"), ("_runAnimation", "Run"), ("_jumpAnimation", "JumpStart")):
    defaults.set_editor_property(property_name, next(a for a in animations if token.lower() in a.get_name().lower()))
unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
unreal.EditorAssetLibrary.save_loaded_asset(blueprint)
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
print("정규화 메시", mesh.get_path_name(), mesh.get_bounds())
