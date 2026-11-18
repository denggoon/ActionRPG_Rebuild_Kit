"""강화한 전진과 기존 공격 취소를 검증하고 기본 편집 맵으로 복귀한다."""
import json
import runpy
import time
from pathlib import Path
import unreal

root=Path(unreal.Paths.project_dir()).resolve()
state={'started':time.time(),'phase':'advance'}
runpy.run_path(str(root/'Scripts/verify_attack_advance.py'))

def ready(path):
    return path.exists() and path.stat().st_mtime>=state['started']

def tick(delta):
    editor=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if state['phase']=='advance':
        path=root/'Docs/Combat/advance-verification.json'
        if ready(path):
            state['advance']=json.loads(path.read_text(encoding='utf-8'))['checks']
            state['phase']='combat'
            runpy.run_path(str(root/'Scripts/verify_character_combat.py'))
    elif state['phase']=='combat':
        path=root/'Docs/Combat/play-verification.json'
        if ready(path):
            state['combat']=json.loads(path.read_text(encoding='utf-8'))['checks']
            state['phase']='restore'
            editor.editor_request_end_play()
    elif not editor.is_in_play_in_editor():
        unreal.unregister_slate_post_tick_callback(state['handle'])
        unreal.EditorLoadingAndSavingUtils.load_map('/Game/Levels/MainSet_MMO')
        result={'advance':state['advance'],'combat':state['combat']}
        result['passed']=all(x['passed'] for x in result.values())
        (root/'Docs/Combat/strong-advance-verification.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
        unreal.log('STRONG_ATTACK_ADVANCE_COMPLETE '+str(result['passed']))

state['handle']=unreal.register_slate_post_tick_callback(tick)
