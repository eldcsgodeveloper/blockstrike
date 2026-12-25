#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BSWorld.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UStaticMeshComponent;

/** One map, read from Content/Data/Maps/<id>.json. Squares are 2 m. */
struct FBSMap
{
	struct FSite { FString Name; FVector2D At; };
	FString Id;
	int32 W = 0, H = 0;
	TArray<FString> Grid;
	TArray<float> Height;
	TArray<FBox> Boxes;
	TArray<FVector> Lamps;
	TArray<FSite> Sites;
	TArray<bool> Open;
	TSharedPtr<class FJsonObject> Json;
	/** Cover that bullets get through: how much of their power is left behind it. */
	struct FPen { float Keep; bool bMetal; };
	TMap<int32, FPen> Pen;
	TArray<FString> Surfs;
	FString Surf;
	/** What the ground is made of here, for footsteps. */
	FString Ground(const FVector& P) const { const int32 C = Cell(P); return Surf.IsValidIndex(C) && Surfs.IsValidIndex(Surf[C] - TEXT('a')) ? Surfs[Surf[C] - TEXT('a')] : FString(TEXT("stone")); }
	/** What the bots know: ways to a site, places to hold and where to look from them. Site 0 is A, 1 is B, 2 the middle. */
	struct FHold { FVector At, Look; };
	TArray<TArray<FVector>> Routes[2];
	TArray<FHold> THold[2], CTHold[3];
	struct FDoor { FVector At; bool bAcross; };
	TArray<FDoor> Doors;
	FVector Plant[2] = { FVector::ZeroVector, FVector::ZeroVector };

	TCHAR At(int32 X, int32 Y) const { return Grid.IsValidIndex(Y) && Grid[Y].IsValidIndex(X) ? Grid[Y][X] : TEXT('#'); }
	TCHAR At(const FVector& P) const { return At(FMath::FloorToInt32(P.X / 200.f), FMath::FloorToInt32(P.Y / 200.f)); }
	int32 Cell(const FVector& P) const { return FMath::Clamp(FMath::FloorToInt32(P.Y / 200.f), 0, H - 1) * W + FMath::Clamp(FMath::FloorToInt32(P.X / 200.f), 0, W - 1); }
	FVector Mid(int32 K, float Z = 90.f) const { return FVector((K % W) * 200.f + 100.f, (K / W) * 200.f + 100.f, Z); }

	static TSharedPtr<FBSMap> Get(const FString& Id);
	struct FEntry { const TCHAR* Id; const TCHAR* Name; bool bBomb; int32 Team; bool bListed; };
	static TArrayView<const FEntry> All();
	/** The four that ranked is played on. */
	static bool IsRanked(const FString& Id);
	static const FEntry* Find(const FString& Id);
};

/** Builds a map on this machine: walls, props, lamps, sky and weather. Nothing here is sent over the network. */
UCLASS()
class ABSWorld : public AActor
{
	GENERATED_BODY()

public:
	ABSWorld();
	void Build(const FString& Id);
	virtual void Tick(float Dt) override;
	/** A door flies open: somebody ran into it, or a blast or bullets did. Side is the way it swings. */
	void OpenDoor(int32 I, float Side, bool bHard);
	void DoorHit(const FVector& At, float Radius);
	TSharedPtr<FBSMap> Map;
	/** A bullet ended here: glass, pots, boxes and lamps give way. Looks and light only, worked out on every machine. */
	void ShotAt(const FVector& At, const FVector& Normal);
	void BlastAt(const FVector& At, float Radius);

private:
	struct FFrail { UInstancedStaticMeshComponent* C; int32 I; FTransform T; FVector Mid; float Size; uint8 Kind; int32 Hits, Left; };
	TArray<FFrail> Frail;
	TArray<float> LampFull;
	TArray<TWeakObjectPtr<class UDecalComponent>> Cracks;
	int32 Round = -1;
	void Break(FFrail& F);
	void Mend();
	void Shell();
	void Props();
	void Blocks();
	void Light();
	void Weather(const FString& Kind);
	void TickDoors(float Dt);
	struct FLeaf { UStaticMeshComponent* L = nullptr; UStaticMeshComponent* R = nullptr; float T = 0.f, Side = 1.f; bool bOpen = false; };
	TArray<FLeaf> Leaves;
	template <class T> T* Add(const TCHAR* Name);

	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> LampLights;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Fall;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Dome;
	UPROPERTY() TObjectPtr<class UAudioComponent> Air;
	float AirK = 0.f, AirNow = 0.f, ThunderT = 15.f;
	/** Steam, chimney smoke, leaking pipes, sparks and drips that belong to the place. */
	struct FVentAt { FName Kind; FVector At; float Every, Size, Next; };
	TArray<FVentAt> Vents;
	/** Lamps that are about to go: which, and until when each is in a bad spell. */
	TArray<TPair<int32, float>> Bad;
	float WispT = 0.f, MoteT = 0.f, Wisp = 0.f, Motes = 0.f;
	bool bLeaves = false;
	void TickAir(float Dt);
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Doors;
};
