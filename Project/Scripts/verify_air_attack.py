"""일반 점프와 더블 점프의 공중 공격·이동 잠금·착지 유지를 검증한다."""
import json
import math
import time
from pathlib import Path
import unreal

root=Path(unreal.Paths.project_dir()).resolve()
state={'waiting':time.monotonic(),'t':-2,'events':set(),'rows':[],'settled':False,'captures':set()}

def once(key,condition,action):
    if condition and key not in state['events']:
        action();state['events'].add(key)

def finish(error=None):
    unreal.unregister_slate_post_tick_callback(state['handle'])
    rows=state['rows'];checks={}
    for case in ['single','double']:
        sample=[r for r in rows if r['case']==case]
        active=[r for r in sample if r['phase']!='NONE']
        recovery=[r for r in active if r['phase']=='LANDING_RECOVERY']
        checks[case]={'phases':sorted({r['phase'] for r in active}),
            'all_phases':{'RAISING','STRIKING','LANDING_RECOVERY'}<={r['phase'] for r in active},
            'rises_while_raising':any(r['phase']=='RAISING' and r['vertical_speed']>30 for r in active),
            'falls_while_striking':any(r['phase']=='STRIKING' and r['falling'] and r['vertical_speed']<-30 for r in active),
            'airborne_hover_seconds':sum(max(0,b['world_t']-a['world_t']) for a,b in zip(sample,sample[1:])
                                        if a['phase'] in ['RAISING','STRIKING'] and a['falling'] and abs(a['vertical_speed'])<5),
            'gravity_restored':all(abs(r['gravity_scale']-1)<.001 for r in sample if r['phase']=='LANDING_RECOVERY'),
            'horizontal_path_cm':sum(math.dist(a['position'][:2],b['position'][:2]) for a,b in zip(sample,sample[1:]) if a['attacking'] and b['attacking']),
            'turns':bool(active) and max(r['yaw'] for r in active)-min(r['yaw'] for r in active)>20,
            'recovery_seconds':recovery[-1]['world_t']-recovery[0]['world_t'] if recovery else 0,
            'recovered':any(r['phase']=='NONE' and r['t']>(5 if case=='single' else 10) for r in sample),
            'jump_count':max((r['jumps'] for r in sample),default=0)}
        c=checks[case]
        c['passed']=c['all_phases'] and c['rises_while_raising'] and c['falls_while_striking'] and c['airborne_hover_seconds']<.04 and c['gravity_restored'] and c['horizontal_path_cm']<.5 and c['turns'] and .25<c['recovery_seconds']<.45 and c['recovered'] and c['jump_count']==(1 if case=='single' else 2)
    checks['error']=error;checks['passed']=not error and all(checks[c]['passed'] for c in ['single','double'])
    (root/'Docs/Combat/air-slam-verification.json').write_text(json.dumps({'checks':checks,'samples':rows},ensure_ascii=False,indent=2),encoding='utf-8')
    unreal.log('AIR_SLAM_CHECK '+str(checks))
    world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    pawn=unreal.GameplayStatics.get_player_character(world,0) if world else None
    if pawn:
        pawn.set_virtual_movement_input(unreal.Vector2D())

def tick(delta):
    try:
        editor=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
        world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
        pawn=unreal.GameplayStatics.get_player_character(world,0) if world else None
        if not pawn:
            once('pie',time.monotonic()-state['waiting']>3,lambda:editor.editor_request_begin_play())
            return
        movement=pawn.get_editor_property('character_movement')
        combat=pawn.get_component_by_class(unreal.CharacterCombatComponent)
        if not state['settled']:
            if movement.is_falling():
                return
            state['settled']=True
            pos=pawn.get_actor_location();pawn.set_actor_location(unreal.Vector(-400,-400,pos.z),False,False)
            pawn.set_actor_rotation(unreal.Rotator(pitch=0,yaw=225,roll=0),False)
            pawn.set_camera_state_for_verification(.9,0,25)
        state['t']+=delta;t=state['t'];case='single' if t<6 else 'double'
        phase=str(combat.get_air_attack_phase()).split('.')[-1].split(':')[0]
        pos=pawn.get_actor_location()
        state['rows'].append({'t':t,'world_t':unreal.GameplayStatics.get_time_seconds(world),'case':case,'phase':phase,
            'attacking':combat.is_attacking(),'position':[pos.x,pos.y,pos.z],'yaw':pawn.get_actor_rotation().yaw,
            'vertical_speed':pawn.get_velocity().z,'gravity_scale':movement.get_editor_property('gravity_scale'),
            'falling':movement.is_falling(),'jumps':pawn.get_editor_property('jump_current_count'),'weapon':combat.get_weapon_visibility()})
        once('jump1',t>.6,lambda:pawn.request_jump())
        once('release1',t>.7,lambda:pawn.stop_jumping())
        once('air1',t>.85,lambda:pawn.execute_hud_action_for_verification('ShowPreview','공격',0))
        once('jump2',t>6.2,lambda:pawn.request_jump())
        once('release2',t>6.3,lambda:pawn.stop_jumping())
        once('double',t>6.5,lambda:pawn.request_jump())
        once('release_double',t>6.6,lambda:pawn.stop_jumping())
        once('air2',t>6.75,lambda:pawn.request_attack())
        pawn.set_virtual_movement_input(unreal.Vector2D(0,.7 if case=='single' else -.7) if combat.is_attacking() else unreal.Vector2D())
        for name in ['RAISING','STRIKING','DESCENDING','LANDING_RECOVERY']:
            if case=='single' and phase==name and name not in state['captures']:
                unreal.SystemLibrary.execute_console_command(world,'Shot SHOWUI filename='+str(root/'Docs/Combat'/('air_'+name+'.png')).replace('\\','/'))
                state['captures'].add(name)
        if t>12:
            finish()
    except Exception as error:
        finish(str(error))

state['handle']=unreal.register_slate_post_tick_callback(tick)

