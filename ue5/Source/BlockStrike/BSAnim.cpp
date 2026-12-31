#include "BSAnim.h"
#include "BSAssets.h"
#include "BSGuns.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace
{
#include "BSHolds.inc"
#include "BSKnives.inc"

#include "BSMoves.inc"

	/** The run or walk with this weapon (r rifle, p pistol, k knife), pace (j run, w walk, c low) and way (0 ahead, then an eighth to the right each). */
	int32 GaitOf(TCHAR Kind, TCHAR Pace, int32 Way)
	{
		static TMap<uint32, int32> L;
		if (!L.Num())
		{
			for (int32 I = 0; I < int32(UE_ARRAY_COUNT(Gaits)); ++I)
			{
				L.Add(uint32(Gaits[I].Name[0]) << 16 | uint32(Gaits[I].Name[1]) << 8 | uint32(Gaits[I].Name[2]), I);
			}
		}
		const int32* I = L.Find(uint32(Kind) << 16 | uint32(Pace) << 8 | uint32(TEXT('0') + (Way & 7)));
		return I ? *I : 0;
	}
	float Wrap(float A) { return float(FRotator::NormalizeAxis(A)); }

	void Advance(FBSLayer& L, float Dt)
	{
		const float Len = L.Seq ? L.Seq->GetPlayLength() : 0.f;
		if (Len <= 0.f)
		{
			return;
		}
		L.Time += Dt * L.Rate;
		if (L.bLoop)
		{
			L.Time = FMath::Fmod(L.Time, Len);
			L.Time += L.Time < 0.f ? Len : 0.f;
		}
		else
		{
			L.Time = FMath::Clamp(L.Time, 0.f, Len);
		}
	}
}

FBSLayer* UBSAnim::Want(UBSAssets* As, bool bCT, const TCHAR* Name, float W, int32 Gait, bool bLoop)
{
	if (W < 0.004f)
	{
		return nullptr;
	}
	UAnimSequence* Seq = As->Clip(bCT, Name);
	if (!Seq)
	{
		return nullptr;
	}
	FBSLayer* L = Layers.FindByPredicate([Seq](const FBSLayer& X) { return X.Seq == Seq; });
	if (!L)
	{
		Held.Add(Seq);
		FBSLayer N;
		N.Seq = Seq; N.bLoop = bLoop; N.Gait = Gait; N.W = Layers.Num() ? 0.f : W;
		N.Time = bLoop && Gait < 0 ? FMath::FRandRange(0.f, Seq->GetPlayLength()) : 0.f;
		L = &Layers.Add_GetRef(N);
	}
	L->To += W;
	return L;
}

