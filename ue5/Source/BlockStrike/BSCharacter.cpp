#include "BSCharacter.h"
#include "BSHits.h"
#include "BSAnim.h"
#include "BSAssets.h"
#include "BSFx.h"
#include "BSGame.h"
#include "BSMovement.h"
#include "BSNade.h"
#include "BSProfile.h"
#include "BSRig.h"
#include "BSKillCam.h"
#include "BSWorld.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "BSBody.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"

ABSCharacter::ABSCharacter(const FObjectInitializer& Init)
	: Super(Init.SetDefaultSubobjectClass<UBSMovement>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;
	for (int32 I = 0; I < BSGuns::Num; ++I)
	{
		Mags[I] = BSGuns::List[I].Mag;
		Reserves[I] = BSGuns::List[I].Reserve;
	}
	bUseControllerRotationYaw = true;
	GetCapsuleComponent()->InitCapsuleSize(32.f, 90.f);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.f, 0.f, 82.f));
	Camera->bUsePawnControlRotation = false;
	Camera->SetFieldOfView(102.5f);
	Camera->bEnableFirstPersonFieldOfView = true;
	Camera->FirstPersonFieldOfView = 91.5f;
	Camera->bEnableFirstPersonScale = true;
	Camera->FirstPersonScale = 0.28f; // small and close to the eye, so the longest barrel ends inside the soldier and not in the wall

	View = CreateDefaultSubobject<USceneComponent>(TEXT("View"));
	View->SetupAttachment(Camera);

	Rig = CreateDefaultSubobject<UBSRig>(TEXT("Rig"));
	Rig->SetupAttachment(View);
	Rig->SetRelativeRotation(FRotator(0.f, 90.f, 0.f)); // the hands were recorded looking along -Y

	Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flash"));
	Flash->SetupAttachment(Camera);
	Flash->SetRelativeLocation(FVector(95.f, 14.f, -10.f));
	Flash->SetIntensity(0.f);
	Flash->SetLightColor(FLinearColor(1.f, 0.72f, 0.4f));
	Flash->SetAttenuationRadius(900.f);
	Flash->SetCastShadows(false);

	USkeletalMeshComponent* M = GetMesh();
	M->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -90.f), FRotator(0.f, -90.f, 0.f));
	M->SetOwnerNoSee(true);
	M->bCastHiddenShadow = true;
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones; // the host needs the bones for hits

	BodyGun = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyGun"));
	BodyGun->SetupAttachment(M);
	BodyGun->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyGun->SetOwnerNoSee(true);
	BodyGun->bCastHiddenShadow = true;

	Charge = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Charge"));
	Charge->SetupAttachment(GetCapsuleComponent());
	Charge->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Charge->SetVisibility(false);
}

void ABSCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABSCharacter, Team);
	DOREPLIFETIME(ABSCharacter, Health);
	DOREPLIFETIME(ABSCharacter, bDead);
	DOREPLIFETIME(ABSCharacter, bReloading);
	DOREPLIFETIME(ABSCharacter, DeathDir);
	DOREPLIFETIME(ABSCharacter, DeathAt);
	DOREPLIFETIME(ABSCharacter, DeathForce);
	DOREPLIFETIME(ABSCharacter, bHasBomb);
	DOREPLIFETIME(ABSCharacter, FoundGun);
	DOREPLIFETIME(ABSCharacter, Found);
	DOREPLIFETIME(ABSCharacter, UseSince);
	DOREPLIFETIME_CONDITION(ABSCharacter, Held, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(ABSCharacter, Zoomed, COND_SkipOwner);
}

void ABSCharacter::BeginPlay()
{
	Super::BeginPlay();
	Born = GetWorld()->GetTimeSeconds();
	Dress();
}

void ABSCharacter::ServerZoom_Implementation(uint8 Z)
{
	Zoomed = Z;
}

void ABSCharacter::SetTeam(uint8 T)
{
	Team = T;
	Dress();
}

void ABSCharacter::Dress()
{
	UBSAssets* As = UBSAssets::Get(this);
	if (!As || Team == 255)
	{
		return;
	}
	USkeletalMesh* Sk = As->Soldier(IsCT());
	if (Sk && GetMesh()->GetSkeletalMeshAsset() != Sk)
	{
		GetMesh()->SetSkeletalMesh(Sk);
		GetMesh()->SetAnimInstanceClass(UBSAnim::StaticClass());
		BodyGun->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("RightHand"));
		{ const FTransform In = BSInHand(Held); BodyGun->SetRelativeLocationAndRotation(In.GetLocation(), In.GetRotation()); }
	}
	ShowHeld();
}

void ABSCharacter::ShowHeld()
{
	UBSAssets* As = UBSAssets::Get(this);
	if (!As)
	{
		return;
	}
	GetCharacterMovement()->MaxWalkSpeed = Def().Speed * (1.f - 0.45f * Tag);
	GetCharacterMovement()->MaxWalkSpeedCrouched = Def().Speed * 0.34f;
	BodyGun->SetStaticMesh(As->Mesh(FString(TEXT("TP_")) + Def().Key));
	{ const FTransform In = BSInHand(Held); BodyGun->SetRelativeLocationAndRotation(In.GetLocation(), In.GetRotation()); }
	if (IsSeen() && Team != 255)
	{
		Rig->Hold(Held, IsCT());
		Rig->Play(TEXT("draw"));
	}
	else if (Team != 255 && !IsRunningDedicatedServer())
	{
		// everybody's hands are ready before anyone looks through his eyes, so changing to his view costs nothing
		Rig->Show(false);
		Rig->Hold(Held, IsCT());
	}
	Repaint();
	ThrowT = 0.f;
}

FString ABSCharacter::Wears(int32 Item) const
{
	const ABSPlayerState* S = GetPlayerState<ABSPlayerState>();
	return Item == FoundGun ? Found : S ? S->Finish(UBSProfile::WeaponKey(Item)) : FString();
}

void ABSCharacter::Repaint()
{
	UBSAssets* As = UBSAssets::Get(this);
	const ABSPlayerState* S = GetPlayerState<ABSPlayerState>();
	if (!As)
	{
		return;
	}
	const FString Id = Wears(Held);
	As->Paint(BodyGun, Id, Def().Key);
	Rig->Paint(Id);
	// a gun found on the ground brings its finish, not the stickers of whoever holds it
	const TArray<FString> Four = S && Held != FoundGun ? S->Sticks(UBSProfile::WeaponKey(Held)) : TArray<FString>();
	As->Stick(BodyGun, Four, 2600.f);
	Rig->Stick(Four);
	Rig->Glove(S ? S->Finish(TEXT("glove")) : FString());
}

void ABSCharacter::Equip(int32 G)
{
	if (bDead || G < 0 || G >= BSGuns::Num || G == Held || (BSGuns::List[G].Slot == 4 && Nades[G - BSGuns::HE] <= 0))
	{
		return;
	}
	if (ThrowT > 0.f)
	{
		LetGo(); // he clicked before he switched
	}
	if (HasAuthority())
	{
		bReloading = false;
		GetWorldTimerManager().ClearTimer(ReloadTimer);
	}
	if (Def().Slot != BSGuns::List[G].Slot && Def().Slot != 4)
	{
		LastSlot = Def().Slot;
	}
	Held = (uint8)G;
	bTap = false;
	ReloadLeft = 0.f;
	WantReload = -1.f;
	Shot = Smoke = 0.f;
	Scope = 0;
	bResume = false;
	const bool bFast = IsKnife() || IsNade();
	NextFire = GetWorld()->GetTimeSeconds() + (bFast ? 0.35f : 0.75f);
	ShowHeld();
	if (!HasAuthority())
	{
		ServerEquip((uint8)G);
	}
	UBSAssets* As = UBSAssets::Get(this);
	if (As && IsMine())
	{
		As->Play(this, !IsKnife() ? TEXT("ui_switch") : Held == BSGuns::Butterfly || Held == BSGuns::Flip || Held == BSGuns::Stiletto ? TEXT("foot_gear") : TEXT("blade_draw"), FVector::ZeroVector, 0.4f, true); // a folder has no sheath to scrape
		As->Play(this, TEXT("foot_gear"), FVector::ZeroVector, 0.3f, true);
	}
}

void ABSCharacter::ServerEquip_Implementation(uint8 G)
{
	if (G < BSGuns::Num && !bDead)
	{
		Held = G;
		bReloading = false;
		GetWorldTimerManager().ClearTimer(ReloadTimer);
		if (Def().Slot == 1)
		{
			Rifle = G;
		}
		ShowHeld();
	}
}

void ABSCharacter::EquipSlot(int32 Slot)
{
	if (Slot == 4)
	{
		// the next grenade that is left, smoke first
		const int32 Order[] = { BSGuns::Smoke, BSGuns::Flash, BSGuns::HE };
		int32 From = 0;
		for (int32 I = 0; I < 3; ++I)
		{
			if (Held == Order[I])
			{
				From = I + 1;
			}
		}
		for (int32 I = 0; I < 3; ++I)
		{
			const int32 K = Order[(From + I) % 3];
			if (Nades[K - BSGuns::HE] > 0)
			{
				Equip(K);
				return;
			}
		}
		return;
	}
	Equip(Slot == 1 ? Rifle : Slot == 2 ? int32(BSGuns::Deagle) : Slot == 3 ? Knife : Held);
}

void ABSCharacter::NextSlot(int32 Step)
{
	EquipSlot(Step == 0 ? LastSlot : (FMath::Min(Def().Slot, 3) - 1 + Step + 3) % 3 + 1);
}

void ABSCharacter::Inspect()
{
	if (!Rig->Busy() && ReloadLeft <= 0.f && Scope == 0)
	{
		Rig->Play(TEXT("inspect"));
	}
}

bool ABSCharacter::IsEnemy(const ABSCharacter* O) const
{
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	return O && O != this && (O->Team != Team || (Gs && Gs->Mode == EBSMode::Free));
}

bool ABSCharacter::IsSeen() const
{
	const APlayerController* Pc = GetWorld()->GetFirstPlayerController();
	return Pc && Pc->IsLocalController() && Pc->GetViewTarget() == this;
}

FRotator ABSCharacter::LookRot() const
{
	return Controller ? GetControlRotation() : GetBaseAimRotation();
}

void ABSCharacter::Aim()
{
	if (Rig->Clip() == TEXT("inspect") && !IsKnife()) { Rig->Stop(); }
	if (IsKnife())
	{
		Swing(true);
	}
	else if (IsNade())
	{
		StartThrow(true);
	}
	else if (Def().bSniper && !bDead)
	{
		if (bResume)
		{
			// the bolt is still being worked: this click only says that he doesn't want the scope back
			bResume = false;
			return;
		}
		if (ReloadLeft > 0.f || GetWorld()->GetTimeSeconds() < NextFire - (Rig->Clip() == TEXT("draw") ? 0.35f : 0.12f))
		{
			AimAt = GetWorld()->GetTimeSeconds(); // a click too early counts as soon as the gun is up
			return;
		}
		AimAt = -9.f;
		Rig->Stop();
		Scope = (Scope + 1) % 3;
		bResume = false;
		if (UBSAssets* As = UBSAssets::Get(this))
		{
			As->Play(this, TEXT("hand_zoom"), FVector::ZeroVector, 0.3f, true);
		}
	}
}

// ---------------------------------------------------------------- grenades

