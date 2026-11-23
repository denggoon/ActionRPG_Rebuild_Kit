#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "MannequinAppearanceSubsystem.generated.h"

class USkeletalMesh;
class USkeletalMeshComponent;

UCLASS()
class ACTIONRPG_API UMannequinAppearanceSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(EWorldType::Type const type) const override;
	virtual void Tick(float const deltaSeconds) override;
	virtual TStatId GetStatId() const override;
	bool Toggle();
	bool IsEnabled() const { return _enabled; }
	static bool IsMannequinOnly();
	static TObjectPtr<USkeletalMesh> ResolveMannequin(USkeletalMesh const& source);
	USkeletalMeshComponent const& GetVisibleMesh(USkeletalMeshComponent& source) const;
	FString GetNotice() const;

private:
	struct FPresentation
	{
		TWeakObjectPtr<USkeletalMeshComponent> _source;
		TWeakObjectPtr<USkeletalMeshComponent> _display;
		TWeakObjectPtr<USkeletalMesh> _asset;
		bool _sourceVisible = true;
		bool _hiddenShadow = false;
		uint8 _tickPolicy = 0;
	};
	void Refresh(USkeletalMeshComponent& source);
	void Restore(FPresentation const& presentation) const;
	TMap<TWeakObjectPtr<USkeletalMeshComponent>, FPresentation> _presentations;
	TSet<FName> _missing;
	bool _enabled = false;
	float _refreshElapsed = 0;
};