void UBSAnim::Drive(UBSAssets* As, const FBSMotion& M, float Dt)
{
	if (!As)
	{
		return;
	}
	Clock += Dt;
	const FVector Local = FRotator(0.f, M.Yaw, 0.f).UnrotateVector(M.Vel) / 100.f;
	const float Hs = float(Local.Size2D());
	const bool bRifle = BSGuns::List[M.Item].Slot == 1, bCrouch = M.bCrouch;
	if (bNew)
	{
		bNew = false;
		Feet = M.Yaw;
		Was = Local;
		bWasGround = M.bGround;
		Nudge = FMath::FRandRange(0.f, 9.f);
	}
	bGround = M.bGround;
	Speed = Hs;
	AirT = M.bGround ? 0.f : AirT + Dt;

	// weight: a landing and a sudden stop go through the knees
	if (M.bGround && !bWasGround)
	{
		DipV += FMath::Clamp(-FallV * 1.25f, 0.f, 11.f);
	}
	if (!M.bGround)
	{
		FallV = float(M.Vel.Z) / 100.f;
	}
	bWasGround = M.bGround;
	if (Top > 3.f && Hs < 1.6f && M.bGround)
	{
		DipV += 2.6f;
		Top = 0.f;
	}
	else if (Hs > Top || Hs < 0.4f)
	{
		Top = Hs;
	}
	const float Sub = FMath::Min(Dt, 0.05f) / 2.f;
	for (int32 I = 0; I < 2; ++I)
	{
		DipV += (-Dip * 190.f - DipV * 19.f) * Sub;
		Dip = FMath::Clamp(Dip + DipV * Sub, 0.f, 0.7f);
	}

	// which move: the recorded walks and runs in eight directions, mixed by where he goes and how fast, all in the same step
	Pace += (FVector2f(float(Local.X), float(Local.Y)) - Pace) * (1.f - FMath::Exp(-Dt * 16.f));
	const float Ps = float(Pace.Size()), Turned = FMath::RadiansToDegrees(FMath::Atan2(Pace.Y, Pace.X));
	const TCHAR Kind = bRifle ? TEXT('r') : BSGuns::List[M.Item].Slot == 2 ? TEXT('p') : TEXT('k'), Low = Kind == TEXT('k') ? TEXT('p') : Kind;
	bFast = Ps > 3.9f;
	for (FBSLayer& L : Layers) { L.To = 0.f; }
	float Quick = 13.f;

	// standing: the feet stay where they are until he has turned too far, then step round
	bStep = false;
	if (Hs > 0.4f || !M.bGround || M.bBusy)
	{
		Feet = M.Yaw;
		bTurning = false;
		Hips = FMath::FInterpTo(Hips, 0.f, Dt, 9.f);
	}
	else
	{
		float D = Wrap(Feet - M.Yaw);
		if (FMath::Abs(D) > 62.f)
		{
			Feet = M.Yaw + FMath::Sign(D) * 62.f;
			D = Wrap(Feet - M.Yaw);
		}
		bTurning |= FMath::Abs(D) > 38.f;
		if (bTurning)
		{
			bStep = FMath::Abs(D) > 4.f;
			Feet -= FMath::Sign(D) * FMath::Min(FMath::Abs(D), Dt * 210.f);
			bTurning = bStep;
		}
		D = Wrap(Feet - M.Yaw);
		Hips = FMath::FInterpTo(Hips, D, Dt, 30.f);
	}

	if (M.bBusy)
	{
		if (FBSLayer* L = Want(As, M.bCT, M.bPlant ? TEXT("plant") : TEXT("defuse"), 1.f, -1, false))
		{
			const float Len = L->Seq->GetPlayLength();
			L->Rate = 0.f;
			L->Time = M.bPlant ? FMath::Min(M.Busy, Len) : M.Busy < Len ? M.Busy : Len - 1.f + FMath::Fmod(M.Busy - Len, 1.f);
		}
		Quick = 8.5f;
	}
	else if (!M.bGround && (AirT > 0.07f || FMath::Abs(M.Vel.Z) > 150.f))
	{
		if (FBSLayer* L = Want(As, M.bCT, Low == TEXT('r') ? TEXT("rjump") : TEXT("pjump"), 1.f, -1, false))
		{
			// off an edge without a jump he starts in the middle of it
			if (L->W < 0.02f) { L->Time = M.Vel.Z > 60.f ? 0.03f : 0.5f; }
		}
		Quick = 15.f;
	}
	else
	{
		const float Go = FMath::Max(FMath::SmoothStep(0.25f, 1.5f, Ps), bStep ? 0.55f : 0.f);
		const TCHAR* Still = bCrouch ? (Low == TEXT('r') ? TEXT("rcidle") : TEXT("pcidle")) : Kind == TEXT('r') ? TEXT("ridle") : Kind == TEXT('p') ? TEXT("pidle") : TEXT("kidle");
		Want(As, M.bCT, Still, 1.f - Go, -1);
		if (Go > 0.f)
		{
			// turning on the spot he shuffles sideways, the way he turns
			const float Way8 = Ps > 0.4f ? FMath::Frac(Turned / 360.f + 1.f) * 8.f : Wrap(Feet - M.Yaw) > 0.f ? 6.f : 2.f;
			const int32 A = FMath::FloorToInt32(Way8);
			const float F = FMath::SmoothStep(0.f, 1.f, Way8 - A), Run = bCrouch ? 0.f : FMath::SmoothStep(3.5f, 4.7f, Ps);
			auto Two = [&](TCHAR K, TCHAR P, float W)
			{
				for (int32 I = 0; I < 2; ++I)
				{
					const int32 G = GaitOf(K, P, A + I);
					Want(As, M.bCT, Gaits[G].Name, W * (I ? F : 1.f - F), G);
				}
			};
			if (bCrouch) { Two(Low, TEXT('c'), Go); }
			else { Two(Kind, TEXT('w'), Go * (1.f - Run)); Two(Kind, TEXT('j'), Go * Run); }
		}
		Quick = bCrouch ? 11.f : 15.f;
	}
	{
		const float K = 1.f - FMath::Exp(-Dt * Quick);
		float All = 0.f, Beat = 0.f, Legs = 0.f;
		for (int32 I = Layers.Num() - 1; I >= 0; --I)
		{
			FBSLayer& L = Layers[I];
			L.W += (L.To - L.W) * K;
			if (L.To <= 0.f && L.W < 0.012f) { Layers.RemoveAt(I); continue; }
			All += L.W;
			if (L.Gait >= 0)
			{
				const FBSGait& G = Gaits[L.Gait];
				Legs += L.W;
				Beat += L.W * G.Strides / FMath::Max(0.1f, L.Seq->GetPlayLength()) * FMath::Clamp((bStep ? 1.7f : Ps) / G.Speed, 0.42f, 1.4f);
			}
		}
		Stride += Legs > 0.001f ? Beat / Legs * Dt : 0.f;
		for (FBSLayer& L : Layers)
		{
			L.W /= FMath::Max(0.001f, All);
			if (L.Gait >= 0)
			{
				const FBSGait& G = Gaits[L.Gait];
				L.Rate = 0.f;
				L.Time = FMath::Frac(Stride / G.Strides + G.Lead) * L.Seq->GetPlayLength();
			}
		}
	}
	if (UAnimSequence* Kn = As->Clip(M.bCT, Low == TEXT('r') ? TEXT("rc0") : TEXT("pc0")))
	{
		Held.Add(Kn);
		Kneel.Seq = Kn; Kneel.Time = 0.f; Kneel.Rate = 0.f;
		Kneel.W = bCrouch || !M.bGround ? 0.f : Dip;
	}

	// lean toward the push that starts, turns or stops him
	const FVector2f Push = Dt > 0.0001f ? FVector2f(FMath::Clamp(float(Local.X - Was.X) / Dt, -45.f, 45.f), FMath::Clamp(float(Local.Y - Was.Y) / Dt, -45.f, 45.f)) : FVector2f::ZeroVector;
	Was = Local;
	const float KG = FMath::Min(1.f, Dt * 11.f), KT = FMath::Min(1.f, Dt * 12.f);
	Gain += (Push - Gain) * KG;
	FVector2f Want = M.bGround ? Gain * 0.0062f : FVector2f::ZeroVector;
	Want = Want.GetClampedToMaxSize(0.2f);
	Tilt += (Want - Tilt) * KT;

	// the back bends so the gun points along the aim: every recorded gun points straight ahead
	const float Look = M.bBusy ? 0.f : FMath::Clamp(M.Pitch, -66.f, 66.f);
	const float To = Look - (M.Reload >= 0.f ? 7.f * FMath::Sin(M.Reload * PI) : 0.f);
	Aim += (To - Aim) * FMath::Min(1.f, Dt * 14.f);

	if (Item != M.Item)
	{
		Item = M.Item;
		RaiseT = 0.f;
		HandK = 0.f;
	}
	RaiseT = FMath::Min(1.f, RaiseT + Dt / 0.45f);
	const bool bGun = BSGuns::List[M.Item].Slot < 3 && !M.bBusy;
	HandK = FMath::Clamp(HandK + (bGun && RaiseT > 0.3f ? Dt : -Dt) * 7.f, 0.f, 1.f);
	Reload = M.Reload;
	Wall = FMath::FInterpTo(Wall, M.Wall, Dt, 12.f);
	Daze = M.Daze;
	Jolt = FMath::Max(0.f, Jolt - Dt / 0.34f);
	Recoil = FMath::Max(0.f, Recoil - Dt * 9.f);
	SwingT += Dt;
	Ground(Dt);
}

