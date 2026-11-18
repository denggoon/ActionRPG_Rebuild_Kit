#include "PlayerCharacterSelectionWidget.h"
#include "MannequinAppearanceSubsystem.h"
#include "Engine/SkeletalMesh.h"
#include "PlayerAppearanceComponent.h"
#include "PlayerCharacterProfile.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/PointLightComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/Texture2D.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Brushes/SlateRoundedBoxBrush.h"

namespace
{
	FLinearColor const Gold(.92F,.72F,.25F);
	FLinearColor const Navy(.012F,.024F,.043F,.99F);
}

TSharedRef<SWidget> UPlayerCharacterSelectionWidget::RebuildWidget()
{
	_font=LoadObject<UFont>(nullptr,TEXT("/Game/UI/Fonts/F_NanumGothic.F_NanumGothic"));
	_cardBrushes.SetNum(4);
	_thumbnails.SetNum(4);
	TArray<FString> const suffixes{TEXT("3_5"),TEXT("4_0"),TEXT("4_3"),TEXT("4_5")};
	TArray<FString> const ratios{TEXT("3.5등신"),TEXT("4등신"),TEXT("4.3등신"),TEXT("4.5등신")};
	for (int32 body=0;body<4;++body)
	{
		_thumbnails[body]=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Characters/With/Preview/T_With_%s.T_With_%s"),*suffixes[body],*suffixes[body]));
		_cardBrushes[body].SetResourceObject(_thumbnails[body]);
		_cardBrushes[body].ImageSize=FVector2D(130,182);
	}
	static FButtonStyle const choice=FButtonStyle()
		.SetNormal(FSlateRoundedBoxBrush(FLinearColor::White,6,FLinearColor(.45F,.50F,.55F),1))
		.SetHovered(FSlateRoundedBoxBrush(FLinearColor::White,6,Gold,1))
		.SetPressed(FSlateRoundedBoxBrush(FLinearColor(.8F,.8F,.8F),6,Gold,1))
		.SetDisabled(FSlateRoundedBoxBrush(FLinearColor::White,6,FLinearColor(.3F,.35F,.4F),1));
	static FSlateRoundedBoxBrush const panel(Navy,12,Gold,1);
	static FSlateRoundedBoxBrush const preview(FLinearColor::White,10);
	auto const text=[this](FString const& label,int32 const size=18)
	{
		return SNew(STextBlock).Text(FText::FromString(label)).Font(FSlateFontInfo(_font,size)).ColorAndOpacity(FLinearColor(.94F,.93F,.87F));
	};
	auto const button=[&text](FString const& label,TFunction<FReply()> const action)
	{
		return SNew(SButton).ButtonStyle(&choice).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center)
			.ContentPadding(FMargin(16,10)).ButtonColorAndOpacity(FLinearColor(.07F,.12F,.17F)).OnClicked_Lambda(action)[text(label)];
	};
	auto const tab=[this,&text](int32 const family,FString const& label)
	{
		return SNew(SButton).ButtonStyle(&choice).IsFocusable(false).HAlign(HAlign_Center).VAlign(VAlign_Center).ContentPadding(FMargin(12,10))
			.ButtonColorAndOpacity_Lambda([this,family] { return _family==family ? FLinearColor(.33F,.27F,.12F) : FLinearColor(.07F,.12F,.17F); })
			.OnClicked_Lambda([this,family] { SelectFamily(family);return FReply::Handled(); })[text(label,20)];
	};
	auto const card=[this,&ratios](int32 const body)
	{
		return SNew(SButton).ButtonStyle(&choice).IsFocusable(false).HAlign(HAlign_Fill).VAlign(VAlign_Fill).ContentPadding(8)
			.IsEnabled_Lambda([this,body] { return IsBodyAvailable(body); })
			.ButtonColorAndOpacity_Lambda([this,body] { return _familyBodies[_family]==body && IsBodyAvailable(body) ? FLinearColor(.27F,.22F,.10F) : FLinearColor(.045F,.08F,.12F); })
			.OnClicked_Lambda([this,body] { SelectBody(body);return FReply::Handled(); })
			[SNew(SVerticalBox)
			 +SVerticalBox::Slot().FillHeight(1)[SNew(SOverlay)
			  +SOverlay::Slot()[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
			   [SNew(SImage).Image_Lambda([this,body] { return _family==0 ? &_previewBrush : &_cardBrushes[body]; })
			    .Visibility_Lambda([this,body] { return IsBodyAvailable(body) && (_family==1 || (IsValid(_appearance) && !_appearance->IsLoading())) ? EVisibility::Visible : EVisibility::Hidden; })]]
			  +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			   [SNew(STextBlock).Text(FText::FromString(TEXT("리소스 준비 중"))).Font(FSlateFontInfo(_font,16)).ColorAndOpacity(FLinearColor(.58F,.64F,.69F))
			    .Visibility_Lambda([this,body] { return IsBodyAvailable(body) ? EVisibility::Collapsed : EVisibility::Visible; })]]
			 +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,6)
			 [SNew(STextBlock).Text(FText::FromString(ratios[body])).Font(FSlateFontInfo(_font,18)).ColorAndOpacity(Gold)]];
	};
	auto const left=SNew(SVerticalBox)
		+SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)[text(TEXT("캐릭터"),16)]
		+SVerticalBox::Slot().AutoHeight().Padding(0,0,0,18)[SNew(SHorizontalBox)
		 +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,4,0)[tab(0,TEXT("서윤"))]
		 +SHorizontalBox::Slot().FillWidth(1).Padding(4,0,0,0)[tab(1,TEXT("위드"))]]
		+SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)[text(TEXT("체형"),16)]
		+SVerticalBox::Slot().FillHeight(1).Padding(0,0,0,8)[SNew(SHorizontalBox)
		 +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,4,0)[card(0)]
		 +SHorizontalBox::Slot().FillWidth(1).Padding(4,0,0,0)[card(1)]]
		+SVerticalBox::Slot().FillHeight(1)[SNew(SHorizontalBox)
		 +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,4,0)[card(2)]
		 +SHorizontalBox::Slot().FillWidth(1).Padding(4,0,0,0)[card(3)]]
		+SVerticalBox::Slot().AutoHeight().Padding(0,10,0,0)[text(TEXT("준비 중인 체형은 리소스 추가 후 선택할 수 있습니다."),14)];
	auto const right=SNew(SBorder).BorderImage(&preview).BorderBackgroundColor(FLinearColor(.025F,.045F,.068F)).Padding(12)
		[SNew(SVerticalBox)
		 +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,4)
		 [SNew(STextBlock).Text_Lambda([this] { return CandidateName(); }).Font(FSlateFontInfo(_font,24)).ColorAndOpacity(Gold)]
		 +SVerticalBox::Slot().FillHeight(1)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
		  [SNew(SImage).Image(&_previewBrush).Visibility_Lambda([this] { return IsValid(_appearance) && !_appearance->IsLoading() ? EVisibility::Visible : EVisibility::Hidden; })]]
		 +SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
		  +SHorizontalBox::Slot().FillWidth(1).Padding(2)[button(TEXT("왼쪽으로 보기"),[this] { _previewYaw-=30;RefreshPreview();return FReply::Handled(); })]
		  +SHorizontalBox::Slot().FillWidth(1).Padding(2)[button(TEXT("오른쪽으로 보기"),[this] { _previewYaw+=30;RefreshPreview();return FReply::Handled(); })]]];
	auto const apply=SNew(SButton).ButtonStyle(&choice).IsFocusable(false).ContentPadding(FMargin(16,10)).HAlign(HAlign_Center).VAlign(VAlign_Center)
		.ButtonColorAndOpacity(Gold).OnClicked_Lambda([this] { ApplySelection();return FReply::Handled(); })
		[SNew(STextBlock).Text(FText::FromString(TEXT("선택 적용"))).Font(FSlateFontInfo(_font,18)).ColorAndOpacity(FLinearColor(.025F,.035F,.045F))];
	apply->SetEnabled(TAttribute<bool>::CreateLambda([this] { return IsValid(_appearance) && !_appearance->IsLoading() && _candidate!=INDEX_NONE; }));
	return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0,0,0,.65F)).Padding(20)
	[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
	 [SNew(SBox).WidthOverride(1060).HeightOverride(760)
	  [SNew(SBorder).BorderImage(&panel).BorderBackgroundColor(FLinearColor::White).Padding(26)
	   [SNew(SVerticalBox)
	    +SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
	     +SHorizontalBox::Slot().FillWidth(1)[text(TEXT("캐릭터 · 체형"),28)]
	     +SHorizontalBox::Slot().AutoWidth()[button(TEXT("닫기"),[this] { _closeRequested.ExecuteIfBound();return FReply::Handled(); })]]
	    +SVerticalBox::Slot().AutoHeight().Padding(0,8,0,16)
	    [SNew(STextBlock).Text_Lambda([this] { return CurrentName(); }).Font(FSlateFontInfo(_font,16)).ColorAndOpacity(Gold)]
	    +SVerticalBox::Slot().FillHeight(1)[SNew(SHorizontalBox)
	     +SHorizontalBox::Slot().FillWidth(.52F).Padding(0,0,22,0)[left]
	     +SHorizontalBox::Slot().FillWidth(.48F)[right]]
	    +SVerticalBox::Slot().AutoHeight().Padding(0,14,0,10)
	    [SNew(STextBlock).Text_Lambda([this] { return FText::FromString(_status); }).Font(FSlateFontInfo(_font,16)).AutoWrapText(true).ColorAndOpacity(Gold)]
	    +SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
	     +SHorizontalBox::Slot().FillWidth(1)[text(TEXT("체력·의뢰·카메라 설정은 유지됩니다."),15)]
	     +SHorizontalBox::Slot().AutoWidth().Padding(8,0)[button(TEXT("취소"),[this] { _closeRequested.ExecuteIfBound();return FReply::Handled(); })]
	     +SHorizontalBox::Slot().AutoWidth()[apply]]]]]];
}

