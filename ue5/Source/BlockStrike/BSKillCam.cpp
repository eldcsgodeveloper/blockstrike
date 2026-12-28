#include "BSKillCam.h"
#include "BSWorld.h"
#include "BSNade.h"
#include "BSAnim.h"
#include "BSAssets.h"
#include "BSCharacter.h"
#include "BSFx.h"
#include "BSGame.h"
#include "BSGuns.h"
#include "BSProfile.h"
#include "BSRig.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

ABSPuppet::ABSPuppet()
{
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	Body = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Root);
	Body->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetOwnerNoSee(true);
	Gun = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Gun"));
	Gun->SetupAttachment(Body);
	Gun->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Gun->SetOwnerNoSee(true);
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Root);
	Camera->SetFieldOfView(102.5f);
	Camera->bEnableFirstPersonFieldOfView = true;
	Camera->FirstPersonFieldOfView = 91.5f;
	Camera->bEnableFirstPersonScale = true;
	Camera->FirstPersonScale = 0.28f; // small and close to the eye, so the longest barrel ends inside the soldier and not in the wall
	Rig = CreateDefaultSubobject<UBSRig>(TEXT("Rig"));
	Rig->SetupAttachment(Camera);
	Rig->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
}

void ABSPuppet::Set(const FBSMan& M, const FVector& V, float Dt, bool bEyes)
{
	UBSAssets* As = UBSAssets::Get(this);
	if (!As)
	{
		return;
	}
	if (!Body->GetSkeletalMeshAsset())
	{
		Body->SetSkeletalMesh(As->Soldier(M.Team == 1));
		Body->SetAnimInstanceClass(UBSAnim::StaticClass());
		Gun->AttachToComponent(Body, FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("RightHand"));
	}
	const FBSGun& G = BSGuns::List[FMath::Min<int32>(M.Held, BSGuns::Num - 1)];
	SetActorLocationAndRotation(M.P, FRotator(0.f, M.Look.Yaw, 0.f));
	if (Held != M.Held)
	{
		Held = M.Held;
		Gun->SetStaticMesh(As->Mesh(FString(TEXT("TP_")) + G.Key));
		As->Paint(Gun, M.Finish, G.Key);
		const ABSCharacter* Who_ = M.Who.Get();
		const ABSPlayerState* Ps = Who_ ? Who_->GetPlayerState<ABSPlayerState>() : nullptr;
		const TArray<FString> Four = Ps && !M.Finish.IsEmpty() == !Ps->Finish(UBSProfile::WeaponKey(Held)).IsEmpty() ? Ps->Sticks(UBSProfile::WeaponKey(Held)) : TArray<FString>();
		As->Stick(Gun, Four);
		if (bEyes)
		{
			Rig->Hold(Held, M.Team == 1);
			Rig->Paint(M.Finish);
			Rig->Stick(Four);
		}
	}
	Eye = FMath::FInterpTo(Eye, M.bCrouch ? 118.f : 172.f, Dt, 12.f);
	Camera->SetRelativeLocation(FVector(0.f, 0.f, Eye));
	Camera->SetWorldRotation(M.Look);
	Camera->SetFieldOfView(M.Scope == 1 ? 54.f : M.Scope == 2 ? 21.2f : As->FovWide());
	Rig->Show(bEyes && !M.Scope);
	if (bEyes)
	{
		Rig->Step(Dt);
		Rig->SetRelativeLocationAndRotation(Rig->Push, Rig->Twist.Quaternion() * FRotator(0.f, 90.f, 0.f).Quaternion());
	}
	if (Shots >= 0 && Shots != M.Shots && G.Slot < 3)
	{
		const FVector O = Camera->GetComponentLocation(), Fw = M.Look.Vector();
		if (ABSFx* Fx = ABSFx::Get(this))
		{
			FHitResult H;
			const FVector End = GetWorld()->LineTraceSingleByChannel(H, O, O + Fw * 9000.f, ECC_Visibility) ? FVector(H.ImpactPoint) : O + Fw * 9000.f;
			FVector At = O + Fw * 40.f - FVector(0.f, 0.f, 9.f), Bore = Fw;
			if (const FBSPort* Pt = bEyes ? nullptr : UBSRig::Ports(M.Held, false))
			{
				At = Gun->GetComponentTransform().TransformPosition(Pt->Tip);
			}
			else if (bEyes && !M.Scope)
			{
				Rig->Where(Camera, false, At, Bore);
				Rig->Shoot(Camera, End - O);
			}
			Fx->Muzzle(At, Bore, M.Held, bEyes);
			Fx->Tracer(At, End, bEyes);
		}
		if (UBSAnim* Kicked = Cast<UBSAnim>(Body->GetAnimInstance()))
		{
			Kicked->Shot();
		}
		As->Play(this, FString(bEyes ? TEXT("own_") : TEXT("near_")) + G.Snd, O, 0.8f, bEyes, 9000.f);
		if (bEyes && G.bSniper)
		{
			Rig->Play(TEXT("fire"));
		}
	}
	Shots = M.Shots;
	UBSAnim* An = Cast<UBSAnim>(Body->GetAnimInstance());
	if (!An)
	{
		return;
	}
	if (M.bDead)
	{
		if (!bDown)
		{
			bDown = true;
			An->Fall(As->Clip(M.Team == 1, TEXT("dGut")));
		}
		// nobody is loose on the tape: the stagger runs into a recorded fall
		const float T0 = DownT;
		DownT += Dt;
		if (T0 < 0.34f && DownT >= 0.34f) { An->Fall(As->Clip(M.Team == 1, TEXT("dieF")), 0.42f); }
		return;
	}
	if (M.bGround && V.Size2D() > 380.f && (StepT -= Dt) <= 0.f)
	{
		StepT = 0.36f;
		const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
		const TSharedPtr<FBSMap> Mp = Gs ? Gs->Map() : nullptr;
		As->Play(this, TEXT("foot_") + (Mp.IsValid() ? Mp->Ground(M.P) : FString(TEXT("stone"))), M.P, bEyes ? 0.24f : 0.75f, bEyes, 2600.f);
	}
	const APlayerController* Pc = GetWorld()->GetFirstPlayerController();
	const bool bFog = !bEyes && Pc && Pc->PlayerCameraManager && ABSSmoke::Veils(GetWorld(), Pc->PlayerCameraManager->GetCameraLocation(), M.P + FVector(0.f, 0.f, 90.f), 85.f);
	Body->SetHiddenInGame(bFog);
	Gun->SetHiddenInGame(bFog);
	ReloadT = M.bReload ? ReloadT + Dt : 0.f;
	FBSMotion X;
	X.bCT = M.Team == 1; X.bGround = M.bGround; X.bCrouch = M.bCrouch; X.bBusy = M.bBusy;
	BusyT = M.bBusy ? BusyT + Dt : 0.f;
	X.Busy = BusyT; X.bPlant = M.Team == 0;
	X.Pitch = float(FRotator::NormalizeAxis(M.Look.Pitch)); X.Yaw = float(M.Look.Yaw);
	X.Vel = V;
	X.Daze = M.Daze;
	X.Item = FMath::Min<int32>(M.Held, BSGuns::Num - 1);
	X.Reload = M.bReload && G.Reload > 0.f ? FMath::Min(1.f, ReloadT / G.Reload) : -1.f;
	An->Drive(As, X, Dt);
	// with both hands at work the rifle lies beside him, as it does in the match; otherwise it would stick through the bomb
	Laid = FMath::Clamp(Laid + (M.bBusy && BusyT > 0.22f ? Dt / 0.3f : -Dt / 0.22f), 0.f, 1.f);
	if (Laid > 0.f)
	{
		static const FQuat In = FRotationMatrix::MakeFromXZ(FVector(0.008f, 0.565f, 0.825f), FVector(0.012f, 0.825f, -0.566f)).ToQuat();
		const FVector Fw = GetActorForwardVector(), Rt = GetActorRightVector();
		const FQuat Flat = FRotationMatrix::MakeFromXZ(Fw * 0.94f + Rt * 0.34f, Rt * 0.94f - Fw * 0.34f + FVector(0.f, 0.f, 0.12f)).ToQuat() * In.Inverse();
		const FTransform Hand = Body->GetSocketTransform(TEXT("RightHand"));
		const float K = Laid * Laid * (3.f - 2.f * Laid);
		Gun->SetWorldLocationAndRotation(FMath::Lerp(Hand.GetLocation(), M.P + Rt * 44.f - Fw * 6.f + FVector(0.f, 0.f, 4.f), double(K)), FQuat::Slerp(Hand.GetRotation(), Flat, K));
		bLaid = true;
	}
	else if (bLaid)
	{
		bLaid = false;
		Gun->SetRelativeTransform(FTransform::Identity);
	}
	Gun->SetVisibility(!bBare);
}

