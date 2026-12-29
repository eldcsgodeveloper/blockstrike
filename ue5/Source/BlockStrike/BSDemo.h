#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BSKillCam.h"
#include "BSDemo.generated.h"

class ABSGameState;
struct FBSMap;

/** A whole match, twenty pictures a second: where everybody stood, where he looked, what he did. Every machine writes its own. */
struct FBSDemo
{
	struct FMan { FString Name; bool bBot = false; };
	/** Bits: 1 crouched, 2 dead, 4 on the ground, 8 reloading, 16 hands busy, 32 and 64 the scope, 128 CT. */
	struct FMove { uint8 Who = 0, Held = 0, Bits = 0, Shots = 0, Fin = 0, Glare = 0; int16 X = 0, Y = 0, Z = 0, Yaw = 0, Pitch = 0; };
	struct FSnap { float T = 0.f; TArray<FMove> Men; };
	struct FEvent { float T = 0.f; uint8 What = 0, By = 255; bool bHead = false; FVector3f At = FVector3f::ZeroVector; };
	struct FKill { float T = 0.f; uint8 By = 0, Man = 0, Gun = 0, Team = 0; bool bHead = false; };
	struct FRound { float From = 0.f, To = 0.f, Planted = 0.f; uint8 Won = 255, T = 0, CT = 0; FVector3f Bomb = FVector3f::ZeroVector; };
	FString Map, Version;
	int64 At = 0;
	TArray<FMan> Men;
	TArray<FString> Fins;
	TArray<FSnap> Snaps;
	TArray<FEvent> Events;
	TArray<FKill> Kills;
	TArray<FRound> Rounds;

	bool Save(const FString& File) const;
	bool Load(const FString& File);
	/** The folder they are kept in, and the one of a match that ended about then; empty: there is none. */
	static FString Dir();
	static FString Find(const FString& Map, int64 When);
	/** What bots make of it: where people shoot from, where they go and when. */
	void Teach(const FBSMap& M, class FBSRivals& R) const;

private:
	void Turn(FArchive& A);
};

/** Fed by the kill cam's own tape. */
class FBSScribe
{
public:
	void Snap(const struct FBSKillSnap& S, const ABSGameState* Gs);
	void Note(uint8 What, const FVector& At, uint32 By, bool bHead, float T);
	void Kill(uint32 By, uint32 Man, uint8 Gun, uint8 Team, bool bHead, float T);
	/** Every frame: rounds begin and end, and the match does. */
	void Watch(const UObject* Context, const ABSGameState* Gs);
	void Close(const UObject* Context);

private:
	int32 Of(uint32 Id) const { const uint8* I = Slots.Find(Id); return I ? *I : 255; }
	TUniquePtr<FBSDemo> D;
	TMap<uint32, uint8> Slots;
	uint8 Was = 255;
	int32 WasT = 0, WasCT = 0;
};

/** Plays a recorded match back. */
UCLASS()
class ABSCinema : public AActor
{
	GENERATED_BODY()

public:
	ABSCinema();
	static ABSCinema* Get(const UObject* Context, bool bMake = false);
	virtual void Tick(float Dt) override;
	/** Keys and mouse. */
	void Control(class ABSPlayerController* Pc, float Dt);
	bool Open(const FString& File);
	void Seek(float To);
	FBSDemo D;
	float At = 0.f, Rate = 1.f;
	bool bPause = false, bFree = false;
	int32 Round = 0, Star = -1;
	const FBSDemo::FMove* Now(int32 Who) const;
	/** Of the one being watched, for the picture. */
	uint8 Scope = 0;
	float Glare = 0.f;

private:
	void Step(int32 Dir);
	void Clear();
	int32 Snap = 0;
	TMap<int32, TWeakObjectPtr<ABSPuppet>> Men;
	TArray<TWeakObjectPtr<AActor>> Things;
	UPROPERTY() TObjectPtr<class ACameraActor> Fly;
	TWeakObjectPtr<class ABSBomb> Bomb;
	bool bBoom = false;
};
