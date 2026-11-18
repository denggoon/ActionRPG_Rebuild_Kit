"""파츠 제작에 사용할 메시의 기준 관절과 대기·착석 자세를 기록한다."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
mapping = json.loads((root / 'Docs/RebuildKit/mannequin-meshes.json').read_text(encoding='utf-8'))
folder = root / 'SourceArt/Characters/MannequinAtlas'
folder.mkdir(exist_ok=True)
roles = {'Guard': 'MaleIdle', 'Innkeeper': 'MaleIdle', 'Market': 'FemaleIdle',
         'Blacksmith': 'MaleIdle', 'Child': 'SittingUpright'}
result = {}
for path in mapping:
    if '/Seoyoon/' in path:
        continue
    name = path.split('/')[-1]
    mesh = unreal.load_asset(path)
    role = name.split('_')[1]
    clip_path = (path.rsplit('/', 1)[0] + '/Animations/A_' + role + '_' + roles[role]
                 if role in roles else path.rsplit('/', 1)[0] + '/Animation/A_' + name[3:] + '_Idle')
    clip = unreal.load_asset(clip_path)
    pose_api = unreal.AnimPoseExtensions
    rest = pose_api.get_reference_pose(mesh.skeleton)
    posed = pose_api.get_anim_pose_at_time(clip, .35, unreal.AnimPoseEvaluationOptions())
    def extract(pose):
        frames = {}
        for bone in pose_api.get_bone_names(rest):
            tf = pose_api.get_bone_pose(pose, bone, unreal.AnimPoseSpaces.WORLD)
            frames[str(bone)] = [list(tf.translation.to_tuple()), list(tf.rotation.to_tuple()), list(tf.scale3d.to_tuple())]
        return frames
    result[name] = {'rest': extract(rest), 'posed': extract(posed)}
(folder / 'JointFrames.json').write_text(json.dumps(result, separators=(',', ':')), encoding='utf-8')
