#include "BSGame.h"
#include "BSAssets.h"
#include "BSCharacter.h"
#include "BSMenu.h"
#include "BSOnline.h"
#include "CanvasItem.h"
#include "Components/CapsuleComponent.h"
#include "InputCoreTypes.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/PlayerInput.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Widgets/SWeakWidget.h"

static const TCHAR* BotNames[] = { TEXT("Karim"), TEXT("Hayes"), TEXT("Yuri"), TEXT("Walker"), TEXT("Mason"), TEXT("Orlov"), TEXT("Reyes"), TEXT("Novak"), TEXT("Bishop"), TEXT("Tariq") };

void ABSPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABSPlayerState, Team);
	DOREPLIFETIME(ABSPlayerState, Kills);
	DOREPLIFETIME(ABSPlayerState, Deaths);
}

void ABSGameState::MultiFeed_Implementation(const FBSFeed& Line)
{
	Feed.Add(Line);
	if (Feed.Num() > 5)
	{
		Feed.RemoveAt(0);
	}
}

// ---------------------------------------------------------------- game mode

ABSGameMode::ABSGameMode()
{
	DefaultPawnClass = ABSCharacter::StaticClass();
	PlayerControllerClass = ABSPlayerController::StaticClass();
	PlayerStateClass = ABSPlayerState::StaticClass();
	GameStateClass = ABSGameState::StaticClass();
	HUDClass = ABSHUD::StaticClass();
}

void ABSGameMode::BeginPlay()
{
	Super::BeginPlay();
	BuildGrid();
	FillBots();
	if (FParse::Param(FCommandLine::Get(), TEXT("BSShots")))
	{
		FTimerHandle Th;
		GetWorldTimerManager().SetTimer(Th, FTimerDelegate::CreateWeakLambda(this, [this]() { BuildGrid(); }), 5.f, false);
	}
}

int32 ABSGameMode::Count(uint8 Team, bool bBots) const
{
	int32 N = 0;
	for (const APlayerState* P : GameState->PlayerArray)
	{
		const ABSPlayerState* S = Cast<ABSPlayerState>(P);
		if (S && S->Team == Team && (!bBots || S->IsABot()))
		{
			++N;
		}
	}
	return N;
}

void ABSGameMode::GiveTeam(ABSPlayerState* S)
{
	const int32 A = Count(0, false) - Count(0, true), B = Count(1, false) - Count(1, true);
	S->Team = B < A ? 1 : 0;
	if (Count(S->Team, false) <= PerSide)
	{
		return;
	}
	// one bot of that side makes room
	for (TActorIterator<ABSBot> It(GetWorld()); It; ++It)
	{
		const ABSPlayerState* Bs = It->GetPlayerState<ABSPlayerState>();
		if (Bs && Bs->Team == S->Team)
		{
			if (APawn* Pw = It->GetPawn())
			{
				Pw->Destroy();
			}
			It->Destroy();
			break;
		}
	}
}

void ABSGameMode::Logout(AController* Exiting)
{
	Super::Logout(Exiting);
	if (!GetWorld()->bIsTearingDown)
	{
		FTimerHandle Th;
		GetWorldTimerManager().SetTimer(Th, FTimerDelegate::CreateWeakLambda(this, [this]() { FillBots(); }), 1.f, false);
	}
}

void ABSGameMode::FillBots()
{
	for (uint8 Team = 0; Team < 2; ++Team)
	{
		for (int32 N = Count(Team, false); N < PerSide; ++N)
		{
			FActorSpawnParameters Pr;
			Pr.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			ABSBot* Bot = GetWorld()->SpawnActor<ABSBot>(ABSBot::StaticClass(), FTransform::Identity, Pr);
			if (!Bot)
			{
				return;
			}
			if (ABSPlayerState* S = Bot->GetPlayerState<ABSPlayerState>())
			{
				S->SetIsABot(true);
				S->Team = Team;
				S->SetPlayerName(BotNames[(N * 2 + Team) % UE_ARRAY_COUNT(BotNames)]);
			}
			RestartPlayer(Bot);
		}
	}
}

