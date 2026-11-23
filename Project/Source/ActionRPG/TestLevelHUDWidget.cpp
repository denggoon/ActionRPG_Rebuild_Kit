#include "TestLevelHUDWidget.h"
#include "RegionMapWidget.h"
#include "InputHelpWidget.h"
#include "TestLevelCharacter.h"
#include "ScreenshotModeComponent.h"
#include "CameraSettingsWidget.h"
#include "TimeOfDaySettingsWidget.h"
#include "TODColorPickerWidget.h"
#include "GraphicsSettingsWidget.h"
#include "GraphicsSettingsComponent.h"
#include "TimeOfDayController.h"
#include "WorldTimeSubsystem.h"
#include "EngineUtils.h"
#include "CameraSettingsPreset.h"
#include "HAL/FileManager.h"
#include "Components/Slider.h"
#include "Components/SpinBox.h"
#include "HighResScreenshot.h"
#include "Camera/CameraComponent.h"
#include "DisplayWindowPolicy.h"
#include "Engine/GameViewportClient.h"
#include "GenericPlatform/GenericApplication.h"
#include "Widgets/SWindow.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Kismet/KismetSystemLibrary.h"
#include "CharacterTargetingComponent.h"
#include "IdleVariationComponent.h"
#include "QuestProgressComponent.h"
#include "CharacterTargetingSettings.h"
#include "TargetableComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/RichTextBlock.h"
#include "Engine/DataTable.h"
#include "Engine/Font.h"
#include "Dom/JsonObject.h"
#include "Engine/Texture2D.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Styling/SlateTypes.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/CompositeFont.h"
#include "Input/Reply.h"
#include "Framework/Application/SlateApplication.h"
#include "UnityHudData.inl"

namespace
{
	FMonitorInfo CurrentMonitor(TSharedRef<SWindow> const& window)
	{
		FDisplayMetrics metrics;
		FDisplayMetrics::RebuildDisplayMetrics(metrics);
		FVector2D const position = window->GetPositionInScreen();
		FVector2D const size = window->GetSizeInScreen();
		auto selected = FMonitorInfo();
		auto bestArea = -1.0;
		for (auto const& monitor : metrics.MonitorInfo)
		{
			auto const& rect = monitor.DisplayRect;
			auto const width = FMath::Max(0.0, FMath::Min(position.X + size.X, double(rect.Right)) - FMath::Max(position.X, double(rect.Left)));
			auto const height = FMath::Max(0.0, FMath::Min(position.Y + size.Y, double(rect.Bottom)) - FMath::Max(position.Y, double(rect.Top)));
			auto const area = width * height;
			if (area > bestArea || (area == bestArea && monitor.bIsPrimary))
			{
				selected = monitor;
				bestArea = area;
			}
		}
		return selected;
	}

    FName HudName(FString const& kind, FString const& path)
    {
        return FName(*(kind + TEXT("_") + path.Replace(TEXT("/"), TEXT("__"))));
    }

    FSlateFontInfo HudFont(float const size)
    {
        TObjectPtr<UFont> const font = LoadObject<UFont>(nullptr, TEXT("/Game/UI/Fonts/F_NanumGothic.F_NanumGothic"));
        return FSlateFontInfo(font, size);
    }

	FVector2D Vector(TSharedPtr<FJsonObject> const& object, FString const& key)
	{
		auto const& values = object->GetArrayField(key);
		return FVector2D(values[0]->AsNumber(), values[1]->AsNumber());
	}
	FLinearColor Color(TSharedPtr<FJsonObject> const& object)
	{
		auto const& c = object->GetArrayField(TEXT("color"));
		// Unity의 UI 색은 감마 공간 값이므로 Slate의 선형 색으로 변환한다.
		return FLinearColor::FromSRGBColor(FColor(FMath::RoundToInt(c[0]->AsNumber()*255), FMath::RoundToInt(c[1]->AsNumber()*255), FMath::RoundToInt(c[2]->AsNumber()*255), FMath::RoundToInt(c[3]->AsNumber()*255)));
	}
	FSlateBrush Brush(FString const& name, FLinearColor const tint, bool const sliced = false)
	{
		FSlateBrush brush;
		TObjectPtr<UTexture2D> const texture = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Ported/TestLevel/UI/Icons/%s.%s"), *name, *name));
		brush.SetResourceObject(texture);
		brush.TintColor = tint;
		brush.DrawAs = sliced ? ESlateBrushDrawType::Box : ESlateBrushDrawType::Image;
		if (IsValid(texture))
		{
			brush.ImageSize = FVector2D(texture->GetSizeX(), texture->GetSizeY());
			// 원본 Shapes의 9분할 테두리를 유지한다.
			auto const border = name==TEXT("bar_white") ? 4.0F : 16.0F;
			brush.Margin = sliced ? FMargin(border/texture->GetSizeX(),border/texture->GetSizeY()) : FMargin(0);
		}
		return brush;
	}
	void Fill(UCanvasPanel& parent, UWidget& widget, int32 const order = 0)
	{
		TObjectPtr<UCanvasPanelSlot> const slot = Cast<UCanvasPanelSlot>(parent.AddChild(&widget));
		slot->SetAnchors(FAnchors(0,0,1,1));
		slot->SetOffsets(FMargin(0));
		slot->SetZOrder(order);
	}
	void Layout(UCanvasPanel& panel, TSharedPtr<FJsonObject> const& data)
	{
		TObjectPtr<UCanvasPanelSlot> const slot = Cast<UCanvasPanelSlot>(panel.Slot);
		auto const min = Vector(data,TEXT("anchorMin"));
		auto const max = Vector(data,TEXT("anchorMax"));
		auto const p = Vector(data,TEXT("position"));
		auto const s = Vector(data,TEXT("size"));
		auto const pivot = Vector(data,TEXT("pivot"));
		slot->SetAnchors(FAnchors(min.X,1-max.Y,max.X,1-min.Y));
		slot->SetAlignment(FVector2D(pivot.X,1-pivot.Y));
		slot->SetPosition(FVector2D(p.X,-p.Y));
		slot->SetSize(s);
		if (min != max)
		{
			slot->SetAlignment(FVector2D::ZeroVector);
			slot->SetOffsets(FMargin(p.X-s.X*pivot.X,-p.Y-s.Y*(1-pivot.Y),-p.X-s.X*(1-pivot.X),p.Y-s.Y*pivot.Y));
		}
		panel.SetRenderTransformPivot(FVector2D(pivot.X,1-pivot.Y));
		panel.SetRenderScale(Vector(data,TEXT("scale")));
		panel.SetVisibility(data->GetBoolField(TEXT("active")) ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UTestLevelHUDAction::Execute()
{
	if (IsValid(_owner))
	{
		_owner->ExecuteAction(_method,_argument,_index);
	}
}

UTestLevelHUDButton::UTestLevelHUDButton()
{
	InitIsFocusable(false);
}

void UTestLevelHUDWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    SetIsFocusable(false);
    _designerLayout = IsValid(WidgetTree->RootWidget);
    if (_designerLayout)
    {
        BindDesignerLayout();
    }
    else
    {
        BuildDefaultLayout();
    }
    BindActions();
    InitializeMaps();
    if (!IsDesignTime() && IsValid(GetOwningPlayer()))
    {
        TSubclassOf<UCameraSettingsWidget> const panelClass = LoadClass<UCameraSettingsWidget>(nullptr, TEXT("/Game/UI/HUD/WBP_CameraSettings.WBP_CameraSettings_C"));
        TSubclassOf<UCameraSettingsWidget> const fallbackClass = UCameraSettingsWidget::StaticClass();
        _cameraSettings = CreateWidget<UCameraSettingsWidget>(GetOwningPlayer(), panelClass ? panelClass : fallbackClass);
        if (IsValid(_cameraSettings))
        {
            _cameraSettings->_toggleRequested.BindUObject(this, &UTestLevelHUDWidget::ToggleCameraSettings);
            _cameraSettingsScale = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("CameraSettingsScale"));
            _cameraSettingsScale->SetStretch(EStretch::UserSpecified);
            TObjectPtr<UScaleBoxSlot> const content = CastChecked<UScaleBoxSlot>(_cameraSettingsScale->AddChild(_cameraSettings));
            content->SetHorizontalAlignment(HAlign_Fill);
            content->SetVerticalAlignment(VAlign_Fill);
            TObjectPtr<UCanvasPanelSlot> const slot = _root->AddChildToCanvas(_cameraSettingsScale);
            slot->SetAnchors(FAnchors(0, 0, 0, 1));
            slot->SetOffsets(FMargin(0, 24, UCameraSettingsWidget::_panelWidth + UCameraSettingsWidget::_handleWidth, 24));
            slot->SetZOrder(50);
            _cameraSettingsScale->SetRenderTranslation(FVector2D(-UCameraSettingsWidget::_panelWidth, 0));
        }
    }
    if (IsValid(_cameraSettings))
    {
        TObjectPtr<UTestLevelHUDButton> const button = WidgetTree->ConstructWidget<UTestLevelHUDButton>(UTestLevelHUDButton::StaticClass(), TEXT("CameraSettingsEntry"));
        TObjectPtr<UTextBlock> const label = WidgetTree->ConstructWidget<UTextBlock>();
        label->SetText(FText::FromString(TEXT("카메라 설정")));
        label->SetFont(HudFont(16));
        label->SetColorAndOpacity(FLinearColor(.95F,.8F,.4F));
        button->SetContent(label);
        button->SetBackgroundColor(FLinearColor(.012F,.022F,.04F));
        TObjectPtr<UCanvasPanelSlot> const slot = _root->AddChildToCanvas(button);
        slot->SetAnchors(FAnchors(.5F,0));
        slot->SetAlignment(FVector2D(.5F,0));
        slot->SetPosition(FVector2D(-180,10));
        slot->SetSize(FVector2D(170,42));
        slot->SetZOrder(76);
        button->OnClicked.AddDynamic(this,&UTestLevelHUDWidget::ToggleCameraSettings);
        _cameraSettingsScale->SetVisibility(ESlateVisibility::Collapsed);
    }
    if (!IsDesignTime() && IsValid(GetOwningPlayer()))
    {
        for (TActorIterator<ATimeOfDayController> controller(GetWorld()); controller; ++controller)
        {
            _todSettings = CreateWidget<UTimeOfDaySettingsWidget>(GetOwningPlayer());
            _todSettings->SetController(**controller);
            _todSettings->_closeRequested.BindUObject(this, &UTestLevelHUDWidget::ToggleTODSettings);
            TObjectPtr<UCanvasPanelSlot> const slot = _root->AddChildToCanvas(_todSettings);
            slot->SetAnchors(FAnchors(0, 0, 0, 1));
            slot->SetOffsets(FMargin(0, 24, UTimeOfDaySettingsWidget::_panelWidth, 24));
            slot->SetZOrder(70);
            _todSettings->SetVisibility(ESlateVisibility::Collapsed);
            TObjectPtr<UTestLevelHUDButton> const button = WidgetTree->ConstructWidget<UTestLevelHUDButton>(UTestLevelHUDButton::StaticClass(), TEXT("TODSettingsEntry"));
            TObjectPtr<UTextBlock> const label = WidgetTree->ConstructWidget<UTextBlock>();
            label->SetText(FText::FromString(TEXT("환경 · TOD")));
            TObjectPtr<UFont> const font = LoadObject<UFont>(nullptr, TEXT("/Game/UI/Fonts/F_NanumGothic.F_NanumGothic"));
            label->SetFont(FSlateFontInfo(font, 16));
            label->SetColorAndOpacity(FLinearColor(0.95F, 0.8F, 0.4F));
            button->SetContent(label);
            button->SetBackgroundColor(FLinearColor(0.012F, 0.022F, 0.04F));
            TObjectPtr<UCanvasPanelSlot> const buttonSlot = _root->AddChildToCanvas(button);
            buttonSlot->SetAnchors(FAnchors(0.5F, 0));
            buttonSlot->SetAlignment(FVector2D(0.5F, 0));
            buttonSlot->SetPosition(FVector2D(0, 10));
            buttonSlot->SetSize(FVector2D(170, 42));
            buttonSlot->SetZOrder(71);
            button->OnClicked.AddDynamic(this, &UTestLevelHUDWidget::ToggleTODSettings);
            break;
        }
    }
    if (!IsDesignTime() && IsValid(GetOwningPlayerPawn()))
    {
        TObjectPtr<UGraphicsSettingsComponent> const component = GetOwningPlayerPawn()->FindComponentByClass<UGraphicsSettingsComponent>();
        if (IsValid(component))
        {
            _graphicsSettings = CreateWidget<UGraphicsSettingsWidget>(GetOwningPlayer());
            _graphicsSettings->SetComponent(*component);
            _graphicsSettings->_closeRequested.BindUObject(this, &UTestLevelHUDWidget::ToggleGraphicsSettings);
            _graphicsSettingsScale = WidgetTree->ConstructWidget<UScaleBox>();
            _graphicsSettingsScale->SetStretch(EStretch::UserSpecified);
            TObjectPtr<UScaleBoxSlot> const content = CastChecked<UScaleBoxSlot>(_graphicsSettingsScale->AddChild(_graphicsSettings));
            content->SetHorizontalAlignment(HAlign_Fill);
            content->SetVerticalAlignment(VAlign_Fill);
            TObjectPtr<UCanvasPanelSlot> const slot = _root->AddChildToCanvas(_graphicsSettingsScale);
            slot->SetAnchors(FAnchors(0, 0, 0, 1));
            slot->SetOffsets(FMargin(0, 24, UGraphicsSettingsWidget::_panelWidth, 24));
            slot->SetZOrder(75);
            _graphicsSettings->SetVisibility(ESlateVisibility::Collapsed);
            TObjectPtr<UTestLevelHUDButton> const button = WidgetTree->ConstructWidget<UTestLevelHUDButton>(UTestLevelHUDButton::StaticClass(), TEXT("GraphicsSettingsEntry"));
            TObjectPtr<UTextBlock> const label = WidgetTree->ConstructWidget<UTextBlock>();
            label->SetText(FText::FromString(TEXT("그래픽 설정")));
            TObjectPtr<UFont> const font = LoadObject<UFont>(nullptr, TEXT("/Game/UI/Fonts/F_NanumGothic.F_NanumGothic"));
            label->SetFont(FSlateFontInfo(font, 16));
            label->SetColorAndOpacity(FLinearColor(.95F, .8F, .4F));
            button->SetContent(label);
            button->SetBackgroundColor(FLinearColor(.012F, .022F, .04F));
            TObjectPtr<UCanvasPanelSlot> const buttonSlot = _root->AddChildToCanvas(button);
            buttonSlot->SetAnchors(FAnchors(.5F, 0));
            buttonSlot->SetAlignment(FVector2D(.5F, 0));
            buttonSlot->SetPosition(FVector2D(180, 10));
            buttonSlot->SetSize(FVector2D(170, 42));
            buttonSlot->SetZOrder(76);
            button->OnClicked.AddDynamic(this, &UTestLevelHUDWidget::ToggleGraphicsSettings);
        }
    }
    SetShown(TEXT("PopupLayer"), false);
    InitializePresetStatus();
    InitializePortraitHud();
    InitializeInputHelp();
}

void UTestLevelHUDWidget::BindDesignerLayout()
{
    FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(UnityHudJson), _source);
    _root = CastChecked<UCanvasPanel>(WidgetTree->FindWidget(TEXT("HudRoot")));
    _designSize = CastChecked<USizeBox>(WidgetTree->FindWidget(TEXT("DesignSize")));
    _designWidth = _designSize->GetWidthOverride();
    for (auto const& value : _source)
    {
        auto const data = value->AsObject();
        auto const path = data->GetStringField(TEXT("path")).Replace(TEXT("AdventureSandboxHUD/SafeArea/"), TEXT(""));
        TObjectPtr<UCanvasPanel> const node = Cast<UCanvasPanel>(WidgetTree->FindWidget(HudName(TEXT("Panel"), path)));
        if (IsValid(node))
        {
            _nodes.Add(node);
            _paths.Add(path, node);
        }
        TObjectPtr<UTextBlock> const label = Cast<UTextBlock>(WidgetTree->FindWidget(HudName(TEXT("Text"), path)));
        TObjectPtr<URichTextBlock> const rich = Cast<URichTextBlock>(WidgetTree->FindWidget(HudName(TEXT("RichText"), path)));
        if (IsValid(rich))
        {
            _richLabels.Add(path, rich);
        }
        else if (IsValid(label))
        {
            _labels.Add(path, label);
        }
    }
    _joystick = CastChecked<UCanvasPanel>(WidgetTree->FindWidget(TEXT("Joystick")));
    _joystickHandle = CastChecked<UImage>(WidgetTree->FindWidget(TEXT("JoystickHandle")));
    _styleIndicator = CastChecked<UCanvasPanel>(WidgetTree->FindWidget(TEXT("StyleIndicator")));
    _styleLabel = CastChecked<UTextBlock>(WidgetTree->FindWidget(TEXT("StyleLabel")));
    _styleBackground = CastChecked<UBorder>(WidgetTree->FindWidget(TEXT("StyleBackground")));
    _targetMarker = CastChecked<UTextBlock>(WidgetTree->FindWidget(TEXT("TargetMarker")));
    _targetHint = CastChecked<UTextBlock>(WidgetTree->FindWidget(TEXT("TargetHint")));
    _targetModeLabel = CastChecked<UTextBlock>(WidgetTree->FindWidget(TEXT("TargetText2")));
    _questActionLabel = CastChecked<UTextBlock>(WidgetTree->FindWidget(TEXT("QuestText0")));
    _questActionButton = CastChecked<UButton>(WidgetTree->FindWidget(TEXT("QuestButton0")));
    _questRetryButton = CastChecked<UButton>(WidgetTree->FindWidget(TEXT("QuestButton1")));
    _questNotice = CastChecked<UTextBlock>(WidgetTree->FindWidget(TEXT("QuestNotice")));
}

