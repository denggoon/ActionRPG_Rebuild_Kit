"""Mixamo 원본을 별도 폴더로 임포트하고 리타깃 준비 자료를 기록한다."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
folder = '/Game/Characters/Seoyoon/Locomotion'
tools = unreal.AssetToolsHelpers.get_asset_tools()
unreal.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')


def import_fbx(filename, name, mesh=False, skeleton=None):
    destination = folder + '/Source'
    existing = unreal.load_asset(destination + '/' + name)
    if existing and (not mesh or existing.skeleton):
        return existing
    options = unreal.FbxImportUI()
    options.automated_import_should_detect_type = False
    options.import_mesh = mesh
    options.import_as_skeletal = True
    options.import_animations = not mesh
    options.import_materials = False
    options.import_textures = False
    options.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH if mesh else unreal.FBXImportType.FBXIT_ANIMATION
    options.original_import_type = options.mesh_type_to_import
    if skeleton:
        options.skeleton = skeleton
    if not mesh:
        options.anim_sequence_import_data.set_editor_property('animation_length', unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
        options.anim_sequence_import_data.set_editor_property('use_default_sample_rate', True)
    task = unreal.AssetImportTask()
    task.filename = str(filename)
    task.destination_path = destination
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = True
    task.options = options
    task.factory = unreal.FbxFactory()
    tools.import_asset_tasks([task])
    assets = task.get_objects()
    selected = next(asset for asset in assets if isinstance(asset, unreal.SkeletalMesh if mesh else unreal.AnimSequence))
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(False, True)
    return selected


source = root.parent / 'Female Basic Locomotion Pack'
source_mesh = import_fbx(source / 'Ch45_nonPBR.fbx', 'SK_MixamoFemale', True)
print('소스 메시와 골격', source_mesh, source_mesh.skeleton)
unreal.EditorAssetLibrary.save_loaded_asset(source_mesh.skeleton)
animations = {name: import_fbx(source / (name + '.fbx'), 'A_Mixamo_' + name.title(), skeleton=source_mesh.skeleton)
              for name in ['idle', 'walking', 'running', 'jump']}
defaults = unreal.get_default_object(unreal.load_asset('/Game/Ported/TestLevel/BP_Seoyoon').generated_class())
target_mesh = defaults.mesh.get_editor_property('skeletal_mesh_asset')
report = {'source_mesh': source_mesh.get_path_name(), 'target_mesh': target_mesh.get_path_name(), 'animations': {}}
for label, mesh in [('source', source_mesh), ('target', target_mesh)]:
    pose = unreal.AnimPoseExtensions.get_reference_pose(mesh.skeleton)
    names = unreal.AnimPoseExtensions.get_bone_names(pose)
    report[label + '_bones'] = {str(name): str(unreal.AnimPoseExtensions.get_bone_pose(pose, name, unreal.AnimPoseSpaces.WORLD)) for name in names}
for name, animation in animations.items():
    report['animations'][name] = {'path': animation.get_path_name(), 'duration': animation.sequence_length,
                                  'frames': unreal.AnimationLibrary.get_num_frames(animation)}
for cls_name in ['IKRigController', 'IKRetargeterController']:
    cls = getattr(unreal, cls_name)
    for method in ['add_retarget_chain', 'set_retarget_root', 'auto_map_chains', 'auto_align_all_bones', 'set_rotation_offset_for_retarget_pose_bone']:
        if hasattr(cls, method):
            report[cls_name + '.' + method] = getattr(cls, method).__doc__
output = root / 'Docs/Porting/SeoyoonLocomotion/import.json'
output.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print('MIXAMO_IMPORT_OK', report['animations'])
