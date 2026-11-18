"""관절 체인과 기준 자세를 맞춰 Seoyoon 골격으로 모션을 베이크한다."""
import json
import math
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
baseline = json.loads((root / 'Docs/Porting/SeoyoonLocomotion/baseline.json').read_text(encoding='utf-8'))
source_mesh = unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Source/SK_MixamoFemale')
target_mesh = unreal.load_asset(baseline['mesh'])
folder = '/Game/Characters/Seoyoon/Locomotion'
assets = unreal.AssetToolsHelpers.get_asset_tools()


def create(name, cls, factory):
    path = folder + '/' + name
    return unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else assets.create_asset(name, folder, cls, factory)


def make_rig(name, mesh, source):
    rig = create(name, unreal.IKRigDefinition, unreal.IKRigDefinitionFactory())
    controller = unreal.IKRigController.get_controller(rig)
    controller.set_skeletal_mesh(mesh)
    controller.set_retarget_root('Hips')
    for chain in list(controller.get_retarget_chains()):
        controller.remove_retarget_chain(chain.chain_name)
    chains = [('Spine', 'Spine' if source else 'Spine02', 'Spine2' if source else 'Spine'),
              ('Head', 'Neck' if source else 'neck', 'Head')]
    for side in ['Left', 'Right']:
        chains += [(side + 'Clavicle', side + 'Shoulder', side + 'Shoulder'),
                   (side + 'Arm', side + 'Arm', side + 'Hand'),
                   (side + 'Leg', side + 'UpLeg', side + 'Foot'),
                   (side + 'Toe', side + 'ToeBase', side + 'ToeBase')]
    for chain, start, end in chains:
        controller.add_retarget_chain(chain, start, end, 'None')
    unreal.EditorAssetLibrary.save_loaded_asset(rig)
    return rig


source_rig = make_rig('IK_MixamoFemale', source_mesh, True)
target_rig = make_rig('IK_Seoyoon', target_mesh, False)
retargeter = create('RTG_MixamoToSeoyoon', unreal.IKRetargeter, unreal.IKRetargetFactory())
controller = unreal.IKRetargeterController.get_controller(retargeter)
controller.remove_all_ops()
controller.set_ik_rig(unreal.RetargetSourceOrTarget.SOURCE, source_rig)
controller.set_ik_rig(unreal.RetargetSourceOrTarget.TARGET, target_rig)
controller.set_preview_mesh(unreal.RetargetSourceOrTarget.SOURCE, source_mesh)
controller.set_preview_mesh(unreal.RetargetSourceOrTarget.TARGET, target_mesh)
controller.add_default_ops()
controller.auto_map_chains(unreal.AutoMapChainType.EXACT, True)
controller.reset_retarget_pose(controller.get_current_retarget_pose_name(unreal.RetargetSourceOrTarget.TARGET), [], unreal.RetargetSourceOrTarget.TARGET)
controller.auto_align_all_bones(unreal.RetargetSourceOrTarget.TARGET)
# 자동 체인 정렬은 끝 관절인 Head의 얼굴 방향까지 맞추지 못한다.
# Seoyoon의 headfront 표식을 이용해 기준 얼굴 방향을 원본의 정면 축에 맞춘다.
reference = unreal.AnimPoseExtensions.get_reference_pose(target_mesh.skeleton)
head = unreal.AnimPoseExtensions.get_bone_pose(reference, 'Head', unreal.AnimPoseSpaces.WORLD)
front = unreal.AnimPoseExtensions.get_bone_pose(reference, 'headfront', unreal.AnimPoseSpaces.WORLD)
direction = front.translation - head.translation
length = math.sqrt(direction.x ** 2 + direction.y ** 2 + direction.z ** 2)
def inverse_quat(rotation):
    return unreal.Quat(-rotation.x, -rotation.y, -rotation.z, rotation.w)

face_local = inverse_quat(head.rotation).rotate_vector(direction / length)
head_rotation = unreal.Quat(0, 0, 0, 1)
for bone in ['Hips', 'Spine02', 'Spine01', 'Spine', 'neck', 'Head']:
    local = unreal.AnimPoseExtensions.get_bone_pose(reference, bone, unreal.AnimPoseSpaces.LOCAL)
    offset = controller.get_rotation_offset_for_retarget_pose_bone(bone, unreal.RetargetSourceOrTarget.TARGET)
    head_rotation = head_rotation * local.rotation * offset
current = head_rotation.rotate_vector(face_local)
desired = unreal.Vector(0, 1, 0)
cross = unreal.Vector(-current.z, 0, current.x)
factor = math.sqrt(2 * (1 + current.y))
correction = unreal.Quat(cross.x / factor, cross.y / factor, cross.z / factor, factor / 2)
local_correction = inverse_quat(head_rotation) * correction * head_rotation
previous = controller.get_rotation_offset_for_retarget_pose_bone('Head', unreal.RetargetSourceOrTarget.TARGET)
controller.set_rotation_offset_for_retarget_pose_bone('Head', previous * local_correction, unreal.RetargetSourceOrTarget.TARGET)
print('SEOYOON_HEAD_REFERENCE_CORRECTION', current, previous * local_correction)
ops = []
for index in range(controller.get_num_retarget_ops()):
    name = str(controller.get_op_name(index))
    op = controller.get_op_controller(index)
    ops.append({'index': index, 'name': name, 'class': op.get_class().get_name(),
                'methods': [x for x in dir(op) if 'settings' in x]})
    if any(word in name.lower() for word in ['ik chains', 'ik solve', 'root motion']):
        controller.set_retarget_op_enabled(index, False)
unreal.EditorAssetLibrary.save_loaded_asset(retargeter)
inputs = unreal.IKRetargetBatchOperationInputs()
inputs.assets_to_retarget = [unreal.EditorAssetLibrary.find_asset_data(folder + '/Source/A_Mixamo_' + name)
                           for name in ['Idle', 'Walking', 'Running', 'Jump']]
inputs.source_mesh = source_mesh
inputs.target_mesh = target_mesh
inputs.ik_retarget_asset = retargeter
inputs.target_path = folder + '/Retargeted'
inputs.search = 'A_Mixamo_'
inputs.replace = 'A_Seoyoon_'
inputs.overwrite_existing_files = True
inputs.include_referenced_assets = False
outputs = unreal.IKRetargetBatchOperation.run_batch_retarget(inputs)
report = {'ops': ops, 'outputs': [str(x.package_name) for x in outputs], 'poses': {}}
for data in outputs:
    sequence = data.get_asset()
    samples = []
    count = 10 if 'Jump' not in sequence.get_name() else 25
    for index in range(count + 1):
        time = sequence.sequence_length * index / count
        pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(sequence, time, unreal.AnimPoseEvaluationOptions())
        sample = {'time': time}
        for bone in ['Hips', 'Head', 'LeftFoot', 'RightFoot', 'LeftHand', 'RightHand']:
            transform = unreal.AnimPoseExtensions.get_bone_pose(pose, bone, unreal.AnimPoseSpaces.WORLD)
            sample[bone] = [transform.translation.x, transform.translation.y, transform.translation.z]
        samples.append(sample)
    report['poses'][sequence.get_name()] = samples
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(False, True)
(root / 'Docs/Porting/SeoyoonLocomotion/retarget.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print('MIXAMO_RETARGET_OK', report['outputs'])