void ABSCharacter::StartThrow(bool bSoft)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (bDead || !IsNade() || ThrowT > 0.f || Now < NextFire || Nades[Held - BSGuns::HE] <= 0 || UseSince > 0.f)
	{
		return;
	}
	bSoftThrow = bSoft;
	ThrowT = 0.24f; // it leaves the hand at the top of the swing
	NextFire = Now + 0.75f;
	Rig->Play(bSoft ? TEXT("lob") : TEXT("throw"));
}

/** The grenade leaves the hand now. */
void ABSCharacter::LetGo()
{
	ThrowT = 0.f;
	if (!IsNade()) { return; }
	const FVector Fw = LookRot().Vector();
	const float Sp = bSoftThrow ? 800.f : Held == BSGuns::Smoke ? 2000.f : Held == BSGuns::HE ? 1850.f : 1700.f;
	const int32 Kind = Held;
	ServerThrow(uint8(Kind), EyePos() + Fw * 30.f, Fw * Sp + FVector(0.f, 0.f, 130.f) + GetVelocity() * 0.6f);
	if (!HasAuthority())
	{
		--Nades[Kind - BSGuns::HE];
	}
}

void ABSCharacter::ServerThrow_Implementation(uint8 Kind, FVector_NetQuantize10 At, FVector_NetQuantize10 V)
{
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	if (bDead || Kind < BSGuns::HE || Kind > BSGuns::Smoke || Nades[Kind - BSGuns::HE] <= 0 || !Gs || Gs->Phase == EBSPhase::Freeze || FVector::Dist(At, GetActorLocation()) > 350.f)
	{
		return;
	}
	--Nades[Kind - BSGuns::HE];
	MultiToss();
	ABSNade::Throw(this, Kind, At, FVector(V).GetClampedToMaxSize(2900.f));
}

void ABSCharacter::Blind(float S, float Peak)
{
	if (S > 0.05f && !bDead && (S * Peak > BlindLeft * BlindPeak || BlindLeft <= 0.f))
	{
		BlindLeft = BlindFull = S;
		BlindPeak = Peak;
	}
}

float ABSCharacter::FlashAmount(const FVector& At, float& Peak) const
{
	Peak = 0.f;
	if (bDead)
	{
		return 0.f;
	}
	const FVector E = EyePos(), To = At + FVector(0.f, 0.f, 10.f) - E;
	const float D = To.Size() / 100.f;
	FHitResult H;
	if (D > 32.f || ABSSmoke::Hides(GetWorld(), E, At))
	{
		return 0.f;
	}
	const float Near = FMath::Clamp(1.15f - D / 32.f, 0.1f, 1.f);
	if (GetWorld()->LineTraceSingleByChannel(H, E, At + FVector(0.f, 0.f, 10.f), ECC_Visibility))
	{
		// round the corner: the walls light up for a moment
		Peak = D < 14.f ? 0.22f * (1.f - D / 14.f) : 0.f;
		return Peak > 0.02f ? 0.5f : 0.f;
	}
	const float Dot = To.GetSafeNormal() | LookRot().Vector();
	Peak = Dot > 0.f ? 1.f : FMath::Lerp(0.34f, 0.6f, Near); // with his back to it: a white wash that goes quickly, never blind
	return Dot > 0.55f ? 4.6f * Near : Dot > 0.f ? 2.6f * Near : 0.7f + 0.7f * Near;
}

// ---------------------------------------------------------------- rifles on the ground

ABSDrop* ABSCharacter::DropNear() const
{
	ABSDrop* Best = nullptr;
	float Near = 170.f;
	for (TActorIterator<ABSDrop> It(GetWorld()); It; ++It)
	{
		const FVector To = It->GetActorLocation() - EyePos();
		const float Flat = To.Size2D();
		if (Flat < Near && FMath::Abs(It->GetActorLocation().Z - GetActorLocation().Z) < 160.f && (Flat < 80.f || (To.GetSafeNormal() | LookRot().Vector()) > 0.6f))
		{
			Near = Flat;
			Best = *It;
		}
	}
	return Best;
}

void ABSCharacter::Take(ABSDrop* D)
{
	if (D && !bDead)
	{
		ServerPick(D, (uint8)Rifle, (uint8)Mags[Rifle], (uint8)FMath::Min(Reserves[Rifle], 255));
	}
}

FVector ABSCharacter::Before(float Far) const
{
	const FVector At = GetActorLocation(), Fw = GetActorForwardVector();
	FHitResult H;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BSBefore), false, this);
	return At + Fw * (GetWorld()->LineTraceSingleByObjectType(H, At, At + Fw * (Far + 16.f), FCollisionObjectQueryParams(ECC_WorldStatic), Q) ? FMath::Max(0.f, float(H.Distance) - 16.f) : Far);
}

static void PutDown(ABSCharacter* By, uint8 Gun, uint8 Mag, uint8 Reserve)
{
	const FTransform Tm(FRotator(0.f, By->GetActorRotation().Yaw + 90.f, 0.f), By->Before(40.f));
	if (ABSDrop* D = By->GetWorld()->SpawnActorDeferred<ABSDrop>(ABSDrop::StaticClass(), Tm, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		D->Gun = Gun;
		D->Mag = Mag;
		D->Reserve = Reserve;
		D->Skin = By->Wears(Gun);
		D->FinishSpawning(Tm);
	}
}

void ABSCharacter::ServerPick_Implementation(ABSDrop* What, uint8 OldGun, uint8 OldMag, uint8 OldReserve)
{
	if (!IsValid(What) || bDead || OldGun >= BSGuns::Num || FVector::Dist(What->GetActorLocation(), GetActorLocation()) > 350.f)
	{
		return;
	}
	PutDown(this, OldGun, OldMag, OldReserve);
	FoundGun = What->Gun;
	Found = What->Skin;
	Repaint();
	if (!IsLocallyControlled() && What->Gun < BSGuns::Num)
	{
		Rifle = What->Gun;
		Mags[What->Gun] = What->Mag;
		Reserves[What->Gun] = What->Reserve;
	}
	ClientGive(What->Gun, What->Mag, What->Reserve);
	What->Destroy();
}

void ABSCharacter::ClientGive_Implementation(uint8 G, uint8 Mag, uint8 Reserve)
{
	if (G >= BSGuns::Num)
	{
		return;
	}
	Rifle = G;
	Mags[G] = Mag;
	Reserves[G] = Reserve;
	if (Held == G)
	{
		ShowHeld();
	}
	else
	{
		Equip(G);
	}
	if (UBSAssets* As = UBSAssets::Get(this))
	{
		As->Play(this, TEXT("ui_equip"), FVector::ZeroVector, 0.6f, true);
	}
}

void ABSCharacter::ServerDropRifle_Implementation(uint8 Mag, uint8 Reserve)
{
	if (BSGuns::List[FMath::Min<int32>(Rifle, BSGuns::Num - 1)].Slot == 1)
	{
		PutDown(this, (uint8)Rifle, Mag, Reserve);
	}
}

void ABSCharacter::ServerUse_Implementation(bool bOn)
{
	bWantUse = bOn;
}

void ABSCharacter::Swing(bool bHard)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (bDead || Now < NextFire || UseSince > 0.f)
	{
		return;
	}
	NextFire = Now + (bHard ? 1.f : 0.45f);
	Zip = FMath::Min(Zip + (bHard ? 0.5f : 0.2f), 1.2f);
	Rig->Play(bHard ? TEXT("stab") : ++SwingN % 2 ? TEXT("slash1") : TEXT("slash2"));
	UBSAssets* As = UBSAssets::Get(this);
	if (As)
	{
		As->Play(this, bHard ? TEXT("blade_heavy") : TEXT("blade_swish"), GetActorLocation(), bHard ? 0.55f : 0.4f, IsMine(), 1200.f);
	}
	const FVector O = EyePos(), D = LookRot().Vector();
	const float Reach = bHard ? 160.f : 190.f;
	FHitResult Hit;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BSKnife), true, this);
	const bool bWall = GetWorld()->LineTraceSingleByChannel(Hit, O, O + D * Reach, ECC_Visibility, Q);
	const float Max = bWall ? Hit.Distance : Reach;
	ABSCharacter* Victim = nullptr;
	float Closest = 60.f;
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
	{
		// of two men side by side, the one the blade points at
		const float Off = IsEnemy(*It) && !It->bDead ? float(FMath::PointDistToSegment(It->GetActorLocation() + FVector(0.f, 0.f, 25.f), O, O + D * Max)) : 1000.f;
		if (Off < Closest)
		{
			Closest = Off;
			Victim = *It;
		}
	}
	ServerFire(O, O + D * (Victim ? float(FVector::Dist(O, Victim->GetActorLocation())) : Max), Victim, bHard ? 5 : 4, 0);
	if (Victim && As)
	{
		HitMark = 0.18f;
		bHitHead = false;
		As->Play(this, TEXT("blade_stab"), FVector::ZeroVector, 0.5f, true);
	}
	else if (bWall && As)
	{
		As->Play(this, TEXT("blade_clink"), Hit.ImpactPoint, 0.6f, false, 1500.f);
		if (ABSFx* Fx = ABSFx::Get(this))
		{
			Fx->Mark(TEXT("M_Cut"), Hit.ImpactPoint, Hit.ImpactNormal, 24.f);
		}
	}
}

void ABSCharacter::MultiToss_Implementation()
{
	UBSAnim* An = Cast<UBSAnim>(GetMesh()->GetAnimInstance());
	UBSAssets* As = UBSAssets::Get(this);
	if (An && As && !bDead)
	{
		An->Toss(As->Clip(IsCT(), TEXT("throw")));
	}
}

void ABSCharacter::MultiSwing_Implementation()
{
	if (UBSAnim* An = Cast<UBSAnim>(GetMesh()->GetAnimInstance()))
	{
		An->Swing();
	}
	UBSAssets* As = UBSAssets::Get(this);
	if (As && !IsLocallyControlled())
	{
		As->Play(this, TEXT("blade_swish"), GetActorLocation(), 0.7f, false, 1200.f);
	}
}

FVector ABSCharacter::EyePos() const
{
	return IsSeen() ? Camera->GetComponentLocation() : GetActorLocation() + FVector(0.f, 0.f, (IsCrouched() ? 118.f : 172.f) - GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

void ABSCharacter::Pattern(float S, float& Pitch, float& Yaw) const
{
	Pitch = 9.5f * (1.f - FMath::Exp(-S / 4.2f)) * Def().PScale;
	// straight up at first, then off to the right and it stays there: the answer is always down, then down and to the left
	const float Off = FMath::SmoothStep(5.f, 16.f, S);
	Yaw = Def().YawAmp * Off * (1.f + 0.12f * FMath::Sin((S - 16.f) * 0.8f)) + 0.12f * FMath::Sin(S * 1.7f) * (1.f - Off) * FMath::Min(1.f, Def().PScale);
}

int32 ABSCharacter::RayHit(const FVector& O, const FVector& D, float Max, float& T) const
{
	return BSHits::Ray(GetMesh(), IsCT(), O, D, Max, T);
}

void ABSCharacter::StartReload()
{
	if (bDead || ReloadLeft > 0.f || Def().Slot > 2 || Mags[Held] >= Def().Mag || Reserves[Held] <= 0 || UseSince > 0.f)
	{
		WantReload = -1.f;
		return;
	}
	if (GetWorld()->GetTimeSeconds() < NextFire)
	{
		// asked while the action is still working or the gun still coming up: done as soon as it can be
		if (WantReload < 0.f) { WantReload = NextFire; }
		return;
	}
	WantReload = -1.f;
	ReloadLeft = Def().Reload;
	Scope = 0;
	bResume = false;
	Rig->Play(Mags[Held] > 0 ? TEXT("reload") : TEXT("reloade"));
	ServerReload();
	if (UBSAssets* As = UBSAssets::Get(this))
	{
		As->Play(this, FString(TEXT("hand_rel_")) + (Held == BSGuns::R700 ? TEXT("r700") : Def().Snd), GetActorLocation(), 0.8f, IsMine(), 1500.f);
	}
}

void ABSCharacter::ServerReload_Implementation()
{
	bReloading = true;
	GetWorldTimerManager().SetTimer(ReloadTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		bReloading = false;
		if (!IsLocallyControlled())
		{
			const int32 Take = FMath::Clamp(Def().Mag - Mags[Held], 0, FMath::Max(0, Reserves[Held]));
			Mags[Held] += Take;
			Reserves[Held] -= Take;
		}
	}), FMath::Max(0.05f, Def().Reload), false);
}

