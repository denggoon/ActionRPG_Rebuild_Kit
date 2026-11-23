#include "TrainingTargetWidget.h"
#include "CombatHealthComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Fonts/CompositeFont.h"
#include "Misc/Paths.h"
#include "Kismet/GameplayStatics.h"
#include "TrainingDummyActor.h"
#include "CharacterTargetingComponent.h"
#include "TargetableComponent.h"
#include "EngineUtils.h"

void UTrainingTargetWidget::InitializeTarget(UCombatHealthComponent& health)
{
	_health = &health;
}

void UTrainingTargetWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetVisibility(ESlateVisibility::HitTestInvisible);
	TObjectPtr<UCanvasPanel> const panel = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = panel;
	static auto const font = MakeShared<FCompositeFont>(TEXT("Regular"), FPaths::ProjectContentDir() / TEXT("Slate/Fonts/NanumGothic-Regular.ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
	auto const label = [&](FString const& value, float const y, int32 const size)
	{
		TObjectPtr<UTextBlock> const text = WidgetTree->ConstructWidget<UTextBlock>();
		text->SetText(FText::FromString(value));
		text->SetFont(FSlateFontInfo(font, size));
		text->SetJustification(ETextJustify::Center);
		text->SetShadowColorAndOpacity(FLinearColor(0.02F, 0.02F, 0.03F, 1));
		text->SetShadowOffset(FVector2D(1, 2));
		TObjectPtr<UCanvasPanelSlot> const slot = panel->AddChildToCanvas(text);
		slot->SetPosition(FVector2D(0, y));
		slot->SetSize(FVector2D(280, 36));
		return text;
	};
	_title = label(TEXT("훈련용 허수아비"), 0, 18);
	_bar = WidgetTree->ConstructWidget<UProgressBar>();
	_bar->SetFillColorAndOpacity(FLinearColor(0.85F, 0.58F, 0.12F));
	TObjectPtr<UCanvasPanelSlot> const barSlot = panel->AddChildToCanvas(_bar);
	barSlot->SetPosition(FVector2D(45, 34));
	barSlot->SetSize(FVector2D(190, 9));
	_status = label(TEXT(""), 48, 13);
	for (int32 index = 0; index < 6; ++index)
	{
		auto const text = label(TEXT(""), 105, 26);
		text->SetColorAndOpacity(FLinearColor(1, 0.88F, 0.38F));
		auto const bonus = label(TEXT(""), 136, 13);
		_numbers.Add({text, bonus, 1.0F});
	}
}

void UTrainingTargetWidget::ShowDamage(float const damage)
{
	FCombatHitResult hit;
	hit._appliedDamage = damage;
	ShowHit(hit);
}

void UTrainingTargetWidget::ShowHit(FCombatHitResult const& hit)
{
	if (_numbers.IsEmpty())
	{
		return;
	}
	auto& number = _numbers[_nextNumber];
	number._age = 0.0F;
	number._text->SetText(FText::AsNumber(FMath::RoundToInt(hit._appliedDamage)));
	auto const side = hit._position == ECombatHitPosition::Side;
	auto const rear = hit._position == ECombatHitPosition::Rear;
	auto const color = rear ? FLinearColor(1, 0.40F, 0.32F) : (side ? FLinearColor(1, 0.78F, 0.25F) : FLinearColor(0.98F, 0.98F, 0.95F));
	auto const bonusText = side || rear ? FString::Printf(TEXT("%s +%d%%"), rear ? TEXT("후방") : TEXT("측면"), FMath::RoundToInt((hit._multiplier - 1) * 100)) : FString();
	number._text->SetColorAndOpacity(color);
	number._bonus->SetColorAndOpacity(color);
	number._bonus->SetText(FText::FromString(bonusText));
	number._bonus->SetRenderOpacity(1);
	number._text->SetRenderOpacity(1);
	_nextNumber = (_nextNumber + 1) % _numbers.Num();
}

void UTrainingTargetWidget::NativeTick(FGeometry const& geometry, float const deltaSeconds)
{
	Super::NativeTick(geometry, deltaSeconds);
	if (_health.IsValid() && IsValid(_bar) && IsValid(_status))
	{
		TObjectPtr<APawn> const player = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
		auto visible = false;
		if (IsValid(player))
		{
			auto const distance = FVector::DistSquared(player->GetActorLocation(), _health->GetOwner()->GetActorLocation());
			TObjectPtr<UCharacterTargetingComponent> const targeting = player->FindComponentByClass<UCharacterTargetingComponent>();
			visible = distance < FMath::Square(900.0F);
			for (TActorIterator<ATrainingDummyActor> iterator(GetWorld()); iterator && visible; ++iterator)
			{
				if (FVector::DistSquared(player->GetActorLocation(), iterator->GetActorLocation()) + 1 < distance)
				{
					visible = false;
				}
			}
			if (IsValid(targeting) && targeting->IsLocked())
			{
				visible = targeting->GetTarget()->GetOwner() == _health->GetOwner();
			}
		}
		auto const visibility = visible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden;
		_title->SetVisibility(visibility);
		_bar->SetVisibility(visibility);
		_status->SetVisibility(visibility);
		TObjectPtr<ATrainingDummyActor> const dummy = Cast<ATrainingDummyActor>(_health->GetOwner());
		if (IsValid(dummy))
		{
			dummy->SetFacingIndicatorVisible(visible && !_health->IsDefeated());
		}
		_bar->SetPercent(_health->GetHealthRatio());
		auto const value = _health->IsDefeated() ? FString::Printf(TEXT("%.1f초 후 복구"), _health->GetRestoreRemaining()) :
			(_health->GetHitCount() > 0 ? FString::Printf(TEXT("%d타 · 누적 피해 %.0f"), _health->GetHitCount(), _health->GetTotalDamage()) : TEXT(""));
		_status->SetText(FText::FromString(value));
	}
	for (int32 index = 0; index < _numbers.Num(); ++index)
	{
		auto& number = _numbers[index];
		number._age = FMath::Min(number._age + deltaSeconds, 1.0F);
		number._text->SetRenderOpacity(1.0F - FMath::Square(number._age));
		number._text->SetRenderTranslation(FVector2D((index % 3 - 1) * 24, -number._age * 55));
		number._bonus->SetRenderOpacity(1.0F - FMath::Square(number._age));
		number._bonus->SetRenderTranslation(number._text->GetRenderTransform().Translation);
	}
}
