#include "TestLevelHUDWidget.h"
#include "DisplayWindowPolicy.h"
#include "GenericPlatform/GenericApplication.h"
#include "GameFramework/PlayerController.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/RichTextBlock.h"
#include "Components/Image.h"
#include "Components/Border.h"
#include "Components/ScaleBox.h"
#include "CameraSettingsWidget.h"
#include "GraphicsSettingsWidget.h"
#include "TimeOfDaySettingsWidget.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "Widgets/SWindow.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
	constexpr float PortraitUnit = 1080.0F / 390.0F;
	FLinearColor const Navy(.012F,.024F,.043F,.97F);
	FLinearColor const Gold=FLinearColor::FromSRGBColor(FColor(239,201,81));

	bool PortraitVisible(UWidget const& widget)
	{
		TObjectPtr<UWidget const> current = &widget;
		while (IsValid(current))
		{
			if (current->GetVisibility()==ESlateVisibility::Collapsed || current->GetVisibility()==ESlateVisibility::Hidden)
			{
				return false;
			}
			current=current->GetParent();
		}
		return true;
	}

	FName PortraitImageName(FString const& path)
	{
		return FName(*(TEXT("Image_")+path.Replace(TEXT("/"),TEXT("__"))));
	}
}

void UTestLevelHUDWidget::PlacePortraitWidget(UWidget& widget,FVector2D const position,FVector2D const size,int32 const order)
{
	TObjectPtr<UCanvasPanelSlot> const slot=Cast<UCanvasPanelSlot>(widget.Slot);
	if (!IsValid(slot))
	{
		return;
	}
	slot->SetAutoSize(false);
	slot->SetAnchors(FAnchors(0,0));
	slot->SetAlignment(FVector2D::ZeroVector);
	slot->SetPosition(position*PortraitUnit);
	slot->SetSize(size*PortraitUnit);
	slot->SetZOrder(order);
	widget.SetRenderTransform(FWidgetTransform());
}

void UTestLevelHUDWidget::PlacePortraitPath(FString const& path,FVector2D const position,FVector2D const size,float const fontSize)
{
	if (!_paths.Contains(path))
	{
		return;
	}
	PlacePortraitWidget(*_paths[path],position,size);
	if (fontSize>0 && _labels.Contains(path))
	{
		auto font=_labels[path]->GetFont();
		font.Size=FMath::RoundToInt(fontSize*PortraitUnit*.75F);
		_labels[path]->SetFont(font);
		_labels[path]->SetAutoWrapText(false);
	}
}

void UTestLevelHUDWidget::InitializePortraitHud()
{
	ApplyLandscapeHudAdjustments();
	// 세로 배치 이전의 에셋 상태를 보관해 가로 복귀 시 그대로 돌린다.
	WidgetTree->ForEachWidget([this](auto const widget)
	{
		TObjectPtr<UWidget> const item=widget;
		_portraitTransforms.Add(item,item->GetRenderTransform());
		_portraitVisibility.Add(item,item->GetVisibility());
		TObjectPtr<UCanvasPanel> const parent=Cast<UCanvasPanel>(item->GetParent());
		TObjectPtr<UCanvasPanelSlot> const slot=Cast<UCanvasPanelSlot>(item->Slot);
		if (IsValid(parent) && IsValid(slot))
		{
			_portraitParents.Add(item,parent);
			_portraitSlots.Add(item,FPortraitHudSlotState{slot->GetLayout(),slot->GetAutoSize(),slot->GetZOrder()});
		}
		TObjectPtr<UTextBlock> const label=Cast<UTextBlock>(item);
		if (IsValid(label))
		{
			_portraitFonts.Add(label,label->GetFont());
			_portraitTextColors.Add(label,label->GetColorAndOpacity());
			_portraitWrapping.Add(label,label->GetAutoWrapText());
		}
		TObjectPtr<UImage> const image=Cast<UImage>(item);
		if (IsValid(image))
		{
			_portraitBrushes.Add(image,image->GetBrush());
		}
	});
	for (auto const& action : _actions)
	{
		if (action->_method==TEXT("TogglePause"))
		{
			_portraitMenuAction=action;
			break;
		}
	}
	_portraitLayer=WidgetTree->ConstructWidget<UCanvasPanel>();
	_root->AddChildToCanvas(_portraitLayer);
	_portraitLayer->SetVisibility(ESlateVisibility::Collapsed);
	auto const makeButton=[this](FString const& name,FString const& text,FString const& method,UCanvasPanel& parent)
	{
		TObjectPtr<UTestLevelHUDButton> const button=WidgetTree->ConstructWidget<UTestLevelHUDButton>();
		FButtonStyle style;
		style.Normal=FSlateRoundedBoxBrush(Navy,8*PortraitUnit,Gold,PortraitUnit*.7F);
		style.Hovered=FSlateRoundedBoxBrush(FLinearColor(.055F,.08F,.12F),8*PortraitUnit,Gold,PortraitUnit);
		style.Pressed=style.Hovered;
		button->SetStyle(style);
		TObjectPtr<UTextBlock> const label=WidgetTree->ConstructWidget<UTextBlock>();
		TObjectPtr<UFont> const font=LoadObject<UFont>(nullptr,TEXT("/Game/UI/Fonts/F_NanumGothic.F_NanumGothic"));
		label->SetFont(FSlateFontInfo(font,FMath::RoundToInt(11*PortraitUnit*.75F)));
		label->SetText(FText::FromString(text));
		label->SetColorAndOpacity(FLinearColor(.95F,.95F,.9F));
		if (name==TEXT("Items"))
		{
			label->SetColorAndOpacity(Gold);
			label->SetFont(FSlateFontInfo(font,FMath::RoundToInt(18*PortraitUnit*.75F)));
		}
		label->SetJustification(ETextJustify::Center);
		button->SetContent(label);
		parent.AddChildToCanvas(button);
		TObjectPtr<UTestLevelHUDAction> const action=NewObject<UTestLevelHUDAction>(this);
		action->_owner=this;
		action->_method=method;
		_actions.Add(action);
		button->OnClicked.AddDynamic(action,&UTestLevelHUDAction::Execute);
		_portraitWidgets.Add(name,button);
	};
	TObjectPtr<UCanvasPanel> const menu=WidgetTree->ConstructWidget<UCanvasPanel>();
	_portraitLayer->AddChildToCanvas(menu);
	_portraitWidgets.Add(TEXT("Menu"),menu);
	TObjectPtr<UBorder> const menuBackground=WidgetTree->ConstructWidget<UBorder>();
	menuBackground->SetBrushColor(Navy);
	TObjectPtr<UCanvasPanelSlot> const backgroundSlot=menu->AddChildToCanvas(menuBackground);
	backgroundSlot->SetAnchors(FAnchors(0,0,1,1));
	backgroundSlot->SetOffsets(FMargin(0));
	backgroundSlot->SetZOrder(-5);
	makeButton(TEXT("Items"),TEXT("···"),TEXT("PortraitItems"),*_portraitLayer);
	makeButton(TEXT("Chat"),TEXT("[길드] 파티원 1 — 5분 뒤 집합!   ∧"),TEXT("PortraitChat"),*_portraitLayer);
	makeButton(TEXT("CloseChat"),TEXT("채팅 접기"),TEXT("PortraitChat"),*_portraitLayer);
	makeButton(TEXT("Camera"),TEXT("카메라 설정"),TEXT("ToggleCameraSettings"),*menu);
	makeButton(TEXT("Graphics"),TEXT("그래픽 설정"),TEXT("PortraitGraphics"),*menu);
	makeButton(TEXT("TOD"),TEXT("환경 · TOD"),TEXT("PortraitTOD"),*menu);
	makeButton(TEXT("Direction"),TEXT("가로 · 세로"),TEXT("TogglePortraitMode"),*menu);
	makeButton(TEXT("Screenshot"),TEXT("UI 숨김"),TEXT("PortraitScreenshot"),*menu);
	makeButton(TEXT("Pause"),TEXT("일시정지"),TEXT("TogglePause"),*menu);
	makeButton(TEXT("Character"),TEXT("캐릭터·체형"),TEXT("ToggleCharacterSelection"),*menu);
	WidgetTree->ForEachWidget([this](auto const widget)
	{
		if (IsValid(widget) && widget->IsA<UButton>())
		{
			_portraitInteractive.Add(widget);
		}
	});
}

