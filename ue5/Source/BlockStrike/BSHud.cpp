#include "BSGame.h"
#include "BSAssets.h"
#include "BSCharacter.h"
#include "BSFont.h"
#include "BSKillCam.h"
#include "BSDemo.h"
#include "BSGuns.h"
#include "BSNade.h"
#include "BSOnline.h"
#include "BSProfile.h"
#include "BSReport.h"
#include "BSFriends.h"
#include "BSWorld.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "TextureResource.h"

using namespace BSFont;

namespace
{
	FLinearColor Hx(uint32 Rgb, float A = 1.f) { FLinearColor C(FColor((Rgb >> 16) & 255, (Rgb >> 8) & 255, Rgb & 255)); C.A = A; return C; }
	// the browser game's own colours: white type straight on the picture, one brass accent, colour only where it means something
	const FLinearColor Ink = Hx(0xe3dfd3), Pale = Hx(0xc4c0b4), Dim = Hx(0x9b978b), Sand = Hx(0xd9a066), Steel = Hx(0x86a9d2), Red = Hx(0xd8503f), Green = Hx(0x7fd08a), Gold = Hx(0xc8b06a);
	FLinearColor A_(FLinearColor C, float A) { C.A *= A; return C; }
	const FLinearColor& Side(int32 Team) { return Team == 1 ? Steel : Sand; }
	/** Slate measures letters in points; this gives the font whose capitals fill Px pixels. */
	FSlateFontInfo Face(float Px, bool bBold) { return Get(Px, bBold ? C6 : C5, 25); }
	FString Upper(const FString& S) { return S.ToUpper(); }
}

float ABSHUD::Wide(const FString& S, float Px, bool bBold) const
{
	return S.IsEmpty() || !FSlateApplication::IsInitialized() ? 0.f : float(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(S, Face(Px * U, bBold)).X);
}

float ABSHUD::Say(const FString& S, float X, float Y, const FLinearColor& C, float Px, int32 Align, bool bBold)
{
	return Text(S, X, Y, C, Face(Px * U, bBold), Align);
}

float ABSHUD::Text(const FString& S, float X, float Y, const FLinearColor& C, const FSlateFontInfo& F, int32 Align)
{
	if (S.IsEmpty() || C.A <= 0.01f || !FSlateApplication::IsInitialized())
	{
		return 0.f;
	}
	const TSharedRef<FSlateFontMeasure> Rule = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	static UFont* Runtime = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	auto Put = [&](const FString& Q, float Px)
	{
		FCanvasTextItem T(FVector2D(FMath::RoundToFloat(Px), FMath::RoundToFloat(Y)), FText::FromString(Q), Runtime, C);
		T.SlateFontInfo = F; // the font only says "draw these letters as they come"; this is the face
		T.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.8f * C.A), FVector2D(0.7f, 1.f) * FMath::Max(1.f, 1.3f * U));
		Canvas->DrawItem(T);
	};
	const float Lead = Align == 1 ? 0.5f : Align == 2 ? 1.f : 0.f;
	if (F.LetterSpacing < 60)
	{
		const float W = float(Rule->Measure(S, F).X);
		Put(S, X - W * Lead);
		return W;
	}
	// set wide: the canvas doesn't know about room between letters, so they go down one at a time
	FSlateFontInfo One = F;
	One.LetterSpacing = 0;
	const float Gap = F.Size / 0.75f * F.LetterSpacing / 1000.f;
	TArray<float, TInlineAllocator<48>> Wd;
	float W = -Gap;
	for (int32 I = 0; I < S.Len(); ++I) { Wd.Add(float(Rule->Measure(S.Mid(I, 1), One).X)); W += Wd.Last() + Gap; }
	float Px = X - W * Lead;
	for (int32 I = 0; I < S.Len(); ++I) { if (S[I] != TEXT(' ')) { Put(S.Mid(I, 1), Px); } Px += Wd[I] + Gap; }
	return W;
}

float ABSHUD::Icon(const FString& Name, float X, float Y, float H, const FLinearColor& C, int32 Align)
{
	UBSAssets* As = UBSAssets::Get(this);
	const FSlateBrush* B = As ? As->Picture(TEXT("ic_") + Name) : nullptr;
	UTexture2D* T = B ? Cast<UTexture2D>(B->GetResourceObject()) : nullptr;
	if (!T || !T->GetResource())
	{
		return 0.f;
	}
	const float W = H * T->GetSizeX() / FMath::Max(1, T->GetSizeY());
	X -= W * (Align == 1 ? 0.5f : Align == 2 ? 1.f : 0.f);
	FCanvasTileItem Under(FVector2D(X + 1.2f * U, Y + 1.2f * U), T->GetResource(), FVector2D(W, H), FLinearColor(0.f, 0.f, 0.f, 0.7f * C.A));
	Under.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Under);
	FCanvasTileItem I(FVector2D(X, Y), T->GetResource(), FVector2D(W, H), C);
	I.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(I);
	return W;
}

void ABSHUD::Plate(float X, float Y, float W, float H, float A)
{
	DrawRect(Hx(0x090a08, A), X, Y, W, H);
}

/** From one colour to another. */
void ABSHUD::Ramp(float X, float Y, float W, float H, const FLinearColor& A, const FLinearColor& B, bool bAcross)
{
	FCanvasUVTri T[2];
	const FVector2D P[4] = { FVector2D(X, Y), FVector2D(X + W, Y), FVector2D(X + W, Y + H), FVector2D(X, Y + H) };
	const FLinearColor C[4] = { A, bAcross ? B : A, B, bAcross ? A : B };
	T[0].V0_Pos = P[0]; T[0].V1_Pos = P[1]; T[0].V2_Pos = P[2]; T[0].V0_Color = C[0]; T[0].V1_Color = C[1]; T[0].V2_Color = C[2];
	T[1].V0_Pos = P[0]; T[1].V1_Pos = P[2]; T[1].V2_Pos = P[3]; T[1].V0_Color = C[0]; T[1].V1_Color = C[2]; T[1].V2_Color = C[3];
	FCanvasTriangleItem I(TArray<FCanvasUVTri>{ T[0], T[1] }, GWhiteTexture);
	I.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(I);
}

void ABSHUD::Dot(float X, float Y, float R, const FLinearColor& C)
{
	Canvas->K2_DrawPolygon(nullptr, FVector2D(X, Y), FVector2D(R + 1.3f * U, R + 1.3f * U), 16, FLinearColor(0.f, 0.f, 0.f, 0.85f * C.A));
	Canvas->K2_DrawPolygon(nullptr, FVector2D(X, Y), FVector2D(R, R), 16, C);
}

/** A small man: how many are still standing. */
void ABSHUD::Show_(const FSlateBrush* B, float X, float Y, float W, float H, const FLinearColor& C)
{
	UTexture2D* T = B ? Cast<UTexture2D>(B->GetResourceObject()) : nullptr;
	if (!T || !T->GetResource()) { return; }
	FCanvasTileItem Q(FVector2D(X, Y), T->GetResource(), FVector2D(W, H), C);
	Q.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Q);
}

void ABSHUD::Portrait(const ABSPlayerState* S, float X, float Y, float Size, float Alpha)
{
	UBSAssets* As = UBSAssets::Get(this);
	DrawRect(Hx(0x14161a, 0.86f * FMath::Max(Alpha, 0.55f)), X, Y, Size, Size);
	if (!As || !S) { return; }
	const bool bPhoto = S->Finish(TEXT("pic")) == TEXT("photo") && S->Photo().Num();
	const float In = bPhoto ? 0.f : Size * 0.06f;
	Show_(As->FaceOf(S), X + In, Y + In, Size - In * 2.f, Size - In * 2.f, FLinearColor(1.f, 1.f, 1.f, Alpha));
}

void ABSHUD::Man(float X, float Y, float H, const FLinearColor& C)
{
	const float R = H * 0.2f, W = H * 0.3f;
	Canvas->K2_DrawPolygon(nullptr, FVector2D(X, Y + R), FVector2D(R, R * 1.1f), 14, C);
	auto Tri = [&](FVector2D A, FVector2D B, FVector2D D) { FCanvasTriangleItem T(A, B, D, GWhiteTexture); T.SetColor(C); T.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(T); };
	const FVector2D L(X - W * 0.8f, Y + H), Ri(X + W * 0.8f, Y + H), Tl(X - W, Y + H * 0.5f), Tr(X + W, Y + H * 0.5f);
	Tri(Tl, Tr, Ri);
	Tri(Tl, Ri, L);
}

void ABSHUD::Marker(float Left, bool bHead)
{
	// it jumps out and settles, so that two quick hits read as two
	const float Cx = Canvas->ClipX * 0.5f, Cy = Canvas->ClipY * 0.5f, K = FMath::Clamp(Left / 0.22f, 0.f, 1.f), Out = 3.5f * K * U, Al = FMath::Clamp(K * 2.2f, 0.f, 1.f);
	const FLinearColor Hc = A_(bHead ? Hx(0xf0452f) : FLinearColor(1.f, 1.f, 1.f, 0.95f), Al);
	for (int32 I = 0; I < 4; ++I)
	{
		const float Sx = I & 1 ? 1.f : -1.f, Sy = I & 2 ? 1.f : -1.f, A = 6.f * U + Out, B = 13.f * U + Out;
		DrawLine(Cx + Sx * A, Cy + Sy * A, Cx + Sx * B, Cy + Sy * B, FLinearColor(0.f, 0.f, 0.f, 0.6f * Al), 3.4f * U);
		DrawLine(Cx + Sx * A, Cy + Sy * A, Cx + Sx * B, Cy + Sy * B, Hc, 1.8f * U);
	}
}

void ABSHUD::Veil(float Glare)
{
	const APlayerController* Pc = GetOwningPlayerController();
	const float In = Pc && Pc->PlayerCameraManager ? ABSSmoke::Fog(GetWorld(), Pc->PlayerCameraManager->GetCameraLocation()) : 0.f;
	Fog = FMath::FInterpTo(Fog, In, FMath::Min(0.05f, float(FApp::GetDeltaTime())), 14.f);
	if (Fog > 0.01f) { DrawRect(FLinearColor(0.40f, 0.40f, 0.39f, 0.93f * FMath::Clamp(Fog * 1.35f, 0.f, 1.f)), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY); }
	if (Glare > 0.f) { DrawRect(FLinearColor(1.f, 1.f, 1.f, Glare), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY); }
}

