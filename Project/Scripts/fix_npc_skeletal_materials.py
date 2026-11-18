"""정적 메시에서 가져온 주민 재질의 골격 메시 사용 설정을 저장한다."""
import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve()
data=json.loads((root/'Docs/Characters/NPCAnimation/assets.json').read_text(encoding='utf-8'))
usage=unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH
report=[]
for role in ['Blacksmith','Guard','Market','Innkeeper','Child']:
    mesh=unreal.load_asset(data[role]['mesh'])
    for slot in mesh.materials:
        material=slot.material_interface
        assert material,(role,'재질 누락')
        while isinstance(material,unreal.MaterialInstance):
            material=material.get_editor_property('parent')
        assert isinstance(material,unreal.Material),(role,material)
        before=unreal.MaterialEditingLibrary.has_material_usage(material,usage)
        unreal.MaterialEditingLibrary.set_base_material_usage(material,usage,True)
        unreal.MaterialEditingLibrary.recompile_material(material)
        assert unreal.MaterialEditingLibrary.has_material_usage(material,usage)
        assert unreal.EditorAssetLibrary.save_loaded_asset(material,False)
        report.append({'role':role,'mesh':mesh.get_path_name(),'material':material.get_path_name(),'skeletal_usage_before':before,'skeletal_usage_after':True})
(root/'Docs/Characters/NPCAnimation/material-usage-fix.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('NPC_SKELETAL_MATERIAL_USAGE_SAVED_OK',len(report))
