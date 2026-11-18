"""Slate 히트 검사부터 캐릭터 이동/정지까지 조이스틱 드래그를 검증한다."""
import json
import time
from pathlib import Path
import unreal

world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
player=unreal.GameplayStatics.get_player_character(world,0)
assert player
report={}
step=0
next_time=time.monotonic()+1
handle=None
def state():
    return json.loads(player.get_hud_verification_state())
def route(phase,x=0,y=0):
    return player.route_joystick_for_verification(phase,unreal.Vector2D(x,y))
def overlaps(a,b):
    return a[0]<b[2] and a[2]>b[0] and a[1]<b[3] and a[3]>b[1]
def finish():
    unreal.unregister_slate_post_tick_callback(handle)
    viewport=unreal.GameplayStatics.get_player_controller(world,0).get_viewport_size()
    Path(unreal.Paths.project_dir(),f'Docs/Porting/joystick-{viewport[0]}x{viewport[1]}-verification.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
def tick(delta):
    global step,next_time,start
    if time.monotonic()<next_time:
        return
    try:
        if step==0:
            s=state()
            report['initial']=s
            assert not overlaps(s['joystick_bounds'],s['minimap_bounds'])
            assert not overlaps(s['joystick_bounds'],s['chat_bounds'])
            assert route('down'), '실제 Slate 히트 경로에서 클릭이 처리되지 않음'
            assert state()['joystick_dragging']
            assert abs(state()['joystick_x'])<.001
            route('move',.05,0)
            assert abs(state()['joystick_x'])<.001
            start=player.get_actor_location()
            route('move',1,0)
        elif step==1:
            report['distance']=float((player.get_actor_location()-start).length())
            report['full_speed']=float(player.get_velocity().length())
            assert report['distance']>5, '조이스틱으로 캐릭터가 이동하지 않음'
            assert state()['joystick_x']>.99
            route('move',.5,0)
        elif step==2:
            report['half_speed']=float(player.get_velocity().length())
            assert .1<state()['joystick_x']<.5
            assert report['half_speed']<report['full_speed']*.8
            route('move',5,0)
            assert abs(state()['joystick_x']-1)<.001
            assert route('up',5,0), '영역 밖에서 포인터 해제가 처리되지 않음'
            assert not state()['joystick_dragging'] and state()['joystick_x']==0
        elif step==3:
            report['released_speed']=float(player.get_velocity().length())
            assert report['released_speed']<1
            route('down',1,0)
            assert state()['joystick_dragging']
            route('deactivate')
            assert not state()['joystick_dragging'] and state()['joystick_x']==0
            route('up')
            route('down',1,0)
            player.execute_hud_action_for_verification('ShowPreview','조이스틱 검증',0)
            assert not state()['joystick_dragging']
            route('up')
            route('down',1,0)
            assert not state()['joystick_dragging']
            route('up')
            player.execute_hud_action_for_verification('ClosePopup','',0)
        elif step==4:
            report['passed']=True
            finish()
            unreal.SystemLibrary.execute_console_command(world,'Shot SHOWUI filename=D:/Portfolio/UnrealProjects/MMO/Docs/Porting/joystick-layout.png')
            print('조이스틱 검증 통과',report)
            return
        step+=1
        next_time=time.monotonic()+.8
    except Exception as error:
        report.update(error=repr(error),failed_step=step,state=state())
        route('up')
        finish()
        unreal.log_error(str(report))
handle=unreal.register_slate_post_tick_callback(tick)
