#include "BSAssets.h"
#include "BSCamp.h"
#include "GameFramework/GameUserSettings.h"
#include "BSFace.h"
#include "BSGame.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "BSGuns.h"
#include "BSHits.h"
#include "BSProfile.h"
#include "BSWorld.h"
#include "BSGame.h"
#include "BSRig.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Misc/ConfigCacheIni.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "PipelineStateCache.h"
#include "PSOPrecacheComponent.h"
#include "Misc/App.h"
#include "AudioDevice.h"
#include "AudioMixerBlueprintLibrary.h"
#include "SubmixEffects/AudioMixerSubmixEffectDynamicsProcessor.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Animation/AnimSequence.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/NetDriver.h"
#include "Engine/SkeletalMesh.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "BSBody.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "Sound/SoundAttenuation.h"
#include "Curves/RichCurve.h"
#include "Sound/SoundWave.h"

UBSAssets* UBSAssets::Get(const UObject* Context)
{
	const UWorld* W = Context ? Context->GetWorld() : nullptr;
	const UGameInstance* GI = W ? W->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UBSAssets>() : nullptr;
}

void UBSAssets::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Tick_ = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this](float) { if (FApp::CanEverRender()) { Dresser(); } return true; }), 0.f);
	if (GEngine)
	{
		GEngine->OnNetworkFailure().AddUObject(this, &UBSAssets::OnNetError);
	}
	GConfig->GetString(TEXT("BlockStrike"), TEXT("Map"), MapId, BSSave::Ini());
	GConfig->GetInt(TEXT("BlockStrike"), TEXT("Mode"), PlayMode, BSSave::Ini());
	GConfig->GetInt(TEXT("BlockStrike"), TEXT("Level"), Level, BSSave::Ini());
	PlayMode = FMath::Clamp(PlayMode, 0, 5);
	GConfig->GetInt(TEXT("BlockStrike"), TEXT("Mission"), Mission, BSSave::Ini());
	Mission = FMath::Clamp(Mission, 0, BSCamp::Num - 1);
	FString When;
	if (!BSSave::IsTest() && GConfig->GetString(TEXT("BlockStrike"), TEXT("BackAt"), When, BSSave::Ini()) && FDateTime::UtcNow().ToUnixTimestamp() - FCString::Atoi64(*When) < 50 * 60)
	{
		GConfig->GetString(TEXT("BlockStrike"), TEXT("Back"), BackTo, BSSave::Ini());
		GConfig->GetString(TEXT("BlockStrike"), TEXT("BackMap"), BackMap, BSSave::Ini());
	}
	if (!FBSMap::Find(MapId) || FBSMap::Find(MapId)->Team == 2)
	{
		MapId = TEXT("dunes");
	}
	FString Line;
	FParse::Value(FCommandLine::Get(), TEXT("BSMaps="), Line, false);
	if (!IsRunningCommandlet() && !IsRunningDedicatedServer() && !Line.Contains(TEXT("cold")))
	{
		Warm();
	}
}

FString UBSAssets::Options(int32 Mmr) const
{
	if (PlayMode == Campaign) { return FString::Printf(TEXT("bsmap=%s?bsmode=camp?bsmission=%d?bsease=%d"), BSCamp::Mission(Mission).Map, Mission, Ease); }
	return TEXT("bsmap=") + (PlayMode == House ? FString(TEXT("killhouse")) : MapId) + (PlayMode == Deathmatch ? FString(TEXT("?bsmode=dm")) : PlayMode == Rivals ? FString(TEXT("?bsmode=rivals")) : PlayMode == Ranked ? FString::Printf(TEXT("?bsrank=%d"), Mmr) : FString()) + FString::Printf(TEXT("?bslevel=%d"), Level);
}

void UBSAssets::Competitive()
{
	bComp = true;
	if (UGameUserSettings* G = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		G->SetGlobalIlluminationQuality(1);
		G->SetReflectionQuality(1);
		G->SetShadowQuality(1);
		G->SetVisualEffectQuality(1);
		G->SetPostProcessingQuality(1);
		G->SetAntiAliasingQuality(1);
		G->SetResolutionScaleNormalized(0.8f);
	}
}

