#include "PlayerAppearanceComponent.h"
#include "MannequinAppearanceSubsystem.h"
#include "PlayerCharacterProfile.h"
#include "TestLevelCharacter.h"
#include "CharacterCombatComponent.h"
#include "CharacterGuardComponent.h"
#include "CharacterDodgeComponent.h"
#include "CharacterAttackSet.h"
#include "CharacterGuardSettings.h"
#include "WadingMovementComponent.h"
#include "CombatHealthComponent.h"
#include "IdleVariationComponent.h"
#include "GraphicsSettingsComponent.h"
#include "WeaponPresentationComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimMontage.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/ConfigCacheIni.h"
#include "TimerManager.h"
#include "TestLevelHUDWidget.h"

int32 UPlayerAppearanceComponent::GetBodyProfile(FName const family,int32 const body) const
{
	TArray<FString> const suffixes{TEXT("3_5"),TEXT("4_0"),TEXT("4_3"),TEXT("4_5")};
	if (!suffixes.IsValidIndex(body))
	{
		return INDEX_NONE;
	}
	auto const asset=TEXT("DA_Player_")+family.ToString()+TEXT("_")+suffixes[body];
	return _profiles.IndexOfByPredicate([&asset,family,body](auto const& profile)
	{
		return !profile.IsNull() && (profile.GetAssetName()==asset || (family==TEXT("Female") && body==3 && profile.GetAssetName()==TEXT("DA_Player_Female")));
	});
}

FName UPlayerAppearanceComponent::GetFamily(int32 const index) const
{
	if (!_profiles.IsValidIndex(index))
	{
		return NAME_None;
	}
	return _profiles[index].GetAssetName().StartsWith(TEXT("DA_Player_Male")) ? FName(TEXT("Male")) : FName(TEXT("Female"));
}

FString UPlayerAppearanceComponent::GetProfileLabel(int32 const index) const
{
	if (!_profiles.IsValidIndex(index))
	{
		return TEXT("선택 없음");
	}
	TArray<FString> const ratios{TEXT("3.5등신"),TEXT("4등신"),TEXT("4.3등신"),TEXT("4.5등신")};
	auto const family=GetFamily(index);
	for (int32 body=0;body<ratios.Num();++body)
	{
		if (GetBodyProfile(family,body)==index)
		{
			return (family==TEXT("Male") ? TEXT("남성 · ") : TEXT("여성 · "))+ratios[body];
		}
	}
	return TEXT("선택 없음");
}

void UPlayerAppearanceComponent::Notify(FString const& message) const
{
	if (_character.IsValid() && IsValid(_character->_hudWidget))
	{
		_character->_hudWidget->ShowScreenshotNotice(message);
	}
}

bool UPlayerAppearanceComponent::CycleFamily(FName const family)
{
	FString error;
	if (!CanChange(error))
	{
		Notify(error);
		return false;
	}
	TArray<int32> available;
	for (int32 body=0;body<4;++body)
	{
		auto const index=GetBodyProfile(family,body);
		if (index!=INDEX_NONE)
		{
			available.Add(index);
		}
	}
	if (available.IsEmpty())
	{
		Notify(TEXT("아직 선택할 수 있는 체형이 없습니다."));
		return false;
	}
	auto const current=available.IndexOfByKey(_applyWhenPrepared ? _cycleIndex : _selectedIndex);
	auto const next=available[(current+1)%available.Num()];
	if (!_loading && next==_selectedIndex)
	{
		Notify(GetProfileLabel(next)+TEXT(" · 현재 사용 가능한 체형입니다."));
		return true;
	}
	Prepare(next);
	_cycleIndex=next;
	_applyWhenPrepared=true;
	return true;
}

UPlayerAppearanceComponent::UPlayerAppearanceComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	for (auto const& id : {TEXT("Female"),TEXT("Male_3_5"),TEXT("Male_4_0"),TEXT("Male_4_3"),TEXT("Male_4_5")})
	{
		_profiles.Add(TSoftObjectPtr<UPlayerCharacterProfile>(FSoftObjectPath(FString::Printf(TEXT("/Game/Characters/Male/Profiles/DA_Player_%s.DA_Player_%s"),id,id))));
	}
}

