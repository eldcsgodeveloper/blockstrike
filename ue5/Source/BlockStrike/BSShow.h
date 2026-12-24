#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BSShow.generated.h"

class UPointLightComponent;
class URectLightComponent;
class USceneCaptureComponent2D;
class UStaticMeshComponent;
class UTextureRenderTarget2D;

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
	void Put(int32 Item, const FString& Finish);
	void Turn(const FVector2D& By);
	void Zoom(float By);
	/** How many pixels wide and high it is shown. */
	void Frame(const FIntPoint& Px);
	/** The colour of the wall behind. */
	void Light(const FLinearColor& C) { Goal = C; }
	/** The camera only runs while something on screen is looking. */
	void Look() { Seen = 0.25f; }
	const struct FSlateBrush* Brush() const { return Pic.Get(); }
	virtual void BeginPlay() override;

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Wall;
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> WallPaint;
	UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Camera;
	UPROPERTY() TArray<TObjectPtr<URectLightComponent>> Lamps;
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Film;
	TSharedPtr<struct FSlateBrush> Pic;
	FString Finish_;
	int32 Item_ = -1;
	FQuat Pose = FQuat::Identity;
	FVector Middle = FVector::ZeroVector;
	float Yaw = 0.f, Pitch = 0.f, Idle = 9.f, Seen = 0.f, Near = 1.f, NearGoal = 1.f, YawV = 0.f, Aspect = 2.f;
	FVector Half = FVector(20.f);
	FIntPoint Px_ = FIntPoint(1440, 720);
	FLinearColor Now = FLinearColor(0.1f, 0.1f, 0.09f), Goal = FLinearColor(0.1f, 0.1f, 0.09f);
};
