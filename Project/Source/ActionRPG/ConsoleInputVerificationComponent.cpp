#include "ConsoleInputVerificationComponent.h"
#include "TestLevelCharacter.h"
#include "GameplayInputPolicy.h"
#include "IdleVariationComponent.h"
#include "CharacterCombatComponent.h"
#include "CharacterDodgeComponent.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "Widgets/Input/SEditableText.h"
#include "Engine/LocalPlayer.h"

namespace
{
	void SendKey(FKey const key, bool const pressed)
	{
		auto const event = FKeyEvent(key, FModifierKeysState(), 0, false, 0, 0);
		if (pressed)
		{
			FSlateApplication::Get().ProcessKeyDownEvent(event);
		}
		else
		{
			FSlateApplication::Get().ProcessKeyUpEvent(event);
		}
	}
	void TapKey(FKey const key)
	{
		SendKey(key, true);
		SendKey(key, false);
	}
}

void UConsoleInputVerificationComponent::Initialize(ATestLevelCharacter& character)
{
	_character = &character;
	_extended = FParse::Param(FCommandLine::Get(), TEXT("VerifyEnhancedInput"));
	_start = GetWorld()->GetTimeSeconds();
	GetWorld()->GetTimerManager().SetTimer(_timer, this, &UConsoleInputVerificationComponent::Update, 0.02F, true);
}

void UConsoleInputVerificationComponent::Record(bool const passed, FString const& label)
{
	++_checks;
	_passed &= passed;
	UE_LOG(LogTemp, Display, TEXT("콘솔 입력 검사 %d %s: %s"), _checks, *label, passed ? TEXT("통과") : TEXT("실패"));
}

void UConsoleInputVerificationComponent::TypeAndHold()
{
	TObjectPtr<APlayerController> const controller = Cast<APlayerController>(_character->GetController());
	auto& console = *GetWorld()->GetGameViewport()->ViewportConsole;
	console.SetInputText(TEXT(""));
	TArray<FKey> const keys = {EKeys::W, EKeys::A, EKeys::S, EKeys::D, EKeys::Q, EKeys::E, EKeys::R, EKeys::T,
		EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six};
	FString const text = TEXT("wasdqert123456");
	for (int32 index = 0; index < keys.Num(); ++index)
	{
		SendKey(keys[index], true);
		FSlateApplication::Get().ProcessKeyCharEvent(FCharacterEvent(text[index], FModifierKeysState(), 0, false));
		SendKey(keys[index], false);
	}
	TapKey(EKeys::Left);
	TapKey(EKeys::Right);
	Record(console.TypedStr == text, TEXT("게임에 할당한 문자와 숫자를 콘솔에 입력"));
	// 뷰포트를 우회한 입력도 콘솔 소유권을 넘어 게임 액션을 만들면 안 된다.
	for (auto const key : {EKeys::W, EKeys::SpaceBar, EKeys::LeftShift, EKeys::LeftMouseButton, EKeys::R, EKeys::T, EKeys::One})
	{
		_character->InjectInputForVerification(key.GetFName(), true, 1);
	}
}

void UConsoleInputVerificationComponent::CheckBlocked()
{
	Record(FVector::Dist2D(_character->GetActorLocation(), _position) < 2, TEXT("콘솔 입력 중 이동과 위치 초기화 차단"));
	Record(!_character->GetCharacterMovement()->IsFalling(), TEXT("콘솔 입력 중 점프 차단"));
	Record(!_character->GetComponentByClass<UCharacterCombatComponent>()->IsAttacking(), TEXT("콘솔 입력 중 공격 차단"));
	Record(!_character->GetComponentByClass<UCharacterDodgeComponent>()->IsDodging(), TEXT("콘솔 입력 중 구르기 차단"));
	Record(static_cast<uint8>(_character->GetLookStyle()) == _style, TEXT("콘솔 입력 중 화면 스타일 유지"));
	Record(_character->GetComponentByClass<UIdleVariationComponent>()->GetLastIndex() == _idleIndex, TEXT("콘솔 입력 중 숫자 대기 동작 차단"));
}

