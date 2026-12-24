#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "BSAnim.generated.h"

class UAnimSequence;
class UBSAssets;

/** What a soldier is doing right now. Speeds in cm a second, angles in degrees. */
struct FBSMotion
{
	bool bCT = false, bGround = true, bCrouch = false, bBusy = false;
	float Pitch = 0.f, Yaw = 0.f;
	FVector Vel = FVector::ZeroVector;
	int32 Item = 0;
	/** How far through a reload he is, 0 to 1; below 0 is not reloading. */
	float Reload = -1.f;
};

/** One recorded move that is playing or fading out. */
struct FBSLayer
{
	UAnimSequence* Seq = nullptr;
	float Time = 0.f, Rate = 1.f, W = 0.f, Lead = 0.f;
	bool bLoop = true;
};

struct FBSLeg
{
	FVector At = FVector::ZeroVector, Off = FVector::ZeroVector;
	float K = 0.f, Low = 1000.f, Was = 0.f, Lift = 0.f;
	bool bOn = false;
};

/** Mixes the recorded moves, then bends the pose: aim, lean, planted feet, the left hand on the gun. */
USTRUCT()
struct FBSAnimProxy : public FAnimInstanceProxy
{
	GENERATED_BODY()

	FBSAnimProxy() {}
	FBSAnimProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}
	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

	TArray<FBSLayer, TInlineAllocator<5>> Layers;
	FBSLayer Over, Kneel;
	FTransform ToWorld;
	FRotator Bend = FRotator::ZeroRotator, Nod = FRotator::ZeroRotator, Arm = FRotator::ZeroRotator;
	float Hips = 0.f, Dt = 0.f, Speed = 0.f, Reload = -1.f, HandK = 0.f, Floor[2] = { 0.f, 0.f }, Sink = 0.f;
	FVector2f Tilt = FVector2f::ZeroVector;
	int32 Item = 0;
	bool bFeet = false, bRun = false, bLimp = false;
	FBSLeg Legs[2];
};

UCLASS(Transient)
class UBSAnim : public UAnimInstance
{
	GENERATED_BODY()

public:
	/** Call every frame while he is alive: picks the moves and works out the weight behind them. */
	void Drive(UBSAssets* As, const FBSMotion& M, float Dt);
	/** Plays one move by itself, such as a fall. */
	void Fall(UAnimSequence* Seq);
	/** A bullet hit him, flying along Dir (in his own frame). */
	void Flinch(bool bHead, const FVector& Dir);
	void Shot() { Recoil = 1.f; }
	void Swing() { SwingT = 0.f; }
	void Toss(UAnimSequence* Seq);
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	TArray<FBSLayer, TInlineAllocator<5>> Layers;
	FBSLayer Over, Kneel;
	float Aim = 0.f, Hips = 0.f, Dip = 0.f, DipV = 0.f, Jolt = 0.f, Recoil = 0.f, SwingT = 9.f, HandK = 0.f, RaiseT = 1.f, Reload = -1.f, Feet = 0.f, Speed = 0.f, FallV = 0.f, Top = 0.f, AirT = 0.f, Clock = 0.f, Nudge = 0.f;
	float Floor[2] = { 0.f, 0.f };
	FVector2f Tilt = FVector2f::ZeroVector, Gain = FVector2f::ZeroVector, JoltDir = FVector2f(-1.f, 0.f);
	FVector Was = FVector::ZeroVector;
	int32 Item = -1;
	bool bWasGround = true, bJoltHead = false, bFast = false, bBack = false, bStep = false, bLimp = false, bNew = true, bGround = true, bTurning = false;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FBSAnimProxy(this); }
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override { delete InProxy; }

private:
	void Play(UAnimSequence* Seq, float Rate, bool bLoop, float Fade, float Dt, float Lead);
	void Ground(float Dt);
	/** Keeps what the layers point to in memory. */
	UPROPERTY(Transient) TSet<TObjectPtr<UAnimSequence>> Held;
};
