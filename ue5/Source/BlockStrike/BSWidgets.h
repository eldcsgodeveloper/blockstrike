#pragma once

#include "CoreMinimal.h"
#include "BSFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"

/** Colours as a web page writes them. */
inline FLinearColor BSHex(uint32 Rgb, float A = 1.f) { FLinearColor C(FColor((Rgb >> 16) & 255, (Rgb >> 8) & 255, Rgb & 255)); C.A = A; return C; }
inline FLinearColor BSFade(FLinearColor C, float A) { C.A *= A; return C; }
/** Between two colours, by eye and not by light. */
inline FLinearColor BSMix(const FLinearColor& A, const FLinearColor& B, float K) { FLinearColor R = A + (B - A) * K; return R; }

/** The slope of the line through the game's name, in radians: every cut in the menu follows it. */
constexpr float BSTilt = -0.0593412f;

/** Draws on a widget in its own pixels. */
struct FBSPen
{
	const FGeometry& G;
	FSlateWindowElementList& Out;
	int32& Layer;
	FVector2f S;
	float Alpha = 1.f;

	static const FSlateBrush* White() { return FCoreStyle::Get().GetBrush("GenericWhiteBox"); }
	void Box(float X, float Y, float W, float H, const FLinearColor& C) { if (W > 0.f && H > 0.f && C.A > 0.f) { FSlateDrawElement::MakeBox(Out, Layer, G.ToPaintGeometry(FVector2f(W, H), FSlateLayoutTransform(FVector2f(X, Y))), White(), ESlateDrawEffect::None, BSFade(C, Alpha)); } }
	void Pic(const FSlateBrush* B, float X, float Y, float W, float H, const FLinearColor& C = FLinearColor::White) { if (B && W > 0.f && H > 0.f && C.A > 0.f) { FSlateDrawElement::MakeBox(Out, Layer, G.ToPaintGeometry(FVector2f(W, H), FSlateLayoutTransform(FVector2f(X, Y))), B, ESlateDrawEffect::None, BSFade(C, Alpha)); } }
	/** As much of the picture as fits, without stretching it. */
	/** Pictures of things are twice as wide as high, medals are square; the textures themselves don't always say. */
	void Fit(const FSlateBrush* B, float X, float Y, float W, float H, const FLinearColor& C = FLinearColor::White, float Shape = 0.f)
	{
		// weapons are twice as wide as high; stickers and faces are square and marked so
		if (Shape <= 0.f) { Shape = B && B->ImageSize.X == 1.f ? 1.f : 2.f; }
		const float Iw = FMath::Min(W, H * Shape), Ih = Iw / Shape;
		Pic(B, X + (W - Iw) * 0.5f, Y + (H - Ih) * 0.5f, Iw, Ih, C);
	}
	/** From one colour to another, across or down. */
	void Ramp(float X, float Y, float W, float H, const FLinearColor& A, const FLinearColor& B, bool bAcross)
	{
		TArray<FSlateGradientStop> L;
		L.Add(FSlateGradientStop(FVector2f(0.f, 0.f), BSFade(A, Alpha)));
		L.Add(FSlateGradientStop(FVector2f(W, H), BSFade(B, Alpha)));
		FSlateDrawElement::MakeGradient(Out, Layer, G.ToPaintGeometry(FVector2f(W, H), FSlateLayoutTransform(FVector2f(X, Y))), MoveTemp(L), bAcross ? Orient_Vertical : Orient_Horizontal, ESlateDrawEffect::None);
	}
	void Frame(float X, float Y, float W, float H, float T, const FLinearColor& C) { Box(X, Y, W, T, C); Box(X, Y + H - T, W, T, C); Box(X, Y + T, T, H - 2.f * T, C); Box(X + W - T, Y + T, T, H - 2.f * T, C); }
	float Wide(const FString& T, const FSlateFontInfo& F) const { return float(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(T, F).X); }
	/** Align: 0 left, 1 middle, 2 right. */
	void Say(const FString& T, float X, float Y, const FSlateFontInfo& F, const FLinearColor& C, int32 Align = 0)
	{
		const float W = Align ? Wide(T, F) : 0.f;
		FSlateDrawElement::MakeText(Out, Layer, G.ToPaintGeometry(FVector2f(4000.f, 200.f), FSlateLayoutTransform(FVector2f(X - W * 0.5f * Align, Y))), T, F, ESlateDrawEffect::None, BSFade(C, Alpha));
	}
	/** A smooth line at any slope. */
	void Slash(float X0, float Y0, float X1, float Y1, float T, const FLinearColor& C)
	{
		TArray<FVector2f> L;
		L.Add(FVector2f(X0, Y0)); L.Add(FVector2f(X1, Y1));
		FSlateDrawElement::MakeLines(Out, Layer, G.ToPaintGeometry(), MoveTemp(L), ESlateDrawEffect::None, BSFade(C, Alpha), true, T);
	}
	/** Letters drawn at another size without making new ones: they can grow smoothly. */
	void SayScaled(const FString& T, float X, float Y, float K, const FSlateFontInfo& F, const FLinearColor& C)
	{
		FSlateDrawElement::MakeText(Out, Layer, G.ToPaintGeometry(FVector2f(4000.f, 200.f), FSlateLayoutTransform(K, FVector2f(X, Y))), T, F, ESlateDrawEffect::None, BSFade(C, Alpha));
	}
	/** Everything above or below the scar's line through (X, Y): the cut that opens and closes the screen. */
	void Half(float X, float Y, float Gap, bool bUpper, const FLinearColor& C)
	{
		const float W = S.X * 1.5f, H = S.Y * 1.3f;
		const FVector2f At(X - W * 0.5f, bUpper ? Y - Gap - H : Y + Gap);
		FSlateDrawElement::MakeRotatedBox(Out, Layer, G.ToPaintGeometry(FVector2f(W, H), FSlateLayoutTransform(At)), White(), ESlateDrawEffect::None, BSTilt, TOptional<FVector2D>(FVector2D(W * 0.5f, bUpper ? H + Gap : -Gap)), FSlateDrawElement::RelativeToElement, BSFade(C, Alpha));
	}
	void Next() { ++Layer; }
};

