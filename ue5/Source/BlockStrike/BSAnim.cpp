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

void FBSAnimProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
	if (const UBSAnim* I = Cast<UBSAnim>(InAnimInstance))
	{
		A = I->Cur; B = I->Old; TimeA = I->TimeCur; TimeB = I->TimeOld; Alpha = I->Alpha; Pitch = I->AimPitch;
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
	return true;
}
