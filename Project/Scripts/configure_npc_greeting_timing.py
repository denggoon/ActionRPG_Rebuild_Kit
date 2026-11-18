"""인사 클립을 끝까지 보여 준 뒤 충분한 시간 동안 대기로 복귀한다."""
import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve()
assets=json.loads((root/'Docs/Characters/NPCAnimation/assets.json').read_text(encoding='utf-8'))
report={}
for role in ['Blacksmith','Guard','Market','Innkeeper']:
    report[role]={}
    for name in ['Waving','Acknowledging']:
        clip=unreal.load_asset(f'/Game/Characters/NPC/Ambient/{role}/Animations/A_{role}_{name}')
        path=f'/Game/Characters/NPC/Ambient/{role}/AM_{role}_{name}'
        assert unreal.CharacterCombatEditorLibrary.build_attack_montage(clip,path)
        montage=unreal.load_asset(path)
        rate=.35 if name=='Waving' else 1.0
        montage.set_editor_property('rate_scale',rate)
        montage.set_editor_property('enable_auto_blend_out',True)
        montage.set_editor_property('blend_out_trigger_time',0.0)
        for field,duration in [('blend_in',.25),('blend_out',.6 if name=='Waving' else .5)]:
            blend=montage.get_editor_property(field);blend.set_editor_property('blend_time',duration);blend.set_editor_property('blend_option',unreal.AlphaBlendOption.CUBIC);montage.set_editor_property(field,blend)
        assert unreal.EditorAssetLibrary.save_loaded_asset(montage,False)
        report[role][name]={'source_seconds':clip.sequence_length,'rate':rate,'motion_seconds':clip.sequence_length/rate,'blend_out_seconds':montage.get_editor_property('blend_out').get_editor_property('blend_time'),'blend_out_trigger_time':0.0}
(root/'Docs/Characters/NPCAnimation/greeting-timing.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('NPC_GREETING_TIMING_SAVED_OK')
