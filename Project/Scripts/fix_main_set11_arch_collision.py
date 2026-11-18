"""열린 아치를 막는 단순 충돌을 새 편입 메시의 실제 표면 충돌로 바꾼다."""
import unreal
path='/Game/Backgrounds/MainSet11/MeshyImports/castle-gate_new/Castle_Wall_4K_30k_Quad_Import0007'
mesh=unreal.load_asset(path)
assert mesh
body=mesh.get_editor_property('body_setup')
body.set_editor_property('collision_trace_flag',unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
assert unreal.EditorAssetLibrary.save_loaded_asset(mesh)
print('MAIN_SET11_OPEN_ARCH_COLLISION_SAVED',path)
