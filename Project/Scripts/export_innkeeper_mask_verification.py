"""저장된 엔진 에셋의 정점 마스크를 재로드해 내보낸다."""
import unreal
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve();options=unreal.GLTFExportOptions();options.set_editor_property('export_vertex_colors',True)
mesh=unreal.load_asset('/Game/Characters/NPC/Ambient/Innkeeper/SK_Innkeeper_Resident')
unreal.GLTFExporter.export_to_gltf(mesh,str(root/'Import/InnkeeperTextureRepair/AfterWithMask.glb'),options,set())
print('MASK_EXPORTED')
