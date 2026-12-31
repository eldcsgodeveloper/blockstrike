#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "BSAnim.generated.h"

class UAnimSequence;
/** Where a knife lies in a soldier's right hand. Guns lie the way they were made. */
FTransform BSInHand(int32 Item);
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
	/** Seconds since he knelt down to the bomb, and which of the two jobs it is. */
	float Busy = 0.f;
	bool bPlant = false;
	/** How much room there is for the gun: 0 plenty, 1 none, so it goes up out of the way. And how badly he is dazzled. */
	float Wall = 0.f, Daze = 0.f;
};

/** One recorded move that is playing or fading out. */
struct FBSLayer
{
	UAnimSequence* Seq = nullptr;
	float Time = 0.f, Rate = 1.f, W = 0.f, To = 0.f;
	/** Which walk or run it is (BSMoves.inc), -1 for anything that keeps its own time. */
	int32 Gait = -1;
	bool bLoop = true;
};

struct FBSLeg
{
	/** Where it was put down, how far it is drawn from where the move has it, and where that was a picture ago. */
	FVector At = FVector::ZeroVector, Off = FVector::ZeroVector, Last = FVector::ZeroVector;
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

	TArray<FBSLayer, TInlineAllocator<10>> Layers;
	/** Ache is the wince before this one, on its way out. */
	FBSLayer Over, Kneel, Hurt, Ache;
	FTransform ToWorld;
	FRotator Bend = FRotator::ZeroRotator, Nod = FRotator::ZeroRotator, Arm = FRotator::ZeroRotator;
	float Hips = 0.f, Dt = 0.f, Speed = 0.f, Reload = -1.f, HandK = 0.f, Floor[2] = { 0.f, 0.f }, Sink = 0.f, Daze = 0.f;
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
	void Fall(UAnimSequence* Seq, float From = 0.f);
	/** A bullet hit him, flying along Dir (in his own frame). */
	void Flinch(UBSAssets* As, bool bCT, bool bHead, const FVector& Dir);
	void Shot() { Recoil = 1.f; }
	void Swing() { SwingT = 0.f; }
	void Toss(UAnimSequence* Seq);
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	TArray<FBSLayer, TInlineAllocator<10>> Layers;
	FBSLayer Over, Kneel, Hurt, Ache;
	float Aim = 0.f, Hips = 0.f, Dip = 0.f, DipV = 0.f, Jolt = 0.f, Recoil = 0.f, SwingT = 9.f, HandK = 0.f, RaiseT = 1.f, Reload = -1.f, Feet = 0.f, Speed = 0.f, FallV = 0.f, Top = 0.f, AirT = 0.f, Clock = 0.f, Nudge = 0.f, Stride = 0.f, Wall = 0.f, Daze = 0.f;
	float Floor[2] = { 0.f, 0.f };
	FVector2f Tilt = FVector2f::ZeroVector, Gain = FVector2f::ZeroVector, JoltDir = FVector2f(-1.f, 0.f), JoltTo = FVector2f(-1.f, 0.f);
	FVector Was = FVector::ZeroVector;
	/** His speed as his legs feel it: a moment behind the real one. */
	FVector2f Pace = FVector2f::ZeroVector;
	int32 Item = -1;
	bool bWasGround = true, bJoltHead = false, bJolt = false, bFast = false, bStep = false, bLimp = false, bNew = true, bGround = true, bTurning = false;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FBSAnimProxy(this); }
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override { delete InProxy; }

private:
	/** Asks for a move this frame, by how much. Everything not asked for fades. */
	FBSLayer* Want(UBSAssets* As, bool bCT, const TCHAR* Name, float W, int32 Gait, bool bLoop = true);
	void Ground(float Dt);
	/** Keeps what the layers point to in memory. */
	UPROPERTY(Transient) TSet<TObjectPtr<UAnimSequence>> Held;
};