// ---------------------------------------------------------------- shooting

/** Follows a bullet through wood and sheet metal until something stops it. */
FBSPath ABSCharacter::Trace(const FVector& O, const FVector& D, float Max, int32 GunIx, bool bFindMen) const
{
	FBSPath P;
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	const TSharedPtr<FBSMap> Map = Gs ? Gs->Map() : nullptr;
	const FBSGun& G = BSGuns::List[GunIx];
	FVector At = O;
	float Left = Max;
	int32 Segs = 0, Last = -1;
	for (int32 Round = 0; Round < 8; ++Round)
	{
		FHitResult Hit;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(BSShot), true, this);
		P.bSolid = GetWorld()->LineTraceSingleByChannel(Hit, At, At + D * Left, ECC_Visibility, Q);
		float Best = P.bSolid ? Hit.Distance : Left;
		if (bFindMen)
		{
			for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
			{
				float T = 0.f;
				if (It->bDead || !IsEnemy(*It))
				{
					continue;
				}
				if (const int32 Part = It->RayHit(At, D, Best, T))
				{
					Best = T;
					P.Part = Part;
					P.Victim = *It;
				}
			}
		}
		P.End = At + D * Best;
		P.Normal = P.bSolid ? FVector(Hit.ImpactNormal) : FVector::UpVector;
		if (P.Victim || !P.bSolid || !Map.IsValid())
		{
			break;
		}
		const FVector In = P.End + D * 4.f;
		const int32 C = Map->Cell(In);
		const FBSMap::FPen* Pen = Map->Pen.Find(C);
		P.Kind = Pen ? (Pen->bMetal ? 2 : 1) : 0;
		if (!Pen)
		{
			// a door in a wall, a barrel or a shutter is what it looks like, whatever stands behind it
			const UStaticMeshComponent* Sm = Cast<UStaticMeshComponent>(Hit.GetComponent());
			const FString What = Sm && Sm->GetStaticMesh() ? Sm->GetStaticMesh()->GetName() : FString();
			auto Is = [&](std::initializer_list<const TCHAR*> L) { for (const TCHAR* W : L) { if (What.Contains(W)) { return true; } } return false; };
			P.Kind = Is({ TEXT("adoor"), TEXT("crate"), TEXT("pallet"), TEXT("wood"), TEXT("shutters"), TEXT("table") }) ? 1 : Is({ TEXT("container"), TEXT("barrel"), TEXT("vending"), TEXT("genset"), TEXT("tank"), TEXT("skip"), TEXT("locker"), TEXT("ladder"), TEXT("roller"), TEXT("box_a"), TEXT("electric"), TEXT("mill") }) ? 2 : 0;
		}
		if (!Pen || FMath::Abs(Hit.ImpactNormal.Z) > 0.7f || (C != Last && Segs >= (G.bSniper ? 2 : 1)))
		{
			break;
		}
		// the far side of this piece of cover: look back from behind it
		float Out = -1.f;
		for (float T = 5.f; T < 240.f; T += 5.f)
		{
			const FVector X = P.End + D * T;
			FHitResult Back;
			if (!Map->Pen.Contains(Map->Cell(X)) && !GetWorld()->LineTraceSingleByChannel(Back, X, X + D * 2.f, ECC_Visibility, Q))
			{
				Out = T;
				break;
			}
		}
		if (Out < 0.f)
		{
			break;
		}
		if (C != Last)
		{
			P.Power *= FMath::Min(0.92f, Pen->Keep * G.Pen);
			++Segs;
		}
		else
		{
			P.Power *= 0.95f;
		}
		const FVector Far = P.End + D * Out;
		P.Walls.Add({ P.End, P.Normal, Far, Pen->bMetal });
		Left -= Best + Out;
		At = Far;
		Last = C;
		if (P.Power < 0.15f || Left <= 0.f)
		{
			P.End = Far;
			P.bSolid = false;
			break;
		}
	}
	return P;
}

void ABSCharacter::HearShot(const FVector& At, float Own)
{
	UBSAssets* As = UBSAssets::Get(this);
	if (!As)
	{
		return;
	}
	const FString Snd = Def().Snd;
	// what the place gives back
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	const FVector Place = Gs && Gs->Built ? Gs->Built->Around(GetActorLocation()) : FVector(0.f, 0.f, 1.f);
	const double Clock = FPlatformTime::Seconds();
	const float Fast = Clock - TailAt < 0.16 ? 0.62f : 1.f; // in a burst the echoes run together
	TailAt = Clock;
	auto Tail = [&](float K, bool bFlat, float Reach)
	{
		static const TCHAR* Kinds[] = { TEXT("tail_room_"), TEXT("tail_alley_"), TEXT("tail_open_") };
		for (int32 I = 0; I < 3; ++I) { if (Place[I] > 0.12f) { As->Play(this, Kinds[I] + Snd, At, K * Fast * FMath::Sqrt(float(Place[I])), bFlat, Reach); } }
	};
	if (IsMine())
	{
		Tail(Own, true, 0.f);
		As->Play(this, TEXT("own_") + Snd, FVector::ZeroVector, (Snd == TEXT("m4") ? 0.7f : 1.f) * Own, true);
		if (Def().bSniper)
		{
			As->Play(this, Held == BSGuns::R700 ? TEXT("hand_bolt_r700") : TEXT("hand_bolt_awp"), FVector::ZeroVector, 0.42f, true);
		}
		return;
	}
	const APlayerController* Pc = GetWorld()->GetFirstPlayerController();
	const float D = Pc && Pc->PlayerCameraManager ? float(FVector::Dist(Pc->PlayerCameraManager->GetCameraLocation(), At)) : 0.f;
	const float Near = FMath::Clamp(1.f - (D - 1200.f) / 2600.f, 0.f, 1.f), Far = FMath::Clamp((D - 800.f) / 2000.f, 0.f, 1.f);
	const float Reach = Def().bQuiet ? 3000.f : 12000.f;
	if (Near > 0.f)
	{
		As->Play(this, TEXT("near_") + Snd, At, Near, false, Reach);
		Tail(0.85f * Near, false, Reach * 0.6f);
	}
	if (Far > 0.f)
	{
		As->Play(this, TEXT("far_") + Snd, At, Far, false, Reach);
	}
}