bool UBSAssets::WarmStep(float Ms)
{
	const double T0 = FPlatformTime::Seconds();
	const bool bWas = bProbe;
	bProbe = false;
	while (Queue.Num() || QueueFin.Num())
	{
		if (QueueFin.Num())
		{
			const TPair<FString, FString> F = QueueFin.Pop();
			if (F.Value == TEXT("glove"))
			{
				Material(TEXT("M_Glove_") + F.Key);
			}
			else
			{
				Ready(Mesh(TEXT("TP_") + F.Value), F.Key, F.Value, false);
			}
		}
		else
		{
			Load(Queue.Pop());
		}
		if ((FPlatformTime::Seconds() - T0) * 1000.0 > Ms)
		{
			break;
		}
	}
	bProbe = bWas;
	return !Queue.Num() && !QueueFin.Num();
}

void UBSAssets::Warm()
{
	BSHits::Warm();
	IAssetRegistry& Reg = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	const TArray<FString> Dirs = { TEXT("/Game/BS/Sounds"), TEXT("/Game/BS/Soldiers"), TEXT("/Game/BS/Materials"), TEXT("/Game/BS/Mesh"), TEXT("/Game/BS/UI") };
	Reg.ScanPathsSynchronous(Dirs);
	TArray<FAssetData> All;
	for (const FString& D : Dirs)
	{
		Reg.GetAssetsByPath(FName(*D), All, true);
	}
	TArray<FString> Paths;
	for (const FAssetData& A : All)
	{
		const FString N = A.AssetName.ToString(), P = A.PackagePath.ToString();
		const bool bMesh = P.EndsWith(TEXT("/Mesh")), bMat = P.EndsWith(TEXT("/Materials")), bUi = P.EndsWith(TEXT("/UI"));
		if (bMesh ? N.StartsWith(TEXT("TP_")) || N.StartsWith(TEXT("FP_")) || N.StartsWith(TEXT("VM_")) || N.StartsWith(TEXT("Case_")) || N.StartsWith(TEXT("ST_")) || N == TEXT("P_smoke") || N == TEXT("P_he") || N == TEXT("P_flash") || N == TEXT("P_charge")
			: bUi ? N.StartsWith(TEXT("ic_")) || N.StartsWith(TEXT("st_")) || N == TEXT("cinder_s") : bMat ? N.StartsWith(TEXT("MI_Mark")) || N.StartsWith(TEXT("MI_st_")) || N == TEXT("M_Flash") || N == TEXT("M_Fx") || N == TEXT("M_Brass") || N == TEXT("M_Cloud") || N == TEXT("M_Crack") || N == TEXT("M_Finish") : P == TEXT("/Game/BS/Sounds") || P.StartsWith(TEXT("/Game/BS/Soldiers/")))
		{
			Paths.Add(A.PackageName.ToString());
		}
	}
	for (const FString& P : Paths)
	{
		// how many takes each sound has, so nothing asks the disk later
		FString Name, Num;
		if (P.StartsWith(TEXT("/Game/BS/Sounds/")) && FPackageName::GetShortName(P).Split(TEXT("_"), &Name, &Num, ESearchCase::CaseSensitive, ESearchDir::FromEnd) && Num.IsNumeric())
		{
			int32& N = Takes.FindOrAdd(Name);
			N = FMath::Min(8, FMath::Max(N, FCString::Atoi(*Num) + 1));
		}
	}
	UBSRig::Warm();
	Queue = MoveTemp(Paths);
}

void UBSAssets::WarmFinish(const FString& Skin, const FString& Gun)
{
	const FBSSkin* S = Skin.IsEmpty() ? nullptr : UBSProfile::Find(Skin);
	const FString Key = S ? S->Id + TEXT("|") + Gun : FString();
	if (!S || Asked.Contains(Key))
	{
		return;
	}
	Asked.Add(Key);
	QueueFin.Emplace(S->Id, Gun);
}

void UBSAssets::OnNetError(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Type, const FString& Text)
{
	const bool bNoServer = Type == ENetworkFailure::NetDriverAlreadyExists || Type == ENetworkFailure::NetDriverCreateFailure || Type == ENetworkFailure::NetDriverListenFailure;
	if (World && World->GetNetMode() == NM_ListenServer && !bNoServer)
	{
		return; // one of the visitors has gone; the match goes on for everybody else
	}
	LastProblem = Type == ENetworkFailure::OutdatedClient || Type == ENetworkFailure::OutdatedServer ? FString(TEXT("You and the host have different versions. Update both games.")) : Text.IsEmpty() ? FString(TEXT("Lost the connection.")) : Text;
	bInMatch = bLobby = bHosting = false;
	bHosting = false;
}

