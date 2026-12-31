#include "BSMenu.h"
#include "BSFace.h"
#include "BSFriends.h"
#include "Widgets/Layout/SScrollBox.h"
#include "BSAssets.h"
#include "BSDemo.h"
#include "BSGame.h"
#include "BSGuns.h"
#include "BSOnline.h"
#include "BSProfile.h"
#include "BSReport.h"
#include "BSShow.h"
#include "BSUpdate.h"
#include "BSWidgets.h"
#include "BSWorld.h"
#include "Engine/Engine.h"
#include "Engine/UserInterfaceSettings.h"
#include "HAL/PlatformApplicationMisc.h"
#include "GameFramework/GameUserSettings.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/ConfigCacheIni.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SGridPanel.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

using namespace BSFont;

namespace
{
	// the browser game's own colours
	const FLinearColor Ink = BSHex(0xe3dfd3), Bright = BSHex(0xffffff), Soft = BSHex(0xb3b0a4), Dim = BSHex(0x9b978b), Sand = BSHex(0xdca548), SandHot = BSHex(0xf2c06a), Night = BSHex(0x14140f), Glass = BSHex(0x0a0b0c, 0.72f), Plate = BSHex(0x111315), Line = BSHex(0xe3dfd3, 0.12f), Win = BSHex(0x3f7f56), Loss = BSHex(0x8a3a34);
	const FSlateBrush* White() { return FBSPen::White(); }

	/** The crosshair on a plain wall, as large as life or four times that. */
	class SCross : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SCross) {}
			SLATE_ARGUMENT(TWeakObjectPtr<ABSPlayerController>, Owner)
			SLATE_ARGUMENT(float, K)
			SLATE_ARGUMENT(FLinearColor, Back)
		SLATE_END_ARGS()
		void Construct(const FArguments& A) { Owner = A._Owner; K = A._K; Back = A._Back; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(230.f, 150.f); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2f S(G.GetLocalSize());
			auto Box = [&](float X, float Y, float W, float H, const FLinearColor& C) { FSlateDrawElement::MakeBox(Out, Layer, G.ToPaintGeometry(FVector2f(W, H), FSlateLayoutTransform(FVector2f(X, Y))), White(), ESlateDrawEffect::None, C); };
			Box(0.f, 0.f, S.X, S.Y, Back);
			if (const UBSAssets* As = UBSAssets::Get(Owner.Get()))
			{
				As->Cross.Draw(K, 0.f, [&](float X, float Y, float W, float H, const FLinearColor& C) { Box(S.X * 0.5f + X, S.Y * 0.5f + Y, W, H, C); });
			}
			return Layer + 1;
		}
	private:
		TWeakObjectPtr<ABSPlayerController> Owner;
		float K = 1.f;
		FLinearColor Back;
	};

	/** The pages, side by side. The scar's line slides under the one that is open. */
	class SBSTabs : public SLeafWidget
	{
	public:
		struct FTab { FString Text; int32 Id = 0; float X = 0.f, W = 0.f, Heat = 0.f; };
		SLATE_BEGIN_ARGS(SBSTabs) {}
			SLATE_ARGUMENT(TArray<FTab>, Tabs)
			SLATE_ARGUMENT(TFunction<int32()>, On)
			SLATE_ARGUMENT(TFunction<void(int32)>, Do)
			/** How many new things wait behind a page. */
			SLATE_ARGUMENT(TFunction<int32(int32)>, Count)
		SLATE_END_ARGS()
		void Construct(const FArguments& A) { Tabs = A._Tabs; On = A._On; Do = A._Do; Count = A._Count; SetCursor(EMouseCursor::Hand); SetCanTick(true); Measure(); }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Tabs.Num() ? Tabs.Last().X + Tabs.Last().W : 10.f, 48.f); }
		virtual void Tick(const FGeometry& G, const double, const float Dt) override
		{
			Measure();
			const float D = FMath::Min(Dt, 0.05f);
			for (int32 I = 0; I < Tabs.Num(); ++I)
			{
				FTab& T = Tabs[I];
				T.Heat = FMath::FInterpTo(T.Heat, Over == I ? 1.f : 0.f, D, 16.f);
				if (T.Id == On()) { const bool bNew = Lx < 0.f; Lx = bNew ? T.X : FMath::FInterpTo(Lx, T.X, D, 13.f); Lw = bNew ? T.W : FMath::FInterpTo(Lw, T.W, D, 13.f); }
			}
		}
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& S, bool) const override
		{
			FBSPen P{ G, Out, Layer, FVector2f(G.GetLocalSize()), S.GetColorAndOpacityTint().A };
			for (const FTab& T : Tabs) { P.Say(T.Text, T.X, 9.f, Face(), T.Id == On() ? Bright : BSMix(BSHex(0xb9b5a8), Bright, T.Heat)); }
			P.Next();
			for (const FTab& T : Tabs) { const int32 K = Count ? Count(T.Id) : 0; if (K) { P.Box(T.X + T.W + 3.f, 3.f, 20.f, 18.f, Sand); P.Next(); P.Say(FString::FromInt(FMath::Min(K, 9)), T.X + T.W + 13.f, 3.f, Get(14.f, C6), Night, 1); } }
			if (Lx >= 0.f)
			{
				const float A0 = Lx - 9.f, A1 = Lx + Lw + 9.f, Up = (A1 - A0) * 0.0594f;
				P.Slash(A0, 42.f + Up * 0.5f, A1, 42.f - Up * 0.5f, 9.f, BSFade(Sand, 0.16f));
				P.Slash(A0, 42.f + Up * 0.5f, A1, 42.f - Up * 0.5f, 2.6f, SandHot);
			}
			return Layer + 1;
		}
		virtual FReply OnMouseMove(const FGeometry& G, const FPointerEvent& E) override { Over = Find(G, E); return FReply::Unhandled(); }
		virtual void OnMouseLeave(const FPointerEvent&) override { Over = INDEX_NONE; }
		virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent& E) override { return E.GetEffectingButton() == EKeys::LeftMouseButton ? FReply::Handled() : FReply::Unhandled(); }
		virtual FReply OnMouseButtonUp(const FGeometry& G, const FPointerEvent& E) override
		{
			const int32 I = Find(G, E);
			if (I != INDEX_NONE && Do) { TSharedRef<SWidget> Keep = AsShared(); TFunction<void(int32)> Now = Do; Now(Tabs[I].Id); }
			return FReply::Handled();
		}
	private:
		static FSlateFontInfo Face() { return Get(23.f, C6, 90); }
		void Measure() { float X = 0.f; for (FTab& T : Tabs) { T.X = X; T.W = float(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(T.Text, Face()).X); X += T.W + 34.f; } }
		int32 Find(const FGeometry& G, const FPointerEvent& E) const { const float X = float(G.AbsoluteToLocal(E.GetScreenSpacePosition()).X); for (int32 I = 0; I < Tabs.Num(); ++I) { if (X > Tabs[I].X - 18.f && X < Tabs[I].X + Tabs[I].W + 18.f) { return I; } } return INDEX_NONE; }
		TArray<FTab> Tabs;
		TFunction<int32()> On;
		TFunction<void(int32)> Do;
		TFunction<int32(int32)> Count;
		int32 Over = INDEX_NONE;
		float Lx = -1.f, Lw = 0.f;
	};

	/** The modes, one under the other. The chosen one is large, with the line through its foot. */
	class SBSModes : public SLeafWidget
	{
	public:
		struct FMode { FString Name, What; int32 Id = 0; };
		SLATE_BEGIN_ARGS(SBSModes) {}
			SLATE_ARGUMENT(TArray<FMode>, Modes)
			SLATE_ARGUMENT(TFunction<int32()>, On)
			SLATE_ARGUMENT(TFunction<void(int32)>, Do)
		SLATE_END_ARGS()
		void Construct(const FArguments& A) { Modes = A._Modes; On = A._On; Do = A._Do; SetCursor(EMouseCursor::Hand); SetCanTick(true); Heats.SetNumZeroed(Modes.Num()); for (const FMode& M : Modes) { if (!Big().Contains(M.Id)) { Big().Add(M.Id, M.Id == On() ? 1.f : 0.f); } } }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(560.f, Modes.Num() * Low + High); }
		virtual void Tick(const FGeometry&, const double, const float Dt) override
		{
			const float D = FMath::Min(Dt, 0.05f);
			for (int32 I = 0; I < Modes.Num(); ++I)
			{
				Heats[I] = FMath::FInterpTo(Heats[I], Over == I ? 1.f : 0.f, D, 16.f);
				float& B = Big()[Modes[I].Id];
				B = FMath::FInterpTo(B, Modes[I].Id == On() ? 1.f : 0.f, D, 13.f);
			}
		}
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& S, bool) const override
		{
			FBSPen P{ G, Out, Layer, FVector2f(G.GetLocalSize()), S.GetColorAndOpacityTint().A };
			const FSlateFontInfo F = Get(84.f, C7, 10);
			float Y = 0.f;
			for (int32 I = 0; I < Modes.Num(); ++I)
			{
				const float B = Big()[Modes[I].Id], H = Low + High * B, K = FMath::Lerp(0.42f + 0.03f * Heats[I], 1.f, B), W = P.Wide(Modes[I].Name, F) * K;
				P.SayScaled(Modes[I].Name, 0.f, Y + FMath::Lerp(4.f, -6.f, B), K, F, BSMix(BSHex(0xc9c5b8), Bright, FMath::Max(B, Heats[I])));
				if (B > 0.02f)
				{
					const float L = (W + 46.f) * B, Up = L * 0.0594f, Yl = Y + 95.f;
					P.Next();
					P.Slash(-10.f, Yl, -10.f + L, Yl - Up, 11.f, BSFade(Sand, 0.18f * B));
					P.Slash(-10.f, Yl, -10.f + L, Yl - Up, 3.f, BSFade(SandHot, B));
					P.Say(Modes[I].What, 2.f, Y + 103.f, Get(20.f, B5), BSFade(BSHex(0xd9d5c8), B * B));
				}
				Y += H;
			}
			return Layer + 1;
		}
		virtual FReply OnMouseMove(const FGeometry& G, const FPointerEvent& E) override { Over = Find(G, E); return FReply::Unhandled(); }
		virtual void OnMouseLeave(const FPointerEvent&) override { Over = INDEX_NONE; }
		virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent& E) override { return E.GetEffectingButton() == EKeys::LeftMouseButton ? FReply::Handled() : FReply::Unhandled(); }
		virtual FReply OnMouseButtonUp(const FGeometry& G, const FPointerEvent& E) override
		{
			const int32 I = Find(G, E);
			if (I != INDEX_NONE && Do) { TSharedRef<SWidget> Keep = AsShared(); TFunction<void(int32)> Now = Do; Now(Modes[I].Id); }
			return FReply::Handled();
		}
	private:
		static constexpr float Low = 47.f, High = 98.f;
		/** The page is built again when a mode is picked; the sizes carry on from where they were. */
		static TMap<int32, float>& Big() { static TMap<int32, float> M; return M; }
		int32 Find(const FGeometry& G, const FPointerEvent& E) const { const float Y = float(G.AbsoluteToLocal(E.GetScreenSpacePosition()).Y); float T = 0.f; for (int32 I = 0; I < Modes.Num(); ++I) { T += Low + High * Big()[Modes[I].Id]; if (Y < T) { return I; } } return INDEX_NONE; }
		TArray<FMode> Modes;
		TArray<float> Heats;
		TFunction<int32()> On;
		TFunction<void(int32)> Do;
		int32 Over = INDEX_NONE;
	};

	/** The studio's picture. Drag to turn, wheel to come closer. */
	class SShow : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SShow) {}
			SLATE_ARGUMENT(TWeakObjectPtr<ABSPlayerController>, Owner)
		SLATE_END_ARGS()
		void Construct(const FArguments& A) { Owner = A._Owner; SetCursor(EMouseCursor::GrabHand); Top() = SharedThis(this); }
		/** There is one camera: when a close-up opens over a page that shows a weapon too, the close-up has it. */
		static TWeakPtr<SShow>& Top() { static TWeakPtr<SShow> T; return T; }
		bool IsTop() const { const TSharedPtr<SShow> T = Top().Pin(); return !T.IsValid() || T.Get() == this; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(960.f, 480.f); }
		virtual void Tick(const FGeometry&, const double, const float) override { if (ABSShow* S = Studio()) { S->Look(); } Invalidate(EInvalidateWidgetReason::Paint); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			ABSShow* S = Studio();
			if (S && S->Brush())
			{
				// the film is as wide and high as the place it is shown in
				const FVector2D Px = FVector2D(G.GetLocalSize()) * double(G.GetAccumulatedLayoutTransform().GetScale());
				if (IsTop()) { S->Frame(FIntPoint(int32(Px.X), int32(Px.Y))); }
				FSlateDrawElement::MakeBox(Out, Layer, G.ToPaintGeometry(), S->Brush(), ESlateDrawEffect::NoBlending, FLinearColor::White);
			}
			return Layer + 1;
		}
		virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override { return FReply::Handled().CaptureMouse(SharedThis(this)); }
		virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent&) override { return FReply::Handled().ReleaseMouseCapture(); }
		virtual FReply OnMouseMove(const FGeometry&, const FPointerEvent& E) override
		{
			if (HasMouseCapture()) { if (ABSShow* S = Studio()) { E.IsMouseButtonDown(EKeys::RightMouseButton) ? S->Slide(E.GetCursorDelta()) : S->Turn(E.GetCursorDelta()); } return FReply::Handled(); }
			return FReply::Unhandled();
		}
		virtual FReply OnMouseWheel(const FGeometry& G, const FPointerEvent& E) override
		{
			// closer to whatever the mouse is on
			const FVector2D At = FVector2D(G.AbsoluteToLocal(E.GetScreenSpacePosition())) / FVector2D(G.GetLocalSize()) * 2.0 - FVector2D(1.0, 1.0);
			if (ABSShow* S = Studio()) { S->Zoom(E.GetWheelDelta(), At); }
			return FReply::Handled();
		}
		virtual FReply OnMouseButtonDoubleClick(const FGeometry&, const FPointerEvent&) override { if (ABSShow* S = Studio()) { S->Rest(); } return FReply::Handled(); }
	private:
		ABSShow* Studio() const { return ABSShow::Get(Owner.Get()); }
		TWeakObjectPtr<ABSPlayerController> Owner;
	};

	FString Ago(int64 When)
	{
		const int64 S = FMath::Max<int64>(0, FDateTime::UtcNow().ToUnixTimestamp() - When);
		return S < 3600 ? FString::Printf(TEXT("%d min"), int32(S / 60)) : S < 86400 ? FString::Printf(TEXT("%d h"), int32(S / 3600)) : FString::Printf(TEXT("%d d"), int32(S / 86400));
	}

	struct FSlotRow { const TCHAR* Key; const TCHAR* Name; };
	const FSlotRow Slots[] = { { TEXT("ak"), TEXT("AK-47") }, { TEXT("m4"), TEXT("M4A1-S") }, { TEXT("awp"), TEXT("AWP") }, { TEXT("deagle"), TEXT("Desert Eagle") }, { TEXT("karambit"), TEXT("Karambit") }, { TEXT("m9"), TEXT("M9 Bayonet") }, { TEXT("butterfly"), TEXT("Butterfly Knife") }, { TEXT("flip"), TEXT("Flip Knife") }, { TEXT("stiletto"), TEXT("Stiletto") }, { TEXT("bowie"), TEXT("Bowie Knife") }, { TEXT("kestrel"), TEXT("Kestrel") }, { TEXT("glove"), TEXT("Gloves") } };
	/** The names of a weapon key: "ak" gives "AK-47". */
	FString Title(const FString& Key) { if (Key == TEXT("sticker")) { return TEXT("Sticker"); } for (const FSlotRow& R : Slots) { if (Key == R.Key) { return R.Name; } } return Key; }

	struct FShelf { const TCHAR* Name; TArray<const TCHAR*> Cases; };
	const TArray<FShelf>& Shelves() { static const TArray<FShelf> L = { { TEXT("New"), { TEXT("lucid"), TEXT("stickers1"), TEXT("masters") } }, { TEXT("Moving"), { TEXT("apex"), TEXT("kinetic"), TEXT("genesis") } }, { TEXT("Places"), { TEXT("dunes"), TEXT("frontier"), TEXT("metro") } }, { TEXT("Night and metal"), { TEXT("neon"), TEXT("phantom"), TEXT("forge") } }, { TEXT("More"), { TEXT("eclipse"), TEXT("gloves") } } }; return L; }
	/** The second colour of a case, and what is said about it. */
	FLinearColor Under(const FString& Id)
	{
		static const TMap<FString, uint32> M = { { TEXT("lucid"), 0x12708a }, { TEXT("stickers1"), 0x6a2410 }, { TEXT("masters"), 0x3a3226 }, { TEXT("dunes"), 0xc2410c }, { TEXT("neon"), 0x7a2cff }, { TEXT("metro"), 0x1f3c88 }, { TEXT("frontier"), 0x2d5e8c }, { TEXT("forge"), 0x5b5f66 }, { TEXT("phantom"), 0xb14bff }, { TEXT("kinetic"), 0x7a2cff }, { TEXT("genesis"), 0xc99a3a }, { TEXT("eclipse"), 0x1d2238 }, { TEXT("apex"), 0x1c5a3a }, { TEXT("gloves"), 0x5d4c34 } };
		const uint32* C = M.Find(Id);
		return BSHex(C ? *C : 0x222426);
	}
	FString Box_(const FBSCase& C) { return C.Id.StartsWith(TEXT("stickers")) ? C.Name : C.Name + TEXT(" Case"); }
	FString Blurb(const FString& Id)
	{
		static const TMap<FString, const TCHAR*> M = { { TEXT("lucid"), TEXT("Thirteen small worlds, and the first Kestrel.") }, { TEXT("stickers1"), TEXT("Four places on every gun. Take one off and it is yours again.") }, { TEXT("masters"), TEXT("Steel, stone, glass and gold, made by hand.") }, { TEXT("genesis"), TEXT("Every copy grows its own pattern, numbered 1 to 999.") }, { TEXT("kinetic"), TEXT("Every finish moves.") }, { TEXT("eclipse"), TEXT("Awakening cracks open brighter with every kill.") }, { TEXT("gloves"), TEXT("Worn with every gun and knife.") } };
		const TCHAR* const* T = M.Find(Id);
		return T ? *T : TEXT("");
	}
	const FEditableTextBoxStyle& Field()
	{
		static FEditableTextBoxStyle S;
		static bool bDone = false;
		if (!bDone)
		{
			bDone = true;
			auto B = [](const FLinearColor& C) { FSlateBrush R = *White(); R.TintColor = C; return R; };
			S.SetTextStyle(FTextBlockStyle().SetFont(Get(20.f, C6)).SetColorAndOpacity(Ink).SetSelectedBackgroundColor(BSFade(Sand, 0.5f)));
			S.SetFont(Get(20.f, C6)).SetBackgroundImageNormal(B(BSHex(0x0a0b0c, 0.8f))).SetBackgroundImageHovered(B(BSHex(0x16181a, 0.9f))).SetBackgroundImageFocused(B(BSHex(0x1b1e21, 0.95f))).SetBackgroundImageReadOnly(B(BSHex(0x0a0b0c, 0.6f)));
			S.SetPadding(FMargin(14.f, 6.f)).SetForegroundColor(Ink).SetFocusedForegroundColor(Bright).SetBackgroundColor(FLinearColor::White);
		}
		return S;
	}
}

const FSlateBrush* SBSMenu::Picture(const FString& Name) const
{
	UBSAssets* As = UBSAssets::Get(Owner.Get());
	return As ? As->Picture(Name) : nullptr;
}

void SBSMenu::Click(const TCHAR* Sound) const
{
	if (UBSAssets* As = UBSAssets::Get(Owner.Get()))
	{
		As->Play(Owner.Get(), Sound, FVector::ZeroVector, 0.4f, true);
	}
}

// ---------------------------------------------------------------- the pieces every page is made of

SBSMenu::W SBSMenu::Say(const FString& Text, const FSlateFontInfo& F, const FLinearColor& C)
{
	return SNew(STextBlock).Text(FText::FromString(Text)).Font(F).ColorAndOpacity(C);
}

SBSMenu::W SBSMenu::Wrap(const FString& Text, const FSlateFontInfo& F, const FLinearColor& C)
{
	return SNew(STextBlock).Text(FText::FromString(Text)).Font(F).ColorAndOpacity(C).AutoWrapText(true);
}

SBSMenu::W SBSMenu::Head(const FString& Text, W Side)
{
	// the bar above already says which page this is
	const bool bSaid = Text != TEXT("Market");
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Bottom)[bSaid ? W(SNew(SSpacer)) : W(Say(Text, Get(36.f, C6, 10), Ink))]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(0.f, 0.f, 16.f, 0.f)[Side];
}

SBSMenu::W SBSMenu::Small(const FString& Text)
{
	return SNew(SBox).Padding(FMargin(0.f, 22.f, 0.f, 9.f))[Say(Text, Get(18.f, C6, 20), BSHex(0xcfcabb))];
}

SBSMenu::W SBSMenu::Button(const FString& Text_, TFunction<void()> Do, bool bStrong, float Width, float High)
{
	// "Open for ~100": the ember stands where the wave is
	FString Text = Text_, Sum;
	if (Text_.Split(TEXT("~"), &Text, &Sum))
	{
		const FSlateFontInfo F = Get(20.f, C6, 30);
		const FLinearColor C = bStrong ? Night : Ink;
		return SNew(SBox).HeightOverride(High).WidthOverride(Width > 0.f ? FOptionalSize(Width) : FOptionalSize())
		[
			SNew(SBSPress).Base(bStrong ? Sand : BSHex(0xffffff, 0.08f)).Hot(bStrong ? BSFade(SandHot, 1.f) : BSHex(0xffffff, 0.09f)).HAlign(HAlign_Center).VAlign(VAlign_Center)
			.Do([this, Do]() { Click(); Do(); })
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Say(Text.TrimEnd(), F, C)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.f, 0.f, 3.f, 0.f)[SNew(SBox).WidthOverride(25.f).HeightOverride(25.f)[SNew(SImage).Image(Picture(TEXT("cinder_s")))]]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Say(Sum, F, C)]
			]
		];
	}
	return SNew(SBox).HeightOverride(High).WidthOverride(Width > 0.f ? FOptionalSize(Width) : FOptionalSize())
	[
		SNew(SBSPress).Base(bStrong ? Sand : BSHex(0xffffff, 0.08f)).Hot(bStrong ? BSFade(SandHot, 1.f) : BSHex(0xffffff, 0.09f)).HAlign(HAlign_Center).VAlign(VAlign_Center)
		.Do([this, Do]() { Click(); Do(); })
		[Say(Text, Get(High > 60.f ? 34.f : 20.f, High > 60.f ? C7 : C6, High > 60.f ? 140 : 30), bStrong ? Night : Ink)]
	];
}

SBSMenu::W SBSMenu::Slide(const FString& Text, TFunction<float()> Get_, TFunction<void(float)> Set, float Min, float Max)
{
	return SNew(SBox).Padding(FMargin(0.f, 0.f, 0.f, 22.f))
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 5.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)[Say(Text, Get(18.f, C6, 20), BSHex(0xcfcabb))]
			+ SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Font(Get(18.f, C6, 10)).ColorAndOpacity(Sand).Text_Lambda([Get_, bWhole = Max > 5.f]() { return FText::FromString(bWhole ? FString::FromInt(FMath::RoundToInt32(Get_())) : FString::Printf(TEXT("%.2f"), Get_())); })]
		]
		+ SVerticalBox::Slot().AutoHeight()[SNew(SBSLine).Get(Get_).Set(Set).Lo(Min).Hi(Max).Done([this]() { if (Owner.IsValid()) { Owner->SaveMouse(); } })]
	];
}

SBSMenu::W SBSMenu::Choice(const FString& Text, TArray<FString> Names, TFunction<int32()> Get_, TFunction<void(int32)> Set)
{
	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	for (int32 I = 0; I < Names.Num(); ++I)
	{
		Row->AddSlot().FillWidth(1.f)
		[
			SNew(SBSPress).HAlign(HAlign_Center).VAlign(VAlign_Center).On_Lambda([Get_, I]() { return Get_() == I; }).Lit(BSFade(Sand, 0.2f))
			.Do([this, Set, I]() { Click(); Set(I); if (Owner.IsValid()) { Owner->SaveMouse(); } })
			[SNew(STextBlock).Text(FText::FromString(Names[I])).Font(Get(17.f, C6, 20)).ColorAndOpacity_Lambda([Get_, I]() { return FSlateColor(Get_() == I ? Bright : Dim); })]
		];
	}
	TSharedRef<SVerticalBox> All = SNew(SVerticalBox);
	if (!Text.IsEmpty())
	{
		All->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 7.f)[Say(Text, Get(18.f, C6, 20), BSHex(0xcfcabb))];
	}
	All->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(42.f)[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(BSHex(0x0a0b0c, 0.6f)).Padding(0.f)[Row]]];
	return SNew(SBox).Padding(FMargin(0.f, 0.f, 0.f, 22.f))[All];
}

/** Columns of the same width across the page. */
SBSMenu::W SBSMenu::Grid(const TArray<W>& Cells, int32 Cols, float Gap)
{
	TSharedRef<SGridPanel> G = SNew(SGridPanel);
	for (int32 C = 0; C < Cols; ++C)
	{
		G->SetColumnFill(C, 1.f);
	}
	for (int32 I = 0; I < FMath::Max(Cells.Num(), Cols); ++I)
	{
		const int32 C = I % Cols;
		// the same share of every gap on both sides, so that no column is narrower than another
		G->AddSlot(C, I / Cols).Padding(Gap * C / Cols, 0.f, Gap * (Cols - 1 - C) / Cols, I < Cells.Num() ? Gap : 0.f)[I < Cells.Num() ? SNew(SBox).WidthOverride(10.f)[Cells[I]] : SNew(SBox).WidthOverride(10.f)];
	}
	return G;
}

/** A weapon or a finish on a dark plate, lit in the colour of its rarity. */
SBSMenu::W SBSMenu::Item(const FItem& T, TFunction<void()> Do)
{
	const FSlateBrush* B = Picture(T.Pic);
	const FSlateBrush* Glow = Picture(TEXT("glow"));
	TSharedRef<SVerticalBox> In = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(T.High)]
		+ SVerticalBox::Slot().AutoHeight().Padding(11.f, 7.f, 11.f, 0.f)[Say(T.Kicker.ToUpper(), Get(12.f, C5, 80), BSHex(0x918e82))]
		+ SVerticalBox::Slot().AutoHeight().Padding(11.f, 0.f, 11.f, 12.f)[SNew(STextBlock).Text(FText::FromString(T.Name.ToUpper())).Font(Get(17.f, C6, 50)).ColorAndOpacity(T.bOn ? Bright : Ink).OverflowPolicy(ETextOverflowPolicy::Ellipsis)];
	return SNew(SBSPress).Base(BSHex(0x10110e, 0.96f)).Hot(BSHex(0xffffff, 0.03f)).Do([this, Do]() { Click(); Do(); })
		.Back([B, Glow, T](FBSPen& P, float Heat)
		{
			P.Box(0.f, 0.f, P.S.X, T.High, BSHex(0x141512));
			P.Pic(Glow, -P.S.X * 0.12f, -T.High * 0.3f, P.S.X * 1.24f, T.High * 1.6f, BSFade(BSMix(BSHex(0x3a3a33), T.Tint, 0.55f), T.Dim * (0.42f + 0.25f * Heat)));
			P.Next();
			const float K = 1.f + 0.045f * Heat, W = (P.S.X - 14.f) * K, H = (T.High - 12.f) * K, V = FMath::Lerp(T.Dim, 1.f, Heat);
			P.Fit(B, (P.S.X - W) * 0.5f, (T.High - H) * 0.5f, W, H, FLinearColor(V, V, V, 1.f));
		})
		.Front([T](FBSPen& P, float Heat)
		{
			P.Box(0.f, P.S.Y - 2.f, P.S.X, 2.f, T.Tint);
			P.Frame(0.f, 0.f, P.S.X, P.S.Y, T.bOn ? 2.f : 1.f, T.bOn ? Sand : BSHex(0xe3dfd3, 0.09f + 0.22f * Heat));
			if (!T.Badge.IsEmpty())
			{
				const FSlateFontInfo F = Get(12.f, C6, 80);
				const float W = P.Wide(T.Badge.ToUpper(), F) + 14.f;
				P.Next();
				P.Box(P.S.X - W - 2.f, 2.f, W, 19.f, T.bOn ? Sand : BSHex(0x2a2b28));
				P.Next();
				P.Say(T.Badge.ToUpper(), P.S.X - W + 5.f, 4.f, F, T.bOn ? Night : Soft);
			}
			if (!T.Note.IsEmpty()) { P.Say(T.Note, 10.f, 7.f, Get(13.f, B5), BSHex(0xcfe8d2)); }
		})
		[In];
}

