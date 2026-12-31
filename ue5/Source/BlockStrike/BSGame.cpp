#include "BSGame.h"
#include "BSSense.h"
#include "BSFace.h"
#include "BSFriends.h"
#include "BSIntro.h"
#include "ImageUtils.h"
#include "GameFramework/HUD.h"
#include "Camera/CameraActor.h"
#include "GameFramework/GameUserSettings.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "BSAssets.h"
#include "BSCharacter.h"
#include "BSFx.h"
#include "BSHits.h"
#include "BSKillCam.h"
#include "BSDemo.h"
#include "BSMenu.h"
#include "BSNade.h"
#include "BSOnline.h"
#include "BSProfile.h"
#include "BSShow.h"
#include "BSWorld.h"
#include "Components/CapsuleComponent.h"
#include "InputCoreTypes.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/PlayerInput.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Performance/LatencyMarkerModule.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif
#include "Performance/MaxTickRateHandlerModule.h"
#include "Components/DirectionalLightComponent.h"
#include "TimerManager.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "UnrealClient.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Camera/CameraActor.h"
#include "Widgets/SWeakWidget.h"
#include "Framework/Application/SlateApplication.h"
#include "Layout/WidgetPath.h"

#include "Widgets/SViewport.h"

static const TCHAR* NamesT[] = { TEXT("Karim"), TEXT("Yuri"), TEXT("Danko"), TEXT("Orlov"), TEXT("Tariq"), TEXT("Novak"), TEXT("Sergei"), TEXT("Marko"), TEXT("Rashid"), TEXT("Viktor"), TEXT("Emil"), TEXT("Anton") };
static const TCHAR* NamesCT[] = { TEXT("Hayes"), TEXT("Walker"), TEXT("Mercer"), TEXT("Mason"), TEXT("Reyes"), TEXT("Bishop"), TEXT("Doyle"), TEXT("Pike") };

void ABSPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABSPlayerState, Team);
	DOREPLIFETIME(ABSPlayerState, Kills);
	DOREPLIFETIME(ABSPlayerState, Deaths);
	DOREPLIFETIME(ABSPlayerState, bAlive);
	DOREPLIFETIME(ABSPlayerState, bReady);
	DOREPLIFETIME(ABSPlayerState, bHost);
	DOREPLIFETIME(ABSPlayerState, Worn);
	DOREPLIFETIME(ABSPlayerState, Face);
}

void ABSPlayerState::OnRep_Face()
{
	bUnpacked = false;
	UE_LOG(LogTemp, Display, TEXT("Scarline: the picture of %s is here, %d bytes, good %d"), *GetPlayerName(), Photo().Num(), BSFace::Decode(Photo()) ? 1 : 0);
}

const TArray<uint8>& ABSPlayerState::Photo() const
{
	if (!bUnpacked) { Bytes = BSFace::Unpack(Face); bUnpacked = true; }
	return Bytes;
}

TArray<FString> ABSPlayerState::Sticks(const FString& Weapon) const
{
	TArray<FString> L;
	const FString All = Finish(TEXT("s:") + Weapon);
	if (!All.IsEmpty()) { All.ParseIntoArray(L, TEXT(","), false); }
	return L;
}

void ABSPlayerState::OnRep_Worn()
{
	if (UBSAssets* As = UBSAssets::Get(this))
	{
		for (const FString& W : Worn)
		{
			FString Weapon, Id;
			for (int32 I = 0; W.Split(TEXT("="), &Weapon, &Id) && I < BSGuns::Num; ++I)
			{
				if (UBSProfile::WeaponKey(I) == Weapon)
				{
					As->WarmFinish(Id, BSGuns::List[I].Key);
				}
			}
			if (Weapon == TEXT("glove"))
			{
				As->WarmFinish(Id, Weapon);
			}
		}
	}
	if (ABSCharacter* C = Cast<ABSCharacter>(GetPawn()))
	{
		C->Repaint();
	}
}

FString ABSPlayerState::Finish(const FString& Weapon) const
{
	for (const FString& S : Worn)
	{
		FString W, Id;
		if (S.Split(TEXT("="), &W, &Id) && W == Weapon)
		{
			return Id;
		}
	}
	return FString();
}

void ABSGameState::MultiFeed_Implementation(const FBSFeed& Line)
{
	Feed.Add(Line);
	if (ABSKillCam* K = ABSKillCam::Get(this))
	{
		K->Kill(Line.By, Line.Man, Line.bHead, Line.Gun);
	}
	if (Feed.Num() > 5)
	{
		Feed.RemoveAt(0);
	}
}

void ABSGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABSGameState, MapId);
	DOREPLIFETIME(ABSGameState, Mode);
	DOREPLIFETIME(ABSGameState, PlanMode);
	DOREPLIFETIME(ABSGameState, PlanLevel);
	DOREPLIFETIME(ABSGameState, Mission);
	DOREPLIFETIME(ABSGameState, PlanMission);
	DOREPLIFETIME(ABSGameState, bRanked);
	DOREPLIFETIME(ABSGameState, Gone);
	DOREPLIFETIME(ABSGameState, bRivals);
	DOREPLIFETIME(ABSGameState, CoinAt);
	DOREPLIFETIME(ABSGameState, BuyUntil);
	DOREPLIFETIME(ABSGameState, Phase);
	DOREPLIFETIME(ABSGameState, EndsAt);
	DOREPLIFETIME(ABSGameState, ScoreT);
	DOREPLIFETIME(ABSGameState, ScoreCT);
	DOREPLIFETIME(ABSGameState, Round);
	DOREPLIFETIME(ABSGameState, Wave);
	DOREPLIFETIME(ABSGameState, Left);
	DOREPLIFETIME(ABSGameState, Bomb);
}

int32 ABSGameState::People(int32& Ready) const
{
	int32 N = Ready = 0;
	for (const APlayerState* P : PlayerArray)
	{
		const ABSPlayerState* S = Cast<ABSPlayerState>(P);
		if (S && !S->IsABot()) { ++N; Ready += S->bReady ? 1 : 0; }
	}
	return N;
}

int32 ABSGameState::Allowed(int32 Gun) const
{
	const FBSMission* C = Camp();
	if (!C || C->Rule == FBSMission::Any) { return Gun; }
	return C->Rule == FBSMission::Pistols ? int32(BSGuns::Deagle) : BSGuns::List[FMath::Clamp(Gun, 0, int32(BSGuns::Num) - 1)].bSniper ? Gun : int32(BSGuns::AWP);
}

void ABSGameState::OnRep_MapId()
{
	if (Built && Built->Map.IsValid() && Built->Map->Id != MapId)
	{
		// the next Kill House
		Built->Destroy();
		Built = nullptr;
	}
	if (!Built && !MapId.IsEmpty())
	{
		Built = GetWorld()->SpawnActor<ABSWorld>();
		Built->Build(MapId);
		ABSFx::Get(this);
	}
}

TSharedPtr<FBSMap> ABSGameState::Map() const
{
	return Built ? Built->Map : nullptr;
}

int32 ABSGameState::SiteAt(const FVector& P, float Radius) const
{
	const TSharedPtr<FBSMap> M = Map();
	for (int32 I = 0; M.IsValid() && I < M->Sites.Num(); ++I)
	{
		if (FVector2D::Distance(M->Sites[I].At, FVector2D(P)) < Radius)
		{
			return M->Sites[I].Name == TEXT("B") ? 1 : 0;
		}
	}
	return -1;
}

void ABSGameState::MultiSay_Implementation(const FString& Text, const FString& Small, uint8 Tone, const FString& Sound)
{
	Msg = Text;
	MsgSmall = Small;
	MsgTone = Tone;
	MsgAt = GetWorld()->GetTimeSeconds();
	UBSAssets* As = UBSAssets::Get(this);
	if (As && !Sound.IsEmpty())
	{
		As->Play(this, Sound, FVector::ZeroVector, 0.9f, true);
	}
}

void ABSGameState::MultiSound_Implementation(const FString& Sound, FVector_NetQuantize At, float Volume)
{
	if (UBSAssets* As = UBSAssets::Get(this))
	{
		As->Play(this, Sound, At, Volume, false, 4000.f);
	}
}

void ABSGameState::MultiEnd_Implementation(uint8 Winner)
{
	const APlayerController* Pc = GetWorld()->GetFirstPlayerController();
	const ABSPlayerState* S = Pc ? Pc->GetPlayerState<ABSPlayerState>() : nullptr;
	if (ABSKillCam* K = ABSKillCam::Get(this))
	{
		K->Play();
	}
	UBSAssets* As = UBSAssets::Get(this);
	if (S && As)
	{
		As->Play(this, S->Team == Winner ? TEXT("music_win") : TEXT("music_lose"), FVector::ZeroVector, 0.55f, true);
	}
}

// ---------------------------------------------------------------- game mode

namespace
{
	constexpr float FreezeT = 7.f, RoundT = 105.f, DuelT = 60.f, PlantT = 3.2f, FuseT = 40.f, DefuseT = 5.f, AfterT = 5.f;
	constexpr int32 ToWin = 8, Half = 7;
}

/** Test runs: a campaign mission goes on to the next one. */
static bool GNext = false;

ABSGameMode::ABSGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = ABSCharacter::StaticClass();
	PlayerControllerClass = ABSPlayerController::StaticClass();
	PlayerStateClass = ABSPlayerState::StaticClass();
	GameStateClass = ABSGameState::StaticClass();
	HUDClass = ABSHUD::StaticClass();
}

bool ABSGameMode::Soak() const
{
	const UBSAssets* As = UBSAssets::Get(this);
	return As && As->bSoak;
}

ABSGameState* ABSGameMode::Gs() const
{
	return GetGameState<ABSGameState>();
}

void ABSGameMode::InitGame(const FString& Name, const FString& Options, FString& Error)
{
	Super::InitGame(Name, Options, Error);
	bLobby = !UGameplayStatics::ParseOption(Options, TEXT("bslobby")).IsEmpty();
	SetUp(Options);
}

void ABSGameMode::SetUp(const FString& Options)
{
	bEmpty = bRivals = bLearn = false;
	Camp = nullptr;
	CampN = -1;
	Boss.Reset();
	Later.Reset();
	Sense.Reset();
	const UBSAssets* As = UBSAssets::Get(this);
	MapId = UGameplayStatics::ParseOption(Options, TEXT("bsmap"));
	if (!FBSMap::Find(MapId))
	{
		MapId = As && FBSMap::Find(As->MapId) ? As->MapId : FString(TEXT("harbor_night"));
	}
	if (FBSMap::Find(MapId)->Team == 2)
	{
		MapId = FBSMap::Get(TEXT("killhouse_1")).IsValid() ? TEXT("killhouse_1") : TEXT("killhouse");
	}
	if (!UGameplayStatics::ParseOption(Options, TEXT("bsrank")).IsEmpty() && !FBSMap::IsRanked(MapId))
	{
		MapId = TEXT("dunes");
	}
	Map = FBSMap::Get(MapId);
	const FString M = UGameplayStatics::ParseOption(Options, TEXT("bsmode"));
	const FString L = UGameplayStatics::ParseOption(Options, TEXT("bslevel"));
	Level = L.IsEmpty() ? 1 : FMath::Clamp(FCString::Atoi(*L), 0, 2);
	Skill = Level;
	static const int32 Strength[] = { 850, 1050, 1300 };
	Rating = Strength[Level];
	const FString Rk = UGameplayStatics::ParseOption(Options, TEXT("bsrank"));
	bRanked = !Rk.IsEmpty();
	if (bRanked)
	{
		// the bots grow with whoever hosts: easy at 750, normal at 1050, hard at 1350 and a little past it
		Rating = FMath::Clamp(FCString::Atoi(*Rk), 500, 2200);
		Skill = UBSProfile::BotSkill(Rating);
		Level = FMath::Clamp(FMath::RoundToInt32(Skill), 0, 2);
	}
	const FBSMap::FEntry* E = FBSMap::Find(MapId);
	if (E->Team == 2)
	{
		Mode = EBSMode::Kill;
		PerSide = 0;
	}
	else if (As && (!As->bInMatch || !As->WatchFile.IsEmpty()))
	{
		// only the menu: the map stands empty behind it
		Mode = EBSMode::Free;
		PerSide = 0;
		bEmpty = true;
	}
	else if (M == TEXT("dm") || !As)
	{
		Mode = EBSMode::Free;
		PerSide = 4;
	}
	else
	{
		Mode = EBSMode::Bomb;
		PerSide = E->Team == 1 ? 1 : 4;
		bRivals = PerSide == 4 && !bRanked && (M == TEXT("rivals") || As->bRivalTest);
		if (M == TEXT("camp"))
		{
			CampN = FMath::Clamp(FCString::Atoi(*UGameplayStatics::ParseOption(Options, TEXT("bsmission"))), 0, BSCamp::Num - 1);
			Camp = &BSCamp::Mission(CampN);
			Home = Camp->Home();
			Skill = FMath::Max(0.3f, Camp->Skill - 0.12f * FMath::Clamp(FCString::Atoi(*UGameplayStatics::ParseOption(Options, TEXT("bsease"))), 0, 4));
			Level = FMath::Clamp(FMath::RoundToInt32(Skill), 0, 2);
		}
		bLearn = PerSide == 4 && !bRivals;
		if (bLearn)
		{
			Rivals = FBSRivals();
			Rivals.File = TEXT("Habits.json");
			Rivals.Load();
		}
		if (bRivals)
		{
			Rivals = FBSRivals();
			Rivals.Load();
			Home = uint8(FMath::RandRange(0, 1));
			Skill = Rivals.Skill();
			Level = FMath::Clamp(FMath::RoundToInt32(Skill), 0, 2);
			UE_LOG(LogTemp, Display, TEXT("Block Strike: rivals %s"), *Rivals.Tell(*Map));
		}
	}
}

void ABSGameMode::InitGameState()
{
	Super::InitGameState();
	Tell();
}

void ABSGameMode::Tell()
{
	if (ABSGameState* S = Gs())
	{
		if (const UBSAssets* As = UBSAssets::Get(this)) { S->PlanMode = uint8(As->PlayMode); S->PlanLevel = uint8(As->Level); S->PlanMission = uint8(As->Mission); }
		S->Mission = Camp ? uint8(CampN) : 255;
		S->MapId = MapId;
		S->Mode = Mode;
		S->bRanked = bRanked && Mode == EBSMode::Bomb;
		S->bRivals = bRivals;
		S->OnRep_MapId();
	}
}

void ABSGameMode::BeginPlay()
{
	Super::BeginPlay();
	if (bLobby)
	{
		Gs()->Phase = EBSPhase::Lobby;
		Gs()->EndsAt = 0.f;
		bOpen = true;
		return;
	}
	Launch();
}

void ABSGameMode::PostLogin(APlayerController* New)
{
	ABSPlayerController* Pc = Cast<ABSPlayerController>(New);
	if (Pc && !Pc->Seat.IsEmpty() && IsMatch())
	{
		// his old connection may not know yet that it is dead
		for (TActorIterator<ABSPlayerController> It(GetWorld()); It; ++It)
		{
			if (*It == Pc || It->Seat != Pc->Seat || It->IsLocalController()) { continue; }
			Keep(*It);
			if (UNetConnection* C = Cast<UNetConnection>(It->Player)) { C->Close(); }
		}
		Pc->bBack = Seats.Contains(Pc->Seat);
	}
	Super::PostLogin(New);
	if (ABSPlayerState* S = New ? New->GetPlayerState<ABSPlayerState>() : nullptr) { S->bHost = New->IsLocalController(); }
}

FString ABSGameMode::InitNewPlayer(APlayerController* New, const FUniqueNetIdRepl& Id, const FString& Options, const FString& Portal)
{
	if (ABSPlayerController* Pc = Cast<ABSPlayerController>(New)) { Pc->Seat = UGameplayStatics::ParseOption(Options, TEXT("bsseat")).Left(40); }
	return Super::InitNewPlayer(New, Id, Options, Portal);
}

/** A match is going on that somebody can leave and come back to. */
bool ABSGameMode::IsMatch() const
{
	const ABSGameState* S = Gs();
	return S && bOpen && !bEmpty && S->Phase != EBSPhase::Lobby && !GetWorld()->bIsTearingDown;
}

void ABSGameMode::Keep(ABSPlayerController* Who)
{
	ABSPlayerState* S = Who ? Who->GetPlayerState<ABSPlayerState>() : nullptr;
	if (!S || Who->bKept || Who->IsLocalController() || !IsMatch() || S->Team > 1) { return; }
	Who->bKept = true;
	FSeat Sit;
	Sit.Name = S->GetPlayerName(); Sit.Team = S->Team; Sit.Kills = S->Kills; Sit.Deaths = S->Deaths;
	FBSReport::FMan& M = Rep.Man(Who->Seat.IsEmpty() ? Sit.Name : Who->Seat);
	M.Name = Sit.Name; M.Team = Sit.Team; M.Kills = Sit.Kills; M.Deaths = Sit.Deaths;
	if (Gs()->Phase != EBSPhase::Done)
	{
		++M.Drops;
		Say(FString(), 255, Sit.Name + TEXT(" has dropped out"), true, false);
	}
	ABSCharacter* Body = Cast<ABSCharacter>(Who->GetPawn());
	if (Mode != EBSMode::Free && Gs()->Phase != EBSPhase::Done)
	{
		if (ABSBot* Bot = SpawnBot(Sit.Team, Count(Sit.Team, false)))
		{
			Sit.Bot = Bot;
			if (Body && !Body->bDead)
			{
				// the same man goes on, with somebody else inside
				const FRotator Look = Who->GetControlRotation();
				Body->WantFire(false);
				Body->bWantUse = false;
				Body->BotSpread = 0.f;
				Who->UnPossess();
				Body->SetAutonomousProxy(false);
				Bot->Possess(Body);
				Bot->SetControlRotation(Look);
				Bot->Brief(FMath::RandHelper(PerSide > 0 ? PerSide : 4));
				Bot->Onward();
			}
		}
	}
	UE_LOG(LogTemp, Display, TEXT("Scarline: seat kept for %s, team %d, %d-%d, bot %d, body %d"), *Sit.Name, Sit.Team, Sit.Kills, Sit.Deaths, Sit.Bot.IsValid() ? 1 : 0, Body && !Body->bDead ? 1 : 0);
	if (!Who->Seat.IsEmpty()) { Seats.Add(Who->Seat, Sit); }
}

bool ABSGameMode::TakeSeat(ABSPlayerController* Who)
{
	ABSPlayerState* S = Who->GetPlayerState<ABSPlayerState>();
	FSeat Sit;
	if (!S || !Seats.RemoveAndCopyValue(Who->Seat, Sit)) { return false; }
	S->Kills = Sit.Kills;
	S->Deaths = Sit.Deaths;
	Say(FString(), 255, Sit.Name + TEXT(" is back"), true, false);
	ABSBot* Bot = Sit.Bot.Get();
	const ABSPlayerState* Bs = Bot ? Bot->GetPlayerState<ABSPlayerState>() : nullptr;
	ABSCharacter* Body = Bot ? Cast<ABSCharacter>(Bot->GetPawn()) : nullptr;
	UE_LOG(LogTemp, Display, TEXT("Scarline: seat given back to %s, team %d, %d-%d, bot %d, body %d"), *Sit.Name, Bs ? Bs->Team : Sit.Team, Sit.Kills, Sit.Deaths, Bs ? 1 : 0, Body && !Body->bDead ? 1 : 0);
	if (!Bs)
	{
		// his bot has made room for somebody else, or there was none
		GiveTeam(S, Mode == EBSMode::Free ? -1 : int32(Sit.Team));
		return Mode != EBSMode::Free && Gs()->Phase != EBSPhase::Freeze;
	}
	S->Team = Bs->Team;
	if (Body && !Body->bDead)
	{
		const FRotator Look = Bot->GetControlRotation();
		Bot->UnPossess();
		Body->WantFire(false);
		Body->bWantUse = false;
		Body->BotSpread = 0.f;
		Who->Possess(Body);
		Who->ClientSetRotation(Look, true);
		Who->SetControlRotation(Look);
		Bot->Destroy();
		return true;
	}
	Bot->Destroy();
	return Gs()->Phase != EBSPhase::Freeze;
}

void ABSGameMode::Say(const FString& Who, uint8 Team, const FString& Text, bool bAll, bool bDead)
{
	for (TActorIterator<ABSPlayerController> It(GetWorld()); It; ++It)
	{
		const ABSPlayerState* P = It->GetPlayerState<ABSPlayerState>();
		if (P && !It->bKept && (bAll || P->Team == Team)) { It->ClientHear(Who, Team, Text, bAll, bDead); }
	}
}

void ABSGameMode::Point(ABSPlayerController* Who, uint8 Kind, const FVector& At)
{
	const ABSPlayerState* S = Who->GetPlayerState<ABSPlayerState>();
	const ABSGameState* G = Gs();
	if (!S || S->Team > 1 || Mode == EBSMode::Free || !IsMatch()) { return; }
	for (TActorIterator<ABSPlayerController> It(GetWorld()); It; ++It)
	{
		const ABSPlayerState* P = It->GetPlayerState<ABSPlayerState>();
		if (P && P->Team == S->Team) { It->ClientPing(S->GetPlayerName(), Kind, At); }
	}
	if (Kind == BSPoint::Enemy) { CallAt[S->Team] = At; CallT[S->Team] = GetWorld()->GetTimeSeconds(); }
	if (Kind != BSPoint::Go && Kind != BSPoint::Wait && Kind != BSPoint::Help) { return; }
	TArray<ABSBot*> L;
	for (TActorIterator<ABSBot> It(GetWorld()); It; ++It)
	{
		const ABSCharacter* C = Cast<ABSCharacter>(It->GetPawn());
		if (C && !C->bDead && C->Team == S->Team) { L.Add(*It); }
	}
	const FVector To = Kind == BSPoint::Wait ? FVector(Who->GetPawn() ? Who->GetPawn()->GetActorLocation() : At) : At;
	L.Sort([To](const ABSBot& A, const ABSBot& B) { return FVector::DistSquared(A.GetPawn()->GetActorLocation(), To) < FVector::DistSquared(B.GetPawn()->GetActorLocation(), To); });
	// attackers all go to a site they are sent to; otherwise the two who are nearest
	const bool bAllGo = Kind == BSPoint::Wait || (Kind == BSPoint::Go && S->Team == 0 && G->SiteAt(At, 1200.f) >= 0);
	int32 N = 0;
	FString First;
	for (ABSBot* B : L)
	{
		if (N >= (bAllGo ? 9 : 2)) { break; }
		if (!B->Asked(Kind, At, To)) { continue; }
		if (!N++ && B->PlayerState) { First = B->PlayerState->GetPlayerName(); }
	}
	UE_LOG(LogTemp, Display, TEXT("Scarline: %s points, kind %d, %d bots answer"), *S->GetPlayerName(), Kind, N);
	if (N)
	{
		const int32 Si = G->SiteAt(At, 1200.f);
		Say(First, S->Team, Kind == BSPoint::Wait ? FString(TEXT("Waiting")) : Kind == BSPoint::Help ? FString(TEXT("Coming")) : Si < 0 ? FString(TEXT("On my way")) : FString(TEXT("Going ")) + (Si ? TEXT("B") : TEXT("A")), false, false);
	}
}

/** The match is over, or the host closes it: written down here and sent to everybody. */
void ABSGameMode::Report(bool bWhole)
{
	const ABSGameState* S = Gs();
	if (Rep.Map.IsEmpty() || !S || Mode == EBSMode::Kill || (!bWhole && !Rep.Rounds.Num())) { return; }
	Rep.At = FDateTime::UtcNow().ToUnixTimestamp();
	Rep.Secs = S->Clock() - RepFrom;
	Rep.T = S->ScoreT; Rep.CT = S->ScoreCT;
	Rep.bWhole = bWhole;
	for (const APlayerState* P : S->PlayerArray)
	{
		const ABSPlayerState* B = Cast<ABSPlayerState>(P);
		if (!B || B->Team > 1) { continue; }
		const ABSPlayerController* Pc = Cast<ABSPlayerController>(B->GetOwningController());
		if (Pc && Pc->bKept) { continue; }
		FBSReport::FMan& M = Rep.Man(Pc && !Pc->Seat.IsEmpty() ? Pc->Seat : B->GetPlayerName());
		M.Name = B->GetPlayerName(); M.Team = B->Team; M.bBot = B->IsABot(); M.Kills = B->Kills; M.Deaths = B->Deaths;
	}
	UE_LOG(LogTemp, Display, TEXT("Scarline: report\n%s"), *Rep.Words());
	if (UBSReports* R = UBSReports::Get(this)) { R->Keep(Rep); }
	if (bWhole)
	{
		const TArray<uint32> P = Rep.Pack();
		UE_LOG(LogTemp, Display, TEXT("Scarline: report packed, %d numbers"), P.Num());
		for (TActorIterator<ABSPlayerController> It(GetWorld()); It && P.Num(); ++It) { if (!It->IsLocalController() && !It->bKept) { It->ClientReport(P); } }
	}
	Rep = FBSReport();
}

void ABSGameMode::EndPlay(const EEndPlayReason::Type Reason)
{
	Report(false);
	Super::EndPlay(Reason);
}

void ABSGameMode::Plan(const FString& InMap, int32 InMode, int32 InLevel, int32 InMission)
{
	ABSGameState* S = Gs();
	if (!S || S->Phase != EBSPhase::Lobby) { return; }
	S->PlanMode = uint8(InMode);
	S->PlanLevel = uint8(InLevel);
	S->PlanMission = uint8(InMission);
	if (S->MapId != InMap) { S->MapId = InMap; S->OnRep_MapId(); }
	S->ForceNetUpdate();
}

void ABSGameMode::TickLobby()
{
	ABSGameState* S = Gs();
	int32 Ready = 0;
	const int32 N = S->People(Ready);
	if (!N || Ready < N) { S->EndsAt = 0.f; return; }
	if (S->EndsAt <= 0.f) { S->EndsAt = S->Clock() + 3.f; }
	else if (S->Clock() >= S->EndsAt) { Begin(); }
}

/** Everybody is ready: the plan becomes a match. */
void ABSGameMode::Begin()
{
	UBSAssets* As = UBSAssets::Get(this);
	ABSGameState* S = Gs();
	if (!As || !S) { return; }
	const UBSProfile* P = UBSProfile::Get(this);
	As->bInMatch = true;
	As->PlayMode = S->PlanMode;
	As->Level = S->PlanLevel;
	As->Mission = S->PlanMission;
	SetUp(TEXT("?") + As->Options(P ? P->Mmr : 1000));
	S->EndsAt = S->CoinAt = 0.f;
	S->Round = S->Wave = S->Left = 0;
	S->Gone.Reset();
	Tell();
	ResetScores();
	for (APlayerState* Q : S->PlayerArray)
	{
		if (ABSPlayerState* B = Cast<ABSPlayerState>(Q)) { B->Team = B->WantTeam = 255; }
	}
	int32 R = 0;
	UE_LOG(LogTemp, Display, TEXT("Block Strike: lobby starts %s, plan %d, %d people"), *MapId, S->PlanMode, S->People(R));
	Launch();
	S->ForceNetUpdate();
}

/** After the last screen everybody is back in the lobby, with the same plan. */
void ABSGameMode::ToLobby()
{
	ABSGameState* S = Gs();
	UBSAssets* As = UBSAssets::Get(this);
	bEmpty = true;
	TArray<ABSBot*> L;
	for (TActorIterator<ABSBot> It(GetWorld()); It; ++It) { L.Add(*It); }
	Tidy();
	for (ABSBot* B : L) { B->Destroy(); }
	ResetScores();
	S->Mode = EBSMode::Free;
	S->Phase = EBSPhase::Lobby;
	S->EndsAt = 0.f;
	S->Msg.Empty();
	S->bRanked = S->bRivals = false;
	S->Mission = 255;
	Camp = nullptr;
	if (As && As->PlayMode == UBSAssets::Campaign) { S->PlanMission = uint8(As->Mission); S->MapId = BSCamp::Mission(As->Mission).Map; As->MapId = S->MapId; }
	S->Gone.Reset();
	if (S->Built) { S->Built->Destroy(); S->Built = nullptr; } // whole again
	for (APlayerState* Q : S->PlayerArray)
	{
		if (ABSPlayerState* B = Cast<ABSPlayerState>(Q)) { B->Team = B->WantTeam = 255; B->bReady = false; }
	}
	if (As) { As->bInMatch = false; }
	S->OnRep_MapId();
	S->ForceNetUpdate();
}

/** Strong enough to be worth beating, whoever is playing: a little better while people walk over them, a little worse while they get nowhere. Ranked is what the rank says. */
void ABSGameMode::Pace()
{
	const ABSGameState* S = Gs();
	int32 K = 0, D = 0, N = 0;
	for (const APlayerState* P : S->PlayerArray) { if (const ABSPlayerState* B = Cast<ABSPlayerState>(P); B && !B->IsABot() && B->Team < 2) { K += B->Kills; D += B->Deaths; ++N; } }
	if (S->Round > 1 && N && !bRanked && !bRivals && !Camp && !Soak() && K >= SumKills && D >= SumDeaths)
	{
		const float Went = float((K - SumKills) - (D - SumDeaths)) / N;
		Skill = FMath::Clamp(Skill + (Went > 1.5f ? 0.12f : Went > 0.6f ? 0.06f : Went < -0.4f ? -0.05f : 0.f), FMath::Max(0.f, SkillFrom - 0.35f), FMath::Min(3.f, SkillFrom + 0.9f));
	}
	SumKills = K;
	SumDeaths = D;
}

void ABSGameMode::Launch()
{
	bOpen = true;
	// a house full of them at once is hard enough
	if (Mode == EBSMode::Kill) { Skill = FMath::Max(0.f, Skill - 0.4f); }
	SkillFrom = Skill;
	if (Map.IsValid() && !bEmpty && Mode != EBSMode::Kill && !Map->Sites.Num()) { Sense = FBSSense::Of(*Map); }
	else if (Map.IsValid() && !bEmpty && Mode == EBSMode::Free) { Sense = FBSSense::Of(*Map); }
	FillBots();
	if (Mode == EBSMode::Bomb)
	{
		StartRound();
		return;
	}
	Gs()->Phase = EBSPhase::Live;
	if (Mode != EBSMode::Kill)
	{
		RespawnAll();
	}
	if (Mode == EBSMode::Free)
	{
		Gs()->EndsAt = Gs()->Clock() + 300.f;
	}
	if (Mode == EBSMode::Kill)
	{
		StartWave();
	}
}

int32 ABSGameMode::Count(uint8 Team, bool bBots) const
{
	int32 N = 0;
	for (const APlayerState* P : GameState->PlayerArray)
	{
		const ABSPlayerState* S = Cast<ABSPlayerState>(P);
		N += S && S->Team == Team && (!bBots || S->IsABot()) ? 1 : 0;
	}
	return N;
}

int32 ABSGameMode::Alive(uint8 Team) const
{
	int32 N = 0;
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
	{
		N += !It->bDead && It->Team == Team && It->GetController() ? 1 : 0;
	}
	return N;
}

void ABSGameMode::GiveTeam(ABSPlayerState* S, int32 Want)
{
	if (Mode == EBSMode::Kill)
	{
		S->Team = 1;
		// the bot that kept the first man company leaves when a second one comes
		for (TActorIterator<ABSBot> It(GetWorld()); It && Count(1, false) - Count(1, true) > 1; ++It)
		{
			const ABSPlayerState* Bs = It->GetPlayerState<ABSPlayerState>();
			if (Bs && Bs->Team == 1)
			{
				if (APawn* Pw = It->GetPawn())
				{
					Pw->Destroy();
				}
				It->Destroy();
				break;
			}
		}
		return;
	}
	const int32 A = Count(0, false) - Count(0, true), B = Count(1, false) - Count(1, true);
	S->Team = bRivals || Camp ? Home : B < A ? 1 : A < B ? 0 : uint8(FMath::RandRange(0, 1)); // against the rivals everybody is on one side
	if (Want >= 0 && !Camp && Count(uint8(Want), false) - Count(uint8(Want), true) < PerSide) { S->Team = uint8(Want); }
	if (Count(S->Team, false) <= Places(S->Team))
	{
		return;
	}
	// one bot of that side makes room: a dead one if there is one, and not the man with the bomb if it can be helped
	ABSBot* Out = nullptr;
	int32 Best = -1;
	for (TActorIterator<ABSBot> It(GetWorld()); It; ++It)
	{
		const ABSPlayerState* Bs = It->GetPlayerState<ABSPlayerState>();
		const ABSCharacter* Pw = Cast<ABSCharacter>(It->GetPawn());
		const int32 W = !Bs || Bs->Team != S->Team ? -1 : !Pw || Pw->bDead ? 2 : Pw->bHasBomb ? 0 : 1;
		if (W > Best) { Best = W; Out = *It; }
	}
	if (Out)
	{
		if (ABSCharacter* Pw = Cast<ABSCharacter>(Out->GetPawn()))
		{
			if (Pw->bHasBomb)
			{
				DropBomb(Pw->GetActorLocation());
			}
			Pw->Destroy();
		}
		Out->Destroy();
	}
}

void ABSGameMode::Logout(AController* Exiting)
{
	Keep(Cast<ABSPlayerController>(Exiting));
	if (const ABSCharacter* Pw = Exiting ? Cast<ABSCharacter>(Exiting->GetPawn()) : nullptr)
	{
		if (Pw->bHasBomb && !GetWorld()->bIsTearingDown)
		{
			DropBomb(Pw->GetActorLocation());
		}
	}
	Super::Logout(Exiting);
	if (!GetWorld()->bIsTearingDown && Mode == EBSMode::Free)
	{
		FTimerHandle Th;
		GetWorldTimerManager().SetTimer(Th, FTimerDelegate::CreateWeakLambda(this, [this]() { FillBots(); RespawnAll(true); }), 1.f, false);
	}
}

