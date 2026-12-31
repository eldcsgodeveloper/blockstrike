#include "BSRig.h"
#include "BSAssets.h"
#include "BSGuns.h"
#include "Camera/CameraComponent.h"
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
	const FString Key = Item == Work ? FString(TEXT("bomb")) : FString(BSGuns::List[Item].Key);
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
	double Size = 1.;
	S->Size = (*J)->TryGetNumberField(TEXT("scale"), Size) ? float(Size) : 1.f;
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

const FBSPort* UBSRig::Ports(int32 Item, bool bFirst)
{
	static TMap<int32, FBSPort> L[2];
	static bool bRead = false;
	if (!bRead)
	{
		bRead = true;
		FString Text;
		TSharedPtr<FJsonObject> J;
		if (FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / TEXT("Data/muzzles.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) && J.IsValid())
		{
			for (int32 I = 0; I < BSGuns::Num; ++I)
			{
				const TSharedPtr<FJsonObject>* G;
				if (!J->TryGetObjectField(BSGuns::List[I].Key, G))
				{
					continue;
				}
				for (int32 K = 0; K < 2; ++K)
				{
					const TArray<TSharedPtr<FJsonValue>>& A = (*G)->GetArrayField(K ? TEXT("fp") : TEXT("tp"));
					auto V = [&A](int32 N) { return FVector(A[N * 3]->AsNumber(), A[N * 3 + 1]->AsNumber(), A[N * 3 + 2]->AsNumber()); };
					FBSPort& P = L[K].Add(I);
					P.Tip = V(0); P.Dir = V(1); P.Port = V(2); P.Side = V(3); P.Up = V(4);
					P.Bolt = float((*G)->GetNumberField(TEXT("bolt")));
				}
			}
		}
	}
	return L[bFirst ? 1 : 0].Find(Item);
}

bool UBSRig::Where(const UCameraComponent* Eye, bool bPort, FVector& At, FVector& Dir) const
{
	const FBSPort* P = Ports(Item, true);
	if (!P || !Eye || !Parts.Num() || !Parts[0]->GetStaticMesh())
	{
		return false;
	}
	const FTransform& X = Parts[0]->GetComponentTransform();
	FVector L = Eye->GetComponentTransform().InverseTransformPositionNoScale(X.TransformPosition(bPort ? P->Port : P->Tip));
	const float K = Eye->FirstPersonScale, W = K * FMath::Tan(FMath::DegreesToRadians(Eye->FieldOfView * 0.5f)) / FMath::Tan(FMath::DegreesToRadians(Eye->FirstPersonFieldOfView * 0.5f));
	L.X *= K; L.Y *= W; L.Z *= W;
	At = Eye->GetComponentTransform().TransformPositionNoScale(L);
	// through the same lens, or what drifts off the barrel leaves it at an angle
	FVector D = Eye->GetComponentTransform().InverseTransformVectorNoScale(X.TransformVectorNoScale(bPort ? P->Side : P->Dir));
	D.X *= K; D.Y *= W; D.Z *= W;
	Dir = Eye->GetComponentTransform().TransformVectorNoScale(D.GetSafeNormal());
	return true;
}

void UBSRig::Shoot(const UCameraComponent* Eye, const FVector& Bullet)
{
	const FBSGun& G = BSGuns::List[FMath::Clamp(Item, 0, BSGuns::Num - 1)];
	const FBSPort* P = Ports(Item, true);
	UBSAssets* As = UBSAssets::Get(this);
	if (!P || !As || !Parts.Num())
	{
		return;
	}
	// the shock: straight back into the shoulder, the barrel up, and a little twist that is never the same
	const bool bPistol = G.Slot == 2;
	const float Back = G.bSniper ? 150.f : bPistol ? 95.f : G.bQuiet ? 62.f : 84.f, Lift = G.bSniper ? 105.f : bPistol ? 205.f : G.bQuiet ? 24.f : 38.f;
	const float Tired = 1.f + 0.25f * FMath::Min(Heat, 4.f) / 4.f;
	PushV += FVector(-Back, FMath::FRandRange(-10.f, 10.f), FMath::FRandRange(2.f, 12.f)) * Tired;
	TwistV += FVector(Lift * Tired, FMath::FRandRange(-22.f, 22.f) * (bPistol ? 1.6f : 1.f), FMath::FRandRange(-60.f, 60.f) * (G.bSniper ? 1.4f : 1.f));
	Slide = 1.f;
	Heat = FMath::Min(Heat + 1.f, 12.f);
	FireT = 0.f;
	FireLen = G.bSniper ? 0.06f : 0.042f;
	// the flash hangs on the barrel, so it can't be anywhere else: a star seen from behind and two tongues along the bore
	UMaterialInterface* M = As->Material(TEXT("M_Flash"));
	if (!M)
	{
		return;
	}
	while (Fires.Num() < 4)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(GetOwner());
		C->SetupAttachment(Parts[0]);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
		C->SetCastShadow(false);
		C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")));
		UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(M, this);
		C->SetMaterial(0, D);
		C->SetTranslucentSortPriority(5);
		C->RegisterComponent();
		Fires.Add(C);
		FirePaint.Add(D);
	}
	const float Size = G.bSniper ? 46.f : bPistol ? 30.f : G.bQuiet ? 7.f : 25.f, Roll = FMath::FRandRange(0.f, 360.f), Vary = FMath::FRandRange(0.75f, 1.2f);
	const FQuat Along = FRotationMatrix::MakeFromXZ(P->Dir, P->Up).ToQuat();
	for (int32 I = 0; I < 3; ++I)
	{
		const float Len = I ? Size * 1.7f * Vary : Size * Vary, Wide = I ? Size * 0.85f * Vary : Len;
		const FQuat Q = I ? Along * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Roll + I * 90.f)) : Along * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Roll)) * FQuat(FVector::RightVector, UE_HALF_PI);
		Fires[I]->SetRelativeTransform(FTransform(Q, P->Tip + P->Dir * (I ? Len * 0.42f : 1.5f), FVector(Len, Wide, 100.f) / 100.f));
		FirePaint[I]->SetVectorParameterValue(TEXT("Tile"), I ? FLinearColor(8.f + 2.f * FMath::RandHelper(2), 10.f, 0.f) : FLinearColor(8.f + 2.f * FMath::RandHelper(4), 8.f, 0.f));
		FirePaint[I]->SetScalarParameterValue(TEXT("Heat"), G.bQuiet ? 0.5f : I ? 5.f : 7.f);
	}
	// the bullet's streak from the muzzle to where it goes: drawn on the gun, so nothing you do while shooting can part the two
	const FTransform X = Parts[0]->GetComponentTransform();
	FVector D = P->Dir.GetSafeNormal(), To = P->Up;
	if (Eye)
	{
		if (!Bullet.IsNearlyZero())
		{
			FVector B = Eye->GetComponentTransform().InverseTransformVectorNoScale(Bullet);
			const float Lens = FMath::Tan(FMath::DegreesToRadians(Eye->FirstPersonFieldOfView * 0.5f)) / FMath::Tan(FMath::DegreesToRadians(Eye->FieldOfView * 0.5f));
			B.Y *= Lens; B.Z *= Lens;
			D = X.InverseTransformVectorNoScale(Eye->GetComponentTransform().TransformVectorNoScale(B.GetSafeNormal()));
		}
		To = X.InverseTransformPosition(Eye->GetComponentLocation()) - P->Tip;
	}
	// the picture fades in along its length, so it starts a little way back inside the barrel
	const float Long = 340.f, Wide = G.bSniper ? 5.f : 3.6f;
	Fires[3]->SetRelativeTransform(FTransform(FRotationMatrix::MakeFromXZ(D, To).ToQuat(), P->Tip + D * Long * 0.4f, FVector(Long, Wide, 100.f) / 100.f));
	FirePaint[3]->SetVectorParameterValue(TEXT("Tile"), FLinearColor(12.f, 10.f, 0.f));
	FirePaint[3]->SetScalarParameterValue(TEXT("Line"), 1.f);
	FirePaint[3]->SetScalarParameterValue(TEXT("Heat"), G.bSniper ? 5.f : G.bQuiet ? 2.6f : 3.4f);
}

