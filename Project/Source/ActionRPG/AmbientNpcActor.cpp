#include "AmbientNpcActor.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"

AAmbientNpcActor::AAmbientNpcActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1F;
	_mesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("NpcMesh"));
	SetRootComponent(_mesh);
	_mesh->SetCollisionProfileName(TEXT("NoCollision"));
	_mesh->SetGenerateOverlapEvents(false);
	_mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	_body = CreateDefaultSubobject<UCapsuleComponent>(TEXT("NpcBody"));
	_body->SetupAttachment(_mesh);
	_body->InitCapsuleSize(25.0F, 85.0F);
	_body->SetRelativeLocation(FVector(0, 0, 90.0F));
	_body->SetCollisionProfileName(TEXT("BlockAll"));
	_body->SetGenerateOverlapEvents(false);
}

void AAmbientNpcActor::Tick(float const deltaSeconds)
{
	Super::Tick(deltaSeconds);
	_cooldownRemaining = FMath::Max(0.0F, _cooldownRemaining - deltaSeconds);
	if (_seated || _greetings.IsEmpty())
	{
		return;
	}
	TObjectPtr<APawn> const player = UGameplayStatics::GetPlayerPawn(this, 0);
	TObjectPtr<UAnimInstance> const animation = _mesh->GetAnimInstance();
	if (!IsValid(player) || !IsValid(animation))
	{
		return;
	}
	auto const distance = FVector::DistSquared2D(player->GetActorLocation(), GetActorLocation());
	auto const outerDistance = FMath::Max(_rearmDistance, _greetDistance + 50.0F);
	if (distance > FMath::Square(outerDistance))
	{
		_armed = true;
	}
	if (!_armed || distance > FMath::Square(_greetDistance) || _cooldownRemaining > 0.0F || animation->IsAnyMontagePlaying())
	{
		return;
	}
	auto const index = FMath::RandRange(0, _greetings.Num() - 1);
	if (IsValid(_greetings[index]) && animation->Montage_Play(_greetings[index]) > 0.0F)
	{
		_armed = false;
		_cooldownRemaining = _greetCooldown;
		_lastGreeting = index;
		++_greetingCount;
	}
}
