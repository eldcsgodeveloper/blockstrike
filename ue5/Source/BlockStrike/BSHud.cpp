#include "BSGame.h"
#include "BSAssets.h"
#include "BSCharacter.h"
#include "BSKillCam.h"
#include "BSNade.h"
#include "BSOnline.h"
#include "BSProfile.h"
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
#include "Styling/CoreStyle.h"

namespace
{
	const FLinearColor Ink(0.92f, 0.91f, 0.86f, 1.f), Dim(0.62f, 0.62f, 0.58f, 1.f), Sand(0.86f, 0.62f, 0.26f, 1.f), Steel(0.36f, 0.6f, 0.92f, 1.f), Red(0.86f, 0.16f, 0.1f, 1.f), Green(0.5f, 0.92f, 0.5f, 1.f);
	FLinearColor A_(FLinearColor C, float A) { C.A *= A; return C; }
	const FLinearColor& Side(int32 Team) { return Team == 1 ? Steel : Sand; }
	/** Slate measures letters in points; this gives the font whose capitals fill Px pixels. */
	FSlateFontInfo Face(float Px, bool bBold) { return FCoreStyle::GetDefaultFontStyle(bBold ? "BoldCondensed" : "Regular", FMath::Clamp(FMath::RoundToInt(Px * 0.75f), 5, 200)); }
}

float ABSHUD::Wide(const FString& S, float Px, bool bBold) const
{
	return S.IsEmpty() || !FSlateApplication::IsInitialized() ? 0.f : float(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(S, Face(Px * U, bBold)).X);
}

float ABSHUD::Say(const FString& S, float X, float Y, const FLinearColor& C, float Px, int32 Align, bool bBold)
{
	const float W = Wide(S, Px, bBold);
	if (W <= 0.f || C.A <= 0.01f)
	{
		return W;
	}
	const FSlateFontInfo F = Face(Px * U, bBold);
	static UFont* Runtime = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	FCanvasTextItem T(FVector2D(X - W * (Align == 1 ? 0.5f : Align == 2 ? 1.f : 0.f), Y), FText::FromString(S), Runtime, C);
	T.SlateFontInfo = F; // the font only says "draw these letters as they come"; this is the face
	T.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.75f * C.A), FVector2D(1.f, 1.f) * FMath::Max(1.f, 1.5f * U));
	Canvas->DrawItem(T);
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
	FCanvasTileItem Under(FVector2D(X + 1.5f * U, Y + 1.5f * U), T->GetResource(), FVector2D(W, H), FLinearColor(0.f, 0.f, 0.f, 0.6f * C.A));
	Under.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Under);
	FCanvasTileItem I(FVector2D(X, Y), T->GetResource(), FVector2D(W, H), C);
	I.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(I);
	return W;
}

