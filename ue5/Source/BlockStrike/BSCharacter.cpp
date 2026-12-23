#include "BSCharacter.h"
#include "BSAnim.h"
#include "BSAssets.h"
#include "BSGame.h"
#include "BSMovement.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"

namespace
{
	// the browser game's hit capsules: from bone, to bone, radius in cm, part (1 body, 2 head, 3 leg)
	struct FCap { const TCHAR* A; const TCHAR* B; float R; int32 Part; };
	const FCap Caps[] = {
		{ TEXT("Head"), TEXT("HeadTop_End"), 10.6f, 2 }, { TEXT("Neck"), TEXT("Head"), 7.8f, 1 }, { TEXT("Spine1"), TEXT("Spine2"), 16.8f, 1 }, { TEXT("Hips"), TEXT("Spine1"), 15.2f, 1 },
		{ TEXT("LeftUpLeg"), TEXT("RightUpLeg"), 11.5f, 1 }, { TEXT("LeftArm"), TEXT("RightArm"), 10.8f, 1 }, { TEXT("LeftArm"), TEXT("LeftForeArm"), 7.f, 1 }, { TEXT("LeftForeArm"), TEXT("LeftHand"), 5.8f, 1 },
		{ TEXT("RightArm"), TEXT("RightForeArm"), 7.f, 1 }, { TEXT("RightForeArm"), TEXT("RightHand"), 5.8f, 1 }, { TEXT("LeftUpLeg"), TEXT("LeftLeg"), 10.f, 3 }, { TEXT("LeftLeg"), TEXT("LeftFoot"), 8.2f, 3 },
		{ TEXT("LeftFoot"), TEXT("LeftToeBase"), 5.6f, 3 }, { TEXT("RightUpLeg"), TEXT("RightLeg"), 10.f, 3 }, { TEXT("RightLeg"), TEXT("RightFoot"), 8.2f, 3 }, { TEXT("RightFoot"), TEXT("RightToeBase"), 5.6f, 3 } };
}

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
	Camera->FirstPersonScale = 0.4f;

	View = CreateDefaultSubobject<USceneComponent>(TEXT("View"));
	View->SetupAttachment(Camera);

	auto Part = [this](const TCHAR* Name)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(View);
		C->SetRelativeRotation(FRotator(0.f, 90.f, 0.f)); // the model looks along -Y
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetOnlyOwnerSee(true);
		C->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
		C->SetCastShadow(false);
		return C;
	};
	Gun = Part(TEXT("Gun"));
	GunMag = Part(TEXT("GunMag"));
	GunSlide = Part(TEXT("GunSlide"));
	Arms = Part(TEXT("Arms"));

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
}

void ABSCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABSCharacter, Team);
	DOREPLIFETIME(ABSCharacter, Health);
	DOREPLIFETIME(ABSCharacter, bDead);
	DOREPLIFETIME(ABSCharacter, bReloading);
	DOREPLIFETIME(ABSCharacter, DeathDir);
	DOREPLIFETIME_CONDITION(ABSCharacter, Held, COND_SkipOwner);
}

void ABSCharacter::BeginPlay()
{
	Super::BeginPlay();
	Dress();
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
	GetCharacterMovement()->MaxWalkSpeed = Def().Speed;
	GetCharacterMovement()->MaxWalkSpeedCrouched = Def().Speed * 0.34f;
	const FString K = Def().Key;
	BodyGun->SetStaticMesh(As->Mesh(TEXT("TP_") + K));
	if (Team != 255)
	{
		Arms->SetStaticMesh(As->Mesh(FString::Printf(TEXT("FP_%s_arms%s"), *K, IsCT() ? TEXT("CT") : TEXT("T"))));
	}
	Gun->SetStaticMesh(As->Mesh(FString::Printf(TEXT("FP_%s_gun"), *K)));
	GunMag->SetStaticMesh(IsKnife() ? nullptr : As->Mesh(FString::Printf(TEXT("FP_%s_mag"), *K)));
	GunSlide->SetStaticMesh(IsKnife() ? nullptr : As->Mesh(FString::Printf(TEXT("FP_%s_slide"), *K)));
}

