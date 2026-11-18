"""위드의 팔 벌림·착지 회수와 도약 연결을 저장된 에셋에서 확인한다."""
import hashlib
import json
import math
from pathlib import Path

import unreal

ROOT=Path(unreal.Paths.project_dir()).resolve()


def main():
    folder=ROOT/'Docs/Characters/With/JumpArms'
    preservation=json.loads((folder/'preservation.json').read_text(encoding='utf-8'))
    assert all(hashlib.sha256((ROOT/p).read_bytes()).hexdigest()==h for p,h in preservation['protected_hashes'].items())
    options=unreal.AnimPoseEvaluationOptions()
    world=lambda pose,bone:unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.WORLD)
    reports=[]
    for definition in preservation['variants']:
        samples={}
        for name in ['JumpStart','Fall','Landing']:
            clip=unreal.load_asset(definition['base']+name)
            rows=[]
            for i in range(41):
                time=clip.sequence_length*i/40
                pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,time,options)
                angles=[]
                for side in ['Left','Right']:
                    direction=world(pose,side+'ForeArm').translation-world(pose,side+'Arm').translation
                    angles.append(math.degrees(math.atan2(abs(direction.x),-direction.z)))
                rows.append({'elapsed':time/clip.get_editor_property('rate_scale'),'angles':angles})
            samples[name]=rows
        for side in range(2):
            jump=[r['angles'][side] for r in samples['JumpStart']]
            landing=[r['angles'][side] for r in samples['Landing']]
            assert jump[0]<30 and 55<jump[-1]<65,jump
            assert all(b>=a-.2 for a,b in zip(jump,jump[1:])),jump
            assert max(abs(r['angles'][side]-58) for r in samples['Fall'])<.2
            assert abs(landing[0]-jump[-1])<.2,(landing[0],jump[-1])
            assert all(b<=a+.2 for a,b in zip(landing,landing[1:])),landing
            assert landing[-1]<30,landing[-1]
        reports.append({'variant':definition['variant'],'samples':samples})
    (folder/'asset-verification.json').write_text(json.dumps({'passed':True,'protected_files':len(preservation['protected_hashes']),'variants':reports},ensure_ascii=False,indent=2),encoding='utf-8')
    unreal.log('WITH_JUMP_ARMS_ASSET_CHECK_PASS')


if __name__=='__main__':main()
