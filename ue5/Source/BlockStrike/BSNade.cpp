#include "BSNade.h"
#include "BSKillCam.h"
#include "BSAssets.h"
#include "BSCharacter.h"
#include "BSFx.h"
#include "BSGame.h"
#include "BSWorld.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"

namespace
{
	/** Things that stop feet also stop grenades; ceilings do too. */
	bool Solid(const UWorld* W, const FVector& A, const FVector& B, float R, FHitResult& H)
	{
		FCollisionObjectQueryParams O(ECC_WorldStatic);
		FCollisionQueryParams Q(SCENE_QUERY_STAT(BSNadeMove), false);
		if (W->SweepSingleByObjectType(H, A, B, FQuat::Identity, O, FCollisionShape::MakeSphere(R), Q) && !H.bStartPenetrating)
		{
			return true;
		}
		return B.Z > A.Z && W->LineTraceSingleByChannel(H, A, B + FVector(0.f, 0.f, R), ECC_Visibility, Q) && H.ImpactNormal.Z < -0.5f;
	}
	constexpr float Cell = 50.f, Reach = 750.f, Top = 310.f, Life = 18.f, Fade = 3.f, Grow = 0.045f;
	constexpr int32 Gn = 33, Gy = 8, Half = 16, MaxCells = 720;
}

// ---------------------------------------------------------------- grenades

ABSNade::ABSNade()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(5.f);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ABSNade::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(ABSNade, Kind, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ABSNade, Start, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ABSNade, Speed, COND_InitialOnly);
}

