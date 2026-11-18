"""원본 Sitting을 보존하고 발 차올림만 줄인 어린이용 모션을 만든다."""
import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve();folder='/Game/Characters/NPC/Ambient/Child'
path=folder+'/Animations/A_Child_SittingReduced'
clip=unreal.load_asset(path)
if not clip:
    clip=unreal.EditorAssetLibrary.duplicate_asset(folder+'/Animations/A_Child_Sitting',path)
    assert clip and unreal.AmbientNpcEditorLibrary.reduce_seated_leg_lift(clip)
    assert unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
assert unreal.AmbientNpcEditorLibrary.build_idle_blueprint(clip,folder+'/ABP_Child_Ambient')
assert unreal.EditorAssetLibrary.save_asset(folder+'/ABP_Child_Ambient',False)
data=json.loads((root/'Docs/Characters/NPCAnimation/assets.json').read_text(encoding='utf-8'));data['Child']['idle']=clip.get_path_name()
(root/'Docs/Characters/NPCAnimation/assets.json').write_text(json.dumps(data,ensure_ascii=False,indent=2),encoding='utf-8')
assert unreal.GLTFExporter.export_to_gltf(clip,str(root/'Import/NPCAnimation/Child_Sitting.glb'),unreal.GLTFExportOptions(),set())
print('CHILD_SEATED_LEG_LIFT_REDUCED_OK')
