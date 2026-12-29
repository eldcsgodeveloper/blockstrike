#include "BSKillCam.h"
#include "BSDemo.h"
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
#include "Camera/PlayerCameraManager.h"
#include "Components/PoseableMeshComponent.h"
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
	PrimaryActorTick.bCanEverTick = true; // does nothing, but his parts wait for it, and it waits for whoever moves him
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
	}
	if (bEyes && RigHeld != M.Held)
	{
		RigHeld = M.Held;
		const ABSCharacter* Who_ = M.Who.Get();
		const ABSPlayerState* Ps = Who_ ? Who_->GetPlayerState<ABSPlayerState>() : nullptr;
		Rig->Hold(Held, M.Team == 1);
		Rig->Paint(M.Finish);
		Rig->Stick(Ps && !M.Finish.IsEmpty() == !Ps->Finish(UBSProfile::WeaponKey(Held)).IsEmpty() ? Ps->Sticks(UBSProfile::WeaponKey(Held)) : TArray<FString>());
	}
	const float High = M.bCrouch ? 118.f : 172.f;
	Eye = M.Eye > 0.f ? M.Eye : bNew ? High : FMath::FInterpTo(Eye, High, Dt, 12.f);
	bNew = false;
	Camera->SetRelativeLocation(FVector(0.f, 0.f, Eye));
	Camera->SetWorldRotation(M.Look);
	Camera->SetFieldOfView(M.Scope == 1 ? 54.f : M.Scope == 2 ? 21.2f : As->FovWide() * (1.f - 0.13f * Close));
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
	if (M.bDead && M.Pose)
	{
		bDown = true;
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

void ABSPuppet::Lie(const FBSPose& A, const FBSPose& B, float K)
{
	USkeletalMesh* Sk = Body->GetSkeletalMeshAsset();
	if (!Sk) { return; }
	if (!Dead)
	{
		Dead = NewObject<UPoseableMeshComponent>(this);
		Dead->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Dead->SetupAttachment(Root);
		Dead->SetAbsolute(true, true, true);
		Dead->SetOwnerNoSee(true);
		Dead->SetSkinnedAssetAndUpdate(Sk);
		for (int32 I = 0; I < Body->GetNumMaterials(); ++I) { Dead->SetMaterial(I, Body->GetMaterial(I)); }
		Dead->RegisterComponent();
	}
	bDown = true;
	Body->SetVisibility(false);
	Gun->SetVisibility(false);
	// once he lies still there is nothing to do
	if (&A == &B && Lain == &A) { return; }
	Lain = &A == &B ? &A : nullptr;
	const FReferenceSkeleton& Bones = Sk->GetRefSkeleton();
	const int32 N = Bones.GetNum();
	if (A.Bones.Num() != N || B.Bones.Num() != N || Dead->BoneSpaceTransforms.Num() != N) { return; }
	TArray<FTransform, TInlineAllocator<96>> C;
	C.SetNum(N);
	for (int32 I = 0; I < N; ++I)
	{
		C[I].Blend(A.Bones[I], B.Bones[I], K);
		const int32 P = Bones.GetParentIndex(I);
		Dead->BoneSpaceTransforms[I] = P < 0 ? C[I] : C[I].GetRelativeTransform(C[P]);
	}
	FTransform W;
	W.Blend(A.At, B.At, K);
	Dead->SetWorldTransform(W);
	Dead->RefreshBoneTransforms();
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
	if (Scribe && !bOn) { Scribe->Note(uint8(What), P, By ? By->GetUniqueID() : 0u, bHead, GetWorld()->GetTimeSeconds()); }
	if (!bOn) { Events.Add({ float(GetWorld()->GetTimeSeconds()), What, P, By ? By->GetUniqueID() : 0u, bHead }); }
}

void ABSKillCam::Kill(ABSCharacter* By, ABSCharacter* Victim, bool bHead, int32 With)
{
	if (!By || !Victim || By == Victim || bOn)
	{
		return;
	}
	Star = By;
	StarId = By->GetUniqueID();
	if (Scribe) { Scribe->Kill(StarId, Victim->GetUniqueID(), uint8(With), By->Team, bHead, GetWorld()->GetTimeSeconds()); }
	{
		// what it is worth: a person's more than a bot's, one against several most of all
		int32 Mates = 0, Foes = 0;
		for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It) { if (!It->bDead && *It != By && *It != Victim) { ++(It->Team == By->Team ? Mates : Foes); } }
		const APlayerState* Pl = By->GetPlayerState();
		Kills.Add({ float(GetWorld()->GetTimeSeconds()), StarId, 1.f + (bHead ? 0.3f : 0.f) + (Pl && !Pl->IsABot() ? 0.7f : 0.f) + (!Mates ? 0.5f + 0.25f * Foes : 0.f) + (With >= BSGuns::Karambit ? 1.f : 0.f), bHead, Pl ? Pl->GetPlayerName() : FString(), By->Team });
		JudgeAt = Kills.Last().T + 1.25f;
	}
	LastKill = GetWorld()->GetTimeSeconds();
	const APlayerState* S = By->GetPlayerState();
	Killer = S ? S->GetPlayerName() : FString();
	KillerTeam = By->Team;
}