void UBSRig::Warm()
{
	Async(EAsyncExecution::ThreadPool, []() { for (int32 I = 0; I < BSGuns::Num; ++I) { Load(I); } Load(Work); });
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
		Parts[I]->SetRelativeScale3D(FVector(Set->Size));
	}
	for (UStaticMeshComponent* C : Parts) { if (C && Item == Work) { C->EmptyOverrideMaterials(); } }
	Paint(Worn);
	// the recorded hold has the barrel looking well to the left of the crosshair, so every bullet left it at an angle
	Align = FTransform::Identity;
	const FBSPort* Bore = Ports(Item, true);
	const FClip* Rest = Set->Clips.Find(TEXT("idle"));
	if (Bore && Rest && Rest->PPos.Num())
	{
		const FQuat Q(Rest->PRot[0]);
		const FVector D = Q.RotateVector(Bore->Dir).GetSafeNormal(), Tip = Q.RotateVector(Bore->Tip) + FVector(Rest->PPos[0]);
		const FQuat C = FQuat::FindBetweenNormals(D, FVector(-0.03f, -1.f, 0.014f).GetSafeNormal());
		const FVector Piv = Tip * 0.55f;
		Align = FTransform(C, Piv - C.RotateVector(Piv));
	}
	Arms->SetRelativeTransform(Align);
	Now = NAME_None;
	Blend = Slide = Heat = 0.f;
	FireT = 9.f;
	bOpen = false;
	Push = PushV = TwistV = TwistP = FVector::ZeroVector;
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
		if (As && C && C->GetStaticMesh() && Item >= 0 && Item != Work)
		{
			As->Paint(C, Worn, BSGuns::List[Item].Key);
		}
	}
}

