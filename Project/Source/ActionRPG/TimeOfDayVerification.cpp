#include "TimeOfDaySettingsWidget.h"
#include "TimeOfDayController.h"
#include "TimeOfDayProfile.h"
#include "WorldTimeSubsystem.h"
#include "TestLevelHUDWidget.h"
#include "TestLevelCharacter.h"
#include "AmbientNpcActor.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/SpinBox.h"
#include "Components/CheckBox.h"
#include "Components/LightComponent.h"
#include "Components/MeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/GameViewportClient.h"
#include "Engine/PostProcessVolume.h"
#include "EngineUtils.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

bool UTimeOfDaySettingsWidget::Verify()
{
#if !UE_BUILD_SHIPPING
	if (!IsValid(_controller) || _controller->GetSettings().IsEmpty())
	{
		return false;
	}
	auto const directory = FPaths::ProjectSavedDir() / TEXT("TODVerification");
	IFileManager::Get().MakeDirectory(*directory, true);
	TArray<TSharedPtr<FJsonValue>> results;
	bool passed = true;
	auto const record = [&](bool const success, FString const& label)
	{
		passed &= success;
		auto const entry = MakeShared<FJsonObject>();
		entry->SetStringField(TEXT("label"), label);
		entry->SetBoolField(TEXT("passed"), success);
		results.Add(MakeShared<FJsonValueObject>(entry));
		UE_LOG(LogTemp, Display, TEXT("TOD 검사 %s: %s"), *label, success ? TEXT("통과") : TEXT("실패"));
	};
	for (int32 const fps : {30, 60, 120})
	{
		TObjectPtr<UWorldTimeSubsystem> const simulation = NewObject<UWorldTimeSubsystem>(GetGameInstance());
		simulation->InitializeClock(23.5, 1, 1);
		for (int32 frame = 0; frame < fps * 125; ++frame)
		{
			simulation->Advance(1.0 / fps);
		}
		record(FMath::IsNearlyEqual(simulation->GetAbsoluteHours(), 73.5, 0.00001) && simulation->GetDay() == 4, FString::Printf(TEXT("%d FPS 두 바퀴 이상 순환과 날짜"), fps));
		simulation->SetPaused(true);
		auto const paused = simulation->GetAbsoluteHours();
		simulation->Advance(20);
		record(simulation->GetAbsoluteHours() == paused, TEXT("시간 정지"));
		simulation->Configure(2, 3);
		record(simulation->GetAbsoluteHours() == paused, TEXT("정지 중 배율 변경 연속성"));
		simulation->SetPaused(false);
		simulation->Advance(10);
		record(FMath::IsNearlyEqual(simulation->GetAbsoluteHours(), paused + 6, 0.00001), TEXT("정지 해제 후 배율 적용"));
		simulation->SetHour(25);
		record(FMath::IsNearlyEqual(simulation->GetHour(), 1.0), TEXT("시각 입력 24시 순환"));
	}
	TObjectPtr<UWorldTimeSubsystem> const eventClock = NewObject<UWorldTimeSubsystem>(GetGameInstance());
	eventClock->InitializeClock(19.9, 1, 1);
	int32 events = 0;
	eventClock->_nightChanged.AddLambda([&events](bool const night) { ++events; });
	eventClock->Advance(1);
	record(events == 1 && eventClock->IsNight(), TEXT("야간 진입 이벤트 한 번"));
	eventClock->SetHour(3.9);
	record(events == 1, TEXT("미리보기 시각 이동은 규칙 이벤트 억제"));
	eventClock->Advance(1);
	record(events == 2 && !eventClock->IsNight(), TEXT("주간 진입 이벤트 한 번"));
	TObjectPtr<UTimeOfDayProfile> const profile = NewObject<UTimeOfDayProfile>();
	auto const defaults = _controller->GetDefaults();
	record(profile->EvaluateDaylight(0, defaults) == profile->EvaluateDaylight(24, defaults), TEXT("자정 커브 양 끝 연속"));
	record(profile->EvaluateDaylight(14, defaults) > 0.99F && profile->EvaluateDaylight(21, defaults) == 0, TEXT("낮과 밤 밝기 커브"));
	bool bounded = true;
	for (int32 minute = 0; minute <= 1440; ++minute)
	{
		auto const value = profile->EvaluateDaylight(minute / 60.0, defaults);
		bounded &= FMath::IsFinite(value) && value >= 0 && value <= 1;
	}
	record(bounded, TEXT("하루 전체 커브 유효 범위"));
	auto const dawnWeights = profile->EvaluatePhases(5.5, defaults);
	auto const sunriseWeights = profile->EvaluatePhases(6.5, defaults);
	auto const duskWeights = profile->EvaluatePhases(17.5, defaults);
	auto const sunsetWeights = profile->EvaluatePhases(18.5, defaults);
	record(dawnWeights._dawn > 0.65F && sunriseWeights._dawn > 0.95F, TEXT("일출 전후에 새벽 색 구간 유지"));
	record(duskWeights._dusk > 0.95F && sunsetWeights._dusk > 0.65F, TEXT("일몰 전후에 붉은 노을 구간 유지"));
	record(profile->EvaluatePhases(14, defaults)._day == 1 && profile->EvaluatePhases(21, defaults)._night == 1, TEXT("한낮과 밤의 기존 표현 유지"));
	for (auto const& schedule : {FVector2D(6, 18), FVector2D(1, 23), FVector2D(10, 14)})
	{
		auto values = defaults;
		values[TEXT("Sunrise")] = schedule.X;
		values[TEXT("Sunset")] = schedule.Y;
		auto previous = profile->EvaluatePhases(0, values);
		bool valid = true;
		for (int32 minute = 1; minute <= 1440; ++minute)
		{
			auto const current = profile->EvaluatePhases(minute / 60.0, values);
			auto const sum = current._day + current._dawn + current._dusk + current._night;
			valid &= FMath::IsFinite(sum) && FMath::IsNearlyEqual(sum, 1.0F, 0.00001F)
				&& FMath::Min(FMath::Min(current._day, current._dawn), FMath::Min(current._dusk, current._night)) >= 0
				&& FMath::Abs(current._day - previous._day) < 0.06F
				&& FMath::Abs(current._dawn - previous._dawn) < 0.06F
				&& FMath::Abs(current._dusk - previous._dusk) < 0.06F
				&& FMath::Abs(current._night - previous._night) < 0.06F;
			previous = current;
		}
		record(valid, FString::Printf(TEXT("일출 %.0f·일몰 %.0f의 하루 전체 전환 연속성·정규화"), schedule.X, schedule.Y));
		auto const start = profile->EvaluatePhases(0, values);
		record(FMath::IsNearlyEqual(previous._dawn, start._dawn) && FMath::IsNearlyEqual(previous._dusk, start._dusk), TEXT("자정을 지나는 새벽·노을 구간 연결"));
	}
	auto const initial = _controller->GetSettings();
	auto const initialHour = _controller->GetClock()->GetHour();
	auto const initialPaused = _controller->GetClock()->IsPaused();
	record(!initialPaused && !_lock->IsChecked() && initialHour > initial[TEXT("StartHour")],
		FString::Printf(TEXT("패키지 시작 후 TOD 재생: 정지=%d 고정=%d 현재=%.6f 시작=%.6f 틱=%d"),
			initialPaused, _lock->IsChecked(), initialHour, initial[TEXT("StartHour")], _controller->IsActorTickEnabled()));
	_candidate = initial;
	_defaultSelected = false;
	FString error;
	auto invalid = initial;
	invalid[TEXT("DayMinutes")] = 0;
	record(!_controller->ApplySettings(invalid, error) && _controller->GetSettings().OrderIndependentCompareEqual(initial), TEXT("범위 오류는 전체 원상 유지"));
	Edit(TEXT("MoonIntensity"), 0.4F);
	Execute(TEXT("Default"));
	record(_defaultSelected && _controller->GetSettings()[TEXT("MoonIntensity")] == defaults[TEXT("MoonIntensity")], TEXT("A 선택 기본값 적용"));
	Execute(TEXT("Candidate"));
	record(!_defaultSelected && _controller->GetSettings()[TEXT("MoonIntensity")] == 0.4F, TEXT("B 조정값 보관·재적용"));
	Execute(TEXT("Default"));
	CastChecked<USpinBox>(WidgetTree->FindWidget(TEXT("SkyNightScaleNumber")))->OnValueChanged.Broadcast(0.25F);
	record(!_defaultSelected && _controller->GetSettings()[TEXT("MoonIntensity")] == defaults[TEXT("MoonIntensity")]
		&& _controller->GetSettings()[TEXT("SkyNightScale")] == 0.25F, TEXT("A에서 편집하면 A 기준 B 자동 전환"));
	auto const path = directory / TEXT("야간 후보.json");
	record(ExportPreset(path, error), TEXT("한글 경로 JSON 내보내기"));
	Execute(TEXT("Reset"));
	record(!_defaultSelected && _controller->GetSettings().OrderIndependentCompareEqual(defaults), TEXT("초기화는 B만 기본값으로 변경"));
	Execute(TEXT("Undo"));
	record(_controller->GetSettings()[TEXT("SkyNightScale")] == 0.25F, TEXT("초기화 되돌리기"));
	Execute(TEXT("Default"));
	record(ImportPreset(path, error) && !_defaultSelected && _controller->GetSettings()[TEXT("SkyNightScale")] == 0.25F, TEXT("A에서 불러오면 B로 적용"));
	Execute(TEXT("Undo"));
	record(_defaultSelected, TEXT("불러오기 이전 선택 복구"));
	auto const prior = _controller->GetSettings();
	FFileHelper::SaveStringToFile(TEXT("{잘못된 파일}"), *path);
	record(!ImportPreset(path, error) && _defaultSelected && prior.OrderIndependentCompareEqual(_controller->GetSettings()), TEXT("손상 파일은 선택·설정 유지"));
	record(!ImportPreset(directory / TEXT("없음.json"), error), TEXT("없는 파일 거부"));
	Execute(TEXT("Candidate"));
	Execute(TEXT("Default"));
	record(!_controller->GetClock()->IsPaused(), TEXT("기본 A/B 전환은 TOD 재생 유지"));
	_lock->SetIsChecked(true);
	_lock->OnCheckStateChanged.Broadcast(true);
	auto const stableHour = _controller->GetClock()->GetHour();
	Execute(TEXT("Candidate"));
	Execute(TEXT("Default"));
	record(_controller->GetClock()->GetHour() == stableHour && _controller->GetClock()->IsPaused(), TEXT("A/B 같은 시각 고정"));
	Execute(TEXT("Night"));
	record(_controller->GetClock()->GetHour() == 21 && _controller->GetDaylight() == 0 && _controller->GetLampWeight() == 1, TEXT("밤 빠른 보기와 생활 조명"));
	Execute(TEXT("Noon"));
	record(_controller->GetClock()->GetHour() == 14 && _controller->GetDaylight() > 0.99F && _controller->GetLampWeight() == 0, TEXT("낮 빠른 보기와 생활 조명"));
	Execute(TEXT("Play"));
	record(!_controller->GetClock()->IsPaused() && !_lock->IsChecked(), TEXT("시간 재생 시 시각 고정 해제"));
	passed &= VerifyColors();
	_controller->ApplySettings(initial, error);
	_controller->GetClock()->SetHour(initialHour);
	_controller->GetClock()->SetPaused(initialPaused);
	_candidate = initial;
	_defaultSelected = false;
	_undo.Reset();
	Refresh();
	auto const report = MakeShared<FJsonObject>();
	report->SetBoolField(TEXT("passed"), passed);
	report->SetNumberField(TEXT("checks"), results.Num());
	report->SetArrayField(TEXT("results"), results);
	FString json;
	FJsonSerializer::Serialize(report, TJsonWriterFactory<>::Create(&json));
	FFileHelper::SaveStringToFile(json, *(directory / TEXT("results.json")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	return passed;
#else
	return false;
#endif
}

void UTestLevelHUDWidget::VerifyTOD(float const deltaSeconds)
{
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyNightFixtures")))
	{
		VerifyNightFixtures(deltaSeconds);
		return;
	}
	_todCheckElapsed += deltaSeconds;
	if (_todCheckElapsed < (_todCheckStep == 0 ? 6.0F : 3.0F))
	{
		return;
	}
	_todCheckElapsed = 0;
	if (!IsValid(_todSettings))
	{
		UE_LOG(LogTemp, Error, TEXT("TOD 검증 패널이 생성되지 않았습니다."));
		FPlatformMisc::RequestExit(false);
		return;
	}
	if (_todCheckStep == 0)
	{
		_todCheckPassed = _todSettings->Verify();
		ToggleTODSettings();
		_todSettings->Execute(TEXT("Night"));
	}
	else if (_todCheckStep == 1)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("TODVerification/PanelNight.png"), true, false);
	}
	else if (_todCheckStep == 2)
	{
		_todSettings->Execute(TEXT("LightTab"));
	}
	else if (_todCheckStep == 3)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("TODVerification/PanelLighting.png"), true, false);
	}
	else if (_todCheckStep >= 4 && _todCheckStep < 52)
	{
		auto const index = (_todCheckStep - 4) / 2;
		TObjectPtr<ATestLevelCharacter> const character = Cast<ATestLevelCharacter>(GetOwningPlayerPawn());
		constexpr double hours[] = {0, 5.5, 8, 14, 17.5, 21};
		if ((_todCheckStep - 4) % 2 == 0)
		{
			if (_todCheckStep == 4)
			{
				ToggleTODSettings();
			}
			while (static_cast<int32>(character->GetLookStyle()) != index / 6)
			{
				character->ToggleStylizedLook();
			}
			_todSettings->Edit(TEXT("PreviewHour"), hours[index % 6]);
		}
		else
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("TODVerification/Style%d_Time%d.png"), index / 6, index % 6), true, false);
		}
	}
	else
	{
		if (_todCheckStep == 52)
		{
			TObjectPtr<AAmbientNpcActor> target;
			for (TActorIterator<AAmbientNpcActor> npc(GetWorld()); npc; ++npc)
			{
				if (npc->ActorHasTag(TEXT("Innkeeper")) && (!IsValid(target) || npc->GetActorLocation().Y < target->GetActorLocation().Y))
				{
					target = *npc;
				}
			}
			if (IsValid(target))
			{
				auto const scale = target->GetActorScale3D().Z;
				auto const center = target->GetActorLocation() + FVector(0, 0, 105 * scale);
				auto const location = center + target->GetActorRightVector() * (400 * scale) + target->GetActorForwardVector() * (70 * scale) + FVector(0, 0, 25 * scale);
				TObjectPtr<ACameraActor> const camera = GetWorld()->SpawnActor<ACameraActor>(location, (center - location).Rotation());
				camera->GetCameraComponent()->SetFieldOfView(45);
				camera->GetCameraComponent()->bConstrainAspectRatio = false;
				GetOwningPlayer()->SetViewTarget(camera);
				GetOwningPlayerPawn()->SetActorHiddenInGame(true);
				SetRenderOpacity(0);
				_todSettings->Execute(TEXT("Noon"));
				TObjectPtr<ATestLevelCharacter> const character = Cast<ATestLevelCharacter>(GetOwningPlayerPawn());
				while (character->GetLookStyle() != ETestLevelLookStyle::Original)
				{
					character->ToggleStylizedLook();
				}
			}
			else
			{
				_todCheckPassed = false;
			}
		}
		else if (_todCheckStep == 53 || _todCheckStep == 55)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / (_todCheckStep == 53 ? TEXT("TODVerification/InnkeeperDay.png") : TEXT("TODVerification/InnkeeperNight.png")), true, false);
		}
		else if (_todCheckStep == 54)
		{
			_todSettings->Execute(TEXT("Night"));
		}
		else if (_todCheckStep >= 56 && _todCheckStep < 64)
		{
			auto const index = (_todCheckStep - 56) / 2;
			constexpr float hours[] = {5.5F, 6.5F, 17.5F, 18.5F};
			if ((_todCheckStep - 56) % 2 == 0)
			{
				_todSettings->Edit(TEXT("PreviewHour"), hours[index]);
			}
			else
			{
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("TODVerification/Twilight%d.png"), index), true, false);
			}
		}
		else
		{
			FFileHelper::SaveStringToFile(_todCheckPassed ? TEXT("{\"passed\":true,\"captures\":32}") : TEXT("{\"passed\":false}"), *(FPaths::ProjectSavedDir() / TEXT("TODVerification/runtime.json")));
			FPlatformMisc::RequestExit(false);
		}
	}
	++_todCheckStep;
