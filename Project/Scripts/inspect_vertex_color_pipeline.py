import unreal
bp = unreal.load_asset("/Game/Ported/TestLevel/BP_Seoyoon")
mesh = unreal.get_default_object(bp.generated_class()).mesh.skeletal_mesh_asset
for p in mesh.get_editor_property("asset_import_data").get_pipelines():
    unreal.log(str(p))
    if isinstance(p, unreal.InterchangeGenericAssetsPipeline):
        common = p.get_editor_property("common_meshes_properties")
        unreal.log(str(common.get_editor_property("vertex_color_import_option")))
        unreal.log(str(list(unreal.InterchangeVertexColorImportOption)))

