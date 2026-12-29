#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BSKillCam.generated.h"

class ABSCharacter;
class UBSRig;
class UCameraComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;

/** How a body lay at one moment. */
struct FBSPose { FTransform At; TArray<FTransform> Bones; };

/** One man, sixty times a second. */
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
	/** Where his eyes were above his feet; 0: not written down. */
	float Eye = 0.f;
	/** From the moment he is hit for the last time: his body as it really fell. */
	TSharedPtr<FBSPose> Pose;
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
	/** A body between two moments of its fall. */
	void Lie(const FBSPose& A, const FBSPose& B, float K);
	bool IsDown() const { return bDown; }
	/** The next picture starts afresh: nothing that differs from the last one has just happened. */
	void Cut() { Shots = -1; bNew = true; }
	/** 0 to 1: how far the picture has closed in, for slow motion. */
	float Close = 0.f;
	UPROPERTY() TObjectPtr<UCameraComponent> Camera;
	/** The opening: his rifle is somewhere out of the picture. */
	bool bBare = false;

private:
	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Body;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Gun;
	UPROPERTY() TObjectPtr<UBSRig> Rig;
	UPROPERTY() TObjectPtr<class UPoseableMeshComponent> Dead;
	const FBSPose* Lain = nullptr;
	int32 Held = -1, Shots = -1, RigHeld = -1;
	bool bNew = true;
	bool bDown = false, bLaid = false;
	float Laid = 0.f;
	float StepT = 0.f;
	float Eye = 172.f, ReloadT = 0.f, BusyT = 0.f, DownT = 0.f;
};

/** Records everybody and plays the last kills of a round back, each through the eyes of the man who made it, the very last one slowly. Every machine does it for itself. */
UCLASS()
class ABSKillCam : public AActor
{
	GENERATED_BODY()

public:
	ABSKillCam();
	static ABSKillCam* Get(const UObject* Context);
	virtual void Tick(float Dt) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	/** The round is over: show the last kills. */
	void Play();
	/** Seconds until it is through, 0 if nothing is coming. */
	float Left() const { return bWait ? WaitT + Long : 0.f; }
	void Kill(ABSCharacter* By, ABSCharacter* Victim, bool bHead = false, int32 With = 0);
	/** The best stretch of the match by one man, shown at the end of it. Seconds it takes, 0 if there is none. */
	float Length() const;
	bool Skip() { if (bOn) { Stop(); return true; } return false; }
	bool bBest = false;
	/** What it is about: how many, and how far through. */
	int32 BestKills() const { return Best.Kills.Num(); }
	float Part() const { return Long > 0.f ? FMath::Clamp(Ran / Long, 0.f, 1.f) : 0.f; }
	/** The one that ended the round, and how black the picture is between two of them. */
	bool bLast = false;
	float Black = 0.f;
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
	using FTape = TArray<TSharedPtr<FSnap>>;
	FTape Tape;
	struct FEvent { float T; ENote What; FVector At; uint32 By; bool bHead; };
	struct FKill { float T; uint32 Id; float Worth; bool bHead; FString Name; uint8 Team; bool bCut = false; };
	/** One run through one man's eyes, with the kills in it. */
	struct FShot { float From = 0.f, To = 0.f; uint32 Id = 0; FString Name; uint8 Team = 0; TArray<float> Kills; bool bLast = false; };
	struct FClip { float From = 0.f, To = 0.f; FTape Tape; TArray<FEvent> Events; };
	struct FPlay { FTape Tape; TArray<FEvent> Events; TArray<float> Kills; uint32 Id = 0; FString Name; uint8 Team = 0; float Score = 0.f; };
	FPlay Best;
	TArray<FKill> Kills;
	uint32 StarId = 0;
	float JudgeAt = -1.f, DoneT = 0.f;
	/** What is being shown, and how much of it has been. */
	FTape Reel;
	TArray<FEvent> Sounds;
	TArray<FShot> Shots;
	TArray<FClip> Clips;
	int32 ShotN = 0, Snap = 0;
	float Long = 0.f, Ran = 0.f;
	TArray<uint32> Warm;
	struct FDown { float T = 0.f; TSharedPtr<FBSPose> Pose; };
	TMap<uint32, FDown> Downs;
	float Rough = 0.f, RoughWas = 0.f, Worst = 0.f;
	int32 Frames = 0;
	FVector2f YawWas = FVector2f::ZeroVector, YawWas2 = FVector2f::ZeroVector;
	void Record(float Now, const class ABSGameState* Gs);
	void CutClips(float Now, bool bAll);
	void Plan();
	static TArray<FShot> Edit(const FPlay& B);
	static float Rate(const FShot& S, float T, float* Slow = nullptr);
	static float Runs(const TArray<FShot>& L);
	void Begin(int32 N);
	void Show(float Dt, const class ABSGameState* Gs, APlayerController* Pc);
	ABSPuppet* Stand(uint32 Id);
	bool bShown = false;
	/** Is what the last killer has just done the best yet? */
	void Judge();
	TArray<TWeakObjectPtr<ABSCharacter>> Hidden;
	TArray<FEvent> Events;
	TMap<uint32, TWeakObjectPtr<ABSPuppet>> Men;
	TWeakObjectPtr<ABSCharacter> Star;
	TWeakObjectPtr<AActor> Before;
	float LastKill = -99.f, NextSnap = 0.f, NextWrite = 0.f, At = 0.f, WaitT = 0.f;
	bool bOn = false, bWait = false;
};