/** A thin bar that fills from the left. */
SBSMenu::W SBSMenu::Bar(float Part, const FLinearColor& C, float High)
{
	return SNew(SBox).HeightOverride(High)[SNew(SBSDraw).Do([Part, C](FBSPen& P) { P.Box(0.f, 0.f, P.S.X, P.S.Y, BSHex(0xffffff, 0.13f)); P.Next(); P.Box(0.f, 0.f, P.S.X * FMath::Clamp(Part, 0.f, 1.f), P.S.Y, C); })];
}

/** One tick for every finish in a case, lit when it is owned. */
static TArray<FString> Kinds(const FString& Id);
static bool Has(const UBSProfile* P, const FString& Id);

SBSMenu::W SBSMenu::Ticks(const FString& Of)
{
	const UBSProfile* P = UBSProfile::Get(Owner.Get());
	TArray<TPair<FLinearColor, bool>> L;
	for (const FString& Id : Inside(Of))
	{
		L.Add({ UBSProfile::RarityColour(UBSProfile::Skins()[Id].Rarity), Has(P, Id) });
	}
	return SNew(SBox).HeightOverride(6.f)[SNew(SBSDraw).Do([L](FBSPen& Q)
	{
		const float Gap = L.Num() > 24 ? 2.f : 3.f, W = (Q.S.X - Gap * (L.Num() - 1)) / FMath::Max(1, L.Num());
		for (int32 I = 0; I < L.Num(); ++I)
		{
			Q.Box(I * (W + Gap), 0.f, W, Q.S.Y, L[I].Value ? L[I].Key : BSMix(BSHex(0x1c1d1f), L[I].Key, 0.22f));
		}
	})];
}

/** The same finish on every knife it comes on. */
static TArray<FString> Kinds(const FString& Id)
{
	const FBSSkin* S = UBSProfile::Find(Id);
	if (!S || S->Fam.IsEmpty()) { return { Id }; }
	return UBSProfile::Order().FilterByPredicate([S](const FString& K) { return UBSProfile::Skins()[K].Fam == S->Fam; });
}

static bool Has(const UBSProfile* P, const FString& Id)
{
	return P && Kinds(Id).ContainsByPredicate([P](const FString& K) { return P->CountOf(K) > 0; });
}

TArray<FString> SBSMenu::Inside(const FString& Of) const
{
	TArray<FString> L = UBSProfile::Order().FilterByPredicate([&Of](const FString& Id) { const FBSSkin& S = UBSProfile::Skins()[Id]; return S.Case == Of && S.Rarity != TEXT("ch") && (S.Fam.IsEmpty() || S.Fam == Id); }); // a finish that comes on every knife is one thing
	L.StableSort([](const FString& A, const FString& B) { return UBSProfile::RarityRank(UBSProfile::Skins()[A].Rarity) > UBSProfile::RarityRank(UBSProfile::Skins()[B].Rarity); });
	return L;
}

int32 SBSMenu::OwnedOf(const TArray<FString>& L) const
{
	const UBSProfile* P = UBSProfile::Get(Owner.Get());
	int32 N = 0;
	for (const FString& Id : L)
	{
		N += Has(P, Id) ? 1 : 0;
	}
	return N;
}

// ---------------------------------------------------------------- the frame

void SBSMenu::Construct(const FArguments& Args)
{
	Owner = Args._Owner;
	UBSAssets* As = UBSAssets::Get(Owner.Get());
	const bool bIn = As && As->bInMatch;
	if (As && !bIn && (!FBSMap::Find(As->MapId) || FBSMap::Find(As->MapId)->Team == 2))
	{
		As->MapId = TEXT("dunes");
	}
	if (As && !bIn && As->PlayMode == UBSAssets::Ranked && !FBSMap::IsRanked(As->MapId)) { As->MapId = TEXT("dunes"); }
	if (As && !bIn && !As->bLobby && As->PlayMode == UBSAssets::Campaign) { As->MapId = BSCamp::Mission(As->Mission).Map; }
	Sub = As ? As->MenuSub : 0;
	Tab = bIn ? int32(Settings) : As ? As->MenuTab : int32(Play);

	TArray<SBSTabs::FTab> Pages;
	auto Page_ = [&Pages](const TCHAR* Text, int32 Id) { SBSTabs::FTab T; T.Text = Text; T.Id = Id; Pages.Add(T); };
	const bool bLob = As && As->bLobby && !bIn;
	if (bIn) { Page_(TEXT("RESUME"), -2); } else { Page_(bLob ? TEXT("LOBBY") : TEXT("PLAY"), Play); }
	if (!bIn && !bLob) { Page_(TEXT("RANKED"), Ranked); }
	Page_(TEXT("LOADOUT"), Loadout);
	if (bIn) { Page_(TEXT("MARKET"), Market); } else { Page_(TEXT("STORE"), Store); Page_(TEXT("PROFILE"), Profile); }
	Page_(TEXT("FRIENDS"), Online);
	Page_(TEXT("SETTINGS"), Settings);
	Page_(bIn ? TEXT("LEAVE MATCH") : bLob ? TEXT("LEAVE LOBBY") : TEXT("QUIT"), -3);
	TSharedRef<SWidget> Nav = SNew(SBSTabs).Tabs(Pages).Count([this](int32 Id) { const UBSFriends* Q = Id == Online ? UBSFriends::Get(Owner.Get()) : nullptr; return Q ? Q->Unread() : 0; }).On([this]() { return Tab == Challenges ? int32(Profile) : Tab; }).Do([this, bIn, bLob](int32 T)
	{
		if (T == -2) { Click(); if (Owner.IsValid()) { Owner->ToggleMenu(false); } return; }
		if (T >= 0) { if (Tab != T || !Case.IsEmpty()) { Click(TEXT("ui_switch")); Case.Empty(); Go(T); } return; }
		Click();
		UBSAssets* X = UBSAssets::Get(Owner.Get());
		if ((!bIn && !bLob) || !X)
		{
			UKismetSystemLibrary::QuitGame(Owner.Get(), Owner.Get(), EQuitPreference::Quit, false);
			return;
		}
		X->bInMatch = X->bHosting = X->bLobby = false;
		X->LastProblem.Empty();
		if (UBSOnline* On = UBSOnline::Get(Owner.Get()))
		{
			On->StopHosting();
		}
		UGameplayStatics::OpenLevel(Owner.Get(), TEXT("/Game/BS/Maps/Arena"));
	});
	TSharedRef<SVerticalBox> News = SNew(SVerticalBox).Visibility_Lambda([this]() { return Tab == Play ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; });
	if (!bIn && !bLob)
	{
		// a match he was in and that may still be going on
		News->AddSlot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 0.f, 0.f, 8.f)
		[
			SNew(SBox).WidthOverride(300.f).HeightOverride(64.f)
			.Visibility_Lambda([this]() { const UBSAssets* X = UBSAssets::Get(Owner.Get()); return X && !X->BackTo.IsEmpty() ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				SNew(SBSPress).Hot(FLinearColor::Transparent).Do([this]() { if (const UBSAssets* X = UBSAssets::Get(Owner.Get())) { Click(); JoinCode(FString(X->BackTo)); } })
				.Back([this](FBSPen& P, float Heat)
				{
					const UBSAssets* X = UBSAssets::Get(Owner.Get());
					if (!X) { return; }
					const FBSMap::FEntry* M = FBSMap::Find(X->BackMap);
					P.Box(0.f, 0.f, P.S.X, P.S.Y, BSMix(Sand, Bright, 0.25f * Heat));
					P.Next();
					P.Pic(Picture(TEXT("map_") + X->BackMap), 0.f, 0.f, 104.f, P.S.Y);
					P.Say(TEXT("Rejoin"), 120.f, 7.f, Get(24.f, C6, 20), Night);
					P.Say(M ? FString(M->Name) : FString(), 120.f, 36.f, Get(15.f, B5), BSFade(Night, 0.8f));
				})[SNew(SSpacer)]
			]
		];
		// a newer version: one press fetches it, and the bar fills as it goes
		auto Up = [this]() { return UBSUpdate::Get(Owner.Get()); };
		News->AddSlot().AutoHeight().HAlign(HAlign_Right)
		[
			SNew(SBox).WidthOverride(300.f).HeightOverride(48.f)
			.Visibility_Lambda([Up]() { const UBSUpdate* U = Up(); return U && !U->Label().IsEmpty() ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				SNew(SBSPress).Hot(FLinearColor::Transparent).HAlign(HAlign_Center).VAlign(VAlign_Center)
				.Do([this, Up]() { UBSUpdate* U = Up(); if (U && !U->Busy()) { Click(); U->Go(); } })
				.Back([Up](FBSPen& P, float Heat)
				{
					const UBSUpdate* U = Up();
					const bool bBusy = U && U->Busy();
					P.Box(0.f, 0.f, P.S.X, P.S.Y, bBusy ? BSHex(0x0c0d0e, 0.85f) : BSMix(Sand, Bright, 0.25f * Heat));
					if (bBusy) { P.Next(); P.Box(0.f, P.S.Y - 4.f, P.S.X, 4.f, BSHex(0xffffff, 0.12f)); P.Next(); P.Box(0.f, P.S.Y - 4.f, P.S.X * U->Part(), 4.f, Sand); }
				})
				[
					SNew(STextBlock).Font(Get(18.f, C6, 40)).Text_Lambda([Up]() { const UBSUpdate* U = Up(); return FText::FromString(U ? U->Label() : FString()); })
					.ColorAndOpacity_Lambda([Up]() { const UBSUpdate* U = Up(); return FSlateColor(U && U->Busy() ? Ink : BSHex(0x14130f)); })
				]
			]
		];
		News->AddSlot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 8.f, 0.f, 0.f)
		[
			SNew(SBox).WidthOverride(300.f)
			[
				SNew(STextBlock).Justification(ETextJustify::Right).ShadowOffset(FVector2D(0.f, 1.f)).ShadowColorAndOpacity(BSHex(0, 0.6f)).Font(Get(14.f, B5)).ColorAndOpacity(BSHex(0xd9d5c8)).AutoWrapText(true)
				.Text_Lambda([Up]() { const UBSUpdate* U = Up(); return FText::FromString(!U ? FString() : U->State() == UBSUpdate::EState::Failed ? U->Problem : U->State() == UBSUpdate::EState::Ready && U->Megabytes > 0 ? (U->Notes.IsEmpty() ? FString() : U->Notes + TEXT("\n")) + FString::Printf(TEXT("About %d MB"), U->Megabytes) : FString()); })
			]
		];
	}
	const UBSOnline* Epic = UBSOnline::Get(Owner.Get());
	if ((bIn || bLob) && As->bHosting && (!Epic || Epic->bDirect || !const_cast<UBSOnline*>(Epic)->HasKeys()))
	{
		FindMyAddress();
	}

	ChildSlot
	[
		// everything is laid out for a 1080-line screen and scaled to the real one
		SNew(SDPIScaler).DPIScale_Lambda([]() { FVector2D V(1920.f, 1080.f); if (GEngine && GEngine->GameViewport) { GEngine->GameViewport->GetViewportSize(V); } const float Own = GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(FIntPoint(int32(V.X), int32(V.Y))); /* Unreal scales the page once itself */ return float(FMath::Clamp(FMath::Min(V.Y / 1080.0, V.X / 1720.0), 0.4, 3.0)) / FMath::Max(Own, 0.05f); })
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SBackgroundBlur).Visibility(EVisibility::HitTestInvisible).BlurStrength_Lambda([this]() { return Veil < 0.03f ? 0.f : 9.f * Veil; }).Padding(0.f)[SNew(SSpacer)]]
			+ SOverlay::Slot()
			[
				SNew(SBSDraw).Do([this](FBSPen& P)
				{
					// on the first page the map is the picture; behind the others it steps back
					const FLinearColor K = BSHex(0x08090a);
					const float A = 1.f - Veil;
					P.Ramp(0.f, 0.f, 760.f, P.S.Y, BSFade(K, 0.72f * A), BSFade(K, 0.f), true);
					P.Ramp(P.S.X - 700.f, 0.f, 700.f, P.S.Y, BSFade(K, 0.f), BSFade(K, 0.42f * A), true);
					P.Ramp(0.f, P.S.Y - 420.f, P.S.X, 420.f, BSFade(K, 0.f), BSFade(K, 0.80f * A), false);
					P.Ramp(0.f, 0.f, P.S.X, 190.f, BSFade(K, 0.86f * A), BSFade(K, 0.f), false);
					P.Next();
					P.Ramp(0.f, 0.f, P.S.X, P.S.Y, BSFade(K, 0.92f * Veil), BSFade(K, 0.76f * Veil), true);
				})
			]
			+ SOverlay::Slot()[SNew(SBSDraw).Do([this](FBSPen& P) { P.Ramp(0.f, 98.f, P.S.X, 1.f, BSHex(0xe3dfd3, 0.16f), BSHex(0xe3dfd3, 0.02f), true); })]
			+ SOverlay::Slot().VAlign(VAlign_Top).Padding(320.f, 22.f, 56.f, 0.f)[SAssignNew(Bar_, SBox)[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Nav] + SHorizontalBox::Slot().FillWidth(1.f)[SNew(SSpacer)] + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[(bIn || bLob) && As->bHosting ? Code() : Top()]]]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, 124.f, 56.f, 0.f)[News]
			+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Fill).Padding(TAttribute<FMargin>::CreateLambda([this]() { return Tab == Play ? FMargin(56.f, 112.f, 56.f, 48.f) : FMargin(168.f, 128.f, 152.f, 28.f); }))
			[
				SAssignNew(Page, SBox).Visibility(EVisibility::SelfHitTestInvisible)
				.RenderTransform_Lambda([this]() -> TOptional<FSlateRenderTransform> { const float K = FMath::Square(1.f - FMath::Clamp(PageT / 0.24f, 0.f, 1.f)); return K > 0.f ? TOptional<FSlateRenderTransform>(FSlateRenderTransform(FVector2f(0.f, 14.f * K))) : TOptional<FSlateRenderTransform>(); })
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 32.f, 0.f, 0.f)
			[
				// what the network has to say
				SNew(SBorder).BorderImage(White()).BorderBackgroundColor(BSHex(0x101112, 0.94f)).Padding(FMargin(20.f, 10.f))
				.Visibility_Lambda([this]() { return Word().IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
				[SNew(STextBlock).Font(Get(16.f, B5)).ColorAndOpacity(Ink).Text_Lambda([this]() { return FText::FromString(Word()); })]
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 112.f, 0.f, 0.f)[News_()]
			+ SOverlay::Slot()[SAssignNew(Over, SBox).Visibility(EVisibility::SelfHitTestInvisible)]
			+ SOverlay::Slot()[SNew(SBSDraw).Do([this](FBSPen& P) { Banner(P); })]
		]
	];
	Veil = Tab == Play ? 0.f : 1.f;
	Go(Tab);
}

/** The name of the game. It stands in the middle when the opening ends, the dark parts along its line, and it goes to its corner. */
void SBSMenu::Banner(FBSPen& P) const
{
	const UBSAssets* As = UBSAssets::Get(Owner.Get());
	if (!As) { return; }
	auto Ease = [](float X) { X = FMath::Clamp(X, 0.f, 1.f); return X * X * X * (X * (X * 6.f - 15.f) + 10.f); };
	const float T = As->bIntroOn ? 0.f : As->RevealT, Open = Ease((T - 0.25f) / 0.85f), Go_ = Ease((T - 0.45f) / 0.85f);
	const FVector2f C(P.S.X * 0.5f, P.S.Y * 0.5f + 7.f);
	const FLinearColor Black = BSHex(0x050607);
	auto Seam = [&P, C](float Gap, float A)
	{
		// the two edges glow while they are close to each other
		const float L = P.S.X * 0.62f, Dx = L * FMath::Cos(BSTilt), Dy = L * FMath::Sin(BSTilt);
		for (const float Y : { -Gap, Gap }) { P.Slash(C.X - Dx, C.Y + Y - Dy, C.X + Dx, C.Y + Y + Dy, 12.f, BSFade(Sand, 0.20f * A)); P.Slash(C.X - Dx, C.Y + Y - Dy, C.X + Dx, C.Y + Y + Dy, 2.4f, BSFade(SandHot, A)); }
	};
	if (Open < 1.f)
	{
		const float Gap = Open * P.S.Y * 0.64f;
		P.Half(C.X, C.Y, Gap, true, Black); P.Half(C.X, C.Y, Gap, false, Black);
		P.Next();
		if (Open > 0.f) { Seam(Gap, FMath::Clamp(1.f - Open * 1.2f, 0.f, 1.f)); }
	}
	P.Next();
	const float K = FMath::Lerp(1.f, 0.153f, Go_), X = FMath::Lerp(P.S.X * 0.5f, 159.f, Go_), Y = FMath::Lerp(P.S.Y * 0.5f, 49.f, Go_), W = 1664.f * K, H = 416.f * K;
	const TCHAR* Which = K > 0.32f ? TEXT("") : TEXT("_s");
	const float Hot = 0.86f + 0.14f * FMath::Sin(T * 1.7f);
	P.Pic(Picture(FString(TEXT("logo_word")) + Which), X - W * 0.5f, Y - H * 0.5f, W, H);
	P.Next();
	P.Pic(Picture(FString(TEXT("logo_scar")) + Which), X - W * 0.5f, Y - H * 0.5f, W, H, FLinearColor(1.f, 1.f, 1.f, Hot));
	if (CutT >= 0.f)
	{
		// into a match: the line runs across, and the dark closes on it
		P.Next();
		const float Run = Ease(CutT / 0.16f), Shut_ = Ease((CutT - 0.06f) / 0.30f), Gap = (1.f - Shut_) * P.S.Y * 0.64f;
		P.Half(C.X, C.Y, Gap, true, Black); P.Half(C.X, C.Y, Gap, false, Black);
		P.Next();
		const float L = P.S.X * 1.3f, X0 = C.X - L * 0.5f, X1 = X0 + L * Run, Sl = FMath::Tan(BSTilt), A = FMath::Clamp((0.44f - CutT) / 0.08f, 0.f, 1.f);
		P.Slash(X0, C.Y + (X0 - C.X) * Sl, X1, C.Y + (X1 - C.X) * Sl, 14.f, BSFade(Sand, 0.25f * A));
		P.Slash(X0, C.Y + (X0 - C.X) * Sl, X1, C.Y + (X1 - C.X) * Sl, 3.f, BSFade(SandHot, A));
	}
}

/** At the far end of the bar: who you are and what you have. */
SBSMenu::W SBSMenu::Top()
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).HeightOverride(58.f).WidthOverride(232.f)
			[
				SNew(SBSPress).Hot(FLinearColor::Transparent).Do([this]() { const UBSAssets* X = UBSAssets::Get(Owner.Get()); if (X && !X->bInMatch) { Click(TEXT("ui_switch")); Go(Profile); } })
				.Back([this](FBSPen& P, float Heat)
				{
					const UBSProfile* Q = UBSProfile::Get(Owner.Get());
					if (!Q) { return; }
					FLinearColor Col = Dim;
					float Part = 0.f;
					const FString N = UBSProfile::RankName(Q->Mmr, Q->Placed(), &Col, &Part);
					FString A_, B_;
					P.Box(0.f, 2.f, 54.f, 54.f, BSHex(0x17191c));
					P.Next();
					P.Pic(MyFace(), 0.f, 2.f, 54.f, 54.f);
					P.Next();
					P.Frame(0.f, 2.f, 54.f, 54.f, Heat > 0.05f ? 2.f : 1.f, BSMix(BSHex(0xe3dfd3, 0.35f), SandHot, Heat));
					P.Say((Q->Name.IsEmpty() ? FString(TEXT("Your name")) : Q->Name).Left(14), 66.f, 4.f, Get(20.f, C6, 30), BSMix(Ink, Bright, Heat));
					P.Fit(Picture(FString(TEXT("rank_")) + (N.Split(TEXT(" "), &A_, &B_) ? A_ : N).ToLower()), 62.f, 28.f, 30.f, 30.f, FLinearColor::White, 1.f);
					P.Say(Q->Placed() ? FString::Printf(TEXT("%s  %d"), *N, Q->Mmr) : FString::Printf(TEXT("Placement %d of 5"), Q->Played), 96.f, 33.f, Get(13.f, B5), BSHex(0xb5b1a5));
				})[SNew(SSpacer)]
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).HeightOverride(34.f).WidthOverride(100.f)
			[
				SNew(SBSDraw).Do([this](FBSPen& P)
				{
					P.Pic(Picture(TEXT("cinder_s")), 0.f, 0.f, 32.f, 32.f);
					// it counts up and down, it doesn't jump
					P.Say(FString::FromInt(FMath::RoundToInt32(Purse)), 36.f, 4.f, Get(21.f, C6, 40), BSHex(0xffd9a8));
				})
			]
		];
}

const FSlateBrush* SBSMenu::MyFace() const
{
	UBSAssets* As = UBSAssets::Get(Owner.Get());
	const UBSProfile* P = UBSProfile::Get(Owner.Get());
	return As && P ? As->Face(P->Pic, P->Photo, P->Name) : nullptr;
}

SBSMenu::W SBSMenu::Money(const FString& Before, int32 Sum, float Size)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Say(Before, Get(Size, C6, 30), Ink)]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(5.f, 0.f, 3.f, 0.f)[SNew(SBox).WidthOverride(Size * 1.25f).HeightOverride(Size * 1.25f)[SNew(SImage).Image(Picture(TEXT("cinder_s")))]]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Say(FString::FromInt(Sum), Get(Size, C6, 30), BSHex(0xffd9a8))];
}

/** Trouble, or how far the connection has got. */
FString SBSMenu::Word() const
{
	const UBSAssets* X = UBSAssets::Get(Owner.Get());
	const UBSOnline* On = UBSOnline::Get(Owner.Get());
	return On && On->Code.IsEmpty() && !On->Status.IsEmpty() ? On->Status : X ? X->LastProblem : FString();
}

/** While hosting: the code to give away. */
SBSMenu::W SBSMenu::Code()
{
	auto Text = [this]()
	{
		const UBSAssets* X = UBSAssets::Get(Owner.Get());
		const UBSOnline* On = UBSOnline::Get(Owner.Get());
		return On && !On->Code.IsEmpty() ? On->Code : X && X->bHosting ? (X->PublicIP.IsEmpty() ? FString(TEXT("...")) : X->PublicIP) : FString();
	};
	return SNew(SHorizontalBox).Visibility_Lambda([Text]() { return Text().IsEmpty() ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible; })
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Say(TEXT("Your code"), Get(16.f, B5), Soft)]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16.f, 0.f, 16.f, 0.f)[SNew(STextBlock).Font(Get(36.f, C7, 120)).ColorAndOpacity(Sand).Text_Lambda([Text]() { return FText::FromString(Text()); })]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Button(TEXT("Copy"), [Text]() { FPlatformApplicationMisc::ClipboardCopy(*Text()); }, false, 110.f, 38.f)];
}

void SBSMenu::Go(int32 T)
{
	const bool bNew = T != Tab || !Page->GetChildren()->Num() || Case != CaseWas;
	Tab = T;
	if (Case != CaseWas) { Fam.Empty(); }
	CaseWas = Case;
	bMaps = false;
	if (UBSAssets* As = UBSAssets::Get(Owner.Get()))
	{
		As->MenuTab = As->bInMatch ? As->MenuTab : T;
	}
	if (bNew)
	{
		bSure = false;
		PageT = 0.f;
		if (T != Store || Case.IsEmpty() == false) { SBSRoll::Places().Remove(FString::Printf(TEXT("%d%s"), T, *Case)); }
	}
	Page->SetContent(T == Play ? PagePlay() : T == Loadout ? PageLoadout() : T == Store ? PageStore() : T == Challenges ? PageChallenges() : T == Profile ? PageProfile() : T == Market ? PageMarket() : T == Online ? PageOnline() : T == Ranked ? PageRanked() : PageSettings());
}

bool SBSMenu::Back()
{
	if (bOver)
	{
		if (!Won.IsEmpty() && ShowT < EndT) { SkipCase(); return true; }
		Shut();
		return true;
	}
	if (bMaps)
	{
		bMaps = false;
		return true;
	}
	if (!Case.IsEmpty() && Tab == Store)
	{
		Case.Empty();
		Go(Store);
		return true;
	}
	return false;
}

void SBSMenu::Shut()
{
	Over->SetContent(SNullWidget::NullWidget);
	bOver = false;
	if (!Won.IsEmpty())
	{
		if (ABSShow* Studio = ABSShow::Get(Owner.Get())) { Studio->CrateAway(); }
		Won.Empty();
		Go(Tab);
	}
}

// ---------------------------------------------------------------- play

/** In somebody else's lobby: he chooses. */
bool SBSMenu::Guest() const
{
	const UBSAssets* X = UBSAssets::Get(Owner.Get());
	return X && X->bLobby && !X->bHosting;
}

/** Who is in the lobby, and who is ready. */
SBSMenu::W SBSMenu::People()
{
	return SNew(SBox).HeightOverride(8.f * 32.f)
	[
		SNew(SBSDraw).Do([this](FBSPen& P)
		{
			const ABSGameState* Gs = Owner.IsValid() ? Owner->GetWorld()->GetGameState<ABSGameState>() : nullptr;
			P.Box(0.f, 0.f, P.S.X, P.S.Y, Glass);
			P.Next();
			TArray<const ABSPlayerState*> L;
			if (Gs) { for (const APlayerState* Q : Gs->PlayerArray) { const ABSPlayerState* S = Cast<ABSPlayerState>(Q); if (S && !S->IsABot()) { L.Add(S); } } }
			L.StableSort([](const ABSPlayerState& A, const ABSPlayerState& B) { return A.bHost && !B.bHost; });
			for (int32 I = 0; I < 8; ++I)
			{
				const float Y = I * 32.f;
				if (I) { P.Box(16.f, Y, P.S.X - 32.f, 1.f, BSHex(0xffffff, 0.07f)); }
				if (!L.IsValidIndex(I)) { P.Say(TEXT("Open"), 18.f, Y + 5.f, Get(16.f, B4), BSHex(0x6d6b62)); continue; }
				P.Say(L[I]->GetPlayerName(), 18.f, Y + 4.f, Get(18.f, C6, 30), Bright);
				if (L[I]->bHost) { P.Say(TEXT("HOST"), 236.f, Y + 8.f, Get(13.f, C5, 100), Soft); }
				P.Say(L[I]->bReady ? TEXT("READY") : TEXT("NOT READY"), P.S.X - 112.f, Y + 6.f, Get(16.f, C6, 60), L[I]->bReady ? SandHot : BSHex(0x8d8a7e));
			}
		})
	];
}