ABSBot* ABSGameMode::SpawnBot(uint8 Team, int32 N)
{
	FActorSpawnParameters Pr;
	Pr.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ABSBot* Bot = GetWorld()->SpawnActor<ABSBot>(ABSBot::StaticClass(), FTransform::Identity, Pr);
	if (ABSPlayerState* S = Bot ? Bot->GetPlayerState<ABSPlayerState>() : nullptr)
	{
		S->SetIsABot(true);
		S->Team = Team;
		{
			// one of each before there are two of the same
			int32 Have[ABSBot::Kinds] = {};
			for (TActorIterator<ABSBot> It(GetWorld()); It; ++It) { const ABSPlayerState* Q = It->GetPlayerState<ABSPlayerState>(); if (*It != Bot && Q && Q->Team == Team) { ++Have[It->Style]; } }
			Bot->Style = FMath::RandHelper(ABSBot::Kinds);
			for (int32 I = 0; I < ABSBot::Kinds; ++I) { const int32 Q = (Bot->Style + I) % ABSBot::Kinds; if (!Have[Q]) { Bot->Style = Q; break; } }
		}
		TSet<FString> Used;
		for (const APlayerState* P : GameState->PlayerArray)
		{
			Used.Add(P->GetPlayerName());
		}
		const TArrayView<const TCHAR*> Names = Team == 1 ? MakeArrayView(NamesCT) : MakeArrayView(NamesT);
		FString Name = Names[N % Names.Num()];
		for (const TCHAR* Q : Names)
		{
			if (Used.Contains(Name))
			{
				Name = Q;
			}
		}
		if (Camp && Team == Home) { Bot->Cap = 1.25f; }
		if (Camp && Team != Home)
		{
			// the squad of this mission, its captain first
			const FBSSquad& Q = BSCamp::Squad(CampN / BSCamp::Each);
			const ABSPlayerState* Real[2] = { nullptr, nullptr };
			for (const APlayerState* P : GameState->PlayerArray) { const ABSPlayerState* B = Cast<ABSPlayerState>(P); if (B && !B->IsABot() && !Real[0]) { Real[0] = B; } else if (B && !B->IsABot() && !Real[1]) { Real[1] = B; } }
			int32 Who = -1;
			auto Called = [&](int32 I) { return Camp->bMirror && I < 2 && Real[I] ? Real[I]->GetPlayerName().Left(16).Reverse() : FString(Q.Men[I]); };
			for (int32 I = 0; I < 6 && Who < 0; ++I) { if (!Used.Contains(Called(I))) { Who = I; } }
			S->SetPlayerName(Who >= 0 ? Called(Who) : FString::Printf(TEXT("%s %d"), Q.Men[N % 6], N));
			if (Camp->bMirror)
			{
				const ABSPlayerState* Of = Real[FMath::Max(0, Who) % 2] ? Real[FMath::Max(0, Who) % 2] : Real[0];
				if (Of) { S->Worn = Of->Worn; }
			}
			else if (CampN / BSCamp::Each == BSCamp::Squads - 1 && Who >= 0 && Who < FBSRivals::Num)
			{
				Bot->Rival = Who;
				S->Worn = FBSRivals::Kit(Who);
			}
			else if (Who == 0) { S->Worn = FBSRivals::Kit(CampN / BSCamp::Each); S->Worn.RemoveAll([](const FString& W) { return !W.StartsWith(TEXT("glove")); }); S->Worn.Add(FString::Printf(TEXT("%s=%s"), *FString(Q.Skin).Replace(TEXT("cp_kar"), TEXT("karambit")).Replace(TEXT("cp_"), TEXT("")), Q.Skin)); }
			if (Who == 0 && Camp->Kind == FBSMission::Hunt) { Boss = Bot; Bot->Style = ABSBot::Anchor; }
			if (Camp->bScopes) { Bot->Style = ABSBot::Sniper; }
			S->OnRep_Worn();
			return Bot;
		}
		if (bRivals && Team != Home)
		{
			// the first of the three who isn't here yet
			for (int32 I = 0; I < FBSRivals::Num && Bot->Rival < 0; ++I)
			{
				if (!Used.Contains(FBSRivals::Name(I))) { Bot->Rival = I; }
			}
			if (Bot->Rival >= 0)
			{
				S->SetPlayerName(FBSRivals::Name(Bot->Rival));
				S->Worn = FBSRivals::Kit(Bot->Rival);
				S->OnRep_Worn();
				return Bot;
			}
		}
		S->SetPlayerName(Name);
		// some of them have been opening cases too
		if (FMath::FRand() < 0.6f)
		{
			TMap<FString, TArray<FString>> By;
			for (const auto& P : UBSProfile::Skins())
			{
				if (UBSProfile::SellPrice(P.Key) > 0)
				{
					By.FindOrAdd(P.Value.Weapon).Add(P.Key);
				}
			}
			for (const auto& P : By)
			{
				if (P.Key == TEXT("sticker"))
				{
					for (const TCHAR* W : { TEXT("ak"), TEXT("m4"), TEXT("awp"), TEXT("deagle") })
					{
						FString Four;
						for (int32 I = 0; I < 4; ++I) { Four += (I ? TEXT(",") : TEXT("")) + (FMath::FRand() < 0.4f ? P.Value[FMath::RandHelper(P.Value.Num())] : FString()); }
						S->Worn.Add(FString::Printf(TEXT("s:%s=%s"), W, *Four));
					}
				}
				else if (FMath::FRand() < 0.5f)
				{
					S->Worn.Add(P.Key + TEXT("=") + P.Value[FMath::RandHelper(P.Value.Num())]);
				}
			}
			S->OnRep_Worn();
		}
	}
	return Bot;
}

void ABSGameMode::FillBots()
{
	for (uint8 Team = 0; Team < 2; ++Team)
	{
		for (int32 N = Count(Team, false); N < Places(Team); ++N)
		{
			if (!SpawnBot(Team, N))
			{
				return;
			}
		}
	}
}

FVector ABSGameMode::NearestOpen(const FVector& P) const
{
	if (!Map.IsValid())
	{
		return P;
	}
	const int32 C = Map->Cell(P), X = C % Map->W, Y = C / Map->W;
	for (int32 R = 0; R < 8; ++R)
	{
		for (int32 Dy = -R; Dy <= R; ++Dy)
		{
			for (int32 Dx = -R; Dx <= R; ++Dx)
			{
				const int32 Nx = X + Dx, Ny = Y + Dy;
				if (FMath::Max(FMath::Abs(Dx), FMath::Abs(Dy)) == R && Nx >= 0 && Ny >= 0 && Nx < Map->W && Ny < Map->H && Map->Open[Ny * Map->W + Nx])
				{
					return Map->Mid(Ny * Map->W + Nx);
				}
			}
		}
	}
	return P;
}

bool ABSGameMode::FindSpawn(uint8 Team, FTransform& Out) const
{
	if (!Map.IsValid())
	{
		return false;
	}
	const FVector Centre(Map->W * 100.f, Map->H * 100.f, 94.f);
	if (Mode == EBSMode::Free || (Mode == EBSMode::Kill && Team == 0))
	{
		// somewhere nobody is looking: far from every living man and out of his sight
		float Best = -1.f;
		FVector At = FVector::ZeroVector;
		for (int32 I = 0; I < 60; ++I)
		{
			const int32 K = FMath::RandHelper(Map->Open.Num());
			const TCHAR Ch = Map->At(K % Map->W, K / Map->W);
			if (!Map->Open[K] || (Mode == EBSMode::Kill && Ch != TEXT('.')))
			{
				continue;
			}
			const FVector P = Map->Mid(K, 94.f);
			float Near = 5000.f;
			for (TActorIterator<ABSCharacter> C(GetWorld()); C; ++C)
			{
				if (C->bDead)
				{
					continue;
				}
				float D = FVector::Dist2D(C->GetActorLocation(), P);
				FHitResult H;
				if (D < 150.f)
				{
					D = -1.f;
				}
				else if ((Mode == EBSMode::Free || C->Team == 1) && !GetWorld()->LineTraceSingleByChannel(H, C->EyePos(), P + FVector(0.f, 0.f, 60.f), ECC_Visibility))
				{
					D *= 0.25f;
				}
				else if (Mode == EBSMode::Kill && C->Team == 0)
				{
					D = FMath::Max(D, 1500.f);
				}
				Near = FMath::Min(Near, D);
			}
			if (Near > Best)
			{
				Best = Near;
				At = P;
			}
		}
		Out = FTransform(FRotator(0.f, (Centre - At).Rotation().Yaw, 0.f), At);
		return Best >= 0.f;
	}
	if (Camp && OnSite(Team, Out)) { return true; }
	const TCHAR Want = Team == 1 ? TEXT('U') : TEXT('T');
	TArray<int32> Free, Any;
	for (int32 K = 0; K < Map->Open.Num(); ++K)
	{
		if (!Map->Open[K] || Map->At(K % Map->W, K / Map->W) != Want)
		{
			continue;
		}
		Any.Add(K);
		bool bTaken = false;
		for (TActorIterator<ABSCharacter> C(GetWorld()); C && !bTaken; ++C)
		{
			bTaken = !C->bDead && FVector::Dist2D(C->GetActorLocation(), Map->Mid(K)) < 150.f;
		}
		if (!bTaken)
		{
			Free.Add(K);
		}
	}
	const TArray<int32>& From = Free.Num() ? Free : Any;
	if (!From.Num())
	{
		return false;
	}
	const FVector At = Map->Mid(From[FMath::RandHelper(From.Num())], 94.f);
	Out = FTransform(FRotator(0.f, (Centre - At).Rotation().Yaw, 0.f), At);
	return true;
}

void ABSGameMode::RestartPlayer(AController* NewPlayer)
{
	if (!NewPlayer || NewPlayer->IsPendingKillPending())
	{
		return;
	}
	if (bEmpty || (bLobby && Gs() && Gs()->Phase == EBSPhase::Lobby) || (Soak() && NewPlayer->IsPlayerController()))
	{
		return;
	}
	ABSPlayerState* S = NewPlayer->GetPlayerState<ABSPlayerState>();
	const bool bNew = S && S->Team == 255;
	if (bNew)
	{
		// the sign-in name is the PC's name and a long number
		FString Short, Rest;
		if (S->GetPlayerName().Split(TEXT("-"), &Short, &Rest) && Short.Len() > 1)
		{
			S->SetPlayerName(Short.Left(16));
		}
		ABSPlayerController* Own = Cast<ABSPlayerController>(NewPlayer);
		if (Own && Own->bBack) { Own->bBack = false; if (TakeSeat(Own)) { return; } }
		if (S->Team == 255) { GiveTeam(S); }
	}
	// people who arrive in the middle of a round watch until the next one
	if (!bOpen || (bNew && Mode == EBSMode::Bomb && Gs()->Phase != EBSPhase::Freeze))
	{
		return;
	}
	const uint8 Team = S ? S->Team : 0;
	if (Camp && Camp->Kind == FBSMission::Stand && Team != Home && NewPlayer->IsA<ABSBot>())
	{
		// only so many at a time
		if (Came >= MayCome) { Later.AddUnique(Cast<ABSBot>(NewPlayer)); return; }
		++Came;
	}
	if (APawn* OldPawn = NewPlayer->GetPawn())
	{
		NewPlayer->UnPossess();
		OldPawn->Destroy();
	}
	FTransform At;
	if (!FindSpawn(Team, At))
	{
		Super::RestartPlayer(NewPlayer);
		return;
	}
	FActorSpawnParameters Pr;
	Pr.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	if (ABSCharacter* C = GetWorld()->SpawnActor<ABSCharacter>(ABSCharacter::StaticClass(), At, Pr))
	{
		C->SetTeam(Team);
		NewPlayer->Possess(C);
		if (Mode == EBSMode::Free)
		{
			C->SafeUntil = GetWorld()->GetTimeSeconds() + 1.5f;
		}
		if (ABSBot* B = Cast<ABSBot>(NewPlayer))
		{
			const int32 Pick = FMath::RandHelper(100);
			int32 Gun = Pick < 12 ? (Pick < 5 ? int32(BSGuns::R700) : int32(BSGuns::AWP)) : Team == 0 ? (Pick < 35 ? int32(BSGuns::G3) : int32(BSGuns::AK)) : (Pick < 35 ? int32(BSGuns::G36) : int32(BSGuns::M4));
			if (B->Can(ABSBot::Aims) && B->Rival < 0)
			{
				// one long gun on a side, in the hands of the man who likes it; the rest carry rifles
				bool bLong = false;
				for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It) { bLong = bLong || (*It != C && !It->bDead && It->Team == Team && It->Controller && !It->IsPlayerControlled() && BSGuns::List[FMath::Min<int32>(It->Rifle, BSGuns::Num - 1)].bSniper); }
				const bool bTake = !bLong && Pick < (B->Style == ABSBot::Sniper ? 80 : 4);
				Gun = bTake ? (Pick % 3 == 0 ? int32(BSGuns::R700) : int32(BSGuns::AWP)) : BSGuns::List[Gun].bSniper ? (Team == 0 ? int32(BSGuns::AK) : int32(BSGuns::M4)) : Gun;
			}
			C->Rifle = B->Rival >= 0 ? FBSRivals::Gun(B->Rival, Team) : Gun;
			if (Camp)
			{
				if (Camp->bScopes && Team != Home) { C->Rifle = Pick % 2 ? int32(BSGuns::AWP) : int32(BSGuns::R700); }
				if (Camp->bMirror && Team != Home)
				{
					// what the people themselves carry
					TArray<int32> Own;
					for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It) { if (It->IsPlayerControlled() && BSGuns::List[FMath::Min<int32>(It->Rifle, BSGuns::Num - 1)].Slot == 1) { Own.Add(It->Rifle); } }
					if (Own.Num() && Pick < 60) { C->Rifle = Own[Pick % Own.Num()]; }
				}
				C->Rifle = Gs()->Allowed(C->Rifle);
				if (IsBoss(B)) { C->Health = CampN > 8 ? 250.f : 200.f; }
			}
			C->Knife = B->Rival >= 0 ? FBSRivals::Knife(B->Rival) : BSGuns::Karambit + FMath::RandHelper(7);
			C->Equip(C->Rifle);
			B->Brief(FMath::RandHelper(100));
		}
		NewPlayer->ClientSetRotation(At.Rotator(), true);
		NewPlayer->SetControlRotation(At.Rotator());
	}
}

void ABSGameMode::RespawnAll(bool bOnlyMissing)
{
	TArray<AController*> All;
	for (FConstControllerIterator It = GetWorld()->GetControllerIterator(); It; ++It)
	{
		if (It->IsValid() && (!bOnlyMissing || !(*It)->GetPawn()))
		{
			All.Add(It->Get());
		}
	}
	for (AController* C : All)
	{
		RestartPlayer(C);
	}
}

/** Everything a round leaves lying about. */
void ABSGameMode::Tidy()
{
	TArray<AActor*> Old;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->IsA<ABSNade>() || It->IsA<ABSSmoke>() || It->IsA<ABSBomb>() || It->IsA<ABSDrop>() || It->IsA<ABSCharacter>())
		{
			Old.Add(*It);
		}
	}
	for (AActor* A : Old)
	{
		if (ABSCharacter* C = Cast<ABSCharacter>(A))
		{
			if (AController* Ct = C->GetController())
			{
				Ct->UnPossess();
			}
		}
		A->Destroy();
	}
	Gs()->Bomb = nullptr;
	Defuser.Reset();
	CallT[0] = CallT[1] = -99.f;
}

void ABSGameMode::StartRound()
{
	ABSGameState* S = Gs();
	Tidy();
	// anyone who asked for the other side goes over if that doesn't leave the sides lopsided
	for (APlayerState* P : TArray<TObjectPtr<APlayerState>>(S->PlayerArray))
	{
		ABSPlayerState* B = Cast<ABSPlayerState>(P);
		if (!B || bRivals || Camp || B->IsABot() || B->WantTeam > 1 || B->WantTeam == B->Team)
		{
			continue;
		}
		const uint8 To = B->WantTeam;
		if (Count(To, false) - Count(To, true) < PerSide)
		{
			for (APlayerState* Q : S->PlayerArray)
			{
				ABSPlayerState* O = Cast<ABSPlayerState>(Q);
				if (O && O->IsABot() && O->Team == To)
				{
					O->Team = B->Team;
					break;
				}
			}
			B->Team = To;
		}
		B->WantTeam = 255;
	}
	FillBots();
	++S->Round;
	if (S->Round == 1)
	{
		Rep = FBSReport();
		RepFrom = S->Clock();
		Rep.Map = MapId;
		Rep.Kind = bRanked ? TEXT("Ranked") : bRivals ? TEXT("Rivals") : Camp ? TEXT("Campaign") : TEXT("Casual");
		GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), Rep.Version, GGameIni);
	}
	PlantedAt = 0.f;
	S->Phase = EBSPhase::Freeze;
	const bool bToss = S->Round == 1 && !Soak() && !Camp;
	S->CoinAt = bToss ? S->Clock() : 0.f;
	S->EndsAt = S->Clock() + FreezeT + (bToss ? 2.f : 0.f);
	S->BuyUntil = S->EndsAt; // buying is over when they may move
	Site = FMath::RandRange(0, 1);
	Way = FMath::RandRange(0, 7);
	bKnew = bSawHit = bSawHold = false;
	Taken.Reset();
	Pace();
	if (bRivals || bLearn) { for (uint8 T = 0; T < 2; ++T) { HotOf[T] = Rivals.Hot(*Map, T); } }
	if (Mode == EBSMode::Bomb && Map->Sites.Num())
	{
		// what a man of either side should be wary of: where the others usually stand, and more so where they have shot from
		Sense = FBSSense::Of(*Map);
		for (uint8 T = 0; T < 2; ++T)
		{
			Heat[T].Reset();
			auto Warm = [&](const FVector& P, float K) { const int32 C = Map->Cell(P); for (int32 Y = -1; Y < 2; ++Y) { for (int32 X = -1; X < 2; ++X) { float& V = Heat[T].FindOrAdd(C + Y * Map->W + X); V = FMath::Max(V, X || Y ? K * 0.5f : K); } } };
			for (int32 Q = 0; Q < (T ? 2 : 3); ++Q) { for (const FBSMap::FHold& P : T ? Map->THold[Q] : Map->CTHold[Q]) { Warm(P.At, 0.7f); } }
			for (int32 Q = 0; Q < HotOf[T ^ 1].Num(); ++Q) { Warm(HotOf[T ^ 1][Q], 2.2f - 0.2f * Q); }
		}
	}
	const UBSAssets* Test = UBSAssets::Get(this);
	bool bOldT = false;
	if (Test && Test->bDuel && !Camp) { for (TActorIterator<ABSBot> It(GetWorld()); It; ++It) { const ABSPlayerState* Q = It->GetPlayerState<ABSPlayerState>(); if (Q && !It->bSorted) { It->bOld = Q->Team == 0; It->bSorted = true; It->Brain = It->bOld ? 63 : Test->DuelOf; } bOldT = bOldT || (Q && Q->Team == 0 && !It->Can(ABSBot::Mind)); } }
	bool bPlanned = false;
	if (bLearn && FMath::FRand() < Wits())
	{
		if (bOldT)
		{
			Site = Rivals.PickSite(*Map, bKnew);
			Way = Rivals.PickWay(*Map, Site);
		}
		else if (Map->Sites.Num()) { Rivals.PickPlan(*Map, Site, Way, Tactic, bKnew); bPlanned = true; }
		Learned += bKnew ? 1 : 0;
	}
	if (!bKnew && !bPlanned && !bRivals && Map->Sites.Num() && Map->Routes[Site].Num() > 1)
	{
		// the straight way to the site more often than the one through the middle
		Way = FMath::RandRange(0, 3) * Map->Routes[Site].Num() + (FMath::FRand() < 0.7f ? 0 : 1);
	}
	if (!bPlanned)
	{
		const float R = FMath::FRand();
		Tactic = R < 0.3f ? Rush : R < 0.62f ? Split : Solo;
	}
	if (bRivals)
	{
		if (Home == 1)
		{
			Rivals.PickPlan(*Map, Site, Way, Tactic, bKnew);
		}
	}
	if (Map->Sites.Num() && Map->Routes[Site].Num())
	{
		// the same way, but another number, so that posts and places don't follow from it
		const int32 Ways = Map->Routes[Site].Num();
		Way = Way % Ways + Ways * FMath::RandRange(0, FMath::Max(0, 7 / Ways - 1));
	}
	Later.Reset();
	Came = 0;
	MayCome = 2;
	RespawnAll();
	int32 N[2] = { 0, 0 };
	for (TActorIterator<ABSBot> It(GetWorld()); It; ++It)
	{
		if (const ABSPlayerState* B = It->GetPlayerState<ABSPlayerState>())
		{
			It->Brief(N[B->Team & 1]++);
		}
	}
	if (Camp && Camp->Down())
	{
		DropBomb(Map->Plant[Site] + FVector(0.f, 0.f, 60.f));
	}
	else if (Map->Sites.Num())
	{
		GiveBomb();
	}
	if (Camp)
	{
		const TCHAR* Where = Site ? TEXT("B") : TEXT("A");
		const FString Task = Camp->Kind == FBSMission::Hunt ? FString::Printf(TEXT("%s is at %s"), BSCamp::Squad(CampN / BSCamp::Each).Men[0], Where) : FString(Camp->Task()).Replace(TEXT("%s"), Where);
		S->MultiSay(S->Round == 1 ? FString(Camp->Name()) : FString::Printf(TEXT("Round %d"), S->Round), Task, 0, TEXT("ui_equip"));
		if (S->Round == 1) { Speak(CampN % BSCamp::Each == 0 ? BSCamp::Squad(CampN / BSCamp::Each).Hello : Camp->bMirror ? TEXT("We play like you. Exactly like you.") : TEXT("You again.")); }
	}
	else
	{
		S->MultiSay(FString::Printf(TEXT("Round %d"), S->Round), bRivals && S->Round == 1 ? Rivals.Greeting() : FString(), 0, TEXT("ui_equip"));
	}
	if (bRivals && S->Round == 1)
	{
		// one that is owed something says so
		for (int32 I = 0; I < FBSRivals::Num; ++I)
		{
			for (const APlayerState* P : S->PlayerArray)
			{
				if (P && !P->IsABot() && !Rivals.Hates[I].IsEmpty() && P->GetPlayerName() == Rivals.Hates[I]) { Say(FBSRivals::Name(I), Home ^ 1, FString::Printf(TEXT("I haven't forgotten you, %s."), *Rivals.Hates[I]), true, false); }
			}
		}
	}
	if (bRivals) { UE_LOG(LogTemp, Display, TEXT("Block Strike: rivals round %d, people %s, site %d way %d knew %d, %s"), S->Round, Home ? TEXT("CT") : TEXT("T"), Site, Way, bKnew ? 1 : 0, *Rivals.Tell(*Map)); }
}

/** The captain, to everybody. */
void ABSGameMode::Speak(const TCHAR* Text)
{
	const FBSSquad& Q = BSCamp::Squad(CampN / BSCamp::Each);
	FString Who = Q.Men[0];
	if (Camp->bMirror) { for (TActorIterator<ABSBot> It(GetWorld()); It; ++It) { const ABSPlayerState* P = It->GetPlayerState<ABSPlayerState>(); if (P && P->Team != Home) { Who = P->GetPlayerName(); break; } } }
	Say(Who, Home ^ 1, Text, true, false);
}

bool ABSGameMode::OnSite(uint8 Team, FTransform& Out) const
{
	const bool bHere = Camp->Down() ? Team == 0 : Camp->Kind == FBSMission::Stand && Team == Home;
	if (!bHere || !Map->Sites.Num()) { return false; }
	const FVector Mid = Map->Plant[Site & 1];
	auto Free = [this](const FVector& P) { for (TActorIterator<ABSCharacter> C(GetWorld()); C; ++C) { if (!C->bDead && FVector::Dist2D(C->GetActorLocation(), P) < 150.f) { return false; } } return true; };
	TArray<FBSMap::FHold> L = Team == 0 ? Map->THold[Site & 1] : Map->CTHold[Site & 1];
	for (int32 I = L.Num() - 1; I > 0; --I) { L.Swap(I, FMath::RandHelper(I + 1)); }
	for (const FBSMap::FHold& H : L)
	{
		const int32 K = Map->Cell(H.At);
		const FVector P = Map->Mid(K, 94.f);
		if (Map->Open[K] && FVector::Dist2D(P, Mid) < 1900.f && Free(P)) { Out = FTransform(FRotator(0.f, (H.Look - P).Rotation().Yaw, 0.f), P); return true; }
	}
	int32 Best = -1;
	float Near = 1e9f;
	for (int32 K = 0; K < Map->Open.Num(); ++K)
	{
		const float D = FVector::Dist2D(Map->Mid(K), Mid);
		if (Map->Open[K] && D < Near && D > 200.f && Free(Map->Mid(K, 94.f))) { Near = D; Best = K; }
	}
	if (Best < 0) { return false; }
	const FVector P = Map->Mid(Best, 94.f);
	Out = FTransform(FRotator(0.f, (P - Mid).Rotation().Yaw, 0.f), P);
	return true;
}

/** The next two are here. */
void ABSGameMode::Come()
{
	MayCome = Came + 2;
	NextCome = Gs()->Clock() + 18.f;
	TArray<TWeakObjectPtr<ABSBot>> L = Later;
	Later.Reset();
	int32 N = Came;
	for (const TWeakObjectPtr<ABSBot>& B : L)
	{
		if (!B.IsValid()) { continue; }
		RestartPlayer(B.Get());
		if (B->GetPawn()) { B->Brief(N++ % 4); }
	}
}

/** A mission is over: the next one, or the same again. */
void ABSGameMode::AfterMission(bool bWon)
{
	UBSAssets* As = UBSAssets::Get(this);
	const int32 Lost = Home ? Gs()->ScoreT : Gs()->ScoreCT;
	for (TActorIterator<ABSPlayerController> It(GetWorld()); It; ++It) { It->ClientDeed(TEXT("cmp"), CampN * 8 + (bWon ? Camp->Stars(Lost) : 0)); }
	if (bWon && (CampN % BSCamp::Each == BSCamp::Each - 1)) { Speak(BSCamp::Squad(CampN / BSCamp::Each).Bye); }
	if (As && (!Soak() || GNext)) { As->Mission = bWon ? FMath::Min(CampN + 1, BSCamp::Num - 1) : CampN; As->Ease = bWon ? 0 : FMath::Min(As->Ease + 1, 4); GConfig->SetInt(TEXT("BlockStrike"), TEXT("Mission"), As->Mission, BSSave::Ini()); }
}

bool ABSGameMode::IsStudied(const ABSCharacter* C) const
{
	return C && (bLearn || C->Team == Home) && (C->IsPlayerControlled() || Soak());
}

int32 ABSGameMode::PostOf(int32 Number)
{
	bool bNow = false;
	const int32 P = bLearn || (bRivals && Home == 0) ? Rivals.PickPost(*Map, Number, bNow) : -1;
	bKnew = bKnew || bNow;
	return P;
}

/** While a round runs: where the people wait, and where they go. */
void ABSGameMode::Study()
{
	const ABSGameState* S = Gs();
	const float In = S->Clock() - LiveAt;
	if ((bLearn || Home == 1) && !bSawHold && In > 14.f && S->Phase == EBSPhase::Live)
	{
		bSawHold = true;
		for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
		{
			if (!It->bDead && It->Team == 1 && IsStudied(*It))
			{
				const int32 At = S->SiteAt(It->GetActorLocation(), 1700.f);
				Rivals.SawHold(*Map, At < 0 ? 2 : At);
			}
		}
	}
	if ((bLearn || Home == 0) && !bSawHit)
	{
		for (TActorIterator<ABSCharacter> It(GetWorld()); It && !bSawHit; ++It)
		{
			const int32 At = !It->bDead && It->Team == 0 && IsStudied(*It) ? S->SiteAt(It->GetActorLocation(), 900.f) : -1;
			if (At >= 0) { bSawHit = true; LastHit = It->GetActorLocation(); Rivals.SawHit(*Map, At); Rivals.SawTime(*Map, In); }
		}
	}
}

/** A grenade has gone off: people's are remembered, and a side goes in behind its own flash. */
void ABSGameMode::Popped(const ABSCharacter* By, uint8 Team, int32 Kind, const FVector& At)
{
	if (Kind == 1 && Team < 2) { PopAt[Team] = GetWorld()->GetTimeSeconds(); }
	if ((bRivals || bLearn) && Map.IsValid() && IsStudied(By)) { Rivals.SawNade(*Map, Kind, At); }
}

/** After a round: one of them may say why it went that way. */
void ABSGameMode::Studied(uint8 Winner)
{
	bool bMet = false;
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It) { bMet = bMet || (It->Team == 1 && IsStudied(*It)); }
	if (bMet && Map->Sites.Num()) { Rivals.SawPlan(*Map, Site, Way % FMath::Max(1, Map->Routes[Site & 1].Num()), Tactic, Winner == 0); }
	Rivals.Fade(*Map);
	if (bLearn) { Rivals.Save(); return; }
	if (Winner == Home || !bKnew || FMath::FRand() > 0.6f)
	{
		return;
	}
	static const TCHAR* Att[] = { TEXT("Vex: You always wait at %s."), TEXT("Tallow: Nobody at %s. Again."), TEXT("Marrow: We knew %s was empty.") };
	static const TCHAR* Def[] = { TEXT("Tallow: %s again?"), TEXT("Marrow: I was already looking at %s."), TEXT("Vex: You love %s.") };
	const int32 I = FMath::RandHelper(3);
	const TCHAR* Where = (Home == 1 ? (I == 0 ? 1 - Site : Site) : Gs()->SiteAt(LastHit, 3000.f)) == 0 ? TEXT("A") : TEXT("B");
	Gs()->MultiSay(Home == 1 ? TEXT("Terrorists win") : TEXT("Counter-Terrorists win"), FString(Home == 1 ? Att[I] : Def[I]).Replace(TEXT("%s"), Where), Home == 1 ? 1 : 2, FString());
}

FVector ABSGameMode::Home0() const
{
	FVector Sum = FVector::ZeroVector;
	int32 N = 0;
	for (int32 K = 0; Map.IsValid() && K < Map->W * Map->H; ++K)
	{
		if (Map->At(K % Map->W, K / Map->W) == TEXT('T')) { Sum += Map->Mid(K); ++N; }
	}
	return N ? Sum / N : RandomSpot();
}

void ABSGameMode::GiveBomb()
{
	TArray<ABSCharacter*> L;
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
	{
		if (It->Team == 0 && !It->bDead)
		{
			L.Add(*It);
		}
	}
	if (L.Num())
	{
		// not to the man who goes his own way, if there is anybody else
		TArray<ABSCharacter*> Main = L.FilterByPredicate([](const ABSCharacter* C) { const ABSBot* B = Cast<ABSBot>(C->GetController()); return !B || !B->IsAlone(); });
		TArray<ABSCharacter*>& From = Main.Num() ? Main : L;
		From[FMath::RandHelper(From.Num())]->bHasBomb = true;
	}
}

void ABSGameMode::DropBomb(const FVector& At)
{
	FHitResult H;
	const FVector Ground = GetWorld()->LineTraceSingleByObjectType(H, At, At - FVector(0.f, 0.f, 600.f), FCollisionObjectQueryParams(ECC_WorldStatic)) ? FVector(H.ImpactPoint) : At - FVector(0.f, 0.f, 90.f);
	if (ABSBomb* B = GetWorld()->SpawnActor<ABSBomb>(ABSBomb::StaticClass(), FTransform(FRotator(0.f, FMath::FRand() * 360.f, 0.f), Ground)))
	{
		Gs()->Bomb = B;
	}
}

void ABSGameMode::EndRound(uint8 Winner, const FString& Why)
{
	ABSGameState* S = Gs();
	if (S->Phase == EBSPhase::Over || S->Phase == EBSPhase::Done)
	{
		return;
	}
	UE_LOG(LogTemp, Display, TEXT("Block Strike: round %d to %s, %s, %.0f s in, alive %d v %d"), S->Round, Winner == 1 ? TEXT("CT") : TEXT("T"), *Why, S->Clock() - LiveAt, Alive(0), Alive(1));
	UE_LOG(LogTemp, Display, TEXT("Block Strike: tactic %d site %d way %d won by %d"), Tactic, Site, Way % FMath::Max(1, Map->Routes[Site & 1].Num()), Winner);
	for (TActorIterator<ABSBot> It(GetWorld()); It; ++It) { const ABSPlayerState* Q = It->GetPlayerState<ABSPlayerState>(); if (Q && Q->Team == Winner) { ++DuelR[It->bOld ? 1 : 0]; break; } }
	if (const UBSAssets* Tst = UBSAssets::Get(this)) { if (Tst->bDuel) { S->ScoreT = S->ScoreCT = 0; } }
	if (Camp) { ++CampR[Winner == Home ? 0 : 1]; ++CampWhy.FindOrAdd((Winner == Home ? TEXT("+") : TEXT("-")) + Why); }
	uint8& Sc = Winner == 1 ? S->ScoreCT : S->ScoreT;
	++Sc;
	{
		FBSReport::FRound& R = Rep.Rounds.AddDefaulted_GetRef();
		R.Won = Winner; R.Why = Why; R.Secs = S->Clock() - LiveAt; R.Planted = PlantedAt;
		R.Site = S->Bomb && PlantedAt > 0.f ? S->SiteAt(S->Bomb->GetActorLocation(), 1200.f) : -1;
	}
	S->Phase = EBSPhase::Over;
	S->EndsAt = S->Clock() + AfterT;
	S->MultiSay(Winner == 1 ? TEXT("Counter-Terrorists win") : TEXT("Terrorists win"), Why, Winner == 1 ? 2 : 1, FString());
	S->MultiEnd(Winner);
	for (TActorIterator<ABSPlayerController> It(GetWorld()); It; ++It) { It->bSkip = false; }
	if (const ABSKillCam* K = ABSKillCam::Get(this); K && K->Left() > 0.f && !(UBSAssets::Get(this) && UBSAssets::Get(this)->bDuel)) { S->EndsAt = FMath::Max(S->EndsAt, S->Clock() + K->Left() + 0.5f); }
	Results(Winner, false);
	if (bRivals || bLearn) { Studied(Winner); }
	if (bRivals && Winner == Home) { Skill = FMath::Min(3.f, Skill + 0.09f); } // every round they lose wakes them up a little
}

/** Everyone hears how it went for him, for his coins and his rank. */
void ABSGameMode::Results(uint8 Winner, bool bMatch)
{
	ABSGameState* S = Gs();
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		ABSPlayerController* Pc = Cast<ABSPlayerController>(It->Get());
		const ABSPlayerState* P = Pc ? Pc->GetPlayerState<ABSPlayerState>() : nullptr;
		if (P)
		{
			Pc->ClientResult(P->Team == Winner, bMatch, Rating, FMath::Abs(int32(S->ScoreT) - int32(S->ScoreCT)));
		}
	}
}

void ABSGameMode::Explode()
{
	ABSBomb* B = Gs()->Bomb;
	if (!B)
	{
		return;
	}
	const FVector C = B->GetActorLocation();
	B->MultiBoom();
	EndRound(0, TEXT("Target destroyed"));
	TArray<ABSCharacter*> L;
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
	{
		L.Add(*It);
	}
	for (ABSCharacter* E : L)
	{
		const float D = FVector::Dist(E->GetActorLocation(), C) / 100.f;
		if (!E->bDead && D < 18.f)
		{
			E->DeathDir = (E->GetActorLocation() - C).GetSafeNormal();
			E->DeathAt = E->GetActorLocation();
			E->DeathForce = 200;
			E->Hurt(500.f * FMath::Square(1.f - D / 18.f), nullptr, false, BSGuns::Bomb, 0);
		}
	}
}

