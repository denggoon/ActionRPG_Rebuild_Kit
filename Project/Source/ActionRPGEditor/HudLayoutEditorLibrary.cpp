#include "HudLayoutEditorLibrary.h"
#include "TestLevelHUDWidget.h"
#include "CameraSettingsWidget.h"
#include "CameraSetting.h"
#include "Components/CanvasPanel.h"
#include "Components/Image.h"
#include "Components/Border.h"
#include "Engine/Texture2D.h"
#include "Blueprint/WidgetTree.h"
#include "WidgetBlueprint.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Engine/DataTable.h"
#include "Fonts/FontBulkData.h"
#include "Components/RichTextBlock.h"
#include "Components/TextBlock.h"
#include "Components/CanvasPanelSlot.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

bool UHudLayoutEditorLibrary::CreateCameraSettingsHud()
{
	if (!IsValid(LoadObject<UWidgetBlueprint>(nullptr, TEXT("/Game/UI/HUD/WBP_CameraSettings.WBP_CameraSettings"))))
	{
		TObjectPtr<UCameraSettingsWidget> const preview = NewObject<UCameraSettingsWidget>();
		preview->WidgetTree = NewObject<UWidgetTree>(preview, TEXT("WidgetTree"));
		preview->BuildDefaultLayout();
		TObjectPtr<UPackage> const package = CreatePackage(TEXT("/Game/UI/HUD/WBP_CameraSettings"));
		TObjectPtr<UWidgetBlueprint> const blueprint = CastChecked<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(
			UCameraSettingsWidget::StaticClass(), package, TEXT("WBP_CameraSettings"), BPTYPE_Normal,
			UWidgetBlueprint::StaticClass(), UWidgetBlueprintGeneratedClass::StaticClass()));
		blueprint->WidgetTree->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional);
		blueprint->WidgetTree = DuplicateObject<UWidgetTree>(preview->WidgetTree, blueprint, TEXT("WidgetTree"));
		FKismetEditorUtilities::CompileBlueprint(blueprint);
		package->MarkPackageDirty();
		FAssetRegistryModule::AssetCreated(blueprint);
		if (blueprint->Status == BS_Error)
		{
			return false;
		}
	}
	TObjectPtr<UWidgetBlueprint> const hud = LoadObject<UWidgetBlueprint>(nullptr, TEXT("/Game/UI/HUD/WBP_GameHUD.WBP_GameHUD"));
	TObjectPtr<UCanvasPanel> const icon = Cast<UCanvasPanel>(hud->WidgetTree->FindWidget(TEXT("Panel_Minimap__CameraPreview__Icon")));
	if (!IsValid(icon))
	{
		return false;
	}
	TObjectPtr<UImage> const image = Cast<UImage>(hud->WidgetTree->FindWidget(TEXT("Image_Minimap__CameraPreview__Icon")));
	TObjectPtr<UTexture2D> const texture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/HUD/Icons/T_ScreenRotation.T_ScreenRotation"));
	if (!IsValid(image) || !IsValid(texture))
	{
		return false;
	}
	image->SetBrushFromTexture(texture);
	FKismetEditorUtilities::CompileBlueprint(hud);
	hud->MarkPackageDirty();
	return hud->Status != BS_Error;
}

bool UHudLayoutEditorLibrary::AddCameraSettingDescriptions()
{
	TObjectPtr<UWidgetBlueprint> const blueprint = LoadObject<UWidgetBlueprint>(nullptr, TEXT("/Game/UI/HUD/WBP_CameraSettings.WBP_CameraSettings"));
	if (!IsValid(blueprint) || !IsValid(blueprint->WidgetTree)
		|| !UCameraSettingsWidget::AddSettingDescriptions(*blueprint->WidgetTree))
	{
		return false;
	}
	for (auto const& setting : GetCameraSettings())
	{
		for (auto const& suffix : {TEXT("Description"), TEXT("DescriptionFit")})
		{
			auto const name = FName(*(setting._id.ToString() + suffix));
			if (!blueprint->WidgetVariableNameToGuidMap.Contains(name))
			{
				blueprint->OnVariableAdded(name);
			}
		}
	}
	FKismetEditorUtilities::CompileBlueprint(blueprint);
	blueprint->MarkPackageDirty();
	return blueprint->Status != BS_Error;
}