void ABSKillCam::Judge()
{
	JudgeAt = -1.f;
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	if (!Kills.Num() || !Gs || Gs->Mode != EBSMode::Bomb || Tape.Num() < 20) { return; }
	// back from his last one, as long as no gap is too long and it is still on the tape
	const uint32 Id = Kills.Last().Id;
	TArray<float> L;
	float Sum = 0.f, Before_ = Kills.Last().T;
	for (int32 I = Kills.Num() - 1; I >= 0; --I)
	{
		if (Kills[I].Id != Id) { continue; }
		if (Before_ - Kills[I].T > 9.f || Kills[I].T - 1.5f < Tape[0]->T) { break; }
		Before_ = Kills[I].T;
		L.Insert(Kills[I].T, 0);
		Sum += Kills[I].Worth;
	}
	const float Score = Sum * (1.f + 0.35f * (L.Num() - 1));
	if (!L.Num() || Score <= Best.Score) { return; }
	Best.Score = Score; Best.Kills = L; Best.Id = Id; Best.Name = Killer; Best.Team = KillerTeam;
	const float From = L[0] - 2.5f;
	Best.Tape = Tape.FilterByPredicate([From](const TSharedPtr<FSnap>& S) { return S->T >= From; });
	Best.Events = Events.FilterByPredicate([From](const FEvent& E) { return E.T >= From; });
}

/** Between two kills nothing happens: on to a moment before the next. */
TArray<ABSKillCam::FShot> ABSKillCam::Edit(const FPlay& B)
{
	TArray<FShot> L;
	for (const float T : B.Kills)
	{
		if (L.Num() && T - 2.f <= L.Last().To) { L.Last().To = T + 1.2f; L.Last().Kills.Add(T); continue; }
		FShot& S = L.AddDefaulted_GetRef();
		S.From = FMath::Max(T - 2.2f, B.Tape.Num() ? B.Tape[0]->T : 0.f);
		S.To = T + 1.2f; S.Id = B.Id; S.Name = B.Name; S.Team = B.Team;
		S.Kills.Add(T);
	}
	if (L.Num()) { L.Last().bLast = true; }
	return L;
}

/** How fast the tape runs: slowly round a kill, slowest round the last. */
float ABSKillCam::Rate(const FShot& S, float T, float* Slow)
{
	float R = 1.f, Deep = 0.f;
	for (int32 I = 0; I < S.Kills.Num(); ++I)
	{
		const bool bEnd = S.bLast && I == S.Kills.Num() - 1;
		const float X = T - S.Kills[I];
		const float K = bEnd ? FMath::SmoothStep(-0.30f, -0.09f, X) * (1.f - FMath::SmoothStep(0.36f, 0.62f, X)) : FMath::SmoothStep(-0.15f, -0.04f, X) * (1.f - FMath::SmoothStep(0.08f, 0.24f, X));
		R = FMath::Min(R, FMath::Lerp(1.f, bEnd ? 0.2f : 0.5f, K));
		Deep = FMath::Max(Deep, K * (bEnd ? 1.f : 0.35f));
	}
	if (Slow) { *Slow = Deep; }
	return R;
}

float ABSKillCam::Runs(const TArray<FShot>& L)
{
	float Sum = 0.f;
	for (const FShot& S : L) { for (float T = S.From; T < S.To; T += 0.01f) { Sum += 0.01f / Rate(S, T); } }
	return Sum;
}