void ABSNade::Throw(ABSCharacter* By, int32 InKind, const FVector& From, const FVector& InV)
{
	// with his nose to a wall the hand would be inside it, and what starts inside a wall comes out on the far side
	FVector At = From;
	const FVector Neck = By->GetActorLocation() + FVector(0.f, 0.f, From.Z - By->GetActorLocation().Z), Out = From - Neck;
	FHitResult Near;
	if (By->GetWorld()->LineTraceSingleByObjectType(Near, Neck, From + Out.GetSafeNormal() * 9.f, FCollisionObjectQueryParams(ECC_WorldStatic)))
	{
		At = Neck + Out.GetSafeNormal() * FMath::Max(0.f, float(Near.Distance) - 9.f);
	}
	const FTransform Tm(At);
	if (ABSNade* N = By->GetWorld()->SpawnActorDeferred<ABSNade>(ABSNade::StaticClass(), Tm, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		N->Kind = uint8(InKind);
		N->Start = At;
		N->Speed = InV;
		N->Owner_ = By;
		N->OwnerTeam = By->Team;
		N->FinishSpawning(Tm);
	}
}

void ABSNade::BeginPlay()
{
	Super::BeginPlay();
	P = Start;
	V = Speed;
	SetActorLocation(P);
	if (UBSAssets* As = UBSAssets::Get(this))
	{
		Mesh->SetStaticMesh(As->Mesh(Kind == BSGuns::HE ? TEXT("P_he") : Kind == BSGuns::Flash ? TEXT("P_flash") : TEXT("P_smoke")));
		As->Play(this, TEXT("nade_toss"), P, 0.6f, false, 1500.f);
	}
}

void ABSNade::Tick(float Dt)
{
	Super::Tick(Dt);
	if (bDone)
	{
		return;
	}
	const int32 Steps = 4;
	const float H = Dt / Steps;
	for (int32 I = 0; I < Steps && !bFloor; ++I)
	{
		V.Z -= 1500.f * H;
		FHitResult Hit;
		if (Solid(GetWorld(), P, P + V * H, 3.5f, Hit))
		{
			const float Into = -float(V | Hit.ImpactNormal);
			P = Hit.Location + Hit.ImpactNormal * 0.2f;
			if (Hit.ImpactNormal.Z > 0.7f)
			{
				V.Z = -V.Z * 0.3f;
				V.X *= 0.68f;
				V.Y *= 0.68f;
				bFloor = V.Z < 60.f && V.Size2D() < 50.f;
			}
			else
			{
				V = (V + Hit.ImpactNormal * Into * 1.42f) * 0.8f;
			}
			if (Into > 200.f)
			{
				if (UBSAssets* As = UBSAssets::Get(this))
				{
					As->Play(this, TEXT("nade_bounce"), P, FMath::Clamp(Into / 1200.f, 0.15f, 0.6f), false, 1800.f);
				}
			}
		}
		else
		{
			P += V * H;
		}
	}
	T += Dt;
	SetActorLocation(P);
	if (!bFloor)
	{
		Mesh->AddLocalRotation(FRotator(600.f * Dt, 240.f * Dt, 0.f));
	}
	if (HasAuthority() && (Kind == BSGuns::HE ? T >= 1.7f : Kind == BSGuns::Flash ? T >= 1.6f : (T > 0.9f && bFloor) || T > 5.f))
	{
		Go();
	}
}

void ABSNade::Go()
{
	bDone = true;
	MultiPop(P);
	ABSCharacter* By = Owner_.Get();
	ABSGameMode* Gm = GetWorld()->GetAuthGameMode<ABSGameMode>();
	if (Gm) { Gm->Popped(By, OwnerTeam, Kind - BSGuns::HE, P); }
	if (Kind == BSGuns::Smoke)
	{
		int32 N = 0;
		ABSSmoke* Oldest = nullptr;
		for (TActorIterator<ABSSmoke> It(GetWorld()); It; ++It)
		{
			++N;
			Oldest = !Oldest || It->GetGameTimeSinceCreation() > Oldest->GetGameTimeSinceCreation() ? *It : Oldest;
		}
		if (N >= 5 && Oldest)
		{
			Oldest->Destroy();
		}
		GetWorld()->SpawnActor<ABSSmoke>(ABSSmoke::StaticClass(), FTransform(P));
	}
	else if (Kind == BSGuns::HE)
	{
		const FVector C = P + FVector(0.f, 0.f, 12.f);
		const ABSGameState* State = GetWorld()->GetGameState<ABSGameState>();
		const EBSMode Mode_ = State ? State->Mode : EBSMode::Bomb;
		TArray<ABSCharacter*> All;
		for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
		{
			All.Add(*It);
		}
		for (ABSCharacter* E : All)
		{
			if (E->bDead || (By ? E != By && !By->IsEnemy(E) : Mode_ != EBSMode::Free && E->Team == OwnerTeam))
			{
				continue;
			}
			const float D = FMath::Max(0.f, float(FVector::Dist(E->GetActorLocation(), C)) - 80.f) / 100.f;
			if (D >= 7.f)
			{
				continue;
			}
			// only as much as the blast can reach: head, chest, hips and both sides
			const FVector O = E->GetActorLocation(), Side = FVector::CrossProduct((O - C).GetSafeNormal2D(), FVector::UpVector) * 20.f;
			int32 Open = 0;
			for (const FVector& Q : { O + FVector(0.f, 0.f, 78.f), O + Side + FVector(0.f, 0.f, 45.f), O - Side + FVector(0.f, 0.f, 45.f), O, O - FVector(0.f, 0.f, 55.f) })
			{
				FHitResult Hit;
				Open += GetWorld()->LineTraceSingleByChannel(Hit, C, Q, ECC_Visibility) ? 0 : 1;
			}
			if (Open)
			{
				E->DeathDir = (O - C).GetSafeNormal();
				E->DeathAt = O;
				E->DeathForce = 200;
				E->Hurt(FMath::Min(50.f, FMath::RoundToFloat(50.f * FMath::Pow(1.f - D / 7.f, 0.8f) * (0.35f + 0.13f * Open))), By, false, BSGuns::HE, 0);
			}
		}
	}
	else
	{
		for (TActorIterator<ABSBot> It(GetWorld()); It; ++It)
		{
			if (const ABSCharacter* E = Cast<ABSCharacter>(It->GetPawn()))
			{
				float Peak = 0.f;
				const float S = E->FlashAmount(P, Peak);
				// his own side knew it was coming and looked away
				// and who has learned where they come from, or is quick, sees this one coming too
				const bool bSaw = Gm && It->Can(ABSBot::Mind) && E->Team != OwnerTeam && FMath::FRand() < FMath::Min(0.8f, 0.10f * Gm->Skill + 0.16f * Gm->Rivals.Usual(*Gm->Map, 1, P));
				if (bSaw && S > 0.5f) { ++Gm->Dodges; }
				It->Blind(Peak < 0.8f || E->Team == OwnerTeam || bSaw ? FMath::Min(S, 0.25f) : S);
			}
		}
	}
	SetLifeSpan(2.f);
}

void ABSNade::MultiPop_Implementation(FVector_NetQuantize10 At)
{
	bDone = true;
	Mesh->SetVisibility(false);
	UBSAssets* As = UBSAssets::Get(this);
	ABSFx* Fx = ABSFx::Get(this);
	if (!As || !Fx)
	{
		return;
	}
	const FVector C = FVector(At) + FVector(0.f, 0.f, 12.f);
	if (ABSKillCam* Cam = ABSKillCam::Get(this)) { Cam->Note(Kind == BSGuns::HE ? ABSKillCam::He : Kind == BSGuns::Flash ? ABSKillCam::Pop : ABSKillCam::Smoke, C); }
	if (const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>())
	{
		if (Gs->Built && Kind != BSGuns::Smoke)
		{
			Gs->Built->DoorHit(C, Kind == BSGuns::HE ? 450.f : 200.f);
			if (Kind == BSGuns::HE)
			{
				Gs->Built->BlastAt(C, 420.f);
			}
		}
	}
	if (Kind == BSGuns::HE)
	{
		Fx->HeBlast(C);
		As->Play(this, TEXT("big_he"), C, 1.f, false, 9000.f);
	}
	else if (Kind == BSGuns::Flash)
	{
		Fx->FlashPop(C);
		As->Play(this, TEXT("big_flash"), C, 1.f, false, 8000.f);
		// every machine works it out for everybody: who is blind, and who has his arm in front of his face
		for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
		{
			float Peak = 0.f;
			const float S = It->FlashAmount(C, Peak);
			It->Blind(S, Peak);
		}
	}
	else
	{
		As->Play(this, TEXT("nade_smoke"), C, 0.9f, false, 3000.f);
	}
}

// ---------------------------------------------------------------- smoke

ABSSmoke::ABSSmoke()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetReplicatingMovement(true);
}

