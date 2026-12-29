#include "BSFx.h"
#include "BSAssets.h"
#include "BSGuns.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"

namespace
{
	constexpr int32 MaxCards = 1200, MaxCases = 60, Nf = 24;
	struct FTile { const TCHAR* Name; int32 X, Y, Frames; }; // in 1/16ths of the sheet; frames 0 = a still two tiles wide, 1 = one tile
	const FTile Tiles[] = { { TEXT("fire"), 0, 0, 64 }, { TEXT("fire"), 0, 12, 32 }, { TEXT("dust"), 8, 0, 32 }, { TEXT("dust"), 8, 4, 32 }, { TEXT("smoke"), 0, 8, 32 },
		{ TEXT("front"), 8, 8, 0 }, { TEXT("front"), 10, 8, 0 }, { TEXT("front"), 12, 8, 0 }, { TEXT("front"), 14, 8, 0 }, { TEXT("side"), 8, 10, 0 }, { TEXT("side"), 10, 10, 0 }, { TEXT("streak"), 12, 10, 0 }, { TEXT("glow"), 14, 10, 0 },
		{ TEXT("mist"), 8, 12, 0 }, { TEXT("mist"), 10, 12, 0 }, { TEXT("drops"), 12, 12, 0 }, { TEXT("drops"), 14, 12, 0 }, { TEXT("chip"), 8, 14, 1 }, { TEXT("chip"), 9, 14, 1 }, { TEXT("chip"), 8, 15, 1 }, { TEXT("chip"), 9, 15, 1 },
		{ TEXT("splint"), 10, 14, 1 }, { TEXT("splint"), 11, 14, 1 }, { TEXT("splint"), 10, 15, 1 }, { TEXT("splint"), 11, 15, 1 }, { TEXT("ring"), 12, 14, 0 } };
	float R(float A, float B) { return FMath::FRandRange(A, B); }
	float J(float K) { return FMath::FRandRange(-K, K); }
	FVector Around(float V, float Up) { const float A = R(0.f, 2.f * PI); return FVector(FMath::Cos(A) * V, FMath::Sin(A) * V, Up); }
}

ABSFx::ABSFx()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

