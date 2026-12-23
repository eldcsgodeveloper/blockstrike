#include "BSMovement.h"
#include "GameFramework/Character.h"

namespace MV
{
	// the browser game's numbers, in centimetres
	constexpr float Accel = 5.5f, AirAccel = 12.f, Friction = 5.2f, Stop = 224.f, AirWish = 84.f, Push = 440.f, Cap = 1.2f;
}

UBSMovement::UBSMovement()
{
	GravityScale = 2000.f / 980.f;
	JumpZVelocity = 650.f;
	MaxWalkSpeed = 600.f;
	MaxWalkSpeedCrouched = 204.f;
	MaxAcceleration = 2048.f;
	AirControl = 1.f;
	AirControlBoostMultiplier = 0.f;
	FallingLateralFriction = 0.f;
	MaxStepHeight = 38.f;
	SetWalkableFloorAngle(46.f);
	SetCrouchedHalfHeight(62.f);
	NavAgentProps.bCanCrouch = true;
	bCanWalkOffLedgesWhenCrouching = true;
}

void UBSMovement::CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration)
{
	const bool bOurs = HasValidData() && !HasAnimRootMotion() && DeltaTime >= MIN_TICK_TIME && (IsMovingOnGround() || IsFalling());
	if (!bOurs)
	{
		Super::CalcVelocity(DeltaTime, Friction, bFluid, BrakingDeceleration);
		return;
	}
	if (CharacterOwner->GetLocalRole() == ROLE_SimulatedProxy)
	{
		return;
	}

	FVector V(Velocity.X, Velocity.Y, 0.f);
	const FVector A(Acceleration.X, Acceleration.Y, 0.f);
	const FVector Dir = A.GetSafeNormal();
	const float Top = GetMaxSpeed();
	const float Wish = Top * FMath::Clamp(float(A.Size()) / FMath::Max(GetMaxAcceleration(), 1.f), 0.f, 1.f);

	if (IsMovingOnGround())
	{
		const float Speed = V.Size();
		if (Speed < 1.f)
		{
			V = FVector::ZeroVector;
		}
		else
		{
			const float Drop = FMath::Max(Speed, MV::Stop) * MV::Friction * DeltaTime;
			V *= FMath::Max(Speed - Drop, 0.f) / Speed;
		}
		const float Add = Wish - (V | Dir);
		if (Add > 0.f && !Dir.IsZero())
		{
			V += Dir * FMath::Min(MV::Accel * FMath::Max(Wish, MV::Push) * DeltaTime, Add);
		}
	}
	else
	{
		const float Add = FMath::Min(Wish, MV::AirWish) - (V | Dir);
		if (Add > 0.f && !Dir.IsZero())
		{
			V += Dir * FMath::Min(MV::AirAccel * Wish * DeltaTime, Add);
		}
		V = V.GetClampedToMaxSize(MaxWalkSpeed * MV::Cap);
	}
	Velocity.X = V.X;
	Velocity.Y = V.Y;
}
