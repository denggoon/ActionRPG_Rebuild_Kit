"""기본 메시를 보존한 쥐는 손 모프와 가드의 왼손 IK를 연결한다."""
import hashlib,json
from pathlib import Path
import unreal
root=Path(unreal.Paths.project_dir())
bp=unreal.load_asset('/Game/Ported/TestLevel/BP_Seoyoon')
mesh=unreal.get_default_object(bp.generated_class()).mesh.skeletal_mesh_asset
output=root/'Docs/Combat/WeaponGrip'
output.mkdir(parents=True,exist_ok=True)
before=root/'Saved/weapon_grip_base_before.json'
after=root/'Saved/weapon_grip_base_after.json'
assert unreal.WeaponGripEditorLibrary.inspect_hands(mesh,str(before))
assert unreal.WeaponGripEditorLibrary.build_grip_morph(mesh)
assert unreal.WeaponGripEditorLibrary.inspect_hands(mesh,str(after))
assert before.read_bytes()==after.read_bytes(),'기본 손 정점·웨이트가 바뀌면 안 됩니다.'
unreal.EditorAssetLibrary.save_loaded_asset(mesh,False)
abp=unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/ABP_SeoyoonLocomotion')
assert unreal.WeaponGripEditorLibrary.connect_grip(abp)
unreal.EditorAssetLibrary.save_loaded_asset(abp,False)
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(False,True)
report={'updated':'2026-10-29','mesh':mesh.get_path_name(),'morph':'GuardHandGrip','base_hand_vertices_unchanged':True,'base_hand_vertices_sha256':hashlib.sha256(before.read_bytes()).hexdigest(),'palm_local':{'right':[2.6,0,13],'left':[-2.6,0,12]},'right_handle_height':-5,'hand_spacing':11,'fingers_skeleton_present':False}
(output/'assets.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('WEAPON_GRIP_ASSETS_OK',report)

exec((root/'Scripts/enable_weapon_grip_materials.py').read_text(encoding='utf-8-sig'), {'__name__':'__main__'})
