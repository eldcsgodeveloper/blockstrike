#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BSNade.generated.h"

class ABSCharacter;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UStaticMeshComponent;

/** A grenade in flight. Every machine works out the same bounces from the same throw; the host decides what it does. */
UCLASS()
class ABSNade : public AActor
{
	GENERATED_BODY()

public:
	ABSNade();
	static void Throw(ABSCharacter* By, int32 Kind, const FVector& At, const FVector& V);
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

	UPROPERTY(Replicated) uint8 Kind = 0; // a number from BSGuns: HE, Flash or Smoke
	UPROPERTY(Replicated) FVector_NetQuantize10 Start = FVector::ZeroVector;
	UPROPERTY(Replicated) FVector_NetQuantize10 Speed = FVector::ZeroVector;

private:
	void Go();
	UFUNCTION(NetMulticast, Reliable) void MultiPop(FVector_NetQuantize10 At);
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
	TWeakObjectPtr<ABSCharacter> Owner_;
	FVector P = FVector::ZeroVector, V = FVector::ZeroVector;
	float T = 0.f;
	bool bFloor = false, bDone = false;
	uint8 OwnerTeam = 255;
};

/** A smoke cloud: it fills the space it is in, half a metre at a time, and stops at walls. */
UCLASS()
class ABSSmoke : public AActor
{
	GENERATED_BODY()

public:
	ABSSmoke();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	/** Is there about a metre of thick smoke between two points? */
	static bool Hides(const UWorld* W, const FVector& A, const FVector& B);
	/** Nothing of a man standing at P, half his height H, can be seen from A. */
	static bool Veils(const UWorld* W, const FVector& A, const FVector& P, float H);
	/** How thick it is right here, 0 to 1. */
	static float Fog(const UWorld* W, const FVector& P);
	/** A bullet clears a tunnel for a moment. */
	static void Carve(const UWorld* W, const FVector& A, const FVector& B, float R);

private:
	struct FCell { FVector P; float T0, Hole, Shade; };
	float Level(const FCell& C) const;
	float Thick(const FVector& P) const;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Cards;
	TArray<FCell> Cells;
	TArray<int16> Grid;
	FVector Base = FVector::ZeroVector;
	float Age = 0.f, DrawT = 0.f;
};

/** The bomb, on the ground: dropped, planted, or gone. Whoever carries it is known to the host's game state. */
UCLASS()
class ABSBomb : public AActor
{
	GENERATED_BODY()

public:
	ABSBomb();
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	UPROPERTY(Replicated) bool bPlanted = false;
	UPROPERTY(Replicated) float BlowsAt = 0.f;
	UFUNCTION(NetMulticast, Reliable) void MultiBoom();
	UFUNCTION(NetMulticast, Unreliable) void MultiSound(const FString& Name);
	/** Whoever works on it has it in his hands: he doesn't see it a second time on the ground. */
	void Veil(bool bOn);

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY() TObjectPtr<UPointLightComponent> Led;
	float BeepT = 0.f;
	bool bGone = false;
};

/** A rifle on the ground. */
UCLASS()
class ABSDrop : public AActor
{
	GENERATED_BODY()

public:
	ABSDrop();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	UPROPERTY(Replicated) uint8 Gun = 0;
	UPROPERTY(Replicated) uint8 Mag = 30;
	UPROPERTY(Replicated) uint8 Reserve = 90;
	UPROPERTY(Replicated) FString Skin;

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
	float Vz = 60.f;
	bool bRest = false, bSet = false;
};
