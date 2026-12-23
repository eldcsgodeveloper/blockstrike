#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "BSAnim.generated.h"

class UAnimSequence;

/** Plays one animation and fades to the next. No animation blueprint needed. */
USTRUCT()
struct FBSAnimProxy : public FAnimInstanceProxy
{
	GENERATED_BODY()

	FBSAnimProxy() {}
	FBSAnimProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}
	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

	UAnimSequence* A = nullptr;
	UAnimSequence* B = nullptr;
	float TimeA = 0.f, TimeB = 0.f, Alpha = 1.f, Pitch = 0.f;
};

UCLASS(Transient)
class UBSAnim : public UAnimInstance
{
	GENERATED_BODY()

public:
	void Play(UAnimSequence* Seq, float Rate = 1.f, bool bLoop = true, float Fade = 0.16f);
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	UPROPERTY(Transient) TObjectPtr<UAnimSequence> Cur;
	UPROPERTY(Transient) TObjectPtr<UAnimSequence> Old;
	float TimeCur = 0.f, TimeOld = 0.f, RateCur = 1.f, RateOld = 1.f, Alpha = 1.f, FadeTime = 0.16f, AimPitch = 0.f;
	bool bLoopCur = true, bLoopOld = true;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FBSAnimProxy(this); }
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override { delete InProxy; }
};