bool ABSGameMode::FindSpawn(uint8 Team, FTransform& Out) const
{
	const FName Tag = Team == 1 ? FName(TEXT("CT")) : FName(TEXT("T"));
	TArray<const APlayerStart*> Free, Any;
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		if (It->PlayerStartTag != Tag)
		{
			continue;
		}
		Any.Add(*It);
		bool bTaken = false;
		for (TActorIterator<ABSCharacter> C(GetWorld()); C; ++C)
		{
			if (!C->bDead && FVector::Dist2D(C->GetActorLocation(), It->GetActorLocation()) < 110.f)
			{
				bTaken = true;
				break;
			}
		}
		if (!bTaken)
		{
			Free.Add(*It);
		}
	}
	const TArray<const APlayerStart*>& From = Free.Num() ? Free : Any;
	if (!From.Num())
	{
		return false;
	}
	Out = From[FMath::RandHelper(From.Num())]->GetActorTransform();
	Out.SetScale3D(FVector::OneVector);
	return true;
}

void ABSGameMode::RestartPlayer(AController* NewPlayer)
{
	if (!NewPlayer || NewPlayer->IsPendingKillPending())
	{
		return;
	}
	ABSPlayerState* S = NewPlayer->GetPlayerState<ABSPlayerState>();
	if (S && S->Team == 255)
	{
		// the sign-in name is the PC's name and a long number
		FString Short, Rest;
		if (S->GetPlayerName().Split(TEXT("-"), &Short, &Rest) && Short.Len() > 1)
		{
			S->SetPlayerName(Short.Left(16));
		}
		GiveTeam(S);
	}
	const uint8 Team = S ? S->Team : 0;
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
		if (Cast<ABSBot>(NewPlayer))
		{
			const int32 Pick = FMath::RandHelper(100);
			C->Equip(Pick < 12 ? int32(BSGuns::AWP) : (Pick < 28) == (Team == 0) ? int32(BSGuns::M4) : int32(BSGuns::AK));
		}
		NewPlayer->ClientSetRotation(At.Rotator(), true);
		NewPlayer->SetControlRotation(At.Rotator());
	}
}

void ABSGameMode::Killed(ABSCharacter* Victim, ABSCharacter* By, bool bHead)
{
	AController* Vc = Victim->GetController();
	ABSPlayerState* Vs = Victim->GetPlayerState<ABSPlayerState>();
	ABSPlayerState* Ks = By ? By->GetPlayerState<ABSPlayerState>() : nullptr;
	if (Vs)
	{
		++Vs->Deaths;
	}
	if (Ks && Ks != Vs)
	{
		++Ks->Kills;
	}
	if (ABSGameState* Gs = GetGameState<ABSGameState>())
	{
		FBSFeed F;
		F.Killer = Ks ? Ks->GetPlayerName() : FString();
		F.Victim = Vs ? Vs->GetPlayerName() : FString();
		F.KillerTeam = Ks ? Ks->Team : 0;
		F.VictimTeam = Vs ? Vs->Team : 0;
		F.bHead = bHead;
		F.Gun = By ? By->Held : 0;
		Gs->MultiFeed(F);
	}
	if (Vc)
	{
		FTimerHandle Th;
		TWeakObjectPtr<AController> Who = Vc;
		GetWorldTimerManager().SetTimer(Th, FTimerDelegate::CreateWeakLambda(this, [this, Who]() { if (Who.IsValid()) { RestartPlayer(Who.Get()); } }), 3.f, false);
	}
}

void ABSGameMode::BuildGrid()
{
	// the plain boxes that stop feet say which squares are taken
	Open.Init(true, W * H);
	const float Room = 36.f;
	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		if (!It->ActorHasTag(TEXT("Block")))
		{
			continue;
		}
		const FBox B = It->GetStaticMeshComponent()->Bounds.GetBox();
		if (B.Max.Z < 25.f)
		{
			continue; // the ground, and things low enough to step over
		}
		for (int32 K = 0; K < W * H; ++K)
		{
			const float X = (K % W) * 200.f + 100.f, Y = (K / W) * 200.f + 100.f;
			if (X + Room > B.Min.X && X - Room < B.Max.X && Y + Room > B.Min.Y && Y - Room < B.Max.Y)
			{
				Open[K] = false;
			}
		}
	}
	int32 N = 0;
	for (const bool bFree : Open)
	{
		N += bFree;
	}
	UE_LOG(LogTemp, Display, TEXT("Block Strike: %d of %d squares are open at %.1f s"), N, W * H, GetWorld()->GetTimeSeconds());
	for (int32 Y = 0; Y < H; ++Y)
	{
		FString Row;
		for (int32 X = 0; X < W; ++X)
		{
			Row.AppendChar(Open[Y * W + X] ? TEXT('.') : TEXT('#'));
		}
		UE_LOG(LogTemp, Display, TEXT("Block Strike: grid %s"), *Row);
	}
}

