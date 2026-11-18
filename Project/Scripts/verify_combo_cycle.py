"""연속 입력으로 3타에서 1타로 재진입하고 무기를 유지하는지 실제 PIE에서 확인한다."""
import json
from pathlib import Path
import unreal
root=Path(unreal.Paths.project_dir()).resolve()
state={'t':0,'entries':[],'last':0,'queued':set(),'rows':[],'started':False,'captures':set()}

def tick(delta):
    world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    pawn=unreal.GameplayStatics.get_player_character(world,0) if world else None
    if not pawn:
        return
    combat=pawn.get_component_by_class(unreal.CharacterCombatComponent)
    state['t']+=delta;t=state['t']
    pawn.set_virtual_movement_input(unreal.Vector2D())
    if not state['started'] and not pawn.get_editor_property('character_movement').is_falling():
        state['started']=pawn.request_attack()
    stage=combat.get_attack_stage();progress=combat.get_attack_progress()
    if stage and stage!=state['last']:
        state['entries'].append(stage)
    state['last']=stage
    entry=len(state['entries'])
    if stage and entry<=6 and progress>.35 and entry not in state['queued']:
        pawn.request_attack();state['queued'].add(entry)
    state['rows'].append({'time':t,'entry':entry,'stage':stage,'progress':progress,'visibility':combat.get_weapon_visibility()})
    if t>12:
        unreal.unregister_slate_post_tick_callback(state['handle'])
        rows=state['rows'];active=[r for r in rows if r['stage'] and r['entry']>1]
        checks={'stages':state['entries'],'cycles':state['entries']==[1,2,3,1,2,3,1],
                'weapon_kept':bool(active) and all(r['visibility']>.99 for r in active),
                'ends_without_input':stage==0 and combat.get_weapon_visibility()==0}
        checks['passed']=all(checks[k] for k in ['cycles','weapon_kept','ends_without_input'])
        (root/'Docs/Combat/combo-cycle-verification.json').write_text(json.dumps({'checks':checks,'samples':rows},ensure_ascii=False,indent=2),encoding='utf-8')
        unreal.log('COMBO_CYCLE_CHECK '+str(checks))
state['handle']=unreal.register_slate_post_tick_callback(tick)