void ABSCharacter::Equip(int32 G)
{
	if (bDead || G < 0 || G >= BSGuns::Num || G == Held)
	{
		return;
	}
	if (Def().Slot != 3 || BSGuns::List[G].Slot != 3)
	{
		LastSlot = Def().Slot;
	}
	Held = (uint8)G;
	ReloadLeft = 0.f;
	Shot = 0.f;
	Scope = 0;
	bResume = false;
	DrawT = 0.4f;
	NextFire = GetWorld()->GetTimeSeconds() + 0.45f;
	ShowHeld();
	if (!HasAuthority())
	{
		ServerEquip((uint8)G);
	}
	if (UBSAssets* As = UBSAssets::Get(this))
	{
		if (IsPlayerControlled())
		{
			As->Play(this, IsKnife() ? TEXT("blade_draw") : TEXT("ui_switch"), FVector::ZeroVector, 0.6f, true);
		}
	}
}

void ABSCharacter::ServerEquip_Implementation(uint8 G)
{
	if (G < BSGuns::Num && !bDead)
	{
		Held = G;
		bReloading = false;
		ShowHeld();
	}
}

void ABSCharacter::EquipSlot(int32 Slot)
{
	Equip(Slot == 1 ? Rifle : Slot == 2 ? int32(BSGuns::Deagle) : Slot == 3 ? Knife : Held);
}

void ABSCharacter::NextSlot(int32 Step)
{
	EquipSlot(Step == 0 ? LastSlot : (Def().Slot - 1 + Step + 3) % 3 + 1);
}

void ABSCharacter::Aim()
{
	if (IsKnife())
	{
		Swing(true);
	}
	else if (Def().bSniper && ReloadLeft <= 0.f && !bDead)
	{
		Scope = (Scope + 1) % 3;
		bResume = false;
		if (UBSAssets* As = UBSAssets::Get(this))
		{
			As->Play(this, TEXT("hand_zoom"), FVector::ZeroVector, 0.6f, true);
		}
	}
}

void ABSCharacter::Swing(bool bHard)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (bDead || Now < NextFire)
	{
		return;
	}
	NextFire = Now + (bHard ? 1.f : 0.45f);
	SwingT = 1.f;
	UBSAssets* As = UBSAssets::Get(this);
	if (As)
	{
		As->Play(this, TEXT("blade_swish"), GetActorLocation(), 0.7f, IsPlayerControlled(), 1200.f);
	}
	const FVector O = EyePos(), D = GetControlRotation().Vector();
	const float Reach = bHard ? 160.f : 190.f;
	FHitResult Hit;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BSKnife), true, this);
	const bool bWall = GetWorld()->LineTraceSingleByChannel(Hit, O, O + D * Reach, ECC_Visibility, Q);
	const float Max = bWall ? Hit.Distance : Reach;
	ABSCharacter* Victim = nullptr;
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
	{
		if (*It != this && !It->bDead && It->Team != Team && FMath::PointDistToSegment(It->GetActorLocation() + FVector(0.f, 0.f, 25.f), O, O + D * Max) < 60.f)
		{
			Victim = *It;
			break;
		}
	}
	ServerFire(O, O + D * (Victim ? float(FVector::Dist(O, Victim->GetActorLocation())) : Max), Victim, bHard ? 5 : 4);
	if (Victim && As)
	{
		HitMark = 0.18f;
		bHitHead = false;
		As->Play(this, TEXT("blade_stab"), FVector::ZeroVector, 0.8f, true);
	}
	else if (bWall && As)
	{
		As->Play(this, TEXT("blade_clink"), Hit.ImpactPoint, 0.6f, false, 1500.f);
	}
}

void ABSCharacter::MultiSwing_Implementation()
{
	UBSAssets* As = UBSAssets::Get(this);
	if (As && !IsLocallyControlled())
	{
		As->Play(this, TEXT("blade_swish"), GetActorLocation(), 0.7f, false, 1200.f);
	}
}

