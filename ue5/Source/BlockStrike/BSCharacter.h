#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BSGuns.h"
#include "BSCharacter.generated.h"

class UCameraComponent;
class UPointLightComponent;
class UStaticMeshComponent;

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
	void WantFire(bool bOn) { bTrigger = bTrigger || (bOn && !bFire); bFire = bOn; if (!bOn) { bTrigger = false; } }
	void PressJump() { JumpAsked = 0.12f; }
	void StartReload();
	void Hurt(float Amount, ABSCharacter* From, bool bHead);

	/** Where a ray meets this man: 0 nothing, 1 body, 2 head, 3 leg. T is the distance. */
	int32 RayHit(const FVector& O, const FVector& D, float Max, float& T) const;
	FVector EyePos() const;
	bool IsCT() const { return Team == 1; }

	UPROPERTY(ReplicatedUsing = OnRep_Team) uint8 Team = 255;
	UPROPERTY(ReplicatedUsing = OnRep_Health) float Health = 100.f;
	UPROPERTY(ReplicatedUsing = OnRep_Dead) bool bDead = false;
	UPROPERTY(Replicated) bool bReloading = false;
	/** What is in his hands: an index into BSGuns::List. */
	UPROPERTY(ReplicatedUsing = OnRep_Held) uint8 Held = BSGuns::AK;
	UPROPERTY(Replicated) FVector_NetQuantizeNormal DeathDir = FVector::ForwardVector;

	const FBSGun& Def() const { return BSGuns::List[FMath::Min<int32>(Held, BSGuns::Num - 1)]; }
	void Equip(int32 Gun);
	void EquipSlot(int32 Slot);
	void NextSlot(int32 Step);
	void Aim();
	bool IsKnife() const { return Def().Slot == 3; }
	int32 GetMag() const { return Mags[Held]; }
	int32 GetReserve() const { return Reserves[Held]; }
	int32 Rifle = BSGuns::AK, Knife = BSGuns::Karambit, Scope = 0;
	int32 Mags[BSGuns::Num], Reserves[BSGuns::Num];
	float Shot = 0.f, ReloadLeft = 0.f, HitMark = 0.f, HurtFlash = 0.f, Spread = 0.12f;
	bool bHitHead = false;
	/** Extra spread for bots, in degrees. */
	float BotSpread = 0.f;

	UFUNCTION(Server, Reliable) void ServerFire(FVector_NetQuantize Start, FVector_NetQuantize End, ABSCharacter* Victim, uint8 Part);
	UFUNCTION(NetMulticast, Unreliable) void MultiFire(FVector_NetQuantize End, FVector_NetQuantizeNormal Normal, bool bSolid);
	UFUNCTION(Server, Reliable) void ServerReload();
	UFUNCTION(Server, Reliable) void ServerEquip(uint8 Index);
	UFUNCTION(NetMulticast, Unreliable) void MultiSwing();
	UFUNCTION(Client, Reliable) void ClientHurt(bool bHead);

	void SetTeam(uint8 T);

private:
	void Fire();
	void Impact(const FVector& End, const FVector& Normal, bool bSolid);
	void TickView(float Dt);
	void TickBody(float Dt);
	void Dress();
	void Swing(bool bHard);
	void ShowHeld();
	void Pattern(float S, float& Pitch, float& Yaw) const;
	UFUNCTION() void OnRep_Held() { ShowHeld(); }
	UFUNCTION() void OnRep_Team() { Dress(); }
	UFUNCTION() void OnRep_Health() {}
	UFUNCTION() void OnRep_Dead();

	UPROPERTY() TObjectPtr<UCameraComponent> Camera;
	UPROPERTY() TObjectPtr<USceneComponent> View;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Gun;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> GunMag;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> GunSlide;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Arms;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> BodyGun;
	UPROPERTY() TObjectPtr<UPointLightComponent> Flash;

	bool bFire = false, bTrigger = false, bResume = false;
	int32 LastSlot = 1, ScopeWas = 0;
	float DrawT = 0.f, SwingT = 0.f, ServerSwing = 0.f;
	float NextFire = 0.f, LastShot = -9.f, JumpAsked = 0.f, LandT = -9.f, EyeH = 172.f, Kick = 0.f, KickRot = 0.f, Bob = 0.f, StepT = 0.f, SlideBack = 0.f, FlashT = 0.f, DeadT = 0.f, ServerNext = 0.f;
	FVector2D Sway = FVector2D::ZeroVector;
	FRotator LastRot = FRotator::ZeroRotator;
};
