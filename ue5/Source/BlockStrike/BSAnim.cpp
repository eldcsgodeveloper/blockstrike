#include "BSAnim.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"

static float Advance(float T, float Step, const UAnimSequence* S, bool bLoop)
{
	const float L = S ? S->GetPlayLength() : 0.f;
	if (L <= 0.f)
	{
		return 0.f;
	}
	T += Step;
	return bLoop ? FMath::Fmod(T, L) : FMath::Min(T, L);
}

void UBSAnim::Play(UAnimSequence* Seq, float Rate, bool bLoop, float Fade)
{
	if (!Seq || Seq == Cur)
	{
		RateCur = Rate;
		return;
	}
	Old = Cur; TimeOld = TimeCur; RateOld = RateCur; RateCur = Rate; bLoopOld = bLoopCur;
	// steps carry on from the same point of the stride
	const float Phase = Cur && Cur->GetPlayLength() > 0.f && bLoop && bLoopCur ? TimeCur / Cur->GetPlayLength() : 0.f;
	Cur = Seq; TimeCur = Phase * Seq->GetPlayLength(); bLoopCur = bLoop;
	Alpha = Old ? 0.f : 1.f; FadeTime = FMath::Max(Fade, 0.01f);
}

void UBSAnim::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	TimeCur = Advance(TimeCur, DeltaSeconds * RateCur, Cur, bLoopCur);
	TimeOld = Advance(TimeOld, DeltaSeconds * RateOld, Old, bLoopOld);
	Alpha = FMath::Min(1.f, Alpha + DeltaSeconds / FadeTime);
}

void UBSAnim::Move(float AimPitch, const FVector& Local, bool bGround, float Dt)
{
	Aim = FMath::FInterpTo(Aim, FMath::Clamp(AimPitch, -70.f, 70.f), Dt, 18.f);
	const float Speed = Local.Size2D();
	// how far the run is off the nearest of the four recorded directions
	float Off = 0.f;
	if (bGround && Speed > 0.4f)
	{
		const float Way = FMath::RadiansToDegrees(FMath::Atan2(float(Local.Y), float(Local.X)));
		const float Near = FMath::Abs(Local.Y) > 0.8f * Speed ? (Local.Y > 0.f ? 90.f : -90.f) : Local.X < -0.3f * Speed ? (Local.Y >= 0.f ? 180.f : -180.f) : 0.f;
		Off = FMath::Clamp(Way - Near, -50.f, 50.f);
	}
	Turn = FMath::FInterpTo(Turn, Off, Dt, 9.f);
	// weight: into a start, back from a stop, and into a turn
	const FVector Gain = Dt > 0.0001f ? (Local - Was) / Dt : FVector::ZeroVector;
	Was = Local;
	Push = FMath::FInterpTo(Push, bGround ? FMath::Clamp(float(Gain.X) * 0.55f + float(Local.X) * 0.7f, -9.f, 12.f) : 0.f, Dt, 7.f);
	Lean = FMath::FInterpTo(Lean, bGround ? FMath::Clamp(float(Gain.Y) * 0.5f + float(Local.Y) * 0.8f, -9.f, 9.f) : 0.f, Dt, 7.f);
	if (bGround && !bWasGround)
	{
		Dip = 13.f; // a landing goes through the knees and the back
	}
	bWasGround = bGround;
	Dip = FMath::FInterpTo(Dip, 0.f, Dt, 7.f);
	Jolt = FMath::Max(0.f, Jolt - Dt / 0.32f);
}

void UBSAnim::Flinch(bool bHead)
{
	Jolt = 1.f;
	bJoltHead = bHead;
	JoltSide = FMath::FRand() < 0.5f ? -1.f : 1.f;
}

/** Turns bones of a finished pose. The turns are given in the soldier's own frame: forward X, right Y, up Z. */
static void Twist(FCompactPose& Pose, const FQuat& ToBody, const FBoneContainer& Bones, const FName* Names, int32 N, const FRotator& All)
{
	if (All.IsNearlyZero(0.05f))
	{
		return;
	}
	const FQuat Part = (ToBody.Inverse() * FRotator(All.Pitch / N, All.Yaw / N, All.Roll / N).Quaternion() * ToBody).GetNormalized();
	for (int32 I = 0; I < N; ++I)
	{
		const int32 Mesh = Bones.GetPoseBoneIndexForBoneName(Names[I]);
		const FCompactPoseBoneIndex B = Mesh == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Mesh));
		if (!B.IsValid())
		{
			continue;
		}
		FQuat Above = FQuat::Identity;
		for (FCompactPoseBoneIndex Q = Bones.GetParentBoneIndex(B); Q.IsValid(); Q = Bones.GetParentBoneIndex(Q))
		{
			Above = Pose[Q].GetRotation() * Above;
		}
		Pose[B].SetRotation((Above.Inverse() * Part * Above * Pose[B].GetRotation()).GetNormalized());
	}
}

void FBSAnimProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
	if (const UBSAnim* I = Cast<UBSAnim>(InAnimInstance))
	{
		A = I->Cur; B = I->Old; TimeA = I->TimeCur; TimeB = I->TimeOld; Alpha = I->Alpha;
		// the hips turn toward the run and the back turns the chest back to the aim
		Hips = I->Turn;
		const float J = I->Jolt * I->Jolt;
		Bend = FRotator(I->Aim * 0.86f - I->Push - I->Dip - (I->bJoltHead ? 5.f : 11.f) * J, -I->Turn + I->JoltSide * 9.f * J, I->Lean + I->JoltSide * 6.f * J);
		Nod = FRotator(I->Aim * 0.12f + (I->bJoltHead ? 26.f : -8.f) * J, I->JoltSide * 10.f * J, 0.f);
	}
}

bool FBSAnimProxy::Evaluate(FPoseContext& Output)
{
	if (!A)
	{
		Output.ResetToRefPose();
		return true;
	}
	FAnimationPoseData Out(Output);
	if (B && Alpha < 1.f)
	{
		FPoseContext PoseA(Output), PoseB(Output);
		FAnimationPoseData DA(PoseA), DB(PoseB);
		A->GetAnimationPose(DA, FAnimExtractContext((double)TimeA, false));
		B->GetAnimationPose(DB, FAnimExtractContext((double)TimeB, false));
		const float K = Alpha * Alpha * (3.f - 2.f * Alpha);
		FAnimationRuntime::BlendTwoPosesTogether(DA, DB, K, Out);
	}
	else
	{
		A->GetAnimationPose(Out, FAnimExtractContext((double)TimeA, false));
	}
	static const FName Hip[] = { TEXT("Hips") }, Back[] = { TEXT("Spine"), TEXT("Spine1"), TEXT("Spine2") }, Top[] = { TEXT("Neck"), TEXT("Head") };
	static const FQuat ToBody = FRotator(0.f, -90.f, 0.f).Quaternion(); // how the mesh sits in the soldier
	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
	Twist(Output.Pose, ToBody, Bones, Hip, 1, FRotator(0.f, Hips, 0.f));
	Twist(Output.Pose, ToBody, Bones, Back, 3, Bend);
	Twist(Output.Pose, ToBody, Bones, Top, 2, Nod);
	return true;
}
