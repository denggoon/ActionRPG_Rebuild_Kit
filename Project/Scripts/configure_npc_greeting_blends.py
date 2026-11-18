"""짧은 손 흔들기가 자세 보간에 묻히지 않도록 길이에 맞춰 조정한다."""
import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve();data=json.loads((root/'Docs/Characters/NPCAnimation/assets.json').read_text(encoding='utf-8'))
report={}
for role in ['Blacksmith','Guard','Market','Innkeeper']:
    for path in data[role]['greetings']:
        montage=unreal.load_asset(path);length=montage.get_play_length()
        values={}
        for field,duration in [('blend_in',min(.3,length*.18)),('blend_out',min(.4,length*.25))]:
            blend=montage.get_editor_property(field);blend.set_editor_property('blend_time',duration);montage.set_editor_property(field,blend);values[field]=duration
        assert unreal.EditorAssetLibrary.save_loaded_asset(montage,False)
        report[montage.get_name()]={'length':length,**values}
(root/'Docs/Characters/NPCAnimation/greeting-blends.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('NPC_GREETING_BLEND_TIMES_OK')