/** A drawing. */
class SBSDraw : public SLeafWidget
{
public:
	typedef TFunction<void(FBSPen&)> FDo;
	SLATE_BEGIN_ARGS(SBSDraw) : _Size(FVector2D(10.f, 10.f)) { _Visibility = EVisibility::HitTestInvisible; }
		SLATE_ARGUMENT(FDo, Do)
		SLATE_ARGUMENT(FVector2D, Size)
	SLATE_END_ARGS()
	void Construct(const FArguments& A) { Do = A._Do; Size = A._Size; }
	virtual FVector2D ComputeDesiredSize(float) const override { return Size; }
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& St, bool) const override
	{
		FBSPen P{ G, Out, Layer, FVector2f(G.GetLocalSize()), St.GetColorAndOpacityTint().A };
		if (Do) { Do(P); }
		return Layer + 1;
	}
private:
	FDo Do;
	FVector2D Size;
};

/** Anything that can be pressed: it warms up under the mouse, gives a little when pressed, and can carry a line and a glow. */
class SBSPress : public SCompoundWidget
{
public:
	typedef TFunction<void()> FDo;
	typedef TFunction<void(FBSPen&, float)> FBack;
	SLATE_BEGIN_ARGS(SBSPress) : _Base(FLinearColor::Transparent), _Hot(BSHex(0xffffff, 0.06f)), _Lit(FLinearColor::Transparent), _On(false), _Lift(0.f), _Pad(FMargin(0.f)), _HAlign(HAlign_Fill), _VAlign(VAlign_Fill) {}
		SLATE_ARGUMENT(FDo, Do)
		/** Its colour at rest, what is laid over it under the mouse, and what when it is the chosen one. */
		SLATE_ARGUMENT(FLinearColor, Base)
		SLATE_ARGUMENT(FLinearColor, Hot)
		SLATE_ARGUMENT(FLinearColor, Lit)
		SLATE_ATTRIBUTE(bool, On)
		/** Drawn behind and in front of the content; the number is how warm it is. */
		SLATE_ARGUMENT(FBack, Back)
		SLATE_ARGUMENT(FBack, Front)
		SLATE_ARGUMENT(float, Lift)
		SLATE_ARGUMENT(FMargin, Pad)
		SLATE_ARGUMENT(EHorizontalAlignment, HAlign)
		SLATE_ARGUMENT(EVerticalAlignment, VAlign)
		SLATE_DEFAULT_SLOT(FArguments, Content)
	SLATE_END_ARGS()
	void Construct(const FArguments& A)
	{
		Do = A._Do; Base = A._Base; Hot = A._Hot; Lit = A._Lit; On = A._On; Back = A._Back; Front = A._Front; Lift = A._Lift;
		SetCursor(EMouseCursor::Hand);
		SetCanTick(true);
		SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		ChildSlot.HAlign(A._HAlign).VAlign(A._VAlign).Padding(A._Pad)[A._Content.Widget];
	}
	float Warm() const { return Heat; }
	virtual void Tick(const FGeometry&, const double, const float Dt) override
	{
		const bool bCan = IsEnabled();
		Heat = FMath::FInterpTo(Heat, bCan && IsHovered() ? 1.f : 0.f, FMath::Min(Dt, 0.05f), 16.f);
		Push = FMath::FInterpTo(Push, bDown && IsHovered() ? 1.f : 0.f, FMath::Min(Dt, 0.05f), 28.f);
		SetRenderTransform(Push > 0.004f ? TOptional<FSlateRenderTransform>(FSlateRenderTransform(1.f - 0.02f * Push)) : TOptional<FSlateRenderTransform>());
		if (Lift != 0.f) { Invalidate(EInvalidateWidgetReason::Layout); }
	}
	virtual void OnArrangeChildren(const FGeometry& G, FArrangedChildren& Out) const override
	{
		FArrangedChildren In(Out.GetFilter());
		SCompoundWidget::OnArrangeChildren(G, In);
		for (int32 I = 0; I < In.Num(); ++I)
		{
			const FArrangedWidget& W = In[I];
			Out.AddWidget(Lift == 0.f || Heat < 0.004f ? W : G.MakeChild(W.Widget, FVector2f(W.Geometry.GetLocalSize()), FSlateLayoutTransform(FVector2f(G.AbsoluteToLocal(W.Geometry.GetAbsolutePosition())) - FVector2f(0.f, Lift * Heat))));
		}
	}
	virtual int32 OnPaint(const FPaintArgs& A, const FGeometry& G, const FSlateRect& R, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& St, bool bOn) const override
	{
		const bool bCan = IsEnabled() && bOn;
		FBSPen P{ G, Out, Layer, FVector2f(G.GetLocalSize()), St.GetColorAndOpacityTint().A * (bCan ? 1.f : 0.45f) };
		P.Box(0.f, 0.f, P.S.X, P.S.Y, Base);
		if (Back) { P.Next(); Back(P, Heat); }
		P.Next();
		P.Box(0.f, 0.f, P.S.X, P.S.Y, BSFade(Hot, Heat));
		if (On.Get()) { P.Box(0.f, 0.f, P.S.X, P.S.Y, Lit); }
		FWidgetStyle In(St);
		if (!bCan) { In.BlendOpacity(0.5f); }
		Layer = SCompoundWidget::OnPaint(A, G, R, Out, Layer + 1, In, bOn) + 1;
		if (Front) { FBSPen Q{ G, Out, Layer, FVector2f(G.GetLocalSize()), St.GetColorAndOpacityTint().A }; Front(Q, Heat); }
		return Layer + 1;
	}
	virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent& E) override
	{
		if (E.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
		bDown = true;
		return FReply::Handled().CaptureMouse(SharedThis(this));
	}
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& G, const FPointerEvent& E) override { return OnMouseButtonDown(G, E); }
	virtual FReply OnMouseButtonUp(const FGeometry& G, const FPointerEvent& E) override
	{
		if (!bDown) { return FReply::Unhandled(); }
		bDown = false;
		if (IsEnabled() && Do && G.IsUnderLocation(E.GetScreenSpacePosition()))
		{
			// what it does may well take this button off the page
			TSharedRef<SWidget> Keep = AsShared();
			FDo Now = Do;
			Now();
		}
		return FReply::Handled().ReleaseMouseCapture();
	}
	virtual void OnMouseCaptureLost(const FCaptureLostEvent&) override { bDown = false; }
