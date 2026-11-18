"""실제 레벨과 재질에서 주민 모션 및 의자 접촉을 촬영한다."""
import unreal,time,json
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve(); output=root/'Docs/Characters/NPCAnimation/Captures';output.mkdir(parents=True,exist_ok=True)
unreal.load_object(None,'/Script/PythonScriptPlugin.Default__PythonScriptPluginSettings').set_editor_property('bRemoteExecution',True)
data=json.loads((root/'Docs/Characters/NPCAnimation/assets.json').read_text(encoding='utf-8'))
subsystem=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
camera=subsystem.spawn_actor_from_class(unreal.CameraActor,unreal.Vector());camera.set_actor_label('NpcAnimationReviewCamera')
state={'index':0,'last':0,'requested':False}
cases=[(role,'idle',.8,'front') for role in ['Blacksmith','Guard','Market','Innkeeper','Child']]
cases += [(role,'Waving',1.4,'front') for role in ['Blacksmith','Guard','Market','Innkeeper']]
cases += [('Child','idle',1.4,'side')]

def tick(delta):
    editor=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    if not world:
        if not state['requested']: editor.editor_request_begin_play();state['requested']=True
        return
    pawn=unreal.GameplayStatics.get_player_character(world,0)
    if not pawn:return
    if 'camera' not in state:
        pawn.character_movement.disable_movement();pawn.set_actor_tick_enabled(False);pawn.set_actor_hidden_in_game(True)
        state['camera']=next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world,unreal.CameraActor) if a.get_actor_label()=='NpcAnimationReviewCamera')
        state['camera'].get_component_by_class(unreal.CameraComponent).set_field_of_view(45)
        state['camera'].get_component_by_class(unreal.CameraComponent).set_editor_property('constrain_aspect_ratio',False)
        unreal.GameplayStatics.get_player_controller(world,0).set_view_target_with_blend(state['camera'],0)
        state['npcs']=unreal.GameplayStatics.get_all_actors_of_class(world,unreal.AmbientNpcActor)
        for actor in state['npcs']: actor.set_actor_tick_enabled(False)
        unreal.SystemLibrary.execute_console_command(world,'r.MotionBlurQuality 0')
        unreal.SystemLibrary.execute_console_command(world,'r.Streaming.FullyLoadUsedTextures 1')
    now=time.monotonic()
    if now-state['last']<2:return
    if state.get('pending'):
        role,motion,position,view=cases[state['index']]
        unreal.SystemLibrary.execute_console_command(world,'HighResShot 1000x1000 filename='+(output/(role+'-'+motion+'-'+view+'.png')).as_posix())
        state['pending']=False;state['index']+=1;state['last']=now;return
    if state['index']>=len(cases):
        unreal.unregister_slate_post_tick_callback(state['handle']);editor.editor_request_end_play();state['cleanup']=unreal.register_slate_post_tick_callback(cleanup);return
    role,motion,position,view=cases[state['index']]
    actor=next(a for a in state['npcs'] if role in [str(t) for t in a.tags]); mesh=actor.get_editor_property('_mesh')
    path=data[role]['idle'] if motion=='idle' else '/Game/Characters/NPC/Ambient/'+role+'/Animations/A_'+role+'_'+motion
    mesh.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE);mesh.play_animation(unreal.load_asset(path),False);mesh.set_position(position,False);mesh.set_play_rate(0)
    base=actor.get_actor_location(); scale=actor.get_actor_scale3d().z
    center=base+unreal.Vector(0,0,105*scale)
    # 모델 정면은 메시의 +Y 방향이다.
    location=center+actor.get_actor_right_vector()*(400*scale if view=='front' else 80*scale)+actor.get_actor_forward_vector()*(70*scale if view=='front' else 400*scale)+unreal.Vector(0,0,25*scale)
    state['camera'].set_actor_location_and_rotation(location,unreal.MathLibrary.find_look_at_rotation(location,center),False,True)
    state['pending']=True;state['last']=now

def cleanup(delta):
    if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world():return
    subsystem.destroy_actor(camera);unreal.unregister_slate_post_tick_callback(state['cleanup']);unreal.log('AMBIENT_NPC_CAPTURES_OK')
state['handle']=unreal.register_slate_post_tick_callback(tick)