void ABSHUD::Reel(const ABSCinema* C)
{
	const float Wd = Canvas->ClipX, Ht = Canvas->ClipY, Cx = Wd * 0.5f, Cy = Ht * 0.5f;
	const FBSDemo& D = C->D;
	const FBSDemo::FRound& R = D.Rounds[C->Round];
	if (C->Scope) { Glass(0.f); }
	else if (!C->bFree)
	{
		static const FBSCross Plain;
		const UBSAssets* As = UBSAssets::Get(this);
		(As ? As->Cross : Plain).Draw(U, 4.f, [&](float X, float Y, float W, float H, const FLinearColor& Cl) { DrawRect(Cl, FMath::RoundToFloat(Cx + X), FMath::RoundToFloat(Cy + Y), FMath::Max(1.f, FMath::RoundToFloat(W)), FMath::Max(1.f, FMath::RoundToFloat(H))); });
	}
	Veil(C->Glare);
	// the score and the time
	const bool bUp = R.Planted > 0.f && C->At >= R.Planted;
	const float Left = FMath::Max(0.f, bUp ? R.Planted + 40.f - C->At : R.From + 105.f - C->At);
	Ramp(Cx - 170.f * U, 0.f, 170.f * U, 62.f * U, Hx(0x090a08, 0.f), Hx(0x090a08, 0.7f), true);
	Ramp(Cx, 0.f, 170.f * U, 62.f * U, Hx(0x090a08, 0.7f), Hx(0x090a08, 0.f), true);
	Text(FString::FromInt(R.T), Cx - 74.f * U, 8.f * U, Sand, Get(40.f * U, C6), 1);
	Text(FString::FromInt(R.CT), Cx + 74.f * U, 8.f * U, Steel, Get(40.f * U, C6), 1);
	Text(FString::Printf(TEXT("%d:%02d"), FMath::CeilToInt32(Left) / 60, FMath::CeilToInt32(Left) % 60), Cx, 16.f * U, bUp ? Red : Ink, Get(26.f * U, C6, 40), 1);
	// the last kills
	float Y = 24.f * U;
	for (const FBSDemo::FKill& K : D.Kills)
	{
		if (K.T > C->At || C->At - K.T > 6.f || K.T < R.From || !D.Men.IsValidIndex(K.By) || !D.Men.IsValidIndex(K.Man)) { continue; }
		const float A = FMath::Clamp(6.f - (C->At - K.T), 0.f, 1.f);
		float X = Wd - 24.f * U;
		X -= Say(D.Men[K.Man].Name, X, Y, A_(Side(K.Team ^ 1), A), 21.f, 2) + 11.f * U;
		if (K.bHead) { X -= Icon(TEXT("head"), X, Y + 2.5f * U, 21.f * U, A_(Hx(0xf0452f), A), 2) + 11.f * U; }
		X -= Icon(K.Gun == BSGuns::Bomb ? FString(TEXT("c4")) : FString(BSGuns::List[FMath::Min<int32>(K.Gun, BSGuns::Num - 1)].Key), X, Y + 2.5f * U, 21.f * U, A_(Ink, A), 2) + 11.f * U;
		Say(D.Men[K.By].Name, X, Y, A_(Side(K.Team), A), 21.f, 2);
		Y += 34.f * U;
	}
	// whose eyes
	Ramp(0.f, Ht - 190.f * U, Wd, 190.f * U, Hx(0x090a08, 0.f), Hx(0x090a08, 0.86f), false);
	const float X0 = Wd * 0.2f, W = Wd * 0.6f, By = Ht - 54.f * U;
	if (const FBSDemo::FMove* M = C->bFree ? nullptr : C->Now(C->Star); M && D.Men.IsValidIndex(C->Star))
	{
		Text(D.Men[C->Star].Name, Cx, By - 98.f * U, Side(M->Bits & 128 ? 1 : 0), Get(34.f * U, C6, 60), 1);
	}
	// the rounds, and where in this one
	const int32 N = D.Rounds.Num();
	const float Bw = FMath::Min(44.f * U, W / N), Bx = Cx - Bw * N * 0.5f;
	for (int32 I = 0; I < N; ++I)
	{
		const bool bOn = I == C->Round;
		const FLinearColor Cl = D.Rounds[I].Won > 1 ? Dim : Side(D.Rounds[I].Won);
		DrawRect(A_(Cl, bOn ? 1.f : 0.32f), Bx + I * Bw + 1.5f * U, By - 46.f * U, Bw - 3.f * U, 26.f * U);
		Text(FString::FromInt(I + 1), Bx + (I + 0.5f) * Bw, By - 44.f * U, bOn ? Hx(0x14150f) : Pale, Get(17.f * U, C6), 1);
	}
	const float Len = FMath::Max(1.f, R.To + 2.5f - R.From);
	auto Px = [&](float T) { return X0 + W * FMath::Clamp((T - R.From) / Len, 0.f, 1.f); };
	DrawRect(Hx(0xe3dfd3, 0.2f), X0, By, W, 5.f * U);
	DrawRect(Ink, X0, By, Px(C->At) - X0, 5.f * U);
	if (R.Planted > 0.f) { DrawRect(Red, Px(R.Planted) - 1.5f * U, By - 7.f * U, 3.f * U, 19.f * U); }
	for (const FBSDemo::FKill& K : D.Kills) { if (K.T >= R.From && K.T <= R.To + 2.5f) { DrawRect(Side(K.Team), Px(K.T) - 1.5f * U, By - 5.f * U, 3.f * U, 15.f * U); } }
	Dot(Px(C->At), By + 2.5f * U, 7.f * U, Ink);
	if (C->Rate != 1.f || C->bPause) { Text(C->bPause ? FString(TEXT("PAUSED")) : FString::Printf(TEXT("%gx"), C->Rate), X0 + W + 22.f * U, By - 11.f * U, Gold, Get(20.f * U, C6, 60)); }
	if (C->bPause || C->At - D.Rounds[0].From < 9.f)
	{
		Text(TEXT("Click  next player     F  fly     Space  pause     Left Right  5 seconds     Q E  round     Wheel  speed     Esc  leave"), Cx, By + 20.f * U, Dim, Get(16.f * U, C5, 40), 1);
	}
}

/** Stars go round over the head of a man who is blind, as long as you can see him. */
void ABSHUD::Stars(const ABSCharacter* Me)
{
	const APlayerController* Pc = GetOwningPlayerController();
	if (!Pc || !Pc->PlayerCameraManager) { return; }
	const FVector Eye = Pc->PlayerCameraManager->GetCameraLocation(), Fw = Pc->PlayerCameraManager->GetCameraRotation().Vector();
	const float T = GetWorld()->GetTimeSeconds();
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
	{
		const float D = It->Dazed();
		if ((*It == Me && Pc->GetViewTarget() == Me) || D <= 0.02f || It->bFogged) { continue; }
		const FVector Top = It->GetActorLocation() + FVector(0.f, 0.f, It->IsCrouched() ? 68.f : 98.f);
		FHitResult H;
		if (((Top - Eye) | Fw) < 30.f || GetWorld()->LineTraceSingleByChannel(H, Eye, Top, ECC_Visibility)) { continue; }
		for (int32 I = 0; I < 5; ++I)
		{
			const float A = T * 4.2f + I * 2.f * PI / 5.f;
			const FVector P = Project(Top + FVector(FMath::Cos(A) * 19.f, FMath::Sin(A) * 19.f, FMath::Sin(A * 2.f + T * 3.f) * 2.5f));
			const float Far = float(FVector::Dist(Eye, Top)), R = FMath::Clamp(5200.f / Far, 3.2f, 20.f) * U * (FVector::DotProduct(FVector(FMath::Cos(A), FMath::Sin(A), 0.f), Fw) > 0.f ? 0.78f : 1.f) * (0.85f + 0.15f * FMath::Sin(T * 9.f + I * 2.f));
			const float Tw = T * 2.f + I;
			FVector2D Q[10];
			for (int32 J = 0; J < 10; ++J) { const float B = Tw + J * PI / 5.f, L = J % 2 ? R * 0.42f : R; Q[J] = FVector2D(P.X + FMath::Cos(B) * L, P.Y + FMath::Sin(B) * L); }
			for (int32 J = 0; J < 10; ++J)
			{
				FCanvasTriangleItem Tr(FVector2D(P.X, P.Y), Q[J], Q[(J + 1) % 10], GWhiteTexture);
				Tr.SetColor(FLinearColor(1.f, 0.80f, 0.30f, D));
				Tr.BlendMode = SE_BLEND_Translucent;
				Canvas->DrawItem(Tr);
			}
		}
	}
}

