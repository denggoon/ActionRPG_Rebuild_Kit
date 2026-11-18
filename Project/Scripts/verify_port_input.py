"""PlayerController 입력 큐에 키/축을 넣어 다음 프레임 결과를 검증한다."""
import json
import time
from pathlib import Path
import unreal

_world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
_player = unreal.GameplayStatics.get_player_character(_world, 0)
assert _player, 'PIE 플레이어가 있어야 입력 검증을 시작할 수 있습니다.'
_report = {}
_step = 0
_next = time.monotonic() + 1
_handle = None

def _tick(delta):
    global _step, _next, _handle
    if time.monotonic() < _next:
        return
    try:
        if _step == 0:
            for _ in range(4):
                if not _player.is_stylized_look_enabled():
                    break
                _player.toggle_stylized_look()
            assert not _player.is_stylized_look_enabled()
            _report['initial_hud'] = _player.get_hud_verification_state()
            _player.inject_input_for_verification('T', True, 1)
        elif _step == 1:
            _report['t_enabled'] = _player.is_stylized_look_enabled()
            _report['cel_slots'] = _player.get_cel_binding_count()
            assert _report['t_enabled']
            _player.inject_input_for_verification('T', False, 0)
            unreal.SystemLibrary.execute_console_command(_world, 'Shot SHOWUI filename=D:/Portfolio/UnrealProjects/MMO/Docs/Porting/TestLevel-cel.png')
        elif _step == 2:
            _player.inject_input_for_verification('T', True, 1)
        elif _step == 3:
            _report['second_t_style'] = str(_player.get_look_style())
            assert _player.is_stylized_look_enabled()
            _player.toggle_stylized_look()
            _player.toggle_stylized_look()
            _report['t_restored'] = not _player.is_stylized_look_enabled()
            assert _report['t_restored']
            _player.inject_input_for_verification('T', False, 0)
            _player.execute_hud_action_for_verification('ShowPreview', '팝업 검증', 0)
            _report['popup_open'] = _player.get_hud_verification_state()
        elif _step == 4:
            unreal.SystemLibrary.execute_console_command(_world, 'Shot SHOWUI filename=D:/Portfolio/UnrealProjects/MMO/Docs/Porting/TestLevel-popup.png')
            _player.inject_input_for_verification('T', True, 1)
        elif _step == 5:
            _report['t_after_ui'] = _player.is_stylized_look_enabled()
            assert _report['t_after_ui']
            _player.inject_input_for_verification('T', False, 0)
            for _ in range(4):
                if not _player.is_stylized_look_enabled():
                    break
                _player.toggle_stylized_look()
            _player.execute_hud_action_for_verification('ClosePopup', '', 0)
            _player.inject_input_for_verification('RightMouseButton', True, 1)
            _report['pitch_before'] = _player.get_camera_pitch_for_verification()
        elif _step == 6:
            _player.inject_input_for_verification('MouseY', True, -1)
        elif _step == 7:
            _report['pitch_down_drag'] = _player.get_camera_pitch_for_verification()
            assert _report['pitch_down_drag'] > _report['pitch_before']
            _player.inject_input_for_verification('MouseY', True, 1)
        elif _step == 8:
            _report['pitch_up_drag'] = _player.get_camera_pitch_for_verification()
            assert _report['pitch_up_drag'] < _report['pitch_down_drag']
            _player.inject_input_for_verification('RightMouseButton', False, 0)
            unreal.SystemLibrary.execute_console_command(_world, 'Shot SHOWUI filename=D:/Portfolio/UnrealProjects/MMO/Docs/Porting/TestLevel-original.png')
        elif _step == 9:
            _report['passed'] = True
            unreal.unregister_slate_post_tick_callback(_handle)
            Path(unreal.Paths.project_dir(), 'Docs/Porting/TestLevel-input-verification.json').write_text(json.dumps(_report,ensure_ascii=False,indent=2),encoding='utf-8')
            print('입력 검증 완료', _report)
            return
        _step += 1
        _next = time.monotonic() + 1.5
    except Exception as error:
        _report['error'] = repr(error)
        _report['failed_step'] = _step
        unreal.unregister_slate_post_tick_callback(_handle)
        Path(unreal.Paths.project_dir(), 'Docs/Porting/TestLevel-input-verification.json').write_text(json.dumps(_report,ensure_ascii=False,indent=2),encoding='utf-8')
        unreal.log_error(str(_report))

_handle = unreal.register_slate_post_tick_callback(_tick)
print('입력 검증 예약 완료')
