#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Controller.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "BSMarket.h"
#include "BSProfile.h"
#include "BSRivals.h"
#include "BSGame.generated.h"

class ABSBomb;
class ABSCharacter;
class ABSPlayerController;
class ABSWorld;
class SBSMenu;
struct FBSMap;

UENUM()
enum class EBSMode : uint8 { Bomb, Team, Free, Kill };

UENUM()
enum class EBSPhase : uint8 { Freeze, Live, Planted, Over, Done };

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
	/** 1 through smoke, 2 without the scope, 4 in the air, 8 through a wall */
	UPROPERTY() uint8 Flags = 0;
	float Age = 0.f;
	UPROPERTY() TObjectPtr<ABSCharacter> By;
	UPROPERTY() TObjectPtr<ABSCharacter> Man;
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
	UPROPERTY(Replicated) bool bAlive = false;
	/** The side asked for from the next round on; 255 is none. */
	uint8 WantTeam = 255;
	/** The finishes he wears, as "weapon=finish". */
	UPROPERTY(ReplicatedUsing = OnRep_Worn) TArray<FString> Worn;
	UFUNCTION() void OnRep_Worn();
	FString Finish(const FString& Weapon) const;
};

UCLASS()
class ABSGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	UFUNCTION(NetMulticast, Reliable) void MultiFeed(const FBSFeed& Line);
	/** A line in the middle of the screen. Tone: 0 plain, 1 T, 2 CT, 3 warning. Sound may be empty. */
	UFUNCTION(NetMulticast, Reliable) void MultiSay(const FString& Text, const FString& Small, uint8 Tone, const FString& Sound);
	UFUNCTION(NetMulticast, Unreliable) void MultiSound(const FString& Sound, FVector_NetQuantize At, float Volume);
	/** The round's end: which side won, for the music. */
	UFUNCTION(NetMulticast, Reliable) void MultiEnd(uint8 Winner);
	TArray<FBSFeed> Feed;
	FString Msg, MsgSmall;
	uint8 MsgTone = 0;
	float MsgAt = -99.f;

	/** Which map this match is on. Every machine builds it for itself. */
	UPROPERTY(ReplicatedUsing = OnRep_MapId) FString MapId;
	UFUNCTION() void OnRep_MapId();
	UPROPERTY(Replicated) EBSMode Mode = EBSMode::Team;
	UPROPERTY(Replicated) EBSPhase Phase = EBSPhase::Live;
	/** When this phase ends, on the host's clock. */
	UPROPERTY(Replicated) float EndsAt = 0.f;
	UPROPERTY(Replicated) uint8 ScoreT = 0;
	UPROPERTY(Replicated) uint8 ScoreCT = 0;
	UPROPERTY(Replicated) uint8 Round = 0;
	/** This match counts for everyone's rank. */
	UPROPERTY(Replicated) bool bRanked = false;
	UPROPERTY(Replicated) bool bRivals = false;
	/** Scars: everything this match has broken so far, in order. Whoever joins late gets the whole list. */
	UPROPERTY(Replicated) TArray<uint16> Gone;
	/** When the coin was tossed, for the picture of it; 0 before that. */
	UPROPERTY(Replicated) float CoinAt = 0.f;
	/** Kill House: the wave, and how many are left. */
	UPROPERTY(Replicated) uint8 Wave = 0;
	UPROPERTY(Replicated) uint8 Left = 0;
	UPROPERTY(Replicated) TObjectPtr<ABSBomb> Bomb;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	UPROPERTY(Transient) TObjectPtr<ABSWorld> Built;
	TSharedPtr<FBSMap> Map() const;
	float Clock() const { return float(GetServerWorldTimeSeconds()); }
	/** The bomb site this spot belongs to: 0 A, 1 B, -1 none. */
	int32 SiteAt(const FVector& P, float Radius = 650.f) const;
};