void UTestLevelHUDWidget::BindActions()
{
    for (auto const& value : _source)
    {
        auto const data = value->AsObject();
        auto const path = data->GetStringField(TEXT("path")).Replace(TEXT("AdventureSandboxHUD/SafeArea/"), TEXT(""));
        TObjectPtr<UButton> const button = Cast<UButton>(WidgetTree->FindWidget(HudName(TEXT("Button"), path)));
        if (!IsValid(button))
        {
            continue;
        }
			TObjectPtr<UTestLevelHUDAction> const action = NewObject<UTestLevelHUDAction>(this);
			action->_owner = this;
			if (data->HasField(TEXT("action")))
			{
				auto const a = data->GetObjectField(TEXT("action"));
				action->_method = a->GetStringField(TEXT("method"));
				action->_argument = a->GetStringField(TEXT("string"));
				action->_index = a->GetIntegerField(TEXT("integer"));
			}
			else
			{
				action->_method = TEXT("ToggleAutoBattle");
			}
			if (path.EndsWith(TEXT("CameraPreview")))
			{
				action->_method = TEXT("TogglePortraitMode");
			}
			if (path.StartsWith(TEXT("QuestPanel/Rows/Quest_")))
			{
				action->_method = TEXT("QuestDetails");
			}
			button->OnClicked.AddDynamic(action,&UTestLevelHUDAction::Execute);
			_actions.Add(action);
    }
    // 기능 연결에서는 디자이너가 설정한 외관을 변경하지 않는다.
    _targetButtons.Reset();
    for (int32 index = 0; index < 5; ++index)
    {
        auto const target = index < 3;
        auto const number = target ? index : index - 3;
        auto const name = FString::Printf(TEXT("%sButton%d"), target ? TEXT("Target") : TEXT("Quest"), number);
        TObjectPtr<UButton> const button = CastChecked<UButton>(WidgetTree->FindWidget(FName(*name)));
        TObjectPtr<UTestLevelHUDAction> const action = NewObject<UTestLevelHUDAction>(this);
        action->_owner = this;
        action->_method = target ? (number == 0 ? TEXT("Targeting") : (number == 1 ? TEXT("TargetNext") : TEXT("TargetMode"))) :
            (number == 0 ? TEXT("QuestAction") : TEXT("QuestRetry"));
        button->OnClicked.AddDynamic(action, &UTestLevelHUDAction::Execute);
        _actions.Add(action);
        _targetButtons.Add(button);
    }
}