FText UPlayerCharacterSelectionWidget::CandidateName() const
{
	return FText::FromString(IsValid(_appearance) ? _appearance->GetProfileLabel(_candidate) : TEXT("선택 없음"));
}
FText UPlayerCharacterSelectionWidget::CurrentName() const
{
	auto const index = IsValid(_appearance) ? _appearance->GetSelectedIndex() : 0;
	return FText::FromString(TEXT("현재 적용: ")+(IsValid(_appearance) ? _appearance->GetProfileLabel(index) : FString(TEXT("서윤 · 4.5등신"))));
}

bool UPlayerCharacterSelectionWidget::IsBodyAvailable(int32 const body) const
{
	return IsValid(_appearance) && _appearance->GetBodyProfile(_family==0 ? FName(TEXT("Seoyoon")) : FName(TEXT("With")),body)!=INDEX_NONE;
}

void UPlayerCharacterSelectionWidget::SelectBody(int32 const body)
{
	if (IsBodyAvailable(body))
	{
		Select(_appearance->GetBodyProfile(_family==0 ? FName(TEXT("Seoyoon")) : FName(TEXT("With")),body));
	}
}

void UPlayerCharacterSelectionWidget::SelectFamily(int32 const family)
{
	_family=FMath::Clamp(family,0,1);
	SelectBody(_familyBodies[_family]);
}

