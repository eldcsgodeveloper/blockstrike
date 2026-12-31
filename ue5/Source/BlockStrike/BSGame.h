#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Controller.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "BSCamp.h"
#include "BSMarket.h"
#include "BSProfile.h"
#include "BSRivals.h"
#include "BSReport.h"
#include "BSWorld.h"
#include "BSGame.generated.h"

class ABSBomb;
class ABSCharacter;
class ABSPlayerController;
class ABSWorld;
class SBSMenu;
struct FBSMap;
class FBSSense;

UENUM()
enum class EBSMode : uint8 { Bomb, Team, Free, Kill };

UENUM()
enum class EBSPhase : uint8 { Freeze, Live, Planted, Over, Done, Lobby };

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

/** What somebody means when he points at something. */
namespace BSPoint { enum : uint8 { Look, Enemy, Go, Wait, Help, TheBomb, Num }; }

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
	/** In the lobby: he wants to start. */
	UPROPERTY(Replicated) bool bReady = false;
	UPROPERTY(Replicated) bool bHost = false;
	/** The side asked for from the next round on; 255 is none. */
	uint8 WantTeam = 255;
	/** The finishes he wears, as "weapon=finish". */
	UPROPERTY(ReplicatedUsing = OnRep_Worn) TArray<FString> Worn;
	/** His own picture, a small jpeg, packed. */
	UPROPERTY(ReplicatedUsing = OnRep_Face) TArray<uint32> Face;
	UFUNCTION() void OnRep_Face();
	const TArray<uint8>& Photo() const;
	/** The stickers on this gun, four places. */
	TArray<FString> Sticks(const FString& Weapon) const;
	mutable TArray<uint8> Bytes;
	mutable bool bUnpacked = false;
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
	/** What the host has chosen in the lobby: the kind of match and how good the bots are. The map is MapId. */
	UPROPERTY(Replicated) uint8 PlanMode = 0;
	UPROPERTY(Replicated) uint8 PlanLevel = 1;
	/** Everybody who is here, and how many of them are ready. */
	int32 People(int32& Ready) const;
	/** This match counts for everyone's rank. */
	UPROPERTY(Replicated) bool bRanked = false;
	UPROPERTY(Replicated) bool bRivals = false;
	/** The campaign: which mission, 255 is none; and the one the host has picked in the lobby. */
	UPROPERTY(Replicated) uint8 Mission = 255;
	UPROPERTY(Replicated) uint8 PlanMission = 0;
	const FBSMission* Camp() const { return Mission < BSCamp::Num ? &BSCamp::Mission(Mission) : nullptr; }
	/** The rifle this match allows him. */
	int32 Allowed(int32 Gun) const;
	/** Scars: everything this match has broken so far, in order. Whoever joins late gets the whole list. */
	UPROPERTY(Replicated) TArray<uint16> Gone;
	/** Until when a rifle can be picked, on the host's clock. */
	UPROPERTY(Replicated) float BuyUntil = 0.f;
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
	/** The lobby: the host chooses, everybody says he is ready, and only then does the match begin. */
	void Plan(const FString& InMap, int32 InMode, int32 InLevel, int32 InMission);
	virtual void PostLogin(APlayerController* New) override;
	bool IsLobby() const { return bLobby; }

	/** A route over the 2 m squares a soldier can stand on. */
	bool FindPath(const FVector& From, const FVector& To, TArray<FVector>& Out, bool bThrough = true) const;
	FVector RandomSpot() const;
	FVector NearestOpen(const FVector& P) const;
	TSharedPtr<FBSMap> Map;
	EBSMode Mode = EBSMode::Team;
	int32 Level = 1; // how good the bots are: 0 easy, 1 normal, 2 hard
	/** The same without steps, a little past hard at the top. Ranked matches set it from the host's rating. */
	float Skill = 1.f;
	/** Where Skill began: in a casual match it moves a little with how the people are doing. */
	float SkillFrom = 1.f;
	int32 SumKills = 0, SumDeaths = 0;
	void Pace();
	/** Real players' rounds in use this round, and how often one was, for the tests. */
	TSet<int32> Taken;
	int32 Copied = 0, Prowls = 0;
	/** What the other side is worth when ratings are worked out. */
	int32 Rating = 1050;
	/** This round's plan: the site the attackers go for, and which way. */
	int32 Site = 0, Way = 0;
	/** How the attackers go about it: all one way, split over two, three together and one slowly on his own, or all the other way. */
	enum ETactic { Rush, Split, Solo };
	int32 Tactic = Rush;
	/** Bots' grenades and walks forward, for the log. */
	int32 Thrown[3] = { 0, 0, 0 }, Lobs = 0, Pushes = 0;
	/** The middle of the attackers' start. */
	FVector Home0() const;
	float LiveAt = 0.f;
	/** What each side was last told: where, and when. */
	FVector CallAt[2] = { FVector::ZeroVector, FVector::ZeroVector };
	float CallT[2] = { -99.f, -99.f };
	/** Rivals: the named three play the side the people are not on, and remember. */
	bool bRivals = false;
	uint8 Home = 0;
	FBSRivals Rivals;
	/** Where somebody sat who has gone: he gets it back, and until then a bot has it. */
	struct FSeat { FString Name; uint8 Team = 255; int32 Kills = 0, Deaths = 0; TWeakObjectPtr<ABSBot> Bot; };
	TMap<FString, FSeat> Seats;
	/** He is leaving: writes down his seat and puts a bot in his boots. */
	void Keep(class ABSPlayerController* Who);
	virtual FString InitNewPlayer(APlayerController* New, const FUniqueNetIdRepl& Id, const FString& Options, const FString& Portal) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	/** Somebody points at something: his side sees it, and the bots on it do what he means. */
	void Point(class ABSPlayerController* Who, uint8 Kind, const FVector& At);
	/** A line for one side, or for everybody. Team 255 is the game itself speaking. */
	void Say(const FString& Who, uint8 Team, const FString& Text, bool bAll, bool bDead);
	/** What this match was like, written down as it goes. */
	FBSReport Rep;
	void Report(bool bWhole);
	/** Every other bot learns as well, from people: where they wait, where they come from, where they shoot from. Better bots make more of it. */
	bool bLearn = false;
	float Wits() const { return FMath::Clamp(0.1f + 0.4f * Skill, 0.1f, 0.92f); }
	TArray<FVector> HotOf[2];
	/** The corners a bot of this side has learned to fear. */
	const TArray<FVector>& Fear(uint8 Team, bool bKeen) const { static const TArray<FVector> None; return bKeen ? HotOf[(Team ^ 1) & 1] : None; }
	int32 Jiggles = 0, Clears = 0, Learned = 0;
	/** What can be seen from where, and how bad each square is for a man of this side. */
	TSharedPtr<FBSSense> Sense;
	TMap<int32, float> Heat[2];
	/** Where a side's own flash has just gone off: time to go. */
	float PopAt[2] = { -99.f, -99.f };
	/** A grenade of anybody's has gone off. */
	void Popped(const class ABSCharacter* By, uint8 Team, int32 Kind, const FVector& At);
	/** For the log: help given, cover taken, corners looked at, flashes seen coming, smokes answered. */
	int32 Helps = 0, Covers = 0, Angles = 0, Dodges = 0, Answers = 0;
	/** The test match: today's bots against the ones before. Kills and rounds of each. */
	int32 Duel[2] = { 0, 0 }, DuelR[2] = { 0, 0 };
	int32 PostOf(int32 Number);
	/** The last screen: longer while somebody writes, over at once when everybody has had enough. */
	void Linger();
	float DoneAt = -1.f;
	/** The campaign: the mission being played, or none. */
	const FBSMission* Camp = nullptr;
	int32 CampN = -1;
	/** For the fast test: rounds won by the people's side, and by the others; and how they ended. */
	int32 CampR[2] = { 0, 0 };
	TMap<FString, int32> CampWhy;
	/** This bot is the captain a mission is about. */
	bool IsBoss(const class ABSBot* B) const { return Camp && Camp->Kind == FBSMission::Hunt && B && B == Boss.Get(); }
	/** Only one bot goes for the wires. */
	TWeakObjectPtr<ABSCharacter> Defuser;

