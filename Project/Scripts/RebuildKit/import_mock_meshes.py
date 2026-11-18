"""임시 키트 프로젝트의 스켈레탈 메시만 교체한다."""
import json
from pathlib import Path

import unreal

project = Path(unreal.Paths.project_dir()).resolve()
request = project.parent / 'mesh-mock-request.json'
assert request.is_file() and project.name == 'Project' and project.parent.parent.name == 'RebuildKitStaging'
assert not (project / 'Content/Levels/MainSet31_MMO.umap').exists()

unreal.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')
tools = unreal.AssetToolsHelpers.get_asset_tools()
subsystem = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
report = {}
for package, filename in json.loads(request.read_text(encoding='utf-8')).items():
    original = unreal.load_asset(package)
    assert isinstance(original, unreal.SkeletalMesh), package
    skeleton = original.get_editor_property('skeleton')
    physics = original.get_editor_property('physics_asset')
    materials = list(original.get_editor_property('materials'))
    component = unreal.SkeletalMeshComponent()
    component.set_skeletal_mesh_asset(original)
    sockets = set(component.get_all_socket_names())
    bones = {component.get_bone_name(index) for index in range(component.get_num_bones())}
    count = subsystem.get_num_verts(original, 0)
    bounds = original.get_bounds().box_extent

    options = unreal.FbxImportUI()
    options.automated_import_should_detect_type = False
    options.import_mesh = True
    options.import_as_skeletal = True
    options.import_animations = False
    options.import_materials = False
    options.import_textures = False
    options.create_physics_asset = False
    options.skeleton = skeleton
    options.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH
    options.original_import_type = options.mesh_type_to_import
    task = unreal.AssetImportTask()
    task.filename = filename
    task.destination_path, task.destination_name = package.rsplit('/', 1)
    task.automated = True
    task.replace_existing = True
    task.replace_existing_settings = True
    task.options = options
    task.factory = unreal.FbxFactory()
    tools.import_asset_tasks([task])
    imported = task.get_objects()
    assert len(imported) == 1 and isinstance(imported[0], unreal.SkeletalMesh), package
    mesh = imported[0]
    assert mesh.get_path_name() == original.get_path_name(), package
    assert mesh.get_editor_property('skeleton') == skeleton, package
    mesh.set_editor_property('physics_asset', physics)
    assert len(mesh.get_editor_property('materials')) == len(materials), package
    mesh.set_editor_property('materials', materials)
    component.set_skeletal_mesh_asset(mesh)
    imported_sockets = set(component.get_all_socket_names())
    imported_bones = {component.get_bone_name(index) for index in range(component.get_num_bones())}
    assert imported_sockets == sockets and imported_bones == bones, (package, imported_bones - bones, bones - imported_bones)
    lod_count = subsystem.get_lod_count(mesh)
    if lod_count > 1:
        assert subsystem.remove_lods(mesh, list(range(1, lod_count))), package
    vertices = subsystem.get_num_verts(mesh, 0)
    assert 0 < vertices < count / 2, (package, vertices, count)
    size = mesh.get_bounds().box_extent
    assert all(0.8 < getattr(size, axis) / getattr(bounds, axis) < 1.2 for axis in 'xyz'), (package, size, bounds)
    assert unreal.EditorAssetLibrary.save_loaded_asset(mesh, False), package
    report[package] = {'before_vertices': count, 'after_vertices': vertices,
                       'skeleton': skeleton.get_path_name(),
                       'physics': physics.get_path_name() if physics else None}

(project.parent / 'mesh-mock-result.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