void ABSHUD::DrawHUD()
{
	Super::DrawHUD();
	const ABSPlayerController* Pc = Cast<ABSPlayerController>(GetOwningPlayerController());
	ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	if (!Canvas || !Pc || !Gs || Pc->bMenu)
	{
		return;
	}
	const ABSCharacter* Mine = Cast<ABSCharacter>(Pc->GetPawn());
	const ABSCharacter* Other = Pc->Watching();
	const ABSCharacter* Me = Other ? Other : Mine;
	const float Wd = Canvas->ClipX, Ht = Canvas->ClipY, Cx = Wd * 0.5f, Cy = Ht * 0.5f, Dt = FMath::Min(0.05f, float(FApp::GetDeltaTime()));
	U = Ht / 1080.f;
	const float Now = GetWorld()->GetTimeSeconds();
	if (const UBSAssets* Lib = UBSAssets::Get(this); Lib && !Lib->WatchFile.IsEmpty())
	{
		if (const ABSCinema* C = ABSCinema::Get(this); C && C->D.Rounds.Num()) { Reel(C); }
		return;
	}

	if (Me && !Me->bDead)
	{
		if (Me->HurtFlash > 0.f)
		{
			// red at the edges, and a mark toward whoever did it
			const FLinearColor C = Hx(0x7a0c06, FMath::Min(0.75f, Me->HurtFlash * 0.8f)), O = A_(C, 0.f);
			const float W = Wd * 0.2f, H = Ht * 0.24f;
			Ramp(0.f, 0.f, W, Ht, C, O, true);
			Ramp(Wd - W, 0.f, W, Ht, O, C, true);
			Ramp(0.f, 0.f, Wd, H, C, O, false);
			Ramp(0.f, Ht - H, Wd, H, O, C, false);
			const float A = FMath::DegreesToRadians(float((Me->HurtFrom - Me->GetActorLocation()).Rotation().Yaw - Me->LookRot().Yaw)), R = 150.f * U;
			for (int32 I = -14; I <= 14; ++I)
			{
				const float B = A + I * 0.026f, K = 1.f - FMath::Square(I / 15.f);
				const FVector2D D(FMath::Sin(B), -FMath::Cos(B)), P = FVector2D(Cx, Cy) + D * R;
				DrawLine(P.X, P.Y, P.X + D.X * 15.f * K * U, P.Y + D.Y * 15.f * K * U, A_(Red, FMath::Min(1.f, Me->HurtFlash * 1.5f) * K), 4.4f * U);
			}
		}
		if (Me->Scope)
		{
			Glass(Me->Spread);
		}
		else if (!Me->Def().bSniper && !Pc->bScores)
		{
			static const FBSCross Plain;
			const UBSAssets* As = UBSAssets::Get(this);
			const float Open = FMath::Tan(FMath::DegreesToRadians(Me->Spread)) / 1.246f * 540.f;
			(As ? As->Cross : Plain).Draw(U, Open, [&](float X, float Y, float W, float H, const FLinearColor& C) { DrawRect(C, FMath::RoundToFloat(Cx + X), FMath::RoundToFloat(Cy + Y), FMath::Max(1.f, FMath::RoundToFloat(W)), FMath::Max(1.f, FMath::RoundToFloat(H))); });
		}
		if (Me->HitMark > 0.f) { Marker(Me->HitMark, Me->bHitHead); }
		Stars(Me);
		Veil(GetOwningPlayerController()->GetViewTarget() == Me ? Me->Glare() : 0.f);
		Body(Pc, Gs, Me, Other != nullptr);
		// what E would do
		FString Hint;
		if (!Other && Me->UseSince <= 0.f)
		{
			if (Gs->Phase == EBSPhase::Live && Me->bHasBomb && Gs->SiteAt(Me->GetActorLocation()) >= 0)
			{
				Hint = TEXT("Plant");
			}
			else if (Gs->Phase == EBSPhase::Planted && Me->IsCT() && Gs->Bomb && FVector::Dist2D(Gs->Bomb->GetActorLocation(), Me->GetActorLocation()) < 150.f)
			{
				Hint = TEXT("Defuse");
			}
			else if (const ABSDrop* D = Me->DropNear())
			{
				Hint = BSGuns::List[FMath::Min<int32>(D->Gun, BSGuns::Num - 1)].Name;
			}
		}
		if (!Hint.IsEmpty())
		{
			const float W = Wide(Hint, 21.f) + 36.f * U, X = Cx - W * 0.5f, Y = Cy + 128.f * U;
			DrawRect(Ink, X, Y + 1.f * U, 25.f * U, 25.f * U);
			Text(TEXT("E"), X + 12.5f * U, Y + 1.f * U, Hx(0x14150f), Get(19.f * U, C6), 1);
			Say(Hint, X + 36.f * U, Y, Ink, 21.f);
		}
		if (Me->UseSince > 0.f)
		{
			const float K = FMath::Clamp((Gs->Clock() - Me->UseSince) / (Me->Team == 0 ? 3.2f : 5.f), 0.f, 1.f), W = 280.f * U;
			Text(Me->Team == 0 ? TEXT("PLANTING") : TEXT("DEFUSING"), Cx, Cy + 116.f * U, Ink, Get(17.f * U, C5, 120), 1);
			DrawRect(Hx(0xe3dfd3, 0.25f), Cx - W * 0.5f, Cy + 142.f * U, W, 4.f * U);
			DrawRect(Ink, Cx - W * 0.5f, Cy + 142.f * U, W * K, 4.f * U);
		}
	}
	if (Other && !Other->bDead)
	{
		const APlayerState* Ps = Other->GetPlayerState();
		Text(Ps ? Ps->GetPlayerName() : FString(), Cx, Ht - 126.f * U, Side(Other->Team), Get(26.f * U, C6, 100), 1);
		Text(Ps && Ps->IsABot() && (Gs->Mode == EBSMode::Bomb || Gs->Mode == EBSMode::Kill) ? TEXT("E  take over") : TEXT("Click  next"), Cx, Ht - 92.f * U, Pale, Get(17.f * U, C5, 60), 1);
	}
	if (Pc->KillT > 0.f)
	{
		const float K = 1.f - Pc->KillT, Al = FMath::Min(1.f, Pc->KillT * 2.f), S = (1.f + 0.5f * FMath::Exp(-K * 14.f)) * 24.f * U;
		Icon(TEXT("skull"), Cx, Cy + 74.f * U - S * 0.5f, S, A_(Red, Al), 1);
	}
	const ABSKillCam* Cam = ABSKillCam::Get(this);
	if (Cam && Cam->IsOn())
	{
		if (Cam->Scope) { Glass(0.f); }
		if (Cam->Mark > 0.f) { Marker(Cam->Mark, Cam->bMarkHead); }
		Veil(Cam->Glare);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.9f), 0.f, 0.f, Wd, 104.f * U);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.9f), 0.f, Ht - 104.f * U, Wd, 104.f * U);
		if (Cam->Black > 0.f) { DrawRect(FLinearColor(0.f, 0.f, 0.f, Cam->Black), 0.f, 0.f, Wd, Ht); }
		if (Cam->bBest || Cam->bLast) { Text(Cam->bBest ? TEXT("PLAY OF THE MATCH") : TEXT("FINAL KILL"), Cx, 32.f * U, Cam->bBest ? Gold : Ink, Get(34.f * U, C6, 340), 1); }
		Text(TEXT("Space  skip"), 44.f * U, Ht - 64.f * U, Dim, Get(17.f * U, C5, 60));
		if (Cam->bBest)
		{
			DrawRect(A_(Gold, 0.9f), 0.f, Ht - 104.f * U, Wd * Cam->Part(), 3.f * U);
			Text(FString::Printf(TEXT("%d %s"), Cam->BestKills(), Cam->BestKills() == 1 ? TEXT("kill") : TEXT("kills")), Wd - 44.f * U, Ht - 68.f * U, Pale, Get(24.f * U, C6, 60), 2);
		}
		Text(Cam->Killer, Cx, Ht - 74.f * U, Side(Cam->KillerTeam), Get(34.f * U, C6, 100), 1);
		return;
	}
	if (Gs->Phase != EBSPhase::Done) { Marks(Pc, Gs); }
	Radar(Pc, Gs, Me);
	Top(Gs);
	Feed(Gs);
	Talk(Pc);
	if (Pc->bWheel) { Wheel(Pc); }
	if (Pc->Quiet > 2.5f)
	{
		Text(TEXT("NO ANSWER FROM THE HOST"), Cx, Ht * 0.3f, Ink, Get(26.f * U, C6, 160), 1);
		Text(FString::Printf(TEXT("%d s"), int32(Pc->Quiet)), Cx, Ht * 0.3f + 34.f * U, Pale, Get(20.f * U, C5, 40), 1);
	}
	if (const UBSAssets* Set = UBSAssets::Get(this); Set && Set->bFps)
	{
		Smooth = FMath::Lerp(Smooth, 1.f / FMath::Max(0.0005f, float(FApp::GetDeltaTime())), 0.06f);
		const APlayerState* Ps = Pc->PlayerState;
		const int32 Ping = Ps && GetNetMode() == NM_Client ? FMath::RoundToInt32(Ps->GetPingInMilliseconds()) : -1;
		Say(FString::Printf(TEXT("%d FPS"), FMath::RoundToInt32(Smooth)) + (Ping >= 0 ? FString::Printf(TEXT("   %d ms"), Ping) : FString()), 266.f * U, 20.f * U, Pale, 17.f);
	}
	if (Gs->CoinAt > 0.f && Gs->Clock() - Gs->CoinAt < 4.6f && Mine)
	{
		Coin(Gs->Clock() - Gs->CoinAt, Mine->Team);
	}
	const bool bEnd = Gs->Phase == EBSPhase::Done || Pc->Pretend == 3;
	if (!bEnd && !Pc->bScores && Now - Gs->MsgAt < 4.f && !Gs->Msg.IsEmpty())
	{
		// it comes in with its letters closing up, over a rule in the colour of whoever it is about
		const float T = Now - Gs->MsgAt, A = FMath::Clamp(FMath::Min(T * 5.f, (4.f - T) * 2.f), 0.f, 1.f), In = FMath::Exp(-T * 7.f);
		const FLinearColor C = Gs->MsgTone == 1 ? Sand : Gs->MsgTone == 2 ? Steel : Gs->MsgTone == 3 ? Red : Gold;
		const float Y = Ht * 0.2f, W = Text(Upper(Gs->Msg), Cx, Y, A_(Ink, A), Get(36.f * U, C6, 300 + int32(260 * In)), 1) + 90.f * U;
		Ramp(Cx - W * 0.5f, Y + 50.f * U, W * 0.5f, 2.f * U, A_(C, 0.f), A_(C, A), true);
		Ramp(Cx, Y + 50.f * U, W * 0.5f, 2.f * U, A_(C, A), A_(C, 0.f), true);
		Text(Gs->MsgSmall, Cx, Y + 60.f * U, A_(Hx(0xd3cfc3), A), Get(20.f * U, C5, 70), 1);
	}
	if (Pc->LateT > 0.f && Mine && !Mine->bDead) { Text(TEXT("Buy time is over"), Cx, Cy + 170.f * U, A_(Pale, FMath::Min(1.f, Pc->LateT * 2.f)), Get(21.f * U, C5, 60), 1); }
	if ((Pc->bPick || Pc->Pretend == 2) && Mine && !Mine->bDead)
	{
		Pick(Pc);
	}
	if (UBSProfile* P = UBSProfile::Get(this))
	{
		// what was just earned, beside the crosshair
		float Y = Cy - 44.f * U;
		for (int32 I = P->Notes.Num() - 1; I >= 0; --I)
		{
			TPair<FString, float>& N = P->Notes[I];
			N.Value -= Dt;
			if (N.Value <= 0.f)
			{
				P->Notes.RemoveAt(I);
				continue;
			}
			if (bEnd || Pc->bScores)
			{
				continue;
			}
			const float A = FMath::Min(1.f, N.Value * 2.f);
			FString Much, What;
			if (N.Key.StartsWith(TEXT("+")) && N.Key.Split(TEXT("  "), &Much, &What))
			{
				if (UBSAssets* Pa = UBSAssets::Get(this)) { Show_(Pa->Picture(TEXT("cinder_s")), Cx + 22.f * U, Y + 3.f * U, 27.f * U, 27.f * U, FLinearColor(1.f, 1.f, 1.f, A)); }
				Text(Much, Cx + 52.f * U, Y, A_(Hx(0xffc27a), A), Get(27.f * U, C6, 20));
				Text(What, Cx + 52.f * U, Y + 30.f * U, A_(Hx(0xd3cfc3), A), Get(15.f * U, C5, 80));
				Y -= 58.f * U;
			}
			else
			{
				Text(N.Key, Cx + 52.f * U, Y + 8.f * U, A_(Hx(0xe6d69c), A), Get(20.f * U, C6, 40));
				Y -= 34.f * U;
			}
		}
	}
	if (UBSFriends* Fr = UBSFriends::Get(this); Fr && !Pc->Quick.IsValid())
	{
		// what friends write, above the health, out of the way of the fight
		float Y = Ht - 196.f * U;
		for (int32 I = Fr->Toasts.Num() - 1; I >= 0; --I)
		{
			const UBSFriends::FToast& Q = Fr->Toasts[I];
			const FBSFriend* F = Fr->Find(Q.Key);
			const float A = FMath::Clamp(FMath::Min(Q.T * 2.f, (7.f - Q.T) * 6.f), 0.f, 1.f);
			UBSAssets* Pa = UBSAssets::Get(this);
			DrawRect(Hx(0x0a0b0c, 0.62f * A), 26.f * U, Y, 380.f * U, 48.f * U);
			DrawRect(A_(Sand, A), 26.f * U, Y, 3.f * U, 48.f * U);
			if (F && Pa) { Show_(Pa->Face(F->Pic, F->Photo, F->Name), 35.f * U, Y + 6.f * U, 36.f * U, 36.f * U, FLinearColor(1.f, 1.f, 1.f, A)); }
			Text(Q.Head, 80.f * U, Y + 4.f * U, A_(Ink, A), Get(17.f * U, C6, 20));
			Text(Q.Body.Len() > 42 ? Q.Body.Left(40) + TEXT("...") : Q.Body, 80.f * U, Y + 25.f * U, A_(Hx(0xd3cfc3), A), Get(14.f * U, B5));
			if (F && F->State == FBSFriend::Friend && I == Fr->Toasts.Num() - 1) { Text(TEXT("Y"), 394.f * U, Y + 4.f * U, A_(Pale, A), Get(16.f * U, C6), 2); }
			Y -= 53.f * U;
		}
	}
	if (bEnd)
	{
		End(Pc, Gs);
		if (Pc->CanRate() && !Pc->Quick.IsValid())
		{
			// how was it? One key, and a line for whoever has more to say
			const float Y = Ht - 78.f * U, X0 = Cx - 40.f * U;
			Text(Pc->bSkip ? TEXT("Waiting") : TEXT("SPACE  continue"), Wd - 40.f * U, Y + 7.f * U, Pc->bSkip ? Dim : Pale, Get(20.f * U, C5, 60), 2);
			if (Pc->MyStars && !Pc->bNoted)
			{
				// and what was it about: the next key opens a line to write on
				const float W1 = 124.f * U, Xs = Cx - 3.f * W1;
				for (int32 I = 0; I < 6; ++I)
				{
					DrawRect(Hx(0x0a0b0c, 0.75f), Xs + I * W1, Y, W1 - 6.f * U, 40.f * U);
					Text(FString::FromInt(I + 1), Xs + I * W1 + 13.f * U, Y + 7.f * U, Gold, Get(20.f * U, C6));
					Text(UBSReports::Abouts[I], Xs + I * W1 + 34.f * U, Y + 7.f * U, Pale, Get(20.f * U, C5, 40));
				}
				return;
			}
			Text(TEXT("How was it?"), X0 - 22.f * U, Y + 5.f * U, Ink, Get(24.f * U, C6, 40), 2);
			for (int32 I = 0; I < 5; ++I)
			{
				const bool bOn = I < Pc->MyStars;
				const float X = X0 + I * 46.f * U;
				DrawRect(bOn ? A_(Gold, 0.95f) : Hx(0x0a0b0c, 0.75f), X, Y, 40.f * U, 40.f * U);
				Text(FString::FromInt(I + 1), X + 20.f * U, Y + 6.f * U, bOn ? Hx(0x14150f) : Pale, Get(22.f * U, C6), 1);
			}
			Text(Pc->bNoted ? TEXT("Thank you") : TEXT(""), X0 + 250.f * U, Y + 7.f * U, Pc->bNoted ? Gold : Pale, Get(20.f * U, C5, 60));
		}
	}
	else if (Pc->bScores || Pc->Pretend == 1 || (Mine && Mine->bDead && !Other && Gs->Mode == EBSMode::Free))
	{
		Scores(190.f);
	}
}