private:
	FDo Do;
	FLinearColor Base, Hot, Lit;
	TAttribute<bool> On;
	FBack Back, Front;
	float Heat = 0.f, Push = 0.f, Lift = 0.f;
	bool bDown = false;
};

/** A page that rolls smoothly with the wheel, remembers where it was, and shows a thin line when there is more. */
class SBSRoll : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBSRoll) {}
		SLATE_ARGUMENT(FString, Key)
		SLATE_DEFAULT_SLOT(FArguments, Content)
	SLATE_END_ARGS()
	static TMap<FString, float>& Places() { static TMap<FString, float> M; return M; }
	void Construct(const FArguments& A)
	{
		Key = A._Key;
		At = Goal = Places().FindRef(Key);
		SetClipping(EWidgetClipping::ClipToBounds);
		SetCanTick(true);
		ChildSlot[A._Content.Widget];
	}
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(ChildSlot.GetWidget()->GetDesiredSize()); }
	virtual void OnArrangeChildren(const FGeometry& G, FArrangedChildren& Out) const override
	{
		const TSharedRef<SWidget>& W = ChildSlot.GetWidget();
		const float H = FMath::Max(float(W->GetDesiredSize().Y), float(G.GetLocalSize().Y));
		Out.AddWidget(G.MakeChild(W, FVector2f(float(G.GetLocalSize().X) - 16.f, H), FSlateLayoutTransform(FVector2f(0.f, -FMath::RoundToFloat(At)))));
	}
	virtual void Tick(const FGeometry& G, const double, const float Dt) override
	{
		Room = FMath::Max(0.f, float(ChildSlot.GetWidget()->GetDesiredSize().Y) - float(G.GetLocalSize().Y));
		if (++Age > 3) { Goal = FMath::Clamp(Goal, 0.f, Room); } // the first frames don't know their height yet
		const float Was = At;
		At = FMath::Abs(Goal - At) < 0.5f ? Goal : FMath::Lerp(At, Goal, 1.f - FMath::Exp(-FMath::Min(Dt, 0.05f) * 16.f));
		if (At != Was) { Invalidate(EInvalidateWidgetReason::Layout); }
		if (!Key.IsEmpty() && Age > 3) { Places().Add(Key, Goal); }
	}
	virtual FReply OnMouseWheel(const FGeometry&, const FPointerEvent& E) override
	{
		if (Room <= 0.f) { return FReply::Unhandled(); }
		Goal = FMath::Clamp(Goal - E.GetWheelDelta() * 150.f, 0.f, Room);
		return FReply::Handled();
	}
	virtual int32 OnPaint(const FPaintArgs& A, const FGeometry& G, const FSlateRect& R, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& S, bool bOn) const override
	{
		int32 Top = SCompoundWidget::OnPaint(A, G, R, Out, Layer, S, bOn) + 1;
		if (Room > 1.f)
		{
			FBSPen P{ G, Out, Top, FVector2f(G.GetLocalSize()), S.GetColorAndOpacityTint().A };
			const float H = P.S.Y, L = FMath::Max(40.f, H * H / (H + Room));
			P.Box(P.S.X - 4.f, 0.f, 3.f, H, BSHex(0xffffff, 0.05f));
			P.Box(P.S.X - 4.f, (H - L) * FMath::Clamp(At / Room, 0.f, 1.f), 3.f, L, BSHex(0xdca548, 0.75f));
		}
		return Top + 1;
	}
