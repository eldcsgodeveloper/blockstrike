#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "BSMovement.generated.h"

/** The same ground and air movement as the browser game: Source-style acceleration and friction, so hops keep their speed. */
UCLASS()
class UBSMovement : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UBSMovement();
	/** The ladders of this map; both machines have the same, so a climb is worked out alike on each. */
	struct FLadder { FVector At, To; float Top; };
	static TArray<FLadder> Ladders;
	bool IsClimbing() const { return MovementMode == MOVE_Flying; }
	virtual void UpdateCharacterStateBeforeMovement(float DeltaSeconds) override;
	virtual void CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration) override;

private:
	const FLadder* Ladder(float& Feet) const;
};