void UBSAssets::WayBack(const FString& Where, const FString& Map_)
{
	BackTo = Where;
	BackMap = Map_;
	if (BSSave::IsTest()) { return; }
	GConfig->SetString(TEXT("BlockStrike"), TEXT("Back"), *BackTo, BSSave::Ini());
	GConfig->SetString(TEXT("BlockStrike"), TEXT("BackMap"), *BackMap, BSSave::Ini());
	GConfig->SetString(TEXT("BlockStrike"), TEXT("BackAt"), *LexToString(FDateTime::UtcNow().ToUnixTimestamp()), BSSave::Ini());
	GConfig->Flush(false, BSSave::Ini());
}

FString UBSAssets::MySeat()
{
	if (BSSave::IsTest()) { return TEXT("test"); }
	FString S;
	GConfig->GetString(TEXT("BlockStrike"), TEXT("Seat"), S, BSSave::Ini());
	if (S.Len() != 32)
	{
		S = FGuid::NewGuid().ToString();
		GConfig->SetString(TEXT("BlockStrike"), TEXT("Seat"), *S, BSSave::Ini());
		GConfig->Flush(false, BSSave::Ini());
	}
	return S;
}

UObject* UBSAssets::Load(const FString& Path)
{
	if (const TObjectPtr<UObject>* P = Kept.Find(Path))
	{
		return P->Get();
	}
	UObject* O = nullptr;
	if (FPackageName::DoesPackageExist(Path))
	{
		const double T0 = FPlatformTime::Seconds();
		O = StaticLoadObject(UObject::StaticClass(), nullptr, *(Path + TEXT(".") + FPackageName::GetShortName(Path)));
		if (bProbe && Slow.Len() < 600)
		{
			Slow += FString::Printf(TEXT(" %s(%.0f)"), *FPackageName::GetShortName(Path), (FPlatformTime::Seconds() - T0) * 1000.0);
		}
	}
	if (!O && !Path.EndsWith(TEXT("_mask")))
	{
		UE_LOG(LogTemp, Warning, TEXT("Block Strike: missing asset %s"), *Path);
	}
	Kept.Add(Path, O);
	return O;
}

UStaticMesh* UBSAssets::Mesh(const FString& Name) { return Cast<UStaticMesh>(Load(TEXT("/Game/BS/Mesh/") + Name)); }
UMaterialInterface* UBSAssets::Material(const FString& Name) { return Cast<UMaterialInterface>(Load(TEXT("/Game/BS/Materials/") + Name)); }
USkeletalMesh* UBSAssets::Skin(const FString& Name) { return Cast<USkeletalMesh>(Load(TEXT("/Game/BS/Mesh/") + Name)); }
USkeletalMesh* UBSAssets::Soldier(bool bCT) { return Cast<USkeletalMesh>(Load(bCT ? TEXT("/Game/BS/Soldiers/CT/Soldier_CT") : TEXT("/Game/BS/Soldiers/T/Soldier_T"))); }
UPhysicsAsset* UBSAssets::Body(bool bCT)
{
	TObjectPtr<UPhysicsAsset>& B = Bodies[bCT ? 1 : 0];
	if (!B)
	{
		B = BSBody::Make(Soldier(bCT), this);
	}
	return B;
}

UAnimSequence* UBSAssets::Clip(bool bCT, FName Name)
{
	const TCHAR* Side = bCT ? TEXT("CT") : TEXT("T");
	return Cast<UAnimSequence>(Load(FString::Printf(TEXT("/Game/BS/Soldiers/%s/A_%s_%s"), Side, Side, *Name.ToString())));
}

