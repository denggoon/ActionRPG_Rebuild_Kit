#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/Scene.h"
#include "GraphicsSettingsComponent.generated.h"

class ATestLevelCharacter;
class UMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

USTRUCT()
struct FGraphicsStyleValues
{
	GENERATED_BODY()
	UPROPERTY() TMap<FName, float> _values;
};

struct FGraphicsUserPreset
{
	FString _name;
	FGraphicsStyleValues _settings;
	FGraphicsStyleValues _draft;
	bool _hasDraft = false;
};

USTRUCT()
struct FGraphicsReviewState
{
	GENERATED_BODY()
	UPROPERTY() int32 _style = 0;
	UPROPERTY() TArray<FGraphicsStyleValues> _styles;
	TArray<FGraphicsUserPreset> _userPresets;
	int32 _selectedUser = INDEX_NONE;
	FGraphicsStyleValues _userWorking;
};

USTRUCT()
struct FGraphicsMaterialBinding
{
	GENERATED_BODY()
	UPROPERTY() TObjectPtr<UMeshComponent> _mesh;
	UPROPERTY() TObjectPtr<UMaterialInterface> _base;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> _dynamic;
	UPROPERTY() int32 _slot = 0;
};

UCLASS()
class ACTIONRPG_API UGraphicsSettingsComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UGraphicsSettingsComponent();
	void InitializeForCharacter(ATestLevelCharacter& character);
	void BeforeStyleApplied();
	void AfterStyleApplied();
	void SelectStyle(int32 const style);
    void SelectNextPreset();
	void SelectUserPreset(int32 const index);
	bool SaveUserPreset(FString const& name, bool const overwrite, FString& error);
	bool RenameUserPreset(FString const& name, FString& error);
	void DeleteUserPreset();
	TArray<FString> GetPresetNames() const;
	int32 GetSelectedPreset() const;
	bool IsUserPreset() const;
	bool IsModified() const;
	void SelectDefaults(bool const defaults);
	void Edit(FName const id, float const value);
	void ResetCandidate();
	void Undo();
	void ApplyAdjustments();
	float GetValue(FName const id) const;
	int32 GetStyle() const;
	bool IsSupported(FName const id) const;
	bool IsViewingDefaults() const { return _viewingDefaults; }
	bool IsReady() const { return _ready; }
	FGraphicsReviewState const& GetCandidate() const { return _candidate; }
	FGraphicsReviewState const& GetDefaults() const { return _defaults; }
	bool ExportPreset(FString const& path, FString& error) const;
	bool ImportPreset(FString const& path, FString& error);
	bool Verify();
	void PrepareAppearanceComparison(int32 const style, bool const reference);
	static bool Validate(FGraphicsReviewState const& state, FString& error);
	static bool Save(FString const& path, FGraphicsReviewState const& state, FString& error);
	bool Load(FString const& path, FGraphicsReviewState& state, FString& error) const;
	virtual void EndPlay(EEndPlayReason::Type const reason) override;
private:
	void ApplySelection();
	void SaveSession() const;
	bool WriteSession(FString& error) const;
	void RememberUserDraft();
	FGraphicsReviewState const& Active() const;
	FGraphicsStyleValues const& ActiveValues() const;
	void BeginEdit();
	void ExpandDefaultValues(int32 const style, TMap<FName, float>& values) const;
	bool UpgradeValues(FGraphicsStyleValues& values, int32 const version, int32 const style, FString& error) const;
	UPROPERTY() TObjectPtr<ATestLevelCharacter> _character;
	UPROPERTY() TArray<FGraphicsMaterialBinding> _materials;
	UPROPERTY() TObjectPtr<UMaterialInterface> _toonBase;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> _toonDynamic;
	FGraphicsReviewState _defaults;
	FGraphicsReviewState _candidate;
	FGraphicsReviewState _undo;
	FPostProcessSettings _baseCamera;
	float _baseCameraWeight = 0;
	float _baseSharpness = 0;
	bool _viewingDefaults = false;
	bool _undoDefaults = false;
	bool _hasUndo = false;
	bool _ready = false;
	bool _applying = false;
	bool _verification = false;
};
