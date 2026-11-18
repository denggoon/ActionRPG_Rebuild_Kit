"""공격과 기존 로코모션을 순차 검증하고 기본 편집 맵으로 복귀한다."""
import json
import runpy
import time
from pathlib import Path
import unreal

root=Path(unreal.Paths.project_dir()).resolve()
state={'started':time.time(),'waiting':time.monotonic(),'phase':'combat'}
runpy.run_path(str(root/'Scripts/verify_character_combat.py'))

def report_ready(path):
    return path.exists() and path.stat().st_mtime>=state['started']

def tick(delta):
    editor=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if 'pie' not in state and time.monotonic()-state['waiting']>3:
        editor.editor_request_begin_play();state['pie']=True
    if state['phase']=='combat':
        path=root/'Docs/Combat/play-verification.json'
        if report_ready(path):
            state['combat']=json.loads(path.read_text(encoding='utf-8'))['checks']
            state['phase']='locomotion'
            runpy.run_path(str(root/'Scripts/verify_character_locomotion.py'))
    elif state['phase']=='locomotion':
        path=root/'Docs/Porting/SeoyoonLocomotion/play-verification.json'
        if report_ready(path):
            state['locomotion']=json.loads(path.read_text(encoding='utf-8'))['checks']
            state['phase']='restore'
            editor.editor_request_end_play()
    elif not editor.is_in_play_in_editor():
        unreal.unregister_slate_post_tick_callback(state['handle'])
        unreal.EditorLoadingAndSavingUtils.load_map('/Game/Levels/MainSet_MMO')
        result={'combat':state['combat'],'locomotion':state['locomotion']}
        result['passed']=all(x['passed'] for x in result.values())
        (root/'Docs/Combat/regression-verification.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
        unreal.log('COMBAT_REGRESSION_COMPLETE '+str(result['passed']))

state['handle']=unreal.register_slate_post_tick_callback(tick)