void UBSAssets::Play(const UObject* Context, const FString& Name, const FVector& Loc, float Volume, bool bFlat, float Radius)
{
	if (!Context || IsRunningDedicatedServer())
	{
		return;
	}
	int32* N = Takes.Find(Name);
	if (!N)
	{
		int32 Count = 0;
		while (Count < 8 && FPackageName::DoesPackageExist(FString::Printf(TEXT("/Game/BS/Sounds/%s_%d"), *Name, Count)))
		{
			++Count;
		}
		N = &Takes.Add(Name, Count);
	}
	if (*N == 0)
	{
		return;
	}
	USoundWave* S = Cast<USoundWave>(Load(FString::Printf(TEXT("/Game/BS/Sounds/%s_%d"), *Name, FMath::RandHelper(*N))));
	if (!S)
	{
		return;
	}
	{
		FString Kind, Rest;
		Name.Split(TEXT("_"), &Kind, &Rest);
		const int32 I = Kind == TEXT("own") || Kind == TEXT("near") || Kind == TEXT("far") || Kind == TEXT("hand") || Kind == TEXT("tail") ? 0 : Kind == TEXT("foot") ? 1 : Kind == TEXT("big") || Kind == TEXT("bomb") || Kind == TEXT("nade") ? 2 : Kind == TEXT("imp") || Kind == TEXT("body") || Kind == TEXT("blade") || Kind == TEXT("brk") ? 3 : Kind == TEXT("music") ? 4 : Kind == TEXT("ui") || Kind == TEXT("case") ? 5 : -1;
		// a slider at half should sound like half
		Volume *= I < 0 ? 1.f : Kinds[I] * FMath::Sqrt(Kinds[I]);
	}
	if (Volume <= 0.001f)
	{
		return;
	}
	const float Pitch = FMath::FRandRange(0.97f, 1.03f) * Tempo;
	if (bFlat)
	{
		// a flat sound never gets louder than itself (measured with the :ear tour), so the rest is played on top of it
		for (float Left = Volume; Left > 0.01f; Left -= 1.f) { UGameplayStatics::PlaySound2D(Context, S, FMath::Min(Left, 1.f), Pitch); }
		return;
	}
	// what has no straight way to the ear is heard from the corner it comes round, not through the wall
	const APlayerController* Pc = Context->GetWorld() ? Context->GetWorld()->GetFirstPlayerController() : nullptr;
	const ABSGameState* State = Context->GetWorld() ? Context->GetWorld()->GetGameState<ABSGameState>() : nullptr;
	FVector From = Loc;
	float Dull = 0.f;
	// steps are the exception: they come from where the man is, so one can point at him
	const bool bStep = Name.StartsWith(TEXT("foot_"));
	const bool bRound = !bStep && Pc && Pc->PlayerCameraManager && State && State->Built && FVector::DistSquared(Loc, Pc->PlayerCameraManager->GetCameraLocation()) > 200.f * 200.f && State->Built->Bend(Pc->PlayerCameraManager->GetCameraLocation(), Loc, From, Dull);
	const int32 Key = FMath::RoundToInt(Radius) * (bRound ? -1 : 1) + (bStep ? 1 : 0);
	TObjectPtr<USoundAttenuation>& At = Falloff.FindOrAdd(Key);
	if (!At)
	{
		At = NewObject<USoundAttenuation>(this);
		At->Attenuation.bAttenuate = true;
		At->Attenuation.bSpatialize = true;
		At->Attenuation.DistanceAlgorithm = bStep ? EAttenuationDistanceModel::Custom : EAttenuationDistanceModel::NaturalSound;
		if (bStep)
		{
			// loud all the way across a street, then down quickly: whoever is close enough to matter is heard
			FRichCurve* Cv = At->Attenuation.CustomAttenuationCurve.GetRichCurve();
			Cv->Reset();
			for (const FVector2f& P : { FVector2f(0.f, 1.f), FVector2f(0.12f, 0.94f), FVector2f(0.33f, 0.74f), FVector2f(0.6f, 0.42f), FVector2f(0.85f, 0.15f), FVector2f(1.f, 0.f) }) { Cv->SetKeyInterpMode(Cv->AddKey(P.X, P.Y), RCIM_Linear); }
		}
		At->Attenuation.AttenuationShapeExtents = FVector(250.f, 0.f, 0.f);
		At->Attenuation.FalloffDistance = Radius;
		// through a wall: duller and a little quieter, but never gone, steps least of all
		At->Attenuation.bEnableOcclusion = !bRound;
		At->Attenuation.OcclusionTraceChannel = ECC_Visibility;
		At->Attenuation.bUseComplexCollisionForOcclusion = true;
		At->Attenuation.OcclusionLowPassFilterFrequency = bStep ? 5200.f : Radius < 3000.f ? 1700.f : 1150.f;
		At->Attenuation.OcclusionVolumeAttenuation = bStep ? 0.82f : Radius < 3000.f ? 0.78f : 0.66f;
		At->Attenuation.OcclusionInterpolationTime = 0.12f;
		// the air takes the high tones over a distance
		At->Attenuation.bAttenuateWithLPF = true;
		At->Attenuation.LPFRadiusMin = FMath::Min(1200.f, Radius * 0.35f);
		At->Attenuation.LPFRadiusMax = Radius;
		At->Attenuation.LPFFrequencyAtMin = 20000.f;
		At->Attenuation.LPFFrequencyAtMax = Radius > 6000.f ? 2600.f : 5200.f;
		// left and right also by the moment the sound reaches each ear
		At->Attenuation.SpatializationAlgorithm = SPATIALIZATION_HRTF;
	}
	UAudioComponent* C = UGameplayStatics::SpawnSoundAtLocation(Context, S, From, FRotator::ZeroRotator, Volume * (bRound ? FMath::Lerp(0.95f, 0.75f, Dull) : 1.f), Pitch, 0.f, At);
	if (C && Pc && Pc->PlayerCameraManager)
	{
		// the ear's own shell: what comes from behind is a little duller, what comes from another floor more so
		const FVector To = From - Pc->PlayerCameraManager->GetCameraLocation();
		const float Back = FMath::Clamp(-float(To.GetSafeNormal2D() | Pc->PlayerCameraManager->GetCameraRotation().Vector().GetSafeNormal2D()), 0.f, 1.f), Floor = FMath::Clamp((FMath::Abs(float(To.Z) + 80.f) - 180.f) / 200.f, 0.f, 1.f);
		if (bRound || (To.Size() > 150.f && (Back > 0.25f || Floor > 0.f)))
		{
			const float Shell = FMath::Lerp(15000.f, bStep && Floor < 0.3f ? 9500.f : 5200.f, FMath::Max(FMath::Square(Back), Floor));
			C->SetLowPassFilterEnabled(true);
			C->SetLowPassFilterFrequency(bRound ? FMath::Min(Shell, FMath::Lerp(8500.f, 2200.f, FMath::Sqrt(Dull))) : Shell);
		}
	}
}