ABSFx* ABSFx::Get(const UObject* Context)
{
	UWorld* W = Context ? Context->GetWorld() : nullptr;
	if (!W || W->GetNetMode() == NM_DedicatedServer || W->bIsTearingDown)
	{
		return nullptr;
	}
	for (TActorIterator<ABSFx> It(W); It; ++It)
	{
		return *It;
	}
	ABSFx* F = W->SpawnActor<ABSFx>();
	UBSAssets* As = UBSAssets::Get(W);
	auto Batch = [F](UStaticMesh* M, UMaterialInterface* Mt, int32 N, int32 Floats)
	{
		UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(F);
		C->SetupAttachment(F->RootComponent);
		C->SetStaticMesh(M);
		C->SetMaterial(0, Mt);
		C->SetCastShadow(false);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->NumCustomDataFloats = Floats;
		C->SetBoundsScale(1000.f);
		C->RegisterComponent();
		TArray<FTransform> Ts;
		Ts.Init(FTransform(FQuat::Identity, FVector(0.f, 0.f, -5000.f), FVector(Floats ? 1.f : 0.001f)), N);
		C->AddInstances(Ts, false, true, false);
		return C;
	};
	F->Cards = Batch(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")), As->Material(TEXT("M_Fx")), MaxCards, Nf);
	F->Cards->SetTranslucentSortPriority(1);
	for (const TCHAR* N : { TEXT("Case_rifle"), TEXT("Case_sniper"), TEXT("Case_pistol") })
	{
		F->Cases.Add(Batch(As->Mesh(N), As->Material(TEXT("M_Brass")), MaxCases, 0));
	}
	F->Shells.SetNum(MaxCases);
	F->Lamp = NewObject<UPointLightComponent>(F);
	F->Lamp->SetupAttachment(F->RootComponent);
	F->Lamp->SetMobility(EComponentMobility::Movable);
	F->Lamp->SetIntensityUnits(ELightUnits::Lumens);
	F->Lamp->SetIntensity(0.f);
	F->Lamp->SetCastShadows(false);
	F->Lamp->RegisterComponent();
	return F;
}

void ABSFx::Puff(const TCHAR* Tile, const FVector& P, const FVector& V, float Life, float S0, float S1, const FOpt& O)
{
	if (!Cards)
	{
		return;
	}
	TArray<const FTile*, TInlineAllocator<8>> Fit;
	for (const FTile& T : Tiles)
	{
		if (FCString::Strcmp(T.Name, Tile) == 0)
		{
			Fit.Add(&T);
		}
	}
	if (!Fit.Num())
	{
		return;
	}
	const FTile& T = *Fit[FMath::RandHelper(Fit.Num())];
	const float D[Nf] = { float(P.X) / 100.f, float(P.Y) / 100.f, float(P.Z) / 100.f, GetWorld()->GetTimeSeconds() + O.Late / Slow, float(V.X) * Slow, float(V.Y) * Slow, float(V.Z) * Slow, Life / Slow,
		S0, S1, O.Rot < 0.f ? R(0.f, 6.28f) : O.Rot, O.Spin * Slow, float(T.X), float(T.Y), O.Gravity * Slow * Slow, O.Drag * Slow, O.Col.R, O.Col.G, O.Col.B, T.Frames * 10.f + FMath::Min(1.f, O.Alpha), O.Heat, O.Stretch / Slow, O.Floor, O.bAdd ? 1.f : O.bThin ? -1.f : 0.f };
	// the card itself moves in the shader; the graphics card still wants to know roughly where it is, or it skips it
	Cards->UpdateInstanceTransform(Next, FTransform(FQuat::Identity, P, FVector(14.f)), true, false, true);
	Cards->SetCustomData(Next, MakeArrayView(D, Nf), true);
	Next = (Next + 1) % MaxCards;
}

void ABSFx::Light(const FVector& At, float Lumens, float Radius, float Life)
{
	Lamp->SetWorldLocation(At);
	Lamp->SetAttenuationRadius(Radius);
	Lamp->SetLightColor(FLinearColor(1.f, 0.78f, 0.5f));
	LampK = Lumens * Gain;
	LampT = LampLife = Life;
}

void ABSFx::Tick(float Dt)
{
	Super::Tick(Dt);
	Dt *= Slow;
	LampT = FMath::Max(0.f, LampT - Dt);
	Lamp->SetIntensity(LampK * FMath::Square(LampT / LampLife));
	for (int32 I = 0; I < Shells.Num(); ++I)
	{
		FCase& C = Shells[I];
		if (C.bRest)
		{
			continue;
		}
		C.T += Dt;
		C.V.Z -= 981.f * Dt;
		FHitResult H;
		if (GetWorld()->LineTraceSingleByChannel(H, C.P, C.P + C.V * Dt + FVector(0.f, 0.f, -1.f), ECC_Visibility))
		{
			if (C.V.Size() > 90.f && C.T < 2.f)
			{
				C.V = (C.V - 2.f * (C.V | H.ImpactNormal) * H.ImpactNormal) * 0.35f;
				C.S = C.S * 0.5f;
				C.P = H.ImpactPoint + H.ImpactNormal * 1.f;
				if (UBSAssets* As = UBSAssets::Get(this))
				{
					As->Play(this, TEXT("imp_case"), C.P, 0.25f, false, 900.f);
				}
			}
			else
			{
				C.bRest = true;
				C.P = H.ImpactPoint + H.ImpactNormal * 0.6f;
				C.R.Pitch = 90.f;
			}
		}
		else
		{
			C.P += C.V * Dt;
			C.R += C.S * Dt;
		}
		// your own leaves a gun that is drawn small, and grows to its true size on the way
		C.K = FMath::Min(1.f, C.K + Dt * 1.1f);
		Cases[C.Kind]->UpdateInstanceTransform(I, FTransform(C.R, C.P, FVector(C.K)), true, false, true);
	}
}

void ABSFx::Case(const FVector& At, const FVector& V, int32 Gun, bool bOwn, const FVector& Bore)
{
	FCase& C = Shells[NextCase];
	const int32 Kind = BSGuns::List[Gun].bSniper ? 1 : BSGuns::List[Gun].Slot == 2 ? 2 : 0;
	if (C.Kind != Kind) { Cases[C.Kind]->UpdateInstanceTransform(NextCase, FTransform(FQuat::Identity, FVector(0.f, 0.f, -5000.f), FVector(0.001f)), true, false, true); }
	C.Kind = Kind;
	C.K = bOwn ? 0.3f : 1.f;
	NextCase = (NextCase + 1) % MaxCases;
	C.P = At;
	const float Loose = bOwn ? 6.f : 25.f;
	C.V = V + FVector(J(Loose), J(Loose), J(Loose));
	// it comes out lying along the barrel, mouth to the front, and is flipped round by the edge of the port
	const FRotator Along = Bore.IsNearlyZero() ? FRotator(R(0.f, 360.f), R(0.f, 360.f), 0.f) : Bore.Rotation();
	C.R = Bore.IsNearlyZero() ? Along : FRotator(Along.Pitch - 90.f + J(5.f), Along.Yaw + J(6.f), 0.f);
	C.S = Bore.IsNearlyZero() ? FRotator(R(400.f, 1200.f), J(600.f), 0.f) : FRotator(R(120.f, 420.f), (FMath::RandBool() ? 1.f : -1.f) * R(500.f, 900.f), 0.f);
	C.T = 0.f;
	C.bRest = false;
}

void ABSFx::Mark(const TCHAR* Material, const FVector& At, const FVector& Normal, float Size, float Life)
{
	UBSAssets* As = UBSAssets::Get(this);
	// which pictures of the sheet belong to a kind
	const FString Kind(Material);
	const int32 First = Kind == TEXT("M_HoleMetal") ? 4 : Kind == TEXT("M_HoleWood") ? 6 : Kind == TEXT("M_Blood") ? 8 : Kind == TEXT("M_Scorch") ? 12 : Kind == TEXT("M_Cut") ? 14 : 0;
	UMaterialInterface* M = As ? As->Material(FString::Printf(TEXT("MI_Mark_%d"), First + FMath::RandHelper(Kind == TEXT("M_Blood") || First == 0 ? 4 : 2))) : nullptr;
	if (!M)
	{
		return;
	}
	FRotator Rt = (-Normal).Rotation();
	Rt.Roll = First == 6 ? R(-4.f, 4.f) : R(0.f, 360.f); // splinters run with the boards
	if (UDecalComponent* D = UGameplayStatics::SpawnDecalAtLocation(this, M, FVector(First < 8 ? 3.f : FMath::Clamp(Size * 0.4f, 4.f, 40.f), Size * 0.5f, Size * 0.5f), At, Rt, bDry ? 0.7f : bKeep ? 0.f : Life))
	{
		D->SetFadeScreenSize(0.002f);
		if (bKeep && !bDry)
		{
			// Scars: marks stay, the oldest of a great many go
			Kept.Add(D);
			if (Kept.Num() > 700) { if (Kept[0].IsValid()) { Kept[0]->DestroyComponent(); } Kept.RemoveAt(0); }
		}
	}
}

void ABSFx::Rehearse(const FVector& Eye, const FVector& Look)
{
	UBSAssets* As = UBSAssets::Get(this);
	if (!As)
	{
		return;
	}
	const FVector P = Eye + Look * 420.f, Up(0.f, 0.f, 1.f);
	bDry = true; // whatever marks this leaves are gone before the screen clears
	Hit(P, -Look, 0); Hit(P, -Look, 1); Hit(P, -Look, 2);
	Blood(P, Look, true);
	Muzzle(P, Look, 0, false); Muzzle(P, Look, 0, true);
	Tracer(P, P + Look * 900.f);
	HeBlast(P); FlashPop(P); BigBlast(P); Shatter(P, 4, 0.7f);
	Case(P, Up * 100.f, BSGuns::AK); Case(P, Up * 100.f, BSGuns::AWP); Case(P, Up * 100.f, BSGuns::Deagle);
	Light(P, 4000.f, 900.f, 0.3f);
	const FVector Down(P.X, P.Y, P.Z);
	FHitResult H;
	const FVector At = GetWorld()->LineTraceSingleByChannel(H, Down, Down - Up * 900.f, ECC_Visibility) ? FVector(H.ImpactPoint) : Down;
	for (int32 I = 0; I <= 16; ++I)
	{
		if (UMaterialInterface* M = As->Material(I == 16 ? FString(TEXT("M_Crack")) : FString::Printf(TEXT("MI_Mark_%d"), I)))
		{
			if (UDecalComponent* D = UGameplayStatics::SpawnDecalAtLocation(this, M, FVector(20.f, 30.f, 30.f), At, FRotator(-90.f, I * 20.f, 0.f), 0.7f))
			{
				D->SetFadeScreenSize(0.0001f);
			}
		}
	}
	// a wisp of the smoke grenade's cloud, and the things that are thrown, dropped and planted
	AActor* Tray = GetWorld()->SpawnActor<AActor>();
	Tray->SetRootComponent(NewObject<USceneComponent>(Tray, TEXT("Root")));
	Tray->GetRootComponent()->RegisterComponent();
	UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(Tray);
	C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")));
	C->SetMaterial(0, As->Material(TEXT("M_Cloud")));
	C->SetCastShadow(false);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->NumCustomDataFloats = 6;
	C->SetTranslucentSortPriority(3);
	C->SetBoundsScale(6.f);
	C->RegisterComponent();
	C->AddInstance(FTransform(FRotator(90.f, 0.f, 0.f), P, FVector(1.f)), true);
	int32 K = 0;
	for (const TCHAR* N : { TEXT("P_smoke"), TEXT("P_he"), TEXT("P_flash"), TEXT("P_charge"), TEXT("TP_ak"), TEXT("TP_g3"), TEXT("TP_m4"), TEXT("TP_g36"), TEXT("TP_awp"), TEXT("TP_r700"), TEXT("TP_deagle"), TEXT("TP_karambit"), TEXT("TP_he"), TEXT("TP_flash"), TEXT("TP_nade") })
	{
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(Tray);
		M->SetStaticMesh(As->Mesh(N));
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetWorldLocation(P + FVector(0.f, 0.f, -120.f + 16.f * K++));
		M->RegisterComponent();
	}
	Tray->SetLifeSpan(0.8f);
	bDry = false;
}

// ---------------------------------------------------------------- recipes, in metres like the originals

void ABSFx::Hit(const FVector& At, const FVector& N, uint8 Kind, float Big)
{
	const FVector P = At + N * 4.f;
	Mark(Kind == 2 ? TEXT("M_HoleMetal") : Kind == 1 ? TEXT("M_HoleWood") : TEXT("M_HoleStone"), At, N, (Kind == 0 ? R(17.f, 25.f) : Kind == 2 ? R(13.f, 17.f) : R(20.f, 28.f)) * Big);
	FHitResult H;
	const float Fl = (GetWorld()->LineTraceSingleByChannel(H, P + N * 25.f, P + N * 25.f - FVector(0.f, 0.f, 600.f), ECC_Visibility) ? H.ImpactPoint.Z : 0.f) / 100.f + 0.01f;
	auto Fly = [&](const TCHAR* T, int32 K, float V, float Life, float S, FOpt O)
	{
		O.Floor = Fl;
		for (int32 I = 0; I < K; ++I)
		{
			Puff(T, P, N * V * R(0.35f, 1.f) + FVector(J(V * 0.45f), J(V * 0.45f), J(V * 0.4f) + V * 0.22f), Life * R(0.6f, 1.2f), S * R(0.5f, 1.3f), S, O);
		}
	};
	FOpt O;
	if (Kind == 2)
	{
		O.Heat = 9.f; O.bAdd = true; O.Stretch = 0.7f; O.Gravity = 9.f; O.Drag = 2.2f; O.Rot = 0.001f;
		Fly(TEXT("streak"), 14, 8.5f, 0.4f, 0.028f, O);
		FOpt G; G.Heat = 2.4f; G.bAdd = true;
		Puff(TEXT("glow"), P, FVector::ZeroVector, 0.07f, 0.34f, 0.2f, G);
		FOpt D; D.Col = FLinearColor(0.32f, 0.31f, 0.3f); D.Alpha = 0.4f; D.bThin = true;
		Puff(TEXT("dust"), P, N * 0.7f + FVector(0.f, 0.f, 0.25f), 0.55f, 0.12f, 0.42f, D);
		return;
	}
	const bool bWood = Kind == 1;
	const FLinearColor Col = bWood ? FLinearColor(0.5f, 0.39f, 0.25f) : FLinearColor(0.55f, 0.5f, 0.42f);
	const FVector Up(0.f, 0.f, N.Z > 0.5f ? 1.5f : 0.35f);
	O.Col = Col; O.Alpha = bWood ? 0.75f : 1.f; O.Gravity = 0.35f; O.Drag = 3.f;
	Puff(TEXT("dust"), P, N * 1.5f + Up * 0.6f, R(0.75f, 1.15f), 0.34f, R(1.05f, 1.45f) * (bWood ? 0.65f : 1.f) * Big, O);
	O.Gravity = 0.f; O.Drag = 5.f;
	for (int32 I = 0; I < (bWood ? 1 : 2); ++I)
	{
		Puff(TEXT("dust"), P + N * 8.f, N * 4.f + Up + FVector(J(1.2f), J(1.2f), R(0.f, 1.f)), R(0.35f, 0.6f), 0.24f, (bWood ? 0.5f : 0.85f) * Big, O);
	}
	if (!bWood)
	{
		FOpt S; S.Col = Col; S.Alpha = 0.2f; S.Drag = 1.4f; S.bThin = true; S.Spin = J(0.3f);
		Puff(TEXT("smoke"), P, N * 0.35f + FVector(0.f, 0.f, 0.12f), R(1.4f, 2.1f), 0.3f, 1.15f * Big, S);
	}
	FOpt C; C.Col = bWood ? FLinearColor(0.62f, 0.45f, 0.27f) : Col * 0.85f; C.Gravity = 9.8f; C.Drag = 1.f; C.Spin = J(16.f);
	Fly(bWood ? TEXT("splint") : TEXT("chip"), bWood ? 8 : 9, bWood ? 4.f : 4.6f, 0.9f, bWood ? 0.07f : 0.045f, C);
}

void ABSFx::Blood(const FVector& P, const FVector& D, bool bHead)
{
	const float K = bHead ? 1.35f : 1.f;
	FOpt O; O.Col = FLinearColor(0.17f, 0.008f, 0.007f); O.Alpha = 0.95f; O.Drag = 4.f; O.bThin = true; O.Spin = J(1.f);
	for (int32 I = 0; I < 2; ++I)
	{
		Puff(TEXT("mist"), P, FVector(D.X * 1.4f + J(0.6f), D.Y * 1.4f + J(0.6f), D.Z + J(0.4f) + 0.2f), R(0.3f, 0.5f), 0.2f, 0.7f * K, O);
	}
	O.Alpha = 1.f; O.Gravity = 5.f; O.Drag = 2.f; O.bThin = false; O.Spin = 0.f;
	Puff(TEXT("drops"), P, FVector(D.X * 2.4f, D.Y * 2.4f, D.Z * 2.f + 0.6f), 0.42f, 0.22f, 0.85f * K, O);
	FOpt G; G.Col = FLinearColor(0.3f, 0.27f, 0.23f); G.Alpha = 0.4f; G.bThin = true;
	Puff(TEXT("dust"), P, D * -0.6f + FVector(0.f, 0.f, 0.3f), 0.4f, 0.08f, 0.34f, G);
	if (bHead || FMath::FRand() < 0.6f)
	{
		const FVector E = (D - FVector(0.f, 0.f, 0.12f)).GetSafeNormal();
		FHitResult H;
		if (GetWorld()->LineTraceSingleByChannel(H, P + E * 20.f, P + E * 360.f, ECC_Visibility))
		{
			Mark(TEXT("M_Blood"), H.ImpactPoint, H.ImpactNormal, R(40.f, 62.f) * K * (1.f - H.Distance / 1000.f));
		}
	}
}

void ABSFx::Muzzle(const FVector& P, const FVector& D, int32 Gun, bool bOwn)
{
	const FBSGun& G = BSGuns::List[Gun];
	const float S = G.bSniper ? 0.34f : G.bQuiet ? 0.07f : 0.25f, K = G.bQuiet ? 0.25f : 1.f;
	FOpt F; F.Heat = 5.f * K; F.bAdd = true;
	if (!bOwn) // your own flash hangs on the gun itself (UBSRig::Shoot)
	{
		Puff(TEXT("front"), P + D * 3.f, FVector::ZeroVector, 0.055f, S * R(0.8f, 1.15f), S * 1.2f, F);
	}
	if (!bOwn)
	{
		F.Stretch = 0.001f;
		Puff(TEXT("side"), P + D * S * 40.f, D * 0.02f, 0.05f, S * 1.25f, S * 1.4f, F);
		F.Stretch = 0.f; F.Heat = 0.8f;
		if (K > 0.5f)
		{
			Puff(TEXT("glow"), P, FVector::ZeroVector, 0.06f, S * 2.2f, S * 1.6f, F);
		}
	}
	FOpt O; O.Col = FLinearColor(0.62f, 0.61f, 0.6f); O.Alpha = G.bSniper ? 0.34f : bOwn ? 0.13f : 0.22f; O.Drag = 3.6f; O.bThin = true; O.Spin = J(0.8f);
	if (bOwn)
	{
		// small where it starts, because the gun is drawn close; it opens up as it drifts off
		for (int32 I = 0; I < (G.bSniper ? 4 : 1); ++I)
		{
			Puff(TEXT("smoke"), P + D * 3.f, FVector(D.X * R(1.2f, 2.6f) + J(0.12f), D.Y * R(1.2f, 2.6f) + J(0.12f), D.Z * 2.f + R(0.08f, 0.25f)), R(0.6f, 1.1f), 0.03f, G.bSniper ? 0.7f : 0.36f, O);
		}
		return;
	}
	for (int32 I = 0; I < (G.bSniper ? 3 : 1); ++I)
	{
		Puff(TEXT("dust"), P, FVector(D.X * R(1.5f, 3.f) + J(0.3f), D.Y * R(1.5f, 3.f) + J(0.3f), D.Z * 2.f + R(0.15f, 0.45f)), R(0.7f, 1.2f), 0.1f, G.bSniper ? 1.1f : 0.62f, O);
	}
}

void ABSFx::Wisp(const FVector& At, const FVector& V, float K)
{
	FOpt O; O.Col = FLinearColor(0.7f, 0.7f, 0.69f); O.Alpha = 0.075f * K; O.Drag = 1.2f; O.bThin = true; O.Spin = J(0.9f); O.Gravity = -0.12f;
	Puff(TEXT("smoke"), At, FVector(V.X / 100.f * 0.55f + J(0.03f), V.Y / 100.f * 0.55f + J(0.03f), R(0.1f, 0.18f)), R(0.7f, 1.1f), 0.012f, 0.11f, O);
}

void ABSFx::Tracer(const FVector& From, const FVector& B, bool bOwn)
{
	const FVector D = (B - From).GetSafeNormal(), A = bOwn ? From + D * 150.f : From; // the gun itself draws the first part of your own (UBSRig::Shoot)
	const float L = float(FVector::Dist(A, B)) / 100.f, V = 260.f, Len = FMath::Min(5.f, L * 0.4f);
	if (L < 3.f)
	{
		return;
	}
	// a line in the world, its tail at the muzzle in the first frame; a turn of exactly 0 tells the material to give it its width on screen
	const float S = bOwn ? 0.022f : 0.03f;
	FOpt O; O.Heat = bOwn ? 4.f : 4.5f; O.bAdd = true; O.Stretch = Len / S / V; O.Drag = 0.01f; O.Rot = 0.f;
	Puff(TEXT("streak"), A + D * Len * 50.f, D * V, FMath::Max(0.03f, (L - Len) / V), S, S, O);
}

void ABSFx::HeBlast(const FVector& C)
{
	const FLinearColor Dirt(0.42f, 0.37f, 0.3f);
	FHitResult H;
	const float Fl = (GetWorld()->LineTraceSingleByChannel(H, C, C - FVector(0.f, 0.f, 600.f), ECC_Visibility) ? H.ImpactPoint.Z : 0.f) / 100.f + 0.02f;
	const FVector G0(C.X, C.Y, Fl * 100.f + 20.f);
	FOpt G; G.Heat = 7.f; G.bAdd = true;
	Puff(TEXT("glow"), C, FVector::ZeroVector, 0.12f, 5.f, 8.f, G);
	G.Heat = 8.f;
	Puff(TEXT("front"), C + FVector(0.f, 0.f, 20.f), FVector::ZeroVector, 0.09f, 2.6f, 4.6f, G);
	for (int32 I = 0; I < 7; ++I)
	{
		FOpt O; O.Col = FLinearColor(0.2f, 0.18f, 0.16f); O.Heat = 2.1f; O.Drag = 3.f; O.Floor = Fl; O.Spin = J(0.4f);
		Puff(TEXT("fire"), C + FVector(0.f, 0.f, R(0.f, 30.f)), Around(R(2.f, 5.f), R(1.f, 4.f)), R(0.4f, 0.8f), 0.9f, R(2.f, 3.f), O);
	}
	for (int32 I = 0; I < 9; ++I)
	{
		FOpt O; O.Col = Dirt; O.Alpha = 0.75f; O.Floor = Fl; O.Drag = 2.4f; O.Late = R(0.f, 0.06f);
		Puff(TEXT("dust"), G0, Around(R(3.f, 9.f), R(0.4f, 2.4f)), R(1.2f, 2.4f), 0.6f, R(2.2f, 3.6f), O);
	}
	for (int32 I = 0; I < 4; ++I)
	{
		FOpt O; O.Col = FLinearColor(0.3f, 0.29f, 0.28f); O.Alpha = 0.5f; O.Drag = 1.f; O.Gravity = -0.1f; O.Late = R(0.08f, 0.3f); O.bThin = true; O.Spin = J(0.15f);
		Puff(TEXT("smoke"), C + FVector(J(70.f), J(70.f), R(20.f, 100.f)), FVector(J(0.6f), J(0.6f), R(0.5f, 1.4f)), R(2.4f, 4.f), 1.1f, R(2.8f, 4.f), O);
	}
	for (int32 I = 0; I < 46; ++I)
	{
		const float V = R(8.f, 26.f), E = R(-0.05f, 1.2f);
		FOpt O; O.Heat = 6.f; O.bAdd = true; O.Stretch = 0.5f; O.Gravity = 9.8f; O.Drag = 1.4f; O.Floor = Fl;
		Puff(TEXT("streak"), C, Around(FMath::Cos(E) * V, FMath::Sin(E) * V), R(0.2f, 0.7f), 0.022f, 0.012f, O);
	}
	for (int32 I = 0; I < 18; ++I)
	{
		const float V = R(3.f, 10.f), E = R(0.4f, 1.4f), S = R(0.03f, 0.08f);
		FOpt O; O.Col = FLinearColor(0.16f, 0.14f, 0.12f); O.Gravity = 9.8f; O.Drag = 0.6f; O.Spin = J(14.f); O.Floor = Fl + 0.02f;
		Puff(TEXT("chip"), C, Around(FMath::Cos(E) * V, FMath::Sin(E) * V), R(0.8f, 1.6f), S, S, O);
	}
	Mark(TEXT("M_Scorch"), FVector(C.X, C.Y, Fl * 100.f), FVector::UpVector, 230.f);
	Light(C, 3500.f, 1500.f, 0.14f);
}

void ABSFx::FlashPop(const FVector& C)
{
	FOpt G; G.Heat = 7.f; G.bAdd = true;
	Puff(TEXT("glow"), C, FVector::ZeroVector, 0.12f, 2.6f, 5.f, G);
	G.Heat = 8.f;
	Puff(TEXT("front"), C, FVector::ZeroVector, 0.08f, 1.4f, 2.4f, G);
	for (int32 I = 0; I < 26; ++I)
	{
		const float V = R(3.f, 12.f), E = R(-0.3f, 1.3f);
		FOpt O; O.Heat = 6.f; O.bAdd = true; O.Stretch = 0.5f; O.Gravity = 9.f; O.Drag = 2.f; O.Floor = 0.01f;
		Puff(TEXT("streak"), C, Around(FMath::Cos(E) * V, FMath::Sin(E) * V), R(0.25f, 0.7f), 0.016f, 0.01f, O);
	}
	for (int32 I = 0; I < 5; ++I)
	{
		FOpt O; O.Col = FLinearColor(0.75f, 0.74f, 0.72f); O.Alpha = 0.5f; O.bThin = true;
		Puff(TEXT("dust"), C, FVector(J(1.6f), J(1.6f), R(0.2f, 1.3f)), R(1.2f, 2.2f), 0.4f, R(1.4f, 2.2f), O);
	}
	Light(C, 14000.f, 3000.f, 0.14f);
}

void ABSFx::BigBlast(const FVector& C)
{
	const float Fl = 0.02f;
	const FLinearColor Dirt(0.42f, 0.37f, 0.3f);
	FOpt G; G.Heat = 7.f; G.bAdd = true;
	Puff(TEXT("glow"), C, FVector::ZeroVector, 0.16f, 9.f, 16.f, G);
	G.Heat = 8.f;
	Puff(TEXT("front"), C + FVector(0.f, 0.f, 40.f), FVector::ZeroVector, 0.12f, 5.f, 10.f, G);
	for (int32 I = 0; I < 13; ++I)
	{
		const bool bUp = I < 4;
		FOpt O; O.Col = FLinearColor(0.16f, 0.145f, 0.13f); O.Heat = 2.2f; O.Drag = 2.3f; O.Gravity = -0.5f; O.Floor = Fl; O.Spin = J(0.3f);
		Puff(TEXT("fire"), C + FVector(J(60.f), J(60.f), R(0.f, 80.f)), bUp ? FVector(J(2.f), J(2.f), R(6.f, 12.f)) : Around(R(3.f, 9.f), R(1.f, 5.f)), R(1.5f, 2.5f), R(2.4f, 3.6f), R(6.5f, 9.5f), O);
	}
	for (int32 I = 0; I < 14; ++I)
	{
		FOpt O; O.Col = Dirt; O.Alpha = 0.8f; O.Floor = Fl; O.Drag = 1.9f; O.Late = R(0.f, 0.1f);
		Puff(TEXT("dust"), FVector(C.X, C.Y, 50.f), Around(R(4.f, 15.f), R(0.4f, 2.6f)), R(2.f, 3.6f), 1.2f, R(5.f, 8.f), O);
	}
	for (int32 I = 0; I < 9; ++I)
	{
		FOpt O; O.Col = FLinearColor(0.13f, 0.125f, 0.12f); O.Alpha = 0.62f; O.Drag = 0.7f; O.Gravity = -0.12f; O.Late = R(0.45f, 1.1f); O.bThin = true; O.Spin = J(0.12f);
		Puff(TEXT("smoke"), C + FVector(J(240.f), J(240.f), R(50.f, 300.f)), FVector(J(1.f), J(1.f), R(1.f, 2.8f)), R(6.f, 10.f), R(3.f, 5.f), R(8.f, 12.f), O);
	}
	for (int32 I = 0; I < 90; ++I)
	{
		const float V = R(6.f, 26.f), E = R(0.15f, 1.35f);
		FOpt O; O.Heat = 6.f; O.bAdd = true; O.Stretch = 0.4f; O.Gravity = 9.8f; O.Drag = 0.7f; O.Floor = Fl;
		Puff(TEXT("streak"), C, Around(FMath::Cos(E) * V, FMath::Sin(E) * V), R(0.5f, 1.7f), 0.035f, 0.02f, O);
	}
	for (int32 I = 0; I < 60; ++I)
	{
		const float V = R(4.f, 17.f), E = R(0.4f, 1.4f), S = R(0.06f, 0.2f);
		FOpt O; O.Col = FLinearColor(0.13f, 0.115f, 0.1f); O.Gravity = 9.8f; O.Drag = 0.45f; O.Spin = J(14.f); O.Floor = Fl + 0.03f;
		Puff(I % 3 ? TEXT("chip") : TEXT("splint"), C, Around(FMath::Cos(E) * V, FMath::Sin(E) * V), R(1.4f, 3.f), S, S, O);
	}
	Mark(TEXT("M_Scorch"), FVector(C.X, C.Y, 2.f), FVector::UpVector, 750.f, 120.f);
	Light(C + FVector(0.f, 0.f, 150.f), 11000.f, 4500.f, 0.5f);
}

void ABSFx::Shatter(const FVector& P, uint8 Kind, float Z)
{
	static const FLinearColor Cols[] = { FLinearColor(0.42f, 0.3f, 0.18f), FLinearColor(0.4f, 0.2f, 0.11f), FLinearColor(0.75f, 0.78f, 0.8f), FLinearColor(0.5f, 0.36f, 0.2f), FLinearColor(0.72f, 0.82f, 0.85f) };
	FHitResult H;
	const float Fl = (GetWorld()->LineTraceSingleByChannel(H, P, P - FVector(0.f, 0.f, 700.f), ECC_Visibility) ? H.ImpactPoint.Z : 0.f) / 100.f + 0.02f;
	const int32 N = Kind == 4 ? 22 : 16;
	for (int32 I = 0; I < N; ++I)
	{
		FOpt O;
		O.Col = Cols[Kind] * R(0.7f, 1.2f);
		O.Gravity = 9.8f;
		O.Drag = 0.8f;
		O.Spin = J(14.f);
		O.Floor = Fl;
		const float S = (Kind == 4 || Kind == 2 ? R(0.02f, 0.06f) : R(0.05f, 0.14f)) * FMath::Clamp(Z, 0.6f, 1.6f);
		Puff(Kind == 3 || Kind == 0 ? TEXT("splint") : TEXT("chip"), P + FVector(J(25.f), J(25.f), J(25.f)) * Z, Around(R(0.5f, 3.2f), R(0.3f, 3.f)), R(0.8f, 1.7f), S, S, O);
	}
	FOpt D;
	D.Col = Cols[Kind];
	D.Alpha = Kind == 4 ? 0.2f : 0.5f;
	D.bThin = true;
	for (int32 I = 0; I < 3; ++I)
	{
		Puff(TEXT("dust"), P, FVector(J(0.9f), J(0.9f), R(0.1f, 0.8f)), R(0.7f, 1.3f), 0.25f * Z, R(0.8f, 1.3f) * Z, D);
	}
	if (Kind == 2)
	{
		FOpt O;
		O.Heat = 7.f;
		O.bAdd = true;
		O.Stretch = 0.6f;
		O.Gravity = 9.f;
		O.Floor = Fl;
		for (int32 I = 0; I < 12; ++I)
		{
			Puff(TEXT("streak"), P, Around(R(1.f, 5.f), R(-0.5f, 3.f)), R(0.25f, 0.6f), 0.02f, 0.012f, O);
		}
	}
}