void ABSHUD::Plate(float X, float Y, float W, float H, float A)
{
	DrawRect(FLinearColor(0.012f, 0.014f, 0.016f, A), X, Y, W, H);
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
	const float Wd = Canvas->ClipX, Ht = Canvas->ClipY, Cx = Wd * 0.5f, Cy = Ht * 0.5f;
	U = Ht / 1080.f;
	const float Now = GetWorld()->GetTimeSeconds();

	if (Me && !Me->bDead)
	{
		if (Me->HurtFlash > 0.f)
		{
			// red at the edges, and a mark toward whoever did it
			for (int32 I = 0; I < 8; ++I)
			{
				const float A = Me->HurtFlash * 0.05f, W = Wd * (0.02f + 0.012f * I), H = Ht * (0.02f + 0.012f * I);
				const FLinearColor C(0.45f, 0.f, 0.f, A);
				DrawRect(C, 0.f, 0.f, W, Ht);
				DrawRect(C, Wd - W, 0.f, W, Ht);
				DrawRect(C, W, 0.f, Wd - W * 2.f, H);
				DrawRect(C, W, Ht - H, Wd - W * 2.f, H);
			}
			const float A = FMath::DegreesToRadians(float((Me->HurtFrom - Me->GetActorLocation()).Rotation().Yaw - Me->LookRot().Yaw)), R = 130.f * U;
			const FVector2D D(FMath::Sin(A), -FMath::Cos(A)), S(-D.Y, D.X), P = FVector2D(Cx, Cy) + D * R;
			for (int32 I = -10; I <= 10; ++I)
			{
				const FVector2D Q = P + S * I * 2.4f * U - D * FMath::Square(I * 0.32f) * U;
				DrawLine(Q.X, Q.Y, Q.X + D.X * (11.f - FMath::Abs(I)) * U, Q.Y + D.Y * (11.f - FMath::Abs(I)) * U, A_(Red, FMath::Min(1.f, Me->HurtFlash * 1.5f)), 2.4f * U);
			}
		}
		if (Me->Scope)
		{
			const float Rad = Ht * 0.46f, Step = FMath::Max(2.f, 2.f * U);
			for (float Y = 0.f; Y < Ht; Y += Step)
			{
				const float Dy = Y + Step * 0.5f - Cy, Half = FMath::Abs(Dy) < Rad ? FMath::Sqrt(Rad * Rad - Dy * Dy) : 0.f;
				DrawRect(FLinearColor::Black, 0.f, Y, Cx - Half, Step);
				DrawRect(FLinearColor::Black, Cx + Half, Y, Wd - Cx - Half, Step);
			}
			const float Fine = FMath::Max(1.f, 1.5f * U), Blur = FMath::Clamp(Me->Spread, 0.f, 8.f) * 2.f * U;
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.9f), Cx - Rad, Cy - Fine * 0.5f - Blur * 0.5f, Rad * 2.f, Fine + Blur);
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.9f), Cx - Fine * 0.5f - Blur * 0.5f, Cy - Rad, Fine + Blur, Rad * 2.f);
			for (int32 I = 0; I < 4; ++I)
			{
				const float Dx = I < 2 ? (I ? 1.f : -1.f) : 0.f, Dy = I < 2 ? 0.f : (I == 2 ? 1.f : -1.f), T = 4.f * U;
				DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.95f), Dx ? (Dx < 0.f ? Cx - Rad : Cx + Rad * 0.45f) : Cx - T * 0.5f, Dy ? (Dy < 0.f ? Cy - Rad : Cy + Rad * 0.45f) : Cy - T * 0.5f, Dx ? Rad * 0.55f : T, Dy ? Rad * 0.55f : T);
			}
		}
		else if (!Me->Def().bSniper)
		{
			static const FBSCross Plain;
			const UBSAssets* As = UBSAssets::Get(this);
			const float Open = FMath::Tan(FMath::DegreesToRadians(Me->Spread)) / 1.246f * 540.f;
			(As ? As->Cross : Plain).Draw(U, Open, [&](float X, float Y, float W, float H, const FLinearColor& C) { DrawRect(C, FMath::RoundToFloat(Cx + X), FMath::RoundToFloat(Cy + Y), FMath::Max(1.f, FMath::RoundToFloat(W)), FMath::Max(1.f, FMath::RoundToFloat(H))); });
		}
		if (Me->HitMark > 0.f)
		{
			const FLinearColor Hc = Me->bHitHead ? Red : FLinearColor(1.f, 1.f, 1.f, 0.9f);
			for (int32 I = 0; I < 4; ++I)
			{
				const float Sx = I & 1 ? 1.f : -1.f, Sy = I & 2 ? 1.f : -1.f;
				DrawLine(Cx + Sx * 7.f * U, Cy + Sy * 7.f * U, Cx + Sx * 15.f * U, Cy + Sy * 15.f * U, Hc, 2.f * U);
			}
		}
		if (Me->BlindLeft > 0.f)
		{
			// white until the last part, which clears slowly
			const float K = Me->BlindLeft / FMath::Max(0.1f, FMath::Min(Me->BlindFull, 1.6f));
			DrawRect(FLinearColor(1.f, 1.f, 1.f, FMath::Clamp(K * 1.15f, 0.f, 1.f)), 0.f, 0.f, Wd, Ht);
		}

		// health and ammunition
		const int32 Hp = FMath::CeilToInt(Me->Health);
		Plate(36.f * U, Ht - 92.f * U, 190.f * U, 56.f * U);
		const float Nw = Say(FString::FromInt(Hp), 52.f * U, Ht - 88.f * U, Hp <= 25 ? Red : Ink, 40.f);
		DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.12f), 52.f * U + FMath::Max(Nw, 56.f * U) + 12.f * U, Ht - 67.f * U, 88.f * U, 6.f * U);
		DrawRect(Hp <= 25 ? Red : Ink, 52.f * U + FMath::Max(Nw, 56.f * U) + 12.f * U, Ht - 67.f * U, 88.f * U * Me->Health / 100.f, 6.f * U);
		Plate(Wd - 286.f * U, Ht - 92.f * U, 250.f * U, 56.f * U);
		if (Me->Def().Slot < 3)
		{
			const float Rw = Say(Other ? FString() : FString::FromInt(Me->GetReserve()), Wd - 52.f * U, Ht - 72.f * U, Dim, 22.f, 2);
			Say(Other ? FString() : FString::FromInt(Me->GetMag()), Wd - 62.f * U - Rw, Ht - 88.f * U, Me->GetMag() <= Me->Def().Mag / 5 ? Red : Ink, 40.f, 2);
		}
		{
			// knives and grenades have the panel to themselves
			const bool bLong = Me->Def().Slot < 3;
			Icon(Me->Def().Key, Wd - (bLong ? 272.f : 161.f) * U, Ht - (bLong ? 79.f : 86.f) * U, (bLong ? (Me->Def().Slot == 2 ? 34.f : 29.f) : 44.f) * U, bLong ? Dim : Ink, bLong ? 0 : 1);
		}
		if (!Other && Gs->Mode == EBSMode::Bomb)
		{
			float X = Wd - 40.f * U;
			for (int32 I = 2; I >= 0; --I)
			{
				if (Me->Nades[I] > 0)
				{
					X -= Icon(BSGuns::List[BSGuns::HE + I].Key, X, Ht - 136.f * U, 34.f * U, Me->Held == BSGuns::HE + I ? Ink : Dim, 2) + 8.f * U;
				}
			}
		}
		if (Me->bHasBomb)
		{
			const bool bOn = Gs->SiteAt(Me->GetActorLocation()) >= 0;
			Icon(TEXT("c4"), 48.f * U, Ht - 142.f * U, 40.f * U, bOn ? Green : Sand);
		}
		// what E would do
		FString Hint;
		if (!Other && Me->UseSince <= 0.f)
		{
			if (Gs->Phase == EBSPhase::Live && Me->bHasBomb && Gs->SiteAt(Me->GetActorLocation()) >= 0)
			{
				Hint = TEXT("E  Plant");
			}
			else if (Gs->Phase == EBSPhase::Planted && Me->IsCT() && Gs->Bomb && FVector::Dist2D(Gs->Bomb->GetActorLocation(), Me->GetActorLocation()) < 150.f)
			{
				Hint = TEXT("E  Defuse");
			}
			else if (const ABSDrop* D = Me->DropNear())
			{
				Hint = FString(TEXT("E  ")) + BSGuns::List[FMath::Min<int32>(D->Gun, BSGuns::Num - 1)].Name;
			}
		}
		Say(Hint, Cx, Cy + 130.f * U, Ink, 24.f, 1);
		if (Me->UseSince > 0.f)
		{
			const float K = FMath::Clamp((Gs->Clock() - Me->UseSince) / (Me->Team == 0 ? 3.2f : 5.f), 0.f, 1.f), W = 300.f * U;
			Plate(Cx - W * 0.5f - 3.f * U, Cy + 130.f * U, W + 6.f * U, 14.f * U);
			DrawRect(Side(Me->Team), Cx - W * 0.5f, Cy + 133.f * U, W * K, 8.f * U);
		}
	}
	if (Other && !Other->bDead)
	{
		const APlayerState* Ps = Other->GetPlayerState();
		Plate(Cx - 170.f * U, Ht - 150.f * U, 340.f * U, 66.f * U);
		Say(Ps ? Ps->GetPlayerName() : FString(), Cx, Ht - 146.f * U, Side(Other->Team), 28.f, 1);
		Say(Ps && Ps->IsABot() && (Gs->Mode == EBSMode::Bomb || Gs->Mode == EBSMode::Kill) ? TEXT("E  Take over") : TEXT("Click  Next"), Cx, Ht - 112.f * U, Dim, 18.f, 1, false);
	}
	if (Pc->KillT > 0.f)
	{
		const float K = 1.f - Pc->KillT;
		DrawLine(Cx - 8.f * U, Cy + 60.f * U, Cx + 8.f * U, Cy + 76.f * U, A_(Red, FMath::Min(1.f, Pc->KillT * 2.f)), (3.f + 2.f * (1.f - K)) * U);
		DrawLine(Cx + 8.f * U, Cy + 60.f * U, Cx - 8.f * U, Cy + 76.f * U, A_(Red, FMath::Min(1.f, Pc->KillT * 2.f)), (3.f + 2.f * (1.f - K)) * U);
	}
	const ABSKillCam* Cam = ABSKillCam::Get(this);
	if (Cam && Cam->IsOn())
	{
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.85f), 0.f, 0.f, Wd, 96.f * U);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.85f), 0.f, Ht - 96.f * U, Wd, 96.f * U);
		Say(TEXT("FINAL KILL"), Cx, 28.f * U, Ink, 34.f, 1);
		Say(Cam->Killer, Cx, Ht - 70.f * U, Side(Cam->KillerTeam), 34.f, 1);
		return;
	}
	Top(Gs);
	Feed(Gs);
	if (const UBSAssets* Set = UBSAssets::Get(this); Set && Set->bFps)
	{
		Smooth = FMath::Lerp(Smooth, 1.f / FMath::Max(0.0005f, float(FApp::GetDeltaTime())), 0.06f);
		const APlayerState* Ps = Pc->PlayerState;
		const int32 Ping = Ps && GetNetMode() == NM_Client ? FMath::RoundToInt32(Ps->GetPingInMilliseconds()) : -1;
		Say(FString::Printf(TEXT("%d FPS"), FMath::RoundToInt32(Smooth)) + (Ping >= 0 ? FString::Printf(TEXT("   %d ms"), Ping) : FString()), 36.f * U, 24.f * U, Dim, 20.f);
	}
	if (Gs->CoinAt > 0.f && Gs->Clock() - Gs->CoinAt < 4.6f && Mine)
	{
		Coin(Gs->Clock() - Gs->CoinAt, Mine->Team);
	}
	if (Now - Gs->MsgAt < 4.f && !Gs->Msg.IsEmpty())
	{
		const float T = Now - Gs->MsgAt, A = FMath::Clamp(FMath::Min(T * 5.f, (4.f - T) * 2.f), 0.f, 1.f);
		const FLinearColor C = Gs->MsgTone == 1 ? Sand : Gs->MsgTone == 2 ? Steel : Gs->MsgTone == 3 ? Red : Ink;
		const float W = FMath::Max(Wide(Gs->Msg, 42.f), Wide(Gs->MsgSmall, 20.f)) + 90.f * U, H = (Gs->MsgSmall.IsEmpty() ? 66.f : 94.f) * U, Y = 170.f * U;
		Plate(Cx - W * 0.5f, Y, W, H, 0.6f * A);
		DrawRect(A_(C, A), Cx - W * 0.5f, Y, W, 3.f * U);
		Say(Gs->Msg, Cx, Y + 8.f * U, A_(Ink, A), 42.f, 1);
		Say(Gs->MsgSmall, Cx, Y + 60.f * U, A_(Dim, A), 20.f, 1, false);
	}
	if (Pc->bPick && Mine && !Mine->bDead)
	{
		Pick(Pc);
	}
	if (UBSProfile* P = UBSProfile::Get(this))
	{
		// what was just earned, above the ammunition
		float Y = Ht - 190.f * U;
		for (int32 I = P->Notes.Num() - 1; I >= 0; --I)
		{
			TPair<FString, float>& N = P->Notes[I];
			N.Value -= GetWorld()->GetDeltaSeconds();
			if (N.Value <= 0.f)
			{
				P->Notes.RemoveAt(I);
				continue;
			}
			Say(N.Key, Wd - 40.f * U, Y, A_(Sand, FMath::Min(1.f, N.Value * 2.f)), 22.f, 2);
			Y -= 30.f * U;
		}
	}
	const bool bEnd = Gs->Phase == EBSPhase::Done;
	if (Pc->bScores || bEnd || (Mine && Mine->bDead && !Other && Gs->Mode == EBSMode::Free))
	{
		Scores();
	}
}