SBSMenu::W SBSMenu::PagePlay()
{
	UBSAssets* As = UBSAssets::Get(Owner.Get());
	constexpr float Wide = 440.f;
	FBSRivals Rv;
	Rv.Load();
	const FString Told = Rv.Won + Rv.Lost ? FString::Printf(TEXT("Season %d"), Rv.Season) : FString(TEXT("They remember how you play"));
	TArray<SBSModes::FMode> Modes;
	auto Mode = [&Modes](const TCHAR* Name, const FString& What, int32 Id) { SBSModes::FMode M; M.Name = Name; M.What = What; M.Id = Id; Modes.Add(M); };
	Mode(TEXT("RANKED"), TEXT("4v4, first to 8"), UBSAssets::Ranked);
	Mode(TEXT("CASUAL"), TEXT("4v4, not rated"), UBSAssets::Casual);
	const UBSProfile* Mine = UBSProfile::Get(Owner.Get());
	int32 Beaten = 0;
	for (int32 I = 0; I < BSCamp::Num; ++I) { Beaten += Mine && Mine->Stars(I) > 0 ? 1 : 0; }
	Mode(TEXT("CAMPAIGN"), FString::Printf(TEXT("%d of %d"), Beaten, BSCamp::Num), UBSAssets::Campaign);
	Mode(TEXT("RIVALS"), Told, UBSAssets::Rivals);
	Mode(TEXT("KILL HOUSE"), TEXT("Co-op waves"), UBSAssets::House);
	Mode(TEXT("DEATHMATCH"), TEXT("5 minutes"), UBSAssets::Deathmatch);
	const bool bHouse = As && As->PlayMode == UBSAssets::House, bCamp = As && As->PlayMode == UBSAssets::Campaign, bFixed = bHouse || bCamp;
	const FBSMap::FEntry* M = As ? FBSMap::Find(bHouse ? FString(TEXT("killhouse")) : As->MapId) : nullptr;
	const FSlateBrush* Pic = Picture(TEXT("map_") + (bHouse ? FString(TEXT("killhouse")) : As ? As->MapId : FString()));
	const FString Spot = bCamp ? FString(BSCamp::Mission(As->Mission).Name()) : M ? FString(M->Name) : FString(), Where = bCamp && M ? FString(M->Name) : FString();
	TSharedRef<SVerticalBox> Right = SNew(SVerticalBox);
	Right->AddSlot().AutoHeight()
	[
		SNew(SBox).WidthOverride(Wide).HeightOverride(248.f).Clipping(EWidgetClipping::ClipToBounds)
		[
			SNew(SBSPress).Hot(FLinearColor::Transparent).Do([this, bFixed]() { if (!bFixed && !Guest()) { Click(); bMaps = !bMaps; } })
			.Back([Pic, bFixed](FBSPen& P, float Heat) { const float K = 1.f + (bFixed ? 0.f : 0.05f * Heat); P.Pic(Pic, P.S.X * (1.f - K) * 0.5f, P.S.Y * (1.f - K) * 0.5f, P.S.X * K, P.S.Y * K); P.Next(); P.Ramp(0.f, P.S.Y * 0.45f, P.S.X, P.S.Y * 0.55f, BSHex(0x050607, 0.f), BSHex(0x050607, 0.86f), false); })
			.Front([bFixed, Spot, Where](FBSPen& P, float Heat)
			{
				if (!Where.IsEmpty()) { P.Say(Where, P.S.X - 20.f, P.S.Y - 40.f, Get(20.f, C5, 30), BSHex(0xd9d5c8), 2); }
				P.Say(Spot.ToUpper(), 20.f, P.S.Y - 50.f, Get(32.f, C7, 40), Bright);
				P.Frame(0.f, 0.f, P.S.X, P.S.Y, 1.f, BSHex(0xe3dfd3, 0.16f));
				if (!bFixed)
				{
					// four small squares: there are more
					for (int32 I = 0; I < 4; ++I) { P.Box(P.S.X - 40.f + (I % 2) * 11.f, P.S.Y - 41.f + (I / 2) * 11.f, 8.f, 8.f, BSMix(BSHex(0xd9d5c8), SandHot, Heat)); }
					P.Next();
					P.Frame(0.f, 0.f, P.S.X, P.S.Y, 2.f, BSFade(SandHot, Heat));
				}
			})
			[SNew(SSpacer)]
		]
	];
	if (As && As->PlayMode != UBSAssets::Ranked && As->PlayMode != UBSAssets::Rivals && !bCamp)
	{
		TSharedRef<SHorizontalBox> Bots = SNew(SHorizontalBox);
		static const TCHAR* Names[] = { TEXT("EASY BOTS"), TEXT("NORMAL"), TEXT("HARD") };
		for (int32 I = 0; I < 3; ++I)
		{
			Bots->AddSlot().FillWidth(1.f)
			[
				SNew(SBox).HeightOverride(48.f)
				[
					SNew(SBSPress).HAlign(HAlign_Center).VAlign(VAlign_Center).Lit(BSHex(0xffffff, 0.08f)).On_Lambda([this, I]() { const UBSAssets* X = UBSAssets::Get(Owner.Get()); return X && X->Level == I; })
					.Do([this, I]() { if (Guest()) { return; } Click(); if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->Level = I; Owner->ShowMap(); } })
					.Front([this, I](FBSPen& P, float) { const UBSAssets* X = UBSAssets::Get(Owner.Get()); if (X && X->Level == I) { P.Slash(26.f, P.S.Y - 3.f, P.S.X - 26.f, P.S.Y - 8.f, 2.4f, SandHot); } })
					[Say(Names[I], Get(18.f, C6, 60), Ink)]
				]
			];
		}
		Right->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)[SNew(SBox).WidthOverride(Wide)[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Glass).Padding(0.f)[Bots]]];
	}
	if (As && As->PlayMode == UBSAssets::Rivals)
	{
		// the season: five wins, and the four with what is between you
		const ABSPlayerState* Own = Owner.IsValid() ? Owner->GetPlayerState<ABSPlayerState>() : nullptr;
		const FString MyName = Own ? Own->GetPlayerName() : FString();
		Right->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
		[
			SNew(SBox).WidthOverride(Wide).HeightOverride(186.f)[SNew(SBSDraw).Do([Rv, MyName](FBSPen& P)
			{
				P.Box(0.f, 0.f, P.S.X, P.S.Y, Glass);
				P.Next();
				P.Say(FString::Printf(TEXT("SEASON %d"), Rv.Season), P.S.X * 0.5f, 11.f, Get(17.f, C6, 120), Soft, 1);
				for (int32 I = 0; I < FBSRivals::ToWin; ++I)
				{
					P.Box(18.f + I * 26.f, 16.f, 20.f, 9.f, I < Rv.SWon ? SandHot : BSHex(0xffffff, 0.12f));
					P.Box(P.S.X - 38.f - I * 26.f, 16.f, 20.f, 9.f, I < Rv.SLost ? BSHex(0xd8503f) : BSHex(0xffffff, 0.12f));
				}
				for (int32 I = 0; I < FBSRivals::Num; ++I)
				{
					const float Y = 44.f + I * 34.f;
					const bool bMe = !Rv.Hates[I].IsEmpty() && (MyName.IsEmpty() || Rv.Hates[I] == MyName);
					P.Box(16.f, Y, P.S.X - 32.f, 1.f, BSHex(0xffffff, 0.07f));
					P.Say(FBSRivals::Name(I), 18.f, Y + 6.f, Get(18.f, C6, 30), Bright);
					if (bMe) { P.Say(TEXT("WANTS REVENGE"), 122.f, Y + 9.f, Get(13.f, C6, 100), BSHex(0xe8685a)); }
					P.Say(FString::Printf(TEXT("%d"), Rv.Fell_[I]), P.S.X - 74.f, Y + 6.f, Get(18.f, C6), SandHot, 2);
					P.Say(FString::Printf(TEXT("%d"), Rv.Got[I]), P.S.X - 20.f, Y + 6.f, Get(18.f, C6), BSHex(0xd8503f), 2);
				}
			})]
		];
	}
	if (bCamp)
	{
		// five squads, three missions each: what is won is lit, what can't be played yet is dark
		TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
		for (int32 Q = 0; Q < BSCamp::Squads; ++Q)
		{
			const FBSSquad& Sq = BSCamp::Squad(Q);
			const FLinearColor Col = BSHex(Sq.Colour);
			const bool bOpen = Mine && Mine->MayPlay(Q * BSCamp::Each);
			TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(18.f, 0.f, 0.f, 0.f)[Say(Sq.Name, Get(18.f, C6, 60), bOpen ? Col : BSHex(0x6d6b62))];
			for (int32 I = 0; I < BSCamp::Each; ++I)
			{
				const int32 N = Q * BSCamp::Each + I, St = Mine ? Mine->Stars(N) : 0;
				const bool bMay = Mine && Mine->MayPlay(N);
				const FBSMap::FEntry* E = FBSMap::Find(BSCamp::Mission(N).Map);
				const FSlateBrush* Shot = Picture(TEXT("map_") + FString(BSCamp::Mission(N).Map));
				Row->AddSlot().AutoWidth().Padding(3.f)
				[
					SNew(SBox).WidthOverride(84.f).HeightOverride(42.f).ToolTipText(FText::FromString(E && bMay ? FString(E->Name) : FString()))
					[
						SNew(SBSPress).Hot(FLinearColor::Transparent).Do([this, N, bMay]()
						{
							UBSAssets* X = UBSAssets::Get(Owner.Get());
							if (!X || !bMay || Guest() || X->Mission == N) { return; }
							Click();
							X->Mission = N;
							X->Ease = 0;
							X->MapId = BSCamp::Mission(N).Map;
							Owner->ShowMap();
							Go(Play);
						})
						.Back([Shot, bMay](FBSPen& P, float Heat) { const float V = bMay ? 0.62f + 0.4f * Heat : 0.12f; P.Box(0.f, 0.f, P.S.X, P.S.Y, BSHex(0x15171a)); P.Next(); P.Pic(Shot, 0.f, 0.f, P.S.X, P.S.Y, FLinearColor(V, V, V, 1.f)); })
						.Front([this, N, St, bMay, Col](FBSPen& P, float)
						{
							const UBSAssets* X = UBSAssets::Get(Owner.Get());
							if (bMay) { for (int32 K = 0; K < 3; ++K) { P.Box(8.f + K * 24.f, P.S.Y - 9.f, 20.f, 4.f, K < St ? SandHot : BSHex(0x0a0b0c, 0.75f)); } }
							P.Next();
							P.Frame(0.f, 0.f, P.S.X, P.S.Y, X && X->Mission == N ? 2.f : 1.f, X && X->Mission == N ? Bright : St ? BSFade(Col, 0.8f) : BSHex(0xe3dfd3, 0.12f));
						})
						[SNew(SSpacer)]
					]
				];
			}
			Rows->AddSlot().AutoHeight()[Row];
		}
		Right->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)[SNew(SBox).WidthOverride(Wide)[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Glass).Padding(FMargin(0.f, 5.f, 6.f, 5.f))[Rows]]];
	}
	const bool bLob = As && As->bLobby;
	auto Set = [this]() { const ABSPlayerState* S = Owner.IsValid() ? Owner->GetPlayerState<ABSPlayerState>() : nullptr; return S && S->bReady; };
	if (bLob) { Right->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)[SNew(SBox).WidthOverride(Wide)[People()]]; }
	Right->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
	[
		SNew(SBox).WidthOverride(Wide).HeightOverride(104.f).Clipping(EWidgetClipping::ClipToBounds)
		[
			SNew(SBSPress).Base(Sand).Hot(SandHot).HAlign(HAlign_Center).VAlign(VAlign_Center)
			.Do([this, bLob, Set]() { if (bLob) { Click(TEXT("ui_switch")); if (Owner.IsValid()) { Owner->ServerReady(!Set()); } } else if (CutT < 0.f) { Click(TEXT("ui_cut")); CutT = 0.f; } })
			.Front([this](FBSPen& P, float Heat)
			{
				// light runs over it now and then, always along the same slope
				const float T = FMath::Fmod(TimeT, 5.5f) / 0.9f;
				if (T < 1.f) { const float X = FMath::Lerp(-120.f, P.S.X + 120.f, T); for (int32 I = 0; I < 5; ++I) { P.Slash(X - 26.f + I * 9.f, P.S.Y + 20.f, X + 26.f + I * 9.f, -20.f, 10.f, BSHex(0xffffff, 0.055f)); } }
				P.Frame(0.f, 0.f, P.S.X, P.S.Y, 2.f, BSHex(0xfff0cf, 0.25f + 0.55f * Heat));
			})
			[
				bLob ? StaticCastSharedRef<SWidget>(SNew(STextBlock).Font(Get(44.f, C7, 120)).ColorAndOpacity(Night).Text_Lambda([this, Set]()
				{
					const ABSGameState* Gs = Owner.IsValid() ? Owner->GetWorld()->GetGameState<ABSGameState>() : nullptr;
					return FText::FromString(Gs && Gs->EndsAt > 0.f ? FString::Printf(TEXT("STARTING %d"), FMath::Max(1, FMath::CeilToInt32(Gs->EndsAt - Gs->Clock()))) : FString(Set() ? TEXT("WAITING") : TEXT("READY")));
				})) : Say(TEXT("PLAY"), Get(52.f, C7, 160), Night)
			]
		]
	];
	TSharedRef<SHorizontalBox> Foot = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom)
		[
			SNew(SBSModes).Modes(Modes).On([this]() { const UBSAssets* X = UBSAssets::Get(Owner.Get()); return X ? X->PlayMode : 0; })
			.Do([this](int32 Id)
			{
				UBSAssets* X = UBSAssets::Get(Owner.Get());
				if (!X || X->PlayMode == Id || Guest()) { return; }
				Click(TEXT("ui_switch"));
				X->PlayMode = Id;
				if (Id == UBSAssets::Campaign) { X->MapId = BSCamp::Mission(X->Mission).Map; Owner->ShowMap(); }
				if (Id == UBSAssets::Ranked && !FBSMap::IsRanked(X->MapId)) { X->MapId = TEXT("dunes"); Owner->ShowMap(); }
				if (Id == UBSAssets::Rivals && X->MapId == TEXT("duel")) { X->MapId = TEXT("dunes"); Owner->ShowMap(); }
				if (X->bLobby) { Owner->ShowMap(); }
				Go(Play);
			})
		]
		+ SHorizontalBox::Slot().FillWidth(1.f)[SNew(SSpacer)]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom)[Right];

	TArray<W> Cards;
	for (const FBSMap::FEntry& E : FBSMap::All())
	{
		if (!E.bListed || E.Team == 2 || (As && As->PlayMode == UBSAssets::Rivals && E.Team == 1) || (As && As->PlayMode == UBSAssets::Ranked && !FBSMap::IsRanked(E.Id)))
		{
			continue;
		}
		const FString Id = E.Id, Name = E.Name;
		const FSlateBrush* B = Picture(TEXT("map_") + Id);
		Cards.Add(SNew(SBox).HeightOverride(166.f)
		[
			SNew(SBSPress).Base(BSHex(0x15171a)).VAlign(VAlign_Bottom).Pad(FMargin(12.f, 0.f, 12.f, 9.f)).Do([this, Id]()
			{
				Click();
				if (UBSAssets* X = UBSAssets::Get(Owner.Get()))
				{
					X->MapId = Id;
					Owner->ShowMap();
					Go(Play);
				}
			})
			.Back([B](FBSPen& P, float Heat) { const float V = 0.86f + 0.3f * Heat; P.Pic(B, 0.f, 0.f, P.S.X, P.S.Y - 38.f, FLinearColor(V, V, V, 1.f)); })
			.Front([this, Id](FBSPen& P, float) { const UBSAssets* X = UBSAssets::Get(Owner.Get()); if (X && X->MapId == Id) { P.Frame(0.f, 0.f, P.S.X, P.S.Y, 2.f, Sand); } })
			[Say(Name, Get(19.f, C6, 30), Ink)]
		]);
	}
	return SNew(SOverlay)
		+ SOverlay::Slot().VAlign(VAlign_Bottom)[SNew(SBox).Visibility_Lambda([this]() { return bMaps ? EVisibility::Hidden : EVisibility::SelfHitTestInvisible; })[Foot]]
		+ SOverlay::Slot()
		[
			// a press beside the list closes it
			SNew(SBox).Visibility_Lambda([this]() { return bMaps ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; }).Padding(FMargin(0.f))
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[SNew(SBSPress).Hot(FLinearColor::Transparent).Do([this]() { bMaps = false; })[SNew(SSpacer)]]
				+ SOverlay::Slot().VAlign(VAlign_Bottom)[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(BSHex(0x0a0b0c, 0.95f)).Padding(FMargin(14.f, 14.f, 14.f, 4.f))[Grid(Cards, Cards.Num() > 4 ? 8 : 4, 10.f)]]
			]
		];
}

// ---------------------------------------------------------------- online

SBSMenu::W SBSMenu::PageOnline()
{
	UBSFriends* Fr = UBSFriends::Get(Owner.Get());
	const UBSAssets* As = UBSAssets::Get(Owner.Get());
	const bool bFree = As && !As->bInMatch && !As->bLobby;
	if (Fr && !Fr->Open.IsEmpty()) { TalkTo = Fr->Open; }
	if (Fr && !Fr->Find(TalkTo))
	{
		// the first who wrote, or the first who is there
		TalkTo.Empty();
		for (const FBSFriend& F : Fr->List) { if (F.State == FBSFriend::Friend && (TalkTo.IsEmpty() || F.Unread)) { TalkTo = F.Code; if (F.Unread) { break; } } }
	}
	auto Plate_ = [](W In, const FMargin& Pad) { return SNew(SBorder).BorderImage(White()).BorderBackgroundColor(BSHex(0x111315, 0.94f)).Padding(Pad)[In]; };
	auto Ask = [this]()
	{
		UBSFriends* Q = UBSFriends::Get(Owner.Get());
		if (!Q || !FriendCode_.IsValid() || FriendCode_->GetText().IsEmpty()) { return; }
		FriendWord = Q->Add(FriendCode_->GetText().ToString());
		FriendCode_->SetText(FText::GetEmpty());
	};
	TSharedRef<SVerticalBox> Left = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			Plate_(SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[Say(TEXT("Your friend code"), Get(14.f, B4), BSHex(0xa09d92))]
						+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(Get(29.f, C6, 60)).ColorAndOpacity(Sand).Text_Lambda([this]() { const UBSFriends* Q = UBSFriends::Get(Owner.Get()); const FString M = Q ? Q->Mine() : FString(); return FText::FromString(!M.IsEmpty() ? M : Q && Q->CanWork() ? TEXT("Connecting") : TEXT("Not available")); })]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Button(TEXT("Copy"), [this]() { if (const UBSFriends* Q = UBSFriends::Get(Owner.Get()); Q && !Q->Mine().IsEmpty()) { FPlatformApplicationMisc::ClipboardCopy(*Q->Mine()); FriendWord = TEXT("Copied. Send it to a friend."); } }, false, 96.f, 42.f)]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f)[SNew(SBox).HeightOverride(42.f)[SAssignNew(FriendCode_, SEditableTextBox).Style(&Field()).Font(Get(19.f, C6, 40)).HintText(FText::FromString(TEXT("A friend's code"))).OnTextCommitted_Lambda([Ask](const FText&, ETextCommit::Type How) { if (How == ETextCommit::OnEnter) { Ask(); } })]]
					+ SHorizontalBox::Slot().AutoWidth().Padding(6.f, 0.f, 0.f, 0.f)[Button(TEXT("Add"), Ask, true, 90.f, 42.f)]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 7.f, 0.f, 0.f)[SNew(SBox).HeightOverride(19.f)[SNew(STextBlock).Font(Get(14.f, B4)).ColorAndOpacity(Soft).Text_Lambda([this]() { return FText::FromString(FriendWord); })]], FMargin(20.f, 16.f, 20.f, 9.f))
		]
		+ SVerticalBox::Slot().FillHeight(1.f).Padding(0.f, 8.f, 0.f, 0.f)[SAssignNew(FriendBox, SBox)];
	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 12.f, 0.f)[SNew(SBox).WidthOverride(424.f)[Left]]
		+ SHorizontalBox::Slot().FillWidth(1.f)[SAssignNew(TalkBox, SBox)];
	if (bFree)
	{
		FString Last;
		GConfig->GetString(TEXT("BlockStrike"), TEXT("LastAddress"), Last, BSSave::Ini());
		Row->AddSlot().AutoWidth().Padding(12.f, 0.f, 0.f, 0.f)
		[
			SNew(SBox).WidthOverride(320.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[Plate_(SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[Say(TEXT("Host"), Get(30.f, C6, 10), Ink)]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 18.f)[Wrap(TEXT("Friends join with one press, or with a six-letter code."), Get(15.f, B4), Soft)]
					+ SVerticalBox::Slot().AutoHeight()[Button(TEXT("Open a lobby"), [this]() { Start(true); }, true, 0.f, 52.f)], FMargin(24.f, 20.f))]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)[Plate_(SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[Say(TEXT("Join"), Get(30.f, C6, 10), Ink)]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 8.f)
					[
						SNew(SBox).HeightOverride(54.f)
						[
							SAssignNew(Address, SEditableTextBox).Style(&Field()).Font(Get(26.f, C6, 140)).Text(FText::FromString(Last)).HintText(FText::FromString(TEXT("LOBBY CODE")))
							.OnTextCommitted_Lambda([this](const FText&, ETextCommit::Type How) { if (How == ETextCommit::OnEnter) { Join(); } })
						]
					]
					+ SVerticalBox::Slot().AutoHeight()[Button(TEXT("Join"), [this]() { Join(); }, true, 0.f, 52.f)], FMargin(24.f, 20.f))]
			]
		];
	}
	FriendSeen = Fr ? Fr->N : 0;
	FillFriends();
	OpenTalk(TalkTo);
	return Row;
}

/** The list on the left: who asks, who is there, who isn't, who was met. */
void SBSMenu::FillFriends()
{
	UBSFriends* Fr = UBSFriends::Get(Owner.Get());
	UBSAssets* As = UBSAssets::Get(Owner.Get());
	if (!Fr || !As || !FriendBox.IsValid()) { return; }
	TSharedRef<SVerticalBox> L = SNew(SVerticalBox);
	auto Row = [this, As, &L](const FBSFriend& F)
	{
		const FString Key = F.Code, Name = F.Name.IsEmpty() ? F.Code.Left(4) + TEXT("-") + F.Code.Mid(4) : F.Name;
		const FString What = F.State == FBSFriend::Asked ? FString(TEXT("Asked")) : F.State == FBSFriend::Asking ? FString(TEXT("Wants to be your friend")) : F.bOn ? (F.Doing.IsEmpty() ? FString(TEXT("Playing")) : F.Doing) : FString(TEXT("Not playing"));
		const FSlateBrush* B = As->Face(F.Pic, F.Photo, Name);
		const bool bOn = F.bOn && F.State == FBSFriend::Friend, bAsks = F.State == FBSFriend::Asking, bPhoto = F.Pic == TEXT("photo") && F.Photo.Num();
		const int32 Un = F.Unread;
		const float V = bOn || bAsks ? 1.f : 0.45f;
		TSharedRef<SHorizontalBox> Side = SNew(SHorizontalBox);
		if (bAsks)
		{
			Side->AddSlot().AutoWidth()[Button(TEXT("Accept"), [this, Key]() { if (UBSFriends* Q = UBSFriends::Get(Owner.Get())) { Q->Accept(Key); OpenTalk(Key); } }, true, 92.f, 38.f)];
			Side->AddSlot().AutoWidth().Padding(5.f, 0.f, 0.f, 0.f)[Button(TEXT("No"), [this, Key]() { if (UBSFriends* Q = UBSFriends::Get(Owner.Get())) { Q->Drop(Key, true); } }, false, 48.f, 38.f)];
		}
		else if (F.State == FBSFriend::Asked)
		{
			Side->AddSlot().AutoWidth()[Button(TEXT("Cancel"), [this, Key]() { if (UBSFriends* Q = UBSFriends::Get(Owner.Get())) { Q->Drop(Key); } }, false, 88.f, 38.f)];
		}
		L->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 3.f)
		[
			SNew(SBox).HeightOverride(64.f)
			[
				SNew(SBSPress).Base(BSHex(0x111315, 0.94f)).Lit(BSFade(Sand, 0.14f)).On_Lambda([this, Key]() { return TalkTo == Key; }).HAlign(HAlign_Right).VAlign(VAlign_Center).Pad(FMargin(0.f, 0.f, 12.f, 0.f))
				.Do([this, Key, bTalk = F.State == FBSFriend::Friend]() { if (bTalk) { Click(); OpenTalk(Key); } })
				.Front([this, Key, Name, What, B, bOn, Un, V, bPhoto, bAsks](FBSPen& Q, float Heat)
				{
					Q.Box(9.f, 9.f, 46.f, 46.f, BSHex(0x0a0b0c));
					Q.Next();
					const float In = bPhoto ? 0.f : 3.f;
					Q.Pic(B, 9.f + In, 9.f + In, 46.f - In * 2.f, 46.f - In * 2.f, FLinearColor(V, V, V, 1.f));
					Q.Say(Name, 68.f, 9.f, Get(20.f, C6, 20), bOn || bAsks ? Bright : BSHex(0x8d8a7e));
					Q.Say(What, bOn ? 83.f : 68.f, 35.f, Get(14.f, B4), bOn ? BSHex(0x9fd8ae) : BSHex(0x8d8a7e));
					Q.Next();
					if (bOn) { Q.Box(69.f, 41.f, 8.f, 8.f, BSHex(0x5fc47c)); }
					if (Un) { Q.Box(Q.S.X - 42.f, 20.f, 26.f, 24.f, Sand); Q.Next(); Q.Say(FString::FromInt(FMath::Min(Un, 99)), Q.S.X - 29.f, 21.f, Get(17.f, C6), Night, 1); }
					if (TalkTo == Key) { Q.Box(0.f, 0.f, 3.f, Q.S.Y, Sand); }
				})[Side]
			]
		];
	};
	auto Some = [&](TFunctionRef<bool(const FBSFriend&)> Is) { for (const FBSFriend& F : Fr->List) { if (Is(F)) { Row(F); } } };
	Some([](const FBSFriend& F) { return F.State == FBSFriend::Asking; });
	Some([](const FBSFriend& F) { return F.State == FBSFriend::Friend && F.bOn; });
	Some([](const FBSFriend& F) { return F.State == FBSFriend::Friend && !F.bOn; });
	Some([](const FBSFriend& F) { return F.State == FBSFriend::Asked; });
	if (Fr->Met.Num())
	{
		L->AddSlot().AutoHeight()[Small(TEXT("Played with"))];
		for (const UBSFriends::FMet& M : Fr->Met)
		{
			L->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 3.f)
			[
				SNew(SBorder).BorderImage(White()).BorderBackgroundColor(BSHex(0x111315, 0.94f)).Padding(FMargin(16.f, 7.f, 12.f, 7.f))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[Say(M.Name, Get(19.f, C6, 20), Ink)]
					+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Add"), [this, M]() { if (UBSFriends* Q = UBSFriends::Get(Owner.Get())) { FriendWord = Q->Add(M.Code, M.Name); } }, false, 78.f, 36.f)]
				]
			];
		}
	}
	FriendBox->SetContent(SNew(SBSRoll).Key(TEXT("friends"))[L]);
}

