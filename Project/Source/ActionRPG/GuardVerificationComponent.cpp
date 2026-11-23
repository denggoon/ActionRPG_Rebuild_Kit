#include "GuardVerificationComponent.h"
#include "TestLevelCharacter.h"
#include "CharacterGuardComponent.h"
#include "CharacterGuardSettings.h"
#include "CombatEffectsComponent.h"
#include "WeaponGripCalibration.h"
#include "WeaponPresentationComponent.h"
#include "CharacterCombatComponent.h"
#include "CharacterDodgeComponent.h"
#include "CharacterLocomotionAnimInstance.h"
#include "CombatHealthComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "TimerManager.h"
#include "AnimNodes/AnimNode_BlendListByBool.h"
#include "Animation/AnimNode_SequencePlayer.h"
#include "AnimNodes/AnimNode_BlendSpacePlayer.h"
#include "Animation/AnimClassInterface.h"

void UGuardVerificationComponent::Initialize(ATestLevelCharacter& character)
{
	_character = &character;
	_guard = character.FindComponentByClass<UCharacterGuardComponent>();
	_combat = character.FindComponentByClass<UCharacterCombatComponent>();
	_health = character.FindComponentByClass<UCombatHealthComponent>();
	_start = GetWorld()->GetTimeSeconds();
	GetWorld()->GetTimerManager().SetTimer(_timer, this, &UGuardVerificationComponent::Update, 1.0F / 60, true);
}

void UGuardVerificationComponent::Key(FName const name, bool const down)
{
	_character->InjectInputForVerification(name, down, down ? 1 : 0);
}

void UGuardVerificationComponent::Check(FString const& name, bool const passed)
{
	_passed &= passed;
	_checks.Add(FString::Printf(TEXT("{\"name\":\"%s\",\"passed\":%s}"), *name, passed ? TEXT("true") : TEXT("false")));
	UE_LOG(LogTemp, Display, TEXT("가드 검사 %s: %s"), *name, passed ? TEXT("통과") : TEXT("실패"));
}

void UGuardVerificationComponent::Capture(FString const& name)
{
	// 화면 저장 지연과 모션 시간 측정을 분리한다.
	if (FParse::Param(FCommandLine::Get(), TEXT("RebuildTimingOnly")))
	{
		return;
	}
	FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("GuardVerification") / (name + TEXT(".png")), false, false);
}

