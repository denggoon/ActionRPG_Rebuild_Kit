#include "PlayerAppearanceVerificationComponent.h"
#include "PlayerAppearanceComponent.h"
#include "PlayerCharacterProfile.h"
#include "TestLevelCharacter.h"
#include "TestLevelHUDWidget.h"
#include "PlayerCharacterSelectionWidget.h"
#include "CharacterLocomotionAnimInstance.h"
#include "CharacterCombatComponent.h"
#include "CharacterGuardComponent.h"
#include "CharacterDodgeComponent.h"
#include "CharacterAttackSet.h"
#include "CharacterGuardSettings.h"
#include "CombatHealthComponent.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimClassInterface.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "TimerManager.h"
#include "Engine/SkeletalMesh.h"
#include "Framework/Application/SlateApplication.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Console.h"
#include "InputHelpWidget.h"
#include "Misc/ConfigCacheIni.h"

UPlayerAppearanceVerificationComponent::UPlayerAppearanceVerificationComponent()
{
	PrimaryComponentTick.bCanEverTick=false;
}
void UPlayerAppearanceVerificationComponent::BeginPlay()
{
	Super::BeginPlay();
	_character=Cast<ATestLevelCharacter>(GetOwner());
	_appearance=GetOwner()->FindComponentByClass<UPlayerAppearanceComponent>();
	FTimerManagerTimerParameters parameters;
	parameters.bLoop=true;
	parameters.bMaxOncePerFrame=true;
	GetWorld()->GetTimerManager().SetTimer(_timer,this,&UPlayerAppearanceVerificationComponent::Update,1.0F/60,parameters);
}
void UPlayerAppearanceVerificationComponent::Check(FString const& name,bool const passed)
{
	_passed &= passed;
	_checks.Add(FString::Printf(TEXT("{\"name\":\"%d %s\",\"passed\":%s}"),_variant,*name,passed ? TEXT("true") : TEXT("false")));
	UE_LOG(LogTemp,Display,TEXT("캐릭터 선택 검사 %d %s: %s"),_variant,*name,passed ? TEXT("통과") : TEXT("실패"));
}
void UPlayerAppearanceVerificationComponent::Key(FName const name,bool const down) const
{
	_character->InjectInputForVerification(name,down,down ? 1 : 0);
}
void UPlayerAppearanceVerificationComponent::Capture(FString const& label) const
{
	FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("PlayerAppearanceVerification")/FString::Printf(TEXT("V%d_%s.png"),_variant,*label),true,false);
}
void UPlayerAppearanceVerificationComponent::NextPhase(int32 const phase)
{
	_phase=phase;
	_elapsed=0;
}
void UPlayerAppearanceVerificationComponent::Shortcut(FKey const key,bool const down,bool const repeat) const
{
	FKeyEvent const event(key,FModifierKeysState(),0,repeat,0,0);
	if (down)
	{
		FSlateApplication::Get().ProcessKeyDownEvent(event);
	}
	else
	{
		FSlateApplication::Get().ProcessKeyUpEvent(event);
	}
}
void UPlayerAppearanceVerificationComponent::Update()
{
	auto const deltaSeconds=GetWorld()->GetDeltaSeconds();
	_elapsed+=deltaSeconds;
	if (!_character.IsValid() || !_appearance.IsValid())
	{
		return;
	}
	auto& character=*_character;
	if (IsValid(_camera))
	{
		auto const aim=character.GetActorLocation();
		auto const offset=FParse::Param(FCommandLine::Get(),TEXT("WithArmFrontView"))
			? character.GetActorForwardVector()*850+character.GetActorRightVector()*-450+FVector(0,0,90)
			: FParse::Param(FCommandLine::Get(),TEXT("WithIdleSideView")) ? character.GetActorRightVector()*-950+FVector(0,0,90) : FVector(650,-700,90);
		auto const position=aim+offset;
		_camera->SetActorLocation(position);
		_camera->SetActorRotation((aim-position).Rotation());
	}
	auto const mesh=character.GetMesh();
	auto const combat=character.FindComponentByClass<UCharacterCombatComponent>();
	auto const guard=character.FindComponentByClass<UCharacterGuardComponent>();
	auto const dodge=character.FindComponentByClass<UCharacterDodgeComponent>();
	auto const health=character.FindComponentByClass<UCombatHealthComponent>();
	auto const animation=Cast<UCharacterLocomotionAnimInstance>(mesh->GetAnimInstance());
	auto const kneeFlexion=[&](FName const hip,FName const knee,FName const foot)
	{
		auto const upper=(mesh->GetSocketLocation(hip)-mesh->GetSocketLocation(knee)).GetSafeNormal();
		auto const lower=(mesh->GetSocketLocation(foot)-mesh->GetSocketLocation(knee)).GetSafeNormal();
		return 180.0-FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(upper,lower),-1.0,1.0)));
	};
	auto const leftKnee=kneeFlexion(TEXT("LeftUpLeg"),TEXT("LeftLeg"),TEXT("LeftFoot"));
	auto const rightKnee=kneeFlexion(TEXT("RightUpLeg"),TEXT("RightLeg"),TEXT("RightFoot"));
	auto const armSpread=[&](FName const arm,FName const elbow)
	{
		auto const direction=(mesh->GetSocketLocation(elbow)-mesh->GetSocketLocation(arm)).GetSafeNormal();
		return FMath::RadiansToDegrees(FMath::Atan2(FMath::Abs(FVector::DotProduct(direction,character.GetActorRightVector())),-direction.Z));
	};
	auto const leftArm=armSpread(TEXT("LeftArm"),TEXT("LeftForeArm"));
	auto const rightArm=armSpread(TEXT("RightArm"),TEXT("RightForeArm"));
	if (_phase==8 || _phase==18 || _phase==29 || _phase==9)
	{
		_jumpArmSamples.Add(FString::Printf(TEXT("{\"variant\":%d,\"phase\":%d,\"elapsed\":%.4f,\"left_arm\":%.3f,\"right_arm\":%.3f,\"state\":\"%s\"}"),
			_variant,_phase,_elapsed,leftArm,rightArm,IsValid(animation) ? *animation->GetLocomotionState().ToString() : TEXT("없음")));
	}
	if (_phase==9 && _variant>0 && _variant<5 && IsValid(animation))
	{
		if (_armLandingTime<0 && animation->GetLocomotionState()==TEXT("Landing"))
		{
			_armLandingTime=_elapsed;
			_armLandingAngle=(leftArm+rightArm)*.5F;
			Check(TEXT("착지 시작에 공중 팔 벌림 유지"),leftArm>40 && leftArm<75 && rightArm>40 && rightArm<75);
			Capture(TEXT("LandingArmsOpen"));
		}
		if (_armLandingTime>=0 && !_armFoldCaptured && _elapsed-_armLandingTime>.18F)
		{
			Check(TEXT("착지하며 벌린 팔 회수"),(leftArm+rightArm)*.5F<_armLandingAngle-8);
			Capture(TEXT("LandingArmsFold"));
			_armFoldCaptured=true;
		}
	}
	if (_phase==8 || _phase==18)
	{
		_jumpSamples.Add(FString::Printf(TEXT("{\"variant\":%d,\"jump\":%d,\"elapsed\":%.4f,\"rise\":%.4f,\"vertical_speed\":%.4f,\"left_knee\":%.3f,\"right_knee\":%.3f,\"state\":\"%s\"}"),
			_variant,_phase==8 ? 1 : 2,_elapsed,character.GetActorLocation().Z-_jumpOriginZ,character.GetVelocity().Z,
			leftKnee,rightKnee,
			IsValid(animation) ? *animation->GetLocomotionState().ToString() : TEXT("없음")));
		if (!_jumpResponseChecked && _elapsed>=.05F)
		{
			Check(TEXT("점프 입력 후 즉시 상승"),character.GetCharacterMovement()->IsFalling() && character.GetVelocity().Z>0 && character.GetActorLocation().Z>_jumpOriginZ);
			Check(TEXT("도약 상태 재생"),IsValid(animation) && animation->GetLocomotionState()==TEXT("JumpStart"));
			_jumpResponseChecked=true;
		}
		if (!_jumpEarlyCaptured && _elapsed>=.12F)
		{
			Check(TEXT("도약을 편 뒤 공중 자세로 전환"),leftKnee<85 && rightKnee<85);
			if (_variant>0 && _variant<5)
			{
				Check(TEXT("상승 중 팔 벌리기"),leftArm>25 && leftArm<75 && rightArm>25 && rightArm<75);
			}
			Capture(_phase==8 ? TEXT("JumpEarly") : TEXT("DoubleJumpEarly"));
			_jumpEarlyCaptured=true;
		}
	}
	FString error;
	if (_phase<0 && _elapsed>3)
	{
		auto const origin=character.GetActorLocation()+FVector(0,0,3000);
		_origin=origin;
		auto const floor=GetWorld()->SpawnActor<AStaticMeshActor>(origin-FVector(0,0,50),FRotator::ZeroRotator);
		floor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		floor->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
		floor->SetActorScale3D(FVector(80,80,1));
		floor->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
		character.SetActorLocation(origin+FVector(0,0,140),false,{},ETeleportType::TeleportPhysics);
		character.SetActorRotation(FRotator::ZeroRotator);
		_camera=GetWorld()->SpawnActor<ACameraActor>();
		auto const aim=origin+FVector(0,0,125);
		auto const position=aim+FVector(650,-700,180);
		_camera->SetActorLocation(position);
		_camera->SetActorRotation((aim-position).Rotation());
		_camera->GetCameraComponent()->SetFieldOfView(42);
		CastChecked<APlayerController>(character.GetController())->SetViewTarget(_camera);
		_cameraSettings=character.CaptureCameraSettings();
		_health=health->GetHealth();
		_appearance->Prepare(_variant);
		NextPhase(0);
	}
	else if (_phase==0 && !_appearance->IsLoading() && _elapsed>.4F && _appearance->CanChange(error))
	{
		_position=character.GetActorLocation();
		auto const applied=_appearance->ApplyPrepared(_variant,error,false);
		Check(TEXT("프로필 적용"),applied);
		if (!applied)
		{
			UE_LOG(LogTemp,Error,TEXT("프로필 적용 오류: %s"),*error);
		}
		Check(TEXT("같은 플레이어 위치 유지"),character.GetActorLocation().Equals(_position,.01));
		Check(TEXT("체력 유지"),FMath::IsNearlyEqual(health->GetHealth(),_health));
		Check(TEXT("카메라 값 유지"),character.CaptureCameraSettings().OrderIndependentCompareEqual(_cameraSettings));
		auto const profile=_appearance->GetPrepared();
		Check(TEXT("메시와 애니메이션 골격 일치"),mesh->GetSkeletalMeshAsset()==profile->_mesh && IsValid(mesh->GetAnimInstance()));
		for (auto const& stage : profile->_attacks->_stages)
		{
			Check(TEXT("기본 공격 몽타주 골격"),IsValid(stage._montage) && stage._montage->GetSkeleton()==mesh->GetSkeletalMeshAsset()->GetSkeleton());
		}
		for (auto const& kick : profile->_guard->_kicks)
		{
			Check(TEXT("가드 킥 몽타주 골격"),IsValid(kick._montage) && kick._montage->GetSkeleton()==mesh->GetSkeletalMeshAsset()->GetSkeleton());
		}
		NextPhase(1);
	}
	else if (_phase==1 && _elapsed>.6F)
	{
		UE_LOG(LogTemp,Display,TEXT("캐릭터 포즈 진단: 상태=%s 위치=%s 메시=%s 상대=%s 발=%s 머리=%s 표시=%d 숨김=%d"),
			IsValid(animation) ? *animation->GetLocomotionState().ToString() : TEXT("인스턴스 없음"),*character.GetActorLocation().ToString(),
			*mesh->GetComponentLocation().ToString(),*mesh->GetRelativeTransform().ToHumanReadableString(),*mesh->GetSocketLocation(TEXT("LeftFoot")).ToString(),*mesh->GetSocketLocation(TEXT("Head")).ToString(),mesh->IsVisible(),mesh->bHiddenInGame);
		UE_LOG(LogTemp,Display,TEXT("캐릭터 갱신 진단: 클래스=%s 틱=%d 소유자숨김=%d 본경계=%s 재질=%s"),*GetNameSafe(mesh->GetAnimClass()),mesh->IsComponentTickEnabled(),mesh->bOwnerNoSee,*mesh->Bounds.ToString(),*GetNameSafe(mesh->GetMaterial(0)));
		TObjectPtr<UAnimBlueprintGeneratedClass> const data=Cast<UAnimBlueprintGeneratedClass>(mesh->GetAnimClass());
		if (IsValid(data))
		{
			for (auto const& machine : data->GetBakedStateMachines())
			{
				UE_LOG(LogTemp,Display,TEXT("캐릭터 상태 머신 진단: %s"),*machine.MachineName.ToString());
			}
		}
		Check(TEXT("대기 상태 계산"),IsValid(animation) && animation->GetLocomotionState()==TEXT("GroundMovement"));
		Capture(TEXT("Idle"));
		NextPhase(15);
	}
	else if (_phase==15 && _elapsed>.2F)
	{
		// 캡처 프레임을 마친 뒤 이동을 시작해 대기 자세에 첫 보행 프레임이 섞이지 않게 한다.
		Key(TEXT("W"),true);
		NextPhase(2);
	}
	else if (_phase==2 && _elapsed>.6F)
	{
		Check(TEXT("키보드 이동"),character.GetVelocity().Size2D()>100);
		Check(TEXT("이동 중 전환 차단"),!_appearance->CanChange(error));
		Key(TEXT("W"),false);
		NextPhase(3);
	}
	else if (_phase==3 && _elapsed>.7F)
	{
		Check(TEXT("기본 공격 시작"),character.RequestAttack());
		Check(TEXT("공격 중 전환 차단"),!_appearance->CanChange(error));
		NextPhase(4);
	}
	else if (_phase==4 && _elapsed>.3F)
	{
		Capture(TEXT("Attack"));
		combat->CancelAttack();
		Key(TEXT("ThumbMouseButton2"),true);
		NextPhase(5);
	}
	else if (_phase==5 && _elapsed>.9F)
	{
		Check(TEXT("가드 유지"),guard->IsGuarding() && IsValid(animation) && animation->_guardHolding);
		Check(TEXT("가드 중 전환 차단"),!_appearance->CanChange(error));
		Capture(TEXT("Guard"));
		Check(TEXT("가드 킥 시작"),guard->RequestKick());
		NextPhase(6);
	}
	else if (_phase==6 && _elapsed>.45F)
	{
		guard->RequestKick();
		NextPhase(7);
	}
	else if (_phase==7 && _elapsed>1.2F && !guard->IsKicking())
	{
		Key(TEXT("ThumbMouseButton2"),false);
		guard->CancelGuard();
		_jumpOriginZ=character.GetActorLocation().Z;
		_jumpResponseChecked=false;
		_jumpEarlyCaptured=false;
		_jumpAirChecked=false;
		_armLandingTime=-1;
		_armFoldCaptured=false;
		character.RequestJump();
		NextPhase(8);
	}
	else if (_phase==8 && _elapsed>.25F)
	{
		Check(TEXT("점프와 공중 전환 차단"),character.GetCharacterMovement()->IsFalling() && !_appearance->CanChange(error));
		Check(TEXT("상승 중 도약 완료와 공중 자세 연결"),IsValid(animation) && animation->GetLocomotionState()==TEXT("Fall") && character.GetVelocity().Z>0);
		character.StopJumping();
		NextPhase(29);
	}
	else if (_phase==29 && _elapsed>.25F)
	{
		_jumpOriginZ=character.GetActorLocation().Z;
		_jumpResponseChecked=false;
		_jumpEarlyCaptured=false;
		character.RequestJump();
		NextPhase(18);
	}
	else if (_phase==29 && _elapsed>.1F && !_jumpAirChecked)
	{
		Check(TEXT("공중 유지에서 원본 다리 접기 복원"),leftKnee>55 && leftKnee<125 && rightKnee>5 && rightKnee<125);
		if (_variant>0 && _variant<5)
		{
			Check(TEXT("공중에서 팔 벌림 유지"),leftArm>45 && leftArm<75 && rightArm>45 && rightArm<75);
		}
		Capture(TEXT("AirHold"));
		_jumpAirChecked=true;
	}
	else if (_phase==18 && _elapsed>.25F)
	{
		Check(TEXT("2단 점프 유지"),character.JumpCurrentCount==2 && character.GetVelocity().Z>0);
		Check(TEXT("2단 도약 완료와 공중 자세 연결"),IsValid(animation) && animation->GetLocomotionState()==TEXT("Fall"));
		character.StopJumping();
		NextPhase(9);
	}
	else if (_phase==9 && _elapsed>1.7F && character.GetCharacterMovement()->IsMovingOnGround())
	{
		if (_variant>0 && _variant<5)
		{
			Check(TEXT("착지 팔 회수 후 대기 연결"),_armFoldCaptured && leftArm<40 && rightArm<40);
			Capture(TEXT("LandingRecovered"));
			NextPhase(30);
		}
		else
		{
			Check(TEXT("구르기 시작"),character.RequestDodge(character.GetActorForwardVector(),false));
			NextPhase(10);
		}
	}
	else if (_phase==30 && _elapsed>.12F)
	{
		// 대기 복귀 화면을 저장한 다음 구르기 검사를 시작한다.
		Check(TEXT("구르기 시작"),character.RequestDodge(character.GetActorForwardVector(),false));
		NextPhase(10);
	}
	else if (_phase==10 && _elapsed>2 && !dodge->IsDodging())
	{
		if (++_variant<5)
		{
			character.GetCharacterMovement()->StopMovementImmediately();
			character.SetActorLocation(_origin+FVector(0,0,character.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2),false,{},ETeleportType::TeleportPhysics);
			_appearance->Prepare(_variant);
			NextPhase(0);
		}
		else
		{
			character.ExecuteHudActionForVerification(TEXT("ToggleCharacterSelection"),TEXT(""),0);
			NextPhase(11);
		}
	}
	else if (_phase==11 && _elapsed>1)
	{
		Check(TEXT("캐릭터 패널 열림"),character._hudWidget->IsCharacterSelectionOpen());
		character._hudWidget->_characterSelection->Select(1);
		NextPhase(12);
	}
	else if (_phase==12 && _elapsed>1 && !_appearance->IsLoading())
	{
		Check(TEXT("미리보기는 현재 선택을 바꾸지 않음"),_appearance->GetSelectedIndex()==4);
		Capture(TEXT("SelectionPanel"));
		NextPhase(14);
	}
	else if (_phase==14 && _elapsed>.7F)
	{
		character._hudWidget->_characterSelection->SelectFamily(0);
		NextPhase(16);
	}
	else if (_phase==16 && _elapsed>.6F && !_appearance->IsLoading())
	{
		auto const panel=character._hudWidget->_characterSelection;
		Check(TEXT("서윤 탭과 4.5등신 선택"),panel->GetFamilyIndex()==0 && panel->GetCandidateIndex()==0);
		Check(TEXT("미제공 서윤 체형 선택 차단"),!panel->IsBodyAvailable(0) && !panel->IsBodyAvailable(1) && !panel->IsBodyAvailable(2) && panel->IsBodyAvailable(3));
		panel->SelectBody(0);
		Check(TEXT("준비 중 체형 선택 시 후보 유지"),panel->GetCandidateIndex()==0);
		Capture(TEXT("SelectionPanelSeoyoon"));
		NextPhase(17);
	}
	else if (_phase==17 && _elapsed>.5F)
	{
		character._hudWidget->ToggleCharacterSelection();
		Check(TEXT("취소 후 기존 체형 유지"),_appearance->GetSelectedIndex()==4);
		_appearance->Prepare(0);
		NextPhase(13);
	}
	else if (_phase==13 && _elapsed>.5F && !_appearance->IsLoading())
	{
		Check(TEXT("서윤 복귀"),_appearance->ApplyPrepared(0,error,false));
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
		NextPhase(20);
	}
	else if (_phase==20 && _elapsed>.25F)
	{
		Shortcut(EKeys::F6,true);
		NextPhase(21);
	}
	else if (_phase==21 && _elapsed>.5F && !_appearance->IsLoading())
	{
		Check(FString::Printf(TEXT("F6 실제 키로 위드 순환 %d"),_cycleStep+1),_appearance->GetSelectedIndex()==_cycleStep%4+1);
		Check(TEXT("키 전환은 선택 UI를 열지 않음"),!character._hudWidget->IsCharacterSelectionOpen());
		if (_cycleStep++==0)
		{
			Shortcut(EKeys::F6,true,true);
			NextPhase(23);
		}
		else
		{
			Shortcut(EKeys::F6,false);
			if (_cycleStep<5)
			{
				NextPhase(20);
			}
			else
			{
				Shortcut(EKeys::F5,true);
				NextPhase(22);
			}
		}
	}
	else if (_phase==23 && _elapsed>.3F)
	{
		Check(TEXT("F6 유지·자동 반복으로 추가 전환하지 않음"),_appearance->GetSelectedIndex()==1);
		Shortcut(EKeys::F6,false);
		NextPhase(20);
	}
	else if (_phase==22 && _elapsed>.5F && !_appearance->IsLoading())
	{
		Check(TEXT("F5 실제 키로 서윤 전환"),_appearance->GetSelectedIndex()==0);
		Shortcut(EKeys::F5,false);
		Shortcut(EKeys::F5,true);
		NextPhase(24);
	}
	else if (_phase==24 && _elapsed>.3F)
	{
		Check(TEXT("서윤 단일 체형은 현재 선택 유지"),_appearance->GetSelectedIndex()==0 && !_appearance->IsLoading());
		Shortcut(EKeys::F5,false);
		character._hudWidget->ToggleCharacterSelection();
		Shortcut(EKeys::F6,true);
		NextPhase(25);
	}
	else if (_phase==25 && _elapsed>.4F)
	{
		Check(TEXT("캐릭터 패널 중 단축키 전환 차단"),_appearance->GetSelectedIndex()==0);
		Shortcut(EKeys::F6,false);
		character._hudWidget->ToggleCharacterSelection();
		character._hudWidget->ToggleInputHelp();
		Shortcut(EKeys::F6,true);
		NextPhase(26);
	}
	else if (_phase==26 && _elapsed>.4F)
	{
		Check(TEXT("도움말 중 단축키 전환 차단"),_appearance->GetSelectedIndex()==0);
		Shortcut(EKeys::F6,false);
		character._hudWidget->ToggleInputHelp();
		GetWorld()->GetGameViewport()->ViewportConsole->FakeGotoState(TEXT("Typing"));
		Shortcut(EKeys::F6,true);
		NextPhase(27);
	}
	else if (_phase==27 && _elapsed>.4F)
	{
		Check(TEXT("콘솔 중 단축키 전환 차단"),_appearance->GetSelectedIndex()==0);
		Shortcut(EKeys::F6,false);
		GetWorld()->GetGameViewport()->ViewportConsole->FakeGotoState(NAME_None);
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
		TObjectPtr<UInputHelpWidget> const help=CreateWidget<UInputHelpWidget>(CastChecked<APlayerController>(character.GetController()),UInputHelpWidget::StaticClass());
		help->RefreshBindings();
		Check(TEXT("F1 도움말에 F5·F6 현재 매핑 반영"),help->HasBinding(EKeys::F5,TEXT("SeoyoonBody")) && help->HasBinding(EKeys::F6,TEXT("WithBody")));
		FString savedId;
		GConfig->GetString(TEXT("PlayerAppearance"),TEXT("ProfileId"),savedId,GGameUserSettingsIni);
		Check(TEXT("단축키 선택값 저장"),savedId==TEXT("Seoyoon"));
		NextPhase(28);
	}
	else if (_phase==28 && _elapsed>.3F)
	{
		FFileHelper::SaveStringToFile(FString::Printf(TEXT("{\"passed\":%s,\"samples\":[%s]}"),_passed ? TEXT("true") : TEXT("false"),*FString::Join(_jumpArmSamples,TEXT(","))),*(FPaths::ProjectSavedDir()/TEXT("JumpArmFlowVerification.json")));
		FFileHelper::SaveStringToFile(FString::Printf(TEXT("{\"passed\":%s,\"samples\":[%s]}"),_passed ? TEXT("true") : TEXT("false"),*FString::Join(_jumpSamples,TEXT(","))),*(FPaths::ProjectSavedDir()/TEXT("JumpTimingVerification.json")));
		FFileHelper::SaveStringToFile(FString::Printf(TEXT("{\"passed\":%s,\"checks\":[%s]}"),_passed ? TEXT("true") : TEXT("false"),*FString::Join(_checks,TEXT(","))),*(FPaths::ProjectSavedDir()/TEXT("PlayerAppearanceVerification.json")));
		UE_LOG(LogTemp,Display,TEXT("PLAYER_APPEARANCE_CHECK %s: %d"),_passed ? TEXT("PASS") : TEXT("FAIL"),_checks.Num());
		UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(),TEXT("quit"));
		GetWorld()->GetTimerManager().ClearTimer(_timer);
	}
	if (_elapsed>35)
	{
		Check(TEXT("검사 단계 제한 시간"),false);
		FFileHelper::SaveStringToFile(TEXT("{\"passed\":false,\"timeout\":true}"),*(FPaths::ProjectSavedDir()/TEXT("PlayerAppearanceVerification.json")));
		UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(),TEXT("quit"));
	}
}