/** The conversation with one friend. */
void SBSMenu::OpenTalk(const FString& Key)
{
	UBSFriends* Fr = UBSFriends::Get(Owner.Get());
	UBSAssets* As = UBSAssets::Get(Owner.Get());
	if (!Fr || !As || !TalkBox.IsValid()) { return; }
	const FBSFriend* F = Fr->Find(Key);
	TalkTo = F && F->State == FBSFriend::Friend ? Key : FString();
	Fr->Open = TalkTo;
	Lines_.Reset();
	if (TalkTo.IsEmpty())
	{
		TalkBox->SetContent(SNew(SBorder).BorderImage(White()).BorderBackgroundColor(BSHex(0x0c0d0f, 0.9f)).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Say(TEXT("No friends yet"), Get(32.f, C6, 10), Ink)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 6.f, 0.f, 0.f)[Say(TEXT("Swap codes, or add somebody you played with."), Get(16.f, B4), Soft)]
		]);
		return;
	}
	Fr->Read(Key);
	auto Now = [this, Key]() -> const FBSFriend* { UBSFriends* Q = UBSFriends::Get(Owner.Get()); return Q ? Q->Find(Key) : nullptr; };
	auto Send = [this, Key]()
	{
		UBSFriends* Q = UBSFriends::Get(Owner.Get());
		if (!Q || !Write.IsValid()) { return; }
		Q->Say(Key, Write->GetText().ToString());
		Write->SetText(FText::GetEmpty());
		bRefocus = true;
	};
	const FString Name = F->Name;
	TalkBox->SetContent(SNew(SBorder).BorderImage(White()).BorderBackgroundColor(BSHex(0x0c0d0f, 0.92f)).Padding(0.f)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBorder).BorderImage(White()).BorderBackgroundColor(BSHex(0x15181b, 0.96f)).Padding(FMargin(16.f, 11.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SBox).HeightOverride(50.f)[SNew(SBSDraw).Do([this, Now](FBSPen& Q)
					{
						const FBSFriend* H = Now();
						UBSAssets* X = UBSAssets::Get(Owner.Get());
						if (!H || !X) { return; }
						Q.Box(0.f, 0.f, 50.f, 50.f, BSHex(0x0a0b0c));
						Q.Next();
						Q.Pic(X->Face(H->Pic, H->Photo, H->Name), 0.f, 0.f, 50.f, 50.f);
						Q.Say(H->Name, 64.f, 0.f, Get(26.f, C6, 20), Bright);
						Q.Say(H->bOn ? (H->Doing.IsEmpty() ? FString(TEXT("Playing")) : H->Doing) : FString(TEXT("Not playing")), 64.f, 31.f, Get(14.f, B4), H->bOn ? BSHex(0x9fd8ae) : BSHex(0x8d8a7e));
					})]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).Visibility_Lambda([this, Now]() { const FBSFriend* H = Now(); const UBSOnline* On = UBSOnline::Get(Owner.Get()); return H && H->bOn && !H->Lobby.IsEmpty() && On && On->Code != H->Lobby ? EVisibility::Visible : EVisibility::Collapsed; })
					[Button(TEXT("Join"), [this, Now]() { if (const FBSFriend* H = Now()) { JoinCode(H->Lobby); } }, true, 104.f, 42.f)]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.f, 0.f, 0.f, 0.f)
				[
					SNew(SBox).Visibility_Lambda([this]() { const UBSOnline* On = UBSOnline::Get(Owner.Get()); return On && !On->Code.IsEmpty() ? EVisibility::Visible : EVisibility::Collapsed; })
					[Button(TEXT("Invite"), [this, Key]() { if (UBSFriends* Q = UBSFriends::Get(Owner.Get())) { Q->Invite(Key); } }, true, 104.f, 42.f)]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.f, 0.f, 0.f, 0.f)[Button(TEXT("Remove"), [this, Key, Name]() { AskDrop(Key, Name); }, false, 100.f, 42.f)]
			]
		]
		+ SVerticalBox::Slot().FillHeight(1.f).Padding(16.f, 6.f, 6.f, 6.f)[SAssignNew(Lines_, SScrollBox).ScrollBarThickness(FVector2D(5.f, 5.f))]
		+ SVerticalBox::Slot().AutoHeight().Padding(12.f, 0.f, 12.f, 12.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)[SNew(SBox).HeightOverride(48.f)[SAssignNew(Write, SEditableTextBox).Style(&Field()).Font(Get(17.f, B4)).HintText(FText::FromString(TEXT("Message ") + Name)).ClearKeyboardFocusOnCommit(false).MaximumLength(240).OnTextCommitted_Lambda([Send](const FText&, ETextCommit::Type How) { if (How == ETextCommit::OnEnter) { Send(); } })]]
			+ SHorizontalBox::Slot().AutoWidth().Padding(6.f, 0.f, 0.f, 0.f)[Button(TEXT("Send"), Send, true, 100.f, 48.f)]
		]
	]);
	FillTalk();
}

/** The lines themselves; made again whenever one is added, the box under them stays as it is. */
void SBSMenu::FillTalk()
{
	UBSFriends* Fr = UBSFriends::Get(Owner.Get());
	const FBSFriend* F = Fr ? Fr->Find(TalkTo) : nullptr;
	if (!F || !Lines_.IsValid()) { return; }
	const bool bFoot = LinesFor != TalkTo || Lines_->GetScrollOffsetOfEnd() - Lines_->GetScrollOffset() < 60.f;
	LinesFor = TalkTo;
	Lines_->ClearChildren();
	const int64 Zone = int64(FMath::RoundToDouble((FDateTime::Now() - FDateTime::UtcNow()).GetTotalMinutes())) * 60, Now = FDateTime::UtcNow().ToUnixTimestamp();
	int64 Was = 0;
	for (int32 I = 0; I < F->Talk.Num(); ++I)
	{
		const FBSLine& L = F->Talk[I];
		if (L.At - Was > 900)
		{
			const FDateTime D = FDateTime::FromUnixTimestamp(L.At + Zone), T = FDateTime::FromUnixTimestamp(Now + Zone);
			const FString Day = D.GetDate() == T.GetDate() ? FString() : D.ToString(TEXT("%d.%m.  "));
			Lines_->AddSlot().HAlign(HAlign_Center).Padding(0.f, 12.f, 0.f, 6.f)[Say(Day + D.ToString(TEXT("%H:%M")), Get(13.f, B4), BSHex(0x7d7a70))];
		}
		Was = L.At;
		W In = L.Lobby.IsEmpty() ? W(SNew(STextBlock).Text(FText::FromString(L.Text)).Font(Get(17.f, B4)).ColorAndOpacity(L.bMine ? BSHex(0x1a1813) : Ink).WrapTextAt(470.f))
			: W(SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, L.bMine ? 0.f : 14.f, 0.f)[Say(L.Text, Get(17.f, B5), L.bMine ? BSHex(0x1a1813) : Ink)]
				+ SHorizontalBox::Slot().AutoWidth()[!L.bMine && Now - L.At < 1800 ? Button(TEXT("Join"), [this, C = L.Lobby]() { JoinCode(C); }, true, 90.f, 36.f) : W(SNew(SSpacer))]);
		Lines_->AddSlot().HAlign(L.bMine ? HAlign_Right : HAlign_Left).Padding(0.f, 0.f, 10.f, 4.f)
		[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(L.bMine ? BSFade(Sand, L.bThere ? 1.f : 0.55f) : BSHex(0x24282c)).Padding(FMargin(14.f, 8.f))[In]];
		if (I == F->Talk.Num() - 1 && L.bMine && !L.bThere)
		{
			Lines_->AddSlot().HAlign(HAlign_Right).Padding(0.f, 0.f, 10.f, 4.f)[Say(F->bOn ? FString(TEXT("Sending")) : FString::Printf(TEXT("Arrives when you and %s are both playing"), *F->Name), Get(13.f, B4), BSHex(0x8d8a7e))];
		}
	}
	if (bFoot) { Lines_->ScrollToEnd(); }
}

void SBSMenu::AskDrop(const FString& Key, const FString& Name)
{
	bOver = true;
	OverT = 0.f;
	auto Off = [this, Key](bool bBlock) { if (UBSFriends* Q = UBSFriends::Get(Owner.Get())) { Q->Drop(Key, bBlock); } TalkTo.Empty(); Shut(); Go(Online); };
	Over->SetContent(SNew(SOverlay)
		+ SOverlay::Slot()[SNew(SBSPress).Base(BSHex(0x050607, 0.8f)).Hot(FLinearColor::Transparent).Do([this]() { Shut(); })[SNew(SSpacer)]]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBorder).BorderImage(White()).BorderBackgroundColor(BSHex(0x0e1012)).Padding(FMargin(36.f, 28.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[Say(FString::Printf(TEXT("Remove %s?"), *Name), Get(32.f, C6, 10), Bright)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 20.f)[Say(TEXT("Your messages with them go too. Blocked, they can't ask again."), Get(16.f, B4), Soft)]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Remove"), [Off]() { Off(false); }, true, 150.f, 50.f)]
					+ SHorizontalBox::Slot().AutoWidth().Padding(8.f, 0.f, 0.f, 0.f)[Button(TEXT("Remove and block"), [Off]() { Off(true); }, false, 210.f, 50.f)]
					+ SHorizontalBox::Slot().AutoWidth().Padding(8.f, 0.f, 0.f, 0.f)[Button(TEXT("Keep"), [this]() { Shut(); }, false, 120.f, 50.f)]
				]
			]
		]);
}

/** Someone wrote, is there, or asks: a line under the bar that opens the conversation. */
SBSMenu::W SBSMenu::News_()
{
	return SNew(SBox).WidthOverride(440.f).HeightOverride(66.f)
	.Visibility_Lambda([this]() { const UBSFriends* Q = UBSFriends::Get(Owner.Get()); return Q && Q->Toasts.Num() && Tab != Online && !bOver ? EVisibility::Visible : EVisibility::Collapsed; })
	[
		SNew(SBSPress).Base(BSHex(0x15181b, 0.97f)).Do([this]() { UBSFriends* Q = UBSFriends::Get(Owner.Get()); if (Q && Q->Toasts.Num()) { Click(TEXT("ui_switch")); const FString K = Q->Toasts.Last().Key; Q->Toasts.Reset(); const FBSFriend* F = Q->Find(K); Q->Open = F && F->State == FBSFriend::Friend ? K : FString(); Case.Empty(); Go(Online); } })
		.Front([this](FBSPen& P, float Heat)
		{
			UBSFriends* Q = UBSFriends::Get(Owner.Get());
			UBSAssets* X = UBSAssets::Get(Owner.Get());
			if (!Q || !X || !Q->Toasts.Num()) { return; }
			const UBSFriends::FToast& T = Q->Toasts.Last();
			const FBSFriend* F = Q->Find(T.Key);
			P.Box(0.f, 0.f, 3.f, P.S.Y, Sand);
			if (F) { P.Pic(X->Face(F->Pic, F->Photo, F->Name), 13.f, 10.f, 46.f, 46.f); }
			P.Say(T.Head, 72.f, 9.f, Get(20.f, C6, 20), Bright);
			P.Say(T.Body.Len() > 46 ? T.Body.Left(44) + TEXT("...") : T.Body, 72.f, 36.f, Get(15.f, B4), Ink);
			P.Frame(0.f, 0.f, P.S.X, P.S.Y, 1.f, BSHex(0xe3dfd3, 0.14f + 0.3f * Heat));
		})[SNew(SSpacer)]
	];
}

// ---------------------------------------------------------------- writing in the middle of a match

namespace
{
	/** One line at the lower left: Enter sends, Tab goes to the next friend, Escape closes. */
	class SBSQuick : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SBSQuick) {}
			SLATE_ARGUMENT(TWeakObjectPtr<ABSPlayerController>, Owner)
			SLATE_ARGUMENT(TFunction<void()>, Close)
		SLATE_END_ARGS()
		void Construct(const FArguments& A)
		{
			Owner = A._Owner; Close = A._Close;
			UBSFriends* Fr = UBSFriends::Get(Owner.Get());
			const FBSFriend* F = Fr ? Fr->Find(Fr->LastFrom) : nullptr;
			if (F && F->State == FBSFriend::Friend) { To = F->Code; } else { Turn(); }
			ChildSlot.HAlign(HAlign_Left).VAlign(VAlign_Bottom)
			[
				SNew(SDPIScaler).DPIScale_Lambda([]() { FVector2D V(1920.f, 1080.f); if (GEngine && GEngine->GameViewport) { GEngine->GameViewport->GetViewportSize(V); } const float Own = GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(FIntPoint(int32(V.X), int32(V.Y))); return float(FMath::Clamp(V.Y / 1080.0, 0.4, 3.0)) / FMath::Max(Own, 0.05f); })
				[
					SNew(SBox).Padding(FMargin(26.f, 0.f, 0.f, 150.f))
					[
						SNew(SBox).WidthOverride(520.f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(5.f * 24.f)[SNew(SBSDraw).Do([this](FBSPen& P)
							{
								UBSFriends* Q = UBSFriends::Get(Owner.Get());
								const FBSFriend* H = Q ? Q->Find(To) : nullptr;
								if (!H) { return; }
								const int32 From = FMath::Max(0, H->Talk.Num() - 5);
								for (int32 I = From; I < H->Talk.Num(); ++I)
								{
									const FBSLine& L = H->Talk[I];
									const float Y = P.S.Y - (H->Talk.Num() - I) * 24.f;
									const FString Who = L.bMine ? FString(TEXT("You")) : H->Name;
									P.Box(0.f, Y, P.S.X, 23.f, BSHex(0x08090a, 0.55f));
									P.Next();
									P.Say(Who, 10.f, Y + 1.f, Get(16.f, C6, 20), L.bMine ? Soft : SandHot);
									const float X = 20.f + P.Wide(Who, Get(16.f, C6, 20));
									P.Say(L.Text.Len() > 58 ? L.Text.Left(56) + TEXT("...") : L.Text, X, Y + 2.f, Get(14.f, B4), Ink);
								}
							})]]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)
							[
								SNew(SHorizontalBox)
								+ SHorizontalBox::Slot().AutoWidth()[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Sand).VAlign(VAlign_Center).Padding(FMargin(13.f, 0.f))[SNew(STextBlock).Font(Get(18.f, C6, 20)).ColorAndOpacity(Night).Text_Lambda([this]() { UBSFriends* Q = UBSFriends::Get(Owner.Get()); const FBSFriend* H = Q ? Q->Find(To) : nullptr; return FText::FromString(H ? H->Name : FString(TEXT("No friends yet"))); })]]
								+ SHorizontalBox::Slot().FillWidth(1.f)
								[
									SNew(SBox).HeightOverride(42.f)
									[
										SAssignNew(Text, SEditableTextBox).Style(&Field()).Font(Get(16.f, B4)).MaximumLength(240)
										.OnTextCommitted_Lambda([this](const FText& T, ETextCommit::Type How) { if (How == ETextCommit::OnEnter) { if (UBSFriends* Q = UBSFriends::Get(Owner.Get())) { Q->Say(To, T.ToString()); } Close(); } })
										.OnKeyDownHandler_Lambda([this](const FGeometry&, const FKeyEvent& E) { if (E.GetKey() == EKeys::Escape) { Close(); return FReply::Handled(); } if (E.GetKey() == EKeys::Tab) { Turn(); return FReply::Handled(); } return FReply::Unhandled(); })
									]
								]
							]
						]
					]
				]
			];
		}
		TSharedPtr<SEditableTextBox> Text;
	private:
		/** The next friend, those who are there first. */
		void Turn()
		{
			UBSFriends* Fr = UBSFriends::Get(Owner.Get());
			TArray<FString> L;
			for (int32 K = 0; Fr && K < 2; ++K) { for (const FBSFriend& F : Fr->List) { if (F.State == FBSFriend::Friend && F.bOn == (K == 0)) { L.Add(F.Code); } } }
			if (L.Num()) { To = L[(L.Find(To) + 1) % L.Num()]; }
			if (Fr) { Fr->Read(To); }
		}
		TWeakObjectPtr<ABSPlayerController> Owner;
		TFunction<void()> Close;
		FString To;
	};
}

namespace
{
	/** The same for the match: to the side he is on, or with Tab to everybody. */
	class SBSCall : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SBSCall) {}
			SLATE_ARGUMENT(TWeakObjectPtr<ABSPlayerController>, Owner)
			SLATE_ARGUMENT(TFunction<void()>, Close)
		SLATE_END_ARGS()
		void Construct(const FArguments& A)
		{
			Owner = A._Owner; Close = A._Close;
			const ABSGameState* Gs = Owner.IsValid() ? Owner->GetWorld()->GetGameState<ABSGameState>() : nullptr;
			bAll = bOnlyAll = Gs && Gs->Mode == EBSMode::Free;
			bNote = Owner.IsValid() && Owner->CanRate();
			ChildSlot.HAlign(HAlign_Left).VAlign(VAlign_Bottom)
			[
				SNew(SDPIScaler).DPIScale_Lambda([]() { FVector2D V(1920.f, 1080.f); if (GEngine && GEngine->GameViewport) { GEngine->GameViewport->GetViewportSize(V); } return float(V.Y / 1080.0) / FMath::Max(0.01f, GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(FIntPoint(int32(V.X), int32(V.Y)))); })
				[
					SNew(SBox).Padding(FMargin(26.f, 0.f, 0.f, 330.f))
					[
						SNew(SBox).WidthOverride(520.f)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth()[SNew(SBorder).BorderImage(White()).BorderBackgroundColor_Lambda([this]() { return FSlateColor(bAll ? Ink : Sand); }).VAlign(VAlign_Center).Padding(FMargin(13.f, 0.f))[SNew(STextBlock).Font(Get(18.f, C6, 20)).ColorAndOpacity(Night).Text_Lambda([this]() { return FText::FromString(bNote ? (Owner.IsValid() && Owner->MyAbout < 6 ? UBSReports::Abouts[Owner->MyAbout] : TEXT("Feedback")) : bAll ? TEXT("All") : TEXT("Team")); })]]
							+ SHorizontalBox::Slot().FillWidth(1.f)
							[
								SNew(SBox).HeightOverride(42.f)
								[
									SAssignNew(Text, SEditableTextBox).Style(&Field()).Font(Get(16.f, B4)).MaximumLength(bNote ? 500 : 120)
									.OnTextCommitted_Lambda([this](const FText& T, ETextCommit::Type How) { if (How == ETextCommit::OnEnter) { if (Owner.IsValid() && !T.IsEmpty()) { if (bNote) { Owner->bNoted = true; Owner->ServerRate(uint8(Owner->MyStars), Owner->MyAbout, T.ToString().Left(500)); } else { Owner->ServerSay(T.ToString().Left(120), bAll); } } Close(); } })
									.OnKeyDownHandler_Lambda([this](const FGeometry&, const FKeyEvent& E) { if (E.GetKey() == EKeys::Escape) { Close(); return FReply::Handled(); } if (E.GetKey() == EKeys::Tab) { bAll = bOnlyAll || !bAll; return FReply::Handled(); } return FReply::Unhandled(); })
								]
							]
						]
					]
				]
			];
		}
		TSharedPtr<SEditableTextBox> Text;
	private:
		TWeakObjectPtr<ABSPlayerController> Owner;
		TFunction<void()> Close;
		bool bAll = false, bOnlyAll = false, bNote = false;
	};
}

TSharedRef<SWidget> BSQuickTalk(ABSPlayerController* Pc, TFunction<void()> Close, TSharedPtr<SWidget>& Focus, bool bTeam)
{
	if (bTeam)
	{
		const TSharedRef<SBSCall> C = SNew(SBSCall).Owner(TWeakObjectPtr<ABSPlayerController>(Pc)).Close(Close);
		Focus = C->Text;
		return C;
	}
	const TSharedRef<SBSQuick> Q = SNew(SBSQuick).Owner(TWeakObjectPtr<ABSPlayerController>(Pc)).Close(Close);
	Focus = Q->Text;
	return Q;
}

// ---------------------------------------------------------------- loadout

SBSMenu::W SBSMenu::PageLoadout()
{
	UBSProfile* P = UBSProfile::Get(Owner.Get());
	const ABSPlayerController* Pc = Owner.Get();
	if (!P || !Pc)
	{
		return SNew(SSpacer);
	}
	const FLinearColor None = BSHex(0x6d6b62);
	auto Tint = [P, None](const FString& Id) { const FBSSkin* S = Id.IsEmpty() ? nullptr : UBSProfile::Find(Id); return S ? UBSProfile::RarityColour(S->Rarity) : None; };
	auto Plain = [](const FString& Id) { FString A, B; return Id.Split(TEXT("#"), &A, &B) ? A : Id; };
	auto Pick = [this](int32 I)
	{
		Slot = UBSProfile::WeaponKey(I);
		Place = -1;
		if (Owner.IsValid() && BSGuns::List[I].Slot == 3)
		{
			Owner->Knives[KnifeSide] = I;
			Owner->SaveMouse();
			Owner->SendWorn();
		}
		else if (Owner.IsValid() && BSGuns::List[I].Slot != 2)
		{
			Owner->Choose(I);
			Owner->SendWorn();
		}
		Go(Loadout);
	};

	TArray<W> Knives, Guns;
	for (int32 I = 0; I < BSGuns::HE; ++I)
	{
		const FString Key = UBSProfile::WeaponKey(I), Worn = P->Worn(Key);
		const bool bGun = BSGuns::List[I].Slot == 1, bKnife = BSGuns::List[I].Slot == 3;
		if (!bGun && !bKnife && BSGuns::List[I].Slot != 2)
		{
			continue;
		}
		const bool bAlt = I == BSGuns::G3 || I == BSGuns::G36 || I == BSGuns::R700, bCarry = BSGuns::List[I].Slot == 2 || Pc->Rifle == I || (bKnife && Pc->Knives[KnifeSide] == I);
		FItem T;
		T.Pic = I == BSGuns::G3 ? TEXT("ak_g3") : I == BSGuns::G36 ? TEXT("m4_36") : I == BSGuns::R700 ? TEXT("awp_r7") : Worn.IsEmpty() ? TEXT("def_") + Key : Plain(Worn);
		T.Kicker = bKnife ? TEXT("Knife") : BSGuns::List[I].Slot == 2 ? TEXT("Pistol") : Key == TEXT("awp") ? TEXT("Sniper rifle") : TEXT("Rifle");
		T.Name = BSGuns::List[I].Name;
		T.bOn = bCarry;
		T.Badge = bKnife ? (Pc->Knives[0] == I ? (Pc->Knives[1] == I ? TEXT("CT + T") : TEXT("T")) : Pc->Knives[1] == I ? TEXT("CT") : TEXT("")) : bCarry && bGun ? TEXT("Carried") : TEXT("");
		T.Tint = Tint(Worn);
		T.High = 78.f;
		if (bAlt && Worn.IsEmpty()) { T.Tint = None; }
		(bKnife ? Knives : Guns).Add(Item(T, [Pick, I]() { Pick(I); }));
	}

	auto Side_ = [this](int32 I) -> TSharedRef<SWidget>
	{
		return SNew(SBox).HeightOverride(30.f).WidthOverride(54.f)
		[
			SNew(SBSPress).Base(BSHex(0x0a0b0c, 0.6f)).HAlign(HAlign_Center).VAlign(VAlign_Center).Lit(BSFade(Sand, 0.2f)).On_Lambda([this, I]() { return KnifeSide == I; }).Do([this, I]() { Click(); KnifeSide = I; if (Owner.IsValid() && Slot != TEXT("ak")) { Slot = UBSProfile::WeaponKey(Owner->Knives[I]); } Go(Loadout); })
			.Front([this, I](FBSPen& Q, float) { if (KnifeSide == I) { Q.Frame(0.f, 0.f, Q.S.X, Q.S.Y, 1.f, BSFade(Sand, 0.7f)); } })
			[Say(I ? TEXT("CT") : TEXT("T"), Get(16.f, C6, 40), KnifeSide == I ? Bright : Soft)]
		];
	};
	TSharedRef<SHorizontalBox> Chips = SNew(SHorizontalBox);
	for (const FSlotRow& R : Slots)
	{
		const FString Key = R.Key;
		if (Key == TEXT("m9") || Key == TEXT("butterfly") || Key == TEXT("flip") || Key == TEXT("stiletto") || Key == TEXT("bowie") || Key == TEXT("kestrel") || Key == TEXT("karambit"))
		{
			// one chip for the knife in hand
			if (UBSProfile::WeaponKey(Pc->Knives[KnifeSide]) != Key) { continue; }
		}
		Chips->AddSlot().AutoWidth().Padding(0.f, 0.f, 6.f, 0.f)
		[
			SNew(SBox).HeightOverride(34.f)
			[
				SNew(SBSPress).Base(BSHex(0x0a0b0c, 0.6f)).VAlign(VAlign_Center).Pad(FMargin(14.f, 0.f)).Lit(BSFade(Sand, 0.2f)).On_Lambda([this, Key]() { return Slot == Key; }).Do([this, Key]() { Click(); Slot = Key; Place = -1; Go(Loadout); })
				.Front([this, Key](FBSPen& Q, float) { if (Slot == Key) { Q.Frame(0.f, 0.f, Q.S.X, Q.S.Y, 1.f, BSFade(Sand, 0.7f)); } })
				[Say(R.Name, Get(16.f, C6, 20), Slot == Key ? Bright : Soft)]
			]
		];
	}

	// the finishes owned for the chosen weapon
	const FString Worn = P->Worn(Slot);
	const bool bSticks = Slot == TEXT("ak") || Slot == TEXT("m4") || Slot == TEXT("awp") || Slot == TEXT("deagle");
	if (!bSticks) { Place = -1; }
	TArray<W> Mine, Sheet;
	if (Place >= 0)
	{
		const FString On = P->StuckAt(Slot, Place);
		TArray<FString> L = UBSProfile::Order().FilterByPredicate([P](const FString& Id) { return UBSProfile::Find(Id)->Weapon == TEXT("sticker") && P->CountOf(Id) > 0; });
		L.StableSort([](const FString& A, const FString& B) { return UBSProfile::RarityRank(UBSProfile::Find(A)->Rarity) > UBSProfile::RarityRank(UBSProfile::Find(B)->Rarity); });
		for (const FString& Id : L)
		{
			const FBSSkin* S = UBSProfile::Find(Id);
			const int32 N = P->Loose(Id);
			FItem T;
			T.Pic = Id; T.Kicker = UBSProfile::RarityName(S->Rarity); T.Name = S->Name; T.Tint = UBSProfile::RarityColour(S->Rarity); T.High = 104.f; T.bOn = On == Id; T.Badge = T.bOn ? TEXT("Here") : TEXT(""); T.Dim = N || T.bOn ? 1.f : 0.4f; T.Note = N > 1 && N < 99 ? FString::Printf(TEXT("x%d"), N) : FString();
			Sheet.Add(Item(T, [this, Id]()
			{
				UBSProfile* Q = UBSProfile::Get(Owner.Get());
				if (!Q) { return; }
				// pressed again it comes off
				if (Q->StuckAt(Slot, Place) == Id) { Q->StickOff(Slot, Place); } else if (Q->StickOn(Slot, Place, Id)) { Click(TEXT("ui_switch")); }
				Owner->SendWorn();
				Go(Loadout);
			}));
		}
	}
	{
		FItem T;
		T.Pic = TEXT("def_") + Slot; T.Kicker = Title(Slot); T.Name = TEXT("Default"); T.bOn = Worn.IsEmpty(); T.Badge = T.bOn ? TEXT("Using") : TEXT(""); T.Tint = None; T.High = 92.f;
		Mine.Add(Item(T, [this]() { if (UBSProfile* Q = UBSProfile::Get(Owner.Get())) { Q->Unequip(Slot); Owner->SendWorn(); Go(Loadout); } }));
	}
	TArray<FBSOwned> Have = P->Items.FilterByPredicate([this](const FBSOwned& O) { const FBSSkin* S = UBSProfile::Find(O.Skin); return S && S->Weapon == Slot; });
	Have.StableSort([](const FBSOwned& A, const FBSOwned& B) { return UBSProfile::RarityRank(UBSProfile::Find(A.Skin)->Rarity) > UBSProfile::RarityRank(UBSProfile::Find(B.Skin)->Rarity); });
	TSet<FString> Seen;
	for (const FBSOwned& O : Have)
	{
		// numbered ones lie on one pile, with the one he wears on top; a rare number stands by itself
		const FString Kin = UBSProfile::Kin(O.Skin);
		if (Seen.Contains(Kin) || (O.Skin != Worn && Have.ContainsByPredicate([&](const FBSOwned& Q) { return Q.Skin == Worn && UBSProfile::Kin(Q.Skin) == Kin; }))) { continue; }
		Seen.Add(Kin);
		const FBSSkin* S = UBSProfile::Find(O.Skin);
		FString Base, Number;
		O.Skin.Split(TEXT("#"), &Base, &Number);
		const int32 N = Have.FilterByPredicate([&Kin](const FBSOwned& Q) { return UBSProfile::Kin(Q.Skin) == Kin; }).Num();
		const FString Id = O.Skin;
		FItem T;
		T.Pic = UBSProfile::PicOf(Id); T.Kicker = Title(Slot); T.Name = UBSProfile::NameOf(Id); T.bOn = Worn == Id; T.Badge = T.bOn ? TEXT("Using") : TEXT(""); T.Note = (N > 1 ? FString::Printf(TEXT("x%d"), N) : FString()) + (Number.IsEmpty() ? FString() : (N > 1 ? TEXT("  #") : TEXT("#")) + Number); T.Tint = UBSProfile::RarityColour(S->Rarity); T.High = 92.f;
		Mine.Add(Item(T, [this, Id]()
		{
			if (UBSProfile* Q = UBSProfile::Get(Owner.Get()))
			{
				// pressed again it comes off
				if (Q->Worn(Slot) == Id) { Q->Unequip(Slot); } else { Q->Equip(Id); }
				Owner->SendWorn();
				Go(Loadout);
			}
		}));
	}

	// the live one, on the right
	int32 Shown = -1;
	for (int32 I = 0; I < BSGuns::HE; ++I)
	{
		if (UBSProfile::WeaponKey(I) == Slot && (Shown < 0 || Pc->Rifle == I))
		{
			Shown = I;
		}
	}
	const FBSSkin* Fin = Worn.IsEmpty() ? nullptr : UBSProfile::Find(Worn);
	ABSShow* Studio = ABSShow::Get(Owner.Get());
	const bool bLive = Studio && Shown >= 0 && Slot != TEXT("glove");
	if (bLive)
	{
		TArray<FString> Four;
		for (int32 I = 0; I < 4; ++I) { Four.Add(P->StuckAt(Slot, I)); }
		Studio->Put(Shown, Worn, Four);
		Studio->Light(Tint(Worn));
	}
	const FSlateBrush* Flat = Picture(Worn.IsEmpty() ? FString(TEXT("def_glove")) : Plain(Worn));
	const FSlateBrush* Glow = Picture(TEXT("glow"));
	TSharedRef<SHorizontalBox> Keys = SNew(SHorizontalBox);
	if (bLive)
	{
		Keys->AddSlot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)[Button(TEXT("Look closer"), [this, Shown, Worn]() { Inspect(Worn, Shown); }, false, 150.f, 44.f)];
	}
	const TArray<FString> Same = P->Spares(Slot).FilterByPredicate([P, &Worn](const FString& U) { const FBSOwned* O = P->Items.FindByPredicate([&U](const FBSOwned& Q) { return Q.Uid == U; }); return O && UBSProfile::Kin(O->Skin) == UBSProfile::Kin(Worn); });
	const FString Spare = Same.Num() ? Same[0] : FString();
	if (!Spare.IsEmpty())
	{
		Keys->AddSlot().AutoWidth()[Button(FString::Printf(TEXT("Sell a spare ~%d"), UBSProfile::SellPrice(Worn)), [this, Spare]() { if (UBSProfile* Q = UBSProfile::Get(Owner.Get())) { Q->Sell(Spare); Go(Loadout); } }, false, 190.f, 44.f)];
	}
	W View = bLive ? StaticCastSharedRef<SWidget>(SNew(SShow).Owner(Owner)) : StaticCastSharedRef<SWidget>(SNew(SBSDraw).Do([Flat, Glow, C = Tint(Worn)](FBSPen& Q) { Q.Box(0.f, 0.f, Q.S.X, Q.S.Y, BSHex(0x0e0f10)); Q.Pic(Glow, 0.f, 0.f, Q.S.X, Q.S.Y, BSFade(C, 0.35f)); Q.Next(); Q.Fit(Flat, 30.f, 30.f, Q.S.X - 60.f, Q.S.Y - 60.f); }));
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Head(TEXT("Loadout"), SpareKey())]
			+ SVerticalBox::Slot().FillHeight(1.f)
			[
				SNew(SBSRoll).Key(FString::FromInt(Loadout))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[Small(TEXT("Guns"))]
					+ SVerticalBox::Slot().AutoHeight()[Grid(Guns, 7, 8.f)]
					+ SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Small(TEXT("Knife for"))] + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.f, 8.f, 6.f, 0.f)[Side_(1)] + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 8.f, 0.f, 0.f)[Side_(0)]]
					+ SVerticalBox::Slot().AutoHeight()[Grid(Knives, 7, 8.f)]
					+ SVerticalBox::Slot().AutoHeight()[Small(Place >= 0 ? TEXT("Stickers") : TEXT("Finishes"))]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)[Chips]
					+ SVerticalBox::Slot().AutoHeight()[Place < 0 ? Grid(Mine, 5, 10.f) : Sheet.Num() ? Grid(Sheet, 6, 10.f) : StaticCastSharedRef<SWidget>(SNew(SBox).HAlign(HAlign_Left)[Button(TEXT("Get a sticker pack"), [this]() { Case = TEXT("stickers1"); Go(Store); }, true, 240.f, 48.f)])]
				]
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(18.f, 0.f, 0.f, 0.f)
		[
			SNew(SBox).WidthOverride(600.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(500.f)[View]]
				+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(3.f)[SNew(SImage).Image(White()).ColorAndOpacity(Tint(Worn))]]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBorder).BorderImage(White()).BorderBackgroundColor(BSHex(0x111315, 0.92f)).Padding(FMargin(24.f, 18.f, 24.f, 22.f))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[Say((Shown >= 0 ? FString(BSGuns::List[Shown].Name) : Title(Slot)).ToUpper(), Get(14.f, C5, 80), BSHex(0x918e82))]
						+ SVerticalBox::Slot().AutoHeight()[Say(Fin ? UBSProfile::NameOf(Worn) : FString(TEXT("Default")), Get(36.f, C6, 10), Bright)]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)[Say(Fin ? UBSProfile::RarityName(Fin->Rarity) : TEXT("As issued"), Get(16.f, B5), Fin ? Tint(Worn) : Dim)]
						+ SVerticalBox::Slot().AutoHeight()[bSticks ? Places() : SNullWidget::NullWidget]
						+ SVerticalBox::Slot().AutoHeight()[Keys]
					]
				]
			]
		];
}

