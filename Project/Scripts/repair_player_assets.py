"""포팅한 캐릭터의 재질 사용 플래그와 초기 물리 설정을 정리한다."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
mesh = unreal.load_asset("/Game/Ported/TestLevel/Seoyoon/Seoyoon/SkeletalMeshes/Seoyoon")
parent_path = "/Game/Ported/TestLevel/M_CharacterGLTF"
material = unreal.load_asset(parent_path) if unreal.EditorAssetLibrary.does_asset_exist(parent_path) else unreal.EditorAssetLibrary.duplicate_asset("/InterchangeAssets/gltf/Substrate/M_GLTF", parent_path)
unreal.MaterialEditingLibrary.set_material_usage(material, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
unreal.MaterialEditingLibrary.recompile_material(material)
unreal.EditorAssetLibrary.save_loaded_asset(material)
for slot in mesh.get_editor_property("materials"):
    instance = slot.get_editor_property("material_interface")
    unreal.MaterialEditingLibrary.set_material_instance_parent(instance, material)
    unreal.MaterialEditingLibrary.update_material_instance(instance)
    unreal.EditorAssetLibrary.save_loaded_asset(instance)
# 초기 이동은 원본처럼 캡슐 충돌을 사용한다. 자동 생성된 미세 크기의 래그돌은 연결하지 않는다.
mesh.set_editor_property("physics_asset", None)
unreal.EditorAssetLibrary.save_loaded_asset(mesh)
performance = unreal.load_object(None, "/Script/UnrealEd.Default__EditorPerformanceSettings")
state = {"throttle": performance.get_editor_property("bThrottleCPUWhenNotForeground")}
(root / "Saved/PortingVerificationSettings.json").write_text(json.dumps(state), encoding="utf-8")
performance.set_editor_property("bThrottleCPUWhenNotForeground", False)
print("프로젝트 전용 스켈레탈 재질 적용, 캡슐 충돌 유지, 검증 프레임 제한 임시 해제 완료")
