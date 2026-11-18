// 기준 줌 위치의 양쪽 구간에서 실제 카메라와 편집 범위를 확인한다.
{
	character->ResetCameraSettings();
	EditSetting(TEXT("AutoAngle"), 1);
	TObjectPtr<USpinBox> const startNumber = CastChecked<USpinBox>(WidgetTree->FindWidget(TEXT("AngleStartNumber")));
	TObjectPtr<USpinBox> const endNumber = CastChecked<USpinBox>(WidgetTree->FindWidget(TEXT("AngleEndNumber")));
	TObjectPtr<USlider> const startSlider = CastChecked<USlider>(WidgetTree->FindWidget(TEXT("AngleStartSlider")));
	TObjectPtr<USlider> const endSlider = CastChecked<USlider>(WidgetTree->FindWidget(TEXT("AngleEndSlider")));
	startNumber->OnValueChanged.Broadcast(-30);
	record(startNumber->GetValue() == -30 && character->GetCameraSetting(TEXT("AngleStart")) == -30, TEXT("시작 음수 입력과 숫자 표시"));
	record(endNumber->GetMinValue() == -29 && endNumber->GetMinSliderValue() == -29, TEXT("시작 변경 시 완료의 입력·드래그 최솟값 동기화"));
	endNumber->OnValueChanged.Broadcast(-10);
	record(endNumber->GetValue() == -10 && character->GetCameraSetting(TEXT("AngleEnd")) == -10, TEXT("완료도 기본 위치 이전의 음수 입력 허용"));
	record(startNumber->GetMaxValue() == -11 && startNumber->GetMaxSliderValue() == -11, TEXT("완료 변경 시 시작의 최댓값 동기화"));
	endSlider->OnValueChanged.Broadcast(0);
	record(character->GetCameraSetting(TEXT("AngleEnd")) == -29, TEXT("완료 슬라이더 왼쪽 끝은 현재 시작보다 1% 큰 값"));
	startSlider->OnValueChanged.Broadcast(1);
	record(character->GetCameraSetting(TEXT("AngleStart")) == -30, TEXT("시작 슬라이더 오른쪽 끝은 현재 완료보다 1% 작은 값"));
	settings = defaults;
	settings[TEXT("AutoAngle")] = 1;
	settings[TEXT("AngleStart")] = -30;
	settings[TEXT("AngleEnd")] = -10;
	settings[TEXT("Zoom")] = -0.2F;
	settings[TEXT("Pitch")] = 30;
	settings[TEXT("AngleTarget")] = 10;
	settings[TEXT("AngleCurve")] = 0;
	record(character->ApplyCameraSettings(settings, error), TEXT("음수 시작·완료 설정 전체 적용"));
	SelectDefault();
	record(character->GetCameraSetting(TEXT("AngleStart")) == defaults[TEXT("AngleStart")], TEXT("음수 조정 중에도 A는 기존 패키지 기본값 유지"));
	SelectCandidate();
	record(startNumber->GetValue() == -30 && endNumber->GetValue() == -10, TEXT("A/B 전환 직후 음수 값이 이전 입력 범위에 잘리지 않음"));
	record(ExportSettings(path, error) && ImportSettings(path, error), TEXT("음수 시작·완료 파일 왕복"));
	character->CalcCamera(1, view);
	record(FMath::IsNearlyEqual(-view.Rotation.Pitch, 20, 0.05F), TEXT("다시 불러온 음수 구간의 실제 중간 각도"));
	for (int32 curve = 0; curve < 4; ++curve)
	{
		settings[TEXT("AngleStart")] = -30;
		settings[TEXT("AngleEnd")] = 80;
		settings[TEXT("Zoom")] = -1;
		settings[TEXT("AngleCurve")] = curve;
		character->ApplyCameraSettings(settings, error);
		for (auto const zoom : {-1.0F, -0.3F, -0.1F, 0.0F, 0.25F, 0.8F, 1.0F})
		{
			character->SetCameraStateForVerification(zoom, defaults[TEXT("Orbit")], 30);
			character->CalcCamera(10, view);
			auto progress = FMath::Clamp((zoom + 0.3F) / 1.1F, 0.0F, 1.0F);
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
			record(FMath::IsNearlyEqual(-view.Rotation.Pitch, FMath::Lerp(30.0F, 10.0F, progress), 0.05F), FString::Printf(TEXT("음수 시작의 실제 시선: 곡선 %d, 줌 %.0f%%"), curve, zoom * 100));
		}
	}
	settings[TEXT("AngleStart")] = -80;
	settings[TEXT("AngleEnd")] = -20;
	settings[TEXT("AngleCurve")] = 0;
	settings[TEXT("Zoom")] = -1;
	character->ApplyCameraSettings(settings, error);
	for (auto const zoom : {-1.0F, -0.8F, -0.5F, -0.2F, 0.0F})
	{
		character->SetCameraStateForVerification(zoom, defaults[TEXT("Orbit")], 30);
		character->CalcCamera(1, view);
		auto const progress = FMath::Clamp((zoom + 0.8F) / 0.6F, 0.0F, 1.0F);
		record(FMath::IsNearlyEqual(-view.Rotation.Pitch, FMath::Lerp(30.0F, 10.0F, progress), 0.05F), FString::Printf(TEXT("완료도 음수인 구간의 실제 시선: 줌 %.0f%%"), zoom * 100));
	}
	settings[TEXT("ReturnPolicy")] = 1;
	settings[TEXT("Zoom")] = -0.5F;
	character->ApplyCameraSettings(settings, error);
	character->CalcCamera(1, view);
	record(FMath::IsNearlyEqual(-view.Rotation.Pitch, 20, 0.05F), TEXT("음수 줌 설정 최초 적용을 줌아웃으로 오인하지 않음"));
	record(character->GetCameraReadout().Contains(TEXT("줌 -50%")), TEXT("실제 줌 진행률에도 음수 표시"));
	character->SetCameraStateForVerification(-0.6F, defaults[TEXT("Orbit")], 30);
	character->CalcCamera(1, view);
	record(FMath::IsNearlyEqual(-view.Rotation.Pitch, 20, 0.05F), TEXT("음수 구간 줌아웃에서 현재 시선 유지"));
	settings[TEXT("ReturnPolicy")] = 0;
	settings[TEXT("AngleStart")] = -30;
	settings[TEXT("AngleEnd")] = 80;
	settings[TEXT("Zoom")] = -0.1F;
	character->ApplyCameraSettings(settings, error);
	character->CalcCamera(1, view);
	auto const beforeManual = -view.Rotation.Pitch;
	character->RotateCamera(0, -1);
	character->CalcCamera(1, view);
	auto const manualPitch = -view.Rotation.Pitch;
	record(FMath::IsNearlyEqual(manualPitch, beforeManual + defaults[TEXT("PitchSensitivity")], 0.05F), TEXT("기본 위치 이전에도 직접 회전 우선"));
	character->SetCameraStateForVerification(-0.2F, defaults[TEXT("Orbit")], 36);
	character->CalcCamera(1, view);
	record(FMath::IsNearlyEqual(-view.Rotation.Pitch, manualPitch, 0.05F), TEXT("음수 줌 중 수동 회전 유지"));
	character->SetCameraStateForVerification(-0.5F, defaults[TEXT("Orbit")], 36);
	character->CalcCamera(1, view);
	character->SetCameraStateForVerification(-0.1F, defaults[TEXT("Orbit")], 36);
	character->CalcCamera(1, view);
	record(-view.Rotation.Pitch < manualPitch - 0.5F, TEXT("음수 시작 바깥으로 나갔다 복귀하면 자동 보정 재개"));
	settings[TEXT("Zoom")] = -0.1F;
	character->ApplyCameraSettings(settings, error);
	character->SetCameraStateForVerification(-0.5F, defaults[TEXT("Orbit")], 30);
	character->CalcCamera(1, view);
	record(FMath::IsNearlyEqual(-view.Rotation.Pitch, 30, 0.05F), TEXT("음수 시작 이전으로 줌아웃하면 수동 기준 복구"));
	settings[TEXT("AngleStart")] = -100;
	settings[TEXT("AngleEnd")] = -99;
	settings[TEXT("Zoom")] = -1;
	character->ApplyCameraSettings(settings, error);
	character->SetCameraStateForVerification(-0.995F, defaults[TEXT("Orbit")], 30);
	character->CalcCamera(1, view);
	record(FMath::IsNearlyEqual(-view.Rotation.Pitch, 20, 0.05F), TEXT("최대 줌아웃 경계의 1% 변화 구간"));
	for (auto const fps : {30, 60, 120})
	{
		settings[TEXT("AngleStart")] = -100;
		settings[TEXT("AngleEnd")] = 0;
		settings[TEXT("Zoom")] = -1;
		character->ApplyCameraSettings(settings, error);
		character->SetCameraStateForVerification(-0.5F, defaults[TEXT("Orbit")], 30);
		for (int32 frame = 0; frame < fps; ++frame)
		{
			character->CalcCamera(1.0F / fps, view);
		}
		record(FMath::IsNearlyEqual(-view.Rotation.Pitch, 20, 0.05F), FString::Printf(TEXT("음수 구간 %d FPS에서 같은 최종 시선"), fps));
	}
	settings[TEXT("AngleStart")] = -110;
	record(!character->ApplyCameraSettings(settings, error), TEXT("최대 줌아웃보다 먼 시작 설정 거부"));
	settings[TEXT("AngleStart")] = -30;
	settings[TEXT("AngleEnd")] = -30;
	record(!character->ApplyCameraSettings(settings, error), TEXT("시작과 완료가 같은 음수 구간 거부"));
	settings[TEXT("AngleEnd")] = -29.5F;
	record(!character->ApplyCameraSettings(settings, error), TEXT("입력 UI와 파일 모두 최소 1% 변화 구간 유지"));
	settings[TEXT("AngleEnd")] = -20;
	character->ApplyCameraSettings(settings, error);
	RefreshValues();
	startNumber->OnValueChanged.Broadcast(-100);
	endNumber->OnValueChanged.Broadcast(-99);
	record(startNumber->GetValue() == -100 && endNumber->GetValue() == -99 && !startSlider->GetIsEnabled(), TEXT("최대 줌아웃 경계에서 단일값 슬라이더를 안전하게 제한"));
	endNumber->OnValueChanged.Broadcast(100);
	startNumber->OnValueChanged.Broadcast(99);
	record(startNumber->GetValue() == 99 && endNumber->GetValue() == 100 && !endSlider->GetIsEnabled(), TEXT("최대 근접 경계에서도 시작·완료 제한 유지"));
}
