#include "BSWorld.h"
#include "BSAssets.h"
#include "BSCharacter.h"
#include "BSFx.h"
#include "Engine/Engine.h"
#include "BSGame.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/DecalComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureCube.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

static const FBSMap::FEntry Entries[] = {
	{ TEXT("dunes"), TEXT("Dunes"), true, 3, true }, { TEXT("souk"), TEXT("Souk"), true, 3, true }, { TEXT("storm"), TEXT("Sandstorm"), true, 3, true },
	{ TEXT("harbor"), TEXT("Harbor"), true, 3, true }, { TEXT("harbor_night"), TEXT("Harbor, night"), true, 3, true }, { TEXT("alpine"), TEXT("Alpine"), true, 3, true }, { TEXT("alpine_snow"), TEXT("Alpine, snowfall"), true, 3, true },
	{ TEXT("villa"), TEXT("Villa"), true, 3, true }, { TEXT("foundry"), TEXT("Foundry"), true, 3, true }, { TEXT("tramline"), TEXT("Tramline"), true, 3, true }, { TEXT("tramline_rain"), TEXT("Tramline, rain"), true, 3, true },
	{ TEXT("hanok"), TEXT("Hanok"), true, 3, true }, { TEXT("castle"), TEXT("Citadel"), true, 3, true }, { TEXT("office"), TEXT("Office"), true, 3, true }, { TEXT("tube"), TEXT("Tube"), true, 3, true },
	{ TEXT("duel"), TEXT("Duel"), false, 1, true }, { TEXT("killhouse"), TEXT("Kill House"), false, 2, true } };

TArrayView<const FBSMap::FEntry> FBSMap::All()
{
	return MakeArrayView(Entries);
}

bool FBSMap::IsRanked(const FString& Id)
{
	return Id == TEXT("dunes") || Id == TEXT("foundry") || Id == TEXT("harbor_night") || Id == TEXT("hanok");
}

const FBSMap::FEntry* FBSMap::Find(const FString& Id)
{
	const FString Plain = Id.StartsWith(TEXT("killhouse")) ? FString(TEXT("killhouse")) : Id;
	for (const FEntry& E : Entries)
	{
		if (Plain == E.Id)
		{
			return &E;
		}
	}
	return nullptr;
}

static void ForBullets(UPrimitiveComponent* C, bool bOn);

static TSharedPtr<FJsonObject> ReadJson(const FString& File)
{
	FString Text;
	TSharedPtr<FJsonObject> J;
	if (FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / TEXT("Data") / File)))
	{
		FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J);
	}
	if (!J.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("Block Strike: can't read %s"), *File);
	}
	return J;
}

/** Day, night and weather versions share one set of walls. */
static FString ShellOf(const FString& Id)
{
	return Id == TEXT("harbor") ? TEXT("harbor_night") : Id == TEXT("alpine") ? TEXT("alpine_snow") : Id == TEXT("tramline") ? TEXT("tramline_rain") : *Id;
}

static TArray<float> Floats(const TSharedPtr<FJsonObject>& J, const TCHAR* Key)
{
	TArray<float> R;
	const TArray<TSharedPtr<FJsonValue>>* A;
	if (J.IsValid() && J->TryGetArrayField(Key, A))
	{
		R.Reserve(A->Num());
		for (const TSharedPtr<FJsonValue>& V : *A)
		{
			R.Add(float(V->AsNumber()));
		}
	}
	return R;
}

