#pragma once

#include "CoreMinimal.h"

class USkeletalMeshComponent;

/** Bullets against the soldier that is drawn: his own surface, cut up by bone (tools/bake_hits.py), carried along by the living bones. */
namespace BSHits
{
	/** Where a ray enters him, in cm along it. Returns 0 for a miss, 1 body, 2 head, 3 leg. */
	int32 Ray(const USkeletalMeshComponent* M, bool bCT, const FVector& O, const FVector& D, float Max, float& T, FName* Bone = nullptr);
	/** A test: the shape as lines. */
	void Draw(const USkeletalMeshComponent* M, bool bCT, float For);
	void Warm();
}