/** What everyone sees of a shot. */
void ABSCharacter::Shoot(const FVector& O, const FBSPath& P)
{
	ABSFx* Fx = ABSFx::Get(this);
	UBSAssets* As = UBSAssets::Get(this);
	if (!Fx || !As || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const FBSGun& G = Def();
	const FVector Fw = LookRot().Vector(), Rt = FRotationMatrix(LookRot()).GetUnitAxis(EAxis::Y), Up(0.f, 0.f, 1.f);
	const bool bSeen = IsSeen();
	// from the end of the barrel as it is drawn: in these hands, or in his
	FVector Start = O + Fw * 60.f + Rt * 12.f - Up * 14.f, Bore = Fw;
	if (bSeen ? !Rig->Where(Camera, false, Start, Bore) || Scope != 0 : false)
	{
		Start = O + Fw * 40.f - Up * 9.f; // through the scope there is no gun to see
	}
	if (const FBSPort* Pt = bSeen ? nullptr : UBSRig::Ports(Held, false))
	{
		Start = BodyGun->GetComponentTransform().TransformPosition(Pt->Tip);
		Bore = BodyGun->GetComponentTransform().TransformVectorNoScale(Pt->Dir);
	}
	for (const FBSPath::FThrough& W : P.Walls)
	{
		Fx->Hit(W.In, W.Normal, W.bMetal ? 2 : 1);
		Fx->Hit(W.Out, (P.End - O).GetSafeNormal2D(), W.bMetal ? 2 : 1);
	}
	if (!P.Victim && P.bSolid)
	{
		Fx->Hit(P.End, P.Normal, P.Kind, G.bSniper ? 1.3f : 1.f);
		As->Play(this, P.Kind == 2 ? TEXT("imp_metal") : P.Kind == 1 ? TEXT("imp_wood") : TEXT("imp_rock"), P.End, 0.8f, false, 2500.f);
	}
	if (const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>())
	{
		if (Gs->Built && P.bSolid && !P.Victim)
		{
			Gs->Built->ShotAt(P.End, P.Normal);
			Gs->Built->DoorShot(P.End);
		}
	}
	Fx->Tracer(Start, P.End, bSeen);
	Fx->Muzzle(Start, Bore, Held, bSeen);
	Flash->SetWorldLocation(Start + Bore * (bSeen ? 34.f : 14.f));
	if (bSeen && Scope == 0) { Rig->Shoot(Camera, P.End - O); }
	Smoke = FMath::Min(Smoke + (G.bSniper ? 1.6f : G.bQuiet ? 0.3f : 0.22f), 1.8f);
	ABSSmoke::Carve(GetWorld(), O, P.End, G.bSniper ? 110.f : 80.f);
	++ShotCount;
	FlashT = 0.045f;
	CaseT = G.bSniper ? 0.62f : 0.03f;
	// on a head the rifle steps back a little, so that the hit is what one hears
	HearShot(O, P.Victim && P.Part == 2 && !P.Walls.Num() ? 0.62f : 1.f);
	// a bullet that passes close by your head
	const APlayerController* Pc = GetWorld()->GetFirstPlayerController();
	if (!bSeen && Pc && Pc->PlayerCameraManager)
	{
		const FVector C = Pc->PlayerCameraManager->GetCameraLocation(), Q = FMath::ClosestPointOnSegment(C, O, P.End);
		if (FVector::Dist(Q, C) < 260.f && FVector::Dist(O, C) > 600.f && FVector::Dist(Q, P.End) > 50.f)
		{
			As->Play(this, TEXT("imp_snap"), Q, 1.f, false, 900.f);
		}
	}
}

void ABSCharacter::DryShot()
{
	if (IsSeen() && !bDead && Def().Slot < 3) { Rig->Shoot(Camera, Camera->GetForwardVector()); }
}

/** Does the trigger ask for a shot now? */
bool ABSCharacter::Pulls(float Now)
{
	if (!IsPlayerControlled())
	{
		return bFire;
	}
	if (bTap)
	{
		// a click counts even if the finger is off again, or came a moment too early
		bTap = Now - PressAt < 0.13f;
		if (bTap) { return true; }
	}
	if (!bFire || Def().bSemi)
	{
		return bFire && bTrigger;
	}
	// a click takes up to an eighth of a second: only a trigger held longer than that wants a second shot. The third is on the beat again.
	return Burst != 1 || Now - PressAt >= 0.14f;
}

void ABSCharacter::WantFire(bool bOn)
{
	if (bOn && !bFire)
	{
		bTrigger = true;
		bTap = Def().Slot < 3;
		PressAt = GetWorld()->GetTimeSeconds();
		Burst = 0;
	}
	bFire = bOn;
	if (!bOn)
	{
		bTrigger = false;
	}
}

void ABSCharacter::Fire()
{
	const float Now = GetWorld()->GetTimeSeconds();
	const FBSGun& G = Def();
	--Mags[Held];
	// the first shot of a press starts the beat; only while the trigger stays down may a late frame be made up for
	NextFire = Burst == 0 ? Now + G.Interval : FMath::Max(NextFire + G.Interval, Now + G.Interval * 0.5f);
	++Burst;
	bTrigger = bTap = false;
	float RP, RY;
	Pattern(Shot, RP, RY);

	const float Speed = GetVelocity().Size2D();
	const float MoveF = FMath::Clamp((Speed - 0.34f * G.Speed) / (0.66f * G.Speed), 0.f, 1.f);
	const bool bGround = GetCharacterMovement()->IsMovingOnGround();
	const float LandF = bGround ? G.Air * 0.5f * FMath::Clamp(1.f - (Now - LandT) / 0.3f, 0.f, 1.f) : G.Air;
	const bool bBot = !IsPlayerControlled(), bNoScope = G.bSniper && !Scope && !bBot;
	const float Inacc = ((bNoScope ? 7.f : G.Base) + MoveF * G.Move + LandF + (G.bSemi ? Shot * 1.5f : G.bSniper ? 0.f : FMath::Min(Shot, 12.f) * 0.02f)) * (IsCrouched() ? 0.7f : 1.f) + BotSpread;
	const float R = Inacc * FMath::Sqrt(FMath::FRand()), Th = FMath::FRand() * 2.f * PI;
	const FRotator Aim = LookRot() + FRotator((bBot ? RP * BotClimb : RP) + FMath::Sin(Th) * R, (bBot ? RY * BotClimb : RY) + FMath::Cos(Th) * R, 0.f);
	Shot += 1.f;
	LastShot = Now;

	const FVector O = EyePos();
	const FBSPath P = Trace(O, Aim.Vector(), 16000.f, Held, true);
	const bool bSmoke = P.Victim && ABSSmoke::Hides(GetWorld(), O, P.End);
	const uint8 Flags = (bSmoke ? 1 : 0) | (bNoScope ? 2 : 0) | (bGround ? 0 : 4) | (P.Victim && P.Walls.Num() ? 8 : 0);
	Shoot(O, P);
	// enough to finish him? Then it sounds like it at once, not when the host has said so
	const bool bFatal = P.Victim && !bBot && P.Part == 2 && !P.Walls.Num() && P.Victim->Health > 0.f && FMath::RoundToFloat(G.Damage * FMath::Pow(G.Falloff, float(FVector::Dist(O, P.End)) / 1200.f) * P.Power * 4.f) >= P.Victim->Health;
	ServerFire(O, P.End, P.Victim, (uint8)P.Part, Flags);

	if (ABSPlayerController* Pc = Cast<ABSPlayerController>(GetController())) { ++Pc->Sum.Shots; Pc->Sum.Hits += P.Victim ? 1 : 0; }
	Nudge(G);
	// only a bolt that is worked by hand needs the hands to move; the rest is springs
	if (G.bSniper) { Rig->Play(TEXT("fire")); } else { Rig->Stop(); }
	if (G.bSniper && Scope)
	{
		// the scope drops for the bolt, then comes back
		ScopeWas = Scope;
		Scope = 0;
		bResume = true;
	}
	UBSAssets* As = UBSAssets::Get(this);
	if (P.Victim && !bBot && !P.Walls.Num() && As)
	{
		// nothing is given away about a man behind a wall
		HitMark = 0.18f;
		bHitHead = P.Part == 2;
		ABSPlayerController* Me = Cast<ABSPlayerController>(GetController());
		if (bFatal && Me)
		{
			// on the host his kill has already been counted, and heard
			if (!HasAuthority()) { As->Play(this, TEXT("body_crunch"), FVector::ZeroVector, 1.5f, true); Me->CrunchT = Now; ++Me->Crunched; }
		}
		else { As->Play(this, bHitHead ? TEXT("body_head") : TEXT("body_hit"), FVector::ZeroVector, bHitHead ? 1.2f : 0.4f, true); }
		As->Play(this, TEXT("body_thud"), FVector::ZeroVector, bHitHead ? 0.8f : 0.62f, true);
	}
}

void ABSCharacter::ServerFire_Implementation(FVector_NetQuantize Start, FVector_NetQuantize End, ABSCharacter* Victim, uint8 Part, uint8 Flags)
{
	const float Now = GetWorld()->GetTimeSeconds();
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	if (bDead || Now < ServerNext || !Gs || Gs->Phase == EBSPhase::Freeze)
	{
		return;
	}
	const FBSGun& G = Def();
	ServerNext = Now + G.Interval * 0.45f;
	SafeUntil = 0.f;
	// a shot has to come from the shooter, and a hit has to be near the man it claims
	if (FVector::Dist(Start, GetActorLocation()) > 350.f)
	{
		return;
	}
	if (G.Slot == 3)
	{
		MultiSwing();
		if (!Victim && Gs->Built) { Gs->Built->Wear(End, Part == 5 ? 5 : 3); }
		if (IsValid(Victim) && !Victim->bDead && IsEnemy(Victim) && FVector::Dist(Victim->GetActorLocation(), GetActorLocation()) < 330.f)
		{
			const FVector To = (GetActorLocation() - Victim->GetActorLocation()).GetSafeNormal2D();
			const bool bBack = (Victim->GetActorForwardVector() | To) < -0.3f;
			Victim->DeathDir = -To;
			Victim->DeathAt = Victim->GetActorLocation() + FVector(0.f, 0.f, 40.f);
			Victim->MultiHit(Victim->GetActorLocation() + FVector(0.f, 0.f, 30.f), -To, false, this);
			Victim->Hurt(Part == 5 ? (bBack ? 180.f : 65.f) : (bBack ? 90.f : 40.f), this, false, Held, 0);
		}
		return;
	}
	if (G.Slot == 4)
	{
		return;
	}
	if (!IsLocallyControlled())
	{
		Mags[Held] = FMath::Max(0, Mags[Held] - 1);
	}
	const FVector D = (FVector(End) - FVector(Start)).GetSafeNormal();
	const float Far = FVector::Dist(Start, End);
	const FBSPath P = Trace(Start, D, Far + 6.f, Held, false);
	if (Gs->Built)
	{
		for (const FBSPath::FThrough& W : P.Walls) { Gs->Built->Wear(W.In, G.bSniper ? 4 : 1); }
		if (P.bSolid) { Gs->Built->Wear(P.End, G.bSniper ? 4 : 1); }
	}
	if (ABSGameMode* Gm = GetWorld()->GetAuthGameMode<ABSGameMode>())
	{
		Gm->Noise(this, Start, G.Loud * 100.f);
	}
	const bool bClaim = IsValid(Victim) && !Victim->bDead && IsEnemy(Victim) && Part >= 1 && Part <= 3;
	MultiFire(Start, End, P.Normal, P.Kind, P.bSolid && !bClaim);
	if (bClaim)
	{
		const bool bNear = FMath::PointDistToSegment(End, Victim->GetActorLocation() - FVector(0.f, 0.f, 95.f), Victim->GetActorLocation() + FVector(0.f, 0.f, 95.f)) < 220.f;
		if (bNear && FVector::Dist(Start, P.End) > Far - 30.f)
		{
			const float Fall = FMath::Pow(G.Falloff, Far / 1200.f) * P.Power;
			Victim->DeathDir = D;
			Victim->DeathAt = End;
			Victim->DeathForce = uint8(FMath::Clamp(G.Damage * 0.9f, 40.f, 110.f));
			Victim->MultiHit(End, D, Part == 2, this);
			Victim->Hurt(FMath::RoundToFloat(G.Damage * Fall * (Part == 2 ? 4.f : Part == 3 ? 0.75f : 1.f)), this, Part == 2, Held, Flags);
		}
	}
}

void ABSCharacter::MultiFire_Implementation(FVector_NetQuantize Start, FVector_NetQuantize End, FVector_NetQuantizeNormal Normal, uint8 Kind, bool bSolid)
{
	if (UBSAnim* An = Cast<UBSAnim>(GetMesh()->GetAnimInstance()))
	{
		An->Shot();
	}
	// whoever fired has already shown it to himself
	if (IsLocallyControlled())
	{
		return;
	}
	FBSPath P;
	P.End = End;
	P.Normal = Normal;
	P.Kind = Kind;
	P.bSolid = bSolid;
	Shoot(Start, P);
	if (IsSeen())
	{
		Nudge(Def());
		if (Def().bSniper) { Rig->Play(TEXT("fire")); }
	}
}

/** The head takes a little of every shot. */
void ABSCharacter::Nudge(const FBSGun& G)
{
	const float K = G.bSniper ? 1.f : G.Slot == 2 ? 0.7f : G.bQuiet ? 0.22f : 0.34f;
	RollV += FMath::FRandRange(14.f, 26.f) * (FMath::RandBool() ? 1.f : -1.f) * K;
	Zip = FMath::Min(Zip + K, 1.2f);
}

void ABSCharacter::MultiHit_Implementation(FVector_NetQuantize At, FVector_NetQuantizeNormal Dir, bool bHead, ABSCharacter* By)
{
	if (ABSKillCam* Cam = ABSKillCam::Get(this)) { Cam->Note(ABSKillCam::Hit, At, By, bHead); }
	if (ABSFx* Fx = ABSFx::Get(this))
	{
		if (!IsSeen())
		{
			Fx->Blood(At, Dir, bHead);
		}
	}
	if (UBSAnim* An = Cast<UBSAnim>(GetMesh()->GetAnimInstance()))
	{
		An->Flinch(UBSAssets::Get(this), IsCT(), bHead, GetActorRotation().UnrotateVector(FVector(Dir)));
	}
	// the head rolls more than it turns: the sights must not leave the spot the bullets go to
	Punch = FRotator(FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f), 0.f) * (bHead ? 0.7f : 0.3f);
	RollV += (FMath::RandBool() ? 1.f : -1.f) * (bHead ? 95.f : 45.f);
}