/** Planting and defusing: whoever holds the key long enough. */
void ABSGameMode::TickUse(float Dt)
{
	ABSGameState* S = Gs();
	const float Now = S->Clock();
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
	{
		ABSCharacter* C = *It;
		const bool bPlant = S->Phase == EBSPhase::Live && C->bHasBomb && S->SiteAt(C->GetActorLocation()) >= 0;
		const bool bCut = S->Phase == EBSPhase::Planted && C->Team == 1 && S->Bomb && FVector::Dist2D(S->Bomb->GetActorLocation(), C->GetActorLocation()) < 150.f && FMath::Abs(S->Bomb->GetActorLocation().Z - C->GetActorLocation().Z) < 200.f;
		if (C->bPosed)
		{
			continue;
		}
		if (C->bDead || !C->bWantUse || !(bPlant || bCut) || !C->GetCharacterMovement()->IsMovingOnGround())
		{
			C->UseSince = 0.f;
			continue;
		}
		if (C->UseSince <= 0.f)
		{
			C->UseSince = FMath::Max(Now, 0.01f);
			S->MultiSound(bPlant ? TEXT("bomb_bag") : TEXT("bomb_kit"), C->GetActorLocation(), 1.f);
			Noise(C, C->GetActorLocation(), 2000.f);
		}
		const float T = Now - C->UseSince, Was = T - Dt;
		if (bPlant)
		{
			if (FMath::FloorToInt32(T / 0.42f) != FMath::FloorToInt32(Was / 0.42f) && T > 0.8f)
			{
				S->MultiSound(TEXT("bomb_beep"), C->GetActorLocation(), 0.5f);
			}
			if (T >= PlantT)
			{
				C->bHasBomb = false;
				C->UseSince = 0.f;
				DropBomb(C->Before(45.f));
				if (S->Bomb)
				{
					S->Phase = EBSPhase::Planted;
					PlantedAt = Now - LiveAt;
					UE_LOG(LogTemp, Display, TEXT("Block Strike: planted %.0f s in"), Now - LiveAt);
					S->EndsAt = Now + FuseT;
					S->Bomb->bPlanted = true;
					S->Bomb->BlowsAt = Now + FuseT;
					if (ABSPlayerController* Pc = Cast<ABSPlayerController>(C->GetController()))
					{
						Pc->ClientDeed(TEXT("pl"), 1);
					}
					S->MultiSay(TEXT("Bomb planted"), FString(), 3, TEXT("bomb_lid"));
				}
			}
		}
		else
		{
			if (FMath::FloorToInt32(T / 0.7f) != FMath::FloorToInt32(Was / 0.7f))
			{
				S->MultiSound(FMath::FloorToInt32(T / 0.7f) % 4 == 3 ? TEXT("bomb_snip") : TEXT("bomb_tool"), S->Bomb->GetActorLocation(), 1.f);
				Noise(C, C->GetActorLocation(), 2000.f);
			}
			if (T >= DefuseT)
			{
				C->UseSince = 0.f;
				S->Bomb->bPlanted = false;
				if (ABSPlayerController* Pc = Cast<ABSPlayerController>(C->GetController()))
				{
					Pc->ClientDeed(TEXT("df"), 1);
				}
				S->MultiSay(TEXT("Bomb defused"), FString(), 2, TEXT("bomb_off"));
				EndRound(1, TEXT("Bomb defused"));
			}
		}
	}
	// a bomb on the ground goes to the first attacker who walks over it
	if (S->Phase == EBSPhase::Live && S->Bomb && !S->Bomb->bPlanted)
	{
		for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
		{
			if (It->Team == 0 && !It->bDead && FVector::Dist2D(It->GetActorLocation(), S->Bomb->GetActorLocation()) < 105.f && FMath::Abs(It->GetActorLocation().Z - 80.f - S->Bomb->GetActorLocation().Z) < 175.f)
			{
				It->bHasBomb = true;
				S->Bomb->Destroy();
				S->Bomb = nullptr;
				S->MultiSound(TEXT("bomb_bag"), It->GetActorLocation(), 0.8f);
				break;
			}
		}
	}
}

void ABSGameMode::StartWave()
{
	ABSGameState* S = Gs();
	++S->Wave;
	// a new house every wave, bigger as they go
	const FString Next = FString::Printf(TEXT("killhouse_%d"), S->Wave <= 8 ? int32(S->Wave) : 5 + (S->Wave - 1) % 4);
	if (const TSharedPtr<FBSMap> M = FBSMap::Get(Next))
	{
		Map = M;
		MapId = Next;
		S->MapId = Next;
		S->OnRep_MapId();
	}
	if (Count(1, false) <= 1 && !Count(1, true))
	{
		SpawnBot(1, 0);
	}
	const int32 People = FMath::Max(1, Count(1, false) - Count(1, true)), Want = FMath::Min(12, 2 + S->Wave + (People - 1) * 2);
	while (Count(0, false) < Want)
	{
		if (!SpawnBot(0, Count(0, false)))
		{
			break;
		}
	}
	Tidy();
	RespawnAll();
	S->Phase = EBSPhase::Freeze;
	S->EndsAt = S->Clock() + FreezeT;
	S->BuyUntil = S->EndsAt; // buying is over when they may move
	S->MultiSay(FString::Printf(TEXT("Wave %d"), S->Wave), FString(), 0, TEXT("ui_equip"));
}

void ABSGameMode::Linger()
{
	ABSGameState* S = Gs();
	if (!S || S->Phase != EBSPhase::Done || !bOpen || bEmpty) { DoneAt = -1.f; return; }
	const float Now = S->Clock();
	if (DoneAt < 0.f)
	{
		DoneAt = Now;
		for (TActorIterator<ABSPlayerController> It(GetWorld()); It; ++It) { It->bSkip = It->bWriting = false; }
		if (!Soak()) { S->EndsAt += 16.f; }
	}
	int32 All = 0, Done = 0;
	bool bBusy = false;
	for (TActorIterator<ABSPlayerController> It(GetWorld()); It; ++It) { if (!It->bKept) { ++All; Done += It->bSkip ? 1 : 0; bBusy = bBusy || It->bWriting; } }
	if (bBusy && Now < DoneAt + 180.f) { S->EndsAt = FMath::Max(S->EndsAt, Now + 4.f); }
	else if (All && Done == All) { S->EndsAt = FMath::Min(S->EndsAt, Now); }
}

void ABSGameMode::Tick(float Dt)
{
	Super::Tick(Dt);
	ABSGameState* S = Gs();
	if (S && S->Phase == EBSPhase::Lobby) { TickLobby(); return; }
	Linger();
	if (S && bLobby && S->Phase == EBSPhase::Done && S->Clock() >= S->EndsAt) { ToLobby(); return; }
	if (!S || !bOpen || bEmpty) // the menu's empty map is no match: it has no end, no winner and no coins
	{
		return;
	}
	if (Soak()) { Guard(Dt); }
	const float Now = S->Clock();
	if (Rep.Map.Len() && (NextPing -= Dt) <= 0.f)
	{
		NextPing = 1.f;
		for (TActorIterator<ABSPlayerController> It(GetWorld()); It; ++It)
		{
			if (It->IsLocalController() || !It->PlayerState || It->bKept) { continue; }
			FBSReport::FMan& M = Rep.Man(It->Seat.IsEmpty() ? It->PlayerState->GetPlayerName() : It->Seat);
			const float Ms = It->PlayerState->GetPingInMilliseconds();
			if (Ms <= 0.f || Ms > 5000.f) { continue; }
			M.Ping = (M.Ping * M.PingN + Ms) / (M.PingN + 1);
			++M.PingN;
			M.PingMax = FMath::Max(M.PingMax, Ms);
		}
	}
	for (APlayerState* P : S->PlayerArray)
	{
		if (ABSPlayerState* B = Cast<ABSPlayerState>(P))
		{
			const ABSCharacter* C = Cast<ABSCharacter>(B->GetPawn());
			B->bAlive = (C && !C->bDead) || (Later.Num() && Later.ContainsByPredicate([B](const TWeakObjectPtr<ABSBot>& Q) { return Q.IsValid() && Q->PlayerState == B; }));
		}
	}
	if (Mode == EBSMode::Free)
	{
		if (S->Phase == EBSPhase::Live && Now >= S->EndsAt)
		{
			const ABSPlayerState* Best = nullptr;
			for (const APlayerState* P : S->PlayerArray)
			{
				const ABSPlayerState* B = Cast<ABSPlayerState>(P);
				Best = B && (!Best || B->Kills > Best->Kills) ? B : Best;
			}
			S->Phase = EBSPhase::Done;
			S->EndsAt = Now + 12.f;
			S->MultiSay(Best ? Best->GetPlayerName() + TEXT(" wins") : FString(), FString(), 0, TEXT("music_win"));
			for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
			{
				if (ABSPlayerController* Pc = Cast<ABSPlayerController>(It->Get()))
				{
					Pc->ClientDeed(TEXT("dme"), Pc->PlayerState == Best ? 1 : 0);
				}
			}
		}
		else if (S->Phase == EBSPhase::Done && Now >= S->EndsAt)
		{
			ResetScores();
			S->Phase = EBSPhase::Live;
			S->EndsAt = Now + 300.f;
			Tidy();
			RespawnAll();
		}
		return;
	}
	if (Mode == EBSMode::Kill)
	{
		S->Left = uint8(Alive(0));
		if (S->Phase == EBSPhase::Freeze)
		{
			S->Phase = Now >= S->EndsAt ? EBSPhase::Live : EBSPhase::Freeze;
		}
		else if (S->Phase == EBSPhase::Live && !Alive(1) && Count(1, false) > 0)
		{
			S->Phase = EBSPhase::Done;
			S->EndsAt = Now + 6.f;
			S->MultiSay(FString::Printf(TEXT("Reached wave %d"), S->Wave), FString(), 3, TEXT("music_lose"));
			for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
			{
				if (ABSPlayerController* Pc = Cast<ABSPlayerController>(It->Get()))
				{
					Pc->ClientDeed(TEXT("khe"), S->Wave - 1);
				}
			}
		}
		else if (S->Phase == EBSPhase::Live && !S->Left)
		{
			S->Phase = EBSPhase::Over;
			S->EndsAt = Now + 4.f;
			S->MultiSay(TEXT("Clear"), FString(), 2, TEXT("music_win"));
			for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
			{
				if (ABSPlayerController* Pc = Cast<ABSPlayerController>(It->Get()))
				{
					Pc->ClientDeed(TEXT("khw"), S->Wave);
				}
			}
		}
		else if (S->Phase == EBSPhase::Over && Now >= S->EndsAt)
		{
			StartWave();
		}
		else if (S->Phase == EBSPhase::Done && Now >= S->EndsAt)
		{
			S->Wave = 0;
			TArray<ABSBot*> L;
			for (TActorIterator<ABSBot> It(GetWorld()); It; ++It)
			{
				L.Add(*It);
			}
			Tidy();
			for (ABSBot* B : L)
			{
				B->Destroy();
			}
			ResetScores();
			StartWave();
		}
		return;
	}
	switch (S->Phase)
	{
	case EBSPhase::Freeze:
		if (Now >= S->EndsAt)
		{
			S->Phase = EBSPhase::Live;
			S->EndsAt = Now + (Map->Sites.Num() ? RoundT : DuelT);
			LiveAt = Now;
			if (GNext && Camp) { (Home ? S->ScoreCT : S->ScoreT) = uint8(Camp->Need - 1); }
			NextCome = Now + 18.f;
			if (Camp && Camp->Down() && S->Bomb)
			{
				S->Phase = EBSPhase::Planted;
				S->EndsAt = S->Bomb->BlowsAt = Now + Camp->Fuse;
				S->Bomb->bPlanted = true;
				PlantedAt = 0.01f;
			}
		}
		break;
	case EBSPhase::Live:
		if (bRivals || bLearn) { Study(); }
		TickUse(Dt);
		if (S->Phase != EBSPhase::Live)
		{
			break;
		}
		if (Later.Num() && (Now >= NextCome || !Alive(0))) { Come(); }
		if (!Alive(0) && !Later.Num())
		{
			EndRound(1, TEXT("Attackers eliminated"));
		}
		else if (!Alive(1))
		{
			EndRound(0, TEXT("Defenders eliminated"));
		}
		else if (Now >= S->EndsAt)
		{
			EndRound(1, TEXT("Time ran out"));
		}
		break;
	case EBSPhase::Planted:
		if (bRivals || bLearn) { Study(); }
		TickUse(Dt);
		if (S->Phase != EBSPhase::Planted)
		{
			break;
		}
		if (Now >= S->EndsAt)
		{
			Explode();
		}
		else if (!Alive(1))
		{
			EndRound(0, TEXT("Defenders eliminated"));
		}
		break;
	case EBSPhase::Over:
		if (S->Bomb && S->Bomb->bPlanted && Now >= S->Bomb->BlowsAt)
		{
			S->Bomb->bPlanted = false;
			S->Bomb->MultiBoom();
		}
		{
			int32 All = 0, Done = 0;
			for (TActorIterator<ABSPlayerController> It(GetWorld()); It; ++It) { ++All; Done += It->bSkip ? 1 : 0; }
			if (All && Done == All) { S->EndsAt = FMath::Min(S->EndsAt, Now); }
		}
		if (Now < S->EndsAt)
		{
			break;
		}
		if (const int32 Need = Camp ? Camp->Need : ToWin; S->ScoreT >= Need || S->ScoreCT >= Need)
		{
			const uint8 Won = S->ScoreCT > S->ScoreT ? 1 : 0;
			S->Phase = EBSPhase::Done;
			S->EndsAt = Now + 14.f + (ABSKillCam::Get(this) && !Soak() ? ABSKillCam::Get(this)->Length() : 0.f);
			S->MultiSay(Won ? TEXT("Counter-Terrorists win the match") : TEXT("Terrorists win the match"), FString::Printf(TEXT("%d : %d"), FMath::Max(S->ScoreT, S->ScoreCT), FMath::Min(S->ScoreT, S->ScoreCT)), Won ? 2 : 1, FString());
			S->MultiEnd(Won);
			Results(Won, true);
			Report(true);
			if (Camp) { AfterMission(Won == Home); }
			if (bRivals)
			{
				const int32 End = Rivals.EndMatch(Won == Home);
				Rivals.Save();
				if (End) { for (TActorIterator<ABSPlayerController> It(GetWorld()); It; ++It) { It->ClientDeed(TEXT("ssn"), End > 0 ? 1 : 0); } }
				Skill = Rivals.Skill();
			}
			break;
		}
		if (UBSAssets::Get(this) && UBSAssets::Get(this)->bDuel ? S->Round % 3 == 0 && !Camp : S->Round == Half && !Camp)
		{
			SwapSides();
		}
		StartRound();
		break;
	case EBSPhase::Done:
		if (Now >= S->EndsAt)
		{
			if (UBSAssets* X = UBSAssets::Get(this); Camp && X && (!Soak() || GNext) && X->Mission != CampN)
			{
				// on to the next map
				GNext = false;
				UE_LOG(LogTemp, Display, TEXT("Scarline: on to mission %d"), X->Mission);
				S->EndsAt = Now + 60.f;
				UGameplayStatics::OpenLevel(this, TEXT("/Game/BS/Maps/Arena"), true, X->Options(1000));
				break;
			}
			ResetScores();
			S->Round = 0;
			StartRound();
		}
		break;
	}
}

/** Test runs only: writes down whatever should never happen. */
void ABSGameMode::Guard(float Dt)
{
	struct FSeen { FVector At = FVector::ZeroVector; float Still = 0.f, Off = 0.f; };
	static TMap<TWeakObjectPtr<ABSBot>, FSeen> Men;
	static float Loose = 0.f, Count_ = 0.f;
	const ABSGameState* S = Gs();
	const bool bOn = S->Phase == EBSPhase::Live || S->Phase == EBSPhase::Planted;
	for (TActorIterator<ABSBot> It(GetWorld()); It; ++It)
	{
		const ABSCharacter* C = Cast<ABSCharacter>(It->GetPawn());
		FSeen& M = Men.FindOrAdd(*It);
		if (!bOn || !C || C->bDead) { M = FSeen(); continue; }
		const FVector At = C->GetActorLocation();
		const int32 K = Map->Cell(At);
		M.Off = Map->Open.IsValidIndex(K) && Map->Open[K] ? 0.f : M.Off + Dt;
		if (FVector::Dist2D(At, M.At) > 120.f || !It->Wants()) { M.At = At; M.Still = 0.f; } else { M.Still += Dt; }
		const TCHAR* What = M.Still > 9.f ? TEXT("stuck") : M.Off > 9.f ? TEXT("off the floor") : At.Z < -400.f || At.Z > 2500.f ? TEXT("out of the world") : nullptr;
		if (What)
		{
			UE_LOG(LogTemp, Display, TEXT("Block Strike: ODD %s %s, team %d, %s, at %.0f %.0f %.0f, cell %d %d"), *MapId, What, C->Team, *It->Tell(), At.X, At.Y, At.Z, K % Map->W, K / Map->W);
			M.Still = M.Off = -20.f;
		}
	}
	// soldiers whose limbs jump: a joint that isn't where its last two pictures say it should be
	{
		struct FLimb { FVector P[2][6]; int32 N = 0; float Yaw = 0.f, D = 0.f; };
		static TMap<TWeakObjectPtr<ABSCharacter>, FLimb> Limbs;
		static int32 Told = 0, Seen = 0, Bad = 0, Flick = 0;
		static float Next = 0.f;
		static const FName Joints[6] = { TEXT("Hips"), TEXT("Head"), TEXT("LeftHand"), TEXT("RightHand"), TEXT("LeftFoot"), TEXT("RightFoot") };
		for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
		{
			const USkeletalMeshComponent* M = It->GetMesh();
			FLimb& L = Limbs.FindOrAdd(*It);
			if (!bOn || It->bDead || !M || Dt > 0.0125f || Dt < 0.0005f) { L.N = 0; continue; }
			const float Yaw = float(It->GetActorRotation().Yaw);
			if (L.N >= 2) { Flick += FMath::Abs(FMath::FindDeltaAngleDegrees(L.Yaw, Yaw)) > 2400.f * Dt ? 1 : 0; }
			for (int32 I = 0; I < 6; ++I)
			{
				const FVector P = M->GetSocketLocation(Joints[I]);
				if (L.N >= 8)
				{
					++Seen;
					const float Off = float((P - L.P[0][I] - (L.P[0][I] - L.P[1][I]) * (Dt / L.D)).Size());
					if (Off > 3.f + 260.f * Dt)
					{
						++Bad;
						if (++Told < 400) { UE_LOG(LogTemp, Display, TEXT("Block Strike: JOLT %s %.1f cm in %.0f ms, %s, gun %d, speed %.0f, ground %d, crouch %d, %s"), *Joints[I].ToString(), Off, Dt * 1000.f, *(P - L.P[0][I] - (L.P[0][I] - L.P[1][I]) * (Dt / L.D)).ToCompactString(), It->Held, It->GetVelocity().Size2D(), It->GetCharacterMovement()->IsMovingOnGround() ? 1 : 0, It->bIsCrouched ? 1 : 0, *It->GetName()); }
					}
				}
				L.P[1][I] = L.P[0][I]; L.P[0][I] = P;
			}
			L.D = Dt; L.Yaw = Yaw; ++L.N;
		}
		if ((Next -= Dt) < 0.f) { Next = 20.f; UE_LOG(LogTemp, Display, TEXT("Block Strike: smooth: %d joints looked at, %d jumped, %d sudden turns"), Seen, Bad, Flick); }
	}
	if (Mode == EBSMode::Kill)
	{
		// one bot alone would never get past the first wave: he can't die, so the later houses are seen too
		for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It) { if (It->Team == 1 && !It->bDead) { It->Health = 1000.f; It->SafeUntil = GetWorld()->GetTimeSeconds() + 1.f; } }
	}
	const bool bLoose = S->Phase == EBSPhase::Live && S->Bomb && Alive(0);
	Loose = bLoose ? Loose + Dt : 0.f;
	if (Loose > 45.f) { Loose = -999.f; UE_LOG(LogTemp, Display, TEXT("Block Strike: ODD %s bomb left lying at %s, %d attackers alive"), *MapId, *S->Bomb->GetActorLocation().ToCompactString(), Alive(0)); }
	if (Mode == EBSMode::Bomb && S->Phase == EBSPhase::Live)
	{
		int32 Bombs = S->Bomb ? 1 : 0;
		for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It) { Bombs += It->bHasBomb && !It->bDead ? 1 : 0; }
		static float Wrong = 0.f;
		Wrong = Map->Sites.Num() && Bombs != 1 ? Wrong + Dt : 0.f;
		if (Wrong > 1.f) { Wrong = -999.f; UE_LOG(LogTemp, Display, TEXT("Block Strike: ODD %s has %d bombs"), *MapId, Bombs); }
	}
	if ((Count_ -= Dt) <= 0.f)
	{
		if (ABSWorld* Wd = S->Built)
		{
			// how the sounds of the others would reach one of them
			const ABSCharacter* Ear = nullptr;
			for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
			{
				if (It->bDead) { continue; }
				if (!Ear) { Ear = *It; continue; }
				FVector Out;
				float Dull = 0.f;
				if (Wd->Bend(Ear->EyePos(), It->GetActorLocation(), Out, Dull)) { UE_LOG(LogTemp, Display, TEXT("Block Strike: bend ear %.0f %.0f from %.0f %.0f heard at %.0f %.0f dull %.2f"), Ear->EyePos().X, Ear->EyePos().Y, It->GetActorLocation().X, It->GetActorLocation().Y, Out.X, Out.Y, Dull); }
			}
		}
		Count_ = 60.f;
		UE_LOG(LogTemp, Display, TEXT("Block Strike: guard %s %d, phase %d, round %d wave %d, %d actors, %d objects, jiggles %d cleared %d learned %d, thrown he %d flash %d smoke %d underhand %d pushes %d, helps %d cover %d angles %d dodged %d answered %d, copied %d prowls %d skill %.2f, duel kills %d to %d rounds %d to %d, %s"), *MapId, int32(Mode), int32(S->Phase), S->Round, S->Wave, GetWorld()->GetActorCount(), GUObjectArray.GetObjectArrayNumMinusAvailable(), Jiggles, Clears, Learned, Thrown[0], Thrown[1], Thrown[2], Lobs, Pushes, Helps, Covers, Angles, Dodges, Answers, Copied, Prowls, Skill, Duel[0], Duel[1], DuelR[0], DuelR[1], bLearn ? *Rivals.Tell(*Map) : TEXT(""));
	}
}

void ABSGameMode::SwapSides()
{
	ABSGameState* S = Gs();
	Swap(S->ScoreT, S->ScoreCT);
	Home ^= 1;
	for (auto& Q : Seats) { Q.Value.Team ^= 1; }
	for (APlayerState* P : S->PlayerArray)
	{
		if (ABSPlayerState* B = Cast<ABSPlayerState>(P))
		{
			B->Team ^= 1;
			B->WantTeam = 255;
		}
	}
	S->MultiSay(TEXT("Half time"), FString(), 0, FString());
}

void ABSGameMode::ResetScores()
{
	ABSGameState* S = Gs();
	S->ScoreT = S->ScoreCT = 0;
	Seats.Reset();
	for (APlayerState* P : S->PlayerArray)
	{
		if (ABSPlayerState* B = Cast<ABSPlayerState>(P))
		{
			B->Kills = B->Deaths = 0;
		}
	}
}

void ABSGameMode::Killed(ABSCharacter* Victim, ABSCharacter* By, bool bHead, int32 Gun, uint8 Flags)
{
	AController* Vc = Victim->GetController();
	ABSPlayerState* Vs = Victim->GetPlayerState<ABSPlayerState>();
	ABSPlayerState* Ks = By ? By->GetPlayerState<ABSPlayerState>() : nullptr;
	if (Vs)
	{
		++Vs->Deaths;
		if (ABSPlayerController* Vp = Cast<ABSPlayerController>(Vc)) { Vp->ClientDeed(TEXT("dth"), 1); }
	}
	if ((bRivals || bLearn) && By && By != Victim)
	{
		if (IsStudied(By)) { Rivals.SawKill(*Map, By->Team, By->GetActorLocation()); if (Cast<ABSBot>(Vc)) { Rivals.SawFell(*Map, Victim->Team, Victim->GetActorLocation()); } }
		if (IsStudied(Victim) && Cast<ABSBot>(By->GetController())) { Rivals.SawDid(*Map, By->Team, By->GetActorLocation()); }
	}
	if (bRivals && By && By != Victim && Ks && Vs)
	{
		const ABSBot* Vb = Cast<ABSBot>(Vc);
		const ABSBot* Kb = Cast<ABSBot>(By->GetController());
		if (Vb && Vb->Rival >= 0 && !Ks->IsABot()) { Rivals.SawDuel(Vb->Rival, Ks->GetPlayerName(), true); }
		if (Kb && Kb->Rival >= 0 && !Vs->IsABot()) { Rivals.SawDuel(Kb->Rival, Vs->GetPlayerName(), false); }
	}
	if (Rep.Map.Len() && By && By != Victim && Rep.Deaths.Num() < 600)
	{
		FBSReport::FDeath& D = Rep.Deaths.AddDefaulted_GetRef();
		D.X = float(Victim->GetActorLocation().X); D.Y = float(Victim->GetActorLocation().Y); D.Kx = float(By->GetActorLocation().X); D.Ky = float(By->GetActorLocation().Y);
		D.Team = Victim->Team; D.Gun = uint8(Gun); D.Round = Gs()->Round; D.T = Gs()->Clock() - LiveAt;
		D.Bits = uint8((bHead ? 1 : 0) | (Cast<ABSPlayerController>(Vc) ? 2 : 0) | (Cast<ABSPlayerController>(By->GetController()) ? 4 : 0));
	}
	if (const ABSBot* Kb = By ? Cast<ABSBot>(By->GetController()) : nullptr) { ++Duel[Kb->bOld ? 1 : 0]; }
	if (Ks && Ks != Vs)
	{
		++Ks->Kills;
		if (ABSPlayerController* Pc = Cast<ABSPlayerController>(By->GetController()))
		{
			Pc->ClientKill(bHead, uint8(Gun), Flags, float(FVector::Dist(By->GetActorLocation(), Victim->GetActorLocation())) / 100.f, !Vs || Vs->IsABot());
		}
	}
	UE_LOG(LogTemp, Display, TEXT("Block Strike: kill %s > %s, gun %d%s, flags %d, %.0f m"), Ks ? *Ks->GetPlayerName() : TEXT("-"), Vs ? *Vs->GetPlayerName() : TEXT("-"), Gun, bHead ? TEXT(" head") : TEXT(""), Flags, By ? float(FVector::Dist(By->GetActorLocation(), Victim->GetActorLocation())) / 100.f : 0.f);
	FBSFeed F;
	F.Killer = Ks && Ks != Vs ? Ks->GetPlayerName() : FString();
	F.Victim = Vs ? Vs->GetPlayerName() : FString();
	F.KillerTeam = Ks ? Ks->Team : 0;
	F.VictimTeam = Vs ? Vs->Team : 0;
	F.bHead = bHead;
	F.Gun = uint8(Gun);
	F.Flags = Flags;
	F.By = By;
	F.Man = Victim;
	Gs()->MultiFeed(F);
	if (Victim->bHasBomb)
	{
		Victim->bHasBomb = false;
		if (Gs()->Phase == EBSPhase::Live)
		{
			DropBomb(Victim->GetActorLocation());
		}
	}
	if (By)
	{
		Call(Victim->Team, By->GetActorLocation());
		for (TActorIterator<ABSBot> It(GetWorld()); It; ++It)
		{
			const ABSCharacter* C = Cast<ABSCharacter>(It->GetPawn());
			if (Mode != EBSMode::Free && C && C != Victim && !C->bDead && C->Team == Victim->Team && By->IsEnemy(C) && FVector::Dist(C->GetActorLocation(), Victim->GetActorLocation()) < 2200.f)
			{
				It->Avenge(By->GetActorLocation());
			}
		}
	}
	if (Camp && Camp->Kind == FBSMission::Hunt && Cast<ABSBot>(Vc) && Vc == Boss.Get() && (Gs()->Phase == EBSPhase::Live || Gs()->Phase == EBSPhase::Planted))
	{
		EndRound(Home, Vs ? Vs->GetPlayerName() + TEXT(" is down") : FString());
	}
	if (Vc && Mode == EBSMode::Free)
	{
		FTimerHandle Th;
		TWeakObjectPtr<AController> Who = Vc;
		GetWorldTimerManager().SetTimer(Th, FTimerDelegate::CreateWeakLambda(this, [this, Who]() { if (Who.IsValid()) { const ABSCharacter* C = Cast<ABSCharacter>(Who->GetPawn()); if (!C || C->bDead) { RestartPlayer(Who.Get()); } } }), 2.5f, false);
	}
}

void ABSGameMode::Noise(ABSCharacter* By, const FVector& At, float Radius)
{
	for (TActorIterator<ABSBot> It(GetWorld()); It; ++It)
	{
		const ABSCharacter* C = Cast<ABSCharacter>(It->GetPawn());
		if (C && !C->bDead && C != By && By->IsEnemy(C) && FVector::Dist(C->GetActorLocation(), At) < Radius * (Radius > 2500.f ? 1.f : Level == 0 ? 0.3f : Level == 1 ? 1.f : 1.4f))
		{
			It->Hear(At);
		}
	}
}

void ABSGameMode::Call(uint8 Team, const FVector& At)
{
	if (Team < 2 && Level > 0)
	{
		CallAt[Team] = At;
		CallT[Team] = GetWorld()->GetTimeSeconds();
	}
}

void ABSGameMode::TakeBot(ABSPlayerController* Who, ABSCharacter* Bot)
{
	const ABSPlayerState* S = Who->GetPlayerState<ABSPlayerState>();
	const ABSCharacter* Mine = Cast<ABSCharacter>(Who->GetPawn());
	ABSBot* B = Bot ? Cast<ABSBot>(Bot->GetController()) : nullptr;
	if (!S || !B || Bot->bDead || Bot->Team != S->Team || (Mine && !Mine->bDead) || (Mode != EBSMode::Bomb && Mode != EBSMode::Kill) || Gs()->Phase == EBSPhase::Over)
	{
		return;
	}
	const FRotator Look = B->GetControlRotation();
	Who->UnPossess();
	B->UnPossess();
	Bot->bWantUse = false;
	Bot->BotSpread = 0.f;
	Who->Possess(Bot);
	Who->ClientSetRotation(Look, true);
	Who->SetControlRotation(Look);
}

FVector ABSGameMode::RandomSpot() const
{
	for (int32 I = 0; Map.IsValid() && I < 200; ++I)
	{
		const int32 K = FMath::RandHelper(Map->Open.Num());
		if (Map->Open[K])
		{
			return Map->Mid(K);
		}
	}
	return FVector(4000.f, 4000.f, 90.f);
}

bool ABSGameMode::FindPath(const FVector& From, const FVector& To, TArray<FVector>& Out, bool bThrough) const
{
	Out.Reset();
	const ABSWorld* Built = !bThrough && Map.IsValid() && Map->bScars && Gs() ? Gs()->Built.Get() : nullptr;
	if (!Map.IsValid())
	{
		return false;
	}
	const TArray<bool>& Open = Map->Open;
	const int32 W = Map->W, H = Map->H, S = Map->Cell(From), G = Map->Cell(NearestOpen(To));
	if (!Open.IsValidIndex(S) || !Open[G])
	{
		return false;
	}
	TArray<int32> Prev, Q;
	Prev.Init(-1, W * H);
	Prev[G] = G;
	Q.Add(G);
	for (int32 I = 0; I < Q.Num() && Prev[S] < 0; ++I)
	{
		const int32 C = Q[I], X = C % W, Y = C / W;
		static const int32 DX[] = { 1, -1, 0, 0, 1, 1, -1, -1 }, DY[] = { 0, 0, 1, -1, 1, -1, 1, -1 };
		for (int32 D = 0; D < 8; ++D)
		{
			const int32 Nx = X + DX[D], Ny = Y + DY[D];
			if (Nx < 0 || Ny < 0 || Nx >= W || Ny >= H)
			{
				continue;
			}
			const int32 K = Ny * W + Nx;
			if (Prev[K] >= 0 || (Built && K != S && Built->Shut(K)) || (!Open[K] && K != S) || !Map->Step(C, K) || (D > 3 && !(Map->Step(C, Y * W + Nx) && Map->Step(C, Ny * W + X))) || (D > 3 && (!Open[Y * W + Nx] || !Open[Ny * W + X])))
			{
				continue;
			}
			Prev[K] = C;
			Q.Add(K);
		}
	}
	if (Prev[S] < 0)
	{
		return Built ? FindPath(From, To, Out, true) : false;
	}
	for (int32 C = S; C != G;)
	{
		C = Prev[C];
		Out.Add(Map->Mid(C));
	}
	return Out.Num() > 0;
}

// ---------------------------------------------------------------- the person playing

/** NVIDIA's low delay mode: the game waits before it reads the mouse, not after, so no frames queue up on the way to the screen. */
static void QuickMouse(bool bOff = false)
{
	for (IMaxTickRateHandlerModule* M : IModularFeatures::Get().GetModularFeatureImplementations<IMaxTickRateHandlerModule>(IMaxTickRateHandlerModule::GetModularFeatureName()))
	{
		M->SetEnabled(!bOff);
		M->SetFlags(bOff ? 0 : 1);
		UE_LOG(LogTemp, Display, TEXT("BS low delay: %s"), M->GetAvailable() ? TEXT("on") : TEXT("this card can't"));
	}
	for (ILatencyMarkerModule* M : IModularFeatures::Get().GetModularFeatureImplementations<ILatencyMarkerModule>(ILatencyMarkerModule::GetModularFeatureName()))
	{
		M->SetEnabled(true);
	}
}

/** From reading the mouse to the picture being finished, in milliseconds; 0 when the card doesn't say. */
static float Delay()
{
	for (ILatencyMarkerModule* M : IModularFeatures::Get().GetModularFeatureImplementations<ILatencyMarkerModule>(ILatencyMarkerModule::GetModularFeatureName()))
	{
		if (M->GetTotalLatencyInMs() > 0.f) { return M->GetTotalLatencyInMs(); }
	}
	return 0.f;
}

/** The tour is measuring clicks. */
static bool GTaps = false;

/** A stop on the test tour can name a way to play: dunes:dm, dunes:hard, dunes:rank. */
/** "dunes:m4=" and "dunes:m4$": cards and film of that weapon alone. */
static int32 GOnly = -1;
/** Only list what the graphics card spends its time on. */
static bool GPasses = false;
/** A soak that starts at 7 to 7: how a match ends. */
static bool GLast = false;
/** Records what comes out of the speakers. */
static bool GEar = false;
static FString TourStop(UBSAssets* As)
{
	FString M, How;
	As->bDuel = As->bCost = false;
	As->WatchFile.Empty();
	GOnly = -1;
	if (!As->MapId.Split(TEXT(":"), &M, &How)) { return TEXT("bsmap=") + As->MapId; }
	As->MapId = M;
	GTaps = How == TEXT("tap");
	As->bCost = How == TEXT("cost") || How.StartsWith(TEXT("gpu"));
	GPasses = How.StartsWith(TEXT("gpu"));
	GLast = How == TEXT("last");
	GEar = How == TEXT("ear");
	// "gpuc" and "comp": the same in the competitive look. Whatever this PC is set to comes back at the end
	{
		static const bool bMine = As->bComp;
		static UGameUserSettings* Gu = GEngine->GetGameUserSettings();
		static const int32 Was[] = { Gu->GetGlobalIlluminationQuality(), Gu->GetReflectionQuality(), Gu->GetShadowQuality(), Gu->GetVisualEffectQuality(), Gu->GetPostProcessingQuality(), Gu->GetAntiAliasingQuality() };
		static const float Res = Gu->GetResolutionScaleNormalized();
		const bool bNow = How == TEXT("gpuc") || How == TEXT("comp");
		As->bComp = bNow || bMine;
		if (bNow) { As->Competitive(); }
		else { Gu->SetGlobalIlluminationQuality(Was[0]); Gu->SetReflectionQuality(Was[1]); Gu->SetShadowQuality(Was[2]); Gu->SetVisualEffectQuality(Was[3]); Gu->SetPostProcessingQuality(Was[4]); Gu->SetAntiAliasingQuality(Was[5]); Gu->SetResolutionScaleNormalized(Res); }
		Gu->ApplyNonResolutionSettings();
	}
	GNext = How.StartsWith(TEXT("next")); // "next<mission>": one round from the end, and on to the one after it
	if (How.StartsWith(TEXT("camp")) || GNext) { const int32 N = FMath::Clamp(FCString::Atoi(*How.Mid(4)), 0, BSCamp::Num - 1); return FString::Printf(TEXT("bsmap=%s?bsmode=camp?bsmission=%d"), BSCamp::Mission(N).Map, N); }
	if (How == TEXT("watch")) { As->WatchFile = FBSDemo::Find(M, 0); UE_LOG(LogTemp, Display, TEXT("Block Strike: watching %s"), *As->WatchFile); }
	As->bDuel = How.StartsWith(TEXT("duel")); // and "fast<mission>": a mission played by bots alone, ten times as fast
	if (How.StartsWith(TEXT("fast"))) { As->bDuel = true; As->DuelOf = -1; const int32 N = FMath::Clamp(FCString::Atoi(*How.Mid(4)), 0, BSCamp::Num - 1); return FString::Printf(TEXT("bsmap=%s?bsmode=camp?bsmission=%d"), BSCamp::Mission(N).Map, N); }
	if (As->bDuel) { As->DuelOf = How.Len() > 4 ? FCString::Atoi(*How.Mid(4)) & 511 : 511; return TEXT("bsmap=") + M + (FCString::Atoi(*How.Mid(4)) & 1024 ? TEXT("?bslevel=1") : TEXT("?bslevel=2")); }
	GOnly = -1;
	for (int32 I = 0; I < BSGuns::Num; ++I) { if (How == BSGuns::List[I].Key) { GOnly = I; } }
	if (How == TEXT("knives")) { GOnly = 100; }
	if (How == TEXT("gloves")) { GOnly = 101; }
	if (How == TEXT("nades")) { GOnly = 102; }
	if (How == TEXT("shots")) { GOnly = 103; }
	if (How == TEXT("new")) { GOnly = 104; }
	if (How == TEXT("again")) { GOnly = 105; }
	return TEXT("bsmap=") + M + (GTaps ? TEXT("?bsmode=dm") : How == TEXT("dm") ? TEXT("?bsmode=dm") : How == TEXT("rank") ? TEXT("?bsrank=1050") : TEXT("?bslevel=2"));
}

void ABSPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (IsLocalController())
	{
		QuickMouse();
		LoadMouse();
		SendWorn();
#if !WITH_EDITOR
		// the first time on a new PC: measure it and pick settings it can carry
		bool bTuned = false;
		GConfig->GetBool(TEXT("BlockStrike"), TEXT("Tuned"), bTuned, GGameUserSettingsIni);
		if (UGameUserSettings* Set = !bTuned && GEngine ? GEngine->GetGameUserSettings() : nullptr)
		{
			Set->RunHardwareBenchmark();
			Set->ApplyHardwareBenchmarkResults();
			Set->SetFullscreenMode(EWindowMode::WindowedFullscreen);
			Set->SetScreenResolution(Set->GetDesktopResolution());
			Set->ApplySettings(false);
			GConfig->SetBool(TEXT("BlockStrike"), TEXT("Tuned"), true, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
#endif
		UBSAssets* As = UBSAssets::Get(this);
		bShots = FParse::Param(FCommandLine::Get(), TEXT("BSShots"));
		FString Net;
		if (As && FParse::Value(FCommandLine::Get(), TEXT("BSNet="), Net))
		{
			bShots = true;
			NetRole_ = Net == TEXT("host") ? 1 : 2;
			As->bLobby = true;
			As->bInMatch = false;
			if (As->Tour < 0)
			{
				As->Tour = 0;
				if (NetRole_ == 1)
				{
					As->bHosting = true;
					if (UBSOnline* Net_ = UBSOnline::Get(this)) { Net_->bDirect = Net_->Ready(); UE_LOG(LogTemp, Display, TEXT("Block Strike: net without Epic, kit %d"), Net_->bDirect ? 1 : 0); }
					UGameplayStatics::OpenLevel(this, TEXT("/Game/BS/Maps/Arena"), true, TEXT("bsmap=dunes?bslevel=0?bslobby=1?listen?bUseIPSockets"));
				}
				return;
			}
			ServerWear({ NetRole_ == 1 ? TEXT("ak=ak_fire") : TEXT("ak=ch_ak_bull"), TEXT("karambit=kar_fade"), TEXT("pic=photo"), TEXT("s:ak=st_young,,st_ace,"), TEXT("fc=") + UBSFriends::Get(this)->Mine() }, NetRole_ == 1 ? TEXT("Host") : TEXT("Friend"));
			{
				// each sends a picture of his own
				TArray<uint8> Jpeg;
				FString Why;
				const bool bMade = BSFace::Make(FPaths::ProjectDir() / (NetRole_ == 1 ? TEXT("Import/UI/map_dunes.png") : TEXT("Import/UI/map_hanok.png")), Jpeg, Why);
				UE_LOG(LogTemp, Display, TEXT("Scarline: picture made %d, %d bytes %s"), bMade ? 1 : 0, Jpeg.Num(), *Why);
				if (bMade) { ServerFace(BSFace::Pack(Jpeg)); }
			}
			return;
		}
		if (bShots && As)
		{
			if (As->Tour < 0)
			{
				As->Tour = 0;
				As->bInMatch = true;
				FString Line, One, Rest;
				if (FParse::Value(FCommandLine::Get(), TEXT("BSMaps="), Line, false))
				{
					One = Line.Split(TEXT(","), &One, &Rest) ? One : Line;
					As->bRivalTest = One.RemoveFromEnd(TEXT("%"));
					As->bSoak = As->bRivalTest || One.RemoveFromEnd(TEXT("+")) || (As->bProbe = One.RemoveFromEnd(TEXT("~")));
					As->bMotion = One.RemoveFromEnd(TEXT("@"));
					As->bFilm = One.RemoveFromEnd(TEXT("$"));
					As->bCards = One.RemoveFromEnd(TEXT("="));
					As->bWalk = One.RemoveFromEnd(TEXT("-walk"));
					As->bSee = One.RemoveFromEnd(TEXT("-see"));
					As->bReel = One.RemoveFromEnd(TEXT("-reel"));
					As->bOpening = One.RemoveFromEnd(TEXT("-intro"));
					As->bCaseFilm = One.RemoveFromEnd(TEXT("-case"));
					As->bPages = One.RemoveFromEnd(TEXT("!")) || As->bCaseFilm;
					As->bInMatch = !One.RemoveFromEnd(TEXT("#")) && !As->bPages && !As->bOpening;
					// always from the start: the level that is open now is only the menu's
					{
						As->MapId = One;
						UGameplayStatics::OpenLevel(this, TEXT("/Game/BS/Maps/Arena"), true, TourStop(As));
						return;
					}
				}
			}
		}
		ToggleMenu(!(As && As->bInMatch));
		if (UBSReports* R = UBSReports::Get(this)) { R->Doing(As && As->bInMatch ? TEXT("alone, ") + As->MapId : FString(TEXT("menu"))); }
		if (As && !As->bInMatch && !As->bLobby && (!bShots || (As->bOpening && As->Tour >= 0))) { BSIntro::Begin(this); }
		UBSOnline* On = UBSOnline::Get(this);
		if (As && As->bHosting && On)
		{
			On->Announce();
		}
	}
}

void ABSPlayerController::LoadMouse()
{
	// the engine scales mouse counts to 7% on its own; take them as they are and scale once, below
	if (PlayerInput)
	{
		PlayerInput->SetMouseSensitivity(1.f, 1.f);
	}
	GConfig->GetFloat(TEXT("BlockStrike"), TEXT("Mouse"), Sens, BSSave::Ini());
	GConfig->GetFloat(TEXT("BlockStrike"), TEXT("MouseScope"), ScopeSens, BSSave::Ini());
	GConfig->GetInt(TEXT("BlockStrike"), TEXT("Rifle"), Rifle, BSSave::Ini());
	GConfig->GetInt(TEXT("BlockStrike"), TEXT("Knife"), Knives[0], BSSave::Ini()); // one for both, from before there were two
	Knives[1] = Knives[0];
	GConfig->GetInt(TEXT("BlockStrike"), TEXT("KnifeT"), Knives[0], BSSave::Ini());
	GConfig->GetInt(TEXT("BlockStrike"), TEXT("KnifeCT"), Knives[1], BSSave::Ini());
	if (UBSAssets* As = UBSAssets::Get(this))
	{
		float V = As->Loudness;
		GConfig->GetFloat(TEXT("BlockStrike"), TEXT("Volume"), V, BSSave::Ini());
		GConfig->GetFloat(TEXT("BlockStrike"), TEXT("Ambience"), As->Ambience, BSSave::Ini());
		for (int32 I = 0; I < 6; ++I)
		{
			GConfig->GetFloat(TEXT("BlockStrike"), *FString::Printf(TEXT("Sound%d"), I), As->Kinds[I], BSSave::Ini());
			As->Kinds[I] = FMath::Clamp(As->Kinds[I], 0.f, 1.f);
		}
		FString Cross;
		if (GConfig->GetString(TEXT("BlockStrike"), TEXT("Crosshair"), Cross, BSSave::Ini()))
		{
			As->Cross.Read(Cross);
		}
		GConfig->GetFloat(TEXT("BlockStrike"), TEXT("Fov"), As->Fov, BSSave::Ini());
		As->Fov = FMath::Clamp(As->Fov, 60.f, 90.f);
		GConfig->GetBool(TEXT("BlockStrike"), TEXT("ShowFps"), As->bFps, BSSave::Ini());
		GConfig->GetBool(TEXT("BlockStrike"), TEXT("Competitive"), As->bComp, BSSave::Ini());
		GConfig->GetBool(TEXT("BlockStrike"), TEXT("WheelJumps"), As->bWheelJumps, BSSave::Ini());
		GConfig->GetBool(TEXT("BlockStrike"), TEXT("CrouchC"), As->bCrouchC, BSSave::Ini());
		GConfig->GetInt(TEXT("BlockStrike"), TEXT("Intro"), As->Intro, BSSave::Ini());
		As->SetVolume(FMath::Clamp(V, 0.f, 1.f));
		As->Limit(this);
	}
	Rifle = FMath::Clamp(Rifle, 0, int32(BSGuns::R700));
	for (int32& Kn : Knives) { Kn = FMath::Clamp(Kn, int32(BSGuns::Karambit), int32(BSGuns::Kestrel)); }
	Sens = FMath::Clamp(Sens, 0.05f, 5.f);
	ScopeSens = FMath::Clamp(ScopeSens, 0.1f, 2.f);
	UE_LOG(LogTemp, Display, TEXT("Block Strike: mouse %.2f, scope %.2f, engine scale %.3f"), Sens, ScopeSens, PlayerInput ? PlayerInput->GetMouseSensitivityX() : -1.f);
}

void ABSPlayerController::SaveMouse() const
{
	GConfig->SetFloat(TEXT("BlockStrike"), TEXT("Mouse"), Sens, BSSave::Ini());
	GConfig->SetFloat(TEXT("BlockStrike"), TEXT("MouseScope"), ScopeSens, BSSave::Ini());
	if (const UBSAssets* As = UBSAssets::Get(this))
	{
		GConfig->SetFloat(TEXT("BlockStrike"), TEXT("Volume"), As->Loudness, BSSave::Ini());
		GConfig->SetFloat(TEXT("BlockStrike"), TEXT("Ambience"), As->Ambience, BSSave::Ini());
		for (int32 I = 0; I < 6; ++I)
		{
			GConfig->SetFloat(TEXT("BlockStrike"), *FString::Printf(TEXT("Sound%d"), I), As->Kinds[I], BSSave::Ini());
		}
		GConfig->SetString(TEXT("BlockStrike"), TEXT("Crosshair"), *As->Cross.Code(), BSSave::Ini());
		GConfig->SetFloat(TEXT("BlockStrike"), TEXT("Fov"), As->Fov, BSSave::Ini());
		GConfig->SetBool(TEXT("BlockStrike"), TEXT("ShowFps"), As->bFps, BSSave::Ini());
		GConfig->SetBool(TEXT("BlockStrike"), TEXT("Competitive"), As->bComp, BSSave::Ini());
		GConfig->SetBool(TEXT("BlockStrike"), TEXT("WheelJumps"), As->bWheelJumps, BSSave::Ini());
		GConfig->SetBool(TEXT("BlockStrike"), TEXT("CrouchC"), As->bCrouchC, BSSave::Ini());
		GConfig->SetInt(TEXT("BlockStrike"), TEXT("Intro"), As->Intro, BSSave::Ini());
	}
	GConfig->SetInt(TEXT("BlockStrike"), TEXT("Rifle"), Rifle, BSSave::Ini());
	GConfig->SetInt(TEXT("BlockStrike"), TEXT("KnifeT"), Knives[0], BSSave::Ini());
	GConfig->SetInt(TEXT("BlockStrike"), TEXT("KnifeCT"), Knives[1], BSSave::Ini());
	GConfig->Flush(false, BSSave::Ini());
}

void ABSPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Quick.IsValid() && GEngine && GEngine->GameViewport) { GEngine->GameViewport->RemoveViewportWidgetContent(Quick.ToSharedRef()); Quick.Reset(); }
	if (Menu.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(Menu.ToSharedRef());
		Menu.Reset();
	}
	Super::EndPlay(Reason);
}

void ABSPlayerController::PawnLeavingGame()
{
	if (ABSGameMode* Gm = GetWorld()->GetAuthGameMode<ABSGameMode>()) { Gm->Keep(this); }
	ABSCharacter* C = Cast<ABSCharacter>(GetPawn());
	if (C && C->bDead) { UnPossess(); return; } // the body stays where it fell
	Super::PawnLeavingGame();
}

void ABSPlayerController::ServerSay_Implementation(const FString& Text, bool bAll)
{
	ABSGameMode* Gm = GetWorld()->GetAuthGameMode<ABSGameMode>();
	const ABSPlayerState* S = GetPlayerState<ABSPlayerState>();
	const float Now = GetWorld()->GetTimeSeconds();
	SayLeft = FMath::Min(5.f, SayLeft + (Now - SayT) * 0.7f);
	SayT = Now;
	FString T;
	for (const TCHAR C : Text.Left(120)) { T.AppendChar(C < 32 ? TEXT(' ') : C); }
	T.TrimStartAndEndInline();
	if (!Gm || !S || T.IsEmpty() || SayLeft < 1.f) { return; }
	SayLeft -= 1.f;
	Gm->Say(S->GetPlayerName(), S->Team, T, bAll || Gm->Mode == EBSMode::Free, !S->bAlive && Gm->Mode == EBSMode::Bomb);
}

void ABSPlayerController::ClientHear_Implementation(const FString& Who, uint8 Team, const FString& Text, bool bAll, bool bDead)
{
	Heard.Add({ Who.Left(24), Text.Left(120), Team, bAll, bDead, float(GetWorld()->GetTimeSeconds()) });
	if (Heard.Num() > 8) { Heard.RemoveAt(0); }
	if (NetRole_) { UE_LOG(LogTemp, Display, TEXT("Scarline: heard %s: %s"), *Who, *Text); }
	if (UBSAssets* As = UBSAssets::Get(this)) { As->Play(this, TEXT("ui_click"), FVector::ZeroVector, 0.35f, true); }
}

void ABSPlayerController::ServerPing_Implementation(uint8 Kind, FVector_NetQuantize At)
{
	ABSGameMode* Gm = GetWorld()->GetAuthGameMode<ABSGameMode>();
	const float Now = GetWorld()->GetTimeSeconds();
	PingLeft = FMath::Min(6.f, PingLeft + (Now - PingT) * 0.8f);
	PingT = Now;
	if (!Gm || Kind >= BSPoint::Num || PingLeft < 1.f || FVector(At).ContainsNaN()) { return; }
	PingLeft -= 1.f;
	Gm->Point(this, Kind, At);
}

void ABSPlayerController::ClientPing_Implementation(const FString& Who, uint8 Kind, FVector_NetQuantize At)
{
	Marks.RemoveAll([&](const FPoint& P) { return P.Who == Who; }); // one for each man
	Marks.Add({ Who.Left(24), Kind, At, float(GetWorld()->GetTimeSeconds()) });
	if (NetRole_) { UE_LOG(LogTemp, Display, TEXT("Scarline: %s points, kind %d at %s"), *Who, Kind, *FVector(At).ToCompactString()); }
	if (UBSAssets* As = UBSAssets::Get(this)) { As->Play(this, Kind == BSPoint::Enemy ? TEXT("ui_equip") : TEXT("ui_switch"), FVector::ZeroVector, 0.7f, true); }
}

void ABSPlayerController::ServerHow_Implementation(const FBSHow& How)
{
	ABSGameMode* Gm = GetWorld()->GetAuthGameMode<ABSGameMode>();
	if (!Gm || Gm->Rep.Map.IsEmpty() || !PlayerState) { return; }
	FBSReport::FMan& M = Gm->Rep.Man(Seat.IsEmpty() ? PlayerState->GetPlayerName() : Seat);
	M.Pc = How.Pc.Left(80); M.Fps = How.Fps; M.Low = How.Low; M.Worst = How.Worst; M.Hitches = How.Hitches; M.Stalls = How.Stalls; M.Crashes = How.Crashes;
}

void ABSPlayerController::ClientReport_Implementation(const TArray<uint32>& P)
{
	FBSReport R;
	const bool bGood = R.Unpack(P);
	if (NetRole_) { UE_LOG(LogTemp, Display, TEXT("Scarline: report came, %d: %s, %d rounds, %d deaths, %d men"), bGood ? 1 : 0, *R.Map, R.Rounds.Num(), R.Deaths.Num(), R.Men.Num()); }
	R.At = FDateTime::UtcNow().ToUnixTimestamp();
	if (UBSReports* K = bGood ? UBSReports::Get(this) : nullptr) { K->Keep(R); }
}

bool ABSPlayerController::CanRate() const
{
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	return Gs && Gs->Phase == EBSPhase::Done;
}

void ABSPlayerController::ServerSkip_Implementation()
{
	bSkip = true;
}

void ABSPlayerController::ServerWriting_Implementation(bool bOn) { bWriting = bOn; }

void ABSPlayerController::ServerHello_Implementation(bool bHome)
{
	UBSReports* R = UBSReports::Get(this);
	if (!R || bHelloed) { return; }
	bHelloed = true;
	if (bHome) { const FString S = R->Unsent(); if (!S.IsEmpty()) { ClientNotes(S); } }
	else if (UBSReports::IsHome()) { ClientAskNotes(); }
}

void ABSPlayerController::ClientAskNotes_Implementation() { if (UBSReports* R = UBSReports::Get(this)) { const FString S = R->Unsent(); if (!S.IsEmpty()) { ServerNotes(S); } } }

void ABSPlayerController::ServerNotes_Implementation(const FString& Lines)
{
	if (bGaveNotes || !UBSReports::IsHome()) { return; }
	bGaveNotes = true;
	if (UBSReports* R = UBSReports::Get(this)) { R->TakeNotes(Lines); }
}

void ABSPlayerController::ClientNotes_Implementation(const FString& Lines) { if (UBSReports* R = UBSReports::IsHome() ? UBSReports::Get(this) : nullptr) { R->TakeNotes(Lines); } }

void ABSPlayerController::ServerRate_Implementation(uint8 Stars, uint8 About, const FString& Text)
{
	if (!CanRate() || !PlayerState || Stars > 5) { return; }
	const float Now = float(GetWorld()->GetTimeSeconds());
	if (!Text.IsEmpty()) { if (Now - SaidAt < 3.f) { return; } SaidAt = Now; }
	FString T;
	for (const TCHAR C : Text.Left(500)) { T.AppendChar(C < 32 ? TEXT(' ') : C); }
	for (TActorIterator<ABSPlayerController> It(GetWorld()); It; ++It) { if (!It->bKept) { It->ClientRate(PlayerState->GetPlayerName(), Stars, About, T); } }
}

void ABSPlayerController::ClientRate_Implementation(const FString& Who, uint8 Stars, uint8 About, const FString& Text)
{
	if (NetRole_) { UE_LOG(LogTemp, Display, TEXT("Scarline: rated by %s, %d, %s"), *Who, Stars, *Text); }
	if (UBSReports* R = UBSReports::Get(this)) 
	{
		const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
		const FString Kind = !Gs ? FString() : Gs->Mode == EBSMode::Free ? FString(TEXT("Deathmatch")) : Gs->Mode == EBSMode::Kill ? FString(TEXT("Kill House")) : Gs->Mission != 255 ? FString::Printf(TEXT("Mission %d"), Gs->Mission + 1) : Gs->bRanked ? FString(TEXT("Ranked")) : Gs->bRivals ? FString(TEXT("Rivals")) : FString(TEXT("Casual"));
		R->Rate(Who, Stars, About < 6 ? UBSReports::Abouts[About] : TEXT(""), Text, Gs ? Gs->MapId : FString(), Kind);
	}
}

/** How this PC gets on with the match, and whether the host is still there. */
void ABSPlayerController::TickHow(float Dt)
{
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	UBSReports* R = UBSReports::Get(this);
	const UNetDriver* D = GetNetMode() == NM_Client ? GetWorld()->GetNetDriver() : nullptr;
	Quiet = D && D->ServerConnection ? float(FPlatformTime::Seconds() - D->ServerConnection->LastReceiveRealtime) : 0.f;
	if (!Gs || !R) { return; }
	if (D && !bHello) { bHello = true; ServerHello(UBSReports::IsHome()); }
	const bool bOn = Gs->Phase == EBSPhase::Live || Gs->Phase == EBSPhase::Planted;
	if (bOn && Curtain < 0.f) { R->Frame(float(FApp::GetDeltaTime())); }
	if (Quiet > 1.f && !bStall) { ++R->Stalls; }
	bStall = Quiet > 1.f;
	if (uint8(Gs->Phase) == HowPhase) { return; }
	HowPhase = uint8(Gs->Phase);
	if (Gs->Phase == EBSPhase::Freeze && Gs->Round <= 1) { R->Fresh(); }
	if (Gs->Phase == EBSPhase::Done) { MyStars = 0; MyAbout = 255; bNoted = false; }
	if (Gs->Phase == EBSPhase::Over) { ServerHow(R->How()); }
}

uint8 ABSPlayerController::Aimed(FVector& At) const
{
	FVector Eye;
	FRotator Look_;
	GetPlayerViewPoint(Eye, Look_);
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	const ABSPlayerState* S = GetPlayerState<ABSPlayerState>();
	const FVector Dir = Look_.Vector();
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BSPoint), true);
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It) { Q.AddIgnoredActor(*It); }
	FHitResult H;
	At = GetWorld()->LineTraceSingleByChannel(H, Eye, Eye + Dir * 20000.f, ECC_Visibility, Q) ? FVector(H.ImpactPoint) : Eye + Dir * 20000.f;
	const float Far = float(FVector::Dist(Eye, At));
	// an enemy in the sights, and really to be seen: not one behind smoke
	float Best = 0.03f;
	uint8 Kind = BSPoint::Look;
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
	{
		if (It->bDead || !S || It->Team == S->Team) { continue; }
		const FVector To = It->GetActorLocation() + FVector(0.f, 0.f, 40.f) - Eye;
		const float D = float(To.Size()), Off = float((To - Dir * (To | Dir)).Size()) / FMath::Max(1.f, D);
		if ((To | Dir) > 0.f && D < Far + 120.f && Off < FMath::Max(Best, 60.f / FMath::Max(D, 1.f)) && !ABSSmoke::Hides(GetWorld(), Eye, Eye + To)) { Best = Off; Kind = BSPoint::Enemy; At = It->GetActorLocation(); }
	}
	if (Kind == BSPoint::Look && Gs && Gs->Bomb && FVector::Dist(Gs->Bomb->GetActorLocation(), At) < 160.f) { Kind = BSPoint::TheBomb; At = Gs->Bomb->GetActorLocation(); }
	return Kind;
}

/** The middle mouse button: a tap points at what is in the sights, a second tap says enemy, holding it opens the wheel. */
void ABSPlayerController::TickPing()
{
	const float Now = GetWorld()->GetTimeSeconds();
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	if (bMenu || Quick.IsValid() || !Gs || Gs->Mode == EBSMode::Free) { bWheel = false; PressT = -9.f; return; }
	if (WasInputKeyJustPressed(EKeys::MiddleMouseButton)) { PressT = Now; PressKind = Aimed(PressAt); WheelAt = FVector2D::ZeroVector; }
	if (PressT < 0.f) { return; }
	if (IsInputKeyDown(EKeys::MiddleMouseButton))
	{
		if (Now - PressT > 0.18f)
		{
			bWheel = true;
			float Dx = 0.f, Dy = 0.f;
			GetInputMouseDelta(Dx, Dy);
			WheelAt += FVector2D(Dx, Dy);
			if (WheelAt.Size() > 90.0) { WheelAt *= 90.0 / WheelAt.Size(); }
		}
		return;
	}
	if (bWheel)
	{
		static const uint8 Kinds[] = { BSPoint::Enemy, BSPoint::Go, BSPoint::Wait, BSPoint::Help };
		const int32 K = WheelPick();
		if (K >= 0) { ServerPing(Kinds[K], Kinds[K] == BSPoint::Help && GetPawn() ? GetPawn()->GetActorLocation() : PressAt); }
	}
	else
	{
		const bool bTwice = Now - TapT < 0.4f;
		ServerPing(bTwice ? uint8(BSPoint::Enemy) : PressKind, PressAt);
		TapT = bTwice ? -9.f : Now;
	}
	bWheel = false;
	PressT = -9.f;
}

void ABSPlayerController::QuickTalk(bool bOpen, bool bTeam)
{
	if (!GEngine || !GEngine->GameViewport) { return; }
	if (Quick.IsValid()) { GEngine->GameViewport->RemoveViewportWidgetContent(Quick.ToSharedRef()); Quick.Reset(); }
	if (CanRate()) { ServerWriting(bOpen); }
	if (bOpen)
	{
		FlushPressedKeys();
		TWeakObjectPtr<ABSPlayerController> Weak = this;
		TSharedPtr<SWidget> Focus;
		// closed on the next frame: the box is still busy with the key that closes it
		Quick = BSQuickTalk(this, [Weak]() { FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Weak](float) { if (Weak.IsValid() && Weak->Quick.IsValid()) { Weak->QuickTalk(false); } return false; })); }, Focus, bTeam);
		GEngine->GameViewport->AddViewportWidgetContent(Quick.ToSharedRef(), 9);
		FInputModeUIOnly Mode;
		Mode.SetWidgetToFocus(Focus);
		SetInputMode(Mode);
	}
	else if (!bMenu) { FlushPressedKeys(); SetInputMode(FInputModeGameOnly()); }
}

void ABSPlayerController::ToggleMenu(bool bOpen)
{
	if (Quick.IsValid()) { QuickTalk(false); }
	bMenu = bOpen;
	if (!GEngine || !GEngine->GameViewport)
	{
		return;
	}
	if (Menu.IsValid())
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(Menu.ToSharedRef());
		Menu.Reset();
	}
	if (bOpen)
	{
		SAssignNew(Menu, SBSMenu).Owner(TWeakObjectPtr<ABSPlayerController>(this));
		GEngine->GameViewport->AddViewportWidgetContent(Menu.ToSharedRef(), 10);
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		SetInputMode(Mode);
		SetShowMouseCursor(true);
	}
	else
	{
		SetInputMode(FInputModeGameOnly());
		SetShowMouseCursor(false);
	}
}

/** What the pick list offers, in the order of the number keys. */
static const int32 PickList[] = { BSGuns::AK, BSGuns::G3, BSGuns::M4, BSGuns::G36, BSGuns::AWP, BSGuns::R700 };

float ABSPlayerController::BuyLeft() const
{
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	const ABSCharacter* Me = Cast<ABSCharacter>(GetPawn());
	if (!Gs || !Me) { return 0.f; }
	return Gs->Mode == EBSMode::Free ? Me->Born + 7.f - float(GetWorld()->GetTimeSeconds()) : Gs->BuyUntil - Gs->Clock();
}

void ABSPlayerController::Choose(int32 Item)
{
	ABSCharacter* Me = Cast<ABSCharacter>(GetPawn());
	if (const ABSGameState* Gc = GetWorld()->GetGameState<ABSGameState>(); Gc && Gc->Allowed(Item) != Item) { return; }
	if (BSGuns::List[Item].Slot == 1)
	{
		// after the first seconds of a round it is for the next one
		Rifle = Item;
		if (Me && BuyLeft() > 0.f)
		{
			Me->Rifle = Item;
			Me->EquipSlot(1);
		}
	}
	SaveMouse();
}

void ABSPlayerController::ServerTakeBot_Implementation(ABSCharacter* Bot)
{
	if (ABSGameMode* Gm = GetWorld()->GetAuthGameMode<ABSGameMode>())
	{
		Gm->TakeBot(this, Bot);
	}
}

void ABSPlayerController::ServerSide_Implementation(uint8 Team)
{
	if (ABSPlayerState* S = GetPlayerState<ABSPlayerState>())
	{
		S->WantTeam = Team & 1;
	}
}

void ABSPlayerController::ServerReady_Implementation(bool bOn)
{
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	if (ABSPlayerState* S = GetPlayerState<ABSPlayerState>(); S && Gs && Gs->Phase == EBSPhase::Lobby)
	{
		S->bReady = bOn;
	}
}

/** Goes with the host from the lobby into the match and back. */
void ABSPlayerController::TickLobby()
{
	UBSAssets* As = UBSAssets::Get(this);
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	const ABSGameMode* Gm = GetWorld()->GetAuthGameMode<ABSGameMode>();
	// while a guest is still on his way he stands in his own menu
	if (!As || !As->bLobby || !Gs || Gs->MapId.IsEmpty() || (GetNetMode() == NM_Client ? !PlayerState : !Gm || !Gm->IsLobby())) { return; }
	const bool bNow = Gs->Phase == EBSPhase::Lobby;
	if (bNow && GetNetMode() == NM_Client)
	{
		// a guest sees what the host picks
		const bool bNews = As->MapId != Gs->MapId || As->PlayMode != Gs->PlanMode || As->Level != Gs->PlanLevel || As->Mission != Gs->PlanMission;
		As->MapId = Gs->MapId;
		As->PlayMode = Gs->PlanMode;
		As->Level = Gs->PlanLevel;
		As->Mission = Gs->PlanMission;
		if (bNews && bInLobby && Menu.IsValid()) { Menu->Redo(); }
	}
	if (bNow == bInLobby && (bNow || As->bInMatch)) { return; }
	if (bNow && As->bInMatch && GetNetMode() == NM_Client)
	{
		// the map is whole again
		ABSGameState* Mine = GetWorld()->GetGameState<ABSGameState>();
		if (Mine->Built) { Mine->Built->Destroy(); Mine->Built = nullptr; }
		Mine->OnRep_MapId();
	}
	bInLobby = bNow;
	As->bInMatch = !bNow;
	if (GetNetMode() == NM_Client) { As->WayBack(bNow ? FString() : As->Went, Gs->MapId); }
	Heard.Reset();
	Marks.Reset();
	if (UBSReports* R = UBSReports::Get(this)) { R->Doing(bNow ? FString(TEXT("lobby")) : TEXT("online, ") + Gs->MapId); }
	As->LastProblem.Empty();
	if (bNow) { As->MenuTab = 0; Known.Reset(); Watched.Reset(); LensT = 0.f; }
	else { Curtain = 0.f; if (PlayerCameraManager) { PlayerCameraManager->SetManualCameraFade(1.f, FLinearColor::Black, false); } }
	bPick = bScores = false;
	ToggleMenu(bNow);
	if (!NetRole_) { SendWorn(); }
}

void ABSPlayerController::SendWorn()
{
	if (const UBSProfile* P = UBSProfile::Get(this))
	{
		TArray<FString> L;
		for (const auto& E : P->Equipped)
		{
			L.Add(E.Key + TEXT("=") + E.Value);
		}
		for (const TCHAR* W : { TEXT("ak"), TEXT("m4"), TEXT("awp"), TEXT("deagle") })
		{
			FString Four[4];
			bool bAny = false;
			for (int32 I = 0; I < 4; ++I) { Four[I] = P->StuckAt(W, I); bAny = bAny || !Four[I].IsEmpty(); }
			if (bAny) { L.Add(FString::Printf(TEXT("s:%s=%s,%s,%s,%s"), W, *Four[0], *Four[1], *Four[2], *Four[3])); }
		}
		if (!P->Pic.IsEmpty()) { L.Add(TEXT("pic=") + P->Pic); }
		if (const UBSFriends* Fr = UBSFriends::Get(this)) { if (!Fr->Mine().IsEmpty()) { L.Add(TEXT("fc=") + Fr->Mine()); } }
		ServerWear(L, P->Name);
		const uint32 Sum_ = P->Pic == TEXT("photo") && P->Photo.Num() ? FCrc::MemCrc32(P->Photo.GetData(), P->Photo.Num()) : 0;
		if (Sum_ && Sum_ != FaceSent) { FaceSent = Sum_; ServerFace(BSFace::Pack(P->Photo)); }
		ServerMarket(P->Pid);
	}
}

void ABSPlayerController::TellMarket(UWorld* W)
{
	FBSMarket& M = FBSMarket::Get();
	const UBSProfile* Host = UBSProfile::Get(W->GetFirstPlayerController());
	for (FConstPlayerControllerIterator It = W->GetPlayerControllerIterator(); It; ++It)
	{
		ABSPlayerController* Pc = Cast<ABSPlayerController>(It->Get());
		if (!Pc || Pc->Pid.IsEmpty())
		{
			continue;
		}
		// the newest hundred are plenty for one screen
		TArray<FBSListing> L;
		for (int32 I = FMath::Max(0, M.List.Num() - 100); I < M.List.Num(); ++I)
		{
			L.Add(M.List[I]);
		}
		Pc->ClientMarket(L);
		for (const FBSMarket::FOwed& O : TArray<FBSMarket::FOwed>(M.Owed))
		{
			if (O.Who == Pc->Pid)
			{
				Pc->ClientReceipt(Host ? Host->Pid : FString(), O.N, O.Coins, O.Skin);
			}
		}
	}
}

void ABSPlayerController::ServerMarket_Implementation(const FString& Who)
{
	Pid = Who.Left(40);
	TellMarket(GetWorld());
}

void ABSPlayerController::ServerSell_Implementation(const FString& Skin, int32 Price)
{
	const APlayerState* S = GetPlayerState<APlayerState>();
	FBSMarket::Get().Sell(Pid, S ? S->GetPlayerName() : FString(), Skin, Price);
	TellMarket(GetWorld());
}

void ABSPlayerController::ServerBuy_Implementation(int32 Id)
{
	FBSMarket::Get().Buy(Pid, Id);
	TellMarket(GetWorld());
}

void ABSPlayerController::ServerHave_Implementation(int32 N)
{
	FBSMarket::Get().Have(Pid, N);
}

void ABSPlayerController::ClientMarket_Implementation(const TArray<FBSListing>& List)
{
	Market = List;
	++MarketN;
}

void ABSPlayerController::ClientReceipt_Implementation(const FString& Host, int32 N, int32 Coins, const FString& Skin)
{
	if (UBSProfile* P = UBSProfile::Get(this))
	{
		P->TakeReceipt(Host, N, Coins, Skin);
		ServerHave(N);
		++MarketN;
	}
}

void ABSPlayerController::ServerFace_Implementation(const TArray<uint32>& P)
{
	// only what unpacks to a small jpeg is passed on
	const TArray<uint8> B = BSFace::Unpack(P);
	ABSPlayerState* S = GetPlayerState<ABSPlayerState>();
	if (S && B.Num() > 100 && B[0] == 0xFF && B[1] == 0xD8) { S->Face = P; S->OnRep_Face(); }
}

void ABSPlayerController::ServerWear_Implementation(const TArray<FString>& List, const FString& Name)
{
	if (ABSPlayerState* S = GetPlayerState<ABSPlayerState>())
	{
		S->Worn.Reset();
		for (int32 I = 0; I < FMath::Min(List.Num(), 28); ++I)
		{
			S->Worn.Add(List[I].Left(80));
		}
		const FString N = Name.TrimStartAndEnd().Left(16);
		if (!N.IsEmpty())
		{
			S->SetPlayerName(N);
		}
		S->OnRep_Worn();
	}
}