void UPlayerCharacterSelectionWidget::BeginSelection()
{
	_appearance=GetOwningPlayerPawn()->FindComponentByClass<UPlayerAppearanceComponent>();
	if (!IsValid(_appearance))
	{
		_status=TEXT("캐릭터 선택 기능을 사용할 수 없습니다.");
		return;
	}
	_preparedDelegate=_appearance->_onPrepared.AddUObject(this,&UPlayerCharacterSelectionWidget::Prepared);
	Select(_appearance->GetSelectedIndex());
}

void UPlayerCharacterSelectionWidget::EndSelection()
{
	if (IsValid(_appearance))
	{
		_appearance->_onPrepared.Remove(_preparedDelegate);
	}
	if (IsValid(_previewActor))
	{
		_previewActor->Destroy();
	}
	_previewActor=nullptr;
	_previewMesh=nullptr;
	_capture=nullptr;
	_target=nullptr;
	_previewMaterial=nullptr;
	_previewBrush.SetResourceObject(nullptr);
}

void UPlayerCharacterSelectionWidget::NativeDestruct()
{
	EndSelection();
	Super::NativeDestruct();
}

void UPlayerCharacterSelectionWidget::Select(int32 const index)
{
	if (!IsValid(_appearance) || index==INDEX_NONE)
	{
		return;
	}
	_family=_appearance->GetFamily(index)==TEXT("With") ? 1 : 0;
	for (int32 body=0;body<4;++body)
	{
		if (_appearance->GetBodyProfile(_appearance->GetFamily(index),body)==index)
		{
			_familyBodies[_family]=body;
			break;
		}
	}
	_candidate=index;
	_status=TEXT("캐릭터 자료를 준비하고 있습니다…");
	if (IsValid(_previewMesh))
	{
		_previewMesh->SetVisibility(false);
	}
	if (IsValid(_appearance))
	{
		_appearance->Prepare(index);
	}
}

void UPlayerCharacterSelectionWidget::Prepared(int32 const index,bool const success)
{
	if (index!=_candidate || !IsVisible())
	{
		return;
	}
	_status=success ? TEXT("미리보기입니다. ‘선택 적용’을 누르면 플레이어가 바뀝니다.") : TEXT("캐릭터 자료를 불러오지 못했습니다.");
	if (success)
	{
		RefreshPreview();
	}
}

bool UPlayerCharacterSelectionWidget::ApplySelection()
{
	if (!IsValid(_appearance) || _appearance->IsLoading())
	{
		_status=TEXT("자료 준비가 끝난 뒤 적용해 주세요.");
		return false;
	}
	FString error;
	if (!_appearance->ApplyPrepared(_candidate,error))
	{
		_status=error;
		return false;
	}
	_closeRequested.ExecuteIfBound();
	return true;
}