FVector ABSCharacter::EyePos() const
{
	return IsLocallyControlled() && IsPlayerControlled() ? Camera->GetComponentLocation() : GetActorLocation() + FVector(0.f, 0.f, (IsCrouched() ? 118.f : 172.f) - GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

void ABSCharacter::Pattern(float S, float& Pitch, float& Yaw) const
{
	Pitch = 9.5f * (1.f - FMath::Exp(-S / 4.2f)) * Def().PScale;
	Yaw = S < 7.f ? 0.25f * FMath::Sin(S * 1.7f) * FMath::Min(1.f, Def().PScale) : Def().YawAmp * FMath::Sin((S - 7.f) * 0.42f);
}

int32 ABSCharacter::RayHit(const FVector& O, const FVector& D, float Max, float& T) const
{
	const USkeletalMeshComponent* M = GetMesh();
	int32 Best = 0;
	if (!M->GetSkeletalMeshAsset())
	{
		return 0;
	}
	const FVector End = O + D * Max;
	for (const FCap& C : Caps)
	{
		if (M->GetBoneIndex(C.A) == INDEX_NONE || M->GetBoneIndex(C.B) == INDEX_NONE)
		{
			continue;
		}
		const FVector A = M->GetSocketLocation(C.A), B = M->GetSocketLocation(C.B);
		FVector P1, P2;
		FMath::SegmentDistToSegmentSafe(O, End, A, B, P1, P2);
		if (FVector::DistSquared(P1, P2) <= C.R * C.R)
		{
			const float Dist = FMath::Max(0.f, float((P1 - O) | D) - C.R * 0.7f);
			if (!Best || Dist < T)
			{
				T = Dist;
				Best = C.Part;
			}
		}
	}
	return Best;
}

void ABSCharacter::StartReload()
{
	if (bDead || ReloadLeft > 0.f || IsKnife() || Mags[Held] >= Def().Mag || Reserves[Held] <= 0)
	{
		return;
	}
	ReloadLeft = Def().Reload;
	Scope = 0;
	bResume = false;
	ServerReload();
	if (UBSAssets* As = UBSAssets::Get(this))
	{
		As->Play(this, FString(TEXT("hand_rel_")) + Def().Key, GetActorLocation(), 0.8f, IsPlayerControlled(), 1500.f);
	}
}

void ABSCharacter::ServerReload_Implementation()
{
	bReloading = true;
	FTimerHandle H;
	GetWorldTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [this]() { bReloading = false; }), Def().Reload, false);
}

