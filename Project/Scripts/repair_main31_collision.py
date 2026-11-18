"""이전 맵을 보존하고 새 배경의 확정된 충돌 회귀만 수정한다."""
import hashlib
import json
import shutil
import sys
from pathlib import Path
import unreal
root = Path('D:/Portfolio/UnrealProjects/MMO')
sys.path.insert(0, str(root/'Scripts'))
from main31_collision_policy import apply_collision_policy
output = root/'Docs/Porting/MainSet31/CollisionAudit'
map_file = root/'Content/Levels/MainSet31_MMO.umap'
backup = root/'Saved/Main31CollisionSafety/MainSet31_MMO.umap'
backup.parent.mkdir(parents=True, exist_ok=True)
if not backup.exists():
    shutil.copy2(map_file, backup)
old_file = root/'Content/Levels/MainSet14_MMO.umap'
old_hash = hashlib.sha256(old_file.read_bytes()).hexdigest()
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert level.load_level('/Game/Levels/MainSet31_MMO')
actors = list(unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors())
result = apply_collision_policy(actors)
assert level.save_current_level()
assert hashlib.sha256(old_file.read_bytes()).hexdigest() == old_hash
result.update({'previous_map_unchanged': True,'previous_map_sha256': old_hash,'before_sha256':hashlib.sha256(backup.read_bytes()).hexdigest(),'after_sha256':hashlib.sha256(map_file.read_bytes()).hexdigest()})
(output/'repair.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
print('MAIN31_COLLISION_REPAIR',result)
