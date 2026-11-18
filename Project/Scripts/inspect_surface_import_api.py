import unreal
m=unreal.load_asset('/Game/Characters/Seoyoon/SecondaryMotion/Seoyoon_SecondaryMotion/SkeletalMeshes/Seoyoon_SecondaryMotion')
print('MESH',m,'SKELETON',m.get_editor_property('skeleton'),'PHYSICS',m.get_editor_property('physics_asset'))
print('LOD_API',unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem).regenerate_lod.__doc__)
print('REIMPORT_API',[name for name in dir(unreal.InterchangeManager) if 'reimport' in name])