void UConsoleInputVerificationComponent::Update()
{
	if (_phase >= 7)
	{
		UpdateEnhancedInput();
		return;
	}
	TObjectPtr<APlayerController> const controller = Cast<APlayerController>(_character->GetController());
	TObjectPtr<UGameViewportClient> const viewport = GetWorld()->GetGameViewport();
	if (!IsValid(controller) || !IsValid(viewport) || !IsValid(viewport->ViewportConsole))
	{
		Record(false, TEXT("플레이어와 개발 콘솔 존재"));
		Finish();
		return;
	}
	auto const time = GetWorld()->GetTimeSeconds() - _start;
	if (_phase == 0 && time > 2)
	{
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
		_character->SetActorLocation(_character->GetActorLocation() + FVector(150, 0, 0), false);
		_position = _character->GetActorLocation();
		_style = static_cast<uint8>(_character->GetLookStyle());
		_idleIndex = _character->GetComponentByClass<UIdleVariationComponent>()->GetLastIndex();
		TapKey(EKeys::Tilde);
		_phase = 1;
	}
	else if ((_phase == 1 || _phase == 3) && time > 0.25F)
	{
		Record(GameplayInput::IsConsoleOpen(*controller), TEXT("작은 콘솔과 전체 콘솔의 입력 소유권"));
		TypeAndHold();
		++_phase;
	}
	else if ((_phase == 2 || _phase == 4) && time > 0.4F)
	{
		CheckBlocked();
		TapKey(EKeys::Tilde);
		++_phase;
	}
	else if (_phase == 5 && time > 0.25F)
	{
		Record(!GameplayInput::IsConsoleOpen(*controller), TEXT("콘솔 닫기"));
		Record(!controller->IsInputKeyDown(EKeys::W) && !controller->IsInputKeyDown(EKeys::LeftMouseButton), TEXT("닫은 뒤 눌림 상태가 남지 않음"));
		SendKey(EKeys::W, true);
		_phase = 6;
	}
	else if (_phase == 6 && time > 0.4F)
	{
		Record(FVector::Dist2D(_character->GetActorLocation(), _position) > 5, TEXT("콘솔을 닫은 뒤 게임 이동 복구"));
		SendKey(EKeys::W, false);
		if (_extended)
		{
			_phase = 7;
		}
		else
		{
			Finish();
			return;
		}
	}
	else
	{
		return;
	}
	_start = GetWorld()->GetTimeSeconds();
}