#endif
}

void UTestLevelHUDWidget::VerifyNightFixtures(float const deltaSeconds)
{
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyBrazierIsolation")))
	{
		auto const final = FParse::Param(FCommandLine::Get(), TEXT("VerifyBrazierFinal"));
		auto const steps = final ? 25 : 13;
		auto const phase = _todCheckStep / steps;
		auto const frame = _todCheckStep % steps;
		_todCheckElapsed += deltaSeconds;
		if (_todCheckElapsed < (_todCheckStep == 0 ? 8.0F : frame == 1 ? 3.0F : final ? 0.1F : 0.05F))
		{
			return;
		}
		_todCheckElapsed = 0;
		auto const directory = FPaths::ProjectSavedDir() / (final ? TEXT("BrazierFinal") : TEXT("BrazierIsolation"));
		IFileManager::Get().MakeDirectory(*directory, true);
		if (phase >= (final ? 8 : 16))
		{
			FFileHelper::SaveStringToFile(_todCheckPassed ? TEXT("{\"passed\":true,\"captures\":192}") : TEXT("{\"passed\":false}"), *(directory / TEXT("runtime.json")));
			FPlatformMisc::RequestExit(false);
			return;
		}
		if (frame == 0)
		{
			TArray<TObjectPtr<AActor>> targets;
			for (TActorIterator<ATimeOfDayController> controller(GetWorld()); controller; ++controller)
			{
				controller->GetClock()->SetPaused(true);
				controller->GetClock()->SetHour(21);
				controller->ApplyEnvironment();
				for (auto const& actor : controller->_nightLights)
				{
					if (actor.IsValid() && actor.Get()->ActorHasTag(TEXT("Brazier")))
					{
						targets.Add(actor.Get());
						TArray<TObjectPtr<ULightComponent>> components;
						actor.Get()->GetComponents(components);
						for (auto const& light : components)
						{
							light->SetVisibility(final || (phase % 8 != 2 && phase % 8 != 4));
							light->SetIndirectLightingIntensity(!final && phase % 8 == 5 ? 0 : 1);
							light->SetSpecularScale(!final && phase % 8 == 5 ? 0 : 1);
						}
					}
				}
				for (auto const& mesh : controller->_nightWindows)
				{
					TObjectPtr<UStaticMeshComponent> const component = Cast<UStaticMeshComponent>(mesh.Get());
					if (IsValid(component) && component->GetStaticMesh()->GetName().StartsWith(TEXT("brazier")))
					{
						TObjectPtr<UMaterialInstanceDynamic> const material = Cast<UMaterialInstanceDynamic>(component->GetMaterial(0));
						material->SetScalarParameterValue(TEXT("FixtureStrength"), !final && phase % 8 >= 3 && phase % 8 <= 5 ? 0 : 0.7F);
						component->SetForceDisableNanite(!final && phase % 8 == 6);
						if (final)
						{
							_todCheckPassed &= component->GetOwner()->ActorHasTag(TEXT("TODBrazier")) && !component->IsSimulatingPhysics();
						}
					}
				}
			}
			for (TActorIterator<AActor> actor(GetWorld()); actor; ++actor)
			{
				if (actor->ActorHasTag(TEXT("TODFixtureStencil")))
				{
					TObjectPtr<UStaticMeshComponent> const component = actor->FindComponentByClass<UStaticMeshComponent>();
					if (IsValid(component) && component->GetStaticMesh()->GetName().StartsWith(TEXT("brazier")))
					{
						component->SetVisibility(final || phase % 8 == 0 || phase % 8 == 2);
					}
				}
				TObjectPtr<APostProcessVolume> const volume = Cast<APostProcessVolume>(*actor);
				if (IsValid(volume))
				{
					volume->bEnabled = final || phase % 8 != 7;
				}
			}
			targets.Sort([](AActor const& first, AActor const& second) { return first.GetActorLocation().Y < second.GetActorLocation().Y; });
			check(targets.Num() == 2);
			TObjectPtr<ATestLevelCharacter> const character = Cast<ATestLevelCharacter>(GetOwningPlayerPawn());
			while (final && static_cast<int32>(character->GetLookStyle()) != phase % 4)
			{
				character->ToggleStylizedLook();
			}
			auto const center = targets[phase / (final ? 4 : 8)]->GetActorLocation() - FVector(0, 0, 40);
			auto const location = center + FVector(410, 410, 470);
			TObjectPtr<ACameraActor> const camera = GetWorld()->SpawnActor<ACameraActor>(location, (center-location).Rotation());
			camera->GetCameraComponent()->SetFieldOfView(55);
			camera->GetCameraComponent()->bConstrainAspectRatio = false;
			GetOwningPlayer()->SetViewTarget(camera);
			GetOwningPlayerPawn()->SetActorHiddenInGame(true);
			SetRenderOpacity(0);
		}
		else
		{
			FScreenshotRequest::RequestScreenshot(directory / FString::Printf(TEXT("Brazier%d_Mode%d_%02d.png"), phase / (final ? 4 : 8), phase % (final ? 4 : 8), frame - 1), false, false);
		}
		++_todCheckStep;
		return;
	}
	_todCheckElapsed += deltaSeconds;
	if (_todCheckElapsed < (_todCheckStep == 0 ? 8.0F : _todCheckStep > 61 ? 0.2F : 3.0F))
	{
		return;
	}
	_todCheckElapsed = 0;
	TObjectPtr<ATimeOfDayController> controller;
	for (TActorIterator<ATimeOfDayController> actor(GetWorld()); actor; ++actor)
	{
		controller = *actor;
		break;
	}
	if (!IsValid(controller))
	{
		FPlatformMisc::RequestExit(false);
		return;
	}
	auto const directory = FPaths::ProjectSavedDir() / TEXT("NightFixtureVerification");
	IFileManager::Get().MakeDirectory(*directory, true);
	TArray<FName> const keys = {TEXT("StreetLamp"), TEXT("GuardLamp"), TEXT("TavernLamp"), TEXT("Brazier")};
	if (_todCheckStep < 24)
	{
		auto const index = _todCheckStep / 6;
		auto const phase = (_todCheckStep % 6) / 2;
		if (_todCheckStep % 2 == 0)
		{
			TObjectPtr<AActor> target;
			for (TActorIterator<AActor> actor(GetWorld()); actor; ++actor)
			{
				if (actor->ActorHasTag(TEXT("TODFixture")) && actor->ActorHasTag(keys[index])
					&& (!IsValid(target) || actor->GetActorLocation().Y < target->GetActorLocation().Y))
				{
					target = *actor;
				}
			}
			if (IsValid(target))
			{
				auto const center = target->GetActorLocation();
				// 원본 메시의 정면을 기준으로 광원과 주변 표면을 함께 촬영한다.
				FVector direction(0, 1, 0.25);
				if (index == 2)
				{
					direction = FVector(-1, 0, 0.25);
				}
				else if (index == 3)
				{
					direction = FVector(1, 1, 0.85);
				}
				auto const rotation = target->GetActorRotation();
				auto const distance = index == 2 ? 550.0 : 380.0;
				auto const location = center + rotation.RotateVector(direction.GetSafeNormal()) * distance;
				TObjectPtr<ACameraActor> const camera = GetWorld()->SpawnActor<ACameraActor>(location, (center - location).Rotation());
				camera->GetCameraComponent()->SetFieldOfView(55);
				camera->GetCameraComponent()->bConstrainAspectRatio = false;
				GetOwningPlayer()->SetViewTarget(camera);
			}
			else
			{
				_todCheckPassed = false;
			}
			GetOwningPlayerPawn()->SetActorHiddenInGame(true);
			SetRenderOpacity(0);
			TObjectPtr<ATestLevelCharacter> const character = Cast<ATestLevelCharacter>(GetOwningPlayerPawn());
			while (character->GetLookStyle() != ETestLevelLookStyle::Original)
			{
				character->ToggleStylizedLook();
			}
			controller->GetClock()->SetPaused(true);
			controller->GetClock()->SetHour(phase == 0 ? 14 : 21);
			auto settings = controller->GetDefaults();
			settings[TEXT("LampScale")] = phase == 2 ? 0 : 1;
			FString error;
			_todCheckPassed &= controller->ApplySettings(settings, error);
		}
		else
		{
			auto const enabled = phase == 1;
			int32 lights = 0;
			for (auto const& actor : controller->_nightLights)
			{
				TArray<TObjectPtr<ULightComponent>> components;
				if (!actor.IsValid())
				{
					_todCheckPassed = false;
					continue;
				}
				actor.Get()->GetComponents(components);
				for (auto const& light : components)
				{
					_todCheckPassed &= enabled ? light->Intensity > 0 : FMath::IsNearlyZero(light->Intensity);
					++lights;
				}
			}
			int32 materials = 0;
			for (auto const& mesh : controller->_nightWindows)
			{
				TObjectPtr<UMaterialInstanceDynamic> const material = mesh.IsValid() ? Cast<UMaterialInstanceDynamic>(mesh.Get()->GetMaterial(0)) : nullptr;
				if (IsValid(material))
				{
					auto const weight = material->K2_GetScalarParameterValue(TEXT("TODNightWeight"));
					_todCheckPassed &= FMath::IsNearlyEqual(weight, enabled ? 1.0F : 0.0F);
					++materials;
				}
			}
			_todCheckPassed &= lights == 9 && materials == 8;
			_todCheckPassed &= controller->_houseWindows.Num() == 1;
			for (auto const& mesh : controller->_houseWindows)
			{
				TObjectPtr<UMaterialInstanceDynamic> const material = mesh.IsValid() ? Cast<UMaterialInstanceDynamic>(mesh.Get()->GetMaterial(0)) : nullptr;
				_todCheckPassed &= IsValid(material) && FMath::IsNearlyEqual(material->K2_GetScalarParameterValue(TEXT("TODNightWeight")), enabled ? 1.0F : 0.0F);
			}
			FScreenshotRequest::RequestScreenshot(directory / FString::Printf(TEXT("%s_%s.png"), *keys[index].ToString(), phase == 0 ? TEXT("Day") : phase == 1 ? TEXT("Night") : TEXT("Off")), false, false);
		}
	}
	else if (_todCheckStep < 48)
	{
		auto const index = (_todCheckStep - 24) / 8;
		auto const angle = ((_todCheckStep - 24) % 8) / 2;
		if (_todCheckStep % 2 == 0)
		{
			controller->GetClock()->SetHour(21);
			FString error;
			controller->ApplySettings(controller->GetDefaults(), error);
			for (auto const& actor : controller->_nightLights)
			{
				if (actor.IsValid() && actor.Get()->ActorHasTag(keys[index]))
				{
					auto const center = actor.Get()->GetActorLocation();
					auto const direction = FRotator(0, angle * 90 + 45, 0).RotateVector(FVector(1, 0, 0.18));
					auto const location = center + actor.Get()->GetActorRotation().RotateVector(direction) * 320;
					TObjectPtr<ACameraActor> const camera = GetWorld()->SpawnActor<ACameraActor>(location, (center-location).Rotation());
					camera->GetCameraComponent()->SetFieldOfView(55);
					camera->GetCameraComponent()->bConstrainAspectRatio = false;
					GetOwningPlayer()->SetViewTarget(camera);
					break;
				}
			}
		}
		else
		{
			FScreenshotRequest::RequestScreenshot(directory / FString::Printf(TEXT("%s_Face%d.png"), *keys[index].ToString(), angle), false, false);
		}
	}
	else if (_todCheckStep < 60)
	{
		auto const view = (_todCheckStep - 48) / 2;
		if (_todCheckStep % 2 == 0)
		{
			constexpr float hours[] = {21, 21, 21, 21, 0.75F, 2};
			controller->GetClock()->SetHour(hours[view]);
			controller->ApplyEnvironment();
			_todCheckPassed &= FMath::IsNearlyEqual(controller->GetWindowWeight(), view < 4 ? 1.0F : view == 4 ? 0.5F : 0.0F);
			for (TActorIterator<AActor> actor(GetWorld()); actor; ++actor)
			{
				if (actor->ActorHasTag(TEXT("TODHouseWindows")))
				{
					FVector center;
					FVector extent;
					actor->GetActorBounds(false, center, extent);
					auto const direction = FRotator(0, view < 4 ? view * 90 : 0, 0).RotateVector(FVector(0, 1, 0.1));
					auto const location = center + actor->GetActorRotation().RotateVector(direction) * (extent.GetMax() * 2.5);
					TObjectPtr<ACameraActor> const camera = GetWorld()->SpawnActor<ACameraActor>(location, (center-location).Rotation());
					camera->GetCameraComponent()->SetFieldOfView(65);
					camera->GetCameraComponent()->bConstrainAspectRatio = false;
					GetOwningPlayer()->SetViewTarget(camera);
					break;
				}
			}
		}
		else
		{
			FScreenshotRequest::RequestScreenshot(directory / FString::Printf(TEXT("Windows_View%d.png"), view), false, false);
		}
	}
	else if (_todCheckStep <= 80)
	{
		if (_todCheckStep == 60)
		{
			controller->GetClock()->SetHour(21);
			controller->ApplyEnvironment();
			for (auto const& actor : controller->_nightLights)
			{
				if (actor.IsValid() && actor.Get()->ActorHasTag(TEXT("Brazier")))
				{
					auto const center = actor.Get()->GetActorLocation();
					auto const location = center + FVector(260,260,230);
					TObjectPtr<ACameraActor> const camera = GetWorld()->SpawnActor<ACameraActor>(location, (center-location).Rotation());
					camera->GetCameraComponent()->SetFieldOfView(55);
					camera->GetCameraComponent()->bConstrainAspectRatio = false;
					GetOwningPlayer()->SetViewTarget(camera);
					break;
				}
			}
		}
		else
		{
			FScreenshotRequest::RequestScreenshot(directory / FString::Printf(TEXT("Brazier_Static%02d.png"), _todCheckStep - 61), false, false);
		}
	}
	else
	{
		FFileHelper::SaveStringToFile(_todCheckPassed ? TEXT("{\"passed\":true,\"captures\":50,\"lights\":9,\"emissive_meshes\":8,\"houses\":1,\"window_panes\":14}") : TEXT("{\"passed\":false}"), *(directory / TEXT("runtime.json")));
		FPlatformMisc::RequestExit(false);
	}
	++_todCheckStep;
#endif
}
