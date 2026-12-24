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

	/** Speed: how fast the recorded feet go, in metres a second. Pitch: where the recorded gun points. Lead: when in the stride the left foot is furthest ahead. */
	struct FMove { const TCHAR* Name; float Speed, Pitch, Lead; };
	const FMove Moves[] = {
		{ TEXT("idle"), 0.f, -6.f, 0.f }, { TEXT("walk"), 1.5f, 0.6f, 0.587f }, { TEXT("back"), 1.4f, 0.f, 0.42f }, { TEXT("left"), 1.4f, 1.f, 0.654f }, { TEXT("right"), 1.4f, 1.f, 0.654f }, { TEXT("run"), 4.4f, -25.f, 0.62f },
		{ TEXT("cidle"), 0.f, -22.f, 0.f }, { TEXT("cwalk"), 1.1f, -20.7f, 0.057f }, { TEXT("pidle"), 0.f, 15.3f, 0.f }, { TEXT("pwalk"), 1.5f, 20.3f, 0.587f }, { TEXT("prun"), 4.2f, -24.f, 0.62f }, { TEXT("pleft"), 1.4f, 18.f, 0.654f }, { TEXT("pright"), 1.4f, 18.f, 0.654f }, { TEXT("air"), 0.f, 26.f, 0.f } };
	const FMove& Find(const TCHAR* Name)
	{
		for (const FMove& M : Moves)
		{
			if (FCString::Strcmp(M.Name, Name) == 0)
			{
				return M;
			}
		}
		return Moves[0];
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

void UBSAnim::Play(UAnimSequence* Seq, float Rate, bool bLoop, float Fade, float Dt, float Lead)
{
	if (!Seq)
	{
		return;
	}
	if (!Layers.Num() || Layers.Last().Seq != Seq)
	{
		Held.Add(Seq);
		FBSLayer L;
		L.Seq = Seq; L.bLoop = bLoop; L.W = 0.f; L.Lead = Lead;
		const int32 Old = Layers.IndexOfByPredicate([Seq](const FBSLayer& X) { return X.Seq == Seq; });
		if (Old != INDEX_NONE)
		{
			L = Layers[Old]; // it was still fading out: turn round
			Layers.RemoveAt(Old);
		}
		else if (Layers.Num() && bLoop && Layers.Last().bLoop && Layers.Last().Seq->GetPlayLength() > 0.f)
		{
			// steps carry on from the same point of the stride
			const float Phase = FMath::Frac(Layers.Last().Time / Layers.Last().Seq->GetPlayLength() - Layers.Last().Lead + Lead + 1.f);
			L.Time = Phase * Seq->GetPlayLength();
		}
		if (!Layers.Num())
		{
			L.W = 1.f;
		}
		Layers.Add(L);
		if (Layers.Num() > 4)
		{
			Layers.RemoveAt(0);
		}
	}
	FBSLayer& Top_ = Layers.Last();
	Top_.Rate = Rate;
	const float W0 = Top_.W, W1 = FMath::Min(1.f, W0 + Dt / FMath::Max(0.02f, Fade));
	Top_.W = W1;
	for (int32 I = Layers.Num() - 2; I >= 0; --I)
	{
		Layers[I].W *= W0 < 0.999f ? (1.f - W1) / (1.f - W0) : 0.f;
		if (Layers[I].W < 0.004f)
		{
			Layers.RemoveAt(I);
		}
	}
}

void UBSAnim::Drive(UBSAssets* As, const FBSMotion& M, float Dt)
{
	if (!As)
	{
		return;
	}
	Clock += Dt;
	const FVector Local = FRotator(0.f, M.Yaw, 0.f).UnrotateVector(M.Vel) / 100.f;
	const float Hs = float(Local.Size2D()), Way = Hs > 0.1f ? FMath::RadiansToDegrees(FMath::Atan2(float(Local.Y), float(Local.X))) : 0.f;
	const bool bRifle = BSGuns::List[M.Item].Slot == 1, bCrouch = M.bCrouch || M.bBusy;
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

	// which move: eight directions out of the forward ones, by turning the hips and, going back, playing the stride backwards
	const TCHAR* Name = bRifle ? TEXT("idle") : TEXT("pidle");
	float Off = 0.f, Dir = 1.f, Fade = 0.17f;
	bStep = false;
	bBack = Hs > 0.4f && (bBack ? FMath::Abs(Way) > 95.f : FMath::Abs(Way) > 112.f);
	bFast = bFast ? Hs > 2.9f : Hs > 3.4f;
	if (!M.bGround && (AirT > 0.09f || FMath::Abs(M.Vel.Z) > 150.f) && !M.bBusy)
	{
		Name = TEXT("air");
		Fade = 0.12f;
	}
	else if (Hs > 0.4f)
	{
		Off = FMath::Clamp(bBack ? Wrap(Way - 180.f) : Way, -72.f, 72.f);
		Dir = bBack ? -1.f : 1.f;
		if (bCrouch)
		{
			Name = TEXT("cwalk");
			Off = FMath::Clamp(Off, -58.f, 58.f);
		}
		else if (bFast)
		{
			Name = bRifle ? TEXT("run") : TEXT("prun");
		}
		else if (FMath::Abs(Way) > 60.f && !bBack)
		{
			Name = Way > 0.f ? (bRifle ? TEXT("right") : TEXT("pright")) : (bRifle ? TEXT("left") : TEXT("pleft"));
			Off = FMath::Clamp(Way - (Way > 0.f ? 90.f : -90.f), -45.f, 45.f);
		}
		else if (bBack && bRifle)
		{
			Name = TEXT("back");
			Dir = 1.f;
		}
		else
		{
			Name = bRifle ? TEXT("walk") : TEXT("pwalk");
		}
	}
	else
	{
		Fade = 0.24f;
		Name = bCrouch ? TEXT("cidle") : Name;
	}

	// standing: the feet stay where they are until he has turned too far, then step round
	if (Hs > 0.4f || !M.bGround || M.bBusy)
	{
		Feet = M.Yaw;
		bTurning = false;
		Hips = FMath::FInterpTo(Hips, Off, Dt, 9.f);
	}
	else
	{
		float D = Wrap(Feet - M.Yaw);
		if (FMath::Abs(D) > 71.f)
		{
			Feet = M.Yaw + FMath::Sign(D) * 71.f;
			D = Wrap(Feet - M.Yaw);
		}
		bTurning |= FMath::Abs(D) > 45.f;
		if (bTurning)
		{
			bStep = FMath::Abs(D) > 5.f;
			Feet -= FMath::Sign(D) * FMath::Min(FMath::Abs(D), Dt * 240.f);
			bTurning = bStep;
		}
		D = Wrap(Feet - M.Yaw);
		Hips = FMath::FInterpTo(Hips, D, Dt, 30.f);
		if (bStep)
		{
			Name = bCrouch ? TEXT("cwalk") : bRifle ? TEXT("walk") : TEXT("pwalk");
		}
	}

	const FMove& Mv = Find(Name);
	const float Rate = bStep ? 0.9f : Mv.Speed > 0.f ? FMath::Clamp(Hs / Mv.Speed, 0.55f, 1.75f) * Dir : 1.f;
	Play(As->Clip(M.bCT, Name), Rate, true, Fade, Dt, Mv.Lead);
	if (UAnimSequence* Kn = As->Clip(M.bCT, TEXT("cidle")))
	{
		Held.Add(Kn);
		Kneel.Seq = Kn;
		Kneel.W = bCrouch || Name[0] == TEXT('a') ? 0.f : Dip;
	}

	// lean toward the push that starts, turns or stops him
	const FVector2f Push = Dt > 0.0001f ? FVector2f(FMath::Clamp(float(Local.X - Was.X) / Dt, -45.f, 45.f), FMath::Clamp(float(Local.Y - Was.Y) / Dt, -45.f, 45.f)) : FVector2f::ZeroVector;
	Was = Local;
	const float KG = FMath::Min(1.f, Dt * 11.f), KT = FMath::Min(1.f, Dt * 12.f);
	Gain += (Push - Gain) * KG;
	FVector2f Want = M.bGround ? Gain * 0.0062f + (bFast && Hs > 0.4f ? FVector2f(float(Local.X), float(Local.Y)) / Hs * 0.05f : FVector2f::ZeroVector) : FVector2f::ZeroVector;
	Want = Want.GetClampedToMaxSize(0.2f);
	Tilt += (Want - Tilt) * KT;

	// the back bends so the gun points along the aim: the recorded gun's own angle comes out, the look goes in
	const float Look = M.bBusy ? -28.f : FMath::Clamp(M.Pitch, -66.f, 66.f);
	const float To = (Look - (BSGuns::List[M.Item].Slot < 3 ? Mv.Pitch : Mv.Pitch * 0.4f)) * (bCrouch ? 0.61f : 1.f) - (M.Reload >= 0.f ? 7.f * FMath::Sin(M.Reload * PI) : 0.f);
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

void UBSAnim::Fall(UAnimSequence* Seq)
{
	if (!Seq || bLimp)
	{
		return;
	}
	bLimp = true;
	Held.Add(Seq);
	FBSLayer L;
	L.Seq = Seq; L.bLoop = false;
	// it takes over from whatever he was doing
	for (FBSLayer& X : Layers)
	{
		X.Rate = 0.f;
	}
	L.W = Layers.Num() ? 0.f : 1.f;
	Layers.Add(L);
	Over.W = 0.f; Kneel.W = 0.f; HandK = 0.f; Jolt = 0.f;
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

void UBSAnim::Flinch(bool bHead, const FVector& Dir)
{
	Jolt = 1.f;
	bJoltHead = bHead;
	JoltDir = FVector2f(float(Dir.X), float(Dir.Y)).GetSafeNormal();
}

void FBSAnimProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
	const UBSAnim* I = Cast<UBSAnim>(InAnimInstance);
	if (!I)
	{
		return;
	}
	Layers = I->Layers; Over = I->Over; Kneel = I->Kneel;
	ToWorld = I->GetSkelMeshComponent()->GetComponentTransform();
	Dt = FMath::Min(0.1f, Dt + DeltaSeconds);
	Speed = I->Speed; bRun = I->bFast; Item = FMath::Max(0, I->Item); Reload = I->Reload; HandK = I->HandK * (1.f - I->Over.W); bLimp = I->bLimp;
	bFeet = I->bGround && !I->bLimp;
	Floor[0] = I->Floor[0]; Floor[1] = I->Floor[1];
	Hips = I->Hips; Tilt = I->Tilt;
	const float J = I->Jolt * I->Jolt, Br = FMath::Sin(I->Clock * 1.7f + I->Nudge) * 0.63f * (I->Speed < 0.5f ? 1.f : 0.4f), Sway = FMath::Sin(I->Clock * 0.8f + I->Nudge * 2.f) * 0.5f, Up = (1.f - I->RaiseT) * (1.f - I->RaiseT), Deg = FMath::RadiansToDegrees(1.f);
	// the hips turn toward the run and lean; the back takes both out again so the gun stays on its target
	Bend = I->bLimp ? FRotator(I->Aim, -I->Hips, 0.f) : FRotator(I->Aim + Br + I->Recoil * 2.2f - Up * 16.f + I->Tilt.X * Deg * 0.8f - I->JoltDir.X * (I->bJoltHead ? 6.f : 13.f) * J, -I->Hips + Sway + I->JoltDir.Y * 10.f * J, -I->Tilt.Y * Deg * 0.8f + I->JoltDir.Y * 9.f * J);
	Nod = I->bLimp ? FRotator::ZeroRotator : FRotator(-I->JoltDir.X * (I->bJoltHead ? 30.f : -6.f) * J - (I->Reload >= 0.f ? 12.f * FMath::Sin(I->Reload * PI) : 0.f), I->JoltDir.Y * 12.f * J, 0.f);
	// a cut with the knife: the arm comes across and back
	const float S = I->SwingT / 0.42f;
	Arm = S < 1.f ? FRotator(FMath::Sin(S * PI) * 26.f, S < 0.25f ? 34.f * (S / 0.25f) : FMath::Lerp(34.f, -62.f, FMath::Min(1.f, (S - 0.25f) / 0.3f)) * (S > 0.6f ? (1.f - S) / 0.4f : 1.f), 0.f) : FRotator::ZeroRotator;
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
	for (const FBSLayer& L : Layers)
	{
		Mix(L, L.W);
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
		if (!bFeet)
		{
			L.bOn = false;
		}
		L.Low = FMath::Min(H, L.Low + Step * 2.f);
		const bool bDown = bFeet && H < L.Low + (bRun ? 4.5f : 3.f) && (Speed < 0.4f || H <= L.Was + 0.4f);
		L.Was = H;
		if (!L.bOn && bDown)
		{
			L.bOn = true;
			L.At = W;
		}
		if (L.bOn && (H > L.Low + 7.5f || FVector::DistSquared2D(W, L.At) > Most * Most))
		{
			L.bOn = false;
		}
		L.K += ((L.bOn ? 1.f : 0.f) - L.K) * FMath::Min(1.f, Step * (L.bOn ? 24.f : 13.f));
		if (L.bOn)
		{
			L.Off = FVector(L.At.X - W.X, L.At.Y - W.Y, 0.0);
		}
		else
		{
			L.Off *= FMath::Max(0.f, 1.f - Step * 11.f);
		}
		const FVector Add = L.Off * L.K + FVector(0.0, 0.0, Floor[I] - Sink);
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
	return true;
}