private:
	int32 PerSide = 5;
	/** How many belong on this side. */
	int32 Places(uint8 Team) const { return !Camp ? PerSide : Team == Home ? Camp->Mates : Camp->Foes; }
	TWeakObjectPtr<class ABSBot> Boss;
	/** Last stand: the ones who are still on their way, and when the next come. */
	TArray<TWeakObjectPtr<class ABSBot>> Later;
	int32 Came = 0, MayCome = 0;
	float NextCome = 0.f;
	void Come();
	/** A spot on this round's site for the side that is already there. */
	bool OnSite(uint8 Team, FTransform& Out) const;
	void Speak(const TCHAR* Text);
	void AfterMission(bool bWon);
	FString MapId;
	void SetUp(const FString& Options);
	void Tell();
	void Begin();
	void Launch();
	void ToLobby();
	void TickLobby();
	bool bLobby = false;
	void FillBots();
	void GiveTeam(ABSPlayerState* S, int32 Want = -1);
	bool IsMatch() const;
	/** Back in his own seat. True: nothing more to do for him now. */
	bool TakeSeat(class ABSPlayerController* Who);
	float PlantedAt = 0.f, NextPing = 0.f, RepFrom = 0.f;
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
	/** A person on his side has asked for something. True if he will. */
	bool Asked(uint8 Kind, const FVector& At, const FVector& From);
	/** He takes over in the middle of a round: on from where he stands, not from the start. */
	void Onward();
	/** This round he goes his own way, not with the others. */
	bool IsAlone() const { return Crew == 2; }
	/** The man he is fighting, if any. */
	ABSCharacter* Fights() const { return Foe.Get(); }
	bool Throws() const { return NadeKind >= 0; }
	int32 InCrew() const { return Crew; }
	/** In a test match one side plays as bots did before 1.11. */
	bool bOld = false, bSorted = false;
	/** What he can do, switched one by one in a test match. */
	enum { Hand = 1, Hides = 2, Joins = 4, Ways = 8, Eyes = 16, Mind = 32, Aims = 64, Copies = 128, Roams = 256 };
	int32 Brain = 511;
	/** What sort of player he is, the same all match: first in, long gun, heads only, stays put, or a bit of everything. */
	enum { Even, Entry, Sniper, Tapper, Anchor, Kinds };
	int32 Style = Even;
	/** Never better than this, whatever the match is: the people's own men in a campaign. */
	float Cap = 9.f;
	bool Can(int32 What) const { return (Brain & What) != 0; }
	/** Which of the named three this is, or -1. */
	int32 Rival = -1;
	/** For tests: on his way somewhere, with nobody in sight; and what he is about. */
	bool Wants() const { return JigT <= 0.f && !Goal.IsZero() && WaitT <= 0.f && NadeKind < 0 && !Foe.IsValid() && GetPawn() && FVector::Dist2D(Goal, GetPawn()->GetActorLocation()) > 200.f; }
	FString Tell() const { return FString::Printf(TEXT("job %d site %d path %d goal %.0f %.0f %.0f"), Job, MySite, Path.Num(), Goal.X, Goal.Y, Goal.Z); }

