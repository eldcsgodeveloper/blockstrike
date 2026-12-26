#pragma once
#include "CoreMinimal.h"

class UPhysicsAsset;
class USkeletalMesh;
class USkeletalMeshComponent;

/** A soldier as weight and joints, for when he falls: fifteen parts with the masses of a man and joints that only bend the way his do. */
namespace BSBody
{
	/** Builds the body from the soldier's bones. Keep the result: it is the same for every man with this mesh. */
	UPhysicsAsset* Make(USkeletalMesh* Mesh, UObject* Outer);
	/** Seats every joint where the pose has it right now, so nothing jumps when the weight takes over. */
	void Seat(USkeletalMeshComponent* M);
}
