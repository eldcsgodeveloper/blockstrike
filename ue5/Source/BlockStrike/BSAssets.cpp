#include "BSAssets.h"
#include "BSProfile.h"
#include "BSWorld.h"
#include "Misc/ConfigCacheIni.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "AudioDevice.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"
#include "Materials/MaterialInstanceDynamic.h"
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
	GConfig->GetString(TEXT("BlockStrike"), TEXT("Map"), MapId, GGameUserSettingsIni);
	GConfig->GetInt(TEXT("BlockStrike"), TEXT("Mode"), PlayMode, GGameUserSettingsIni);
	GConfig->GetInt(TEXT("BlockStrike"), TEXT("Level"), Level, GGameUserSettingsIni);
	PlayMode = FMath::Clamp(PlayMode, 0, 3);
	if (!FBSMap::Find(MapId) || FBSMap::Find(MapId)->Team == 2)
	{
		MapId = TEXT("dunes");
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
USkeletalMesh* UBSAssets::Skin(const FString& Name) { return Cast<USkeletalMesh>(Load(TEXT("/Game/BS/Mesh/") + Name)); }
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
	{
		FString Kind, Rest;
		Name.Split(TEXT("_"), &Kind, &Rest);
		const int32 I = Kind == TEXT("own") || Kind == TEXT("near") || Kind == TEXT("far") || Kind == TEXT("hand") ? 0 : Kind == TEXT("foot") ? 1 : Kind == TEXT("big") || Kind == TEXT("bomb") || Kind == TEXT("nade") ? 2 : Kind == TEXT("imp") || Kind == TEXT("body") || Kind == TEXT("blade") || Kind == TEXT("brk") ? 3 : Kind == TEXT("music") ? 4 : Kind == TEXT("ui") || Kind == TEXT("case") ? 5 : -1;
		// a slider at half should sound like half
		Volume *= I < 0 ? 1.f : Kinds[I] * FMath::Sqrt(Kinds[I]);
	}
	if (Volume <= 0.001f)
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

void UBSAssets::Paint(UStaticMeshComponent* C, const FString& Skin, const FString& Gun)
{
	const UStaticMesh* M = C ? C->GetStaticMesh() : nullptr;
	if (!M)
	{
		return;
	}
	const FBSSkin* S = Skin.IsEmpty() ? nullptr : UBSProfile::Find(Skin);
	UMaterialInstanceDynamic* D = nullptr;
	if (S)
	{
		const FString Key = S->Id + TEXT("|") + Gun;
		TObjectPtr<UMaterialInstanceDynamic>& Kept_ = Paints.FindOrAdd(Key);
		UMaterialInterface* Moving = Kept_ || S->Fx.IsEmpty() || S->C.Num() < 12 || S->V.Num() < 4 || S->Q.Num() < 4 || S->B.Num() < 4 || S->Off.Num() < 2 ? nullptr : Material(TEXT("M_Move_") + S->Fx);
		if (Moving)
		{
			Kept_ = UMaterialInstanceDynamic::Create(Moving, this);
			for (int32 I = 0; I < 4; ++I)
			{
				Kept_->SetVectorParameterValue(FName(*FString::Printf(TEXT("C%d"), I)), FLinearColor(S->C[I * 3], S->C[I * 3 + 1], S->C[I * 3 + 2]));
			}
			Kept_->SetVectorParameterValue(TEXT("V"), FLinearColor(S->V[0], S->V[1], S->V[2], S->V[3]));
			Kept_->SetVectorParameterValue(TEXT("Q"), FLinearColor(S->Q[0], S->Q[1], S->Q[2], S->Q[3]));
			Kept_->SetVectorParameterValue(TEXT("B"), FLinearColor(S->B[0], S->B[1], S->B[2], S->B[3]));
			Kept_->SetVectorParameterValue(TEXT("Off"), FLinearColor(S->Off[0], S->Off[1], 0.f, 0.f));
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
		}
		D = Kept_;
	}
	const TArray<FStaticMaterial>& L = M->GetStaticMaterials();
	for (int32 I = 0; I < L.Num(); ++I)
	{
		if (L[I].ImportedMaterialSlotName.ToString().Contains(TEXT("_fin")))
		{
			C->SetMaterial(I, D ? D : L[I].MaterialInterface.Get());
		}
	}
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
		B->ImageSize = FVector2D(T->GetSizeX(), T->GetSizeY());
		B->DrawAs = ESlateBrushDrawType::Image;
	}
	Pictures.Add(Name, B);
	return B.Get();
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