void UTestLevelHUDWidget::ApplyLandscapeHudAdjustments()
{
	// 가로의 조작 영역은 기존 크기에서 같은 비율로 늘린다.
	TObjectPtr<UCanvasPanelSlot> const joystick = CastChecked<UCanvasPanelSlot>(_joystick->Slot);
	joystick->SetAnchors(FAnchors(0,1));
	joystick->SetAlignment(FVector2D(0,1));
	joystick->SetPosition(FVector2D(36,-272));
	joystick->SetSize(FVector2D(252));
	_joystick->SetRenderTransform(FWidgetTransform());
	CastChecked<UCanvasPanelSlot>(_joystickHandle->Slot)->SetSize(FVector2D(105.6));
	auto const attack = _paths[TEXT("CombatControls/AttackPreview")];
	CastChecked<UCanvasPanelSlot>(attack->Slot)->SetPosition(FVector2D(550.8,-39.2));
	attack->SetRenderTransformPivot(FVector2D::ZeroVector);
	attack->SetRenderScale(FVector2D(1.2));
	TObjectPtr<UCanvasPanelSlot> const automatic = CastChecked<UCanvasPanelSlot>(_paths[TEXT("CombatControls/AutoBattlePreview")]->Slot);
	automatic->SetPosition(FVector2D(605,-90));
	auto const direction = _paths[TEXT("Minimap/CameraPreview")];
	direction->RemoveFromParent();
	TObjectPtr<UCanvasPanelSlot> const slot = _paths[TEXT("TopMenu")]->AddChildToCanvas(direction);
	slot->SetPosition(FVector2D(-76,7));
	slot->SetSize(FVector2D(54));
}

void UTestLevelHUDWidget::RestoreLandscapeHud()
{
	if (!_portraitApplied)
	{
		return;
	}
	ResetJoystick();
	for (auto const& entry : _portraitParents)
	{
		if (entry.Key->GetParent()!=entry.Value)
		{
			entry.Key->RemoveFromParent();
			entry.Value->AddChildToCanvas(entry.Key);
		}
		auto const saved=_portraitSlots[entry.Key];
		TObjectPtr<UCanvasPanelSlot> const slot=CastChecked<UCanvasPanelSlot>(entry.Key->Slot);
		slot->SetLayout(saved._layout);
		slot->SetAutoSize(saved._autoSize);
		slot->SetZOrder(saved._order);
	}
	for (auto const& entry : _portraitTransforms)
	{
		entry.Key->SetRenderTransform(entry.Value);
	}
	for (auto const& entry : _portraitFonts)
	{
		entry.Key->SetFont(entry.Value);
		entry.Key->SetColorAndOpacity(_portraitTextColors[entry.Key]);
		entry.Key->SetAutoWrapText(_portraitWrapping[entry.Key]);
	}
	for (auto const& entry : _portraitBrushes)
	{
		entry.Key->SetBrush(entry.Value);
	}
	for (auto const& entry : _portraitVisibility)
	{
		// 진행 중인 팝업·저장 오류 표시는 회전으로 초기화하지 않는다.
		if (entry.Key!=_paths[TEXT("PopupLayer")] && entry.Key!=_questRetryButton && entry.Key!=_targetMarker &&
			entry.Key!=_graphicsSettings && entry.Key!=_todSettings && entry.Key!=_cameraSettings)
		{
			entry.Key->SetVisibility(entry.Value);
		}
	}
	_portraitLayer->SetVisibility(ESlateVisibility::Collapsed);
	_designSize->SetWidthOverride(_designWidth);
	_portraitApplied=false;
	_portraitMenuAction->_method=TEXT("TogglePause");
	SetLabel(TEXT("CombatControls/AttackPreview/Label"),TEXT("공격"));
	SetLabel(TEXT("QuestPanel/Header/Label"),_portraitQuestTitle.ToString());
	if (!_cameraHiddenPanels.IsEmpty())
	{
		for (auto const& entry : _cameraHiddenPanels)
		{
			_paths[entry.Key]->SetVisibility(ESlateVisibility::Hidden);
		}
		_joystick->SetVisibility(ESlateVisibility::Hidden);
		_styleIndicator->SetVisibility(ESlateVisibility::Hidden);
	}
}

bool UTestLevelHUDWidget::HandlePortraitAction(FString const& method)
{
	if (!_portraitApplied)
	{
		return false;
	}
	if (method==TEXT("PortraitMenu"))
	{
		_portraitMenuOpen=!_portraitMenuOpen;
		_portraitChatOpen=false;
	}
	else if (method==TEXT("ToggleQuests"))
	{
		_portraitQuestOpen=!_portraitQuestOpen;
		_portraitPartyOpen=false;
	}
	else if (method==TEXT("ToggleParty"))
	{
		_portraitPartyOpen=!_portraitPartyOpen;
		_portraitQuestOpen=false;
	}
	else if (method==TEXT("PortraitItems"))
	{
		_portraitItemsOpen=!_portraitItemsOpen;
	}
	else if (method==TEXT("PortraitChat"))
	{
		_portraitChatOpen=!_portraitChatOpen;
		_portraitMenuOpen=false;
	}
	else if (method==TEXT("PortraitGraphics") || method==TEXT("PortraitTOD") || method==TEXT("PortraitScreenshot"))
	{
		_portraitMenuOpen=false;
		ApplyPortraitHud();
		if (method==TEXT("PortraitGraphics"))
		{
			ToggleGraphicsSettings();
		}
		else if (method==TEXT("PortraitTOD"))
		{
			ToggleTODSettings();
		}
		else
		{
			StartScreenshotMode();
		}
		return true;
	}
	else
	{
		if (_portraitChatOpen && (method==TEXT("ShowPreview") || method==TEXT("QuestDetails") || method==TEXT("TogglePause")))
		{
			_portraitChatOpen=false;
			ApplyPortraitHud();
		}
		if (_portraitMenuOpen && method!=TEXT("TargetMode"))
		{
			_portraitMenuOpen=false;
			ApplyPortraitHud();
		}
		return false;
	}
	ApplyPortraitHud();
	return true;
}

