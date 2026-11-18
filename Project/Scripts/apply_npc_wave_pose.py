"""다른 모션과 배치를 유지한 채 성인 주민의 손 인사만 다시 베이크한다."""
import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve()
sources=json.loads((root/'Docs/Characters/NPCAnimation/exact-sources.json').read_text(encoding='utf-8'))
assets=json.loads((root/'Docs/Characters/NPCAnimation/assets.json').read_text(encoding='utf-8'))
for role in ['Blacksmith','Guard','Market','Innkeeper']:
    mesh=unreal.load_asset(assets[role]['mesh']);source=unreal.load_asset(sources['Waving']['clip'])
    path=f'/Game/Characters/NPC/Ambient/{role}/Animations/A_{role}_Waving'
    assert unreal.AmbientNpcEditorLibrary.retarget_resident_clip(source,mesh,path,False)
    clip=unreal.load_asset(path);assert unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
    assert unreal.GLTFExporter.export_to_gltf(clip,str(root/'Import/NPCAnimation'/(role+'_Waving.glb')),unreal.GLTFExportOptions(),set())
print('NPC_WAVE_POSE_APPLIED_OK')
