#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlayerAppearanceVerificationComponent.generated.h"
class ATestLevelCharacter;
class UPlayerAppearanceComponent;
class ACameraActor;
UCLASS()
class ACTIONRPG_API UPlayerAppearanceVerificationComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UPlayerAppearanceVerificationComponent();
	virtual void BeginPlay() override;
private:
	void Update();
	FTimerHandle _timer;
	void Check(FString const& name,bool const passed);
	void Capture(FString const& label) const;
	void Key(FName const name,bool const down) const;
	void NextPhase(int32 const phase);
	void Shortcut(FKey const key,bool const down,bool const repeat=false) const;
	TWeakObjectPtr<ATestLevelCharacter> _character;
	TWeakObjectPtr<UPlayerAppearanceComponent> _appearance;
	UPROPERTY() TObjectPtr<ACameraActor> _camera;
	float _elapsed=0;
	int32 _phase=-1;
	int32 _variant=0;
	int32 _cycleStep=0;
	bool _passed=true;
	TArray<FString> _checks;
	FVector _position;
	FVector _origin;
	float _health=0;
	TMap<FName,float> _cameraSettings;
	bool _jumpResponseChecked=false;
	bool _jumpEarlyCaptured=false;
	bool _jumpAirChecked=false;
	float _jumpOriginZ=0;
	TArray<FString> _jumpSamples;
	TArray<FString> _jumpArmSamples;
	float _armLandingTime=-1;
	float _armLandingAngle=0;
	bool _armFoldCaptured=false;
};
