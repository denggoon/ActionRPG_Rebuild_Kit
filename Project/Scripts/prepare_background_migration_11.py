"""원본 파일을 보존하면서 독립된 편입 작업용 프로젝트를 만든다."""
import hashlib
import json
import shutil
from pathlib import Path

root = Path(__file__).resolve().parents[1]
report = json.loads((root/'Docs/Porting/MainSet11/source-dependencies.json').read_text(encoding='utf-8'))
stage = root/'Saved/MainSet11Migration'
assert not (stage/'Migration.uproject').exists(), '기존 작업 사본을 덮어쓰지 않습니다. 새 작업 폴더를 지정하세요.'
stage.mkdir(parents=True, exist_ok=True)
def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()
rows = [r for r in report['files'] if '/Import_20261001_164136/' not in r['package']]
isolated, hashes = set(), {}
for row in rows:
    source = Path(row['file'])
    package = row['package']
    relative = package.split('/',2)[2]+source.suffix
    dest = stage/('Content' if package.startswith('/Game/') else 'Plugins/meshy/Content')/relative
    dest.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source, dest)
    hashes[str(source)] = digest(source)
    existing = root/'Content'/relative
    if not package.startswith('/Game/') or not existing.exists() or digest(existing) != hashes[str(source)]:
        isolated.add(package)
changed = True
while changed:
    parents = {r['package'] for r in rows if any(d in isolated for d in report['edges'].get(r['package'],[]))}
    changed = bool(parents-isolated)
    isolated.update(parents)
mapping = {p:('/Game/Backgrounds/MainSet11/'+p[len('/Game/'):] if p.startswith('/Game/') else '/Game/Backgrounds/MainSet11/MeshyPlugin/'+p[len('/meshy/'):]) for p in sorted(isolated)}
project = {'FileVersion':3,'EngineAssociation':'5.8','Plugins':[{'Name':'PythonScriptPlugin','Enabled':True},{'Name':'meshy','Enabled':True}]}
(stage/'Migration.uproject').write_text(json.dumps(project,indent=2),encoding='utf-8')
plugin = {'FileVersion':3,'Version':1,'VersionName':'Migration','FriendlyName':'Meshy content migration','CanContainContent':True}
(stage/'Plugins/meshy/meshy.uplugin').write_text(json.dumps(plugin,indent=2),encoding='utf-8')
plan = {'mapping':mapping,'reused':[r['package'] for r in rows if r['package'] not in isolated], 'source_hashes':hashes}
(stage/'plan.json').write_text(json.dumps(plan,ensure_ascii=False,indent=2),encoding='utf-8')
print('편입 대상',len(mapping),'기존 재사용',len(plan['reused']),'작업 폴더',stage)