TSharedPtr<FBSMap> FBSMap::Get(const FString& Id)
{
	static TMap<FString, TSharedPtr<FBSMap>> Kept;
	if (const TSharedPtr<FBSMap>* K = Kept.Find(Id))
	{
		return *K;
	}
	TSharedPtr<FBSMap> M = MakeShared<FBSMap>();
	M->Id = Id;
	M->Json = ReadJson(TEXT("Maps/") + ShellOf(Id) + TEXT(".json"));
	if (!M->Json.IsValid())
	{
		return nullptr;
	}
	M->W = M->Json->GetIntegerField(TEXT("w"));
	M->H = M->Json->GetIntegerField(TEXT("h"));
	for (const TSharedPtr<FJsonValue>& V : M->Json->GetArrayField(TEXT("grid")))
	{
		M->Grid.Add(V->AsString());
	}
	M->Height = Floats(M->Json, TEXT("height"));
	const TArray<float> B = Floats(M->Json, TEXT("boxes")), L = Floats(M->Json, TEXT("lamps"));
	for (int32 I = 0; I + 5 < B.Num(); I += 6)
	{
		M->Boxes.Add(FBox(FVector(B[I], B[I + 2], B[I + 1]) * 100.f, FVector(B[I + 3], B[I + 5], B[I + 4]) * 100.f));
	}
	for (int32 I = 0; I + 2 < L.Num(); I += 3)
	{
		M->Lamps.Add(FVector(L[I], L[I + 2], L[I + 1]) * 100.f);
	}
	for (const TSharedPtr<FJsonValue>& V : M->Json->GetArrayField(TEXT("sites")))
	{
		const TSharedPtr<FJsonObject> O = V->AsObject();
		M->Sites.Add({ O->GetStringField(TEXT("name")), FVector2D(O->GetNumberField(TEXT("x")), O->GetNumberField(TEXT("z"))) * 100.f });
	}
	const TArray<float> Pn = Floats(M->Json, TEXT("pen"));
	for (int32 I = 0; I + 2 < Pn.Num(); I += 3)
	{
		M->Pen.Add(int32(Pn[I]), FPen{ Pn[I + 1] / 100.f, Pn[I + 2] > 0.5f });
	}
	const TArray<TSharedPtr<FJsonValue>>* Sn;
	if (M->Json->TryGetArrayField(TEXT("doors"), Sn))
	{
		for (const TSharedPtr<FJsonValue>& V : *Sn)
		{
			const TSharedPtr<FJsonObject> O = V->AsObject();
			M->Doors.Add({ FVector(O->GetNumberField(TEXT("x")) * 100.0, O->GetNumberField(TEXT("z")) * 100.0, 0.0), O->GetNumberField(TEXT("a")) > 0.5 });
		}
	}
	if (M->Json->TryGetArrayField(TEXT("surfs"), Sn))
	{
		for (const TSharedPtr<FJsonValue>& V : *Sn)
		{
			M->Surfs.Add(V->AsString());
		}
		M->Json->TryGetStringField(TEXT("surf"), M->Surf);
	}
	const TSharedPtr<FJsonObject>* Ai;
	if (M->Json->TryGetObjectField(TEXT("ai"), Ai))
	{
		auto Spot = [](const TSharedPtr<FJsonValue>& V) { const TArray<TSharedPtr<FJsonValue>>& A = V->AsArray(); return FVector(A[0]->AsNumber() * 100.0, A[1]->AsNumber() * 100.0, 90.0); };
		static const TCHAR* Sites[] = { TEXT("A"), TEXT("B"), TEXT("mid") };
		for (int32 S = 0; S < 3; ++S)
		{
			const TArray<TSharedPtr<FJsonValue>>* Rows;
			auto Holds = [&](const TCHAR* Key, TArray<FHold>& Out)
			{
				const TSharedPtr<FJsonObject>* O;
				if ((*Ai)->TryGetObjectField(Key, O) && (*O)->TryGetArrayField(Sites[S], Rows))
				{
					for (const TSharedPtr<FJsonValue>& V : *Rows)
					{
						Out.Add({ Spot(V->AsObject()->TryGetField(TEXT("p"))), Spot(V->AsObject()->TryGetField(TEXT("l"))) });
					}
				}
			};
			Holds(TEXT("cthold"), M->CTHold[S]);
			if (S > 1)
			{
				continue;
			}
			Holds(TEXT("thold"), M->THold[S]);
			const TSharedPtr<FJsonObject>* O;
			if ((*Ai)->TryGetObjectField(TEXT("plant"), O) && (*O)->HasField(Sites[S]))
			{
				M->Plant[S] = Spot((*O)->TryGetField(Sites[S]));
			}
			if ((*Ai)->TryGetObjectField(TEXT("routes"), O) && (*O)->TryGetArrayField(Sites[S], Rows))
			{
				for (const TSharedPtr<FJsonValue>& R : *Rows)
				{
					TArray<FVector>& Way = M->Routes[S].AddDefaulted_GetRef();
					for (const TSharedPtr<FJsonValue>& V : R->AsArray())
					{
						Way.Add(Spot(V));
					}
				}
			}
		}
	}
	// the squares a soldier can stand on
	M->Open.Init(true, M->W * M->H);
	for (const FBox& Bx : M->Boxes)
	{
		if (Bx.Max.Z < 25.f)
		{
			continue;
		}
		for (int32 K = 0; K < M->Open.Num(); ++K)
		{
			const FVector C = M->Mid(K);
			if (C.X + 36.f > Bx.Min.X && C.X - 36.f < Bx.Max.X && C.Y + 36.f > Bx.Min.Y && C.Y - 36.f < Bx.Max.Y)
			{
				M->Open[K] = false;
			}
		}
	}
	Kept.Add(Id, M);
	return M;
}

// ---------------------------------------------------------------- building

ABSWorld::ABSWorld()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

template <class T> T* ABSWorld::Add(const TCHAR* Name)
{
	T* C = NewObject<T>(this, T::StaticClass(), MakeUniqueObjectName(this, T::StaticClass(), Name));
	C->SetMobility(EComponentMobility::Movable);
	C->SetupAttachment(RootComponent);
	return C;
}

