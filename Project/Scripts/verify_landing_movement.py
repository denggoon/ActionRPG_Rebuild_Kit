"""착지 직후 이동, 공중 이동 유지, 이단 점프, 정지 착지의 상태 지연을 측정한다."""
import unreal,time,json
from pathlib import Path
out=Path(unreal.Paths.project_dir()).resolve()/'Docs/Animation/LandingMovement'
s={'wait':time.monotonic(),'events':set(),'rows':[],'landings':{},'was_air':False}
def tick(delta):
 editor=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
 world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
 pawn=unreal.GameplayStatics.get_player_character(world,0) if world else None
 if not pawn:
  if 'pie' not in s['events'] and time.monotonic()-s['wait']>2:
   s['events'].add('pie');editor.editor_request_begin_play()
  return
 if 'start' not in s:
  if pawn.character_movement.is_falling():return
  s['start']=unreal.GameplayStatics.get_time_seconds(world);s['origin']=pawn.get_actor_location()
 t=unreal.GameplayStatics.get_time_seconds(world)-s['start'];phase=min(3,int(t/4));local=t-phase*4
 if s.get('phase')!=phase:
  s['phase']=phase;s['was_air']=False
  pawn.set_virtual_movement_input(unreal.Vector2D());pawn.set_actor_location(s['origin'],False,True)
 key='jump'+str(phase)
 if local>.4 and key not in s['events']:
  s['events'].add(key);s[key]=local;pawn.request_jump()
 if key in s and local-s[key]>.12:pawn.stop_jumping()
 if phase==2 and local>.85 and 'double' not in s['events']:
  s['events'].add('double');pawn.request_jump()
 airborne=pawn.character_movement.is_falling()
 if s['was_air'] and not airborne and phase not in s['landings']:s['landings'][phase]=t
 s['was_air']=airborne
 moving=(phase==0 and phase in s['landings']) or (phase in [1,2] and local>1.0)
 pawn.set_virtual_movement_input(unreal.Vector2D(0,.42) if moving else unreal.Vector2D())
 anim=pawn.mesh.get_anim_instance()
 s['rows'].append({'time':t,'phase':phase,'state':str(anim.get_locomotion_state()),'airborne':airborne,'speed':anim.get_editor_property('_speed'),'move':moving})
 if t>16:
  pawn.set_virtual_movement_input(unreal.Vector2D());unreal.unregister_slate_post_tick_callback(s['handle'])
  delays={}
  for p,land in s['landings'].items():
   ground=[r['time'] for r in s['rows'] if r['phase']==p and r['time']>=land and r['state']=='GroundMovement']
   delays[p]=min(ground)-land if ground else None
  checks={'moving_resumes_promptly':all(p in delays and delays[p] is not None and delays[p]<.1 for p in [0,1,2]),'stationary_landing_preserved':delays.get(3,0)>.2}
  checks['passed']=all(checks.values())
  result={'landings':s['landings'],'delays':delays,'checks':checks,'rows':s['rows']}
  name='after'
  (out/(name+'.json')).write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
  editor.editor_request_end_play();unreal.log('LANDING_MOVE_DELAYS '+str(delays))
s['handle']=unreal.register_slate_post_tick_callback(tick)