/** The clock, the score, and how many are still standing. */
void ABSHUD::Top(const ABSGameState* Gs)
{
	const float Cx = Canvas->ClipX * 0.5f, Left = FMath::Max(0.f, Gs->EndsAt - Gs->Clock());
	if (Gs->Mode == EBSMode::Kill)
	{
		Plate(Cx - 110.f * U, 18.f * U, 220.f * U, 56.f * U);
		Say(FString::Printf(TEXT("WAVE %d"), Gs->Wave), Cx - 92.f * U, 30.f * U, Ink, 26.f);
		Say(FString::FromInt(Gs->Left), Cx + 92.f * U, 22.f * U, Sand, 36.f, 2);
		return;
	}
	const bool bBomb = Gs->Phase == EBSPhase::Planted;
	const FString Time = bBomb ? FString(TEXT("C4")) : FString::Printf(TEXT("%d:%02d"), int32(FMath::CeilToFloat(Left)) / 60, int32(FMath::CeilToFloat(Left)) % 60);
	Plate(Cx - 62.f * U, 18.f * U, 124.f * U, 56.f * U, 0.7f);
	Say(Time, Cx, 25.f * U, bBomb ? (FMath::Fmod(Gs->Clock(), 0.8f) < 0.4f ? Red : Ink) : Left < 10.f && Gs->Phase == EBSPhase::Live ? Red : Ink, 34.f, 1);
	if (Gs->Mode == EBSMode::Free)
	{
		return;
	}
	int32 Up[2] = { 0, 0 }, All[2] = { 0, 0 };
	for (const APlayerState* P : Gs->PlayerArray)
	{
		if (const ABSPlayerState* S = Cast<ABSPlayerState>(P))
		{
			if (S->Team < 2)
			{
				++All[S->Team];
				Up[S->Team] += S->bAlive ? 1 : 0;
			}
		}
	}
	for (int32 T = 0; T < 2; ++T)
	{
		const float D = T ? 1.f : -1.f, X = Cx + D * 97.f * U;
		Plate(X - 33.f * U, 18.f * U, 66.f * U, 56.f * U);
		DrawRect(Side(T), X - 33.f * U, 71.f * U, 66.f * U, 3.f * U);
		Say(FString::FromInt(T ? Gs->ScoreCT : Gs->ScoreT), X, 21.f * U, Side(T), 40.f, 1);
		for (int32 I = 0; I < All[T]; ++I)
		{
			const bool bOn = I < Up[T];
			const float Px = Cx + D * (148.f + I * 26.f) * U;
			DrawRect(bOn ? Side(T) : FLinearColor(0.1f, 0.1f, 0.1f, 0.6f), Px - 10.f * U, 26.f * U, 20.f * U, 40.f * U);
		}
	}
}

