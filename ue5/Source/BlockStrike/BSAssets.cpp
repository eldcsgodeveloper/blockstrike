#include "BSAssets.h"
#include "Animation/AnimSequence.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/NetDriver.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "Sound/SoundAttenuation.h"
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
	if (GEngine)
	{
		GEngine->OnNetworkFailure().AddUObject(this, &UBSAssets::OnNetError);
	}
}

void UBSAssets::OnNetError(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Type, const FString& Text)
{
	LastProblem = Text.IsEmpty() ? FString(TEXT("Lost the connection.")) : Text;
	bInMatch = false;
	bHosting = false;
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
		O = StaticLoadObject(UObject::StaticClass(), nullptr, *(Path + TEXT(".") + FPackageName::GetShortName(Path)));
	}
	if (!O)
	{
		UE_LOG(LogTemp, Warning, TEXT("Block Strike: missing asset %s"), *Path);
	}
	Kept.Add(Path, O);
	return O;
}

UStaticMesh* UBSAssets::Mesh(const FString& Name) { return Cast<UStaticMesh>(Load(TEXT("/Game/BS/Mesh/") + Name)); }
UMaterialInterface* UBSAssets::Material(const FString& Name) { return Cast<UMaterialInterface>(Load(TEXT("/Game/BS/Materials/") + Name)); }
USkeletalMesh* UBSAssets::Soldier(bool bCT) { return Cast<USkeletalMesh>(Load(bCT ? TEXT("/Game/BS/Soldiers/CT/SK_CT") : TEXT("/Game/BS/Soldiers/T/SK_T"))); }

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
	const float Pitch = FMath::FRandRange(0.97f, 1.03f);
	if (bFlat)
	{
		UGameplayStatics::PlaySound2D(Context, S, Volume, Pitch);
		return;
	}
	const int32 Key = FMath::RoundToInt(Radius);
	TObjectPtr<USoundAttenuation>& At = Falloff.FindOrAdd(Key);
	if (!At)
	{
		At = NewObject<USoundAttenuation>(this);
		At->Attenuation.bAttenuate = true;
		At->Attenuation.bSpatialize = true;
		At->Attenuation.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;
		At->Attenuation.AttenuationShapeExtents = FVector(250.f, 0.f, 0.f);
		At->Attenuation.FalloffDistance = Radius;
	}
	UGameplayStatics::PlaySoundAtLocation(Context, S, Loc, Volume, Pitch, 0.f, At);
}