/** How high the ground is under each foot, so nobody stands in the air on stairs or a kerb. Only for men close by who stand still. */
void UBSAnim::Ground(float Dt)
{
	const USkeletalMeshComponent* C = GetSkelMeshComponent();
	const UWorld* W = GetWorld();
	const APlayerController* Pc = W ? W->GetFirstPlayerController() : nullptr;
	const FVector Base = C->GetComponentLocation();
	const bool bLook = bGround && Speed < 0.6f && Pc && Pc->PlayerCameraManager && FVector::DistSquared(Pc->PlayerCameraManager->GetCameraLocation(), Base) < FMath::Square(2500.0);
	static const FName Foot[2] = { TEXT("LeftFoot"), TEXT("RightFoot") };
	for (int32 I = 0; I < 2; ++I)
	{
		float To = 0.f;
		if (bLook)
		{
			const FVector P = C->GetSocketLocation(Foot[I]);
			FHitResult H;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(BSFoot), false, C->GetOwner());
			if (W->LineTraceSingleByObjectType(H, FVector(P.X, P.Y, Base.Z + 45.0), FVector(P.X, P.Y, Base.Z - 32.0), FCollisionObjectQueryParams(ECC_WorldStatic), Q) && H.ImpactNormal.Z > 0.6)
			{
				To = FMath::Clamp(float(H.ImpactPoint.Z - Base.Z), -26.f, 26.f);
			}
		}
		Floor[I] = FMath::FInterpTo(Floor[I], To, Dt, 14.f);
	}
}

void UBSAnim::Fall(UAnimSequence* Seq, float From)
{
	if (!Seq)
	{
		return;
	}
	bLimp = true;
	Held.Add(Seq);
	FBSLayer L;
	L.Seq = Seq; L.bLoop = false; L.Time = From;
	// it takes over from whatever he was doing
	for (FBSLayer& X : Layers)
	{
		X.Rate = 0.f;
	}
	L.W = Layers.Num() ? 0.f : 1.f;
	Layers.Add(L);
	Over.W = 0.f; Kneel.W = 0.f; Hurt.W = 0.f; HandK = 0.f; Jolt = 0.f;
}

