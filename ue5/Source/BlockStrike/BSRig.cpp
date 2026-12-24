#include "BSRig.h"
#include "BSAssets.h"
#include "BSGuns.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Async/Async.h"
#include "Dom/JsonObject.h"
#include "Misc/ScopeLock.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

TArray<FName> UBSRig::Bones;

TSharedPtr<UBSRig::FSet> UBSRig::Load(int32 Item)
{
	static FCriticalSection Door;
	FScopeLock Lock(&Door);
	static TMap<int32, TSharedPtr<FSet>> Kept;
	static TSharedPtr<FJsonObject> Index;
	if (const TSharedPtr<FSet>* K = Kept.Find(Item))
	{
		return *K;
	}
	const FString Dir = FPaths::ProjectContentDir() / TEXT("Data/VM");
	if (!Index.IsValid())
	{
		FString Text;
		FFileHelper::LoadFileToString(Text, *(Dir / TEXT("index.json")));
		FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Index);
		if (!Index.IsValid())
		{
			return nullptr;
		}
		for (const TSharedPtr<FJsonValue>& V : Index->GetArrayField(TEXT("bones")))
		{
			Bones.Add(FName(*V->AsString()));
		}
	}
	const FString Key = BSGuns::List[Item].Key;
	TArray<uint8> Raw;
	const TSharedPtr<FJsonObject>* J;
	if (!Index->TryGetObjectField(Key, J) || !FFileHelper::LoadFileToArray(Raw, *(Dir / (Key + TEXT(".bin")))))
	{
		UE_LOG(LogTemp, Error, TEXT("Block Strike: no moves for %s"), *Key);
		return nullptr;
	}
	TSharedPtr<FSet> S = MakeShared<FSet>();
	for (const TSharedPtr<FJsonValue>& V : (*J)->GetArrayField(TEXT("parts")))
	{
		S->Parts.Add(V->AsString());
	}
	const int32 Nb = Bones.Num(), Np = S->Parts.Num();
	for (const auto& P : (*J)->GetObjectField(TEXT("clips"))->Values)
	{
		const TArray<TSharedPtr<FJsonValue>>& A = P.Value->AsArray();
		const int64 At = int64(A[0]->AsNumber());
		FClip& C = S->Clips.Add(FName(*FString(P.Key)));
		C.Frames = int32(A[1]->AsNumber());
		const float* F = reinterpret_cast<const float*>(Raw.GetData() + At);
		if (At + int64(Nb * 3 + C.Frames * (Nb * 7 + Np * 8)) * 4 > Raw.Num())
		{
			UE_LOG(LogTemp, Error, TEXT("Block Strike: %s is cut short"), *Key);
			S->Clips.Remove(FName(*FString(P.Key)));
			continue;
		}
		for (int32 I = 0; I < Nb; ++I, F += 3)
		{
			C.Scale.Add(FVector3f(F[0], F[1], F[2]));
		}
		for (int32 I = 0; I < Nb * C.Frames; ++I, F += 7)
		{
			C.Pos.Add(FVector3f(F[0], F[1], F[2]));
			C.Rot.Add(FQuat4f(F[3], F[4], F[5], F[6]).GetNormalized());
		}
		for (int32 I = 0; I < Np * C.Frames; ++I, F += 8)
		{
			C.PPos.Add(FVector3f(F[0], F[1], F[2]));
			C.PRot.Add(FQuat4f(F[3], F[4], F[5], F[6]).GetNormalized());
			C.PVis.Add(F[7] > 0.5f ? 1 : 0);
		}
	}
	Kept.Add(Item, S);
	return S;
}

void UBSRig::Warm()
{
	Async(EAsyncExecution::ThreadPool, []() { for (int32 I = 0; I < BSGuns::Num; ++I) { Load(I); } });
}

bool UBSRig::Has(FName Clip) const
{
	return Set.IsValid() && Set->Clips.Contains(Clip);
}

