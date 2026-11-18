"""검증된 새 배경만 편입하고 원본과 기존 공용 에셋의 해시를 확인한다."""
import hashlib
import json
import shutil
from pathlib import Path

root = Path(__file__).resolve().parents[1]
stage = root/'Saved/MainSet31Migration'
plan = json.loads((stage/'plan.json').read_text(encoding='utf-8'))
assert (stage/'result.json').exists()
for file,expected in plan['source_hashes'].items():
    assert hashlib.sha256(Path(file).read_bytes()).hexdigest() == expected,file
for package in plan['mapping'].values():
    relative = package[len('/Game/'):]
    source = next(p for ext in ['.umap','.uasset'] if (p:=stage/'Content'/(relative+ext)).exists())
    target = root/'Content'/(relative+source.suffix)
    assert not target.exists(),target
    target.parent.mkdir(parents=True,exist_ok=True)
    shutil.copy2(source,target)
shutil.copy2(stage/'plan.json',root/'Docs/Porting/MainSet31/migration-plan.json')
shutil.copy2(stage/'result.json',root/'Docs/Porting/MainSet31/migration-result.json')
print('BACKGROUND_INSTALLED',len(plan['mapping']))

