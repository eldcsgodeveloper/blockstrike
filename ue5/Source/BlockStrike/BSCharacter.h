#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BSGuns.h"
#include "BSCharacter.generated.h"

class ABSDrop;
class UBSRig;
class UCameraComponent;
class UPointLightComponent;
class UStaticMeshComponent;

/** What a bullet went through on its way. */
struct FBSPath
{
	struct FThrough { FVector In, Normal, Out; bool bMetal; };
	TArray<FThrough> Walls;
	FVector End = FVector::ZeroVector, Normal = FVector::UpVector;
	class ABSCharacter* Victim = nullptr;
	int32 Part = 0;
	uint8 Kind = 0;
	float Power = 1.f;
	bool bSolid = false;
};

UCLASS()
class ABSCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ABSCharacter(const FObjectInitializer& Init);

	virtual void Tick(float Dt) override;
	virtual void BeginPlay() override;
	virtual void Landed(const FHitResult& Hit) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

	// the player controller and the bots drive the soldier through these
	void WantFire(bool bOn);
	void PressJump() { JumpAsked = 0.12f; }
	void StartReload();
	void Hurt(float Amount, ABSCharacter* From, bool bHead, int32 Gun = -1, uint8 Flags = 0);

	/** Where a ray meets this man: 0 nothing, 1 body, 2 head, 3 leg. T is the distance. */
	int32 RayHit(const FVector& O, const FVector& D, float Max, float& T) const;
	FVector EyePos() const;
	/** Where he looks: his own mouse, or what the network says. */
	FRotator LookRot() const;
	bool IsCT() const { return Team == 1; }
	bool IsEnemy(const ABSCharacter* Other) const;
	/** The person at this PC sees through his eyes, as himself or while watching. */
	bool IsSeen() const;
	bool IsMine() const { return IsLocallyControlled() && IsPlayerControlled(); }

	UPROPERTY(ReplicatedUsing = OnRep_Team) uint8 Team = 255;
	UPROPERTY(Replicated) float Health = 100.f;
	float SeenHealth = 100.f;
	UPROPERTY(ReplicatedUsing = OnRep_Dead) bool bDead = false;
	UPROPERTY(Replicated) bool bReloading = false;
	/** What is in his hands: an index into BSGuns::List. */
	UPROPERTY(ReplicatedUsing = OnRep_Held) uint8 Held = BSGuns::AK;
	UPROPERTY(Replicated) FVector_NetQuantizeNormal DeathDir = FVector::ForwardVector;
	/** Where the last bullet hit him, and how hard; above 110 is a blast. */
	UPROPERTY(Replicated) FVector_NetQuantize DeathAt = FVector::ZeroVector;
	UPROPERTY(Replicated) uint8 DeathForce = 60;
	float Limp = 0.f, ReloadT = 0.f;
	/** Counts down while the recorded stagger still carries him; then the body goes loose. */
	float LooseIn = -1.f;
	FVector HipWas = FVector::ZeroVector, HipV = FVector::ZeroVector, DeathV = FVector::ZeroVector;
	bool bWasBusy = false;
	FName DeathBone;
	void GoLoose(bool bStaggered);
	/** The rifle laid down beside him and the bomb under his hands. */
	void TickWork(float Dt);
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Charge;
	float LayT = 0.f, WorkT = 0.f, WorkDip = 0.f;
	bool bHands = false, bVeiled = false;
	UPROPERTY(Replicated) bool bHasBomb = false;
	/** The rifle picked up off the ground keeps the finish it had: which one, and what it wears. */
	UPROPERTY(ReplicatedUsing = OnRep_Found) uint8 FoundGun = 255;
	UPROPERTY(ReplicatedUsing = OnRep_Found) FString Found;
	UFUNCTION() void OnRep_Found() { Repaint(); }
	/** The finish on one of his weapons. */
	FString Wears(int32 Item) const;
	/** For tests: he falls as if shot in this bone. */
	void Drop(const FVector& Dir, FName Bone, uint8 Force);
	/** Every machine builds the map for itself, so the floor has no name the others know. A soldier therefore never
	    stands "on" anything as far as the network is concerned; otherwise the host's corrections would be thrown away. */
	using ACharacter::SetBase;
	virtual void SetBase(FMovementBaseInterfaceData* Under, const FName Bone = NAME_None, bool bTell = true) override { Super::SetBase(static_cast<FMovementBaseInterfaceData*>(nullptr), NAME_None, bTell); }
	/** Planting or defusing since this moment of the host's clock; 0 when he isn't. */
	UPROPERTY(Replicated) float UseSince = 0.f;
	/** Test pictures: he works on a bomb that isn't there. */
	bool bPosed = false;
	/** Can't be hurt until then. */
	float SafeUntil = 0.f;
	bool bWantUse = false;
	UFUNCTION(Server, Reliable) void ServerUse(bool bOn);

	const FBSGun& Def() const { return BSGuns::List[FMath::Min<int32>(Held, BSGuns::Num - 1)]; }
	void Equip(int32 Gun);
	void EquipSlot(int32 Slot);
	void NextSlot(int32 Step);
	void Aim();
	void Inspect();
	bool IsKnife() const { return Def().Slot == 3; }
	bool IsNade() const { return Def().Slot == 4; }
	int32 GetMag() const { return Mags[Held]; }
	int32 GetReserve() const { return Reserves[Held]; }
	int32 Rifle = BSGuns::AK, Knife = BSGuns::Karambit, Scope = 0;
	int32 Mags[BSGuns::Num], Reserves[BSGuns::Num];
	/** Grenades left: high explosive, flash, smoke. */
	int32 Nades[3] = { 1, 2, 1 };
	float WantReload = -1.f;
	/** 1 when just hit, gone in under half a second: how much it slows him. */
	float Tag = 0.f;
	float Shot = 0.f, ReloadLeft = 0.f, HitMark = 0.f, HurtFlash = 0.f, Spread = 0.12f, Shake = 0.f, LensNow = 0.f;
	FVector HurtFrom = FVector::ZeroVector;
	bool bHitHead = false;
	/** Extra spread for bots, in degrees. */
	float BotSpread = 0.f;
	/** How much of the gun's climb a bot fails to hold down, 0 to 1. */
	float BotClimb = 0.25f;

	void Blind(float Seconds, float Peak = 1.f);
	/** How long a flash at this spot blinds him, in seconds, and how white it gets: with his back to it he only sees the light. */
	float FlashAmount(const FVector& At, float& Peak) const;
	float BlindLeft = 0.f, BlindFull = 1.f, BlindPeak = 1.f;
	/** How white his view is now, and how far his arm is up. */
	float Glare() const { return BlindLeft <= 0.f ? 0.f : FMath::Clamp(1.15f * BlindLeft / FMath::Max(0.1f, FMath::Min(BlindFull, 1.6f)), 0.f, 1.f) * BlindPeak; }
	float Dazed() const { return bDead || BlindPeak < 0.8f || BlindFull < 0.8f ? 0.f : FMath::Clamp(FMath::Min((BlindFull - BlindLeft) / 0.14f, BlindLeft / 0.4f), 0.f, 1.f); }
	/** What his scope is at, for everybody else. */
	UPROPERTY(Replicated) uint8 Zoomed = 0;
	UFUNCTION(Server, Reliable) void ServerZoom(uint8 Z);
	/** When this life began. */
	float Born = 0.f;
	/** Smoke stands between him and whoever is watching. */
	bool bFogged = false;
	float FogT = 0.f;

	/** The host's throw, for people and bots. */
	UFUNCTION(Server, Reliable) void ServerThrow(uint8 Kind, FVector_NetQuantize10 At, FVector_NetQuantize10 V);
	UFUNCTION(Server, Reliable) void ServerFire(FVector_NetQuantize Start, FVector_NetQuantize End, ABSCharacter* Victim, uint8 Part, uint8 Flags);
	UFUNCTION(NetMulticast, Unreliable) void MultiFire(FVector_NetQuantize Start, FVector_NetQuantize End, FVector_NetQuantizeNormal Normal, uint8 Kind, bool bSolid);
	UFUNCTION(NetMulticast, Unreliable) void MultiHit(FVector_NetQuantize At, FVector_NetQuantizeNormal Dir, bool bHead, ABSCharacter* By);
	UFUNCTION(Server, Reliable) void ServerReload();
	UFUNCTION(Server, Reliable) void ServerEquip(uint8 Index);
	UFUNCTION(NetMulticast, Unreliable) void MultiSwing();
	UFUNCTION(NetMulticast, Unreliable) void MultiToss();
	UFUNCTION(Client, Reliable) void ClientHurt(FVector_NetQuantize From);
	UFUNCTION(Server, Reliable) void ServerPick(ABSDrop* What, uint8 OldGun, uint8 OldMag, uint8 OldReserve);
	UFUNCTION(Client, Reliable) void ClientGive(uint8 Gun, uint8 Mag, uint8 Reserve);
	UFUNCTION(Server, Reliable) void ServerDropRifle(uint8 Mag, uint8 Reserve);
	/** The rifle on the ground that E would pick up. */
	ABSDrop* DropNear() const;
	void Take(ABSDrop* D);
	/** A spot this far in front of him, or as far as the wall lets it be. */
	FVector Before(float Far) const;

	void SetTeam(uint8 T);
	/** Counts his shots, for the kill cam. */
	uint8 ShotCount = 0;
	bool ShotCountSet = false;
	/** Puts the owner's finish on what he holds. */
	void Repaint();
	FBSPath Trace(const FVector& O, const FVector& D, float Max, int32 GunIx, bool bFindMen) const;

	/** One flash behind the curtain, so the first real one costs nothing. */
	void DryShot();
