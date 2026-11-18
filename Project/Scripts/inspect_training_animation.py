"""현재 플레이어의 손 본과 애니메이션 평가 설정을 확인한다."""
import unreal
blueprint=unreal.load_asset('/Game/Ported/TestLevel/BP_Seoyoon')
defaults=unreal.get_default_object(blueprint.generated_class())
mesh=defaults.mesh
combat=defaults.get_component_by_class(unreal.CharacterCombatComponent)
unreal.log('훈련 애니메이션 설정 '+str({'mesh':mesh.skeletal_mesh_asset.get_path_name(),'class':str(mesh.anim_class),
'tick':mesh.is_component_tick_enabled(),'bones':[mesh.get_bone_name(i) for i in range(mesh.get_num_bones()) if 'Hand' in str(mesh.get_bone_name(i))],
'right':str(combat.get_editor_property('_attackSet').get_editor_property('_rightHandBone')),
'left':str(combat.get_editor_property('_attackSet').get_editor_property('_leftHandBone'))}))
editor=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor.editor_request_begin_play()
def tick(delta):
    world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    pawn=unreal.GameplayStatics.get_player_character(world,0) if world else None
    if not pawn:return
    unreal.unregister_slate_post_tick_callback(handle)
    pawn.request_attack()
handle=unreal.register_slate_post_tick_callback(tick)
