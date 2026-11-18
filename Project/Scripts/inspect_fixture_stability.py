"""생활 조명의 변형·발광 연결을 저장 없이 검사한다."""
import unreal
from pathlib import Path
import json
edit = unreal.MaterialEditingLibrary
for path in ['/Game/Backgrounds/MainSet14/MeshyPlugin/Materials/M_MeshyPBR','/Game/Environment/TOD/Fixtures/M_TODFixture']:
    material = unreal.load_asset(path)
    print('FIXTURE_MATERIAL',path)
    for prop in [unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET,unreal.MaterialProperty.MP_EMISSIVE_COLOR]:
        node = edit.get_material_property_input_node(material,prop)
        print('FIXTURE_INPUT',str(prop),node.get_class().get_name() if node else '없음')
    print('FIXTURE_SCALARS',[str(n) for n in edit.get_scalar_parameter_names(material)])
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert level.load_level('/Game/Levels/MainSet14_MMO')
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
for actor in actors:
    for component in actor.get_components_by_class(unreal.StaticMeshComponent):
        asset = component.get_editor_property('static_mesh')
        if asset and asset.get_name().startswith('brazier'):
            print('BRAZIER_COMPONENT',actor.get_actor_label(),component.get_world_transform(),asset.get_editor_property('nanite_settings'),component.get_editor_property('disallow_nanite'),component.get_editor_property('render_in_main_pass'))
    if actor.get_class()==unreal.PostProcessVolume.static_class():
        for binding in actor.get_editor_property('settings').get_editor_property('weighted_blendables').array:
            material=binding.object
            while material and material.get_class()==unreal.MaterialInstanceConstant.static_class():
                material=material.get_editor_property('parent')
            if material:
                print('POSTPROCESS_PARENT',material.get_path_name())
                for node in unreal.MaterialEditingLibrary.get_material_expressions(material) if hasattr(unreal.MaterialEditingLibrary,'get_material_expressions') else []:
                    if node.get_class()==unreal.MaterialExpressionCustom.static_class():
                        print('POSTPROCESS_CUSTOM',node.get_editor_property('code'))