void ABSSmoke::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
}

void ABSSmoke::BeginPlay()
{
	Super::BeginPlay();
	Base = GetActorLocation();
	FHitResult H;
	if (GetWorld()->LineTraceSingleByObjectType(H, Base + FVector(0.f, 0.f, 20.f), Base - FVector(0.f, 0.f, 400.f), FCollisionObjectQueryParams(ECC_WorldStatic)))
	{
		Base.Z = H.ImpactPoint.Z;
	}
	// spread outward from where it lies, one square at a time, sideways first
	Grid.Init(-1, Gn * Gn * Gy);
	auto Ix = [](int32 I, int32 K, int32 Z) { return (I + Half) + (K + Half) * Gn + Z * Gn * Gn; };
	auto At = [this](int32 I, int32 K, int32 Z) { return Base + FVector(I * Cell, K * Cell, (Z + 0.5f) * Cell); };
	struct FQ { int32 I, K, Z; float D; FVector From; };
	TArray<FQ> Q;
	Q.Add({ 0, 0, 0, 0.f, At(0, 0, 0) });
	Grid[Ix(0, 0, 0)] = -3;
	FRandomStream R(int32(Base.X * 10.f + Base.Y * 7.f));
	// it flows round walls, not round men: whoever stood in it used to leave a clear hole about himself
	FCollisionQueryParams Men(SCENE_QUERY_STAT(BSSmoke), false, this);
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It) { Men.AddIgnoredActor(*It); }
	for (int32 N = 0; N < Q.Num() && Cells.Num() < MaxCells; ++N)
	{
		const FQ C = Q[N];
		Grid[Ix(C.I, C.K, C.Z)] = int16(Cells.Num());
		Cells.Add({ At(C.I, C.K, C.Z) + FVector(R.FRandRange(-15.f, 15.f), R.FRandRange(-15.f, 15.f), R.FRandRange(-10.f, 10.f)), C.D * Grow + R.FRand() * 0.15f, 0.f, 0.35f + 0.65f * C.Z / (Gy - 1.f) });
		static const int32 Dv[6][3] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
		for (const int32* D : Dv)
		{
			const int32 I = C.I + D[0], K = C.K + D[1], Z = C.Z + D[2];
			if (FMath::Abs(I) > Half || FMath::Abs(K) > Half || Z < 0 || Z >= Gy || Grid[Ix(I, K, Z)] != -1)
			{
				continue;
			}
			const FVector To = At(I, K, Z);
			FHitResult Hit;
			if (FVector::Dist2D(To, Base) > Reach || To.Z > Base.Z + Top || GetWorld()->LineTraceSingleByObjectType(Hit, At(C.I, C.K, C.Z), To, FCollisionObjectQueryParams(ECC_WorldStatic), Men) || GetWorld()->LineTraceSingleByChannel(Hit, At(C.I, C.K, C.Z), To, ECC_Visibility, Men))
			{
				Grid[Ix(I, K, Z)] = -2;
				continue;
			}
			Grid[Ix(I, K, Z)] = -3;
			Q.Add({ I, K, Z, C.D + (D[2] ? 1.6f : 1.f), To });
		}
	}
	for (int16& G : Grid)
	{
		G = G < -1 ? -1 : G;
	}
	UBSAssets* As = UBSAssets::Get(this);
	if (GetNetMode() != NM_DedicatedServer && As)
	{
		Cards = NewObject<UInstancedStaticMeshComponent>(this);
		Cards->SetupAttachment(RootComponent);
		Cards->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")));
		Cards->SetMaterial(0, As->Material(TEXT("M_Cloud")));
		Cards->SetCastShadow(false);
		Cards->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Cards->NumCustomDataFloats = 6;
		Cards->SetTranslucentSortPriority(3);
		Cards->SetBoundsScale(6.f);
		Cards->RegisterComponent();
		TArray<FTransform> Ts;
		for (int32 I = 0; I < Cells.Num() * 2; ++I)
		{
			const FCell& C = Cells[I / 2];
			const FVector Off = I % 2 ? FVector(R.FRandRange(-25.f, 25.f), R.FRandRange(-25.f, 25.f), R.FRandRange(-20.f, 20.f)) : FVector::ZeroVector;
			Ts.Add(FTransform(C.P + Off - GetActorLocation()));
		}
		Cards->AddInstances(Ts, false, false, false);
		for (int32 I = 0; I < Ts.Num(); ++I)
		{
			Cards->SetCustomData(I, { 0.f, Cells[I / 2].Shade, R.FRand(), (I % 2 ? 0.85f : 1.1f) * (0.8f + R.FRand() * 0.45f), R.FRand() * 6.3f, float(R.FRandRange(-0.125f, 0.125f)) });
		}
	}
	if (HasAuthority())
	{
		SetLifeSpan(Life + Fade);
	}
}