FVector ABSGameMode::RandomSpot() const
{
	for (int32 I = 0; I < 200; ++I)
	{
		const int32 K = FMath::RandHelper(W * H);
		if (Open.IsValidIndex(K) && Open[K])
		{
			return FVector((K % W) * 200.f + 100.f, (K / W) * 200.f + 100.f, 90.f);
		}
	}
	return FVector(W * 100.f, H * 100.f, 90.f);
}

bool ABSGameMode::FindPath(const FVector& From, const FVector& To, TArray<FVector>& Out) const
{
	Out.Reset();
	auto Cell = [](const FVector& V) { return FMath::Clamp(FMath::FloorToInt32(V.Y / 200.f), 0, H - 1) * W + FMath::Clamp(FMath::FloorToInt32(V.X / 200.f), 0, W - 1); };
	const int32 S = Cell(From), G = Cell(To);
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
			if (Prev[K] >= 0 || (!Open[K] && K != S) || (D > 3 && (!Open[Y * W + Nx] || !Open[Ny * W + X])))
			{
				continue;
			}
			Prev[K] = C;
			Q.Add(K);
		}
	}
	if (Prev[S] < 0)
	{
		return false;
	}
	for (int32 C = S; C != G;)
	{
		C = Prev[C];
		Out.Add(FVector((C % W) * 200.f + 100.f, (C / W) * 200.f + 100.f, 90.f));
	}
	return Out.Num() > 0;
}

// ---------------------------------------------------------------- bots

ABSBot::ABSBot()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ABSBot::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	if (GetNetMode() != NM_Client)
	{
		InitPlayerState();
	}
}

ABSCharacter* ABSBot::Look() const
{
	const ABSCharacter* Me = Cast<ABSCharacter>(GetPawn());
	ABSCharacter* Best = nullptr;
	float Near = 6500.f;
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
	{
		if (*It == Me || It->bDead || It->Team == Me->Team)
		{
			continue;
		}
		const FVector To = It->EyePos() - Me->EyePos();
		const float Dist = To.Size();
		if (Dist >= Near || (Dist > 500.f && (To.GetSafeNormal() | GetControlRotation().Vector()) < 0.3f))
		{
			continue;
		}
		FHitResult Hit;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(BSSight), true, Me);
		if (!GetWorld()->LineTraceSingleByChannel(Hit, Me->EyePos(), It->EyePos() - FVector(0.f, 0.f, 12.f), ECC_Visibility, Q))
		{
			Near = Dist;
			Best = *It;
		}
	}
	return Best;
}