/** Sells everything he has twice, over all guns and knives. The first press asks, the second does it. */
SBSMenu::W SBSMenu::SpareKey()
{
	const UBSProfile* P = UBSProfile::Get(Owner.Get());
	const TArray<FString> L = P ? P->Spares() : TArray<FString>();
	if (!L.Num()) { return SNew(SSpacer); }
	UBSProfile* Q = UBSProfile::Get(Owner.Get());
	const int32 Sum = Q->SellAll(L, false);
	return Button(bSure ? FString::Printf(TEXT("Sure? %d items for ~%d"), L.Num(), Sum) : FString::Printf(TEXT("Sell %d duplicates ~%d"), L.Num(), Sum), [this, L]()
	{
		if (!bSure) { bSure = true; Go(Loadout); return; }
		bSure = false;
		if (UBSProfile* X = UBSProfile::Get(Owner.Get())) { X->SellAll(L, true); }
		Click(TEXT("ui_equip"));
		Go(Loadout);
	}, false, 290.f, 46.f);
}

SBSMenu::W SBSMenu::Places()
{
	const UBSProfile* P = UBSProfile::Get(Owner.Get());
	TArray<W> L;
	for (int32 I = 0; P && I < 4; ++I)
	{
		const FString Id = P->StuckAt(Slot, I);
		const FSlateBrush* B = Id.IsEmpty() ? nullptr : Picture(Id);
		L.Add(SNew(SBox).HeightOverride(96.f)
		[
			SNew(SBSPress).Base(BSHex(0x0a0b0c, 0.8f)).Hot(BSHex(0xffffff, 0.05f)).Do([this, I]() { Click(); Place = Place == I ? -1 : I; Go(Loadout); })
			.Front([this, I, B](FBSPen& Q, float Heat)
			{
				const bool bOn = Place == I;
				if (B) { Q.Fit(B, 6.f, 6.f, Q.S.X - 12.f, Q.S.Y - 12.f); }
				else
				{
					const FLinearColor C = BSMix(BSHex(0x6d6b62), SandHot, bOn ? 1.f : Heat);
					Q.Box(Q.S.X * 0.5f - 10.f, Q.S.Y * 0.5f - 1.f, 20.f, 2.f, C); Q.Box(Q.S.X * 0.5f - 1.f, Q.S.Y * 0.5f - 10.f, 2.f, 20.f, C);
				}
				Q.Next();
				Q.Frame(0.f, 0.f, Q.S.X, Q.S.Y, bOn ? 2.f : 1.f, bOn ? Sand : BSHex(0xe3dfd3, 0.12f + 0.3f * Heat));
			})[SNew(SSpacer)]
		]);
	}
	return SNew(SBox).Padding(FMargin(0.f, 0.f, 0.f, 14.f))[Grid(L, 4, 8.f)];
}

// ---------------------------------------------------------------- store

SBSMenu::W SBSMenu::PageStore()
{
	UBSProfile* P = UBSProfile::Get(Owner.Get());
	if (!P)
	{
		return SNew(SSpacer);
	}
	const FSlateBrush* Glow = Picture(TEXT("glow"));
	auto Of = [](const FString& Id) { return UBSProfile::Cases().FindByPredicate([&Id](const FBSCase& C) { return C.Id == Id; }); };
	const FBSCase* Open = Of(Case);
	if (!Open)
	{
		int32 All = 0, Got = 0;
		TSharedRef<SVerticalBox> Wall = SNew(SVerticalBox);
		for (int32 R = 0; R < Shelves().Num(); ++R)
		{
			TArray<W> Row;
			for (const TCHAR* Key : Shelves()[R].Cases)
			{
				const FString Id = Key;
				const FBSCase* C = Of(Id);
				const TArray<FString> L = Inside(Id);
				if (!C || !L.Num())
				{
					continue;
				}
				const int32 N = OwnedOf(L);
				All += L.Num();
				Got += N;
				const bool bBig = R == 0;
				const FLinearColor C1 = C->Colour, C2 = Under(Id);
				// the best of it, one for each weapon where that is possible
				TArray<const FSlateBrush*> Fan;
				TSet<FString> Used;
				for (const FString& S : L)
				{
					const FString& Gun = UBSProfile::Skins()[S].Weapon;
					if (Fan.Num() < (bBig ? 3 : 2) && UBSProfile::Skins()[S].Rarity != TEXT("gold") && !Used.Contains(Gun)) { Used.Add(Gun); Fan.Add(Picture(S)); }
				}
				for (int32 I = 0; I < L.Num() && Fan.Num() < (bBig ? 3 : 2); ++I) { Fan.AddUnique(Picture(L[I])); }
				const FSlateBrush* Box = Picture(TEXT("case_") + Id);
				Row.Add(SNew(SBox).HeightOverride(bBig ? 300.f : 214.f)
				[
					SNew(SBSPress).Base(BSHex(0x0e1012)).Hot(BSHex(0xffffff, 0.035f)).Pad(FMargin(18.f, 14.f, 18.f, 14.f)).Do([this, Id]() { Click(); Case = Id; Go(Store); })
					.Back([=](FBSPen& Q, float Heat)
					{
						Q.Ramp(0.f, 0.f, Q.S.X, Q.S.Y, BSMix(BSHex(0x111315), C2, 0.26f), BSHex(0x0e1012), false);
						Q.Next();
						Q.Pic(Glow, Q.S.X * 0.3f, -Q.S.Y * 0.75f, Q.S.X * 1.1f, Q.S.Y * 1.7f, BSFade(C1, 0.34f + 0.16f * Heat));
						Q.Next();
						const float H = Q.S.Y * (bBig ? 0.2f : 0.235f);
						for (int32 I = 0; I < Fan.Num(); ++I) { Q.Fit(Fan[I], 14.f, Q.S.Y - 34.f - H * (Fan.Num() - I), Q.S.X * 0.42f, H); }
						Q.Next();
						const float W = Q.S.X * (bBig ? 0.74f : 0.66f);
						Q.Fit(Box, Q.S.X * (bBig ? 0.36f : 0.41f), Q.S.Y - 26.f - W * 0.5f - 7.f * Heat, W, W * 0.5f);
					})
					.Front([C1](FBSPen& Q, float Heat) { Q.Frame(0.f, 0.f, Q.S.X, Q.S.Y, 1.f, BSFade(C1, 0.5f * Heat)); })
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[Say(Box_(*C), Get(bBig ? 34.f : 26.f, C6, 10), Bright)]
						+ SVerticalBox::Slot().FillHeight(1.f)[Say(FString::Printf(TEXT("%d of %d owned"), N, L.Num()), Get(14.f, B4), BSHex(0xc0bcaf))]
						+ SVerticalBox::Slot().AutoHeight()[Ticks(Id)]
					]
				]);
			}
			Wall->AddSlot().AutoHeight()[Small(Shelves()[R].Name)];
			Wall->AddSlot().AutoHeight()[Grid(Row, 3, 12.f)];
		}
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Head(TEXT("Store"), SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom)[Say(FString::FromInt(Got), Get(40.f, C6), Ink)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(9.f, 0.f, 0.f, 8.f)[Say(FString::Printf(TEXT("of %d owned"), All), Get(14.f, B4), BSHex(0xa9a69b))])]
			+ SVerticalBox::Slot().FillHeight(1.f)[SNew(SBSRoll).Key(FString::FromInt(Store))[Wall]];
	}

	const TArray<FString> L = Inside(Case);
	TSharedRef<SVerticalBox> Body = SNew(SVerticalBox);
	const FLinearColor C1 = Open->Colour, C2 = Under(Case);
	const FSlateBrush* Box = Picture(TEXT("case_") + Case);
	Body->AddSlot().AutoHeight()
	[
		SNew(SBox).HeightOverride(236.f)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SBSDraw).Do([=](FBSPen& Q)
			{
				Q.Ramp(0.f, 0.f, Q.S.X, Q.S.Y, BSMix(BSHex(0x111315), C2, 0.3f), BSHex(0x0e1012), true);
				Q.Next();
				Q.Pic(Glow, -140.f, -Q.S.Y * 0.8f, 960.f, Q.S.Y * 2.4f, BSFade(C1, 0.34f));
				Q.Next();
				Q.Fit(Box, 40.f, 8.f, 440.f, 220.f);
			})]
			+ SOverlay::Slot().Padding(530.f, 0.f, 40.f, 0.f).VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[Say(Box_(*Open), Get(48.f, C6, 10), Bright)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)[Say(Blurb(Case).IsEmpty() ? FString::Printf(TEXT("%d of %d owned"), OwnedOf(L), L.Num()) : Blurb(Case) + FString::Printf(TEXT("  %d of %d owned."), OwnedOf(L), L.Num()), Get(16.f, B4), BSHex(0xc7c3b6))]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 18.f)[SNew(SBox).WidthOverride(480.f).HAlign(HAlign_Left)[SNew(SBox).WidthOverride(480.f)[Ticks(Case)]]]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[SNew(SBox).IsEnabled(P->Coins >= UBSProfile::Price(Case))[Button(FString::Printf(TEXT("Open for ~%d"), UBSProfile::Price(Case)), [this]() { OpenCase(); }, true, 200.f, 50.f)]]
			]
		]
	];
	for (int32 Rank = 4; Rank >= 0; --Rank)
	{
		TArray<W> Row;
		FString Name;
		FLinearColor Col;
		for (const FString& Id : L)
		{
			const FBSSkin& S = UBSProfile::Skins()[Id];
			if (UBSProfile::RarityRank(S.Rarity) != Rank)
			{
				continue;
			}
			Name = UBSProfile::RarityName(S.Rarity);
			Col = UBSProfile::RarityColour(S.Rarity);
			if (!S.Fam.IsEmpty())
			{
				// on any knife: its card shows how many of the kinds he has, and opens into all of them
				const TArray<FString> All = Kinds(Id);
				const int32 Got = All.FilterByPredicate([P](const FString& K) { return P->CountOf(K) > 0; }).Num();
				if (Fam != Id)
				{
					FItem F;
					F.Pic = Id; F.Kicker = TEXT("Any knife"); F.Name = S.Name; F.Tint = Col; F.Dim = Got ? 1.f : 0.72f; F.High = 112.f; F.Note = Got ? FString::Printf(TEXT("%d of %d"), Got, All.Num()) : FString();
					Row.Add(Item(F, [this, Id]() { Click(); Fam = Id; Go(Store); }));
					continue;
				}
				for (const FString& K : All)
				{
					const int32 N = P->CountOf(K);
					FItem F;
					F.Pic = K; F.Kicker = Title(UBSProfile::Skins()[K].Weapon); F.Name = S.Name; F.Tint = Col; F.Dim = N ? 1.f : 0.72f; F.High = 112.f; F.bOn = true; F.Note = N > 1 ? FString::Printf(TEXT("Owned x%d"), N) : N ? TEXT("Owned") : TEXT("");
					Row.Add(Item(F, [this, K]() { Inspect(K); }));
				}
				continue;
			}
			const int32 N = P->CountOf(Id);
			FItem T;
			T.Pic = Id; T.Kicker = Title(S.Weapon); T.Name = S.Name; T.Tint = Col; T.Dim = N ? 1.f : 0.72f; T.High = 112.f; T.Note = N > 1 ? FString::Printf(TEXT("Owned x%d"), N) : N ? TEXT("Owned") : TEXT("");
			Row.Add(Item(T, [this, Id]() { Inspect(Id); }));
		}
		if (Row.Num())
		{
			Body->AddSlot().AutoHeight().Padding(0.f, 22.f, 0.f, 9.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 2.f, 10.f, 2.f)[SNew(SBox).WidthOverride(3.f)[SNew(SImage).Image(White()).ColorAndOpacity(Col)]]
				+ SHorizontalBox::Slot().AutoWidth()[Say(Name, Get(19.f, C6, 10), Ink)]
			];
			Body->AddSlot().AutoHeight()[Grid(Row, 6, 10.f)];
		}
	}
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 0.f, 0.f, 8.f)[SNew(SBox).HeightOverride(34.f)[SNew(SBSPress).Hot(FLinearColor::Transparent).VAlign(VAlign_Center).Do([this]() { Click(); Case.Empty(); Go(Store); })[Say(TEXT("\u2039  Store"), Get(18.f, B5), Soft)]]]
		+ SVerticalBox::Slot().FillHeight(1.f)[SNew(SBSRoll).Key(FString::FromInt(Store) + Case)[Body]];
}

void SBSMenu::Test(const FString& What)
{
	FString Kind, Id;
	if (!What.Split(TEXT(":"), &Kind, &Id))
	{
		Kind = What;
	}
	Shut();
	Case.Empty();
	if (Kind == TEXT("update")) { Go(Play); if (UBSUpdate* U = UBSUpdate::Get(Owner.Get())) { U->Pretend(Id == TEXT("1") ? UBSUpdate::EState::Ready : UBSUpdate::EState::Fetching, 0.42f); } }
	else if (Kind == TEXT("page")) { Go(FCString::Atoi(*Id)); }
	else if (Kind == TEXT("set")) { Sub = FCString::Atoi(*Id); Go(Settings); }
	else if (Kind == TEXT("maps")) { Go(Play); bMaps = true; }
	else if (Kind == TEXT("ranked")) { if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->PlayMode = UBSAssets::Ranked; } Go(Play); bMaps = true; }
	else if (Kind == TEXT("campaign")) { if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->PlayMode = UBSAssets::Campaign; X->Mission = 7; X->MapId = BSCamp::Mission(7).Map; Owner->ShowMap(); } Go(Play); bMaps = false; }
	else if (Kind == TEXT("rivals")) { if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->PlayMode = UBSAssets::Rivals; } Go(Play); bMaps = false; }
	else if (Kind == TEXT("slot")) { Slot = Id; Go(Loadout); }
	else if (Kind == TEXT("place")) { Slot = Id; Place = 1; Go(Loadout); }
	else if (Kind == TEXT("faces")) { Go(Profile); Pictures(); }
	else if (Kind == TEXT("back")) { if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->BackTo = TEXT("ABC234"); X->BackMap = TEXT("foundry"); } Go(Play); }
	else if (Kind == TEXT("report"))
	{
		// a match that never was
		FBSReport R;
		R.Map = TEXT("dunes"); R.Kind = TEXT("Casual"); R.Version = TEXT("1.14.0"); R.At = FDateTime::UtcNow().ToUnixTimestamp(); R.Secs = 1210.f; R.bWhole = true;
		const TSharedPtr<FBSMap> M = FBSMap::Get(R.Map);
		FRandomStream Rd(7);
		for (int32 I = 0; I < 13; ++I) { FBSReport::FRound& D = R.Rounds.AddDefaulted_GetRef(); D.Won = Rd.FRand() < 0.55f; D.Secs = Rd.FRandRange(24.f, 118.f); D.Site = Rd.RandRange(0, 1); D.Planted = Rd.FRand() < 0.5f ? D.Secs * 0.6f : 0.f; D.Why = TEXT("Attackers eliminated"); }
		for (int32 I = 0; I < 90 && M.IsValid(); ++I) { int32 A = 0, B = 0; while (!M->Open[A = Rd.RandHelper(M->Open.Num())]) {} do { B = FMath::Clamp(A + Rd.RandRange(-7, 7) * M->W + Rd.RandRange(-7, 7), 0, M->Open.Num() - 1); } while (!M->Open[B]); FBSReport::FDeath& D = R.Deaths.AddDefaulted_GetRef(); D.X = float(M->Mid(A).X); D.Y = float(M->Mid(A).Y); D.Kx = float(M->Mid(B).X); D.Ky = float(M->Mid(B).Y); D.Team = I & 1; D.Bits = I % 5 == 0 ? 2 : 0; }
		static const TCHAR* Nm[] = { TEXT("Youngpugger"), TEXT("G0ouldy"), TEXT("Hayes"), TEXT("Walker"), TEXT("Karim"), TEXT("Yuri"), TEXT("Danko"), TEXT("Orlov") };
		for (int32 I = 0; I < 8; ++I) { FBSReport::FMan& A = R.Man(Nm[I]); A.Name = Nm[I]; A.bBot = I > 1; A.Team = I < 4 ? 1 : 0; A.Kills = Rd.RandRange(4, 22); A.Deaths = Rd.RandRange(5, 14); A.Fps = 94.f - 20.f * I; A.Low = 61.f - 20.f * I; A.Ping = I == 1 ? 31.f : 0.f; A.PingMax = 74.f; A.Hitches = 3 + I * 9; A.Drops = I == 1 ? 1 : 0; }
		Go(Profile);
		FBSReport Again;
		Report(Again.Unpack(R.Pack()) ? Again : R);
		UE_LOG(LogTemp, Display, TEXT("Scarline: a report of %d deaths takes %d numbers\n%s"), R.Deaths.Num(), R.Pack().Num(), *Again.Words().Left(900));
	}
	else if (Kind == TEXT("market")) { Go(Market); }
	else if (Kind == TEXT("store")) { Case = Id; Go(Store); }
	else if (Kind == TEXT("look")) { int32 G = 0; for (int32 I = 0; I < BSGuns::HE; ++I) { if (Id == FString(BSGuns::List[I].Key) + TEXT("_")) { G = I; } } UBSProfile::Find(Id) ? Inspect(Id) : Inspect(FString(), G); }
	else if (const FBSSkin* S = UBSProfile::Find(Id)) { Case = S->Case; OpenCase(Id); }
}

/** One finish, close up. */
void SBSMenu::Inspect(const FString& Id, int32 Item_)
{
	const FBSSkin* S = Id.IsEmpty() ? nullptr : UBSProfile::Find(Id);
	ABSShow* Studio = ABSShow::Get(Owner.Get());
	int32 It = Item_;
	for (int32 I = 0; S && I < BSGuns::HE && It < 0; ++I)
	{
		It = UBSProfile::WeaponKey(I) == S->Weapon ? I : -1;
	}
	const FLinearColor Col = S ? UBSProfile::RarityColour(S->Rarity) : BSHex(0x8a877a);
	W View = SNew(SSpacer);
	if (Studio && It >= 0)
	{
		// a gun out of the loadout wears its stickers here too
		TArray<FString> Four;
		if (const UBSProfile* Q = Item_ >= 0 ? UBSProfile::Get(Owner.Get()) : nullptr) { for (int32 I = 0; I < 4; ++I) { Four.Add(Q->StuckAt(UBSProfile::WeaponKey(It), I)); } }
		Studio->Put(It, Id, Four);
		Studio->Light(Col);
		View = SNew(SShow).Owner(Owner);
	}
	else if (S)
	{
		const FSlateBrush* B = Picture(UBSProfile::PicOf(Id));
		const FSlateBrush* Glow = Picture(TEXT("glow"));
		View = SNew(SBSDraw).Do([B, Glow, Col](FBSPen& P) { P.Box(0.f, 0.f, P.S.X, P.S.Y, BSHex(0x0b0c0d)); P.Pic(Glow, P.S.X * 0.1f, -P.S.Y * 0.1f, P.S.X * 0.8f, P.S.Y * 1.2f, BSFade(Col, 0.3f)); P.Next(); P.Fit(B, P.S.X * 0.22f, P.S.Y * 0.18f, P.S.X * 0.56f, P.S.Y * 0.56f); });
	}
	const UBSProfile* P = UBSProfile::Get(Owner.Get());
	const bool bMine = S && P && P->CountOf(Id) > 0;
	TSharedRef<SHorizontalBox> Keys = SNew(SHorizontalBox);
	if (bMine && S->Weapon != TEXT("sticker") && P->Worn(S->Weapon) != Id && !S->bGen)
	{
		Keys->AddSlot().AutoWidth().Padding(5.f, 0.f)[Button(TEXT("Equip"), [this, Id]() { if (UBSProfile* Q = UBSProfile::Get(Owner.Get())) { Q->Equip(Id); Owner->SendWorn(); } Shut(); Go(Tab); }, true, 170.f, 48.f)];
	}
	Keys->AddSlot().AutoWidth().Padding(5.f, 0.f)[Button(TEXT("Back"), [this]() { Shut(); Go(Tab); }, false, 170.f, 48.f)];
	bOver = true;
	OverT = 0.f;
	Over->SetContent(SNew(SOverlay)
		+ SOverlay::Slot()[View]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 52.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Say(It >= 0 ? FString(BSGuns::List[It].Name).ToUpper() : Title(S ? S->Weapon : FString(TEXT("glove"))).ToUpper(), Get(16.f, C5, 120), Soft)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Say(S ? UBSProfile::NameOf(Id) : FString(TEXT("Default")), Get(54.f, C6, 10), Bright)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 22.f)[Say(S ? UBSProfile::RarityName(S->Rarity) : TEXT("As issued"), Get(18.f, B5), Col)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Keys]
		]);
}

static const FLinearColor CaseLight[] = { FLinearColor(0.05f, 0.13f, 1.f), FLinearColor(0.25f, 0.05f, 1.f), FLinearColor(1.f, 0.03f, 0.7f), FLinearColor(1.f, 0.02f, 0.015f), FLinearColor(1.f, 0.46f, 0.03f) };

