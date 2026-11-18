"""기존 기본 메시용 무광 훈련 재질을 생성하고 원본 맵을 백업한다."""
import unreal
from pathlib import Path
import shutil
root=Path(unreal.Paths.project_dir())
backup=root/'Saved/TrainingBackups/MainSet_MMO.umap'
if not backup.exists():
    shutil.copy2(root/'Content/Levels/MainSet_MMO.umap',backup)
edit=unreal.MaterialEditingLibrary
assets=unreal.AssetToolsHelpers.get_asset_tools()
for name,color in [('Wood',(0.16,0.065,0.026)),('Straw',(0.58,0.36,0.1)),('Cloth',(0.15,0.24,0.18))]:
    path='/Game/Combat/Training/M_Training'+name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        continue
    material=assets.create_asset('M_Training'+name,'/Game/Combat/Training',unreal.Material,unreal.MaterialFactoryNew())
    base=edit.create_material_expression(material,unreal.MaterialExpressionVectorParameter)
    base.set_editor_property('parameter_name','BaseTint')
    base.set_editor_property('default_value',unreal.LinearColor(*color,1))
    flash=edit.create_material_expression(material,unreal.MaterialExpressionScalarParameter)
    flash.set_editor_property('parameter_name','HitFlash')
    defeated=edit.create_material_expression(material,unreal.MaterialExpressionScalarParameter)
    defeated.set_editor_property('parameter_name','Defeated')
    white=edit.create_material_expression(material,unreal.MaterialExpressionConstant3Vector)
    white.set_editor_property('constant',unreal.LinearColor(1,0.85,0.45,1))
    dark=edit.create_material_expression(material,unreal.MaterialExpressionMultiply)
    dark.set_editor_property('const_b',0.28)
    edit.connect_material_expressions(base,'',dark,'A')
    fade=edit.create_material_expression(material,unreal.MaterialExpressionLinearInterpolate)
    edit.connect_material_expressions(base,'',fade,'A')
    edit.connect_material_expressions(dark,'',fade,'B')
    edit.connect_material_expressions(defeated,'',fade,'Alpha')
    blend=edit.create_material_expression(material,unreal.MaterialExpressionLinearInterpolate)
    edit.connect_material_expressions(fade,'',blend,'A')
    edit.connect_material_expressions(white,'',blend,'B')
    edit.connect_material_expressions(flash,'',blend,'Alpha')
    edit.connect_material_property(blend,'',unreal.MaterialProperty.MP_BASE_COLOR)
    glow=edit.create_material_expression(material,unreal.MaterialExpressionMultiply)
    edit.connect_material_expressions(white,'',glow,'A')
    edit.connect_material_expressions(flash,'',glow,'B')
    edit.connect_material_property(glow,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    rough=edit.create_material_expression(material,unreal.MaterialExpressionConstant)
    rough.set_editor_property('r',1)
    edit.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
    spec=edit.create_material_expression(material,unreal.MaterialExpressionConstant)
    spec.set_editor_property('r',0)
    edit.connect_material_property(spec,'',unreal.MaterialProperty.MP_SPECULAR)
    edit.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True,True)
unreal.log('훈련 재질 준비 완료')