void ABSBot::Tick(float Dt)
{
	Super::Tick(Dt);
	ABSCharacter* Me = Cast<ABSCharacter>(GetPawn());
	ABSGameMode* Gm = GetWorld()->GetAuthGameMode<ABSGameMode>();
	if (!Me || Me->bDead || !Gm)
	{
		Path.Reset();
		return;
	}
	ThinkT -= Dt;
	if (ThinkT <= 0.f)
	{
		ThinkT = FMath::FRandRange(0.12f, 0.2f);
		ABSCharacter* Now = Look();
		if (Now && Now != Foe.Get())
		{
			SeenT = 0.f;
			Err = FMath::FRandRange(3.f, 7.f);
		}
		if (Now)
		{
			Foe = Now;
			LostT = 0.f;
			LastSeen = Now->GetActorLocation();
		}
		else if (Foe.IsValid())
		{
			LostT += 0.16f;
			if (LostT > 0.35f)
			{
				Foe.Reset();
				Gm->FindPath(Me->GetActorLocation(), LastSeen, Path);
			}
		}
	}

	FRotator Want = GetControlRotation();
	FVector Go = FVector::ZeroVector;
	bool bShoot = false;
	if (Foe.IsValid() && !Foe->bDead)
	{
		SeenT += Dt;
		Err = FMath::FInterpTo(Err, 0.7f, Dt, 1.6f);
		const float Tm = GetWorld()->GetTimeSeconds();
		Want = (Foe->GetActorLocation() + FVector(0.f, 0.f, 38.f) - Me->EyePos()).Rotation() + FRotator(FMath::Sin(Tm * 2.3f) * Err * 0.4f, FMath::Sin(Tm * 1.7f + 1.f) * Err, 0.f);
		StrafeT -= Dt;
		if (StrafeT <= 0.f)
		{
			StrafeT = FMath::FRandRange(0.35f, 0.9f);
			Strafe = float(FMath::RandRange(-1, 1));
		}
		Go = Me->GetActorRightVector() * Strafe;
		BurstT -= Dt;
		if (BurstT < -0.45f)
		{
			BurstT = FMath::FRandRange(0.25f, 0.6f);
		}
		bShoot = SeenT > 0.32f && BurstT > 0.f && (GetControlRotation().Vector() | Want.Vector()) > 0.985f;
	}
	else
	{
		if (!Path.Num())
		{
			Gm->FindPath(Me->GetActorLocation(), Gm->RandomSpot(), Path);
		}
		if (Path.Num())
		{
			const FVector To = Path[0] - Me->GetActorLocation();
			if (To.Size2D() < 70.f)
			{
				Path.RemoveAt(0);
			}
			Go = To.GetSafeNormal2D();
			const FVector Ahead = Path.IsValidIndex(3) ? Path[3] : Path.Num() ? Path.Last() : Me->GetActorLocation() + Go * 100.f;
			Want = FRotator(0.f, (Ahead - Me->GetActorLocation()).Rotation().Yaw, 0.f);
			StuckT = Me->GetVelocity().Size2D() < 60.f ? StuckT + Dt : 0.f;
			if (StuckT > 1.f)
			{
				StuckT = 0.f;
				Path.Reset();
				Me->PressJump();
			}
		}
	}
	SetControlRotation(FMath::RInterpTo(GetControlRotation(), Want, Dt, Foe.IsValid() ? 9.f : 5.f));
	Me->FaceRotation(GetControlRotation(), Dt);
	Me->BotSpread = 0.9f;
	Me->AddMovementInput(Go, 1.f);
	Me->WantFire(bShoot);
	if (!Foe.IsValid() && Me->GetMag() < Me->Def().Mag / 3)
	{
		Me->StartReload();
	}
	Me->Reserves[Me->Held] = 90;
}

// ---------------------------------------------------------------- the person playing

void ABSPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (IsLocalController())
	{
		LoadMouse();
		UBSAssets* As = UBSAssets::Get(this);
		bShots = FParse::Param(FCommandLine::Get(), TEXT("BSShots"));
		if (bShots && As)
		{
			As->bInMatch = true;
		}
		ToggleMenu(!(As && As->bInMatch));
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
	GConfig->GetFloat(TEXT("BlockStrike"), TEXT("Mouse"), Sens, GGameUserSettingsIni);
	GConfig->GetFloat(TEXT("BlockStrike"), TEXT("MouseScope"), ScopeSens, GGameUserSettingsIni);
	Sens = FMath::Clamp(Sens, 0.05f, 5.f);
	ScopeSens = FMath::Clamp(ScopeSens, 0.1f, 2.f);
	UE_LOG(LogTemp, Display, TEXT("Block Strike: mouse %.2f, scope %.2f, engine scale %.3f"), Sens, ScopeSens, PlayerInput ? PlayerInput->GetMouseSensitivityX() : -1.f);
}

void ABSPlayerController::SaveMouse() const
{
	GConfig->SetFloat(TEXT("BlockStrike"), TEXT("Mouse"), Sens, GGameUserSettingsIni);
	GConfig->SetFloat(TEXT("BlockStrike"), TEXT("MouseScope"), ScopeSens, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

void ABSPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Menu.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(Menu.ToSharedRef());
		Menu.Reset();
	}
	Super::EndPlay(Reason);
}

