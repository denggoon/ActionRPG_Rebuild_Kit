import unreal,json
from pathlib import Path
bp=unreal.load_asset('/Game/Ported/TestLevel/BP_Seoyoon')
d=unreal.get_default_object(bp.generated_class())
mesh=d.get_component_by_class(unreal.SkeletalMeshComponent)
rows={'runtime_anim':str(mesh.anim_class),'mesh':str(mesh.skeletal_mesh_asset),'guard':str(d.get_component_by_class(unreal.CharacterGuardComponent).get_editor_property('_settings'))}
Path(unreal.Paths.project_dir()+'Saved/guard_defaults.json').write_text(json.dumps(rows,indent=2))
