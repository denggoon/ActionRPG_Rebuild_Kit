"""원본 메시를 유지한 팔 회전 보정을 적용하고 관절 제약을 검사한다."""
import runpy
from pathlib import Path
root=Path(__file__).resolve().parents[1]
for name in ['correct_resident_poses.py','verify_resident_pose_constraints.py']:
    runpy.run_path(str(root/'Scripts'/name))
print('RESIDENT_ARM_MOTION_APPLIED_OK')