void ABSWorld::Build(const FString& Id)
{
	const double T0 = FPlatformTime::Seconds();
	Map = FBSMap::Get(Id);
	if (!Map.IsValid())
	{
		return;
	}
	Blocks();
	Light();
	Shell();
	Props();
	if (UStaticMesh* Leaf = Map->Doors.Num() ? UBSAssets::Get(this)->Mesh(TEXT("P_khdoor")) : nullptr)
	{
		for (int32 I = 0; I < Map->Doors.Num(); ++I)
		{
			FLeaf& D = Leaves.AddDefaulted_GetRef();
			for (UStaticMeshComponent** C : { &D.L, &D.R })
			{
				*C = Add<UStaticMeshComponent>(TEXT("Door"));
				(*C)->SetStaticMesh(Leaf);
				ForBullets(*C, true);
				(*C)->RegisterComponent();
				Doors.Add(*C);
			}
			D.T = -1.f;
		}
		TickDoors(0.f);
	}
	// what the place sounds like when nothing happens
	static const struct { const TCHAR* Map; const TCHAR* Sound; float K; } Airs[] = { { TEXT("tramline_rain"), TEXT("rain"), 0.62f }, { TEXT("alpine_snow"), TEXT("wind"), 0.75f }, { TEXT("harbor_night"), TEXT("sea"), 0.42f }, { TEXT("dunes"), TEXT("wind"), 0.5f }, { TEXT("duel"), TEXT("wind"), 0.45f }, { TEXT("souk"), TEXT("wind"), 0.42f }, { TEXT("storm"), TEXT("wind"), 0.8f }, { TEXT("killhouse"), TEXT("room"), 0.35f }, { TEXT("office"), TEXT("room"), 0.5f }, { TEXT("tube"), TEXT("machine"), 0.45f }, { TEXT("harbor"), TEXT("sea"), 0.5f }, { TEXT("alpine"), TEXT("cold"), 0.62f }, { TEXT("villa"), TEXT("trees"), 0.5f }, { TEXT("foundry"), TEXT("machine"), 0.4f }, { TEXT("tramline"), TEXT("cold"), 0.42f }, { TEXT("hanok"), TEXT("trees"), 0.4f }, { TEXT("castle"), TEXT("wind"), 0.5f } };
	for (const auto& A : Airs)
	{
		if (Id == A.Map || (Id.StartsWith(TEXT("killhouse")) && FString(A.Map) == TEXT("killhouse")))
		{
			if (USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/BS/Sounds/amb_%s_0.amb_%s_0"), A.Sound, A.Sound)))
			{
				AirK = A.K;
				Air = UGameplayStatics::CreateSound2D(this, S, 0.01f);
				if (Air)
				{
					Air->bAutoDestroy = false;
					Air->Play(FMath::FRand() * 10.f);
				}
			}
			break;
		}
	}
	const TArray<TSharedPtr<FJsonValue>>* Air_;
	if (Map->Json->TryGetArrayField(TEXT("air"), Air_))
	{
		for (const TSharedPtr<FJsonValue>& V : *Air_)
		{
			const TArray<TSharedPtr<FJsonValue>>& A = V->AsArray();
			if (A.Num() > 5)
			{
				Vents.Add({ FName(*A[0]->AsString()), FVector(A[1]->AsNumber(), A[2]->AsNumber(), A[3]->AsNumber()), float(A[4]->AsNumber()), float(A[5]->AsNumber()), FMath::FRand() * float(A[4]->AsNumber()) });
			}
		}
	}
	double D_ = 0.0;
	Wisp = Map->Json->TryGetNumberField(TEXT("wisp"), D_) ? float(D_) : 0.f;
	Motes = Map->Json->TryGetNumberField(TEXT("motes"), D_) ? float(D_) : 0.f;
	bLeaves = Id == TEXT("villa");
	const float Share = Map->Json->TryGetNumberField(TEXT("flicker"), D_) ? float(D_) : 0.f;
	FRandomStream Rs(LampLights.Num() + 5);
	for (int32 I = 0; I < LampLights.Num(); ++I)
	{
		if (Rs.FRand() < Share)
		{
			Bad.Emplace(I, 0.f);
		}
	}
	UE_LOG(LogTemp, Display, TEXT("Block Strike: map %s built in %.1f s, %d boxes, %d lamps"), *Id, FPlatformTime::Seconds() - T0, Map->Boxes.Num(), LampLights.Num());
}

/** Plain boxes stop feet; the drawn surfaces stop bullets and sight. */
void ABSWorld::Blocks()
{
	TArray<FBox> All = Map->Boxes;
	const FVector Size(Map->W * 200.f, Map->H * 200.f, 0.f);
	All.Add(FBox(FVector(-2000.f, -2000.f, -200.f), Size + FVector(2000.f, 2000.f, 0.f)));
	// nobody walks or jumps off the edge
	All.Add(FBox(FVector(-200.f, -200.f, 0.f), FVector(0.f, Size.Y, 3000.f)));
	All.Add(FBox(FVector(Size.X, -200.f, 0.f), FVector(Size.X + 200.f, Size.Y, 3000.f)));
	All.Add(FBox(FVector(-200.f, -200.f, 0.f), FVector(Size.X, 0.f, 3000.f)));
	All.Add(FBox(FVector(-200.f, Size.Y, 0.f), FVector(Size.X, Size.Y + 200.f, 3000.f)));
	for (const FBox& B : All)
	{
		UBoxComponent* C = Add<UBoxComponent>(TEXT("Block"));
		C->SetBoxExtent(B.GetExtent(), false);
		C->SetRelativeLocation(B.GetCenter());
		C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		C->SetCollisionObjectType(ECC_WorldStatic);
		C->SetCollisionResponseToAllChannels(ECR_Block);
		C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->RegisterComponent();
	}
}

static void ForBullets(UPrimitiveComponent* C, bool bOn)
{
	C->SetCollisionEnabled(bOn ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	C->SetCollisionResponseToAllChannels(ECR_Ignore);
	C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	C->SetGenerateOverlapEvents(false);
	C->SetCanEverAffectNavigation(false);
}

void ABSWorld::Shell()
{
	UBSAssets* As = UBSAssets::Get(this);
	int32 Missing = 0;
	for (const TSharedPtr<FJsonValue>& V : Map->Json->GetArrayField(TEXT("shell")))
	{
		const TArray<TSharedPtr<FJsonValue>>& E = V->AsArray();
		UStaticMesh* M = As->Mesh(E[0]->AsString());
		if (!M)
		{
			++Missing;
			continue;
		}
		const bool bFlat = E[1]->AsNumber() > 0.5;
		UStaticMeshComponent* C = Add<UStaticMeshComponent>(TEXT("Wall"));
		C->SetStaticMesh(M);
		C->SetCastShadow(!bFlat);
		ForBullets(C, !bFlat);
		C->RegisterComponent();
	}
	if (Missing)
	{
		UE_LOG(LogTemp, Error, TEXT("Block Strike: %d pieces of %s are missing"), Missing, *Map->Id);
	}
}

void ABSWorld::Props()
{
	UBSAssets* As = UBSAssets::Get(this);
	const TSharedPtr<FJsonObject> P = Map->Json->GetObjectField(TEXT("props"));
	for (const auto& Pair : P->Values)
	{
		const TSharedPtr<FJsonObject> O = Pair.Value->AsObject();
		UStaticMesh* M = As->Mesh(FString(Pair.Key));
		if (!M)
		{
			UE_LOG(LogTemp, Error, TEXT("Block Strike: no prop %s"), *FString(Pair.Key));
			continue;
		}
		const bool bSmall = O->GetBoolField(TEXT("small")), bSoft = O->GetBoolField(TEXT("soft"));
		UInstancedStaticMeshComponent* C = Add<UInstancedStaticMeshComponent>(TEXT("Prop"));
		C->SetStaticMesh(M);
		C->NumCustomDataFloats = 3;
		ForBullets(C, !bSoft);
		if (bSmall)
		{
			C->SetCullDistances(4500, 6000);
		}
		double Far = 0.0;
		if (O->TryGetNumberField(TEXT("far"), Far) && Far > 0.0)
		{
			C->SetCullDistances(int32(Far * 0.8), int32(Far));
		}
		// cloth and plants move in the wind; their shadows don't have to be drawn again for it
		C->ShadowCacheInvalidationBehavior = EShadowCacheInvalidationBehavior::Static;
		C->WorldPositionOffsetDisableDistance = 5000;
		C->RegisterComponent();
		const TArray<float> I = Floats(O, TEXT("i"));
		for (int32 K = 0; K + 12 < I.Num(); K += 13)
		{
			// the quaternion was made from a matrix whose columns are Unreal's axes
			const FTransform T(FQuat(I[K + 3], I[K + 4], I[K + 5], I[K + 6]).GetNormalized(), FVector(I[K], I[K + 1], I[K + 2]), FVector(I[K + 7], I[K + 8], I[K + 9]));
			const int32 N = C->AddInstance(T);
			C->SetCustomData(N, { I[K + 10], I[K + 11], I[K + 12] });
			static const struct { const TCHAR* Name; uint8 Kind; int32 Hits; } Weak[] = { { TEXT("P_cardboard_box_01"), 0, 3 }, { TEXT("P_plastic_crate_02"), 0, 4 }, { TEXT("P_potted_plant_04"), 1, 1 }, { TEXT("P_potted_plant_02"), 1, 1 }, { TEXT("P_onggi"), 1, 1 }, { TEXT("P_wall_clock"), 2, 1 }, { TEXT("P_security_camera_01"), 2, 1 }, { TEXT("P_target"), 3, 7 } };
			for (const auto& Wk : Weak)
			{
				if (FString(Pair.Key).StartsWith(Wk.Name))
				{
					const FBoxSphereBounds Bn = M->GetBounds().TransformBy(T);
					Frail.Add({ C, N, T, Bn.Origin, float(Bn.BoxExtent.GetMax()), Wk.Kind, Wk.Hits, Wk.Hits });
				}
			}
		}
	}
}

static FLinearColor Colour(const TSharedPtr<FJsonObject>& J, const TCHAR* Key, const FLinearColor& Or)
{
	const TArray<float> F = Floats(J, Key);
	return F.Num() > 2 ? FLinearColor(F[0], F[1], F[2]) : Or;
}

void ABSWorld::Light()
{
	UBSAssets* As = UBSAssets::Get(this);
	const TSharedPtr<FJsonObject> All = ReadJson(TEXT("looks.json"));
	const TSharedPtr<FJsonObject>* Found = nullptr;
	TSharedPtr<FJsonObject> L = MakeShared<FJsonObject>();
	if (All.IsValid() && All->TryGetObjectField(Map->Id.StartsWith(TEXT("killhouse")) ? FString(TEXT("killhouse")) : Map->Id, Found))
	{
		L = *Found;
	}
	auto Num = [&L](const TCHAR* K, double Or) { double V; return float(L->TryGetNumberField(K, V) ? V : Or); };
	FString SkyName;
	L->TryGetStringField(TEXT("sky"), SkyName);

	if (!SkyName.IsEmpty())
	{
		Dome = Add<UStaticMeshComponent>(TEXT("Sky"));
		Dome->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/EngineSky/SM_SkySphere.SM_SkySphere")));
		Dome->SetRelativeScale3D(FVector(400.f));
		Dome->SetRelativeLocation(FVector(Map->W * 100.f, Map->H * 100.f, 0.f));
		Dome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Dome->SetCastShadow(false);
		if (UMaterialInterface* Base = As->Material(TEXT("M_Sky")))
		{
			UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Base, this);
			if (UTexture* T = LoadObject<UTexture>(nullptr, *FString::Printf(TEXT("/Game/BS/Tex/sky_%s.sky_%s"), *SkyName, *SkyName)))
			{
				D->SetTextureParameterValue(TEXT("Sky"), T);
			}
			D->SetScalarParameterValue(TEXT("Yaw"), FMath::DegreesToRadians(Num(TEXT("skyYaw"), 0.0)));
			D->SetScalarParameterValue(TEXT("Gain"), Num(TEXT("skyK"), 1.0));
			D->SetVectorParameterValue(TEXT("Tint"), Colour(L, TEXT("skyTint"), FLinearColor::White));
			FString Far;
			if (L->TryGetStringField(TEXT("pano"), Far))
			{
				if (UTexture* T = LoadObject<UTexture>(nullptr, *FString::Printf(TEXT("/Game/BS/Tex/%s.%s"), *Far, *Far)))
				{
					D->SetTextureParameterValue(TEXT("Pano"), T);
					D->SetScalarParameterValue(TEXT("PanoTop"), FMath::DegreesToRadians(Num(TEXT("panoTop"), 20.0)));
					D->SetScalarParameterValue(TEXT("PanoK"), Num(TEXT("panoK"), 1.0));
				}
			}
			Dome->SetMaterial(0, D);
		}
		Dome->RegisterComponent();

		USkyLightComponent* S = Add<USkyLightComponent>(TEXT("SkyLight"));
		S->bRealTimeCapture = true;
		S->SourceType = SLS_CapturedScene;
		S->bLowerHemisphereIsBlack = false;
		S->SetRelativeLocation(FVector(Map->W * 100.f, Map->H * 100.f, 1500.f));
		S->SetIntensity(Num(TEXT("skyLight"), 1.0));
		S->SetVolumetricScatteringIntensity(Num(TEXT("skyFog"), 0.6));
		S->RegisterComponent();
	}
	const float SunK = Num(TEXT("sun"), 0.0);
	if (SunK > 0.f)
	{
		UDirectionalLightComponent* D = Add<UDirectionalLightComponent>(TEXT("Sun"));
		D->SetRelativeRotation(FRotator(-Num(TEXT("sunEl"), 45.0), Num(TEXT("sunYaw"), 0.0) + 180.f, 0.f));
		D->SetIntensity(SunK);
		D->SetLightColor(Colour(L, TEXT("sunCol"), FLinearColor(1.f, 0.9f, 0.78f)));
		D->SetLightSourceAngle(Num(TEXT("sunSize"), 0.6));
		D->SetVolumetricScatteringIntensity(Num(TEXT("sunFog"), 1.0));
		D->ContactShadowLength = 0.035f;
		D->ContactShadowCastingIntensity = 0.8f;
		D->RegisterComponent();
	}
	UExponentialHeightFogComponent* F = Add<UExponentialHeightFogComponent>(TEXT("Fog"));
	F->SetFogDensity(Num(TEXT("fog"), 0.01));
	F->SetFogHeightFalloff(Num(TEXT("fogFall"), 0.1));
	F->SetFogInscatteringColor(Colour(L, TEXT("fogCol"), FLinearColor(0.2f, 0.25f, 0.3f)));
	F->SetVolumetricFog(true);
	F->SetVolumetricFogScatteringDistribution(0.4f);
	F->SetVolumetricFogExtinctionScale(Num(TEXT("air"), 1.0));
	F->SetVolumetricFogDistance(7000.f);
	F->RegisterComponent();

	UPostProcessComponent* P = Add<UPostProcessComponent>(TEXT("Look"));
	P->bUnbound = true;
	FPostProcessSettings& Q = P->Settings;
#define BS_SET(Name, Value) Q.bOverride_##Name = true; Q.Name = Value
	BS_SET(AutoExposureMinBrightness, Num(TEXT("evMin"), -1.0));
	ABSFx::Gain = FMath::Clamp(FMath::Pow(2.f, float(Num(TEXT("evMin"), 1.0)) - 1.f), 0.2f, 1.2f);
	BS_SET(AutoExposureMaxBrightness, Num(TEXT("evMax"), 3.0));
	BS_SET(AutoExposureBias, Num(TEXT("bias"), 0.0));
	BS_SET(AutoExposureSpeedUp, 4.f);
	BS_SET(AutoExposureSpeedDown, 2.5f);
	BS_SET(LocalExposureShadowContrastScale, Num(TEXT("lift"), 0.8));
	BS_SET(LocalExposureHighlightContrastScale, 0.85f);
	BS_SET(BloomIntensity, Num(TEXT("bloom"), 0.35));
	BS_SET(VignetteIntensity, 0.3f);
	BS_SET(MotionBlurAmount, 0.f);
	BS_SET(FilmGrainIntensity, 0.1f);
	BS_SET(AmbientOcclusionIntensity, 0.6f);
	BS_SET(WhiteTemp, Num(TEXT("temp"), 6500.0));
	BS_SET(ColorSaturation, FVector4(1.f, 1.f, 1.f, Num(TEXT("sat"), 0.95)));
	BS_SET(ColorContrast, FVector4(1.f, 1.f, 1.f, Num(TEXT("con"), 1.04)));
	// the mood: shadows lean one way, light the other
	const FLinearColor Sh = Colour(L, TEXT("shTone"), FLinearColor::White), Hi = Colour(L, TEXT("hiTone"), FLinearColor::White);
	BS_SET(ColorGainShadows, FVector4(Sh.R, Sh.G, Sh.B, 1.f));
	BS_SET(ColorGainHighlights, FVector4(Hi.R, Hi.G, Hi.B, 1.f));
	BS_SET(ColorCorrectionShadowsMax, 0.16f);
	BS_SET(ColorCorrectionHighlightsMin, 0.42f);
	BS_SET(FilmToe, Num(TEXT("toe"), 0.55));
	BS_SET(Sharpen, 0.35f);
	BS_SET(LensFlareIntensity, 0.f);
#undef BS_SET
	P->RegisterComponent();

	const float LampK = Num(TEXT("lamp"), 0.0);
	if (LampK > 0.f)
	{
		const FLinearColor Warm = Colour(L, TEXT("lampCol"), FLinearColor(1.f, 0.72f, 0.42f));
		const float Reach = Num(TEXT("lampReach"), 1300.0), Every = Num(TEXT("lampEvery"), 1.0);
		int32 N = 0;
		for (const FVector& At : Map->Lamps)
		{
			if (N++ % FMath::Max(1, int32(Every)) != 0)
			{
				continue;
			}
			const bool bRoof = At.Z > 500.f;
			UPointLightComponent* C = Add<UPointLightComponent>(TEXT("Lamp"));
			C->SetRelativeLocation(At - FVector(0.f, 0.f, Num(TEXT("lampDrop"), 45.0)));
			C->SetIntensityUnits(ELightUnits::Lumens);
			C->SetIntensity(LampK * (bRoof ? 1.15f : 1.f));
			C->SetAttenuationRadius(bRoof ? Reach * 1.3f : Reach);
			C->SetSourceRadius(Num(TEXT("lampSize"), 14.0));
			C->SetLightColor(Warm);
			C->SetCastShadows(true);
			C->SetVolumetricScatteringIntensity(1.2f);
			C->RegisterComponent();
			LampLights.Add(C);
			LampFull.Add(C->Intensity);
		}
	}
	if (UMaterialParameterCollection* Mc = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/BS/Materials/MPC_World.MPC_World")))
	{
		if (UMaterialParameterCollectionInstance* I = GetWorld()->GetParameterCollectionInstance(Mc))
		{
			I->SetScalarParameterValue(TEXT("Wet"), Num(TEXT("wet"), 0.0));
			I->SetScalarParameterValue(TEXT("GlowK"), Num(TEXT("glow"), 1.0));
		}
	}
	FString Kind;
	if (L->TryGetStringField(TEXT("fall"), Kind))
	{
		Weather(Kind);
	}
}

/** Rain and snow: a cloud of small cards around the camera. The graphics card moves them; this only keeps the cloud with the player. */
void ABSWorld::Weather(const FString& Kind)
{
	UBSAssets* As = UBSAssets::Get(this);
	UMaterialInterface* M = As->Material(Kind == TEXT("rain") ? TEXT("M_Rain") : TEXT("M_Snow"));
	UStaticMesh* Card = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (!M || !Card)
	{
		return;
	}
	Fall = Add<UInstancedStaticMeshComponent>(TEXT("Fall"));
	Fall->SetStaticMesh(Card);
	Fall->SetMaterial(0, M);
	Fall->SetCastShadow(false);
	Fall->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Fall->NumCustomDataFloats = 4;
	Fall->SetBoundsScale(1000.f);
	Fall->RegisterComponent();
	const bool bRain = Kind == TEXT("rain");
	FRandomStream R(7);
	TArray<FTransform> Ts;
	const int32 N = bRain ? 5000 : 6000;
	for (int32 I = 0; I < N; ++I)
	{
		Ts.Add(FTransform::Identity);
	}
	Fall->AddInstances(Ts, false, false, false);
	for (int32 I = 0; I < N; ++I)
	{
		Fall->SetCustomData(I, { R.FRand(), R.FRand(), R.FRand(), R.FRand() });
	}
}

void ABSWorld::Break(FFrail& F)
{
	F.Left = 0;
	F.C->UpdateInstanceTransform(F.I, FTransform(FQuat::Identity, F.T.GetLocation() - FVector(0.f, 0.f, 3000.f), FVector(0.001f)), false, true, true);
	ABSFx* Fx = ABSFx::Get(this);
	UBSAssets* As = UBSAssets::Get(this);
	if (Fx)
	{
		Fx->Shatter(F.Mid, F.Kind, F.Size / 50.f);
	}
	if (As)
	{
		static const TCHAR* Snd[] = { TEXT("brk_box"), TEXT("brk_pot"), TEXT("brk_lamp"), TEXT("brk_wood") };
		As->Play(this, Snd[F.Kind], F.Mid, 1.f, false, 2600.f);
	}
}

void ABSWorld::ShotAt(const FVector& At, const FVector& Normal)
{
	for (FFrail& F : Frail)
	{
		if (F.Left > 0 && FVector::Dist(At, F.Mid) < F.Size * 1.25f + 6.f && --F.Left == 0)
		{
			Break(F);
		}
	}
	UBSAssets* As = UBSAssets::Get(this);
	ABSFx* Fx = ABSFx::Get(this);
	for (int32 I = 0; I < LampLights.Num(); ++I)
	{
		if (LampLights[I]->Intensity > 0.f && FVector::Dist(LampLights[I]->GetComponentLocation(), At) < 75.f)
		{
			LampLights[I]->SetIntensity(0.f);
			if (Fx && As)
			{
				Fx->Shatter(At, 2, 0.5f);
				As->Play(this, TEXT("brk_lamp"), At, 1.f, false, 2600.f);
			}
			return;
		}
	}
	// was it a window?
	FHitResult H;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BSGlass), true);
	Q.bReturnFaceIndex = true;
	if (!Fx || !As || !GetWorld()->LineTraceSingleByChannel(H, At + Normal * 12.f, At - Normal * 12.f, ECC_Visibility, Q) || !H.GetComponent())
	{
		return;
	}
	int32 Section = 0;
	const UMaterialInterface* M = H.GetComponent()->GetMaterialFromCollisionFaceIndex(H.FaceIndex, Section);
	const FString Name = M ? M->GetName() : FString();
	if (Name.StartsWith(TEXT("MI_M_glass_")))
	{
		if (UMaterialInterface* Crack = As->Material(TEXT("M_Crack")))
		{
			FRotator R = (-Normal).Rotation();
			R.Roll = FMath::FRand() * 360.f;
			const float S = FMath::FRandRange(34.f, 52.f);
			if (UDecalComponent* D = UGameplayStatics::SpawnDecalAtLocation(this, Crack, FVector(10.f, S, S), H.ImpactPoint, R, 0.f))
			{
				D->SetFadeScreenSize(0.002f);
				Cracks.Add(D);
				if (Cracks.Num() > 40)
				{
					if (Cracks[0].IsValid())
					{
						Cracks[0]->DestroyComponent();
					}
					Cracks.RemoveAt(0);
				}
			}
		}
		Fx->Shatter(H.ImpactPoint + Normal * 5.f, 4, 0.7f);
		As->Play(this, TEXT("brk_glass"), H.ImpactPoint, 0.9f, false, 3500.f);
	}
}

