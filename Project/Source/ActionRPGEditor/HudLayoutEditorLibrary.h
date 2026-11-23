#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "HudLayoutEditorLibrary.generated.h"

UCLASS()
class ACTIONRPGEDITOR_API UHudLayoutEditorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "UI 제작")
	static bool CreateCameraSettingsHud();
	UFUNCTION(BlueprintCallable, Category = "UI 제작")
	static bool AddCameraSettingDescriptions();
	UFUNCTION(BlueprintCallable, Category = "UI 제작")
	static bool AddCameraPresetControls();
	UFUNCTION(BlueprintCallable, Category = "UI 제작")
	static bool UpgradeCameraReviewPanel();
	// 최초 이전에만 배치를 생성하며, 기존 디자이너 에셋을 덮어쓰지 않는다.
	UFUNCTION(BlueprintCallable, Category = "UI 제작")
	static bool CreateDesignerHud();
	UFUNCTION(BlueprintCallable, Category = "UI 제작|검증")
	static bool VerifyDesignerEdits();
};