void ABSCharacter::Hurt(float Amount, ABSCharacter* From, bool bHead, int32 Gun, uint8 Flags)
{
	static const bool bPictures = FParse::Param(FCommandLine::Get(), TEXT("BSShots"));
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	if (!HasAuthority() || bDead || (bPictures && IsPlayerControlled()) || GetWorld()->GetTimeSeconds() < SafeUntil || !Gs || Gs->Phase == EBSPhase::Freeze || Gs->Phase == EBSPhase::Done)
	{
		return;
	}
	Health -= Amount;
	Tag = 1.f;
	if (IsPlayerControlled())
	{
		ClientHurt(From ? From->GetActorLocation() : GetActorLocation());
	}
	if (Health <= 0.f)
	{
		Health = 0.f;
		bDead = true;
		UseSince = 0.f;
		OnRep_Dead();
		if (BSGuns::List[FMath::Min<int32>(Rifle, BSGuns::Num - 1)].Slot == 1 && Gs->Mode == EBSMode::Bomb)
		{
			PutDown(this, uint8(Def().Slot == 1 ? int32(Held) : Rifle), uint8(Mags[Rifle]), uint8(FMath::Min(Reserves[Rifle], 255)));
		}
		if (ABSGameMode* GM = GetWorld()->GetAuthGameMode<ABSGameMode>())
		{
			GM->Killed(this, From, bHead, Gun < 0 ? (From ? int32(From->Held) : 0) : Gun, Flags);
		}
	}
	else if (ABSBot* B = Cast<ABSBot>(GetController()))
	{
		B->Shot(From);
	}
}

void ABSCharacter::ClientHurt_Implementation(FVector_NetQuantize From)
{
	HurtFlash = 1.f;
	Tag = 1.f;
	HurtFrom = From;
	if (UBSAssets* As = UBSAssets::Get(this))
	{
		As->Play(this, TEXT("body_hurt"), FVector::ZeroVector, 0.52f, true);
	}
}

void ABSCharacter::Drop(const FVector& Dir, FName Bone, uint8 Force)
{
	DeathDir = Dir;
	DeathAt = GetMesh()->GetSocketLocation(Bone);
	DeathForce = Force;
	Health = 0.f;
	bDead = true;
	OnRep_Dead();
}

void ABSCharacter::OnRep_Dead()
{
	if (!bDead)
	{
		return;
	}
	bFire = false;
	DeadT = 0.f;
	DeathV = GetVelocity(); // before it is taken from him
	GetCharacterMovement()->DisableMovement();
	GetCharacterMovement()->StopMovementImmediately();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Rig->Show(false);
	BodyGun->SetVisibility(false, true);
	if (UBSAssets* As = UBSAssets::Get(this))
	{
		As->Play(this, TEXT("body_die"), GetActorLocation(), 0.9f, false, 3000.f);
		USkeletalMeshComponent* M = GetMesh();
		UBSAnim* An = Cast<UBSAnim>(M->GetAnimInstance());
		const FVector Dir = FVector(DeathDir), Local = GetActorRotation().UnrotateVector(Dir);
		Charge->SetVisibility(false);
		// where it hit him, seen from himself
		FName Bone = TEXT("Spine1");
		float Best = 60.f * 60.f;
		for (const TCHAR* N : { TEXT("Head"), TEXT("Spine2"), TEXT("Spine1"), TEXT("Hips"), TEXT("LeftArm"), TEXT("RightArm"), TEXT("LeftUpLeg"), TEXT("RightUpLeg"), TEXT("LeftLeg"), TEXT("RightLeg") })
		{
			const float D2 = float(FVector::DistSquared(M->GetSocketLocation(N), FVector(DeathAt)));
			if (D2 < Best)
			{
				Best = D2;
				Bone = N;
			}
		}
		DeathBone = Bone;
		const FVector At = GetActorRotation().UnrotateVector(FVector(DeathAt) - GetActorLocation());
		const bool bHead = Bone == TEXT("Head"), bLeg = Bone.ToString().Contains(TEXT("Leg")), bFront = Local.X < -0.55f, bBack = Local.X > 0.55f;
		const TCHAR* Clip = bBack ? TEXT("dBack") : !bFront ? (Local.Y > 0.f ? TEXT("dLeft") : TEXT("dRight")) : FMath::Abs(float(At.Y)) > 9.f || Bone.ToString().Contains(TEXT("Arm")) ? (At.Y < 0.f ? TEXT("dSpinL") : TEXT("dSpinR")) : TEXT("dGut");
		// shot in the body while he stands or walks, he staggers first, as recorded; a head shot, a blast, a leg shot away, a jump or a sprint drop him at once
		const bool bStagger = !bHead && !bLeg && DeathForce <= 110 && !bWasBusy && !IsCrouched() && DeathV.Size() < 260.f && FMath::Abs(DeathV.Z) < 60.f;
		if (An)
		{
			An->Fall(As->Clip(IsCT(), Clip), bStagger ? 0.f : bHead ? 0.05f : 0.2f);
		}
		bWasBusy = false;
		HipWas = M->GetSocketLocation(TEXT("Hips"));
		HipV = DeathV;
		if (bStagger)
		{
			LooseIn = FMath::FRandRange(0.30f, 0.46f);
		}
		else
		{
			GoLoose(false);
		}
	}
}

/** From here on he is a body: joints, weight, and for a moment the last of his muscles. */
void ABSCharacter::GoLoose(bool bStaggered)
{
	LooseIn = -1.f;
	USkeletalMeshComponent* M = GetMesh();
	if (UBSAssets* As = UBSAssets::Get(this))
	{
		if (UPhysicsAsset* Pa = As->Body(IsCT())) { M->SetPhysicsAsset(Pa, true); }
	}
	if (!M->GetPhysicsAsset())
	{
		return;
	}
	const FVector Dir = FVector(DeathDir);
	const float Force = FMath::Max<float>(DeathForce, 40.f) / 100.f;
	const bool bHead = DeathBone == TEXT("Head"), bLeg = DeathBone.ToString().Contains(TEXT("Leg"));
	M->SetCollisionProfileName(TEXT("Ragdoll"));
	M->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	M->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	M->bUpdateJointsFromAnimation = true;
	M->SetSimulatePhysics(true);
	BSBody::Seat(M);
	M->SetLinearDamping(0.05f);
	M->SetAngularDamping(0.7f);
	M->SetAllMotorsAngularPositionDrive(true, true);
	M->SetAllMotorsAngularVelocityDrive(true, true);
	// a man shot in the head has nothing left to hold himself up with
	Limp = bHead ? 0.3f : 1.f;
	M->SetAllMotorsAngularDriveParams(520.f * Limp * Limp, 26.f * Limp + 3.f, 0.f);
	M->SetPhysicsLinearVelocity(bStaggered ? HipV : DeathV * 0.85f);
	if (DeathForce > 110)
	{
		// a blast lifts all of him
		M->AddImpulseToAllBodiesBelow(Dir * 420.f + FVector(0.f, 0.f, 330.f), NAME_None, true, true);
		M->SetPhysicsAngularVelocityInDegrees(FVector(FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f)) * 260.f, false, TEXT("Hips"));
	}
	else if (bStaggered)
	{
		// the shot has already done its work: he goes on the way he was going, the upper body first
		M->AddImpulse(HipV * 0.45f + FVector(0.f, 0.f, -30.f), TEXT("Spine2"), true);
	}
	else
	{
		// the bullet throws the part that it hit, and the rest follows
		M->AddImpulse(Dir * (bHead ? 360.f : bLeg ? 340.f : 330.f) * Force + FVector(0.f, 0.f, bHead ? 30.f : 20.f), DeathBone, true);
		M->AddImpulseToAllBodiesBelow(Dir * (bHead ? 30.f : bLeg ? 25.f : 85.f) * Force, NAME_None, true, true);
		if (bLeg)
		{
			M->AddImpulse(Dir * -60.f - FVector(0.f, 0.f, 60.f), TEXT("Spine2"), true); // the leg goes from under him
		}
	}
}

void ABSCharacter::TickWork(float Dt)
{
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	const bool bBusy = UseSince > 0.f && Gs;
	bWasBusy = bBusy;
	const float T = bBusy ? Gs->Clock() - UseSince : 0.f;
	const float Was = LayT;
	LayT = FMath::Clamp(LayT + (bBusy && T > 0.22f ? Dt / 0.3f : -Dt / 0.22f), 0.f, 1.f);
	const FVector Feet = GetActorLocation() - FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	if (LayT > 0.f)
	{
		// the TP_ guns all lie the same way in the hand: barrel and top in the hand's space
		static const FQuat In = FRotationMatrix::MakeFromXZ(FVector(0.008f, 0.565f, 0.825f), FVector(0.012f, 0.825f, -0.566f)).ToQuat();
		const FQuat Flat = FRotationMatrix::MakeFromXZ(GetActorForwardVector() * 0.94f + GetActorRightVector() * 0.34f, GetActorRightVector() * 0.94f - GetActorForwardVector() * 0.34f + FVector(0.f, 0.f, 0.12f)).ToQuat() * In.Inverse();
		const FTransform Hand = GetMesh()->GetSocketTransform(TEXT("RightHand")), Down(Flat, Feet + GetActorRightVector() * 44.f - GetActorForwardVector() * 6.f + FVector(0.f, 0.f, 4.f));
		const float K = LayT * LayT * (3.f - 2.f * LayT);
		BodyGun->SetWorldLocationAndRotation(FMath::Lerp(Hand.GetLocation(), Down.GetLocation(), double(K)), FQuat::Slerp(Hand.GetRotation(), Down.GetRotation(), K));
	}
	else if (Was > 0.f)
	{
		const FTransform In = BSInHand(Held);
		BodyGun->SetRelativeLocationAndRotation(In.GetLocation(), In.GetRotation());
	}
	const bool bShow = bBusy && Team == 0 && T > 0.12f;
	if (bShow)
	{
		if (!Charge->GetStaticMesh())
		{
			if (UBSAssets* As = UBSAssets::Get(this)) { Charge->SetStaticMesh(As->Mesh(TEXT("P_charge"))); }
			Charge->SetOwnerNoSee(true);
		}
		// out of the bag between both hands, then down on the ground
		const float K = FMath::SmoothStep(0.35f, 0.75f, T);
		const FVector Palm = (GetMesh()->GetSocketLocation(TEXT("LeftHand")) + GetMesh()->GetSocketLocation(TEXT("RightHand"))) * 0.5 + GetActorForwardVector() * 8.f - FVector(0.f, 0.f, 10.f);
		Charge->SetWorldLocationAndRotation(FMath::Lerp(Palm, Feet + GetActorForwardVector() * 45.f, double(K)), FRotator((1.f - K) * 25.f, GetActorRotation().Yaw, 0.f));
	}
	if (bShow != Charge->IsVisible())
	{
		Charge->SetVisibility(bShow);
	}
}

FString ABSCharacter::Surface() const
{
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	const TSharedPtr<FBSMap> M = Gs ? Gs->Map() : nullptr;
	return M.IsValid() ? M->Ground(GetActorLocation()) : FString(TEXT("stone"));
}

void ABSCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	LandT = GetWorld()->GetTimeSeconds();
	if (UBSAssets* As = UBSAssets::Get(this))
	{
		As->Play(this, [this]() { const FString S = Surface(); return FString(TEXT("foot_land_")) + (S == TEXT("wood") || S == TEXT("metal") || S == TEXT("snow") ? *S : S == TEXT("sand") || S == TEXT("gravel") || S == TEXT("carpet") ? TEXT("soft") : TEXT("hard")); }(), GetActorLocation(), IsSeen() ? 0.3f : 1.1f, IsSeen(), 2600.f);
		if (ABSGameMode* Gm = GetWorld()->GetAuthGameMode<ABSGameMode>())
		{
			Gm->Noise(this, GetActorLocation(), 900.f);
		}
	}
}