void ABSWorld::BlastAt(const FVector& At, float Radius)
{
	for (FFrail& F : Frail)
	{
		if (F.Left > 0 && FVector::Dist(At, F.Mid) < Radius)
		{
			Break(F);
		}
	}
	for (UPointLightComponent* L : LampLights)
	{
		if (FVector::Dist(L->GetComponentLocation(), At) < Radius * 0.7f)
		{
			L->SetIntensity(0.f);
		}
	}
}

/** Every round starts with everything whole. */
void ABSWorld::Mend()
{
	for (FFrail& F : Frail)
	{
		if (F.Left < F.Hits)
		{
			if (F.Left <= 0)
			{
				F.C->UpdateInstanceTransform(F.I, F.T, false, true, true);
			}
			F.Left = F.Hits;
		}
	}
	for (int32 I = 0; I < LampLights.Num(); ++I)
	{
		LampLights[I]->SetIntensity(LampFull[I]);
	}
	for (const TWeakObjectPtr<UDecalComponent>& D : Cracks)
	{
		if (D.IsValid())
		{
			D->DestroyComponent();
		}
	}
	Cracks.Reset();
}

void ABSWorld::OpenDoor(int32 I, float Side, bool bHard)
{
	FLeaf& D = Leaves[I];
	if (D.bOpen)
	{
		return;
	}
	D.bOpen = true;
	D.Side = Side;
	D.T = 0.f;
	if (UBSAssets* As = UBSAssets::Get(this))
	{
		As->Play(this, TEXT("brk_door"), Map->Doors[I].At + FVector(0.f, 0.f, 110.f), bHard ? 1.f : 0.5f, false, 3000.f);
	}
}