void UTestLevelHUDWidget::BuildDefaultLayout()
{
	SetIsFocusable(false);
	FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(UnityHudJson), _source);
	TObjectPtr<UScaleBox> const scale = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("HudScale"));
	scale->SetStretch(EStretch::ScaleToFit);
	_designSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("DesignSize"));
	_designSize->SetWidthOverride(2340);
	_designSize->SetHeightOverride(1080);
	_root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HudRoot"));
	_designSize->AddChild(_root);
	scale->AddChild(_designSize);
	WidgetTree->RootWidget = scale;
	for (auto const& value : _source)
	{
		auto const data = value->AsObject();
		auto const path = data->GetStringField(TEXT("path")).Replace(TEXT("AdventureSandboxHUD/SafeArea/"),TEXT(""));
		TObjectPtr<UCanvasPanel> const node = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), HudName(TEXT("Panel"), path));
		auto const parent = static_cast<int32>(data->GetNumberField(TEXT("parent")));
		(parent < 0 ? _root : _nodes[parent])->AddChild(node);
		_nodes.Add(node);
		_paths.Add(path,node);
		Layout(*node,data);
		if (data->HasField(TEXT("image")))
		{
			auto const picture = data->GetObjectField(TEXT("image"));
			TObjectPtr<UImage> const image = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), HudName(TEXT("Image"), path));
			image->SetBrush(Brush(picture->HasField(TEXT("name")) ? picture->GetStringField(TEXT("name")) : TEXT("rounded_white"), Color(picture), picture->GetIntegerField(TEXT("type")) == 1));
			image->SetVisibility(picture->GetBoolField(TEXT("raycast")) ? ESlateVisibility::Visible : ESlateVisibility::HitTestInvisible);
			Fill(*node,*image,-2);
			if (picture->GetIntegerField(TEXT("type")) == 3 && picture->GetNumberField(TEXT("fill")) == 0)
			{
				image->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
		if (data->HasField(TEXT("text")))
		{
			auto const textData = data->GetObjectField(TEXT("text"));
			TObjectPtr<UTextBlock> const label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), HudName(TEXT("Text"), path));
			auto text = textData->GetStringField(TEXT("value"));
			// 원본 리치 텍스트의 색상 태그를 문자로 노출하지 않는다.
			while (text.Contains(TEXT("<color=")))
			{
				auto const start = text.Find(TEXT("<color="));
				auto const end = text.Find(TEXT(">"),ESearchCase::CaseSensitive,ESearchDir::FromStart,start);
				text.RemoveAt(start,end-start+1);
			}
			text.ReplaceInline(TEXT("</color>"),TEXT(""));
			text.ReplaceInline(TEXT("▾"),TEXT("▼"));
			label->SetText(FText::FromString(text));
			label->SetColorAndOpacity(Color(textData));
			// Unity 픽셀 크기를 96 DPI Slate의 포인트 단위로 환산한다.
			auto const pointSize = textData->GetIntegerField(TEXT("fontSize")) * 72.0F / FontConstants::RenderDPI;
			label->SetFont(HudFont(pointSize));
			label->SetAutoWrapText(true);
			auto const alignment = textData->GetIntegerField(TEXT("alignment"));
			label->SetJustification(alignment%3==0 ? ETextJustify::Left : alignment%3==1 ? ETextJustify::Center : ETextJustify::Right);
			TObjectPtr<UBorder> const container = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), HudName(TEXT("TextContainer"), path));
			container->SetBrushColor(FLinearColor::Transparent);
			container->SetPadding(FMargin(0));
			container->SetVerticalAlignment(alignment/3==0 ? VAlign_Top : alignment/3==1 ? VAlign_Center : VAlign_Bottom);
			container->SetVisibility(ESlateVisibility::HitTestInvisible);
			container->SetClipping(EWidgetClipping::ClipToBounds);
			container->SetContent(label);
			Fill(*node,*container);
			_labels.Add(path,label);
			if (textData->GetStringField(TEXT("value")).Contains(TEXT("<color=")))
			{
				TObjectPtr<URichTextBlock> const rich = WidgetTree->ConstructWidget<URichTextBlock>(URichTextBlock::StaticClass(), HudName(TEXT("RichText"), path));
				TObjectPtr<UDataTable> const table = LoadObject<UDataTable>(nullptr, TEXT("/Game/UI/Styles/DT_HudRichText.DT_HudRichText"));
				FTextBlockStyle style;
				style.SetFont(label->GetFont()).SetColorAndOpacity(Color(textData));
				rich->SetTextStyleSet(table);
				rich->SetDefaultTextStyle(style);
				rich->SetAutoWrapText(true);
				rich->SetText(FText::FromString(textData->GetStringField(TEXT("value")).Replace(TEXT("<color=#E3BD60>"),TEXT("<gold>")).Replace(TEXT("</color>"),TEXT("</>"))));
				container->SetContent(rich);
				_labels.Remove(path);
				_richLabels.Add(path,rich);
			}
		}
		if (data->HasField(TEXT("action")) || path.EndsWith(TEXT("AutoBattlePreview")))
		{
			TObjectPtr<UTestLevelHUDButton> const button = WidgetTree->ConstructWidget<UTestLevelHUDButton>(UTestLevelHUDButton::StaticClass(), HudName(TEXT("Button"), path));
			FButtonStyle style;
			auto const clear = Brush(TEXT("rounded_white"),FLinearColor::Transparent);
			style.SetNormal(clear).SetHovered(clear).SetPressed(clear).SetDisabled(clear);
			button->SetStyle(style);
			Fill(*node,*button,-1);

		}
	}
	// 원본 조이스틱은 별도 중첩 프리팹이므로 런타임 배치 규칙으로 생성한다.
	_joystick = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Joystick"));
	_root->AddChild(_joystick);
	TObjectPtr<UImage> const background = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("JoystickBackground"));
	background->SetBrush(Brush(TEXT("circle_white"),FLinearColor::FromSRGBColor(FColor(5,20,31,199))));
	// 표시만 하는 손잡이와 달리 바탕은 입력을 받아 HUD까지 버블링해야 한다.
	background->SetVisibility(ESlateVisibility::Visible);
	Fill(*_joystick,*background);
	_joystickHandle = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("JoystickHandle"));
	_joystickHandle->SetBrush(Brush(TEXT("circle_white"),FLinearColor::FromSRGBColor(FColor(230,176,66,240))));
	_joystickHandle->SetVisibility(ESlateVisibility::HitTestInvisible);
	TObjectPtr<UCanvasPanelSlot> const handleSlot = Cast<UCanvasPanelSlot>(_joystick->AddChild(_joystickHandle));
	handleSlot->SetAnchors(FAnchors(.5F,.5F));
	handleSlot->SetAlignment(FVector2D(.5F,.5F));
	handleSlot->SetSize(FVector2D(88,88));
	// 플레이 중인 그래픽 풍을 게임 화면에 계속 표시한다.
	_styleIndicator = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("StyleIndicator"));
	TObjectPtr<UCanvasPanelSlot> const styleSlot = Cast<UCanvasPanelSlot>(_root->AddChild(_styleIndicator));
	styleSlot->SetAnchors(FAnchors(0,0));
	styleSlot->SetPosition(FVector2D(36,254));
	styleSlot->SetSize(FVector2D(310,26));
	styleSlot->SetZOrder(-1);
	_styleBackground = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("StyleBackground"));
	_styleBackground->SetBrushColor(FLinearColor(.28F,.20F,.08F,.88F));
	_styleBackground->SetPadding(FMargin(0));
	_styleBackground->SetHorizontalAlignment(HAlign_Fill);
	_styleBackground->SetVerticalAlignment(VAlign_Center);
	_styleBackground->SetVisibility(ESlateVisibility::HitTestInvisible);
	Fill(*_styleIndicator,*_styleBackground);
	_styleLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("StyleLabel"));
	_styleLabel->SetFont(HudFont(18.0F*72.0F/FontConstants::RenderDPI));
	_styleLabel->SetColorAndOpacity(FLinearColor(1.0F,.91F,.68F,1.0F));
	_styleLabel->SetJustification(ETextJustify::Center);
	_styleLabel->SetText(FText::FromString(TEXT("그래픽 · 원본")));
	_styleBackground->SetContent(_styleLabel);
	SetShown(TEXT("PopupLayer"),false);
	SetLabel(TEXT("CombatControls/AttackPreview/Hint"),TEXT("좌클릭 · 3타 콤보"));
	// Q/E는 주목 대상 전환에 사용하므로 기존 스킬 미리보기의 키 안내를 숨긴다.
	SetShown(TEXT("CombatControls/Skill2/Keycap"), false);
	SetShown(TEXT("CombatControls/Skill4/Keycap"), false);
	UpdateLayout(FVector2D(2340,1080));
	_targetMarker = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TargetMarker"));
	_targetMarker->SetText(FText::FromString(TEXT("[ + ]")));
	_targetMarker->SetFont(HudFont(30));
	_targetMarker->SetColorAndOpacity(FLinearColor(1, 0.85F, 0.2F));
	_targetMarker->SetShadowColorAndOpacity(FLinearColor::Black);
	_targetMarker->SetShadowOffset(FVector2D(1, 1));
	_targetMarker->SetVisibility(ESlateVisibility::Hidden);
	TObjectPtr<UCanvasPanelSlot> const markerSlot = _root->AddChildToCanvas(_targetMarker);
	markerSlot->SetAutoSize(true);
	markerSlot->SetAlignment(FVector2D(0.5, 0.5));
	markerSlot->SetZOrder(100);
	_targetHint = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TargetHint"));
	_targetHint->SetFont(HudFont(18));
	_targetHint->SetColorAndOpacity(FLinearColor(1, 0.91F, 0.68F));
	_targetHint->SetShadowColorAndOpacity(FLinearColor::Black);
	_targetHint->SetShadowOffset(FVector2D(1, 1));
	TObjectPtr<UCanvasPanelSlot> const hintSlot = _root->AddChildToCanvas(_targetHint);
	hintSlot->SetAnchors(FAnchors(0.5, 0));
	hintSlot->SetPosition(FVector2D(0, 110));
	hintSlot->SetAutoSize(true);
	hintSlot->SetAlignment(FVector2D(0.5, 0));
	hintSlot->SetZOrder(100);
	for (int32 index = 0; index < 3; ++index)
	{
		TObjectPtr<UTestLevelHUDButton> const button = WidgetTree->ConstructWidget<UTestLevelHUDButton>(UTestLevelHUDButton::StaticClass(), FName(*FString::Printf(TEXT("TargetButton%d"), index)));
		_targetButtons.Add(button);
		FButtonStyle buttonStyle;
		buttonStyle.Normal = Brush(TEXT("rounded_white"), FLinearColor(0.04F, 0.07F, 0.1F, 0.95F), true);
		buttonStyle.Hovered = Brush(TEXT("rounded_white"), FLinearColor(0.17F, 0.2F, 0.27F, 1), true);
		buttonStyle.Pressed = Brush(TEXT("rounded_white"), FLinearColor(0.3F, 0.23F, 0.08F, 1), true);
		button->SetStyle(buttonStyle);
		TObjectPtr<UCanvasPanelSlot> const slot = _root->AddChildToCanvas(button);
		slot->SetAnchors(FAnchors(1, 1));
		slot->SetPosition(FVector2D(-150 - index * 145, -360));
		slot->SetSize(FVector2D(135, 52));
		slot->SetZOrder(80);
		TObjectPtr<UTextBlock> const text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(*FString::Printf(TEXT("TargetText%d"), index)));
		text->SetFont(HudFont(18));
		text->SetColorAndOpacity(FLinearColor(1, 0.91F, 0.68F));
		text->SetJustification(ETextJustify::Center);
		text->SetText(FText::FromString(index == 0 ? TEXT("주목 [Tab]") : (index == 1 ? TEXT("다음 [E]") : TEXT("유지 / 토글"))));
		button->SetContent(text);
		if (index == 2)
		{
			_targetModeLabel = text;
		}

	}
	for (int32 index = 0; index < 2; ++index)
	{
		TObjectPtr<UTestLevelHUDButton> const button = WidgetTree->ConstructWidget<UTestLevelHUDButton>(UTestLevelHUDButton::StaticClass(), FName(*FString::Printf(TEXT("QuestButton%d"), index)));
		TObjectPtr<UCanvasPanelSlot> const slot = _paths[TEXT("QuestPanel/Rows")]->AddChildToCanvas(button);
		slot->SetPosition(FVector2D(index * 190, 168));
		slot->SetSize(FVector2D(178, 42));
		TObjectPtr<UTextBlock> const text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(*FString::Printf(TEXT("QuestText%d"), index)));
		text->SetFont(HudFont(18));
		text->SetColorAndOpacity(FLinearColor(1, 0.91F, 0.68F));
		text->SetJustification(ETextJustify::Center);
		text->SetText(FText::FromString(index == 0 ? TEXT("의뢰 수락") : TEXT("저장 재시도")));
		button->SetContent(text);
		FButtonStyle style;
		style.Normal = Brush(TEXT("rounded_white"), FLinearColor(0.06F, 0.1F, 0.16F, 1), true);
		style.Hovered = Brush(TEXT("rounded_white"), FLinearColor(0.2F, 0.25F, 0.3F, 1), true);
		style.Pressed = style.Hovered;
		style.Disabled = style.Normal;
		button->SetStyle(style);

		_targetButtons.Add(button);
		if (index == 0)
		{
			_questActionButton = button;
			_questActionLabel = text;
		}
		else
		{
			_questRetryButton = button;
		}
	}
	_questNotice = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("QuestNotice"));
	_questNotice->SetFont(HudFont(20));
	_questNotice->SetColorAndOpacity(FLinearColor(1, 0.85F, 0.3F));
	_questNotice->SetShadowColorAndOpacity(FLinearColor::Black);
	_questNotice->SetShadowOffset(FVector2D(1, 1));
	_questNotice->SetVisibility(ESlateVisibility::HitTestInvisible);
	TObjectPtr<UCanvasPanelSlot> const notice = _root->AddChildToCanvas(_questNotice);
	notice->SetAnchors(FAnchors(0.5, 0));
	notice->SetAlignment(FVector2D(0.5, 0));
	notice->SetPosition(FVector2D(0, 146));
	notice->SetAutoSize(true);
	notice->SetZOrder(101);
}