// ---------------------------------------------------------------- the tape

ABSKillCam::ABSKillCam()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
}

ABSKillCam* ABSKillCam::Get(const UObject* Context)
{
	UWorld* W = Context ? Context->GetWorld() : nullptr;
	if (!W || W->bIsTearingDown || W->GetNetMode() == NM_DedicatedServer)
	{
		return nullptr;
	}
	for (TActorIterator<ABSKillCam> It(W); It; ++It)
	{
		return *It;
	}
	return W->SpawnActor<ABSKillCam>();
}

void ABSKillCam::Note(ENote What, const FVector& P, ABSCharacter* By, bool bHead)
{
	if (!bOn) { Events.Add({ float(GetWorld()->GetTimeSeconds()), What, P, By, bHead }); }
}

void ABSKillCam::Kill(ABSCharacter* By, ABSCharacter* Victim)
{
	if (!By || !Victim || By == Victim || bOn)
	{
		return;
	}
	Star = By;
	LastKill = GetWorld()->GetTimeSeconds();
	const APlayerState* S = By->GetPlayerState();
	Killer = S ? S->GetPlayerName() : FString();
	KillerTeam = By->Team;
}

void ABSKillCam::Play()
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (bOn || !Star.IsValid() || Now - LastKill > 1.5f || Tape.Num() < 20)
	{
		return;
	}
	bWait = true;
	WaitT = 0.9f;
}

