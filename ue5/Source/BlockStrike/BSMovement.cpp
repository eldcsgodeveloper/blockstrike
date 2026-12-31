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
	MaxFlySpeed = 600.f;
	SetWalkableFloorAngle(46.f);
	SetCrouchedHalfHeight(62.f);
	NavAgentProps.bCanCrouch = true;
	bCanWalkOffLedgesWhenCrouching = true;
}

TArray<UBSMovement::FLadder> UBSMovement::Ladders;

/** The one he is at, if any, and how high his feet are. */
const UBSMovement::FLadder* UBSMovement::Ladder(float& Feet) const
{
	if (!Ladders.Num() || !HasValidData()) { return nullptr; }
	const FVector P = UpdatedComponent->GetComponentLocation();
	Feet = float(P.Z) - CharacterOwner->GetSimpleCollisionHalfHeight();
	for (const FLadder& L : Ladders)
	{
		const FVector D(P.X - L.At.X, P.Y - L.At.Y, 0.f);
		const float In = float(D | L.To), Off = FMath::Abs(float(D.X * L.To.Y - D.Y * L.To.X));
		// at the top the zone reaches over the edge, so that he is carried onto the floor
		if (Off < 46.f && In > -62.f && In < (Feet > L.Top - 12.f ? 62.f : 40.f) && Feet < L.Top + 14.f && Feet > -20.f) { return &L; }
	}
	return nullptr;
}

/** Onto a ladder: walking into it, or passing it slowly in the air. Off it: a jump, the bottom, the top. */
void UBSMovement::UpdateCharacterStateBeforeMovement(float DeltaSeconds)
{
	Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);
	if (!HasValidData() || CharacterOwner->GetLocalRole() == ROLE_SimulatedProxy) { return; }
	float Feet = 0.f;
	const FLadder* L = Ladder(Feet);
	const FVector A(Acceleration.X, Acceleration.Y, 0.f);
	const float In = L ? float(A.GetSafeNormal() | L->To) : 0.f;
	if (IsClimbing())
	{
		if (!L) { SetMovementMode(MOVE_Falling); }
		else if (CharacterOwner->bPressedJump)
		{
			SetMovementMode(MOVE_Falling);
			Velocity = L->To * -300.f + FVector(0.f, 0.f, 120.f);
		}
		else if (Feet < 4.f && In < -0.2f) { SetMovementMode(MOVE_Walking); }
		return;
	}
	if (!L || Feet > L->Top - 6.f) { return; }
	if ((IsMovingOnGround() && In > 0.4f) || (IsFalling() && float(Velocity | L->To) > -260.f && (In > 0.2f || Feet > 60.f)))
	{
		SetMovementMode(MOVE_Flying);
		Velocity = FVector::ZeroVector;
	}
}

void UBSMovement::CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration)
{
	const bool bOurs = HasValidData() && !HasAnimRootMotion() && DeltaTime >= MIN_TICK_TIME && (IsMovingOnGround() || IsFalling());
	if (IsClimbing() && HasValidData() && CharacterOwner->GetLocalRole() != ROLE_SimulatedProxy)
	{
		float Feet = 0.f;
		if (const FLadder* L = Ladder(Feet))
		{
			const FVector A = FVector(Acceleration.X, Acceleration.Y, 0.f) / FMath::Max(GetMaxAcceleration(), 1.f), Side(-L->To.Y, L->To.X, 0.f);
			const float In = float(A | L->To), K = IsCrouching() ? 0.5f : 1.f;
			// forwards is where he looks: down only if he looks well down
			const float Up = In * (FRotator::NormalizeAxis(CharacterOwner->GetControlRotation().Pitch) < -38.f && Feet < L->Top - 8.f ? -1.f : 1.f);
			Velocity = Side * (float(A | Side) * 130.f * K) + L->To * (In > 0.1f ? 60.f : 0.f);
			Velocity.Z = Up * 285.f * K;
			if (Feet > L->Top - 8.f && In > 0.f) { Velocity = L->To * 260.f + FVector(0.f, 0.f, Feet < L->Top + 5.f ? 150.f : 0.f); }
		}
		return;
	}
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