void ABSPlayerController::ToggleMenu(bool bOpen)
{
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

void ABSPlayerController::PlayerTick(float Dt)
{
	Super::PlayerTick(Dt);
	if (bShots)
	{
		TickShots(Dt);
		return;
	}
	const UBSAssets* As = UBSAssets::Get(this);
	if (As && As->bInMatch && (WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::F10)))
	{
		ToggleMenu(!bMenu);
	}
	ABSCharacter* Me = Cast<ABSCharacter>(GetPawn());
	bScores = !bMenu && IsInputKeyDown(EKeys::Tab);
	if (!Me)
	{
		return;
	}
	if (Known.Get() != Me)
	{
		// a new life: same rifle and knife as before
		Known = Me;
		Me->Rifle = Rifle;
		Me->Knife = Knife;
		Me->Equip(Rifle);
	}
	if (bMenu || Me->bDead)
	{
		Me->WantFire(false);
		return;
	}
	float Dx = 0.f, Dy = 0.f;
	GetInputMouseDelta(Dx, Dy);
	FRotator R = GetControlRotation();
	const float Slow = Me->Scope == 1 ? 0.45f * ScopeSens : Me->Scope == 2 ? 0.18f * ScopeSens : 1.f;
	const float Turn = 0.126f * Sens * Slow; // degrees for one mouse count
	R.Yaw += Dx * Turn;
	R.Pitch = FMath::Clamp(FRotator::NormalizeAxis(R.Pitch) + Dy * Turn, -88.0, 88.0);
	R.Roll = 0.f;
	SetControlRotation(R);

	const float F = (IsInputKeyDown(EKeys::W) ? 1.f : 0.f) - (IsInputKeyDown(EKeys::S) ? 1.f : 0.f);
	const float S = (IsInputKeyDown(EKeys::D) ? 1.f : 0.f) - (IsInputKeyDown(EKeys::A) ? 1.f : 0.f);
	const FRotator Flat(0.f, R.Yaw, 0.f);
	const FVector Go = (Flat.Vector() * F + FRotationMatrix(Flat).GetUnitAxis(EAxis::Y) * S).GetSafeNormal();
	Me->AddMovementInput(Go, (IsInputKeyDown(EKeys::LeftShift) ? 0.52f : 1.f) * (Me->Scope ? 0.55f : 1.f));
	if (WasInputKeyJustPressed(EKeys::SpaceBar))
	{
		Me->PressJump();
	}
	if (IsInputKeyDown(EKeys::LeftControl) || IsInputKeyDown(EKeys::C))
	{
		Me->Crouch();
	}
	else
	{
		Me->UnCrouch();
	}
	Me->WantFire(IsInputKeyDown(EKeys::LeftMouseButton));
	if (WasInputKeyJustPressed(EKeys::R))
	{
		Me->StartReload();
	}
	if (WasInputKeyJustPressed(EKeys::RightMouseButton))
	{
		Me->Aim();
	}
	if (WasInputKeyJustPressed(EKeys::B))
	{
		bPick = !bPick;
	}
	const FKey Keys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five };
	for (int32 I = 0; I < 5; ++I)
	{
		if (!WasInputKeyJustPressed(Keys[I]))
		{
			continue;
		}
		if (bPick)
		{
			bPick = false;
			if (I < 3)
			{
				Rifle = Me->Rifle = I;
				Me->EquipSlot(1);
			}
			else
			{
				Knife = Me->Knife = I == 3 ? int32(BSGuns::Karambit) : int32(BSGuns::M9);
				Me->EquipSlot(3);
			}
		}
		else if (I < 3)
		{
			Me->EquipSlot(I + 1);
		}
	}
	if (WasInputKeyJustPressed(EKeys::Q))
	{
		Me->NextSlot(0);
	}
	if (WasInputKeyJustPressed(EKeys::MouseScrollDown))
	{
		Me->NextSlot(1);
	}
	else if (WasInputKeyJustPressed(EKeys::MouseScrollUp))
	{
		Me->NextSlot(-1);
	}
}

