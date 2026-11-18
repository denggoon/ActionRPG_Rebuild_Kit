"""같은 동작을 반복해 접촉 걸림과 복원이 안정적인지 확인한다."""
import unreal
import runpy
import time
import json
from pathlib import Path
root = Path(unreal.Paths.project_dir()).resolve()
state = {'results': [], 'started': time.time(), 'waiting': None}
runpy.run_path(str(root / 'Scripts/verify_secondary_motion.py'))

def tick(delta):
    path = root / 'Docs/SecondaryMotion/play-verification.json'
    if state['waiting'] is None:
        if not path.exists() or path.stat().st_mtime < state['started']:
            return
        data = json.loads(path.read_text(encoding='utf-8'))
        state['results'].append(data['checks'])
        (root / f'Docs/SecondaryMotion/LegContact/recovery-repeat-{len(state["results"])}.json').write_text(json.dumps(data['checks'], ensure_ascii=False, indent=2), encoding='utf-8')
        if len(state['results']) == 3:
            unreal.unregister_slate_post_tick_callback(state['handle'])
            report = {'passed': all(row['passed'] for row in state['results']), 'results': state['results']}
            (root / 'Docs/SecondaryMotion/LegContact/recovery-repeat-verification.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
            unreal.log('SECONDARY_RECOVERY_REPEAT_COMPLETE ' + str(report['passed']))
            return
        state['waiting'] = time.monotonic()
    if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world() or time.monotonic() - state['waiting'] < 1.5:
        return
    state['waiting'] = None
    state['started'] = time.time()
    runpy.run_path(str(root / 'Scripts/verify_secondary_motion.py'))

state['handle'] = unreal.register_slate_post_tick_callback(tick)