void ABSHUD::Feed(ABSGameState* Gs)
{
	float Y = 28.f * U;
	const float Wd = Canvas->ClipX, Px = 20.f;
	for (FBSFeed& F : Gs->Feed)
	{
		F.Age += GetWorld()->GetDeltaSeconds();
		if (F.Age > 6.f)
		{
			continue;
		}
		const float A = FMath::Clamp(6.f - F.Age, 0.f, 1.f);
		// what did it, and how: outlines, nothing to read
		TArray<FString, TInlineAllocator<8>> L;
		if (F.Flags & 4) { L.Add(TEXT("air")); }
		if (F.Flags & 2) { L.Add(TEXT("noscope")); }
		L.Add(F.Gun == BSGuns::Bomb ? FString(TEXT("c4")) : FString(BSGuns::List[FMath::Min<int32>(F.Gun, BSGuns::Num - 1)].Key));
		if (F.Flags & 1) { L.Add(TEXT("smoke_through")); }
		if (F.Flags & 8) { L.Add(TEXT("wall")); }
		if (F.bHead) { L.Add(TEXT("head")); }
		UBSAssets* As = UBSAssets::Get(this);
		const float G = 10.f * U, Hi = 22.f * U, Wk = Wide(F.Killer, Px), Wv = Wide(F.Victim, Px);
		float W = Wk + Wv + G * (F.Killer.IsEmpty() ? 2.f : 3.f);
		for (const FString& N : L)
		{
			const FSlateBrush* B = As ? As->Picture(TEXT("ic_") + N) : nullptr;
			W += (B ? Hi * B->ImageSize.X / FMath::Max(1.f, float(B->ImageSize.Y)) : 0.f) + G;
		}
		float X = Wd - 30.f * U - W;
		Plate(X, Y, W, 34.f * U, 0.6f * A);
		X += G;
		if (!F.Killer.IsEmpty())
		{
			X += Say(F.Killer, X, Y + 3.f * U, A_(Side(F.KillerTeam), A), Px) + G;
		}
		for (const FString& N : L)
		{
			X += Icon(N, X, Y + 6.f * U, Hi, A_(N == TEXT("head") ? FLinearColor(0.95f, 0.25f, 0.18f) : Ink, A)) + G;
		}
		Say(F.Victim, X, Y + 3.f * U, A_(Side(F.VictimTeam), A), Px);
		Y += 40.f * U;
	}
}