void ABSCharacter::Fire()
{
	const float Now = GetWorld()->GetTimeSeconds();
	const FBSGun& G = Def();
	--Mags[Held];
	NextFire = FMath::Max(NextFire + G.Interval, Now + G.Interval * 0.5f);
	bTrigger = false;
	float RP, RY;
	Pattern(Shot, RP, RY);

	const float Speed = GetVelocity().Size2D();
	const float MoveF = FMath::Clamp((Speed - 0.34f * G.Speed) / (0.66f * G.Speed), 0.f, 1.f);
	const bool bGround = GetCharacterMovement()->IsMovingOnGround();
	const float LandF = bGround ? G.Air * 0.5f * FMath::Clamp(1.f - (Now - LandT) / 0.3f, 0.f, 1.f) : G.Air;
	const float Inacc = ((G.bSniper && !Scope && IsPlayerControlled() ? 7.f : G.Base) + MoveF * G.Move + LandF + (G.bSemi ? Shot * 1.5f : G.bSniper ? 0.f : FMath::Min(Shot, 12.f) * 0.06f)) * (IsCrouched() ? 0.7f : 1.f) + BotSpread;
	const float R = Inacc * FMath::Sqrt(FMath::FRand()), Th = FMath::FRand() * 2.f * PI;
	const bool bBot = !IsPlayerControlled();
	const FRotator Aim = GetControlRotation() + FRotator((bBot ? RP * 0.25f : RP) + FMath::Sin(Th) * R, (bBot ? RY * 0.25f : RY) + FMath::Cos(Th) * R, 0.f);
	Shot += 1.f;
	LastShot = Now;

	const FVector O = EyePos(), D = Aim.Vector();
	FHitResult Hit;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BSShot), true, this);
	const bool bSolid = GetWorld()->LineTraceSingleByChannel(Hit, O, O + D * 16000.f, ECC_Visibility, Q);
	float Best = bSolid ? Hit.Distance : 16000.f;
	ABSCharacter* Victim = nullptr;
	int32 Part = 0;
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
	{
		if (*It == this || It->bDead || It->Team == Team)
		{
			continue;
		}
		float T = 0.f;
		if (const int32 P = It->RayHit(O, D, Best, T))
		{
			Best = T;
			Part = P;
			Victim = *It;
		}
	}
	const FVector End = O + D * Best;
	ServerFire(O, End, Victim, (uint8)Part);

	Kick = FMath::Min(Kick + G.Kick, 0.12f);
	KickRot = FMath::Min(KickRot + G.KickRot, 0.32f);
	SlideBack = 1.f;
	FlashT = 0.045f;
	Impact(End, Victim ? -D : Hit.ImpactNormal, bSolid && !Victim);
	if (G.bSniper && Scope)
	{
		// the scope drops for the bolt, then comes back
		ScopeWas = Scope;
		Scope = 0;
		bResume = true;
	}
	UBSAssets* As = UBSAssets::Get(this);
	if (As && G.bSniper && !bBot)
	{
		As->Play(this, TEXT("hand_bolt_awp"), FVector::ZeroVector, 0.7f, true);
	}
	if (Victim)
	{
		if (!bBot)
		{
			HitMark = 0.18f;
			bHitHead = Part == 2;
		}
		if (As && !bBot)
		{
			As->Play(this, Part == 2 ? TEXT("body_head") : TEXT("body_hit"), FVector::ZeroVector, 0.8f, true);
		}
	}
	if (As)
	{
		if (bBot)
		{
			As->Play(this, FString(TEXT("near_")) + G.Key, O, 1.f, false, Held == BSGuns::M4 ? 5000.f : 12000.f);
		}
		else
		{
			As->Play(this, FString(TEXT("own_")) + G.Key, FVector::ZeroVector, 0.9f, true);
		}
	}
}

void ABSCharacter::Impact(const FVector& End, const FVector& Normal, bool bSolid)
{
	if (!bSolid || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	UBSAssets* As = UBSAssets::Get(this);
	if (!As)
	{
		return;
	}
	if (UMaterialInterface* Hole = As->Material(TEXT("M_BulletHole")))
	{
		FRotator R = (-Normal).Rotation();
		R.Roll = FMath::FRand() * 360.f;
		if (UDecalComponent* Dc = UGameplayStatics::SpawnDecalAtLocation(this, Hole, FVector(4.f, 7.f, 7.f), End, R, 40.f))
		{
			Dc->SetFadeScreenSize(0.002f);
		}
	}
	As->Play(this, TEXT("imp_rock"), End, 0.7f, false, 2500.f);
}

void ABSCharacter::ServerFire_Implementation(FVector_NetQuantize Start, FVector_NetQuantize End, ABSCharacter* Victim, uint8 Part)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (bDead || Now < ServerNext)
	{
		return;
	}
	const FBSGun& G = Def();
	const bool bKnife = G.Slot == 3;
	ServerNext = Now + G.Interval * 0.45f;
	// a shot has to come from the shooter, and a hit has to be near the man it claims
	if (FVector::Dist(Start, GetActorLocation()) > 350.f)
	{
		return;
	}
	if (bKnife)
	{
		MultiSwing();
		if (IsValid(Victim) && !Victim->bDead && Victim->Team != Team && FVector::Dist(Victim->GetActorLocation(), GetActorLocation()) < 330.f)
		{
			const FVector To = (GetActorLocation() - Victim->GetActorLocation()).GetSafeNormal2D();
			const bool bBack = (Victim->GetActorForwardVector() | To) < -0.3f;
			Victim->DeathDir = -To;
			Victim->Hurt(Part == 5 ? (bBack ? 180.f : 65.f) : (bBack ? 90.f : 40.f), this, false);
		}
		return;
	}
	FHitResult Hit;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BSShotCheck), true, this);
	const FVector D = (FVector(End) - FVector(Start)).GetSafeNormal();
	const bool bWall = GetWorld()->LineTraceSingleByChannel(Hit, Start, FVector(End) + D * 4.f, ECC_Visibility, Q);
	if (IsValid(Victim) && !Victim->bDead && Victim->Team != Team && Part >= 1 && Part <= 3)
	{
		const bool bNear = FMath::PointDistToSegment(End, Victim->GetActorLocation() - FVector(0.f, 0.f, 95.f), Victim->GetActorLocation() + FVector(0.f, 0.f, 95.f)) < 220.f;
		if (bNear && (!bWall || Hit.Distance > FVector::Dist(Start, End) - 30.f))
		{
			const float Fall = FMath::Pow(G.Falloff, float(FVector::Dist(Start, End)) / 1200.f);
			Victim->DeathDir = D;
			Victim->Hurt(FMath::RoundToFloat(G.Damage * Fall * (Part == 2 ? 4.f : Part == 3 ? 0.75f : 1.f)), this, Part == 2);
		}
	}
	MultiFire(End, bWall ? FVector(Hit.ImpactNormal) : FVector::UpVector, bWall && !Victim);
}

