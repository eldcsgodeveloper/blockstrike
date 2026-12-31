#include "BSSense.h"
#include "BSWorld.h"

static const int32 DX[] = { 1, -1, 0, 0, 1, 1, -1, -1 }, DY[] = { 0, 0, 1, -1, 1, -1, 1, -1 };

TSharedPtr<FBSSense> FBSSense::Of(const FBSMap& M)
{
	static TMap<FString, TSharedPtr<FBSSense>> Kept;
	if (const TSharedPtr<FBSSense>* K = Kept.Find(M.Id)) { return *K; }
	const double T0 = FPlatformTime::Seconds();
	const TSharedPtr<FBSSense> S = MakeShared<FBSSense>();
	S->W = M.W;
	S->H = M.H;
	// what stands higher than a man's eyes, in squares of half a metre
	constexpr int32 Q = 4;
	const int32 Fw = M.W * Q, Fh = M.H * Q;
	// how high it is there, in cm: a man on a raised floor looks over what is lower than his line of sight
	TArray<float> Wall;
	Wall.Init(0.f, Fw * Fh);
	for (int32 Y = 0; Y < Fh; ++Y) { for (int32 X = 0; X < Fw; ++X) { Wall[Y * Fw + X] = M.At(X / Q, Y / Q) == TEXT('#') ? 2000.f : 0.f; } }
	for (const FBox& B : M.Boxes)
	{
		if (B.Max.Z < 150.f || B.Min.Z > 140.f) { continue; }
		const int32 X0 = FMath::Clamp(FMath::FloorToInt32(B.Min.X / 50.f + 0.4f), 0, Fw - 1), X1 = FMath::Clamp(FMath::CeilToInt32(B.Max.X / 50.f - 0.4f), X0 + 1, Fw), Y0 = FMath::Clamp(FMath::FloorToInt32(B.Min.Y / 50.f + 0.4f), 0, Fh - 1), Y1 = FMath::Clamp(FMath::CeilToInt32(B.Max.Y / 50.f - 0.4f), Y0 + 1, Fh);
		for (int32 Y = Y0; Y < Y1; ++Y) { for (int32 X = X0; X < X1; ++X) { float& Wh = Wall[Y * Fw + X]; Wh = FMath::Max(Wh, float(B.Max.Z)); } }
	}
	S->Idx.Init(-1, M.W * M.H);
	const TArray<bool>& Open = M.OpenNew.Num() ? M.OpenNew : M.Open;
	for (int32 K = 0; K < Open.Num(); ++K) { if (Open[K]) { S->Idx[K] = S->N++; S->Cells.Add(K); } }
	S->Bits.Init(0u, (S->N * S->N + 31) / 32);
	auto Mark = [&S](int32 A, int32 B) { const int32 I = A * S->N + B; S->Bits[I >> 5] |= 1u << (I & 31); };
	for (int32 A = 0; A < S->N; ++A)
	{
		Mark(A, A);
		const float Ax = (S->Cells[A] % M.W) * Q + Q * 0.5f, Ay = (S->Cells[A] / M.W) * Q + Q * 0.5f;
		for (int32 B = A + 1; B < S->N; ++B)
		{
			const float Bx = (S->Cells[B] % M.W) * Q + Q * 0.5f, By = (S->Cells[B] / M.W) * Q + Q * 0.5f, L = FMath::Sqrt((Bx - Ax) * (Bx - Ax) + (By - Ay) * (By - Ay));
			const int32 Steps = FMath::CeilToInt32(L * 1.4f);
			bool bClear = true;
			for (int32 I = 1; I < Steps && bClear; ++I)
			{
				const float T = float(I) / Steps;
				bClear = Wall[int32(Ay + (By - Ay) * T) * Fw + int32(Ax + (Bx - Ax) * T)] < FMath::Lerp(M.Lift(S->Cells[A]), M.Lift(S->Cells[B]), T) + 149.f;
			}
			if (bClear) { Mark(A, B); Mark(B, A); }
		}
	}
	UE_LOG(LogTemp, Display, TEXT("Block Strike: sight on %s worked out in %.2f s, %d squares"), *M.Id, FPlatformTime::Seconds() - T0, S->N);
	Kept.Add(M.Id, S);
	return S;
}

bool FBSSense::Sees(int32 A, int32 B) const
{
	if (!Idx.IsValidIndex(A) || !Idx.IsValidIndex(B) || Idx[A] < 0 || Idx[B] < 0) { return false; }
	const int32 I = Idx[A] * N + Idx[B];
	return (Bits[I >> 5] >> (I & 31)) & 1u;
}

