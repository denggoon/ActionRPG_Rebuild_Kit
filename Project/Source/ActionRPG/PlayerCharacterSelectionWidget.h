#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Styling/SlateBrush.h"
#include "PlayerCharacterSelectionWidget.generated.h"
class UPlayerAppearanceComponent;
class UPlayerCharacterProfile;
class UTextureRenderTarget2D;
class USceneCaptureComponent2D;
class USkeletalMeshComponent;
class UMaterialInstanceDynamic;
class UFont;
class UTexture2D;

UCLASS()
class ACTIONRPG_API UPlayerCharacterSelectionWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	FSimpleDelegate _closeRequested;
	void BeginSelection();
	void EndSelection();
	void Select(int32 const index);
	void SelectFamily(int32 const family);
	void SelectBody(int32 const body);
	bool IsBodyAvailable(int32 const body) const;
	int32 GetFamilyIndex() const { return _family; }
	bool ApplySelection();
	int32 GetCandidateIndex() const { return _candidate; }
	FString GetStatus() const { return _status; }
	virtual void NativeDestruct() override;
	virtual void NativeTick(FGeometry const& geometry,float const deltaSeconds) override;
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
private:
	void Prepared(int32 const index,bool const success);
	void RefreshPreview();
	FText CandidateName() const;
	FText CurrentName() const;
	UPROPERTY(Transient) TObjectPtr<UPlayerAppearanceComponent> _appearance;
	UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> _target;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> _previewMaterial;
	UPROPERTY(Transient) TObjectPtr<AActor> _previewActor;
	UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> _previewMesh;
	UPROPERTY(Transient) TObjectPtr<USceneCaptureComponent2D> _capture;
	UPROPERTY(Transient) TObjectPtr<UFont> _font;
	UPROPERTY(Transient) TArray<TObjectPtr<UTexture2D>> _thumbnails;
	FSlateBrush _previewBrush;
	TArray<FSlateBrush> _cardBrushes;
	FDelegateHandle _preparedDelegate;
	int32 _candidate = 0;
	int32 _family = 0;
	TArray<int32> _familyBodies{3,0};
	FString _status;
	float _captureElapsed = 0;
	float _previewYaw = -20;
};
