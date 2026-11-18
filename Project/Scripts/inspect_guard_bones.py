import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir())
mesh=unreal.load_asset(json.loads((root/'Docs/Porting/SeoyoonLocomotion/baseline.json').read_text(encoding='utf-8'))['mesh'])
pose=unreal.AnimPoseExtensions.get_reference_pose(mesh.skeleton)
names=unreal.AnimPoseExtensions.get_bone_names(pose)
(root/'Saved/guard_target_bones.json').write_text(json.dumps([str(n) for n in names],indent=2))
