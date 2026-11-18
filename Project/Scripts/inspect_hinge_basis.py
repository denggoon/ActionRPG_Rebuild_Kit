import unreal,time
state={'time':time.monotonic()}
def tick(delta):
 world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
 pawn=unreal.GameplayStatics.get_player_character(world,0) if world else None
 if not pawn: return
 pawn.set_virtual_movement_input(unreal.Vector2D(0,-.42))
 if time.monotonic()-state['time']>5:
  mesh=pawn.mesh
  transform=mesh.get_world_transform()
  unreal.log('ROT '+str(pawn.get_actor_rotation()))
  for name in ['Hips','Head','RightLeg','RightFoot','Robe_R_Front_Root','Robe_R_Front_00','Robe_R_Front_01','Robe_R_Front_02']:
   unreal.log(name+' '+str(unreal.MathLibrary.inverse_transform_location(transform,mesh.get_socket_location(name))))
  unreal.unregister_slate_post_tick_callback(state['handle'])
  pawn.set_virtual_movement_input(unreal.Vector2D())
  unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).editor_request_end_play()
state['handle']=unreal.register_slate_post_tick_callback(tick)
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).editor_request_begin_play()
