"""치마 길이를 바꾸지 않은 원본 어린이 메시를 같은 기준 골격으로 내보낸다."""
from pathlib import Path
root=Path('D:/Portfolio/UnrealProjects/MMO')
script=(root/'Scripts/export_npc_centimeter_rigs.py').read_text(encoding='utf-8')
script=script.replace("['Blacksmith','Guard','Market','Innkeeper','Child']","['Child']")
script=script.replace('SK_{name}_Resident.fbx','SK_{name}_Seated.fbx')
exec(script)