/** The draw is made and saved first; then the light climbs through the rarities and stops at what is inside. */
void SBSMenu::OpenCase(const FString& Pretend)
{
	UBSProfile* P = UBSProfile::Get(Owner.Get());
	Won = !Pretend.IsEmpty() ? Pretend : P ? P->Open(Case) : FString();
	const FBSSkin* S = UBSProfile::Find(Won);
	if (!S)
	{
		return;
	}
	WonRank = FMath::Min(UBSProfile::RarityRank(S->Rarity), 4);
	ShowT = HoldT = 0.f;
	Cue = 0;
	Climb = -1;
	EndT = 2.05f;
	for (int32 I = 0; I <= WonRank; ++I)
	{
		EndT += 0.66f + I * 0.17f;
	}
	const FString Name = UBSProfile::NameOf(Won), Id = UBSProfile::PicOf(Won), Kind = UBSProfile::RarityName(S->Rarity), Weapon = Title(S->Weapon);
	const FLinearColor Col = UBSProfile::RarityColour(S->Rarity);
	FString Base, Number;
	Won.Split(TEXT("#"), &Base, &Number);
	int32 It = -1;
	for (int32 I = 0; I < BSGuns::HE && It < 0; ++I)
	{
		It = UBSProfile::WeaponKey(I) == S->Weapon ? I : -1;
	}
	bool bReal = false;
	if (ABSShow* Studio = ABSShow::Get(Owner.Get()))
	{
		if (It >= 0) { Studio->Put(It, Won); }
		// a sticker pack is torn open flat: its own picture does it
		if (Case.StartsWith(TEXT("stickers"))) { Studio->CrateAway(); } else { bReal = Studio->CrateFor(Case, It < 0); }
	}
	const FSlateBrush* Glow = Picture(TEXT("glow"));
	const FSlateBrush* Box = bReal ? nullptr : Picture(TEXT("case_") + Case);
	const FSlateBrush* Flat = Picture(Id);
	auto After = [this, bReal]() { return ShowT >= EndT + (bReal ? 1.05f : 0.f) ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; };
	bOver = true;
	OverT = 0.f;
	Over->SetContent(SNew(SOverlay)
		+ SOverlay::Slot()[SNew(SImage).Image(White()).ColorAndOpacity(BSHex(0x060708))]
		+ SOverlay::Slot()
		[
			// the case and what comes out of it
			SNew(SBox).Visibility_Lambda([this, bReal]() { return bReal || ShowT >= EndT ? EVisibility::Visible : EVisibility::Collapsed; })
			[bReal || It >= 0 ? StaticCastSharedRef<SWidget>(SNew(SShow).Owner(Owner)) : SNullWidget::NullWidget]
		]
		+ SOverlay::Slot()
		[
			// gloves have no model of their own here: their picture comes up instead
			SNew(SBox).Visibility_Lambda([this, It]() { return It < 0 && ShowT >= EndT ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			.RenderTransformPivot(FVector2D(0.5f, 0.5f)).RenderTransform_Lambda([this]() -> TOptional<FSlateRenderTransform> { const float K = 1.f - FMath::Pow(1.f - FMath::Clamp((ShowT - EndT) / 0.9f, 0.f, 1.f), 3.f); return FSlateRenderTransform(0.55f + 0.45f * K, FVector2f(0.f, 160.f * (1.f - K))); })
			[SNew(SBSDraw).Do([Flat](FBSPen& Q) { Q.Fit(Flat, Q.S.X * 0.25f, Q.S.Y * 0.16f, Q.S.X * 0.5f, Q.S.Y * 0.56f); })]
		]
		+ SOverlay::Slot()
		[
			SNew(SBSDraw).Do([this, Glow, Box](FBSPen& Q)
			{
				const float X = Q.S.X * 0.5f, Y = Q.S.Y * 0.47f;
				if (ShowT < EndT && !Box && Climb >= 0)
				{
					// the light in the lens at every step
					const float Beat = FMath::Exp(-StepT * 5.f), R = 760.f + 90.f * Climb;
					Q.Pic(Glow, X - R * 1.4f, Y - R * 0.75f, R * 2.8f, R * 1.5f, BSFade(CaseLight[Climb], 0.03f + 0.02f * Climb + 0.13f * Beat));
				}
				else if (ShowT < EndT && Box)
				{
					// a soft light behind it, brighter with every step, and a ring that jumps out at each
					const FLinearColor C = Climb < 0 ? FLinearColor(0.5f, 0.5f, 0.5f) : CaseLight[Climb];
					const float Beat = FMath::Exp(-StepT * 5.f), A = Climb < 0 ? 0.05f : 0.16f + 0.07f * Climb + 0.3f * Beat, R = 620.f + 90.f * Climb + 160.f * Beat;
					Q.Pic(Glow, X - R * 1.3f, Y - R * 0.8f, R * 2.6f, R * 1.6f, BSFade(C, A));
					Q.Pic(Glow, X - R * 0.6f, Y + 90.f, R * 1.2f, 160.f, BSFade(C, A * 0.8f));
					Q.Next();
					const float D = FMath::Clamp(ShowT / 0.42f, 0.f, 1.f), J = Climb < 0 ? 0.f : (1.f + 1.4f * Climb) * (0.5f + Beat), K = 1.f + 0.05f * Beat + 0.012f * FMath::Max(0, Climb + 1);
					const float W = 820.f * K;
					Q.Fit(Box, X - W * 0.5f + FMath::Sin(ShowT * 61.f) * J, Y - W * 0.25f + (D * D - 1.f) * 620.f + FMath::Cos(ShowT * 53.f) * J, W, W * 0.5f);
				}
				// the flash as it opens
				const float F = (Box ? 1.f : 0.5f) * (ShowT < EndT ? FMath::Clamp(1.f - (EndT - ShowT) / 0.12f, 0.f, 1.f) : FMath::Exp(-(ShowT - EndT) * (Box ? 3.4f : 5.f)));
				if (F > 0.004f)
				{
					Q.Next();
					Q.Pic(Glow, X - 1700.f, Y - 1100.f, 3400.f, 2200.f, BSFade(CaseLight[WonRank], F));
					Q.Pic(Glow, X - 700.f, Y - 460.f, 1400.f, 920.f, BSFade(FLinearColor::White, F * (Box ? 1.f : 0.6f)));
				}
				if (Box) { return; }
				// sparks and embers: every one follows from its number, so nothing has to be kept
				Q.Next();
				auto Lot = [](int32 I, float K) { return FMath::Frac(FMath::Abs(FMath::Sin(I * 12.9898f + K * 78.233f)) * 43758.5453f); };
				for (int32 L = 0; L < 2; ++L)
				{
					// from each latch as it springs
					const float T = ShowT - (L ? 1.38f : 1.07f);
					for (int32 I = 0; T > 0.f && T < 0.6f && I < 16; ++I)
					{
						const float Life = 0.25f + 0.35f * Lot(I, 1.f + L);
						if (T > Life) { continue; }
						const float A = -PI * (0.1f + 0.8f * Lot(I, 2.f + L)), V = 260.f + 520.f * Lot(I, 3.f + L), Dx = FMath::Cos(A) * V, Dy = FMath::Sin(A) * V + 900.f * T;
						const float Px = X + (L ? 0.17f : -0.17f) * Q.S.X + Dx * T, Py = Y + Q.S.Y * 0.05f + FMath::Sin(A) * V * T + 450.f * T * T;
						Q.Slash(Px, Py, Px - Dx * 0.022f, Py - Dy * 0.022f, 1.6f, FLinearColor(1.f, 0.62f, 0.25f, 1.f - T / Life));
					}
				}
				const bool bDark = WonRank == 4 && Climb == 3 && StepT > 0.55f;
				if (Climb >= 0 && ShowT < EndT && !bDark)
				{
					// out of the crack, more with every step
					for (int32 I = 0; I < 10 + Climb * 9; ++I)
					{
						const float Life = 1.1f + 1.3f * Lot(I, 7.f), T = FMath::Fmod(ShowT + Lot(I, 8.f) * Life, Life), K = T / Life;
						if (ShowT - T < 2.05f) { continue; }
						const float Px = X + (Lot(I, 9.f) - 0.5f) * Q.S.X * 0.5f + FMath::Sin(T * 2.4f + I) * 22.f, Py = Y - Q.S.Y * 0.02f - T * (70.f + 90.f * Lot(I, 10.f)), Rr = 2.f + 3.6f * Lot(I, 11.f);
						Q.Pic(Glow, Px - Rr * 2.f, Py - Rr * 2.f, Rr * 4.f, Rr * 4.f, BSFade(FMath::Lerp(CaseLight[Climb], FLinearColor::White, 0.35f), FMath::Sin(K * PI) * 0.9f));
					}
				}
				if (const float T = ShowT - EndT; T > 0.f && T < 3.2f)
				{
					const FLinearColor C = CaseLight[WonRank];
					// one bright line across, gone at once
					const float Ln = FMath::Exp(-T * 7.f);
					if (WonRank >= 2 && Ln > 0.01f) { Q.Pic(Glow, X - Q.S.X * (0.5f + 0.5f * (1.f - Ln)), Y - 26.f * Ln, Q.S.X * (1.f + (1.f - Ln)), 52.f * Ln, BSFade(FMath::Lerp(C, FLinearColor::White, 0.6f), Ln)); Q.Next(); }
					for (int32 I = 0; I < 44 + WonRank * 26; ++I)
					{
						const float Life = 0.9f + 2.2f * Lot(I, 21.f);
						if (T > Life) { continue; }
						// thrown out hard, soon slow, then drifting down
						const float A = 2.f * PI * Lot(I, 22.f), V = 260.f + 900.f * Lot(I, 23.f), Go = (1.f - FMath::Exp(-T * 3.2f)) / 3.2f;
						const float Px = X + FMath::Cos(A) * V * 1.35f * Go + FMath::Sin(T * 1.7f + I) * 14.f * T, Py = Y + FMath::Sin(A) * V * 0.8f * Go + 34.f * T * T, K = 1.f - T / Life, Tw = 0.7f + 0.3f * FMath::Sin(T * (9.f + 9.f * Lot(I, 24.f)) + I), Rr = 1.8f + 4.2f * Lot(I, 25.f);
						Q.Pic(Glow, Px - Rr * 2.2f, Py - Rr * 2.2f, Rr * 4.4f, Rr * 4.4f, BSFade(FMath::Lerp(C, FLinearColor::White, 0.3f + 0.4f * Lot(I, 26.f)), K * K * Tw));
					}
				}
			})
		]
		+ SOverlay::Slot()
		[
			// a click anywhere, and it is open
			SNew(SBox).Visibility_Lambda([this]() { return ShowT < EndT - 0.1f ? EVisibility::Visible : EVisibility::Collapsed; })
			[SNew(SBSPress).Base(FLinearColor::Transparent).Hot(FLinearColor::Transparent).Do([this]() { SkipCase(); })[SNew(SSpacer)]]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 48.f)
		[
			SNew(SVerticalBox).Visibility_Lambda(After)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Say(Weapon.ToUpper(), Get(17.f, C5, 120), Soft)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Say(Name, Get(64.f, C6, 10), Bright)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 24.f)[Say(Kind + (Number.IsEmpty() ? FString() : TEXT("   #") + Number), Get(20.f, B5), Col)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(5.f, 0.f)[Button(S->Weapon == TEXT("sticker") ? TEXT("Put on a gun") : TEXT("Equip"), [this]() { UBSProfile* Q = UBSProfile::Get(Owner.Get()); const FBSSkin* X = UBSProfile::Find(Won); const bool bSt = X && X->Weapon == TEXT("sticker"); if (Q && !bSt) { Q->Equip(Won); Owner->SendWorn(); } Shut(); if (bSt) { if (!(Slot == TEXT("m4") || Slot == TEXT("awp") || Slot == TEXT("deagle"))) { Slot = TEXT("ak"); } Case.Empty(); Place = 0; Go(Loadout); } }, true, 200.f, 52.f)]
				+ SHorizontalBox::Slot().AutoWidth().Padding(5.f, 0.f)[SNew(SBox).IsEnabled(P && P->Coins >= UBSProfile::Price(Case))[Button(FString::Printf(TEXT("Another for ~%d"), UBSProfile::Price(Case)), [this]() { OpenCase(); }, false, 250.f, 52.f)]]
				+ SHorizontalBox::Slot().AutoWidth().Padding(5.f, 0.f)[Button(TEXT("Close"), [this]() { Shut(); }, false, 160.f, 52.f)]
			]
		]);
}

/** Straight to what was in it. */
void SBSMenu::SkipCase()
{
	if (Won.IsEmpty() || ShowT >= EndT) { return; }
	const UBSAssets* Lib = UBSAssets::Get(Owner.Get());
	// a finish that can't be drawn yet: up to the lid, which waits for it
	if (Lib && Lib->LateCount()) { ShowT = FMath::Max(ShowT, EndT - 0.06f); } else { ShowT = EndT + 1.45f; }
	Cue = WonRank + 5; // of the sounds only the last one
}

void SBSMenu::Tick(const FGeometry& G, const double Now, const float Dt)
{
	SCompoundWidget::Tick(G, Now, Dt);
	const float D = FMath::Min(Dt, 0.05f);
	PageT += D;
	OverT += D;
	TimeT += D;
	if (UBSAssets* X = UBSAssets::Get(Owner.Get()))
	{
		if (!X->bIntroOn && X->RevealT < 60.f) { X->RevealT += D; }
		const float In = X->bIntroOn ? 0.f : FMath::Clamp((X->RevealT - 0.95f) / 0.4f, 0.f, 1.f);
		Bar_->SetRenderOpacity(In);
		Risen = In;
	}
	if (CutT >= 0.f) { CutT += D; if (CutT > 0.46f && !bCut) { bCut = true; Start(false); return; } if (CutT > 3.f) { CutT = -1.f; bCut = false; } }
	Veil = FMath::FInterpTo(Veil, Tab == Play ? 0.f : 1.f, D, 11.f);
	if (FMath::Abs(Veil - (Tab == Play ? 0.f : 1.f)) < 0.01f) { Veil = Tab == Play ? 0.f : 1.f; }
	Page->SetRenderOpacity(FMath::Clamp(PageT / 0.18f, 0.f, 1.f) * Risen);
	Over->SetRenderOpacity(FMath::Clamp(OverT / 0.16f, 0.f, 1.f));
	if (const UBSProfile* P = UBSProfile::Get(Owner.Get()))
	{
		Purse = Purse < 0.f ? float(P->Coins) : FMath::Abs(Purse - P->Coins) < 1.f ? float(P->Coins) : FMath::Lerp(Purse, float(P->Coins), 1.f - FMath::Exp(-D * 7.f));
	}
	if (UBSFriends* Fr = UBSFriends::Get(Owner.Get()))
	{
		if (Tab != Online) { Fr->Open.Empty(); }
		else if (Fr->N != FriendSeen)
		{
			FriendSeen = Fr->N;
			FillFriends();
			// gone from the list, or the first one on it: another conversation; otherwise only its lines
			const FBSFriend* F = Fr->Find(TalkTo);
			if (!F || F->State != FBSFriend::Friend)
			{
				FString First;
				for (const FBSFriend& Q : Fr->List) { if (Q.State == FBSFriend::Friend && First.IsEmpty()) { First = Q.Code; } }
				if (First != TalkTo || F) { OpenTalk(First); }
			}
			else { FillTalk(); }
		}
		if (bRefocus && Write.IsValid()) { bRefocus = false; FSlateApplication::Get().SetKeyboardFocus(Write); }
	}
	if (Tab == Market && Owner.IsValid() && Owner->MarketN != MarketSeen)
	{
		Go(Market);
	}
	if (Won.IsEmpty())
	{
		return;
	}
	// the lid waits for a weapon that can't be drawn in its finish yet
	const UBSAssets* Lib = UBSAssets::Get(Owner.Get());
	const bool bWait = Lib && Lib->LateCount() && HoldT < 6.f && ShowT < EndT && ShowT + D >= EndT - 0.05f;
	HoldT = bWait ? HoldT + D : HoldT;
	ShowT += bWait ? 0.f : D;
	StepT += D;
	// the sounds, in order
	struct FCue { float At; FString Snd; };
	TArray<FCue> L = { { 0.42f, TEXT("case_thud") }, { 1.05f, TEXT("case_latch1") }, { 1.36f, TEXT("case_latch2") }, { 1.62f, TEXT("case_creak") } };
	float T = 2.05f;
	int32 At = -1;
	for (int32 I = 0; I <= WonRank; ++I)
	{
		L.Add({ T, FString::Printf(TEXT("case_step%d"), I + 1) });
		At = ShowT >= T ? I : At;
		T += 0.66f + I * 0.17f;
	}
	static const TCHAR* End[] = { TEXT("case_blue"), TEXT("case_purple"), TEXT("case_pink"), TEXT("case_red"), TEXT("case_gold") };
	L.Add({ EndT, End[WonRank] });
	StepT = At != Climb ? 0.f : StepT;
	Climb = At;
	if (ABSShow* Studio = ABSShow::Get(Owner.Get()))
	{
		Studio->Light(Climb < 0 ? FLinearColor(0.1f, 0.1f, 0.09f) : CaseLight[FMath::Min(Climb, 4)]);
		// before gold everything goes dark for a moment
		float Last = 2.05f;
		for (int32 I = 0; I < 4; ++I) { Last += 0.66f + I * 0.17f; }
		Studio->Hush = WonRank == 4 && ShowT < Last ? FMath::Clamp((ShowT - (Last - 0.62f)) / 0.12f, 0.f, 1.f) : 0.f;
		Studio->CrateAt(ShowT, EndT, Climb, StepT);
	}
	while (Cue < L.Num() && L[Cue].At <= ShowT)
	{
		if (UBSAssets* As = UBSAssets::Get(Owner.Get()))
		{
			As->Play(Owner.Get(), L[Cue].Snd, FVector::ZeroVector, 0.8f, true);
		}
		++Cue;
	}
}

// ---------------------------------------------------------------- challenges and market

SBSMenu::W SBSMenu::PageChallenges()
{
	UBSProfile* P = UBSProfile::Get(Owner.Get());
	TArray<W> Cards;
	int32 Got = 0;
	for (const FBSChallenge& C : UBSProfile::Challenges())
	{
		const int32 N = P ? FMath::Min(P->Done(C), C.Goal) : 0;
		const FBSSkin* S = UBSProfile::Find(C.Skin);
		const bool bDone = N >= C.Goal;
		Got += bDone ? 1 : 0;
		FItem T;
		T.Pic = C.Skin; T.Kicker = S ? Title(S->Weapon) : FString(); T.Name = S ? S->Name : C.Name; T.Tint = bDone ? Sand : BSHex(0x5a584f); T.Dim = bDone ? 1.f : 0.66f; T.High = 140.f; T.Badge = bDone ? TEXT("Yours") : TEXT(""); T.bOn = bDone;
		Cards.Add(SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Item(T, [this, Id = C.Skin]() { Inspect(Id); })]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBorder).BorderImage(White()).BorderBackgroundColor(BSHex(0x111315, 0.94f)).Padding(FMargin(12.f, 10.f, 12.f, 11.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[Say(C.Name, Get(20.f, C6, 20), Sand)]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 1.f, 0.f, 10.f)[SNew(SBox).HeightOverride(38.f)[Wrap(C.How, Get(14.f, B4), Soft)]]
					+ SVerticalBox::Slot().AutoHeight()[Bar(float(N) / FMath::Max(1, C.Goal), Sand, 4.f)]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 7.f, 0.f, 0.f)[Say(FString::Printf(TEXT("%d / %d"), N, C.Goal), Get(15.f, C5, 20), BSHex(0xcfcabb))]
				]
			]);
	}
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 18.f)[Head(TEXT("Challenges"), SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom)[Say(FString::FromInt(Got), Get(40.f, C6), Ink)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(9.f, 0.f, 0.f, 8.f)[Say(FString::Printf(TEXT("of %d complete"), Cards.Num()), Get(14.f, B4), BSHex(0xa9a69b))])]
		+ SVerticalBox::Slot().FillHeight(1.f)[SNew(SBSRoll).Key(FString::FromInt(Challenges))[Grid(Cards, 5, 12.f)]];
}

/** What everyone here has put up for sale, and your own finishes to add. */
SBSMenu::W SBSMenu::PageMarket()
{
	UBSProfile* P = UBSProfile::Get(Owner.Get());
	if (!P || !Owner.IsValid())
	{
		return SNew(SSpacer);
	}
	MarketSeen = Owner->MarketN;
	TArray<W> Shop, Mine;
	for (const FBSListing& L : Owner->Market)
	{
		const FBSSkin* S = UBSProfile::Find(L.Skin);
		if (!S)
		{
			continue;
		}
		const bool bOwn = L.Seller == P->Pid, bCan = bOwn || P->Coins >= L.Price;
		FItem T;
		T.Pic = S->Id; T.Kicker = Title(S->Weapon); T.Name = S->Name; T.Note = bOwn ? TEXT("Yours") : L.Name; T.Tint = UBSProfile::RarityColour(S->Rarity); T.High = 104.f;
		Shop.Add(SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Item(T, [this, Id = L.Skin]() { Inspect(Id); })]
			+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).IsEnabled(bCan)[Button(bOwn ? FString::Printf(TEXT("Take back ~%d"), L.Price) : FString::Printf(TEXT("Buy ~%d"), L.Price), [this, Id = L.Id]() { if (Owner.IsValid()) { Owner->ServerBuy(Id); } }, bCan && !bOwn, 0.f, 40.f)]]);
	}
	for (const FBSOwned& O : P->Items)
	{
		const FBSSkin* S = UBSProfile::Find(O.Skin);
		if (S && UBSProfile::SellPrice(O.Skin) > 0)
		{
			FItem T;
			T.Pic = UBSProfile::PicOf(O.Skin); T.Kicker = Title(S->Weapon); T.Name = UBSProfile::NameOf(O.Skin); T.Tint = UBSProfile::RarityColour(S->Rarity); T.High = 92.f; T.bOn = Selling == O.Uid; T.Badge = T.bOn ? TEXT("Selling") : TEXT("");
			Mine.Add(Item(T, [this, Uid = O.Uid, Sk = O.Skin]() { Selling = Uid; Asking = FMath::Max(10.f, UBSProfile::SellPrice(Sk) * 2.f); Go(Market); }));
		}
	}
	W Offer = Selling.IsEmpty() ? StaticCastSharedRef<SWidget>(SNew(SSpacer)) : StaticCastSharedRef<SWidget>(SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 24.f, 0.f)[SNew(SBox).WidthOverride(420.f)[Slide(TEXT("Price"), [this]() { return Asking; }, [this](float V) { Asking = FMath::RoundToFloat(V / 5.f) * 5.f; }, 5.f, 3000.f)]]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Button(TEXT("Put up for sale"), [this]()
		{
			UBSProfile* Q = UBSProfile::Get(Owner.Get());
			const int32 I = Q ? Q->Items.IndexOfByPredicate([this](const FBSOwned& X) { return X.Uid == Selling; }) : INDEX_NONE;
			if (I != INDEX_NONE)
			{
				// it leaves the locker first; the host holds it until somebody takes it
				const FString Sk = Q->Items[I].Skin;
				Q->Items.RemoveAt(I);
				const FBSSkin* S = UBSProfile::Find(Sk);
				if (S && Q->Worn(S->Weapon) == Sk && !Q->Items.ContainsByPredicate([&Sk](const FBSOwned& X) { return X.Skin == Sk; }))
				{
					Q->Equipped.Remove(S->Weapon);
				}
				Q->Save();
				Owner->ServerSell(Sk, FMath::RoundToInt32(Asking));
				Owner->SendWorn();
			}
			Selling.Empty();
			Go(Market);
		}, true, 200.f, 48.f)]);
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Head(TEXT("Market"), SNew(SSpacer))]
		+ SVerticalBox::Slot().FillHeight(1.f)
		[
			SNew(SBSRoll).Key(FString::FromInt(Market))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[Small(TEXT("For sale"))]
				+ SVerticalBox::Slot().AutoHeight()[Shop.Num() ? Grid(Shop, 6, 10.f) : Say(TEXT("Nothing for sale yet."), Get(16.f, B4), Dim)]
				+ SVerticalBox::Slot().AutoHeight()[Small(TEXT("Yours"))]
				+ SVerticalBox::Slot().AutoHeight()[Offer]
				+ SVerticalBox::Slot().AutoHeight()[Mine.Num() ? Grid(Mine, 7, 10.f) : Say(TEXT("Finishes you own show up here."), Get(16.f, B4), Dim)]
			]
		];
}

// ---------------------------------------------------------------- profile