float UPlayerAppearanceComponent::GetSoleOffset(float const fallback) const
{
	return IsValid(_active) ? _active->_soleOffset : fallback;
}

void UPlayerAppearanceComponent::BeginPlay()
{
	Super::BeginPlay();
	_character = Cast<ATestLevelCharacter>(GetOwner());
	if (_character.IsValid() && UMannequinAppearanceSubsystem::IsMannequinOnly())
	{
		RegisterMannequinMaterials(*_character.Get());
	}
	int32 saved = 0;
	GConfig->GetInt(TEXT("PlayerAppearance"),TEXT("Profile"),saved,GGameUserSettingsIni);
	FString savedId;
	if (GConfig->GetString(TEXT("PlayerAppearance"),TEXT("ProfileId"),savedId,GGameUserSettingsIni))
	{
		saved=_profiles.IndexOfByPredicate([&savedId](auto const& profile) { return profile.GetAssetName()==TEXT("DA_Player_")+savedId; });
	}
	if (saved > 0 && _profiles.IsValidIndex(saved))
	{
		_restorePending = true;
		_restoreIndex = saved;
		Prepare(saved);
	}
}

void UPlayerAppearanceComponent::EndPlay(EEndPlayReason::Type const reason)
{
	++_requestSerial;
	GetWorld()->GetTimerManager().ClearTimer(_restoreTimer);
	if (_loadHandle.IsValid())
	{
		_loadHandle->CancelHandle();
		_loadHandle.Reset();
	}
	_onPrepared.Clear();
	Super::EndPlay(reason);
}

void UPlayerAppearanceComponent::Prepare(int32 const index)
{
	_applyWhenPrepared=false;
	if (!_profiles.IsValidIndex(index))
	{
		return;
	}
	if (_restorePending && index!=_restoreIndex)
	{
		_restorePending=false;
		GetWorld()->GetTimerManager().ClearTimer(_restoreTimer);
	}
	++_requestSerial;
	if (_loadHandle.IsValid())
	{
		_loadHandle->CancelHandle();
	}
	_loading = true;
	_prepared = nullptr;
	_preparedIndex = INDEX_NONE;
	auto const serial = _requestSerial;
	_loadHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(_profiles[index].ToSoftObjectPath(),
		FStreamableDelegate::CreateUObject(this,&UPlayerAppearanceComponent::FinishPreparing,index,serial));
}

void UPlayerAppearanceComponent::FinishPreparing(int32 const index, uint32 const serial)
{
	if (serial != _requestSerial || !_character.IsValid())
	{
		return;
	}
	_prepared = _profiles[index].Get();
	_preparedIndex = index;
	_loading = false;
	if (_applyWhenPrepared)
	{
		_applyWhenPrepared=false;
		FString error;
		Notify(ApplyPrepared(index,error) ? GetProfileLabel(index)+TEXT(" 적용") : error);
	}
	if (_restorePending)
	{
		FTimerManagerTimerParameters parameters;
		parameters.bLoop=true;
		parameters.bMaxOncePerFrame=true;
		GetWorld()->GetTimerManager().SetTimer(_restoreTimer,this,&UPlayerAppearanceComponent::RestoreSavedProfile,.1F,parameters);
	}
	_onPrepared.Broadcast(index,IsValid(_prepared));
}

void UPlayerAppearanceComponent::RestoreSavedProfile()
{
	FString error;
	if (!_restorePending || !IsValid(_prepared) || !_character.IsValid())
	{
		GetWorld()->GetTimerManager().ClearTimer(_restoreTimer);
		return;
	}
	if (!CanChange(error))
	{
		return;
	}
	_restorePending=false;
	GetWorld()->GetTimerManager().ClearTimer(_restoreTimer);
	if (!ApplyPrepared(_restoreIndex,error,false))
	{
		UE_LOG(LogTemp,Warning,TEXT("저장한 캐릭터 복원 실패: %s"),*error);
	}
}