private:
	FString Key;
	float At = 0.f, Goal = 0.f, Room = 0.f;
	int32 Age = 0;
};

/** A slider: a thin line and a round handle. */
class SBSLine : public SLeafWidget
{
public:
	typedef TFunction<float()> FGet;
	typedef TFunction<void(float)> FSet;
	typedef TFunction<void()> FDone;
	SLATE_BEGIN_ARGS(SBSLine) : _Lo(0.f), _Hi(1.f) {}
		SLATE_ARGUMENT(FGet, Get)
		SLATE_ARGUMENT(FSet, Set)
		SLATE_ARGUMENT(FDone, Done)
		SLATE_ARGUMENT(float, Lo)
		SLATE_ARGUMENT(float, Hi)
	SLATE_END_ARGS()
	void Construct(const FArguments& A) { Get = A._Get; Set = A._Set; Done = A._Done; Lo = A._Lo; Hi = A._Hi; SetCursor(EMouseCursor::Hand); }
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(200.f, 26.f); }
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& S, bool) const override
	{
		static const FSlateRoundedBoxBrush Dot(FLinearColor::White, 9.f);
		FBSPen P{ G, Out, Layer, FVector2f(G.GetLocalSize()), S.GetColorAndOpacityTint().A };
		const float K = FMath::Clamp((Get() - Lo) / FMath::Max(1e-4f, Hi - Lo), 0.f, 1.f), X = 9.f + (P.S.X - 18.f) * K, Y = P.S.Y * 0.5f, R = HasMouseCapture() || IsHovered() ? 9.f : 7.f;
		P.Box(0.f, Y - 2.f, P.S.X, 4.f, BSHex(0xffffff, 0.14f));
		P.Box(0.f, Y - 2.f, X, 4.f, BSHex(0xdca548));
		P.Next();
		P.Pic(&Dot, X - R, Y - R, R * 2.f, R * 2.f, BSHex(0xf2c777));
		return Layer + 1;
	}
	virtual FReply OnMouseButtonDown(const FGeometry& G, const FPointerEvent& E) override { if (E.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); } To(G, E); return FReply::Handled().CaptureMouse(SharedThis(this)); }
	virtual FReply OnMouseMove(const FGeometry& G, const FPointerEvent& E) override { if (!HasMouseCapture()) { return FReply::Unhandled(); } To(G, E); return FReply::Handled(); }
	virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent&) override { if (!HasMouseCapture()) { return FReply::Unhandled(); } if (Done) { Done(); } return FReply::Handled().ReleaseMouseCapture(); }
private:
	void To(const FGeometry& G, const FPointerEvent& E) { const FVector2f L(G.AbsoluteToLocal(E.GetScreenSpacePosition())); Set(FMath::Lerp(Lo, Hi, FMath::Clamp((L.X - 9.f) / FMath::Max(1.f, float(G.GetLocalSize().X) - 18.f), 0.f, 1.f))); Invalidate(EInvalidateWidgetReason::Paint); }
	FGet Get;
	FSet Set;
	FDone Done;
	float Lo = 0.f, Hi = 1.f;
};