UMaterialInstanceDynamic* UBSAssets::Finished(const FString& Skin, const FString& Gun)
{
	const FBSSkin* S = Skin.IsEmpty() ? nullptr : UBSProfile::Find(Skin);
	UMaterialInstanceDynamic* D = nullptr;
	if (S)
	{
		const FBSLook Lk = S->bGen ? UBSProfile::LookOf(Skin) : FBSLook();
		const FString Key = (S->bGen ? Skin : S->Id) + TEXT("|") + Gun;
		TObjectPtr<UMaterialInstanceDynamic>& Kept_ = Paints.FindOrAdd(Key);
		UMaterialInterface* Moving = Kept_ || S->Fx.IsEmpty() || S->C.Num() < 12 || S->V.Num() < 4 || S->Q.Num() < 4 || S->B.Num() < 4 || S->Off.Num() < 2 ? nullptr : Material(TEXT("M_Move_") + S->Fx);
		if (Moving)
		{
			Kept_ = UMaterialInstanceDynamic::Create(Moving, this);
			const TArray<float>& C = S->bGen ? Lk.C : S->C;
			const TArray<float>& V = S->bGen ? Lk.V : S->V;
			// its number moves the pattern under the blade, and whatever is measured along the blade with it
			const float X = Lk.X, Y = Lk.Y;
			for (int32 I = 0; I < 4; ++I)
			{
				Kept_->SetVectorParameterValue(FName(*FString::Printf(TEXT("C%d"), I)), FLinearColor(C[I * 3], C[I * 3 + 1], C[I * 3 + 2]));
			}
			Kept_->SetVectorParameterValue(TEXT("V"), FLinearColor(V[0], V[1], V[2] > 3.f ? V[2] + X : V[2], V[3]));
			Kept_->SetVectorParameterValue(TEXT("Q"), FLinearColor(S->Q[0] + X, S->Q[1] + Y, S->Q[2] + X, S->Q[3] + Y));
			Kept_->SetVectorParameterValue(TEXT("B"), FLinearColor(S->B[0] + X, S->B[1] + Y, S->B[2] + X, S->B[3] + Y));
			Kept_->SetVectorParameterValue(TEXT("Off"), FLinearColor(S->Off[0] + X, S->Off[1] + Y, 0.f, 0.f));
			if (UTexture* Mk = Cast<UTexture>(Load(TEXT("/Game/BS/Tex/") + Gun + TEXT("_mask")))) { Kept_->SetTextureParameterValue(TEXT("Mask"), Mk); }
			Kept_->SetScalarParameterValue(TEXT("Coat"), S->Coat);
		}
		UTexture* A = Kept_ ? nullptr : Cast<UTexture>(Load(TEXT("/Game/BS/Skins/") + S->Id + TEXT("_a")));
		UTexture* B = A ? Cast<UTexture>(Load(TEXT("/Game/BS/Skins/") + S->Id + TEXT("_b"))) : nullptr;
		UMaterialInterface* Base = B ? Material(TEXT("M_Finish")) : nullptr;
		if (Base)
		{
			Kept_ = UMaterialInstanceDynamic::Create(Base, this);
			Kept_->SetTextureParameterValue(TEXT("A"), A);
			Kept_->SetTextureParameterValue(TEXT("B"), B);
			if (UTexture* Mk = Cast<UTexture>(Load(TEXT("/Game/BS/Tex/") + Gun + TEXT("_mask"))))
			{
				Kept_->SetTextureParameterValue(TEXT("Mask"), Mk);
			}
			Kept_->SetScalarParameterValue(TEXT("Coat"), S->Coat);
			Kept_->SetScalarParameterValue(TEXT("Relief"), S->bGlow ? 0.f : S->Relief);
			Kept_->SetScalarParameterValue(TEXT("Glow"), S->bGlow ? 1.f : 0.f);
			Kept_->SetScalarParameterValue(TEXT("Wear"), S->Wear);
			Kept_->SetScalarParameterValue(TEXT("Brush"), S->Brush);
		}
		D = Kept_;
	}
	return D;
}

