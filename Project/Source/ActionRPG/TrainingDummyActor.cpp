#include "TrainingDummyActor.h"
#include "CombatHealthComponent.h"
#include "TargetableComponent.h"
#include "TrainingTargetWidget.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ATrainingDummyActor::ATrainingDummyActor()
{
	Tags.Add(TEXT("TrainingTarget"));
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	_root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(_root);
	_health = CreateDefaultSubobject<UCombatHealthComponent>(TEXT("CombatHealth"));
	CreateDefaultSubobject<UTargetableComponent>(TEXT("Targetable"));
	_health->_allowDirectionalBonus = true;
	_pivot = CreateDefaultSubobject<USceneComponent>(TEXT("DummyPivot"));
	_pivot->SetupAttachment(_root);
	_pivot->SetRelativeLocation(FVector(0, 0, 100));
	_hitbox = CreateDefaultSubobject<UBoxComponent>(TEXT("TrainingHitbox"));
	_hitbox->SetupAttachment(_root);
	_hitbox->SetRelativeLocation(FVector(0, 0, 115));
	_hitbox->SetBoxExtent(FVector(32, 60, 72));
	_hitbox->SetCollisionObjectType(ECC_WorldDynamic);
	_hitbox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	_hitbox->SetCollisionResponseToAllChannels(ECR_Ignore);
	_hitbox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	_hitbox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	_hitbox->SetGenerateOverlapEvents(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> const cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> const sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> const cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> const wood(TEXT("/Game/Combat/Training/M_TrainingWood.M_TrainingWood"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> const straw(TEXT("/Game/Combat/Training/M_TrainingStraw.M_TrainingStraw"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> const cloth(TEXT("/Game/Combat/Training/M_TrainingCloth.M_TrainingCloth"));
	auto const part = [&](FName const name, TObjectPtr<UStaticMesh> const mesh, TObjectPtr<UMaterialInterface> const material,
		FVector const& position, FVector const& scale, FRotator const& rotation = FRotator::ZeroRotator)
	{
		auto const piece = CreateDefaultSubobject<UStaticMeshComponent>(name);
		piece->SetupAttachment(_pivot);
		piece->SetStaticMesh(mesh);
		piece->SetMaterial(0, material);
		piece->SetRelativeLocation(position);
		piece->SetRelativeScale3D(scale);
		piece->SetRelativeRotation(rotation);
		piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		_pieces.Add(piece);
	};
	part(TEXT("Post"), cylinder.Object, wood.Object, FVector(0, 0, -20), FVector(0.13, 0.13, 1.55));
	part(TEXT("Crossbar"), cube.Object, wood.Object, FVector(0, 0, 28), FVector(0.13, 1.55, 0.13));
	part(TEXT("Body"), sphere.Object, straw.Object, FVector(0, 0, 18), FVector(0.57, 0.7, 0.8));
	part(TEXT("Head"), sphere.Object, straw.Object, FVector(0, 0, 78), FVector(0.42, 0.42, 0.45));
	part(TEXT("HatBrim"), cylinder.Object, cloth.Object, FVector(0, 0, 98), FVector(0.65, 0.65, 0.05));
	part(TEXT("HatTop"), cylinder.Object, cloth.Object, FVector(0, 0, 106), FVector(0.36, 0.36, 0.16));
	part(TEXT("Belt"), cube.Object, cloth.Object, FVector(0, 0, 8), FVector(0.57, 0.7, 0.07));
	part(TEXT("LeftEye"), sphere.Object, wood.Object, FVector(19, -8, 83), FVector(0.05));
	part(TEXT("RightEye"), sphere.Object, wood.Object, FVector(19, 8, 83), FVector(0.05));
	part(TEXT("Mouth"), cube.Object, wood.Object, FVector(20, 0, 70), FVector(0.025, 0.15, 0.025));
	for (int32 index = 0; index < 3; ++index)
	{
		auto const marker = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("FacingIndicator%d"), index));
		marker->SetupAttachment(_root);
		marker->SetStaticMesh(cube.Object);
		marker->SetMaterial(0, straw.Object);
		marker->SetRelativeLocation(index == 0 ? FVector(52, 0, 8) : FVector(71, index == 1 ? -8 : 8, 8));
		marker->SetRelativeScale3D(index == 0 ? FVector(0.56, 0.045, 0.015) : FVector(0.24, 0.045, 0.015));
		marker->SetRelativeRotation(FRotator(0, index == 0 ? 0 : (index == 1 ? 40 : -40), 0));
		marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		marker->SetCastShadow(false);
		marker->ComponentTags.Add(TEXT("ScreenshotUI"));
		marker->SetVisibility(false);
		_frontIndicators.Add(marker);
	}
	_statusWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("TrainingStatus"));
	_statusWidget->SetupAttachment(_root);
	_statusWidget->SetRelativeLocation(FVector(0, 0, 210));
	_statusWidget->SetWidgetSpace(EWidgetSpace::Screen);
	_statusWidget->SetDrawSize(FVector2D(280, 170));
	_statusWidget->SetPivot(FVector2D(0.5, 0.2));
	_statusWidget->SetWidgetClass(UTrainingTargetWidget::StaticClass());
	_statusWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ATrainingDummyActor::BeginPlay()
{
	Super::BeginPlay();
	_health->_onHit.AddDynamic(this, &ATrainingDummyActor::OnHit);
	_health->_onHitResolved.AddDynamic(this, &ATrainingDummyActor::OnHitResolved);
	_health->_onDefeated.AddDynamic(this, &ATrainingDummyActor::OnDefeated);
	_health->_onRestored.AddDynamic(this, &ATrainingDummyActor::OnRestored);
	_statusWidget->InitWidget();
	_status = Cast<UTrainingTargetWidget>(_statusWidget->GetUserWidgetObject());
	if (IsValid(_status))
	{
		_status->InitializeTarget(*_health);
	}
	for (auto const& piece : _pieces)
	{
		_materials.Add(piece->CreateDynamicMaterialInstance(0));
	}
	for (auto const& indicator : _frontIndicators)
	{
		auto const material = indicator->CreateDynamicMaterialInstance(0);
		if (IsValid(material))
		{
			material->SetVectorParameterValue(TEXT("BaseTint"), FLinearColor(0.15F, 0.95F, 0.35F));
		}
	}
}

void ATrainingDummyActor::SetFacingIndicatorVisible(bool const visible)
{
	if (_facingVisible == visible)
	{
		return;
	}
	_facingVisible = visible;
	for (auto const& indicator : _frontIndicators)
	{
		indicator->SetVisibility(visible);
	}
}

bool ATrainingDummyActor::SnapToGround()
{
	FCollisionQueryParams query;
	query.AddIgnoredActor(this);
	FHitResult hit;
	auto const location = GetActorLocation();
	if (GetWorld()->LineTraceSingleByObjectType(hit, location + FVector(0, 0, 600), location - FVector(0, 0, 1000),
		FCollisionObjectQueryParams(ECC_WorldStatic), query) && hit.ImpactNormal.Z > 0.6F)
	{
		SetActorLocation(hit.ImpactPoint + FVector(0, 0, 1));
		return true;
	}
	return false;
}

void ATrainingDummyActor::OnHit(float const damage, FVector const point, FVector const direction)
{
	_hitAge = 0.0F;
	auto const local = GetActorTransform().InverseTransformVectorNoScale(direction);
	_bend = FVector2D(local.X, local.Y);
	SetActorTickEnabled(true);
}

void ATrainingDummyActor::OnHitResolved(FCombatHitResult const& hit)
{
	if (IsValid(_status))
	{
		_status->ShowHit(hit);
	}
}

void ATrainingDummyActor::OnDefeated()
{
	_hitbox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	for (auto const& material : _materials)
	{
		if (IsValid(material))
		{
			material->SetScalarParameterValue(TEXT("Defeated"), 1);
		}
	}
}

void ATrainingDummyActor::OnRestored()
{
	_hitbox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	_pivot->SetRelativeRotation(FRotator::ZeroRotator);
	for (auto const& material : _materials)
	{
		if (IsValid(material))
		{
			material->SetScalarParameterValue(TEXT("Defeated"), 0);
		}
	}
}

void ATrainingDummyActor::Tick(float const deltaSeconds)
{
	Super::Tick(deltaSeconds);
	_hitAge += deltaSeconds;
	auto const wave = FMath::Sin(_hitAge * 22) * FMath::Exp(-_hitAge * 6) * 10;
	_pivot->SetRelativeRotation(FRotator(_bend.X * wave, 0, -_bend.Y * wave));
	for (auto const& material : _materials)
	{
		if (IsValid(material))
		{
			material->SetScalarParameterValue(TEXT("HitFlash"), FMath::Max(0.0F, 1 - _hitAge / 0.12F));
		}
	}
	if (_hitAge >= 0.8F)
	{
		_pivot->SetRelativeRotation(FRotator::ZeroRotator);
		SetActorTickEnabled(false);
	}
}
