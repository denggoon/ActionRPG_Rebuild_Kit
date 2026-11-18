import unreal

asset = unreal.load_asset("/Game/Ported/TestLevel/Seoyoon/Seoyoon/SkeletalMeshes/Seoyoon")
print("메시", asset)
for slot in asset.get_editor_property("materials"):
    material = slot.get_editor_property("material_interface")
    print("재질", material, "부모", material.get_editor_property("parent") if isinstance(material, unreal.MaterialInstance) else None)
print("물리", asset.get_editor_property("physics_asset"))
