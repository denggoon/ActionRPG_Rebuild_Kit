"""마우스 입력을 한 번 누른 채 유지해 반복 콤보와 해제 후 종료를 검증한다."""
import json
from pathlib import Path
import unreal
root=Path(unreal.Paths.project_dir()).resolve()
state={'t':0,'last':0,'stages':[],'rows':[],'pressed':False,'released':False}

def tick(delta):
    world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    pawn=unreal.GameplayStatics.get_player_character(world,0) if world else None
    if not pawn:
        return
    state['t']+=delta;t=state['t']
    pawn.set_virtual_movement_input(unreal.Vector2D())
    controller=unreal.GameplayStatics.get_player_controller(world,0)
    if not state['pressed'] and t>.5 and not pawn.get_editor_property('character_movement').is_falling():
        width,height=controller.get_viewport_size();controller.set_mouse_location(width//2,height//2)
        pawn.inject_input_for_verification('LeftMouseButton',True,1);state['pressed']=True
    combat=pawn.get_component_by_class(unreal.CharacterCombatComponent)
    stage=combat.get_attack_stage()
    if stage and stage!=state['last']:
        state['stages'].append(stage)
    state['last']=stage
    if len(state['stages'])==6 and combat.get_attack_progress()>.4 and not state['released']:
        pawn.inject_input_for_verification('LeftMouseButton',False,0);state['released']=True
    state['rows'].append({'time':t,'entry':len(state['stages']),'stage':stage,'weapon':combat.get_weapon_visibility(),'released':state['released']})
    if t>12:
        unreal.unregister_slate_post_tick_callback(state['handle'])
        pawn.inject_input_for_verification('LeftMouseButton',False,0)
        active=[r for r in state['rows'] if r['stage'] and r['entry']>1]
        checks={'stages':state['stages'],'held_repeats':state['stages']==[1,2,3,1,2,3],
                'weapon_kept':bool(active) and all(r['weapon']>.99 for r in active),
                'release_stops':state['released'] and not combat.is_attacking() and combat.get_weapon_visibility()==0}
        checks['passed']=all(checks[k] for k in ['held_repeats','weapon_kept','release_stops'])
        (root/'Docs/Combat/held-attack-verification.json').write_text(json.dumps({'checks':checks,'samples':state['rows']},ensure_ascii=False,indent=2),encoding='utf-8')
        unreal.log('HELD_ATTACK_CHECK '+str(checks))
state['handle']=unreal.register_slate_post_tick_callback(tick)