float ABSSmoke::Level(const FCell& C) const
{
	const float G = FMath::Clamp((Age - C.T0) / 0.6f, 0.f, 1.f);
	return G * G * (3.f - 2.f * G) * FMath::Clamp((Life + Fade - Age) / Fade, 0.f, 1.f) * (1.f - C.Hole);
}

float ABSSmoke::Thick(const FVector& P) const
{
	const int32 I = FMath::RoundToInt32((P.X - Base.X) / Cell), K = FMath::RoundToInt32((P.Y - Base.Y) / Cell), Z = FMath::FloorToInt32((P.Z - Base.Z) / Cell);
	if (FMath::Abs(I) > Half || FMath::Abs(K) > Half || Z < 0 || Z >= Gy || !Grid.Num())
	{
		return 0.f;
	}
	const int32 C = Grid[(I + Half) + (K + Half) * Gn + Z * Gn * Gn];
	return C >= 0 ? Level(Cells[C]) : 0.f;
}

bool ABSSmoke::Hides(const UWorld* W, const FVector& A, const FVector& B)
{
	float Sum = 0.f;
	for (TActorIterator<ABSSmoke> It(W); It; ++It)
	{
		if (FMath::PointDistToSegment(It->Base, A, B) > Reach + 350.f)
		{
			continue;
		}
		const float L = FVector::Dist(A, B);
		for (float S = 17.f; S < L; S += 35.f)
		{
			Sum += It->Thick(FMath::Lerp(A, B, S / L)) * 0.35f;
			if (Sum > 0.9f)
			{
				return true;
			}
		}
	}
	return false;
}

