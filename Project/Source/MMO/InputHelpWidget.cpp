#include "InputHelpWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Misc/Paths.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElements.h"
#include "Fonts/FontMeasure.h"
#include "Fonts/CompositeFont.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"

namespace
{
	FLinearColor const Navy(.0025F, .008F, .017F, .99F);
	FLinearColor const Gold(1, .7F, .19F);
	FLinearColor const Teal(.05F, .9F, .86F);
	FLinearColor const Blue(.2F, .62F, 1);
	FLinearColor const Purple(.7F, .48F, 1);
	FLinearColor const White(.94F, .95F, .93F);

	FString KeyLabel(FKey const key)
	{
		static TMap<FKey, FString> const labels = {
			{EKeys::SpaceBar, TEXT("Space")}, {EKeys::LeftShift, TEXT("Shift")}, {EKeys::RightShift, TEXT("Shift")},
			{EKeys::LeftControl, TEXT("Ctrl")}, {EKeys::RightControl, TEXT("Ctrl")},
			{EKeys::LeftAlt, TEXT("Alt")}, {EKeys::RightAlt, TEXT("Alt")},
			{EKeys::LeftMouseButton, TEXT("좌클릭")}, {EKeys::RightMouseButton, TEXT("우클릭")},
			{EKeys::ThumbMouseButton2, TEXT("마우스 앞으로")}, {EKeys::ThumbMouseButton, TEXT("마우스 뒤로")}, {EKeys::MouseScrollUp, TEXT("휠 위")}, {EKeys::MouseScrollDown, TEXT("휠 아래")},
			{EKeys::Up, TEXT("↑")}, {EKeys::Down, TEXT("↓")}, {EKeys::Left, TEXT("←")}, {EKeys::Right, TEXT("→")},
			{EKeys::Insert, TEXT("Ins")}, {EKeys::Delete, TEXT("Del")}, {EKeys::PageUp, TEXT("PgUp")}, {EKeys::PageDown, TEXT("PgDn")},
			{EKeys::Escape, TEXT("Esc")}, {EKeys::BackSpace, TEXT("←")}, {EKeys::CapsLock, TEXT("Caps")},
			{EKeys::LeftCommand, TEXT("Win")}, {EKeys::Tilde, TEXT("~")}, {EKeys::Hyphen, TEXT("-")},
			{EKeys::Equals, TEXT("=")}, {EKeys::LeftBracket, TEXT("[")}, {EKeys::RightBracket, TEXT("]")},
			{EKeys::Backslash, TEXT("\\")}, {EKeys::Semicolon, TEXT(";")}, {EKeys::Apostrophe, TEXT("'")},
			{EKeys::Comma, TEXT(",")}, {EKeys::Period, TEXT(".")}, {EKeys::Slash, TEXT("/")}
		};
		if (labels.Contains(key))
		{
			return labels[key];
		}
		return key.GetDisplayName().ToString();
	}
}

void UInputHelpWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(false);
	WidgetTree->RootWidget = WidgetTree->ConstructWidget<UCanvasPanel>();
	_font = LoadObject<UFont>(nullptr, TEXT("/Game/UI/Fonts/F_NanumGothic.F_NanumGothic"));
	for (auto const& name : {TEXT("Mouse"), TEXT("KeyNeutral"), TEXT("KeyGold"), TEXT("KeyTeal"), TEXT("KeyBlue"), TEXT("KeyPurple"), TEXT("TabSelected")})
	{
		_images.Add(name, LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/UI/InputHelp/T_%s.T_%s"), name, name)));
	}
	RefreshBindings();
}

