"""메시의 머리 좌우 기울기와 ABP 전환을 함께 검증한다."""
import math
from pathlib import Path
import unreal
root=Path(unreal.Paths.project_dir()).resolve()
clip=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/Animations/A_Seoyoon_Idle')
reference=unreal.AnimPoseExtensions.get_reference_pose(clip.get_editor_property('skeleton'))
head_reference=unreal.AnimPoseExtensions.get_bone_pose(reference,'Head',unreal.AnimPoseSpaces.WORLD)
q=head_reference.rotation
local_up=unreal.Quat(-q.x,-q.y,-q.z,q.w).rotate_vector(unreal.Vector(0,0,1))
def unit(v):
    return v/math.sqrt(v.x*v.x+v.y*v.y+v.z*v.z)
def dot(a,b):
    return a.x*b.x+a.y*b.y+a.z*b.z
def cross(a,b):
    return unreal.Vector(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x)
script=(root/'Scripts/verify_character_locomotion.py').read_text(encoding='utf-8-sig')
script=script.replace("output = root / 'Docs/Porting/SeoyoonLocomotion'", "output = root / 'Docs/Porting/SeoyoonLocomotion/HeadRollPlay'\noutput.mkdir(exist_ok=True)")
script=script.replace('set_camera_state_for_verification(0.6, 0, 25)','set_camera_state_for_verification(0.8, 0, 18)')
script=script.replace("state['samples'].append(row)", """head=pawn.mesh.get_socket_transform('Head',unreal.RelativeTransformSpace.RTS_WORLD)
        front=pawn.mesh.get_socket_location('headfront')
        face=unit(front-head.translation)
        up=head.rotation.rotate_vector(local_up)
        up=unit(up-face*dot(up,face))
        desired=unit(unreal.Vector(0,0,1)-face*face.z)
        row['head_roll_deg']=math.degrees(math.atan2(dot(face,cross(desired,up)),dot(desired,up)))
        state['samples'].append(row)""")
script=script.replace("    (output / 'play-verification.json').write_text", """    checks['maximum_live_head_roll_deg']=max((abs(row['head_roll_deg']) for row in rows if row['time']>1),default=999)
    checks['head_roll_upright']=checks['maximum_live_head_roll_deg']<1.0
    checks['passed'] &= checks['head_roll_upright']
    (output / 'play-verification.json').write_text""")
exec(compile(script,'verify_animation_head_roll_play.py','exec'))
