import unreal
asset = unreal.load_asset('/Game/Characters/Seoyoon/Locomotion/ABP_SeoyoonLocomotion')
unreal.BlueprintEditorLibrary.compile_blueprint(asset)
unreal.EditorAssetLibrary.save_loaded_asset(asset)
unreal.log('GARMENT_GRAPH_RECOMPILED')