/** Health on the left; what is in the hands on the right. */
void ABSHUD::Body(const ABSPlayerController* Pc, const ABSGameState* Gs, const ABSCharacter* Me, bool bOther)
{
	const float Wd = Canvas->ClipX, Ht = Canvas->ClipY, Dt = FMath::Min(0.05f, float(FApp::GetDeltaTime()));
	const int32 Hp = FMath::CeilToInt(Me->Health);
	if (Me != Last_) { HpShown = HpTrail = Me->Health; Last_ = Me; }
	HpShown = FMath::FInterpTo(HpShown, Me->Health, Dt, 22.f);
	HpTrail = HpTrail < Me->Health ? Me->Health : FMath::FInterpTo(HpTrail, Me->Health, Dt, 3.5f);
	const FLinearColor Hc = Hp <= 25 ? Red : Ink;
	const float X = 26.f * U, Y = Ht - 78.f * U;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), X + 1.f * U, Y + 16.f * U, 20.f * U, 8.f * U);
	DrawRect(Hc, X, Y + 15.f * U, 20.f * U, 6.4f * U);
	DrawRect(Hc, X + 6.8f * U, Y + 8.2f * U, 6.4f * U, 20.f * U);
	Text(FString::FromInt(Hp), X + 32.f * U, Y - 12.f * U, Hc, Get(48.f * U, C6, 10));
	DrawRect(Hx(0xe3dfd3, 0.22f), X, Ht - 28.f * U, 200.f * U, 3.5f * U);
	DrawRect(A_(Red, 0.9f), X, Ht - 28.f * U, 200.f * U * HpTrail / 100.f, 3.5f * U);
	DrawRect(Hc, X, Ht - 28.f * U, 200.f * U * HpShown / 100.f, 3.5f * U);
	if (const UBSProfile* P = UBSProfile::Get(this); P && !bOther)
	{
		if (UBSAssets* Pa = UBSAssets::Get(this)) { Show_(Pa->Picture(TEXT("cinder_s")), X - 3.f * U, Ht - 116.f * U, 24.f * U, 24.f * U, FLinearColor::White); }
		Say(FString::FromInt(P->Coins), X + 23.f * U, Ht - 116.f * U, Hx(0xd3cfc3), 20.f);
	}

	const float R = Wd - 26.f * U;
	const FBSGun& D = Me->Def();
	float Up = Ht - 100.f * U;
	Text(Upper(D.Name), R, Ht - 104.f * U, Pale, Get(16.f * U, C5, 120), 2);
	if (D.Slot < 3 && !bOther)
	{
		const int32 Mag = Me->GetMag();
		const FLinearColor Mc = Mag <= D.Mag / 5 ? Red : Ink;
		const float Rw = Text(FString::FromInt(Me->GetReserve()), R, Ht - 64.f * U, Hx(0xaaa699), Get(25.f * U, C5, 10), 2);
		Text(FString::FromInt(Mag), R - Rw - 9.f * U, Ht - 90.f * U, Mc, Get(54.f * U, C6, 10), 2);
		// one tick a round
		const float Step = D.Mag > 12 ? 5.4f : 10.f, Tw = D.Mag > 12 ? 2.4f : 6.f;
		for (int32 I = 0; I < Mag; ++I)
		{
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), R - (I * Step + Tw) * U + 1.f, Ht - 29.f * U + 1.f, Tw * U, 9.f * U);
			DrawRect(Mc, R - (I * Step + Tw) * U, Ht - 29.f * U, Tw * U, 9.f * U);
		}
	}
	if (bOther)
	{
		return;
	}
	// everything carried, with the key that brings it out
	struct FHave { FString Pic; const TCHAR* Key; bool bOn; };
	TArray<FHave, TInlineAllocator<8>> L;
	const int32 Rifle = FMath::Clamp(Me->Rifle, 0, int32(BSGuns::Num) - 1), Knife = FMath::Clamp(Me->Knife, 0, int32(BSGuns::Num) - 1); // what this man has, which may be somebody else's
	for (int32 I = 2; I >= 0; --I)
	{
		for (int32 N = 0; N < Me->Nades[I]; ++N) { L.Add({ BSGuns::List[BSGuns::HE + I].Key, TEXT("4"), N == 0 && Me->Held == BSGuns::HE + I }); }
	}
	L.Add({ BSGuns::List[Knife].Key, TEXT("3"), D.Slot == 3 });
	L.Add({ BSGuns::List[BSGuns::Deagle].Key, TEXT("2"), D.Slot == 2 });
	L.Add({ BSGuns::List[Rifle].Key, TEXT("1"), D.Slot == 1 });
	Up -= 34.f * U;
	for (const FHave& H : L)
	{
		const float A = H.bOn ? 1.f : 0.62f;
		if (H.bOn) { DrawRect(Ink, R - 18.f * U, Up, 18.f * U, 19.f * U); }
		else { DrawLine(R - 18.f * U, Up, R, Up, Hx(0xe3dfd3, 0.35f), 1.f); DrawLine(R - 18.f * U, Up + 19.f * U, R, Up + 19.f * U, Hx(0xe3dfd3, 0.35f), 1.f); DrawLine(R - 18.f * U, Up, R - 18.f * U, Up + 19.f * U, Hx(0xe3dfd3, 0.35f), 1.f); DrawLine(R, Up, R, Up + 19.f * U, Hx(0xe3dfd3, 0.35f), 1.f); }
		Text(H.Key, R - 9.f * U, Up - 1.f * U, H.bOn ? Hx(0x14150f) : Pale, Get(15.f * U, C6), 1);
		Icon(H.Pic, R - 28.f * U, Up - 2.f * U, 23.f * U, A_(H.bOn ? Ink : Pale, A), 2);
		Up -= 30.f * U;
	}
	if (Me->bHasBomb)
	{
		const bool bOn = Gs->SiteAt(Me->GetActorLocation()) >= 0;
		Icon(TEXT("c4"), R, Up - 12.f * U, 32.f * U, bOn ? Green : Hx(0xe0b070), 2);
	}
}

