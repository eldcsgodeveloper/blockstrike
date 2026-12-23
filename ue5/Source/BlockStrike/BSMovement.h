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
	virtual void CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration) override;
};