void ABSPlayerController::TickShots(float Dt)
{
	struct FView { float X, Y, Yaw, Pitch; };
	// places in the map, in metres
	static const FView Views[] = { { 41.f, 24.f, 90.f, 0.f }, { 41.f, 46.f, -90.f, 2.f }, { 10.f, 15.f, 20.f, 0.f }, { 60.f, 7.f, 150.f, 0.f }, { 74.f, 29.f, 120.f, 0.f }, { 23.f, 54.f, -20.f, 0.f }, { 40.f, 30.f, 0.f, -35.f } };
	const int32 Num = UE_ARRAY_COUNT(Views);
	ShotT += Dt;
	++Frames;
	ABSCharacter* Me = Cast<ABSCharacter>(GetPawn());
	if (!Me)
	{
		return;
	}
	const float First = 25.f, Each = 5.f; // shaders and textures need a moment
	const int32 K = FMath::FloorToInt32((ShotT - First) / Each);
	if (ShotT < First)
	{
		Me->SetActorLocation(FVector(Views[0].X * 100.f, Views[0].Y * 100.f, 95.f));
		Me->Health = 100.f;
		return;
	}
	if (K >= Num + 2)
	{
		ConsoleCommand(TEXT("quit"));
		return;
	}
	Me->Health = 100.f;
	const float In = ShotT - First - K * Each;
	if (K < Num)
	{
		Me->SetActorLocation(FVector(Views[K].X * 100.f, Views[K].Y * 100.f, 95.f));
		SetControlRotation(FRotator(Views[K].Pitch, Views[K].Yaw, 0.f));
	}
	else if (K == Num + 1)
	{
		// the menu
		Me->WantFire(false);
		if (!bMenu)
		{
			ToggleMenu(true);
		}
	}
	else
	{
		// next to a team mate, firing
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
		Me->WantFire(In > Each - 1.2f);
	}
	if (ShotN <= K && In > Each - 0.7f)
	{
		UE_LOG(LogTemp, Display, TEXT("Block Strike: picture %d, %.1f frames a second"), K, Frames / FMath::Max(In - 1.f, 0.01f));
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Shots") / FString::Printf(TEXT("shot_%d.png"), K), K == Num + 1, false);
		ShotN = K + 1;
	}
	if (In < 1.f)
	{
		Frames = 0; // count from one second in
	}
}

// ---------------------------------------------------------------- on screen

void ABSHUD::Say(const FString& S, float X, float Y, const FLinearColor& C, float Px, int32 Align)
{
	UFont* Fn = GEngine ? GEngine->GetLargeFont() : nullptr;
	if (!Fn || S.IsEmpty())
	{
		return;
	}
	float Tw = 0.f, Th = 0.f;
	GetTextSize(S, Tw, Th, Fn, 1.f);
	const float K = Px / FMath::Max(Th, 1.f);
	const float Lx = X - Tw * K * (Align == 1 ? 0.5f : Align == 2 ? 1.f : 0.f);
	DrawText(S, FLinearColor(0.f, 0.f, 0.f, C.A * 0.7f), Lx + 1.5f, Y + 1.5f, Fn, K);
	DrawText(S, C, Lx, Y, Fn, K);
}

