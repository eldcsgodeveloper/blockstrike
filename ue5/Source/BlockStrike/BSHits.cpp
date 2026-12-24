#include "BSHits.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	struct FPiece
	{
		FName Bone;
		int32 Part = 1;
		FVector3f Mid = FVector3f::ZeroVector;
		float R = 0.f;
		TArray<FVector3f> V;
	};

	const TArray<FPiece>& Shape(bool bCT)
	{
		static TArray<FPiece> All[2];
		static bool bDone[2] = { false, false };
		TArray<FPiece>& L = All[bCT ? 1 : 0];
		if (!bDone[bCT ? 1 : 0])
		{
			bDone[bCT ? 1 : 0] = true;
			TArray<uint8> Raw;
			if (FFileHelper::LoadFileToArray(Raw, *(FPaths::ProjectContentDir() / (bCT ? TEXT("Data/hits_CT.bin") : TEXT("Data/hits_T.bin")))) && Raw.Num() > 8 && FMemory::Memcmp(Raw.GetData(), "BSH1", 4) == 0)
			{
				int64 At = 4;
				uint32 N = 0;
				auto Take = [&](void* To, int64 Bytes) { if (At + Bytes > Raw.Num()) { return false; } FMemory::Memcpy(To, Raw.GetData() + At, Bytes); At += Bytes; return true; };
				Take(&N, 4);
				for (uint32 I = 0; I < N && N < 200; ++I)
				{
					uint8 Len = 0, Part = 0;
					char Name[256] = {};
					uint32 Tris = 0;
					FPiece P;
					if (!Take(&Len, 1) || !Take(Name, Len) || !Take(&Part, 1) || !Take(&Tris, 4) || Tris > 100000)
					{
						break;
					}
					P.Bone = FName(ANSI_TO_TCHAR(Name));
					P.Part = Part;
					P.V.SetNumUninitialized(Tris * 3);
					if (!Take(P.V.GetData(), int64(Tris) * 36))
					{
						break;
					}
					const FBox3f B(P.V.GetData(), P.V.Num());
					P.Mid = B.GetCenter();
					for (const FVector3f& Q : P.V) { P.R = FMath::Max(P.R, FVector3f::Distance(Q, P.Mid)); }
					L.Add(MoveTemp(P));
				}
			}
			UE_LOG(LogTemp, Display, TEXT("Block Strike: hit shape %s has %d pieces"), bCT ? TEXT("CT") : TEXT("T"), L.Num());
		}
		return L;
	}

	// The browser game's capsules, a little slimmer. They only fill the gaps that open at a bent knee or elbow.
	struct FCap { const TCHAR* A; const TCHAR* B; float R; int32 Part; float Start, End; };
	const FCap Caps[] = {
		{ TEXT("Head"), TEXT("HeadTop_End"), 9.f, 2, 0.f, -7.f }, { TEXT("Neck"), TEXT("Head"), 6.f, 1, 0.f, -5.f }, { TEXT("Spine1"), TEXT("Spine2"), 14.f, 1, 0.f, 3.f }, { TEXT("Hips"), TEXT("Spine1"), 13.f, 1, 0.f, 0.f },
		{ TEXT("LeftUpLeg"), TEXT("RightUpLeg"), 9.f, 1, 0.f, 0.f }, { TEXT("LeftArm"), TEXT("RightArm"), 8.5f, 1, 0.f, 0.f }, { TEXT("LeftArm"), TEXT("LeftForeArm"), 5.f, 1, 0.f, 0.f }, { TEXT("LeftForeArm"), TEXT("LeftHand"), 4.f, 1, 0.f, 4.f },
		{ TEXT("RightArm"), TEXT("RightForeArm"), 5.f, 1, 0.f, 0.f }, { TEXT("RightForeArm"), TEXT("RightHand"), 4.f, 1, 0.f, 4.f }, { TEXT("LeftUpLeg"), TEXT("LeftLeg"), 7.5f, 3, 0.f, 0.f }, { TEXT("LeftLeg"), TEXT("LeftFoot"), 5.5f, 3, 0.f, 0.f },
		{ TEXT("RightUpLeg"), TEXT("RightLeg"), 7.5f, 3, 0.f, 0.f }, { TEXT("RightLeg"), TEXT("RightFoot"), 5.5f, 3, 0.f, 0.f } };

	/** Where a ray meets a capsule, or below 0. */
	float Enter(const FVector& O, const FVector& D, const FVector& A, const FVector& B, float R)
	{
		const FVector Ba = B - A, Oa = O - A;
		const double Bb = Ba | Ba, Bd = Ba | D, Bo = Ba | Oa, Od = D | Oa, Oo = Oa | Oa, Aa = Bb - Bd * Bd;
		double Y = Bd > 0.0 ? 0.0 : Bb;
		if (Aa > 1e-6)
		{
			const double Q = Bb * Od - Bo * Bd, C = Bb * Oo - Bo * Bo - R * R * Bb, H = Q * Q - Aa * C;
			if (H < 0.0) { return -1.f; }
			const double T = (-Q - FMath::Sqrt(H)) / Aa;
			Y = Bo + T * Bd;
			if (Y > 0.0 && Y < Bb) { return float(T); }
		}
		const FVector Oc = Y <= 0.0 ? Oa : O - B;
		const double M = Oc | D, K = M * M - ((Oc | Oc) - R * R);
		return K < 0.0 ? -1.f : float(-M - FMath::Sqrt(K));
	}
}

