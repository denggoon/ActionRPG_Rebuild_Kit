import unreal
task = unreal.AssetExportTask()
task.object = unreal.load_asset('/Game/Backgrounds/MainSet08/MeshyImports/castle-gateA/Meshy_Model_Import0004_BaseColor')
task.filename = 'D:/Portfolio/UnrealProjects/MMO/Saved/GateBaseColor.png'
task.automated = True
task.prompt = False
task.exporter = unreal.TextureExporterPNG()
assert unreal.Exporter.run_asset_export_task(task)
