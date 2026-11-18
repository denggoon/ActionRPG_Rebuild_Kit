"""초기 포팅 결과를 저장하고 검증용 임시 설정을 복구한다."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
mesh = unreal.load_asset("/Game/Ported/TestLevel/Seoyoon/Seoyoon/SkeletalMeshes/Seoyoon")
for slot in mesh.get_editor_property("materials"):
    material = slot.get_editor_property("material_interface")
    if not isinstance(material, unreal.MaterialInstanceConstant):
        continue
    # Unity 커스텀 셰이더의 값이 GLB에서 생략되어 금속 기본값으로 해석되는 것을 보정한다.
    unreal.MaterialEditingLibrary.set_material_instance_scalar_parameter_value(material, "MetallicFactor", 0.0)
    unreal.MaterialEditingLibrary.set_material_instance_scalar_parameter_value(material, "RoughnessFactor", 0.85)
    unreal.MaterialEditingLibrary.update_material_instance(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
settings_path = root / "Saved/PortingVerificationSettings.json"
if settings_path.exists():
    original = json.loads(settings_path.read_text(encoding="utf-8"))
    performance = unreal.load_object(None, "/Script/UnrealEd.Default__EditorPerformanceSettings")
    performance.set_editor_property("bThrottleCPUWhenNotForeground", original["throttle"])
print("포팅 결과 저장 및 검증용 프레임 설정 복구 완료")
