"""검증을 통과한 플레이어 선택 기능의 기록과 구현 설명을 갱신한다."""
import json,shutil
from pathlib import Path
root=Path(__file__).resolve().parents[2]
result=root/'Saved/WithPlayerPackage/Windows/MMO/Saved/PlayerAppearanceVerification.json'
raw=result.read_bytes()
validation=json.loads(raw.decode('utf-16' if raw.startswith(b'\xff\xfe') else 'utf-8-sig'))
assert validation.get('passed'), '패키지 실행 검증 통과 후 문서를 갱신한다.'
target=root/'Docs/Characters/With/runtime-verification.json'
target.write_text(json.dumps(validation,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
readme=root/'Docs/Characters/With/README.md'
readme.write_text('''# 플레이어 캐릭터·체형 선택

2026-11-05. 서윤과 위드 3.5·4·4.3·4.5등신을 동일한 플레이어에서 선택한다. 패키지에서 실행한 검사 결과는 runtime-verification.json에 기록한다.

## 사용법

우측 상단 메뉴에서 ‘캐릭터·체형’을 연다. 위드의 네 체형이나 서윤을 고르고 미리보기를 확인한 뒤 ‘선택 적용’을 누른다. 취소·닫기는 현재 캐릭터를 바꾸지 않는다. 공격·가드·회피·공중·이동·사망 중에는 적용을 제한한다. 적용한 선택은 다음 실행 때 복원한다.

## 리소스와 동작

- 원본 정적 메시 4개와 공유 텍스처 16장·재질 4개는 원래 임포트 경로에 보존한다. `/Game/Characters/With/Variants`에는 체형별 28본 골격·스켈레탈 메시·전투 및 남성 이동 모션을 둔다.
- 원본 정점·UV·재질 영역·등신 비율은 유지한다. 전체 키를 메시 기준 172cm로 정규화하고 기존 표시 배율 1.6을 적용한다. 팔·몸통 두께를 애니메이션 때문에 늘리지 않는다.
- 옷 밑단과 장갑이 공간상 가까워도 서로 끌리지 않게 표면을 따라 잰 거리로 가중치 영역을 나눈다. 네 체형의 목 경계를 따로 구한다. 손 쥐기는 GuardHandGrip 모프로 보정한다.
- 위드의 대기·걷기·달리기·점프 구간·좌우 주목 걷기는 Male Locomotion Pack으로 대체한다. 기존 대검 공격·가드·킥·회피·퀵스텝·대기 몸짓은 공통 동작을 각 골격으로 베이크한다.
- `/Game/Characters/With/Profiles`의 다섯 Data Asset이 메시·애니메이션·무기 손잡이·발 접촉·재질을 연결한다. 3.5등신은 V_3_5_Final의 SK_With_3_5와 전용 골격을 사용한다. 짧은 상체에서도 척추 관절의 위아래 순서가 바뀌지 않도록 관절 사이 거리를 체형에 맞춘다.
- 전환은 Pawn 재생성이 아니다. 위치·체력·의뢰·현재 카메라 값을 유지한다. 이전 골격의 애니메이션을 해제한 뒤 새 메시와 인스턴스를 붙인다. 짧은 의상에서는 서윤의 헤어·로브 물리를 사용하지 않는다.
- 미리보기는 패키지에서 작동하는 SceneCapture2D와 전용 Actor를 사용한다. 공통 카툰 조명으로 체형을 비교하며 게임에 적용한 환경 조명과는 구분한다. 패널을 닫으면 프리뷰 Actor와 캡처를 제거한다.

## 확인과 제한

- 기존 BP_Seoyoon의 파일 해시는 최초 조사 값과 같다. 원본 FBX와 기존 레벨을 덮어쓰지 않았다.
- 자동 검사와 화면 검수를 구분한다. 자동 검사는 전환·상태 유지·자료 골격·기본 이동·공격·가드·점프·회피·미리보기·취소를 확인한다. 모든 지형·모든 모션 프레임의 관통이나 발 미끄러짐까지 완전히 배제하는 검사는 아니다.
- 원본 LOD0와 공유 4K 텍스처를 유지했다. 선택한 모델과 미리보기 후보를 비동기 로드하며, 네 체형을 동시에 애니메이션 Tick하지 않는다. 추가 LOD 최적화는 별도 검토 대상이다.
- 재구축 키트는 베이크된 기능 자료를 포함한다. 원본 FBX와 Blender 제작 사본을 다시 리깅하려면 외부 원본 및 Import/With 자료가 별도로 필요하다.

## 자료

- [설계와 승인 범위](PLAN.md)
- [리깅 수치](rigging-report.json)
- [모션과 포즈](retarget-report.json)
- [프로필 목록](profiles.json)
- [패키지 실행 검사](runtime-verification.json)
''',encoding='utf-8')
notes=root/'Docs/Updates/README.md'
heading='## 추가 — 2026.11.05 플레이어 선택과 위드 체형'
if heading not in notes.read_text(encoding='utf-8-sig'):
    with notes.open('a',encoding='utf-8') as stream:
        stream.write('\n\n'+heading+'''\n
- 메뉴에 ‘캐릭터·체형’을 추가해 서윤과 위드 3.5·4·4.3·4.5등신을 미리 보고 선택할 수 있습니다.
- 위드의 골격과 체형별 모션을 구성하고 남성 대기·이동·점프·좌우 걷기를 연결했습니다. 기존 공격·가드·킥·회피·퀵스텝·대기 동작도 사용할 수 있습니다.
- 캐릭터를 바꿔도 현재 위치·체력·의뢰·카메라 값을 유지하며 선택은 다음 실행에 복원됩니다. 이동이나 전투 중에는 적용을 제한합니다.
- 캐릭터별 무기 손잡이·발바닥·허리 기준과 화풍 재질을 연결했습니다. 미리보기는 동일한 카툰 조명에서 체형을 비교합니다.
- 원본 비율과 기존 서윤 자료를 보존했습니다. 원본 LOD0를 사용하며 모든 지형·모션의 세부 관통까지 완전히 배제하는 기능은 아닙니다.
''')
path=root/'Docs/Explanations/content.json';doc=json.loads(path.read_text(encoding='utf-8-sig'))
article={
 'id':'player-character-selection','title':'같은 플레이어에서 캐릭터와 체형 바꾸기',
 'summary':'리소스 프로필을 교체하고 공통 플레이 상태는 유지한다.',
 'goal':'서윤과 위드 네 체형을 비교·선택하되 체력·의뢰·입력·카메라를 다시 만들지 않는다.',
 'status':'구현됨','reviewed':'2026-11-05',
 'steps':[
  {'title':'정적 모델에 골격 구성','detail':'위드 FBX에는 골격이 없어 Blender Python으로 28개 본과 최대 4개 영향의 가중치를 추가한다. 표면 거리로 팔·몸통을 나누고 머리·얼굴은 단단한 영역으로 묶는다. 원본 비율과 UV를 유지하며 전체 키만 172cm로 맞춘다.'},
  {'title':'모션 베이크','detail':'IK Rig가 척추·목·팔다리 체인을 정의하고 IK Retargeter가 각 체형의 기준 자세 차이를 보정한다. 남성 이동 모션과 기존 전투 모션을 체형별 에셋으로 저장한다. 원본 파일의 mixamorig1 접두사는 임포트 후 실제 본 이름을 조사해 매핑한다.'},
  {'title':'프로필과 비동기 준비','detail':'PlayerCharacterProfile이 메시·AnimClass·공격·가드·회피·대기·재질·발바닥 자료를 묶는다. PlayerAppearanceComponent가 StreamableManager로 후보를 읽고 요청 번호로 이전 로딩 완료 콜백을 무효화한다. 큰 모델 네 개를 동시에 평가하지 않는다.'},
  {'title':'미리보기','detail':'메뉴의 선택은 즉시 플레이어를 바꾸지 않는다. 피해·주목·수면 기능을 갖지 않은 별도 Actor와 SceneCapture2D가 RenderTarget을 갱신한다. 고정 카툰 재질로 체형을 비교하며 패널이 닫히면 Actor·캡처를 제거한다.'},
  {'title':'안전한 적용','detail':'지상 정지와 전투 상태, 자료의 골격 일치를 확인한다. 이전 AnimInstance를 먼저 해제하지 않으면 기존 로브 본을 새 골격으로 평가할 수 있다. 따라서 해제→메시 교체→새 AnimClass→즉시 포즈 갱신 순서로 적용하고 초기화 실패 시 이전 자료로 돌린다.'},
  {'title':'공통 기능 재연결','detail':'공격·가드·회피·대기 컴포넌트의 모션 자료만 바꾼다. 무기 표현은 기존 컴포넌트를 재사용하고 손바닥·손잡이 축·손 간격을 체형 자료에 맞춘다. 화풍 바인딩과 발바닥 보정값, 수중 이동의 허리 기준도 갱신한다. 체력·의뢰·카메라는 같은 Pawn에 남는다.'},
  {'title':'선택 저장과 입력 복귀','detail':'GameUserSettings에 ProfileId를 기록한다. 다음 시작에서 모델을 비동기 준비하고 지상 정지 상태가 된 뒤 복원한다. 패널이 열린 동안 플레이 입력 매핑을 중지하며 닫을 때 누른 키를 정리하고 게임 뷰포트로 포커스를 돌린다.'}
 ],
 'modules':[
  {'file':'Source/MMO/PlayerCharacterProfile.h','role':'교체 가능한 표현 자료와 재질 바인딩'},
  {'file':'Source/MMO/PlayerAppearanceComponent.cpp','role':'비동기 준비·적용 제한·골격 교체·저장 복원'},
  {'file':'Source/MMO/PlayerCharacterSelectionWidget.cpp','role':'체형 카드·적용/취소·3D 프리뷰'},
  {'file':'Source/MMO/TestLevelHUDCharacterSelection.cpp','role':'기존 메뉴·입력 포커스와 연결'},
  {'file':'Source/MMO/AnimNode_GarmentHinge.cpp','role':'프로필별 손 그립과 보조 본이 없는 의상의 안전 처리'},
  {'file':'Scripts/Characters/rig_with_characters.py','role':'Blender 리깅·가중치·손 모프 생성'},
  {'file':'Scripts/Characters/retarget_with_characters.py','role':'기존 전투와 남성 이동의 체형별 베이크'}
 ],
 'stack':[
  {'name':'Blender Python','role':'원본 형상을 보존한 골격·가중치 생성'},
  {'name':'UE IK Rig·IK Retargeter·Editor Python','role':'서로 다른 골격과 기준 자세를 맞춰 모션 에셋 생성'},
  {'name':'C++ ActorComponent·DataAsset·StreamableManager','role':'플레이 상태와 표현 자료를 분리하고 후보를 비동기 로드'},
  {'name':'UMG·Slate·SceneCapture2D·RenderTarget','role':'패키지에서도 동작하는 선택 화면과 미리보기'}
 ],
 'example':'체력이 2/3인 서윤이 카메라 프리셋을 적용한 상태에서 위드 4.3등신을 고르면 해당 Pawn의 메시와 모션만 바뀐다. 체력과 카메라 값은 그대로이고, 가드에는 위드 골격으로 베이크한 모션과 손잡이 보정이 사용된다.',
 'cautions':['원본이 없는 새 모델은 본 이름만 같게 바꾼다고 사용할 수 없다. 가중치·기준 자세·손잡이·발 접지 확인이 필요하다.','새 캐릭터의 재질에는 Skeletal Mesh와 Morph Target 사용 셰이더가 필요하다. 사용 플래그가 빠지면 패키지에서 기본 회색 재질로 바뀔 수 있다.','긴 의상용 보정 체인이 비어 있으면 빈 본 배열을 엔진 포즈 혼합 함수에 전달하지 않는다.','원본 LOD0와 공유 4K 텍스처를 유지하므로 모바일 성능이나 모든 모션의 세부 관통까지 보장하지 않는다.','재구축 키트의 무결성·독립 컴파일과 실제 전 기능 검증은 서로 다른 결과다.'],
 'debug':['PlayerCharacterProfile의 메시·모든 몽타주·블렌드스페이스 Skeleton이 같은지 먼저 확인한다.','플레이어 교체 프레임의 이전 AnimInstance 해제와 포즈 초기화 순서를 확인한다.','회색 모델은 재질 사용 플래그와 실제 패키지 로그를 확인한다.','에디터의 미쿠킹 -game 실행과 쿠킹된 패키지의 AnimClass 데이터를 혼동하지 않는다. 최종 판정은 패키지 실행 자료로 한다.','VerifyPlayerAppearance의 JSON과 실제 화면을 함께 확인한다. 자동 항목 통과가 모든 변형의 시각 품질을 보장하지 않는다.'],
 'checks':['Source/MMO/PlayerAppearanceVerificationComponent.cpp','Docs/Characters/With/runtime-verification.json'],
 'references':['Docs/Characters/With/README.md','Docs/Characters/With/PLAN.md','Docs/RebuildKit/RESOURCE_CONTRACTS.md'],
 'history':[{'date':'2026-11-05','change':'위드 네 체형·남성 이동·공통 전투·안전한 선택과 미리보기 구현 설명 추가'}]
}
old=next((a for a in doc['articles'] if a['id']==article['id']),None)
if old:doc['articles'][doc['articles'].index(old)]=article
else:doc['articles'].append(article)
doc['updated']='2026-11-05';path.write_text(json.dumps(doc,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
print('WITH_DOCUMENTATION_UPDATED')

# 이전 키트의 독립 검증을 새 기능의 검증으로 승계하지 않는다.
manifest=json.loads((root.parent/'MMO_REBUILD_KIT/Manifest.json').read_text(encoding='utf-8-sig'))
export=json.loads((root/'Docs/RebuildKit/export-verification.json').read_text(encoding='utf-8-sig'))
audit_path=root/'Docs/RebuildKit/final-verification.json'
old=json.loads(audit_path.read_text(encoding='utf-8-sig'))
audit={
 'reviewed':'2026-11-05',
 'passed':export['passed'],
 'kit_file_report':'Docs/RebuildKit/export-verification.json',
 'kit_archive_report':'Docs/RebuildKit/zip-verification.json',
 'validation':manifest['validation'],
 'restore_signature':manifest['restore_signature'],
 'game_package_checks':{'player_appearance':len(validation['checks']),'passed':validation['passed'],'report':'Docs/Characters/With/runtime-verification.json'},
 'scope':'실제 게임 패키지의 플레이어 선택 실행 검사와 새 키트의 파일 무결성 검사다. 새 키트의 독립 컴파일·패키징을 수행하지 않았다.',
 'previous_verified_snapshot':old.get('previous_verified_snapshot',old)
}
audit_path.write_text(json.dumps(audit,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