bool UPlayerAppearanceComponent::CanChange(FString& error) const
{
	if (!_character.IsValid())
	{
		error = TEXT("플레이어를 찾을 수 없습니다.");
		return false;
	}
	auto const& character = *_character;
	if (!character.GetCharacterMovement()->IsMovingOnGround() || character.GetVelocity().SizeSquared2D()>25
		|| character._combat->IsAttacking() || character._guard->LocksFacing() || character._dodge->IsDodging()
		|| character._health->IsDefeated() || character._idleVariation->IsPlaying())
	{
		error = TEXT("지상에서 동작을 마치고 멈춘 뒤 적용해 주세요.");
		return false;
	}
	return true;
}

bool UPlayerAppearanceComponent::ApplyPrepared(int32 const index, FString& error, bool const save)
{
	if (_loading || _preparedIndex != index || !IsValid(_prepared) || !CanChange(error))
	{
		return false;
	}
	auto const profile = _prepared;
	if (!IsValid(profile->_mesh) || !profile->_animationClass || !IsValid(profile->_idle) || !IsValid(profile->_attacks)
		|| !IsValid(profile->_guard) || profile->_quickSteps.Num()!=4 || profile->_attacks->_stages.Num()!=3
		|| profile->_idle->GetSkeleton()!=profile->_mesh->GetSkeleton())
	{
		error = TEXT("캐릭터 표현 자료가 완성되지 않아 적용하지 않았습니다.");
		return false;
	}
	auto const skeleton=profile->_mesh->GetSkeleton();
	auto const compatible=[skeleton](auto const& montage) { return IsValid(montage) && montage->GetSkeleton()==skeleton; };
	if (profile->_attacks->_stages.ContainsByPredicate([&compatible](auto const& stage) { return !compatible(stage._montage); })
		|| profile->_guard->_kicks.ContainsByPredicate([&compatible](auto const& stage) { return !compatible(stage._montage); })
		|| profile->_quickSteps.ContainsByPredicate([&compatible](auto const& montage) { return !compatible(montage); }))
	{
		error=TEXT("현재 골격에 맞지 않는 전투 모션이 있어 적용하지 않았습니다.");
		return false;
	}
	auto& character = *_character;
	auto const mesh = character.GetMesh();
	auto const previousMesh=mesh->GetSkeletalMeshAsset();
	auto const previousClass=mesh->GetAnimClass();
	auto const previousTransform=mesh->GetRelativeTransform();
	TArray<TObjectPtr<UMaterialInterface>> previousMaterials;
	for (int32 slot=0;slot<mesh->GetNumMaterials();++slot)
	{
		previousMaterials.Add(mesh->GetMaterial(slot));
	}
	character._combat->SetAttackHeld(false);
	character._idleVariation->NotifyActivity();
	character._graphicsSettings->BeforeStyleApplied();
	auto const previousBindings=character._celBindings;
	character._celBindings.RemoveAll([&character](auto const& binding) { return IsValid(binding._mesh) && binding._mesh->GetOwner()==&character; });
	// 이전 골격의 보조 본을 새 메시로 평가하기 전에 인스턴스를 해제한다.
	mesh->SetAnimInstanceClass({});
	mesh->EmptyOverrideMaterials();
	mesh->SetSkeletalMeshAsset(profile->_mesh);
	mesh->SetRelativeTransform(profile->_meshTransform);
	mesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	mesh->SetAnimInstanceClass(profile->_animationClass);
	// 모델이 바뀐 프레임에는 이전 화면 경계와 비가시 상태에 갱신을 맡기지 않는다.
	mesh->SetComponentTickEnabled(true);
	mesh->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	mesh->InitAnim(true);
	mesh->TickAnimation(0,false);
	mesh->RefreshBoneTransforms();
	mesh->UpdateBounds();
	mesh->MarkRenderStateDirty();
	if (!IsValid(mesh->GetAnimInstance()))
	{
		mesh->SetAnimInstanceClass({});
		mesh->SetSkeletalMeshAsset(previousMesh);
		mesh->SetRelativeTransform(previousTransform);
		mesh->SetAnimInstanceClass(previousClass);
		for (int32 slot=0;slot<previousMaterials.Num();++slot)
		{
			mesh->SetMaterial(slot,previousMaterials[slot]);
		}
		error=TEXT("애니메이션 초기화에 실패해 이전 캐릭터로 복구했습니다.");
		character._celBindings=previousBindings;
		character._graphicsSettings->ApplyAdjustments();
		return false;
	}
	character._idleAnimation = profile->_idle;
	character._runAnimation = profile->_run;
	character._jumpAnimation = profile->_jump;
	character._combat->_attackSet = profile->_attacks;
	character._guard->_settings = profile->_guard;
	character._dodge->_standingMontage = profile->_standingDodge;
	character._dodge->_movingMontage = profile->_movingDodge;
	character._dodge->_quickStepMontages = profile->_quickSteps;
	character._idleVariation->_montages = profile->_idleVariations;
	if (auto const presentation = character._combat->GetPresentation(); IsValid(presentation))
	{
		presentation->SetCharacterSettings(*profile->_attacks);
	}
	auto const mannequinOnly = UMannequinAppearanceSubsystem::IsMannequinOnly();
	if (mannequinOnly)
	{
		RegisterMannequinMaterials(character);
	}
	for (int32 slot=0; !mannequinOnly && slot<profile->_materials.Num(); ++slot)
	{
		auto const& materials = profile->_materials[slot];
		FTestLevelCelBinding binding;
		binding._mesh = mesh;
		binding._slot = slot;
		binding._original = materials._original;
		binding._stylized = materials._cel;
		binding._mabinogi = materials._mobile;
		binding._treeOfSavior = materials._painted;
		character._celBindings.Add(binding);
		mesh->SetMaterial(slot,materials._original);
	}
	character.ApplySurfaceLook(static_cast<ETestLevelLookStyle>(static_cast<int32>(character._graphicsSettings->GetValue(TEXT("PcMode")))),static_cast<ETestLevelLookStyle>(static_cast<int32>(character._graphicsSettings->GetValue(TEXT("SurfaceMode")))));
	character._graphicsSettings->ApplyAdjustments();
	_active = profile;
	character._wading->RefreshBodyReference();
	_selectedIndex = index;
	if (save)
	{
		GConfig->SetInt(TEXT("PlayerAppearance"),TEXT("Profile"),index,GGameUserSettingsIni);
		GConfig->SetString(TEXT("PlayerAppearance"),TEXT("ProfileId"),*profile->_id.ToString(),GGameUserSettingsIni);
		GConfig->Flush(false,GGameUserSettingsIni);
	}
	UE_LOG(LogTemp,Display,TEXT("플레이어 표현 전환: %s"),*profile->_id.ToString());
	return true;
}