/** The view through a scope: a dark tube with a soft edge, drawn once and kept. */
void ABSHUD::Glass(float Wide_)
{
	const float Wd = Canvas->ClipX, Ht = Canvas->ClipY, Cx = Wd * 0.5f, Cy = Ht * 0.5f, Rad = Ht * 0.46f;
	if (!Tube)
	{
		constexpr int32 N = 1024;
		Tube = UTexture2D::CreateTransient(N, N, PF_B8G8R8A8);
		FTexture2DMipMap& M = Tube->GetPlatformData()->Mips[0];
		FColor* P = static_cast<FColor*>(M.BulkData.Lock(LOCK_READ_WRITE));
		for (int32 Y = 0; Y < N; ++Y)
		{
			for (int32 X = 0; X < N; ++X)
			{
				const float R = FMath::Sqrt(FMath::Square(X + 0.5f - N * 0.5f) + FMath::Square(Y + 0.5f - N * 0.5f)) / (N * 0.5f);
				const float Edge = FMath::SmoothStep(0.978f, 0.992f, R), Shade = FMath::Pow(FMath::Clamp((R - 0.62f) / 0.36f, 0.f, 1.f), 2.2f) * 0.8f;
				P[Y * N + X] = FColor(0, 0, 0, uint8(255.f * FMath::Max(Edge, Shade)));
			}
		}
		M.BulkData.Unlock();
		Tube->Filter = TF_Bilinear;
		Tube->UpdateResource();
	}
	if (Tube->GetResource())
	{
		FCanvasTileItem I(FVector2D(Cx - Rad, Cy - Rad), Tube->GetResource(), FVector2D(Rad * 2.f, Rad * 2.f), FLinearColor::White);
		I.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(I);
	}
	DrawRect(FLinearColor::Black, 0.f, 0.f, Cx - Rad + 1.f, Ht);
	DrawRect(FLinearColor::Black, Cx + Rad - 1.f, 0.f, Wd - Cx - Rad + 1.f, Ht);
	DrawRect(FLinearColor::Black, Cx - Rad, 0.f, Rad * 2.f, Cy - Rad + 1.f);
	DrawRect(FLinearColor::Black, Cx - Rad, Cy + Rad - 1.f, Rad * 2.f, Ht - Cy - Rad + 1.f);
	const float Fine = FMath::Max(1.f, 1.5f * U), Blur = FMath::Clamp(Wide_, 0.f, 8.f) * 2.f * U;
	const FLinearColor K(0.f, 0.f, 0.f, 0.92f / (1.f + Blur * 0.12f));
	DrawRect(K, Cx - Rad, Cy - (Fine + Blur) * 0.5f, Rad * 2.f, Fine + Blur);
	DrawRect(K, Cx - (Fine + Blur) * 0.5f, Cy - Rad, Fine + Blur, Rad * 2.f);
	for (int32 I = 0; I < 4; ++I)
	{
		const float Dx = I < 2 ? (I ? 1.f : -1.f) : 0.f, Dy = I < 2 ? 0.f : (I == 2 ? 1.f : -1.f), T = 5.f * U;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.95f), Dx ? (Dx < 0.f ? Cx - Rad : Cx + Rad * 0.45f) : Cx - T * 0.5f, Dy ? (Dy < 0.f ? Cy - Rad : Cy + Rad * 0.45f) : Cy - T * 0.5f, Dx ? Rad * 0.55f : T, Dy ? Rad * 0.55f : T);
	}
}

/** The ground from above with the walls traced in a light line, who is where on it, and a compass over it. */
void ABSHUD::Radar(const ABSPlayerController* Pc, const ABSGameState* Gs, const ABSCharacter* Me)
{
	const TSharedPtr<FBSMap> M = FBSMap::Get(Gs->MapId);
	if (!M.IsValid() || M->W < 2 || M->H < 2)
	{
		return;
	}
	constexpr int32 N = 512;
	if (!Ground || GroundOf != M->Id)
	{
		GroundOf = M->Id;
		Ground = UTexture2D::CreateTransient(N, N, PF_B8G8R8A8);
		FTexture2DMipMap& Mp = Ground->GetPlatformData()->Mips[0];
		FColor* P = static_cast<FColor*>(Mp.BulkData.Lock(LOCK_READ_WRITE));
		const float S = float(N) / FMath::Max(M->W, M->H);
		auto Free = [&](int32 X, int32 Y) { if (X < 0 || Y < 0 || X >= M->W || Y >= M->H) { return false; } const int32 I = Y * M->W + X; const TCHAR C = M->At(X, Y); return (!M->Height.IsValidIndex(I) || M->Height[I] <= 2.5f) && C != TEXT('#') && C != TEXT('D') && C != TEXT('R'); };
		for (int32 Y = 0; Y < N; ++Y)
		{
			for (int32 X = 0; X < N; ++X)
			{
				const int32 Gx = FMath::FloorToInt32(X / S), Gy = FMath::FloorToInt32(Y / S);
				FColor C(0, 0, 0, 0);
				if (Free(Gx, Gy))
				{
					const TCHAR Ch = M->At(Gx, Gy);
					const int32 V = 84 + ((Gx * 7919 + Gy * 104729) % 13);
					C = Ch == TEXT('c') || Ch == TEXT('C') ? FColor(56, 58, 53, 225) : Ch == TEXT('A') || Ch == TEXT('B') ? FColor(V + 24, V - 6, V - 12, 225) : FColor(V, V + 2, V - 4, 225);
					// a line wherever open ground meets something high
					const float Fx = X - Gx * S, Fy = Y - Gy * S, T = 2.2f;
					if ((Fx < T && !Free(Gx - 1, Gy)) || (Fx > S - T && !Free(Gx + 1, Gy)) || (Fy < T && !Free(Gx, Gy - 1)) || (Fy > S - T && !Free(Gx, Gy + 1))) { C = FColor(178, 211, 214, 215); }
				}
				P[Y * N + X] = C;
			}
		}
		Mp.BulkData.Unlock();
		Ground->Filter = TF_Bilinear;
		Ground->UpdateResource();
	}
	const float Sz = 226.f * U, X0 = 20.f * U, Y0 = 46.f * U, S = Sz / (FMath::Max(M->W, M->H) * 200.f);
	const float Now = GetWorld()->GetTimeSeconds();
	DrawRect(Hx(0x090a08, 0.6f), X0, 20.f * U, Sz, 22.f * U);
	DrawRect(Hx(0x090a08, 0.74f), X0, Y0, Sz, Sz);
	if (Me)
	{
		const float Hd = FMath::Fmod(float(Me->LookRot().Yaw) + 90.f + 720.f, 360.f);
		static const TCHAR* Names[] = { TEXT("N"), TEXT("NE"), TEXT("E"), TEXT("SE"), TEXT("S"), TEXT("SW"), TEXT("W"), TEXT("NW") };
		for (int32 A = 0; A < 360; A += 15)
		{
			const float O = FMath::FindDeltaAngleDegrees(Hd, float(A));
			if (FMath::Abs(O) > 58.f) { continue; }
			const float X = X0 + Sz * 0.5f + O / 120.f * Sz, Al = 1.f - FMath::Square(O / 62.f);
			if (A % 45) { DrawRect(A_(Pale, 0.45f * Al), X - 1.f, 29.f * U, 2.f, 4.f * U); }
			else { Text(Names[A / 45], X, 21.f * U, A_(A % 90 ? Pale : Hx(0xe8c878), Al), Get(15.f * U, C6, 40), 1); }
		}
	}
	if (Ground->GetResource())
	{
		FCanvasTileItem I(FVector2D(X0, Y0), Ground->GetResource(), FVector2D(Sz, Sz), FLinearColor(1.f, 1.f, 1.f, 0.92f));
		I.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(I);
	}
	const FLinearColor Rim = Hx(0xe3dfd3, 0.16f);
	DrawRect(Rim, X0, Y0, Sz, 1.f); DrawRect(Rim, X0, Y0 + Sz - 1.f, Sz, 1.f); DrawRect(Rim, X0, Y0, 1.f, Sz); DrawRect(Rim, X0 + Sz - 1.f, Y0, 1.f, Sz);
	for (const FBSMap::FSite& St : M->Sites)
	{
		if (Gs->Mode != EBSMode::Bomb) { break; }
		const float X = X0 + float(St.At.X) * S, Y = Y0 + float(St.At.Y) * S, H = 9.f * U;
		DrawRect(Hx(0xe8c878, 0.9f), X - H - 1.f, Y - H - 1.f, H * 2.f + 2.f, H * 2.f + 2.f);
		DrawRect(Hx(0x14160f, 1.f), X - H, Y - H, H * 2.f, H * 2.f);
		Text(St.Name, X, Y - 11.f * U, Hx(0xe8c878), Get(16.f * U, C6), 1);
	}
	if (!Me)
	{
		return;
	}
	auto At = [&](const FVector& P) { return FVector2D(X0 + FMath::Clamp(float(P.X) * S, 3.f, Sz - 3.f), Y0 + FMath::Clamp(float(P.Y) * S, 3.f, Sz - 3.f)); };
	if (Gs->Bomb && (Gs->Phase == EBSPhase::Planted || Me->Team == 0))
	{
		const FVector2D P = At(Gs->Bomb->GetActorLocation());
		const FLinearColor C = Gs->Phase == EBSPhase::Planted && FMath::Sin(Now * 10.f) > 0.f ? Red : Hx(0xe3c98a);
		DrawRect(FLinearColor::Black, P.X - 5.5f * U, P.Y - 5.5f * U, 11.f * U, 11.f * U);
		DrawRect(C, P.X - 4.f * U, P.Y - 4.f * U, 8.f * U, 8.f * U);
	}
	// an enemy shows while he can be seen, and a moment longer
	const bool bLook = Now > NextLook || Now < NextLook - 1.f;
	if (bLook) { NextLook = Now + 0.12f; }
	const bool bAlone = Gs->Mode == EBSMode::Free;
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
	{
		const ABSCharacter* C = *It;
		if (C == Me) { continue; }
		const FVector2D P = At(C->GetActorLocation());
		if (!bAlone && C->Team == Me->Team)
		{
			if (!C->bDead) { Dot(P.X, P.Y, 4.6f * U, Side(C->Team)); }
			else if (C->GetPlayerState()) { DrawLine(P.X - 3.f * U, P.Y - 3.f * U, P.X + 3.f * U, P.Y + 3.f * U, FLinearColor(0.f, 0.f, 0.f, 0.8f), 2.f * U); DrawLine(P.X + 3.f * U, P.Y - 3.f * U, P.X - 3.f * U, P.Y + 3.f * U, FLinearColor(0.f, 0.f, 0.f, 0.8f), 2.f * U); }
			continue;
		}
		if (C->bDead) { Spotted.Remove(C); continue; }
		if (bLook)
		{
			const FVector E = Me->EyePos(), To = C->GetActorLocation() + FVector(0.f, 0.f, 50.f), D = To - E;
			if ((D.GetSafeNormal() | Me->LookRot().Vector()) > 0.6f)
			{
				FHitResult H;
				FCollisionQueryParams Q(SCENE_QUERY_STAT(BSRadar), false, Me);
				Q.AddIgnoredActor(C);
				if (!GetWorld()->LineTraceSingleByChannel(H, E, To, ECC_Visibility, Q)) { Spotted.Add(C, Now); }
			}
		}
		const float* Seen = Spotted.Find(C);
		if (Seen && Now - *Seen < 0.9f) { Dot(P.X, P.Y, 4.6f * U, A_(Red, FMath::Clamp((0.9f - (Now - *Seen)) * 4.f, 0.f, 1.f))); }
	}
	for (const ABSPlayerController::FPoint& Q : Pc->Marks)
	{
		const float T = Now - Q.T;
		if (T > 6.f) { continue; }
		const FVector2D A = At(Q.At);
		const FLinearColor C = A_(Q.Kind == BSPoint::Enemy ? Red : Gold, FMath::Min(1.f, 6.f - T));
		const float R = (5.f + 9.f * FMath::Frac(T * 1.2f)) * U;
		for (int32 I = 0; I < 12; ++I) { const float A0 = I * PI / 6.f, A1 = A0 + PI / 6.f; DrawLine(A.X + FMath::Cos(A0) * R, A.Y + FMath::Sin(A0) * R, A.X + FMath::Cos(A1) * R, A.Y + FMath::Sin(A1) * R, A_(C, 1.f - FMath::Frac(T * 1.2f)), 2.f * U); }
		Dot(A.X, A.Y, 3.4f * U, C);
	}
	const FVector2D P = At(Me->GetActorLocation());
	const FVector F = FRotator(0.f, Me->LookRot().Yaw, 0.f).Vector();
	const FVector2D Fw(F.X, F.Y), Rt(-F.Y, F.X);
	auto Tri = [&](float K, const FLinearColor& C) { for (float Sg : { -1.f, 1.f }) { FCanvasTriangleItem T(P + Fw * 9.f * K * U, P + (Rt * Sg * 6.f - Fw * 6.f) * K * U, P - Fw * 2.6f * K * U, GWhiteTexture); T.SetColor(C); T.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(T); } };
	Tri(1.35f, FLinearColor(0.f, 0.f, 0.f, 0.85f));
	Tri(1.f, FLinearColor::White);
}