/** Runs every mode. Bots fill the sides and give up their place to people who join. */
UCLASS()
class ABSGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ABSGameMode();
	virtual void InitGame(const FString& Name, const FString& Options, FString& Error) override;
	virtual void InitGameState() override;
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void Logout(AController* Exiting) override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	void Killed(ABSCharacter* Victim, ABSCharacter* By, bool bHead, int32 Gun, uint8 Flags);
	/** Bots within reach hear it. */
	void Noise(ABSCharacter* By, const FVector& At, float Radius);
	/** A bot tells its side what it sees. */
	void Call(uint8 Team, const FVector& At);
	void TakeBot(ABSPlayerController* Who, ABSCharacter* Bot);

	/** A route over the 2 m squares a soldier can stand on. */
	bool FindPath(const FVector& From, const FVector& To, TArray<FVector>& Out, bool bThrough = true) const;
	FVector RandomSpot() const;
	FVector NearestOpen(const FVector& P) const;
	TSharedPtr<FBSMap> Map;
	EBSMode Mode = EBSMode::Team;
	int32 Level = 1; // how good the bots are: 0 easy, 1 normal, 2 hard
	/** The same without steps, a little past hard at the top. Ranked matches set it from the host's rating. */
	float Skill = 1.f;
	/** What the other side is worth when ratings are worked out. */
	int32 Rating = 1050;
	/** This round's plan: the site the attackers go for, and which way. */
	int32 Site = 0, Way = 0;
	float LiveAt = 0.f;
	/** What each side was last told: where, and when. */
	FVector CallAt[2] = { FVector::ZeroVector, FVector::ZeroVector };
	float CallT[2] = { -99.f, -99.f };
	/** Rivals: the named three play the side the people are not on, and remember. */
	bool bRivals = false;
	uint8 Home = 0;
	FBSRivals Rivals;
	TArray<FVector> Hot;
	int32 PostOf(int32 Number);
	/** Only one bot goes for the wires. */
	TWeakObjectPtr<ABSCharacter> Defuser;

private:
	int32 PerSide = 5;
	FString MapId;
	void FillBots();
	void GiveTeam(ABSPlayerState* S);
	int32 Count(uint8 Team, bool bBots) const;
	int32 Alive(uint8 Team) const;
	bool FindSpawn(uint8 Team, FTransform& Out) const;
	void StartRound();
	void EndRound(uint8 Winner, const FString& Why);
	void Tidy();
	void Results(uint8 Winner, bool bMatch);
	void GiveBomb();
	void DropBomb(const FVector& At);
	void Explode();
	void TickUse(float Dt);
	void StartWave();
	void SwapSides();
	void ResetScores();
	void Guard(float Dt);
	void RespawnAll(bool bOnlyMissing = false);
	ABSGameState* Gs() const;
	class ABSBot* SpawnBot(uint8 Team, int32 N);
	/** Someone the rivals learn from: a person, or in a test run anyone on that side. */
	bool IsStudied(const class ABSCharacter* C) const;
	void Study();
	void Studied(uint8 Winner);
	FVector LastHit = FVector::ZeroVector;
	bool bKnew = false, bSawHit = false, bSawHold = false;
	bool bOpen = false, bRanked = false, bEmpty = false;
	bool Soak() const;
};

