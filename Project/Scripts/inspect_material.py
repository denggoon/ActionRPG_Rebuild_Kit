import unreal
mesh = unreal.load_asset("/Game/Ported/TestLevel/Seoyoon/Seoyoon/SkeletalMeshes/Seoyoon")
material = mesh.get_editor_property("materials")[0].get_editor_property("material_interface")
print("스칼라", unreal.MaterialEditingLibrary.get_scalar_parameter_names(material))
print("텍스처", unreal.MaterialEditingLibrary.get_texture_parameter_names(material))
print("벡터", unreal.MaterialEditingLibrary.get_vector_parameter_names(material))
for name in unreal.MaterialEditingLibrary.get_texture_parameter_names(material):
    print(name, unreal.MaterialEditingLibrary.get_material_instance_texture_parameter_value(material, name))