/** The last lines written in this match, over the place where one writes. */
void ABSHUD::Talk(const ABSPlayerController* Pc)
{
	const float Now = GetWorld()->GetTimeSeconds();
	const UBSFriends* Fr = UBSFriends::Get(this);
	float Y = Canvas->ClipY - (Pc->Quick.IsValid() ? 402.f : 302.f + 53.f * (Fr ? FMath::Max(0, Fr->Toasts.Num() - 2) : 0)) * U;
	for (int32 I = Pc->Heard.Num() - 1; I >= 0; --I)
	{
		const ABSPlayerController::FHeard& H = Pc->Heard[I];
		const float T = Now - H.At, A = Pc->Quick.IsValid() ? 1.f : FMath::Clamp(FMath::Min(T * 8.f, (9.f - T) * 2.f), 0.f, 1.f);
		if (A <= 0.f) { continue; }
		const FSlateFontInfo F = Get(18.f * U, C6, 20), B = Get(16.f * U, B5);
		const bool bGame = H.Team > 1;
		const FString Who = bGame ? FString() : (H.bDead ? TEXT("(dead) ") : TEXT("")) + H.Who + (H.bAll ? TEXT(" to all") : TEXT(""));
		TSharedRef<FSlateFontMeasure> Ms = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		const float W0 = bGame ? 0.f : float(Ms->Measure(Who, F).X) + 10.f * U, W = 20.f * U + W0 + float(Ms->Measure(H.Text, B).X);
		DrawRect(Hx(0x08090a, 0.55f * A), 26.f * U, Y, W, 27.f * U);
		DrawRect(A_(bGame ? Dim : H.bAll ? Ink : Side(H.Team), A), 26.f * U, Y, 3.f * U, 27.f * U);
		if (!bGame) { Text(Who, 37.f * U, Y + 2.f * U, A_(Side(H.Team), A), F); }
		Text(H.Text, 37.f * U + W0, Y + 3.f * U, A_(bGame ? Pale : Ink, A), B);
		Y -= 30.f * U;
	}
}

/** What team mates point at, in the world and at the edge of the screen when it lies behind. */
void ABSHUD::Marks(const ABSPlayerController* Pc, const ABSGameState* Gs)
{
	const float Now = GetWorld()->GetTimeSeconds(), Wd = Canvas->ClipX, Ht = Canvas->ClipY;
	FVector Eye;
	FRotator Look;
	Pc->GetPlayerViewPoint(Eye, Look);
	for (const ABSPlayerController::FPoint& Q : Pc->Marks)
	{
		const float T = Now - Q.T, A = FMath::Clamp((6.f - T) * 1.5f, 0.f, 1.f), In = FMath::Exp(-T * 9.f);
		if (A <= 0.f || (Q.Kind == BSPoint::Help && FVector::Dist(Eye, Q.At) < 250.f)) { continue; } // nobody needs to see his own call
		const FVector At = Q.At + FVector(0.f, 0.f, Q.Kind == BSPoint::Enemy ? 120.f : Q.Kind == BSPoint::Look ? 10.f : 60.f);
		const bool bFront = ((At - Eye) | Look.Vector()) > 10.f;
		FVector P = bFront ? Project(At, false) : FVector::ZeroVector;
		const float Mx = 70.f * U, My = 110.f * U;
		const bool bIn = bFront && P.X > Mx && P.X < Wd - Mx && P.Y > My && P.Y < Ht - My;
		if (!bIn)
		{
			// out of view: on the side he would have to turn to
			const float Yaw = float(FRotator::NormalizeAxis((At - Eye).Rotation().Yaw - Look.Yaw)), R = FMath::DegreesToRadians(Yaw);
			FVector2D D(FMath::Sin(R), -FMath::Cos(R));
			const float K = FMath::Min((Wd * 0.5f - Mx) / FMath::Max(0.001f, float(FMath::Abs(D.X))), (Ht * 0.5f - My) / FMath::Max(0.001f, float(FMath::Abs(D.Y))));
			P = FVector(Wd * 0.5f + D.X * K, Ht * 0.5f + D.Y * K, 0.f);
		}
		const FLinearColor C = A_(Q.Kind == BSPoint::Enemy ? Hx(0xf0452f) : Q.Kind == BSPoint::Look ? Ink : Gold, A);
		const float S = (13.f + 16.f * In) * U;
		auto Tile = [&](float R, const FLinearColor& Cl)
		{
			for (const float Sg : { -1.f, 1.f }) { FCanvasTriangleItem Tr(FVector2D(P.X - R, P.Y), FVector2D(P.X, P.Y + Sg * R), FVector2D(P.X + R, P.Y), GWhiteTexture); Tr.SetColor(Cl); Tr.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(Tr); }
		};
		Tile(S + 2.5f * U, FLinearColor(0.f, 0.f, 0.f, 0.6f * A));
		Tile(S, C);
		const int32 Si = Gs->SiteAt(Q.At, 1200.f);
		const FString Site = Si < 0 || Gs->Mode != EBSMode::Bomb ? FString() : Si ? TEXT(" B") : TEXT(" A");
		const TCHAR* Sign = Q.Kind == BSPoint::Enemy ? TEXT("!") : Q.Kind == BSPoint::Help ? TEXT("+") : Q.Kind == BSPoint::Wait ? TEXT("II") : Q.Kind == BSPoint::Go ? TEXT("\u203A") : TEXT("");
		Text(Sign, P.X, P.Y - 12.f * U, A_(Hx(0x14150f), A), Get(18.f * U, C7), 1);
		static const TCHAR* Words[] = { TEXT(""), TEXT("Enemy"), TEXT("Go"), TEXT("Wait"), TEXT("Help"), TEXT("Bomb") };
		const FString Word = Words[FMath::Min<int32>(Q.Kind, BSPoint::Num - 1)] + (Q.Kind == BSPoint::Look ? FString() : Site);
		if (!Word.IsEmpty()) { Text(Word, P.X, P.Y - 42.f * U, C, Get(20.f * U, C6, 40), 1); }
		Text(FString::Printf(TEXT("%s  %d m"), *Q.Who, FMath::RoundToInt32(FVector::Dist(Eye, Q.At) / 100.f)), P.X, P.Y + 16.f * U, A_(Pale, 0.9f * A), Get(14.f * U, B5), 1);
	}
}

/** Four things to say about the place he points at. */
void ABSHUD::Wheel(const ABSPlayerController* Pc)
{
	const float Cx = Canvas->ClipX * 0.5f, Cy = Canvas->ClipY * 0.5f;
	const int32 K = Pc->WheelPick();
	static const TCHAR* Words[] = { TEXT("ENEMY"), TEXT("GO"), TEXT("WAIT"), TEXT("HELP") };
	static const FVector2D D[] = { FVector2D(0, -1), FVector2D(1, 0), FVector2D(0, 1), FVector2D(-1, 0) };
	for (int32 I = 0; I < 4; ++I)
	{
		const bool bOn = I == K;
		const float X = Cx + float(D[I].X) * 150.f * U, Y = Cy + float(D[I].Y) * 92.f * U, W = 128.f * U, H = 44.f * U;
		DrawRect(bOn ? (I == 0 ? Hx(0xd8503f, 0.95f) : A_(Gold, 0.95f)) : Hx(0x090a08, 0.72f), X - W * 0.5f, Y - H * 0.5f, W, H);
		Text(Words[I], X, Y - 14.f * U, bOn ? Hx(0x14150f) : Ink, Get(22.f * U, C6, 100), 1);
	}
	Dot(Cx + float(Pc->WheelAt.X) * 0.6f * U, Cy - float(Pc->WheelAt.Y) * 0.6f * U, 4.f * U, FLinearColor::White);
}