UCLASS()
class ABSBot : public AController
{
	GENERATED_BODY()

public:
	ABSBot();
	virtual void PostInitializeComponents() override;
	virtual void Tick(float Dt) override;
	void Blind(float Seconds) { BlindT = FMath::Max(BlindT, Seconds); }
	void Hear(const FVector& At);
	void Shot(ABSCharacter* From);
	/** A team mate has just died close by: go and answer it before the killer has got his breath back. */
	void Avenge(const FVector& Killer);
	/** A new round: forget everything and take a job. */
	void Brief(int32 Number);
	/** Which of the named three this is, or -1. */
	int32 Rival = -1;
	/** For tests: on his way somewhere, with nobody in sight; and what he is about. */
	bool Wants() const { return !Goal.IsZero() && WaitT <= 0.f && NadeKind < 0 && !Foe.IsValid() && GetPawn() && FVector::Dist2D(Goal, GetPawn()->GetActorLocation()) > 200.f; }
	FString Tell() const { return FString::Printf(TEXT("job %d site %d path %d goal %.0f %.0f %.0f"), Job, MySite, Path.Num(), Goal.X, Goal.Y, Goal.Z); }

private:
	ABSCharacter* Look() const;
	void Plan(ABSCharacter* Me, class ABSGameMode* Gm);
	bool GoTo(ABSCharacter* Me, const ABSGameMode* Gm, const FVector& To);
	bool TryNade(ABSCharacter* Me, const FVector& To, int32 Kind);
	TArray<FVector> Path, Route;
	TWeakObjectPtr<ABSCharacter> Foe;
	FVector LastSeen = FVector::ZeroVector, Goal = FVector::ZeroVector, Watch = FVector::ZeroVector, Heard = FVector::ZeroVector, NadeAt = FVector::ZeroVector, TradeAt = FVector::ZeroVector;
	float Side = 1.f;
	int32 Stuck = 0;
	float ThinkT = 0.f, SeenT = 0.f, LostT = 9.f, BurstT = 0.f, RestT = 0.f, StrafeT = 0.f, Strafe = 0.f, StuckT = 0.f, HeardT = -99.f, BlindT = 0.f, HoldT = 0.f, NadeT = 0.f, WaitT = 0.f, PeekT = 0.f, UseT = 0.f, NextPlan = 0.f, ChaseT = 0.f, TradeT = -99.f, Slow = 1.f, AlarmT = 0.f;
	FVector2D Err = FVector2D::ZeroVector;
	int32 Job = 0, MySite = 0, Num = 0, NadeKind = -1;
	bool bHeadShot = false, bThrown = false, bHolding = false, bCrouchy = false, bWary = false;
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
	/** Puts the map chosen in the menu behind it. */
	void ShowMap();
	void TestMenu() const;
	void TickPages();
	bool bMenu = false, bScores = false;
	/** In the picture tour: 1 the scoreboard, 2 the equipment list, 3 the end of a match. */
	int32 Pretend = 0;
	/** Mouse speed as in the browser game (1 = 0.126 degrees a count), and how much of it is left in a scope. */
	float Sens = 1.f, ScopeSens = 1.f;
	void LoadMouse();
	void SaveMouse() const;
	/** The list for choosing a rifle and a knife is open. */
	bool bPick = false;
	int32 Rifle = 0, Knife = 7;
	void Choose(int32 Item);
	UFUNCTION(Server, Reliable) void ServerTakeBot(ABSCharacter* Bot);
	UFUNCTION(Server, Reliable) void ServerSide(uint8 Team);
	/** Whose eyes we look through while dead. */
	ABSCharacter* Watching() const;
	UFUNCTION(Client, Reliable) void ClientKill(bool bHead, uint8 Gun, uint8 Flags, float Metres, bool bBot);
	/** Won or lost a round, and with bMatch the match: Theirs is the other side's strength. */
	UFUNCTION(Client, Reliable) void ClientResult(bool bWon, bool bMatch, int32 Theirs, float Margin);
	/** Planted (pl), defused (df), or cleared a Kill House wave (khw, with its number). */
	UFUNCTION(Client, Reliable) void ClientDeed(const FString& What, int32 N);
	UFUNCTION(Server, Reliable) void ServerWear(const TArray<FString>& List, const FString& Name);
	/** Tells the host which finishes are equipped. */
	void SendWorn();
	int32 RoundKills = 0;

public:
	/** What this match was like for whoever sits here, and what the last screen says about it. */
	struct FSum
	{
		int32 Shots = 0, Hits = 0, Kills = 0, Heads = 0, Row = 0, Best = 0;
		FString Moment, MomentSub, Stat, StatSub, Goal, GoalSub;
	};
	FSum Sum;
	void Remember(int32 Worth, const FString& What, const FString& Sub);
	/** Works out the three lines, writes the match down and starts counting anew. */
	void Finish(FBSLog L);
	// the host's market
	UFUNCTION(Server, Reliable) void ServerMarket(const FString& Who);
	UFUNCTION(Server, Reliable) void ServerSell(const FString& Skin, int32 Price);
	UFUNCTION(Server, Reliable) void ServerBuy(int32 Id);
	UFUNCTION(Server, Reliable) void ServerHave(int32 N);
	UFUNCTION(Client, Reliable) void ClientMarket(const TArray<FBSListing>& List);
	UFUNCTION(Client, Reliable) void ClientReceipt(const FString& Host, int32 N, int32 Coins, const FString& Skin);
	TArray<FBSListing> Market;
	/** Changes whenever the list does, so an open menu can redraw. */
	int32 MarketN = 0;
	FString Pid;
	static void TellMarket(UWorld* W);
	float KillT = 0.f;

private:
	/** Test pictures: started with -BSShots, saves them in Saved/Shots and closes. */
	void TickShots(float Dt);
	bool bShots = false;
	TArray<FTransform> Views;
	int32 Scarred = 0;
	float ShotT = 0.f;
	int32 ShotN = 0, Frames = 0, Doing = -1;
	bool bBoom = false;
	void TickSoak(float Dt);
	void TickTaps();
	void TickProbe(float Dt);
	void TickMotion(float Dt);
	void TickFilm(float Dt);
	void TickCards(float Dt);
	void TickSee(float Dt);
	void TickReel(float Dt);
	/** How long the map has been loading behind black; below 0 is over. */
	float Curtain = 0.f;
	/** Two copies of the game on one PC play each other and write down what they see. 1 hosts, 2 joins. */
	void TickNet(float Dt);
	int32 NetRole_ = 0;
	float NetSay = 0.f;
	void Spectate(float Dt);
	/** The menu's camera: at eye level in the empty map, swaying slowly. */
	void MenuCam(float Dt);
	void NextOnTour();
	UPROPERTY() TObjectPtr<class ACameraActor> Lens;
	float LensT = 0.f;
	TSharedPtr<SBSMenu> Menu;
	TWeakObjectPtr<ABSCharacter> Known, Watched, Wanted;
	float DeadFor = 0.f;
	bool bUsing = false;
};