void UPlayerCharacterSelectionWidget::RefreshPreview()
{
	auto const profile=IsValid(_appearance) ? _appearance->GetPrepared() : nullptr;
	if (!IsValid(profile) || !IsValid(profile->_mesh))
	{
		return;
	}
	if (!IsValid(_previewActor))
	{
		FActorSpawnParameters parameters;
		parameters.ObjectFlags |= RF_Transient;
		_previewActor=GetWorld()->SpawnActor<AActor>(FVector(0,0,100000),FRotator::ZeroRotator,parameters);
		_previewActor->Tags.Add(TEXT("PlayerSelectionPreview"));
		_previewActor->SetActorEnableCollision(false);
		_previewMesh=NewObject<USkeletalMeshComponent>(_previewActor);
		_previewActor->SetRootComponent(_previewMesh);
		_previewActor->AddInstanceComponent(_previewMesh);
		_previewMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		_previewMesh->SetCastShadow(false);
		_previewMesh->RegisterComponent();
		_previewActor->SetActorLocation(FVector(0,0,100000));
		_target=NewObject<UTextureRenderTarget2D>(this);
		_target->ClearColor=FLinearColor::Transparent;
		_target->InitAutoFormat(480,640);
		_capture=NewObject<USceneCaptureComponent2D>(_previewActor);
		_previewActor->AddInstanceComponent(_capture);
		_capture->RegisterComponent();
		_capture->TextureTarget=_target;
		_capture->CaptureSource=ESceneCaptureSource::SCS_SceneColorHDR;
		_capture->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
		_capture->ShowOnlyActorComponents(_previewActor);
		_capture->bCaptureEveryFrame=false;
		_capture->bCaptureOnMovement=false;
		_capture->ProjectionType=ECameraProjectionMode::Orthographic;
		_capture->OrthoWidth=165;
		_capture->ShowFlags.SetAtmosphere(false);
		_capture->ShowFlags.SetFog(false);
		_capture->ShowFlags.SetPostProcessing(false);
		_capture->SetWorldLocation(FVector(350,0,100090));
		_capture->SetWorldRotation(FRotator(0,180,0));
		auto const material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Characters/With/Preview/M_PlayerPreview.M_PlayerPreview"));
		_previewMaterial=UMaterialInstanceDynamic::Create(material,this);
		if (IsValid(_previewMaterial))
		{
			_previewMaterial->SetTextureParameterValue(TEXT("Preview"),_target);
			_previewBrush.SetResourceObject(_previewMaterial);
			_previewBrush.ImageSize=FVector2D(480,640);
		}
		for (auto const& position : {FVector(200,-150,100200),FVector(150,150,100150)})
		{
			auto const light=NewObject<UPointLightComponent>(_previewActor);
			_previewActor->AddInstanceComponent(light);
			light->SetIntensity(35000);
			light->SetAttenuationRadius(700);
			light->SetCastShadows(false);
			light->RegisterComponent();
			light->SetWorldLocation(position);
		}
	}
	_previewMesh->SetVisibility(true);
	_previewMesh->SetAnimation({});
	auto const subsystem = MakeWeakObjectPtr(GetWorld()->GetSubsystem<UMannequinAppearanceSubsystem>());
	auto const kit = UMannequinAppearanceSubsystem::IsMannequinOnly();
	auto const mannequin = !kit && subsystem.IsValid() && subsystem->IsEnabled() && IsValid(profile->_mesh)
		? UMannequinAppearanceSubsystem::ResolveMannequin(*profile->_mesh) : TObjectPtr<USkeletalMesh>();
	_previewMesh->SetSkeletalMeshAsset(IsValid(mannequin) ? mannequin : profile->_mesh);
	_previewMesh->EmptyOverrideMaterials();
	// 미리보기에서는 고정 광원을 쓰는 공통 카툰 재질로 체형을 비교한다.
	for (int32 slot=0; !kit && !IsValid(mannequin) && slot<profile->_materials.Num(); ++slot)
	{
		_previewMesh->SetMaterial(slot,profile->_materials[slot]._cel);
	}
	_previewMesh->SetRelativeRotation(FRotator(0,-90+_previewYaw,0));
	_previewMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	_previewMesh->PlayAnimation(profile->_idle,true);
	_capture->CaptureScene();
}

void UPlayerCharacterSelectionWidget::NativeTick(FGeometry const& geometry,float const deltaSeconds)
{
	Super::NativeTick(geometry,deltaSeconds);
	_captureElapsed+=deltaSeconds;
	if (IsValid(_capture) && IsVisible() && _captureElapsed>=1.0F/20)
	{
		_captureElapsed=0;
		_capture->CaptureScene();
	}
}