bool FBSSense::Path(const FBSMap& M, int32 From, int32 To, TFunctionRef<float(int32)> Extra, TArray<FVector>& Out) const
{
	Out.Reset();
	if (!Idx.IsValidIndex(From) || !Idx.IsValidIndex(To) || Idx[To] < 0) { return false; }
	TArray<float> Cost;
	TArray<int32> Prev;
	Cost.Init(1.e9f, W * H);
	Prev.Init(-1, W * H);
	struct FNode { float F; int32 K; bool operator<(const FNode& O) const { return F < O.F; } };
	TArray<FNode> Heap;
	auto Left = [&](int32 K) { return FMath::Max(FMath::Abs(K % W - To % W), FMath::Abs(K / W - To / W)) * 1.f; };
	Cost[From] = 0.f;
	Heap.HeapPush({ Left(From), From });
	while (Heap.Num())
	{
		FNode Q;
		Heap.HeapPop(Q, EAllowShrinking::No);
		if (Q.K == To) { break; }
		if (Q.F > Cost[Q.K] + Left(Q.K) + 0.01f) { continue; }
		const int32 X = Q.K % W, Y = Q.K / W;
		for (int32 D = 0; D < 8; ++D)
		{
			const int32 Nx = X + DX[D], Ny = Y + DY[D];
			if (Nx < 0 || Ny < 0 || Nx >= W || Ny >= H) { continue; }
			const int32 K = Ny * W + Nx;
			if (!M.Open[K] || !M.Step(Q.K, K) || (D > 3 && !(M.Step(Q.K, Y * W + Nx) && M.Step(Q.K, Ny * W + X))) || (D > 3 && (!M.Open[Y * W + Nx] || !M.Open[Ny * W + X]))) { continue; }
			const float C = Cost[Q.K] + (D > 3 ? 1.41f : 1.f) + Extra(K);
			if (C < Cost[K]) { Cost[K] = C; Prev[K] = Q.K; Heap.HeapPush({ C + Left(K), K }); }
		}
	}
	if (Prev[To] < 0) { return false; }
	for (int32 K = To; K != From; K = Prev[K]) { Out.Insert(M.Mid(K), 0); }
	return Out.Num() > 0;
}

void FBSSense::Around(const FBSMap& M, int32 From, int32 Steps, TArray<TPair<int32, int32>>& Out) const
{
	if (!Idx.IsValidIndex(From)) { return; }
	TSet<int32> Been;
	Been.Add(From);
	Out.Emplace(From, 0);
	for (int32 I = 0; I < Out.Num(); ++I)
	{
		const int32 K = Out[I].Key, S = Out[I].Value, X = K % W, Y = K / W;
		if (S >= Steps) { continue; }
		for (int32 D = 0; D < 8; ++D)
		{
			const int32 Nx = X + DX[D], Ny = Y + DY[D], Q = Ny * W + Nx;
			if (Nx < 0 || Ny < 0 || Nx >= W || Ny >= H || !M.Open[Q] || !M.Step(K, Q) || Been.Contains(Q) || (D > 3 && (!M.Open[Y * W + Nx] || !M.Open[Ny * W + X]))) { continue; }
			Been.Add(Q);
			Out.Emplace(Q, S + 1);
		}
	}
}

int32 FBSSense::Hide(const FBSMap& M, int32 From, int32 Threat, int32 Steps) const
{
	TArray<TPair<int32, int32>> L;
	Around(M, From, Steps, L);
	const FVector P = M.Mid(From), T = M.Mid(Threat);
	int32 Best = -1;
	float Low = 1.e9f;
	for (const TPair<int32, int32>& Q : L)
	{
		if (Q.Key == From || Sees(Threat, Q.Key)) { continue; }
		// near, and not towards him
		const float S = Q.Value + FMath::Max(0.f, float((M.Mid(Q.Key) - P).GetSafeNormal2D() | (T - P).GetSafeNormal2D())) * 2.5f;
		if (S < Low) { Low = S; Best = Q.Key; }
	}
	return Best;
}

int32 FBSSense::Flank(const FBSMap& M, int32 From, int32 Mate, int32 Foe, int32 Steps) const
{
	TArray<TPair<int32, int32>> L;
	Around(M, From, Steps, L);
	const FVector F = M.Mid(Foe), A = (M.Mid(Mate) - F).GetSafeNormal2D(), Pm = M.Mid(Mate);
	int32 Best = -1;
	float Top = -1.e9f;
	for (const TPair<int32, int32>& Q : L)
	{
		const FVector P = M.Mid(Q.Key);
		const float D = FVector::Dist2D(P, F);
		if (!Sees(Q.Key, Foe) || D < 500.f || FVector::Dist2D(P, Pm) < 250.f) { continue; }
		// two men on one line are one target: the wider apart they stand for him, the better, up to a right angle
		const float Wide = FMath::Min(90.f, FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(float((P - F).GetSafeNormal2D() | A), -1.f, 1.f))));
		const float S = Wide * 0.045f - Q.Value * 0.55f;
		if (S > Top) { Top = S; Best = Q.Key; }
	}
	return Best;
}

bool FBSSense::Angle(const FBSMap& M, int32 From, int32 Ahead, const FVector& Dir, const TMap<int32, float>& Heat, FVector& Out) const
{
	if (!Idx.IsValidIndex(From) || !Idx.IsValidIndex(Ahead) || Idx[Ahead] < 0 || Idx[From] < 0) { return false; }
	const FVector P = M.Mid(From);
	float Top = 0.f;
	int32 Best = -1;
	for (int32 I = 0; I < N; ++I)
	{
		const int32 K = Cells[I];
		if (!Sees(Ahead, K) || Sees(From, K)) { continue; }
		const FVector To = M.Mid(K) - P;
		const float D = To.Size2D(), Side = To.GetSafeNormal2D() | Dir;
		if (D < 350.f || D > 3000.f || Side < -0.25f) { continue; }
		const float* Bad = Heat.Find(K);
		const float S = (0.25f + (Bad ? *Bad : 0.f)) * (0.75f + 0.25f * Side) / (1.f + D / 1100.f);
		if (S > Top) { Top = S; Best = K; }
	}
	if (Best < 0) { return false; }
	Out = M.Mid(Best);
	return true;
}