private:
	void Fire();
	bool Pulls(float Now);
	void Nudge(const FBSGun& G);
public:
	void StartThrow(bool bSoft);
private:
	void LetGo();
	FTimerHandle ReloadTimer;
	void Shoot(const FVector& O, const FBSPath& P);
	void TickView(float Dt);
	void TickBody(float Dt);
	void Dress();
	void Swing(bool bHard);
	void ShowHeld();
	void HearShot(const FVector& At, float Own = 1.f);
	void Pattern(float S, float& Pitch, float& Yaw) const;
	FString Surface() const;
	UFUNCTION() void OnRep_Held() { ShowHeld(); }
	UFUNCTION() void OnRep_Team() { Dress(); }
	UFUNCTION() void OnRep_Dead();

	UPROPERTY() TObjectPtr<UCameraComponent> Camera;
	UPROPERTY() TObjectPtr<USceneComponent> View;
	UPROPERTY() TObjectPtr<UBSRig> Rig;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> BodyGun;
	UPROPERTY() TObjectPtr<UPointLightComponent> Flash;

	/** Since when the trigger is held, how many shots this press has fired, and whether a click still waits for its one. */
	float PressAt = -9.f;
	int32 Burst = 0;
	bool bTap = false;
	float AimAt = -9.f;
	bool bFire = false, bTrigger = false, bResume = false, bSoftThrow = false, bWasSeen = false;
	int32 LastSlot = 1, ScopeWas = 0, SwingN = 0;
	float ServerSwing = 0.f, ThrowT = 0.f;
	FVector2D Climb = FVector2D::ZeroVector;
	float NextFire = 0.f, LastShot = -9.f, JumpAsked = 0.f, LandT = -9.f, EyeH = 172.f, Roll = 0.f, RollV = 0.f, Zip = 0.f, Smoke = 0.f, WispT = 0.f, CueT = -1.f, Bob = 0.f, StepT = 0.f, FlashT = 0.f, DeadT = 0.f, ServerNext = 0.f, CaseT = -1.f;
	FVector2D Sway = FVector2D::ZeroVector, SwayV = FVector2D::ZeroVector;
	FVector Drift = FVector::ZeroVector;
	double TailAt = 0.0;
	float LastFeet = 0.f, StepOff = 0.f, Land = 0.f, LandV = 0.f, FallV = 0.f, Stride = 0.f;
	bool bWasOn = true;
	FName CueOf;
	FRotator LastRot = FRotator::ZeroRotator, Punch = FRotator::ZeroRotator;
};
