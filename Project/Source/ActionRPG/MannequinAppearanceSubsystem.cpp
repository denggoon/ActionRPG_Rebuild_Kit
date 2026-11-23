#include "MannequinAppearanceSubsystem.h"
#include "AmbientNpcActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "EngineUtils.h"
#include "Misc/ConfigCacheIni.h"
#include "TestLevelCharacter.h"

bool UMannequinAppearanceSubsystem::DoesSupportWorldType(EWorldType::Type const type) const
{
	return type == EWorldType::Game || type == EWorldType::PIE;
}

TStatId UMannequinAppearanceSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UMannequinAppearanceSubsystem, STATGROUP_Tickables);
}

bool UMannequinAppearanceSubsystem::Toggle()
{
	if (IsMannequinOnly())
	{
		return true;
	}
	_enabled = !_enabled;
	_refreshElapsed = 0;
	if (!_enabled)
	{
		for (auto const& [key, presentation] : _presentations)
		{
			Restore(presentation);
		}
		_presentations.Reset();
	}
	else
	{
		Tick(0);
	}
	return _enabled;
}

FString UMannequinAppearanceSubsystem::GetNotice() const
{
	return IsMannequinOnly() ? TEXT("키트 기본 외형 · 마네킹") : _enabled ? TEXT("마네킹 외형") : TEXT("원본 외형");
}

bool UMannequinAppearanceSubsystem::IsMannequinOnly()
{
	bool only = false;
	GConfig->GetBool(TEXT("MMO.CharacterPresentation"), TEXT("MannequinOnly"), only, GGameIni);
	return only;
}

TObjectPtr<USkeletalMesh> UMannequinAppearanceSubsystem::ResolveMannequin(USkeletalMesh const& source)
{
	auto const name = source.GetName();
	auto const path = FString::Printf(TEXT("/Game/Characters/Mannequins/%s.%s"), *name, *name);
	TObjectPtr<USkeletalMesh> const mesh = LoadObject<USkeletalMesh>(nullptr, *path, nullptr, LOAD_NoWarn);
	return IsValid(mesh) && mesh->GetSkeleton() == source.GetSkeleton() ? mesh : TObjectPtr<USkeletalMesh>();
}

USkeletalMeshComponent const& UMannequinAppearanceSubsystem::GetVisibleMesh(USkeletalMeshComponent& source) const
{
	if (auto const display = _presentations.Find(MakeWeakObjectPtr(&source)); display && display->_display.IsValid())
	{
		return *display->_display.Get();
	}
	return source;
}

void UMannequinAppearanceSubsystem::Restore(FPresentation const& presentation) const
{
	if (auto const source = presentation._source.Get(); IsValid(source))
	{
		source->SetVisibility(presentation._sourceVisible);
		source->SetCastHiddenShadow(presentation._hiddenShadow);
		source->VisibilityBasedAnimTickOption = static_cast<EVisibilityBasedAnimTickOption>(presentation._tickPolicy);
	}
	if (auto const display = presentation._display.Get(); IsValid(display))
	{
		display->DestroyComponent();
	}
}

void UMannequinAppearanceSubsystem::Refresh(USkeletalMeshComponent& source)
{
	TObjectPtr<USkeletalMesh> const original = source.GetSkeletalMeshAsset();
	if (auto const previous = _presentations.Find(&source); previous)
	{
		if (previous->_asset.Get() == original && previous->_display.IsValid())
		{
			auto const display = previous->_display.Get();
			display->SetRenderCustomDepth(source.bRenderCustomDepth);
			display->SetCustomDepthStencilValue(source.CustomDepthStencilValue);
			return;
		}
		Restore(*previous);
		_presentations.Remove(&source);
	}
	if (!IsValid(original) || _missing.Contains(original->GetFName()))
	{
		return;
	}
	TObjectPtr<USkeletalMesh> const mannequin = ResolveMannequin(*original);
	if (!IsValid(mannequin))
	{
		_missing.Add(original->GetFName());
		return;
	}
	TObjectPtr<AActor> const actor = source.GetOwner();
	TObjectPtr<USkeletalMeshComponent> const display = NewObject<USkeletalMeshComponent>(actor);
	display->SetupAttachment(&source);
	display->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	display->SetGenerateOverlapEvents(false);
	display->SetSkeletalMeshAsset(mannequin);
	display->SetLeaderPoseComponent(&source, true);
	display->SetCastShadow(source.CastShadow);
	display->SetRenderCustomDepth(source.bRenderCustomDepth);
	display->SetCustomDepthStencilValue(source.CustomDepthStencilValue);
	display->RegisterComponent();
	_presentations.Add(&source, {&source, display.Get(), original.Get(), source.IsVisible(), source.bCastHiddenShadow != 0,
		static_cast<uint8>(source.VisibilityBasedAnimTickOption)});
	source.VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	source.SetCastHiddenShadow(false);
	source.SetVisibility(false);
}

void UMannequinAppearanceSubsystem::Tick(float const deltaSeconds)
{
	if (!_enabled)
	{
		return;
	}
	for (auto iterator = _presentations.CreateIterator(); iterator; ++iterator)
	{
		if (!iterator.Key().IsValid())
		{
			Restore(iterator.Value());
			iterator.RemoveCurrent();
		}
	}
	_refreshElapsed -= deltaSeconds;
	if (_refreshElapsed > 0)
	{
		return;
	}
	_refreshElapsed = .15F;
	for (TActorIterator<ATestLevelCharacter> iterator(GetWorld()); iterator; ++iterator)
	{
		if (auto const mesh = iterator->GetMesh(); IsValid(mesh))
		{
			Refresh(*mesh);
		}
	}
	for (TActorIterator<AAmbientNpcActor> iterator(GetWorld()); iterator; ++iterator)
	{
		if (IsValid(iterator->_mesh))
		{
			Refresh(*iterator->_mesh);
		}
	}
}