void ABSHUD::Pick(const ABSPlayerController* Pc)
{
	static const int32 L[] = { BSGuns::AK, BSGuns::G3, BSGuns::M4, BSGuns::G36, BSGuns::AWP, BSGuns::R700, BSGuns::Karambit, BSGuns::M9, BSGuns::Butterfly, BSGuns::Flip, BSGuns::Stiletto, BSGuns::Bowie };
	static const TCHAR* K[] = { TEXT("1"), TEXT("2"), TEXT("3"), TEXT("4"), TEXT("5"), TEXT("6"), TEXT("7"), TEXT("8"), TEXT("9"), TEXT("0"), TEXT("-"), TEXT("=") };
	const float X = 60.f * U, Y = Canvas->ClipY * 0.5f - 250.f * U;
	Plate(X - 20.f * U, Y - 14.f * U, 330.f * U, 526.f * U, 0.72f);
	for (int32 I = 0; I < 12; ++I)
	{
		const bool bOn = L[I] == Pc->Rifle || L[I] == Pc->Knife;
		const float Ly = Y + (I * 40.f + (I > 5 ? 18.f : 0.f)) * U;
		if (bOn)
		{
			DrawRect(FLinearColor(Sand.R, Sand.G, Sand.B, 0.16f), X - 20.f * U, Ly - 2.f * U, 330.f * U, 38.f * U);
		}
		Say(K[I], X, Ly + 2.f * U, Dim, 24.f);
		Say(BSGuns::List[L[I]].Name, X + 40.f * U, Ly + 2.f * U, bOn ? Sand : Ink, 24.f);
	}
}

