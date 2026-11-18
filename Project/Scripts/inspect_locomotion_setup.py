"""Seoyoon 연결과 리타깃 API를 읽기 전용으로 기록한다."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
blueprint = unreal.load_asset('/Game/Ported/TestLevel/BP_Seoyoon')
defaults = unreal.get_default_object(blueprint.generated_class())
mesh = defaults.mesh.get_editor_property('skeletal_mesh_asset')
report = {'mesh': mesh.get_path_name(), 'skeleton': mesh.skeleton.get_path_name(),
          'animation_mode': str(defaults.mesh.get_editor_property('animation_mode')),
          'animation_class': str(defaults.mesh.get_editor_property('anim_class')),
          'animations': {name: defaults.get_editor_property(name).get_path_name()
                         for name in ['_idleAnimation', '_runAnimation', '_jumpAnimation']},
          'mesh_rotation': str(defaults.mesh.get_editor_property('relative_rotation')),
          'mesh_location': str(defaults.mesh.get_editor_property('relative_location'))}
for name in ['IKRigController', 'IKRetargeterController', 'IKRetargetBatchOperation',
             'AnimationLibrary', 'AnimationBlueprintLibrary', 'AnimPoseExtensions']:
    cls = getattr(unreal, name, None)
    report[name] = [item for item in dir(cls) if not item.startswith('_')] if cls else None
    if cls:
        for method in ['run_batch_retarget', 'get_bone_pose_for_time', 'get_ref_bone_pose',
                       'get_bone_names', 'get_anim_pose_at_time', 'auto_map_chains',
                       'apply_auto_generated_retarget_definition']:
            if hasattr(cls, method):
                report[name + '.' + method] = getattr(cls, method).__doc__
report['skeletal_mesh_api'] = [item for item in dir(mesh) if 'bone' in item or 'skeleton' in item]
path = root / 'Docs/Porting/SeoyoonLocomotion'
path.mkdir(parents=True, exist_ok=True)
(path / 'baseline.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print('SEOYOON_BASELINE_OK', report['mesh'], report['skeleton'])
