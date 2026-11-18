"""공중 공격과 지상 공격·기존 이동을 순차 검증하고 기본 맵으로 복귀한다."""
import json
import runpy
import time
from pathlib import Path
import unreal

root=Path(unreal.Paths.project_dir()).resolve()
phases=[('air','verify_air_attack.py','Docs/Combat/air-slam-verification.json'),
        ('held_attack','verify_held_attack.py','Docs/Combat/held-attack-verification.json'),
        ('combo_cycle','verify_combo_cycle.py','Docs/Combat/combo-cycle-verification.json'),
        ('advance','verify_attack_advance.py','Docs/Combat/advance-verification.json'),
        ('combat','verify_character_combat.py','Docs/Combat/play-verification.json'),
        ('locomotion','verify_character_locomotion.py','Docs/Porting/SeoyoonLocomotion/play-verification.json')]
state={'started':time.time(),'index':0,'results':{}}
runpy.run_path(str(root/'Scripts'/phases[0][1]))

def tick(delta):
    editor=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if state['index']<len(phases):
        name,script,report=phases[state['index']];path=root/report
        if path.exists() and path.stat().st_mtime>=state['started']:
            state['results'][name]=json.loads(path.read_text(encoding='utf-8'))['checks']
            state['index']+=1
            if state['index']<len(phases):
                state['started']=time.time()
                runpy.run_path(str(root/'Scripts'/phases[state['index']][1]))
            else:
                editor.editor_request_end_play()
    elif not editor.is_in_play_in_editor():
        unreal.unregister_slate_post_tick_callback(state['handle'])
        unreal.EditorLoadingAndSavingUtils.load_map('/Game/Levels/MainSet_MMO')
        result=state['results'];result['passed']=all(x['passed'] for x in result.values())
        (root/'Docs/Combat/air-slam-suite-verification.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
        unreal.log('AIR_SLAM_SUITE_COMPLETE '+str(result['passed']))

state['handle']=unreal.register_slate_post_tick_callback(tick)