bool UTestLevelHUDWidget::PortraitBlocksWorld(FVector2D const cursor) const
{
	for (auto const& widget : _portraitInteractive)
	{
		if (IsValid(widget) && PortraitVisible(*widget) && widget->GetCachedGeometry().IsUnderLocation(cursor))
		{
			return true;
		}
	}
	for (auto const& name : {TEXT("PlayerPanel"),TEXT("CurrencyBar"),TEXT("Minimap"),TEXT("QuestPanel"),TEXT("PartyPanel"),TEXT("ChatPanel")})
	{
		auto const widget=_paths[name];
		if (PortraitVisible(*widget) && widget->GetCachedGeometry().IsUnderLocation(cursor))
		{
			return true;
		}
	}
	auto const menu=_portraitWidgets[TEXT("Menu")];
	return (PortraitVisible(*_joystick) && _joystick->GetCachedGeometry().IsUnderLocation(cursor)) ||
		(PortraitVisible(*menu) && menu->GetCachedGeometry().IsUnderLocation(cursor));
}

void UTestLevelHUDWidget::UpdatePortraitQuestSummary()
{
	if (!_portraitApplied || _portraitQuestOpen)
	{
		return;
	}
	for (int32 index=0; index<3; ++index)
	{
		auto const text=_labels[FString::Printf(TEXT("QuestPanel/Rows/Quest_%d/Description"),index)]->GetText().ToString();
		if (!text.StartsWith(TEXT("완료")))
		{
			SetLabel(TEXT("QuestPanel/Header/Label"),TEXT("훈련 · ")+text);
			return;
		}
	}
	SetLabel(TEXT("QuestPanel/Header/Label"),TEXT("훈련 완료"));
}