SBSMenu::W SBSMenu::PageProfile()
{
	UBSProfile* P = UBSProfile::Get(Owner.Get());
	if (!P)
	{
		return SNew(SSpacer);
	}
	FLinearColor Col;
	float Part = 0.f;
	const FString Rank = UBSProfile::RankName(P->Mmr, P->Placed(), &Col, &Part);
	FString First, Rest;
	const FString Mine = Rank.Split(TEXT(" "), &First, &Rest) ? First : Rank;
	const FSlateBrush* Badge = Picture((TEXT("rank_") + Mine).ToLower());
	const FSlateBrush* Glow = Picture(TEXT("glow"));
	auto Tile = [this](const FString& K, const FString& V) { return SNew(SBorder).BorderImage(White()).BorderBackgroundColor(BSHex(0x111315, 0.94f)).Padding(FMargin(18.f, 13.f, 18.f, 12.f))[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Say(V, Get(29.f, C6), Ink)] + SVerticalBox::Slot().AutoHeight()[Say(K, Get(13.f, B4), BSHex(0xa09d92))]]; };
	int32 Done = 0;
	for (const FBSChallenge& C : UBSProfile::Challenges()) { Done += P->Done(C) >= C.Goal ? 1 : 0; }
	TArray<W> Tiles;
	Tiles.Add(Tile(TEXT("Matches"), FString::FromInt(P->Total)));
	Tiles.Add(Tile(TEXT("Won"), FString::Printf(TEXT("%d%%"), P->Total ? FMath::RoundToInt32(100.f * P->TotalWins / P->Total) : 0)));
	Tiles.Add(Tile(TEXT("Kills"), FString::FromInt(P->Kills)));
	Tiles.Add(Tile(TEXT("Kills per death"), FString::Printf(TEXT("%.2f"), float(P->Kills) / FMath::Max(1, P->Deaths))));
	Tiles.Add(Tile(TEXT("Highest rating"), FString::FromInt(P->Peak)));
	Tiles.Add(Tile(TEXT("Items"), FString::FromInt(P->Items.Num())));
	auto Link = [this, Glow](const FString& Name, const FString& Sub_, const FSlateBrush* B, const FLinearColor& C, int32 To)
	{
		return SNew(SBox).HeightOverride(116.f)
		[
			SNew(SBSPress).Base(BSHex(0x17191c, 0.96f)).Hot(BSHex(0xffffff, 0.05f)).Do([this, To]() { Click(TEXT("ui_switch")); Go(To); })
			.Front([=](FBSPen& Q, float Heat)
			{
				Q.Pic(Glow, -60.f, -50.f, 260.f, 220.f, BSFade(C, 0.22f + 0.15f * Heat));
				Q.Next();
				Q.Fit(B, 10.f, 10.f, 96.f, 96.f, FLinearColor::White, 1.f);
				Q.Say(Name, 122.f, 26.f, Get(27.f, C6, 20), BSMix(Ink, Bright, Heat));
				Q.Say(Sub_, 122.f, 62.f, Get(15.f, B4), BSHex(0xb5b1a5));
				Q.Say(TEXT("\u203A"), Q.S.X - 28.f, 34.f, Get(34.f, C6), BSMix(Dim, SandHot, Heat));
				Q.Frame(0.f, 0.f, Q.S.X, Q.S.Y, 1.f, BSHex(0xe3dfd3, 0.08f + 0.3f * Heat));
			})[SNew(SSpacer)]
		];
	};
	const TSharedRef<FString> Typed = MakeShared<FString>();
	auto Enter = [this, Typed]()
	{
		UBSProfile* Q = UBSProfile::Get(Owner.Get());
		if (!Q || Typed->IsEmpty()) { return; }
		const int32 Had = Q->Coins;
		if (!Q->Redeem(*Typed))
		{
			FaceWord = TEXT("Checking...");
			Go(Profile);
			Q->RedeemOnline(*Typed, [Weak = TWeakPtr<SBSMenu>(SharedThis(this))](bool bPaid)
			{
				if (const TSharedPtr<SBSMenu> Me = Weak.Pin())
				{
					Me->FaceWord = bPaid ? TEXT("Coins added.") : TEXT("That code doesn't open anything, or you have used it.");
					if (Me->Tab == Profile) { Me->Go(Profile); }
				}
			});
			return;
		}
		FaceWord = Q->Coins > Had ? TEXT("Coins added.") : TEXT("Added to your inventory.");
		Go(Profile);
	};
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).HeightOverride(244.f)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[SNew(SBSDraw).Do([=](FBSPen& Q) { Q.Box(0.f, 0.f, Q.S.X, Q.S.Y, BSHex(0x111315, 0.94f)); Q.Pic(Glow, -240.f, -Q.S.Y * 0.8f, 960.f, Q.S.Y * 2.6f, BSFade(Col, 0.24f)); })]
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(22.f, 0.f, 0.f, 0.f)
				[
					SNew(SBox).WidthOverride(200.f).HeightOverride(200.f)
					[
						SNew(SBSPress).Hot(FLinearColor::Transparent).Do([this]() { Click(); Pictures(); })
						.Back([this](FBSPen& Q, float) { Q.Box(0.f, 0.f, Q.S.X, Q.S.Y, BSHex(0x0a0b0c)); Q.Next(); Q.Pic(MyFace(), 0.f, 0.f, Q.S.X, Q.S.Y); })
						.Front([](FBSPen& Q, float Heat)
						{
							Q.Box(0.f, Q.S.Y - 36.f, Q.S.X, 36.f, BSHex(0x08090a, 0.72f + 0.2f * Heat));
							Q.Next();
							Q.Say(TEXT("Change picture"), Q.S.X * 0.5f, Q.S.Y - 29.f, Get(16.f, C6, 30), BSMix(Ink, SandHot, Heat), 1);
							Q.Frame(0.f, 0.f, Q.S.X, Q.S.Y, Heat > 0.05f ? 2.f : 1.f, BSMix(BSHex(0xe3dfd3, 0.3f), SandHot, Heat));
						})[SNew(SSpacer)]
					]
				]
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(252.f, 0.f, 0.f, 0.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
					[
						SNew(SBox).WidthOverride(470.f).HeightOverride(74.f)
						[
							SNew(SEditableTextBox).Style(&Field()).Font(Get(44.f, C6, 10)).Text(FText::FromString(P->Name)).HintText(FText::FromString(TEXT("Your name")))
							.OnTextCommitted_Lambda([this](const FText& T, ETextCommit::Type) { if (UBSProfile* Q = UBSProfile::Get(Owner.Get())) { Q->Name = T.ToString().TrimStartAndEnd().Left(16); Q->Save(); Owner->SendWorn(); } })
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
					[
						SNew(SBox).WidthOverride(470.f).HeightOverride(74.f)[SNew(SBSDraw).Do([=, Rating = P->Mmr, bSet = P->Placed(), Played = P->Played](FBSPen& Q)
						{
							Q.Fit(Badge, -4.f, -4.f, 82.f, 82.f, FLinearColor::White, 1.f);
							Q.Say(Rank, 90.f, 2.f, Get(30.f, C6, 10), Bright);
							Q.Say(bSet ? FString::Printf(TEXT("%d rating"), Rating) : FString::Printf(TEXT("Placement match %d of 5"), FMath::Min(Played + 1, 5)), 90.f, 38.f, Get(15.f, C5, 20), BSHex(0xcfcabb));
							const float K = bSet ? Part : Played / 5.f;
							Q.Box(90.f, 64.f, Q.S.X - 90.f, 6.f, BSHex(0xffffff, 0.13f)); Q.Next(); Q.Box(90.f, 64.f, (Q.S.X - 90.f) * FMath::Clamp(K, 0.f, 1.f), 6.f, Col);
						})]
					]
				]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0.f, 0.f, 22.f, 0.f)
				[
					SNew(SBox).WidthOverride(380.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[Say(TEXT("Code"), Get(16.f, C6, 20), BSHex(0xb5b1a5))]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 8.f)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.f)[SNew(SBox).HeightOverride(42.f)[SNew(SEditableTextBox).Style(&Field()).Font(Get(17.f, C6, 20)).OnTextChanged_Lambda([Typed](const FText& T) { *Typed = T.ToString(); }).OnTextCommitted_Lambda([Enter](const FText&, ETextCommit::Type How) { if (How == ETextCommit::OnEnter) { Enter(); } })]]
							+ SHorizontalBox::Slot().AutoWidth().Padding(6.f, 0.f, 0.f, 0.f)[Button(TEXT("Enter"), Enter, false, 90.f, 42.f)]
						]
						+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(22.f)[Say(FaceWord, Get(14.f, B4), Soft)]]
					]
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)[Grid(Tiles, 6, 2.f)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 4.f)
		[
			Grid({ Link(TEXT("Ranked"), P->Placed() ? FString::Printf(TEXT("%s, %d won"), *Rank, P->Wins) : FString(TEXT("Five matches place you")), Badge, Col, Ranked), Link(TEXT("Challenges"), FString::Printf(TEXT("%d of %d done"), Done, UBSProfile::Challenges().Num()), Picture(TEXT("st_onetap")), Sand, Challenges), Link(TEXT("Loadout"), TEXT("Finishes and stickers"), Picture(TEXT("st_claw")), BSHex(0x6fb2ff), Loadout) }, 3, 10.f)
		]
		+ SVerticalBox::Slot().FillHeight(1.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(2.1f).Padding(0.f, 0.f, 14.f, 0.f)[History()]
			+ SHorizontalBox::Slot().FillWidth(1.f)[RunsList()]
		];
}

/** A picture from the PC, or one of the badges. */
void SBSMenu::Pictures()
{
	UBSProfile* P = UBSProfile::Get(Owner.Get());
	if (!P) { return; }
	auto Done = [this](const FString& Id) { if (UBSProfile* Q = UBSProfile::Get(Owner.Get())) { Q->Pic = Id; Q->Save(); if (Owner.IsValid()) { Owner->SendWorn(); } } Pictures(); };
	TArray<W> L;
	auto Cell = [this, P](const FString& Id, const FSlateBrush* B, TFunction<void()> Do)
	{
		return SNew(SBox).HeightOverride(124.f)
		[
			SNew(SBSPress).Base(BSHex(0x17191c)).Hot(BSHex(0xffffff, 0.04f)).Do([this, Do]() { Click(); Do(); })
			.Front([B, bOn = P->Pic == Id, bPhoto = Id == TEXT("photo")](FBSPen& Q, float Heat) { const float In = bPhoto ? 0.f : 7.f; Q.Fit(B, In, In, Q.S.X - In * 2.f, Q.S.Y - In * 2.f); Q.Next(); Q.Frame(0.f, 0.f, Q.S.X, Q.S.Y, bOn ? 3.f : 1.f, bOn ? Sand : BSHex(0xe3dfd3, 0.1f + 0.35f * Heat)); })[SNew(SSpacer)]
		];
	};
	UBSAssets* As = UBSAssets::Get(Owner.Get());
	if (P->Photo.Num() && As) { L.Add(Cell(TEXT("photo"), As->Face(TEXT("photo"), P->Photo, P->Name), [Done]() { Done(TEXT("photo")); })); }
	for (const FString& Id : UBSProfile::Order())
	{
		const FBSSkin* S = UBSProfile::Find(Id);
		if (S->Weapon != TEXT("sticker") || (S->Rarity == TEXT("dev") && !P->CountOf(Id))) { continue; }
		L.Add(Cell(Id, Picture(Id), [Done, Id]() { Done(Id); }));
	}
	bOver = true;
	OverT = 0.2f;
	Over->SetContent(SNew(SOverlay)
		+ SOverlay::Slot()[SNew(SBSPress).Base(BSHex(0x050607, 0.86f)).Hot(FLinearColor::Transparent).Do([this]() { Shut(); Go(Tab); })[SNew(SSpacer)]]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(880.f)
			[
				SNew(SBorder).BorderImage(White()).BorderBackgroundColor(BSHex(0x0e1012)).Padding(FMargin(34.f, 28.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 20.f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(170.f).HeightOverride(170.f)[SNew(SBSDraw).Do([this](FBSPen& Q) { Q.Box(0.f, 0.f, Q.S.X, Q.S.Y, BSHex(0x17191c)); Q.Next(); Q.Pic(MyFace(), 0.f, 0.f, Q.S.X, Q.S.Y); Q.Next(); Q.Frame(0.f, 0.f, Q.S.X, Q.S.Y, 1.f, BSHex(0xe3dfd3, 0.3f)); })]]
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(28.f, 0.f, 0.f, 0.f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[Say(TEXT("Your picture"), Get(38.f, C6, 10), Bright)]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 14.f)[Say(FaceWord.IsEmpty() ? FString(TEXT("Everyone in your matches sees it.")) : FaceWord, Get(16.f, B4), Soft)]
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Upload a picture"), [this]() { Upload(); }, true, 230.f, 50.f)] + SHorizontalBox::Slot().AutoWidth().Padding(8.f, 0.f, 0.f, 0.f)[Button(TEXT("Done"), [this]() { Shut(); FaceWord.Empty(); Go(Tab); }, false, 130.f, 50.f)]]
						]
					]
					+ SVerticalBox::Slot().AutoHeight()[Grid(L, 6, 8.f)]
				]
			]
		]);
}

void SBSMenu::Watch(const FString& File, const FString& Map)
{
	UBSAssets* X = UBSAssets::Get(Owner.Get());
	if (!X || !FBSMap::Find(Map)) { return; }
	Click();
	X->WatchFile = File;
	X->bInMatch = true;
	UGameplayStatics::OpenLevel(Owner.Get(), TEXT("/Game/BS/Maps/Arena"), true, TEXT("bsmap=") + Map);
}

void SBSMenu::Report(const FBSReport& R)
{
	const TSharedRef<FBSReport> Q = MakeShared<FBSReport>(R);
	const TSharedPtr<FBSMap> M = FBSMap::Get(R.Map);
	const FBSMap::FEntry* E = FBSMap::Find(R.Map);
	if (!M.IsValid() || !E) { return; }
	const UBSReports* All = UBSReports::Get(Owner.Get());
	const FIntPoint Ever = All ? All->Sides(R.Map) : FIntPoint(0, 0);
	const FLinearColor Tc = BSHex(0xd9a066), Cc = BSHex(0x86a9d2);
	const auto Plan = [Q, M, Tc, Cc](FBSPen& P)
	{
		P.Box(0.f, 0.f, P.S.X, P.S.Y, BSHex(0x08090a));
		P.Next();
		const float K = P.S.X / FMath::Max(M->W, M->H), X0 = (P.S.X - K * M->W) * 0.5f, Y0 = (P.S.Y - K * M->H) * 0.5f;
		for (int32 Y = 0; Y < M->H; ++Y)
		{
			// a run of open ground at a time
			for (int32 X = 0; X < M->W;)
			{
				if (!M->Open[Y * M->W + X]) { ++X; continue; }
				int32 X1 = X;
				while (X1 < M->W && M->Open[Y * M->W + X1]) { ++X1; }
				P.Box(X0 + X * K, Y0 + Y * K, (X1 - X) * K + 0.5f, K + 0.5f, BSHex(0x2b2e30));
				X = X1;
			}
		}
		P.Next();
		for (const FBSMap::FSite& S : M->Sites) { P.Say(S.Name, X0 + float(S.At.X) / 200.f * K, Y0 + float(S.At.Y) / 200.f * K - 22.f, Get(38.f, C6), BSHex(0xffffff, 0.22f), 1); }
		P.Next();
		for (const FBSReport::FDeath& D : Q->Deaths)
		{
			const FLinearColor C = D.Team ? Cc : Tc;
			const float Px = X0 + D.X / 200.f * K, Py = Y0 + D.Y / 200.f * K, S = 5.5f;
			P.Slash(Px, Py, X0 + D.Kx / 200.f * K, Y0 + D.Ky / 200.f * K, 1.f, BSFade(C, 0.16f));
			if (!(D.Bits & 2)) { P.Box(Px - 2.5f, Py - 2.5f, 5.f, 5.f, C); continue; }
			P.Slash(Px - S, Py - S, Px + S, Py + S, 2.2f, C);
			P.Slash(Px - S, Py + S, Px + S, Py - S, 2.2f, C);
		}
	};
	const UBSAssets* Lib = UBSAssets::Get(Owner.Get());
	const FString Tape = Lib && !Lib->bInMatch && !Lib->bLobby ? FBSDemo::Find(R.Map, R.At) : FString();
	int32 Sides_[2] = { 0, 0 };
	float Longest = 1.f;
	for (const FBSReport::FRound& D : R.Rounds) { ++Sides_[D.Won & 1]; Longest = FMath::Max(Longest, D.Secs); }
	const auto Side = [Q, Ever, Won0 = Sides_[0], Won1 = Sides_[1], Longest, Tc, Cc](FBSPen& P)
	{
		// who wins from which side
		P.Say(FString::Printf(TEXT("Attack %d"), Won0), 0.f, 0.f, Get(22.f, C6, 20), Tc);
		P.Say(FString::Printf(TEXT("%d Defend"), Won1), P.S.X, 0.f, Get(22.f, C6, 20), Cc, 2);
		const float W0 = Won0 + Won1 ? P.S.X * Won0 / (Won0 + Won1) : P.S.X * 0.5f;
		P.Box(0.f, 32.f, W0, 7.f, Tc);
		P.Box(W0, 32.f, P.S.X - W0, 7.f, Cc);
		if (Ever.X + Ever.Y > Won0 + Won1) { P.Say(FString::Printf(TEXT("All matches here: %d and %d"), Ever.X, Ever.Y), 0.f, 45.f, Get(14.f, B4), Soft); }
		// the rounds: how long, and when the bomb went down
		const float Gap = 5.f, N = float(FMath::Max(8, Q->Rounds.Num())), Bw = (P.S.X - Gap * (N - 1.f)) / N, Foot = 190.f, High = 92.f;
		for (int32 I = 0; I < Q->Rounds.Num(); ++I)
		{
			const FBSReport::FRound& D = Q->Rounds[I];
			const float X = I * (Bw + Gap), H = FMath::Max(3.f, High * D.Secs / Longest);
			P.Box(X, Foot - H, Bw, H, D.Won ? Cc : Tc);
			P.Next();
			if (D.Planted > 0.f) { P.Box(X, Foot - High * D.Planted / Longest - 1.f, Bw, 3.f, BSHex(0x0e1012)); P.Say(D.Site == 1 ? TEXT("B") : TEXT("A"), X + Bw * 0.5f, Foot - 21.f, Get(15.f, C6), BSHex(0x0e1012), 1); }
			P.Say(FString::Printf(TEXT("%.0f"), D.Secs), X + Bw * 0.5f, Foot + 4.f, Get(13.f, B4), Dim, 1);
		}
		// the people, and how it ran for them
		float Y = 226.f;
		const float C0 = P.S.X - 300.f, C1 = P.S.X - 220.f, C2 = P.S.X - 120.f, C3 = P.S.X;
		P.Say(TEXT("K / D"), C0, Y, Get(13.f, B5), Dim, 2); P.Say(TEXT("Ping"), C1, Y, Get(13.f, B5), Dim, 2); P.Say(TEXT("FPS, slowest"), C2, Y, Get(13.f, B5), Dim, 2); P.Say(TEXT("Hitches, drops"), C3, Y, Get(13.f, B5), Dim, 2);
		Y += 24.f;
		for (int32 Bot = 0; Bot < 2; ++Bot)
		{
			for (const FBSReport::FMan& A : Q->Men)
			{
				if (A.bBot != (Bot == 1) || Y > P.S.Y - 26.f) { continue; }
				const FSlateFontInfo F = Get(17.f, C6, 20);
				const FLinearColor C = Bot ? Dim : Ink;
				P.Say(A.Name, 0.f, Y, F, Bot ? Dim : A.Team ? Cc : Tc);
				P.Say(FString::Printf(TEXT("%d / %d"), A.Kills, A.Deaths), C0, Y, F, C, 2);
				if (!Bot)
				{
					P.Say(A.PingN || A.Ping > 0.f ? FString::Printf(TEXT("%.0f"), A.Ping) : FString(TEXT("host")), C1, Y, F, C, 2);
					P.Say(FString::Printf(TEXT("%.0f, %.0f"), A.Fps, A.Low), C2, Y, F, C, 2);
					P.Say(FString::Printf(TEXT("%d, %d"), A.Hitches, A.Drops), C3, Y, F, A.Hitches > 5 || A.Drops ? BSHex(0xd0776f) : C, 2);
				}
				Y += 25.f;
			}
		}
	};
	bOver = true;
	OverT = 0.2f;
	Over->SetContent(SNew(SOverlay)
		+ SOverlay::Slot()[SNew(SBSPress).Base(BSHex(0x050607, 0.86f)).Hot(FLinearColor::Transparent).Do([this]() { Shut(); })[SNew(SSpacer)]]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBorder).BorderImage(White()).BorderBackgroundColor(BSHex(0x0e1012)).Padding(FMargin(30.f, 26.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(620.f).HeightOverride(620.f)[SNew(SBSDraw).Do(Plan)]]
				+ SHorizontalBox::Slot().AutoWidth().Padding(32.f, 0.f, 0.f, 0.f)
				[
					SNew(SBox).WidthOverride(500.f).HeightOverride(620.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[Say(FString(E->Name), Get(38.f, C6, 10), Bright)]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)[Tape.IsEmpty() ? W(SNew(SSpacer)) : W(Button(TEXT("Watch"), [this, Tape, Id = R.Map]() { Watch(Tape, Id); }, true, 120.f, 42.f))]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)[Button(TEXT("Copy today"), [this]() { if (const UBSReports* X = UBSReports::Get(Owner.Get())) { FPlatformApplicationMisc::ClipboardCopy(*X->Lately()); } }, false, 150.f, 42.f)]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Button(TEXT("Copy"), [Q]() { FPlatformApplicationMisc::ClipboardCopy(*Q->Words()); }, Tape.IsEmpty(), 90.f, 42.f)]
						]
						+ SVerticalBox::Slot().FillHeight(1.f)[SNew(SBSDraw).Do(Side)]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
						[
							SNew(SBox).HeightOverride(42.f)
							[
								SNew(SEditableTextBox).Style(&Field()).Font(Get(16.f, B4)).HintText(FText::FromString(TEXT("Feedback"))).MaximumLength(500)
								.OnTextCommitted_Lambda([this, Old = R](const FText& T, ETextCommit::Type How)
								{
									UBSReports* X = UBSReports::Get(Owner.Get());
									const UBSProfile* Me = UBSProfile::Get(Owner.Get());
									if (How == ETextCommit::OnEnter && X && Me && !T.IsEmpty()) { X->RateOld(Me->Name, Old, T.ToString()); Shut(); }
								})
							]
						]
					]
				]
			]
		]);
}

void SBSMenu::Upload()
{
	TArray<uint8> Jpeg;
	FString Problem;
	if (BSFace::Choose(Jpeg, Problem))
	{
		if (UBSProfile* Q = UBSProfile::Get(Owner.Get())) { Q->SetPhoto(Jpeg); }
		if (Owner.IsValid()) { Owner->SendWorn(); }
	}
	FaceWord = Problem;
	Pictures();
}

// ---------------------------------------------------------------- ranked

SBSMenu::W SBSMenu::PageRanked()
{
	UBSProfile* P = UBSProfile::Get(Owner.Get());
	if (!P) { return SNew(SSpacer); }
	FLinearColor Col;
	float Part = 0.f;
	const FString Rank = UBSProfile::RankName(P->Mmr, P->Placed(), &Col, &Part);
	FString First, Rest;
	const FString Mine = Rank.Split(TEXT(" "), &First, &Rest) ? First : Rank;
	const bool bSet = P->Placed();
	if (!bSet) { Part = P->Played / 5.f; }
	const FSlateBrush* Badge = Picture((TEXT("rank_") + Mine).ToLower());
	const FSlateBrush* Glow = Picture(TEXT("glow"));
	const FSlateBrush* Ember = Picture(TEXT("cinder_s"));
	// the next reward, for the line under the rank
	const UBSProfile::FStep* Next = nullptr;
	for (const UBSProfile::FStep& R : UBSProfile::Steps()) { if (!Next && P->Peak < R.At) { Next = &R; } }
	const FString Say_ = !bSet ? FString::Printf(TEXT("Placement match %d of 5"), FMath::Min(P->Played + 1, 5)) : Next ? FString::Printf(TEXT("%d rating.  %d more for %s"), P->Mmr, Next->At - P->Mmr, Next->Rank) : FString::Printf(TEXT("%d rating"), P->Mmr);
	auto Fact = [this](const FString& K, const FString& V) { return SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Say(K, Get(14.f, B4), BSHex(0xa09d92))] + SVerticalBox::Slot().AutoHeight()[Say(V, Get(27.f, C6, 10), Ink)]; };

	TArray<W> Track;
	for (const UBSProfile::FStep& R : UBSProfile::Steps())
	{
		const FBSSkin* S = UBSProfile::Find(R.Skin);
		if (!S) { continue; }
		const FSlateBrush* B = Picture(FString(TEXT("rank_")) + FString(R.Rank).ToLower());
		const FSlateBrush* Pic = Picture(R.Skin);
		const bool bGot = P->CountOf(R.Skin) > 0, bOn = bSet && Mine == R.Rank;
		FLinearColor C;
		UBSProfile::RankName(R.At + 1, true, &C);
		const FString Kind = Title(S->Weapon).ToUpper(), Name = S->Name, Tier = R.Rank, Id = R.Skin;
		const int32 At = R.At;
		Track.Add(SNew(SBox).HeightOverride(216.f)
		[
			SNew(SBSPress).Base(BSHex(0x101214, 0.96f)).Hot(BSHex(0xffffff, 0.03f)).Do([this, Id]() { Click(); Inspect(Id); })
			.Front([=](FBSPen& Q, float Heat)
			{
				const float V = bGot || bOn ? 1.f : FMath::Lerp(0.74f, 1.f, Heat);
				Q.Pic(Glow, -Q.S.X * 0.1f, 26.f, Q.S.X * 1.2f, 150.f, BSFade(C, bGot ? 0.42f : 0.16f + 0.14f * Heat));
				Q.Next();
				Q.Fit(B, 12.f, 9.f, 50.f, 50.f, FLinearColor(V, V, V, 1.f), 1.f);
				Q.Say(Tier, 72.f, 11.f, Get(21.f, C6, 20), BSFade(Bright, V));
				Q.Say(At ? FString::FromInt(At) : FString(TEXT("After placement")), 72.f, 36.f, Get(13.f, B4), BSFade(BSHex(0xb5b1a5), V));
				Q.Fit(Pic, 14.f, 62.f, Q.S.X - 28.f, 92.f, FLinearColor(V, V, V, 1.f));
				Q.Say(Kind, 14.f, 160.f, Get(12.f, C5, 80), BSHex(0x918e82));
				Q.Say(Name, 14.f, 175.f, Get(19.f, C6, 20), BSFade(Ink, V));
				Q.Next();
				if (bGot) { const FSlateFontInfo F = Get(12.f, C6, 80); Q.Box(Q.S.X - 62.f, 2.f, 60.f, 19.f, Sand); Q.Next(); Q.Say(TEXT("YOURS"), Q.S.X - 32.f, 4.f, F, Night, 1); }
				Q.Box(0.f, Q.S.Y - 3.f, Q.S.X, 3.f, bGot ? C : BSFade(C, 0.3f));
				Q.Frame(0.f, 0.f, Q.S.X, Q.S.Y, bOn ? 2.f : 1.f, bOn ? C : BSHex(0xe3dfd3, 0.08f + 0.25f * Heat));
			})[SNew(SSpacer)]
		]);
	}
	const int32 Wins = P->Wins;
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).HeightOverride(236.f)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[SNew(SBSDraw).Do([=](FBSPen& Q) { Q.Box(0.f, 0.f, Q.S.X, Q.S.Y, BSHex(0x111315, 0.94f)); Q.Pic(Glow, -240.f, -Q.S.Y * 0.8f, 960.f, Q.S.Y * 2.6f, BSFade(Col, 0.28f)); Q.Next(); Q.Fit(Badge, 22.f, 8.f, 220.f, 220.f, FLinearColor::White, 1.f); })]
				+ SOverlay::Slot().Padding(276.f, 0.f, 300.f, 0.f).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[Say(Rank, Get(60.f, C6, 10), Bright)]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)[Bar(Part, Col, 10.f)]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 16.f)[Say(Say_, Get(17.f, C5, 20), BSHex(0xcfcabb))]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 54.f, 0.f)[Fact(TEXT("Bots you meet"), UBSProfile::BotWord(P->Mmr))]
						+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 54.f, 0.f)[Fact(TEXT("Won"), FString::Printf(TEXT("%d of %d"), P->Wins, P->Played))]
						+ SHorizontalBox::Slot().AutoWidth()[Fact(TEXT("Highest"), bSet ? FString::FromInt(P->Peak) : FString(TEXT("-")))]
					]
				]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0.f, 0.f, 30.f, 0.f)
				[
					Button(TEXT("PLAY"), [this]()
					{
						if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->PlayMode = UBSAssets::Ranked; if (!FBSMap::IsRanked(X->MapId)) { X->MapId = TEXT("dunes"); Owner->ShowMap(); } }
						Go(Play);
					}, true, 230.f, 88.f)
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight()[Small(TEXT("Rank rewards"))]
		+ SVerticalBox::Slot().AutoHeight()[Grid(Track, 4, 8.f)]
		+ SVerticalBox::Slot().AutoHeight()[Small(TEXT("Ranked wins"))]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).HeightOverride(78.f)[SNew(SBSDraw).Do([=](FBSPen& Q)
			{
				// one line with five marks; it fills as matches are won
				const TArrayView<const UBSProfile::FWins> L = UBSProfile::WinSteps();
				const float X0 = 20.f, Wd = Q.S.X - 100.f, Y = 18.f;
				float Fill = 0.f;
				int32 Was = 0;
				for (int32 I = 0; I < L.Num(); ++I) { Fill += FMath::Clamp(float(Wins - Was) / (L[I].At - Was), 0.f, 1.f) / L.Num(); Was = L[I].At; }
				Q.Box(X0, Y, Wd, 6.f, BSHex(0xffffff, 0.13f));
				Q.Next();
				Q.Box(X0, Y, Wd * Fill, 6.f, Sand);
				Q.Next();
				for (int32 I = 0; I < L.Num(); ++I)
				{
					const float X = X0 + Wd * (I + 1) / L.Num();
					const bool bGot = Wins >= L[I].At;
					Q.Box(X - 8.f, Y - 5.f, 16.f, 16.f, bGot ? SandHot : BSHex(0x2b2d2f));
					Q.Say(FString::Printf(TEXT("%d wins"), L[I].At), X - 14.f, Y + 22.f, Get(17.f, C6, 20), bGot ? Bright : Soft, 2);
					Q.Pic(Ember, X - 4.f, Y + 19.f, 26.f, 26.f, FLinearColor(1.f, 1.f, 1.f, bGot ? 1.f : 0.75f));
					Q.Say(FString::FromInt(L[I].Pays), X + 23.f, Y + 22.f, Get(17.f, C6, 20), BSHex(0xffd9a8, bGot ? 1.f : 0.7f));
				}
			})]
		];
}

