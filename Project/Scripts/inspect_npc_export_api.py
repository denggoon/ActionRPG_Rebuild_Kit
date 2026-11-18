import unreal
print('GLTF',hasattr(unreal,'GLTFExporter'))
if hasattr(unreal,'GLTFExporter'): print(unreal.GLTFExporter.export_to_gltf.__doc__)
print('SkeletalExporter',[name for name in dir(unreal) if 'Exporter' in name and ('Skeletal' in name or 'GLTF' in name)])
print('StaticFbx',unreal.StaticMeshExporterFBX)
