#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "BSRig.generated.h"

class UPoseableMeshComponent;
class UStaticMeshComponent;

/** Where bullets leave a gun and cases fly out of it, in the space of its first part or of the TP_ model. */
struct FBSPort { FVector Tip = FVector::ZeroVector, Dir = FVector::ForwardVector, Port = FVector::ZeroVector, Side = FVector::RightVector, Up = FVector::UpVector; float Bolt = 0.f; };

/** First-person hands and weapon. Every move was recorded from the browser game (Content/Data/VM) at 30 frames a second. */
UCLASS()
class UBSRig : public USceneComponent
{
	GENERATED_BODY()

public:
	/** Both hands on the bomb instead of on a weapon: the moves "plant" and "defuse". */
	static constexpr int32 Work = 1000;
	void Hold(int32 Item, bool bCT);
	/** Reads every recorded move in the background. */
	static void Warm();
	void Play(FName Clip, float Rate = 1.f);
	/** Lets go of a move that may be cut short (looking the weapon over, the end of drawing it). */
	void Stop();
	void Step(float Dt);
	void Show(bool bOn);
	void Paint(const FString& Finish);
	void Stick(const TArray<FString>& Four);
	TArray<FString> Stuck;
	void Glove(const FString& Finish);
	/** Some finishes grow with the kills their owner has in this match. */
	void Count(int32 Kills);
	bool Has(FName Clip) const;
	bool Busy() const { return !Now.IsNone(); }
	float At() const { return T; }
	FName Clip() const { return Now; }
	int32 Item = -1;
	/** Null for things that don't shoot. */
	static const FBSPort* Ports(int32 Item, bool bFirst);
	/** One shot: the flash at the barrel, the bolt, the shock through the hands. */
	void Shoot(const class UCameraComponent* Eye = nullptr, const FVector& Bullet = FVector::ZeroVector);
	/** The slide stays back on an empty pistol. */
	void Open(bool bOn) { bOpen = bOn; }
	/** The barrel's end or the ejection port as it is drawn on screen, but in the world: hands and gun are drawn small and with their own lens. */
	bool Where(const class UCameraComponent* Eye, bool bPort, FVector& At, FVector& Dir) const;
	/** The kick of the gun: how far it is pushed and turned right now, for whoever moves the view. */
	FVector Push = FVector::ZeroVector;
	FRotator Twist = FRotator::ZeroRotator;

private:
	struct FClip { int32 Frames = 0; TArray<FVector3f> Scale; TArray<FVector3f> Pos; TArray<FQuat4f> Rot; TArray<FVector3f> PPos; TArray<FQuat4f> PRot; TArray<uint8> PVis; };
	struct FSet { TArray<FString> Parts; TMap<FName, FClip> Clips; float Size = 1.f; };
	static TSharedPtr<FSet> Load(int32 Item);
	static TArray<FName> Bones;
	static TSet<FString>& Seen();
	void Dress();
	void Pose(const FClip& C, float Frame, float Mix);

	UPROPERTY() TObjectPtr<UPoseableMeshComponent> Arms;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Parts;
	TSharedPtr<FSet> Set;
	TArray<int32> Map; // recorded bone -> bone of the mesh
	TArray<FTransform> From, FromP; // the pose a new move starts from
	FName Now;
	FString Worn, Gloves;
	float T = 0.f, Speed = 1.f, Blend = 0.f;
	/** The next pose grows out of the one that is on now. */
	void Keep();
	bool bSide = false, bShown = true;
	int32 Counted = -1, LateSeen = 0;
	/** The arms in new gloves, kept aside until they can be drawn. */
	UPROPERTY() TObjectPtr<UPoseableMeshComponent> Fitting;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Fires;
	UPROPERTY() TArray<TObjectPtr<class UMaterialInstanceDynamic>> FirePaint;
	FVector PushV = FVector::ZeroVector, TwistV = FVector::ZeroVector, TwistP = FVector::ZeroVector;
	float FireT = 9.f, FireLen = 0.05f, Slide = 0.f, Heat = 0.f;
	bool bOpen = false;
	/** Turns hands and gun so that the barrel looks where the bullets go. */
	FTransform Align;
};
