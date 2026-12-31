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
	/** Scars: what is broken stays broken for the whole match. Gaps that start boarded up; across: the boards run along x. */
	bool bScars = false;
	TArray<FDoor> Boards;
	/** How it starts, for a new match. */
	TMap<int32, FPen> PenNew;
	TArray<bool> OpenNew;
	FVector Plant[2] = { FVector::ZeroVector, FVector::ZeroVector };

	TCHAR At(int32 X, int32 Y) const { return Grid.IsValidIndex(Y) && Grid[Y].IsValidIndex(X) ? Grid[Y][X] : TEXT('#'); }
	TCHAR At(const FVector& P) const { return At(FMath::FloorToInt32(P.X / 200.f), FMath::FloorToInt32(P.Y / 200.f)); }
	int32 Cell(const FVector& P) const { return FMath::Clamp(FMath::FloorToInt32(P.Y / 200.f), 0, H - 1) * W + FMath::Clamp(FMath::FloorToInt32(P.X / 200.f), 0, W - 1); }
	FVector Mid(int32 K, float Z = 90.f) const { return FVector((K % W) * 200.f + 100.f, (K / W) * 200.f + 100.f, Z + Lift(K)); }
	/** Raised squares: how high the floor is there, in cm; and the ones that are steps, which are only walked along x. */
	TArray<float> Floor;
	TSet<int32> Steps;
	float Lift(int32 K) const { return Floor.IsValidIndex(K) ? Floor[K] : 0.f; }
	/** Whether a man walks from one square to the one beside it: not up a wall, and onto steps only at their ends. */
	bool Step(int32 A, int32 B) const
	{
		if (!Floor.Num() || (Lift(A) == 0.f && Lift(B) == 0.f)) { return true; }
		if ((Steps.Contains(A) || Steps.Contains(B)) && A / W != B / W) { return false; }
		return FMath::Abs(Lift(A) - Lift(B)) < 130.f;
	}
	/** Ladders: where a man hangs, which way the wall is, how high it goes. */
	struct FLadder { FVector At, To; float Top; };
	TArray<FLadder> Ladders;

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
	/** The fourth bullet opens it, on every machine the same. */
	void DoorShot(const FVector& At);
	TSharedPtr<FBSMap> Map;
	/** A bullet ended here: glass, pots, boxes and lamps give way. Looks and light only, worked out on every machine. */
	void ShotAt(const FVector& At, const FVector& Normal);
	void BlastAt(const FVector& At, float Radius);
	/** Scars: a bullet went into something it can wear down, or a knife did. Only the host decides; the rest hear of it through the game state. */
	void Wear(const FVector& At, int32 Force);
	/** Boards still standing across this short stretch: where to aim to get through. */
	bool Barred(const FVector& From, const FVector& To, FVector& Aim) const;
	/** What a sound has round it here: x a room, y between walls under the sky, z out in the open. They add up to 1. */
	FVector Around(const FVector& P);
	/** A sound that has no straight way to the ear comes round the corner: where it seems to be, and how much it is bent (0 to 1). False: it is heard straight. */
	bool Bend(const FVector& Ear, const FVector& Src, FVector& Out, float& Dull);
	/** This square has boards across it. */
	bool Shut(int32 Cell) const;
	int32 Lost() const { return Done.Num(); }

private:
	struct FFrail { UInstancedStaticMeshComponent* C; int32 I; FTransform T; FVector Mid; float Size; uint8 Kind; int32 Hits, Left; };
	TArray<FFrail> Frail;
	TArray<float> LampFull;
	TArray<TWeakObjectPtr<class UDecalComponent>> Cracks;
	int32 Round = -1;
	/** Scars: covers are the wooden crates of one square, boards a closed gap. Numbers: small things from 0, lamps from 4000, covers from 5000, boards from 6000. */
	struct FCover { int32 Cell = 0; TArray<int32> Boxes; TArray<TPair<UInstancedStaticMeshComponent*, int32>> Of; TArray<FTransform> T; FBox Bound = FBox(ForceInit); int32 Left = 26; UStaticMeshComponent* Rest = nullptr; };
	struct FBoardUp { UStaticMeshComponent* Whole = nullptr; UStaticMeshComponent* Rest = nullptr; UPrimitiveComponent* Block = nullptr; FBox Bound = FBox(ForceInit); int32 Left = 14; int32 Cell = 0; };
	TArray<FCover> Covers;
	TArray<FBoardUp> Closed;
	TArray<class UBoxComponent*> Solid;
	TSet<int32> Done;
	TMap<int32, FVector> Echo;
	TArray<float> WayTo;
	TArray<int32> WayBy;
	TArray<bool> Tall;
	int32 EarAt = -1;
	FString TallOf;
	bool Clear(const FVector& A, const FVector& B) const;
	void Scars();
	void Lose(int32 Id);
	void Apply(int32 Id, bool bLoud);
	void TickScars();
	void Break(FFrail& F, bool bLoud = true);
	void Mend();
	void Shell();
	void Props();
	void Blocks();
	void Light();
	void Weather(const FString& Kind);
	void TickDoors(float Dt);
	struct FLeaf { UStaticMeshComponent* L = nullptr; UStaticMeshComponent* R = nullptr; float T = 0.f, Side = 1.f; bool bOpen = false; int32 Hits = 0; };
	uint8 WasPhase = 0;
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
