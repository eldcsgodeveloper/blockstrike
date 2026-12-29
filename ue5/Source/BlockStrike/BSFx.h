#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BSFx.generated.h"

class UInstancedStaticMeshComponent;
class UPointLightComponent;

/** Everything that flies, burns or smokes: one batch of cards the graphics card moves by itself, as in the browser game. */
UCLASS()
class ABSFx : public AActor
{
	GENERATED_BODY()

public:
	ABSFx();
	static ABSFx* Get(const UObject* Context);
	/** How strong a flash has to be on this map: a dark map's picture is exposed longer. Set when a map is built. */
	static inline float Gain = 1.f;
	/** How fast time runs for whatever is started now: a kill is played back slowly. */
	float Slow = 1.f;
	virtual void Tick(float Dt) override;

	/** How a card looks and moves; lengths in metres, z up. */
	struct FOpt { FLinearColor Col = FLinearColor(0.8f, 0.78f, 0.74f); float Alpha = 1.f, Gravity = 0.f, Drag = 2.f, Heat = 0.f, Stretch = 0.f, Floor = -99.f, Late = 0.f, Rot = -1.f, Spin = 0.f; bool bAdd = false, bThin = false; };
	void Puff(const TCHAR* Tile, const FVector& P, const FVector& V, float Life, float S0, float S1, const FOpt& O);

	void Hit(const FVector& At, const FVector& Normal, uint8 Kind, float Big = 1.f); // 0 stone, 1 wood, 2 metal
	void Blood(const FVector& At, const FVector& Dir, bool bHead);
	void Muzzle(const FVector& At, const FVector& Dir, int32 Gun, bool bOwn);
	void Tracer(const FVector& From, const FVector& To, bool bOwn = false);
	/** A thread of smoke off a hot barrel. */
	void Wisp(const FVector& At, const FVector& V, float K);
	void HeBlast(const FVector& At);
	void FlashPop(const FVector& At);
	void BigBlast(const FVector& At);
	/** Something came apart: 0 cardboard, 1 pottery, 2 lamp, 3 wood, 4 glass. Size 1 is about half a metre. */
	void Shatter(const FVector& At, uint8 Kind, float Size);
	void Case(const FVector& At, const FVector& V, int32 Gun, bool bOwn = false, const FVector& Bore = FVector::ZeroVector);
	/** Shows one of everything for a moment, behind a black screen, so the graphics card has met it all before the first shot. */
	void Light(const FVector& At, float Lumens, float Radius, float Life);
	bool bDry = false;
	/** Scars: bullet holes, blood and scorch marks stay for the whole match. */
	bool bKeep = false;
	TArray<TWeakObjectPtr<class UDecalComponent>> Kept;
	void Rehearse(const FVector& Eye, const FVector& Look);
	void Mark(const TCHAR* Material, const FVector& At, const FVector& Normal, float Size, float Life = 60.f);

private:
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Cards;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Cases; // rifle, sniper, pistol
	UPROPERTY() TObjectPtr<UPointLightComponent> Lamp;
	struct FCase { FVector P, V; FRotator R, S; float T = 9.f, K = 1.f; bool bRest = true; int32 Kind = 0; };
	TArray<FCase> Shells;
	int32 Next = 0, NextCase = 0;
	float LampT = 0.f, LampLife = 1.f, LampK = 0.f;
};