private:
	ABSCharacter* Look() const;
	void Plan(ABSCharacter* Me, class ABSGameMode* Gm);
	bool GoTo(ABSCharacter* Me, const ABSGameMode* Gm, const FVector& To);
	/** Works out a throw that ends there, over a wall if need be; underhand for a few metres. False: it can't be done from here. */
	bool TryNade(ABSCharacter* Me, const FVector& To, int32 Kind, bool bSoft = false);
	/** A flash or an explosive just round the corner he is about to look round. */
	bool PopNade(ABSCharacter* Me, ABSGameMode* Gm, const FVector& At, const FVector& Out);
	/** Defenders: nothing has come for a while, or a mate has died: go and look. True while he is at it. */
	bool Venture(ABSCharacter* Me, ABSGameMode* Gm, const FVector& At);
	/** Attackers: wait a moment for the ones he goes with. */
	bool Rally(const ABSCharacter* Me, const ABSGameMode* Gm);
	FVector PushAt = FVector::ZeroVector, PushLook = FVector::ZeroVector;
	float QuietT = 0.f, PushAfter = 30.f, PushStay = 0.f, NadePitch = 0.f, NextNade = 0.f, PopT = -1.f, RallyT = 0.f;
	int32 Mates = -1, Crew = 0, NadesLeft = 0, PushN = 0;
	bool bSoftNade = false, bPop = false, bSneak = false;
	TArray<FVector> Path, Route;
	TWeakObjectPtr<ABSCharacter> Foe;
	FVector LastSeen = FVector::ZeroVector, Goal = FVector::ZeroVector, Watch = FVector::ZeroVector, Heard = FVector::ZeroVector, NadeAt = FVector::ZeroVector, TradeAt = FVector::ZeroVector;
	float Side = 1.f;
	int32 Stuck = 0;
	float ThinkT = 0.f, SeenT = 0.f, LostT = 9.f, BurstT = 0.f, RestT = 0.f, StrafeT = 0.f, Strafe = 0.f, StuckT = 0.f, HeardT = -99.f, BlindT = 0.f, HoldT = 0.f, NadeT = 0.f, WaitT = 0.f, PeekT = 0.f, UseT = 0.f, NextPlan = 0.f, ChaseT = 0.f, TradeT = -99.f, Slow = 1.f, AlarmT = 0.f;
	FVector2D Err = FVector2D::ZeroVector;
	int32 Job = 0, MySite = 0, Num = 0, NadeKind = -1;
	bool Corner(const ABSCharacter* Me, const class ABSGameMode* Gm, const FVector& At, FVector& Out) const;
	void Work(ABSCharacter* Me, class ABSGameMode* Gm, const FVector& At);
	FVector JigIn = FVector::ZeroVector, JigOut = FVector::ZeroVector, JigLook = FVector::ZeroVector;
	float JigT = -1.f, JigK = 0.f, NextJig = 0.f;
	int32 JigN = 0;
	bool bJigOut = false, bKeen = false;
	/** Where to stand of the places on offer: what has worked, not where a mate stands, not where their grenades land. */
	int32 Place(const TArray<FBSMap::FHold>& H, float Key, const ABSGameMode* Gm, uint8 Team);
	TWeakObjectPtr<class ABSSmoke> Smoked;
	int32 Post(const TArray<FVector>& At, const ABSGameMode* Gm, uint8 Team);
	/** Into the fight a mate is in, from another side. */
	bool Assist(ABSCharacter* Me, ABSGameMode* Gm, const FVector& At);
	void Copy(ABSGameMode* Gm, uint8 Team);
	bool Follow(ABSCharacter* Me, ABSGameMode* Gm);
	void Prowl(ABSCharacter* Me, ABSGameMode* Gm);
	/** A real player's round: what is left of his way, where it ends, and how long to stay there. */
	TArray<FVector> Script, Lately;
	FVector ScriptAt = FVector::ZeroVector;
	float ScriptYaw = 0.f, ScriptHold = 0.f, RestAt = 0.f, GoalBy = 0.f, LatelyT = -99.f;
	int32 Fired = -1;
	TWeakObjectPtr<ABSCharacter> Lost;
	/** Out of a man's sight, to reload or because he is losing. */
	bool Cover(ABSCharacter* Me, ABSGameMode* Gm, const ABSCharacter* From);
	FVector HoldAt = FVector::ZeroVector, Peep = FVector::ZeroVector, CoverAt = FVector::ZeroVector;
	float CoverT = 0.f, PeepT = 0.f, HelpT = 0.f, HoldPick = -1.f;
	int32 HoldI = -1;
	/** What he was asked to do: where, which way to look, and until when. */
	FVector OrderAt = FVector::ZeroVector, OrderLook = FVector::ZeroVector;
	float OrderT = -99.f;
	bool bArrived = false;
	bool bHeadShot = false, bThrown = false, bHolding = false, bCrouchy = false, bWary = false;
	float DuckT = 0.f;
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
	/** Writing to a friend while the match goes on. */
	TSharedPtr<SWidget> Quick;
	/** bTeam: to the match, not to a friend. */
	void QuickTalk(bool bOpen, bool bTeam = false);
	/** Whoever he is, on every host the same: how a man who dropped out gets his seat back. */
	FString Seat;
	bool bKept = false, bBack = false;
	virtual void PawnLeavingGame() override;
	UFUNCTION(Server, Reliable) void ServerSay(const FString& Text, bool bAll);
	UFUNCTION(Client, Reliable) void ClientHear(const FString& Who, uint8 Team, const FString& Text, bool bAll, bool bDead);
	UFUNCTION(Server, Reliable) void ServerPing(uint8 Kind, FVector_NetQuantize At);
	UFUNCTION(Client, Reliable) void ClientPing(const FString& Who, uint8 Kind, FVector_NetQuantize At);
	UFUNCTION(Server, Reliable) void ServerHow(const FBSHow& How);
	UFUNCTION(Client, Reliable) void ClientReport(const TArray<uint32>& P);
	/** How the match was: one to five, or a few words, or both. */
	UFUNCTION(Server, Reliable) void ServerRate(uint8 Stars, uint8 About, const FString& Text);
	UFUNCTION(Client, Reliable) void ClientRate(const FString& Who, uint8 Stars, uint8 About, const FString& Text);
	int32 MyStars = 0;
	/** What his words are about, 255 not said. */
	uint8 MyAbout = 255;
	/** He is still writing: the last screen waits for him. */
	UFUNCTION(Server, Reliable) void ServerWriting(bool bOn);
	bool bWriting = false;
	float SaidAt = -99.f;
	/** On arriving: feedback written elsewhere goes to the PC the game is made on, if that is one of the two. */
	UFUNCTION(Server, Reliable) void ServerHello(bool bHome);
	UFUNCTION(Client, Reliable) void ClientAskNotes();
	UFUNCTION(Server, Reliable) void ServerNotes(const FString& Lines);
	UFUNCTION(Client, Reliable) void ClientNotes(const FString& Lines);
	bool bHello = false, bHelloed = false, bGaveNotes = false;
	/** He has seen enough of the replay; the next round starts once everybody has. */
	UFUNCTION(Server, Reliable) void ServerSkip();
	bool bSkip = false;
	/** The crunch of a head shot plays the moment he fires; the host's word on it, a little later, must not play it again. */
	int32 Crunched = 0;
	float CrunchT = -9.f;
	bool bNoted = false;
	/** The match is over and this is the time to say so. */
	bool CanRate() const;
	void TickWatch(float Dt);
	void LeaveWatch();
	int32 WatchN = 0;
	struct FHeard { FString Who, Text; uint8 Team = 0; bool bAll = false, bDead = false; float At = 0.f; };
	TArray<FHeard> Heard;
	/** Something a team mate has pointed at. */
	struct FPoint { FString Who; uint8 Kind = 0; FVector At = FVector::ZeroVector; float T = 0.f; };
	TArray<FPoint> Marks;
	/** The wheel for pointing: open, and which way the mouse has gone. */
	bool bWheel = false;
	FVector2D WheelAt = FVector2D::ZeroVector;
	/** 0 up, 1 right, 2 down, 3 left, -1 none. */
	int32 WheelPick() const { return WheelAt.Size() < 18.0 ? -1 : FMath::Abs(WheelAt.X) > FMath::Abs(WheelAt.Y) ? (WheelAt.X > 0.0 ? 1 : 3) : (WheelAt.Y > 0.0 ? 0 : 2); }
	/** Seconds since anything came from the host. */
	float Quiet = 0.f;
	/** In the picture tour: 1 the scoreboard, 2 the equipment list, 3 the end of a match. */
	int32 Pretend = 0;
	/** Mouse speed as in the browser game (1 = 0.126 degrees a count), and how much of it is left in a scope. */
	float Sens = 1.f, ScopeSens = 1.f;
	void LoadMouse();
	void SaveMouse() const;
	/** The list for choosing a rifle and a knife is open. */
	bool bPick = false;
	int32 Rifle = 0;
	/** Which knife for which side: 0 T, 1 CT. Chosen in the loadout, never in a match. */
	int32 Knives[2] = { 7, 7 };
	int32 MyKnife() const { const ABSPlayerState* S = GetPlayerState<ABSPlayerState>(); return Knives[S && S->Team == 1 ? 1 : 0]; }
	/** Seconds left to pick a rifle; counts down after a try that came too late. */
	float BuyLeft() const;
	float LateT = 0.f;
	void Choose(int32 Item);
	UFUNCTION(Server, Reliable) void ServerTakeBot(ABSCharacter* Bot);
	UFUNCTION(Server, Reliable) void ServerSide(uint8 Team);
	UFUNCTION(Server, Reliable) void ServerReady(bool bOn);
	/** Whether the lobby is what this player sees. */
	bool bInLobby = false;
	void TickLobby();
	/** Whose eyes we look through while dead. */
	ABSCharacter* Watching() const;
	UFUNCTION(Client, Reliable) void ClientKill(bool bHead, uint8 Gun, uint8 Flags, float Metres, bool bBot);
	/** Won or lost a round, and with bMatch the match: Theirs is the other side's strength. */
	UFUNCTION(Client, Reliable) void ClientResult(bool bWon, bool bMatch, int32 Theirs, float Margin);
	/** Planted (pl), defused (df), or cleared a Kill House wave (khw, with its number). */
	UFUNCTION(Client, Reliable) void ClientDeed(const FString& What, int32 N);
	UFUNCTION(Server, Reliable) void ServerFace(const TArray<uint32>& P);
	/** The picture this server has already been sent. */
	uint32 FaceSent = 0;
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
	void TickCost(float Dt);
	void TickEar(float Dt);
	void TickMotion(float Dt);
	void TickFilm(float Dt);
	void TickCards(float Dt);
	void TickSee(float Dt);
	void TickWalk(float Dt);
	void TickReel(float Dt);
	/** How long the map has been loading behind black; below 0 is over. */
	float Curtain = 0.f;
	/** Two copies of the game on one PC play each other and write down what they see. 1 hosts, 2 joins. */
	void TickNet(float Dt);
	int32 NetRole_ = 0;
	float NetSay = 0.f;
	void TickPing();
	void TickHow(float Dt);
	/** What he looks at, and what it is. */
	uint8 Aimed(FVector& At) const;
	float PressT = -9.f, TapT = -9.f, SayLeft = 5.f, SayT = 0.f, PingLeft = 6.f, PingT = 0.f;
	uint8 PressKind = 0, HowPhase = 255;
	bool bStall = false;
	FVector PressAt = FVector::ZeroVector;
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
	/** Somebody's picture on a dark plate. */
	void Portrait(const ABSPlayerState* S, float X, float Y, float Size, float Alpha);
	/** A picture as it is, without a shadow. */
	void Show_(const struct FSlateBrush* B, float X, float Y, float W, float H, const FLinearColor& C);
	void Body(const class ABSPlayerController* Pc, const class ABSGameState* Gs, const ABSCharacter* Me, bool bOther);
	void Glass(float Spread);
	void Stars(const ABSCharacter* Me);
	/** Smoke all round the eye, and the white of a flashbang. */
	void Veil(float Glare);
	void Marker(float Left, bool bHead);
	float Fog = 0.f;
	void Radar(const class ABSPlayerController* Pc, const class ABSGameState* Gs, const ABSCharacter* Me);
	void End(const class ABSPlayerController* Pc, const class ABSGameState* Gs);
	void Scores(float Top, float Al = 1.f);
	void Top(const class ABSGameState* Gs);
	void Feed(class ABSGameState* Gs);
	void Pick(const class ABSPlayerController* Pc);
	void Coin(float T, int32 Team);
	/** What people write, what they point at, and the wheel for pointing. */
	void Talk(const class ABSPlayerController* Pc);
	void Marks(const class ABSPlayerController* Pc, const class ABSGameState* Gs);
	void Wheel(const class ABSPlayerController* Pc);
	/** Watching a recorded match: whose eyes, the score, and the line of the round. */
	void Reel(const class ABSCinema* C);
	UPROPERTY(Transient) TObjectPtr<class UTexture2D> Tube;
	UPROPERTY(Transient) TObjectPtr<class UTexture2D> Ground;
	FString GroundOf;
	TMap<TWeakObjectPtr<const ABSCharacter>, float> Spotted;
	TWeakObjectPtr<const ABSCharacter> Last_;
	float NextLook = 0.f, HpShown = 100.f, HpTrail = 100.f, DoneT = 0.f, DoneSeen = -9.f, ScoresEnd = 0.f;
	float U = 1.f, Smooth = 60.f;
};