void UInputHelpWidget::RefreshBindings()
{
	_bindings.Reset();
	TMap<FString, FString> const captions = {
		{TEXT("MoveForward"), TEXT("이동")}, {TEXT("MoveBackward"), TEXT("이동")}, {TEXT("MoveLeft"), TEXT("이동")}, {TEXT("MoveRight"), TEXT("이동")},
		{TEXT("Attack"), TEXT("공격")}, {TEXT("Orbit"), TEXT("회전")}, {TEXT("ZoomIn"), TEXT("확대")}, {TEXT("ZoomOut"), TEXT("축소")},
		{TEXT("Target"), TEXT("주목")}, {TEXT("PreviousTarget"), TEXT("이전")}, {TEXT("NextTarget"), TEXT("다음")},
		{TEXT("JumpOrQuickStep"), TEXT("점프 / 퀵스텝")}, {TEXT("Guard"), TEXT("가드 유지 · 공격 시 킥")}, {TEXT("Dodge"), TEXT("구르기")},
		{TEXT("Style"), TEXT("화풍")}, {TEXT("CameraPreset"), TEXT("카메라")}, {TEXT("ResetPosition"), TEXT("위치 복원")},
		{TEXT("Mannequin"), TEXT("마네킹")}, {TEXT("SeoyoonBody"), TEXT("서윤 체형")}, {TEXT("WithBody"), TEXT("위드 체형")},
		{TEXT("ScreenshotMode"), TEXT("UI 숨김")}, {TEXT("ScreenshotCapture"), TEXT("촬영")}, {TEXT("ScreenshotExit"), TEXT("복귀")},
		{TEXT("ToggleOrientation"), TEXT("가로·세로")}, {TEXT("WorldMap"), TEXT("월드맵")}
	};
	for (auto const& path : {TEXT("/Game/Input/IMC_Gameplay.IMC_Gameplay"), TEXT("/Game/Input/IMC_Development.IMC_Development")})
	{
		TObjectPtr<UInputMappingContext> const context = LoadObject<UInputMappingContext>(nullptr, path);
		if (!IsValid(context))
		{
			continue;
		}
		for (auto const& mapping : context->GetMappings())
		{
			auto name = mapping.Action->GetName();
			name.RemoveFromStart(TEXT("IA_"));
			if (name == TEXT("LookX") || name == TEXT("LookY"))
			{
				continue;
			}
			auto const idle = name.StartsWith(TEXT("Idle"));
			auto const caption = idle ? TEXT("대기 ") + name.RightChop(4) : captions.FindRef(name);
			auto const tab = idle || name == TEXT("ResetPosition") || name==TEXT("Mannequin") || name==TEXT("SeoyoonBody") || name==TEXT("WithBody") ? 2 : name.StartsWith(TEXT("Screenshot")) || name == TEXT("ToggleOrientation") || name == TEXT("Style") || name == TEXT("CameraPreset") ? 1 : 0;
			_bindings.Add({mapping.Key, name, caption, tab});
		}
	}
	_bindings.Add({EKeys::F1, TEXT("Help"), TEXT("도움말"), 1});
	_bindings.Add({EKeys::F11, TEXT("Fullscreen"), TEXT("전체화면"), 1});
	_bindings.Add({EKeys::F12, TEXT("InputMode"), TEXT("입력 모드"), 2});
	_bindings.Add({EKeys::Tilde, TEXT("Console"), TEXT("콘솔"), 2});
	InvalidateLayoutAndVolatility();
}

bool UInputHelpWidget::HasBinding(FKey const key, FString const& action) const
{
	return _bindings.ContainsByPredicate([key, &action](FInputHelpBinding const& item)
	{
		return item._key == key && item._action == action;
	});
}

void UInputHelpWidget::SelectTab(int32 const tab)
{
	_tab = FMath::Clamp(tab, 0, 2);
	InvalidateLayoutAndVolatility();
}

bool UInputHelpWidget::IsPortrait() const
{
	auto const size = GetCachedGeometry().GetLocalSize();
	return size.Y > size.X;
}

FVector2D UInputHelpWidget::GetDesignSize() const
{
	return IsPortrait() ? FVector2D(1100, 1640) : FVector2D(1800, 1110);
}

float UInputHelpWidget::GetPanelScale() const
{
	auto const size = GetCachedGeometry().GetLocalSize() - FVector2D(64);
	auto const design = GetDesignSize();
	return FMath::Max(.1F, float(FMath::Min3(size.X / design.X, size.Y / design.Y, 1.0)));
}

FVector2D UInputHelpWidget::GetPanelOrigin() const
{
	return (GetCachedGeometry().GetLocalSize() - GetDesignSize() * GetPanelScale()) * .5;
}

FVector2D UInputHelpWidget::GetClosePosition() const
{
	return GetPanelOrigin() + FVector2D(GetDesignSize().X - 52, 50) * GetPanelScale();
}