void ABSWorld::DoorHit(const FVector& At, float Radius)
{
	for (int32 I = 0; I < Leaves.Num(); ++I)
	{
		const FBSMap::FDoor& D = Map->Doors[I];
		if (FVector::Dist2D(At, D.At) < Radius)
		{
			OpenDoor(I, (D.bAcross ? At.Y - D.At.Y : At.X - D.At.X) > 0.f ? -1.f : 1.f, true);
		}
	}
}

/** Shut doors stop looks and bullets, never feet: every machine opens them for whoever walks up. */
void ABSWorld::TickDoors(float Dt)
{
	for (int32 I = 0; I < Leaves.Num(); ++I)
	{
		FLeaf& D = Leaves[I];
		const FBSMap::FDoor& M = Map->Doors[I];
		if (!D.bOpen)
		{
			for (TActorIterator<ABSCharacter> It(GetWorld()); It && Dt > 0.f; ++It)
			{
				const FVector To = It->GetActorLocation() - M.At;
				const float Thru = M.bAcross ? To.Y : To.X, Along = M.bAcross ? To.X : To.Y;
				if (!It->bDead && FMath::Abs(Thru) < 120.f && FMath::Abs(Along) < 100.f)
				{
					OpenDoor(I, Thru > 0.f ? -1.f : 1.f, It->GetVelocity().Size2D() > 340.f);
					break;
				}
			}
		}
		if (D.T > 1.4f || (D.T < 0.f && Dt > 0.f && !D.bOpen))
		{
			continue;
		}
		D.T += Dt;
		const float T = FMath::Max(D.T, 0.f), E = 1.f - FMath::Exp(-7.5f * T) * FMath::Cos(9.f * T), A = D.bOpen ? FMath::RadiansToDegrees(1.72f) * FMath::Min(1.06f, E) * D.Side : 0.f;
		const FTransform Frame(FRotator(0.f, M.bAcross ? 0.f : -90.f, 0.f), M.At);
		D.L->SetWorldTransform(FTransform(FRotator(0.f, A, 0.f), FVector(-94.5f, 0.f, 0.f)) * Frame);
		D.R->SetWorldTransform(FTransform(FRotator(0.f, 180.f - A, 0.f), FVector(94.5f, 0.f, 0.f)) * Frame);
	}
}

