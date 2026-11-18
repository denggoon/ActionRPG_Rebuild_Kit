"""원본 손 인사의 높이·손바닥 방향과 관절 길이를 전체 구간에서 검사한다."""
import unreal,json,math,runpy
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve();folder=root/'Docs/Characters/NPCAnimation'
assets=json.loads((folder/'assets.json').read_text(encoding='utf-8'));axes=json.loads((folder/'hand-anatomy-axes.json').read_text(encoding='utf-8'))
report={'passed':True,'roles':{}}
def transform(pose,name):
    return unreal.AnimPoseExtensions.get_bone_pose(pose,name,unreal.AnimPoseSpaces.WORLD)
def inverse(q):
    return unreal.Quat(-q.x,-q.y,-q.z,q.w)
def angle(a,b):
    return math.degrees(2*math.acos(min(1,abs(a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w))))
for role in ['Blacksmith','Guard','Market','Innkeeper']:
    mesh=unreal.load_asset(assets[role]['mesh']);reference=unreal.AnimPoseExtensions.get_reference_pose(mesh.skeleton)
    clip=unreal.load_asset(f'/Game/Characters/NPC/Ambient/{role}/Animations/A_{role}_Waving')
    ref_hand=transform(reference,'RightHand');ref_fore=transform(reference,'RightForeArm');ref_arm=transform(reference,'RightArm')
    upper=(ref_fore.translation-ref_arm.translation).length();lower=(ref_hand.translation-ref_fore.translation).length()
    local_hand=unreal.AnimPoseExtensions.get_bone_pose(reference,'RightHand',unreal.AnimPoseSpaces.LOCAL)
    heights=[];palms=[];fingers=[];wrist_angles=[];length_error=0;elbow_gaps=[]
    for i in range(65):
        pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,clip.sequence_length*i/64,unreal.AnimPoseEvaluationOptions())
        hand=transform(pose,'RightHand');fore=transform(pose,'RightForeArm');arm=transform(pose,'RightArm');head=transform(pose,'Head')
        delta=hand.rotation*inverse(ref_hand.rotation)
        dorsal=delta.rotate_vector(unreal.Vector(*axes[role]['Right']['dorsal_ue']))
        tip=delta.rotate_vector(unreal.Vector(*axes[role]['Right']['fingers_ue']))
        heights.append(hand.translation.z-head.translation.z);palms.append(-dorsal.y);fingers.append(tip.z);elbow_gaps.append(hand.translation.z-fore.translation.z)
        local=unreal.AnimPoseExtensions.get_bone_pose(pose,'RightHand',unreal.AnimPoseSpaces.LOCAL)
        wrist_angles.append(angle(local.rotation,local_hand.rotation))
        length_error=max(length_error,abs((fore.translation-arm.translation).length()-upper),abs((hand.translation-fore.translation).length()-lower))
    row={'samples':65,'peak_wrist_height_relative_to_head_cm':max(heights),'lowest_wrist_height_relative_to_head_cm':min(heights),'minimum_palm_front_dot':min(palms),'minimum_finger_up_dot':min(fingers),'maximum_wrist_angle_degrees':max(wrist_angles),'minimum_wrist_above_elbow_cm':min(elbow_gaps),'bone_length_error_cm':length_error}
    row['passed']=max(heights)>-3 and min(heights)>-18 and min(palms)>.65 and min(fingers)>.7 and max(wrist_angles)<35.1 and min(elbow_gaps)>10 and length_error<.01
    report['passed'] &= row['passed'];report['roles'][role]=row
(folder/'wave-pose-verification.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
assert report['passed'],report
runpy.run_path(str(root/'Scripts/verify_resident_pose_constraints.py'))
print('NPC_WAVE_POSE_VERIFIED_OK')