float ABSKillCam::Length() const
{
	return Best.Tape.Num() < 20 || Best.Score <= (BSSave::IsTest() ? 0.5f : 2.4f) ? 0.f : Runs(Edit(Best)) + 0.3f;
}

/** The last three of the round, whoever made them; the same man's run on if they are close together. */
void ABSKillCam::Plan()
{
	Shots.Reset();
	const float Now = GetWorld()->GetTimeSeconds();
	for (int32 I = FMath::Max(0, Kills.Num() - 3); I < Kills.Num(); ++I)
	{
		const FKill& K = Kills[I];
		const bool bEnd = I == Kills.Num() - 1;
		if (K.bCut ? !Clips.ContainsByPredicate([&K](const FClip& C) { return K.T >= C.From && K.T <= C.To; }) : Now - K.T > 2.f) { continue; }
		const float From = K.T - (bEnd ? 2.f : 1.f), To = K.T + (bEnd ? 1.25f : 0.4f);
		if (Shots.Num() && Shots.Last().Id == K.Id && From <= Shots.Last().To + 0.5f) { Shots.Last().To = To; }
		else
		{
			FShot& S = Shots.AddDefaulted_GetRef();
			S.From = From; S.To = To; S.Id = K.Id; S.Name = K.Name; S.Team = K.Team;
		}
		Shots.Last().Kills.Add(K.T);
		Shots.Last().bLast = bEnd;
	}
	Long = Runs(Shots);
}

void ABSKillCam::Play()
{
	if (const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>(); Gs && Gs->Phase == EBSPhase::Done) { return; }
	if (bOn || bWait || !Kills.Num()) { return; }
	Plan();
	if (!Shots.Num()) { return; }
	bWait = true;
	WaitT = FMath::Max(0.9f, LastKill + 1.35f - float(GetWorld()->GetTimeSeconds()));
	// everybody who will be in the picture is made ready behind the scenes, one a frame
	Warm.Reset();
	for (const FShot& S : Shots) { Warm.AddUnique(S.Id); }
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It) { Warm.AddUnique(It->GetUniqueID()); }
}

void ABSKillCam::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Scribe) { Scribe->Close(this); }
	UBSAssets::Tempo = 1.f;
	Super::EndPlay(Reason);
}

void ABSKillCam::Stop()
{
	if (Frames > 3 && BSSave::IsTest())
	{
		UE_LOG(LogTemp, Display, TEXT("Block Strike: kill cam %d parts, %.1f s, %d pictures, worst %.1f ms, turning unevenness %.0f (%.0f the old way)"), Shots.Num(), Ran, Frames, Worst * 1000.f, FMath::Sqrt(Rough / Frames), FMath::Sqrt(RoughWas / Frames));
	}
	bOn = false;
	SetTickGroup(TG_PostUpdateWork);
	for (const auto& P : Men) { if (P.Value.IsValid()) { P.Value->Destroy(); } }
	for (const auto& C : Hidden) { if (C.IsValid()) { C->SetActorHiddenInGame(false); } }
	Hidden.Reset();
	bBest = bLast = false;
	Men.Reset();
	APlayerController* Pc = GetWorld()->GetFirstPlayerController();
	if (Pc && (!Pc->GetViewTarget() || Pc->GetViewTarget()->IsA<ABSPuppet>() || Pc->GetViewTarget() == Pc))
	{
		AActor* To = Pc->GetPawn() ? static_cast<AActor*>(Pc->GetPawn()) : Before.Get();
		if (To)
		{
			Pc->SetViewTarget(To);
			if (Pc->PlayerCameraManager) { Pc->PlayerCameraManager->SetGameCameraCutThisFrame(); }
		}
	}
	Reel.Reset(); Sounds.Reset(); Shots.Reset(); Clips.Reset();
	Tape.Reset();
	Events.Reset();
	Scope = 0;
	Glare = Mark = Black = 0.f;
	if (ABSFx* Fx = ABSFx::Get(this)) { Fx->Slow = 1.f; }
}

