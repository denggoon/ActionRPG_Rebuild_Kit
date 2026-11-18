"""PIE에서 콤보·방향·이동 잠금·취소·무기 소환과 회수를 검증한다."""
import json
import math
import time
from pathlib import Path
import unreal

root=Path(unreal.Paths.project_dir()).resolve()
output=root/'Docs/Combat'
state={'waiting':time.monotonic(),'t':0,'events':set(),'samples':[],'settled':False,'captures':set()}

def finish(error=None):
    unreal.unregister_slate_post_tick_callback(state['handle'])
    rows=state['samples']
    combo=[r for r in rows if r['scenario']=='combo']
    locked=[r for r in combo if r['stage']>0]
    cancel=[r for r in rows if r['scenario']=='cancel']
    attack_path=sum(math.dist(a['position'][:2],b['position'][:2]) for a,b in zip(rows,rows[1:])
                    if a['scenario']=='combo' and a['stage'] and b['stage'])
    checks={'combo_stages':sorted({r['stage'] for r in combo if r['stage']}),
            'combo_123':{1,2,3}<={r['stage'] for r in combo},
            'locked_speed':max((r['speed'] for r in locked),default=999),
            # 방향 입력을 계속 주어도 전체 이동은 세 타의 전진 거리 안에 있어야 한다.
            # 긴 프레임에서는 누적 이동과 이전 프레임의 몽타주 진행도를 비교하지 않는다.
            'attack_path_cm':attack_path,
            'input_movement_blocked':bool(locked) and attack_path<=385,
            'turns_while_attacking':bool(locked) and max(r['yaw'] for r in locked)-min(r['yaw'] for r in locked)>30,
            'weapon_shown':any(r['weapon']>.99 for r in locked),
            'weapon_hidden_after':any(4.5<r['t']<5.4 and r['weapon']==0 and r['stage']==0 for r in rows),
            'movement_cancel':any(r['stage']==0 and r['speed']>100 for r in cancel),
            'no_attack_popup':all(not r['popup'] for r in rows),
            'jump_blocked':all(not r['falling'] for r in locked),
            'air_attack_accepted':state.get('air_accepted',False),
            'error':error}
    checks['passed']=not error and all(checks[k] for k in ['combo_123','input_movement_blocked','turns_while_attacking','weapon_shown','weapon_hidden_after','movement_cancel','no_attack_popup','jump_blocked','air_attack_accepted'])
    (output/'play-verification.json').write_text(json.dumps({'checks':checks,'samples':rows},ensure_ascii=False,indent=2),encoding='utf-8')
    unreal.log('CHARACTER_COMBAT_CHECK '+str(checks))
    world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    pawn=unreal.GameplayStatics.get_player_character(world,0) if world else None
    if pawn:
        pawn.set_virtual_movement_input(unreal.Vector2D())

def once(key, condition, action):
    if condition and key not in state['events']:
        action();state['events'].add(key)

def tick(delta):
    try:
        world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
        pawn=unreal.GameplayStatics.get_player_character(world,0) if world else None
        if not pawn:
            if time.monotonic()-state['waiting']>180:
                finish('PIE 대기 시간 초과')
            return
        movement=pawn.get_editor_property('character_movement')
        combat=pawn.get_component_by_class(unreal.CharacterCombatComponent)
        assert combat and combat.get_editor_property('_attackSet'),'공격 세트 연결 누락'
        if not state['settled']:
            if movement.is_falling():
                return
            state['settled']=True
            pos=pawn.get_actor_location()
            pawn.set_actor_location(unreal.Vector(-250,-250,pos.z),False,False)
            pawn.set_actor_rotation(unreal.Rotator(pitch=0,yaw=225,roll=0),False)
            pawn.set_camera_state_for_verification(.5,0,25)
        state['t']+=delta;t=state['t']
        stage=combat.get_attack_stage();progress=combat.get_attack_progress()
        scenario='combo' if t<4.5 else 'cancel' if 5.5<=t<7 else 'other'
        hud=json.loads(pawn.get_hud_verification_state())
        pos=pawn.get_actor_location()
        state['samples'].append({'t':round(t,4),'scenario':scenario,'stage':stage,'progress':progress,
            'speed':pawn.get_velocity().length(),'yaw':pawn.get_actor_rotation().yaw,
            'position':[pos.x,pos.y,pos.z],'weapon':combat.get_weapon_visibility(),
            'popup':hud.get('PopupLayer',False),'falling':movement.is_falling()})
        # 실제 HUD 공격 이벤트로 시작하고 입력을 한 타씩 예약한다.
        once('attack1',t>=.6,lambda:pawn.execute_hud_action_for_verification('ShowPreview','공격',0))
        once('queue2',stage==1 and progress>.35 and t<4.5,lambda:pawn.request_attack())
        once('queue3',stage==2 and progress>.35 and t<4.5,lambda:pawn.request_attack())
        once('blocked_jump',stage==2 and progress>.55 and t<4.5,lambda:pawn.request_jump())
        pawn.set_virtual_movement_input(unreal.Vector2D(0,.6) if 1<t<3.9 else unreal.Vector2D(.6,0) if 5.7<t<6.8 else unreal.Vector2D())
        once('cancel_attack',t>=5.5,lambda:pawn.request_attack())
        once('jump',t>=7.5,lambda:pawn.request_jump())
        if 7.55<t<8 and movement.is_falling() and 'air' not in state['events']:
            state['air_accepted']=pawn.request_attack();state['events'].add('air');combat.cancel_attack();pawn.stop_jumping()
        for condition,name in [(stage==1 and .25<progress<.5 and t<4.5,'attack1'),
                               (stage==2 and .3<progress<.55 and t<4.5,'attack2'),
                               (stage==3 and .4<progress<.55 and t<4.5,'attack3'),
                               (.63<t<.72,'summon'),(4.3<t<4.4,'dismissed')]:
            if condition and name not in state['captures']:
                unreal.SystemLibrary.execute_console_command(world,'Shot SHOWUI filename='+str(output/(name+'.png')).replace('\\','/'))
                state['captures'].add(name)
        if t>10:
            finish()
    except Exception as error:
        finish(str(error))

state['handle']=unreal.register_slate_post_tick_callback(tick)