/** The clock, the score, and how many are still standing. */
void ABSHUD::Top(const ABSGameState* Gs)
{
	const float Cx = Canvas->ClipX * 0.5f, Left = FMath::Max(0.f, Gs->EndsAt - Gs->Clock()), Y = 18.f * U, H = 44.f * U;
	auto Back = [&](float X, float W) { Ramp(X, Y, W, H, Hx(0x090a08, 0.78f), Hx(0x090a08, 0.5f), false); };
	if (Gs->Mode == EBSMode::Kill)
	{
		Back(Cx - 110.f * U, 220.f * U);
		DrawRect(Gold, Cx - 110.f * U, Y + H, 220.f * U, 2.f * U);
		Text(FString::Printf(TEXT("WAVE %d"), Gs->Wave), Cx - 94.f * U, Y + 7.f * U, Ink, Get(25.f * U, C6, 100));
		Text(FString::FromInt(Gs->Left), Cx + 94.f * U, Y + 1.f * U, Sand, Get(34.f * U, C6, 10), 2);
		return;
	}
	const bool bBomb = Gs->Phase == EBSPhase::Planted, bWait = Gs->Phase != EBSPhase::Live && !bBomb;
	const FString Time = bBomb ? FString::FromInt(FMath::CeilToInt32(Left)) : FString::Printf(TEXT("%d:%02d"), int32(FMath::CeilToFloat(Left)) / 60, int32(FMath::CeilToFloat(Left)) % 60);
	Back(Cx - 56.f * U, 112.f * U);
	if (bBomb)
	{
		// the bomb beside its seconds, and a bar that runs out; the bar turns when there is no time left to cut the wires
		const float Bw = 112.f * U, K = FMath::Clamp(Left / 40.f, 0.f, 1.f);
		const FLinearColor C = Left < 5.f ? Hx(0xff3b28) : Left < 10.f ? Hx(0xff6a55) : Hx(0xe3a13c);
		Icon(TEXT("c4"), Cx - 27.f * U, Y + 11.f * U, 22.f * U, A_(C, FMath::Fmod(Left, Left < 10.f ? 0.5f : 1.f) > (Left < 10.f ? 0.25f : 0.5f) ? 1.f : 0.45f), 1);
		DrawRect(Hx(0x090a08, 0.8f), Cx - Bw * 0.5f, Y + H, Bw, 4.f * U);
		DrawRect(C, Cx - Bw * 0.5f, Y + H, Bw * K, 4.f * U);
	}
	Text(Time, bBomb ? Cx + 20.f * U : Cx, Y + 6.f * U, bBomb ? (Left < 10.f ? Hx(0xff6a55) : Ink) : Left < 10.f && !bWait ? Red : bWait ? Dim : Ink, Get(27.f * U, C6, 80), 1);
	if (Gs->Mode == EBSMode::Free)
	{
		return;
	}
	const APlayerController* Pc = GetOwningPlayerController();
	const ABSPlayerState* Own = Pc ? Pc->GetPlayerState<ABSPlayerState>() : nullptr;
	for (int32 T = 0; T < 2; ++T)
	{
		const float D = T ? 1.f : -1.f, X = Cx + D * 85.f * U;
		Back(X - 28.f * U, 56.f * U);
		DrawRect(Side(T), X - 28.f * U, Y + H, 56.f * U, 2.f * U);
		Text(FString::FromInt(T ? Gs->ScoreCT : Gs->ScoreT), X, Y + 2.f * U, Ink, Get(32.f * U, C6), 1);
		// who is still up: the same order all match, the nearest to the score first
		TArray<const ABSPlayerState*> L;
		for (const APlayerState* P : Gs->PlayerArray) { const ABSPlayerState* S = Cast<ABSPlayerState>(P); if (S && S->Team == T) { L.Add(S); } }
		L.Sort([](const ABSPlayerState& A, const ABSPlayerState& B) { return A.GetPlayerId() < B.GetPlayerId(); });
		const float Sz = 38.f * U, Step = 43.f * U;
		for (int32 I = 0; I < L.Num(); ++I)
		{
			const float Px = Cx + D * 121.f * U + D * I * Step - (D > 0.f ? 0.f : Sz), Py = Y + 3.f * U;
			const bool bOn = L[I]->bAlive;
			Portrait(L[I], Px, Py, Sz, bOn ? 1.f : 0.20f);
			DrawRect(bOn ? L[I] == Own ? FLinearColor::White : Side(T) : Hx(0x6a675e, 0.5f), Px, Py + Sz, Sz, 3.f * U);
			if (!bOn) { DrawLine(Px + Sz * 0.24f, Py + Sz * 0.24f, Px + Sz * 0.76f, Py + Sz * 0.76f, Hx(0xe0503f, 0.85f), 2.4f * U); DrawLine(Px + Sz * 0.76f, Py + Sz * 0.24f, Px + Sz * 0.24f, Py + Sz * 0.76f, Hx(0xe0503f, 0.85f), 2.4f * U); }
		}
	}
}

void ABSHUD::Feed(ABSGameState* Gs)
{
	float Y = 20.f * U;
	const float Wd = Canvas->ClipX, Px = 20.f;
	const APlayerState* Own = GetOwningPlayerController() ? GetOwningPlayerController()->PlayerState : nullptr;
	const FString Me = Own ? Own->GetPlayerName() : FString();
	for (FBSFeed& F : Gs->Feed)
	{
		F.Age += GetWorld()->GetDeltaSeconds();
		if (F.Age > 6.f)
		{
			continue;
		}
		const float A = FMath::Clamp(6.f - F.Age, 0.f, 1.f), In = FMath::Exp(-F.Age * 12.f);
		// what did it, and how: outlines, nothing to read
		TArray<FString, TInlineAllocator<8>> L;
		if (F.Flags & 4) { L.Add(TEXT("air")); }
		if (F.Flags & 2) { L.Add(TEXT("noscope")); }
		L.Add(F.Gun == BSGuns::Bomb ? FString(TEXT("c4")) : FString(BSGuns::List[FMath::Min<int32>(F.Gun, BSGuns::Num - 1)].Key));
		if (F.Flags & 1) { L.Add(TEXT("smoke_through")); }
		if (F.Flags & 8) { L.Add(TEXT("wall")); }
		if (F.bHead) { L.Add(TEXT("head")); }
		UBSAssets* As = UBSAssets::Get(this);
		const float G = 11.f * U, Hi = 21.f * U, Wk = Wide(F.Killer, Px), Wv = Wide(F.Victim, Px);
		float W = Wk + Wv + G * (F.Killer.IsEmpty() ? 2.f : 3.f);
		for (const FString& N : L)
		{
			const FSlateBrush* B = As ? As->Picture(TEXT("ic_") + N) : nullptr;
			W += (B ? Hi * B->ImageSize.X / FMath::Max(1.f, float(B->ImageSize.Y)) : 0.f) + G;
		}
		const bool bKill = !Me.IsEmpty() && F.Killer == Me, bDied = !Me.IsEmpty() && F.Victim == Me;
		float X = Wd - 20.f * U - W + In * 60.f * U;
		const float K = bKill || bDied ? 1.45f : 1.f;
		Ramp(X, Y, W, 32.f * U, Hx(0x090a08, 0.3f * K * A), Hx(0x090a08, 0.62f * K * A), true);
		if (bKill || bDied) { DrawRect(A_(bKill ? Gold : Red, A), X + W, Y, 3.f * U, 32.f * U); }
		X += G;
		if (!F.Killer.IsEmpty())
		{
			X += Say(F.Killer, X, Y + 3.f * U, A_(Side(F.KillerTeam), A), Px) + G;
		}
		for (const FString& N : L)
		{
			X += Icon(N, X, Y + 5.5f * U, Hi, A_(N == TEXT("head") ? Hx(0xf0452f) : Ink, A)) + G;
		}
		Say(F.Victim, X, Y + 3.f * U, A_(Side(F.VictimTeam), A), Px);
		Y += 36.f * U * (1.f - In * 0.4f);
	}
}

void ABSHUD::Pick(const ABSPlayerController* Pc)
{
	static const int32 L[] = { BSGuns::AK, BSGuns::G3, BSGuns::M4, BSGuns::G36, BSGuns::AWP, BSGuns::R700 };
	const float X = 26.f * U, W = 420.f * U, Rh = 45.f * U, H = 52.f * U + Rh * 6.f, Y = FMath::Max(300.f * U, (Canvas->ClipY - H) * 0.5f + 40.f * U);
	Ramp(X, Y, W, H, Hx(0x0b0c0a, 0.93f), Hx(0x0b0c0a, 0.78f), true);
	DrawRect(Gold, X, Y, W, 2.f * U);
	Text(TEXT("BUY"), X + 20.f * U, Y + 13.f * U, Ink, Get(20.f * U, C6, 200));
	Text(FString::Printf(TEXT("%d s"), FMath::Max(0, FMath::CeilToInt32(Pc->BuyLeft()))), X + W - 20.f * U, Y + 16.f * U, Dim, Get(15.f * U, C5, 60), 2);
	for (int32 I = 0; I < 6; ++I)
	{
		const bool bOn = L[I] == Pc->Rifle;
		const float Ly = Y + 52.f * U + I * Rh;
		DrawRect(Hx(0xe3dfd3, 0.08f), X, Ly, W, 1.f);
		if (bOn) { DrawRect(A_(Gold, 0.14f), X, Ly, W, Rh); DrawRect(Gold, X, Ly, 2.5f * U, Rh); }
		DrawRect(bOn ? Gold : Hx(0xe3dfd3, 0.16f), X + 20.f * U, Ly + 11.f * U, 23.f * U, 23.f * U);
		Text(FString::FromInt(I + 1), X + 31.5f * U, Ly + 11.f * U, bOn ? Hx(0x14150f) : Ink, Get(17.f * U, C6), 1);
		Icon(BSGuns::List[L[I]].Key, X + 122.f * U, Ly + 9.f * U, 28.f * U, bOn ? Ink : Pale, 1);
		Text(BSGuns::List[L[I]].Name, X + 200.f * U, Ly + 8.f * U, bOn ? Hx(0xffffff) : Ink, Get(22.f * U, C6, 50));
	}
}