void ABSHUD::DrawHUD()
{
	Super::DrawHUD();
	const ABSPlayerController* Pc = Cast<ABSPlayerController>(GetOwningPlayerController());
	const ABSCharacter* Me = Pc ? Cast<ABSCharacter>(Pc->GetPawn()) : nullptr;
	if (!Canvas || !Me || Pc->bMenu)
	{
		return;
	}
	const float Wd = Canvas->ClipX, Ht = Canvas->ClipY, U = Ht / 1080.f, Cx = Wd * 0.5f, Cy = Ht * 0.5f;
	const FLinearColor Ink(0.93f, 0.91f, 0.85f, 0.95f), Tan(0.85f, 0.7f, 0.42f, 0.95f), Red(0.9f, 0.22f, 0.15f, 0.95f), Blue(0.45f, 0.66f, 0.95f, 0.95f);

	if (Me->HurtFlash > 0.f)
	{
		DrawRect(FLinearColor(0.5f, 0.f, 0.f, Me->HurtFlash * 0.22f), 0.f, 0.f, Wd, Ht);
	}
	if (!Me->bDead)
	{
		const float Gap = (4.f + FMath::Tan(FMath::DegreesToRadians(Me->Spread)) / 0.7f * 540.f) * U, Ln = 9.f * U, Tk = FMath::Max(2.f, 2.f * U);
		const FLinearColor Cr(0.55f, 1.f, 0.55f, 0.9f);
		if (Me->Scope)
		{
			// black around a round view, with fine lines across it
			const float Rad = Ht * 0.46f, Step = FMath::Max(2.f, 3.f * U);
			for (float Y = 0.f; Y < Ht; Y += Step)
			{
				const float Dy = Y + Step * 0.5f - Cy, Half = FMath::Abs(Dy) < Rad ? FMath::Sqrt(Rad * Rad - Dy * Dy) : 0.f;
				DrawRect(FLinearColor::Black, 0.f, Y, Cx - Half, Step);
				DrawRect(FLinearColor::Black, Cx + Half, Y, Wd - Cx - Half, Step);
			}
			const float Fine = FMath::Max(1.f, 1.5f * U), Blur = FMath::Clamp(Me->Spread, 0.f, 8.f) * 2.f * U;
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.9f), Cx - Rad, Cy - Fine * 0.5f - Blur * 0.5f, Rad * 2.f, Fine + Blur);
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.9f), Cx - Fine * 0.5f - Blur * 0.5f, Cy - Rad, Fine + Blur, Rad * 2.f);
		}
		else if (!Me->Def().bSniper)
		{
			DrawRect(Cr, Cx - Gap - Ln, Cy - Tk * 0.5f, Ln, Tk);
			DrawRect(Cr, Cx + Gap, Cy - Tk * 0.5f, Ln, Tk);
			DrawRect(Cr, Cx - Tk * 0.5f, Cy - Gap - Ln, Tk, Ln);
			DrawRect(Cr, Cx - Tk * 0.5f, Cy + Gap, Tk, Ln);
		}
		if (Me->HitMark > 0.f)
		{
			const FLinearColor Hc = Me->bHitHead ? Red : FLinearColor(1.f, 1.f, 1.f, 0.9f);
			for (int32 I = 0; I < 4; ++I)
			{
				const float Sx = I & 1 ? 1.f : -1.f, Sy = I & 2 ? 1.f : -1.f;
				DrawLine(Cx + Sx * 7.f * U, Cy + Sy * 7.f * U, Cx + Sx * 15.f * U, Cy + Sy * 15.f * U, Hc, 2.f * U);
			}
		}
		Say(FString::FromInt(FMath::CeilToInt(Me->Health)), 48.f * U, Ht - 88.f * U, Me->Health <= 25.f ? Red : Ink, 46.f * U);
		Say(Me->IsKnife() ? FString() : FString::FromInt(Me->GetMag()), Wd - 112.f * U, Ht - 88.f * U, Me->GetMag() <= Me->Def().Mag / 5 ? Red : Ink, 46.f * U, 2);
		Say(Me->IsKnife() ? FString() : FString::FromInt(Me->GetReserve()), Wd - 98.f * U, Ht - 70.f * U, Tan, 26.f * U);
	}
	if (Pc->bPick && !Me->bDead)
	{
		static const TCHAR* Rows[] = { TEXT("1   AK-47"), TEXT("2   M4A1-S"), TEXT("3   AWP"), TEXT("4   Karambit"), TEXT("5   M9 Bayonet") };
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), 48.f * U, Cy - 110.f * U, 260.f * U, 220.f * U);
		for (int32 I = 0; I < 5; ++I)
		{
			const bool bMine = I < 3 ? Pc->Rifle == I : Pc->Knife == I + 1;
			Say(Rows[I], 68.f * U, Cy + (-94.f + I * 40.f) * U, bMine ? Tan : Ink, 24.f * U);
		}
	}
	if (const UBSOnline* On = UBSOnline::Get(Me))
	{
		if (!On->Code.IsEmpty() && Pc->bScores)
		{
			Say(FString(TEXT("Code  ")) + On->Code, Cx, 190.f * U, Tan, 34.f * U, 1);
		}
	}
	if (ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>())
	{
		float Y = 28.f * U;
		for (int32 I = 0; I < Gs->Feed.Num(); ++I)
		{
			FBSFeed& F = Gs->Feed[I];
			F.Age += GetWorld()->GetDeltaSeconds();
			if (F.Age > 6.f)
			{
				continue;
			}
			const float A = FMath::Clamp(6.f - F.Age, 0.f, 1.f), Px = 20.f * U;
			FLinearColor Ka = F.KillerTeam == 1 ? Blue : Tan, Va = F.VictimTeam == 1 ? Blue : Tan, Ma = Ink;
			Ka.A = Va.A = Ma.A = A;
			const FString Mid = FString(TEXT("  ")) + BSGuns::List[FMath::Min<int32>(F.Gun, BSGuns::Num - 1)].Name + (F.bHead ? TEXT("  headshot  ") : TEXT("  "));
			float Aw = 0.f, Bw = 0.f, Cw = 0.f, Th = 1.f;
			UFont* Fn = GEngine->GetLargeFont();
			GetTextSize(F.Killer, Aw, Th, Fn, 1.f);
			GetTextSize(Mid, Bw, Th, Fn, 1.f);
			GetTextSize(F.Victim, Cw, Th, Fn, 1.f);
			const float K = Px / FMath::Max(Th, 1.f), X0 = Wd - 36.f * U - (Aw + Bw + Cw) * K;
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.45f * A), X0 - 12.f * U, Y - 4.f * U, (Aw + Bw + Cw) * K + 24.f * U, Px + 8.f * U);
			Say(F.Killer, X0, Y, Ka, Px);
			Say(Mid, X0 + Aw * K, Y, Ma, Px);
			Say(F.Victim, X0 + (Aw + Bw) * K, Y, Va, Px);
			Y += 34.f * U;
		}
	}
	if (Pc->bScores || Me->bDead)
	{
		Scores();
	}
}