void ABSWorld::TickAir(float Dt)
{
	const APlayerController* Pc = GetWorld()->GetFirstPlayerController();
	ABSFx* Fx = Pc ? ABSFx::Get(this) : nullptr;
	if (!Fx)
	{
		return;
	}
	FVector Eye;
	FRotator Look;
	Pc->GetPlayerViewPoint(Eye, Look);
	const float Now = GetWorld()->GetTimeSeconds();
	auto R = [](float A, float B) { return FMath::FRandRange(A, B); };
	const FVector Wind(0.9f, 0.35f, 0.f);
	for (FVentAt& V : Vents)
	{
		if ((V.Next -= Dt) > 0.f)
		{
			continue;
		}
		V.Next = V.Every * R(0.7f, 1.3f);
		const float D = float(FVector::Dist(V.At, Eye));
		if (D > (V.Kind == TEXT("smoke") ? 9000.f : 3500.f))
		{
			continue;
		}
		ABSFx::FOpt O;
		O.bThin = true; O.Spin = R(-0.4f, 0.4f); O.Drag = 0.9f;
		if (V.Kind == TEXT("smoke"))
		{
			O.Col = FLinearColor(0.5f, 0.5f, 0.52f); O.Alpha = 0.32f; O.Drag = 0.5f;
			Fx->Puff(TEXT("dust"), V.At, FVector(Wind) * 0.7f + FVector(R(-0.1f, 0.1f), R(-0.1f, 0.1f), R(0.9f, 1.3f)), R(4.5f, 6.f), 0.35f * V.Size, 2.6f * V.Size, O);
		}
		else if (V.Kind == TEXT("steam"))
		{
			O.Col = FLinearColor(0.85f, 0.87f, 0.9f); O.Alpha = 0.2f;
			Fx->Puff(TEXT("dust"), V.At + FVector(R(-12.f, 12.f), R(-12.f, 12.f), 0.f), FVector(Wind) * 0.25f + FVector(0.f, 0.f, R(0.7f, 1.1f)), R(1.8f, 2.8f), 0.18f * V.Size, 1.25f * V.Size, O);
		}
		else if (V.Kind == TEXT("jet"))
		{
			// a leaking joint lets go for half a second
			O.Col = FLinearColor(0.9f, 0.91f, 0.93f); O.Alpha = 0.3f; O.Drag = 2.2f;
			const FVector Out = FVector(R(-0.5f, 0.5f), R(-0.5f, 0.5f), -0.9f);
			for (int32 I = 0; I < 9; ++I)
			{
				O.Late = I * 0.06f;
				Fx->Puff(TEXT("dust"), V.At, Out * R(1.8f, 2.8f) * V.Size, R(0.6f, 1.1f), 0.08f, 0.75f * V.Size, O);
			}
		}
		else if (V.Kind == TEXT("spark"))
		{
			O = ABSFx::FOpt();
			O.bAdd = true; O.Gravity = 9.8f; O.Drag = 0.6f; O.Heat = 5.f; O.Stretch = 0.02f; O.Col = FLinearColor(1.f, 0.75f, 0.4f);
			for (int32 I = 0; I < 14; ++I)
			{
				O.Late = R(0.f, 0.12f);
				Fx->Puff(TEXT("streak"), V.At, FVector(R(-1.6f, 1.6f), R(-1.6f, 1.6f), R(-0.4f, 1.8f)), R(0.3f, 0.8f), 0.012f, 0.008f, O);
			}
			Fx->Light(V.At, 900.f, 500.f, 0.12f);
			if (UBSAssets* As = D < 1800.f ? UBSAssets::Get(this) : nullptr)
			{
				As->Play(this, TEXT("imp_metal"), V.At, 0.12f, false, 1600.f);
			}
		}
		else if (V.Kind == TEXT("drip"))
		{
			O = ABSFx::FOpt();
			O.Gravity = 9.8f; O.Drag = 0.05f; O.Col = FLinearColor(0.55f, 0.6f, 0.65f); O.Alpha = 0.6f; O.Stretch = 0.03f;
			Fx->Puff(TEXT("streak"), V.At + FVector(R(-120.f, 120.f), R(-40.f, 40.f), 0.f), FVector(0.f, 0.f, -0.3f), 0.95f, 0.012f, 0.012f, O);
		}
	}
	if (Wisp > 0.f && (WispT -= Dt) <= 0.f)
	{
		WispT = (bLeaves ? 0.5f : 0.3f) / Wisp * R(0.6f, 1.4f);
		const FVector P = Eye + FRotator(0.f, Look.Yaw + R(-75.f, 75.f), 0.f).Vector() * R(500.f, 1900.f);
		FHitResult H;
		if (GetWorld()->LineTraceSingleByObjectType(H, P + FVector(0.f, 0.f, 120.f), P - FVector(0.f, 0.f, 500.f), FCollisionObjectQueryParams(ECC_WorldStatic)) && H.ImpactNormal.Z > 0.8f)
		{
			ABSFx::FOpt O;
			if (bLeaves)
			{
				O.Col = FMath::FRand() < 0.4f ? FLinearColor(0.5f, 0.08f, 0.22f) : FLinearColor(0.22f, 0.2f, 0.06f); O.Gravity = 0.5f; O.Drag = 0.3f; O.Spin = R(-5.f, 5.f); O.Floor = float(H.ImpactPoint.Z) / 100.f + 0.02f;
				Fx->Puff(TEXT("splint"), H.ImpactPoint + FVector(0.f, 0.f, R(150.f, 420.f)), Wind * R(0.6f, 1.6f) + FVector(R(-0.4f, 0.4f), R(-0.4f, 0.4f), 0.1f), 5.f, 0.035f, 0.035f, O);
			}
			else
			{
				O.Col = FLinearColor(0.72f, 0.58f, 0.4f); O.Alpha = FMath::Min(0.16f, 0.07f + 0.03f * Wisp); O.bThin = true; O.Drag = 0.25f; O.Spin = R(-0.5f, 0.5f);
				Fx->Puff(TEXT("dust"), H.ImpactPoint + FVector(0.f, 0.f, 18.f), Wind * R(1.6f, 3.4f) + FVector(0.f, 0.f, R(0.f, 0.15f)), R(1.6f, 2.8f), 0.5f, R(1.6f, 2.6f), O);
			}
		}
	}
	if (Motes > 0.f && (MoteT -= Dt) <= 0.f)
	{
		MoteT = 0.16f / Motes;
		ABSFx::FOpt O;
		O.Col = FLinearColor(0.9f, 0.85f, 0.75f); O.Alpha = 0.4f; O.Drag = 0.02f; O.bThin = true;
		const float S = R(0.004f, 0.009f);
		Fx->Puff(TEXT("glow"), Eye + FRotator(R(-25.f, 25.f), Look.Yaw + R(-55.f, 55.f), 0.f).Vector() * R(120.f, 600.f), FVector(R(-0.08f, 0.08f), R(-0.08f, 0.08f), R(-0.05f, 0.04f)), R(3.f, 6.f), S, S, O);
	}
	for (TPair<int32, float>& B : Bad)
	{
		UPointLightComponent* L = LampLights.IsValidIndex(B.Key) ? LampLights[B.Key].Get() : nullptr;
		if (!L || L->Intensity <= 0.f)
		{
			continue; // shot out
		}
		if (Now > B.Value + 0.9f)
		{
			B.Value = Now + R(2.f, 11.f);
			L->SetIntensity(LampFull[B.Key]);
		}
		else if (Now > B.Value)
		{
			L->SetIntensity(LampFull[B.Key] * (FMath::Sin(Now * 61.f + B.Key) + FMath::Sin(Now * 23.f) > 0.1f ? 1.f : 0.12f));
		}
	}
}