void ABSPlayerController::ClientResult_Implementation(bool bWon, bool bMatch, int32 Theirs, float Margin)
{
	UBSProfile* P = UBSProfile::Get(this);
	if (!P || bShots)
	{
		return;
	}
	if (bMatch)
	{
		const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
		const ABSPlayerState* Me = GetPlayerState<ABSPlayerState>();
		const bool bRk = Gs && Gs->bRanked;
		P->EndMatch(bWon, Theirs, Margin, bRk);
		if (Gs && Me)
		{
			const bool bCT = Me->Team == 1;
			Finish({ bRk ? TEXT("Ranked") : Gs->bRivals ? TEXT("Rivals") : Gs->Camp() ? TEXT("Campaign") : TEXT("Casual"), Gs->MapId, bWon ? TEXT("W") : TEXT("L"), FString::Printf(TEXT("%d - %d"), bCT ? Gs->ScoreCT : Gs->ScoreT, bCT ? Gs->ScoreT : Gs->ScoreCT), Me->Kills, Me->Deaths, bRk ? P->LastChange : 0, FDateTime::UtcNow().ToUnixTimestamp() });
		}
	}
	else if (bWon)
	{
		P->AddCoins(5, TEXT("Round won"));
	}
	RoundKills = 0;
}

void ABSPlayerController::Remember(int32 Worth, const FString& What, const FString& Sub_)
{
	if (Worth > Sum.Best)
	{
		Sum.Best = Worth;
		Sum.Moment = What;
		Sum.MomentSub = Sub_;
	}
}

void ABSPlayerController::Finish(FBSLog L)
{
	UBSProfile* P = UBSProfile::Get(this);
	if (!P) { return; }
	if (!Sum.Best) { Sum.Moment.Reset(); Sum.MomentSub.Reset(); }
	L.Shots = Sum.Shots; L.Hits = Sum.Hits; L.Heads = Sum.Heads;
	// against the last ten of the same kind: what went up most, or failing that what is closest to it
	int32 N = 0, Shots = 0, Hits = 0, Heads = 0, Kl = 0, Kc = 0, De = 0;
	for (const FBSLog& O : P->Log)
	{
		if (N >= 10) { break; }
		if (O.Mode != L.Mode) { continue; }
		++N; Kl += O.Kills; De += O.Deaths;
		if (O.Shots) { Shots += O.Shots; Hits += O.Hits; Heads += O.Heads; Kc += O.Kills; }
	}
	struct FLine { const TCHAR* Name; float Now, Was; bool bPart; };
	TArray<FLine> Q;
	if (L.Shots >= 15) { Q.Add({ TEXT("of your shots hit"), float(L.Hits) / L.Shots, Shots ? float(Hits) / Shots : -1.f, true }); }
	if (L.Kills >= 3) { Q.Add({ TEXT("of your kills were headshots"), float(L.Heads) / L.Kills, Kc ? float(Heads) / Kc : -1.f, true }); }
	Q.Add({ TEXT("kills per death"), float(L.Kills) / FMath::Max(1, L.Deaths), N ? float(Kl) / FMath::Max(1, De) : -1.f, false });
	const FLine* Top = &Q[0];
	auto Up = [](const FLine& X) { return X.Was < 0.f ? 0.f : (X.Now - X.Was) / FMath::Max(X.bPart ? 0.1f : 0.5f, X.Was); };
	for (const FLine& X : Q) { if (Up(X) > Up(*Top)) { Top = &X; } }
	auto Put = [Top](float V) { return Top->bPart ? FString::Printf(TEXT("%d%%"), FMath::RoundToInt32(V * 100.f)) : FString::Printf(TEXT("%.1f"), V); };
	Sum.Stat = Put(Top->Now) + TEXT(" ") + Top->Name;
	Sum.StatSub = Top->Was < 0.f ? FString() : (Top->Now > Top->Was ? TEXT("Up from ") : TEXT("Usually ")) + Put(Top->Was);
	// the challenge that is nearest to done
	const FBSChallenge* Ch = nullptr;
	float Far = -1.f;
	for (const FBSChallenge& C : UBSProfile::Challenges())
	{
		const float D = float(P->Done(C)) / FMath::Max(1, C.Goal);
		if (D < 1.f && D > Far) { Far = D; Ch = &C; }
	}
	Sum.Goal = Ch ? Ch->Name : FString();
	Sum.GoalSub = Ch ? FString::Printf(TEXT("%d of %d"), P->Done(*Ch), Ch->Goal) : FString();
	P->Note(L);
	const FSum Said = Sum;
	Sum = FSum();
	Sum.Moment = Said.Moment; Sum.MomentSub = Said.MomentSub; Sum.Stat = Said.Stat; Sum.StatSub = Said.StatSub; Sum.Goal = Said.Goal; Sum.GoalSub = Said.GoalSub;
}

void ABSPlayerController::ClientDeed_Implementation(const FString& What, int32 N)
{
	UBSProfile* P = UBSProfile::Get(this);
	if (!P || bShots)
	{
		return;
	}
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	const ABSPlayerState* Me = GetPlayerState<ABSPlayerState>();
	if ((What == TEXT("khe") || What == TEXT("dme")) && Gs && Me)
	{
		const int64 When = FDateTime::UtcNow().ToUnixTimestamp();
		if (What == TEXT("dme"))
		{
			P->AddCoins(N ? 40 : 10, N ? TEXT("Match won") : TEXT("Match played"));
			Finish({ TEXT("Deathmatch"), Gs->MapId, N ? TEXT("W") : TEXT("L"), FString(), Me->Kills, Me->Deaths, 0, When });
			return;
		}
		FString With;
		for (const APlayerState* O : Gs->PlayerArray)
		{
			const ABSPlayerState* B = Cast<ABSPlayerState>(O);
			if (B && B != Me && B->Team == 1 && !B->IsABot())
			{
				With = B->GetPlayerName();
			}
		}
		Finish({ TEXT("Kill House"), TEXT("killhouse"), TEXT("-"), FString::Printf(TEXT("Wave %d"), N), Me->Kills, Me->Deaths, 0, When });
		P->Run({ N, Me->Kills, With, When });
		return;
	}
	if (What == TEXT("dth"))
	{
		++P->Deaths;
		Sum.Row = 0;
		P->Save();
		return;
	}
	if (What == TEXT("cmp"))
	{
		const int32 M = FMath::Clamp(N / 8, 0, BSCamp::Num - 1), Got = FMath::Clamp(N % 8, 0, 3), Was = P->Stars(M);
		if (Got > Was)
		{
			P->Counts.Add(FString::Printf(TEXT("cm%d"), M), Got);
			P->AddCoins(60 * (Got - Was), TEXT("Mission won"));
			const int32 Q = M / BSCamp::Each;
			const FBSSquad& Sq = BSCamp::Squad(Q);
			const FString Uid = FString::Printf(TEXT("ch_%s"), Sq.Skin);
			bool bAll = true;
			for (int32 I = 0; I < BSCamp::Each; ++I) { bAll = bAll && P->Stars(Q * BSCamp::Each + I) > 0; }
			if (bAll && !P->Items.ContainsByPredicate([&Uid](const FBSOwned& O) { return O.Uid == Uid; }))
			{
				P->Items.Add({ Uid, Sq.Skin });
				const FBSSkin* Sk = UBSProfile::Find(Sq.Skin);
				Remember(200, FString(Sq.Name) + TEXT(" beaten"), Sk ? Sk->Name + TEXT(" is yours") : FString());
				P->Notes.Add({ Sk ? Sk->Name + TEXT(" is yours") : FString(Sq.Name), 8.f });
			}
			P->Save();
		}
		const FBSMission& Nx = BSCamp::Mission(Got ? FMath::Min(M + 1, BSCamp::Num - 1) : M);
		const FBSMap::FEntry* Mp = FBSMap::Find(Nx.Map);
		Sum.Goal = Nx.Name();
		Sum.GoalSub = Mp ? FString(Mp->Name) : FString();
		return;
	}
	if (What == TEXT("ssn"))
	{
		if (N) { P->AddCoins(400, TEXT("Rivals season won")); }
		Remember(N ? 100 : 50, N ? TEXT("Rivals season won") : TEXT("The Rivals take the season"), N ? TEXT("400 coins. They come back stronger") : TEXT("A new one starts"));
		return;
	}
	if (What == TEXT("khw"))
	{
		// the longest run counts, not the sum
		const int32* Was = P->Counts.Find(What);
		P->Count(What, FMath::Max(0, N - (Was ? *Was : 0)));
		P->AddCoins(10 + N * 5, FString::Printf(TEXT("Wave %d"), N));
		RoundKills = 0;
		return;
	}
	P->Count(What);
}

void ABSPlayerController::ClientKill_Implementation(bool bHead, uint8 Gun, uint8 Flags, float Metres, bool bBot)
{
	KillT = 1.f;
	UBSProfile* P = UBSProfile::Get(this);
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	if (P && Gs && !bShots)
	{
		const bool bKnife = Gun < BSGuns::Num && BSGuns::List[Gun].Slot == 3, bSmall = Gs->Mode != EBSMode::Bomb;
		++P->Kills;
		++Sum.Kills; ++Sum.Row;
		Sum.Heads += bHead ? 1 : 0;
		{
			// the kill worth telling somebody about
			const FString With = Gun < BSGuns::Num ? FString(BSGuns::List[Gun].Name) : FString();
			const FString Where = Gs->Mode == EBSMode::Bomb ? FString::Printf(TEXT("Round %d"), Gs->Round) : FString::Printf(TEXT("Kill %d"), Sum.Kills);
			const int32 M = FMath::RoundToInt32(Metres), In = RoundKills + 1;
			if (Gs->Mode != EBSMode::Free && In >= 2) { Remember(In >= 3 ? 60 + In * 20 : 42, FString::Printf(TEXT("%d kills in one round"), In), Where); }
			if (Gs->Mode == EBSMode::Free && Sum.Row >= 3) { Remember(30 + Sum.Row * 10, FString::Printf(TEXT("%d kills without dying"), Sum.Row), With); }
			if (bKnife) { Remember(75, TEXT("Knife kill"), Where); }
			if (Flags & 8) { Remember(62, TEXT("Kill through a wall"), With); }
			if (Flags & 1) { Remember(58, TEXT("Kill through smoke"), With); }
			if (Flags & 4) { Remember(52, TEXT("Kill in mid-air"), With); }
			if (M >= 25 && !bKnife) { Remember(20 + M / 2 + (bHead ? 15 : 0), FString::Printf(TEXT("%s from %d m"), bHead ? TEXT("Headshot") : TEXT("Kill"), M), With); }
			Remember(bHead ? 15 : 5, bHead ? TEXT("Headshot") : TEXT("Kill"), With);
		}
		P->AddCoins(bKnife ? (bSmall ? 5 : 25) : bHead ? (bSmall ? 4 : 15) : bSmall ? 3 : 10, bKnife ? TEXT("Knife kill") : bHead ? TEXT("Headshot") : TEXT("Kill"));
		if (bHead)
		{
			P->Count(bBot ? TEXT("hsb") : TEXT("hsp"));
		}
		if (bKnife || Gun == BSGuns::HE)
		{
			P->Count(bKnife ? TEXT("kn") : TEXT("he"));
		}
		else
		{
			if (Flags & 8)
			{
				P->Count(TEXT("wb"));
			}
			if (Metres >= 35.f)
			{
				P->Count(TEXT("far"));
			}
		}
		if (Gs->Mode != EBSMode::Free && ++RoundKills == 3)
		{
			P->Count(TEXT("tri"));
		}
	}
	if (UBSAssets* As = UBSAssets::Get(this))
	{
		const float Now = GetWorld()->GetTimeSeconds();
		if (Now - CrunchT > 0.8f) { Crunched = 0; }
		if (!bHead) { As->Play(this, TEXT("body_kill"), FVector::ZeroVector, 0.42f, true); }
		else if (Crunched > 0) { --Crunched; }
		else { As->Play(this, TEXT("body_crunch"), FVector::ZeroVector, 1.5f, true); CrunchT = Now; }
		As->Play(this, TEXT("body_drop"), FVector::ZeroVector, bHead ? 0.55f : 0.8f, true);
	}
}

ABSCharacter* ABSPlayerController::Watching() const
{
	ABSCharacter* C = Cast<ABSCharacter>(GetViewTarget());
	return C && C != GetPawn() ? C : nullptr;
}

/** Dead: after a moment on the ground, see through the eyes of a living team mate. */
void ABSPlayerController::Spectate(float Dt)
{
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	const ABSPlayerState* S = GetPlayerState<ABSPlayerState>();
	DeadFor += Dt;
	const ABSKillCam* Cam = ABSKillCam::Get(this);
	if (Cam && Cam->IsOn())
	{
		return;
	}
	if (!Gs || !S || Gs->Mode == EBSMode::Free || (GetPawn() && DeadFor < 2.f))
	{
		return;
	}
	TArray<ABSCharacter*> L;
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
	{
		if (!It->bDead && It->Team == S->Team && *It != GetPawn())
		{
			L.Add(*It);
		}
	}
	L.Sort([](const ABSCharacter& A, const ABSCharacter& B) { return A.GetUniqueID() < B.GetUniqueID(); });
	int32 I = L.IndexOfByKey(Watched.Get());
	if (!L.Num())
	{
		return;
	}
	if (!bMenu && WasInputKeyJustPressed(EKeys::LeftMouseButton) && I != INDEX_NONE)
	{
		I = (I + 1) % L.Num();
	}
	Watched = L[FMath::Max(I, 0)];
	if (GetViewTarget() != Watched.Get())
	{
		SetViewTarget(Watched.Get());
	}
	const APlayerState* Ps = Watched->GetPlayerState();
	if (!bMenu && WasInputKeyJustPressed(EKeys::E) && Ps && Ps->IsABot() && (Gs->Mode == EBSMode::Bomb || Gs->Mode == EBSMode::Kill))
	{
		Wanted = Watched;
		ServerTakeBot(Watched.Get());
	}
}

void ABSPlayerController::PlayerTick(float Dt)
{
	Super::PlayerTick(Dt);
	if (IsLocalController()) { TickLobby(); TickHow(Dt); }
	if (UBSAssets* Lib = Curtain < 0.f && IsLocalController() ? UBSAssets::Get(this) : nullptr; Lib && !Lib->bIntroOn)
	{
		Lib->WarmStep(0.f); // one thing a frame: the menu, and finishes of men who join
	}
	if (Curtain >= 0.f)
	{
		// the first second of a map happens behind black: every effect is drawn once there
		const float WasC = Curtain;
		Curtain += FMath::Min(Dt, 0.1f);
		UBSAssets* Lib = UBSAssets::Get(this);
		const ABSGameState* Here = GetWorld()->GetGameState<ABSGameState>();
		if (Lib && !Lib->bInMatch)
		{
			Curtain = -1.f;
		}
		else if (!Here || !Here->Map().IsValid())
		{
			Curtain = 0.f;
		}
		else if (PlayerCameraManager && WasC == 0.f)
		{
			PlayerCameraManager->SetManualCameraFade(1.f, FLinearColor::Black, false);
		}
		else if (WasC < 0.25f && !(Lib && Lib->WarmStep(50.f)))
		{
			Curtain = 0.1f;
		}
		else if (WasC < 0.25f && Curtain >= 0.25f)
		{
			FVector At;
			FRotator To;
			GetPlayerViewPoint(At, To);
			if (ABSFx* Fx = ABSFx::Get(this))
			{
				Fx->Rehearse(At, FRotator(0.f, To.Yaw, 0.f).Vector());
				if (ABSCharacter* Own = Cast<ABSCharacter>(GetPawn())) { Own->DryShot(); }
			}
		}
		else if (Curtain > 1.2f && PlayerCameraManager)
		{
			PlayerCameraManager->StartCameraFade(1.f, 0.f, 0.5f, FLinearColor::Black);
			Curtain = -1.f;
		}
	}
	KillT = FMath::Max(0.f, KillT - Dt);
	if (bShots && FPlatformTime::Seconds() - GStartTime > 2700.0)
	{
		// a test that got stuck ends by itself
		UE_LOG(LogTemp, Error, TEXT("Block Strike: test took too long"));
		ConsoleCommand(TEXT("quit"));
		return;
	}
	if (NetRole_)
	{
		TickNet(Dt);
		return;
	}
	if (const UBSAssets* X = UBSAssets::Get(this); X && X->bInMatch && !X->WatchFile.IsEmpty()) { TickWatch(Dt); return; }
	if (bShots)
	{
		const UBSAssets* X = UBSAssets::Get(this);
		if (X && !X->bInMatch)
		{
			MenuCam(Dt);
			ShotT += Dt;
			if (X->bOpening)
			{
				// pictures at the beginning, and close together while the name goes to its corner
				static int32 N = 0;
				const float At = X->bIntroOn ? N * 0.8f : -1.f;
				static float Next = 0.f;
				if (ShotT >= (X->bIntroOn ? At : Next))
				{
					Next = ShotT + 0.12f;
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Shots") / FString::Printf(TEXT("o_%02d_%s_%03d.png"), N, X->bIntroOn ? TEXT("film") : TEXT("name"), FMath::RoundToInt32(X->RevealT * 100.f)), true, false);
					++N;
				}
				if (!X->bIntroOn && X->RevealT > 2.6f) { UBSAssets::Get(this)->bOpening = false; NextOnTour(); }
				return;
			}
			if (X->bPages)
			{
				TickPages();
				return;
			}
			if (ShotT > 9.f && ShotN == 0)
			{
				ShotN = 1;
				TestMenu();
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Shots") / FString::Printf(TEXT("front_%s.png"), *X->MapId), true, false);
			}
			else if (ShotT > 9.6f && ShotN == 1)
			{
				// the same view without the menu, for the map's own card
				ShotN = 2;
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Shots") / FString::Printf(TEXT("card_%s.png"), *X->MapId), false, false);
			}
			else if (ShotT > 10.2f)
			{
				NextOnTour();
			}
			return;
		}
		if (GTaps) { TickTaps(); return; }
		X && X->bSoak ? TickSoak(Dt) : X && X->bMotion ? TickMotion(Dt) : X && X->bFilm ? TickFilm(Dt) : X && X->bCards ? TickCards(Dt) : X && X->bWalk ? TickWalk(Dt) : X && X->bSee ? TickSee(Dt) : X && X->bReel ? TickReel(Dt) : TickShots(Dt);
		return;
	}
	const UBSAssets* As = UBSAssets::Get(this);
	if (As && !As->bInMatch)
	{
		MenuCam(Dt);
		if (Menu.IsValid() && WasInputKeyJustPressed(EKeys::Escape)) { Menu->Back(); }
		return;
	}
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	if (As && As->bInMatch && (WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::F10)))
	{
		if (bPick)
		{
			bPick = false;
		}
		else if (!bMenu || !Menu.IsValid() || !Menu->Back())
		{
			ToggleMenu(!bMenu);
		}
	}
	ABSCharacter* Me = Cast<ABSCharacter>(GetPawn());
	bScores = !bMenu && IsInputKeyDown(EKeys::Tab);
	if (!bMenu && !Quick.IsValid() && WasInputKeyJustPressed(EKeys::Y)) { QuickTalk(true); return; }
	if (!bMenu && !Quick.IsValid() && (WasInputKeyJustPressed(EKeys::T) || WasInputKeyJustPressed(EKeys::Enter))) { QuickTalk(true, true); return; }
	if (WasInputKeyJustPressed(EKeys::SpaceBar)) { ABSKillCam* Reel = ABSKillCam::Get(this); const bool bEnd = Reel && Reel->bBest; if (Reel && Reel->Skip()) { if (!bEnd) { ServerSkip(); } } else if (!bMenu && !Quick.IsValid() && CanRate()) { bSkip = true; ServerSkip(); } }
	if (!bMenu && !Quick.IsValid() && CanRate())
	{
		static const FKey Digits[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six };
		// first how good it was, then what about, and the line to write on opens by itself
		for (int32 I = 0; I < 6; ++I)
		{
			if (!WasInputKeyJustPressed(Digits[I])) { continue; }
			if (MyStars) { MyAbout = uint8(I); bNoted = false; QuickTalk(true, true); return; }
			if (I < 5) { MyStars = I + 1; ServerRate(uint8(MyStars), 255, FString()); break; }
		}
	}
	TickPing();
	if (!bMenu && WasInputKeyJustPressed(EKeys::M))
	{
		if (const ABSPlayerState* S = GetPlayerState<ABSPlayerState>())
		{
			ServerSide(S->Team ^ 1);
		}
	}
	if (!Me || Me->bDead)
	{
		if (Me)
		{
			Me->WantFire(false);
		}
		if (As && As->bInMatch)
		{
			Spectate(Dt);
		}
		return;
	}
	if (Known.Get() != Me)
	{
		Known = Me;
		DeadFor = 0.f;
		if (Wanted.Get() == Me)
		{
			// a bot's body: keep what it was holding
			Me->Rifle = Me->Def().Slot == 1 ? int32(Me->Held) : Rifle;
			SetViewTarget(Me);
		}
		else
		{
			// a new life: same rifle and knife as before
			Me->Rifle = Gs ? Gs->Allowed(Rifle) : Rifle;
			Me->Knife = MyKnife();
			Me->Equip(Me->Rifle);
		}
		Wanted.Reset();
		bUsing = false;
	}
	if (bMenu || !Gs)
	{
		Me->WantFire(false);
		if (bUsing)
		{
			bUsing = false;
			Me->ServerUse(false);
		}
		return;
	}
	float Dx = 0.f, Dy = 0.f;
	GetInputMouseDelta(Dx, Dy);
	if (bWheel) { Dx = Dy = 0.f; }
	FRotator R = GetControlRotation();
	const float Slow = Me->Scope == 1 ? 0.45f * ScopeSens : Me->Scope == 2 ? 0.18f * ScopeSens : 1.f;
	const float Turn = 0.126f * Sens * Slow; // degrees for one mouse count
	R.Yaw += Dx * Turn;
	R.Pitch = FMath::Clamp(FRotator::NormalizeAxis(R.Pitch) + Dy * Turn, -88.0, 88.0);
	R.Roll = 0.f;
	SetControlRotation(R);

	const bool bFrozen = Gs->Phase == EBSPhase::Freeze, bBusy = Me->UseSince > 0.f;
	const float F = (IsInputKeyDown(EKeys::W) ? 1.f : 0.f) - (IsInputKeyDown(EKeys::S) ? 1.f : 0.f);
	const float S = (IsInputKeyDown(EKeys::D) ? 1.f : 0.f) - (IsInputKeyDown(EKeys::A) ? 1.f : 0.f);
	const FRotator Flat(0.f, R.Yaw, 0.f);
	const FVector Go = (Flat.Vector() * F + FRotationMatrix(Flat).GetUnitAxis(EAxis::Y) * S).GetSafeNormal();
	if (!bFrozen && !bBusy)
	{
		Me->AddMovementInput(Go, (IsInputKeyDown(EKeys::LeftShift) ? 0.52f : 1.f) * (Me->Scope ? 0.55f : 1.f));
		if (WasInputKeyJustPressed(EKeys::SpaceBar))
		{
			Me->PressJump();
		}
	}
	if (IsInputKeyDown(UBSAssets::Get(this) && UBSAssets::Get(this)->bCrouchC ? EKeys::C : EKeys::LeftControl))
	{
		Me->Crouch();
	}
	else
	{
		Me->UnCrouch();
	}
	Me->WantFire(!bFrozen && !bBusy && (IsInputKeyDown(EKeys::LeftMouseButton) || WasInputKeyJustPressed(EKeys::LeftMouseButton))); // a click shorter than a frame is one too
	if (WasInputKeyJustPressed(EKeys::R))
	{
		Me->StartReload();
	}
	if (WasInputKeyJustPressed(EKeys::F))
	{
		Me->Inspect();
	}
	if (WasInputKeyJustPressed(EKeys::RightMouseButton) && !bBusy && !(bFrozen && Me->Def().Slot > 2))
	{
		Me->Aim();
	}
	// E: a rifle on the ground first, otherwise the bomb for as long as it is held
	if (WasInputKeyJustPressed(EKeys::E))
	{
		ABSDrop* D = Me->DropNear();
		const bool bBombHere = Gs->Phase == EBSPhase::Planted && Me->IsCT() && Gs->Bomb && FVector::Dist2D(Gs->Bomb->GetActorLocation(), Me->GetActorLocation()) < 150.f;
		if (D && !bBombHere && !(Me->bHasBomb && Gs->SiteAt(Me->GetActorLocation()) >= 0))
		{
			Me->Take(D);
		}
		else
		{
			bUsing = true;
			Me->ServerUse(true);
		}
	}
	if (bUsing && !IsInputKeyDown(EKeys::E))
	{
		bUsing = false;
		Me->ServerUse(false);
	}
	LateT = FMath::Max(0.f, LateT - Dt);
	if (WasInputKeyJustPressed(EKeys::B))
	{
		bPick = !bPick && BuyLeft() > 0.f;
		LateT = BuyLeft() > 0.f ? 0.f : 1.4f;
	}
	bPick = bPick && BuyLeft() > 0.f;
	const FKey Keys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine, EKeys::Zero, EKeys::Hyphen, EKeys::Equals };
	for (int32 I = 0; I < UE_ARRAY_COUNT(Keys); ++I)
	{
		if (!WasInputKeyJustPressed(Keys[I]))
		{
			continue;
		}
		if (bPick && I < 6)
		{
			bPick = false;
			Choose(PickList[I]);
		}
		else if (I < 4)
		{
			Me->EquipSlot(I + 1);
		}
		else if (I < 7)
		{
			Me->Equip(I == 4 ? int32(BSGuns::Flash) : I == 5 ? int32(BSGuns::HE) : int32(BSGuns::Smoke));
		}
	}
	if (WasInputKeyJustPressed(EKeys::Q))
	{
		Me->NextSlot(0);
	}
	if (As && As->bWheelJumps)
	{
		if (!bFrozen && !bBusy && (WasInputKeyJustPressed(EKeys::MouseScrollDown) || WasInputKeyJustPressed(EKeys::MouseScrollUp)))
		{
			Me->PressJump();
		}
	}
	else if (WasInputKeyJustPressed(EKeys::MouseScrollDown))
	{
		Me->NextSlot(1);
	}
	else if (WasInputKeyJustPressed(EKeys::MouseScrollUp))
	{
		Me->NextSlot(-1);
	}
}

void ABSPlayerController::TickNet(float Dt)
{
	const TCHAR* Who = NetRole_ == 1 ? TEXT("host") : TEXT("friend");
	ShotT += Dt;
	static bool bDropped = false;
	if (NetRole_ == 2 && GetNetMode() == NM_Standalone)
	{
		if (ShotT > (bDropped ? 6.f : 20.f))
		{
			ShotT = -100.f;
			UE_LOG(LogTemp, Display, TEXT("Block Strike: net friend joins"));
			if (UBSAssets* As_ = UBSAssets::Get(this)) { As_->bLobby = true; As_->Went = TEXT("127.0.0.1"); }
			ClientTravel(TEXT("127.0.0.1?bsseat=") + UBSAssets::MySeat(), TRAVEL_Absolute);
		}
		return;
	}
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	const ABSPlayerState* Ps = GetPlayerState<ABSPlayerState>();
	ABSCharacter* Me = Cast<ABSCharacter>(GetPawn());
	if (!Gs || !Ps)
	{
		return;
	}
	static int32 Lobbies = 0;
	static float LobT = 0.f;
	static bool bShot = false;
	if (bInLobby)
	{
		int32 Ready = 0;
		UBSAssets* As_ = UBSAssets::Get(this);
		MenuCam(Dt);
		LobT = Gs->People(Ready) >= 2 ? LobT + Dt : 0.f;
		static int32 Set = -1;
		if (NetRole_ == 1 && LobT > 2.f && Set != Lobbies)
		{
			// the host picks something else each time: the friend must see it and land in it
			Set = Lobbies;
			As_->PlayMode = Lobbies ? UBSAssets::Campaign : UBSAssets::Casual;
			As_->Mission = 1;
			As_->MapId = Lobbies ? TEXT("souk") : TEXT("dunes_scars");
			ShowMap();
			Menu->Redo();
		}
		if (LobT > 6.f && NetRole_ == 1 && !Ps->bReady) { ServerReady(true); }
		if (LobT > 9.f && !bShot)
		{
			bShot = true;
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Shots") / FString::Printf(TEXT("lobby_%s_%d.png"), Who, Lobbies), true, false);
			UE_LOG(LogTemp, Display, TEXT("Block Strike: net %s in lobby %d, map %s, plan %d, ready %d"), Who, Lobbies, *Gs->MapId, Gs->PlanMode, Ready);
		}
		if (LobT > 10.f && NetRole_ == 2 && !Ps->bReady) { ServerReady(true); }
		ShotT = 0.f;
		return;
	}
	if (LobT > 0.f) { LobT = 0.f; bShot = false; ++Lobbies; UE_LOG(LogTemp, Display, TEXT("Block Strike: net %s, match %d begins"), Who, Lobbies); }
	if (NetRole_ == 1 && Lobbies == 1 && ShotT > 95.f && HasAuthority())
	{
		// the last screen, cut short: both must land in the lobby again
		ABSGameState* Mine = GetWorld()->GetGameState<ABSGameState>();
		Mine->ScoreCT = ToWin;
		Mine->Phase = EBSPhase::Over;
		Mine->EndsAt = Mine->Clock();
		ShotT = -20.f;
	}
	const float T = ShotT;
	if (NetRole_ == 2 && Lobbies == 1 && !bDropped && T > 34.f && Me && !Me->bDead)
	{
		// his line goes dead in the middle of a round; a moment later he comes back
		bDropped = true;
		UBSAssets* As_ = UBSAssets::Get(this);
		UE_LOG(LogTemp, Display, TEXT("Scarline: net friend drops out, %d-%d, way back %s"), Ps->Kills, Ps->Deaths, *As_->BackTo);
		As_->bInMatch = false;
		UGameplayStatics::OpenLevel(this, TEXT("/Game/BS/Maps/Arena"));
		return;
	}
	const float Beat = FMath::Fmod(T, 9.f);
	if (Gs->Phase == EBSPhase::Done && !bNoted) { bNoted = true; MyStars = NetRole_ == 1 ? 4 : 5; ServerRate(uint8(MyStars), NetRole_ == 1 ? 0 : 5, NetRole_ == 1 ? TEXT("Steps are easier to place now") : TEXT("More rounds please")); }
	if (T > 9.f && Beat > 4.f && Beat < 4.f + Dt * 1.01f && Gs->Mode == EBSMode::Bomb)
	{
		// something to say and something to point at, before every picture
		const int32 K = FMath::FloorToInt32(T / 9.f);
		const FVector2D B = Gs->Map()->Sites.Num() > 1 ? Gs->Map()->Sites[K & 1].At : FVector2D(3000.f, 3000.f);
		FVector At(B.X, B.Y, 20.f);
		const uint8 Kind = uint8(1 + K % 4);
		if (K % 3 == 0) { Aimed(At); }
		ServerPing(Kind, At);
		ServerSay(FString::Printf(TEXT("%s, line %d"), K & 1 ? TEXT("Two at the back door") : TEXT("Smoke first, then we go"), K), K % 3 == 1);
	}
	bWheel = T > 48.f && T < 53.f;
	WheelAt = FVector2D(40.0, 6.0);
	if (!Me || Me->bDead)
	{
		Spectate(Dt);
	}
	const bool bLadder = Lobbies >= 2 && T > 12.f && Gs->Map().IsValid() && Gs->Map()->Ladders.Num();
	if (bLadder && Me && !Me->bDead)
	{
		// both of them up a ladder: the friend's machine foresees his climb, the host has the last word
		const FBSMap::FLadder& L = Gs->Map()->Ladders[0];
		if (HasAuthority() && T < 12.f + Dt * 1.5f)
		{
			int32 N = 0;
			for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
			{
				if (!It->IsPlayerControlled()) { continue; }
				It->Health = 9000.f;
				It->TeleportTo(FVector(L.At.X, L.At.Y, 96.f) - L.To * (130.f + 130.f * N++), L.To.Rotation(), false, true);
			}
		}
		SetControlRotation(FRotator(0.f, L.To.Rotation().Yaw, 0.f));
		if (T > 13.f && T < 17.f) { Me->AddMovementInput(L.To, 1.f); }
		if (int32(T * 5.f) != int32((T - Dt) * 5.f) && T < 18.f)
		{
			FString S;
			for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It) { if (It->GetPlayerState<ABSPlayerState>() && !It->GetPlayerState<ABSPlayerState>()->IsABot()) { S += FString::Printf(TEXT(" [%s feet %.0f, %.0f from it, way %d]"), *It->GetPlayerState<ABSPlayerState>()->GetPlayerName(), It->GetActorLocation().Z - It->GetSimpleCollisionHalfHeight(), float((L.At - It->GetActorLocation()) | L.To), int32(It->GetCharacterMovement()->MovementMode)); } }
			UE_LOG(LogTemp, Display, TEXT("Scarline: ladder %s %.1f s:%s"), Who, T, *S);
		}
	}
	if (Me && !Me->bDead && Gs->Phase != EBSPhase::Freeze && !bLadder)
	{
		// a small round of everything a player does
		const float C = FMath::Fmod(T, 24.f);
		const FRotator Look(0.f, GetControlRotation().Yaw + (C < 8.f ? Dt * 25.f : 0.f), 0.f);
		SetControlRotation(Look);
		if (C < 8.f)
		{
			Me->AddMovementInput(Look.Vector(), 1.f);
		}
		if (C > 3.f && C < 3.f + Dt * 1.5f)
		{
			Me->PressJump();
		}
		const int32 Want = C < 12.f ? int32(BSGuns::AK) : C < 15.f ? int32(BSGuns::Smoke) : C < 18.f ? int32(BSGuns::HE) : int32(BSGuns::Karambit);
		if (Me->Held != Want)
		{
			Me->Equip(Want);
		}
		Me->WantFire((C > 8.5f && C < 9.6f) || (C > 13.f && C < 13.15f) || (C > 16.f && C < 16.15f) || (C > 19.f && C < 19.1f));
		if (C > 10.f && C < 10.f + Dt * 1.5f)
		{
			Me->StartReload();
		}
	}
	NetSay -= Dt;
	if (NetSay <= 0.f)
	{
		NetSay = 2.f;
		FString S;
		for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
		{
			const ABSPlayerState* O = It->GetPlayerState<ABSPlayerState>();
			S += FString::Printf(TEXT(" [%s %d%s %d,%d hp%d gun%d]"), O ? *O->GetPlayerName() : TEXT("?"), It->Team, It->bDead ? TEXT("x") : TEXT(""), FMath::RoundToInt32(It->GetActorLocation().X), FMath::RoundToInt32(It->GetActorLocation().Y), FMath::RoundToInt32(It->Health), int32(It->Held));
		}
		if (NetRole_ == 1 && T > 24.f && Gs->Built && Gs->Gone.Num() < 3 && Gs->Map()->bScars)
		{
			// break a few things and see that the other machine follows
			for (const FBSMap::FDoor& D : Gs->Map()->Boards) { Gs->Built->Wear(D.At + FVector(0.f, 0.f, 90.f), 99); }
		}
		UE_LOG(LogTemp, Display, TEXT("Block Strike: net %s scars %d listed, %d applied"), Who, Gs->Gone.Num(), Gs->Built ? Gs->Built->Lost() : -1);
		int32 Sm = 0, Nd = 0, Dr = 0;
		for (TActorIterator<ABSSmoke> It(GetWorld()); It; ++It) { ++Sm; }
		for (TActorIterator<ABSNade> It(GetWorld()); It; ++It) { ++Nd; }
		for (TActorIterator<ABSDrop> It(GetWorld()); It; ++It) { ++Dr; }
		UE_LOG(LogTemp, Display, TEXT("Block Strike: net %s %.0f s, clock %.1f, phase %d, round %d, %d-%d, team %d, smoke %d nade %d drop %d, ping %.0f, worn %d:%s"), Who, T, Gs->Clock(), int32(Gs->Phase), Gs->Round, Gs->ScoreT, Gs->ScoreCT, Ps->Team, Sm, Nd, Dr, Ps->GetPingInMilliseconds(), Ps->Worn.Num(), *S);
	}
	if (T > 14.f + ShotN * 9.f && ShotN < 9)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Shots") / FString::Printf(TEXT("net_%s_%s%d.png"), Who, bDropped ? TEXT("b") : TEXT(""), ShotN), true, false);
		++ShotN;
	}
	if (Lobbies >= 2 && T > (NetRole_ == 1 ? 48.f : 40.f))
	{
		ShotT = -1000.f;
		ConsoleCommand(TEXT("quit"));
	}
}