void ABSCharacter::Tick(float Dt)
{
	Super::Tick(Dt);
	const float Now = GetWorld()->GetTimeSeconds();
	if (!IsLocallyControlled()) { Scope = Zoomed; }
	else if (Zoomed != uint8(Scope)) { Zoomed = uint8(Scope); if (!HasAuthority()) { ServerZoom(Zoomed); } }
	FogT -= Dt;
	if (FogT <= 0.f)
	{
		// cards of smoke can't promise that nothing shows through; this can
		FogT = 0.06f;
		const APlayerController* Pc = GetWorld()->GetFirstPlayerController();
		const bool bFog = !bDead && !IsSeen() && Pc && Pc->PlayerCameraManager && ABSSmoke::Veils(GetWorld(), Pc->PlayerCameraManager->GetCameraLocation(), GetActorLocation(), IsCrouched() ? 55.f : 85.f);
		if (bFog != bFogged)
		{
			bFogged = bFog;
			GetMesh()->SetHiddenInGame(bFog);
			BodyGun->SetHiddenInGame(bFog, true);
			Charge->SetHiddenInGame(bFog);
		}
	}

	if (IsLocallyControlled() && !bDead)
	{
		// a press just before landing still counts, so hops can be chained
		if (JumpAsked > 0.f)
		{
			JumpAsked -= Dt;
			if (GetCharacterMovement()->IsMovingOnGround())
			{
				JumpAsked = 0.f;
				Jump();
			}
		}
		if (ReloadLeft > 0.f)
		{
			ReloadLeft -= Dt;
			if (ReloadLeft <= 0.f)
			{
				const int32 Take = FMath::Min(Def().Mag - Mags[Held], Reserves[Held]);
				Mags[Held] += Take;
				Reserves[Held] -= Take;
				Shot = 0.f;
			}
		}
		if (NextFire < Now - 0.2f)
		{
			NextFire = Now;
		}
		if (bResume && Now >= NextFire - 0.3f)
		{
			bResume = false;
			Scope = Def().bSniper && Mags[Held] > 0 ? ScopeWas : 0;
		}
		if (AimAt > 0.f && Now - AimAt < 0.8f && Def().bSniper) { const float Asked = AimAt; Aim(); if (AimAt > 0.f) { AimAt = Asked; } }
		else { AimAt = -9.f; }
		const bool bBusy = UseSince > 0.f;
		if (ThrowT > 0.f)
		{
			ThrowT -= Dt;
			if (ThrowT <= 0.f)
			{
				LetGo();
			}
		}
		else if (IsNade() && Nades[Held - BSGuns::HE] <= 0 && Now >= NextFire - 0.2f)
		{
			EquipSlot(LastSlot == 4 ? 1 : LastSlot);
		}
		if (WantReload >= 0.f && Now >= NextFire)
		{
			StartReload();
		}
		if (bBusy)
		{
		}
		else if (bFire && IsNade())
		{
			if (bTrigger)
			{
				bTrigger = false;
				StartThrow(false);
			}
		}
		else if (bFire && IsKnife())
		{
			Swing(false);
		}
		else if (Pulls(Now) && ReloadLeft <= 0.f && Now >= NextFire)
		{
			if (Mags[Held] > 0)
			{
				Fire();
			}
			else if (Reserves[Held] > 0)
			{
				StartReload();
			}
			else if (bTrigger && IsMine())
			{
				bTrigger = false;
				UBSAssets::Get(this)->Play(this, TEXT("hand_dry"), FVector::ZeroVector, 0.55f, true);
			}
		}
		if (Def().bSemi)
		{
			Shot = FMath::Max(0.f, Shot - Dt * 3.2f);
		}
		else if (Now - LastShot > Def().Interval * 1.4f)
		{
			Shot = FMath::Max(0.f, Shot - Dt * 26.f);
		}
	}
	// how wide the crosshair opens, in degrees
	const float Mv = FMath::Clamp((float(GetVelocity().Size2D()) - 0.34f * Def().Speed) / (0.66f * Def().Speed), 0.f, 1.f);
	if (Tag > 0.f)
	{
		// a man who has just been hit can't run through it
		Tag = FMath::Max(0.f, Tag - Dt / 0.45f);
		GetCharacterMovement()->MaxWalkSpeed = Def().Speed * (1.f - 0.45f * Tag);
	}
	Spread = (Def().Base + Mv * Def().Move + (!GetCharacterMovement()->IsMovingOnGround() ? Def().Air : 0.f) + FMath::Min(Shot, 12.f) * 0.04f) * (IsCrouched() ? 0.7f : 1.f);
	TickView(Dt);
	TickBody(Dt);
}