void ABSHUD::Scores()
{
	const AGameStateBase* Gs = GetWorld()->GetGameState();
	if (!Gs)
	{
		return;
	}
	const float U = Canvas->ClipY / 1080.f, Wb = 760.f * U, X = (Canvas->ClipX - Wb) * 0.5f;
	float Y = 250.f * U;
	for (uint8 Team = 0; Team < 2; ++Team)
	{
		TArray<const ABSPlayerState*> L;
		for (const APlayerState* P : Gs->PlayerArray)
		{
			const ABSPlayerState* S = Cast<ABSPlayerState>(P);
			if (S && S->Team == Team)
			{
				L.Add(S);
			}
		}
		L.Sort([](const ABSPlayerState& A, const ABSPlayerState& B) { return A.Kills > B.Kills; });
		DrawRect(FLinearColor(0.01f, 0.012f, 0.015f, 0.72f), X, Y, Wb, (L.Num() * 32.f + 48.f) * U);
		DrawRect(Team ? FLinearColor(0.25f, 0.42f, 0.7f, 0.9f) : FLinearColor(0.65f, 0.48f, 0.2f, 0.9f), X, Y, 4.f * U, (L.Num() * 32.f + 48.f) * U);
		const FLinearColor Hd(0.7f, 0.68f, 0.62f, 0.9f);
		Say(Team ? TEXT("CT") : TEXT("T"), X + 22.f * U, Y + 10.f * U, Hd, 22.f * U);
		Say(TEXT("Kills"), X + Wb - 150.f * U, Y + 12.f * U, Hd, 18.f * U, 2);
		Say(TEXT("Deaths"), X + Wb - 30.f * U, Y + 12.f * U, Hd, 18.f * U, 2);
		Y += 44.f * U;
		for (const ABSPlayerState* S : L)
		{
			const FLinearColor C = S == GetOwningPlayerController()->PlayerState ? FLinearColor(1.f, 0.86f, 0.5f) : FLinearColor(0.93f, 0.91f, 0.85f);
			Say(S->GetPlayerName(), X + 22.f * U, Y, C, 22.f * U);
			Say(FString::FromInt(S->Kills), X + Wb - 150.f * U, Y, C, 22.f * U, 2);
			Say(FString::FromInt(S->Deaths), X + Wb - 30.f * U, Y, C, 22.f * U, 2);
			Y += 32.f * U;
		}
		Y += 26.f * U;
	}
}