void ABSCharacter::MultiFire_Implementation(FVector_NetQuantize End, FVector_NetQuantizeNormal Normal, bool bSolid)
{
	// whoever fired has already shown it to himself
	if (IsLocallyControlled())
	{
		return;
	}
	FlashT = 0.045f;
	Impact(End, Normal, bSolid);
	if (UBSAssets* As = UBSAssets::Get(this))
	{
		As->Play(this, FString(TEXT("near_")) + Def().Key, GetActorLocation(), 1.f, false, Held == BSGuns::M4 ? 5000.f : 12000.f);
	}
}

void ABSCharacter::Hurt(float Amount, ABSCharacter* From, bool bHead)
{
	static const bool bPictures = FParse::Param(FCommandLine::Get(), TEXT("BSShots"));
	if (!HasAuthority() || bDead || (bPictures && IsPlayerControlled()))
	{
		return;
	}
	Health -= Amount;
	if (IsPlayerControlled())
	{
		ClientHurt(bHead);
	}
	if (Health <= 0.f)
	{
		Health = 0.f;
		bDead = true;
		OnRep_Dead();
		if (ABSGameMode* GM = GetWorld()->GetAuthGameMode<ABSGameMode>())
		{
			GM->Killed(this, From, bHead);
		}
	}
}

void ABSCharacter::ClientHurt_Implementation(bool bHead)
{
	HurtFlash = 1.f;
	if (UBSAssets* As = UBSAssets::Get(this))
	{
		As->Play(this, TEXT("body_hurt"), FVector::ZeroVector, 0.8f, true);
	}
}

void ABSCharacter::OnRep_Dead()
{
	if (!bDead)
	{
		return;
	}
	bFire = false;
	DeadT = 0.f;
	GetCharacterMovement()->DisableMovement();
	GetCharacterMovement()->StopMovementImmediately();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	View->SetVisibility(false, true);
	if (UBSAssets* As = UBSAssets::Get(this))
	{
		As->Play(this, TEXT("body_die"), GetActorLocation(), 0.9f, false, 3000.f);
		USkeletalMeshComponent* M = GetMesh();
		if (M->GetPhysicsAsset())
		{
			// the body falls by itself, pushed the way the bullet went
			M->SetCollisionProfileName(TEXT("Ragdoll"));
			M->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
			M->SetSimulatePhysics(true);
			M->SetPhysicsLinearVelocity(GetVelocity() * 0.6f);
			M->AddImpulse(FVector(DeathDir) * 260.f + FVector(0.f, 0.f, 60.f), TEXT("Spine1"), true);
		}
		else if (UBSAnim* An = Cast<UBSAnim>(GetMesh()->GetAnimInstance()))
		{
			An->Play(As->Clip(IsCT(), FMath::RandBool() ? TEXT("dieB") : TEXT("dieF")), 1.f, false, 0.1f);
		}
	}
}

void ABSCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	LandT = GetWorld()->GetTimeSeconds();
	if (UBSAssets* As = UBSAssets::Get(this))
	{
		As->Play(this, TEXT("foot_land_hard"), GetActorLocation(), 0.4f, IsLocallyControlled() && IsPlayerControlled(), 1500.f);
	}
}

