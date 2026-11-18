"""PIE에서 손 위치와 메시 틱 활성 상태를 확인한다."""
import unreal,json
from pathlib import Path
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
pawn=unreal.GameplayStatics.get_player_character(world,0)
mesh=pawn.mesh
combat=pawn.get_component_by_class(unreal.CharacterCombatComponent)
data={'tick':mesh.is_component_tick_enabled(),'pause':mesh.get_editor_property('pause_anims'),'no_skeleton':mesh.get_editor_property('no_skeleton_update'),
'tick_start':mesh.get_editor_property('primary_component_tick').get_editor_property('start_with_tick_enabled')}
unreal.log(str(data))
combat.cancel_attack()
mesh.set_component_tick_enabled(True)
pawn.request_attack()
state={'time':0,'rows':[]}
def tick(delta):
    state['time']+=delta
    state['rows'].append({'t':state['time'],'hand':str(mesh.get_socket_location('RightHand')),'progress':combat.get_attack_progress()})
    if state['time']>1:
        unreal.unregister_slate_post_tick_callback(handle)
        (Path(unreal.Paths.project_dir())/'Docs/Combat/Training/pose-diagnostic.json').write_text(json.dumps({'before':data,'samples':state['rows']},ensure_ascii=False,indent=2),encoding='utf-8')
        unreal.log('손 위치 확인 '+str(state['rows'][::20]))
handle=unreal.register_slate_post_tick_callback(tick)