void ABSCharacter::TickView(float Dt)
{
	HitMark = FMath::Max(0.f, HitMark - Dt);
	HurtFlash = FMath::Max(0.f, HurtFlash - Dt * 2.f);
	FlashT = FMath::Max(0.f, FlashT - Dt);
	Shake = FMath::Max(0.f, Shake - Dt * 0.8f);
	BlindLeft = FMath::Max(0.f, BlindLeft - Dt);
	Punch = FMath::RInterpTo(Punch, FRotator::ZeroRotator, Dt, 9.f);
	Flash->SetIntensity(FlashT > 0.f && !Def().bQuiet ? (Rig && Rig->IsVisible() ? 2600.f : 6000.f) : 0.f);
	const FRotator Look = LookRot();
	if (CaseT > 0.f)
	{
		CaseT -= Dt;
		if (CaseT <= 0.f && !bDead)
		{
			if (ABSFx* Fx = ABSFx::Get(this))
			{
				// out of the port, whichever side it is on
				FVector At, Out;
				const bool bOwn = IsSeen() && Scope == 0 && Rig->Where(Camera, true, At, Out);
				const FBSPort* Pt = bOwn ? nullptr : UBSRig::Ports(Held, false);
				if (Pt)
				{
					At = BodyGun->GetComponentTransform().TransformPosition(Pt->Port);
					Out = BodyGun->GetComponentTransform().TransformVectorNoScale(Pt->Side);
				}
				if (bOwn || Pt)
				{
					const float V = Def().bSniper ? 0.7f : 1.f;
					FVector Mouth = Look.Vector(), Tip;
					if (Pt) { Mouth = BodyGun->GetComponentTransform().TransformVectorNoScale(Pt->Dir); } else { Rig->Where(Camera, false, Tip, Mouth); }
					// your own flies at the size it is drawn: thrown as hard as a real one it crosses the whole view
					const FVector Go = bOwn ? Out.GetSafeNormal2D() * FMath::FRandRange(62.f, 84.f) + FVector(0.f, 0.f, FMath::FRandRange(34.f, 52.f)) + Look.Vector() * FMath::FRandRange(6.f, 22.f)
						: Out * FMath::FRandRange(150.f, 230.f) + FVector(0.f, 0.f, FMath::FRandRange(110.f, 180.f)) - Look.Vector() * FMath::FRandRange(-10.f, 45.f);
					Fx->Case(At, GetVelocity() + Go * V, Held, bOwn, Mouth);
				}
			}
		}
	}
	const bool bSeen = IsSeen();
	if (IsMine() && Rig->Busy())
	{
		// what a hand does with a weapon can be heard: when in the move, what, how loud
		struct FCue { int32 Item; const TCHAR* Clip; float T; const TCHAR* Snd; float Vol; };
		static const FCue Cues[] = {
			{ BSGuns::Karambit, TEXT("draw"), 0.14f, TEXT("blade_swish"), 0.12f }, { BSGuns::Karambit, TEXT("draw"), 0.36f, TEXT("blade_swish"), 0.12f }, { BSGuns::Karambit, TEXT("draw"), 0.56f, TEXT("foot_gear"), 0.45f },
			{ BSGuns::Karambit, TEXT("inspect"), 0.4f, TEXT("blade_swish"), 0.09f }, { BSGuns::Karambit, TEXT("inspect"), 0.7f, TEXT("blade_swish"), 0.1f }, { BSGuns::Karambit, TEXT("inspect"), 1.0f, TEXT("blade_swish"), 0.1f }, { BSGuns::Karambit, TEXT("inspect"), 1.38f, TEXT("foot_gear"), 0.45f }, { BSGuns::Karambit, TEXT("inspect"), 2.95f, TEXT("foot_gear"), 0.2f }, { BSGuns::Karambit, TEXT("inspect"), 4.25f, TEXT("blade_swish"), 0.1f }, { BSGuns::Karambit, TEXT("inspect"), 4.58f, TEXT("foot_gear"), 0.45f },
			{ BSGuns::M9, TEXT("draw"), 0.20f, TEXT("blade_swish"), 0.16f }, { BSGuns::M9, TEXT("draw"), 0.38f, TEXT("blade_swish"), 0.12f }, { BSGuns::M9, TEXT("draw"), 0.54f, TEXT("foot_gear"), 0.90f }, { BSGuns::M9, TEXT("draw"), 0.55f, TEXT("blade_tick"), 0.20f }, { BSGuns::M9, TEXT("inspect"), 0.30f, TEXT("foot_gear"), 0.30f }, { BSGuns::M9, TEXT("inspect"), 1.75f, TEXT("blade_swish"), 0.07f }, { BSGuns::M9, TEXT("inspect"), 1.95f, TEXT("foot_gear"), 0.35f }, { BSGuns::M9, TEXT("inspect"), 3.30f, TEXT("blade_swish"), 0.08f }, { BSGuns::M9, TEXT("inspect"), 4.05f, TEXT("foot_gear"), 0.35f },
			{ BSGuns::Bowie, TEXT("draw"), 0.34f, TEXT("foot_gear"), 0.45f }, { BSGuns::Bowie, TEXT("inspect"), 0.30f, TEXT("foot_gear"), 0.30f }, { BSGuns::Bowie, TEXT("inspect"), 1.50f, TEXT("blade_swish"), 0.07f }, { BSGuns::Bowie, TEXT("inspect"), 1.70f, TEXT("foot_gear"), 0.35f }, { BSGuns::Bowie, TEXT("inspect"), 3.28f, TEXT("blade_swish"), 0.14f }, { BSGuns::Bowie, TEXT("inspect"), 3.48f, TEXT("blade_swish"), 0.10f }, { BSGuns::Bowie, TEXT("inspect"), 3.74f, TEXT("foot_gear"), 0.80f }, { BSGuns::Bowie, TEXT("inspect"), 3.76f, TEXT("blade_tick"), 0.12f },
			{ BSGuns::Kestrel, TEXT("draw"), 0.05f, TEXT("blade_draw"), 0.30f }, { BSGuns::Kestrel, TEXT("draw"), 0.24f, TEXT("blade_swish"), 0.16f }, { BSGuns::Kestrel, TEXT("draw"), 0.36f, TEXT("blade_swish"), 0.13f }, { BSGuns::Kestrel, TEXT("draw"), 0.48f, TEXT("blade_swish"), 0.13f }, { BSGuns::Kestrel, TEXT("draw"), 0.60f, TEXT("foot_gear"), 0.90f }, { BSGuns::Kestrel, TEXT("draw"), 0.61f, TEXT("blade_tick"), 0.22f }, { BSGuns::Kestrel, TEXT("draw"), 0.80f, TEXT("blade_swish"), 0.10f }, { BSGuns::Kestrel, TEXT("inspect"), 0.25f, TEXT("foot_gear"), 0.30f }, { BSGuns::Kestrel, TEXT("inspect"), 1.72f, TEXT("blade_swish"), 0.12f }, { BSGuns::Kestrel, TEXT("inspect"), 1.92f, TEXT("blade_swish"), 0.12f }, { BSGuns::Kestrel, TEXT("inspect"), 2.16f, TEXT("foot_gear"), 0.80f }, { BSGuns::Kestrel, TEXT("inspect"), 2.17f, TEXT("blade_tick"), 0.18f }, { BSGuns::Kestrel, TEXT("inspect"), 2.80f, TEXT("foot_gear"), 0.25f }, { BSGuns::Kestrel, TEXT("inspect"), 3.40f, TEXT("blade_swish"), 0.12f }, { BSGuns::Kestrel, TEXT("inspect"), 3.56f, TEXT("blade_swish"), 0.13f }, { BSGuns::Kestrel, TEXT("inspect"), 3.72f, TEXT("blade_swish"), 0.12f }, { BSGuns::Kestrel, TEXT("inspect"), 3.85f, TEXT("foot_gear"), 0.90f }, { BSGuns::Kestrel, TEXT("inspect"), 3.86f, TEXT("blade_tick"), 0.22f },
			{ BSGuns::Butterfly, TEXT("draw"), 0.20f, TEXT("blade_tick"), 0.35f }, { BSGuns::Butterfly, TEXT("draw"), 0.30f, TEXT("blade_swish"), 0.10f }, { BSGuns::Butterfly, TEXT("draw"), 0.38f, TEXT("blade_tick"), 0.40f }, { BSGuns::Butterfly, TEXT("draw"), 0.49f, TEXT("blade_tick"), 0.45f }, { BSGuns::Butterfly, TEXT("draw"), 0.60f, TEXT("blade_swish"), 0.10f }, { BSGuns::Butterfly, TEXT("draw"), 0.73f, TEXT("blade_lock"), 0.45f }, { BSGuns::Butterfly, TEXT("inspect"), 0.25f, TEXT("foot_gear"), 0.30f }, { BSGuns::Butterfly, TEXT("inspect"), 1.42f, TEXT("blade_swish"), 0.08f }, { BSGuns::Butterfly, TEXT("inspect"), 1.55f, TEXT("blade_tick"), 0.35f }, { BSGuns::Butterfly, TEXT("inspect"), 1.79f, TEXT("blade_lock"), 0.35f }, { BSGuns::Butterfly, TEXT("inspect"), 1.98f, TEXT("blade_tick"), 0.28f }, { BSGuns::Butterfly, TEXT("inspect"), 2.19f, TEXT("blade_tick"), 0.38f }, { BSGuns::Butterfly, TEXT("inspect"), 2.26f, TEXT("blade_swish"), 0.10f }, { BSGuns::Butterfly, TEXT("inspect"), 2.44f, TEXT("blade_lock"), 0.42f }, { BSGuns::Butterfly, TEXT("inspect"), 2.74f, TEXT("blade_tick"), 0.25f }, { BSGuns::Butterfly, TEXT("inspect"), 2.90f, TEXT("blade_swish"), 0.10f }, { BSGuns::Butterfly, TEXT("inspect"), 3.00f, TEXT("blade_tick"), 0.35f }, { BSGuns::Butterfly, TEXT("inspect"), 3.16f, TEXT("blade_lock"), 0.48f }, { BSGuns::Butterfly, TEXT("inspect"), 3.50f, TEXT("foot_gear"), 0.35f },
			{ BSGuns::Flip, TEXT("draw"), 0.36f, TEXT("blade_swish"), 0.08f }, { BSGuns::Flip, TEXT("draw"), 0.46f, TEXT("blade_lock"), 0.55f }, { BSGuns::Flip, TEXT("inspect"), 0.25f, TEXT("foot_gear"), 0.30f }, { BSGuns::Flip, TEXT("inspect"), 1.60f, TEXT("foot_gear"), 0.35f }, { BSGuns::Flip, TEXT("inspect"), 3.00f, TEXT("blade_tick"), 0.20f }, { BSGuns::Flip, TEXT("inspect"), 3.21f, TEXT("blade_lock"), 0.35f }, { BSGuns::Flip, TEXT("inspect"), 3.64f, TEXT("blade_swish"), 0.08f }, { BSGuns::Flip, TEXT("inspect"), 3.74f, TEXT("blade_lock"), 0.55f }, { BSGuns::Flip, TEXT("inspect"), 4.00f, TEXT("foot_gear"), 0.30f },
			{ BSGuns::Stiletto, TEXT("draw"), 0.32f, TEXT("blade_tick"), 0.30f }, { BSGuns::Stiletto, TEXT("draw"), 0.38f, TEXT("blade_lock"), 0.60f }, { BSGuns::Stiletto, TEXT("inspect"), 0.25f, TEXT("foot_gear"), 0.30f }, { BSGuns::Stiletto, TEXT("inspect"), 1.60f, TEXT("foot_gear"), 0.35f }, { BSGuns::Stiletto, TEXT("inspect"), 3.00f, TEXT("blade_tick"), 0.20f }, { BSGuns::Stiletto, TEXT("inspect"), 3.21f, TEXT("blade_lock"), 0.35f }, { BSGuns::Stiletto, TEXT("inspect"), 3.61f, TEXT("blade_tick"), 0.30f }, { BSGuns::Stiletto, TEXT("inspect"), 3.68f, TEXT("blade_lock"), 0.60f }, { BSGuns::Stiletto, TEXT("inspect"), 4.00f, TEXT("foot_gear"), 0.30f },
			{ BSGuns::Deagle, TEXT("inspect"), 1.74f, TEXT("blade_swish"), 0.08f }, { BSGuns::Deagle, TEXT("inspect"), 2.05f, TEXT("blade_swish"), 0.09f }, { BSGuns::Deagle, TEXT("inspect"), 2.58f, TEXT("foot_gear"), 0.5f },
			{ -1, TEXT("inspect"), 0.2f, TEXT("foot_gear"), 0.3f }, { -1, TEXT("inspect"), 1.95f, TEXT("foot_gear"), 0.35f }, { -1, TEXT("inspect"), 3.75f, TEXT("foot_gear"), 0.3f } };
		const float To = Rig->At(), From = To < CueT || Rig->Clip() != CueOf ? -1.f : CueT;
		for (const FCue& Q : Cues)
		{
			if ((Q.Item == Held || (Q.Item < 0 && Def().Slot < 3 && Held != BSGuns::Deagle)) && Rig->Clip() == Q.Clip && Q.T > From && Q.T <= To)
			{
				UBSAssets::Get(this)->Play(this, Q.Snd, FVector::ZeroVector, Q.Vol, true);
			}
		}
		CueT = To;
		CueOf = Rig->Clip();
	}
	// a barrel that has just worked keeps smoking for a moment
	Smoke = FMath::Max(0.f, Smoke - Dt * 0.55f);
	if (Smoke > 0.35f && !bDead && Def().Slot < 3 && FlashT <= 0.f && (WispT -= Dt) <= 0.f && Scope == 0)
	{
		WispT = 0.045f;
		FVector At, Out;
		if (ABSFx* Fx = bSeen && Rig->Where(Camera, false, At, Out) ? ABSFx::Get(this) : nullptr)
		{
			Fx->Wisp(At, GetVelocity(), FMath::Min(1.f, Smoke - 0.3f));
		}
	}
	if (bSeen != bWasSeen)
	{
		bWasSeen = bSeen;
		if (bSeen)
		{
			ShowHeld();
		}
		Rig->Show(bSeen && !bDead);
		// his own body still throws a shadow on the world, but not on the hands and gun in front of the camera
		for (UPrimitiveComponent* C : { static_cast<UPrimitiveComponent*>(GetMesh()), static_cast<UPrimitiveComponent*>(BodyGun) })
		{
			C->SetFirstPersonPrimitiveType(bSeen ? EFirstPersonPrimitiveType::WorldSpaceRepresentation : EFirstPersonPrimitiveType::None);
		}
		for (USceneComponent* K : BodyGun->GetAttachChildren()) { if (UStaticMeshComponent* Q = Cast<UStaticMeshComponent>(K)) { Q->SetFirstPersonPrimitiveType(BodyGun->FirstPersonPrimitiveType); } }
	}
	if (!bSeen)
	{
		return;
	}
	if (bDead)
	{
		if (bVeiled)
		{
			const ABSGameState* Site = GetWorld()->GetGameState<ABSGameState>();
			if (Site && Site->Bomb) { Site->Bomb->Veil(false); }
			bVeiled = false;
		}
		DeadT += Dt;
		const float F = FMath::Min(1.f, DeadT / 0.6f);
		Camera->SetRelativeLocation(FVector(0.f, 0.f, FMath::Lerp(82.f, -68.f, F * F)));
		Camera->SetWorldRotation(FRotator(Look.Pitch * (1.f - F), Look.Yaw, 38.f * F));
		Camera->SetFieldOfView(UBSAssets::Get(this) ? UBSAssets::Get(this)->FovWide() : 102.5f);
		return;
	}
	// on one knee over the bomb: the gun goes down, both hands go to work, and afterwards the gun comes up again
	const bool bWork = UseSince > 0.f;
	WorkT = bWork ? WorkT + Dt : 0.f;
	WorkDip = FMath::Clamp(WorkDip + (bWork && !bHands ? Dt / 0.14f : -Dt / 0.05f), 0.f, 1.f);
	if (bWork && !bHands && WorkDip >= 1.f)
	{
		bHands = true;
		WorkDip = 0.f;
		Rig->Hold(UBSRig::Work, IsCT());
		Rig->Play(Team == 0 ? TEXT("plant") : TEXT("defuse"));
	}
	else if (!bWork && bHands)
	{
		bHands = false;
		Rig->Hold(Held, IsCT());
		Rig->Play(TEXT("draw"));
	}
	if (const ABSGameState* Site = GetWorld()->GetGameState<ABSGameState>())
	{
		const bool bVeil = bHands && Team == 1;
		if (Site->Bomb && bVeil != bVeiled) { bVeiled = bVeil; Site->Bomb->Veil(bVeil); }
	}
	EyeH = FMath::FInterpTo(EyeH, bWork ? 112.f : IsCrouched() ? 118.f : 172.f, Dt, bWork || EyeH < 116.f ? 8.f : 12.f);
	const bool bGround = GetCharacterMovement()->IsMovingOnGround();
	// stairs and kerbs: the body steps up at once, the eyes follow
	const float FeetZ = float(GetActorLocation().Z) - GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), Up = FeetZ - LastFeet;
	LastFeet = FeetZ;
	if (bGround && bWasOn && FMath::Abs(Up) > 1.5f && FMath::Abs(Up) < 60.f)
	{
		StepOff = FMath::Clamp(StepOff - Up, -45.f, 45.f);
	}
	StepOff = FMath::FInterpTo(StepOff, 0.f, Dt, 13.f);
	// a landing goes through the knees and the arms
	if (bGround && !bWasOn)
	{
		LandV -= FMath::Clamp(-FallV * 0.2f, 0.f, 150.f);
	}
	FallV = bGround ? 0.f : float(GetVelocity().Z);
	bWasOn = bGround;
	const FVector L = GetActorRotation().UnrotateVector(GetVelocity()) / 600.f;
	const FRotator Turn = (Look - LastRot).GetNormalized();
	LastRot = Look;
	const float PerS = Dt > 0.0001f ? 1.f / Dt : 0.f;
	const FVector2D Want(FMath::Clamp(-float(Turn.Yaw) * PerS * 0.0065f, -3.4f, 3.4f), FMath::Clamp(-float(Turn.Pitch) * PerS * 0.0065f, -3.f, 3.f));
	{
		// springs, in small steps so they behave the same at any frame rate
		int32 N = FMath::Clamp(FMath::CeilToInt32(Dt / 0.006f), 1, 12);
		const float H = FMath::Min(Dt, 0.07f) / N;
		for (; N > 0; --N)
		{
			SwayV += ((Want - Sway) * 150.f - SwayV * 17.f) * H;
			Sway += SwayV * H;
			LandV += (-Land * 210.f - LandV * 19.f) * H;
			Land += LandV * H;
		}
	}
	Drift = FMath::VInterpTo(Drift, bGround ? L : FVector(L.X * 0.4f, L.Y * 0.4f, FMath::Clamp(float(L.Z), -1.f, 1.f)), Dt, 7.f);
	// a blast rocks the head: a few waves on top of each other, not a new random spot every frame
	const float Qt = GetWorld()->GetTimeSeconds() * 38.f;
	const FVector Jolt = Shake > 0.f ? FVector(FMath::Sin(Qt * 0.9f) + 0.5f * FMath::Sin(Qt * 2.1f + 1.f), FMath::Sin(Qt * 1.1f + 2.f) + 0.5f * FMath::Sin(Qt * 1.9f), FMath::Sin(Qt + 4.f) + 0.5f * FMath::Sin(Qt * 2.3f + 3.f)) * 5.f * Shake * Shake : FVector::ZeroVector;
	Camera->SetRelativeLocation(FVector(0.f, 0.f, EyeH + StepOff + Land * 0.55f - GetCapsuleComponent()->GetScaledCapsuleHalfHeight()) + Jolt);
	{
		const int32 N = FMath::Clamp(FMath::CeilToInt32(Dt / 0.006f), 1, 12);
		const float H = FMath::Min(Dt, 0.07f) / N;
		for (int32 I = 0; I < N; ++I) { RollV += (Roll * -420.f - RollV * 20.f) * H; Roll += RollV * H; }
		Zip *= FMath::Exp(-Dt * 16.f);
	}
	float RP, RY;
	Pattern(Shot, RP, RY);
	Camera->SetWorldRotation(FRotator(FMath::Clamp(float(FRotator::NormalizeAxis(Look.Pitch)) + RP * 0.5f + Punch.Pitch, -89.f, 89.f), Look.Yaw + RY * 0.5f + Punch.Yaw, Jolt.X * 0.2f + Roll));

	// the scope is there at once: a lens that takes its time feels like a late mouse
	const float Lens = Scope == 1 ? 54.f : Scope == 2 ? 21.2f : UBSAssets::Get(this) ? UBSAssets::Get(this)->FovWide() : 102.5f;
	LensNow = LensNow <= 0.f || FMath::Abs(LensNow - Lens) < 0.2f || Scope ? Lens : FMath::Lerp(LensNow, Lens, 1.f - FMath::Exp(-Dt * 38.f));
	Camera->SetFieldOfView(LensNow - Zip * 0.9f);
	Rig->Hold(bHands ? UBSRig::Work : int32(Held), IsCT());
	Rig->Show(Scope == 0);
	Rig->Open(Def().Slot == 2 && Mags[Held] == 0 && IsLocallyControlled());
	Rig->Step(Dt);
	if (const ABSPlayerState* Own = GetPlayerState<ABSPlayerState>())
	{
		Rig->Count(Own->Kills);
	}

	// the hands do the work; this only lets the gun trail the mouse, move with the steps and take the shock of a shot
	const float Speed = float(GetVelocity().Size2D()) / 600.f;
	const float Clock = GetWorld()->GetTimeSeconds();
	Stride = FMath::FInterpTo(Stride, bGround ? FMath::Min(Speed, 1.f) * (IsCrouched() ? 1.5f : 1.f) : 0.f, Dt, 9.f);
	// in time with the footsteps: one step each 0.36 s at a run
	Bob += Dt * 8.73f * FMath::Clamp(Speed, 0.35f, 1.2f);
	const float Side = FMath::Sin(Bob), Fall = FMath::Cos(Bob * 2.f), Calm = Scope ? 0.f : 1.f - 0.6f * Stride;
	const FVector2D Breath(FMath::Sin(Clock * 0.83f) * 0.07f * Calm, FMath::Sin(Clock * 1.6f) * 0.11f * Calm);
	const float Low = Drift.X > 0.f ? float(Drift.X) : 0.f;
	const FVector Off(-Low * 0.9f - WorkDip * 6.f, Side * 0.75f * Stride + Sway.X * 0.32f - Drift.Y * 0.55f + Breath.X, Fall * 0.42f * Stride + Breath.Y + Sway.Y * 0.28f + Land * 0.22f - Low * 0.45f - Drift.Z * 0.9f - WorkDip * WorkDip * 34.f);
	const FRotator Lean(Sway.Y - Fall * 0.35f * Stride - Drift.Z * 1.6f + Land * 0.12f, Sway.X + Side * 0.45f * Stride, Sway.X * 1.5f + Side * 0.7f * Stride + Drift.Y * 2.2f);
	// the kick turns the gun about the shoulder it rests on, not about the eye
	const FVector Butt(6.f, 15.f, -20.f);
	// in a spray the bullets climb further than the eye does; the barrel goes with them
	const float Lead = Def().Slot < 3 && !Rig->Busy() ? 0.45f : 0.f;
	Climb = FMath::Vector2DInterpTo(Climb, FVector2D(RP, RY) * Lead, Dt, 22.f);
	const FQuat Kq = (Rig->Twist + FRotator(Climb.X, Climb.Y, 0.f)).Quaternion(), Lq = Lean.Quaternion();
	View->SetRelativeLocationAndRotation(Off + Lq.RotateVector(Rig->Push + Butt - Kq.RotateVector(Butt)), Lq * Kq);
}