void ABSWorld::Tick(float Dt)
{
	Super::Tick(Dt);
	TickAir(Dt);
	TickDoors(Dt);
	if (const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>())
	{
		if (Gs->Round != Round)
		{
			Round = Gs->Round;
			Mend();
			if (GEngine)
			{
				GEngine->ForceGarbageCollection(false); // while everybody stands still
			}
		}
	}
	if (UBSAssets* As = Air ? UBSAssets::Get(this) : nullptr)
	{
		AirNow = FMath::FInterpTo(AirNow, AirK * As->Ambience, Dt, 1.2f);
		Air->SetVolumeMultiplier(FMath::Max(AirNow, 0.001f));
		if (Map.IsValid() && Map->Id == TEXT("tramline_rain") && (ThunderT -= Dt) <= 0.f)
		{
			ThunderT = FMath::FRandRange(28.f, 70.f);
			As->Play(this, TEXT("amb_thunder"), FVector::ZeroVector, FMath::FRandRange(0.12f, 0.3f) * As->Ambience, true);
		}
	}
	if (Fall)
	{
		if (const APlayerController* Pc = GetWorld()->GetFirstPlayerController())
		{
			FVector At;
			FRotator Look;
			Pc->GetPlayerViewPoint(At, Look);
			Fall->SetWorldLocation(At);
		}
	}
}