UCLASS()
class ABSHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	/** Px is the height of the letters on a 1080-line screen. Align: 0 left, 1 middle, 2 right. Returns the width. */
	float Say(const FString& S, float X, float Y, const FLinearColor& C, float Px, int32 Align = 0, bool bBold = true);
	float Wide(const FString& S, float Px, bool bBold = true) const;
	float Text(const FString& S, float X, float Y, const FLinearColor& C, const struct FSlateFontInfo& F, int32 Align = 0);
	/** A white outline from the menu pictures, H high. Returns its width. */
	float Icon(const FString& Name, float X, float Y, float H, const FLinearColor& C, int32 Align = 0);
	void Plate(float X, float Y, float W, float H, float A = 0.55f);
	void Ramp(float X, float Y, float W, float H, const FLinearColor& A, const FLinearColor& B, bool bAcross);
	void Dot(float X, float Y, float R, const FLinearColor& C);
	void Man(float X, float Y, float H, const FLinearColor& C);
	void Body(const class ABSPlayerController* Pc, const class ABSGameState* Gs, const ABSCharacter* Me, bool bOther);
	void Glass(const ABSCharacter* Me);
	void Radar(const class ABSPlayerController* Pc, const class ABSGameState* Gs, const ABSCharacter* Me);
	void End(const class ABSPlayerController* Pc, const class ABSGameState* Gs);
	void Scores(float Top, float Al = 1.f);
	void Top(const class ABSGameState* Gs);
	void Feed(class ABSGameState* Gs);
	void Pick(const class ABSPlayerController* Pc);
	void Coin(float T, int32 Team);
	UPROPERTY(Transient) TObjectPtr<class UTexture2D> Tube;
	UPROPERTY(Transient) TObjectPtr<class UTexture2D> Ground;
	FString GroundOf;
	TMap<TWeakObjectPtr<const ABSCharacter>, float> Spotted;
	TWeakObjectPtr<const ABSCharacter> Last_;
	float NextLook = 0.f, HpShown = 100.f, HpTrail = 100.f, DoneT = 0.f, DoneSeen = -9.f, ScoresEnd = 0.f;
	float U = 1.f, Smooth = 60.f;
};