/** Tour only: every page of the menu, one after the other. */
void ABSPlayerController::TickPages()
{
	if (const UBSAssets* X = UBSAssets::Get(this); X && X->bCaseFilm)
	{
		// a rifle, a pistol, a knife and a pair of gloves come out of their cases
		static const TCHAR* W[] = { TEXT("ak_fire"), TEXT("de_blaze"), TEXT("kar_fade"), TEXT("gl_lava") };
		static const float From[] = { 0.24f, 0.44f, 0.9f, 1.10f, 1.45f, 1.95f }, To[] = { -0.12f, 0.04f, 0.14f, 0.28f, 0.45f, 0.7f, 1.0f, 1.6f, 2.4f };
		constexpr int32 Na = UE_ARRAY_COUNT(From), Nb = UE_ARRAY_COUNT(To), Nm = 3, All = Na + Nm + Nb;
		if (ShotT < 9.f || !Menu.IsValid()) { return; }
		const int32 K = ShotN / (All + 1), I = ShotN % (All + 1) - 1;
		if (K >= int32(UE_ARRAY_COUNT(W))) { NextOnTour(); return; }
		if (I < 0) { if (K == 0) { TestMenu(); } if (UBSProfile* P = UBSProfile::Get(this)) { P->bPretend = true; P->Coins = 2345; } Menu->Test(FString(TEXT("case:")) + W[K]); ++ShotN; return; }
		const float End = Menu->CaseEnd(), When = I < Na ? From[I] : I < Na + Nm ? 2.1f + (End - 2.1f) * (I - Na) / Nm : End + To[I - Na - Nm];
		if (Menu->CaseT() >= When)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Shots") / FString::Printf(TEXT("case_%d_%02d.png"), K, I), true, false);
			++ShotN;
		}
		return;
	}
	static const TCHAR* L[] = { TEXT("page:0"), TEXT("maps"), TEXT("ranked"), TEXT("rivals"), TEXT("campaign"), TEXT("look:cp_ak"), TEXT("look:cp_deagle"), TEXT("look:cp_awp"), TEXT("look:cp_m4"), TEXT("look:cp_kar"), TEXT("page:1"), TEXT("slot:karambit"), TEXT("slot:glove"), TEXT("page:2"), TEXT("store:masters"), TEXT("page:3"), TEXT("page:4"), TEXT("page:8"), TEXT("faces"), TEXT("report"), TEXT("back"), TEXT("place:ak"), TEXT("place:deagle"), TEXT("store:stickers1"), TEXT("look:st_young"), TEXT("store:lucid"), TEXT("look:lu_ak_deep"), TEXT("look:lu_awp_eyes"), TEXT("look:lu_m4_clock"), TEXT("look:lu_ke_eyes"), TEXT("look:lu_dg_mirror"), TEXT("look:lu_ak_home"), TEXT("look:lu_m4_coin"), TEXT("look:lu_awp_globe"), TEXT("look:lu_awp_trails"), TEXT("look:lu_ke_ferro"), TEXT("look:rk_silver"), TEXT("look:rk_gold"), TEXT("look:rk_diamond"), TEXT("look:rk_elite"), TEXT("page:7"), TEXT("set:0"), TEXT("set:1"), TEXT("set:2"), TEXT("set:3"), TEXT("set:4"), TEXT("update:1"), TEXT("update:2"), TEXT("look:ak_fire"), TEXT("look:ak_synth"), TEXT("look:ak_circuit"), TEXT("look:ak_night"), TEXT("look:ak_rust"), TEXT("look:ak_dock"), TEXT("look:ak_vine"), TEXT("look:ak_tube"), TEXT("look:ak_frost"), TEXT("look:m4_hazard"), TEXT("look:m4_riviera"), TEXT("look:m4_glitch"), TEXT("look:m4_casehard"), TEXT("look:m4_vapor"), TEXT("look:awp_sakura"), TEXT("look:awp_storm"), TEXT("look:awp_aurora"), TEXT("look:awp_summit"), TEXT("look:awp_ink"), TEXT("look:awp_express"), TEXT("look:awp_overdrive"), TEXT("look:de_blaze"), TEXT("look:de_lemon"), TEXT("look:de_pixel"), TEXT("look:deagle_kintsugi"), TEXT("look:deagle_oil"), TEXT("look:kar_fade"), TEXT("look:kar_doppler"), TEXT("look:kar_tiger"), TEXT("look:m9_web"), TEXT("look:bf_slaughter"), TEXT("look:flip_marblef"), TEXT("look:stil_phantom"), TEXT("look:bowie_ink"), TEXT("case:st_ace"), TEXT("wait1"), TEXT("wait2"), TEXT("wait3")};
	const float Each = 1.7f, At = ShotT - 8.f;
	const int32 K = FMath::FloorToInt32(At / Each);
	if (At < 0.f || !Menu.IsValid())
	{
		return;
	}
	if (K >= int32(UE_ARRAY_COUNT(L)))
	{
		NextOnTour();
		return;
	}
	if (ShotN < K * 2 + 1)
	{
		ShotN = K * 2 + 1;
		if (K == 0) { TestMenu(); if (UBSFriends* Fr = UBSFriends::Get(this)) { Fr->Pretend(); Menu->Redo(); } }
		if (UBSProfile* P = UBSProfile::Get(this); P && K == 0)
		{
			// things to look at; never saved
			P->bPretend = true;
			for (int32 I = 0; I < 7; ++I) { P->Counts.Add(FString::Printf(TEXT("cm%d"), I), 1 + (I * 5 + 2) % 3); }
			P->Coins = 2345; P->Played = 14; P->Wins = 9; P->Mmr = 1183; P->Peak = 1212; P->Kills = 212; P->Deaths = 168;
			P->Log.Reset(); P->Runs.Reset();
			const int64 T = FDateTime::UtcNow().ToUnixTimestamp();
			P->Log.Add({ TEXT("Ranked"), TEXT("dunes"), TEXT("W"), TEXT("8 - 5"), 19, 11, 24, T - 900 });
			P->Log.Add({ TEXT("Ranked"), TEXT("harbor_night"), TEXT("L"), TEXT("6 - 8"), 14, 13, -18, T - 5000 });
			P->Log.Add({ TEXT("Casual"), TEXT("hanok"), TEXT("W"), TEXT("8 - 2"), 22, 6, 0, T - 90000 });
			P->Runs.Add({ 9, 71, TEXT("Alone"), T - 7000 });
			int32 N = 0;
			for (const TCHAR* I : { TEXT("ak_fire"), TEXT("ak_vine"), TEXT("ak_neon"), TEXT("ak_neon"), TEXT("ak_gem#417"), TEXT("m4_reactor"), TEXT("awp_dragon"), TEXT("deagle_kintsugi"), TEXT("kar_fade"), TEXT("gl_lava"), TEXT("bf_glacier"), TEXT("m9_agate") }) { if (UBSProfile::Find(I)) { P->Items.Add({ FString::Printf(TEXT("t%d"), ++N), I }); } }
			for (const FString& I : UBSProfile::Order()) { if (I.StartsWith(TEXT("st_"))) { P->Items.Add({ I + TEXT("t"), I }); } }
			P->Name = TEXT("Youngpugger"); P->Pic = TEXT("st_young");
			P->Stuck.Reset();
			P->Stuck.Add(TEXT("ak:0"), TEXT("st_youngt")); P->Stuck.Add(TEXT("ak:1"), TEXT("st_acet")); P->Stuck.Add(TEXT("ak:2"), TEXT("st_scarlinet")); P->Stuck.Add(TEXT("ak:3"), TEXT("st_skullt")); P->Stuck.Add(TEXT("deagle:0"), TEXT("st_gouldt")); P->Stuck.Add(TEXT("deagle:1"), TEXT("st_clawt"));
			P->Equipped.Reset();
			P->Equipped.Add(TEXT("ak"), TEXT("ak_neon")); P->Equipped.Add(TEXT("awp"), TEXT("awp_dragon")); P->Equipped.Add(TEXT("karambit"), TEXT("kar_fade")); P->Equipped.Add(TEXT("glove"), TEXT("gl_lava"));
		}
		if (!FString(L[K]).StartsWith(TEXT("wait"))) { Menu->Test(L[K]); }
	}
	else if (ShotN < K * 2 + 2 && At - K * Each > Each - 0.3f)
	{
		ShotN = K * 2 + 2;
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Shots") / FString::Printf(TEXT("n_%02d_%s.png"), K, *FString(L[K]).Replace(TEXT(":"), TEXT("_"))), true, false);
	}
}

void ABSPlayerController::NextOnTour()
{
	UBSAssets* As = UBSAssets::Get(this);
	TArray<FString> List;
	FString Line;
	if (FParse::Value(FCommandLine::Get(), TEXT("BSMaps="), Line, false)) { Line.ParseIntoArray(List, TEXT(",")); }
	++As->Tour;
	ShotT = -1000.f;
	List.Remove(TEXT("cold"));
	if (List.IsValidIndex(As->Tour))
	{
		As->MapId = List[As->Tour];
		As->bProbe = As->bMotion = false;
		As->bRivalTest = As->MapId.RemoveFromEnd(TEXT("%"));
		As->bSoak = As->bRivalTest || As->MapId.RemoveFromEnd(TEXT("+")) || (As->bProbe = As->MapId.RemoveFromEnd(TEXT("~")));
		As->bMotion = As->MapId.RemoveFromEnd(TEXT("@"));
		As->bFilm = As->MapId.RemoveFromEnd(TEXT("$"));
		As->bCards = As->MapId.RemoveFromEnd(TEXT("="));
		As->bWalk = As->MapId.RemoveFromEnd(TEXT("-walk"));
		As->bSee = As->MapId.RemoveFromEnd(TEXT("-see"));
		As->bReel = As->MapId.RemoveFromEnd(TEXT("-reel"));
		As->bOpening = As->MapId.RemoveFromEnd(TEXT("-intro"));
		As->bCaseFilm = As->MapId.RemoveFromEnd(TEXT("-case"));
		As->bPages = As->MapId.RemoveFromEnd(TEXT("!")) || As->bCaseFilm;
		As->bInMatch = !As->MapId.RemoveFromEnd(TEXT("#")) && !As->bPages && !As->bOpening;
		UGameplayStatics::OpenLevel(this, TEXT("/Game/BS/Maps/Arena"), true, TourStop(As));
	}
	else
	{
		ConsoleCommand(TEXT("quit"));
	}
}

/** A recorded match: no menu, no soldier, only the picture and the keys to move through it. */
void ABSPlayerController::TickWatch(float Dt)
{
	UBSAssets* As = UBSAssets::Get(this);
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	if (!Gs || !Gs->Map().IsValid() || !Gs->Built) { return; }
	ABSCinema* C = ABSCinema::Get(this);
	if (!C)
	{
		C = ABSCinema::Get(this, true);
		if (!C || !C->Open(As->WatchFile))
		{
			UE_LOG(LogTemp, Display, TEXT("Block Strike: tape can't be read"));
			LeaveWatch();
			return;
		}
	}
	if (!bShots)
	{
		if (WasInputKeyJustPressed(EKeys::Escape)) { LeaveWatch(); return; }
		C->Control(this, Dt);
		return;
	}
	// a test: here and there in the match, from his eyes and from the air
	ShotT += Dt;
	static const float When[] = { 6.f, 9.f, 12.f, 15.f, 18.f, 21.f };
	if (ShotN < 6 && ShotT > When[ShotN])
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Shots") / FString::Printf(TEXT("w_%d.png"), ShotN), true, false);
		UE_LOG(LogTemp, Display, TEXT("Block Strike: watch %d round %d of %d at %.1f, through %s"), ShotN, C->Round + 1, C->D.Rounds.Num(), C->At, C->D.Men.IsValidIndex(C->Star) ? *C->D.Men[C->Star].Name : TEXT("nobody"));
		++ShotN;
	}
	else if (ShotN && ShotT > When[FMath::Min(ShotN, 6) - 1] + 0.3f && WatchN < ShotN)
	{
		// the next place: just before a kill, just after the bomb, the last round
		WatchN = ShotN;
		const int32 K = C->D.Kills.Num();
		if (K && ShotN <= 3) { C->Seek(C->D.Kills[K * ShotN / 5].T - 2.6f); C->Star = C->D.Kills[K * ShotN / 5].By; }
		else if (ShotN == 4) { for (const FBSDemo::FRound& R : C->D.Rounds) { if (R.Planted > 0.f) { C->Seek(R.Planted + 1.f); break; } } }
		else { C->Seek(C->D.Rounds.Last().From + 14.f); C->bPause = true; }
	}
	else if (ShotT > 22.f) { NextOnTour(); }
}

void ABSPlayerController::LeaveWatch()
{
	if (bShots) { NextOnTour(); return; }
	if (UBSAssets* As = UBSAssets::Get(this)) { As->WatchFile.Empty(); As->bInMatch = false; }
	UGameplayStatics::OpenLevel(this, TEXT("/Game/BS/Maps/Arena"));
}

/** Tour only: what the mouse would find under it, all over the menu. */
void ABSPlayerController::TestMenu() const
{
	const TSharedPtr<SViewport> V = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetGameViewportWidget() : nullptr;
	if (!V.IsValid() || !Menu.IsValid())
	{
		return;
	}
	const FGeometry& G = V->GetTickSpaceGeometry();
	const FVector2D Size(G.GetLocalSize());
	TArray<TSharedRef<SWindow>> Win;
	FSlateApplication::Get().GetAllVisibleWindowsOrdered(Win);
	UE_LOG(LogTemp, Display, TEXT("Block Strike: menu under the mouse, %.0f x %.0f, %d windows"), Size.X, Size.Y, Win.Num());
	for (float Y = 0.05f; Y < 1.f; Y += 0.075f)
	{
		FString Line;
		for (float X = 0.03f; X < 1.f; X += 0.04f)
		{
			const FWidgetPath P = FSlateApplication::Get().LocateWindowUnderMouse(FVector2D(G.LocalToAbsolute(FVector2D(Size.X * X, Size.Y * Y))), Win, true);
			FString C = TEXT(".");
			for (int32 I = 0; I < P.Widgets.Num(); ++I)
			{
				const FString T = P.Widgets[I].Widget->GetTypeAsString();
				C = T == TEXT("SButton") ? TEXT("B") : C == TEXT("B") ? C : T == TEXT("SRoll") ? TEXT("o") : C;
			}
			Line += C;
		}
		UE_LOG(LogTemp, Display, TEXT("Block Strike: menu %s"), *Line);
	}
	// press the right-hand card of the second row (Tramline), as a mouse would
	const UBSAssets* As = UBSAssets::Get(this);
	const FVector2D At(G.LocalToAbsolute(FVector2D(Size.X * 0.7725f, Size.Y * 0.30f)));
	const FString Was = As ? As->MapId : FString();
	FSlateApplication& Sl = FSlateApplication::Get();
	const TSet<FKey> Held({ EKeys::LeftMouseButton });
	const FPointerEvent Move(0, At, At - FVector2D(40.f, 0.f), TSet<FKey>(), EKeys::Invalid, 0.f, FModifierKeysState());
	const FPointerEvent Down(0, At, At, Held, EKeys::LeftMouseButton, 0.f, FModifierKeysState());
	const FPointerEvent Up(0, At, At, TSet<FKey>(), EKeys::LeftMouseButton, 0.f, FModifierKeysState());
	Sl.ProcessMouseMoveEvent(Move);
	Sl.ProcessMouseButtonDownEvent(nullptr, Down);
	Sl.ProcessMouseButtonUpEvent(Up);
	UE_LOG(LogTemp, Display, TEXT("Block Strike: menu press turned %s into %s"), *Was, As ? *As->MapId : TEXT("nothing"));
}

void ABSPlayerController::ShowMap()
{
	const UBSAssets* As = UBSAssets::Get(this);
	ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	if (GetNetMode() == NM_Client) { return; }
	if (ABSGameMode* Gm = As && As->bLobby ? GetWorld()->GetAuthGameMode<ABSGameMode>() : nullptr)
	{
		Gm->Plan(As->MapId, As->PlayMode, As->Level, As->Mission);
		return;
	}
	if (As && !As->bInMatch && Gs && Gs->MapId != As->MapId)
	{
		Gs->MapId = As->MapId;
		Gs->OnRep_MapId();
		LensT = 0.f;
		if (PlayerCameraManager)
		{
			PlayerCameraManager->StartCameraFade(1.f, 0.f, 0.9f, FLinearColor::Black);
		}
	}
}

void ABSPlayerController::MenuCam(float Dt)
{
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	static TMap<FString, TArray<float>> Shots;
	if (!Shots.Num())
	{
		FString Text;
		TSharedPtr<FJsonObject> J;
		Shots.Add(FString(), TArray<float>());
		if (FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / TEXT("Data/shots.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) && J.IsValid())
		{
			for (const auto& P : J->Values)
			{
				TArray<float>& A = Shots.Add(FString(P.Key));
				for (const TSharedPtr<FJsonValue>& V : P.Value->AsArray())
				{
					A.Add(float(V->AsNumber()));
				}
			}
		}
	}
	const TArray<float>* S = Gs ? Shots.Find(Gs->MapId) : nullptr;
	if (!S || S->Num() < 6)
	{
		return;
	}
	if (!Lens)
	{
		Lens = GetWorld()->SpawnActor<ACameraActor>();
		Lens->GetCameraComponent()->SetFieldOfView(76.7f);
		Lens->GetCameraComponent()->bConstrainAspectRatio = false;
	}
	if (GetViewTarget() != Lens.Get())
	{
		SetViewTarget(Lens);
	}
	LensT += Dt;
	const TArray<float>& A = *S;
	const float Sway = FMath::Sin(LensT * 0.11f) * 0.7f;
	const FVector At(A[0] + A[4] * Sway, A[1] + A[5] * Sway, 1.72f + FMath::Sin(LensT * 0.19f) * 0.05f);
	const FVector To(A[2] + A[4] * Sway * 0.4f + FMath::Sin(LensT * 0.13f) * 0.3f, A[3] + A[5] * Sway * 0.4f, 1.45f + FMath::Sin(LensT * 0.17f) * 0.06f);
	// it leans a little with the mouse, and draws back as the opening parts
	static FVector2D Lean = FVector2D::ZeroVector;
	FVector2D Goal = FVector2D::ZeroVector;
	int32 Vx = 1, Vy = 1;
	float Mx = 0.f, My = 0.f;
	GetViewportSize(Vx, Vy);
	if (!bShots && Vx > 1 && GetMousePosition(Mx, My)) { Goal = FVector2D(FMath::Clamp(Mx / Vx * 2.f - 1.f, -1.f, 1.f), FMath::Clamp(My / Vy * 2.f - 1.f, -1.f, 1.f)); }
	Lean = FMath::Vector2DInterpTo(Lean, Goal, Dt, 2.2f);
	const FRotator Base = (To - At).Rotation();
	const FVector Side = FRotationMatrix(Base).GetScaledAxis(EAxis::Y);
	Lens->SetActorLocationAndRotation((At + Side * Lean.X * 0.16f - FVector(0.f, 0.f, Lean.Y * 0.05f)) * 100.f, Base + FRotator(-Lean.Y * 0.7f, Lean.X * 1.3f, 0.f));
	const UBSAssets* As = UBSAssets::Get(this);
	const float Settle = 1.f - FMath::Pow(1.f - FMath::Clamp((As ? As->RevealT : 9.f) / 2.4f, 0.f, 1.f), 4.f);
	UCameraComponent* Cam = Lens->GetCameraComponent();
	Cam->SetFieldOfView(FMath::Lerp(58.f, 76.7f, Settle));
	FPostProcessSettings& Pp = Cam->PostProcessSettings;
	Pp.bOverride_DepthOfFieldFocalDistance = Pp.bOverride_DepthOfFieldFstop = Pp.bOverride_DepthOfFieldSensorWidth = true;
	Pp.DepthOfFieldFocalDistance = float(FVector::Dist(At, To)) * 100.f;
	Pp.DepthOfFieldFstop = 2.f;
	Pp.DepthOfFieldSensorWidth = 36.f;
}

/** Bots play a normal match at the screen's own size while every frame is timed. The log gets the summary and every stutter, with what was going on. */
void ABSPlayerController::TickProbe(float Dt)
{
	struct FRow { float Ms, Game, Draw, Rhi, Gpu; };
	static TArray<FRow> Rows;
	static double Last = 0.0;
	UBSAssets* As = UBSAssets::Get(this);
	const double Now = FPlatformTime::Seconds();
	const bool bFirst = ShotT == 0.f;
	ShotT += Dt;
	const FString What = As->TakeSlow();
	// the first half without the low delay mode, the second with it
	static double Late[2]; static int32 LateN[2];
	const int32 Part = ShotT > 42.f ? 1 : 0;
	if (bFirst) { QuickMouse(true); Late[0] = Late[1] = 0.0; LateN[0] = LateN[1] = 0; }
	if (Part == 1 && ShotT - Dt <= 42.f) { QuickMouse(); }
	if (const float D = Delay(); D > 0.f && ShotT > 5.f && FMath::Abs(ShotT - 42.f) > 1.5f) { Late[Part] += D; ++LateN[Part]; }
	if (bFirst)
	{
		Rows.Reset();
		const FIntPoint Size = GEngine->GetGameUserSettings()->GetDesktopResolution();
		ConsoleCommand(FString::Printf(TEXT("r.SetRes %dx%dwf"), Size.X, Size.Y));
		ConsoleCommand(TEXT("t.MaxFPS 0"));
		ConsoleCommand(TEXT("r.VSync 0"));
	}
	const float Ms = float((Now - Last) * 1000.0);
	Last = Now;
	if (ShotT > 5.f)
	{
		const FRow R = { Ms, float(FPlatformTime::ToMilliseconds(GGameThreadTime)), float(FPlatformTime::ToMilliseconds(GRenderThreadTime)), float(FPlatformTime::ToMilliseconds(GRHIThreadTime)), float(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles())) };
		Rows.Add(R);
		if (Ms > 24.f)
		{
			UE_LOG(LogTemp, Display, TEXT("Block Strike: stutter %s at %.1f s: %.0f ms (game %.0f, draw %.0f, rhi %.0f, gpu %.0f)%s"), *As->MapId, ShotT, Ms, R.Game, R.Draw, R.Rhi, R.Gpu, *What);
		}
		else if (!What.IsEmpty())
		{
			UE_LOG(LogTemp, Display, TEXT("Block Strike: fetched late at %.1f s:%s"), ShotT, *What);
		}
	}
	if (ShotT > 80.f && Rows.Num() > 100)
	{
		FVector2D Size(0.f, 0.f);
		GetWorld()->GetGameViewport()->GetViewportSize(Size);
		ConsoleCommand(TEXT("r.ProfileGPU.ShowUI 0"));
		ConsoleCommand(TEXT("ProfileGPU"));
		TArray<float> M;
		FRow All = { 0.f, 0.f, 0.f, 0.f, 0.f };
		int32 Over25 = 0, Over50 = 0;
		for (const FRow& R : Rows)
		{
			M.Add(R.Ms); All.Ms += R.Ms; All.Game += R.Game; All.Draw += R.Draw; All.Rhi += R.Rhi; All.Gpu += R.Gpu;
			Over25 += R.Ms > 25.f; Over50 += R.Ms > 50.f;
		}
		M.Sort();
		const float N = float(M.Num());
		float Worst = 0.f;
		const int32 One = FMath::Max(1, M.Num() / 100);
		for (int32 I = 0; I < One; ++I) { Worst += M[M.Num() - 1 - I]; }
		UE_LOG(LogTemp, Display, TEXT("Block Strike: FRAMES %s %.0fx%.0f avg %.0f fps, slowest 1%% %.0f fps, ms p50 %.1f p95 %.1f p99 %.1f max %.0f, over 25 ms %d, over 50 ms %d of %d; mean game %.1f draw %.1f rhi %.1f gpu %.1f"), *As->MapId, Size.X, Size.Y, 1000.f * N / All.Ms, 1000.f * One / Worst, M[M.Num() / 2], M[M.Num() * 95 / 100], M[M.Num() * 99 / 100], M.Last(), Over25, Over50, M.Num(), All.Game / N, All.Draw / N, All.Rhi / N, All.Gpu / N);
		auto Fps = [&](int32 A, int32 B) { double T = 0.0; for (int32 I = A; I < B; ++I) { T += Rows[I].Ms; } return 1000.0 * (B - A) / FMath::Max(1.0, T); };
		UE_LOG(LogTemp, Display, TEXT("Block Strike: DELAY %s mouse to picture %.1f ms queued, %.1f ms with low delay; %.0f and %.0f fps"), *As->MapId, Late[0] / FMath::Max(1, LateN[0]), Late[1] / FMath::Max(1, LateN[1]), Fps(0, Rows.Num() / 2), Fps(Rows.Num() / 2, Rows.Num()));
		NextOnTour();
	}
}

/** One spot, one switch after another: how many milliseconds of the graphics card each part takes. */
/** The same few moments every time, recorded to Saved/ear.wav: a rifle, the rifle with each hit, and somebody running up from behind. */
void ABSPlayerController::TickEar(float Dt)
{
	UBSAssets* As = UBSAssets::Get(this);
	static int32 Did = 0;
	static FVector At, Back;
	const float Was = ShotT;
	ShotT += Dt;
	if (Was == 0.f)
	{
		Did = 0;
		UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
		for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It) { if (!It->IsPlayerControlled()) { It->SetActorTickEnabled(false); It->SetActorHiddenInGame(true); } }
	}
	if (ABSCharacter* Me = Cast<ABSCharacter>(GetPawn())) { Me->Health = 100.f; }
	constexpr float From = 12.f, Each = 1.6f;
	if (ShotT < From) { return; }
	if (Was < From)
	{
		// the longest clear way there is: he comes from there, and we look the other way
		At = PlayerCameraManager->GetCameraLocation();
		float Best = 0.f;
		for (int32 I = 0; I < 36; ++I)
		{
			const FVector D = FRotator(0.f, I * 10.f, 0.f).Vector();
			FHitResult H;
			const float L = GetWorld()->LineTraceSingleByChannel(H, At, At + D * 3000.f, ECC_Visibility) ? H.Distance : 3000.f;
			if (L > Best) { Best = L; Back = D; }
		}
		SetControlRotation((-Back).Rotation());
		UE_LOG(LogTemp, Display, TEXT("Block Strike: EAR clear for %.0f, crunch %d head %d step %d takes, sliders %.2f %.2f %.2f"), Best, FPackageName::DoesPackageExist(TEXT("/Game/BS/Sounds/body_crunch_0")), FPackageName::DoesPackageExist(TEXT("/Game/BS/Sounds/body_head_4")), FPackageName::DoesPackageExist(TEXT("/Game/BS/Sounds/foot_stone_0")), As->Kinds[0], As->Kinds[1], As->Kinds[3]);
		UAudioMixerBlueprintLibrary::StartRecordingOutput(this, 40.f);
		return;
	}
	SetControlRotation((-Back).Rotation());
	const float T = ShotT - From;
	auto Shot = [&](float Own, const TCHAR* Hit, float V)
	{
		As->Play(this, TEXT("tail_alley_ak"), FVector::ZeroVector, Own * 0.7f, true);
		As->Play(this, TEXT("own_ak"), FVector::ZeroVector, Own, true);
		if (Hit) { As->Play(this, Hit, FVector::ZeroVector, V, true); As->Play(this, TEXT("body_thud"), FVector::ZeroVector, 0.8f, true); }
	};
	// 0-4: rifle alone, a head shot, one that kills, the three alone; then steps at 5, 10, 15, 20 m and 10 m under fire
	const int32 Part = FMath::FloorToInt32(T / Each);
	const int32 Beat = Part < 5 ? Part : 100 + FMath::FloorToInt32(T / 0.36f);
	if (Beat != Did && T > 0.8f)
	{
		Did = Beat;
		if (Part == 1) { Shot(1.f, nullptr, 0.f); }
		else if (Part == 2) { Shot(0.62f, TEXT("body_head"), 1.2f); }
		else if (Part == 3) { Shot(0.62f, TEXT("body_crunch"), 1.5f); }
		else if (Part == 4) { As->Play(this, TEXT("body_crunch"), FVector::ZeroVector, 1.5f, true); }
		else if (Part >= 5 && Part < 15)
		{
			static const float M[] = { 500.f, 1000.f, 1500.f, 2000.f, 1000.f };
			As->Play(this, TEXT("foot_stone"), PlayerCameraManager->GetCameraLocation() + Back * M[(Part - 5) / 2] - FVector(0.f, 0.f, 150.f), 1.1f, false, 2900.f);
			As->HushUntil = GetWorld()->GetTimeSeconds() + 0.8;
			if (Part >= 13) { Shot(1.f, nullptr, 0.f); }
		}
	}
	if (Part >= 16)
	{
		UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(this, EAudioRecordingExportType::WavFile, TEXT("ear"), FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()));
		UE_LOG(LogTemp, Display, TEXT("Block Strike: EAR done"));
		GEar = false;
		NextOnTour();
	}
}

void ABSPlayerController::TickCost(float Dt)
{
	static const TCHAR* L[] = {
		TEXT("base"),
		TEXT("sg.GlobalIlluminationQuality 2;sg.ReflectionQuality 2"), TEXT("sg.GlobalIlluminationQuality 1;sg.ReflectionQuality 1"), TEXT("sg.ShadowQuality 2"), TEXT("sg.ShadowQuality 1"), TEXT("sg.EffectsQuality 2"), TEXT("sg.PostProcessQuality 1"), TEXT("sg.AntiAliasingQuality 2"),
		TEXT("base"),
		TEXT("r.Lumen.HardwareRayTracing 0"), TEXT("r.Lumen.DiffuseIndirect.Allow 0"), TEXT("r.Lumen.Reflections.Allow 0"), TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor 32"), TEXT("r.Lumen.ScreenProbeGather.TracingOctahedronResolution 6"), TEXT("r.Lumen.Reflections.DownsampleFactor 2"), TEXT("r.LumenScene.DirectLighting.UpdateFactor 128;r.LumenScene.Radiosity.UpdateFactor 256"), TEXT("r.LumenScene.Radiosity 0"),
		TEXT("base"),
		TEXT("r.MegaLights.Allow 0"), TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional 2;r.Shadow.Virtual.SMRT.SamplesPerRayDirectional 2"), TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional 1.5"), TEXT("r.Shadow.Virtual.Enable 0"), TEXT("r.ContactShadows 0"),
		TEXT("base"),
		TEXT("r.VolumetricFog 0"), TEXT("r.VolumetricFog.GridPixelSize 16;r.VolumetricFog.GridSizeZ 64"), TEXT("r.SkyLight.RealTimeReflectionCapture 0"), TEXT("r.LightShaftQuality 0"), TEXT("r.BloomQuality 0"), TEXT("r.LocalExposure 0"), TEXT("r.Nanite.MaxPixelsPerEdge 2"),
		TEXT("base"),
		TEXT("r.AntiAliasingMethod 2"), TEXT("r.ScreenPercentage 100"), TEXT("r.ScreenPercentage 67"), TEXT("r.ScreenPercentage 58"), TEXT("r.ScreenPercentage 50"),
		TEXT("base"),
		TEXT("r.Lumen.DiffuseIndirect.Allow 0;r.Lumen.Reflections.Allow 0;r.VolumetricFog 0"), TEXT("r.DynamicGlobalIlluminationMethod 0;r.ReflectionMethod 0"), TEXT("r.DynamicGlobalIlluminationMethod 0;r.ReflectionMethod 0;r.VolumetricFog 0;r.Shadow.Virtual.SMRT.RayCountDirectional 2;r.LightShaftQuality 0;r.ContactShadows 0") };
	constexpr int32 N = UE_ARRAY_COUNT(L);
	static float Gpu[N], Ms[N], Draw[N], Game[N];
	static int32 Cnt[N];
	static TArray<TPair<IConsoleVariable*, FString>> Was;
	static int32 On = -1;
	static double Last = 0.0;
	const double Now = FPlatformTime::Seconds();
	const float Real = float((Now - Last) * 1000.0);
	Last = Now;
	if (ShotT == 0.f)
	{
		On = -1;
		FMemory::Memzero(Gpu); FMemory::Memzero(Ms); FMemory::Memzero(Cnt); FMemory::Memzero(Draw); FMemory::Memzero(Game);
		const FIntPoint Size = GEngine->GetGameUserSettings()->GetDesktopResolution();
		ConsoleCommand(FString::Printf(TEXT("r.SetRes %dx%dwf"), Size.X, Size.Y));
		ConsoleCommand(TEXT("t.MaxFPS 0"));
		ConsoleCommand(TEXT("r.VSync 0"));
		UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
		FString S;
		for (const TCHAR* V : { TEXT("sg.ResolutionQuality"), TEXT("sg.GlobalIlluminationQuality"), TEXT("sg.ReflectionQuality"), TEXT("sg.ShadowQuality"), TEXT("sg.EffectsQuality"), TEXT("sg.PostProcessQuality"), TEXT("sg.AntiAliasingQuality"), TEXT("sg.TextureQuality"), TEXT("sg.ShadingQuality"), TEXT("sg.LandscapeQuality"), TEXT("r.ScreenPercentage") }) { if (const IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(V)) { S += FString::Printf(TEXT(" %s=%s"), V, *C->GetString()); } }
		UE_LOG(LogTemp, Display, TEXT("Block Strike: COST at%s"), *S);
	}
	ShotT += Dt;
	ABSCharacter* Me = Cast<ABSCharacter>(GetPawn());
	if (!Me) { return; }
	constexpr int32 Spots = 4;
	constexpr float Each = 1.5f, From = 16.f;
	if (GPasses)
	{
		// each view for three seconds, and the list of passes in its middle
		const int32 J = ShotT < From ? 0 : FMath::FloorToInt32((ShotT - From) / 3.f), Spot_ = FMath::Min(J, FMath::Min(Spots, Views.Num()) - 1);
		Me->Health = 100.f;
		Me->SetActorLocation(Views[Spot_].GetLocation());
		SetControlRotation(Views[Spot_].Rotator());
		if (J >= FMath::Min(Spots, Views.Num())) { UBSAssets::Get(this)->bCost = false; NextOnTour(); return; }
		if (ShotT > From + J * 3.f + 1.8f && On != J)
		{
			On = J;
			UE_LOG(LogTemp, Display, TEXT("Block Strike: PASSES %s view %d"), *UBSAssets::Get(this)->MapId, J);
			for (const TCHAR* C : { TEXT("r.ProfileGPU.ShowUI 0"), TEXT("r.ProfileGPU.ThresholdPercent 0.7"), TEXT("r.ProfileGPU.ShowLeafEvents 0"), TEXT("r.ProfileGPU.UnicodeOutput 0"), TEXT("ProfileGPU") }) { ConsoleCommand(C); }
		}
		return;
	}
	const int32 I = ShotT < From ? 0 : FMath::FloorToInt32((ShotT - From) / Each), Spot = FMath::Min(I / N, FMath::Min(Spots, Views.Num()) - 1), K = I % N;
	Me->Health = 100.f;
	Me->SetActorLocation(Views[Spot].GetLocation());
	SetControlRotation(Views[Spot].Rotator());
	if (ShotT < From) { return; }
	if (I != On)
	{
		On = I;
		for (const auto& W : Was) { W.Key->Set(*W.Value, ECVF_SetByConsole); }
		Was.Reset();
		if (I >= N * Spots)
		{
			float Base = 0.f;
			for (int32 J = 0; J < N; ++J)
			{
				const float C = float(FMath::Max(1, Cnt[J]));
				if (FString(L[J]) == TEXT("base")) { Base = Gpu[J] / C; }
				UE_LOG(LogTemp, Display, TEXT("Block Strike: COST %s gpu %.2f (%+.2f) frame %.2f game %.2f draw %.2f  %s"), *UBSAssets::Get(this)->MapId, Gpu[J] / C, Gpu[J] / C - Base, Ms[J] / C, Game[J] / C, Draw[J] / C, L[J]);
			}
			UBSAssets::Get(this)->bCost = false;
			NextOnTour();
			return;
		}
		TArray<FString> P;
		FString(L[K]).ParseIntoArray(P, TEXT(";"));
		for (const FString& S : P)
		{
			FString Name, V;
			if (!S.Split(TEXT(" "), &Name, &V)) { continue; }
			IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(*Name);
			if (!C) { if (I < N) { UE_LOG(LogTemp, Display, TEXT("Block Strike: COST no such switch %s"), *Name); } continue; }
			Was.Add(TPair<IConsoleVariable*, FString>(C, C->GetString()));
			C->Set(*V, ECVF_SetByConsole);
		}
	}
	if (ShotT - From - I * Each > 0.6f && Real < 60.f)
	{
		Gpu[K] += float(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
		Ms[K] += Real; Draw[K] += float(FPlatformTime::ToMilliseconds(GRenderThreadTime)); Game[K] += float(FPlatformTime::ToMilliseconds(GGameThreadTime));
		++Cnt[K];
	}
}