void ABSKillCam::CutClips(float Now, bool bAll)
{
	for (FKill& K : Kills)
	{
		if (K.bCut || (!bAll && Now < K.T + 1.3f)) { continue; }
		K.bCut = true;
		FClip& C = Clips.AddDefaulted_GetRef();
		C.From = K.T - 2.4f; C.To = K.T + 1.3f;
		C.Tape = Tape.FilterByPredicate([&C](const TSharedPtr<FSnap>& S) { return S->T >= C.From && S->T <= C.To; });
		C.Events = Events.FilterByPredicate([&C](const FEvent& E) { return E.T >= C.From && E.T <= C.To; });
		while (Clips.Num() > 3) { Clips.RemoveAt(0); }
	}
}

void ABSKillCam::Record(float Now, const ABSGameState* Gs)
{
	NextSnap = FMath::Max(NextSnap + 1.f / 60.f, Now - 0.008f);
	TSharedPtr<FSnap> S = MakeShared<FSnap>();
	S->T = Now;
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
	{
		FBSMan& M = S->Men.AddDefaulted_GetRef();
		M.Who = *It;
		M.Id = It->GetUniqueID();
		M.P = It->GetActorLocation() - FVector(0.f, 0.f, It->GetSimpleCollisionHalfHeight());
		M.Look = It->LookRot();
		M.Eye = float(It->EyePos().Z - M.P.Z);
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
		if (!M.bDead) { if (Downs.Num()) { Downs.Remove(M.Id); } continue; }
		FDown& D = Downs.FindOrAdd(M.Id);
		if (D.T <= 0.f) { D.T = Now; }
		const USkeletalMeshComponent* B = It->GetMesh();
		if (B && (!D.Pose || Now - D.T < 2.6f))
		{
			D.Pose = MakeShared<FBSPose>();
			D.Pose->At = B->GetComponentTransform();
			D.Pose->Bones = B->GetComponentSpaceTransforms();
		}
		M.Pose = D.Pose;
	}
	Tape.Add(S);
	if (Now >= NextWrite)
	{
		// the match on file is happy with twenty
		NextWrite = FMath::Max(NextWrite + 0.05f, Now - 0.02f);
		Scribe->Snap(*S, Gs);
	}
	int32 Old = 0;
	while (Old < Tape.Num() && Now - Tape[Old]->T > 24.f) { ++Old; }
	if (Old > 30) { Tape.RemoveAt(0, Old); }
	while (Events.Num() && Now - Events[0].T > 24.f) { Events.RemoveAt(0); }
}

ABSPuppet* ABSKillCam::Stand(uint32 Id)
{
	TWeakObjectPtr<ABSPuppet>& P = Men.FindOrAdd(Id);
	if (!P.IsValid())
	{
		P = GetWorld()->SpawnActor<ABSPuppet>();
		if (!P.IsValid()) { return nullptr; }
		// he is placed first, then his bones are worked out: never a picture apart
		P->AddTickPrerequisiteActor(this);
	}
	return P.Get();
}

void ABSKillCam::Begin(int32 N)
{
	ShotN = N;
	const FShot& S = Shots[N];
	At = S.From;
	Snap = 0;
	StarId = S.Id; Killer = S.Name; KillerTeam = S.Team; bLast = S.bLast;
	Mark = 0.f;
	Black = 1.f;
	YawWas = YawWas2 = FVector2f::ZeroVector;
	for (auto It = Men.CreateIterator(); It; ++It)
	{
		if (!It.Value().IsValid()) { It.RemoveCurrent(); continue; }
		// whoever has fallen stands again
		if (It.Value()->IsDown()) { It.Value()->Destroy(); It.RemoveCurrent(); continue; }
		It.Value()->Cut();
	}
	if (APlayerController* Pc = GetWorld()->GetFirstPlayerController(); Pc && Pc->PlayerCameraManager) { Pc->PlayerCameraManager->SetGameCameraCutThisFrame(); }
}