void ABSHUD::Scores()
{
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	const float Wb = 820.f * U, X = (Canvas->ClipX - Wb) * 0.5f;
	const bool bOne = Gs->Mode == EBSMode::Free;
	float Y = 270.f * U;
	if (const UBSOnline* On = UBSOnline::Get(this))
	{
		if (!On->Code.IsEmpty())
		{
			Say(FString(TEXT("Code  ")) + On->Code, X + Wb, 224.f * U, Sand, 30.f, 2);
		}
	}
	for (int32 Team = bOne ? 1 : 0; Team < 2; ++Team)
	{
		if (Gs->Mode == EBSMode::Kill && Team == 0)
		{
			continue;
		}
		TArray<const ABSPlayerState*> L;
		for (const APlayerState* P : Gs->PlayerArray)
		{
			const ABSPlayerState* S = Cast<ABSPlayerState>(P);
			if (S && (bOne || S->Team == Team))
			{
				L.Add(S);
			}
		}
		L.Sort([](const ABSPlayerState& A, const ABSPlayerState& B) { return A.Kills != B.Kills ? A.Kills > B.Kills : A.Deaths < B.Deaths; });
		const float H = (L.Num() * 36.f + 54.f) * U;
		Plate(X, Y, Wb, H, 0.82f);
		DrawRect(bOne ? Ink : Side(Team), X, Y, Wb, 3.f * U);
		Say(bOne ? TEXT("Deathmatch") : Team ? TEXT("Counter-Terrorists") : TEXT("Terrorists"), X + 22.f * U, Y + 12.f * U, bOne ? Ink : Side(Team), 24.f);
		Say(TEXT("Kills"), X + Wb - 200.f * U, Y + 16.f * U, Dim, 18.f, 2, false);
		Say(TEXT("Deaths"), X + Wb - 110.f * U, Y + 16.f * U, Dim, 18.f, 2, false);
		Say(TEXT("Ping"), X + Wb - 24.f * U, Y + 16.f * U, Dim, 18.f, 2, false);
		Y += 50.f * U;
		for (const ABSPlayerState* S : L)
		{
			const bool bMe = S == GetOwningPlayerController()->PlayerState;
			const FLinearColor C = A_(bMe ? FLinearColor(1.f, 0.82f, 0.45f) : Ink, S->bAlive || Gs->Mode != EBSMode::Bomb ? 1.f : 0.45f);
			if (bMe)
			{
				DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.05f), X, Y - 3.f * U, Wb, 36.f * U);
			}
			Say(S->GetPlayerName(), X + 22.f * U, Y, C, 24.f);
			Say(FString::FromInt(S->Kills), X + Wb - 200.f * U, Y, C, 24.f, 2);
			Say(FString::FromInt(S->Deaths), X + Wb - 110.f * U, Y, C, 24.f, 2);
			Say(S->IsABot() ? TEXT("Bot") : FString::FromInt(FMath::RoundToInt(S->GetPingInMilliseconds())), X + Wb - 24.f * U, Y + 3.f * U, A_(Dim, C.A), 19.f, 2, false);
			Y += 36.f * U;
		}
		Y += 26.f * U;
	}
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