/** The pictures on the menu's cards, taken in the studio with the finishes as this engine draws them: Import/UI/<finish>.png, for the next import. */
void ABSPlayerController::TickCards(float Dt)
{
	static int32 K = 0;
	static float Wait = 0.f;
	static TArray<TPair<FString, FString>> L; // file, finish
	static TArray<int32> It;
	ABSShow* S = ABSShow::Get(this);
	if (!S || GetWorld()->GetTimeSeconds() < 12.f || UBSAssets::Get(this)->LateCount()) { return; }
	if (!L.Num())
	{
		for (int32 I = 0; I < BSGuns::HE; ++I)
		{
			const bool bTwin = UBSProfile::WeaponKey(I) != BSGuns::List[I].Key;
			L.Add({ (bTwin ? UBSProfile::WeaponKey(I) + TEXT("_") + (I == BSGuns::G3 ? TEXT("g3") : I == BSGuns::G36 ? TEXT("36") : TEXT("r7")) : FString(TEXT("def_")) + BSGuns::List[I].Key), FString() });
			It.Add(I);
		}
		for (const FString& Id : UBSProfile::Order())
		{
			const FString W = UBSProfile::Find(Id)->Weapon;
			for (int32 I = 0; I < BSGuns::HE; ++I) { if (W == BSGuns::List[I].Key) { L.Add({ Id, Id }); It.Add(I); } }
		}
		for (const FString& Id : UBSProfile::Looks())
		{
			for (int32 I = 0; I < BSGuns::HE; ++I) { if (UBSProfile::Find(Id)->Weapon == BSGuns::List[I].Key) { L.Add({ UBSProfile::PicOf(Id), Id }); It.Add(I); } }
		}
		for (const FBSCase& C : UBSProfile::Cases()) { L.Add({ FString(TEXT("case_")) + C.Id, C.Id }); It.Add(-1); }
		static const TSet<FString> Again = { TEXT("ak_fire"), TEXT("de_blaze"), TEXT("ak_tube"), TEXT("awp_express"), TEXT("ak_digicam"), TEXT("m4_nightops"), TEXT("awp_ink"), TEXT("deagle_aurora"), TEXT("ak_circuit"), TEXT("m4_reactor"), TEXT("stil_phantom"), TEXT("bowie_ink"), TEXT("bf_aurora"), TEXT("flip_circuit"), TEXT("dg_heat"), TEXT("awp_wraith"), TEXT("m4_blackout"), TEXT("dg_dragon"), TEXT("dg_fade"), TEXT("dg_tube"), TEXT("dg_storm"), TEXT("dg_blue"), TEXT("dg_mare") };
		if (GOnly >= 0) { for (int32 I = L.Num() - 1; I >= 0; --I) { if (GOnly == 105 ? !(L[I].Key.Contains(TEXT("___")) || L[I].Key.Contains(TEXT("doppler")) || L[I].Key.Contains(TEXT("marble")) || Again.Contains(L[I].Key)) : GOnly == 104 ? !(L[I].Key.Contains(TEXT("__")) || Again.Contains(L[I].Key)) : It[I] != GOnly) { L.RemoveAt(I); It.RemoveAt(I); } } }
		S->Put(It[0], L[0].Value); S->Sit(); Wait = 0.f;
	}
	S->Look();
#if WITH_EDITOR
	if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { Wait = 0.f; }
#endif
	Wait += float(FApp::GetDeltaTime());
	if (Wait < (K ? 0.55f : 3.f)) { return; }
	if (!S->Photo(FPaths::ProjectDir() / TEXT("Import/UI") / L[K].Key + TEXT(".png"))) { UE_LOG(LogTemp, Error, TEXT("Block Strike: no picture of %s"), *L[K].Key); }
	Wait = 0.f;
	if (++K >= L.Num()) { UE_LOG(LogTemp, Display, TEXT("Block Strike: %d cards"), K); K = 0; L.Reset(); It.Reset(); NextOnTour(); return; }
	if (It[K] >= 0) { S->Put(It[K], L[K].Value); S->Sit(); } else { S->Sit(); S->CrateFor(L[K].Value, true); S->CrateAt(0.98f, 9.f, -1, 9.f); }
}

/** Weapons at work: "item, what, seconds in, how many shots, seen from outside". Time almost stands still for each picture. */
void ABSPlayerController::TickFilm(float Dt)
{
	struct FShot { int32 Item; const TCHAR* Do; float At; int32 N; bool bOut; const TCHAR* Skin; };
	static const FShot L[] = {
		{ BSGuns::G3, TEXT("idle"), 0.5f, 0, false, TEXT("") }, { BSGuns::G36, TEXT("idle"), 0.5f, 0, false, TEXT("") }, { BSGuns::M4, TEXT("idle"), 0.5f, 0, false, TEXT("") }, { BSGuns::AWP, TEXT("idle"), 0.5f, 0, false, TEXT("") }, { BSGuns::R700, TEXT("idle"), 0.5f, 0, false, TEXT("") }, { BSGuns::Deagle, TEXT("idle"), 0.5f, 0, false, TEXT("") }, { BSGuns::AK, TEXT("fire"), 0.003f, 1, false, TEXT("") }, { BSGuns::AK, TEXT("fire"), 0.003f, 9, false, TEXT("") }, { BSGuns::M4, TEXT("fire"), 0.003f, 1, false, TEXT("") }, { BSGuns::M4, TEXT("fire"), 0.012f, 1, false, TEXT("") }, { BSGuns::Deagle, TEXT("fire"), 0.003f, 1, false, TEXT("") }, { BSGuns::R700, TEXT("fire"), 0.003f, 1, false, TEXT("") }, { BSGuns::AK, TEXT("fire"), 0.028f, 1, false, TEXT("") }, { BSGuns::AK, TEXT("fire"), 0.050f, 1, false, TEXT("") }, { BSGuns::AK, TEXT("fire"), 0.090f, 1, false, TEXT("") }, { BSGuns::AK, TEXT("fire"), 0.140f, 1, false, TEXT("") }, { BSGuns::AK, TEXT("fire"), 0.020f, 6, false, TEXT("") }, { BSGuns::M4, TEXT("fire"), 0.060f, 1, false, TEXT("") }, { BSGuns::Deagle, TEXT("fire"), 0.070f, 1, false, TEXT("") }, { BSGuns::G3, TEXT("fire"), 0.060f, 1, false, TEXT("") }, { BSGuns::M4, TEXT("fire"), 0.028f, 10, false, TEXT("") }, { BSGuns::Deagle, TEXT("fire"), 0.028f, 1, false, TEXT("") },
		{ BSGuns::M9, TEXT("draw"), 0.32f, 0, false, TEXT("") }, { BSGuns::M9, TEXT("draw"), 0.42f, 0, false, TEXT("") }, { BSGuns::M9, TEXT("draw"), 0.56f, 0, false, TEXT("") }, { BSGuns::M9, TEXT("draw"), 0.68f, 0, false, TEXT("") },
		{ BSGuns::HE, TEXT("idle"), 0.5f, 0, false, TEXT("") }, { BSGuns::Flash, TEXT("idle"), 0.5f, 0, false, TEXT("") }, { BSGuns::Smoke, TEXT("idle"), 0.5f, 0, false, TEXT("") },
		{ BSGuns::Flash, TEXT("dazed"), 0.5f, 0, true, TEXT("") }, { BSGuns::Flash, TEXT("away"), 0.1f, 0, false, TEXT("") }, { BSGuns::Flash, TEXT("clear"), 1.5f, 0, false, TEXT("") }, { BSGuns::Flash, TEXT("fog"), 3.f, 0, false, TEXT("") }, { BSGuns::Flash, TEXT("inside"), 3.f, 0, false, TEXT("") },
		{ BSGuns::AK, TEXT("plant"), 0.62f, 0, false, TEXT("") }, { BSGuns::AK, TEXT("plant"), 1.40f, 0, false, TEXT("") }, { BSGuns::AK, TEXT("plant"), 1.86f, 0, false, TEXT("") }, { BSGuns::AK, TEXT("plant"), 2.98f, 0, false, TEXT("") }, { BSGuns::AK, TEXT("defuse"), 0.80f, 0, false, TEXT("") }, { BSGuns::AK, TEXT("defuse"), 2.27f, 0, false, TEXT("") }, { BSGuns::AK, TEXT("defuse"), 4.20f, 0, false, TEXT("") }, { BSGuns::AK, TEXT("plant"), 0.75f, 0, true, TEXT("") }, { BSGuns::AK, TEXT("plant"), 1.60f, 0, true, TEXT("") }, { BSGuns::AK, TEXT("defuse"), 2.10f, 0, true, TEXT("") },
		{ BSGuns::AK, TEXT("fire"), 0.012f, 1, false, TEXT("") }, { BSGuns::AK, TEXT("fire"), 0.045f, 1, false, TEXT("") }, { BSGuns::AK, TEXT("fire"), 0.012f, 8, false, TEXT("") }, { BSGuns::AK, TEXT("fire"), 0.35f, 8, false, TEXT("") },
		{ BSGuns::M4, TEXT("fire"), 0.012f, 4, false, TEXT("") }, { BSGuns::Deagle, TEXT("fire"), 0.012f, 1, false, TEXT("") }, { BSGuns::Deagle, TEXT("fire"), 0.06f, 1, false, TEXT("") }, { BSGuns::AWP, TEXT("fire"), 0.012f, 1, false, TEXT("") }, { BSGuns::AWP, TEXT("fire"), 0.7f, 1, false, TEXT("") }, { BSGuns::G3, TEXT("fire"), 0.012f, 2, false, TEXT("") },
		{ BSGuns::AK, TEXT("fire"), 0.012f, 2, true, TEXT("") }, { BSGuns::AWP, TEXT("fire"), 0.012f, 1, true, TEXT("") },
		{ BSGuns::AK, TEXT("inspect"), 1.2f, 0, false, TEXT("") }, { BSGuns::AK, TEXT("inspect"), 2.9f, 0, false, TEXT("") }, { BSGuns::M4, TEXT("inspect"), 1.2f, 0, false, TEXT("") }, { BSGuns::M4, TEXT("inspect"), 2.4f, 0, false, TEXT("m4_reactor") }, { BSGuns::M4, TEXT("idle"), 0.5f, 0, false, TEXT("") }, { BSGuns::M4, TEXT("idle"), 0.5f, 0, true, TEXT("") }, { BSGuns::M4, TEXT("reload"), 0.35f, 0, false, TEXT("") }, { BSGuns::M4, TEXT("reload"), 0.70f, 0, false, TEXT("") }, { BSGuns::M4, TEXT("reload"), 1.60f, 0, false, TEXT("") }, { BSGuns::M4, TEXT("reload"), 2.10f, 0, false, TEXT("") }, { BSGuns::M4, TEXT("reload"), 2.30f, 0, false, TEXT("") }, { BSGuns::M4, TEXT("reload"), 2.60f, 0, false, TEXT("") }, { BSGuns::AK, TEXT("idle"), 0.50f, 0, false, TEXT("") }, { BSGuns::AK, TEXT("reload"), 0.35f, 0, false, TEXT("") }, { BSGuns::AK, TEXT("reload"), 0.60f, 0, false, TEXT("") }, { BSGuns::AK, TEXT("reload"), 1.40f, 0, false, TEXT("") }, { BSGuns::AK, TEXT("reload"), 1.75f, 0, false, TEXT("") }, { BSGuns::AK, TEXT("reload"), 1.93f, 0, false, TEXT("") }, { BSGuns::AK, TEXT("reload"), 2.10f, 0, false, TEXT("") }, { BSGuns::AK, TEXT("draw"), 0.40f, 0, false, TEXT("") }, { BSGuns::AK, TEXT("draw"), 0.53f, 0, false, TEXT("") }, { BSGuns::AK, TEXT("draw"), 0.75f, 0, false, TEXT("") }, { BSGuns::M4, TEXT("draw"), 0.3f, 0, false, TEXT("") }, { BSGuns::AWP, TEXT("inspect"), 1.2f, 0, false, TEXT("awp_dragon") }, { BSGuns::Deagle, TEXT("inspect"), 1.2f, 0, false, TEXT("") }, { BSGuns::Deagle, TEXT("inspect"), 2.1f, 0, false, TEXT("") },
		{ BSGuns::M9, TEXT("idle"), 0.50f, 0, false, TEXT("") }, { BSGuns::M9, TEXT("draw"), 0.25f, 0, false, TEXT("") }, { BSGuns::M9, TEXT("slash"), 0.24f, 0, false, TEXT("") }, { BSGuns::M9, TEXT("stab"), 0.33f, 0, false, TEXT("") }, { BSGuns::M9, TEXT("inspect"), 1.00f, 0, false, TEXT("") }, { BSGuns::M9, TEXT("inspect"), 2.60f, 0, false, TEXT("") },
		{ BSGuns::Butterfly, TEXT("idle"), 0.50f, 0, false, TEXT("") }, { BSGuns::Butterfly, TEXT("draw"), 0.42f, 0, false, TEXT("") }, { BSGuns::Butterfly, TEXT("slash"), 0.24f, 0, false, TEXT("") }, { BSGuns::Butterfly, TEXT("stab"), 0.33f, 0, false, TEXT("") }, { BSGuns::Butterfly, TEXT("inspect"), 1.56f, 0, false, TEXT("") }, { BSGuns::Butterfly, TEXT("inspect"), 2.20f, 0, false, TEXT("") },
		{ BSGuns::Flip, TEXT("idle"), 0.50f, 0, false, TEXT("") }, { BSGuns::Flip, TEXT("draw"), 0.25f, 0, false, TEXT("") }, { BSGuns::Flip, TEXT("slash"), 0.24f, 0, false, TEXT("") }, { BSGuns::Flip, TEXT("stab"), 0.33f, 0, false, TEXT("") }, { BSGuns::Flip, TEXT("inspect"), 1.00f, 0, false, TEXT("") }, { BSGuns::Flip, TEXT("inspect"), 3.30f, 0, false, TEXT("") },
		{ BSGuns::Stiletto, TEXT("idle"), 0.50f, 0, false, TEXT("") }, { BSGuns::Stiletto, TEXT("draw"), 0.25f, 0, false, TEXT("") }, { BSGuns::Stiletto, TEXT("slash"), 0.24f, 0, false, TEXT("") }, { BSGuns::Stiletto, TEXT("stab"), 0.33f, 0, false, TEXT("") }, { BSGuns::Stiletto, TEXT("inspect"), 1.00f, 0, false, TEXT("") }, { BSGuns::Stiletto, TEXT("inspect"), 2.20f, 0, false, TEXT("") },
		{ BSGuns::Kestrel, TEXT("idle"), 0.50f, 0, false, TEXT("") }, { BSGuns::Kestrel, TEXT("draw"), 0.10f, 0, false, TEXT("") }, { BSGuns::Kestrel, TEXT("draw"), 0.27f, 0, false, TEXT("") }, { BSGuns::Kestrel, TEXT("draw"), 0.40f, 0, false, TEXT("") }, { BSGuns::Kestrel, TEXT("draw"), 0.52f, 0, false, TEXT("") }, { BSGuns::Kestrel, TEXT("draw"), 0.63f, 0, false, TEXT("") }, { BSGuns::Kestrel, TEXT("draw"), 0.85f, 0, false, TEXT("") }, { BSGuns::Kestrel, TEXT("slash"), 0.17f, 0, false, TEXT("") }, { BSGuns::Kestrel, TEXT("slash"), 0.24f, 0, false, TEXT("") }, { BSGuns::Kestrel, TEXT("stab"), 0.21f, 0, false, TEXT("") }, { BSGuns::Kestrel, TEXT("stab"), 0.33f, 0, false, TEXT("") }, { BSGuns::Kestrel, TEXT("inspect"), 1.00f, 0, false, TEXT("") }, { BSGuns::Kestrel, TEXT("inspect"), 1.95f, 0, false, TEXT("") }, { BSGuns::Kestrel, TEXT("inspect"), 2.90f, 0, false, TEXT("") }, { BSGuns::Kestrel, TEXT("inspect"), 3.60f, 0, false, TEXT("") },
		{ BSGuns::Kestrel, TEXT("inspect"), 1.00f, 0, false, TEXT("lu_ke_eyes") }, { BSGuns::Kestrel, TEXT("idle"), 1.00f, 0, false, TEXT("lu_ke_clock") }, { BSGuns::Kestrel, TEXT("inspect"), 1.00f, 0, false, TEXT("lu_ke_ferro") }, { BSGuns::Kestrel, TEXT("idle"), 1.00f, 0, false, TEXT("lu_ke_lamp") }, { BSGuns::Kestrel, TEXT("inspect"), 1.00f, 0, false, TEXT("lu_ke_mirror") },
		{ BSGuns::Bowie, TEXT("idle"), 0.50f, 0, false, TEXT("") }, { BSGuns::Bowie, TEXT("draw"), 0.25f, 0, false, TEXT("") }, { BSGuns::Bowie, TEXT("slash"), 0.24f, 0, false, TEXT("") }, { BSGuns::Bowie, TEXT("stab"), 0.33f, 0, false, TEXT("") }, { BSGuns::Bowie, TEXT("inspect"), 1.00f, 0, false, TEXT("") }, { BSGuns::Bowie, TEXT("inspect"), 3.50f, 0, false, TEXT("") },
		{ BSGuns::M9, TEXT("idle"), 0.8f, 0, false, TEXT("gl_digital") }, { BSGuns::M9, TEXT("inspect"), 0.8f, 0, false, TEXT("gl_tiger") }, { BSGuns::M9, TEXT("idle"), 0.8f, 0, false, TEXT("gl_splinter") }, { BSGuns::M9, TEXT("inspect"), 0.8f, 0, false, TEXT("gl_flecktarn") }, { BSGuns::M9, TEXT("idle"), 0.8f, 0, false, TEXT("gl_hazard") }, { BSGuns::M9, TEXT("inspect"), 0.8f, 0, false, TEXT("gl_web") }, { BSGuns::M9, TEXT("idle"), 0.8f, 0, false, TEXT("gl_viper") }, { BSGuns::M9, TEXT("inspect"), 0.8f, 0, false, TEXT("gl_kintsugi") }, { BSGuns::M9, TEXT("idle"), 0.8f, 0, false, TEXT("gl_cham") }, { BSGuns::M9, TEXT("inspect"), 0.8f, 0, false, TEXT("gl_lava") }, { BSGuns::M9, TEXT("idle"), 0.8f, 0, false, TEXT("gl_gas") }, { BSGuns::M9, TEXT("inspect"), 0.8f, 0, false, TEXT("gl_royal") }, { BSGuns::M9, TEXT("idle"), 0.8f, 0, false, TEXT("gl_awake") }, { BSGuns::M9, TEXT("inspect"), 0.8f, 0, false, TEXT("gl_plasma") },
		{ BSGuns::Karambit, TEXT("idle"), 0.5f, 0, false, TEXT("kar_fade") }, { BSGuns::Karambit, TEXT("draw"), 0.4f, 0, false, TEXT("kar_fade") }, { BSGuns::Karambit, TEXT("slash"), 0.17f, 0, false, TEXT("kar_fade") }, { BSGuns::Karambit, TEXT("stab"), 0.2f, 0, false, TEXT("kar_fade") }, { BSGuns::Karambit, TEXT("inspect"), 0.95f, 0, false, TEXT("kar_fade") }, { BSGuns::Karambit, TEXT("inspect"), 2.4f, 0, false, TEXT("kar_fade") }, { BSGuns::Karambit, TEXT("inspect"), 3.5f, 0, false, TEXT("kar_fade") } };
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	ABSCharacter* Me = Cast<ABSCharacter>(GetPawn());
	if (!Gs || Gs->Phase == EBSPhase::Freeze || !Me || Me->bDead) { return; }
	if (!Views.Num()) { TickShots(-1.f); }
	static int32 K, Stage, Shot0;
	static float Wall, T0;
	if (ShotT < 0.f || Dt <= 0.f) { ShotT = 0.f; K = Stage = 0; Wall = 0.f; for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It) { if (*It != Me) { It->SetActorTickEnabled(false); It->SetActorLocation(FVector(0.f, 0.f, -3000.f)); } } }
	Wall += float(FApp::GetDeltaTime());
	const float Now = GetWorld()->GetTimeSeconds();
	if (GOnly >= 0 && Stage == 0 && (K > 0 || Wall >= 14.f)) { auto Off = [](const FShot& Q) { const bool bGl = FString(Q.Skin).StartsWith(TEXT("gl_")); return GOnly == 103 ? !(Q.Item < BSGuns::Karambit && (FString(Q.Do) == TEXT("fire") || FString(Q.Do) == TEXT("idle") || FString(Q.Do) == TEXT("reload"))) && !(Q.Item == BSGuns::M9 && !bGl && FString(Q.Do) == TEXT("draw")) : GOnly == 102 ? Q.Item < BSGuns::HE || FString(Q.Do) != TEXT("idle") : GOnly == 101 ? !bGl : bGl || (GOnly == 100 ? Q.Item < BSGuns::Karambit || Q.Item > BSGuns::Kestrel : Q.Item != GOnly); };
		while (K < UE_ARRAY_COUNT(L) && Off(L[K])) { ++K; } }
	if (K >= UE_ARRAY_COUNT(L)) { K = Stage = 0; Wall = 0.f; UGameplayStatics::SetGlobalTimeDilation(this, 1.f); NextOnTour(); return; }
	const FShot& S = L[K];
	Me->Health = 100.f;
	Me->SetActorLocation(Views[0].GetLocation());
	SetControlRotation(Views[0].Rotator());
	const FString Do = S.Do;
	if (Stage == 0)
	{
		if (K == 0 && Wall < 14.f) { return; }
		UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
		if (ABSPlayerState* Ps = GetPlayerState<ABSPlayerState>()) { const FBSSkin* Sk = UBSProfile::Find(S.Skin); Ps->Worn.Reset(); if (Sk) { Ps->Worn.Add(Sk->Weapon + TEXT("=") + Sk->Id); } for (const TCHAR* W : { TEXT("ak"), TEXT("m4"), TEXT("awp"), TEXT("deagle") }) { Ps->Worn.Add(FString::Printf(TEXT("s:%s=st_young,st_ace,st_scarline,st_skull"), W)); } }
		if (S.bOut)
		{
			if (!Lens) { Lens = GetWorld()->SpawnActor<ACameraActor>(); Lens->GetCameraComponent()->bConstrainAspectRatio = false; }
			Lens->GetCameraComponent()->SetFieldOfView(60.f);
			const FRotator Turn(0.f, Views[0].Rotator().Yaw + 62.f, 0.f);
			const FVector Eye = Me->GetActorLocation() + Views[0].Rotator().Vector() * 60.f + Turn.Vector() * 230.f + FVector(0.f, 0.f, 45.f);
			Lens->SetActorLocationAndRotation(Eye, (Me->GetActorLocation() + Views[0].Rotator().Vector() * 60.f + FVector(0.f, 0.f, 35.f) - Eye).Rotation());
			SetViewTarget(Lens);
		}
		else if (GetViewTarget() != Me) { SetViewTarget(Me); }
		Me->Mags[S.Item] = 30;
		if (Do == TEXT("draw")) { Me->Equip(S.Item == BSGuns::AK ? BSGuns::M4 : BSGuns::AK); } else { Me->Equip(S.Item); }
		Me->Repaint();
		Me->UseSince = 0.f; Me->bPosed = Do == TEXT("plant") || Do == TEXT("defuse");
		if (Me->bPosed) { Me->SetTeam(Do == TEXT("plant") ? 0 : 1); }
		Stage = 1; Wall = 0.f;
	}
	else if (Stage == 1 && Wall > 2.2f)
	{
		Stage = 2;
		T0 = Now;
		Shot0 = Me->ShotCount;
		UGameplayStatics::SetGlobalTimeDilation(this, Do == TEXT("fire") ? 0.3f : 0.5f);
		if (Me->bPosed) { Me->UseSince = Gs->Clock(); }
		const FVector Ahead = Me->GetActorLocation() + Views[0].Rotator().Vector().GetSafeNormal2D() * (Do == TEXT("inside") ? 0.f : 350.f);
		if (Do == TEXT("fog") || Do == TEXT("inside")) { for (TActorIterator<ABSSmoke> It(GetWorld()); It; ++It) { It->Destroy(); } GetWorld()->SpawnActor<ABSSmoke>(ABSSmoke::StaticClass(), FTransform(Ahead)); }
		if (Do == TEXT("clear"))
		{
			// somebody to look for in the smoke
			for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
			{
				if (*It == Me || It->bDead) { continue; }
				if (AController* Ct = It->GetController()) { Ct->SetActorTickEnabled(false); }
				It->GetCharacterMovement()->DisableMovement();
				It->SetActorLocation(Me->GetActorLocation() + Views[0].Rotator().Vector().GetSafeNormal2D() * 650.f);
				It->SetActorTickEnabled(true);
				break;
			}
		}
		if (Do == TEXT("dazed")) { Me->Blind(4.6f, 1.f); }
		if (Do == TEXT("away")) { Me->BlindLeft = 0.f; Me->Blind(1.3f, 0.6f); }
		if (Do == TEXT("inspect")) { Me->Inspect(); }
		else if (Do == TEXT("reload")) { Me->Mags[S.Item] = 5; Me->StartReload(); }
		else if (Do == TEXT("draw")) { Me->Equip(S.Item); }
		else if (Do == TEXT("stab")) { Me->Aim(); }
	}
	else if (Stage == 2)
	{
		if (Do == TEXT("fire"))
		{
			const bool bAll = uint8(Me->ShotCount - Shot0) >= S.N;
			if (!bAll) { Me->WantFire(false); Me->WantFire(true); T0 = Now; } else { Me->WantFire(false); }
		}
		else if (Do == TEXT("slash")) { Me->WantFire(Now == T0 || Now - T0 < 0.05f); }
		if (Now - T0 >= S.At)
		{
			Me->WantFire(false);
			Stage = 3; Wall = 0.f;
			UGameplayStatics::SetGlobalTimeDilation(this, 0.0002f);
		}
	}
	else if (Stage == 3 && Wall > 0.35f)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Shots") / FString::Printf(TEXT("f_%02d_%s_%s%s.png"), K, BSGuns::List[S.Item].Key, S.Do, S.bOut ? TEXT("_out") : *(FString(S.Skin).StartsWith(TEXT("gl_")) ? FString(TEXT("_")) + S.Skin : FString())), true, false);
		Stage = 4; Wall = 0.f;
	}
	else if (Stage == 4 && Wall > 0.25f)
	{
		Stage = 0; ++K;
	}
}