void UBSAssets::Dress(UStaticMeshComponent* C, UMaterialInstanceDynamic* D)
{
	// by the slot's own name or its material's: the imported name is only there in the editor and is gone from the packed game
	const TArray<FStaticMaterial>& L = C->GetStaticMesh()->GetStaticMaterials();
	for (int32 I = 0; D && I < L.Num(); ++I)
	{
		if (L[I].MaterialSlotName.ToString().Contains(TEXT("_fin")) || GetNameSafe(L[I].MaterialInterface).Contains(TEXT("_fin"))) { C->SetMaterial(I, D); }
	}
}

bool UBSAssets::Ready(UStaticMesh* M, const FString& Skin_, const FString& Gun, bool bFull)
{
	// whatever its number is, it is drawn by the same shader
	const FBSSkin* Kind = UBSProfile::Find(Skin_);
	const FString Skin = Kind ? Kind->Id : Skin_;
	UMaterialInstanceDynamic* D = Finished(Skin, Gun);
	if (!M || (!D && !Skin.IsEmpty()))
	{
		return true;
	}
	TObjectPtr<UStaticMeshComponent>& P = Probes.FindOrAdd(M->GetName() + TEXT("|") + Skin + (bFull ? TEXT("|1") : TEXT("|0")));
	if (!P)
	{
		P = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
		P->SetMobility(EComponentMobility::Movable);
		P->SetForcedLodModel(bFull ? 1 : 0);
		P->SetStaticMesh(M);
		Dress(P, D);
		P->PrecachePSOs();
	}
	return !P->IsPSOPrecaching();
}

void UBSAssets::Paint(UStaticMeshComponent* C, const FString& Skin, const FString& Gun)
{
	UStaticMesh* M = C ? C->GetStaticMesh() : nullptr;
	if (!M)
	{
		return;
	}
	Waiting.RemoveAll([C](const FWait& W) { return W.C.Get() == C || !W.C.IsValid(); });
	const FBSSkin* S = Skin.IsEmpty() ? nullptr : UBSProfile::Find(Skin);
	UMaterialInstanceDynamic* D = S ? Finished(Skin, Gun) : nullptr;
	// paint left on from the model that was here before would sit on the wrong parts
	C->EmptyOverrideMaterials();
	if (C->IsPSOPrecaching()) { C->CheckPSOPrecachingAndBoostPriority(EPSOPrecachePriority::Highest); }
	if (!D)
	{
		return;
	}
	const bool bFull = C->GetForcedLodModel() > 0;
	if (Ready(M, S->Id, Gun, bFull))
	{
		Dress(C, D);
		return;
	}
	Probes[M->GetName() + TEXT("|") + S->Id + (bFull ? TEXT("|1") : TEXT("|0"))]->CheckPSOPrecachingAndBoostPriority(EPSOPrecachePriority::Highest);
	FWait& W = Waiting.AddDefaulted_GetRef();
	W.C = C;
	W.M = M;
	W.Skin = Skin;
	W.Gun = Gun;
	W.Since = FPlatformTime::Seconds();
}