bool ABSSmoke::Veils(const UWorld* W, const FVector& A, const FVector& P, float H)
{
	if (!TActorIterator<ABSSmoke>(W)) { return false; }
	const FVector Side = FVector::CrossProduct((P - A).GetSafeNormal2D(), FVector::UpVector) * 24.f;
	for (const FVector& Q : { P + FVector(0.f, 0.f, H - 6.f), P + Side + FVector(0.f, 0.f, H * 0.5f), P - Side + FVector(0.f, 0.f, H * 0.5f), P, P - FVector(0.f, 0.f, H * 0.85f) })
	{
		if (!Hides(W, A, Q)) { return false; }
	}
	return true;
}

float ABSSmoke::Fog(const UWorld* W, const FVector& P)
{
	float F = 0.f;
	for (TActorIterator<ABSSmoke> It(W); It; ++It)
	{
		if (FVector::Dist2D(It->Base, P) > Reach + 100.f) { continue; }
		for (const FVector& D : { FVector::ZeroVector, FVector(30.f, 0.f, 0.f), FVector(-30.f, 0.f, 0.f), FVector(0.f, 30.f, 0.f), FVector(0.f, -30.f, 0.f), FVector(0.f, 0.f, -25.f) }) { F += It->Thick(P + D) / 6.f; }
	}
	return FMath::Min(F, 1.f);
}

void ABSSmoke::Carve(const UWorld* W, const FVector& A, const FVector& B, float R)
{
	for (TActorIterator<ABSSmoke> It(W); It; ++It)
	{
		if (FMath::PointDistToSegment(It->Base, A, B) > Reach + 350.f)
		{
			continue;
		}
		for (FCell& C : It->Cells)
		{
			const float D = FMath::PointDistToSegment(C.P, A, B);
			if (D < R + 45.f)
			{
				C.Hole = FMath::Max(C.Hole, FMath::Clamp((R + 45.f - D) / 60.f, 0.f, 1.f));
			}
		}
	}
}

void ABSSmoke::Tick(float Dt)
{
	Super::Tick(Dt);
	Age += Dt;
	for (FCell& C : Cells)
	{
		C.Hole = FMath::Max(0.f, C.Hole - Dt * 0.6f);
	}
	DrawT -= Dt;
	if (Cards && DrawT <= 0.f)
	{
		DrawT = Age < 3.f ? 0.f : 0.05f;
		const int32 N = Cells.Num() * 2;
		for (int32 I = 0; I < N; ++I)
		{
			Cards->SetCustomDataValue(I, 0, Level(Cells[I / 2]) * 0.62f, I == N - 1);
		}
	}
}

// ---------------------------------------------------------------- the bomb

ABSBomb::ABSBomb()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(true);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Led = CreateDefaultSubobject<UPointLightComponent>(TEXT("Led"));
	Led->SetupAttachment(RootComponent);
	Led->SetRelativeLocation(FVector(0.f, 0.f, 22.f));
	Led->SetLightColor(FLinearColor(1.f, 0.05f, 0.02f));
	Led->SetIntensityUnits(ELightUnits::Lumens);
	Led->SetIntensity(0.f);
	Led->SetAttenuationRadius(250.f);
	Led->SetCastShadows(false);
}

void ABSBomb::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABSBomb, bPlanted);
	DOREPLIFETIME(ABSBomb, BlowsAt);
}

void ABSBomb::Veil(bool bOn)
{
	if (Mesh->IsVisible() == bOn)
	{
		Mesh->SetVisibility(!bOn);
	}
}