void ABSCharacter::TickBody(float Dt)
{
	const FVector V = GetVelocity();
	const float Speed = V.Size2D();
	const bool bGround = GetCharacterMovement()->IsMovingOnGround();
	const bool bMine = IsSeen();
	UBSAssets* As = UBSAssets::Get(this);
	if (bDead && LooseIn >= 0.f)
	{
		// the stagger: how fast it carries him, and whether there is a wall in the way
		const FVector Hip = GetMesh()->GetSocketLocation(TEXT("Hips"));
		if (Dt > 0.0001f) { HipV = FMath::Lerp(HipV, (Hip - HipWas) / Dt, 0.35).GetClampedToMaxSize(420.f); }
		HipWas = Hip;
		LooseIn -= Dt;
		FHitResult Wall;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(BSStagger), false, this);
		const FVector Ahead = Hip + HipV.GetSafeNormal2D() * 48.f;
		if (LooseIn <= 0.f || (HipV.Size2D() > 40.f && GetWorld()->LineTraceSingleByObjectType(Wall, Hip, Ahead, FCollisionObjectQueryParams(ECC_WorldStatic), Q)))
		{
			GoLoose(true);
		}
	}
	if (bDead && Limp > 0.f)
	{
		// the last strength leaves him within a second
		Limp = FMath::Max(0.f, Limp - Dt / 0.7f);
		const float K = Limp * Limp;
		GetMesh()->SetAllMotorsAngularDriveParams(520.f * K, 26.f * Limp + 3.f, 0.f);
		if (Limp <= 0.f)
		{
			GetMesh()->SetAllMotorsAngularPositionDrive(false, false);
		}
	}
	if (!As || bDead)
	{
		return;
	}
	if (GetCharacterMovement()->MovementMode == MOVE_Flying && FMath::Abs(V.Z) > 60.f)
	{
		// rung by rung
		StepT -= Dt;
		if (StepT <= 0.f)
		{
			StepT = 0.3f;
			const TSharedPtr<FBSMap> M = GetWorld()->GetGameState<ABSGameState>() ? FBSMap::Get(GetWorld()->GetGameState<ABSGameState>()->MapId) : nullptr;
			As->Play(this, M.IsValid() && M->Id == TEXT("foundry") ? TEXT("foot_metal") : TEXT("foot_wood"), GetActorLocation() - FVector(0.f, 0.f, 60.f), bMine ? 0.14f : 1.f, bMine, 2900.f);
			if (ABSGameMode* Gm = GetWorld()->GetAuthGameMode<ABSGameMode>()) { Gm->Noise(this, GetActorLocation(), 1300.f); }
		}
	}
	if (bGround && Speed > 380.f)
	{
		StepT -= Dt;
		if (StepT <= 0.f)
		{
			StepT = 0.36f;
			// an enemy's steps matter, a friend's don't; and while one is close the wind keeps quiet
			const APlayerController* Pc = GetWorld()->GetFirstPlayerController();
			const ABSCharacter* Ear = Pc ? Cast<ABSCharacter>(Pc->GetViewTarget()) : nullptr;
			const bool bFoe = Ear && IsEnemy(Ear);
			if (bFoe && FVector::DistSquared(Ear->GetActorLocation(), GetActorLocation()) < FMath::Square(2200.f)) { As->HushUntil = GetWorld()->GetTimeSeconds() + 0.8; }
			As->Play(this, TEXT("foot_") + Surface(), GetActorLocation() - FVector(0.f, 0.f, 85.f), bMine ? 0.09f : bFoe ? 1.1f : 0.4f, bMine, 2900.f);
			if (FMath::FRand() < 0.35f)
			{
				As->Play(this, TEXT("foot_gear"), GetActorLocation(), bMine ? 0.04f : 0.22f, bMine, 1100.f);
			}
			if (ABSGameMode* Gm = GetWorld()->GetAuthGameMode<ABSGameMode>())
			{
				Gm->Noise(this, GetActorLocation(), 1300.f);
			}
		}
	}
	UBSAnim* An = Cast<UBSAnim>(GetMesh()->GetAnimInstance());
	if (!An)
	{
		return;
	}
	ReloadT = bReloading ? ReloadT + Dt : 0.f;
	FBSMotion M;
	M.bCT = IsCT(); M.bGround = bGround; M.bCrouch = IsCrouched(); M.bBusy = UseSince > 0.f;
	M.Pitch = float(FRotator::NormalizeAxis(LookRot().Pitch)); M.Yaw = float(GetActorRotation().Yaw);
	M.Vel = V;
	M.Item = FMath::Min<int32>(Held, BSGuns::Num - 1);
	TickWork(Dt);
	if (M.bBusy)
	{
		const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
		M.Busy = Gs ? FMath::Max(0.f, Gs->Clock() - UseSince) : 0.f;
		M.bPlant = Team == 0;
	}
	M.Daze = Dazed();
	if (!bMine && Def().Slot == 1 && !M.bBusy)
	{
		// the barrel doesn't go through a wall he stands against
		FHitResult Wl;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(BSBarrel), false, this);
		const FVector O = GetActorLocation() + FVector(0.f, 0.f, IsCrouched() ? 15.f : 48.f), D = LookRot().Vector();
		M.Wall = GetWorld()->LineTraceSingleByObjectType(Wl, O, O + D * 100.f, FCollisionObjectQueryParams(ECC_WorldStatic), Q) ? FMath::Clamp((98.f - float(Wl.Distance)) / 40.f, 0.f, 1.f) : 0.f;
	}
	M.Reload = bReloading && Def().Reload > 0.f ? FMath::Min(1.f, ReloadT / Def().Reload) : -1.f;
	An->Drive(As, M, Dt);
}