void UBSAssets::Dresser()
{
	const double T = FPlatformTime::Seconds();
	for (int32 I = Waiting.Num() - 1; I >= 0; --I)
	{
		const FWait W = Waiting[I];
		UStaticMeshComponent* C = W.C.Get();
		if (!C || C->GetStaticMesh() != W.M.Get())
		{
			Waiting.RemoveAt(I);
		}
		else if (Ready(W.M.Get(), W.Skin, W.Gun, C->GetForcedLodModel() > 0) || T - W.Since > 60.0)
		{
			Waiting.RemoveAt(I);
			Dress(C, Finished(W.Skin, W.Gun));
			++Late;
			UE_LOG(LogTemp, Display, TEXT("Scarline: %s on %s was ready after %.1f s"), *W.Skin, *W.M->GetName(), T - W.Since);
		}
	}
	// the rest, so a finish is ready long before anybody looks at it: what this player wears first, then one of every kind of paint
	if (bInMatch || bIntroOn || bFilm || bCards || bReel || T < NextAt || Queue.Num() || QueueFin.Num() || Waiting.Num() || PipelineStateCache::NumActivePrecacheRequests() > 24)
	{
		return;
	}
	const UBSProfile* P = UBSProfile::Get(this);
	NextAt = T + 0.05;
	auto Prepare = [this](int32 It, const FString& Id)
	{
		const FString Gun = BSGuns::List[It].Key;
		Ready(Mesh(TEXT("TP_") + Gun), Id, Gun, true);
		Ready(Mesh(TEXT("TP_") + Gun), Id, Gun, false);
	};
	for (int32 I = 0; P && I < BSGuns::HE; ++I)
	{
		const FBSSkin* S = UBSProfile::Find(P->Worn(UBSProfile::WeaponKey(I)));
		const FString Key = BSGuns::List[I].Key + FString(TEXT("|")) + (S ? S->Id : FString());
		if (!Done.Contains(Key))
		{
			Done.Add(Key);
			Prepare(I, FString());
			if (S) { Prepare(I, S->Id); }
			return;
		}
	}
	const TArray<FString>& All = UBSProfile::Order();
	while (Next < All.Num())
	{
		const FBSSkin* S = UBSProfile::Find(All[Next++]);
		const FString Kind = S ? TEXT("fx|") + S->Fx : FString();
		if (!S || Done.Contains(Kind))
		{
			continue;
		}
		for (int32 I = 0; I < BSGuns::HE; ++I)
		{
			if (UBSProfile::WeaponKey(I) == S->Weapon)
			{
				Done.Add(Kind);
				Prepare(I, S->Id);
				return;
			}
		}
	}
	if (NoteAt == 0.0)
	{
		NoteAt = T;
		UE_LOG(LogTemp, Display, TEXT("Scarline: every finish prepared, %d looks, %.0f s after the start"), Probes.Num(), T - GStartTime);
	}
}

void UBSAssets::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(Tick_);
	Super::Deinitialize();
}

void UBSAssets::Stick(UStaticMeshComponent* C, const TArray<FString>& Four, float Far)
{
	if (!C || !C->GetOwner()) { return; }
	const TArray<USceneComponent*> Kids = C->GetAttachChildren();
	for (int32 J = 0; J < 4; ++J)
	{
		const FName Tag(*FString::Printf(TEXT("st%d"), J));
		UStaticMeshComponent* K = nullptr;
		for (USceneComponent* Q : Kids) { if (Q && Q->ComponentHasTag(Tag)) { K = Cast<UStaticMeshComponent>(Q); } }
		const FString Id = Four.IsValidIndex(J) ? Four[J] : FString(), Name = C->GetStaticMesh() && !Id.IsEmpty() ? FString::Printf(TEXT("ST_%s_%d"), *C->GetStaticMesh()->GetName(), J) : FString();
		UStaticMesh* M = Name.IsEmpty() || !FPackageName::DoesPackageExist(TEXT("/Game/BS/Mesh/") + Name) ? nullptr : Mesh(Name);
		UMaterialInterface* Paint_ = M && UBSProfile::Find(Id) ? Material(TEXT("MI_") + Id) : nullptr;
		if (!Paint_) { if (K) { K->SetStaticMesh(nullptr); } continue; }
		if (!K)
		{
			K = NewObject<UStaticMeshComponent>(C->GetOwner());
			K->ComponentTags.Add(Tag);
			K->SetupAttachment(C);
			K->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			K->SetCastShadow(false);
			K->FirstPersonPrimitiveType = C->FirstPersonPrimitiveType;
			K->SetOwnerNoSee(C->bOwnerNoSee);
			if (Far > 0.f) { K->SetCullDistance(Far); }
			K->RegisterComponent();
		}
		K->SetStaticMesh(M);
		K->SetMaterial(0, Paint_);
		K->SetVisibility(C->GetVisibleFlag());
		K->SetHiddenInGame(C->bHiddenInGame);
	}
}