void UGuardVerificationComponent::Update()
{
	auto const now = GetWorld()->GetTimeSeconds();
	auto const time = now - _start;
	if (_phase < 0)
	{
		if (time < 3)
		{
			return;
		}
		Check(TEXT("가드 설정과 모션 자료"), IsValid(_guard->_settings) && _guard->_settings->_kicks.Num() == 2);
		_origin = _character->GetActorLocation() + FVector(0, 0, 2000);
		TObjectPtr<AStaticMeshActor> const floor = GetWorld()->SpawnActor<AStaticMeshActor>(_origin - FVector(0, 0, 50), FRotator::ZeroRotator);
		floor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		floor->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		floor->SetActorScale3D(FVector(40, 40, 1));
		floor->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
		_character->SetActorLocation(_origin + FVector(0, 0, 100), false, {}, ETeleportType::TeleportPhysics);
		_character->SetActorRotation(FRotator(0, 0, 0));
		_character->SetCameraStateForVerification(.85F, 210, 15);
		_camera = GetWorld()->SpawnActor<ACameraActor>();
		auto const aim = _origin + FVector(0, 0, 80);
		auto const position = aim + FVector(550, -650, 220);
		_camera->SetActorLocation(position);
		_camera->SetActorRotation((aim - position).Rotation());
		_camera->GetCameraComponent()->SetFieldOfView(45);
		TObjectPtr<APlayerController> const player = Cast<APlayerController>(_character->GetController());
		player->SetViewTarget(_camera);
		_health->_maximumHealth = 100;
		_health->Restore();
		_phase = 0;
		_start = now;
		return;
	}
	TObjectPtr<UCharacterLocomotionAnimInstance> const animation = Cast<UCharacterLocomotionAnimInstance>(_character->GetMesh()->GetAnimInstance());
	if (_phase == 0 && time > 1)
	{
		Key(TEXT("ThumbMouseButton2"), true);
		_phase = 1;
		_start = now;
		return;
	}
	if (_phase == 1 && time > .8F)
	{
		Check(TEXT("앞쪽 측면 버튼으로 유지 진입"), _guard->IsGuarding() && _guard->IsHoldingPose());
		Check(TEXT("상체 가드 애니메이션 값 연결"), IsValid(animation) && animation->_guarding && animation->_guardHolding);
		_yaw = _character->GetActorRotation().Yaw;
		_origin = _character->GetActorLocation();
		FCombatHitRequest request;
		request._baseDamage = 10;
		request._attackerPosition = _origin + FVector(100, 0, 0);
		Check(TEXT("정면 피해 70퍼센트 감소"), FMath::IsNearlyEqual(_guard->ReduceDamage(request, 10), 3.0F));
		request._attackerPosition = _origin + FVector(-100, 0, 0);
		Check(TEXT("후면 방어 없음"), FMath::IsNearlyEqual(_guard->ReduceDamage(request, 10), 10.0F));
		request._attackerPosition = _origin + FRotator(0, 60, 0).Vector() * 100;
		Check(TEXT("방어 각도 경계 포함"), FMath::IsNearlyEqual(_guard->ReduceDamage(request, 10), 3.0F));
		request._attackerPosition = _origin + FVector(100, 0, 0);
		request._guardable = false;
		Check(TEXT("방어 불가 공격"), FMath::IsNearlyEqual(_guard->ReduceDamage(request, 10), 10.0F));
		request._guardable = true;
		_guard->_settings->_damageReduction = 1;
		Check(TEXT("완전 방어도 접촉 처리"), _health->ReceiveCombatHit(request) && _health->GetLastHit()._guarded && FMath::IsNearlyEqual(_health->GetHealth(), 100.0F));
		_guard->_settings->_damageReduction = .7F;
		Check(TEXT("체력 차감에 방어 적용"), _health->ReceiveCombatHit(request) && FMath::IsNearlyEqual(_health->GetHealth(), 97.0F));
		Check(TEXT("최종 출력에서 이동 상태와 가드 연결"), animation->GetLocomotionState() == TEXT("GroundMovement"));
		CheckGrip(TEXT("GuardHold"));
		Capture(TEXT("GuardHold"));
		_character->SetVirtualMovementInput(FVector2D(1, 0));
		_character->SetCameraStateForVerification(.85F, 290, 15);
		_phase = 2;
		_start = now;
		return;
	}
	if (_phase == 2 && time > 1)
	{
		Check(TEXT("전진 이동"), FVector::Dist2D(_origin, _character->GetActorLocation()) > 30);
		Check(TEXT("카메라 회전 중 가드 방향 유지"), FMath::Abs(FMath::FindDeltaAngleDegrees(_yaw, _character->GetActorRotation().Yaw)) < .1F);
		Check(TEXT("카메라 입력과 하체 방향 분리"), IsValid(animation) && animation->_guardForward < -.5F);
		CheckGrip(TEXT("GuardWalk"));
		Capture(TEXT("GuardWalk"));
		_character->SetVirtualMovementInput(FVector2D(0, -1));
		_phase = 3;
		_start = now;
		return;
	}
	if (_phase == 3 && time > 1)
	{
		Check(TEXT("화면 왼쪽 이동의 하체 방향"), IsValid(animation) && !animation->_guardMirror && animation->_guardRight > .5F);
		Check(TEXT("횡이동 방향 유지"), FMath::Abs(FMath::FindDeltaAngleDegrees(_yaw, _character->GetActorRotation().Yaw)) < .1F);
		CheckGrip(TEXT("GuardStrafe"));
		Capture(TEXT("GuardStrafe"));
		_character->SetVirtualMovementInput(FVector2D::ZeroVector);
		Key(TEXT("LeftMouseButton"), true);
		_phase = 4;
		_start = now;
		return;
	}
	if (_phase == 4)
	{
		_maxStage = FMath::Max(_maxStage, _guard->GetKickStage());
		if (time > .025F && !_pressed)
		{
			Key(TEXT("LeftMouseButton"), false);
			_pressed = true;
		}
		if (_guard->IsKicking() && _guard->GetKickProgress() > .45F && !_captured)
		{
			Check(TEXT("킥 중 화면 밖 본 갱신 유지"), _character->GetMesh()->VisibilityBasedAnimTickOption == EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones && !_character->GetMesh()->bEnableUpdateRateOptimizations);
			CheckGrip(TEXT("Kick"));
		Capture(TEXT("Kick"));
			FCombatHitRequest request;
			request._attackerPosition = _character->GetActorLocation() + FVector(100, 0, 0);
			Check(TEXT("킥 중 방어 없음"), FMath::IsNearlyEqual(_guard->ReduceDamage(request, 10), 10.0F));
			_captured = true;
		}
		if (!_guard->IsKicking() && _maxStage == 1 && _singleDuration == 0)
		{
			_singleDuration = time;
		}
		if (time > 1)
		{
			Check(TEXT("1타 속도를 기본 공격에 가깝게 단축"), _singleDuration > .3F && _singleDuration < .75F);
			Check(TEXT("단일 입력은 1타 후 종료"), _maxStage == 1 && !_guard->IsKicking() && !_combat->IsAttacking());
			Check(TEXT("홀드 가드 자동 재진입 없음"), !_guard->IsGuarding());
			Key(TEXT("ThumbMouseButton2"), false);
			_phase = 5;
			_start = now;
		}
		return;
	}
	if (_phase == 5 && time > .2F)
	{
		Key(TEXT("ThumbMouseButton2"), true);
		_phase = 6;
		_start = now;
		return;
	}
	if (_phase == 6 && time > .7F)
	{
		Check(TEXT("놓고 다시 누르면 재가드"), _guard->IsGuarding());
		Key(TEXT("LeftMouseButton"), true);
		_hitTarget = GetWorld()->SpawnActor<AStaticMeshActor>();
		_hitTarget->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		_hitTarget->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		_hitTarget->SetActorScale3D(FVector(.2F));
		_hitTarget->GetStaticMeshComponent()->SetCollisionObjectType(ECC_WorldDynamic);
		_hitTarget->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		_hitTarget->GetStaticMeshComponent()->SetCollisionResponseToAllChannels(ECR_Ignore);
		_hitTarget->SetActorHiddenInGame(true);
		_targetHealth = NewObject<UCombatHealthComponent>(_hitTarget);
		_targetHealth->_autoRestore = false;
		_hitTarget->AddInstanceComponent(_targetHealth);
		_targetHealth->RegisterComponent();
		_maxStage = 0;
		_pressed = false;
		_captured = false;
		_phase = 7;
		_start = now;
		return;
	}
	if (_phase == 7)
	{
		if (_guard->IsKicking() && GFrameCounter != _motionCaptureFrame)
		{
			_motionCaptureFrame = GFrameCounter;
			if (FParse::Param(FCommandLine::Get(), TEXT("CaptureGuardMotion")))
			{
				Capture(FString::Printf(TEXT("Motion%03d"), _motionFrame++));
			}
			_motionReports.Add(FString::Printf(TEXT("{\"time\":%.4f,\"stage\":%d,\"progress\":%.4f}"), time, _guard->GetKickStage(), _guard->GetKickProgress()));
		}
		if (_guard->GetKickStage() == 2)
		{
			if (_secondStageStart < 0)
			{
				_secondStageStart = now;
			}
			auto const progress = _guard->GetKickProgress();
			if (progress >= .42F && _secondLaunchTime < 0)
			{
				_secondLaunchTime = now - _secondStageStart;
			}
			if (progress >= .42F && _extensionLastProgress <= .5F && _extensionLastTime > 0)
			{
				auto const span = FMath::Max(progress - _extensionLastProgress, UE_SMALL_NUMBER);
				auto const begin = FMath::Clamp((.42F - _extensionLastProgress) / span, 0.0F, 1.0F);
				auto const end = FMath::Clamp((.5F - _extensionLastProgress) / span, 0.0F, 1.0F);
				_extensionSeconds += (now - _extensionLastTime) * (end - begin);
			}
			_extensionLastTime = now;
			_extensionLastProgress = progress;
		}
		if (IsValid(_hitTarget) && _guard->IsKicking())
		{
			auto const foot = _guard->GetKickStage() == 1 ? TEXT("RightFoot") : TEXT("LeftFoot");
			_hitTarget->SetActorLocation(_character->GetMesh()->GetSocketLocation(foot));
		}
		_maxStage = FMath::Max(_maxStage, _guard->GetKickStage());
		if (_guard->GetKickStage() == 2 && _guard->GetKickProgress() > .45F && !_captured)
		{
			CheckGrip(TEXT("SideKick"));
		Capture(TEXT("SideKick"));
			_captured = true;
		}
		if (!_guard->IsKicking() && _maxStage == 2 && _comboDuration == 0)
		{
			_comboDuration = time;
		}
		if (time > 1.6F)
		{
			UE_LOG(LogTemp, Display, TEXT("킥 시간 측정: 발동 %.4f 강조 %.4f"), _secondLaunchTime, _extensionSeconds);
			TObjectPtr<UCombatEffectsComponent> const effects = _character->FindComponentByClass<UCombatEffectsComponent>();
			Check(TEXT("옆차기 빠른 발동 유지"), _secondLaunchTime > 0 && _secondLaunchTime < .3F);
			Check(TEXT("옆차기 뻗은 구간 강조"), _extensionSeconds > .14F && _extensionSeconds < .26F);
			Check(TEXT("돌려차기 발 궤적 생성"), IsValid(effects) && effects->GetKickTrailCount() >= 2);
			Check(TEXT("옆차기 직선 효과는 타당 한 번"), IsValid(effects) && effects->GetKickBurstCount() == 1);
			Check(TEXT("킥 이펙트 종료 뒤 정리"), IsValid(effects) && effects->GetKickVertexCount() == 0 && effects->GetKickTrailSampleCount() == 0);
			Check(TEXT("킥 2타 전체 속도 단축"), _comboDuration > .5F && _comboDuration < 1.3F);
			Check(TEXT("공격 홀드로 2타까지만 연결"), _maxStage == 2 && !_guard->IsKicking());
			Check(TEXT("홀드가 검 콤보로 이어지지 않음"), !_combat->IsAttacking() && !_guard->IsGuarding());
			Check(TEXT("발 궤적 접촉으로 타격"), IsValid(_targetHealth) && _targetHealth->GetHitCount() == 2);
			Check(TEXT("타별 중복 방지와 피해 합계"), IsValid(_targetHealth) && FMath::IsNearlyEqual(_targetHealth->GetTotalDamage(), 56.0F));
			Check(TEXT("검날과 구분된 킥 타격 출처"), IsValid(_targetHealth) && _targetHealth->GetLastHit()._source == ECombatHitSource::Kick);
			_hitTarget->Destroy();
			Key(TEXT("LeftMouseButton"), false);
			Key(TEXT("ThumbMouseButton2"), false);
			_phase = 8;
			_start = now;
		}
		return;
	}
	if (_phase == 8 && time > .2F)
	{
		Key(TEXT("ThumbMouseButton2"), true);
		_phase = 9;
		_start = now;
		return;
	}
	if (_phase == 9 && time > .7F)
	{
		Check(TEXT("회피 요청 허용"), _character->RequestDodge(_character->GetActorForwardVector(), false));
		Check(TEXT("회피가 가드 방향 고정을 해제"), !_guard->LocksFacing());
		Key(TEXT("ThumbMouseButton2"), false);
		_phase = 10;
		_start = now;
		return;
	}
	if (_phase == 10 && time > 1.5F)
	{
		Key(TEXT("ThumbMouseButton2"), true);
		_phase = 11;
		_start = now;
		return;
	}
	if (_phase == 11 && time > .7F)
	{
		_guard->UpdateGuard(0, true, true);
		Check(TEXT("UI 입력 차단 시 가드와 킥 정리"), !_guard->LocksFacing());
		Key(TEXT("ThumbMouseButton2"), false);
		Check(TEXT("차단 직후 공격 재시작 방지"), _combat->RequestAttack() == false);
		_phase = 12;
		_start = now;
		return;
	}
	if (_phase == 12 && time > .3F)
	{
		Check(TEXT("가드 해제 뒤 원래 손 모양 복원"), FMath::IsNearlyZero(_character->GetMesh()->GetMorphTarget(WeaponGripCalibration::MorphName)));
		Check(TEXT("입력 해제 후 일반 검 공격 복귀"), _combat->RequestAttack() && _combat->IsAttacking());
		_combat->CancelAttack();
Key(TEXT("ThumbMouseButton2"), true);
		_phase = 13;
		_start = now;
	}
	if (_phase == 13)
	{
		if (_tapState == 0 && time > .7F)
		{
			Key(TEXT("LeftMouseButton"), true);
			_comboStart = now;
			_tapStart = now;
			_maxStage = 0;
			_tapState = 1;
		}
		if (_tapState == 1 && now - _tapStart > .025F)
		{
			Key(TEXT("LeftMouseButton"), false);
			_tapState = 2;
		}
		if (_tapState == 2 && _guard->GetKickStage() == 1 && _guard->GetKickProgress() >= _guard->_settings->_kicks[0]._hitStart + .03F)
		{
			Key(TEXT("LeftMouseButton"), true);
			_tapStart = now;
			_tapState = 3;
		}
		if (_tapState == 3 && now - _tapStart > .025F)
		{
			Key(TEXT("LeftMouseButton"), false);
			_tapState = 4;
		}
		_maxStage = FMath::Max(_maxStage, _guard->GetKickStage());
		if (_guard->GetKickStage() == 2 && _secondStart < 0)
		{
			_secondStart = now - _comboStart;
		}
		if (_tapState > 0 && now - _comboStart > 1.6F)
		{
			Check(TEXT("1타 판정 중 추가 클릭으로 2타 연결"), _maxStage == 2 && !_guard->IsKicking());
			Check(TEXT("1타 회복 종료 전 2타 준비 시작"), _secondStart > .15F && _secondStart < .65F);
			_phase = 14;
		}
		return;
	}
	if (_phase == 14 && UpdateDirectionCases())
	{
		Finish();
	}
}