/** The last matches, newest first. */
SBSMenu::W SBSMenu::History()
{
	const UBSProfile* P = UBSProfile::Get(Owner.Get());
	TSharedRef<SVerticalBox> L = SNew(SVerticalBox);
	for (const FBSLog& G : P->Log)
	{
		const FBSMap::FEntry* M = FBSMap::Find(G.Map);
		const FLinearColor C = G.Result == TEXT("W") ? Win : G.Result == TEXT("L") ? Loss : BSHex(0x55534b);
		const FString Name = M ? FString(M->Name) : G.Map;
		const FSlateBrush* B = Picture(TEXT("map_") + G.Map);
		const UBSReports* Rs = UBSReports::Get(Owner.Get());
		const FBSReport* Rep = Rs ? Rs->Find(G.Map, G.When) : nullptr;
		const TSharedPtr<FBSReport> Mine = Rep ? MakeShared<FBSReport>(*Rep) : TSharedPtr<FBSReport>();
		L->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 3.f)
		[
			SNew(SBox).HeightOverride(46.f)[SNew(SBSPress).Hot(BSHex(0xffffff, Mine.IsValid() ? 0.06f : 0.f)).Do([this, Mine]() { if (Mine.IsValid()) { Click(); Report(*Mine); } }).Back([=](FBSPen& Q, float)
			{
				Q.Box(0.f, 0.f, Q.S.X, Q.S.Y, BSHex(0x111315, 0.94f));
				Q.Next();
				Q.Box(0.f, 0.f, 4.f, Q.S.Y, C);
				Q.Pic(B, 4.f, 0.f, 82.f, Q.S.Y, FLinearColor(0.8f, 0.8f, 0.8f, 1.f));
				Q.Say(Name, 102.f, 11.f, Get(19.f, C6, 20), Ink);
				Q.Say(G.Mode, Q.S.X * 0.34f, 14.f, Get(14.f, B4), Dim);
				Q.Say(G.Score, Q.S.X * 0.52f, 10.f, Get(21.f, C6, 20), Bright);
				Q.Say(FString::Printf(TEXT("%d kills, %d deaths"), G.Kills, G.Deaths), Q.S.X * 0.63f, 14.f, Get(14.f, B4), Soft);
				if (G.Change) { Q.Say(FString::Printf(TEXT("%+d"), G.Change), Q.S.X * 0.84f, 11.f, Get(19.f, C6, 20), G.Change > 0 ? BSHex(0x7fc79a) : BSHex(0xd0776f)); }
				Q.Say(Ago(G.When), Q.S.X - (Mine.IsValid() ? 36.f : 16.f), 14.f, Get(14.f, B4), Dim, 2);
				if (Mine.IsValid()) { Q.Say(TEXT("\u203A"), Q.S.X - 14.f, 4.f, Get(26.f, C6), Soft, 2); }
			})[SNew(SSpacer)]]
		];
	}
	if (!P->Log.Num())
	{
		L->AddSlot().AutoHeight()[Say(TEXT("No matches yet"), Get(16.f, B4), Dim)];
	}
	return SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Small(TEXT("Matches"))] + SVerticalBox::Slot().FillHeight(1.f)[SNew(SBSRoll).Key(TEXT("log"))[L]];
}

SBSMenu::W SBSMenu::RunsList()
{
	const UBSProfile* P = UBSProfile::Get(Owner.Get());
	TSharedRef<SVerticalBox> L = SNew(SVerticalBox);
	int32 N = 0;
	for (const FBSRun& R : P->Runs)
	{
		++N;
		L->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 3.f)
		[
			SNew(SBox).HeightOverride(46.f)[SNew(SBSDraw).Do([=](FBSPen& Q)
			{
				Q.Box(0.f, 0.f, Q.S.X, Q.S.Y, BSHex(0x111315, 0.94f));
				Q.Next();
				Q.Say(FString::FromInt(N), 18.f, 11.f, Get(19.f, C6), N == 1 ? Sand : Dim);
				Q.Say(FString::Printf(TEXT("Wave %d"), R.Wave), 54.f, 11.f, Get(19.f, C6, 20), Ink);
				Q.Say(FString::Printf(TEXT("%d kills"), R.Kills), Q.S.X * 0.4f, 14.f, Get(14.f, B4), Soft);
				Q.Say(R.With, Q.S.X - 16.f, 14.f, Get(14.f, B4), Dim, 2);
			})]
		];
	}
	if (!N)
	{
		L->AddSlot().AutoHeight()[Say(TEXT("No runs yet"), Get(16.f, B4), Dim)];
	}
	return SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Small(TEXT("Kill House"))] + SVerticalBox::Slot().FillHeight(1.f)[SNew(SBSRoll).Key(TEXT("runs"))[L]];
}

// ---------------------------------------------------------------- settings

SBSMenu::W SBSMenu::PageSettings()
{
	static const TCHAR* Names[] = { TEXT("Controls"), TEXT("Audio"), TEXT("Video"), TEXT("Crosshair"), TEXT("About") };
	TSharedRef<SHorizontalBox> Tabs = SNew(SHorizontalBox);
	for (int32 I = 0; I < UE_ARRAY_COUNT(Names); ++I)
	{
		Tabs->AddSlot().AutoWidth()
		[
			SNew(SBox).WidthOverride(124.f).HeightOverride(44.f)
			[
				SNew(SBSPress).HAlign(HAlign_Center).VAlign(VAlign_Center).Lit(BSFade(Sand, 0.2f)).On(Sub == I).Do([this, I]() { Click(); Sub = I; Go(Settings); })
				[Say(Names[I], Get(18.f, C6, 20), Sub == I ? Bright : Dim)]
			]
		];
	}
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)[Head(TEXT("Settings"), SNew(SSpacer))]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 0.f, 0.f, 30.f)[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(BSHex(0x0a0b0c, 0.6f)).Padding(0.f)[Tabs]]
		+ SVerticalBox::Slot().FillHeight(1.f)[SNew(SBSRoll).Key(FString::Printf(TEXT("set%d"), Sub))[SNew(SBox).HAlign(HAlign_Left)[SNew(SBox).WidthOverride(1240.f)[Sub == 1 ? SetAudio() : Sub == 2 ? SetVideo() : Sub == 3 ? SetCross() : Sub == 4 ? SetAbout() : SetControls()]]]];
}

SBSMenu::W SBSMenu::SetControls()
{
	auto Mouse = [this](float ABSPlayerController::* M) { return [this, M]() { return Owner.IsValid() ? Owner.Get()->*M : 1.f; }; };
	auto SetTo = [this](float ABSPlayerController::* M) { return [this, M](float V) { if (Owner.IsValid()) { Owner.Get()->*M = V; } }; };
	static const TCHAR* Keys[][2] = {
		{ TEXT("W A S D"), TEXT("Move") }, { TEXT("Shift"), TEXT("Walk") }, { TEXT("Space"), TEXT("Jump") },
		{ TEXT("Mouse 1"), TEXT("Shoot, throw") }, { TEXT("Mouse 2"), TEXT("Scope, stab, lob") }, { TEXT("R"), TEXT("Reload") }, { TEXT("F"), TEXT("Inspect") },
		{ TEXT("1 2 3 4"), TEXT("Rifle, pistol, knife, grenades") }, { TEXT("Q"), TEXT("Last weapon") }, { TEXT("E"), TEXT("Pick up, plant, defuse, take over a bot") }, { TEXT("B"), TEXT("Choose weapons") },
		{ TEXT("Mouse 3"), TEXT("Point at something, hold for more") }, { TEXT("T"), TEXT("Write to your team, Tab for everyone") }, { TEXT("Y"), TEXT("Write to a friend") },
		{ TEXT("Tab"), TEXT("Scores") }, { TEXT("M"), TEXT("Other side next round") }, { TEXT("Esc"), TEXT("Menu") } };
	TArray<W> Top_, L;
	Top_.Add(Slide(TEXT("Mouse sensitivity"), Mouse(&ABSPlayerController::Sens), SetTo(&ABSPlayerController::Sens), 0.05f, 4.f));
	Top_.Add(Slide(TEXT("In a scope"), Mouse(&ABSPlayerController::ScopeSens), SetTo(&ABSPlayerController::ScopeSens), 0.1f, 2.f));
	Top_.Add(Choice(TEXT("Mouse wheel"), { TEXT("Switch weapon"), TEXT("Jump") }, [this]() { const UBSAssets* X = UBSAssets::Get(Owner.Get()); return X && X->bWheelJumps ? 1 : 0; }, [this](int32 V) { if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->bWheelJumps = V == 1; } }));
	Top_.Add(Choice(TEXT("Crouch"), { TEXT("Ctrl"), TEXT("C") }, [this]() { const UBSAssets* X = UBSAssets::Get(Owner.Get()); return X && X->bCrouchC ? 1 : 0; }, [this](int32 V) { if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->bCrouchC = V == 1; } }));
	for (const auto& K : Keys)
	{
		L.Add(SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(92.f).HeightOverride(28.f)[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(BSHex(0xffffff, 0.08f)).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0.f)[Say(K[0], Get(14.f, B5), BSHex(0xefece2))]]]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(16.f, 0.f, 0.f, 0.f)[Say(K[1], Get(15.f, B4), BSHex(0xc9c5b8))]);
	}
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Grid(Top_, 3, 28.f)]
		+ SVerticalBox::Slot().AutoHeight()[Small(TEXT("Keys"))]
		+ SVerticalBox::Slot().AutoHeight()[Grid(L, 3, 10.f)];
}

SBSMenu::W SBSMenu::SetAudio()
{
	auto Part = [this](const TCHAR* Name, int32 I) { return Slide(Name, [this, I]() { const UBSAssets* X = UBSAssets::Get(Owner.Get()); return X ? X->Kinds[I] : 1.f; }, [this, I](float V) { if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->Kinds[I] = V; } }, 0.f, 1.f); };
	TArray<W> L;
	L.Add(Slide(TEXT("Everything"), [this]() { const UBSAssets* X = UBSAssets::Get(Owner.Get()); return X ? X->Loudness : 1.f; }, [this](float V) { if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->SetVolume(V); } }, 0.f, 1.f));
	L.Add(Part(TEXT("Weapons"), 0));
	L.Add(Part(TEXT("Footsteps"), 1));
	L.Add(Part(TEXT("Bomb and grenades"), 2));
	L.Add(Part(TEXT("Hits"), 3));
	L.Add(Slide(TEXT("Ambience"), [this]() { const UBSAssets* X = UBSAssets::Get(Owner.Get()); return X ? X->Ambience : 1.f; }, [this](float V) { if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->Ambience = V; } }, 0.f, 1.f));
	L.Add(Part(TEXT("Music"), 4));
	L.Add(Part(TEXT("Menu"), 5));
	return Grid(L, 3, 28.f);
}

SBSMenu::W SBSMenu::SetVideo()
{
	UGameUserSettings* Gs = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	auto Quality = [Gs](int32 (UGameUserSettings::*Get_)() const) { return [Gs, Get_]() { return Gs ? FMath::Clamp((Gs->*Get_)(), 0, 3) : 3; }; };
	auto SetQ = [Gs](void (UGameUserSettings::*Set)(int32)) { return [Gs, Set](int32 V) { if (Gs) { (Gs->*Set)(V); Gs->ApplySettings(false); } }; };
	const TArray<FString> Steps = { TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Epic") };
	TArray<W> A, B;
	A.Add(Choice(TEXT("Window"), { TEXT("Full screen"), TEXT("Window") }, [Gs]() { return Gs && Gs->GetFullscreenMode() == EWindowMode::Windowed ? 1 : 0; }, [Gs](int32 V) { if (Gs) { Gs->SetFullscreenMode(V ? EWindowMode::Windowed : EWindowMode::WindowedFullscreen); Gs->SetScreenResolution(V ? FIntPoint(1600, 900) : Gs->GetDesktopResolution()); Gs->ApplySettings(false); } }));
	A.Add(Choice(TEXT("V-Sync"), { TEXT("Off"), TEXT("On") }, [Gs]() { return Gs && Gs->IsVSyncEnabled() ? 1 : 0; }, [Gs](int32 V) { if (Gs) { Gs->SetVSyncEnabled(V == 1); Gs->ApplySettings(false); } }));
	A.Add(Choice(TEXT("Frame limit"), { TEXT("60"), TEXT("144"), TEXT("240"), TEXT("None") }, [Gs]() { const float F = Gs ? Gs->GetFrameRateLimit() : 0.f; return F < 1.f || F > 250.f ? 3 : F < 100.f ? 0 : F < 200.f ? 1 : 2; }, [Gs](int32 V) { static const float K[] = { 60.f, 144.f, 240.f, 0.f }; if (Gs) { Gs->SetFrameRateLimit(K[V]); Gs->ApplySettings(false); } }));
	A.Add(Slide(TEXT("Field of view"), [this]() { const UBSAssets* X = UBSAssets::Get(Owner.Get()); return X ? X->Fov : 70.f; }, [this](float V) { if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->Fov = FMath::RoundToFloat(V); } }, 60.f, 90.f));
	A.Add(Choice(TEXT("Frame rate and ping"), { TEXT("Hide"), TEXT("Show") }, [this]() { const UBSAssets* X = UBSAssets::Get(Owner.Get()); return X && X->bFps ? 1 : 0; }, [this](int32 V) { if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->bFps = V == 1; } }));
	A.Add(Choice(TEXT("Opening"), { TEXT("Short"), TEXT("Once a day"), TEXT("Full") }, [this]() { const UBSAssets* X = UBSAssets::Get(Owner.Get()); return X ? X->Intro : 1; }, [this](int32 V) { if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->Intro = V; } }));
	B.Add(Choice(TEXT("All graphics"), { TEXT("Competitive"), TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Epic") }, [this, Gs]() { const UBSAssets* X = UBSAssets::Get(Owner.Get()); return X && X->bComp ? 0 : Gs ? Gs->GetOverallScalabilityLevel() + 1 : 4; }, [this, Gs](int32 V)
	{
		UBSAssets* X = UBSAssets::Get(Owner.Get());
		if (X && Gs && V == 0) { X->Competitive(); Gs->ApplySettings(false); return; }
		if (X && Gs && X->bComp) { X->bComp = false; Gs->SetResolutionScaleNormalized(1.f); }
		--V;
		if (Gs) { const float R = Gs->GetResolutionScaleNormalized(); Gs->SetOverallScalabilityLevel(V); Gs->SetResolutionScaleNormalized(R); Gs->ApplySettings(false); } }));
	B.Add(Choice(TEXT("Lighting"), Steps, Quality(&UGameUserSettings::GetGlobalIlluminationQuality), [Gs](int32 V) { if (Gs) { Gs->SetGlobalIlluminationQuality(V); Gs->SetReflectionQuality(V); Gs->ApplySettings(false); } }));
	B.Add(Choice(TEXT("Shadows"), Steps, Quality(&UGameUserSettings::GetShadowQuality), SetQ(&UGameUserSettings::SetShadowQuality)));
	B.Add(Choice(TEXT("Effects"), Steps, Quality(&UGameUserSettings::GetVisualEffectQuality), SetQ(&UGameUserSettings::SetVisualEffectQuality)));
	B.Add(Choice(TEXT("Sharpness"), { TEXT("50%"), TEXT("67%"), TEXT("80%"), TEXT("100%") }, [Gs]() { const float R = Gs ? Gs->GetResolutionScaleNormalized() * 100.f : 67.f; return R < 58.f ? 0 : R < 74.f ? 1 : R < 90.f ? 2 : 3; }, [Gs](int32 V) { static const float K[] = { 0.5f, 0.67f, 0.8f, 1.f }; if (Gs) { Gs->SetResolutionScaleNormalized(K[V]); Gs->ApplySettings(false); } }));
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Grid(A, 3, 28.f)]
		+ SVerticalBox::Slot().AutoHeight()[Small(TEXT("Graphics"))]
		+ SVerticalBox::Slot().AutoHeight()[Grid(B, 3, 28.f)];
}

SBSMenu::W SBSMenu::SetCross()
{
	UBSAssets* As = UBSAssets::Get(Owner.Get());
	if (!As)
	{
		return SNew(SSpacer);
	}
	auto Whole = [this](const TCHAR* Name, int32 FBSCross::* M, int32 Lo, int32 Hi) { return Slide(Name, [this, M]() { const UBSAssets* X = UBSAssets::Get(Owner.Get()); return X ? float(X->Cross.*M) : 0.f; }, [this, M](float V) { if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->Cross.*M = FMath::RoundToInt32(V); } }, float(Lo), float(Hi)); };
	auto Flag = [this](const TCHAR* Name, bool FBSCross::* M) { return Choice(Name, { TEXT("Off"), TEXT("On") }, [this, M]() { const UBSAssets* X = UBSAssets::Get(Owner.Get()); return X && X->Cross.*M ? 1 : 0; }, [this, M](int32 V) { if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->Cross.*M = V == 1; } }); };
	TSharedRef<SHorizontalBox> Paint = SNew(SHorizontalBox);
	static const FColor Cols[] = { FColor(124, 255, 107), FColor(0, 255, 255), FColor(255, 210, 63), FColor(255, 60, 240), FColor(255, 64, 64), FColor(255, 255, 255), FColor(61, 139, 255) };
	for (const FColor& C : Cols)
	{
		Paint->AddSlot().FillWidth(1.f).Padding(0.f, 0.f, 6.f, 0.f)
		[
			SNew(SBox).HeightOverride(34.f)
			[
				SNew(SBSPress).Base(FLinearColor(C)).Do([this, C]() { Click(); if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->Cross.Colour = C; Owner->SaveMouse(); } })
				.Front([this, C](FBSPen& Q, float) { const UBSAssets* X = UBSAssets::Get(Owner.Get()); if (X && X->Cross.Colour.R == C.R && X->Cross.Colour.G == C.G && X->Cross.Colour.B == C.B) { Q.Box(0.f, Q.S.Y - 5.f, Q.S.X, 5.f, Night); Q.Next(); Q.Box(0.f, Q.S.Y - 3.f, Q.S.X, 3.f, Bright); } })
				[SNew(SSpacer)]
			]
		];
	}
	struct FMade { const TCHAR* Name; const TCHAR* Code; };
	static const FMade Made[] = { { TEXT("Classic"), TEXT("BS1-0.8.2.4.1.1.7cff6b.100.0.0.0") }, { TEXT("Small"), TEXT("BS1-0.4.1.1.1.1.00ffff.100.0.0.0") }, { TEXT("Dot"), TEXT("BS1-1.8.3.4.1.1.ff3cf0.100.0.0.0") }, { TEXT("T"), TEXT("BS1-0.6.2.2.1.1.ffd23f.100.0.1.0") }, { TEXT("Circle"), TEXT("BS1-2.10.2.4.1.1.ffffff.100.1.0.0") }, { TEXT("Dynamic"), TEXT("BS1-0.6.2.3.1.1.7cff6b.100.0.0.1") } };
	TArray<W> Sets, L;
	for (const FMade& M : Made)
	{
		const FString Code = M.Code;
		Sets.Add(Button(M.Name, [this, Code]() { if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->Cross.Read(Code); Owner->SaveMouse(); Go(Settings); } }, false, 120.f, 40.f));
	}
	L.Add(Whole(TEXT("Length"), &FBSCross::Len, 0, 20));
	L.Add(Whole(TEXT("Thickness"), &FBSCross::Thick, 1, 6));
	L.Add(Whole(TEXT("Gap"), &FBSCross::Gap, 0, 12));
	L.Add(Whole(TEXT("Opacity"), &FBSCross::Alpha, 10, 100));
	L.Add(Flag(TEXT("Outline"), &FBSCross::bEdge));
	L.Add(Flag(TEXT("Centre dot"), &FBSCross::bDot));
	L.Add(Flag(TEXT("No top line"), &FBSCross::bT));
	L.Add(Flag(TEXT("Opens as you move"), &FBSCross::bOpens));
	TSharedPtr<SEditableTextBox> Box;
	W Right = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 10.f, 0.f)[SNew(SBox).HeightOverride(190.f)[SNew(SCross).Owner(Owner).K(1.f).Back(FLinearColor(0.32f, 0.27f, 0.19f))]]
			+ SHorizontalBox::Slot().FillWidth(1.f)[SNew(SBox).HeightOverride(190.f)[SNew(SCross).Owner(Owner).K(4.f).Back(FLinearColor(0.05f, 0.055f, 0.06f))]]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 18.f)[Paint]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[Grid(Sets, 3, 8.f)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
		[
			SNew(SBox).HeightOverride(42.f)
			[
				SAssignNew(Box, SEditableTextBox).Style(&Field()).Font(Get(15.f, B5)).HintText(FText::FromString(TEXT("Share code"))).Text(FText::FromString(As->Cross.Code()))
				.OnTextCommitted_Lambda([this](const FText& T, ETextCommit::Type How) { UBSAssets* X = UBSAssets::Get(Owner.Get()); if (X && How == ETextCommit::OnEnter && X->Cross.Read(T.ToString())) { Owner->SaveMouse(); Go(Settings); } })
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)[Button(TEXT("Copy code"), [this, Box]() { if (const UBSAssets* X = UBSAssets::Get(Owner.Get())) { const FString C = X->Cross.Code(); Box->SetText(FText::FromString(C)); FPlatformApplicationMisc::ClipboardCopy(*C); } }, false, 150.f, 42.f)]
			+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Use code"), [this, Box]() { UBSAssets* X = UBSAssets::Get(Owner.Get()); if (X && X->Cross.Read(Box->GetText().ToString())) { Owner->SaveMouse(); Go(Settings); } }, false, 150.f, 42.f)]
		];
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.25f).Padding(0.f, 0.f, 44.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Choice(FString(), { TEXT("Classic"), TEXT("Dot"), TEXT("Circle") }, [this]() { const UBSAssets* X = UBSAssets::Get(Owner.Get()); return X ? X->Cross.Style : 0; }, [this](int32 V) { if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->Cross.Style = V; } })]
			+ SVerticalBox::Slot().AutoHeight()[Grid(L, 2, 28.f)]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f)[Right];
}

SBSMenu::W SBSMenu::SetAbout()
{
	const TCHAR* Text = TEXT("Sounds: The Free Firearm Sound Library (CC0). \"Oculus Audio Pack 01\" by Oculus VR, LLC, licensed under CC BY 4.0 (creativecommons.org/licenses/by/4.0), edited. Kenney and other CC0 packs.\n\nSurfaces, skies and scanned props: Poly Haven (CC0).\n\nLetters: Barlow by Jeremy Tribby, SIL Open Font License 1.1.\n\nMade with Unreal Engine. Unreal is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal Engine, Copyright 1998 - 2026, Epic Games, Inc. All rights reserved.");
	return SNew(SBox).WidthOverride(900.f).HAlign(HAlign_Left)[SNew(SBox).WidthOverride(900.f)[Wrap(FString(TEXT("Version ")) + UBSUpdate::Mine() + TEXT("\n\n") + Text, Get(16.f, B4), Soft)]];
}

// ---------------------------------------------------------------- starting and joining

void SBSMenu::Start(bool bHost)
{
	TWeakObjectPtr<ABSPlayerController> Who = Owner;
	auto Open = [Who, bHost](bool bEpic)
	{
		if (UBSAssets* X = UBSAssets::Get(Who.Get()))
		{
			X->bInMatch = !bHost; // a host waits in the lobby first
			X->bHosting = X->bLobby = bHost;
			X->MenuTab = Play;
			X->LastProblem.Empty();
			GConfig->SetString(TEXT("BlockStrike"), TEXT("Map"), *X->MapId, BSSave::Ini());
			GConfig->SetInt(TEXT("BlockStrike"), TEXT("Mode"), X->PlayMode, BSSave::Ini());
			GConfig->SetInt(TEXT("BlockStrike"), TEXT("Mission"), X->Mission, BSSave::Ini());
			GConfig->SetInt(TEXT("BlockStrike"), TEXT("Level"), X->Level, BSSave::Ini());
			GConfig->Flush(false, BSSave::Ini());
const UBSProfile* P = UBSProfile::Get(Who.Get());
			UGameplayStatics::OpenLevel(Who.Get(), TEXT("/Game/BS/Maps/Arena"), true, X->Options(P ? P->Mmr : 1000) + (!bHost ? TEXT("") : bEpic ? TEXT("?bslobby=1?listen") : TEXT("?bslobby=1?listen?bUseIPSockets")));
		}
	};
	UBSOnline* On = UBSOnline::Get(Owner.Get());
	if (bHost && On && On->HasKeys())
	{
		// Epic first; if that fails the game still opens for people who can reach this PC directly
		On->Host(Open);
	}
	else
	{
		Open(false);
	}
}

void SBSMenu::Join()
{
	JoinCode(Address.IsValid() ? Address->GetText().ToString().TrimStartAndEnd() : FString());
}

void SBSMenu::JoinCode(const FString& Where)
{
	UBSAssets* X = UBSAssets::Get(Owner.Get());
	if (!X || Where.IsEmpty())
	{
		return;
	}
	GConfig->SetString(TEXT("BlockStrike"), TEXT("LastAddress"), *Where, BSSave::Ini());
	GConfig->Flush(false, BSSave::Ini());
	TWeakObjectPtr<ABSPlayerController> Who = Owner;
	auto Go = [Who, Where](const FString& To)
	{
		UBSAssets* Y = UBSAssets::Get(Who.Get());
		if (Y)
		{
			if (UBSOnline* Mine = UBSOnline::Get(Who.Get()); Mine && Y->bHosting) { Mine->StopHosting(); }
			Y->bInMatch = Y->bHosting = false;
			Y->bLobby = true;
			Y->MenuTab = Play;
			Y->LastProblem = TEXT("Connecting...");
			Y->Went = Where;
			Who->ClientTravel(To + TEXT("?bsseat=") + UBSAssets::MySeat(), TRAVEL_Absolute);
		}
	};
	if (Where.Contains(TEXT(".")) || Where.Contains(TEXT(":")))
	{
		Go(Where); // a plain address
		return;
	}
	UBSOnline* On = UBSOnline::Get(Owner.Get());
	if (!On || !On->HasKeys())
	{
		X->LastProblem = TEXT("Codes need the Epic keys.");
		return;
	}
	On->Join(Where, [Who, Go, Where](bool bOk, FString To)
	{
		if (bOk)
		{
			Go(To);
		}
		else if (UBSAssets* Y = UBSAssets::Get(Who.Get()))
		{
			Y->LastProblem = To;
			if (Where == Y->BackTo && To.StartsWith(TEXT("No game")))
			{
				Y->LastProblem = TEXT("That match is over.");
				Y->WayBack(FString(), FString());
			}
		}
	});
}

void SBSMenu::FindMyAddress()
{
	TWeakObjectPtr<UBSAssets> Weak = UBSAssets::Get(Owner.Get());
	if (!Weak.IsValid() || !Weak->PublicIP.IsEmpty())
	{
		return;
	}
	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Rq = FHttpModule::Get().CreateRequest();
	Rq->SetURL(TEXT("https://api.ipify.org"));
	Rq->SetVerb(TEXT("GET"));
	Rq->OnProcessRequestComplete().BindLambda([Weak](FHttpRequestPtr, FHttpResponsePtr Rs, bool bOk)
	{
		if (Weak.IsValid())
		{
			Weak->PublicIP = bOk && Rs.IsValid() && Rs->GetResponseCode() == 200 ? Rs->GetContentAsString().Left(45) : FString(TEXT("could not be found"));
		}
	});
	Rq->ProcessRequest();
}
