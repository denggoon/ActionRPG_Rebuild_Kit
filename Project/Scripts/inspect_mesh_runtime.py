import unreal
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
pawn=unreal.GameplayStatics.get_player_character(world,0) if world else None
if pawn:
    anim=pawn.mesh.get_anim_instance()
    unreal.log('ANIM '+str(anim)+' MODE '+str(pawn.mesh.get_animation_mode())+' SPEED '+str(anim.get_editor_property('_speed'))+' STATE '+str(anim.get_locomotion_state())+' MOVEMENT '+str(pawn.get_velocity()))
else:
    unreal.log('NO_PIE')
