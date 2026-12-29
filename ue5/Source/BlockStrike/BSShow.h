#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BSShow.generated.h"

class UPointLightComponent;
class URectLightComponent;
class USceneCaptureComponent2D;
class UStaticMeshComponent;
class UTextureRenderTarget2D;
class UMaterialInstanceDynamic;

/** A small photo studio far below the map: one weapon under lamps, filmed for the menu. Drag to turn it. */
UCLASS()
class ABSShow : public AActor
{
	GENERATED_BODY()

public:
	ABSShow();
	static ABSShow* Get(const UObject* Context);
	virtual void Tick(float Dt) override;
	/** Item is a number from BSGuns; an empty finish shows it as issued. */
	void Put(int32 Item, const FString& Finish, const TArray<FString>& Four = TArray<FString>());
	TArray<FString> Four_;
	void Turn(const FVector2D& By);
	/** At: where the mouse is, -1 to 1 from the left and from the top. */
	void Zoom(float By, const FVector2D& At = FVector2D::ZeroVector);
	/** Moves the view along the weapon. */
	void Slide(const FVector2D& By);
	/** Back to the whole weapon, side on. */
	void Rest();
	/** How many pixels wide and high it is shown. */
	void Frame(const FIntPoint& Px);
	/** The colour of the wall behind. */
	void Light(const FLinearColor& C) { Goal = C; }
	/** The camera only runs while something on screen is looking. */
	void Look() { Seen = 0.25f; }
	/** Sets the case on the stage, shut, over whatever Put() has just laid in it. bBare: nothing. */
	bool Crate(const FLinearColor& Shell, const FLinearColor& Trim, bool bBare = false);
	/** The same in the colours of one collection. */
	bool CrateFor(const FString& Case, bool bBare);
	/** Where its opening has got to: seconds since the start, when the lid flies up, the step of the light (-1 before the first) and how long ago that step came. */
	void CrateAt(float T, float End, int32 Climb, float Since);
	/** The light in it goes out for a moment, 0 to 1: what comes next is worth holding one's breath for. */
	float Hush = 0.f;
	/** Takes it off the stage. */
	void CrateAway();
	const struct FSlateBrush* Brush() const { return Pic.Get(); }
	virtual void BeginPlay() override;
	/** For the menu's cards: what is on show, without the wall, on a clear ground, 640 by 320, as a PNG file. Call Sit() some frames before. */
	void Sit();
	bool Photo(const FString& File);

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Wall;
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> WallPaint;
	UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Camera;
	UPROPERTY() TArray<TObjectPtr<URectLightComponent>> Lamps;
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Film;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Base;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Lid;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Latch[2];
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Rays;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Floor;
	UPROPERTY() TObjectPtr<UPointLightComponent> Inside;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> ShellPaint;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> TrimPaint;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> RayPaint;
	TArray<float> Bright;
	bool bCrate = false, bEmpty = false;
	float CrT = 0.f, CrEnd = 9.f, CrSince = 9.f, LidA = 0.f, Leak = 0.f, Push = 0.f;
	int32 CrClimb = -1;
	void CrateTick(float Dt);
	void CrateShow(bool bShow);
	TSharedPtr<struct FSlateBrush> Pic;
	FString Finish_;
	int32 Item_ = -1;
	FQuat Pose = FQuat::Identity;
	FVector Middle = FVector::ZeroVector;
	float Yaw = 0.f, Pitch = 0.f, Idle = 9.f, Seen = 0.f, Near = 1.f, NearGoal = 1.f, YawV = 0.f, Aspect = 2.f;
	FVector Half = FVector(20.f);
	FVector2D Pan = FVector2D::ZeroVector, PanGoal = FVector2D::ZeroVector;
	bool bTouched = false, bCard = false;
	float Reach() const;
	FIntPoint Px_ = FIntPoint(1440, 720);
	FLinearColor Now = FLinearColor(0.1f, 0.1f, 0.09f), Goal = FLinearColor(0.1f, 0.1f, 0.09f);
};