void ABSKillCam::Stop()
{
	bOn = false;
	for (const auto& P : Men)
	{
		if (P.Value.IsValid())
		{
			P.Value->Destroy();
		}
		if (P.Key.IsValid())
		{
			P.Key->SetActorHiddenInGame(false);
		}
	}
	Men.Reset();
	APlayerController* Pc = GetWorld()->GetFirstPlayerController();
	if (Pc && (!Pc->GetViewTarget() || Pc->GetViewTarget()->IsA<ABSPuppet>() || Pc->GetViewTarget() == Pc))
	{
		AActor* To = Pc->GetPawn() ? static_cast<AActor*>(Pc->GetPawn()) : Before.Get();
		if (To)
		{
			Pc->SetViewTarget(To);
		}
	}
	Tape.Reset();
	Events.Reset();
	Scope = 0;
	Glare = Mark = 0.f;
}

void ABSKillCam::Tick(float Dt)
{
	Super::Tick(Dt);
	const float Now = GetWorld()->GetTimeSeconds();
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	APlayerController* Pc = GetWorld()->GetFirstPlayerController();
	if (!Gs || !Pc)
	{
		return;
	}
	if (!bOn)
	{
		if (Now >= NextSnap)
		{
			NextSnap = Now + 0.05f;
			FSnap& S = Tape.AddDefaulted_GetRef();
			S.T = Now;
			for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
			{
				FBSMan& M = S.Men.AddDefaulted_GetRef();
				M.Who = *It;
				M.P = It->GetActorLocation() - FVector(0.f, 0.f, It->GetSimpleCollisionHalfHeight());
				M.Look = It->LookRot();
				M.Held = It->Held;
				M.Team = It->Team;
				M.Shots = It->ShotCount;
				M.Scope = uint8(It->Scope);
				M.Glare = It->Glare(); M.Daze = It->Dazed();
				M.bCrouch = It->IsCrouched(); M.bBusy = It->UseSince > 0.f;
				M.bDead = It->bDead;
				M.bGround = It->GetCharacterMovement()->IsMovingOnGround();
				M.bReload = It->bReloading;
				M.Finish = It->Wears(It->Held);
			}
			while (Tape.Num() && Now - Tape[0].T > 7.f)
			{
				Tape.RemoveAt(0);
			}
			while (Events.Num() && Now - Events[0].T > 7.f)
			{
				Events.RemoveAt(0);
			}
		}
		if (bWait)
		{
			WaitT -= Dt;
			if (WaitT <= 0.f)
			{
				bWait = false;
				bOn = true;
				At = FMath::Max(LastKill - 2.6f, Tape.Num() ? Tape[0].T : 0.f);
				Until = LastKill + 0.7f;
				Before = Pc->GetViewTarget();
			}
		}
		return;
	}
	const float From = At;
	At += Dt;
	Mark = FMath::Max(0.f, Mark - Dt);
	for (const FEvent& E : Events)
	{
		if (E.T <= From || E.T > At) { continue; }
		UBSAssets* As = UBSAssets::Get(this);
		ABSFx* Fx = ABSFx::Get(this);
		if (!As || !Fx) { break; }
		if (E.What == Hit)
		{
			Fx->Blood(E.At, E.By.IsValid() ? (E.At - E.By->GetActorLocation()).GetSafeNormal() : FVector::ForwardVector, E.bHead);
			if (E.By == Star) { Mark = 0.2f; bMarkHead = E.bHead; As->Play(this, E.bHead ? TEXT("body_head") : TEXT("body_hit"), FVector::ZeroVector, E.bHead ? 0.8f : 0.4f, true); }
		}
		else if (E.What == Pop) { Fx->FlashPop(E.At); As->Play(this, TEXT("big_flash"), E.At, 0.9f, false, 8000.f); }
		else if (E.What == He) { Fx->HeBlast(E.At); As->Play(this, TEXT("big_he"), E.At, 0.9f, false, 9000.f); }
		else { As->Play(this, TEXT("nade_smoke"), E.At, 0.8f, false, 3000.f); }
	}
	if (At >= Until || !Star.IsValid() || Gs->Phase == EBSPhase::Freeze || Tape.Num() < 2)
	{
		Stop();
		return;
	}
	int32 I = 0;
	while (I + 2 < Tape.Num() && Tape[I + 1].T <= At)
	{
		++I;
	}
	const FSnap& A = Tape[I];
	const FSnap& B = Tape[I + 1];
	const float K = FMath::Clamp((At - A.T) / FMath::Max(B.T - A.T, 0.001f), 0.f, 1.f);
	for (const FBSMan& M : A.Men)
	{
		if (!M.Who.IsValid())
		{
			continue;
		}
		const FBSMan* N = B.Men.FindByPredicate([&M](const FBSMan& Q) { return Q.Who == M.Who; });
		TWeakObjectPtr<ABSPuppet>& P = Men.FindOrAdd(M.Who);
		if (!P.IsValid())
		{
			P = GetWorld()->SpawnActor<ABSPuppet>();
			M.Who->SetActorHiddenInGame(true);
		}
		FBSMan Now_ = M;
		FVector V = FVector::ZeroVector;
		if (N)
		{
			V = (N->P - M.P) / FMath::Max(B.T - A.T, 0.001f);
			Now_.P = FMath::Lerp(M.P, N->P, K);
			Now_.Look = FQuat::Slerp(M.Look.Quaternion(), N->Look.Quaternion(), K).Rotator();
			Now_.Shots = K > 0.5f ? N->Shots : M.Shots;
		}
		const bool bEyes = M.Who == Star;
		if (bEyes) { Scope = M.Scope; Glare = N ? FMath::Lerp(M.Glare, N->Glare, K) : M.Glare; }
		P->Set(Now_, V, Dt, bEyes);
		if (bEyes && Pc->GetViewTarget() != P.Get())
		{
			Pc->SetViewTarget(P.Get());
		}
	}
}