bool UHudLayoutEditorLibrary::AddCameraPresetControls()
{
	TObjectPtr<UWidgetBlueprint> const blueprint = LoadObject<UWidgetBlueprint>(nullptr, TEXT("/Game/UI/HUD/WBP_CameraSettings.WBP_CameraSettings"));
	if (!IsValid(blueprint) || !IsValid(blueprint->WidgetTree)
		|| !UCameraSettingsWidget::AddFileControls(*blueprint->WidgetTree))
	{
		return false;
	}
	for (auto const& name : {TEXT("CameraFileActions"), TEXT("CameraFileStatus"), TEXT("ExportCamera"), TEXT("ImportCamera"), TEXT("ExportCameraLabel"), TEXT("ImportCameraLabel")})
	{
		if (!blueprint->WidgetVariableNameToGuidMap.Contains(name))
		{
			blueprint->OnVariableAdded(name);
		}
	}
	FKismetEditorUtilities::CompileBlueprint(blueprint);
	blueprint->MarkPackageDirty();
	return blueprint->Status != BS_Error;
}

bool UHudLayoutEditorLibrary::CreateDesignerHud()
{
	if (IsValid(LoadObject<UWidgetBlueprint>(nullptr, TEXT("/Game/UI/HUD/WBP_GameHUD.WBP_GameHUD"))))
	{
		return true;
	}
	TObjectPtr<UPackage> const fontPackage = CreatePackage(TEXT("/Game/UI/Fonts/F_NanumGothic"));
	TObjectPtr<UFont> const font = NewObject<UFont>(fontPackage, TEXT("F_NanumGothic"), RF_Public | RF_Standalone);
	TObjectPtr<UFontFace> const face = NewObject<UFontFace>(font, TEXT("Regular"));
	face->SourceFilename = FPaths::ProjectContentDir() / TEXT("Slate/Fonts/NanumGothic-Regular.ttf");
	face->LoadingPolicy = EFontLoadingPolicy::Inline;
	TArray<uint8> bytes;
	if (!FFileHelper::LoadFileToArray(bytes, *face->SourceFilename))
	{
		return false;
	}
	face->FontFaceData->SetData(MoveTemp(bytes));
	FTypefaceEntry entry(TEXT("Regular"));
	entry.Font = FFontData(face);
	font->FontCacheType = EFontCacheType::Runtime;
	font->GetMutableInternalCompositeFont().DefaultTypeface.Fonts.Add(entry);
	fontPackage->MarkPackageDirty();
	FAssetRegistryModule::AssetCreated(font);
	TObjectPtr<UPackage> const tablePackage = CreatePackage(TEXT("/Game/UI/Styles/DT_HudRichText"));
	TObjectPtr<UDataTable> const table = NewObject<UDataTable>(tablePackage, TEXT("DT_HudRichText"), RF_Public | RF_Standalone);
	table->RowStruct = FRichTextStyleRow::StaticStruct();
	FRichTextStyleRow normal;
	normal.TextStyle.SetFont(FSlateFontInfo(font, 14)).SetColorAndOpacity(FLinearColor(0.91F, 0.88F, 0.8F));
	table->AddRow(TEXT("Default"), normal);
	auto gold = normal;
	gold.TextStyle.SetColorAndOpacity(FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("E3BD60"))));
	table->AddRow(TEXT("gold"), gold);
	tablePackage->MarkPackageDirty();
	FAssetRegistryModule::AssetCreated(table);
	TObjectPtr<UTestLevelHUDWidget> const preview = NewObject<UTestLevelHUDWidget>();
	preview->WidgetTree = NewObject<UWidgetTree>(preview, TEXT("WidgetTree"));
	preview->BuildDefaultLayout();
	TObjectPtr<UPackage> const package = CreatePackage(TEXT("/Game/UI/HUD/WBP_GameHUD"));
	TObjectPtr<UWidgetBlueprint> const blueprint = CastChecked<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(
		UTestLevelHUDWidget::StaticClass(), package, TEXT("WBP_GameHUD"), BPTYPE_Normal,
		UWidgetBlueprint::StaticClass(), UWidgetBlueprintGeneratedClass::StaticClass()));
	if (IsValid(blueprint->WidgetTree))
	{
		blueprint->WidgetTree->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional);
	}
	blueprint->WidgetTree = DuplicateObject<UWidgetTree>(preview->WidgetTree, blueprint, TEXT("WidgetTree"));
	FKismetEditorUtilities::CompileBlueprint(blueprint);
	package->MarkPackageDirty();
	FAssetRegistryModule::AssetCreated(blueprint);
	return blueprint->Status != BS_Error;
}

