#pragma once

#include "CoreMinimal.h"

/** The crosshair a player has built. The share code is the same as in the browser game. */
struct FBSCross
{
	int32 Style = 0; // classic, dot, circle
	int32 Len = 8, Thick = 2, Gap = 4, Edge = 1, Alpha = 100;
	bool bEdge = true, bDot = false, bT = false, bOpens = false;
	FColor Colour = FColor(124, 255, 107);

	FString Code() const
	{
		return FString::Printf(TEXT("BS1-%d.%d.%d.%d.%d.%d.%02x%02x%02x.%d.%d.%d.%d"), Style, Len, Thick, Gap, bEdge ? 1 : 0, Edge, Colour.R, Colour.G, Colour.B, Alpha, bDot ? 1 : 0, bT ? 1 : 0, bOpens ? 1 : 0);
	}

	bool Read(const FString& Text)
	{
		FString S = Text.TrimStartAndEnd();
		TArray<FString> P;
		if (!S.RemoveFromStart(TEXT("BS1-")) || S.ParseIntoArray(P, TEXT(".")) != 11 || P[6].Len() != 6)
		{
			return false;
		}
		auto N = [&P](int32 I, int32 Lo, int32 Hi) { return FMath::Clamp(FCString::Atoi(*P[I]), Lo, Hi); };
		Style = N(0, 0, 2);
		Len = N(1, 0, 20);
		Thick = N(2, 1, 6);
		Gap = N(3, 0, 12);
		bEdge = N(4, 0, 1) == 1;
		Edge = N(5, 1, 3);
		Colour = FColor::FromHex(P[6]);
		Alpha = N(7, 10, 100);
		bDot = N(8, 0, 1) == 1;
		bT = N(9, 0, 1) == 1;
		bOpens = N(10, 0, 1) == 1;
		return true;
	}

	/** Calls Box(x, y, w, h, colour) around the middle. K is the size of one of its pixels, Open how far the aim has spread. */
	template <typename F> void Draw(float K, float Open, F&& Box) const
	{
		TArray<FVector4f, TInlineAllocator<64>> L;
		const float Th = FMath::Max(1.f, Thick * K), O = bEdge ? FMath::Max(1.f, Edge * K) : 0.f, G = (Gap + (bOpens ? Open : 0.f)) * K, Ln = Len * K;
		if (Style == 0 && Ln > 0.f)
		{
			if (!bT) { L.Emplace(-Th * 0.5f, -G - Ln, Th, Ln); }
			L.Emplace(-Th * 0.5f, G, Th, Ln);
			L.Emplace(-G - Ln, -Th * 0.5f, Ln, Th);
			L.Emplace(G, -Th * 0.5f, Ln, Th);
		}
		if (Style == 2)
		{
			const float R = FMath::Max(3.f * K, G + Ln * 0.5f);
			const int32 N = 40;
			for (int32 I = 0; I < N; ++I)
			{
				const float A = 2.f * UE_PI * I / N;
				L.Emplace(FMath::Cos(A) * R - Th * 0.5f, FMath::Sin(A) * R - Th * 0.5f, Th, Th);
			}
		}
		if (bDot || Style == 1)
		{
			const float D = Style == 1 ? FMath::Max(Th, 2.f * K) * 1.5f : Th;
			L.Emplace(-D * 0.5f, -D * 0.5f, D, D);
		}
		FLinearColor C(Colour);
		C.A = Alpha / 100.f;
		if (O > 0.f)
		{
			for (const FVector4f& B : L) { Box(B.X - O, B.Y - O, B.Z + O * 2.f, B.W + O * 2.f, FLinearColor(0.f, 0.f, 0.f, C.A)); }
		}
		for (const FVector4f& B : L) { Box(B.X, B.Y, B.Z, B.W, C); }
	}
};