void UBSAnim::Toss(UAnimSequence* Seq)
{
	if (Seq)
	{
		Held.Add(Seq);
		Over.Seq = Seq; Over.Time = 0.5f; Over.Rate = 1.15f; Over.bLoop = false; Over.W = 0.01f;
	}
}

void UBSAnim::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	for (FBSLayer& L : Layers)
	{
		Advance(L, DeltaSeconds);
	}
	Advance(Kneel, DeltaSeconds);
	Advance(Over, DeltaSeconds);
	Advance(Hurt, DeltaSeconds);
	Advance(Ache, DeltaSeconds);
	Ache.W = FMath::Max(0.f, Ache.W - DeltaSeconds * 9.f);
	// a hit throws him over a few hundredths of a second, not from one picture to the next
	if (bJolt) { Jolt = FMath::Min(1.f, Jolt + DeltaSeconds * 32.f); bJolt = Jolt < 1.f; }
	JoltDir += (JoltTo - JoltDir) * FMath::Min(1.f, DeltaSeconds * 34.f);
	if (Hurt.Seq && Hurt.Time >= Hurt.Seq->GetPlayLength() - 0.16f) { Hurt.W = FMath::Max(0.f, Hurt.W - DeltaSeconds * 8.f); }
	if (Over.W > 0.f)
	{
		Over.W = Over.Time > 1.15f ? FMath::Max(0.f, Over.W - DeltaSeconds * 3.5f) : FMath::Min(1.f, Over.W + DeltaSeconds * 14.f);
	}
	if (bLimp)
	{
		Aim = FMath::FInterpTo(Aim, 0.f, DeltaSeconds, 8.f);
		Hips = FMath::FInterpTo(Hips, 0.f, DeltaSeconds, 8.f);
		Tilt *= FMath::Max(0.f, 1.f - DeltaSeconds * 8.f);
		if (Layers.Num() > 1)
		{
			FBSLayer& L = Layers.Last();
			const float W1 = FMath::Min(1.f, L.W + DeltaSeconds / 0.12f), Sc = L.W < 0.999f ? (1.f - W1) / (1.f - L.W) : 0.f;
			L.W = W1;
			for (int32 I = 0; I + 1 < Layers.Num(); ++I) { Layers[I].W *= Sc; }
			if (W1 >= 1.f) { Layers.RemoveAt(0, Layers.Num() - 1); }
		}
	}
}

void UBSAnim::Flinch(UBSAssets* As, bool bCT, bool bHead, const FVector& Dir)
{
	bJolt = true;
	bJoltHead = bHead;
	JoltTo = FVector2f(float(Dir.X), float(Dir.Y)).GetSafeNormal();
	if (Jolt < 0.05f) { JoltDir = JoltTo; }
	if (Hurt.Seq && Hurt.W > 0.f) { Ache = Hurt; }
	// and the recorded wince on top of whatever he is doing
	static const TCHAR* Front[] = { TEXT("hit1"), TEXT("hit2"), TEXT("hit3"), TEXT("hit4") };
	if (UAnimSequence* Seq = As ? As->Clip(bCT, Dir.X > 0.35f ? TEXT("hitB") : bHead ? TEXT("hitH") : Front[FMath::RandRange(0, 3)]) : nullptr)
	{
		Held.Add(Seq);
		Hurt.Seq = Seq; Hurt.Time = 0.f; Hurt.Rate = 1.25f; Hurt.bLoop = false; Hurt.W = 0.85f;
	}
}

void FBSAnimProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
	const UBSAnim* I = Cast<UBSAnim>(InAnimInstance);
	if (!I)
	{
		return;
	}
	Layers = I->Layers; Over = I->Over; Kneel = I->Kneel; Hurt = I->Hurt; Ache = I->Ache;
	ToWorld = I->GetSkelMeshComponent()->GetComponentTransform();
	Dt = FMath::Min(0.1f, Dt + DeltaSeconds);
	Speed = I->Speed; bRun = I->bFast; Item = FMath::Max(0, I->Item); Reload = I->Reload; HandK = I->HandK * (1.f - I->Over.W) * (1.f - I->Daze); Daze = I->bLimp ? 0.f : I->Daze; bLimp = I->bLimp;
	bFeet = I->bGround && !I->bLimp;
	Floor[0] = I->Floor[0]; Floor[1] = I->Floor[1];
	Hips = I->Hips; Tilt = I->Tilt;
	const float J = I->Jolt * I->Jolt, Br = FMath::Sin(I->Clock * 1.7f + I->Nudge) * 0.63f * (I->Speed < 0.5f ? 1.f : 0.4f), Sway = FMath::Sin(I->Clock * 0.8f + I->Nudge * 2.f) * 0.5f, Up = (1.f - I->RaiseT) * (1.f - I->RaiseT), Deg = FMath::RadiansToDegrees(1.f);
	// the hips turn toward the run and lean; the back takes both out again so the gun stays on its target
	Bend = I->bLimp ? FRotator(I->Aim, -I->Hips, 0.f) : FRotator(I->Aim + Br + I->Recoil * 2.2f - Up * 16.f + I->Tilt.X * Deg * 0.8f - I->JoltDir.X * (I->bJoltHead ? 3.f : 6.f) * J, -I->Hips + Sway + I->JoltDir.Y * 6.f * J, -I->Tilt.Y * Deg * 0.8f + I->JoltDir.Y * 6.f * J);
	Nod = I->bLimp ? FRotator::ZeroRotator : FRotator(-I->JoltDir.X * (I->bJoltHead ? 22.f : -4.f) * J - (I->Reload >= 0.f ? 12.f * FMath::Sin(I->Reload * PI) : 0.f), I->JoltDir.Y * 12.f * J, 0.f);
	// a cut with the knife: the arm comes across and back
	const float S = I->SwingT / 0.42f;
	Arm = S < 1.f ? FRotator(FMath::Sin(S * PI) * 26.f, S < 0.25f ? 34.f * (S / 0.25f) : FMath::Lerp(34.f, -62.f, FMath::Min(1.f, (S - 0.25f) / 0.3f)) * (S > 0.6f ? (1.f - S) / 0.4f : 1.f), 0.f) : FRotator::ZeroRotator;
	Arm.Pitch += 58.f * I->Wall * (1.f - Daze) + 30.f * Daze;
	Nod.Pitch -= 20.f * Daze;
	Nod.Yaw += 14.f * Daze;
}