void ABSBomb::Tick(float Dt)
{
	Super::Tick(Dt);
	UBSAssets* As = UBSAssets::Get(this);
	if (!Mesh->GetStaticMesh() && As)
	{
		Mesh->SetStaticMesh(As->Mesh(TEXT("P_charge")));
	}
	if (!bPlanted || bGone)
	{
		return;
	}
	const AGameStateBase* Gs = GetWorld()->GetGameState();
	const ABSGameState* Bs = Cast<ABSGameState>(Gs);
	const float Left = BlowsAt - (Gs ? float(Gs->GetServerWorldTimeSeconds()) : 0.f), Iv = FMath::Clamp(Left / 40.f, 0.08f, 1.f) * 1.1f;
	if (!Bs || Bs->Phase != EBSPhase::Planted || Left <= 0.f)
	{
		Led->SetIntensity(0.f);
		return;
	}
	BeepT -= Dt;
	if (BeepT <= 0.f)
	{
		BeepT = Iv;
		if (As)
		{
			As->Play(this, Left < 1.1f ? TEXT("big_armed") : TEXT("ui_beep"), GetActorLocation() + FVector(0.f, 0.f, 30.f), 0.9f, false, 5000.f);
		}
	}
	Led->SetIntensity(BeepT > Iv * 0.6f ? 60.f : 0.f);
}

void ABSBomb::MultiSound_Implementation(const FString& Name)
{
	if (UBSAssets* As = UBSAssets::Get(this))
	{
		As->Play(this, Name, GetActorLocation(), 1.f, false, 4000.f);
	}
}

void ABSBomb::MultiBoom_Implementation()
{
	bGone = true;
	Mesh->SetVisibility(false);
	Led->SetIntensity(0.f);
	const FVector C = GetActorLocation() + FVector(0.f, 0.f, 100.f);
	if (ABSFx* Fx = ABSFx::Get(this))
	{
		Fx->BigBlast(C);
	}
	if (UBSAssets* As = UBSAssets::Get(this))
	{
		As->Play(this, TEXT("big_boom"), C, 1.3f, false, 20000.f);
	}
	if (const APlayerController* Pc = GetWorld()->GetFirstPlayerController())
	{
		if (ABSCharacter* Me = Cast<ABSCharacter>(Pc->GetViewTarget()))
		{
			Me->Shake = 1.f;
		}
	}
}

// ---------------------------------------------------------------- dropped rifles

ABSDrop::ABSDrop()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(false);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ABSDrop::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(ABSDrop, Gun, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ABSDrop, Mag, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ABSDrop, Reserve, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ABSDrop, Skin, COND_InitialOnly);
}

void ABSDrop::BeginPlay()
{
	Super::BeginPlay();
}

void ABSDrop::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!bSet)
	{
		bSet = true;
		if (UBSAssets* As = UBSAssets::Get(this))
		{
			UStaticMesh* M = As->Mesh(FString(TEXT("TP_")) + BSGuns::List[FMath::Min<int32>(Gun, BSGuns::Num - 1)].Key);
			Mesh->SetStaticMesh(M);
			As->Paint(Mesh, Skin, BSGuns::List[FMath::Min<int32>(Gun, BSGuns::Num - 1)].Key);
			if (M)
			{
				// lying on its side, turned about its middle
				const FBox B = M->GetBoundingBox();
				const FVector E = B.GetExtent();
				const FQuat Q = E.X < E.Y && E.X < E.Z ? FRotator(90.f, 0.f, 0.f).Quaternion() : E.Y < E.Z ? FRotator(0.f, 0.f, 90.f).Quaternion() : FQuat::Identity;
				Mesh->SetRelativeLocationAndRotation(Q.RotateVector(-B.GetCenter()), Q);
			}
		}
	}
	if (bRest)
	{
		return;
	}
	Vz -= 1500.f * Dt;
	FVector P = GetActorLocation();
	FHitResult H;
	if (GetWorld()->LineTraceSingleByObjectType(H, P + FVector(0.f, 0.f, 10.f), P + FVector(0.f, 0.f, Vz * Dt - 5.f), FCollisionObjectQueryParams(ECC_WorldStatic)))
	{
		P.Z = H.ImpactPoint.Z + 4.f;
		bRest = true;
		if (UBSAssets* As = UBSAssets::Get(this))
		{
			As->Play(this, TEXT("nade_bounce"), P, 0.3f, false, 1500.f);
		}
	}
	else
	{
		P.Z += Vz * Dt;
	}
	SetActorLocation(P);
}