void UTestLevelHUDWidget::ApplyPortraitHud()
{
	if (!IsValid(_portraitLayer) || _lastViewport.Y<=_lastViewport.X || _lastViewport.X<=0)
	{
		return;
	}
	if (!_portraitApplied)
	{
		_portraitQuestTitle=_labels[TEXT("QuestPanel/Header/Label")]->GetText();
	}
	_portraitApplied=true;
	_portraitMenuAction->_method=TEXT("PortraitMenu");
	auto const canvas = GetHudCanvasSize(_lastViewport, true);
	auto const width = canvas.X / PortraitUnit;
	auto const height = canvas.Y / PortraitUnit;
	auto const right = width - 390.0;
	_designSize->SetWidthOverride(canvas.X);
	_designSize->SetHeightOverride(height*PortraitUnit);
	PlacePortraitWidget(*_portraitLayer,{0,0},{width,height},90);
	_portraitLayer->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	auto const place=[this](FString const& path,FVector2D const position,FVector2D const size,float const font=0)
	{
		PlacePortraitPath(path,position,size,font);
	};
	auto const custom=[this](FString const& name,FVector2D const position,FVector2D const size,bool const shown=true)
	{
		auto const widget=_portraitWidgets[name];
		PlacePortraitWidget(*widget,position,size);
		widget->SetVisibility(shown ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	};
	place(TEXT("PlayerPanel"),{19,24},{186,56});
	place(TEXT("PlayerPanel/Portrait"),{4,4},{44,44},27);
	place(TEXT("PlayerPanel/PortraitFrame"),{4,4},{44,44});
	place(TEXT("PlayerPanel/Name"),{54,3},{124,19},12);
	place(TEXT("PlayerPanel/LevelBadge"),{34,34},{20,20});
	place(TEXT("PlayerPanel/LevelBadge/Level"),{0,0},{20,20},10);
	_labels[TEXT("PlayerPanel/LevelBadge/Level")]->SetColorAndOpacity(FLinearColor::White);
	TObjectPtr<UImage> const levelBadge=Cast<UImage>(WidgetTree->FindWidget(PortraitImageName(TEXT("PlayerPanel/LevelBadge"))));
	if (IsValid(levelBadge))
	{
		levelBadge->SetBrush(FSlateRoundedBoxBrush(Navy,10*PortraitUnit,Gold,PortraitUnit));
	}
	for (auto const& name : {TEXT("TitleBackground"),TEXT("Title"),TEXT("ExperiencePreview"),TEXT("ExperienceValuePreview"),TEXT("AttackStatIcon"),TEXT("AttackStatPreview"),TEXT("DefenseStatIcon"),TEXT("DefenseStatPreview"),TEXT("SampleNote"),TEXT("HealthIcon"),TEXT("ManaIcon"),TEXT("Buff0"),TEXT("Buff1"),TEXT("Buff2"),TEXT("Buff3"),TEXT("Buff4")})
	{
		SetShown(FString(TEXT("PlayerPanel/"))+name,false);
	}
	for (auto const& kind : {TEXT("Health"),TEXT("ManaPreview")})
	{
		auto const health=FString(kind)==TEXT("Health");
		auto const base=FString(TEXT("PlayerPanel/"))+kind;
		place(base,{56,health ? 23.0:38.0},{120,10});
		place(base+TEXT("/Background"),{0,0},{120,10});
		place(base+TEXT("/FillArea"),{0,0},{120,10});
	}
	place(TEXT("PlayerPanel/HealthValue"),{58,22},{116,12},8);
	place(TEXT("PlayerPanel/ManaValuePreview"),{58,37},{116,12},8);
	place(TEXT("CurrencyBar"),{19,81},{186,23});
	for (int32 index=0; index<3; ++index)
	{
		place(FString::Printf(TEXT("CurrencyBar/Icon%d"),index),{5+index*62.0,4},{15,15},12);
		place(FString::Printf(TEXT("CurrencyBar/Value%d"),index),{24+index*62.0,3},{37,18},11);
	}
	place(TEXT("Minimap"),{272+right,21},{100,80});
	place(TEXT("Minimap/MapMask"),{0,0},{80,80});
	place(TEXT("Minimap/Frame"),{0,0},{80,80});
	place(TEXT("Minimap/MapMask/ForestPreview"),{13,15},{20,20});
	place(TEXT("Minimap/MapMask/LakePreview"),{43,45},{20,20});
	place(TEXT("Minimap/MapMask/PlayerPointer"),{31,32},{17,17},12);
	place(TEXT("Minimap/MapMask/North"),{31,3},{18,14},11);
	SetShown(TEXT("Minimap/MapHint"),false);
	SetShown(TEXT("Minimap/CameraPreview"),true);
	SetShown(TEXT("BossPreview"),false);
	place(TEXT("QuestPanel"),{19,149},{212,_portraitQuestOpen ? 213.0:28.0});
	place(TEXT("QuestPanel/Header"),{0,0},{212,28});
	place(TEXT("QuestPanel/Header/Label"),{7,3},{198,22},11);
	place(TEXT("QuestPanel/Rows"),{6,34},{200,174});
	SetShown(TEXT("QuestPanel/Rows"),_portraitQuestOpen);
	if (_portraitQuestOpen)
	{
		SetLabel(TEXT("QuestPanel/Header/Label"),TEXT("초급 전투 훈련 · 접기"));
	}
	else
	{
		UpdatePortraitQuestSummary();
	}
	for (int32 index=0; index<3; ++index)
	{
		auto const base=FString::Printf(TEXT("QuestPanel/Rows/Quest_%d"),index);
		place(base,{0,index*32.0},{200,28});
		place(base+TEXT("/Icon"),{2,5},{16,18},11);
		place(base+TEXT("/Description"),{22,3},{158,22},9);
		place(base+TEXT("/Arrow"),{182,4},{16,20},11);
	}
	place(TEXT("QuestPanel/Rows/QuestHint"),{0,101},{200,22},8);
	PlacePortraitWidget(*_questActionButton,{0,131},{96,34});
	PlacePortraitWidget(*_questRetryButton,{102,131},{96,34});
	place(TEXT("PartyPanel"),{19,_portraitQuestOpen ? 369.0:188.0},{_portraitPartyOpen ? 240.0:85.0,_portraitPartyOpen ? 140.0:22.0});
	place(TEXT("PartyPanel/PartyIcon"),{4,4},{14,14},11);
	place(TEXT("PartyPanel/Header"),{20,0},{_portraitPartyOpen ? 210.0:62.0,22});
	place(TEXT("PartyPanel/Header/Label"),{0,1},{_portraitPartyOpen ? 207.0:60.0,20},9);
	place(TEXT("PartyPanel/Members"),{6,28},{228,106});
	SetShown(TEXT("PartyPanel/Members"),_portraitPartyOpen);
	for (int32 index=0; index<3; ++index)
	{
		place(FString::Printf(TEXT("PartyPanel/Members/Name%d"),index),{0,index*32.0},{70,26},10);
		for (auto const& kind : {TEXT("HP"),TEXT("MP")})
		{
			auto const base=FString::Printf(TEXT("PartyPanel/Members/%s%d"),kind,index);
			place(base,{74,index*32.0+(FString(kind)==TEXT("HP") ? 4:17)},{150,8});
			place(base+TEXT("/Background"),{0,0},{150,8});
			place(base+TEXT("/FillArea"),{0,0},{150,8});
		}
	}
	place(TEXT("ItemBar"),{19,height-237},{136,44});
	for (int32 index=1; index<=5; ++index)
	{
		auto const base=FString::Printf(TEXT("ItemBar/Slot%d"),index);
		place(base,{index<=2 ? (index-1)*50.0:(index-3)*50.0,index<=2 ? 0.0:-50.0},{44,44});
		SetShown(base,index<=2 || _portraitItemsOpen);
		place(base+TEXT("/ItemIcon"),{6,4},{32,32},25);
		place(base+TEXT("/Hotkey"),{0,0},{0,0});
		SetShown(base+TEXT("/Hotkey"),false);
		place(base+TEXT("/Quantity"),{25,28},{17,14},10);
	}
	custom(TEXT("Items"),{120,height-234},{34,34},!_portraitChatOpen && !_portraitMenuOpen);
	place(TEXT("ItemBar/SetSelector"),{0,-86},{144,30});
	place(TEXT("ItemBar/SetSelector/Label"),{4,2},{136,26},11);
	SetShown(TEXT("ItemBar/SetSelector"),_portraitItemsOpen);
	place(TEXT("ItemBar/SetPopup"),{0,-170},{144,80});
	for (int32 index=1; index<=2; ++index)
	{
		auto const base=FString::Printf(TEXT("ItemBar/SetPopup/Set%d"),index);
		place(base,{4,4+(index-1)*36.0},{136,32});
		place(base+TEXT("/Label"),{2,2},{132,28},11);
	}
	if (!_portraitItemsOpen)
	{
		SetShown(TEXT("ItemBar/SetPopup"),false);
	}
	place(TEXT("CombatControls"),{0,0},{width,height});
	for (int32 index=0; index<5; ++index)
	{
		auto const base=FString::Printf(TEXT("CombatControls/Skill%d"),index);
		auto const position=index<3 ? FVector2D(230+right+index*51,height-225):FVector2D(255+right+(index-3)*51,height-175);
		place(base,position,{44,44});
		place(base+TEXT("/Frame"),{0,0},{44,44});
		place(base+TEXT("/Icon"),{7,6},{30,30},24);
		place(base+TEXT("/Cooldown"),{0,0},{44,44},13);
		SetShown(base+TEXT("/Keycap"),false);
	}
	place(TEXT("CombatControls/AttackPreview"),{298+right,height-122},{78,78});
	place(TEXT("CombatControls/AttackPreview/Frame"),{0,0},{78,78});
	place(TEXT("CombatControls/AttackPreview/Swords"),{16,12},{46,46},35);
	SetShown(TEXT("CombatControls/AttackPreview/Label"),false);
	SetShown(TEXT("CombatControls/AttackPreview/Hint"),false);
	PlacePortraitWidget(*_joystick,{15,height-183},{116,116},10);
	TObjectPtr<UCanvasPanelSlot> const handle=CastChecked<UCanvasPanelSlot>(_joystickHandle->Slot);
	handle->SetAnchors(FAnchors(.5F,.5F));
	handle->SetAlignment(FVector2D(.5F,.5F));
	handle->SetPosition(FVector2D::ZeroVector);
	handle->SetSize(FVector2D(38*PortraitUnit));
	TObjectPtr<UImage> const joystickBackground=Cast<UImage>(WidgetTree->FindWidget(TEXT("JoystickBackground")));
	if (IsValid(joystickBackground))
	{
			joystickBackground->SetBrush(FSlateRoundedBoxBrush(FLinearColor(.012F,.022F,.01F,.55F),58*PortraitUnit,FLinearColor(.8F,.84F,.65F,.45F),PortraitUnit));
	}
	_joystickHandle->SetBrush(FSlateRoundedBoxBrush(FLinearColor(.65F,.69F,.55F,.25F),19*PortraitUnit,FLinearColor(.8F,.83F,.7F,.55F),PortraitUnit));
	custom(TEXT("Chat"),{14,height-40},{width-28,28},!_portraitChatOpen);
	custom(TEXT("CloseChat"),{14,height-286},{width-28,30},_portraitChatOpen);
	place(TEXT("ChatPanel"),{14,height-252},{362,240});
	SetShown(TEXT("ChatPanel"),_portraitChatOpen);
	for (int32 index=0; index<4; ++index)
	{
		auto const tab=FString::Printf(TEXT("ChatPanel/Tab%d"),index);
		place(tab,{index*90.0,4},{90,28});
		place(tab+TEXT("/Label"),{0,1},{90,26},11);
		auto const emoji=FString::Printf(TEXT("ChatPanel/Emoji%d"),index);
		place(emoji,{8+index*36.0,164},{30,30});
		place(emoji+TEXT("/Icon"),{0,0},{30,30},23);
	}
	place(TEXT("ChatPanel/ChatPreview"),{8,38},{346,118});
	place(TEXT("ChatPanel/ChatInputPreview"),{8,204},{346,28});
	place(TEXT("ChatPanel/ChatInputPreview/Label"),{4,1},{338,26},11);
	// 펼친 창 아래의 전투·이동 버튼은 함께 숨겨 겹침과 오입력을 막는다.
	auto const controlsVisible=!_portraitChatOpen && !_portraitMenuOpen;
	SetShown(TEXT("CombatControls"),controlsVisible);
	SetShown(TEXT("ItemBar"),controlsVisible);
	_joystick->SetVisibility(controlsVisible && _cameraHiddenPanels.IsEmpty() ? ESlateVisibility::SelfHitTestInvisible:ESlateVisibility::Hidden);
	custom(TEXT("Menu"),{154+right,154},{220,252},_portraitMenuOpen);
	place(TEXT("TopMenu"),{336+right,110},{38,38});
	place(TEXT("Minimap/CameraPreview"),{-40,2},{34,34});
	place(TEXT("Minimap/CameraPreview/Icon"),{5,5},{24,24});
	place(TEXT("Minimap/CameraPreview/Frame"),{0,0},{34,34});
	place(TEXT("TopMenu/Menu_3"),{0,0},{38,38});
	place(TEXT("TopMenu/Menu_3/Icon"),{5,5},{28,28},24);
	TObjectPtr<UImage> const menuImage=Cast<UImage>(WidgetTree->FindWidget(PortraitImageName(TEXT("TopMenu/Menu_3"))));
	if (IsValid(menuImage))
	{
		menuImage->SetBrush(FSlateRoundedBoxBrush(Navy,19*PortraitUnit,Gold,PortraitUnit));
	}
	for (int32 index=0; index<3; ++index)
	{
		auto const base=FString::Printf(TEXT("TopMenu/Menu_%d"),index);
		auto const panel=_paths[base];
		if (panel->GetParent()!=_portraitWidgets[TEXT("Menu")])
		{
			panel->RemoveFromParent();
			CastChecked<UCanvasPanel>(_portraitWidgets[TEXT("Menu")])->AddChildToCanvas(panel);
		}
		place(base,{8+index*68.0,8},{44,44});
		place(base+TEXT("/Icon"),{6,6},{32,32},23);
		place(base+TEXT("/NotificationBadge"),{30,0},{14,14});
		place(base+TEXT("/NotificationBadge/Count"),{0,0},{14,14},8);
	}
	for (auto const& name : {TEXT("Camera"),TEXT("Graphics"),TEXT("TOD"),TEXT("Direction")})
	{
		_portraitWidgets[name]->SetVisibility(ESlateVisibility::Collapsed);
	}
	TArray<FString> const entries={TEXT("Screenshot"),TEXT("Pause")};
	for (int32 index=0; index<entries.Num(); ++index)
	{
		custom(entries[index],{8+(index%2)*104.0,60+(index/2)*36.0},{100,32});
	}
	for (int32 index=0; index<3; ++index)
	{
		auto const button=_targetButtons[index];
		if (button->GetParent()!=_portraitWidgets[TEXT("Menu")])
		{
			button->RemoveFromParent();
			CastChecked<UCanvasPanel>(_portraitWidgets[TEXT("Menu")])->AddChildToCanvas(button);
		}
		PlacePortraitWidget(*button,{8,index*36.0+100},{204,32});
	}
	for (auto const& name : {TEXT("CombatControls/Jump"),TEXT("CombatControls/AutoBattlePreview")})
	{
		auto const panel=_paths[name];
		if (panel->GetParent()!=_portraitWidgets[TEXT("Menu")])
		{
			panel->RemoveFromParent();
			CastChecked<UCanvasPanel>(_portraitWidgets[TEXT("Menu")])->AddChildToCanvas(panel);
		}
	}
	place(TEXT("CombatControls/Jump"),{8,212},{100,30});
	custom(TEXT("Character"),{112,212},{100,30});
	place(TEXT("CombatControls/Jump/Label"),{2,2},{96,26},10);
	place(TEXT("CombatControls/AutoBattlePreview"),{112,212},{100,30});
	place(TEXT("CombatControls/AutoBattlePreview/Label"),{0,3},{100,24},9);
	SetShown(TEXT("CombatControls/AutoBattlePreview/Track"),false);
	SetShown(TEXT("CombatControls/AutoBattlePreview/Indicator"),false);
    PlacePortraitWidget(*_styleIndicator,{19,108},{212,30},50);
    _styleIndicator->SetVisibility(ESlateVisibility::HitTestInvisible);
	_targetHint->SetVisibility(ESlateVisibility::Collapsed);
	TArray<FString> const settings={TEXT("CameraSettingsEntry"),TEXT("TODSettingsEntry"),TEXT("GraphicsSettingsEntry")};
	for (int32 index=0; index<settings.Num(); ++index)
	{
		TObjectPtr<UButton> const button=Cast<UButton>(WidgetTree->FindWidget(FName(*settings[index])));
		if (IsValid(button))
		{
			PlacePortraitWidget(*button,{26+right*.5+index*106.0,0},{100,22},76);
			button->SetVisibility(ESlateVisibility::Visible);
			TObjectPtr<UTextBlock> const label=Cast<UTextBlock>(button->GetContent());
			auto font=label->GetFont();
			font.Size=FMath::RoundToInt(12*PortraitUnit*.75F);
			label->SetFont(font);
		}
	}
	PlacePortraitWidget(*_questNotice,{19,180},{352,26},100);
	// 별도로 추가한 세로 조작 UI와 같은 부모 아래에 두어 팝업의 표시 순서를 보장한다.
	if (_paths[TEXT("PopupLayer")]->GetParent() != _root)
	{
		_paths[TEXT("PopupLayer")]->RemoveFromParent();
		_root->AddChildToCanvas(_paths[TEXT("PopupLayer")]);
	}
	place(TEXT("PopupLayer"),{0,0},{width,height});
	CastChecked<UCanvasPanelSlot>(_paths[TEXT("PopupLayer")]->Slot)->SetZOrder(300);
	place(TEXT("PopupLayer/Scrim"),{0,0},{width,height});
	LayoutPopup();
	// 주요 패널·조작 버튼은 공통 배율로 제한하고 작은 글꼴은 항목별로 제한한다.
	auto ratio = 1.0F;
	for (auto const& name : {TEXT("PlayerPanel"), TEXT("Minimap"), TEXT("CombatControls/Skill0"), TEXT("CombatControls/AttackPreview")})
	{
		auto const widget = _paths[name];
		auto const original = _portraitSlots[widget]._layout.Offsets;
		auto const size = CastChecked<UCanvasPanelSlot>(widget->Slot)->GetSize();
		auto const transform = _portraitTransforms[widget].Scale;
		ratio = FMath::Max(ratio, float(size.X / FMath::Max(original.Right * transform.X, 1.0)));
	}
	auto const originalJoystick = _portraitSlots[_joystick]._layout.Offsets.Right;
	ratio = FMath::Max(ratio, float(116 * PortraitUnit / FMath::Max(originalJoystick, 1.0)));
	if (ratio > _portraitSizeRatio + .001F)
	{
		_portraitSizeRatio = ratio;
		ApplyPortraitHud();
		return;
	}
	for (auto const& entry : _portraitFonts)
	{
		auto font = entry.Key->GetFont();
		auto const maximum = FMath::Max(1, FMath::FloorToInt(entry.Value.Size * _portraitSizeRatio));
		if (font.Size > maximum)
		{
			font.Size = maximum;
			entry.Key->SetFont(font);
		}
	}
	if (IsValid(_screenshotMenuButton))
	{
		TObjectPtr<UTextBlock> const label = CastChecked<UTextBlock>(_screenshotMenuButton->GetContent());
		label->SetFont(_labels[TEXT("PopupLayer/Dialog/Close/Label")]->GetFont());
	}
	ResetJoystick();
}

void UTestLevelHUDWidget::VerifyPortraitHud(float const deltaSeconds)
{
#if !UE_BUILD_SHIPPING
	_portraitCheckTime+=deltaSeconds;
	if (_portraitCheckTime<2 || !IsValid(_portraitLayer))
	{
		return;
	}
	_portraitCheckTime=0;
	auto const record=[this](bool const passed,FString const& label)
	{
		auto const item=MakeShared<FJsonObject>();
		item->SetBoolField(TEXT("passed"),passed);
		item->SetStringField(TEXT("label"),label);
		_portraitChecks.Add(MakeShared<FJsonValueObject>(item));
	};
	auto const capture=[](FString const& name)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("PortraitHudVerification")/(name+TEXT(".png")),true,false);
	};
	auto const checkLandscape=[this,&record]()
	{
		record(!_portraitApplied && _designSize->GetWidthOverride()==_designWidth,TEXT("가로 디자인 너비 유지"));
		record(_portraitLayer->GetVisibility()==ESlateVisibility::Collapsed,TEXT("가로에서는 추가 세로 UI 숨김"));
		for (auto const& name : {TEXT("PlayerPanel"),TEXT("CurrencyBar"),TEXT("TopMenu"),TEXT("QuestPanel"),TEXT("PartyPanel"),TEXT("Minimap"),TEXT("ChatPanel"),TEXT("ItemBar"),TEXT("CombatControls")})
		{
			auto const widget=_paths[name];
			TObjectPtr<UCanvasPanelSlot> const slot=CastChecked<UCanvasPanelSlot>(widget->Slot);
			auto const saved=_portraitSlots[widget];
			record(widget->GetParent()==_portraitParents[widget] && slot->GetLayout().Offsets==saved._layout.Offsets &&
				slot->GetAnchors().Minimum.Equals(saved._layout.Anchors.Minimum) && slot->GetAnchors().Maximum.Equals(saved._layout.Anchors.Maximum),
				FString(name)+TEXT(" 가로 원본 배치 유지"));
		}
		record(_portraitMenuAction->_method==TEXT("TogglePause"),TEXT("가로 원본 메뉴 동작 유지"));
		record(_joystick->GetCachedGeometry().GetLocalSize().Equals(FVector2D(252)),TEXT("가로 조이스틱 20% 확대"));
		record(_labels[TEXT("PlayerPanel/Name")]->GetFont().Size==_portraitFonts[_labels[TEXT("PlayerPanel/Name")]].Size,TEXT("가로 원본 글꼴 크기 유지"));
	};
	auto const checkPortrait=[this,&record]()
	{
		auto const bounds=[](UWidget const& widget)
		{
			auto const& geometry=widget.GetCachedGeometry();
			auto const start=geometry.LocalToAbsolute(FVector2D::ZeroVector);
			auto const end=geometry.LocalToAbsolute(geometry.GetLocalSize());
			return FSlateRect(start.X,start.Y,end.X,end.Y);
		};
		auto const intersects=[](FSlateRect const& a,FSlateRect const& b)
		{
			return a.Left<b.Right && a.Right>b.Left && a.Top<b.Bottom && a.Bottom>b.Top;
		};
		auto const attack=bounds(*_paths[TEXT("CombatControls/AttackPreview")]);
		record(_portraitApplied && _designSize->GetWidthOverride()>=1080,TEXT("세로 전용 디자인 너비 적용"));
		auto const referenceScale = _hudReferenceLongSide / _designWidth;
		auto const actualScale = _hudPixelSize.X / FMath::Max(_root->GetCachedGeometry().GetLocalSize().X, 1.0);
		record(actualScale * _portraitSizeRatio <= referenceScale + .02F, TEXT("세로 HUD 확대는 가로 전체화면 상한 이내"));
		for (auto const& entry : _portraitFonts)
		{
			if (PortraitVisible(*entry.Key) && entry.Value.Size > 0)
			{
				record(entry.Key->GetFont().Size * actualScale <= entry.Value.Size * referenceScale + 1.0F,
					entry.Key->GetName() + TEXT(" 글꼴 표시 크기 상한"));
			}
		}
		record(!intersects(attack,bounds(*_portraitWidgets[TEXT("Chat")])),TEXT("공격 버튼과 한 줄 채팅 분리"));
		for (int32 index=0; index<5; ++index)
		{
			record(!intersects(attack,bounds(*_paths[FString::Printf(TEXT("CombatControls/Skill%d"),index)])),FString::Printf(TEXT("공격과 스킬 %d 영역 분리"),index));
		}
		record(_paths[TEXT("CombatControls/AttackPreview/Label")]->GetVisibility()==ESlateVisibility::Collapsed,TEXT("공격 버튼은 아이콘으로 표시"));
		record(!PortraitVisible(*_targetButtons[0]),TEXT("주목 부가 조작은 메뉴에 배치"));
		record(_cameraSettingsScale->GetVisibility()==ESlateVisibility::Collapsed,TEXT("세로 기본 화면에서 카메라 손잡이 숨김"));
		record(_paths[TEXT("ItemBar/Slot1")]->IsVisible() && _paths[TEXT("ItemBar/Slot2")]->IsVisible(),TEXT("퀵슬롯 두 개 기본 표시"));
		record(_paths[TEXT("ItemBar/Slot5")]->GetVisibility()==ESlateVisibility::Collapsed,TEXT("나머지 퀵슬롯 기본 접힘"));
		record(!PortraitVisible(*_paths[TEXT("QuestPanel/Rows")]) && !PortraitVisible(*_paths[TEXT("PartyPanel/Members")]),TEXT("의뢰·파티 기본 요약"));
		auto const center=_root->GetCachedGeometry().LocalToAbsolute(_root->GetCachedGeometry().GetLocalSize()*.5);
		record(!PortraitBlocksWorld(center),TEXT("세로 중앙의 빈 영역은 월드 입력 허용"));
	};
	if (_portraitCheckStep==0)
	{
		auto const small = FDisplayWindowPolicy::HudCanvas({648,1152},1080,1);
		auto const large = FDisplayWindowPolicy::HudCanvas({2160,3840},1080,1);
		auto const taller = FDisplayWindowPolicy::HudCanvas({2160,4669},1080,1);
		record(small.Equals({1080,1920}), TEXT("작은 세로 창은 기존 화면 맞춤 유지"));
		record(large.Equals({2160,3840}) && taller.X == large.X && taller.Y > large.Y, TEXT("큰 세로 화면은 배율 상한 후 캔버스만 확장"));
		auto const wide = FDisplayWindowPolicy::HudCanvas({5120,1440},2340,3840.0F/2340.0F);
		record(FMath::IsNearlyEqual(5120.0/wide.X,3840.0/2340.0,.001), TEXT("가로 확대에도 동일한 배율 상한 적용"));
		ApplyDisplayMode(false,false);
	}
	else if (_portraitCheckStep==1)
	{
		checkLandscape();
		capture(TEXT("LandscapeBefore"));
	}
	else if (_portraitCheckStep==2)
	{
		ApplyDisplayMode(true,false);
	}
	else if (_portraitCheckStep==3)
	{
		checkPortrait();
		capture(TEXT("Portrait9x16"));
	}
	else if (_portraitCheckStep==4)
	{
		auto const window=GEngine->GameViewport->GetWindow();
		auto const size=window->GetClientSizeInScreen();
		window->Resize(FVector2D(size.Y*853.0/1844,size.Y));
	}
	else if (_portraitCheckStep==5)
	{
		checkPortrait();
		capture(TEXT("PortraitReferenceRatio"));
	}
	else if (_portraitCheckStep==6)
	{
		ExecuteAction(TEXT("PortraitMenu"),TEXT(""),0);
	}
	else if (_portraitCheckStep==7)
	{
		record(PortraitVisible(*WidgetTree->FindWidget(TEXT("CameraSettingsEntry"))) && PortraitVisible(*WidgetTree->FindWidget(TEXT("GraphicsSettingsEntry"))),TEXT("세로 상단에서 설정 패널 접근"));
		record(!PortraitVisible(*_paths[TEXT("CombatControls")]) && !PortraitVisible(*_joystick),TEXT("메뉴 뒤의 조작 버튼 겹침 방지"));
		capture(TEXT("PortraitMenu"));
	}
	else if (_portraitCheckStep==8)
	{
		ExecuteAction(TEXT("PortraitMenu"),TEXT(""),0);
		ExecuteAction(TEXT("PortraitChat"),TEXT(""),0);
	}
	else if (_portraitCheckStep==9)
	{
		record(PortraitVisible(*_paths[TEXT("ChatPanel")]) && !PortraitVisible(*_joystick),TEXT("채팅 기록 펼침과 뒤쪽 이동 UI 숨김"));
		capture(TEXT("PortraitChat"));
	}
	else if (_portraitCheckStep==10)
	{
		ExecuteAction(TEXT("PortraitChat"),TEXT(""),0);
		ExecuteAction(TEXT("PortraitItems"),TEXT(""),0);
		ExecuteAction(TEXT("ToggleQuests"),TEXT(""),0);
	}
	else if (_portraitCheckStep==11)
	{
		record(PortraitVisible(*_paths[TEXT("ItemBar/Slot5")]) && PortraitVisible(*_paths[TEXT("QuestPanel/Rows")]),TEXT("추가 퀵슬롯과 의뢰 상세 접근"));
		capture(TEXT("PortraitDetails"));
	}
	else if (_portraitCheckStep==12)
	{
		auto const size=_joystick->GetCachedGeometry().GetLocalSize();
		auto const position=_joystick->GetCachedGeometry().LocalToAbsolute(size*.5+FVector2D(.7,0)*(size.X*61/210));
		auto const event=FPointerEvent(FSlateApplication::CursorPointerIndex,position,position,TSet<FKey>{EKeys::LeftMouseButton},EKeys::LeftMouseButton,0,FModifierKeysState());
		record(NativeOnMouseButtonDown(GetCachedGeometry(),event).IsEventHandled() && !_joystickValue.IsNearlyZero(),TEXT("세로 조이스틱 크기와 입력 반경 연결"));
		NativeOnMouseButtonUp(GetCachedGeometry(),event);
		record(_joystickValue.IsNearlyZero(),TEXT("조이스틱 해제 후 이동 입력 초기화"));
	}
	else if (_portraitCheckStep==13)
	{
		CastChecked<UButton>(WidgetTree->FindWidget(TEXT("GraphicsSettingsEntry")))->OnClicked.Broadcast();
	}
	else if (_portraitCheckStep==14)
	{
		record(_portraitLayer->GetVisibility()==ESlateVisibility::Collapsed,TEXT("세로 그래픽 설정 위로 채팅·더보기 UI가 겹치지 않음"));
		ToggleGraphicsSettings();
	}
	else if (_portraitCheckStep==15)
	{
		CastChecked<UButton>(WidgetTree->FindWidget(TEXT("CameraSettingsEntry")))->OnClicked.Broadcast();
	}
	else if (_portraitCheckStep==16)
	{
		record(_portraitLayer->GetVisibility()==ESlateVisibility::Collapsed && _cameraSettingsExpanded,TEXT("세로 상단 카메라 버튼으로 패널 열기"));
		CastChecked<UButton>(_cameraSettings->WidgetTree->FindWidget(TEXT("ToggleCameraSettings")))->OnClicked.Broadcast();
	}
	else if (_portraitCheckStep==17)
	{
		ApplyDisplayMode(false,false);
	}
	else if (_portraitCheckStep==18)
	{
		checkLandscape();
		capture(TEXT("LandscapeRestored"));
	}
	else
	{
		auto const report=MakeShared<FJsonObject>();
		auto passed=true;
		for (auto const& item : _portraitChecks)
		{
			passed&=item->AsObject()->GetBoolField(TEXT("passed"));
		}
		report->SetBoolField(TEXT("passed"),passed);
		report->SetNumberField(TEXT("checks"),_portraitChecks.Num());
		report->SetArrayField(TEXT("results"),_portraitChecks);
		FString text;
		FJsonSerializer::Serialize(report,TJsonWriterFactory<>::Create(&text));
		FFileHelper::SaveStringToFile(text,*(FPaths::ProjectSavedDir()/TEXT("PortraitHudVerification.json")));
		UKismetSystemLibrary::QuitGame(this,GetOwningPlayer(),EQuitPreference::Quit,false);
	}
	++_portraitCheckStep;