void BSHits::Warm()
{
	Shape(true);
	Shape(false);
}

int32 BSHits::Ray(const USkeletalMeshComponent* M, bool bCT, const FVector& O, const FVector& D, float Max, float& T, FName* Bone)
{
	if (!M || !M->GetSkeletalMeshAsset())
	{
		return 0;
	}
	const FVector Mid = M->Bounds.Origin;
	const double Along = FMath::Clamp((Mid - O) | D, 0.0, double(Max));
	if (FVector::DistSquared(O + D * Along, Mid) > FMath::Square(M->Bounds.SphereRadius + 60.0))
	{
		return 0; // nowhere near him
	}
	int32 Part = 0;
	float Best = Max;
	for (const FPiece& P : Shape(bCT))
	{
		const int32 I = M->GetBoneIndex(P.Bone);
		if (I == INDEX_NONE)
		{
			continue;
		}
		const FTransform W = M->GetBoneTransform(I);
		// the ray in the bone's own space; a step along it stays a centimetre of the world
		const FVector3f Lo(W.InverseTransformPosition(O)), Ld(W.InverseTransformVector(D));
		const float Dd = Ld | Ld, Tm = ((P.Mid - Lo) | Ld) / FMath::Max(Dd, 1e-12f);
		if (FVector3f::DistSquared(Lo + Ld * Tm, P.Mid) > P.R * P.R)
		{
			continue;
		}
		for (int32 K = 0; K + 2 < P.V.Num(); K += 3)
		{
			const FVector3f E1 = P.V[K + 1] - P.V[K], E2 = P.V[K + 2] - P.V[K], H = Ld ^ E2;
			const float Det = E1 | H;
			if (FMath::Abs(Det) < 1e-12f) { continue; }
			const float F = 1.f / Det;
			const FVector3f S = Lo - P.V[K];
			const float U = F * (S | H);
			if (U < 0.f || U > 1.f) { continue; }
			const FVector3f Q = S ^ E1;
			const float V = F * (Ld | Q);
			if (V < 0.f || U + V > 1.f) { continue; }
			const float At = F * (E2 | Q);
			if (At > 0.f && At < Best)
			{
				Best = At;
				Part = P.Part;
				if (Bone) { *Bone = P.Bone; }
			}
		}
	}
	if (!Part)
	{
		for (const FCap& C : Caps)
		{
			if (M->GetBoneIndex(C.A) == INDEX_NONE || M->GetBoneIndex(C.B) == INDEX_NONE)
			{
				continue;
			}
			const FVector A = M->GetSocketLocation(C.A), B = M->GetSocketLocation(C.B), Ax = (B - A).GetSafeNormal();
			const float At = Enter(O, D, A + Ax * C.Start, B + Ax * C.End, C.R);
			if (At > 0.f && At < Best)
			{
				Best = At;
				Part = C.Part;
				if (Bone) { *Bone = FName(C.A); }
			}
		}
	}
	if (Part) { T = Best; }
	return Part;
}

void BSHits::Draw(const USkeletalMeshComponent* M, bool bCT, float For)
{
#if ENABLE_DRAW_DEBUG
	for (const FPiece& P : Shape(bCT))
	{
		const int32 I = M->GetBoneIndex(P.Bone);
		if (I == INDEX_NONE) { UE_LOG(LogTemp, Error, TEXT("Block Strike: no bone %s"), *P.Bone.ToString()); continue; }
		const FTransform W = M->GetBoneTransform(I);
		const FColor C = P.Part == 2 ? FColor(255, 60, 40) : P.Part == 3 ? FColor(60, 160, 255) : FColor(90, 255, 90);
		for (int32 K = 0; K + 2 < P.V.Num(); K += 3)
		{
			const FVector A = W.TransformPosition(FVector(P.V[K])), B = W.TransformPosition(FVector(P.V[K + 1])), Q = W.TransformPosition(FVector(P.V[K + 2]));
			DrawDebugLine(M->GetWorld(), A, B, C, false, For, 0, 0.f);
			DrawDebugLine(M->GetWorld(), B, Q, C, false, For, 0, 0.f);
		}
	}
#endif
}
