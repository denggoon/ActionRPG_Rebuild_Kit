"""체형별 애니메이션 참조의 골격 일치를 검사한다."""
import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve();report={}
for suffix in ['3_5','4_0','4_3','4_5']:
    folder='/Game/Characters/With/Variants/V_'+suffix+('_Final' if suffix=='3_5' else '')+'/Animation'
    rows=[]
    for path in unreal.EditorAssetLibrary.list_assets(folder,recursive=True,include_folder=False):
        asset=unreal.load_asset(path)
        if isinstance(asset,(unreal.BlendSpace,unreal.BlendSpace1D)):
            samples=[]
            for sample in asset.get_editor_property('sample_data'):
                animation=sample.get_editor_property('animation')
                samples.append({'animation':animation.get_path_name() if animation else None,'compatible':bool(animation and animation.get_editor_property('skeleton')==asset.get_editor_property('skeleton')),'value':str(sample.get_editor_property('sample_value'))})
            rows.append({'path':path,'skeleton':str(asset.get_editor_property('skeleton')),'samples':samples})
    profile=unreal.load_asset('/Game/Characters/With/Profiles/DA_Player_With_'+suffix)
    for settings,field in [('_attacks','_stages'),('_guard','_kicks')]:
        for stage in profile.get_editor_property(settings).get_editor_property(field):
            montage=stage.get_editor_property('_montage')
            rows.append({'montage':montage.get_path_name(),'skeleton':str(montage.get_editor_property('skeleton'))})
    report[suffix]=rows
(root/'Docs/Characters/With/blendspace-audit.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('WITH_BLENDSPACE_AUDIT',report)
