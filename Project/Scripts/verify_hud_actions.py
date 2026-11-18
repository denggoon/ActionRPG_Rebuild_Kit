"""원본 영구 이벤트에 대응하는 HUD 상태 전환을 검증한다."""
import json
from pathlib import Path
import unreal

world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
player=unreal.GameplayStatics.get_player_character(world,0)
assert player
def state():
    return json.loads(player.get_hud_verification_state())
def action(method,argument='',index=0):
    player.execute_hud_action_for_verification(method,argument,index)
report={'initial':state()}
assert not state()['PopupLayer']
assert state()['BossPreview']==state()['portrait']
assert state()['health']=='3 / 3'
for method,path in [('ToggleQuests','QuestPanel/Rows'),('ToggleParty','PartyPanel/Members')]:
    before=state()[path]
    action(method)
    assert state()[path]!=before
    action(method)
    assert state()[path]==before
action('ToggleSets')
assert state()['ItemBar/SetPopup']
action('SelectSet',index=2)
assert state()['set']=='SET 2' and not state()['ItemBar/SetPopup']
action('SelectSet',index=1)
for i,channel in enumerate(['전체','길드','파티','귓속말']):
    action('SelectChatTab',index=i)
    assert state()['chat'].startswith('['+channel+']')
action('ShowPreview','검증')
assert state()['PopupLayer']
action('ClosePopup')
assert not state()['PopupLayer']
action('TogglePause')
assert unreal.GameplayStatics.is_game_paused(world)
action('ClosePopup')
assert not unreal.GameplayStatics.is_game_paused(world)
action('SelectChatTab',index=0)
report['passed']=True
Path(unreal.Paths.project_dir(),'Docs/Porting/HUD-actions-verification.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('HUD 상태 전환 검증 통과')