FVector2D UInputHelpWidget::GetTabPosition(int32 const tab) const
{
	return GetPanelOrigin() + FVector2D(50 + tab * 330 + 155, 153) * GetPanelScale();
}

FString UInputHelpWidget::KeysFor(TArray<FString> const& actions) const
{
	TArray<FString> labels;
	for (auto const& item : _bindings)
	{
		if (actions.Contains(item._action))
		{
			labels.AddUnique(KeyLabel(item._key));
		}
	}
	return FString::Join(labels, TEXT(" / "));
}

int32 UInputHelpWidget::NativePaint(FPaintArgs const& args, FGeometry const& geometry, FSlateRect const& cullingRect,
	FSlateWindowElementList& elements, int32 layer, FWidgetStyle const& style, bool const enabled) const
{
	layer = Super::NativePaint(args, geometry, cullingRect, elements, layer, style, enabled) + 1;
	auto const scale = GetPanelScale();
	auto const origin = GetPanelOrigin();
	auto const design = GetDesignSize();
	auto const portrait = IsPortrait();
	auto const font = [&](int32 const size, bool const bold)
	{
		static auto const boldFace = MakeShared<FCompositeFont>(FName(TEXT("Bold")), FPaths::ProjectContentDir() / TEXT("Slate/Fonts/NanumGothic-Bold.ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
		return bold
			? FSlateFontInfo(boldFace, FMath::Max(1, FMath::RoundToInt(size * scale)), TEXT("Bold"))
			: FSlateFontInfo(_font, FMath::Max(1, FMath::RoundToInt(size * scale)));
	};
	auto const measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	auto const image = [&](FName const name, FVector2D const position, FVector2D const size, bool const stretch = true)
	{
		auto const texture = _images.FindRef(name);
		if (!texture)
		{
			return;
		}
		FSlateBrush brush;
		brush.SetResourceObject(texture);
		brush.ImageSize = stretch ? FVector2D(128, 48) : FVector2D(texture->GetSizeX(), texture->GetSizeY());
		brush.DrawAs = stretch ? ESlateBrushDrawType::Box : ESlateBrushDrawType::Image;
		brush.Margin = stretch ? FMargin(.12F, .3F) : FMargin(0);
		FSlateDrawElement::MakeBox(elements, layer++, geometry.ToPaintGeometry(size * scale, FSlateLayoutTransform(origin + position * scale)), &brush, ESlateDrawEffect::None, FLinearColor::White);
	};
	auto const box = [&](FVector2D const position, FVector2D const size, FLinearColor const color, float const radius = 8, FLinearColor const border = FLinearColor::Transparent)
	{
		FSlateRoundedBoxBrush const brush(color, radius * scale, border, border.A > 0 ? 1.5F * scale : 0);
		FSlateDrawElement::MakeBox(elements, layer++, geometry.ToPaintGeometry(size * scale, FSlateLayoutTransform(origin + position * scale)), &brush, ESlateDrawEffect::None, color);
	};
	auto const text = [&](FString const& value, FVector2D const position, int32 const size = 22, FLinearColor const color = White, bool const bold = false)
	{
		FSlateDrawElement::MakeText(elements, layer++, geometry.ToPaintGeometry(FSlateLayoutTransform(origin + position * scale)), value,
			font(size, bold), ESlateDrawEffect::None, color);
	};
	// 표시하는 글꼴의 실제 치수로 정렬해 해상도에 따라 중심이 달라지지 않게 한다.
	auto const centered = [&](FString const& value, FVector2D const position, FVector2D const size, int32 const pointSize, FLinearColor const color = White, bool const bold = true)
	{
		auto const extent = FVector2D(measure->Measure(value, font(pointSize, bold))) / scale;
		text(value, position + (size - extent) * .5, pointSize, color, bold);
	};
	auto const line = [&](TArray<FVector2D> const& points, FLinearColor const color)
	{
		TArray<FVector2D> actual;
		for (auto const& point : points)
		{
			actual.Add(origin + point * scale);
		}
		FSlateDrawElement::MakeLines(elements, layer++, geometry.ToPaintGeometry(), actual, ESlateDrawEffect::None, color, true, 2 * scale);
	};
	FSlateRoundedBoxBrush const scrim(FLinearColor(0, 0, 0, .62F), 0);
	FSlateDrawElement::MakeBox(elements, layer++, geometry.ToPaintGeometry(), &scrim, ESlateDrawEffect::None, FLinearColor(0, 0, 0, .62F));
	box({0, 0}, design, Navy, 18, Gold);
	box({2, 2}, design - FVector2D(4), FLinearColor(.002F, .006F, .014F, .99F), 18, Gold * FLinearColor(.6F, .6F, .6F, 1));
	text(TEXT("조작 도움말"), {48, 32}, 45, White, true);
	text(portrait ? TEXT("키보드와 마우스의 현재 키 배치") : TEXT("키보드와 마우스 조작을 한눈에 확인하세요."), {portrait ? 50.0 : 360.0, portrait ? 89.0 : 48.0}, 21);
	text(TEXT("×"), {design.X - 76, 25}, 46, Gold);
	TArray<FString> const tabs = {TEXT("기본 조작"), TEXT("화면 · 촬영"), TEXT("개발 · 테스트")};
	for (int32 index = 0; index < tabs.Num(); ++index)
	{
		image(index == _tab ? TEXT("TabSelected") : TEXT("KeyNeutral"), {50 + index * 330.0, 125}, {320, 64});
		centered(tabs[index], {50 + index * 330.0, 125}, {320, 64}, 25, index == _tab ? Navy : White, index == _tab);
	}
	box({30, 190}, {design.X - 60, design.Y - 315}, FLinearColor(.003F, .01F, .021F), 16, FLinearColor(.015F, .03F, .05F));
	auto const keyboard = FVector2D(50, 235);
	auto const unit = portrait ? 50.0 : 56.0;
	box(keyboard - FVector2D(12), {unit * 19.3, 420}, FLinearColor(.004F, .008F, .013F), 14, FLinearColor(.06F, .08F, .1F));
	auto const drawKey = [&](FString const& name, float const x, float const y, float const width = 1)
	{
		auto const key = FKey(FName(*name));
		auto caption = FString();
		auto color = FLinearColor(.22F, .28F, .33F);
		for (auto const& binding : _bindings)
		{
			if (binding._key == key && (binding._tab == _tab || key == EKeys::F1))
			{
				caption = binding._caption;
				color = _tab == 2 ? Purple : _tab == 1 ? Blue : binding._action.StartsWith(TEXT("Move")) ? Teal : Gold;
				break;
			}
		}
		auto const position = keyboard + FVector2D(x * unit, y);
		auto const keySize = FVector2D(width * unit - 5, 57);
		auto const keyImage = caption.IsEmpty() ? TEXT("KeyNeutral") : _tab == 2 ? TEXT("KeyPurple") : _tab == 1 ? TEXT("KeyBlue") : color == Teal ? TEXT("KeyTeal") : TEXT("KeyGold");
		image(keyImage, position, keySize);
		auto const display = KeyLabel(key);
		auto const available = width * unit - 15;
		auto const measured = measure->Measure(display, FSlateFontInfo(_font, 20)).X;
		auto const keyFont = FMath::Clamp(FMath::FloorToInt(20 * available / FMath::Max(measured, 1.0F)), 11, 20);
		centered(display, position + FVector2D(0, caption.IsEmpty() ? 0 : 2), {keySize.X, caption.IsEmpty() ? 57.0 : 30.0}, keyFont);
		if (!caption.IsEmpty())
		{
			auto const captionWidth = measure->Measure(caption, FSlateFontInfo(_font, 13)).X;
			auto const captionFont = FMath::Clamp(FMath::FloorToInt(13 * available / FMath::Max(captionWidth, 1.0F)), 9, 13);
			centered(caption, position + FVector2D(0, 30), {keySize.X, 22}, captionFont, color);
		}
	};
	drawKey(TEXT("Escape"), 0, 0);
	for (int32 index = 1; index <= 12; ++index)
	{
		drawKey(FString::Printf(TEXT("F%d"), index), 1.5F + (index - 1) + ((index - 1) / 4) * .5F, 0);
	}
	TArray<FString> const rows = {
		TEXT("Tilde One Two Three Four Five Six Seven Eight Nine Zero Hyphen Equals BackSpace:2"),
		TEXT("Tab:1.5 Q W E R T Y U I O P LeftBracket RightBracket Backslash:1.5"),
		TEXT("CapsLock:1.75 A S D F G H J K L Semicolon Apostrophe Enter:2.25"),
		TEXT("LeftShift:2.25 Z X C V B N M Comma Period Slash RightShift:2.75"),
		TEXT("LeftControl:1.25 LeftCommand:1.25 LeftAlt:1.25 SpaceBar:6.25 RightAlt:1.25 Fn:1.25 Menu:1.25 RightControl:1.25")
	};
	for (int32 row = 0; row < rows.Num(); ++row)
	{
		TArray<FString> keys;
		rows[row].ParseIntoArray(keys, TEXT(" "));
		auto x = 0.0F;
		for (auto const& token : keys)
		{
			FString name;
			FString widthText;
			auto const split = token.Split(TEXT(":"), &name, &widthText);
			auto const width = split ? FCString::Atof(*widthText) : 1.0F;
			drawKey(split ? name : token, x, 76 + row * 66, width);
			x += width;
		}
	}
	for (int32 row = 0; row < 2; ++row)
	{
		TArray<FString> const navigation = row == 0 ? TArray<FString>{TEXT("Insert"), TEXT("Home"), TEXT("PageUp")} : TArray<FString>{TEXT("Delete"), TEXT("End"), TEXT("PageDown")};
		for (int32 index = 0; index < 3; ++index)
		{
			drawKey(navigation[index], 16 + index, 76 + row * 66);
		}
	}
	drawKey(TEXT("Up"), 17, 274);
	drawKey(TEXT("Left"), 16, 340);
	drawKey(TEXT("Down"), 17, 340);
	drawKey(TEXT("Right"), 18, 340);

	// 마우스 외형은 이미지로 유지하고 조작 설명은 현재 매핑에 맞춰 따로 표시한다.
	auto const mouseOrigin = portrait ? FVector2D(595, 830) : FVector2D(1250, 235);
	auto const mouseScale = portrait ? .88 : 1.0;
	auto const mp = [&](FVector2D const p) { return mouseOrigin + p * mouseScale; };
	 auto const mouseText = [&](FString const& value, FVector2D const position, int32 const size, FLinearColor const color = White)
	 {
		text(value, mp(position), FMath::RoundToInt(size * mouseScale), color);
	 };
	image(TEXT("Mouse"), mp({98, 95}), {280 * mouseScale, 470 * mouseScale}, false);
	auto const callout = [&](FVector2D const position, FVector2D const size, FLinearColor const color)
	{
		box(mp(position), size * mouseScale, Navy, 6, color);
	};
	callout({0, 0}, {156, 83}, Gold);
	callout({280, 0}, {210, 83}, Blue);
	callout({325, 260}, {170, 80}, Purple);
	callout({20, 445}, {190, 80}, Gold);
	line({mp({178, 180}), mp({75, 83})}, Gold);
	line({mp({295, 180}), mp({380, 83})}, Blue);
	line({mp({237, 215}), mp({325, 288})}, Purple);
	line({mp({130, 330}), mp({100, 445})}, Gold);
	box(mp({171, 173}), {14 * mouseScale, 14 * mouseScale}, Gold, 7);
	box(mp({288, 173}), {14 * mouseScale, 14 * mouseScale}, Blue, 7);
	box(mp({230, 208}), {14 * mouseScale, 14 * mouseScale}, Purple, 7);
	box(mp({123, 323}), {14 * mouseScale, 14 * mouseScale}, Gold, 7);
	mouseText(KeysFor({TEXT("Attack")}), {16, 12}, 22, Gold);
	mouseText(TEXT("공격"), {16, 46}, 20);
	mouseText(KeysFor({TEXT("Orbit")}) + TEXT(" + 이동"), {296, 12}, 22, Blue);
	mouseText(TEXT("카메라 회전"), {296, 46}, 20);
	mouseText(TEXT("휠 위 / 아래"), {340, 272}, 21, Purple);
	mouseText(TEXT("확대 / 축소"), {340, 306}, 20);
	mouseText(TEXT("측면 뒤: 구르기"), {34, 457}, 17, Gold);
	mouseText(TEXT("측면 앞: 가드 유지"), {34, 491}, 17);
	mouseText(TEXT("가드 중 공격: 킥 2타"), {34, 533}, 17);
	TArray<TArray<FString>> groups;
	TArray<FString> titles;
	TArray<FString> descriptions;
	if (_tab == 0)
	{
		groups = {{TEXT("MoveForward"), TEXT("MoveBackward"), TEXT("MoveLeft"), TEXT("MoveRight")}, {TEXT("Target")}, {TEXT("PreviousTarget"), TEXT("NextTarget")}, {TEXT("Dodge")}, {TEXT("JumpOrQuickStep")}};
		titles = {TEXT("이동"), TEXT("주목 · 설정에 따라 유지 / 토글"), TEXT("주목 중 이전 / 다음 대상"), TEXT("구르기"), TEXT("점프 · 주목 중 퀵스텝")};
		descriptions = {TEXT("원하는 방향으로 이동합니다."), TEXT("가까운 대상을 주목하거나 해제합니다."), TEXT("주목 중 이전 또는 다음 대상으로 전환합니다."), TEXT("짧은 거리를 빠르게 구릅니다."), TEXT("주목 중에는 대상 방향으로 빠르게 이동합니다.")};
	}
	else if (_tab == 1)
	{
		groups = {{TEXT("Help")}, {TEXT("ScreenshotMode")}, {TEXT("ScreenshotCapture")}, {TEXT("ScreenshotExit")}, {TEXT("Fullscreen")}, {TEXT("ToggleOrientation")}, {TEXT("Style")}, {TEXT("CameraPreset")}};
		titles = {TEXT("도움말 열기 / 닫기"), TEXT("UI 숨김 모드 전환"), TEXT("UI 숨김 모드에서 PNG 촬영"), TEXT("UI 숨김 모드에서 복귀"), TEXT("전체화면 / 창모드 전환"), TEXT("가로 / 세로 모드 전환"), TEXT("아트풍 프리셋 순환"), TEXT("카메라 프리셋 순환")};
		descriptions = {TEXT("현재 키보드와 마우스 조작을 확인합니다."), TEXT("HUD와 이름표를 숨겨 화면만 감상합니다."), TEXT("현재 게임 화면 해상도로 저장합니다."), TEXT("숨겼던 HUD와 설정 화면으로 돌아갑니다."), TEXT("게임 창의 표시 방식을 변경합니다."), TEXT("창모드에서 화면 방향을 변경합니다."), TEXT("사용자 저장 항목까지 순서대로 전환합니다."), TEXT("끝까지 가면 첫 항목으로 돌아갑니다.")};
	}
	else
	{
		for (int32 index = 1; index <= 6; ++index)
		{
			groups.Add({FString::Printf(TEXT("Idle%d"), index)});
			titles.Add(FString::Printf(TEXT("대기 동작 %d · 이동하지 않을 때"), index));
		}
		groups.Append({{TEXT("ResetPosition")}, {TEXT("Console")}});
		titles.Append({TEXT("시작 위치로 복원"), TEXT("개발 콘솔 열기")});
		groups.Append({{TEXT("SeoyoonBody")},{TEXT("WithBody")}});
		titles.Append({TEXT("서윤 체형 순환 · 현재 4.5등신"),TEXT("위드 체형 순환 · 마지막 다음은 처음")});
		groups.Add({TEXT("Mannequin")});
		titles.Add(TEXT("원본 / 마네킹 외형 전환 · 게임 입력"));
		groups.Add({TEXT("InputMode")});
		titles.Add(TEXT("게임 / 언리얼 입력 전환 · 기본은 게임"));
	}
	if (!portrait)
	{
		line({{645, 714}, {645, design.Y - 130}}, FLinearColor(.18F, .14F, .07F));
	}
	for (int32 index = 0; index < groups.Num(); ++index)
	{
		auto const rowsPerColumn = (groups.Num() + 1) / 2;
		auto const column = portrait ? 0 : index / rowsPerColumn;
		auto const row = portrait ? index : index % rowsPerColumn;
		auto const position = portrait ? FVector2D(50, 730 + row * (_tab == 2 ? 70 : 100)) : FVector2D(55 + column * 605, 714 + row * (_tab == 2 ? 48 : _tab == 1 ? 72 : 90));
		auto badge = KeysFor(groups[index]);
		if (_tab == 0 && index == 0)
		{
			badge = TEXT("W A S D / 방향키");
		}
		else if (_tab == 0 && index == 3)
		{
			badge = TEXT("Shift");
		}
		auto const badgeWidth = _tab == 0 && index == 0 ? 234.0 : 110.0;
		auto const badgeSize = FVector2D(badgeWidth, _tab == 2 ? 43 : 55);
		image(_tab == 2 ? TEXT("KeyPurple") : _tab == 0 && index == 0 ? TEXT("KeyTeal") : TEXT("KeyGold"), position, badgeSize);
		centered(badge, position, badgeSize, _tab == 2 ? 20 : 21, _tab == 0 && index == 0 ? Teal : _tab == 2 ? Purple : Gold);
		auto const titlePosition = position + FVector2D(badgeWidth + 18, 3);
		text(titles[index], titlePosition, _tab == 2 ? 19 : 20, White, true);
		if (descriptions.IsValidIndex(index))
		{
			auto const descriptionPosition = portrait ? position + FVector2D(0, 57) : titlePosition + FVector2D(0, 32);
			text(descriptions[index], descriptionPosition, portrait ? 15 : 16, FLinearColor(.56F, .65F, .73F));
		}
	}
	auto const footerY = design.Y - 102;
	text(_tab == 0 ? TEXT("퀵스텝과 대상 전환은 주목 중에 사용할 수 있습니다.") : _tab == 1 ? TEXT("촬영 키는 UI 숨김 모드 안에서만 작동합니다.") : TEXT("F12는 패널을 닫고 사용합니다. 언리얼 모드의 F1~F5는 화면 표시를 바꿉니다."), {50, footerY}, _tab==2 ? 17 : 20);
	text(_tab==2 ? TEXT("언리얼 모드의 F6·F7·F8·F10은 게임 기능을 실행하지 않습니다.") : TEXT("현재 입력 매핑 기준 · 키 배치 변경 기능은 제공하지 않습니다."), {50, footerY + 36}, _tab==2 ? 16 : 17, FLinearColor(.55F, .63F, .7F));
	image(TEXT("KeyNeutral"), {design.X - 295, design.Y - 68}, {74, 54});
	image(TEXT("KeyNeutral"), {design.X - 202, design.Y - 68}, {74, 54});
	centered(TEXT("F1"), {design.X - 295, design.Y - 68}, {74, 54}, 22);
	centered(TEXT("Esc"), {design.X - 202, design.Y - 68}, {74, 54}, 22);
	centered(TEXT("닫기"), {design.X - 112, design.Y - 68}, {92, 54}, 22);
	return layer;
}

FReply UInputHelpWidget::HandlePointer(FGeometry const& geometry, FPointerEvent const& event)
{
	auto const point = (geometry.AbsoluteToLocal(event.GetScreenSpacePosition()) - GetPanelOrigin()) / GetPanelScale();
	auto const design = GetDesignSize();
	if (point.X > design.X - 105 && point.X < design.X && point.Y > 0 && point.Y < 105)
	{
		_closeRequested.ExecuteIfBound();
	}
	else if (point.Y >= 125 && point.Y <= 189)
	{
		for (int32 index = 0; index < 3; ++index)
		{
			if (point.X >= 50 + index * 330 && point.X <= 370 + index * 330)
			{
				SelectTab(index);
			}
		}
	}
	else if (point.X > design.X - 290 && point.Y > design.Y - 80 && point.Y < design.Y)
	{
		_closeRequested.ExecuteIfBound();
	}
	return FReply::Handled();
}

FReply UInputHelpWidget::NativeOnMouseButtonDown(FGeometry const& geometry, FPointerEvent const& event)
{
	return event.GetEffectingButton() == EKeys::LeftMouseButton ? HandlePointer(geometry, event) : FReply::Handled();
}

FReply UInputHelpWidget::NativeOnTouchStarted(FGeometry const& geometry, FPointerEvent const& event)
{
	return HandlePointer(geometry, event);
}

FReply UInputHelpWidget::NativeOnMouseWheel(FGeometry const& geometry, FPointerEvent const& event)
{
	return FReply::Handled();
}
