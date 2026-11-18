"""저속 연속 콤보에서 허리 경계와 헤어 충돌을 근접 기록한다."""
import unreal,time,json
from pathlib import Path
out=Path(unreal.Paths.project_dir()).resolve()/'Docs/SecondaryMotion/MeshIntegrity/Combo'
out.mkdir(parents=True,exist_ok=True)
s={'wait':time.monotonic(),'shots':set(),'stages':set()}
def cleanup(delta):
 if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world(): return
 unreal.get_editor_subsystem(unreal.EditorActorSubsystem).destroy_actor(s['editor_camera'])
 unreal.unregister_slate_post_tick_callback(s['cleanup'])
def tick(delta):
 editor=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
 world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
 pawn=unreal.GameplayStatics.get_player_character(world,0) if world else None
 if not pawn:
  if 'pie' not in s and time.monotonic()-s['wait']>2:
   s['pie']=True
   s['editor_camera']=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).spawn_actor_from_class(unreal.CameraActor,unreal.Vector())
   s['editor_camera'].set_actor_label('ComboMeshReviewCamera')
   editor.editor_request_begin_play()
  return
 if 'start' not in s:
  if pawn.character_movement.is_falling(): return
  s['start']=unreal.GameplayStatics.get_time_seconds(world)
  s['camera']=next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world,unreal.CameraActor) if a.get_actor_label()=='ComboMeshReviewCamera')
  s['camera'].get_component_by_class(unreal.CameraComponent).set_field_of_view(40)
  s['camera'].get_component_by_class(unreal.CameraComponent).set_editor_property('constrain_aspect_ratio',False)
  unreal.GameplayStatics.get_player_controller(world,0).set_view_target_with_blend(s['camera'],0)
  unreal.GameplayStatics.set_global_time_dilation(world,.25)
 t=unreal.GameplayStatics.get_time_seconds(world)-s['start']
 if t>.5 and 'held' not in s:
  s['held']=True; pawn.inject_input_for_verification('LeftMouseButton',True,1)
 if t>3 and 'release' not in s:
  s['release']=True; pawn.inject_input_for_verification('LeftMouseButton',False,0)
 pos=pawn.get_actor_location()
 loc=pos+unreal.MathLibrary.rotate_angle_axis(unreal.Vector(420,-140,100),pawn.get_actor_rotation().yaw,unreal.Vector(0,0,1))
 s['camera'].set_actor_location_and_rotation(loc,unreal.MathLibrary.find_look_at_rotation(loc,pos+unreal.Vector(0,0,35)),False,True)
 combat=pawn.get_component_by_class(unreal.CharacterCombatComponent)
 s['stages'].add(combat.get_attack_stage())
 for at in [.55,.75,1.1,1.35,1.65,2,2.35,2.7,3.8]:
  if t>at and at not in s['shots']:
   s['shots'].add(at)
   unreal.SystemLibrary.execute_console_command(world,'HighResShot 1000x1000 filename='+(out/(str(at)+'.png')).as_posix())
 if t>4.5:
  unreal.GameplayStatics.set_global_time_dilation(world,1)
  unreal.unregister_slate_post_tick_callback(s['handle'])
  (out/'verification.json').write_text(json.dumps({'stages':sorted(s['stages']),'captures':sorted(s['shots']),'passed':{1,2,3}.issubset(s['stages'])},indent=2),encoding='utf-8')
  editor.editor_request_end_play()
  s['cleanup']=unreal.register_slate_post_tick_callback(cleanup)
s['handle']=unreal.register_slate_post_tick_callback(tick)
