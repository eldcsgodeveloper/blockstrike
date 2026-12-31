#include "BSWorld.h"
#include "BSMovement.h"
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
	{ TEXT("dunes"), TEXT("Dunes"), true, 3, true }, { TEXT("dunes_scars"), TEXT("Dunes Scars"), true, 3, true }, { TEXT("souk"), TEXT("Souk"), true, 3, true }, { TEXT("storm"), TEXT("Sandstorm"), true, 3, true },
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
	return Id == TEXT("dunes_scars") ? TEXT("dunes") : Id == TEXT("harbor") ? TEXT("harbor_night") : Id == TEXT("alpine") ? TEXT("alpine_snow") : Id == TEXT("tramline") ? TEXT("tramline_rain") : *Id;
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
	M->bScars = Id.EndsWith(TEXT("_scars"));
	const TArray<TSharedPtr<FJsonValue>>* Bd;
	if (M->bScars && M->Json->TryGetArrayField(TEXT("boards"), Bd))
	{
		for (const TSharedPtr<FJsonValue>& V : *Bd)
		{
			const TArray<TSharedPtr<FJsonValue>>& A = V->AsArray();
			M->Boards.Add({ FVector(A[0]->AsNumber() * 100.0, A[1]->AsNumber() * 100.0, 0.0), A[2]->AsNumber() > 0.5 });
			M->Pen.Add(M->Cell(M->Boards.Last().At), FPen{ 0.75f, false }); // planks stop very little
		}
	}
	// the squares a soldier can stand on
	M->Open.Init(true, M->W * M->H);
	for (const FBox& Bx : M->Boxes)
	{
		if (Bx.Max.Z < 25.f || Bx.Min.Z > 170.f) // too low to stop him, or over his head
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
	const TArray<TSharedPtr<FJsonValue>>* Rs;
	if (M->Json->TryGetArrayField(TEXT("up"), Rs))
	{
		M->Floor.Init(0.f, M->W * M->H);
		for (const TSharedPtr<FJsonValue>& V : *Rs)
		{
			const TArray<TSharedPtr<FJsonValue>>& A = V->AsArray();
			const int32 K = int32(A[1]->AsNumber()) * M->W + int32(A[0]->AsNumber());
			if (!M->Floor.IsValidIndex(K)) { continue; }
			M->Floor[K] = float(A[2]->AsNumber()) * 100.f;
			M->Open[K] = true;
			if (A.Num() > 3) { M->Steps.Add(K); }
		}
		for (TArray<FHold>* Hs : { &M->THold[0], &M->THold[1], &M->CTHold[0], &M->CTHold[1], &M->CTHold[2] })
		{
			for (FHold& Hd : *Hs) { Hd.At.Z += M->Lift(M->Cell(Hd.At)); Hd.Look.Z += M->Lift(M->Cell(Hd.Look)); }
		}
	}
	if (M->Json->TryGetArrayField(TEXT("ladders"), Rs))
	{
		for (const TSharedPtr<FJsonValue>& V : *Rs)
		{
			const TArray<TSharedPtr<FJsonValue>>& A = V->AsArray();
			M->Ladders.Add({ FVector(A[0]->AsNumber() * 100.0, A[1]->AsNumber() * 100.0, 0.0), FVector(A[2]->AsNumber(), A[3]->AsNumber(), 0.0), float(A[4]->AsNumber()) * 100.f });
		}
	}
	M->OpenNew = M->Open;
	M->PenNew = M->Pen;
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
	Map->Open = Map->OpenNew;
	Map->Pen = Map->PenNew;
	UBSMovement::Ladders.Reset();
	for (const FBSMap::FLadder& L : Map->Ladders) { UBSMovement::Ladders.Add({ L.At, L.To, L.Top }); }
	Blocks();
	Light();
	Shell();
	Props();
	if (Map->bScars) { Scars(); }
	if (ABSFx* Fx = ABSFx::Get(this)) { Fx->bKeep = Map->bScars; }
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
	static const struct { const TCHAR* Map; const TCHAR* Sound; float K; } Airs[] = { { TEXT("tramline_rain"), TEXT("rain"), 0.62f }, { TEXT("alpine_snow"), TEXT("wind"), 0.75f }, { TEXT("harbor_night"), TEXT("sea"), 0.42f }, { TEXT("dunes"), TEXT("wind"), 0.5f }, { TEXT("dunes_scars"), TEXT("wind"), 0.5f }, { TEXT("duel"), TEXT("wind"), 0.45f }, { TEXT("souk"), TEXT("wind"), 0.42f }, { TEXT("storm"), TEXT("wind"), 0.8f }, { TEXT("killhouse"), TEXT("room"), 0.35f }, { TEXT("office"), TEXT("room"), 0.5f }, { TEXT("tube"), TEXT("machine"), 0.45f }, { TEXT("harbor"), TEXT("sea"), 0.5f }, { TEXT("alpine"), TEXT("cold"), 0.62f }, { TEXT("villa"), TEXT("trees"), 0.5f }, { TEXT("foundry"), TEXT("machine"), 0.4f }, { TEXT("tramline"), TEXT("cold"), 0.42f }, { TEXT("hanok"), TEXT("trees"), 0.4f }, { TEXT("castle"), TEXT("wind"), 0.5f } };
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
		Solid.Add(C);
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
	TMap<int32, int32> CoverOf;
	for (const TCHAR* Name : { TEXT("P_wooden_military_crate"), TEXT("P_old_military_crate") })
	{
		const TSharedPtr<FJsonObject>* O;
		if (Map->bScars && P->TryGetObjectField(Name, O))
		{
			const TArray<float> I = Floats(*O, TEXT("i"));
			for (int32 K = 0; K + 12 < I.Num(); K += 13)
			{
				const int32 C = Map->Cell(FVector(I[K], I[K + 1], 0.f));
				if (!CoverOf.Contains(C)) { CoverOf.Add(C, Covers.Num()); Covers.AddDefaulted_GetRef().Cell = C; }
			}
		}
	}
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
			const FVector Spot = T.GetLocation();
			if (const int32* Cv = bSoft || Spot.Z > 260.f ? nullptr : CoverOf.Find(Map->Cell(Spot)))
			{
				FCover& Q = Covers[*Cv];
				Q.Of.Emplace(C, N);
				Q.T.Add(T);
				if (FString(Pair.Key).Contains(TEXT("crate"))) { Q.Bound += M->GetBounds().TransformBy(T).GetBox(); }
				continue;
			}
			static const struct { const TCHAR* Name; uint8 Kind; int32 Hits; } Weak[] = { { TEXT("P_cardboard_box_01"), 0, 3 }, { TEXT("P_plastic_crate_02"), 0, 4 }, { TEXT("P_potted_plant_04"), 1, 1 }, { TEXT("P_potted_plant_02"), 1, 1 }, { TEXT("P_onggi"), 1, 1 }, { TEXT("P_wall_clock"), 2, 1 }, { TEXT("P_security_camera_01"), 2, 1 }, { TEXT("P_target"), 3, 7 }, { TEXT("P_dish"), 2, 2 }, { TEXT("P_exterior_aircon"), 2, 5 }, { TEXT("P_industrial_wall_lamp"), 2, 1 }, { TEXT("P_metal_jerrycan"), 2, 3 }, { TEXT("P_trashbag"), 0, 3 }, { TEXT("K_laundry"), 0, 3 }, { TEXT("P_cement_bag"), 1, 6 } };
			for (const auto& Wk : MakeArrayView(Weak, Map->bScars ? int32(UE_ARRAY_COUNT(Weak)) : 8))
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
		// shafts: what shades the sun cuts them out of the haze; the glow of the sun itself runs down past roofs and through gaps
		if (const float Shaft = Num(TEXT("shaft"), 0.0); Shaft > 0.f && !As->bComp)
		{
			D->SetEnableLightShaftBloom(true);
			D->SetBloomScale(Shaft);
			D->SetBloomThreshold(Num(TEXT("shaftFrom"), 0.6));
			D->SetBloomTint(Colour(L, TEXT("shaftCol"), FLinearColor(1.f, 0.86f, 0.62f)).ToFColor(true));
			D->SetEnableLightShaftOcclusion(true);
			D->SetOcclusionMaskDarkness(Num(TEXT("shaftDark"), 0.75));
		}
		D->ContactShadowLength = 0.035f;
		D->ContactShadowCastingIntensity = 0.8f;
		D->RegisterComponent();
	}
	UExponentialHeightFogComponent* F = Add<UExponentialHeightFogComponent>(TEXT("Fog"));
	F->SetFogDensity(Num(TEXT("fog"), 0.01));
	F->SetFogHeightFalloff(Num(TEXT("fogFall"), 0.1));
	F->SetFogInscatteringColor(Colour(L, TEXT("fogCol"), FLinearColor(0.2f, 0.25f, 0.3f)));
	F->SetVolumetricFog(true);
	F->SetVolumetricFogScatteringDistribution(Num(TEXT("airAhead"), 0.4));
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
	BS_SET(VignetteIntensity, As->bComp ? 0.f : 0.15f);
	// shade in a sunny street is full of light thrown back by the walls and the ground
	BS_SET(LumenSkylightLeaking, Num(TEXT("leak"), 0.0));
	BS_SET(LumenDiffuseColorBoost, Num(TEXT("bounce"), 1.0));
	BS_SET(MotionBlurAmount, 0.f);
	BS_SET(FilmGrainIntensity, As->bComp ? 0.f : 0.1f);
	BS_SET(AmbientOcclusionIntensity, 0.45f);
	BS_SET(WhiteTemp, Num(TEXT("temp"), 6500.0));
	BS_SET(ColorSaturation, FVector4(1.f, 1.f, 1.f, Num(TEXT("sat"), 0.95)));
	BS_SET(ColorContrast, FVector4(1.f, 1.f, 1.f, Num(TEXT("con"), 1.04)));
	// the mood: shadows lean one way, light the other
	const FLinearColor Sh = Colour(L, TEXT("shTone"), FLinearColor::White), Hi = Colour(L, TEXT("hiTone"), FLinearColor::White);
	BS_SET(ColorGainShadows, FVector4(Sh.R, Sh.G, Sh.B, 1.f));
	BS_SET(ColorGainHighlights, FVector4(Hi.R, Hi.G, Hi.B, 1.f));
	BS_SET(ColorCorrectionShadowsMax, 0.16f);
	BS_SET(ColorCorrectionHighlightsMin, 0.42f);
	const FLinearColor Mid = Colour(L, TEXT("miTone"), FLinearColor::White);
	BS_SET(ColorGainMidtones, FVector4(Mid.R, Mid.G, Mid.B, 1.f));
	BS_SET(ColorSaturationShadows, FVector4(1.f, 1.f, 1.f, Num(TEXT("satSh"), 1.0)));
	BS_SET(ColorSaturationHighlights, FVector4(1.f, 1.f, 1.f, Num(TEXT("satHi"), 1.0)));
	BS_SET(FilmSlope, Num(TEXT("slope"), 0.88));
	BS_SET(FilmShoulder, Num(TEXT("shoulder"), 0.26));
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
			// in daylight, and under a bright moon, nobody sees a lamp's shadows, and they were a fifth of the frame: such a lamp ends where the walls round it are
			const bool bCheap = As->bComp || SunK >= 1.7f;
			if (bCheap)
			{
				TArray<float> Far;
				for (int32 K = 0; K < 32; ++K)
				{
					const FVector D(FMath::Cos(K * PI / 16.f), FMath::Sin(K * PI / 16.f), 0.f);
					float S = 100.f;
					while (S < Reach && Map->At(FVector(At + D * S)) != TEXT('#')) { S += 50.f; }
					Far.Add(S);
				}
				Far.Sort();
				C->SetAttenuationRadius(FMath::Clamp(Far[24] + 120.f, 350.f, C->AttenuationRadius));
				C->bAllowMegaLights = false;
				C->SetIntensity(C->Intensity * 0.7f); // nothing stands in its way any more
			}
			C->SetCastShadows(!bCheap);
			C->SetVolumetricScatteringIntensity(Num(TEXT("lampFog"), 1.2));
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

