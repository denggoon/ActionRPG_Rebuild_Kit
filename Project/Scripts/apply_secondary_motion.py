"""보조 리깅 모델을 임포트하고 기존 이동·공격 ABP에 연결한다."""
import unreal
import json
from pathlib import Path

root = Path(unreal.Paths.project_dir()).resolve()
folder = "/Game/Characters/Seoyoon/SecondaryMotion"
blueprint = unreal.load_asset("/Game/Ported/TestLevel/BP_Seoyoon")
defaults = unreal.get_default_object(blueprint.generated_class())
original = unreal.load_asset("/Game/Ported/TestLevel/RunLoopRepair/Seoyoon_RunLoop/SkeletalMeshes/Seoyoon_RunLoop")
animation = unreal.load_asset("/Game/Characters/Seoyoon/Locomotion/ABP_SeoyoonLocomotion")
manager = unreal.InterchangeManager.get_interchange_manager_scripted()
source = unreal.InterchangeManager.create_source_data(str(root / "Import/SecondaryMotion/Seoyoon_SecondaryMotion.glb"))
parameters = unreal.ImportAssetParameters()
parameters.set_editor_property("is_automated", True)
parameters.set_editor_property("replace_existing", True)
assert manager.import_asset(folder, source, parameters), "보조 리깅 모델 임포트 실패"
assets = [unreal.load_asset(path) for path in unreal.EditorAssetLibrary.list_assets(folder)]
meshes = [asset for asset in assets if isinstance(asset, unreal.SkeletalMesh)]
assert len(meshes) == 1, str(meshes)
mesh = meshes[0]
assert unreal.SecondaryMotionEditorLibrary.configure_secondary_motion(mesh, original, animation, folder + "/PA_SeoyoonSecondaryMotion"), "보조 물리 구성 실패"
defaults.mesh.set_skeletal_mesh_asset(mesh)
defaults.mesh.set_anim_instance_class(animation.generated_class())
if hasattr(unreal, 'CharacterGarmentContactComponent'):
    contact = defaults.get_component_by_class(unreal.CharacterGarmentContactComponent)
    assert contact, '의상 접촉 컴포넌트가 필요합니다.'
    contact.set_editor_property('_upperLegRadius', 8.5)
    contact.set_editor_property('_lowerLegRadius', 8.0)
    contact.set_editor_property('_upperLegBones', ['LeftUpLeg', 'RightUpLeg'])
    contact.set_editor_property('_lowerLegBones', ['LeftLeg', 'RightLeg'])
    contact.set_editor_property('_footBones', ['LeftFoot', 'RightFoot'])
defaults.mesh.set_editor_property("visibility_based_anim_tick_option", unreal.VisibilityBasedAnimTickOption.ONLY_TICK_POSE_WHEN_RENDERED)
unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
for asset in assets + [mesh, original.get_editor_property("skeleton"), animation, blueprint, unreal.load_asset(folder + "/PA_SeoyoonSecondaryMotion")]:
    assert unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False), asset.get_path_name()
report = {"mesh": mesh.get_path_name(), "skeleton": mesh.get_editor_property("skeleton").get_path_name(), "animation": animation.get_path_name(), "physics": folder + "/PA_SeoyoonSecondaryMotion"}
subsystem = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
report["lod_vertices"] = [subsystem.get_num_verts(mesh, index) for index in range(subsystem.get_lod_count(mesh))]
(root / "Docs/SecondaryMotion/applied-assets.json").write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
unreal.log("SECONDARY_MOTION_APPLIED " + json.dumps(report))
