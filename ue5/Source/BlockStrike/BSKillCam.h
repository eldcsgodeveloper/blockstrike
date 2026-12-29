#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BSKillCam.generated.h"

class ABSCharacter;
class UBSRig;
class UCameraComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;

/** One man, twenty times a second. */
struct FBSMan
{
	TWeakObjectPtr<ABSCharacter> Who;
	/** Who he was, also when he is long gone. */
	uint32 Id = 0;
	FVector P = FVector::ZeroVector;
	FRotator Look = FRotator::ZeroRotator;
	uint8 Held = 0, Team = 0, Shots = 0, Scope = 0;
	float Glare = 0.f, Daze = 0.f;
	bool bCrouch = false, bDead = false, bGround = true, bReload = false, bBusy = false;
	FString Finish;
};

struct FBSKillSnap { float T; TArray<FBSMan> Men; };

/** A stand-in that repeats what somebody did. */
UCLASS()
class ABSPuppet : public AActor
{
	GENERATED_BODY()

public:
	ABSPuppet();
	void Set(const FBSMan& M, const FVector& Velocity, float Dt, bool bEyes);
	UPROPERTY() TObjectPtr<UCameraComponent> Camera;
	/** The opening: his rifle is somewhere out of the picture. */
	bool bBare = false;

private:
	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Body;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Gun;
	UPROPERTY() TObjectPtr<UBSRig> Rig;
	int32 Held = -1, Shots = -1;
	bool bDown = false, bLaid = false;
	float Laid = 0.f;
	float StepT = 0.f;
	float Eye = 172.f, ReloadT = 0.f, BusyT = 0.f, DownT = 0.f;
};

/** Records everybody and plays the last kill of a round back through the killer's eyes. Every machine does it for itself. */
UCLASS()
class ABSKillCam : public AActor
{
	GENERATED_BODY()

public:
	ABSKillCam();
	static ABSKillCam* Get(const UObject* Context);
	virtual void Tick(float Dt) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	/** The round is over: show the last kill if there was one a moment ago. */
	void Play();
	void Kill(ABSCharacter* By, ABSCharacter* Victim, bool bHead = false, int32 With = 0);
	/** The best stretch of the match by one man, shown at the end of it. Seconds it takes, 0 if there is none. */
	float Length() const;
	void Skip() { if (bOn && bBest) { Stop(); } }
	bool bBest = false;
	/** What it is about: how many, and how far through. */
	int32 BestKills() const { return Best.Kills.Num(); }
	float Part() const { return Until > Start ? FMath::Clamp((At - Start) / (Until - Start), 0.f, 1.f) : 0.f; }
	bool IsOn() const { return bOn; }
	/** Things that happen once: a hit, a grenade going off. They come back in the replay at their moment. */
	enum ENote : uint8 { Hit, Pop, He, Smoke };
	void Note(ENote What, const FVector& At, ABSCharacter* By = nullptr, bool bHead = false);
	/** What the killer sees at this moment of the tape. */
	uint8 Scope = 0;
	float Glare = 0.f, Mark = 0.f;
	bool bMarkHead = false;
	FString Killer;
	uint8 KillerTeam = 0;

private:
	void Stop();
	using FSnap = FBSKillSnap;
	/** Writes the whole match down as well. */
	TSharedPtr<class FBSScribe> Scribe;
	TArray<FSnap> Tape;
	struct FEvent { float T; ENote What; FVector At; uint32 By; bool bHead; };
	struct FKill { float T; uint32 Id; float Worth; };
	struct FPlay { TArray<FSnap> Tape; TArray<FEvent> Events; TArray<float> Kills; uint32 Id = 0; FString Name; uint8 Team = 0; float Score = 0.f; };
	FPlay Best;
	TArray<FKill> Kills;
	uint32 StarId = 0;
	float Start = 0.f, JudgeAt = -1.f, DoneT = 0.f;
	bool bShown = false;
	/** Is what the last killer has just done the best yet? */
	void Judge();
	TArray<TWeakObjectPtr<ABSCharacter>> Hidden;
	TArray<FEvent> Events;
	/** The last kill of this round, kept for when the round goes on for a while and ends with the bomb. */
	TArray<FSnap> KeptTape;
	TArray<FEvent> KeptEvents;
	bool bKeep = false;
	TMap<uint32, TWeakObjectPtr<ABSPuppet>> Men;
	TWeakObjectPtr<ABSCharacter> Star;
	TWeakObjectPtr<AActor> Before;
	float LastKill = -99.f, NextSnap = 0.f, At = 0.f, Until = 0.f, WaitT = 0.f;
	bool bOn = false, bWait = false;
};
