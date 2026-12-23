#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Controller.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "BSGame.generated.h"

class ABSCharacter;
class SBSMenu;

USTRUCT()
struct FBSFeed
{
	GENERATED_BODY()
	UPROPERTY() FString Killer;
	UPROPERTY() FString Victim;
	UPROPERTY() uint8 KillerTeam = 0;
	UPROPERTY() uint8 VictimTeam = 0;
	UPROPERTY() bool bHead = false;
	UPROPERTY() uint8 Gun = 0;
	float Age = 0.f;
};

UCLASS()
class ABSPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	UPROPERTY(Replicated) uint8 Team = 255;
	UPROPERTY(Replicated) int32 Kills = 0;
	UPROPERTY(Replicated) int32 Deaths = 0;
};

UCLASS()
class ABSGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	UFUNCTION(NetMulticast, Reliable) void MultiFeed(const FBSFeed& Line);
	TArray<FBSFeed> Feed;
};

/** Team deathmatch: bots fill both sides up to five, and give up their place to people who join. */
UCLASS()
class ABSGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ABSGameMode();
	virtual void BeginPlay() override;
	virtual void Logout(AController* Exiting) override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	void Killed(ABSCharacter* Victim, ABSCharacter* By, bool bHead);

	/** A route over the 2 m squares a soldier can stand on. */
	bool FindPath(const FVector& From, const FVector& To, TArray<FVector>& Out) const;
	FVector RandomSpot() const;

private:
	static constexpr int32 W = 44, H = 32, PerSide = 5;
	TArray<bool> Open;
	void BuildGrid();
	void FillBots();
	void GiveTeam(ABSPlayerState* S);
	int32 Count(uint8 Team, bool bBots) const;
	bool FindSpawn(uint8 Team, FTransform& Out) const;
};

UCLASS()
class ABSBot : public AController
{
	GENERATED_BODY()

public:
	ABSBot();
	virtual void PostInitializeComponents() override;
	virtual void Tick(float Dt) override;

private:
	ABSCharacter* Look() const;
	TArray<FVector> Path;
	TWeakObjectPtr<ABSCharacter> Foe;
	FVector LastSeen = FVector::ZeroVector;
	float ThinkT = 0.f, SeenT = 0.f, LostT = 9.f, BurstT = 0.f, StrafeT = 0.f, Strafe = 0.f, StuckT = 0.f, Err = 0.f;
};

UCLASS()
class ABSPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void PlayerTick(float Dt) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	void ToggleMenu(bool bOpen);
	bool bMenu = false, bScores = false;
	/** Mouse speed as in the browser game (1 = 0.126 degrees a count), and how much of it is left in a scope. */
	float Sens = 1.f, ScopeSens = 1.f;
	void LoadMouse();
	void SaveMouse() const;
	/** The list for choosing a rifle and a knife is open. */
	bool bPick = false;
	int32 Rifle = 0, Knife = 4;

private:
	/** Test pictures: started with -BSShots, saves them in Saved/Shots and closes. */
	void TickShots(float Dt);
	bool bShots = false;
	float ShotT = 0.f;
	int32 ShotN = 0, Frames = 0;
	TSharedPtr<SBSMenu> Menu;
	TWeakObjectPtr<ABSCharacter> Known;
};

UCLASS()
class ABSHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void Say(const FString& S, float X, float Y, const FLinearColor& C, float Px, int32 Align = 0);
	void Scores();
};