const FSlateBrush* UBSAssets::Face(const FString& Pic, const TArray<uint8>& Photo, const FString& Name)
{
	if (Pic == TEXT("photo") && Photo.Num())
	{
		const uint32 Key = FCrc::MemCrc32(Photo.GetData(), Photo.Num());
		if (!PhotoBrush.Contains(Key))
		{
			// a picture that can't be read is remembered as such, so it is tried once
			UTexture2D* T = BSFace::Decode(Photo);
			TSharedPtr<FSlateBrush> B;
			if (T) { Photos.Add(Key, T); B = MakeShared<FSlateBrush>(); B->SetResourceObject(T); B->ImageSize = FVector2D(1.f, 1.f); B->DrawAs = ESlateBrushDrawType::Image; }
			PhotoBrush.Add(Key, B);
		}
		if (const FSlateBrush* B = PhotoBrush[Key].Get()) { return B; }
	}
	static const TCHAR* Badges[] = { TEXT("st_cinder"), TEXT("st_foundry"), TEXT("st_harbor"), TEXT("st_dunes"), TEXT("st_hanok"), TEXT("st_tram"), TEXT("st_eye"), TEXT("st_onetap"), TEXT("st_claw"), TEXT("st_smoke"), TEXT("st_defused"), TEXT("st_ace"), TEXT("st_skull") };
	return Picture(Pic.StartsWith(TEXT("st_")) && UBSProfile::Find(Pic) ? Pic : FString(Badges[FCrc::StrCrc32(*Name) % UE_ARRAY_COUNT(Badges)]));
}

const FSlateBrush* UBSAssets::FaceOf(const ABSPlayerState* S)
{
	return S ? Face(S->Finish(TEXT("pic")), S->Photo(), S->GetPlayerName()) : nullptr;
}

const FSlateBrush* UBSAssets::Picture(const FString& Name)
{
	if (const TSharedPtr<FSlateBrush>* P = Pictures.Find(Name))
	{
		return P->Get();
	}
	const FString Path = TEXT("/Game/BS/UI/") + Name;
	UTexture2D* T = FPackageName::DoesPackageExist(Path) ? Cast<UTexture2D>(Load(Path)) : nullptr;
	TSharedPtr<FSlateBrush> B;
	if (T)
	{
		B = MakeShared<FSlateBrush>();
		B->SetResourceObject(T);
		B->ImageSize = Name.StartsWith(TEXT("st_")) ? FVector2D(1.f, 1.f) : FVector2D(T->GetSizeX(), T->GetSizeY());
		B->DrawAs = ESlateBrushDrawType::Image;
	}
	Pictures.Add(Name, B);
	return B.Get();
}

void UBSAssets::Limit(const UObject* Context)
{
	if (!Top)
	{
		Top = NewObject<USubmixEffectDynamicsProcessorPreset>(this);
		FSubmixEffectDynamicsProcessorSettings S;
		S.DynamicsProcessorType = ESubmixEffectDynamicsProcessorType::Limiter;
		S.PeakMode = ESubmixEffectDynamicsPeakMode::Peak;
		S.LinkMode = ESubmixEffectDynamicsChannelLinkMode::Peak;
		S.ThresholdDb = -4.f;
		S.KneeBandwidthDb = 4.f;
		S.LookAheadMsec = 3.f;
		S.AttackTimeMsec = 0.5f;
		S.ReleaseTimeMsec = 60.f;
		S.bAnalogMode = false;
		Top->SetSettings(S);
	}
	UAudioMixerBlueprintLibrary::RemoveMasterSubmixEffect(Context, Top);
	UAudioMixerBlueprintLibrary::AddMasterSubmixEffect(Context, Top);
}

void UBSAssets::SetVolume(float V)
{
	Loudness = V;
	if (GEngine)
	{
		if (FAudioDeviceHandle D = GEngine->GetMainAudioDevice())
		{
			D->SetTransientPrimaryVolume(V);
		}
	}
}