#endif
}

void UTestLevelHUDWidget::VerifyHudScale(float const deltaSeconds)
{
#if !UE_BUILD_SHIPPING
	_hudScaleCheckTime += deltaSeconds;
	if (_hudScaleCheckTime < 4 || !GEngine || !GEngine->GameViewport)
	{
		return;
	}
	_hudScaleCheckTime = 0;
	auto const window = GEngine->GameViewport->GetWindow();
	if (!window.IsValid())
	{
		return;
	}
	FDisplayMetrics metrics;
	FDisplayMetrics::RebuildDisplayMetrics(metrics);
	auto primary = FMonitorInfo();
	auto secondary = FMonitorInfo();
	for (auto const& monitor : metrics.MonitorInfo)
	{
		if (monitor.bIsPrimary)
		{
			primary = monitor;
		}
		else if (monitor.DisplayRect.Bottom - monitor.DisplayRect.Top > monitor.DisplayRect.Right - monitor.DisplayRect.Left)
		{
			secondary = monitor;
		}
	}
	auto const record = [this](bool const passed, FString const& label, double const value = 0, double const limit = 0)
	{
		auto const item = MakeShared<FJsonObject>();
		item->SetBoolField(TEXT("passed"), passed);
		item->SetStringField(TEXT("label"), label);
		item->SetNumberField(TEXT("value"), value);
		item->SetNumberField(TEXT("limit"), limit);
		_hudScaleChecks.Add(MakeShared<FJsonValueObject>(item));
	};
	auto const move = [&window](FMonitorInfo const& monitor, FVector2D const size)
	{
		window->MoveWindowTo({double(monitor.WorkArea.Left + 20), double(monitor.WorkArea.Top + 20)});
		window->Resize(size);
	};

	auto const measure = [this, &record](bool const baseline)
	{
		int32 width = 0;
		int32 height = 0;
		GetOwningPlayer()->GetViewportSize(width, height);
		auto const pixelsPerAbsolute = width / FMath::Max(GetCachedGeometry().GetAbsoluteSize().X, 1.0);
		auto const rootScale = _root->GetCachedGeometry().GetAccumulatedLayoutTransform().GetScale() * pixelsPerAbsolute;
		for (auto const& name : {TEXT("PlayerPanel"), TEXT("Minimap"), TEXT("CombatControls/Skill0"), TEXT("CombatControls/AttackPreview"), TEXT("Joystick")})
		{
			TObjectPtr<UWidget> const widget = FString(name) == TEXT("Joystick") ? _joystick : _paths[name];
			auto const pixels = widget->GetCachedGeometry().GetAbsoluteSize().X * pixelsPerAbsolute;
			if (baseline)
			{
				_hudScaleBaseline.Add(name, pixels);
			}
			else
			{
				auto const limit = _hudScaleBaseline[name];
				record(pixels > 0 && pixels <= limit + 1, FString(name) + TEXT(" 실제 표시 너비 상한"), pixels, limit);
			}
		}
		for (auto const& entry : _portraitFonts)
		{
			auto const key = entry.Key->GetName();
			if (baseline)
			{
				_hudScaleBaseline.Add(key, entry.Value.Size * rootScale);
			}
			else if (entry.Key->IsVisible())
			{
				auto const pixels = entry.Key->GetFont().Size * rootScale;
				record(pixels <= _hudScaleBaseline[key] + 1, key + TEXT(" 글꼴 픽셀 상한"), pixels, _hudScaleBaseline[key]);
			}
		}
		record(width > 0 && height > 0, TEXT("실제 뷰포트 크기"), width, height);
		auto const partial = MakeShared<FJsonObject>();
		partial->SetArrayField(TEXT("results"), _hudScaleChecks);
		FString text;
		FJsonSerializer::Serialize(partial, TJsonWriterFactory<>::Create(&text));
		FFileHelper::SaveStringToFile(text, *(FPaths::ProjectSavedDir() / TEXT("HudScalePartial.json")));
	};
	if (_hudScaleCheckStep == 0)
	{
		window->ShowWindow();
		window->Restore();
		window->BringToFront(true);
		record(!primary.Name.IsEmpty() && !secondary.Name.IsEmpty(), TEXT("가로 주 모니터와 세로 보조 모니터 연결"));
		move(primary, {1200, 700});
	}
	else if (_hudScaleCheckStep == 1)
	{
		GEngine->GameViewport->HandleToggleFullscreenCommand();
	}
	else if (_hudScaleCheckStep == 2)
	{
		measure(true);
		GEngine->GameViewport->HandleToggleFullscreenCommand();
	}
	else if (_hudScaleCheckStep == 3)
	{
		move(secondary, {900, 1600});
	}
	else if (_hudScaleCheckStep == 4)
	{
		ApplyDisplayMode(true, false);
	}
	else if (_hudScaleCheckStep == 5)
	{
		record(window->GetPositionInScreen().X < 0 && _portraitApplied, TEXT("왼쪽 보조 모니터의 세로 창"));
		measure(false);
		GEngine->GameViewport->HandleToggleFullscreenCommand();
	}
	else if (_hudScaleCheckStep == 6)
	{
		record(window->GetPositionInScreen().X < 0 && _portraitApplied, TEXT("왼쪽 보조 모니터의 세로 전체화면"));
		measure(false);
		GEngine->GameViewport->HandleToggleFullscreenCommand();
	}
	else if (_hudScaleCheckStep == 7)
	{
		move(secondary, {650, 1150});
	}
	else if (_hudScaleCheckStep == 8)
	{
		measure(false);
		move(primary, {650, 1150});
	}
	else if (_hudScaleCheckStep == 9)
	{
		measure(false);
		move(secondary, {650, 1150});
	}
	else if (_hudScaleCheckStep == 10)
	{
		measure(false);
	}
	else
	{
		auto const report = MakeShared<FJsonObject>();
		auto passed = true;
		for (auto const& item : _hudScaleChecks)
		{
			passed &= item->AsObject()->GetBoolField(TEXT("passed"));
		}
		report->SetBoolField(TEXT("passed"), passed);
		report->SetNumberField(TEXT("checks"), _hudScaleChecks.Num());
		report->SetArrayField(TEXT("results"), _hudScaleChecks);
		FString text;
		FJsonSerializer::Serialize(report, TJsonWriterFactory<>::Create(&text));
		FFileHelper::SaveStringToFile(text, *(FPaths::ProjectSavedDir() / TEXT("HudScaleVerification.json")));
		UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
	}
	++_hudScaleCheckStep;
#endif
}
