#include "CameraSettingsWidget.h"
#include "TestLevelCharacter.h"
#include "CameraSettingsPreset.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/SpinBox.h"
#include "Components/Slider.h"
#include "Components/BoxComponent.h"
#include "Camera/CameraComponent.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonReader.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

bool UCameraSettingsWidget::VerifyReview()
{
#if !UE_BUILD_SHIPPING
	auto const character = GetCharacter();
	if (!IsValid(character))
	{
		return false;
	}
	auto const initial = character->CaptureCameraSettings();
	auto const candidate = _candidate;
	auto const undoCandidate = _undoCandidate;
	auto const hasUndo = _hasUndo;
	auto const viewingDefaults = _viewingDefaults;
	auto const undoViewDefaults = _undoViewDefaults;
	auto const initialLocation = character->GetActorLocation();
	auto const defaults = character->GetCameraDefaults();
	auto const directory = FPaths::ProjectSavedDir() / TEXT("CameraPresets/ReviewVerification");
	IFileManager::Get().MakeDirectory(*directory, true);
	auto const path = directory / TEXT("비교 설정.json");
	int32 checks = 0;
	bool passed = true;
	TArray<TSharedPtr<FJsonValue>> results;
	auto const record = [&](bool const success, FString const& label)
	{
		++checks;
		passed &= success;
		auto const entry = MakeShared<FJsonObject>();
		entry->SetStringField(TEXT("label"), label);
		entry->SetBoolField(TEXT("passed"), success);
		results.Add(MakeShared<FJsonValueObject>(entry));
		UE_LOG(LogTemp, Display, TEXT("카메라 비교 검사 %d %s: %s"), checks, *label, success ? TEXT("통과") : TEXT("실패"));
	};
	auto const click = [&](FName const name)
	{
		TObjectPtr<UButton> const button = CastChecked<UButton>(WidgetTree->FindWidget(name));
		button->OnClicked.Broadcast();
	};
	FString error;
	character->ResetCameraSettings();
	_viewingDefaults = false;
	TObjectPtr<UComboBoxString> const autoChoice = CastChecked<UComboBoxString>(WidgetTree->FindWidget(TEXT("AutoAngleChoice")));
	record(autoChoice->GetOptionCount() == 2, TEXT("패키지 실행 시 선택 목록 복구"));
	record(autoChoice->GetSelectedOption() == TEXT("끄기"), TEXT("현재 선택 항목을 한글로 표시"));
	autoChoice->OnSelectionChanged.Broadcast(TEXT("켜기"), ESelectInfo::OnMouseClick);
	record(character->GetCameraSetting(TEXT("AutoAngle")) == 1, TEXT("선택 목록에서 자동 각도 켜기"));
	autoChoice->OnSelectionChanged.Broadcast(TEXT("끄기"), ESelectInfo::OnMouseClick);
	record(character->GetCameraSetting(TEXT("AutoAngle")) == 0, TEXT("선택 목록에서 자동 각도 끄기"));
	EditSetting(TEXT("Fov"), 73);
	EditSetting(TEXT("Orbit"), 123);
	click(TEXT("CameraDefault"));
	record(_viewingDefaults && character->GetCameraSetting(TEXT("Fov")) == defaults[TEXT("Fov")], TEXT("A 선택 시 기본값 적용"));
	record(CastChecked<USpinBox>(WidgetTree->FindWidget(TEXT("FovNumber")))->GetValue() == defaults[TEXT("Fov")], TEXT("A 선택 시 표시 수치 갱신"));
	record(ExportSettings(path, error), TEXT("A 파일 내보내기"));
	TMap<FName, float> loaded;
	record(FCameraSettingsPreset::Load(path, loaded, error) && loaded[TEXT("Fov")] == defaults[TEXT("Fov")], TEXT("내보내기 파일은 현재 선택한 A 값"));
	click(TEXT("CameraCandidate"));
	record(!_viewingDefaults && character->GetCameraSetting(TEXT("Fov")) == 73 && character->GetCameraSetting(TEXT("Orbit")) == 123, TEXT("B 재선택 시 보관한 수치 복구"));
	click(TEXT("CameraDefault"));
	CastChecked<USpinBox>(WidgetTree->FindWidget(TEXT("FovNumber")))->OnValueChanged.Broadcast(81);
	record(!_viewingDefaults && character->GetCameraSetting(TEXT("Fov")) == 81 && character->GetCameraSetting(TEXT("Orbit")) == defaults[TEXT("Orbit")], TEXT("A에서 편집하면 A 전체를 기준으로 B 시작"));
	click(TEXT("ResetCamera"));
	record(!_viewingDefaults && character->GetCameraSetting(TEXT("Fov")) == defaults[TEXT("Fov")], TEXT("복원은 B를 기본값으로 덮어쓰기"));
	click(TEXT("UndoCamera"));
	record(!_viewingDefaults && character->GetCameraSetting(TEXT("Fov")) == 81, TEXT("복원 직전 B 되돌리기"));
	click(TEXT("CameraDefault"));
	record(ImportSettings(path, error) && !_viewingDefaults, TEXT("A에서 불러오기 성공 시 B 선택"));
	click(TEXT("UndoCamera"));
	record(_viewingDefaults, TEXT("불러오기 되돌리기는 이전 A 선택도 복구"));
	click(TEXT("CameraCandidate"));
	record(character->GetCameraSetting(TEXT("Fov")) == 81, TEXT("불러오기 전 보관했던 B 복구"));
	click(TEXT("CameraDefault"));
	record(!ImportSettings(directory / TEXT("없는 파일.json"), error) && _viewingDefaults, TEXT("불러오기 오류는 A 선택 유지"));
	click(TEXT("CameraCandidate"));
	record(character->GetCameraSetting(TEXT("Fov")) == 81, TEXT("불러오기 오류는 B 보관값 유지"));
	FString json;
	FFileHelper::LoadFileToString(json, *path);
	TSharedPtr<FJsonObject> root;
	FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(json), root);
	if (root.IsValid())
	{
		root->SetNumberField(TEXT("version"), 1);
		auto const settings = root->GetObjectField(TEXT("settings"));
		for (auto const& entry : GetLegacyCameraExtensions())
		{
			settings->RemoveField(entry.Key.ToString());
		}
		FJsonSerializer::Serialize(root.ToSharedRef(), TJsonWriterFactory<>::Create(&json));
		FFileHelper::SaveStringToFile(json, *path);
		record(FCameraSettingsPreset::Load(path, loaded, error) && loaded.Num() == GetCameraSettings().Num() && loaded[TEXT("AutoAngle")] == 0, TEXT("이전 버전 1 파일은 기존 구도로 호환"));
	}
	else
	{
		record(false, TEXT("저장된 JSON 읽기"));
	}
	auto settings = defaults;
	settings[TEXT("AngleStart")] = 70;
	settings[TEXT("AngleEnd")] = 60;
	record(!character->ApplyCameraSettings(settings, error), TEXT("역전된 시작·완료 구간 전체 적용 거부"));
	settings = defaults;
	settings[TEXT("AngleCurve")] = 1.5F;
	record(!character->ApplyCameraSettings(settings, error), TEXT("소수인 선택 항목 전체 적용 거부"));
	character->ResetCameraSettings();
	character->SetCameraSetting(TEXT("AngleStart"), 99);
	record(character->GetCameraSetting(TEXT("AngleStart")) < character->GetCameraSetting(TEXT("AngleEnd")), TEXT("시작 편집은 완료를 덮어쓰지 않고 제한"));
	FMinimalViewInfo view;
	for (int32 curve = 0; curve < 4; ++curve)
	{
		settings = defaults;
		settings[TEXT("AutoAngle")] = 1;
		settings[TEXT("Zoom")] = 0;
		settings[TEXT("Pitch")] = 30;
		settings[TEXT("AngleCurve")] = curve;
		settings[TEXT("AngleStart")] = 30;
		settings[TEXT("AngleEnd")] = 80;
		settings[TEXT("AngleTarget")] = 10;
		character->ApplyCameraSettings(settings, error);
		for (auto const zoom : {0.0F, 0.3F, 0.55F, 0.8F, 1.0F})
		{
			character->SetCameraStateForVerification(zoom, defaults[TEXT("Orbit")], 30);
			character->CalcCamera(10, view);
			auto progress = FMath::Clamp((zoom - 0.3F) / 0.5F, 0.0F, 1.0F);
			if (curve == 1)
			{
				progress = progress * progress * (3 - 2 * progress);
			}
			else if (curve == 2)
			{
				progress = 1 - FMath::Square(1 - progress);
			}
			else if (curve == 3)
			{
				progress *= progress;
			}
			record(FMath::IsNearlyEqual(-view.Rotation.Pitch, FMath::Lerp(30.0F, 10.0F, progress), 0.05F), FString::Printf(TEXT("실제 시선: 곡선 %d, 줌 %.0f%%"), curve, zoom * 100));
		}
	}
	settings[TEXT("AngleMode")] = 1;
	settings[TEXT("AngleDelta")] = -15;
	settings[TEXT("Zoom")] = 1;
	character->ApplyCameraSettings(settings, error);
	character->CalcCamera(1, view);
	record(FMath::IsNearlyEqual(-view.Rotation.Pitch, 15, 0.05F), TEXT("변화량 방식은 수동 기준에서 계산"));
	settings[TEXT("AngleMode")] = 0;
	settings[TEXT("AngleTarget")] = -15;
	character->ApplyCameraSettings(settings, error);
	character->CalcCamera(1, view);
	record(FMath::IsNearlyEqual(-view.Rotation.Pitch, -15, 0.05F), TEXT("음수 목표 각도는 위를 보는 시선"));
	settings[TEXT("AngleTarget")] = 10;
	settings[TEXT("ReturnPolicy")] = 1;
	character->ApplyCameraSettings(settings, error);
	character->SetCameraStateForVerification(0.5F, defaults[TEXT("Orbit")], 30);
	character->CalcCamera(1, view);
	record(FMath::IsNearlyEqual(-view.Rotation.Pitch, 10, 0.05F), TEXT("줌아웃 중 현재 시선 유지"));
	character->SetCameraStateForVerification(0, defaults[TEXT("Orbit")], 30);
	character->CalcCamera(1, view);
	character->CalcCamera(1, view);
	record(FMath::IsNearlyEqual(-view.Rotation.Pitch, 10, 0.05F), TEXT("일반 시점 도착 후에도 현재 시선 유지"));
	settings[TEXT("ReturnPolicy")] = 0;
	settings[TEXT("Zoom")] = 0;
	settings[TEXT("AngleSpeed")] = 90;
	character->ApplyCameraSettings(settings, error);
	character->SetCameraStateForVerification(1, defaults[TEXT("Orbit")], 30);
	character->CalcCamera(0.1F, view);
	record(FMath::IsNearlyEqual(-view.Rotation.Pitch, 21, 0.05F), TEXT("각도 전환은 초당 최대 속도를 준수"));
	character->SetCameraStateForVerification(0, defaults[TEXT("Orbit")], 30);
	character->CalcCamera(1, view);
	record(FMath::IsNearlyEqual(-view.Rotation.Pitch, 30, 0.05F), TEXT("줌아웃 복귀 방식은 이전 수동 시점 복구"));
	for (auto const fps : {30, 60, 120})
	{
		character->ApplyCameraSettings(settings, error);
		character->SetCameraStateForVerification(1, defaults[TEXT("Orbit")], 30);
		for (int32 frame = 0; frame < fps; ++frame)
		{
			character->CalcCamera(1.0F / fps, view);
		}
		record(FMath::IsNearlyEqual(-view.Rotation.Pitch, 10, 0.05F), FString::Printf(TEXT("%d FPS에서도 같은 최종 시선"), fps));
	}
	settings[TEXT("Zoom")] = 1;
	settings[TEXT("ManualPolicy")] = 0;
	character->ApplyCameraSettings(settings, error);
	character->RotateCamera(0, -1);
	character->CalcCamera(1, view);
	record(FMath::IsNearlyEqual(-view.Rotation.Pitch, 10 + defaults[TEXT("PitchSensitivity")], 0.05F), TEXT("수동 회전 우선은 자동 각도가 입력을 되돌리지 않음"));
	character->SetCameraStateForVerification(0.5F, defaults[TEXT("Orbit")], 30);
	character->CalcCamera(1, view);
	record(FMath::IsNearlyEqual(-view.Rotation.Pitch, 10 + defaults[TEXT("PitchSensitivity")], 0.05F), TEXT("수동 우선은 근접 구간의 줌 변화에도 유지"));
	settings[TEXT("ManualPolicy")] = 1;
	character->ApplyCameraSettings(settings, error);
	character->RotateCamera(0, -1);
	character->CalcCamera(1, view);
	record(FMath::IsNearlyEqual(-view.Rotation.Pitch, 10 + defaults[TEXT("PitchSensitivity")], 0.05F), TEXT("기준 반영 방식은 절대 목표에서도 수동 회전을 유지"));
	record(FMath::IsNearlyEqual(character->GetCameraSetting(TEXT("AngleTarget")), 10 + defaults[TEXT("PitchSensitivity")]), TEXT("수동 반영 결과가 표시·내보내기에 쓰이는 목표값에도 반영"));
	record(ExportSettings(path, error) && ImportSettings(path, error), TEXT("수동 반영 설정 파일 왕복"));
	character->CalcCamera(1, view);
	record(FMath::IsNearlyEqual(-view.Rotation.Pitch, 10 + defaults[TEXT("PitchSensitivity")], 0.05F), TEXT("수동 반영 후 다시 불러와도 같은 최종 시선"));
	settings[TEXT("AutoAngle")] = 0;
	settings[TEXT("Zoom")] = 0;
	settings[TEXT("InvertY")] = 0;
	character->ApplyCameraSettings(settings, error);
	character->RotateCamera(0, 1);
	auto const normalPitch = character->GetCameraSetting(TEXT("Pitch"));
	settings[TEXT("InvertY")] = 1;
	character->ApplyCameraSettings(settings, error);
	character->RotateCamera(0, 1);
	record(normalPitch < 30 && character->GetCameraSetting(TEXT("Pitch")) > 30, TEXT("마우스 반전은 직접 회전 방향만 반대로 적용"));
	settings[TEXT("AutoAngle")] = 1;
	settings[TEXT("Zoom")] = 1;
	character->ApplyCameraSettings(settings, error);
	character->CalcCamera(1, view);
	record(FMath::IsNearlyEqual(-view.Rotation.Pitch, 10, 0.05F), TEXT("마우스 반전은 자동 목표 각도를 바꾸지 않음"));
	settings = defaults;
	settings[TEXT("TrackHorizontal")] = 2;
	character->ApplyCameraSettings(settings, error);
	character->CalcCamera(0, view);
	auto const before = view.Location;
	character->SetActorLocation(initialLocation + FVector(100, 0, 0));
	character->CalcCamera(0.1F, view);
	record(FMath::IsNearlyEqual(view.Location.X - before.X, 100 * (1 - FMath::Exp(-0.2F)), 0.1F), TEXT("수평 추적 속도가 실제 위치에 반영"));
	character->SetActorLocation(initialLocation);
	settings[TEXT("TrackHorizontal")] = 0;
	settings[TEXT("CollisionEnabled")] = 1;
	character->ApplyCameraSettings(settings, error);
	character->CalcCamera(0, view);
	auto const probeOrigin = initialLocation + FVector(settings[TEXT("TrackingX")], settings[TEXT("TrackingY")], settings[TEXT("TrackingZ")] + 40);
	auto const clearDistance = FVector::Distance(view.Location, probeOrigin);
	auto const wallPosition = FMath::Lerp(probeOrigin, view.Location, 0.5F);
	TObjectPtr<AActor> const wall = GetWorld()->SpawnActor<AActor>();
	TObjectPtr<UBoxComponent> const box = NewObject<UBoxComponent>(wall);
	wall->SetRootComponent(box);
	box->SetBoxExtent(FVector(60));
	box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	box->SetCollisionResponseToAllChannels(ECR_Ignore);
	box->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
	box->RegisterComponent();
	wall->SetActorLocation(wallPosition);
	character->CalcCamera(0.016F, view);
	auto const blockedDistance = FVector::Distance(view.Location, probeOrigin);
	record(blockedDistance < clearDistance * 0.6F, TEXT("일반 시점도 벽 앞 안전 거리로 제한"));
	wall->Destroy();
	character->CalcCamera(0.016F, view);
	auto const returningDistance = FVector::Distance(view.Location, probeOrigin);
	record(returningDistance > blockedDistance && returningDistance < clearDistance - 1, TEXT("벽 제거 후 점진적으로 원래 거리 복귀"));
	for (int32 frame = 0; frame < 120; ++frame)
	{
		character->CalcCamera(1.0F / 60, view);
	}
	record(FMath::IsNearlyEqual(FVector::Distance(view.Location, probeOrigin), clearDistance, 0.2F), TEXT("충돌 후 원래 거리 복귀 완료"));
#include "CameraNegativeZoomVerification.inl"
	character->ApplyCameraSettings(initial, error);
	_candidate = candidate;
	_undoCandidate = undoCandidate;
	_hasUndo = hasUndo;
	_viewingDefaults = viewingDefaults;
	_undoViewDefaults = undoViewDefaults;
	RefreshValues();
	auto const report = MakeShared<FJsonObject>();
	report->SetBoolField(TEXT("passed"), passed);
	report->SetNumberField(TEXT("checks"), checks);
	report->SetArrayField(TEXT("results"), results);
	FJsonSerializer::Serialize(report, TJsonWriterFactory<>::Create(&json));
	FFileHelper::SaveStringToFile(json, *(FPaths::ProjectSavedDir() / TEXT("CameraReviewVerification.json")));
	return passed;
#else
	return true;
#endif
}