void UBSRig::Hold(int32 InItem, bool bCT)
{
	UBSAssets* As = UBSAssets::Get(this);
	if (!As || (InItem == Item && bCT == bSide))
	{
		return;
	}
	auto Mine = [](UPrimitiveComponent* C)
	{
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
		C->SetCastShadow(false);
	};
	if (!Arms || bCT != bSide)
	{
		if (!Arms)
		{
			Arms = NewObject<UPoseableMeshComponent>(GetOwner());
			Arms->SetupAttachment(this);
			Mine(Arms);
			Arms->SetBoundsScale(20.f);
			Arms->RegisterComponent();
		}
		Arms->SetSkinnedAssetAndUpdate(As->Skin(bCT ? TEXT("VM_CT") : TEXT("VM_T")));
		Map.Reset();
	}
	Item = InItem;
	bSide = bCT;
	Set = Load(Item);
	if (!Set.IsValid())
	{
		return;
	}
	if (!Map.Num() && Arms->GetSkinnedAsset())
	{
		const FReferenceSkeleton& R = Arms->GetSkinnedAsset()->GetRefSkeleton();
		for (const FName& B : Bones)
		{
			Map.Add(R.FindBoneIndex(B));
		}
	}
	while (Parts.Num() < Set->Parts.Num())
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(GetOwner());
		C->SetupAttachment(this);
		Mine(C);
		C->RegisterComponent();
		Parts.Add(C);
	}
	for (int32 I = 0; I < Parts.Num(); ++I)
	{
		Parts[I]->SetStaticMesh(Set->Parts.IsValidIndex(I) ? As->Mesh(Set->Parts[I]) : nullptr);
	}
	Paint(Worn);
	Now = NAME_None;
	Blend = 0.f;
	Arms->SetVisibility(bShown);
	Step(0.f);
}

void UBSRig::Show(bool bOn)
{
	if (bOn != bShown)
	{
		bShown = bOn;
		SetVisibility(bOn, true);
	}
}

void UBSRig::Paint(const FString& Finish)
{
	UBSAssets* As = UBSAssets::Get(this);
	Worn = Finish;
	Counted = -1;
	for (UStaticMeshComponent* C : Parts)
	{
		if (As && C && C->GetStaticMesh() && Item >= 0)
		{
			As->Paint(C, Worn, BSGuns::List[Item].Key);
		}
	}
}

void UBSRig::Count(int32 Kills)
{
	if (Kills == Counted)
	{
		return;
	}
	Counted = Kills;
	for (UStaticMeshComponent* C : Parts)
	{
		for (int32 I = 0; C && I < C->GetNumMaterials(); ++I)
		{
			if (UMaterialInstanceDynamic* D = Cast<UMaterialInstanceDynamic>(C->GetMaterial(I)))
			{
				D->SetScalarParameterValue(TEXT("Kills"), float(Kills));
			}
		}
	}
}

void UBSRig::Glove(const FString& Finish)
{
	UBSAssets* As = UBSAssets::Get(this);
	const FString Key = Finish + (bSide ? TEXT("|CT") : TEXT("|T"));
	if (!As || !Arms || !Arms->GetSkinnedAsset() || Key == Gloves)
	{
		return;
	}
	Gloves = Key;
	const TArray<FSkeletalMaterial>& L = Cast<USkeletalMesh>(Arms->GetSkinnedAsset())->GetMaterials();
	for (int32 I = 0; I < L.Num(); ++I)
	{
		UMaterialInterface* Own = L[I].MaterialInterface;
		UMaterialInterface* M = Finish.IsEmpty() ? nullptr : As->Material(TEXT("M_Glove_") + Finish);
		if (!M || !Own)
		{
			Arms->SetMaterial(I, Own);
			continue;
		}
		UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(M, this);
		for (const TCHAR* N : { TEXT("Map"), TEXT("Nor") })
		{
			UTexture* Tx = nullptr;
			if (Own->GetTextureParameterValue(FName(N), Tx) && Tx)
			{
				D->SetTextureParameterValue(FName(N), Tx);
			}
		}
		FLinearColor C;
		float R;
		if (Own->GetVectorParameterValue(FName(TEXT("Color")), C))
		{
			D->SetVectorParameterValue(TEXT("Color"), C);
		}
		if (Own->GetScalarParameterValue(FName(TEXT("Rough")), R))
		{
			D->SetScalarParameterValue(TEXT("Rough"), R);
		}
		Arms->SetMaterial(I, D);
	}
}

