"""공격 속도 측정 후 공격과 이동의 회귀 검증을 실행한다."""
import json
import runpy
import time
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
state = {'started': time.time(), 'regression': False}
runpy.run_path(str(root/'Scripts/verify_ground_attack_timing.py'))

def tick(delta):
    path = root/('Docs/Combat/air-slam-suite-verification.json' if state['regression'] else 'Docs/Combat/ground-timing-verification.json')
    if path.exists() and path.stat().st_mtime >= state['started']:
        if not state['regression']:
            state['timing'] = json.loads(path.read_text(encoding='utf-8'))['checks']
            state['regression'] = True
            state['started'] = time.time()
            runpy.run_path(str(root/'Scripts/verify_air_attack_suite.py'))
        else:
            unreal.unregister_slate_post_tick_callback(state['handle'])
            report = {'timing': state['timing'], 'regression': json.loads(path.read_text(encoding='utf-8'))}
            report['passed'] = report['timing']['passed'] and report['regression']['passed']
            (root/'Docs/Combat/ground-timing-suite-verification.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
            unreal.log('GROUND_TIMING_SUITE_COMPLETE '+str(report['passed']))

state['handle'] = unreal.register_slate_post_tick_callback(tick)