bool UHudLayoutEditorLibrary::VerifyDesignerEdits()
{
	TObjectPtr<UWidgetBlueprint> const blueprint = LoadObject<UWidgetBlueprint>(nullptr, TEXT("/Game/UI/HUD/WBP_GameHUD.WBP_GameHUD"));
	if (!IsValid(blueprint) || !IsValid(blueprint->WidgetTree))
	{
		return false;
	}
	// 에셋을 바꾸지 않고 복사본에 디자이너 수정값을 넣어 초기화 후 유지되는지 확인한다.
	TObjectPtr<UTestLevelHUDWidget> const preview = NewObject<UTestLevelHUDWidget>();
	preview->WidgetTree = DuplicateObject<UWidgetTree>(blueprint->WidgetTree, preview, TEXT("WidgetTree"));
	TObjectPtr<UTextBlock> const label = CastChecked<UTextBlock>(preview->WidgetTree->FindWidget(TEXT("QuestText0")));
	TObjectPtr<UButton> const button = CastChecked<UButton>(preview->WidgetTree->FindWidget(TEXT("QuestButton0")));
	TObjectPtr<UCanvasPanelSlot> const slot = CastChecked<UCanvasPanelSlot>(button->Slot);
	auto font = label->GetFont();
	font.Size = 22;
	label->SetFont(font);
	FLinearColor const color(0.4F, 0.7F, 0.3F);
	label->SetColorAndOpacity(color);
	FVector2D const position(17, 174);
	slot->SetPosition(position);
	preview->NativeOnInitialized();
	return label->GetFont().Size == 22 && label->GetColorAndOpacity().GetSpecifiedColor() == color && slot->GetPosition() == position;
}

bool UHudLayoutEditorLibrary::UpgradeCameraReviewPanel()
{
	TObjectPtr<UWidgetBlueprint> const blueprint = LoadObject<UWidgetBlueprint>(nullptr, TEXT("/Game/UI/HUD/WBP_CameraSettings.WBP_CameraSettings"));
	if (!IsValid(blueprint))
	{
		return false;
	}
	TObjectPtr<UCameraSettingsWidget> const preview = NewObject<UCameraSettingsWidget>();
	preview->WidgetTree = NewObject<UWidgetTree>(preview);
	preview->BuildDefaultLayout();
	blueprint->WidgetTree->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional);
	blueprint->WidgetTree = DuplicateObject<UWidgetTree>(preview->WidgetTree, blueprint, TEXT("WidgetTree"));
	TSet<FName> names;
	blueprint->WidgetTree->ForEachWidget([&](TObjectPtr<UWidget> const widget)
	{
		names.Add(widget->GetFName());
		if (!blueprint->WidgetVariableNameToGuidMap.Contains(widget->GetFName()))
		{
			blueprint->OnVariableAdded(widget->GetFName());
		}
	});
	TArray<FName> previousNames;
	blueprint->WidgetVariableNameToGuidMap.GetKeys(previousNames);
	for (auto const name : previousNames)
	{
		if (!names.Contains(name))
		{
			blueprint->OnVariableRemoved(name);
		}
	}
	FKismetEditorUtilities::CompileBlueprint(blueprint);
	blueprint->MarkPackageDirty();
	return blueprint->Status != BS_Error;
}