void UBSRig::Play(FName Clip, float Rate)
{
	if (!Has(Clip))
	{
		return;
	}
	if (Arms && Clip != TEXT("draw"))
	{
		From = Arms->BoneSpaceTransforms;
		Blend = 1.f;
	}
	Now = Clip;
	Speed = Rate;
	T = 0.f;
}

void UBSRig::Step(float Dt)
{
	if (!Set.IsValid() || !Arms)
	{
		return;
	}
	const FClip* C = Now.IsNone() ? nullptr : Set->Clips.Find(Now);
	if (C)
	{
		T += Dt * Speed;
		if (T * 30.f >= C->Frames - 1)
		{
			Now = NAME_None;
			C = nullptr;
		}
	}
	Blend = FMath::Max(0.f, Blend - Dt * 14.f);
	if (C)
	{
		Pose(*C, T * 30.f, Blend);
	}
	else if (const FClip* Idle = Set->Clips.Find(TEXT("idle")))
	{
		Pose(*Idle, 0.f, Blend);
	}
}

void UBSRig::Pose(const FClip& C, float Frame, float Mix)
{
	const int32 Nb = Bones.Num(), Np = Set->Parts.Num(), A = FMath::Clamp(FMath::FloorToInt32(Frame), 0, C.Frames - 1), B = FMath::Min(A + 1, C.Frames - 1);
	const float K = FMath::Clamp(Frame - A, 0.f, 1.f);
	TArray<FTransform>& Out = Arms->BoneSpaceTransforms;
	for (int32 I = 0; I < Nb && Map.IsValidIndex(I); ++I)
	{
		if (!Out.IsValidIndex(Map[I]))
		{
			continue;
		}
		FTransform X(FQuat(FQuat4f::Slerp(C.Rot[A * Nb + I], C.Rot[B * Nb + I], K)), FVector(FMath::Lerp(C.Pos[A * Nb + I], C.Pos[B * Nb + I], K)), FVector(C.Scale[I]));
		if (Mix > 0.f && From.IsValidIndex(Map[I]) && I > 0)
		{
			X.Blend(X, From[Map[I]], Mix);
			X.SetScale3D(FVector(C.Scale[I]));
		}
		Out[Map[I]] = X;
	}
	if (Item == BSGuns::Karambit && Now != TEXT("stab") && Arms->GetSkinnedAsset())
	{
		// the wrist turns so far here that the sleeve wrung itself thin at the elbow: let the upper sleeve follow the forearm
		const FReferenceSkeleton& R = Arms->GetSkinnedAsset()->GetRefSkeleton();
		for (const TCHAR* Side : { TEXT("Left"), TEXT("Right") })
		{
			const int32 Up = R.FindBoneIndex(FName(*FString::Printf(TEXT("%sArm"), Side))), Fore = R.FindBoneIndex(FName(*FString::Printf(TEXT("%sForeArm"), Side)));
			if (!Out.IsValidIndex(Up) || !Out.IsValidIndex(Fore) || R.GetParentIndex(Fore) != Up)
			{
				continue;
			}
			const FTransform Rest = R.GetRefBonePose()[Fore];
			// in the space of the upper arm's parent
			FTransform F = Out[Fore] * Out[Up];
			F.SetScale3D(FVector::OneVector);
			Out[Up] = Rest.Inverse() * F;
			Out[Fore] = Rest;
		}
	}
	Arms->MarkRefreshTransformDirty();
	Arms->RefreshBoneTransforms();
	for (int32 I = 0; I < Np && Parts.IsValidIndex(I); ++I)
	{
		Parts[I]->SetRelativeLocationAndRotation(FVector(FMath::Lerp(C.PPos[A * Np + I], C.PPos[B * Np + I], K)), FQuat(FQuat4f::Slerp(C.PRot[A * Np + I], C.PRot[B * Np + I], K)));
		const bool bSee = bShown && C.PVis[A * Np + I] != 0;
		if (Parts[I]->IsVisible() != bSee)
		{
			Parts[I]->SetVisibility(bSee);
		}
	}
}
