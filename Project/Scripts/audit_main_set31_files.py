"""전달 원본과 이전 MMO 레벨의 파일 보존 여부를 확인한다."""
import hashlib
import json
from pathlib import Path

root = Path(__file__).resolve().parents[1]
output = root / 'Docs/Porting/MainSet31'
plan = json.loads((output / 'migration-plan.json').read_text(encoding='utf-8'))
def digest(path):
    with Path(path).open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()
changed = [path for path, expected in plan['source_hashes'].items() if digest(path) != expected]
before = json.loads((root / 'Saved/MainSet31Backup/before.json').read_text(encoding='utf-8'))
old_map = 'Content/Levels/MainSet14_MMO.umap'
old_preserved = digest(root / old_map) == before[old_map]
assert not changed, changed
assert old_preserved
result = {'source_files_checked': len(plan['source_hashes']), 'source_files_changed': changed,
          'previous_map_preserved': old_preserved, 'previous_map_sha256': before[old_map],
          'new_map_sha256': digest(root / 'Content/Levels/MainSet31_MMO.umap'),
          'default_map': '/Game/Levels/MainSet31_MMO'}
(output / 'file-preservation.json').write_text(json.dumps(result, ensure_ascii=False, indent=2), encoding='utf-8')
print('MAIN31_FILE_PRESERVATION_OK', len(plan['source_hashes']))
