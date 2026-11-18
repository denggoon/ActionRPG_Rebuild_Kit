"""PC의 네 표현 방식에서 손 모프를 사용할 재질 셰이더를 준비한다."""
import json
from pathlib import Path
import unreal
root=Path(unreal.Paths.project_dir())
bp=unreal.load_asset('/Game/Ported/TestLevel/BP_Seoyoon')
mesh=unreal.get_default_object(bp.generated_class()).mesh.skeletal_mesh_asset
candidates=[]
for slot in mesh.materials:
    original=slot.material_interface
    if not original:continue
    candidates.append(original)
    for prefix in ['MI_Cel_','MI_Mabinogi_Cel_','MI_TreeOfSavior_Cel_']:
        path='/Game/Ported/TestLevel/StylizedLook/'+prefix+original.get_name()
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            candidates.append(unreal.load_asset(path))
rows=[]
seen=set()
for material in candidates:
    while isinstance(material,unreal.MaterialInstanceConstant):
        material=material.get_editor_property('parent')
    assert isinstance(material,unreal.Material),str(material)
    if material.get_path_name() in seen:continue
    seen.add(material.get_path_name())
    unreal.MaterialEditingLibrary.set_material_usage(material,unreal.MaterialUsage.MATUSAGE_MORPH_TARGETS)
    assert material.get_editor_property('used_with_morph_targets'),material.get_path_name()
    unreal.EditorAssetLibrary.save_loaded_asset(material,False)
    rows.append(material.get_path_name())
(root/'Docs/Combat/WeaponGrip/materials.json').write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf-8')
print('WEAPON_GRIP_MATERIALS_OK',rows)