void UBSRig::Stick(const TArray<FString>& Four)
{
	Stuck = Four;
	UBSAssets* As = UBSAssets::Get(this);
	for (UStaticMeshComponent* C : Parts) { if (As && C) { As->Stick(C, C->GetStaticMesh() && Item >= 0 && Item != Work ? Stuck : TArray<FString>()); } }
}

void UBSRig::Count(int32 Kills)
{
	const UBSAssets* As = UBSAssets::Get(this);
	if (Kills == Counted && (!As || LateSeen == As->Late))
	{
		return;
	}
	Counted = Kills;
	LateSeen = As ? As->Late : 0;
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
	Fitting = nullptr;
	if (!Finish.IsEmpty())
	{
		Fitting = NewObject<UPoseableMeshComponent>(As, NAME_None, RF_Transient);
		Fitting->SetSkinnedAssetAndUpdate(Arms->GetSkinnedAsset());
	}
	const TArray<FSkeletalMaterial>& L = Cast<USkeletalMesh>(Arms->GetSkinnedAsset())->GetMaterials();
	for (int32 I = 0; I < L.Num(); ++I)
	{
		UMaterialInterface* Own = L[I].MaterialInterface;
		UMaterialInterface* M = Finish.IsEmpty() ? nullptr : As->Material(TEXT("M_Glove_") + Finish);
		if (!M || !Own)
		{
			Arms->SetMaterial(I, Own);
			if (Fitting) { Fitting->SetMaterial(I, Own); }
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
		Fitting->SetMaterial(I, D);
	}
	if (Fitting)
	{
		// worn before in this session: on at once, without a moment of plain gloves at every new round
		if (Seen().Contains(Key)) { Dress(); } else { Fitting->PrecachePSOs(); }
	}
}

TSet<FString>& UBSRig::Seen()
{
	static TSet<FString> S;
	return S;
}

void UBSRig::Dress()
{
	for (int32 I = 0; I < Fitting->GetNumMaterials(); ++I) { Arms->SetMaterial(I, Fitting->GetMaterial(I)); }
	Fitting = nullptr;
	Seen().Add(Gloves);
}

void UBSRig::Keep()
{
	From = Arms->BoneSpaceTransforms;
	FromP.Reset();
	for (const UStaticMeshComponent* C : Parts) { FromP.Add(C->GetRelativeTransform()); }
	Blend = 1.f;
}

namespace
{
	/** Between two of the 30 recorded pictures a second: a curve through them, not a straight line, or every fast move changes its speed 30 times a second. Where something stops dead or is put somewhere else, the curve stops there too. */
	FVector3f Curve(const FVector3f& P0, const FVector3f& P1, const FVector3f& P2, const FVector3f& P3, float K)
	{
		const FVector3f A = P1 - P0, B = P2 - P1, C = P3 - P2;
		const float La = A.Size(), Lb = B.Size(), Lc = C.Size();
		FVector3f M1 = (A + B) * 0.5f, M2 = (B + C) * 0.5f;
		const float L1 = M1.Size(), L2 = M2.Size(), T1 = 2.f * FMath::Min(La, Lb), T2 = 2.f * FMath::Min(Lb, Lc);
		if (L1 > T1) { M1 *= L1 > 1.e-6f ? T1 / L1 : 0.f; }
		if (L2 > T2) { M2 *= L2 > 1.e-6f ? T2 / L2 : 0.f; }
		const float K2 = K * K, K3 = K2 * K;
		return P1 * (2.f * K3 - 3.f * K2 + 1.f) + M1 * (K3 - 2.f * K2 + K) + P2 * (-2.f * K3 + 3.f * K2) + M2 * (K3 - K2);
	}
	FQuat4f Curve(const FQuat4f& Q0, const FQuat4f& Q1, const FQuat4f& Q2, const FQuat4f& Q3, float K)
	{
		// as turns away from the first of the two, which is small enough to be handled like a place
		const FQuat4f Iq = Q1.Inverse();
		auto Off = [&Iq](const FQuat4f& Q) { FQuat4f D = Iq * Q; D.EnforceShortestArcWith(FQuat4f::Identity); return D.ToRotationVector(); };
		return (Q1 * FQuat4f::MakeFromRotationVector(Curve(Off(Q0), FVector3f::ZeroVector, Off(Q2), Off(Q3), K))).GetNormalized();
	}
}

void UBSRig::Play(FName Clip, float Rate)
{
	if (!Has(Clip))
	{
		return;
	}
	if (Arms && Clip != TEXT("draw")) { Keep(); }
	Now = Clip;
	Speed = Rate;
	T = 0.f;
}

void UBSRig::Stop()
{
	if ((Now == TEXT("inspect") || Now == TEXT("draw")) && Arms)
	{
		Keep();
		Now = NAME_None;
	}
}

void UBSRig::Step(float Dt)
{
	if (!Set.IsValid() || !Arms)
	{
		return;
	}
	if (Fitting && !Fitting->IsPSOPrecaching()) { Dress(); }
	const FClip* C = Now.IsNone() ? nullptr : Set->Clips.Find(Now);
	if (C)
	{
		// the karambit turns round the finger at a pace one can follow
		const float Pace = Item != BSGuns::Karambit ? 1.f : Now == TEXT("draw") ? 0.74f : Now == TEXT("inspect") && T < 1.45f ? 0.72f : 1.f;
		T += Dt * Speed * Pace;
		if (T * 30.f >= C->Frames - 1)
		{
			Now = NAME_None;
			C = nullptr;
			Keep(); // the last picture of a move isn't always the pose at rest
		}
	}
	Blend = FMath::Max(0.f, Blend - Dt * 11.f);
	// springs in small steps, so they feel the same at any frame rate
	{
		const FBSGun& G = BSGuns::List[FMath::Clamp(Item, 0, BSGuns::Num - 1)];
		const float Stiff = G.bSniper ? 120.f : G.Slot == 2 ? 190.f : 330.f, Damp = G.bSniper ? 15.f : G.Slot == 2 ? 19.f : 24.f;
		const int32 N = FMath::Clamp(FMath::CeilToInt32(Dt / 0.004f), 1, 16);
		const float H = FMath::Min(Dt, 0.064f) / N;
		for (int32 I = 0; I < N; ++I)
		{
			PushV += (Push * -Stiff - PushV * Damp) * H; Push += PushV * H;
			TwistV += (TwistP * -Stiff - TwistV * Damp) * H; TwistP += TwistV * H;
		}
		Twist = FRotator(TwistP.X, TwistP.Y, TwistP.Z);
		Slide = FMath::Max(0.f, Slide - Dt / (G.Slot == 2 ? 0.095f : 0.075f));
		Heat = FMath::Max(0.f, Heat - Dt * 5.f);
	}
	FireT += Dt;
	for (int32 I = 0; I < Fires.Num(); ++I)
	{
		const bool bLit = bShown && FireT <= FireLen;
		if (Fires[I]->IsVisible() != bLit) { Fires[I]->SetVisibility(bLit); }
	}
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
	const int32 A0 = FMath::Max(0, A - 1), B1 = FMath::Min(B + 1, C.Frames - 1);
	Mix = Mix * Mix * (3.f - 2.f * Mix);
	TArray<FTransform>& Out = Arms->BoneSpaceTransforms;
	for (int32 I = 0; I < Nb && Map.IsValidIndex(I); ++I)
	{
		if (!Out.IsValidIndex(Map[I]))
		{
			continue;
		}
		FTransform X(FQuat(Curve(C.Rot[A0 * Nb + I], C.Rot[A * Nb + I], C.Rot[B * Nb + I], C.Rot[B1 * Nb + I], K)), FVector(Curve(C.Pos[A0 * Nb + I], C.Pos[A * Nb + I], C.Pos[B * Nb + I], C.Pos[B1 * Nb + I], K)), FVector(C.Scale[I]));
		if (Mix > 0.f && From.IsValidIndex(Map[I]) && I > 0)
		{
			X.Blend(X, From[Map[I]], Mix);
			X.SetScale3D(FVector(C.Scale[I]));
		}
		Out[Map[I]] = X;
	}
	Arms->MarkRefreshTransformDirty();
	Arms->RefreshBoneTransforms();
	const FBSPort* Pt = Ports(Item, true);
	const FQuat Aq = Align.GetRotation();
	// the bolt goes back at once and forward a little slower; the recorded moves only say where it rests
	const float Rear = !Pt || Pt->Bolt <= 0.f ? 0.f : bOpen && Now.IsNone() ? 1.f : Slide > 0.f ? (Slide > 0.65f ? (1.f - Slide) / 0.35f : Slide / 0.65f) : 0.f;
	for (int32 I = 0; I < Np && Parts.IsValidIndex(I); ++I)
	{
		// a part that comes into sight or goes out of it has been put somewhere else: nothing to join there
		const int32 F0 = C.PVis[A0 * Np + I] == C.PVis[A * Np + I] ? A0 : A, F3 = C.PVis[B1 * Np + I] == C.PVis[B * Np + I] ? B1 : B;
		const float Kp = C.PVis[A * Np + I] == C.PVis[B * Np + I] ? K : 0.f;
		FQuat Pq(Curve(C.PRot[F0 * Np + I], C.PRot[A * Np + I], C.PRot[B * Np + I], C.PRot[F3 * Np + I], Kp));
		FVector Pp(Curve(C.PPos[F0 * Np + I], C.PPos[A * Np + I], C.PPos[B * Np + I], C.PPos[F3 * Np + I], Kp));
		Pp = Align.TransformPosition(Pp);
		Pq = Aq * Pq;
		if (Mix > 0.f && FromP.IsValidIndex(I)) { Pp = FMath::Lerp(Pp, FromP[I].GetLocation(), Mix); Pq = FQuat::Slerp(Pq, FromP[I].GetRotation(), Mix); }
		if (I == 2 && Rear > 0.f) { Pp -= Pq.RotateVector(Pt->Dir) * Pt->Bolt * Rear; }
		Parts[I]->SetRelativeLocationAndRotation(Pp, Pq);
		const bool bSee = bShown && C.PVis[A * Np + I] != 0;
		if (Parts[I]->IsVisible() != bSee)
		{
			Parts[I]->SetVisibility(bSee, true);
		}
	}
}