void UTestLevelHUDWidget::NativeTick(FGeometry const& geometry, float const deltaSeconds)
{
	Super::NativeTick(geometry,deltaSeconds);
	if (_screenshotNoticeTime > 0)
	{
		_screenshotNoticeTime -= deltaSeconds;
		if (_screenshotNoticeTime <= 0 && IsValid(_screenshotNotice))
		{
			_screenshotNotice->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	if (IsDesignTime())
	{
		return;
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("VerifyWorldMap")))
	{
        if (!_mapVerificationTick.IsValid())
        {
            // 화면 그리기 중에는 입력 격자가 아직 완성되지 않으므로 그린 뒤 검사한다.
            _mapVerificationTick=FSlateApplication::Get().OnPostTick().AddUObject(this,&UTestLevelHUDWidget::VerifyWorldMap);
        }
	}
    if (FParse::Param(FCommandLine::Get(),TEXT("VerifyCameraDragLocks")) && !_cameraDragVerificationTick.IsValid())
    {
        _cameraDragVerificationTick=FSlateApplication::Get().OnPostTick().AddUObject(this,&UTestLevelHUDWidget::VerifyCameraDragLocks);
    }
	UpdateDisplayMode();
	FIntPoint pixels = FIntPoint::ZeroValue;
	GetOwningPlayer()->GetViewportSize(pixels.X, pixels.Y);
	if (pixels != _hudPixelSize && pixels.X > 0 && pixels.Y > 0)
	{
		_hudPixelSize = pixels;
		_lastViewport = FVector2D::ZeroVector;
	}
	_hudReferenceElapsed += deltaSeconds;
	if (_hudReferenceElapsed >= 1 && GEngine && GEngine->GameViewport)
	{
		_hudReferenceElapsed = 0;
		auto const window = GEngine->GameViewport->GetWindow();
		if (window.IsValid())
		{
			auto const monitor = CurrentMonitor(window.ToSharedRef());
			auto const reference = static_cast<float>(FMath::Max(monitor.DisplayRect.Right - monitor.DisplayRect.Left, monitor.DisplayRect.Bottom - monitor.DisplayRect.Top));
			if (!FMath::IsNearlyEqual(reference, _hudReferenceLongSide))
			{
				_hudReferenceLongSide = reference;
				_lastViewport = FVector2D::ZeroVector;
			}
		}
	}
	UpdateCameraSettingsPanel(deltaSeconds);
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyInputHelp")))
	{
		VerifyInputHelp(deltaSeconds);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyHudScale")))
	{
		VerifyHudScale(deltaSeconds);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyGraphicsSettings")))
	{
		VerifyGraphicsSettings(deltaSeconds);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifySnowMovement")) || FParse::Param(FCommandLine::Get(), TEXT("VerifyRainDirection")))
	{
		VerifySnowMovement(deltaSeconds);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyWeather")))
	{
		VerifyWeather(deltaSeconds);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyTODColors")))
	{
		VerifyTODColors(deltaSeconds);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyTOD")))
	{
		VerifyTOD(deltaSeconds);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyCameraLibrary")))
	{
		VerifyCameraLibrary(deltaSeconds);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyCameraSettings")))
	{
		VerifyCameraSettings(deltaSeconds);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyPortraitHud")))
	{
		VerifyPortraitHud(deltaSeconds);
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("VerifyWindowModes")))
	{
		VerifyWindowModes(deltaSeconds);
	}
#endif
	_questNoticeTime = FMath::Max(0.0F, _questNoticeTime - deltaSeconds);
	_questNotice->SetRenderOpacity(FMath::Min(1.0F, _questNoticeTime));
	if (!geometry.GetLocalSize().Equals(_lastViewport) && geometry.GetLocalSize().X>0 && geometry.GetLocalSize().Y>0)
	{
		UpdateLayout(geometry.GetLocalSize());
	}
	UpdateJoystickLayout();
	UpdateInputHelpHud();
    UpdatePresetStatus(deltaSeconds);
    if (FParse::Param(FCommandLine::Get(),TEXT("VerifyPresetStatus")))
    {
        VerifyPresetStatus(deltaSeconds);
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("VerifyPresetCycle")))
    {
        VerifyPresetCycle(deltaSeconds);
    }
	if (IsValid(_portraitLayer))
	{
		_portraitLayer->SetVisibility(_portraitApplied && !_cameraSettingsExpanded ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		if (_portraitApplied)
		{
			auto const settingsOpen=_cameraSettingsExpanded || (IsValid(_todSettings) && _todSettings->GetVisibility()!=ESlateVisibility::Collapsed) ||
				(IsValid(_graphicsSettings) && _graphicsSettings->GetVisibility()!=ESlateVisibility::Collapsed);
			_portraitLayer->SetVisibility(settingsOpen ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
			for (auto const& name : {TEXT("CameraSettingsEntry"),TEXT("TODSettingsEntry"),TEXT("GraphicsSettingsEntry")})
			{
				TObjectPtr<UWidget> const button=WidgetTree->FindWidget(name);
				if (IsValid(button))
				{
					button->SetVisibility(settingsOpen ? ESlateVisibility::Hidden : ESlateVisibility::Visible);
				}
			}
		}
		if (_portraitApplied && IsValid(_cameraSettingsScale))
		{
			// 세로의 카메라 설정은 메뉴에서 열어 기본 화면에 손잡이를 남기지 않는다.
			_cameraSettingsScale->SetVisibility(_cameraSettingsExpanded || _cameraSettingsProgress>0 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		}
	}
	if (TObjectPtr<ATestLevelCharacter> const character = Cast<ATestLevelCharacter>(GetOwningPlayerPawn()); IsValid(character))
	{
		TObjectPtr<UCanvasPanelSlot> const fill = Cast<UCanvasPanelSlot>(_paths[TEXT("PlayerPanel/Health/FillArea/Fill")]->Slot);
		fill->SetAnchors(FAnchors(0,0,character->GetHealthRatio(),1));
		SetLabel(TEXT("PlayerPanel/HealthValue"),character->GetHealthText());
		TObjectPtr<UCharacterTargetingComponent> const targeting = character->FindComponentByClass<UCharacterTargetingComponent>();
		auto const locked = IsValid(targeting) && targeting->IsLocked();
		_targetHint->SetText(FText::FromString(locked ? TEXT("주목 중 · Space 퀵스텝 · Shift 구르기 · Q/E 대상 전환") : TEXT("Tab 주목 · Space 점프")));
		SetLabel(TEXT("CombatControls/AttackPreview/Hint"), locked ? TEXT("좌클릭 · 주목 공격") : TEXT("좌클릭 · 3타 콤보"));
		_targetModeLabel->SetText(FText::FromString(targeting->UsesHoldMode() ? TEXT("유지 모드") : TEXT("토글 모드")));
		FVector2D screen = FVector2D::ZeroVector;
		auto const visible = locked && GetOwningPlayer()->ProjectWorldLocationToScreen(targeting->GetFocusLocation(), screen, true);
		_targetMarker->SetVisibility(visible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		if (visible)
		{
			int32 width = 0;
			int32 height = 0;
			GetOwningPlayer()->GetViewportSize(width, height);
			auto const size = _root->GetCachedGeometry().GetLocalSize();
			CastChecked<UCanvasPanelSlot>(_targetMarker->Slot)->SetPosition(FVector2D(screen.X * size.X / FMath::Max(width, 1), screen.Y * size.Y / FMath::Max(height, 1)));
		}
	}
}

FVector2D UTestLevelHUDWidget::GetHudCanvasSize(FVector2D const viewport, bool const portrait) const
{
	// Slate 좌표의 배율 대신 실제 렌더링 픽셀과 이번 배치의 논리 크기를 직접 비교한다.
	auto const pixelsPerLocal = _hudPixelSize.X > 0 ? _hudPixelSize.X / FMath::Max(viewport.X, 1.0) : 1.0;
	auto const reference = _hudReferenceLongSide > 0 ? _hudReferenceLongSide : FMath::Max(viewport.X, viewport.Y) * pixelsPerLocal;
	auto const maximumScale = float(reference / pixelsPerLocal / _designWidth / (portrait ? _portraitSizeRatio : 1.0F));
	return FDisplayWindowPolicy::HudCanvas(viewport, portrait ? 1080.0F : _designWidth, maximumScale);
}

void UTestLevelHUDWidget::UpdateLayout(FVector2D const viewport)
{
	bool const portrait = viewport.Y > viewport.X;
	bool const changed = portrait != _portrait;
	_portrait = portrait;
	_lastViewport = viewport;
    if (IsValid(_portraitLayer))
    {
        if (portrait)
        {
            ApplyPortraitHud();
            return;
        }
        RestoreLandscapeHud();
		LayoutPopup();
    }
    if (_designerLayout)
    {
        // 가로 배치와 스타일은 에셋에서 읽고, 높이만 화면 비율에 맞춘다.
        auto const canvas = GetHudCanvasSize(viewport, false);
        _designSize->SetWidthOverride(canvas.X);
        _designSize->SetHeightOverride(canvas.Y);
        return;
    }

	_designSize->SetWidthOverride(portrait ? 1920*viewport.X/viewport.Y : 2340);
	_designSize->SetHeightOverride(portrait ? 1920 : 2340*viewport.Y/viewport.X);
	if (changed)
	{
		for (int32 i=0;i<_nodes.Num();++i)
		{
			Layout(*_nodes[i],_source[i]->AsObject());
		}
	}
	// Unity Slider가 실행 시 갱신하는 Fill 앵커를 동일하게 적용한다.
	for (auto const& value : _source)
	{
		auto const data = value->AsObject();
		if (data->HasField(TEXT("slider")))
		{
			auto const path = data->GetStringField(TEXT("path")).Replace(TEXT("AdventureSandboxHUD/SafeArea/"),TEXT("")) + TEXT("/FillArea/Fill");
			if (_paths.Contains(path))
			{
				TObjectPtr<UCanvasPanelSlot> const slot = Cast<UCanvasPanelSlot>(_paths[path]->Slot);
				slot->SetAnchors(FAnchors(0,0,data->GetNumberField(TEXT("slider")),1));
				slot->SetAlignment(FVector2D::ZeroVector);
				slot->SetOffsets(FMargin(0));
			}
		}
	}
	auto const place = [this](FString const& path, FVector2D const position, FVector2D const size, FVector2D const anchor = FVector2D::ZeroVector, float const scale = 1.0F)
	{
		if (!_paths.Contains(path))
		{
			return;
		}
		auto const panel = _paths[path];
		TObjectPtr<UCanvasPanelSlot> const slot = Cast<UCanvasPanelSlot>(panel->Slot);
		slot->SetAnchors(FAnchors(anchor.X,anchor.Y));
		slot->SetAlignment(anchor);
		slot->SetPosition(position);
		slot->SetSize(size);
		panel->SetRenderTransformPivot(anchor);
		panel->SetRenderScale(FVector2D(scale,scale));
	};
	if (portrait)
	{
		place(TEXT("PlayerPanel"),{24,24},{360,216},{0,0},.78F);
		place(TEXT("CurrencyBar"),{330,24},{350,145});
		for (int32 i=0;i<3;++i)
		{
			place(FString::Printf(TEXT("CurrencyBar/Icon%d"),i),{16,15+i*42.0},{34,34});
			place(FString::Printf(TEXT("CurrencyBar/Value%d"),i),{58,15+i*42.0},{250,34});
		}
		place(TEXT("TopMenu"),{-36,24},{316,68},{1,0},.95F);
		SetShown(TEXT("BossPreview"),true);
		place(TEXT("BossPreview"),{165,175},{615,80});
		place(TEXT("Minimap"),{24,280},{260,235},{0,0},.8F);
		place(TEXT("QuestPanel"),{-24,280},{72,230},{1,0});
		place(TEXT("PartyPanel"),{-24,540},{72,190},{1,0});
		SetShown(TEXT("QuestPanel/Rows"),false);
		SetShown(TEXT("PartyPanel/Members"),false);
		place(TEXT("ChatPanel"),{24,-34},{900,330},{0,1});
		place(TEXT("ChatPanel/ChatPreview"),{18,57},{860,180});
		place(TEXT("ChatPanel/ChatInputPreview"),{204,274},{670,32});
		for (int32 i=0;i<4;++i)
		{
			place(FString::Printf(TEXT("ChatPanel/Emoji%d"),i),{14+i*42.0,274},{32,32});
		}
		for (int32 i=1;i<=5;++i)
		{
			SetShown(FString::Printf(TEXT("ItemBar/Slot%d"),i),false);
		}
		place(TEXT("ItemBar"),{30,-410},{130,60},{0,1});
		place(TEXT("ItemBar/SetSelector"),{0,8},{118,44});
		place(TEXT("CombatControls"),{-38,-400},{790,200},{1,1},.82F);
		SetShown(TEXT("CombatControls/Jump"),false);
	}
	if (!portrait)
	{
		CastChecked<UCanvasPanelSlot>(_paths[TEXT("QuestPanel")]->Slot)->SetSize(FVector2D(400, 292));
		CastChecked<UCanvasPanelSlot>(_paths[TEXT("PartyPanel")]->Slot)->SetPosition(FVector2D(-436, 448));
	}
	TObjectPtr<UCanvasPanelSlot> const joystickSlot = Cast<UCanvasPanelSlot>(_joystick->Slot);
	joystickSlot->SetAnchors(FAnchors(0,0));
	joystickSlot->SetAlignment(FVector2D(.5F,.5F));
	joystickSlot->SetPosition(FVector2D(175,650));
	joystickSlot->SetSize(FVector2D(210,210));
	_joystick->SetRenderTransformPivot(FVector2D(.5F,.5F));
	_joystick->SetRenderScale(FVector2D(portrait ? .72F : .95F));
	ResetJoystick();
}

void UTestLevelHUDWidget::SetLookStyleLabel(FString const& value, FLinearColor const& tint)
{
	if (IsValid(_styleLabel) && IsValid(_styleBackground))
	{
		_styleLabel->SetText(FText::FromString(value));
	}
}

void UTestLevelHUDWidget::RefreshQuest()
{
	TObjectPtr<UQuestProgressComponent> const quest = GetOwningPlayerPawn()->FindComponentByClass<UQuestProgressComponent>();
	if (!IsValid(quest) || !IsValid(quest->_definition))
	{
		return;
	}
	SetLabel(TEXT("QuestPanel/Header/Label"), quest->_definition->_title.ToString());
	for (int32 index = 0; index < 3; ++index)
	{
		if (quest->_definition->_objectives.IsValidIndex(index))
		{
			auto const done = quest->GetCount(index) >= quest->GetRequired(index);
			auto const text = FString::Printf(TEXT("%s%s (%d/%d)"), done ? TEXT("완료 · ") : TEXT(""),
				*quest->_definition->_objectives[index]._description.ToString(), quest->GetCount(index), quest->GetRequired(index));
			SetLabel(FString::Printf(TEXT("QuestPanel/Rows/Quest_%d/Description"), index), text);
		}
	}
	auto const state = quest->GetState();
	_questActionLabel->SetText(FText::FromString(state == EQuestState::Available ? TEXT("의뢰 수락") :
		(state == EQuestState::Active ? TEXT("훈련 진행 중") : (state == EQuestState::Ready ? TEXT("의뢰 완료") : TEXT("훈련 완료")))));
	_questActionButton->SetIsEnabled(!quest->HasLoadFailed() && (state == EQuestState::Available || state == EQuestState::Ready));
	_questRetryButton->SetVisibility(quest->HasSaveFailed() || quest->HasLoadFailed() ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	SetLabel(TEXT("QuestPanel/Rows/QuestHint"), state == EQuestState::Available ? TEXT("수락 후 훈련 목표가 기록됩니다.") : TEXT("정자 옆 허수아비에서 훈련하세요."));
	_questNotice->SetText(FText::FromString(quest->GetNotice()));
	_questNoticeTime = quest->GetNotice().IsEmpty() ? 0 : 4;
	UpdatePortraitQuestSummary();
}

void UTestLevelHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (IsDesignTime() || !IsValid(GetOwningPlayerPawn()))
	{
		return;
	}
	TObjectPtr<UQuestProgressComponent> const quest = GetOwningPlayerPawn()->FindComponentByClass<UQuestProgressComponent>();
	if (IsValid(quest))
	{
		_questHandle = quest->_onChanged.AddUObject(this, &UTestLevelHUDWidget::RefreshQuest);
		RefreshQuest();
	}
	_activationHandle=FSlateApplication::Get().OnApplicationActivationStateChanged().AddUObject(this,&UTestLevelHUDWidget::HandleApplicationActivation);
}

void UTestLevelHUDWidget::NativeDestruct()
{
    if (_cameraDragVerificationTick.IsValid() && FSlateApplication::IsInitialized())
    {
        FSlateApplication::Get().OnPostTick().Remove(_cameraDragVerificationTick);
        _cameraDragVerificationTick.Reset();
    }
    if (_mapVerificationTick.IsValid() && FSlateApplication::IsInitialized())
    {
        FSlateApplication::Get().OnPostTick().Remove(_mapVerificationTick);
        _mapVerificationTick.Reset();
    }
	TObjectPtr<UQuestProgressComponent> const quest = IsValid(GetOwningPlayerPawn()) ? GetOwningPlayerPawn()->FindComponentByClass<UQuestProgressComponent>() : nullptr;
	if (IsValid(quest))
	{
		quest->_onChanged.Remove(_questHandle);
	}
	ResetJoystick();
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().OnApplicationActivationStateChanged().Remove(_activationHandle);
	}
	Super::NativeDestruct();
}

void UTestLevelHUDWidget::HandleApplicationActivation(bool const active)
{
	if (!active)
	{
		ResetJoystick();
	}
}

void UTestLevelHUDWidget::UpdateJoystickLayout()
{
	if (_portraitApplied || _designerLayout)
	{
		return;
	}
	auto const& rootGeometry=_root->GetCachedGeometry();
	if (rootGeometry.GetLocalSize().Y<=0)
	{
		return;
	}
	auto const bounds=[this,&rootGeometry](FString const& path)
	{
		auto const& geometry=_paths[path]->GetCachedGeometry();
		auto const min=rootGeometry.AbsoluteToLocal(geometry.LocalToAbsolute(FVector2D::ZeroVector));
		auto const max=rootGeometry.AbsoluteToLocal(geometry.LocalToAbsolute(geometry.GetLocalSize()));
		return FSlateRect(min.X,min.Y,max.X,max.Y);
	};
	auto const map=bounds(TEXT("Minimap"));
	auto const chat=bounds(TEXT("ChatPanel"));
	if (map.Bottom<=map.Top || chat.Bottom<=chat.Top)
	{
		return;
	}
	constexpr float gap=24.0F;
	auto const bottom=(_portrait ? FMath::Min(chat.Top,bounds(TEXT("ItemBar")).Top) : chat.Top)-gap;
	auto const available=bottom-map.Bottom-gap;
	auto const nominal=210.0F*(_portrait ? .72F : .95F);
	auto const diameter=available>=120.0F ? FMath::Min(nominal,available) : nominal;
	auto const radius=diameter*.5F;
	// 아주 낮은 창에서는 미니맵 오른쪽으로 옮겨 두 패널을 모두 피한다.
	auto const x=available>=120.0F ? (_portrait ? 145.0F : 175.0F) : FMath::Max(map.Right,bounds(TEXT("PlayerPanel")).Right)+gap+radius;
	auto const position=FVector2D(x,FMath::Max(radius+gap,bottom-radius));
	TObjectPtr<UCanvasPanelSlot> const slot=Cast<UCanvasPanelSlot>(_joystick->Slot);
	if (!slot->GetPosition().Equals(position,.1F))
	{
		ResetJoystick();
		slot->SetPosition(position);
	}
	auto const scale=FVector2D(diameter/210.0F);
	if (!_joystick->GetRenderTransform().Scale.Equals(scale,.001F))
	{
		_joystick->SetRenderScale(scale);
	}
}

void UTestLevelHUDWidget::SetShown(FString const& path, bool const shown)
{
	if (_paths.Contains(path))
	{
		_paths[path]->SetVisibility(shown ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}
void UTestLevelHUDWidget::SetLabel(FString const& path, FString const& value)
{
	if (_richLabels.Contains(path))
	{
		_richLabels[path]->SetText(FText::FromString(value));
	}
	if (_labels.Contains(path))
	{
		auto const text = FText::FromString(value);
		if (!_labels[path]->GetText().EqualTo(text))
		{
			_labels[path]->SetText(text);
		}
	}
}
void UTestLevelHUDWidget::ShowPreview(FString const& title)
{
	if (IsValid(_screenshotMenuButton))
	{
		_screenshotMenuButton->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (IsValid(_characterMenuButton))
	{
		_characterMenuButton->SetVisibility(ESlateVisibility::Collapsed);
	}
	SetLabel(TEXT("PopupLayer/Dialog/Title"),title);
	SetLabel(TEXT("PopupLayer/Dialog/Body"),TEXT("이 항목은 HUD 디자인 미리보기입니다.\n게임 기능과 수치는 아직 연결되지 않았습니다."));
	SetShown(TEXT("PopupLayer"),true);
	LayoutPopup();
	ResetJoystick();
}

void UTestLevelHUDWidget::LayoutPopup()
{
	if (!_paths.Contains(TEXT("PopupLayer/Dialog")))
	{
		return;
	}
	auto const portrait = _portraitApplied;
	auto const pause = _paused && IsValid(_screenshotMenuButton) && _screenshotMenuButton->IsVisible();
	auto const size = portrait ? FVector2D(330, pause ? 310 : 260) : FVector2D(580, pause ? 398 : 300);
	auto const margin = portrait ? 20.0 : 32.0;
	auto const contentWidth = size.X - margin * 2;
	auto const place = [&](TObjectPtr<UWidget> const widget, FVector2D const position, FVector2D const extent)
	{
		if (portrait)
		{
			PlacePortraitWidget(*widget, position, extent, 10);
		}
		else
		{
			TObjectPtr<UCanvasPanelSlot> const slot = CastChecked<UCanvasPanelSlot>(widget->Slot);
			slot->SetAnchors(FAnchors(0, 0));
			slot->SetAlignment(FVector2D::ZeroVector);
			slot->SetPosition(position);
			slot->SetSize(extent);
		}
	};
	TObjectPtr<UCanvasPanelSlot> const dialog = CastChecked<UCanvasPanelSlot>(_paths[TEXT("PopupLayer/Dialog")]->Slot);
	if (portrait)
	{
		auto const canvas = CastChecked<UCanvasPanelSlot>(_paths[TEXT("PopupLayer")]->Slot)->GetSize() / (1080.0 / 390.0);
		PlacePortraitWidget(*_paths[TEXT("PopupLayer/Dialog")], (canvas - size) * .5, size);
	}
	else
	{
		dialog->SetAnchors(FAnchors(.5F, .5F));
		dialog->SetAlignment(FVector2D(.5, .5));
		dialog->SetPosition(FVector2D::ZeroVector);
		dialog->SetSize(size);
	}
	place(_paths[TEXT("PopupLayer/Dialog/Title")], {margin, portrait ? 20.0 : 24.0}, {contentWidth, portrait ? 30.0 : 44.0});
	place(_paths[TEXT("PopupLayer/Dialog/Body")], {margin, portrait ? 64.0 : 88.0}, {contentWidth, portrait ? 66.0 : 88.0});
	place(_paths[TEXT("PopupLayer/Dialog/Close")], {margin, portrait ? (pause ? 254.0 : 204.0) : pause ? 318.0 : 224.0}, {contentWidth, portrait ? 36.0 : 48.0});
	place(_paths[TEXT("PopupLayer/Dialog/Close/Label")], {0, 0}, {contentWidth, portrait ? 36.0 : 48.0});
	for (auto const& name : {TEXT("Title"), TEXT("Body"), TEXT("Close/Label")})
	{
		auto const path = TEXT("PopupLayer/Dialog/") + FString(name);
		auto const title = FString(name) == TEXT("Title");
		auto const fontSize = portrait ? (title ? 16 : 12) * (1080.0 / 390.0) : title ? 26.0 : 18.0;
		auto const maximum = portrait && _portraitFonts.Contains(_labels[path]) ? _portraitFonts[_labels[path]].Size * _portraitSizeRatio : fontSize;
		_labels[path]->SetFont(HudFont(FMath::FloorToInt(FMath::Min(fontSize, maximum))));
		_labels[path]->SetJustification(ETextJustify::Center);
	}
	_labels[TEXT("PopupLayer/Dialog/Body")]->SetAutoWrapText(true);
	if (pause)
	{
		place(_screenshotMenuButton, {margin, portrait ? 150.0 : 192.0}, {contentWidth, portrait ? 36.0 : 48.0});
		TObjectPtr<UTextBlock> const label = CastChecked<UTextBlock>(_screenshotMenuButton->GetContent());
		TObjectPtr<UButtonSlot> const content = CastChecked<UButtonSlot>(label->Slot);
		content->SetHorizontalAlignment(HAlign_Center);
		content->SetVerticalAlignment(VAlign_Center);
		content->SetPadding(FMargin(12, 4));
		label->SetJustification(ETextJustify::Center);
		label->SetFont(_labels[TEXT("PopupLayer/Dialog/Close/Label")]->GetFont());
		FButtonStyle buttonStyle;
		buttonStyle.Normal = FSlateRoundedBoxBrush(FLinearColor(.018F, .034F, .055F), 8, FLinearColor(.45F, .36F, .16F), 1);
		buttonStyle.Hovered = FSlateRoundedBoxBrush(FLinearColor(.05F, .08F, .12F), 8, FLinearColor(.9F, .7F, .25F), 1);
		buttonStyle.Pressed = buttonStyle.Hovered;
		_screenshotMenuButton->SetStyle(buttonStyle);
		if (IsValid(_characterMenuButton))
		{
			place(_characterMenuButton,{margin,portrait ? 200.0 : 254.0},{contentWidth,portrait ? 36.0 : 48.0});
			_characterMenuButton->SetStyle(buttonStyle);
			auto const characterLabel=CastChecked<UTextBlock>(_characterMenuButton->GetContent());
			characterLabel->SetFont(label->GetFont());
			characterLabel->SetJustification(ETextJustify::Center);
		}
	}
}
bool UTestLevelHUDWidget::BlocksWorldAttack() const
{
	if (IsScreenshotModeActive())
	{
		return false;
	}
	if (BlocksCameraInput())
	{
		return true;
	}
	for (auto const& button : _targetButtons)
	{
		if (IsValid(button) && button->IsHovered())
		{
			return true;
		}
	}
	if (_dragging || _paused || (_paths.Contains(TEXT("PopupLayer")) && _paths[TEXT("PopupLayer")]->GetVisibility() != ESlateVisibility::Collapsed))
	{
		return true;
	}
	auto const cursor = FSlateApplication::Get().GetCursorPos();
	if (_paths[TEXT("Minimap/CameraPreview")]->GetCachedGeometry().IsUnderLocation(cursor))
	{
		return true;
	}
	if (_portraitApplied)
	{
		return PortraitBlocksWorld(cursor);
	}
	for (auto const& entry : _paths)
	{
		// HUD 최상위 패널 위의 클릭이 뒤쪽 월드 공격으로 중복 전달되지 않게 한다.
		if (!entry.Key.Contains(TEXT("/")) && entry.Key != TEXT("AdventureSandboxHUD") && entry.Key != TEXT("PopupLayer") && IsValid(entry.Value) &&
			entry.Value->GetVisibility() != ESlateVisibility::Collapsed && entry.Value->GetVisibility() != ESlateVisibility::Hidden &&
			entry.Value->GetCachedGeometry().IsUnderLocation(cursor))
		{
			return true;
		}
	}
	return _joystick->GetCachedGeometry().IsUnderLocation(cursor);
}

bool UTestLevelHUDWidget::BlocksCameraInput() const
{
	if (IsInputHelpOpen() || IsWorldMapOpen() || IsCharacterSelectionOpen())
	{
		return true;
	}
	if (IsValid(_inputHelpEntry) && _inputHelpEntry->IsHovered())
	{
		return true;
	}
	if (IsScreenshotModeActive())
	{
		return false;
	}
	if (IsValid(_graphicsSettings) && _graphicsSettings->GetVisibility() != ESlateVisibility::Collapsed
		&& (_graphicsSettings->IsHovered() || _graphicsSettings->GetCachedGeometry().IsUnderLocation(FSlateApplication::Get().GetCursorPos())))
	{
		return true;
	}
	if (IsValid(_todSettings) && _todSettings->GetVisibility() != ESlateVisibility::Collapsed
		&& (_todSettings->IsHovered() || _todSettings->GetCachedGeometry().IsUnderLocation(FSlateApplication::Get().GetCursorPos())))
	{
		return true;
	}
	return _cameraSettingsExpanded && IsValid(_cameraSettings) && (_cameraSettings->IsHovered()
		|| _cameraSettings->GetCachedGeometry().IsUnderLocation(FSlateApplication::Get().GetCursorPos()));
}

void UTestLevelHUDWidget::ToggleCameraSettings()
{
	if (IsScreenshotModeActive())
	{
		return;
	}
	if (IsValid(_graphicsSettings) && _graphicsSettings->GetVisibility() != ESlateVisibility::Collapsed)
	{
		ToggleGraphicsSettings();
	}
	if (_portraitApplied && (_portraitMenuOpen || _portraitChatOpen))
	{
		_portraitMenuOpen=false;
		_portraitChatOpen=false;
		ApplyPortraitHud();
	}

	if (IsValid(_todSettings))
	{
		_todSettings->SetVisibility(ESlateVisibility::Collapsed);
	}
	_cameraSettingsExpanded = !_cameraSettingsExpanded;
	_cameraSettings->SetExpanded(_cameraSettingsExpanded);
	ResetJoystick();
	if (_cameraSettingsExpanded && _cameraHiddenPanels.IsEmpty())
	{
		for (auto const& path : {TEXT("PlayerPanel"), TEXT("Minimap"), TEXT("ChatPanel")})
		{
			if (_paths.Contains(path))
			{
				_cameraHiddenPanels.Add(path, _paths[path]->GetVisibility());
				_paths[path]->SetVisibility(ESlateVisibility::Hidden);
			}
		}
		_cameraPreviousJoystickVisibility = _joystick->GetVisibility();
		_cameraPreviousStyleVisibility = _styleIndicator->GetVisibility();
		_joystick->SetVisibility(ESlateVisibility::Hidden);
		_styleIndicator->SetVisibility(ESlateVisibility::Hidden);
	}
	_cameraSettings->RefreshValues();
	if (!_cameraSettingsExpanded)
	{
		_cameraSettingsScale->SetVisibility(ESlateVisibility::Collapsed);
		FSlateApplication::Get().DismissAllMenus();
		if (TObjectPtr<APlayerController> const controller = GetOwningPlayer(); IsValid(controller))
		{
			FInputModeGameAndUI inputMode;
			inputMode.SetHideCursorDuringCapture(false);
			inputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			controller->SetInputMode(inputMode);
		}
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
	}
}

void UTestLevelHUDWidget::ToggleTODSettings()
{
	if (IsScreenshotModeActive())
	{
		return;
	}
	if (IsValid(_graphicsSettings) && _graphicsSettings->GetVisibility() != ESlateVisibility::Collapsed)
	{
		ToggleGraphicsSettings();
	}
	if (_portraitApplied && (_portraitMenuOpen || _portraitChatOpen))
	{
		_portraitMenuOpen=false;
		_portraitChatOpen=false;
		ApplyPortraitHud();
	}

	if (!IsValid(_todSettings))
	{
		return;
	}
	auto const opening = _todSettings->GetVisibility() == ESlateVisibility::Collapsed;
	if (opening && _cameraSettingsExpanded)
	{
		ToggleCameraSettings();
	}
	_todSettings->SetVisibility(opening ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	ResetJoystick();
	if (opening)
	{
		_todSettings->Refresh();
	}
}

void UTestLevelHUDWidget::ToggleGraphicsSettings()
{
	if (IsScreenshotModeActive())
	{
		return;
	}
	if (!IsValid(_graphicsSettings))
	{
		return;
	}
	auto const opening = _graphicsSettings->GetVisibility() == ESlateVisibility::Collapsed;
	if (_portraitApplied && (_portraitMenuOpen || _portraitChatOpen))
	{
		_portraitMenuOpen=false;
		_portraitChatOpen=false;
		ApplyPortraitHud();
	}

	if (opening && _cameraSettingsExpanded)
	{
		ToggleCameraSettings();
	}
	if (opening && IsValid(_todSettings))
	{
		_todSettings->SetVisibility(ESlateVisibility::Collapsed);
	}
	_graphicsSettings->SetVisibility(opening ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	ResetJoystick();
	if (opening)
	{
		_graphicsSettings->BeginReview();
	}
	else
	{
		_graphicsSettings->EndReview();
	}
}

void UTestLevelHUDWidget::UpdateCameraSettingsPanel(float const deltaSeconds)
{
	if (IsValid(_graphicsSettingsScale))
	{
		auto const graphicsSize = _root->GetCachedGeometry().GetLocalSize();
		if (graphicsSize.X > 0 && graphicsSize.Y > 48)
		{
			// 카메라 패널과 같은 배율로 표시해 그래픽 설정의 글자만 커지지 않게 한다.
			auto const graphicsScale = 1.0F;
			TObjectPtr<UCanvasPanelSlot> const graphicsSlot = CastChecked<UCanvasPanelSlot>(_graphicsSettingsScale->Slot);
			graphicsSlot->SetAnchors(FAnchors(0, 0));
			graphicsSlot->SetPosition(FVector2D(0, 24));
			graphicsSlot->SetSize(FVector2D(UGraphicsSettingsWidget::_panelWidth * graphicsScale, graphicsSize.Y - 48));
			_graphicsSettingsScale->SetUserSpecifiedScale(graphicsScale);
		}
	}
	if (!IsValid(_cameraSettings))
	{
		return;
	}
	_cameraSettingsProgress = _cameraSettingsExpanded ? 1.0F : 0.0F;
	_cameraSettingsScale->SetVisibility(_cameraSettingsExpanded ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	auto const size = _root->GetCachedGeometry().GetLocalSize();
	auto const scale = 1.0F;
	if (size.Y > 48)
	{
		TObjectPtr<UCanvasPanelSlot> const slot = CastChecked<UCanvasPanelSlot>(_cameraSettingsScale->Slot);
		slot->SetAnchors(FAnchors(0, 0));
		slot->SetPosition(FVector2D(0, 24));
		slot->SetSize(FVector2D(UCameraSettingsWidget::_panelWidth * scale, size.Y - 48));
		_cameraSettingsScale->SetUserSpecifiedScale(scale);
	}
	_cameraSettingsScale->SetRenderTranslation(FVector2D::ZeroVector);
	if (!_cameraSettingsExpanded && _cameraSettingsProgress == 0 && !_cameraHiddenPanels.IsEmpty())
	{
		for (auto const& entry : _cameraHiddenPanels)
		{
			_paths[entry.Key]->SetVisibility(entry.Value);
		}
		_cameraHiddenPanels.Reset();
		_joystick->SetVisibility(_cameraPreviousJoystickVisibility);
		_styleIndicator->SetVisibility(_cameraPreviousStyleVisibility);
	}
}

void UTestLevelHUDWidget::ExecuteAction(FString const& method, FString const& argument, int32 const index)
{
	if (method==TEXT("ToggleCharacterSelection"))
	{
		ToggleCharacterSelection();
		return;
	}
	if (IsScreenshotModeActive())
	{
		return;
	}
	if (IsValid(GetOwningPlayerPawn()))
	{
		TObjectPtr<UIdleVariationComponent> const idle = GetOwningPlayerPawn()->FindComponentByClass<UIdleVariationComponent>();
		if (IsValid(idle))
		{
			idle->NotifyActivity();
		}
	}
	if (HandlePortraitAction(method))
	{
		return;
	}
	if (method == TEXT("ToggleCameraSettings"))
	{
		ToggleCameraSettings();
	}
	else if (method == TEXT("QuestDetails"))
	{
		TObjectPtr<UQuestProgressComponent> const quest = GetOwningPlayerPawn()->FindComponentByClass<UQuestProgressComponent>();
		if (IsValid(quest) && IsValid(quest->_definition))
		{
			_questNotice->SetText(quest->_definition->_description);
			_questNoticeTime = 6;
		}
		return;
	}
	if (method == TEXT("QuestAction") || method == TEXT("QuestRetry"))
	{
		TObjectPtr<UQuestProgressComponent> const quest = GetOwningPlayerPawn()->FindComponentByClass<UQuestProgressComponent>();
		if (IsValid(quest))
		{
			if (method == TEXT("QuestRetry"))
			{
				quest->RetrySave();
			}
			else if (quest->GetState() == EQuestState::Available)
			{
				quest->Accept();
			}
			else
			{
				quest->Complete();
			}
		}
		return;
	}
	if (method == TEXT("Targeting") || method == TEXT("TargetNext") || method == TEXT("TargetMode"))
	{
		TObjectPtr<ATestLevelCharacter> const character = Cast<ATestLevelCharacter>(GetOwningPlayerPawn());
		if (IsValid(character))
		{
			TObjectPtr<UCharacterTargetingComponent> const targeting = character->FindComponentByClass<UCharacterTargetingComponent>();
			if (method == TEXT("Targeting"))
			{
				character->ToggleTargeting();
			}
			else if (method == TEXT("TargetNext"))
			{
				targeting->SwitchTarget(false);
			}
			else
			{
				targeting->ToggleHoldMode();
			}
		}
		return;
	}
	auto const toggle = [this](FString const& path)
	{
		SetShown(path,_paths[path]->GetVisibility()==ESlateVisibility::Collapsed);
	};
	if (method == TEXT("Attack") || (method == TEXT("ShowPreview") && argument == TEXT("공격")))
	{
		TObjectPtr<ATestLevelCharacter> const character = Cast<ATestLevelCharacter>(GetOwningPlayerPawn());
		if (IsValid(character))
		{
			character->RequestAttack();
		}
	}
	else if (method==TEXT("ShowPreview"))
	{
		ShowPreview(argument);
	}
	else if (method==TEXT("ClosePopup"))
	{
		SetShown(TEXT("PopupLayer"),false);
		if (_paused)
		{
			_paused=false;
			UGameplayStatics::SetGamePaused(this,false);
		}
	}
	else if (method==TEXT("ToggleQuests"))
	{
		toggle(TEXT("QuestPanel/Rows"));
	}
	else if (method==TEXT("ToggleParty"))
	{
		toggle(TEXT("PartyPanel/Members"));
	}
	else if (method==TEXT("ToggleSets"))
	{
		toggle(TEXT("ItemBar/SetPopup"));
	}
	else if (method==TEXT("SelectSet"))
	{
		SetLabel(TEXT("ItemBar/SetSelector/Label"),FString::Printf(TEXT("SET %d"),index));
		SetShown(TEXT("ItemBar/SetPopup"),false);
	}
	else if (method==TEXT("SelectChatTab"))
	{
		TArray<FString> const channels={TEXT("전체"),TEXT("길드"),TEXT("파티"),TEXT("귓속말")};
		SetLabel(TEXT("ChatPanel/ChatPreview"),FString::Printf(TEXT("[%s] 모험 시험장에 오신 것을 환영합니다.\n[시스템] 채팅은 화면 미리보기입니다.\n모험을 시작해 보세요."),*channels[FMath::Clamp(index,0,3)]));
	}
	else if (method==TEXT("Jump"))
	{
		if (TObjectPtr<ATestLevelCharacter> const character = Cast<ATestLevelCharacter>(GetOwningPlayerPawn()); IsValid(character))
		{
			character->RequestJump();
		}
	}
	else if (method==TEXT("ToggleAutoBattle"))
	{
		_autoBattle=!_autoBattle;
		ShowPreview(_autoBattle ? TEXT("자동전투 켜기") : TEXT("자동전투 끄기"));
	}
	else if (method==TEXT("TogglePause"))
	{
		_paused=!_paused;
		UGameplayStatics::SetGamePaused(this,_paused);
		ShowPreview(TEXT("일시정지"));
		SetLabel(TEXT("PopupLayer/Dialog/Body"),TEXT("게임이 일시정지되었습니다.\n확인을 누르면 계속합니다."));
		if (!IsValid(_screenshotMenuButton))
		{
			_screenshotMenuButton = WidgetTree->ConstructWidget<UTestLevelHUDButton>();
			TObjectPtr<UTextBlock> const label = WidgetTree->ConstructWidget<UTextBlock>();
			label->SetText(FText::FromString(TEXT("스크린샷 모드 · UI 숨기기")));
			label->SetFont(HudFont(18));
			label->SetColorAndOpacity(FLinearColor(.95F, .8F, .4F));
			_screenshotMenuButton->SetContent(label);
			_screenshotMenuButton->SetBackgroundColor(FLinearColor(.02F, .04F, .07F));
			TObjectPtr<UCanvasPanelSlot> const slot = _paths[TEXT("PopupLayer/Dialog")]->AddChildToCanvas(_screenshotMenuButton);
			slot->SetPosition(FVector2D(100, 145));
			slot->SetSize(FVector2D(380, 40));
			slot->SetZOrder(10);
			_screenshotMenuButton->OnClicked.AddDynamic(this, &UTestLevelHUDWidget::StartScreenshotMode);
		}
		_screenshotMenuButton->SetVisibility(ESlateVisibility::Visible);
		if (!IsValid(_characterMenuButton))
		{
			_characterMenuButton=WidgetTree->ConstructWidget<UTestLevelHUDButton>();
			auto const characterLabel=WidgetTree->ConstructWidget<UTextBlock>();
			characterLabel->SetText(FText::FromString(TEXT("캐릭터 · 체형")));
			characterLabel->SetColorAndOpacity(FLinearColor(.95F,.8F,.4F));
			_characterMenuButton->SetContent(characterLabel);
			_paths[TEXT("PopupLayer/Dialog")]->AddChildToCanvas(_characterMenuButton)->SetZOrder(10);
			_characterMenuButton->OnClicked.AddDynamic(this,&UTestLevelHUDWidget::ToggleCharacterSelection);
		}
		_characterMenuButton->SetVisibility(ESlateVisibility::Visible);
		LayoutPopup();
		if (_portraitApplied)
		{
			ApplyPortraitHud();
		}
	}
	else if (method==TEXT("TogglePortraitMode"))
	{
		auto const window = GEngine->GameViewport->GetWindow();
		if (GetWorld()->WorldType == EWorldType::Game && window.IsValid() && window->GetWindowMode() == EWindowMode::Windowed)
		{
			ApplyDisplayMode(!_displayPortrait, false);
		}
		else
		{
			ShowPreview(TEXT("화면 방향 전환"));
			FString const message = GetWorld()->WorldType == EWorldType::Game
				? TEXT("가로·세로 전환은 전체화면 모드에서 사용할 수 없습니다.\nAlt+Enter 또는 F11로 창모드로 전환해 주세요.")
				: TEXT("에디터 내 플레이에서는 창 크기를 변경할 수 없습니다.\n독립 실행 또는 패키지 게임의 창모드에서 사용해 주세요.");
			SetLabel(TEXT("PopupLayer/Dialog/Body"), message);
		}
	}
}

void UTestLevelHUDWidget::UpdateDisplayMode()
{
	if (GetWorld()->WorldType != EWorldType::Game || !IsValid(GEngine->GameViewport))
	{
		return;
	}
	auto const window = GEngine->GameViewport->GetWindow();
	if (!window.IsValid())
	{
		return;
	}
	auto const fullscreen = window->GetWindowMode() != EWindowMode::Windowed;
	if (!_displayModeInitialized)
	{
		FVector2D const size = window->GetClientSizeInScreen();
		_displayPortrait = size.Y > size.X;
		_displayModeInitialized = true;
		_previousFullscreen = fullscreen;
		ApplyDisplayMode(_displayPortrait, fullscreen);
	}
	else if (fullscreen != _previousFullscreen)
	{
		_previousFullscreen = fullscreen;
		// 전체화면에서 선택된 방향은 창 복귀 후의 임시 크기로 덮어쓰지 않는다.
		ApplyDisplayMode(_displayPortrait, fullscreen);
	}
}

void UTestLevelHUDWidget::ApplyDisplayMode(bool const portrait, bool const fullscreen)
{
	auto const window = GEngine->GameViewport->GetWindow();
	if (!window.IsValid())
	{
		return;
	}
	auto const monitor = CurrentMonitor(window.ToSharedRef());
	auto const& displayRect = monitor.DisplayRect;
	auto const& work = monitor.WorkArea;
	auto const display = FIntPoint(displayRect.Right - displayRect.Left, displayRect.Bottom - displayRect.Top);
	if (display.X <= 0 || display.Y <= 0)
	{
		return;
	}
	FVector2D const frame = FVector2D(window->GetSizeInScreen()) - FVector2D(window->GetClientSizeInScreen());
	auto const available = FIntPoint(work.Right - work.Left - FMath::CeilToInt(frame.X), work.Bottom - work.Top - FMath::CeilToInt(frame.Y));
	_displayPortrait = fullscreen ? display.Y > display.X : portrait;
	auto const resolution = fullscreen ? display : FDisplayWindowPolicy::FitWindow(display, available, portrait);
	TObjectPtr<UGameUserSettings> const settings = UGameUserSettings::GetGameUserSettings();
	settings->SetFullscreenMode(window->GetWindowMode());
	settings->SetScreenResolution(resolution);
	settings->ApplyResolutionSettings(false);
	if (!fullscreen)
	{
		FVector2D const outerSize = window->GetSizeInScreen();
		FVector2D const position(work.Left + (work.Right - work.Left - outerSize.X) * 0.5, work.Top + (work.Bottom - work.Top - outerSize.Y) * 0.5);
		window->MoveWindowTo(position);
		settings->SetWindowPosition(FMath::RoundToInt(position.X), FMath::RoundToInt(position.Y));
	}
	settings->SaveSettings();
	UE_LOG(LogTemp, Display, TEXT("표시 모드: 모니터=%s, 전체화면=%d, 세로=%d, 해상도=%dx%d"), *monitor.Name, fullscreen, _displayPortrait, resolution.X, resolution.Y);
}

#if !UE_BUILD_SHIPPING
bool UTestLevelHUDWidget::VerifyCameraPresetFiles()
{
	TObjectPtr<ATestLevelCharacter> const character = CastChecked<ATestLevelCharacter>(GetOwningPlayerPawn());
	auto const initial = character->CaptureCameraSettings();
	auto edited = initial;
	edited[TEXT("Zoom")] = 0.4F;
	edited[TEXT("Orbit")] = 137;
	edited[TEXT("Fov")] = 72;
	edited[TEXT("MinPitch")] = 50;
	edited[TEXT("MaxPitch")] = 70;
	edited[TEXT("Pitch")] = 61;
	edited[TEXT("TrackingZ")] = 80;
	edited[TEXT("LockDistance")] = 700;
	edited[TEXT("LockMaxDistance")] = 950;
	auto const directory = FPaths::ProjectSavedDir() / TEXT("CameraPresets/Verification");
	IFileManager::Get().MakeDirectory(*directory, true);
	auto const validPath = directory / TEXT("카메라 설정.json");
	auto const badPath = directory / TEXT("Invalid.json");
	FString error;
	auto passed = character->ApplyCameraSettings(edited, error);
	passed &= _cameraSettings->ExportSettings(validPath, error);
	character->ResetCameraSettings();
	passed &= _cameraSettings->ImportSettings(validPath, error);
	for (auto const& entry : edited)
	{
		passed &= FMath::IsNearlyEqual(character->GetCameraSetting(entry.Key), entry.Value, 0.0001F);
	}
	FString savedJson;
	passed &= FFileHelper::LoadFileToString(savedJson, *validPath);
	for (int32 scenario = 0; scenario < 6; ++scenario)
	{
		TSharedPtr<FJsonObject> root;
		passed &= FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(savedJson), root);
		if (!root.IsValid())
		{
			passed = false;
			break;
		}
		auto const values = root->GetObjectField(TEXT("settings"));
		if (scenario == 0)
		{
			values->RemoveField(TEXT("Zoom"));
		}
		else if (scenario == 1)
		{
			root->SetNumberField(TEXT("version"), 999);
		}
		else if (scenario == 2)
		{
			values->SetNumberField(TEXT("Fov"), 1000);
		}
		else if (scenario == 3)
		{
			values->SetNumberField(TEXT("MinPitch"), 80);
		}
		else if (scenario == 4)
		{
			values->SetStringField(TEXT("Zoom"), TEXT("0.4"));
		}
		FString invalidJson;
		FJsonSerializer::Serialize(root.ToSharedRef(), TJsonWriterFactory<>::Create(&invalidJson));
		if (scenario == 5)
		{
			invalidJson = TEXT("이 파일은 JSON이 아닙니다.");
		}
		passed &= FFileHelper::SaveStringToFile(invalidJson, *badPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		passed &= !_cameraSettings->ImportSettings(badPath, error) && !error.IsEmpty();
		for (auto const& entry : edited)
		{
			passed &= FMath::IsNearlyEqual(character->GetCameraSetting(entry.Key), entry.Value, 0.0001F);
		}
	}
	passed &= !_cameraSettings->ImportSettings(directory / TEXT("Missing.json"), error);
	passed &= FFileHelper::SaveStringToFile(FString::ChrN(65 * 1024, TEXT(' ')), *badPath);
	passed &= !_cameraSettings->ImportSettings(badPath, error);
	passed &= character->ApplyCameraSettings(initial, error);
	FFileHelper::SaveStringToFile(passed ? TEXT("{\"passed\":true,\"settings\":45,\"rejectedFiles\":8}") : TEXT("{\"passed\":false}"), *(FPaths::ProjectSavedDir() / TEXT("CameraPresetVerification.json")));
	UE_LOG(LogTemp, Display, TEXT("CAMERA_PRESET_CHECK %s"), passed ? TEXT("PASS") : TEXT("FAIL"));
	return passed;
}

void UTestLevelHUDWidget::VerifyCameraSettings(float const deltaSeconds)
{
	_cameraCheckTime += deltaSeconds;
	if (_cameraCheckTime < 1 || !IsValid(_cameraSettings))
	{
		return;
	}
	_cameraCheckTime = 0;
	TObjectPtr<ATestLevelCharacter> const character = CastChecked<ATestLevelCharacter>(GetOwningPlayerPawn());
	if (_cameraCheckStep == 0)
	{
		for (auto const& setting : GetCameraSettings())
		{
			_cameraCheckDefaults.Add(setting._id, character->GetCameraSetting(setting._id));
		}
		TObjectPtr<UCameraComponent> const camera = character->FindComponentByClass<UCameraComponent>();
		_cameraCheckDistance = FVector::Distance(camera->GetComponentLocation(), character->GetActorLocation());
		_cameraCheckCursor = FSlateApplication::Get().GetCursorPos();
		TObjectPtr<UButton> const entry = CastChecked<UButton>(WidgetTree->FindWidget(TEXT("CameraSettingsEntry")));
		_cameraCheckPassed &= entry->GetVisibility() == ESlateVisibility::Visible && _cameraSettingsScale->GetVisibility() == ESlateVisibility::Collapsed;
		entry->OnClicked.Broadcast();
	}
	else if (_cameraCheckStep == 1)
	{
		if (FParse::Param(FCommandLine::Get(), TEXT("VerifyCameraPresets")))
		{
			_cameraCheckPassed &= _cameraSettings->VerifyReview();
			_cameraCheckPassed &= VerifyCameraPresetFiles();
		}
		_cameraCheckPassed &= _cameraSettingsProgress == 1;
		_cameraCheckPassed &= _paths[TEXT("PlayerPanel")]->GetVisibility() == ESlateVisibility::Hidden;
		_cameraCheckPassed &= _paths[TEXT("Minimap")]->GetVisibility() == ESlateVisibility::Hidden;
		_cameraCheckPassed &= _paths[TEXT("ChatPanel")]->GetVisibility() == ESlateVisibility::Hidden;
		_cameraCheckPassed &= _joystick->GetVisibility() == ESlateVisibility::Hidden;
		TObjectPtr<UTextBlock> const arrow = CastChecked<UTextBlock>(_cameraSettings->WidgetTree->FindWidget(TEXT("SettingsArrow")));
		_cameraCheckPassed &= arrow->GetText().ToString() == TEXT("닫기") && _cameraSettingsScale->GetVisibility() != ESlateVisibility::Collapsed;
		TObjectPtr<USlider> const slider = CastChecked<USlider>(_cameraSettings->WidgetTree->FindWidget(TEXT("ZoomSlider")));
		slider->OnValueChanged.Broadcast(0.73F);
		_cameraCheckPassed &= FMath::IsNearlyEqual(character->GetCameraSetting(TEXT("Zoom")), 0.46F, 0.0001F);
		UE_LOG(LogTemp, Display, TEXT("패널과 줌 검사: 줌=%.6f, 통과=%d"), character->GetCameraSetting(TEXT("Zoom")), _cameraCheckPassed);
		TObjectPtr<USpinBox> const number = CastChecked<USpinBox>(_cameraSettings->WidgetTree->FindWidget(TEXT("FovNumber")));
		number->OnValueChanged.Broadcast(88);
		_cameraCheckPassed &= character->GetCameraSetting(TEXT("Fov")) == 88;
		character->SetCameraSetting(TEXT("MinPitch"), 85);
		character->SetCameraSetting(TEXT("MaxPitch"), 35);
		_cameraCheckPassed &= character->GetCameraSetting(TEXT("MinPitch")) < character->GetCameraSetting(TEXT("MaxPitch"));
		character->SetCameraSetting(TEXT("LockDistance"), 1400);
		character->SetCameraSetting(TEXT("LockMaxDistance"), 400);
		_cameraCheckPassed &= character->GetCameraSetting(TEXT("LockDistance")) <= character->GetCameraSetting(TEXT("LockMaxDistance"));
		TObjectPtr<UButton> const reset = CastChecked<UButton>(_cameraSettings->WidgetTree->FindWidget(TEXT("ResetCamera")));
		reset->OnClicked.Broadcast();
		for (auto const& entry : _cameraCheckDefaults)
		{
			auto const restored = FMath::IsNearlyEqual(character->GetCameraSetting(entry.Key), entry.Value, 0.0001F);
			_cameraCheckPassed &= restored;
			if (!restored)
			{
				UE_LOG(LogTemp, Warning, TEXT("기본값 복원 불일치: %s %.4f -> %.4f"), *entry.Key.ToString(), entry.Value, character->GetCameraSetting(entry.Key));
			}
		}
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/CameraSettingsOpen.png"), true, false);
	}
	else if (_cameraCheckStep == 2)
	{
		FSlateApplication::Get().SetCursorPos(_cameraSettings->GetCachedGeometry().LocalToAbsolute(FVector2D(100, 100)));
		TObjectPtr<USlider> const slider = CastChecked<USlider>(_cameraSettings->WidgetTree->FindWidget(TEXT("ZoomSlider")));
		slider->OnValueChanged.Broadcast(0.65F);
		TObjectPtr<USpinBox> const number = CastChecked<USpinBox>(_cameraSettings->WidgetTree->FindWidget(TEXT("FovNumber")));
		number->OnValueChanged.Broadcast(77);
		// 스크린샷을 그린 뒤 닫아야 열린 패널을 확인할 수 있다.
		TObjectPtr<UButton> const toggle = CastChecked<UButton>(_cameraSettings->WidgetTree->FindWidget(TEXT("ToggleCameraSettings")));
		toggle->OnClicked.Broadcast();
	}
	else if (_cameraCheckStep == 3)
	{
		TObjectPtr<UCameraComponent> const camera = character->FindComponentByClass<UCameraComponent>();
		int32 width = 0;
		int32 height = 0;
		GetOwningPlayer()->GetViewportSize(width, height);
		auto const expectedFov = FMath::RadiansToDegrees(2 * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(77.0F * 0.5F)) * float(width) / height));
		_cameraCheckPassed &= FMath::IsNearlyEqual(camera->FieldOfView, expectedFov, 0.01F);
		_cameraCheckPassed &= FVector::Distance(camera->GetComponentLocation(), character->GetActorLocation()) < _cameraCheckDistance - 10;
		character->ResetCameraSettings();
		FSlateApplication::Get().SetCursorPos(_cameraCheckCursor);
		_cameraCheckPassed &= _cameraSettingsProgress == 0 && _cameraHiddenPanels.IsEmpty();
		_cameraCheckPassed &= _paths[TEXT("PlayerPanel")]->GetVisibility() != ESlateVisibility::Hidden;
		TObjectPtr<UTextBlock> const arrow = CastChecked<UTextBlock>(_cameraSettings->WidgetTree->FindWidget(TEXT("SettingsArrow")));
		_cameraCheckPassed &= arrow->GetText().ToString() == TEXT("닫기") && _cameraSettingsScale->GetVisibility() == ESlateVisibility::Collapsed;
		TObjectPtr<UImage> const icon = CastChecked<UImage>(WidgetTree->FindWidget(TEXT("Image_Minimap__CameraPreview__Icon")));
		_cameraCheckPassed &= IsValid(icon->GetBrush().GetResourceObject()) && icon->GetBrush().GetResourceObject()->GetName() == TEXT("T_ScreenRotation");
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/CameraSettingsClosed.png"), true, false);
	}
	else if (_cameraCheckStep == 4)
	{
		FFileHelper::SaveStringToFile(_cameraCheckPassed ? TEXT("{\"passed\":true}") : TEXT("{\"passed\":false}"), *(FPaths::ProjectSavedDir() / TEXT("CameraSettingsVerification.json")));
		UE_LOG(LogTemp, Display, TEXT("CAMERA_SETTINGS_CHECK %s"), _cameraCheckPassed ? TEXT("PASS") : TEXT("FAIL"));
		GetOwningPlayer()->ConsoleCommand(TEXT("quit"));
	}
	UE_LOG(LogTemp, Display, TEXT("카메라 설정 검사 %d: 통과=%d"), _cameraCheckStep, _cameraCheckPassed);
	++_cameraCheckStep;
}

void UTestLevelHUDWidget::VerifyWindowModes(float const deltaSeconds)
{
	_windowCheckTime += deltaSeconds;
	if (_windowCheckTime < 2.0F)
	{
		return;
	}
	_windowCheckTime = 0;
	auto const window = GEngine->GameViewport->GetWindow();
	if (!window.IsValid())
	{
		return;
	}
	auto const monitor = CurrentMonitor(window.ToSharedRef());
	auto const display = FIntPoint(monitor.DisplayRect.Right - monitor.DisplayRect.Left, monitor.DisplayRect.Bottom - monitor.DisplayRect.Top);
	FVector2D const size = window->GetClientSizeInScreen();
	if (FParse::Param(FCommandLine::Get(),TEXT("VerifyFullscreenStart")) && !_fullscreenStartChecked)
	{
		_fullscreenStartChecked = true;
		_windowCheckPassed &= window->GetWindowMode() != EWindowMode::Windowed && _portrait == (display.Y > display.X);
		_windowCheckPassed &= FMath::Abs(size.X-display.X) <= 1 && FMath::Abs(size.Y-display.Y) <= 1;
		UE_LOG(LogTemp,Display,TEXT("전체화면 시작 검사: 크기=%.0fx%.0f, 통과=%d"),size.X,size.Y,_windowCheckPassed);
		GEngine->GameViewport->HandleToggleFullscreenCommand();
		return;
	}
	if (_windowCheckStep == 0)
	{
		_windowCheckPassed &= FDisplayWindowPolicy::FitWindow(FIntPoint(2160,3840),FIntPoint(2160,3840),false) == FIntPoint(1728,972);
		_windowCheckPassed &= FDisplayWindowPolicy::FitWindow(FIntPoint(3840,2160),FIntPoint(3840,2160),true) == FIntPoint(972,1728);
		_windowCheckPassed &= FDisplayWindowPolicy::FitWindow(FIntPoint(3840,2160),FIntPoint(3840,2160),false) == FIntPoint(3072,1728);
		_windowCheckPassed &= FDisplayWindowPolicy::FitWindow(FIntPoint(2160,3840),FIntPoint(2160,3840),true) == FIntPoint(1728,3072);
		auto const smallWorkArea = FDisplayWindowPolicy::FitWindow(FIntPoint(3840,2160),FIntPoint(3800,1600),true);
		_windowCheckPassed &= smallWorkArea.X == 900 && smallWorkArea.Y == 1600;
		ApplyDisplayMode(true,false);
	}
	else if (_windowCheckStep == 1)
	{
		_windowCheckPassed &= _portrait && size.Y > size.X && size.X <= display.X * 0.8 + 1 && size.Y <= display.Y * 0.8 + 1;
		ExecuteAction(TEXT("TogglePortraitMode"),TEXT(""),0);
	}
	else if (_windowCheckStep == 2)
	{
		_windowCheckPassed &= !_portrait && size.X > size.Y && size.X <= display.X * 0.8 + 1 && size.Y <= display.Y * 0.8 + 1;
		GEngine->GameViewport->HandleToggleFullscreenCommand();
	}
	else if (_windowCheckStep == 3)
	{
		_windowCheckPassed &= window->GetWindowMode() != EWindowMode::Windowed && _portrait == (display.Y > display.X);
		_windowCheckPassed &= FMath::Abs(size.X-display.X) <= 1 && FMath::Abs(size.Y-display.Y) <= 1;
		ExecuteAction(TEXT("TogglePortraitMode"),TEXT(""),0);
		_windowCheckPassed &= window->GetWindowMode() != EWindowMode::Windowed;
		GEngine->GameViewport->HandleToggleFullscreenCommand();
	}
	else
	{
		_windowCheckPassed &= window->GetWindowMode() == EWindowMode::Windowed && _portrait == (display.Y > display.X);
		_windowCheckPassed &= size.X <= display.X * 0.8 + 1 && size.Y <= display.Y * 0.8 + 1;
		FFileHelper::SaveStringToFile(_windowCheckPassed ? TEXT("{\"passed\":true}") : TEXT("{\"passed\":false}"), *(FPaths::ProjectSavedDir()/TEXT("WindowModesVerification.json")));
		UE_LOG(LogTemp, Display, TEXT("WINDOW_MODES_CHECK %s"), _windowCheckPassed ? TEXT("PASS") : TEXT("FAIL"));
		UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(),TEXT("quit"));
	}
	UE_LOG(LogTemp, Display, TEXT("표시 검사 %d: 크기=%.0fx%.0f, 세로=%d, 통과=%d"), _windowCheckStep,size.X,size.Y,_portrait,_windowCheckPassed);
	++_windowCheckStep;
}
#endif

bool UTestLevelHUDWidget::StartJoystick(FPointerEvent const& event)
{
	if (IsInputHelpOpen() || IsWorldMapOpen() || (_portraitApplied && (_portraitChatOpen || _portraitMenuOpen)) || _dragging || _paused || !_cameraHiddenPanels.IsEmpty() || _paths[TEXT("PopupLayer")]->GetVisibility()!=ESlateVisibility::Collapsed)
	{
		return false;
	}
	auto const local = _joystick->GetCachedGeometry().AbsoluteToLocal(event.GetScreenSpacePosition());
	if (FVector2D::Distance(local,_joystick->GetCachedGeometry().GetLocalSize()*.5)>_joystick->GetCachedGeometry().GetLocalSize().X*.5)
	{
		return false;
	}
	_dragging=true;
	_pointerIndex=event.GetPointerIndex();
	_pointerUser=event.GetUserIndex();
	_touchPointer=event.IsTouchEvent();
	UpdateJoystick(event.GetScreenSpacePosition());
	return true;
}
void UTestLevelHUDWidget::UpdateJoystick(FVector2D const screenPosition)
{
	auto const local = _joystick->GetCachedGeometry().AbsoluteToLocal(screenPosition);
	auto const raw = FVector2D((local-_joystick->GetCachedGeometry().GetLocalSize()*.5)/(_joystick->GetCachedGeometry().GetLocalSize().X*61.0F/210.0F)).GetClampedToMaxSize(1);
	constexpr float deadZone=.12F;
	auto const magnitude=raw.Size();
	auto const value=magnitude>deadZone ? raw/magnitude*((magnitude-deadZone)/(1.0F-deadZone)) : FVector2D::ZeroVector;
	_joystickValue=value;
	_joystickHandle->SetRenderTranslation(FVector2D(value*(_joystick->GetCachedGeometry().GetLocalSize().X*58.0F/210.0F)));
	if (TObjectPtr<ATestLevelCharacter> const character = Cast<ATestLevelCharacter>(GetOwningPlayerPawn()); IsValid(character))
	{
		character->SetVirtualMovementInput(FVector2D(-value.Y,value.X));
	}
}
void UTestLevelHUDWidget::ResetJoystick()
{
	_dragging=false;
	_pointerIndex=INDEX_NONE;
	_pointerUser=INDEX_NONE;
	_joystickValue=FVector2D::ZeroVector;
	if (IsValid(_joystickHandle))
	{
		_joystickHandle->SetRenderTranslation(FVector2D::ZeroVector);
	}
	if (TObjectPtr<ATestLevelCharacter> const character = Cast<ATestLevelCharacter>(GetOwningPlayerPawn()); IsValid(character))
	{
		character->SetVirtualMovementInput(FVector2D::ZeroVector);
	}
}
bool UTestLevelHUDWidget::IsJoystickPointer(FPointerEvent const& event) const
{
	return _dragging && event.GetPointerIndex()==_pointerIndex && event.GetUserIndex()==_pointerUser && event.IsTouchEvent()==_touchPointer;
}

FReply UTestLevelHUDWidget::NativeOnMouseButtonDown(FGeometry const& geometry,FPointerEvent const& event)
{
	if (event.GetEffectingButton()==EKeys::LeftMouseButton && StartJoystick(event))
	{
		return FReply::Handled().CaptureMouse(TakeWidget());
	}
	return Super::NativeOnMouseButtonDown(geometry,event);
}
FReply UTestLevelHUDWidget::NativeOnMouseMove(FGeometry const& geometry,FPointerEvent const& event)
{
	if (IsJoystickPointer(event))
	{
		UpdateJoystick(event.GetScreenSpacePosition());
		return FReply::Handled();
	}
	return Super::NativeOnMouseMove(geometry,event);
}
FReply UTestLevelHUDWidget::NativeOnMouseButtonUp(FGeometry const& geometry,FPointerEvent const& event)
{
	if (IsJoystickPointer(event) && event.GetEffectingButton()==EKeys::LeftMouseButton)
	{
		ResetJoystick();
		return FReply::Handled().ReleaseMouseCapture();
	}
	return Super::NativeOnMouseButtonUp(geometry,event);
}
void UTestLevelHUDWidget::NativeOnMouseCaptureLost(FCaptureLostEvent const& event)
{
	ResetJoystick();
	Super::NativeOnMouseCaptureLost(event);
}
FReply UTestLevelHUDWidget::NativeOnTouchStarted(FGeometry const& geometry,FPointerEvent const& event)
{
	return StartJoystick(event) ? FReply::Handled().CaptureMouse(TakeWidget()) : Super::NativeOnTouchStarted(geometry,event);
}
FReply UTestLevelHUDWidget::NativeOnTouchMoved(FGeometry const& geometry,FPointerEvent const& event)
{
	return NativeOnMouseMove(geometry,event);
}
FReply UTestLevelHUDWidget::NativeOnTouchEnded(FGeometry const& geometry,FPointerEvent const& event)
{
	if (IsJoystickPointer(event))
	{
		ResetJoystick();
		return FReply::Handled().ReleaseMouseCapture();
	}
	return Super::NativeOnTouchEnded(geometry,event);
}
FString UTestLevelHUDWidget::GetHudVerificationState() const
{
	auto const report=MakeShared<FJsonObject>();
	report->SetNumberField(TEXT("nodes"),_nodes.Num());
	report->SetBoolField(TEXT("joystick_dragging"),_dragging);
	report->SetNumberField(TEXT("joystick_x"),_joystickValue.X);
	report->SetNumberField(TEXT("joystick_y"),_joystickValue.Y);
	auto const rect=[&report](FString const& name,UWidget const& widget)
	{
		auto const& geometry=widget.GetCachedGeometry();
		auto const min=geometry.LocalToAbsolute(FVector2D::ZeroVector);
		auto const max=geometry.LocalToAbsolute(geometry.GetLocalSize());
		TArray<TSharedPtr<FJsonValue>> const values={MakeShared<FJsonValueNumber>(min.X),MakeShared<FJsonValueNumber>(min.Y),MakeShared<FJsonValueNumber>(max.X),MakeShared<FJsonValueNumber>(max.Y)};
		report->SetArrayField(name,values);
	};
	rect(TEXT("joystick_bounds"),*_joystick);
	rect(TEXT("minimap_bounds"),*_paths[TEXT("Minimap")]);
	rect(TEXT("chat_bounds"),*_paths[TEXT("ChatPanel")]);
	report->SetNumberField(TEXT("buttons"),_actions.Num());
	report->SetBoolField(TEXT("portrait"),_portrait);
	for (FString const path : {TEXT("PopupLayer"),TEXT("QuestPanel/Rows"),TEXT("PartyPanel/Members"),TEXT("ItemBar/SetPopup"),TEXT("BossPreview")})
	{
		report->SetBoolField(path,_paths[path]->GetVisibility()!=ESlateVisibility::Collapsed);
	}
	report->SetStringField(TEXT("health"),_labels[TEXT("PlayerPanel/HealthValue")]->GetText().ToString());
	report->SetStringField(TEXT("set"),_labels[TEXT("ItemBar/SetSelector/Label")]->GetText().ToString());
	report->SetStringField(TEXT("chat"),_richLabels[TEXT("ChatPanel/ChatPreview")]->GetText().ToString());
	auto const size=_root->GetCachedGeometry().GetLocalSize();
	report->SetNumberField(TEXT("design_width"),size.X);
	report->SetNumberField(TEXT("design_height"),size.Y);
	FString result;
	FJsonSerializer::Serialize(report,TJsonWriterFactory<>::Create(&result));
	return result;
}

// 운영체제 입력을 만들지 않고 Slate의 히트 검사와 이벤트 전달 경로를 검증한다.
bool UTestLevelHUDWidget::RouteJoystickForVerification(FString const& phase,FVector2D const offset)
{
	auto& slate=FSlateApplication::Get();
	auto const position=_joystick->GetCachedGeometry().LocalToAbsolute(_joystick->GetCachedGeometry().GetLocalSize()*.5+offset*(_joystick->GetCachedGeometry().GetLocalSize().X*61.0F/210.0F));
	auto const path=slate.LocateWindowUnderMouse(position,slate.GetInteractiveTopLevelWindows());
	TSet<FKey> buttons;
	if (phase!=TEXT("up"))
	{
		buttons.Add(EKeys::LeftMouseButton);
	}
	auto const event=FPointerEvent(FSlateApplication::CursorPointerIndex,position,position,buttons,EKeys::LeftMouseButton,0,FModifierKeysState());
	if (phase==TEXT("down"))
	{
		return slate.RoutePointerDownEvent(path,event).IsEventHandled();
	}
	if (phase==TEXT("up"))
	{
		return slate.RoutePointerUpEvent(path,event).IsEventHandled();
	}
	if (phase==TEXT("deactivate"))
	{
		HandleApplicationActivation(false);
		return !_dragging;
	}
	return slate.RoutePointerMoveEvent(path,event,false);
}


bool UTestLevelHUDWidget::IsScreenshotModeActive() const
{
	TObjectPtr<APawn> const pawn = GetOwningPlayerPawn();
	TObjectPtr<UScreenshotModeComponent> const mode = IsValid(pawn) ? pawn->FindComponentByClass<UScreenshotModeComponent>() : nullptr;
	return IsValid(mode) && mode->IsScreenshotActive();
}

void UTestLevelHUDWidget::PrepareScreenshotMode()
{
	if (IsValid(_worldMap))
	{
		_worldMap->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (IsValid(_inputHelp))
	{
		_inputHelp->SetVisibility(ESlateVisibility::Collapsed);
	}
	ResetJoystick();
	if (_paused)
	{
		_paused = false;
		UGameplayStatics::SetGamePaused(this, false);
		SetShown(TEXT("PopupLayer"), false);
	}
}

void UTestLevelHUDWidget::StartScreenshotMode()
{
	PrepareScreenshotMode();
	TObjectPtr<UScreenshotModeComponent> const mode = GetOwningPlayerPawn()->FindComponentByClass<UScreenshotModeComponent>();
	if (IsValid(mode))
	{
		mode->SetScreenshotActive(true);
	}
}

void UTestLevelHUDWidget::ShowScreenshotNotice(FString const& message)
{
	if (!IsValid(_screenshotNotice))
	{
		_screenshotNotice = WidgetTree->ConstructWidget<UTextBlock>();
		_screenshotNotice->SetFont(HudFont(15));
		_screenshotNotice->SetColorAndOpacity(FLinearColor(1, .9F, .65F));
		_screenshotNotice->SetShadowColorAndOpacity(FLinearColor::Black);
		_screenshotNotice->SetShadowOffset(FVector2D(1, 1));
		_screenshotNotice->SetAutoWrapText(true);
		_screenshotNotice->SetJustification(ETextJustify::Center);
		TObjectPtr<UCanvasPanelSlot> const slot = _root->AddChildToCanvas(_screenshotNotice);
		slot->SetAnchors(FAnchors(.5F, 0));
		slot->SetAlignment(FVector2D(.5F, 0));
		slot->SetPosition(FVector2D(0, 65));
		slot->SetSize(FVector2D(900, 70));
		slot->SetZOrder(200);
	}
	CastChecked<UCanvasPanelSlot>(_screenshotNotice->Slot)->SetPosition(FVector2D(0, 65));
	_screenshotNotice->SetText(FText::FromString(message));
	_screenshotNotice->SetVisibility(ESlateVisibility::HitTestInvisible);
	_screenshotNoticeTime = 8;
}

bool UTestLevelHUDWidget::IsTODColorEditing() const
{
	return IsValid(_todSettings) && IsValid(_todSettings->GetColorPicker());
}

// 가드 입력은 패널을 조작하는 동안 이어지지 않게 한다.
bool UTestLevelHUDWidget::IsSettingsPanelOpen() const
{
	return IsCharacterSelectionOpen() || _cameraSettingsExpanded
		|| (IsValid(_graphicsSettings) && _graphicsSettings->IsVisible())
		|| (IsValid(_todSettings) && _todSettings->IsVisible());
}