// 네 가드 방향과 두 카메라 방향에서 키보드·대각선 조이스틱의 실제 변위를 비교한다.
bool UGuardVerificationComponent::UpdateDirectionCases()
{
	if (_directionCase >= 40)
	{
		return true;
	}
	auto const now = GetWorld()->GetTimeSeconds();
	auto const facing = (_directionCase / 10) * 90.0F;
	auto const cameraYaw = ((_directionCase / 5) % 2) * 90.0F;
	auto const input = _directionCase % 5;
	TArray<FName> const keys = {TEXT("W"), TEXT("S"), TEXT("A"), TEXT("D")};
	if (_directionState == 0)
	{
		Key(TEXT("ThumbMouseButton2"), false);
		for (auto const key : keys)
		{
			Key(key, false);
		}
		_character->SetVirtualMovementInput(FVector2D::ZeroVector);
		_character->GetCharacterMovement()->StopMovementImmediately();
		_guard->CancelGuard();
		_character->SetActorRotation(FRotator(0, facing, 0));
		auto const aim = _character->GetActorLocation();
		auto const forward = FRotator(0, cameraYaw, 0).Vector();
		_camera->SetActorLocation(aim - forward * 800 + FVector(0, 0, 300));
		_camera->SetActorRotation((aim - _camera->GetActorLocation()).Rotation());
		_directionStart = now;
		_directionState = 1;
		return false;
	}
	if (_directionState == 1 && now - _directionStart > .12F)
	{
		Key(TEXT("ThumbMouseButton2"), true);
		_directionStart = now;
		_directionState = 2;
	}
	else if (_directionState == 2 && now - _directionStart > .15F)
	{
		auto const forward = FRotator(0, cameraYaw, 0).Vector();
		auto const right = FVector::CrossProduct(FVector::UpVector, forward);
		_expectedMove = input == 0 ? forward : input == 1 ? -forward : input == 2 ? -right : input == 3 ? right : (forward + right).GetSafeNormal();
		_moveOrigin = _character->GetActorLocation();
		if (input < 4)
		{
			Key(keys[input], true);
		}
		else
		{
			_character->SetVirtualMovementInput(FVector2D(1, 1));
		}
		_directionStart = now;
		_directionState = 3;
	}
	else if (_directionState == 3 && now - _directionStart > .3F)
	{
		auto const delta = _character->GetActorLocation() - _moveOrigin;
		auto const correct = _guard->IsGuarding() && delta.Size2D() > 5 && FVector::DotProduct(delta.GetSafeNormal2D(), _expectedMove) > .95F
			&& FMath::Abs(FMath::FindDeltaAngleDegrees(facing, _character->GetActorRotation().Yaw)) < .1F;
		Check(FString::Printf(TEXT("가드 방향 %.0f 카메라 %.0f 입력 %s"), facing, cameraYaw, input < 4 ? *keys[input].ToString() : TEXT("조이스틱 대각선")), correct);
		++_directionCase;
		_directionState = 0;
	}
	return false;
}