namespace
{
	const FQuat ToBody = FRotator(0.f, -90.f, 0.f).Quaternion(); // how the mesh sits in the soldier

	/** Reads and turns single bones of a finished pose, in the mesh's own space. */
	struct FBones
	{
		FCompactPose& P;
		const FBoneContainer& C;
		explicit FBones(FCompactPose& In) : P(In), C(In.GetBoneContainer()) {}
		FCompactPoseBoneIndex Get(const FName& N) const
		{
			const int32 M = C.GetPoseBoneIndexForBoneName(N);
			return M == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : C.MakeCompactPoseIndex(FMeshPoseBoneIndex(M));
		}
		FTransform At(FCompactPoseBoneIndex B) const
		{
			FTransform T = P[B];
			for (FCompactPoseBoneIndex Q = C.GetParentBoneIndex(B); Q.IsValid(); Q = C.GetParentBoneIndex(Q))
			{
				T = T * P[Q];
			}
			return T;
		}
		FQuat Above(FCompactPoseBoneIndex B) const
		{
			const FCompactPoseBoneIndex Q = C.GetParentBoneIndex(B);
			return Q.IsValid() ? At(Q).GetRotation() : FQuat::Identity;
		}
		/** Adds a turn given in the mesh's space. */
		void Turn(FCompactPoseBoneIndex B, const FQuat& Q) { const FQuat A = Above(B); P[B].SetRotation((A.Inverse() * Q * A * P[B].GetRotation()).GetNormalized()); }
		void Set(FCompactPoseBoneIndex B, const FQuat& Q) { P[B].SetRotation((Above(B).Inverse() * Q).GetNormalized()); }
		/** Bends a limb so its end reaches To; the joint keeps to its side, nudged by Pole. The end keeps its turn. */
		void Reach(FCompactPoseBoneIndex A, FCompactPoseBoneIndex M, FCompactPoseBoneIndex E, FVector To, const FVector& Pole)
		{
			const FVector Pa = At(A).GetLocation(), Pm = At(M).GetLocation();
			const FTransform Te = At(E);
			const FVector Pe = Te.GetLocation();
			const double L1 = FVector::Dist(Pa, Pm), L2 = FVector::Dist(Pm, Pe);
			FVector D = To - Pa;
			double L = D.Size();
			if (L < 1.0 || L1 < 1.0 || L2 < 1.0)
			{
				return;
			}
			D /= L;
			L = FMath::Clamp(L, FMath::Abs(L1 - L2) + 0.5, (L1 + L2) * 0.998);
			To = Pa + D * L;
			const double X = (L1 * L1 - L2 * L2 + L * L) / (2.0 * L), Y = FMath::Sqrt(FMath::Max(0.0, L1 * L1 - X * X));
			FVector Side = Pm - Pa + Pole;
			Side -= D * (Side | D);
			const FVector Joint = Pa + D * X + Side.GetSafeNormal() * Y;
			Turn(A, FQuat::FindBetweenVectors(Pm - Pa, Joint - Pa));
			const FVector Nm = At(M).GetLocation();
			Turn(M, FQuat::FindBetweenVectors(At(E).GetLocation() - Nm, To - Nm));
			Set(E, Te.GetRotation());
		}
	};