namespace
{
	/** Where a man was at any moment: a line laid through what is on the tape around it, so neither his own hand nor the network's steps shake the picture. */
	struct FBSGlide { FVector P = FVector::ZeroVector, V = FVector::ZeroVector; float Yaw = 0.f, Pitch = 0.f, Eye = 0.f; };
	bool BSGlide(const TArray<TSharedPtr<FBSKillSnap>>& T, int32 I, float At, const FBSMan& M, float Wide, FBSGlide& Out)
	{
		double S0 = 0.0, S1 = 0.0, S2 = 0.0;
		FVector P0 = FVector::ZeroVector, P1 = P0, R0 = P0, R1 = P0;
		auto Side = [&](int32 From, int32 Dir)
		{
			FVector Was = M.P;
			for (int32 J = From; T.IsValidIndex(J) && FMath::Abs(T[J]->T - At) < Wide * 3.f; J += Dir)
			{
				const FBSMan* Q = T[J]->Men.FindByPredicate([&M](const FBSMan& X) { return X.Id == M.Id; });
				if (!Q || Q->bDead != M.bDead || FVector::DistSquared(Q->P, Was) > FMath::Square(150.0)) { break; }
				Was = Q->P;
				const double X = T[J]->T - At, W = FMath::Exp(-0.5 * FMath::Square(X / Wide));
				const FVector R(FMath::FindDeltaAngleDegrees(M.Look.Yaw, Q->Look.Yaw), FMath::FindDeltaAngleDegrees(M.Look.Pitch, Q->Look.Pitch), Q->Eye);
				S0 += W; S1 += W * X; S2 += W * X * X;
				P0 += (Q->P - M.P) * W; P1 += (Q->P - M.P) * (W * X);
				R0 += R * W; R1 += R * (W * X);
			}
		};
		Side(I, -1);
		Side(I + 1, 1);
		if (S0 < 1e-6) { return false; }
		const double Det = S0 * S2 - S1 * S1;
		const bool bLine = Det > S0 * S0 * 1.6e-5;
		const FVector P = bLine ? (P0 * S2 - P1 * S1) / Det : P0 / S0, R = bLine ? (R0 * S2 - R1 * S1) / Det : R0 / S0;
		Out.P = M.P + P;
		Out.V = bLine ? (P1 * S0 - P0 * S1) / Det : FVector::ZeroVector;
		Out.Yaw = float(M.Look.Yaw + R.X); Out.Pitch = float(M.Look.Pitch + R.Y); Out.Eye = float(R.Z);
		return true;
	}
}

