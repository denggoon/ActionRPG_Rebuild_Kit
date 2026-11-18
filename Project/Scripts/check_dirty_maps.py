import unreal
unreal.log("DIRTY_MAPS " + str([p.get_name() for p in unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages()]))