	void Twist(FBones& B, const FName* Names, int32 N, const FRotator& All)
	{
		if (All.IsNearlyZero(0.05f))
		{
			return;
		}
		const FQuat Part = (ToBody.Inverse() * FRotator(All.Pitch / N, All.Yaw / N, All.Roll / N).Quaternion() * ToBody).GetNormalized();
		for (int32 I = 0; I < N; ++I)
		{
			const FCompactPoseBoneIndex X = B.Get(Names[I]);
			if (X.IsValid())
			{
				B.Turn(X, Part);
			}
		}
	}
}

bool FBSAnimProxy::Evaluate(FPoseContext& Output)
{
	float Sum = 0.f;
	auto Mix = [&Output, &Sum](const FBSLayer& L, float W)
	{
		if (!L.Seq || W <= 0.f)
		{
			return;
		}
		const FAnimExtractContext At((double)L.Time, false);
		FAnimationPoseData Out(Output);
		if (Sum <= 0.f)
		{
			L.Seq->GetAnimationPose(Out, At);
			Sum = W;
			return;
		}
		FPoseContext Was(Output), Next(Output);
		Was = Output;
		FAnimationPoseData DA(Was), DB(Next);
		L.Seq->GetAnimationPose(DB, At);
		FAnimationRuntime::BlendTwoPosesTogether(DA, DB, Sum / (Sum + W), Out);
		Sum += W;
	};
	// from one move into the next without a kink at either end
	const auto Soft = [](float W) { const float K = FMath::Clamp(W, 0.f, 1.f); return K * K * (3.f - 2.f * K); };
	for (const FBSLayer& L : Layers)
	{
		Mix(L, Soft(L.W));
	}
	if (Sum <= 0.f)
	{
		Output.ResetToRefPose();
		return true;
	}
	if (Kneel.Seq && Kneel.W > 0.02f)
	{
		Mix(Kneel, Sum * Kneel.W / FMath::Max(0.25f, 1.f - Kneel.W));
	}
	FBones B(Output.Pose);
	static const FName Back[] = { TEXT("Spine"), TEXT("Spine1"), TEXT("Spine2") }, Head[] = { TEXT("Neck"), TEXT("Head") }, RArm[] = { TEXT("RightArm") };
	const float Step = Dt;
	Dt = 0.f;
	if (Over.Seq && Over.W > 0.f)
	{
		// only from the waist up
		FPoseContext Up(Output);
		FAnimationPoseData DU(Up);
		Over.Seq->GetAnimationPose(DU, FAnimExtractContext((double)Over.Time, false));
		const FCompactPoseBoneIndex Waist = B.Get(Back[0]);
		TBitArray<> In(false, Output.Pose.GetNumBones());
		const float K = Over.W * Over.W * (3.f - 2.f * Over.W);
		for (const FCompactPoseBoneIndex I : Output.Pose.ForEachBoneIndex())
		{
			const FCompactPoseBoneIndex Q = B.C.GetParentBoneIndex(I);
			if (I == Waist || (Q.IsValid() && In[Q.GetInt()]))
			{
				In[I.GetInt()] = true;
				Output.Pose[I].BlendWith(Up.Pose[I], K);
			}
		}
	}
	for (const FBSLayer* Pain : { &Ache, &Hurt })
	{
		if (!Pain->Seq || Pain->W <= 0.f || bLimp) { continue; }
		// what the wince changes, from the waist up, added to the pose
		FPoseContext A0(Output), A1(Output);
		FAnimationPoseData D0(A0), D1(A1);
		Pain->Seq->GetAnimationPose(D0, FAnimExtractContext(0.0, false));
		Pain->Seq->GetAnimationPose(D1, FAnimExtractContext((double)Pain->Time, false));
		static const FName Up[] = { TEXT("Spine"), TEXT("Spine1"), TEXT("Spine2"), TEXT("Neck"), TEXT("Head"), TEXT("LeftShoulder"), TEXT("RightShoulder"), TEXT("LeftArm"), TEXT("RightArm"), TEXT("LeftForeArm"), TEXT("RightForeArm") };
		for (const FName& N : Up)
		{
			const FCompactPoseBoneIndex I = B.Get(N);
			if (I.IsValid())
			{
				const FQuat Q = FQuat::Slerp(FQuat::Identity, (A0.Pose[I].GetRotation().Inverse() * A1.Pose[I].GetRotation()).GetNormalized(), Pain->W);
				Output.Pose[I].SetRotation((Output.Pose[I].GetRotation() * Q).GetNormalized());
			}
		}
	}
	const FCompactPoseBoneIndex Hip = B.Get(TEXT("Hips"));
	if (Hip.IsValid())
	{
		const float Deg = FMath::RadiansToDegrees(1.f);
		B.Turn(Hip, (ToBody.Inverse() * (FRotator(-Tilt.X * Deg, 0.f, Tilt.Y * Deg).Quaternion() * FRotator(0.f, Hips, 0.f).Quaternion()) * ToBody).GetNormalized());
		// he leans from the ground up, and goes down a little when one foot stands lower
		const float Low = FMath::Min3(Floor[0], Floor[1], 0.f);
		Sink = bLimp ? 0.f : Low;
		const FVector Shift = ToBody.Inverse().RotateVector(FVector(Tilt.X * 95.f, Tilt.Y * 95.f, Sink));
		const FCompactPoseBoneIndex Q = B.C.GetParentBoneIndex(Hip);
		Output.Pose[Hip].AddToTranslation(Q.IsValid() ? B.At(Q).InverseTransformVector(Shift) : Shift);
	}
	// first round to the aim, then up or down about the aim's own axis
	Twist(B, Back, 3, FRotator(0.f, Bend.Yaw, 0.f));
	Twist(B, Back, 3, FRotator(Bend.Pitch, 0.f, Bend.Roll));
	Twist(B, Head, 2, Nod);
	Twist(B, RArm, 1, Arm);
	if (bLimp)
	{
		return true;
	}

	// ---- feet that stay where they are put: while one is down it is held to its spot and the leg bends to reach it
	static const FName LegN[2][3] = { { TEXT("LeftUpLeg"), TEXT("LeftLeg"), TEXT("LeftFoot") }, { TEXT("RightUpLeg"), TEXT("RightLeg"), TEXT("RightFoot") } };
	for (int32 I = 0; I < 2; ++I)
	{
		FBSLeg& L = Legs[I];
		const FCompactPoseBoneIndex U = B.Get(LegN[I][0]), M = B.Get(LegN[I][1]), F = B.Get(LegN[I][2]);
		if (!U.IsValid() || !M.IsValid() || !F.IsValid())
		{
			continue;
		}
		const FVector Fc = B.At(F).GetLocation(), W = ToWorld.TransformPosition(Fc);
		const float H = float(Fc.Z) - Sink, Most = bRun ? 34.f : 24.f;
		// what is left of the last spot he stood on, given up over a fifth of a second
		const auto Left = [&L]() { return L.Off * (L.K * L.K * (3.f - 2.f * L.K)); };
		if (FVector::DistSquared2D(W, L.Last) > 90.0 * 90.0) { L.bOn = false; L.K = 0.f; } // he has been put somewhere else
		L.Last = W;
		L.Low = FMath::Min(H, L.Low + Step * 2.f);
		const bool bDown = bFeet && H < L.Low + (bRun ? 4.5f : 3.f) && (Speed < 0.4f || H <= L.Was + 0.4f);
		L.Was = H;
		if (!L.bOn && bDown)
		{
			// put down where it is drawn, not where the move has it: anything else is a jump
			L.bOn = true;
			L.At = W + Left();
		}
		// let go early in the step, while it is still slow
		if (L.bOn && (!bFeet || H > L.Low + (bRun ? 6.f : 4.6f) || FVector::DistSquared2D(W, L.At) > Most * Most))
		{
			L.bOn = false;
			L.K = 1.f;
			L.Off = FVector(L.At.X - W.X, L.At.Y - W.Y, 0.0);
		}
		if (L.bOn)
		{
			L.K = 1.f;
			L.Off = FVector(L.At.X - W.X, L.At.Y - W.Y, 0.0);
		}
		else
		{
			L.K = FMath::Max(0.f, L.K - Step * 5.f);
		}
		const FVector Add = Left() + FVector(0.0, 0.0, Floor[I] - Sink);
		if (Add.SizeSquared() > 0.1)
		{
			B.Reach(U, M, F, ToWorld.InverseTransformPosition(W + Add), FVector::ZeroVector);
		}
	}

	// ---- the left hand on the gun, or on its way to a fresh magazine
	if (HandK > 0.01f && Item < int32(UE_ARRAY_COUNT(Holds)))
	{
		static const FName N[] = { TEXT("RightHand"), TEXT("LeftArm"), TEXT("LeftForeArm"), TEXT("LeftHand") };
		const FCompactPoseBoneIndex R = B.Get(N[0]), A = B.Get(N[1]), Fo = B.Get(N[2]), H = B.Get(N[3]);
		if (R.IsValid() && A.IsValid() && Fo.IsValid() && H.IsValid())
		{
			const FBSHold& G = Holds[Item];
			auto Read = [](const float* V) { return FTransform(FQuat(V[3], V[4], V[5], V[6]), FVector(V[0], V[1], V[2])); };
			FTransform To = Read(G.Rest);
			if (Reload >= 0.f)
			{
				const float S = FMath::Clamp(Reload, 0.f, 1.f) * (HoldSteps - 1);
				const int32 J = FMath::Min(int32(S), HoldSteps - 2);
				To.Blend(Read(G.Way[J]), Read(G.Way[J + 1]), S - J);
			}
			FTransform Rt = B.At(R);
			Rt.SetScale3D(FVector::OneVector);
			To = To * Rt;
			const FTransform Is = B.At(H);
			const float K = HandK * HandK * (3.f - 2.f * HandK);
			B.Reach(A, Fo, H, FMath::Lerp(Is.GetLocation(), To.GetLocation(), double(K)), FVector(0.0, 0.0, -6.0));
			const FQuat Turned = FQuat::Slerp(Is.GetRotation(), To.GetRotation(), K);
			// half of the hand's roll goes into the forearm, as in a real arm
			{
				const FVector Along = (B.At(H).GetLocation() - B.At(Fo).GetLocation()).GetSafeNormal();
				FQuat Sw, Tw;
				(Turned * B.At(H).GetRotation().Inverse()).ToSwingTwist(Along, Sw, Tw);
				Tw.EnforceShortestArcWith(FQuat::Identity);
				B.Turn(Fo, FQuat::Slerp(FQuat::Identity, Tw, 0.5f));
			}
			B.Set(H, Turned);
			for (int32 I = 0; I < int32(UE_ARRAY_COUNT(HoldFingers)); ++I)
			{
				static TArray<FName> Fn = []() { TArray<FName> X; for (const TCHAR* T : HoldFingers) { X.Add(FName(T)); } return X; }();
				const FCompactPoseBoneIndex X = B.Get(Fn[I]);
				if (X.IsValid())
				{
					const float* V = G.Fingers[I];
					Output.Pose[X].SetRotation(FQuat::Slerp(Output.Pose[X].GetRotation(), FQuat(V[0], V[1], V[2], V[3]), K).GetNormalized());
				}
			}
		}
	}
	// ---- a knife is held in a closed fist
	if (const int32 Kn = Item - BSGuns::Karambit; Kn >= 0 && Kn < int32(UE_ARRAY_COUNT(Fists)))
	{
		static TArray<FName> Fn = []() { TArray<FName> X; for (const TCHAR* T : KnifeFingers) { X.Add(FName(T)); } return X; }();
		for (int32 I = 0; I < Fn.Num(); ++I)
		{
			const FCompactPoseBoneIndex X = B.Get(Fn[I]);
			const float* V = Fists[Kn].Fingers[I];
			if (X.IsValid()) { Output.Pose[X].SetRotation(FQuat(V[0], V[1], V[2], V[3]).GetNormalized()); }
		}
	}
	if (Daze > 0.01f)
	{
		// blinded: the free arm goes up across the eyes, palm to the face
		static const FName N[] = { TEXT("Head"), TEXT("LeftArm"), TEXT("LeftForeArm"), TEXT("LeftHand"), TEXT("LeftHandMiddle1"), TEXT("LeftHandIndex1"), TEXT("LeftHandPinky1") };
		FCompactPoseBoneIndex X[] = { B.Get(N[0]), B.Get(N[1]), B.Get(N[2]), B.Get(N[3]), B.Get(N[4]), B.Get(N[5]), B.Get(N[6]) };
		bool bAll = true;
		for (const FCompactPoseBoneIndex& Q : X) { bAll &= Q.IsValid(); }
		if (bAll)
		{
			const FQuat Out = ToBody.Inverse();
			const FVector Fw = Out.RotateVector(FVector::ForwardVector), Rt = Out.RotateVector(FVector::RightVector), Up = FVector::UpVector;
			const float K = Daze * Daze * (3.f - 2.f * Daze);
			const FVector Eyes = B.At(X[0]).GetLocation() + Up * 9.0 + Fw * 10.0;
			const FTransform Is = B.At(X[3]);
			const FVector F0 = (B.At(X[4]).GetLocation() - Is.GetLocation()).GetSafeNormal(), T0 = (B.At(X[5]).GetLocation() - B.At(X[6]).GetLocation()).GetSafeNormal();
			const FQuat From = FRotationMatrix::MakeFromXZ(F0, T0).ToQuat(), To = FRotationMatrix::MakeFromXZ(Rt * 0.92 + Up * 0.34 - Fw * 0.12, Up).ToQuat();
			B.Reach(X[1], X[2], X[3], FMath::Lerp(Is.GetLocation(), Eyes - Rt * 9.0 + Fw * 5.0 - Up * 2.0, double(K)), (-Rt * 30.0 + Fw * 25.0 - Up * 6.0) * K);
			B.Set(X[3], FQuat::Slerp(Is.GetRotation(), (To * From.Inverse() * Is.GetRotation()).GetNormalized(), K));
		}
	}
	return true;
}

FTransform BSInHand(int32 Item)
{
	const int32 K = Item - BSGuns::Karambit;
	if (K < 0 || K >= int32(UE_ARRAY_COUNT(Fists))) { return FTransform::Identity; }
	const FBSFist& F = Fists[K];
	return FTransform(FQuat(F.Turn[0], F.Turn[1], F.Turn[2], F.Turn[3]).GetNormalized(), FVector(F.At[0], F.At[1], F.At[2]));
}