/** Every move of a soldier, one after another high above the map, and then a few falls on the ground. */
void ABSPlayerController::TickMotion(float Dt)
{
struct FCase { const TCHAR* Name; int32 Item; float Way, Speed, Pitch; bool bCrouch, bReload; int32 Work; };
	static const FCase Cases[] = { { TEXT("idle_ak"), 0, 0.0f, 0.0f, 0.0f, false, false, 0 },
		{ TEXT("idle_g3"), 1, 0.0f, 0.0f, 0.0f, false, false, 0 },
		{ TEXT("idle_m4"), 2, 0.0f, 0.0f, 25.0f, false, false, 0 },
		{ TEXT("idle_g36"), 3, 0.0f, 0.0f, -25.0f, false, false, 0 },
		{ TEXT("idle_awp"), 4, 0.0f, 0.0f, 0.0f, false, false, 0 },
		{ TEXT("idle_r700"), 5, 0.0f, 0.0f, 0.0f, false, false, 0 },
		{ TEXT("idle_deagle"), 6, 0.0f, 0.0f, 0.0f, false, false, 0 },
		{ TEXT("idle_knife"), 7, 0.0f, 0.0f, 0.0f, false, false, 0 },
		{ TEXT("run_f"), 0, 0.0f, 600.0f, 0.0f, false, false, 0 },
		{ TEXT("run_fr"), 0, 45.0f, 600.0f, 0.0f, false, false, 0 },
		{ TEXT("run_r"), 0, 90.0f, 600.0f, 0.0f, false, false, 0 },
		{ TEXT("run_br"), 0, 135.0f, 600.0f, 0.0f, false, false, 0 },
		{ TEXT("run_b"), 0, 180.0f, 600.0f, 0.0f, false, false, 0 },
		{ TEXT("run_bl"), 0, -135.0f, 600.0f, 0.0f, false, false, 0 },
		{ TEXT("run_l"), 0, -90.0f, 600.0f, 0.0f, false, false, 0 },
		{ TEXT("run_fl"), 0, -45.0f, 600.0f, 0.0f, false, false, 0 },
		{ TEXT("walk_f"), 2, 0.0f, 300.0f, 0.0f, false, false, 0 },
		{ TEXT("walk_l"), 2, -90.0f, 300.0f, 0.0f, false, false, 0 },
		{ TEXT("walk_br"), 2, 135.0f, 300.0f, 0.0f, false, false, 0 },
		{ TEXT("crouch"), 0, 0.0f, 0.0f, 0.0f, true, false, 0 },
		{ TEXT("crouch_f"), 0, 0.0f, 200.0f, 0.0f, true, false, 0 },
		{ TEXT("crouch_l"), 0, -90.0f, 200.0f, 0.0f, true, false, 0 },
		{ TEXT("reload_ak"), 0, 0.0f, 0.0f, 0.0f, false, true, 0 },
		{ TEXT("reload_run"), 2, 0.0f, 600.0f, 0.0f, false, true, 0 },
		{ TEXT("run_knife"), 7, 0.0f, 700.0f, 0.0f, false, false, 0 },
		{ TEXT("run_deagle"), 6, 30.0f, 640.0f, 0.0f, false, false, 0 },
		{ TEXT("walk_knife"), 7, 0.0f, 280.0f, 0.0f, false, false, 0 },
		{ TEXT("plant"), 0, 0.0f, 0.0f, 0.0f, false, false, 1 },
		{ TEXT("defuse"), 2, 0.0f, 0.0f, 0.0f, false, false, 2 } };
	static const struct { const TCHAR* Bone; float Way; uint8 Force; float Run; } Falls[] = { { TEXT("Head"), 180.f, 100, 0.f }, { TEXT("Spine1"), 180.f, 40, 0.f }, { TEXT("LeftArm"), 180.f, 60, 0.f }, { TEXT("RightArm"), 180.f, 60, 0.f }, { TEXT("Spine1"), 0.f, 60, 0.f }, { TEXT("Spine2"), 90.f, 100, 0.f }, { TEXT("Spine2"), -90.f, 100, 0.f }, { TEXT("LeftLeg"), 180.f, 60, 0.f }, { TEXT("Hips"), 0.f, 200, 0.f }, { TEXT("Spine2"), 90.f, 60, 560.f }, { TEXT("Head"), 180.f, 100, 560.f } };
	UBSAssets* As = UBSAssets::Get(this);
	ABSCharacter* Me = Cast<ABSCharacter>(GetPawn());
	if (!Me || ShotT < -1.f)
	{
		return;
	}
	ShotT += Dt;
	const float T = ShotT - 12.f;
	Me->Health = 100.f;
	if (T < 0.f)
	{
		return;
	}
	if (!Views.Num())
	{
		TickShots(-1.f);
	}
	if (!Lens)
	{
		Lens = GetWorld()->SpawnActor<ACameraActor>();
		Lens->GetCameraComponent()->SetFieldOfView(46.f);
		Lens->GetCameraComponent()->bConstrainAspectRatio = false;
	}
	if (GetViewTarget() != Lens.Get())
	{
		SetViewTarget(Lens);
	}
	const int32 K = FMath::FloorToInt32(T / 1.5f), Num = UE_ARRAY_COUNT(Cases);
	const float In = T - K * 1.5f;
	auto Snap = [](const FString& N) { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Shots") / (N + TEXT(".png")), false, false); };
	static TWeakObjectPtr<ABSPuppet> Man;
	static FVector At;
	static TWeakObjectPtr<ABSCharacter> Fallen;
	if (K < Num)
	{
		const FCase& C = Cases[K];
		if (!Man.IsValid())
		{
			Man = GetWorld()->SpawnActor<ABSPuppet>();
			At = Me->GetActorLocation() + FVector(0.f, 0.f, 6000.f);
			ShotN = -1;
		}
		const float Yaw = 40.f;
		const FVector V = FRotator(0.f, Yaw + C.Way, 0.f).Vector() * C.Speed;
		At += V * Dt;
		FBSMan X;
		X.P = At; X.Look = FRotator(C.Pitch, Yaw, 0.f); X.Held = uint8(C.Item); X.Team = K % 2; X.bCrouch = C.bCrouch; X.bReload = C.bReload && In > 0.1f; X.bBusy = C.Work > 0;
		if (C.Work) { X.Team = C.Work - 1; }
		Man->Set(X, V, Dt, false);
		const FVector Eye = At + FRotator(0.f, Yaw + 52.f, 0.f).Vector() * 330.f + FVector(0.f, 0.f, 130.f);
		Lens->SetActorLocationAndRotation(Eye, (At + FVector(0.f, 0.f, 92.f) - Eye).Rotation());
		const int32 Want = K * 2 + (In > 1.32f ? 2 : In > 1.f ? 1 : 0);
		if (Want > ShotN && Want % 2 + (In > 1.32f ? 1 : 0) > 0 && In > 1.f)
		{
			ShotN = Want;
			Snap(FString::Printf(TEXT("m_%s_%d"), C.Name, In > 1.32f ? 1 : 0));
		}
		return;
	}
	const float T2 = T - Num * 1.5f;
	const int32 F = FMath::FloorToInt32(T2 / 4.f);
	const float In2 = T2 - F * 4.f;
	if (F >= int32(UE_ARRAY_COUNT(Falls)))
	{
		NextOnTour();
		return;
	}
	const FVector Spot = Views[0].GetLocation() + Views[0].Rotator().Vector() * 420.f;
	Me->SetActorLocation(Spot + FVector(0.f, 0.f, 4000.f));
	if (Doing != F)
	{
		Doing = F;
		ShotN = 0;
		Fallen = nullptr;
		if (Man.IsValid())
		{
			Man->Destroy();
		}
		for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
		{
			if (It->bDead) { It->SetActorHiddenInGame(true); It->GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
		}
		for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
		{
			if (*It != Me && !It->bDead)
			{
				Fallen = *It;
				if (AController* Mind = It->GetController())
				{
					Mind->UnPossess();
				}
				It->SetActorLocationAndRotation(Spot, FRotator(0.f, 40.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
				break;
			}
		}
	}
	if (!Fallen.IsValid())
	{
		// everyone is down: wait for the next round
		Doing = -1;
		ShotT -= Dt;
		return;
	}
	const FVector Eye = Spot + FRotator(0.f, 40.f + 65.f, 0.f).Vector() * 540.f + FVector(0.f, 0.f, 60.f);
	Lens->SetActorLocationAndRotation(Eye, (Spot - FVector(0.f, 0.f, 20.f) - Eye).Rotation());
	static const float When[] = { 1.12f, 1.28f, 1.5f, 1.8f, 3.6f };
	if (Fallen.IsValid() && !Fallen->bDead && In2 > 1.f)
	{
		if (Falls[F].Run > 0.f) { Fallen->GetCharacterMovement()->Velocity = FRotator(0.f, 40.f, 0.f).Vector() * Falls[F].Run; }
		Fallen->Drop(FRotator(0.f, 40.f + Falls[F].Way, 0.f).Vector(), Falls[F].Bone, Falls[F].Force);
	}
	if (ShotN < 5 && In2 > When[ShotN])
	{
		Snap(FString::Printf(TEXT("m_fall%d_%d"), F, ShotN));
		++ShotN;
	}
}

/** Clicks of different lengths with every gun, twelve of each: how many shots come out. */
void ABSPlayerController::TickTaps()
{
	static const float Long[] = { 0.f, 0.03f, 0.06f, 0.08f, 0.1f, 0.12f, 0.2f, 0.5f, 1.f };
	static const int32 Guns[] = { BSGuns::AK, BSGuns::M4, BSGuns::G3, BSGuns::G36, BSGuns::Deagle };
	static int32 Row = 0, N = 0, Fired = 0, Shots0 = 0;
	static float At = 0.f;
	ABSCharacter* Me = Cast<ABSCharacter>(GetPawn());
	const float Now = GetWorld()->GetTimeSeconds();
	if (!Me || Me->bDead || Now < 5.f) { return; }
	const int32 Gun = Row / UE_ARRAY_COUNT(Long);
	if (Gun >= UE_ARRAY_COUNT(Guns)) { GTaps = false; NextOnTour(); return; }
	const float L = Long[Row % UE_ARRAY_COUNT(Long)];
	Me->Mags[Guns[Gun]] = Me->Def().Mag;
	if (Me->Held != Guns[Gun]) { Me->Equip(Guns[Gun]); At = Now + 1.2f; return; }
	if (Now < At) { return; }
	const float In = Now - At;
	if (In <= 0.02f && !Me->ShotCountSet) { Shots0 = Me->ShotCount; Me->ShotCountSet = true; Me->WantFire(true); return; }
	Me->WantFire(In < L);
	if (In > L + 0.3f)
	{
		Fired += uint8(Me->ShotCount - Shots0);
		Me->ShotCountSet = false;
		At = Now + 0.02f + 0.013f * N;
		if (++N >= 12)
		{
			UE_LOG(LogTemp, Display, TEXT("Block Strike: clicks %s %.0f ms: %.2f shots"), BSGuns::List[Guns[Gun]].Key, L * 1000.f, Fired / 12.f);
			N = Fired = 0;
			++Row;
		}
	}
}

/** Bots play each other at three times the speed; we look over their shoulders and take a picture now and then. */
void ABSPlayerController::TickSoak(float Dt)
{
	UBSAssets* As = UBSAssets::Get(this);
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	if (!Gs || !As || ShotT < -1.f)
	{
		return;
	}
	if (As->bProbe)
	{
		TickProbe(Dt);
	}
	else
	{
		const float Fast = As->bDuel ? 10.f : 3.f;
		UGameplayStatics::SetGlobalTimeDilation(this, Fast);
		ShotT += Dt / Fast;
	}
	if (GEngine && GEngine->GameViewport) { GEngine->GameViewport->bDisableWorldRendering = As->bDuel && ShotT > 1.f && ShotT < (As->DuelOf < 0 ? 59.f : 200.f); }
	if (As->bDuel)
	{
		if (As->DuelOf < 0 && ShotT > 60.f)
		{
			if (const ABSGameMode* Gm = GetWorld()->GetAuthGameMode<ABSGameMode>())
			{
				FString Why;
				for (const auto& Q : Gm->CampWhy) { Why += FString::Printf(TEXT(", %s %d"), *Q.Key, Q.Value); }
				UE_LOG(LogTemp, Display, TEXT("Scarline: MISSION %d %s %s: people %d, squad %d%s"), Gm->CampN, Gm->Camp ? Gm->Camp->Name() : TEXT("-"), Gm->Camp ? Gm->Camp->Map : TEXT("-"), Gm->CampR[0], Gm->CampR[1], *Why);
			}
			ShotT = 300.f;
		}
		if (ShotT > 201.f)
		{
			if (const ABSGameMode* Gm = GetWorld()->GetAuthGameMode<ABSGameMode>()) { UE_LOG(LogTemp, Display, TEXT("Block Strike: DUEL %s of %d: kills %d to %d, rounds %d to %d, helps %d cover %d dodged %d answered %d, frame %.1f ms"), *As->MapId, As->DuelOf, Gm->Duel[0], Gm->Duel[1], Gm->DuelR[0], Gm->DuelR[1], Gm->Helps, Gm->Covers, Gm->Dodges, Gm->Answers, Dt * 100.f); }
			As->bDuel = false;
			UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
			NextOnTour();
		}
		return;
	}
	const ABSKillCam* Cam = ABSKillCam::Get(this);
	if (!(Cam && Cam->IsOn()))
	{
		const ABSCharacter* Now = Cast<ABSCharacter>(GetViewTarget());
		if (!Now || Now->bDead)
		{
			for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
			{
				if (!It->bDead)
				{
					SetViewTarget(*It);
					break;
				}
			}
		}
	}
	if (As->bProbe)
	{
		return;
	}
	if (GLast)
	{
		ABSGameState* G = GetWorld()->GetGameState<ABSGameState>();
		if (G->Phase == EBSPhase::Live && G->ScoreT + G->ScoreCT < 14) { G->ScoreT = G->ScoreCT = 7; }
		if (G->Phase == EBSPhase::Done) { UGameplayStatics::SetGlobalTimeDilation(this, 1.f); }
		static int32 Took = 0;
		static float Since = 0.f;
		auto Snap = [&Took_ = Took](const TCHAR* N) { ++Took_; FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Shots") / N, true, false); };
		const bool bBest = Cam && Cam->IsOn() && Cam->bBest;
		if (Took == 0 && bBest && Cam->Part() > 0.3f) { Snap(TEXT("best_0.png")); }
		else if (Took == 1 && bBest && Cam->Part() > 0.85f) { Snap(TEXT("best_1.png")); }
		else if (Took && !bBest && G->Phase == EBSPhase::Done && (Since += Dt) > 2.5f && Took < 3) { Took = 2; Snap(TEXT("best_end.png")); }
		else if (Took == 3 && G->Phase == EBSPhase::Done)
		{
			// and what is asked after it
			ABSPlayerController* Pc = nullptr;
			for (TActorIterator<ABSPlayerController> It(GetWorld()); It && !Pc; ++It) { Pc = *It; }
			if (Pc && (Since += Dt) > 3.2f) { Pc->MyStars = 4; }
			if (Since > 4.f) { Snap(TEXT("best_rate.png")); }
		}
	}
	{
		// a strip of the replay
		static int32 Strip = 0;
		static int32 Next = 0;
		if (Cam && Cam->IsOn() && !Cam->bBest && Cam->bLast && Cam->Part() > 0.7f && Strip < 40)
		{
			// taking pictures takes time that the round doesn't have
			if (ABSGameState* G = GetWorld()->GetGameState<ABSGameState>()) { G->EndsAt = FMath::Max(G->EndsAt, G->Clock() + 3.f); }
			if (++Next % 3) { return; }
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Shots") / FString::Printf(TEXT("kc_%02d.png"), Strip++), true, false);
			return;
		}
	}
	const int32 K = FMath::FloorToInt32(ShotT / 9.f);
	if (K > ShotN || (Cam && Cam->IsOn() && Doing == -1 && ShotT > 20.f))
	{
		const bool bCam = Cam && Cam->IsOn();
		Doing = bCam ? 1 : Doing;
		ShotN = K;
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Shots") / (bCam ? FString(Cam->bBest ? TEXT("soak_best.png") : TEXT("soak_killcam.png")) : FString::Printf(TEXT("soak_%s_%d.png"), *As->MapId, K)), true, false);
	}
	if (ShotT > 100.f)
	{
		UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
		NextOnTour();
	}
}

/** How well a man stands out: the same spot with one side, the other side and nobody, at ten places and three distances. The cut-outs go on one sheet per map, and are measured outside the game. */
void ABSPlayerController::TickSee(float Dt)
{
	constexpr int32 Num = 12, CW = 150, CH = 230;
	struct FSpot { FVector Eye, At; };
	static TArray<FSpot> Spots;
	static TArray<FColor> Sheet;
	static TWeakObjectPtr<ABSCharacter> Man[2];
	UBSAssets* As = UBSAssets::Get(this);
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	const TSharedPtr<FBSMap> M = Gs ? Gs->Map() : nullptr;
	if (!M.IsValid() || !GetPawn()) { return; }
	const float Before = ShotT;
	ShotT += Dt;
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
	{
		// nobody thinks, shoots or dies while the pictures are taken
		It->Health = 100.f;
		if (ShotT > 2.5f) { It->CustomTimeDilation = 0.001f; if (AController* C = It->GetController(); C && C != this) { C->CustomTimeDilation = 0.001f; C->SetActorTickEnabled(false); } }
	}
	if (AHUD* H = GetHUD()) { H->bShowHUD = false; }
	if (Before < 8.f && ShotT >= 8.f)
	{
		Spots.Reset(); Sheet.Init(FColor::Black, Num * CW * 3 * CH); Man[0] = Man[1] = nullptr;
		for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
		{
			const int32 S = It->IsCT() ? 0 : 1;
			if (*It != GetPawn() && !It->bDead && !Man[S].IsValid()) { Man[S] = *It; }
			else { It->SetActorHiddenInGame(true); It->SetActorEnableCollision(false); }
		}
		FRandomStream R(77);
		TArray<int32> Free;
		for (int32 K = 0; K < M->Open.Num(); ++K) { if (M->Open[K]) { Free.Add(K); } }
		const float Far[3] = { 1000.f, 1800.f, 2700.f };
		for (int32 Try = 0; Try < 60000 && Spots.Num() < Num && Free.Num(); ++Try)
		{
			const FVector A = M->Mid(Free[R.RandHelper(Free.Num())], 95.f), B = M->Mid(Free[R.RandHelper(Free.Num())], 95.f);
			const float Want = Far[Spots.Num() % 3] * (Try > 30000 ? 0.7f : 1.f), L = FVector::Dist2D(A, B);
			if (FMath::Abs(L - Want) > Want * 0.12f) { continue; }
			bool bNear = false;
			for (const FSpot& O : Spots) { bNear |= FVector::Dist2D(O.At, B) < 500.f; }
			FHitResult H;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(BSView), true);
			for (TWeakObjectPtr<ABSCharacter>& W : Man) { Q.AddIgnoredActor(W.Get()); }
			const FVector Eye = A + FVector(0.f, 0.f, 70.f);
			if (bNear || GetWorld()->LineTraceSingleByChannel(H, Eye, B + FVector(0.f, 0.f, 60.f), ECC_Visibility, Q) || GetWorld()->LineTraceSingleByChannel(H, Eye, B - FVector(0.f, 0.f, 70.f), ECC_Visibility, Q)) { continue; }
			Spots.Add({ Eye, B });
		}
		if (!Lens) { Lens = GetWorld()->SpawnActor<ACameraActor>(); Lens->GetCameraComponent()->bConstrainAspectRatio = false; }
		Lens->GetCameraComponent()->SetFieldOfView(80.f);
		SetViewTarget(Lens);
		if (UGameViewportClient* V = GetWorld()->GetGameViewport())
		{
			V->OnScreenshotCaptured().Clear();
			V->OnScreenshotCaptured().AddWeakLambda(this, [this](int32 W, int32 H, const TArray<FColor>& Px)
			{
				const int32 Spot = Doing / 3, Row = Doing % 3, X0 = W / 2 - CW / 2, Y0 = H / 2 - CH / 2;
				for (int32 Y = 0; Y < CH && Sheet.Num(); ++Y) { for (int32 X = 0; X < CW; ++X) { FColor C = Px[(Y0 + Y) * W + X0 + X]; C.A = 255; Sheet[(Row * CH + Y) * Num * CW + Spot * CW + X] = C; } }
			});
		}
		UE_LOG(LogTemp, Display, TEXT("Block Strike: see %s, %d spots, both sides %d"), *M->Id, Spots.Num(), Man[0].IsValid() && Man[1].IsValid());
	}
	if (ShotT < 8.f) { return; }
	const float T = ShotT - 8.f, Each = 4.5f;
	const int32 K = FMath::FloorToInt32(T / Each);
	if (K >= Spots.Num())
	{
		if (UGameViewportClient* V = GetWorld()->GetGameViewport()) { V->OnScreenshotCaptured().Clear(); }
		TArray64<uint8> Png;
		FImageUtils::PNGCompressImageArray(Num * CW, 3 * CH, TArrayView64<const FColor>(Sheet.GetData(), Sheet.Num()), Png);
		FFileHelper::SaveArrayToFile(Png, *(FPaths::ProjectSavedDir() / TEXT("Shots") / FString::Printf(TEXT("see_%s.png"), *M->Id)));
		NextOnTour();
		return;
	}
	// the eye gets used to the light first, then: one side, the other side, nobody
	const float In = T - K * Each;
	const int32 Row = In < 2.5f ? 0 : In < 3.5f ? 1 : 2;
	const FSpot& S = Spots[K];
	const FRotator Look = (S.At - S.Eye).Rotation();
	Lens->SetActorLocationAndRotation(S.Eye, Look);
	for (int32 I = 0; I < 2; ++I)
	{
		if (ABSCharacter* W = Man[I].Get())
		{
			W->SetActorHiddenInGame(Row != I);
			W->SetActorLocationAndRotation(S.At, FRotator(0.f, Look.Yaw + 180.f + (K % 2 ? 50.f : -20.f), 0.f), false, nullptr, ETeleportType::TeleportPhysics);
		}
	}
	const int32 Id = K * 3 + Row;
	if (In - (Row == 0 ? 1.5f : Row == 1 ? 2.5f : 3.5f) > 0.8f && ShotN <= Id)
	{
		Doing = Id; ShotN = Id + 1;
		FScreenshotRequest::RequestScreenshot(FString(), false, false);
	}
}

/** Tour "map-walk": clean pictures from all over the map, for finding what still looks wrong. Every spot along the street, then at the nearest wall. */
void ABSPlayerController::TickWalk(float Dt)
{
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	const TSharedPtr<FBSMap> M = Gs ? Gs->Map() : nullptr;
	ABSCharacter* Me = Cast<ABSCharacter>(GetPawn());
	if (!Me || !M.IsValid()) { return; }
	if (AHUD* H = GetHUD()) { H->bShowHUD = false; }
	if (!Views.Num())
	{
		TArray<FVector> At;
		for (int32 N = 0; N < 16; ++N)
		{
			// always the square furthest from the ones chosen
			float Far = -1.f;
			FVector Pick = Me->GetActorLocation();
			for (int32 K = 0; K < M->Open.Num(); ++K)
			{
				const FVector P = M->Mid(K, 170.f);
				if (!M->Open[K] || K % M->W < 2 || K / M->W < 2) { continue; }
				float Near = 1e9f;
				for (const FVector& Q : At) { Near = FMath::Min(Near, float(FVector::Dist2D(P, Q))); }
				if (Near > Far) { Far = Near; Pick = P; }
			}
			At.Add(Pick);
		}
		for (const FVector& P : At)
		{
			float Long = 0.f, Short = 1e9f, YawL = 0.f, YawS = 0.f;
			for (int32 I = 0; I < 24; ++I)
			{
				FHitResult H;
				FCollisionQueryParams Q(SCENE_QUERY_STAT(BSView), true, Me);
				const float L = GetWorld()->LineTraceSingleByChannel(H, P, P + FRotator(0.f, I * 15.f, 0.f).Vector() * 9000.f, ECC_Visibility, Q) ? H.Distance : 5000.f;
				if (L > Long) { Long = L; YawL = I * 15.f; }
				if (L > 220.f && L < Short) { Short = L; YawS = I * 15.f; }
			}
			Views.Add(FTransform(FRotator(3.f, YawL, 0.f), P));
			Views.Add(FTransform(FRotator(Views.Num() % 4 == 1 ? 14.f : -12.f, YawS + 28.f, 0.f), P));
		}
	}
	if (!Lens)
	{
		Lens = GetWorld()->SpawnActor<ACameraActor>();
		Lens->GetCameraComponent()->SetFieldOfView(84.f);
		Lens->GetCameraComponent()->bConstrainAspectRatio = false;
	}
	ShotT += Dt;
	const float First = 10.f, Each = 1.8f;
	const int32 K = ShotT < First ? 0 : FMath::FloorToInt32((ShotT - First) / Each);
	const float In = ShotT < First ? 0.f : ShotT - First - K * Each;
	Me->Health = 100.f;
	if (K >= Views.Num()) { NextOnTour(); return; }
	SetViewTarget(Lens);
	Lens->SetActorLocationAndRotation(Views[K].GetLocation(), Views[K].Rotator());
	if (ShotN <= K && In > Each - 0.35f)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Shots") / FString::Printf(TEXT("walk_%s_%02d.png"), *M->Id, K), false, false);
		ShotN = K + 1;
	}
}

/** Pictures of single things, taken on the first map of a tour. */
static const TCHAR* TourExtra[] = { TEXT("soldier"), TEXT("pose_0"), TEXT("pose_1"), TEXT("pose_2"), TEXT("pose_3"), TEXT("man_0"), TEXT("man_1"), TEXT("man_2"), TEXT("man_3"), TEXT("man_4"), TEXT("man_5"), TEXT("man_6"), TEXT("man_7"), TEXT("ak"), TEXT("karambit"), TEXT("inspect"), TEXT("s_ak_fire"), TEXT("s_ch_ak_bull"), TEXT("s_kar_fade"), TEXT("reload"), TEXT("fire"), TEXT("wall"), TEXT("he_blast"), TEXT("bomb_blast"), TEXT("smoke"), TEXT("score"), TEXT("pick"), TEXT("end"), TEXT("menu"), TEXT("t_market"), TEXT("coin") };

void ABSPlayerController::TickShots(float Dt)
{
	UBSAssets* As = UBSAssets::Get(this);
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	const TSharedPtr<FBSMap> M = Gs ? Gs->Map() : nullptr;
	ABSCharacter* Me = Cast<ABSCharacter>(GetPawn());
	if (!Me || !M.IsValid())
	{
		return;
	}
	if (!Views.Num())
	{
		// both spawns, and each bomb site from a square with a clear view of it
		auto See = [this, &M, Me](const FVector& At, const FVector& To) { FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(BSView), true, Me); return !GetWorld()->LineTraceSingleByChannel(H, At + FVector(0.f, 0.f, 70.f), To + FVector(0.f, 0.f, 40.f), ECC_Visibility, Q); };
		auto Longest = [&](const FVector& At) { float Best = 0.f, Yaw = 0.f; for (int32 I = 0; I < 24; ++I) { FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(BSView), true, Me); const FVector D = FRotator(0.f, I * 15.f, 0.f).Vector(); const float L = GetWorld()->LineTraceSingleByChannel(H, At + FVector(0.f, 0.f, 70.f), At + D * 9000.f, ECC_Visibility, Q) ? H.Distance : 4000.f; if (L > Best) { Best = L; Yaw = I * 15.f; } } return Yaw; };
		for (const TCHAR Ch : { TEXT('T'), TEXT('U') })
		{
			for (int32 K = 0; K < M->Open.Num(); ++K)
			{
				if (M->Open[K] && M->At(K % M->W, K / M->W) == Ch) { const FVector At = M->Mid(K, 95.f); Views.Add(FTransform(FRotator(0.f, Longest(At), 0.f), At)); break; }
			}
		}
		for (const FBSMap::FSite& St : M->Sites)
		{
			const FVector C(St.At.X, St.At.Y, 95.f);
			float Best = 0.f;
			FTransform V(C);
			for (int32 K = 0; K < M->Open.Num(); ++K)
			{
				const FVector At = M->Mid(K, 95.f);
				const float L = FVector::Dist2D(At, C);
				if (M->Open[K] && L < 2200.f && L > Best && See(At, C)) { Best = L; V = FTransform((C - At).Rotation(), At); }
			}
			Views.Add(V);
		}
		Views.Add(FTransform(FRotator(12.f, Views.Num() ? Views[0].Rotator().Yaw + 90.f : 0.f, 0.f), Views.Num() ? Views[0].GetLocation() : Me->GetActorLocation()));
		// into the sun from the shade: where the shafts are
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			const UDirectionalLightComponent* Sun = It->FindComponentByClass<UDirectionalLightComponent>();
			if (!Sun) { continue; }
			const FVector To = -Sun->GetForwardVector(), Flat = To.GetSafeNormal2D();
			TArray<TPair<float, FVector>> Best;
			for (int32 K = 0; K < M->Open.Num(); ++K)
			{
				if (!M->Open[K]) { continue; }
				const FVector At = M->Mid(K, 95.f), Eye = At + FVector(0.f, 0.f, 70.f);
				FHitResult H;
				FCollisionQueryParams Q(SCENE_QUERY_STAT(BSView), true, Me);
				if (!GetWorld()->LineTraceSingleByChannel(H, Eye, Eye + To * 9000.f, ECC_Visibility, Q)) { continue; }
				const float Len = GetWorld()->LineTraceSingleByChannel(H, Eye, Eye + Flat * 6000.f, ECC_Visibility, Q) ? H.Distance : 6000.f;
				int32 Lit = 0;
				for (float F = 300.f; F < FMath::Min(Len, 2500.f); F += 200.f) { Lit += GetWorld()->LineTraceSingleByChannel(H, Eye + Flat * F, Eye + Flat * F + To * 9000.f, ECC_Visibility, Q) ? 0 : 1; }
				Best.Add(TPair<float, FVector>(FMath::Min(Len, 3000.f) / 400.f + Lit, At));
			}
			Best.Sort([](const TPair<float, FVector>& A, const TPair<float, FVector>& B) { return A.Key > B.Key; });
			for (int32 N = 0, I = 0; I < Best.Num() && N < 2; ++I)
			{
				if (N && FVector::Dist2D(Best[I].Value, Views.Last().GetLocation()) < 2000.f) { continue; }
				Views.Add(FTransform(FRotator(9.f, Flat.Rotation().Yaw, 0.f), Best[I].Value));
				++N;
			}
			break;
		}
		if (M->bScars && M->Boards.Num() > 2)
		{
			// the boards and a stack of crates, whole and then broken
			for (int32 N = 0; N < 2; ++N)
			{
				Scarred = Views.Num();
				const FVector A = M->Boards[0].At, B = M->Boards[2].At;
				Views.Add(FTransform(FRotator(-4.f, -90.f, 0.f), A + FVector(0.f, 420.f, 95.f)));
				Views.Add(FTransform(FRotator(-4.f, 180.f, 0.f), B + FVector(620.f, 0.f, 95.f)));
				Views.Add(FTransform(FRotator(-8.f, 90.f, 0.f), FVector(1100.f, 850.f, 95.f)));
			}
		}
		if (Dt < 0.f) { return; }
	}
	if (GEar) { TickEar(Dt); return; }
	if (As->bCost) { TickCost(Dt); return; }
	ShotT += Dt;
	++Frames;
	const bool bFirst = As->Tour == 0;
	const float First = bFirst ? 22.f : 9.f, Each = 2.4f;
	Me->Health = 100.f;
	const int32 K = ShotT < First ? 0 : FMath::FloorToInt32((ShotT - First) / Each), Num = Views.Num() + (bFirst ? int32(UE_ARRAY_COUNT(TourExtra)) : 0);
	const float In = ShotT < First ? 0.f : ShotT - First - K * Each;
	if (K >= Num)
	{
		NextOnTour();
		return;
	}
	if (Views.IsValidIndex(K))
	{
		if (Scarred > 0 && K >= Scarred && Gs->Built && Doing != 1000)
		{
			Doing = 1000;
			for (int32 X = 0; X < Gs->Map()->W; ++X) { for (int32 Y = 0; Y < Gs->Map()->H; ++Y) { Gs->Built->Wear(FVector(X * 200.f + 100.f, Y * 200.f + 100.f, 60.f), 99); } }
			UE_LOG(LogTemp, Display, TEXT("Block Strike: scars test, %d gone"), Gs->Gone.Num());
		}
		Me->SetActorLocation(Views[K].GetLocation());
		SetControlRotation(Views[K].Rotator());
	}
	else
	{
		const FString Do = TourExtra[K - Views.Num()];
		if (Lens && !Do.StartsWith(TEXT("pose")) && !Do.StartsWith(TEXT("man_")) && GetViewTarget() == Lens.Get())
		{
			SetViewTarget(Me);
		}
		const bool bNew = Doing != K;
		Doing = K;
		Me->WantFire(false);
		Pretend = Do == TEXT("score") ? 1 : Do == TEXT("pick") ? 2 : Do == TEXT("end") ? 3 : 0;
		if (Pretend == 3)
		{
			Sum.Moment = TEXT("3 kills in one round"); Sum.MomentSub = TEXT("Round 9");
			Sum.Stat = TEXT("31% of your shots hit"); Sum.StatSub = TEXT("Up from 24%");
			const TArray<FBSChallenge>& Ch = UBSProfile::Challenges();
			if (Ch.Num()) { Sum.Goal = Ch[0].Name; Sum.GoalSub = FString::Printf(TEXT("%d of %d"), Ch[0].Goal * 3 / 4, Ch[0].Goal); }
		}
		if (Do != TEXT("soldier"))
		{
			Me->SetActorLocation(Views[0].GetLocation());
			SetControlRotation(Views[0].Rotator());
		}
		const FVector Ahead = Views[0].GetLocation() + Views[0].Rotator().Vector() * 900.f;
		ABSFx* Fx = ABSFx::Get(this);
		if (Do == TEXT("soldier"))
		{
			// next to a team mate
			for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
			{
				if (*It != Me && !It->bDead)
				{
					const FVector Side = It->GetActorForwardVector() * 210.f + It->GetActorRightVector() * 40.f;
					Me->SetActorLocation(It->GetActorLocation() + Side);
					SetControlRotation((-Side).Rotation());
					break;
				}
			}
		}
		else if (Do.StartsWith(TEXT("pose")))
		{
			// one of the others from the side, close enough to see how he holds himself
			ABSCharacter* Who = nullptr;
			for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
			{
				if (*It != Me && !It->bDead && (!Who || It->GetVelocity().Size2D() > Who->GetVelocity().Size2D()))
				{
					Who = *It;
				}
			}
			if (!Lens)
			{
				Lens = GetWorld()->SpawnActor<ACameraActor>();
				Lens->GetCameraComponent()->SetFieldOfView(60.f);
				Lens->GetCameraComponent()->bConstrainAspectRatio = false;
			}
			if (Who)
			{
				const int32 N = FCString::Atoi(*Do.Mid(5));
				static TWeakObjectPtr<ABSCharacter> Same;
				if (N % 2 && Same.IsValid()) { Who = Same.Get(); }
				else { if (Same.IsValid()) { Same->CustomTimeDilation = 1.f; } Same = Who; }
				const FRotator Turn(0.f, Who->GetActorRotation().Yaw + (N % 2 ? -70.f : 60.f) + (N > 1 ? 90.f : 0.f), 0.f);
				const FVector Eye = Who->GetActorLocation() + Turn.Vector() * 300.f + FVector(0.f, 0.f, 35.f);
				Lens->SetActorLocationAndRotation(Eye, (Who->GetActorLocation() - Eye).Rotation());
				SetViewTarget(Lens);
				// on two of the four the shape bullets are tested against is drawn over him
				if (N % 2) { Who->CustomTimeDilation = 0.001f; BSHits::Draw(Who->GetMesh(), Who->IsCT(), -1.f); }
			}
		}
		else if (Do.StartsWith(TEXT("man_")))
		{
			// one of each side held still: front, back, chest, face
			const int32 N = FCString::Atoi(*Do.Mid(4));
			static TWeakObjectPtr<ABSCharacter> Held;
			if (bNew)
			{
				if (N % 4 == 0)
				{
					if (Held.IsValid()) { Held->CustomTimeDilation = 1.f; }
					Held = nullptr;
					for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
					{
						if (*It != Me && !It->bDead && It->IsCT() == (N < 4)) { Held = *It; if (N == 0) { if (AController* Co = It->GetController()) { Co->SetActorTickEnabled(false); } It->Knife = BSGuns::Kestrel; It->Equip(BSGuns::Kestrel); } break; }
					}
				}
				if (Held.IsValid())
				{
					ABSCharacter* Who = Held.Get();
					Who->CustomTimeDilation = N == 0 ? 1.f : 0.001f; // on the first he still changes to the knife
					if (!Lens) { Lens = GetWorld()->SpawnActor<ACameraActor>(); Lens->GetCameraComponent()->bConstrainAspectRatio = false; }
					Lens->GetCameraComponent()->SetFieldOfView(50.f);
					const FVector Head = Who->GetMesh()->GetBoneLocation(TEXT("Head"));
					const float Far[4] = { 260.f, 260.f, 120.f, 62.f };
					const FVector At = N == 2 || N == 3 ? Who->GetMesh()->GetSocketLocation(TEXT("RightHand")) : N % 4 < 2 ? Who->GetActorLocation() : Head + FVector(0.f, 0.f, N % 4 == 2 ? -22.f : 6.f);
					const FRotator Turn(0.f, Who->GetActorRotation().Yaw + (N % 4 == 1 ? 205.f : N == 3 ? -70.f : 25.f), 0.f);
					const FVector Eye = At + Turn.Vector() * Far[N % 4] + FVector(0.f, 0.f, 8.f);
					Lens->SetActorLocationAndRotation(Eye, (At - Eye).Rotation());
					SetViewTarget(Lens);
				}
			}
		}
		else if (Do.StartsWith(TEXT("menu")))
		{
			for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It) { It->CustomTimeDilation = 1.f; }
			if (bNew)
			{
				As->bInMatch = Do == TEXT("menu");
				const int32 Pg = Do.Len() > 5 ? FCString::Atoi(*Do.Mid(5)) : 0;
				As->MenuTab = Pg >= 10 ? Pg / 10 : Pg;
				As->MenuSub = Pg >= 10 ? Pg % 10 : 0;
				ToggleMenu(true);
				As->bInMatch = true;
			}
		}
		else if (Do == TEXT("coin") && bNew)
		{
			ToggleMenu(false);
			const_cast<ABSGameState*>(Gs)->CoinAt = Gs->Clock() - (Each - 0.5f) + 1.35f;
			As->bFps = true;
		}
		else if (Do.StartsWith(TEXT("t_")))
		{
			// the opening runs on through the next two pictures
			if (bNew && (!Do.StartsWith(TEXT("t_case")) || Do.Contains(TEXT(":"))))
			{
				As->bInMatch = Do == TEXT("t_market");
				ToggleMenu(true);
				As->bInMatch = true;
				Menu->Test(Do.Mid(2));
			}
		}
		else if (Do == TEXT("look") && bNew)
		{
			As->MenuTab = 1;
			As->bInMatch = false;
			if (UBSProfile* Mine = UBSProfile::Get(this))
			{
				Mine->Equipped.Add(TEXT("ak"), TEXT("ak_fire")); // only for the picture, never saved
			}
			ToggleMenu(true);
			As->bInMatch = true;
		}
		else if (Do.StartsWith(TEXT("s_")))
		{
			const FBSSkin* Sk = UBSProfile::Find(Do.Mid(2));
			ABSPlayerState* Ps = GetPlayerState<ABSPlayerState>();
			if (bNew && Sk && Ps)
			{
				Ps->Worn = { Sk->Weapon + TEXT("=") + Sk->Id };
				Me->Equip(Sk->Weapon == TEXT("karambit") ? int32(BSGuns::Karambit) : int32(BSGuns::AK));
				Me->Repaint();
			}
		}
		else if (Do == TEXT("reload") && bNew)
		{
			Me->Equip(BSGuns::AK);
			Me->Mags[BSGuns::AK] = 3;
		}
		else if (Do == TEXT("reload") && In > 1.f)
		{
			Me->StartReload();
		}
		else if (Do == TEXT("inspect") && (bNew || In > 1.1f))
		{
			bNew ? Me->Equip(BSGuns::Karambit) : Me->Inspect();
		}
		else if (Do == TEXT("fire") || Do == TEXT("wall"))
		{
			Me->Mags[BSGuns::AK] = 30;
			Me->Equip(BSGuns::AK);
			if (Do == TEXT("wall"))
			{
				SetControlRotation(FRotator(-24.f, Views[0].Rotator().Yaw, 0.f));
			}
			Me->WantFire(In > Each - 1.f);
		}
		else if (Do == TEXT("smoke") && bNew)
		{
			GetWorld()->SpawnActor<ABSSmoke>(ABSSmoke::StaticClass(), FTransform(Ahead));
		}
		else if (Do == TEXT("he_blast") && In > Each - 0.62f && !bBoom)
		{
			bBoom = true;
			Fx->HeBlast(Ahead - FVector(0.f, 0.f, 80.f));
		}
		else if (Do == TEXT("bomb_blast") && In > Each - 0.8f && bBoom)
		{
			bBoom = false;
			Fx->BigBlast(Ahead);
		}
		else
		{
			for (int32 G = 0; G < BSGuns::Num; ++G)
			{
				if (bNew && Do == BSGuns::List[G].Key)
				{
					Me->Equip(G);
				}
			}
		}
	}
	if (ShotN <= K && In > Each - 0.5f)
	{
		UE_LOG(LogTemp, Display, TEXT("Block Strike: picture %s %d, %.1f frames a second"), *M->Id, K, Frames / FMath::Max(In - 0.8f, 0.01f));
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Shots") / (Views.IsValidIndex(K) ? FString::Printf(TEXT("%s%s_%d.png"), *M->Id, As->bComp ? TEXT("_comp") : TEXT(""), K) : FString::Printf(TEXT("x_%s.png"), *FString(TourExtra[K - Views.Num()]).Replace(TEXT(":"), TEXT("_")))), K >= Views.Num(), false);
		ShotN = K + 1;
	}
	if (In < 0.8f)
	{
		Frames = 0;
	}
}