void ABSCharacter::Tick(float Dt)
{
	Super::Tick(Dt);
	const float Now = GetWorld()->GetTimeSeconds();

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
		if (bResume && Now >= NextFire - 0.12f)
		{
			bResume = false;
			Scope = Def().bSniper && Mags[Held] > 0 ? ScopeWas : 0;
		}
		if (bFire && IsKnife())
		{
			Swing(false);
		}
		else if (bFire && (!Def().bSemi || bTrigger || !IsPlayerControlled()) && ReloadLeft <= 0.f && Now >= NextFire)
		{
			if (Mags[Held] > 0)
			{
				Fire();
			}
			else
			{
				StartReload();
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
	const float Mv = FMath::Clamp((float(GetVelocity().Size2D()) - 204.f) / 396.f, 0.f, 1.f);
	Spread = (Def().Base + Mv * Def().Move + (GetCharacterMovement()->IsFalling() ? Def().Air : 0.f) + FMath::Min(Shot, 12.f) * 0.12f) * (IsCrouched() ? 0.7f : 1.f);
	TickView(Dt);
	TickBody(Dt);
}

void ABSCharacter::TickView(float Dt)
{
	HitMark = FMath::Max(0.f, HitMark - Dt);
	HurtFlash = FMath::Max(0.f, HurtFlash - Dt * 2.f);
	FlashT = FMath::Max(0.f, FlashT - Dt);
	Flash->SetIntensity(FlashT > 0.f && Held != BSGuns::M4 ? 6000.f : 0.f);
	if (!IsLocallyControlled() || !IsPlayerControlled())
	{
		return;
	}
	const FRotator Look = GetControlRotation();
	if (bDead)
	{
		DeadT += Dt;
		const float F = FMath::Min(1.f, DeadT / 0.6f);
		Camera->SetRelativeLocation(FVector(0.f, 0.f, FMath::Lerp(82.f, -68.f, F * F)));
		Camera->SetWorldRotation(FRotator(Look.Pitch * (1.f - F), Look.Yaw, 38.f * F));
		return;
	}
	EyeH = FMath::FInterpTo(EyeH, IsCrouched() ? 118.f : 172.f, Dt, 12.f);
	Camera->SetRelativeLocation(FVector(0.f, 0.f, EyeH - GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
	float RP, RY;
	Pattern(Shot, RP, RY);
	Camera->SetWorldRotation(FRotator(FMath::Clamp(float(FRotator::NormalizeAxis(Look.Pitch)) + RP * 0.5f, -89.f, 89.f), Look.Yaw + RY * 0.5f, 0.f));

	Camera->SetFieldOfView(Scope == 1 ? 54.f : Scope == 2 ? 21.2f : 102.5f);
	View->SetVisibility(Scope == 0, true);

	// the gun follows the hands: sway behind the mouse, bob with the steps, kick with the shots, drop away for a reload
	Kick = FMath::FInterpTo(Kick, 0.f, Dt, 11.f);
	KickRot = FMath::FInterpTo(KickRot, 0.f, Dt, 9.f);
	SlideBack = FMath::Max(0.f, SlideBack - Dt * 14.f);
	const FRotator Turn = (Look - LastRot).GetNormalized();
	LastRot = Look;
	const FVector2D Want(FMath::Clamp(-float(Turn.Yaw) * 0.5f, -3.f, 3.f), FMath::Clamp(-float(Turn.Pitch) * 0.5f, -3.f, 3.f));
	Sway = FMath::Vector2DInterpTo(Sway, Want, Dt, 9.f);
	const float Speed = GetVelocity().Size2D() / 600.f;
	const bool bGround = GetCharacterMovement()->IsMovingOnGround();
	Bob += Dt * (bGround ? 9.5f * FMath::Min(Speed, 1.f) : 0.f);
	const float BobK = bGround ? FMath::Min(Speed, 1.f) : 0.f;
	const float Breath = FMath::Sin(GetWorld()->GetTimeSeconds() * 1.6f) * 0.12f;
	const float Rl = ReloadLeft > 0.f ? FMath::Sin(PI * FMath::Clamp(1.f - ReloadLeft / Def().Reload, 0.f, 1.f)) : 0.f;
	DrawT = FMath::Max(0.f, DrawT - Dt);
	SwingT = FMath::Max(0.f, SwingT - Dt * 3.2f);
	const float Up = FMath::Square(DrawT / 0.4f), Sw = FMath::Sin(PI * SwingT);
	View->SetRelativeLocation(FVector(Sw * 14.f - Kick * 100.f * 0.55f, FMath::Sin(Bob) * 0.7f * BobK + Sway.X * 0.35f, -FMath::Abs(FMath::Cos(Bob)) * 0.8f * BobK + Breath + Sway.Y * 0.3f - Rl * 11.f - Up * 26.f));
	View->SetRelativeRotation(FRotator(KickRot * 9.f + Sway.Y - Rl * 24.f - Up * 40.f - Sw * 10.f, Sway.X - Sw * 34.f, Sway.X * 1.4f - Rl * 18.f));
	GunSlide->SetRelativeLocation(FVector(-SlideBack * 6.f, 0.f, 0.f));
	const float MagOut = ReloadLeft > 0.f ? FMath::Clamp(FMath::Min((Def().Reload - ReloadLeft - 0.35f) * 5.f, (ReloadLeft - 0.95f) * 5.f), 0.f, 1.f) : 0.f;
	GunMag->SetRelativeLocation(FVector(0.f, 0.f, -MagOut * 22.f));
}

void ABSCharacter::TickBody(float Dt)
{
	const FVector V = GetVelocity();
	const float Speed = V.Size2D();
	const bool bGround = GetCharacterMovement()->IsMovingOnGround();
	const bool bMine = IsLocallyControlled() && IsPlayerControlled();
	UBSAssets* As = UBSAssets::Get(this);
	if (!As || bDead)
	{
		return;
	}
	if (bGround && Speed > 380.f)
	{
		StepT -= Dt;
		if (StepT <= 0.f)
		{
			StepT = 0.36f;
			As->Play(this, TEXT("foot_concrete"), GetActorLocation() - FVector(0.f, 0.f, 85.f), bMine ? 0.3f : 0.75f, bMine, 2600.f);
		}
	}
	UBSAnim* An = Cast<UBSAnim>(GetMesh()->GetAnimInstance());
	if (!An)
	{
		return;
	}
	FName Clip = TEXT("idle");
	float Rate = 1.f;
	if (!bGround && FMath::Abs(V.Z) > 60.f)
	{
		Clip = TEXT("air");
	}
	else if (IsCrouched())
	{
		Clip = Speed > 25.f ? TEXT("cwalk") : TEXT("cidle");
		Rate = Speed > 25.f ? FMath::Clamp(Speed / 170.f, 0.5f, 1.6f) : 1.f;
	}
	else if (Speed > 25.f)
	{
		const FVector L = GetActorRotation().UnrotateVector(V.GetSafeNormal2D());
		if (FMath::Abs(L.Y) > 0.8f)
		{
			Clip = L.Y > 0.f ? TEXT("right") : TEXT("left");
			Rate = FMath::Clamp(Speed / 330.f, 0.5f, 1.8f);
		}
		else if (L.X < -0.3f)
		{
			Clip = TEXT("back");
			Rate = FMath::Clamp(Speed / 300.f, 0.5f, 1.8f);
		}
		else
		{
			Clip = Speed > 350.f ? TEXT("run") : TEXT("walk");
			Rate = Speed > 350.f ? FMath::Clamp(Speed / 540.f, 0.7f, 1.3f) : FMath::Clamp(Speed / 200.f, 0.5f, 1.5f);
		}
	}
	else if (bReloading)
	{
		Clip = TEXT("reload");
	}
	if (Def().Slot != 1)
	{
		// one-handed versions of the same moves
		const FString N = Clip.ToString();
		if (N == TEXT("idle") || N == TEXT("walk") || N == TEXT("run") || N == TEXT("left") || N == TEXT("right"))
		{
			Clip = FName(*(TEXT("p") + N));
		}
	}
	An->Play(As->Clip(IsCT(), Clip), Rate, true);
}
