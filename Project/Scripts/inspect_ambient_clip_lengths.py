import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve();data=json.loads((root/'Docs/Characters/NPCAnimation/assets.json').read_text(encoding='utf-8'))
for role in ['Blacksmith','Guard','Market','Innkeeper']:
    print('NPC_CLIP_LENGTHS',role,[(unreal.load_asset(path).get_name(),unreal.load_asset(path).get_play_length()) for path in data[role]['greetings']])