void UGuardVerificationComponent::Finish()
{
	FFileHelper::SaveStringToFile(FString::Printf(TEXT("{\"launch_seconds\":%.4f,\"extension_seconds\":%.4f,\"frames\":[%s]}"), _secondLaunchTime, _extensionSeconds, *FString::Join(_motionReports, TEXT(","))), *(FPaths::ProjectSavedDir() / TEXT("GuardVerification/motion.json")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	Key(TEXT("ThumbMouseButton2"), false);
	_character->SetVirtualMovementInput(FVector2D::ZeroVector);
	FFileHelper::SaveStringToFile(FString::Printf(TEXT("{\"passed\":%s,\"single_seconds\":%.3f,\"held_combo_seconds\":%.3f,\"tap_second_start_seconds\":%.3f,\"checks\":[%s],\"grip\":[%s]}"), _passed ? TEXT("true") : TEXT("false"), _singleDuration, _comboDuration, _secondStart, *FString::Join(_checks, TEXT(",")), *FString::Join(_gripReports, TEXT(","))), *(FPaths::ProjectSavedDir() / TEXT("GuardVerification/results.json")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	GetWorld()->GetTimerManager().ClearTimer(_timer);
	UKismetSystemLibrary::QuitGame(this, {}, EQuitPreference::Quit, false);
}

void UGuardVerificationComponent::CheckGrip(FString const& name)
{
	auto const mesh = _character->GetMesh();
	FVector base;
	FVector tip;
	auto const presentation = _combat->GetPresentation();
	if (!IsValid(presentation) || !presentation->GetBladeSegment(base, tip))
	{
		Check(name + TEXT(" 무기 표시"), false);
		return;
	}
	auto const axis = (tip - base).GetSafeNormal();
	auto const scale = mesh->GetComponentScale().GetAbsMax();
	auto const expectedRight = base - axis * (12 - WeaponGripCalibration::RightHandleHeight) * scale;
	auto const expectedLeft = expectedRight - axis * WeaponGripCalibration::HandSpacing * scale;
	auto const right = mesh->GetSocketTransform(TEXT("RightHand")).TransformPosition(WeaponGripCalibration::RightPalmLocal);
	auto const left = mesh->GetSocketTransform(TEXT("LeftHand")).TransformPosition(WeaponGripCalibration::LeftPalmLocal);
	auto const rightError = FVector::Distance(right, expectedRight) / scale;
	auto const leftError = FVector::Distance(left, expectedLeft) / scale;
	Check(name + TEXT(" 오른손 손잡이 접촉"), rightError < 1.0F);
	Check(name + TEXT(" 왼손 IK 접촉"), leftError < 1.5F);
	Check(name + TEXT(" 쥐는 손 모프"), mesh->GetMorphTarget(WeaponGripCalibration::MorphName) > .95F);
	_gripReports.Add(FString::Printf(TEXT("{\"pose\":\"%s\",\"right_error_cm\":%.3f,\"left_error_cm\":%.3f}"), *name, rightError, leftError));
}