void UPlayerAppearanceComponent::RegisterMannequinMaterials(ATestLevelCharacter& character)
{
	TObjectPtr<USkeletalMeshComponent> const mesh = character.GetMesh();
	if (!IsValid(mesh) || mesh->GetNumMaterials() == 0)
	{
		return;
	}
	TObjectPtr<UMaterialInterface> const styled = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Characters/Mannequins/M_MannequinCel.M_MannequinCel"), nullptr, LOAD_NoWarn);
	TObjectPtr<UMaterialInterface> const mobile = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Characters/Mannequins/M_MannequinMobile.M_MannequinMobile"), nullptr, LOAD_NoWarn);
	TObjectPtr<UMaterialInterface> const painted = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Characters/Mannequins/M_MannequinPainted.M_MannequinPainted"), nullptr, LOAD_NoWarn);
	TObjectPtr<UMaterialInterface> const original = mesh->GetMaterial(0);
	if (IsValid(original) && IsValid(styled) && IsValid(mobile) && IsValid(painted))
	{
		FTestLevelCelBinding binding;
		binding._mesh = mesh;
		binding._slot = 0;
		binding._original = original;
		binding._stylized = styled;
		binding._mabinogi = mobile;
		binding._treeOfSavior = painted;
		character._celBindings.Add(binding);
	}
}
