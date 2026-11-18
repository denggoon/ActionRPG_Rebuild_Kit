"""무릎 차기와 가벼운 고개 인사, 느긋한 손 인사를 함께 적용한다."""
import runpy
from pathlib import Path
root=Path(__file__).resolve().parents[1]
for name in ['correct_resident_poses.py','configure_npc_greeting_timing.py','verify_resident_pose_constraints.py','verify_npc_gesture_refinement.py']:
    runpy.run_path(str(root/'Scripts'/name))
print('NPC_GESTURE_REFINEMENT_APPLIED_OK')
