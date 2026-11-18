"""새 배경을 독립 작업 사본에서 처리하고 기존 MMO 에셋과의 충돌을 분리한다."""
import hashlib
import json
import shutil
from pathlib import Path

root = Path(__file__).resolve().parents[1]
report = json.loads((root / 'Docs/Porting/MainSet31/source.json').read_text(encoding='utf-8'))
stage = root / 'Saved/MainSet31Migration'
assert not (stage / 'Migration.uproject').exists(), '기존 작업 사본을 덮어쓰지 않습니다.'
stage.mkdir(parents=True, exist_ok=True)

def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()

isolated, hashes = set(), {}
for row in report['files']:
    source = Path(row['file'])
    package = row['package']
    relative = package.split('/', 2)[2] + source.suffix
    destination = stage / ('Content' if package.startswith('/Game/') else 'Plugins/meshy/Content') / relative
    destination.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source, destination)
    hashes[str(source)] = digest(source)
    existing = root / 'Content' / relative
    if not package.startswith('/Game/') or not existing.exists() or digest(existing) != hashes[str(source)]:
        isolated.add(package)
while True:
    parents = {p for p, dependencies in report['edges'].items() if any(d in isolated for d in dependencies)}
    added = parents - isolated
    isolated.update(added)
    if not added:
        break
mapping = {p: '/Game/Backgrounds/MainSet31/' + (p.removeprefix('/Game/') if p.startswith('/Game/') else 'MeshyPlugin/' + p.removeprefix('/meshy/')) for p in sorted(isolated)}
assert '/Game/Main_set31' in mapping
(stage / 'Plugins/meshy').mkdir(parents=True, exist_ok=True)
(stage / 'Plugins/meshy/meshy.uplugin').write_text(json.dumps({'FileVersion': 3, 'Version': 1, 'VersionName': 'Migration', 'FriendlyName': 'Meshy content migration', 'CanContainContent': True}, indent=2), encoding='utf-8')
(stage / 'Migration.uproject').write_text(json.dumps({'FileVersion': 3, 'EngineAssociation': '5.8', 'Plugins': [{'Name': 'PythonScriptPlugin', 'Enabled': True}, {'Name': 'meshy', 'Enabled': True}]}, indent=2), encoding='utf-8')
plan = {'mapping': mapping, 'reused': [r['package'] for r in report['files'] if r['package'] not in isolated], 'source_hashes': hashes}
(stage / 'plan.json').write_text(json.dumps(plan, ensure_ascii=False, indent=2), encoding='utf-8')
print('MAIN31_STAGE_READY', len(mapping), '재사용', len(plan['reused']))