void UConsoleInputVerificationComponent::UpdateEnhancedInput()
{
	TObjectPtr<APlayerController> const controller = Cast<APlayerController>(_character->GetController());
	TObjectPtr<UEnhancedInputLocalPlayerSubsystem> const subsystem = controller->GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	TObjectPtr<UInputMappingContext> const context = LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/Input/IMC_Gameplay.IMC_Gameplay"));
	TObjectPtr<UInputAction> const forward = LoadObject<UInputAction>(nullptr, TEXT("/Game/Input/IA_MoveForward.IA_MoveForward"));
	auto const time = GetWorld()->GetTimeSeconds() - _start;
	if (time < 0.35F)
	{
		return;
	}
	if (_phase == 7)
	{
		Record(subsystem->HasMappingContext(context), TEXT("실제 플레이 매핑 등록"));
		_character->GetCharacterMovement()->StopMovementImmediately();
		_position = _character->GetActorLocation();
		SendKey(EKeys::W, true);
		SendKey(EKeys::Up, true);
	}
	else if (_phase == 8)
	{
		auto const speed = _character->GetVelocity().Size2D();
		Record(speed > 50 && speed <= _character->GetCharacterMovement()->MaxWalkSpeed + 1, TEXT("같은 방향 키 동시 입력의 이동 속도 유지"));
		SendKey(EKeys::S, true);
	}
	else if (_phase == 9)
	{
		Record(_character->GetVelocity().Size2D() < 5, TEXT("W와 방향키를 함께 눌러도 반대 방향 상쇄"));
		SendKey(EKeys::W, false);
		SendKey(EKeys::Up, false);
		SendKey(EKeys::S, false);
		_position = _character->GetActorLocation();
		SendKey(EKeys::Left, true);
	}
	else if (_phase == 10)
	{
		Record(FVector::Dist2D(_position, _character->GetActorLocation()) > 5, TEXT("방향키 액션으로 이동"));
		SendKey(EKeys::Left, false);
		SendKey(EKeys::RightMouseButton, true);
		_cameraPitch = _character->GetCameraPitchForVerification();
	}
	else if (_phase == 11)
	{
		_character->InjectInputForVerification(TEXT("MouseY"), true, 2);
	}
	else if (_phase == 12)
	{
		auto const pitchLocked = _character->GetCameraSetting(TEXT("DragPitchLock")) > .5F;
		auto const pitchChanged = !FMath::IsNearlyEqual(_cameraPitch, _character->GetCameraPitchForVerification(), .01F);
		Record(pitchLocked ? !pitchChanged : pitchChanged, TEXT("우클릭 마우스 축 입력이 현재 상하 잠금 설정을 준수"));
		SendKey(EKeys::RightMouseButton, false);
		_character->GetCharacterMovement()->StopMovementImmediately();
		_position = _character->GetActorLocation();
		// 쿠킹 에셋의 실행 중 사본만 수정하여 키 변경이 실제 경로에 반영되는지 검사한다.
		context->UnmapKey(forward, EKeys::W);
		context->MapKey(forward, EKeys::I);
		FModifyContextOptions options;
		options.bForceImmediately = true;
		subsystem->RequestRebuildControlMappings(options);
		SendKey(EKeys::I, true);
	}
	else if (_phase == 13)
	{
		Record(FVector::Dist2D(_position, _character->GetActorLocation()) > 5, TEXT("매핑 에셋의 키 변경이 Slate와 액션 이동에 반영"));
		SendKey(EKeys::I, false);
		context->UnmapKey(forward, EKeys::I);
		context->MapKey(forward, EKeys::W);
		FModifyContextOptions options;
		options.bForceImmediately = true;
		subsystem->RequestRebuildControlMappings(options);
		_editor = SNew(SEditableText);
		GetWorld()->GetGameViewport()->AddViewportWidgetContent(_editor.ToSharedRef(), 1000);
		FSlateApplication::Get().SetKeyboardFocus(_editor, EFocusCause::SetDirectly);
	}
	else if (_phase == 14)
	{
		Record(GameplayInput::IsEditingText() && !subsystem->HasMappingContext(context), TEXT("텍스트 편집 중 게임 매핑 중단"));
		_position = _character->GetActorLocation();
		_style = static_cast<uint8>(_character->GetLookStyle());
		_idleIndex = _character->GetComponentByClass<UIdleVariationComponent>()->GetLastIndex();
		FString const text = TEXT("wasdqert123456");
		TArray<FKey> const keys = {EKeys::W,EKeys::A,EKeys::S,EKeys::D,EKeys::Q,EKeys::E,EKeys::R,EKeys::T,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
		for (int32 index = 0; index < keys.Num(); ++index)
		{
			SendKey(keys[index], true);
			FSlateApplication::Get().ProcessKeyCharEvent(FCharacterEvent(text[index], FModifierKeysState(), 0, false));
			SendKey(keys[index], false);
		}
		Record(_editor->GetText().ToString() == text, TEXT("일반 텍스트 입력란에 게임 문자와 숫자 입력"));
	}
	else if (_phase == 15)
	{
		CheckBlocked();
		GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(_editor.ToSharedRef());
		_editor.Reset();
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
	}
	else if (_phase == 16)
	{
		Record(subsystem->HasMappingContext(context), TEXT("텍스트 편집 종료 후 매핑 복구"));
		_position = _character->GetActorLocation();
		SendKey(EKeys::W, true);
	}
	else if (_phase == 17)
	{
		Record(FVector::Dist2D(_position, _character->GetActorLocation()) > 5, TEXT("텍스트 편집 종료 후 이동 복구"));
		controller->FlushPressedKeys();
	}
	else if (_phase == 18)
	{
		Record(_character->GetVelocity().Size2D() < 5, TEXT("포커스 상실의 키 초기화 후 액션 유지 해제"));
		SendKey(EKeys::W, false);
		Finish();
		return;
	}
	++_phase;
	_start = GetWorld()->GetTimeSeconds();
}

void UConsoleInputVerificationComponent::Finish()
{
	GetWorld()->GetTimerManager().ClearTimer(_timer);
	auto const report = FString::Printf(TEXT("{\"passed\":%s,\"checks\":%d}"), _passed ? TEXT("true") : TEXT("false"), _checks);
	FFileHelper::SaveStringToFile(report, *(FPaths::ProjectSavedDir() / (_extended ? TEXT("EnhancedInputVerification.json") : TEXT("ConsoleInputVerification.json"))));
	UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(), TEXT("quit"));
}
