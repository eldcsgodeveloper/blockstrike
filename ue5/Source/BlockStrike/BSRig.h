#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "BSRig.generated.h"

class UPoseableMeshComponent;
class UStaticMeshComponent;

/** First-person hands and weapon. Every move was recorded from the browser game (Content/Data/VM) at 30 frames a second. */
UCLASS()
class UBSRig : public USceneComponent
{
	GENERATED_BODY()

public:
	void Hold(int32 Item, bool bCT);
	/** Reads every recorded move in the background. */
	static void Warm();
	void Play(FName Clip, float Rate = 1.f);
	void Step(float Dt);
	void Show(bool bOn);
	void Paint(const FString& Finish);
	void Glove(const FString& Finish);
	/** Some finishes grow with the kills their owner has in this match. */
	void Count(int32 Kills);
	bool Has(FName Clip) const;
	bool Busy() const { return !Now.IsNone(); }
	float At() const { return T; }
	FName Clip() const { return Now; }
	int32 Item = -1;

private:
	struct FClip { int32 Frames = 0; TArray<FVector3f> Scale; TArray<FVector3f> Pos; TArray<FQuat4f> Rot; TArray<FVector3f> PPos; TArray<FQuat4f> PRot; TArray<uint8> PVis; };
	struct FSet { TArray<FString> Parts; TMap<FName, FClip> Clips; };
	static TSharedPtr<FSet> Load(int32 Item);
	static TArray<FName> Bones;
	void Pose(const FClip& C, float Frame, float Mix);

	UPROPERTY() TObjectPtr<UPoseableMeshComponent> Arms;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Parts;
	TSharedPtr<FSet> Set;
	TArray<int32> Map; // recorded bone -> bone of the mesh
	TArray<FTransform> From; // the pose a new move starts from
	FName Now;
	FString Worn, Gloves;
	float T = 0.f, Speed = 1.f, Blend = 0.f;
	bool bSide = false, bShown = true;
	int32 Counted = -1;
};
