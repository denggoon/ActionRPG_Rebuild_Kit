#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlayerAppearanceComponent.generated.h"

class UPlayerCharacterProfile;
class ATestLevelCharacter;
struct FStreamableHandle;
DECLARE_MULTICAST_DELEGATE_TwoParams(FPlayerProfilePrepared, int32, bool);

UCLASS(ClassGroup=(Player),meta=(BlueprintSpawnableComponent))
class ACTIONRPG_API UPlayerAppearanceComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UPlayerAppearanceComponent();
	FPlayerProfilePrepared _onPrepared;
	UPROPERTY(EditAnywhere, Category="캐릭터") TArray<TSoftObjectPtr<UPlayerCharacterProfile>> _profiles;
	void Prepare(int32 const index);
	bool ApplyPrepared(int32 const index, FString& error, bool const save = true);
	bool CanChange(FString& error) const;
	int32 GetBodyProfile(FName const family,int32 const body) const;
	FName GetFamily(int32 const index) const;
	FString GetProfileLabel(int32 const index) const;
	bool CycleFamily(FName const family);
	TObjectPtr<UPlayerCharacterProfile> GetPrepared() const { return _prepared; }
	int32 GetSelectedIndex() const { return _selectedIndex; }
	bool IsLoading() const { return _loading; }
	float GetSoleOffset(float const fallback) const;
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type const reason) override;
private:
	static void RegisterMannequinMaterials(ATestLevelCharacter& character);
	void FinishPreparing(int32 const index, uint32 const serial);
	void RestoreSavedProfile();
	void Notify(FString const& message) const;
	FTimerHandle _restoreTimer;
	int32 _restoreIndex = INDEX_NONE;
	TWeakObjectPtr<ATestLevelCharacter> _character;
	UPROPERTY(Transient) TObjectPtr<UPlayerCharacterProfile> _prepared;
	UPROPERTY(Transient) TObjectPtr<UPlayerCharacterProfile> _active;
	TSharedPtr<FStreamableHandle> _loadHandle;
	int32 _preparedIndex = INDEX_NONE;
	int32 _selectedIndex = 0;
	uint32 _requestSerial = 0;
	bool _loading = false;
	bool _restorePending = false;
	bool _applyWhenPrepared = false;
	int32 _cycleIndex = INDEX_NONE;
};
