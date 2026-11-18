"""캐릭터별 골격 이름을 공통 의상 접촉 컴포넌트에 지정한다."""
import unreal
blueprint = unreal.load_asset('/Game/Ported/TestLevel/BP_Seoyoon')
defaults = unreal.get_default_object(blueprint.generated_class())
contact = defaults.get_component_by_class(unreal.CharacterGarmentContactComponent)
assert contact
contact.set_editor_property('_upperLegRadius', 8.5)
contact.set_editor_property('_lowerLegRadius', 8.0)
for name, values in [('_upperLegBones', ['LeftUpLeg', 'RightUpLeg']), ('_lowerLegBones', ['LeftLeg', 'RightLeg']), ('_footBones', ['LeftFoot', 'RightFoot'])]:
    contact.set_editor_property(name, values)
unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
assert unreal.EditorAssetLibrary.save_loaded_asset(blueprint, False)
unreal.log('GARMENT_CONTACT_CONFIGURED')
