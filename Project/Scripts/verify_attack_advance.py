"""공격 전진 거리·방향 입력·벽 충돌·콤보 연결의 실제 PIE 결과를 기록한다."""
import json
import math
import time
from pathlib import Path
import unreal

root=Path(unreal.Paths.project_dir()).resolve()
output=root/'Docs/Combat'
state={'waiting':time.monotonic(),'t':-3.0,'events':set(),'rows':[],'settled':False,'captures':set(),'wall':None}

def once(name, condition, action):
    if condition and name not in state['events']:
        action();state['events'].add(name)

def finish(error=None):
    unreal.unregister_slate_post_tick_callback(state['handle'])
    rows=state['rows']
    distances={str(i):sum(math.dist(a['position'][:2],b['position'][:2]) for a,b in zip(rows,rows[1:])
                         if a['scenario']=='straight' and a['stage']==i) for i in [1,2,3]}
    turns=[r for r in rows if r['scenario']=='turn' and r['stage']]
    wall=[r for r in rows if r['scenario']=='wall']
    moved=max((math.dist(r['position'][:2],state['wall_origin'][:2]) for r in wall),default=999) if wall else 999
    checks={'advance_cm':distances,'advance_distances':all(abs(distances[str(i)]-expected)<7 for i,expected in enumerate([90,110,180],1)),
            'left_click_starts_attack':any(r['scenario']=='straight' and r['stage']==1 for r in rows),
            'combo_123':{1,2,3}<={r['stage'] for r in rows if r['scenario']=='straight'},
            'turn_input_works':bool(turns) and max(r['yaw'] for r in turns)-min(r['yaw'] for r in turns)>30,
            'wall_travel_cm':moved,'wall_blocks_advance':15<moved<55,
            'weapon_dismissed':bool(rows) and rows[-1]['stage']==0 and rows[-1]['weapon']==0,
            'no_popup':all(not r['popup'] for r in rows),'error':error}
    checks['passed']=not error and all(checks[k] for k in ['advance_distances','left_click_starts_attack','combo_123','turn_input_works','wall_blocks_advance','weapon_dismissed','no_popup'])
    (output/'advance-verification.json').write_text(json.dumps({'checks':checks,'samples':rows},ensure_ascii=False,indent=2),encoding='utf-8')
    unreal.log('ATTACK_ADVANCE_CHECK '+str(checks))
    world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    pawn=unreal.GameplayStatics.get_player_character(world,0) if world else None
    if pawn:
        pawn.set_virtual_movement_input(unreal.Vector2D())
    if state['wall']:
        state['wall'].destroy_actor()

def create_wall(world,pawn):
    pos=pawn.get_actor_location();forward=pawn.get_actor_forward_vector()
    state['wall_origin']=[pos.x,pos.y,pos.z]
    assert unreal.CharacterCombatEditorLibrary.spawn_movement_obstacle_for_verification(pawn)
    state['wall']=next(actor for actor in unreal.GameplayStatics.get_all_actors_of_class(world,unreal.StaticMeshActor)
                       if actor.get_name().startswith('CombatVerificationObstacle'))

def tick(delta):
    try:
        editor=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
        world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
        pawn=unreal.GameplayStatics.get_player_character(world,0) if world else None
        if not pawn:
            once('start_pie',time.monotonic()-state['waiting']>3,lambda:editor.editor_request_begin_play())
            if time.monotonic()-state['waiting']>180:
                finish('PIE 시작 실패')
            return
        movement=pawn.get_editor_property('character_movement')
        combat=pawn.get_component_by_class(unreal.CharacterCombatComponent)
        if not state['settled']:
            if movement.is_falling():
                return
            state['settled']=True
            pos=pawn.get_actor_location()
            pawn.set_actor_location(unreal.Vector(-400,-400,pos.z),False,False)
            pawn.set_actor_rotation(unreal.Rotator(pitch=0,yaw=225,roll=0),False)
            pawn.set_camera_state_for_verification(.9,0,25)
            controller=unreal.GameplayStatics.get_player_controller(world,0)
            width,height=controller.get_viewport_size()
            controller.set_mouse_location(width//2,height//2)
        state['t']+=delta;t=state['t']
        stage=combat.get_attack_stage();progress=combat.get_attack_progress()
        scenario='straight' if t<5 else 'turn' if t<10 else 'wall'
        pos=pawn.get_actor_location()
        hands={name:[v.x,v.y,v.z] for name in ['LeftHand','RightHand','Head'] for v in [pawn.mesh.get_socket_location(name)-pos]}
        if t>=0:
            state['rows'].append({'t':t,'scenario':scenario,'stage':stage,'progress':progress,'position':[pos.x,pos.y,pos.z],
                'yaw':pawn.get_actor_rotation().yaw,'speed':pawn.get_velocity().length(),'weapon':combat.get_weapon_visibility(),
                'popup':json.loads(pawn.get_hud_verification_state())['PopupLayer'],'bones':hands})
        once('left_down',t>=.6,lambda:pawn.inject_input_for_verification('LeftMouseButton',True,1))
        once('left_up',t>=.65,lambda:pawn.inject_input_for_verification('LeftMouseButton',False,0))
        for number,limit in [(1,5),(2,10),(3,16)]:
            active=(0<=t<5) if number==1 else (5<=t<10) if number==2 else (10<=t<16)
            once('queue2_'+str(number),active and stage==1 and progress>.35,lambda:pawn.request_attack())
            once('queue3_'+str(number),active and stage==2 and progress>.35,lambda:pawn.request_attack())
        once('turn_attack',t>=5.6,lambda:pawn.execute_hud_action_for_verification('ShowPreview','공격',0))
        pawn.set_virtual_movement_input(unreal.Vector2D(0,.65) if 6<t<8.5 else unreal.Vector2D())
        once('wall',t>=10.1,lambda:create_wall(world,pawn))
        once('wall_attack',t>=10.6,lambda:pawn.request_attack())
        for index in [1,2,3]:
            name='advance_attack'+str(index)
            if 0<t<5 and stage==index and .35<progress<.50 and name not in state['captures']:
                unreal.SystemLibrary.execute_console_command(world,'Shot SHOWUI filename='+str(output/(name+'.png')).replace('\\','/'))
                state['captures'].add(name)
        if t>16:
            finish()
    except Exception as error:
        finish(str(error))

state['handle']=unreal.register_slate_post_tick_callback(tick)