/** The match is over: who won, by how much, and what it did to the rank. */
void ABSHUD::End(const ABSPlayerController* Pc, const ABSGameState* Gs)
{
	const float Wd = Canvas->ClipX, Ht = Canvas->ClipY, Cx = Wd * 0.5f;
	const ABSPlayerState* Own = Pc->GetPlayerState<ABSPlayerState>();
	const UBSProfile* P = UBSProfile::Get(this);
	DoneT += FMath::Min(0.05f, float(FApp::GetDeltaTime()));
	if (GetWorld()->GetTimeSeconds() - DoneSeen > 1.f) { DoneT = 0.f; }
	DoneSeen = GetWorld()->GetTimeSeconds();
	const float A = FMath::Clamp(DoneT * 2.5f, 0.f, 1.f), In = FMath::Exp(-DoneT * 4.f), Y = 130.f * U, H = 236.f * U;
	DrawRect(Hx(0x060705, 0.55f * A), 0.f, 0.f, Wd, Ht);
	Ramp(0.f, Y, Wd * 0.3f, H, Hx(0x090a08, 0.f), Hx(0x090a08, 0.88f * A), true);
	DrawRect(Hx(0x090a08, 0.88f * A), Wd * 0.3f, Y, Wd * 0.4f, H);
	Ramp(Wd * 0.7f, Y, Wd * 0.3f, H, Hx(0x090a08, 0.88f * A), Hx(0x090a08, 0.f), true);
	for (const float L : { Y, Y + H })
	{
		Ramp(Wd * 0.15f, L, Wd * 0.35f, 1.5f * U, Hx(0xe3dfd3, 0.f), Hx(0xe3dfd3, 0.4f * A), true);
		Ramp(Cx, L, Wd * 0.35f, 1.5f * U, Hx(0xe3dfd3, 0.4f * A), Hx(0xe3dfd3, 0.f), true);
	}
	const bool bTeams = Gs->Mode != EBSMode::Free && Gs->Mode != EBSMode::Kill;
	const int32 Ours = Own && Own->Team == 1 ? Gs->ScoreCT : Gs->ScoreT, Them = Own && Own->Team == 1 ? Gs->ScoreT : Gs->ScoreCT;
	const FString Big = bTeams ? (Ours > Them ? TEXT("VICTORY") : Ours < Them ? TEXT("DEFEAT") : TEXT("DRAW")) : Upper(Gs->Msg.IsEmpty() ? FString(TEXT("Match over")) : Gs->Msg);
	Text(Big, Cx, Y + 20.f * U, A_(Ink, A), Get(68.f * U, C6, 320 + int32(300 * In)), 1);
	if (bTeams)
	{
		const float Ya = Y + 104.f * U;
		Text(FString::FromInt(Gs->ScoreT), Cx - 26.f * U, Ya, A_(Sand, A), Get(52.f * U, C6), 2);
		Text(TEXT("\u2013"), Cx, Ya - 2.f * U, A_(Ink, A), Get(46.f * U, C6), 1);
		Text(FString::FromInt(Gs->ScoreCT), Cx + 26.f * U, Ya, A_(Steel, A), Get(52.f * U, C6), 0);
	}
	if (Own)
	{
		FString S = FString::Printf(TEXT("%d kills    %d deaths"), Own->Kills, Own->Deaths);
		if (P && Gs->bRanked && P->LastChange) { S += FString::Printf(TEXT("    %s%d rating"), P->LastChange > 0 ? TEXT("+") : TEXT(""), P->LastChange); }
		Text(S, Cx, Y + (bTeams ? 178.f : 130.f) * U, A_(Hx(0xc9c5b9), A), Get(21.f * U, C5, 50), 1);
	}
	Scores(410.f, A);
	// three things to take away: the best moment, what got better, what is next
	const ABSPlayerController::FSum& Q = Pc->Sum;
	const float In3 = FMath::Clamp(DoneT * 2.f - 1.2f, 0.f, 1.f), Ww = 860.f * U, X0 = Cx - Ww * 0.5f, Gap = 12.f * U, W3 = (Ww - 2.f * Gap) / 3.f, Hh = 104.f * U, Yy = FMath::Min(ScoresEnd + 14.f * U, Ht - Hh - 24.f * U) + (1.f - In3) * 14.f * U;
	const FString* Tx[3][2] = { { &Q.Moment, &Q.MomentSub }, { &Q.Stat, &Q.StatSub }, { &Q.Goal, &Q.GoalSub } };
	static const TCHAR* Kick[] = { TEXT("BEST MOMENT"), TEXT("THIS MATCH"), TEXT("NEXT") };
	for (int32 I = 0; I < 3; ++I)
	{
		if (Tx[I][0]->IsEmpty() || In3 <= 0.f) { continue; }
		const float X = X0 + I * (W3 + Gap);
		DrawRect(Hx(0x0b0c0a, 0.92f * In3), X, Yy, W3, Hh);
		DrawRect(A_(I == 1 ? Steel : Gold, In3), X, Yy, W3, 2.f * U);
		Text(Kick[I], X + 18.f * U, Yy + 13.f * U, A_(Dim, In3), Get(14.f * U, C5, 130));
		Text(*Tx[I][0], X + 18.f * U, Yy + 34.f * U, A_(Ink, In3), Get(Tx[I][0]->Len() > 26 ? 19.f * U : 23.f * U, C6, 10));
		Text(*Tx[I][1], X + 18.f * U, Yy + 69.f * U, A_(Hx(0xc9c5b9), In3), Get(16.f * U, C5, 20));
	}
}

void ABSHUD::Scores(float Top_, float Al)
{
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	const float Wb = 860.f * U, X = (Canvas->ClipX - Wb) * 0.5f;
	const bool bOne = Gs->Mode == EBSMode::Free;
	const APlayerState* Own = GetOwningPlayerController()->PlayerState;
	TArray<const ABSPlayerState*> L[2];
	for (const APlayerState* P : Gs->PlayerArray)
	{
		if (const ABSPlayerState* S = Cast<ABSPlayerState>(P)) { L[bOne ? 1 : FMath::Clamp<int32>(S->Team, 0, 1)].Add(S); }
	}
	const bool bKill = Gs->Mode == EBSMode::Kill;
	const float Row = 37.f * U;
	float H = 58.f * U + 12.f * U;
	for (int32 T = 0; T < 2; ++T) { if (!(bOne || bKill) || T == 1) { H += 70.f * U + L[T].Num() * Row + 10.f * U; } }
	float Y = Top_ * U;
	Ramp(X, Y, Wb, H, Hx(0x0b0c0a, 0.94f * Al), Hx(0x0b0c0a, 0.87f * Al), false);
	DrawRect(A_(Gold, Al), X, Y, Wb, 2.f * U);
	const FBSMap::FEntry* M = FBSMap::Find(Gs->MapId);
	Text(Gs->Mode == EBSMode::Bomb ? (Gs->bRanked ? TEXT("RANKED") : Gs->Camp() ? Gs->Camp()->Name() : TEXT("BOMB DEFUSAL")) : bKill ? TEXT("KILL HOUSE") : bOne ? TEXT("DEATHMATCH") : TEXT("TEAM MATCH"), X + 24.f * U, Y + 15.f * U, A_(Ink, Al), Get(22.f * U, C6, 200));
	FString Say_ = M ? FString(M->Name) : FString();
	if (const UBSOnline* On = UBSOnline::Get(this); On && !On->Code.IsEmpty()) { Say_ = FString(TEXT("Code ")) + On->Code + TEXT("     ") + Say_; }
	Text(Say_, X + Wb - 24.f * U, Y + 18.f * U, A_(Dim, Al), Get(17.f * U, C5, 60), 2);
	Y += 58.f * U;
	for (int32 T = bOne || bKill ? 1 : 0; T < 2; ++T)
	{
		TArray<const ABSPlayerState*>& Q = L[T];
		Q.Sort([](const ABSPlayerState& A, const ABSPlayerState& B) { return A.Kills != B.Kills ? A.Kills > B.Kills : A.Deaths < B.Deaths; });
		const FLinearColor C = bOne ? Ink : Side(T);
		DrawRect(Hx(0xe3dfd3, 0.06f * Al), X, Y, Wb, 36.f * U);
		DrawRect(A_(C, Al), X, Y, 3.f * U, 36.f * U);
		Text(bOne ? TEXT("PLAYERS") : T ? TEXT("COUNTER-TERRORISTS") : TEXT("TERRORISTS"), X + 24.f * U, Y + 5.f * U, A_(C, Al), Get(20.f * U, C6, 150));
		if (!bOne && !bKill) { Text(FString::FromInt(T ? Gs->ScoreCT : Gs->ScoreT), X + Wb - 24.f * U, Y + 4.f * U, A_(C, Al), Get(22.f * U, C6), 2); }
		Y += 40.f * U;
		const float K0 = X + Wb - 260.f * U, K1 = X + Wb - 150.f * U, K2 = X + Wb - 24.f * U;
		const FSlateFontInfo Hf = Get(14.f * U, C5, 130);
		Text(TEXT("PLAYER"), X + 20.f * U + Row, Y + 3.f * U, A_(Dim, Al), Hf);
		Text(TEXT("KILLS"), K0, Y + 3.f * U, A_(Dim, Al), Hf, 2);
		Text(TEXT("DEATHS"), K1, Y + 3.f * U, A_(Dim, Al), Hf, 2);
		Text(TEXT("PING"), K2, Y + 3.f * U, A_(Dim, Al), Hf, 2);
		Y += 30.f * U;
		for (const ABSPlayerState* S : Q)
		{
			const bool bMe = S == Own, bUp = S->bAlive || Gs->Mode != EBSMode::Bomb;
			const FLinearColor Cc = A_(bMe ? Hx(0xffffff) : bUp ? Ink : Hx(0x85827a), Al);
			if (bMe) { DrawRect(A_(Gold, 0.13f * Al), X, Y, Wb, Row); }
			DrawRect(Hx(0xe3dfd3, 0.07f * Al), X, Y, Wb, 1.f);
			const FSlateFontInfo F = Get(20.f * U, C5, 30);
			Portrait(S, X + 10.f * U, Y + 3.f * U, Row - 6.f * U, (bUp ? 1.f : 0.35f) * Al);
			Text(S->GetPlayerName(), X + 20.f * U + Row, Y + 5.f * U, Cc, F);
			Text(FString::FromInt(S->Kills), K0, Y + 5.f * U, Cc, F, 2);
			Text(FString::FromInt(S->Deaths), K1, Y + 5.f * U, Cc, F, 2);
			Text(S->IsABot() ? TEXT("Bot") : FString::FromInt(FMath::RoundToInt(S->GetPingInMilliseconds())), K2, Y + 6.f * U, A_(Dim, Al), Get(17.f * U, C5, 30), 2);
			Y += Row;
		}
		Y += 10.f * U;
	}
	ScoresEnd = Y + 12.f * U;
}

/** The toss that decides who attacks first. It lands on your own side. */
void ABSHUD::Coin(float T, int32 Team)
{
	const float Fly = 2.6f, K = FMath::Clamp(T / Fly, 0.f, 1.f), Out = FMath::Clamp((4.6f - T) * 3.f, 0.f, 1.f);
	const float Cx = Canvas->ClipX * 0.5f, R = 74.f * U, Cy = Canvas->ClipY * 0.5f - 60.f * U - FMath::Sin(K * UE_PI) * 210.f * U;
	// it slows as it comes down, and always ends face on
	const float Turn = (1.f - FMath::Pow(1.f - K, 1.6f)) * UE_PI * 14.f, F = FMath::Cos(Turn);
	const int32 Face = F >= 0.f ? Team : 1 - Team;
	const float H = FMath::Max(FMath::Abs(F) * R, 5.f * U), Rim = FMath::Abs(FMath::Sin(Turn)) * 12.f * U;
	const FLinearColor C = Side(Face), Dark = C * 0.35f;
	const float Step = FMath::Max(1.f, 1.5f * U);
	auto Disc = [&](float Y0, float Rx, float Ry, FLinearColor Q) { Q.A = Out; for (float Y = -Ry; Y < Ry; Y += Step) { const float W = Rx * FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Square((Y + Step * 0.5f) / Ry))); DrawRect(Q, Cx - W, Y0 + Y, W * 2.f, Step); } };
	Disc(Cy + Rim, R, H, Dark);
	Disc(Cy, R, H, C * 0.7f);
	Disc(Cy, R * 0.86f, H * 0.86f, C);
	Disc(Cy, R * 0.8f, H * 0.8f, C * 0.55f);
	if (FMath::Abs(F) > 0.75f)
	{
		Say(Face == 1 ? TEXT("CT") : TEXT("T"), Cx, Cy - 38.f * U, A_(Ink, Out * FMath::Min(1.f, (FMath::Abs(F) - 0.75f) * 6.f)), 64.f, 1);
	}
	if (K >= 1.f)
	{
		Say(Team == 1 ? TEXT("You defend first") : TEXT("You attack first"), Cx, Cy + 96.f * U, A_(Ink, Out), 30.f, 1);
	}
}
