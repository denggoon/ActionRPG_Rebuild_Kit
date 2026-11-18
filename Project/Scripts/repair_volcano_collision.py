"""화산 전용 에셋만 보정하고 이전 마을 충돌·배치를 보존한다."""
import hashlib
import json
import shutil
import sys
from pathlib import Path
import unreal
root=Path('D:/Portfolio/UnrealProjects/MMO')
sys.path.insert(0,str(root/'Scripts'))
from volcano_collision_policy import apply_volcano_collision_policy
output=root/'Docs/Porting/MainSet31/VolcanoCollision'
policy=json.loads((output/'policy.json').read_text())
backup=root/'Saved/VolcanoCollisionSafety'
files=[]
for path in policy['meshes']:
    package=path.split('.')[0]
    file=root/'Content'/(package[len('/Game/'):]+'.uasset')
    target=backup/file.relative_to(root)
    target.parent.mkdir(parents=True,exist_ok=True)
    if not target.exists():shutil.copy2(file,target)
    files.append({'file':str(file.relative_to(root)),'before':hashlib.sha256(target.read_bytes()).hexdigest()})
map_file=root/'Content/Levels/MainSet31_MMO.umap'
old_file=root/'Content/Levels/MainSet14_MMO.umap'
map_hash=hashlib.sha256(map_file.read_bytes()).hexdigest()
old_hash=hashlib.sha256(old_file.read_bytes()).hexdigest()
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Levels/MainSet31_MMO')
actors=list(unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors())
count=apply_volcano_collision_policy(actors)
for row in files:row['after']=hashlib.sha256((root/row['file']).read_bytes()).hexdigest()
assert hashlib.sha256(map_file.read_bytes()).hexdigest()==map_hash
assert hashlib.sha256(old_file.read_bytes()).hexdigest()==old_hash
(output/'repair.json').write_text(json.dumps({'mesh_count':count,'map_unchanged':True,'old_map_unchanged':True,'files':files},ensure_ascii=False,indent=2),encoding='utf-8')
print('VOLCANO_REPAIR',count)
