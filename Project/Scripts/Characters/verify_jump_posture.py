"""저장된 도약·공중 자세의 각도와 연결을 수정 없이 확인한다."""
import hashlib
import json
import math
from pathlib import Path

import unreal

ROOT=Path(unreal.Paths.project_dir()).resolve()


def main():
    folder=ROOT/'Docs/Characters/JumpPosture'
    preservation=json.loads((folder/'preservation.json').read_text(encoding='utf-8'))
    protection=preservation['protected_hashes']
    arm_report=ROOT/'Docs/Characters/With/JumpArms/preservation.json'
    if arm_report.exists() and arm_report.stat().st_mtime>(folder/'preservation.json').stat().st_mtime:
        # 승인된 후속 팔 수정의 범위를 기준으로 나머지 파일 보존을 확인한다.
        protection=json.loads(arm_report.read_text(encoding='utf-8'))['protected_hashes']
    assert all(hashlib.sha256((ROOT/path).read_bytes()).hexdigest()==value for path,value in protection.items())
    result=[]
    world=lambda pose,bone:unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.WORLD)
    options=unreal.AnimPoseEvaluationOptions()
    for definition in preservation['clips']:
        jump,fall=[unreal.load_asset(definition[key]) for key in ['jump','fall']]
        idle=unreal.load_asset(definition['jump'].split('.')[0].rsplit('JumpStart',1)[0]+'Idle')
        assert idle and str(idle.get_name()).endswith('_Idle'), '대기 기준 에셋 경로 확인 실패'
        anchor=unreal.AnimPoseExtensions.get_anim_pose_at_time(idle,.2,options)
        head=world(anchor,'Head').rotation
        face=unreal.Quat(-head.x,-head.y,-head.z,head.w).rotate_vector(unreal.Vector(0,1,0))
        rows=[]
        for clip in [jump,fall]:
            times=[i*.18/40 for i in range(41)] if clip==jump else [0]
            for time in times:
                pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,min(clip.sequence_length,time*clip.get_editor_property('rate_scale')),options)
                knees=[]
                for side in ['Left','Right']:
                    a=world(pose,side+'UpLeg').translation-world(pose,side+'Leg').translation
                    b=world(pose,side+'Foot').translation-world(pose,side+'Leg').translation
                    dot=(a.x*b.x+a.y*b.y+a.z*b.z)/(a.length()*b.length())
                    knees.append(180-math.degrees(math.acos(max(-1,min(1,dot)))))
                torso=world(pose,'Head').translation-world(pose,'Hips').translation
                tilt=math.degrees(math.atan2(math.hypot(torso.x,torso.y),torso.z))
                gaze=world(pose,'Head').rotation.rotate_vector(face)
                gaze_pitch=math.degrees(math.atan2(gaze.z,math.hypot(gaze.x,gaze.y)))
                assert max(knees)<125,(definition['character'],time,knees)
                if clip==fall:
                    assert knees[0]>55 and knees[1]>5,(definition['character'],knees)
                assert tilt<18,(definition['character'],time,tilt)
                assert abs(gaze_pitch)<15,(definition['character'],time,gaze_pitch)
                if clip==jump and .07<=time<=.1:
                    assert max(knees)<15,(time,knees)
                rows.append({'clip':'JumpStart' if clip==jump else 'Fall','elapsed':time,'knees':knees,'torso_tilt':tilt,'gaze_pitch_from_idle':gaze_pitch})
        a=unreal.AnimPoseExtensions.get_anim_pose_at_time(jump,jump.sequence_length,options)
        b=unreal.AnimPoseExtensions.get_anim_pose_at_time(fall,0,options)
        bones=['Hips','Spine02','Spine','neck','Head','LeftHand','RightHand','LeftFoot','RightFoot']
        position_error=max((world(a,n).translation-world(b,n).translation).length() for n in bones)
        def rotation_error(n):
            x,y=world(a,n).rotation,world(b,n).rotation
            return 2*math.degrees(math.acos(min(1,abs(x.x*y.x+x.y*y.y+x.z*y.z+x.w*y.w))))
        angle_error=max(rotation_error(n) for n in bones)
        assert position_error<.01 and angle_error<.1,(position_error,angle_error)
        result.append({'character':definition['character'],'samples':rows,'endpoint_position_error_cm':position_error,'endpoint_rotation_error_degrees':angle_error})
    (folder/'asset-verification.json').write_text(json.dumps({'passed':True,'protected_files':len(protection),'characters':result},ensure_ascii=False,indent=2),encoding='utf-8')
    unreal.log('JUMP_POSTURE_ASSET_CHECK_PASS')


if __name__=='__main__':
    main()