void ABSWorld::Break(FFrail& F, bool bLoud)
{
	F.Left = 0;
	F.C->UpdateInstanceTransform(F.I, FTransform(FQuat::Identity, F.T.GetLocation() - FVector(0.f, 0.f, 3000.f), FVector(0.001f)), false, true, true);
	ABSFx* Fx = bLoud ? ABSFx::Get(this) : nullptr;
	UBSAssets* As = bLoud ? UBSAssets::Get(this) : nullptr;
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
	const bool bScars = Map.IsValid() && Map->bScars, bMine = !bScars || GetNetMode() != NM_Client;
	for (int32 I = 0; bMine && I < Frail.Num(); ++I)
	{
		FFrail& F = Frail[I];
		if (F.Left > 0 && FVector::Dist(At, F.Mid) < F.Size * 1.25f + 6.f && --F.Left == 0)
		{
			bScars ? Lose(I) : Break(F);
		}
	}
	UBSAssets* As = UBSAssets::Get(this);
	ABSFx* Fx = ABSFx::Get(this);
	for (int32 I = 0; I < LampLights.Num(); ++I)
	{
		if (LampLights[I]->Intensity > 0.f && FVector::Dist(LampLights[I]->GetComponentLocation(), At) < 75.f)
		{
			if (bScars)
			{
				if (bMine) { Lose(4000 + I); }
				return;
			}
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
				if (Cracks.Num() > (bScars ? 220 : 40))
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
	if (Map.IsValid() && Map->bScars)
	{
		if (GetNetMode() == NM_Client) { return; }
		for (int32 I = 0; I < Frail.Num(); ++I) { if (Frail[I].Left > 0 && FVector::Dist(At, Frail[I].Mid) < Radius) { Lose(I); } }
		for (int32 I = 0; I < LampLights.Num(); ++I) { if (LampLights[I]->Intensity > 0.f && FVector::Dist(LampLights[I]->GetComponentLocation(), At) < Radius * 0.7f) { Lose(4000 + I); } }
		// crates next to it are matchwood, boards a little further off give way
		for (int32 I = 0; I < Covers.Num(); ++I) { if (FMath::Sqrt(Covers[I].Bound.ComputeSquaredDistanceToPoint(At)) < Radius * 0.38f) { Lose(5000 + I); } }
		for (int32 I = 0; I < Closed.Num(); ++I) { if (FMath::Sqrt(Closed[I].Bound.ComputeSquaredDistanceToPoint(At)) < Radius * 0.6f) { Lose(6000 + I); } }
		return;
	}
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

FVector ABSWorld::Around(const FVector& P)
{
	if (!Map.IsValid())
	{
		return FVector(0.f, 0.f, 1.f);
	}
	const int32 C = Map->Cell(P);
	if (const FVector* Known = Echo.Find(C))
	{
		return *Known;
	}
	const FVector Eye = Map->Mid(C, 0.f) + FVector(0.f, 0.f, P.Z + 40.f);
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BSEcho), true);
	FHitResult H;
	auto Far = [&](const FVector& D, float Max) { return GetWorld()->LineTraceSingleByChannel(H, Eye, Eye + D * Max, ECC_Visibility, Q) ? float(H.Distance) : Max; };
	int32 Roof = 0;
	for (const FVector& D : { FVector(0.f, 0.f, 1.f), FVector(0.35f, 0.f, 0.94f), FVector(-0.35f, 0.f, 0.94f), FVector(0.f, 0.35f, 0.94f), FVector(0.f, -0.35f, 0.94f) })
	{
		Roof += Far(D, 1400.f) < 900.f ? 1 : 0;
	}
	TArray<float> L;
	for (int32 I = 0; I < 12; ++I)
	{
		L.Add(Far(FRotator(4.f, I * 30.f, 0.f).Vector(), 4000.f));
	}
	L.Sort();
	const float Room = FMath::Clamp((Roof - 2) / 2.f, 0.f, 1.f), Half = (L[5] + L[6]) * 0.5f, Narrow = FMath::Clamp((1250.f - Half) / 850.f, 0.f, 1.f);
	return Echo.Add(C, FVector(Room, (1.f - Room) * Narrow, (1.f - Room) * (1.f - Narrow)));
}

// ---------------------------------------------------------------- Scars: what breaks stays broken

/** The boards, and what will be left of them and of the crates. */
void ABSWorld::Scars()
{
	UBSAssets* As = UBSAssets::Get(this);
	auto Put = [&](const TCHAR* Name, const FVector& At, float Yaw)
	{
		UStaticMeshComponent* C = Add<UStaticMeshComponent>(TEXT("Scar"));
		C->SetStaticMesh(As->Mesh(Name));
		C->SetWorldLocationAndRotation(At, FRotator(0.f, Yaw, 0.f));
		C->RegisterComponent();
		return C;
	};
	for (FCover& Q : Covers)
	{
		for (int32 I = 0; I < Map->Boxes.Num(); ++I)
		{
			const FBox& B = Map->Boxes[I];
			if (Map->Cell(B.GetCenter()) == Q.Cell && B.Min.Z < 200.f && B.GetSize().GetMax() < 260.f) { Q.Boxes.Add(I); Q.Bound += B; }
		}
		Q.Rest = Put(TEXT("S_craterest"), FVector(Map->Mid(Q.Cell, 0.f).X, Map->Mid(Q.Cell, 0.f).Y, 0.f), float(Q.Cell * 47 % 360));
		ForBullets(Q.Rest, false);
		Q.Rest->SetVisibility(false);
	}
	for (const FBSMap::FDoor& D : Map->Boards)
	{
		FBoardUp& B = Closed.AddDefaulted_GetRef();
		const float Yaw = D.bAcross ? 0.f : 90.f;
		B.Cell = Map->Cell(D.At);
		B.Whole = Put(TEXT("S_board"), D.At, Yaw);
		ForBullets(B.Whole, true);
		B.Rest = Put(TEXT("S_boardrest"), D.At, Yaw);
		ForBullets(B.Rest, false);
		B.Rest->SetVisibility(false);
		const FVector Half = D.bAcross ? FVector(100.f, 12.f, 150.f) : FVector(12.f, 100.f, 150.f);
		B.Bound = FBox(D.At + FVector(0.f, 0.f, 150.f) - Half, D.At + FVector(0.f, 0.f, 150.f) + Half);
		UBoxComponent* C = Add<UBoxComponent>(TEXT("Bar"));
		C->SetBoxExtent(Half, false);
		C->SetRelativeLocation(B.Bound.GetCenter());
		C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		C->SetCollisionObjectType(ECC_WorldStatic);
		C->SetCollisionResponseToAllChannels(ECR_Block);
		C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->RegisterComponent();
		B.Block = C;
	}
	UE_LOG(LogTemp, Display, TEXT("Block Strike: scars, %d crates and %d boards can go, %d small things"), Covers.Num(), Closed.Num(), Frail.Num());
}

void ABSWorld::Wear(const FVector& At, int32 Force)
{
	if (!Map.IsValid() || !Map->bScars || GetNetMode() == NM_Client)
	{
		return;
	}
	for (int32 I = 0; I < Covers.Num(); ++I)
	{
		if (!Done.Contains(5000 + I) && Covers[I].Bound.ExpandBy(9.f).IsInside(At) && (Covers[I].Left -= Force) <= 0) { Lose(5000 + I); }
	}
	for (int32 I = 0; I < Closed.Num(); ++I)
	{
		if (!Done.Contains(6000 + I) && Closed[I].Bound.ExpandBy(9.f).IsInside(At) && (Closed[I].Left -= Force) <= 0) { Lose(6000 + I); }
	}
}

bool ABSWorld::Barred(const FVector& From, const FVector& To, FVector& Aim) const
{
	for (int32 I = 0; I < Closed.Num(); ++I)
	{
		if (!Done.Contains(6000 + I) && FMath::LineBoxIntersection(Closed[I].Bound.ExpandBy(30.f), From, To, To - From))
		{
			Aim = Closed[I].Bound.GetCenter() - FVector(0.f, 0.f, 30.f);
			return true;
		}
	}
	return false;
}

bool ABSWorld::Shut(int32 Cell) const
{
	for (int32 I = 0; I < Closed.Num(); ++I)
	{
		if (Closed[I].Cell == Cell && !Done.Contains(6000 + I)) { return true; }
	}
	return false;
}

/** On the host: this is gone now, for everybody. */
void ABSWorld::Lose(int32 Id)
{
	if (ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>())
	{
		Gs->Gone.AddUnique(uint16(Id));
		if (Id >= 5000) { UE_LOG(LogTemp, Display, TEXT("Block Strike: scar, %s %d gone in round %d"), Id >= 6000 ? TEXT("boards") : TEXT("crates"), Id % 1000, Gs->Round); }
		Apply(Id, true);
	}
}

void ABSWorld::Apply(int32 Id, bool bLoud)
{
	bool bHad = false;
	Done.Add(Id, &bHad);
	if (bHad)
	{
		return;
	}
	ABSFx* Fx = bLoud ? ABSFx::Get(this) : nullptr;
	UBSAssets* As = bLoud ? UBSAssets::Get(this) : nullptr;
	if (Closed.IsValidIndex(Id - 6000))
	{
		FBoardUp& B = Closed[Id - 6000];
		B.Whole->SetVisibility(false);
		B.Whole->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		B.Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		B.Rest->SetVisibility(true);
		Map->Pen.Remove(B.Cell);
		const FVector C = B.Bound.GetCenter();
		if (Fx) { Fx->Shatter(C, 3, 2.2f); Fx->Shatter(C - FVector(0.f, 0.f, 70.f), 3, 1.6f); }
		if (As) { As->Play(this, TEXT("brk_door"), C, 1.f, false, 4500.f); As->Play(this, TEXT("brk_wood"), C, 1.f, false, 4500.f); }
	}
	else if (Covers.IsValidIndex(Id - 5000))
	{
		FCover& Q = Covers[Id - 5000];
		for (int32 I = 0; I < Q.Of.Num(); ++I)
		{
			Q.Of[I].Key->UpdateInstanceTransform(Q.Of[I].Value, FTransform(FQuat::Identity, Q.T[I].GetLocation() - FVector(0.f, 0.f, 3000.f), FVector(0.001f)), false, true, true);
		}
		for (int32 I : Q.Boxes) { Solid[I]->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
		Q.Rest->SetVisibility(true);
		Map->Pen.Remove(Q.Cell);
		Map->Open[Q.Cell] = true;
		const FVector C = Q.Bound.GetCenter();
		if (Fx) { Fx->Shatter(C, 3, 2.f); }
		if (As) { As->Play(this, TEXT("brk_wood"), C, 1.f, false, 4500.f); }
	}
	else if (LampLights.IsValidIndex(Id - 4000))
	{
		UPointLightComponent* L = LampLights[Id - 4000];
		L->SetIntensity(0.f);
		if (Fx) { Fx->Shatter(L->GetComponentLocation(), 2, 0.5f); }
		if (As) { As->Play(this, TEXT("brk_lamp"), L->GetComponentLocation(), 1.f, false, 2600.f); }
	}
	else if (Frail.IsValidIndex(Id))
	{
		Break(Frail[Id], bLoud);
	}
}

/** Keeps this machine's map the same as the host's list. */
void ABSWorld::TickScars()
{
	ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	if (GetNetMode() != NM_Client)
	{
		return;
	}
	if (Gs->Gone.Num() < Done.Num())
	{
		Mend();
	}
	if (Gs->Gone.Num() > Done.Num())
	{
		// one or two at a time are news; a whole list is what happened before we came
		const bool bLoud = Gs->Gone.Num() - Done.Num() < 12 && Round >= 0;
		for (uint16 Id : Gs->Gone) { Apply(Id, bLoud); }
	}
}

/** Every round starts with everything whole. */
void ABSWorld::Mend()
{
	Done.Reset();
	if (Map.IsValid() && Map->bScars)
	{
		for (FCover& Q : Covers)
		{
			for (int32 I = 0; I < Q.Of.Num(); ++I) { Q.Of[I].Key->UpdateInstanceTransform(Q.Of[I].Value, Q.T[I], false, true, true); }
			for (int32 I : Q.Boxes) { Solid[I]->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); }
			Q.Rest->SetVisibility(false);
			Q.Left = 26;
		}
		for (FBoardUp& B : Closed)
		{
			B.Whole->SetVisibility(true);
			B.Whole->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			B.Block->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			B.Rest->SetVisibility(false);
			B.Left = 14;
		}
		Map->Open = Map->OpenNew;
		Map->Pen = Map->PenNew;
		if (ABSFx* Fx = ABSFx::Get(this))
		{
			Fx->bKeep = true;
			for (const TWeakObjectPtr<UDecalComponent>& D : Fx->Kept) { if (D.IsValid()) { D->DestroyComponent(); } }
			Fx->Kept.Reset();
		}
	}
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

void ABSWorld::DoorShot(const FVector& At)
{
	for (int32 I = 0; I < Leaves.Num(); ++I)
	{
		if (!Leaves[I].bOpen && FVector::Dist2D(At, Map->Doors[I].At) < 105.f && ++Leaves[I].Hits >= 4) { DoorHit(At, 105.f); }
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
			if (!Map.IsValid() || !Map->bScars) { Mend(); }
			else if (Round <= 1 && GetNetMode() != NM_Client) { const_cast<ABSGameState*>(Gs)->Gone.Reset(); Mend(); }
			if (GEngine)
			{
				GEngine->ForceGarbageCollection(false); // while everybody stands still
			}
		}
		if (Gs->Mode == EBSMode::Kill && Gs->Phase == EBSPhase::Freeze && WasPhase == uint8(EBSPhase::Done))
		{
			// lost on the first wave: the same house again, as good as new
			Mend();
			for (FLeaf& D : Leaves) { D.bOpen = false; D.Hits = 0; D.T = -1.f; }
			TickDoors(0.f);
		}
		if (Gs->Mode != EBSMode::Bomb && uint8(Gs->Phase) != WasPhase && (Gs->Phase == EBSPhase::Over || Gs->Phase == EBSPhase::Done) && GEngine)
		{
			GEngine->ForceGarbageCollection(false); // no rounds here to clear up between: a wave or a match has just ended
		}
		WasPhase = uint8(Gs->Phase);
		if (Map.IsValid() && Map->bScars) { TickScars(); }
	}
	if (UBSAssets* As = Air ? UBSAssets::Get(this) : nullptr)
	{
		const bool bHush = GetWorld()->GetTimeSeconds() < As->HushUntil;
		AirNow = FMath::FInterpTo(AirNow, AirK * As->Ambience * (bHush ? 0.4f : 1.f), Dt, bHush ? 9.f : 1.2f);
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

// ---------------------------------------------------------------- how sound travels

bool ABSWorld::Clear(const FVector& A, const FVector& B) const
{
	const FVector2D D(B.X - A.X, B.Y - A.Y);
	const int32 N = FMath::Max(1, FMath::CeilToInt32(D.Size() / 25.f));
	for (int32 I = 1; I < N; ++I)
	{
		const int32 C = Map->Cell(FVector(A.X + D.X * I / N, A.Y + D.Y * I / N, 0.f));
		if (Tall.IsValidIndex(C) && Tall[C]) { return false; }
	}
	return true;
}

bool ABSWorld::Bend(const FVector& Ear, const FVector& Src, FVector& Out, float& Dull)
{
	if (!Map.IsValid() || Map->Height.Num() != Map->W * Map->H) { return false; }
	const int32 W = Map->W, H = Map->H;
	if (TallOf != Map->Id)
	{
		// what a sound can't get over: full walls, not crates and sandbags
		TallOf = Map->Id;
		EarAt = -1;
		Tall.Init(false, W * H);
		for (int32 K = 0; K < Tall.Num(); ++K) { Tall[K] = !Map->Open[K] && Map->Height[K] > 2.3f; }
	}
	int32 E = Map->Cell(Ear), S = Map->Cell(Src);
	if (Tall[E] || Clear(Ear, Src)) { return false; }
	if (Tall[S])
	{
		// it struck a wall: it sounds from the side of the wall that lies open
		int32 Best = -1;
		float Near = 1e9f;
		for (int32 Dy = -1; Dy <= 1; ++Dy)
		{
			for (int32 Dx = -1; Dx <= 1; ++Dx)
			{
				const int32 X = S % W + Dx, Y = S / W + Dy;
				if (X < 0 || Y < 0 || X >= W || Y >= H || Tall[Y * W + X]) { continue; }
				const float D = FVector::Dist2D(Map->Mid(Y * W + X), Src);
				if (D < Near) { Near = D; Best = Y * W + X; }
			}
		}
		if (Best < 0) { return false; }
		S = Best;
		if (Clear(Ear, Map->Mid(S))) { return false; }
	}
	if (E != EarAt)
	{
		// the shortest way from every square to the ear, worked out once for each square he stands on
		EarAt = E;
		WayTo.Init(1e9f, W * H);
		WayBy.Init(-1, W * H);
		TArray<TPair<float, int32>> Q;
		auto Less = [](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; };
		WayTo[E] = 0.f;
		Q.HeapPush(TPair<float, int32>(0.f, E), Less);
		while (Q.Num())
		{
			TPair<float, int32> T;
			Q.HeapPop(T, Less);
			const int32 C = T.Value, X = C % W, Y = C / W;
			if (T.Key > WayTo[C]) { continue; }
			for (int32 Dy = -1; Dy <= 1; ++Dy)
			{
				for (int32 Dx = -1; Dx <= 1; ++Dx)
				{
					const int32 Nx = X + Dx, Ny = Y + Dy;
					if ((!Dx && !Dy) || Nx < 0 || Ny < 0 || Nx >= W || Ny >= H) { continue; }
					const int32 K = Ny * W + Nx;
					if (Tall[K] || (Dx && Dy && (Tall[Y * W + Nx] || Tall[Ny * W + X]))) { continue; }
					const float D = T.Key + (Dx && Dy ? 282.8f : 200.f);
					if (D < WayTo[K]) { WayTo[K] = D; WayBy[K] = C; Q.HeapPush(TPair<float, int32>(D, K), Less); }
				}
			}
		}
	}
	if (WayBy[S] < 0) { return false; }
	// the last corner before the ear: the first square on the way that he could see
	int32 C = S;
	while (C != E && !Clear(Ear, Map->Mid(C))) { C = WayBy[C]; }
	const FVector Corner = Map->Mid(C, Src.Z);
	const float Direct = FMath::Max(100.f, float(FVector::Dist(Ear, Src))), Long = FMath::Max(Direct, float(FVector::Dist2D(Ear, Corner)) + WayTo[S] - WayTo[C]);
	// a little of it still comes through the wall; only when the way round is very long does that count
	const FVector By = (Corner - Ear).GetSafeNormal(), Thru = (Src - Ear).GetSafeNormal();
	const FVector Dir = (By / FMath::Max(Long, 300.f) + Thru * 0.16f / FMath::Max(Direct, 300.f)).GetSafeNormal();
	Out = Ear + Dir * FMath::Min(Long, Direct * 1.5f + 400.f);
	Dull = FMath::Clamp((Long - Direct) / 1800.f, 0.f, 1.f);
	return true;
}