void ABSKillCam::Show(float Dt, const ABSGameState* Gs, APlayerController* Pc)
{
	// a picture that took long doesn't jump
	Dt = FMath::Min(Dt, 0.05f);
	const float From = At;
	float Slow = 0.f;
	const float Go = Dt * Rate(Shots[ShotN], At, &Slow);
	At += Go;
	Ran += Dt;
	++Frames;
	Worst = FMath::Max(Worst, float(FApp::GetDeltaTime()));
	UBSAssets* As = UBSAssets::Get(this);
	ABSFx* Fx = ABSFx::Get(this);
	if (Gs->Phase == EBSPhase::Freeze || Gs->Phase == EBSPhase::Lobby || Reel.Num() < 2 || !As || !Fx) { Stop(); return; }
	if (At >= Shots[ShotN].To)
	{
		if (ShotN + 1 >= Shots.Num()) { Stop(); return; }
		Begin(ShotN + 1);
		Show(0.f, Gs, Pc);
		return;
	}
	const FShot& Now_ = Shots[ShotN];
	const float Speed = Rate(Now_, At);
	Fx->Slow = Speed;
	UBSAssets::Tempo = FMath::Lerp(1.f, 0.68f, Slow);
	Mark = FMath::Max(0.f, Mark - Dt * FMath::Max(Speed, 0.45f));
	Black = FMath::Max(FMath::Max(0.f, Black - Dt / 0.16f), 1.f - FMath::Clamp((Now_.To - At) / 0.09f, 0.f, 1.f));
	for (const FEvent& E : Sounds)
	{
		if (E.T <= From || E.T > At) { continue; }
		if (E.What == Hit)
		{
			const TWeakObjectPtr<ABSPuppet>* Hand = Men.Find(E.By);
			Fx->Blood(E.At, Hand && Hand->IsValid() ? (E.At - (*Hand)->GetActorLocation() - FVector(0.f, 0.f, 120.f)).GetSafeNormal() : FVector::ForwardVector, E.bHead);
			if (E.By == StarId)
			{
				Mark = 0.2f;
				bMarkHead = E.bHead;
				const bool bEnds = Now_.Kills.ContainsByPredicate([&E](float T) { return FMath::Abs(T - E.T) < 0.15f; });
				As->Play(this, E.bHead ? (bEnds ? TEXT("body_crunch") : TEXT("body_head")) : TEXT("body_hit"), FVector::ZeroVector, E.bHead ? 0.9f : 0.45f, true);
				if (bEnds) { As->Play(this, TEXT("body_drop"), FVector::ZeroVector, 0.7f, true); }
			}
		}
		else if (E.What == Pop) { Fx->FlashPop(E.At); As->Play(this, TEXT("big_flash"), E.At, 0.9f, false, 8000.f); }
		else if (E.What == He) { Fx->HeBlast(E.At); As->Play(this, TEXT("big_he"), E.At, 0.9f, false, 9000.f); }
		else { As->Play(this, TEXT("nade_smoke"), E.At, 0.8f, false, 3000.f); }
	}
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It) { if (!It->IsHidden()) { It->SetActorHiddenInGame(true); Hidden.AddUnique(*It); } }
	while (Snap + 2 < Reel.Num() && Reel[Snap + 1]->T <= At) { ++Snap; }
	const FSnap& A = *Reel[Snap];
	const FSnap& B = *Reel[Snap + 1];
	const float K = FMath::Clamp((At - A.T) / FMath::Max(B.T - A.T, 0.001f), 0.f, 1.f);
	for (auto It = Men.CreateIterator(); It; ++It)
	{
		if (It.Value().IsValid() && !A.Men.ContainsByPredicate([&It](const FBSMan& M) { return M.Id == It.Key(); })) { It.Value()->SetActorHiddenInGame(true); }
	}
	for (const FBSMan& M : A.Men)
	{
		ABSPuppet* P = Stand(M.Id);
		if (!P) { continue; }
		const FBSMan* N = B.Men.FindByPredicate([&M](const FBSMan& Q) { return Q.Id == M.Id; });
		const bool bEyes = M.Id == StarId;
		FBSMan Q = M;
		FBSGlide G;
		FVector V = FVector::ZeroVector;
		if (BSGlide(Reel, Snap, At, M, bEyes ? 0.024f : 0.036f, G))
		{
			Q.P = G.P; Q.Eye = G.Eye; V = G.V;
			Q.Look = FRotator(G.Pitch, G.Yaw, 0.f);
		}
		if (bEyes)
		{
			Scope = M.Scope;
			Glare = N ? FMath::Lerp(M.Glare, N->Glare, K) : M.Glare;
			if (Dt > 0.f && Go > 0.f)
			{
				// how much the turning speed changes from one picture to the next, against straight lines between twenty a second
				const float Y = float(Q.Look.Yaw);
				int32 L = Snap / 3 * 3;
				const FSnap& La = *Reel[L];
				const FSnap& Lb = *Reel[FMath::Min(L + 3, Reel.Num() - 1)];
				const FBSMan* Ma = La.Men.FindByPredicate([&M](const FBSMan& X) { return X.Id == M.Id; });
				const FBSMan* Mb = Lb.Men.FindByPredicate([&M](const FBSMan& X) { return X.Id == M.Id; });
				const float Yo = Ma && Mb ? float(Ma->Look.Yaw + FMath::FindDeltaAngleDegrees(Ma->Look.Yaw, Mb->Look.Yaw) * FMath::Clamp((At - La.T) / FMath::Max(Lb.T - La.T, 0.001f), 0.f, 1.f)) : Y;
				const FVector2f Yn(Y, Yo);
				if (!YawWas.IsZero())
				{
					const FVector2f Vn(float(FMath::FindDeltaAngleDegrees(double(YawWas.X), double(Yn.X))) / Go, float(FMath::FindDeltaAngleDegrees(double(YawWas.Y), double(Yn.Y))) / Go);
					if (!YawWas2.IsZero()) { Rough += FMath::Square(Vn.X - YawWas2.X); RoughWas += FMath::Square(Vn.Y - YawWas2.Y); }
					YawWas2 = Vn;
				}
				YawWas = Yn;
			}
		}
		if (P->IsHidden()) { P->SetActorHiddenInGame(false); }
		P->CustomTimeDilation = Speed;
		P->Close = bEyes ? Slow : 0.f;
		P->Set(Q, V, Go, bEyes);
		if (M.bDead && M.Pose) { P->Lie(*M.Pose, N && N->Pose ? *N->Pose : *M.Pose, K); }
		if (bEyes && Pc->GetViewTarget() != P)
		{
			Pc->SetViewTarget(P);
			if (Pc->PlayerCameraManager) { Pc->PlayerCameraManager->SetGameCameraCutThisFrame(); }
		}
	}
	UBSAssets::Tempo = 1.f;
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
	if (!Scribe) { Scribe = MakeShared<FBSScribe>(); }
	Scribe->Watch(this, Gs);
	if (bOn) { Show(Dt, Gs, Pc); return; }
	auto Start = [&]()
	{
		bOn = true;
		bWait = false;
		// from now on ahead of the camera, which looks before the others are done
		SetTickGroup(TG_PrePhysics);
		Long = FMath::Max(Runs(Shots), 0.1f);
		Ran = Rough = RoughWas = Worst = 0.f;
		Frames = 0;
		Before = Pc->GetViewTarget();
		Begin(0);
	};
	if (Gs->Phase == EBSPhase::Freeze)
	{
		Clips.Reset(); LastKill = -99.f; Kills.Reset(); JudgeAt = -1.f;
		if (bWait) { bWait = false; for (const auto& P : Men) { if (P.Value.IsValid()) { P.Value->Destroy(); } } Men.Reset(); }
		if (Gs->Round <= 1) { Best = FPlay(); }
	}
	if (JudgeAt > 0.f && Now >= JudgeAt) { Judge(); }
	if (Gs->Phase != EBSPhase::Done) { bShown = false; DoneT = 0.f; }
	else if (!bShown && (DoneT += Dt) > 0.4f)
	{
		// the match is over: its best moment, once
		bShown = true;
		if (Best.Tape.Num() >= 20 && Best.Score > (BSSave::IsTest() ? 0.5f : 2.4f))
		{
			bBest = true;
			Shots = Edit(Best);
			Reel = MoveTemp(Best.Tape); Sounds = MoveTemp(Best.Events);
			Best.Score = 0.f;
			if (UBSAssets* As = UBSAssets::Get(this)) { As->Play(this, TEXT("ui_reveal"), FVector::ZeroVector, 0.6f, true); }
			Start();
			return;
		}
	}
	if (Now >= NextSnap) { Record(Now, Gs); }
	CutClips(Now, false);
	if (!bWait) { return; }
	WaitT -= Dt;
	if (Warm.Num() && Tape.Num())
	{
		const uint32 Id = Warm[0];
		Warm.RemoveAt(0);
		const FShot* S = Shots.FindByPredicate([Id](const FShot& Q) { return Q.Id == Id; });
		const FBSMan* M = nullptr;
		if (S) { for (const FClip& C : Clips) { for (const TSharedPtr<FSnap>& Q : C.Tape) { if (Q->T <= S->Kills[0]) { if (const FBSMan* X = Q->Men.FindByPredicate([Id](const FBSMan& Y) { return Y.Id == Id; })) { M = X; } } } } }
		if (!M) { M = Tape.Last()->Men.FindByPredicate([Id](const FBSMan& Y) { return Y.Id == Id; }); }
		if (ABSPuppet* P = M ? Stand(Id) : nullptr)
		{
			FBSMan Q = *M;
			Q.bDead = false; Q.Scope = 0; Q.bGround = false;
			P->SetActorHiddenInGame(true);
			P->Set(Q, FVector::ZeroVector, 0.f, S != nullptr);
			P->Cut();
		}
	}
	if (WaitT <= 0.f)
	{
		if (JudgeAt > 0.f) { Judge(); }
		CutClips(Now, true);
		Reel.Reset(); Sounds.Reset();
		float To = -1.f;
		for (const FClip& C : Clips)
		{
			for (const TSharedPtr<FSnap>& S : C.Tape) { if (S->T > To) { Reel.Add(S); } }
			for (const FEvent& E : C.Events) { if (E.T > To) { Sounds.Add(E); } }
			To = FMath::Max(To, C.To);
		}
		bWait = false;
		if (Reel.Num() < 20 || !Shots.Num()) { Stop(); return; }
		Start();
	}
}
