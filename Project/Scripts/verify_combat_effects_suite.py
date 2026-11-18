"""연출 검증 후 기존 공격·이동 회귀 검증을 실행하고 기본 맵으로 복귀한다."""
import json
import runpy
import time
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
state = {'started': time.time(), 'regression': False}
runpy.run_path(str(root/'Scripts/verify_combat_effects.py'))

def tick(delta):
    path = root/('Docs/Combat/air-slam-suite-verification.json' if state['regression'] else 'Docs/Combat/effects-verification.json')
    if path.exists() and path.stat().st_mtime >= state['started']:
        if not state['regression']:
            state['effects'] = json.loads(path.read_text(encoding='utf-8'))['checks']
            state['regression'] = True
            state['started'] = time.time()
            runpy.run_path(str(root/'Scripts/verify_air_attack_suite.py'))
        else:
            unreal.unregister_slate_post_tick_callback(state['handle'])
            report = {'effects': state['effects'], 'regression': json.loads(path.read_text(encoding='utf-8'))}
            report['passed'] = report['effects']['passed'] and report['regression']['passed']
            (root/'Docs/Combat/effects-suite-verification.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
            unreal.log('COMBAT_EFFECTS_SUITE_COMPLETE '+str(report['passed']))

state['handle'] = unreal.register_slate_post_tick_callback(tick)
