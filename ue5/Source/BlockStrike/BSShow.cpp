#include "BSShow.h"
#include "BSAssets.h"
#include "BSGuns.h"
#include "BSProfile.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "ImageUtils.h"
#include "TextureResource.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Styling/SlateBrush.h"

ABSShow::ABSShow()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetForcedLodModel(1); // always the full model
	Mesh->SetLightingChannels(false, true, false); // the sun of the map doesn't reach in here
	Wall = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Wall"));
	Wall->SetupAttachment(RootComponent);
	Wall->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Wall->SetCastShadow(false);
	Wall->SetRelativeRotation(FRotator(0.f, 90.f, 90.f)); // a sheet facing the camera
	Camera = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);
	Camera->SetRelativeLocation(FVector(-160.f, 0.f, 0.f));
	Camera->FOVAngle = 24.f;
	Camera->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	Camera->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	Camera->bCaptureEveryFrame = false;
	Camera->bCaptureOnMovement = false;
	Camera->bAlwaysPersistRenderingState = true;
	Camera->ShowFlags.SetFog(false);
	Camera->ShowFlags.SetAtmosphere(false);
	Camera->ShowFlags.SetCloud(false);
	Camera->ShowFlags.SetSkyLighting(false); // lit by the lamps below alone, so it looks the same whatever map is loaded
	Camera->ShowFlags.SetBloom(false);
	Camera->ShowFlags.SetLumenGlobalIllumination(false);
	Camera->ShowFlags.SetLumenReflections(false);
	Camera->ShowFlags.SetEyeAdaptation(true);
	FPostProcessSettings& P = Camera->PostProcessSettings;
	P.bOverride_AutoExposureMethod = true;
	P.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
	P.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	P.AutoExposureApplyPhysicalCameraExposure = false;
	P.bOverride_AutoExposureBias = true;
	P.AutoExposureBias = -1.35f;
	P.bOverride_ColorContrast = true;
	P.ColorContrast = FVector4(1.12f, 1.12f, 1.12f, 1.f);
	P.bOverride_VignetteIntensity = true;
	P.VignetteIntensity = 0.f;
	P.bOverride_LocalExposureHighlightContrastScale = true;
	P.LocalExposureHighlightContrastScale = 1.f;
	P.bOverride_LocalExposureShadowContrastScale = true;
	P.LocalExposureShadowContrastScale = 1.f;
	// key from above and the left, two long strips for the edges, one low fill
	struct FLamp { FVector At; float W, H, I; FLinearColor C; };
	const FLamp L[] = {
		{ FVector(-110.f, -100.f, 110.f), 90.f, 60.f, 12.f, FLinearColor(1.f, 0.95f, 0.88f) }, // key
		{ FVector(50.f, 0.f, 130.f), 240.f, 22.f, 16.f, FLinearColor(0.86f, 0.93f, 1.f) },     // a strip above and behind, along the top edge
		{ FVector(-150.f, 0.f, 70.f), 260.f, 14.f, 4.5f, FLinearColor(1.f, 1.f, 1.f) },          // a long thin one in front: the line of light on a barrel
		{ FVector(-120.f, 130.f, 0.f), 40.f, 130.f, 2.2f, FLinearColor(0.7f, 0.84f, 1.f) },      // cool from the right
		{ FVector(-70.f, 0.f, -120.f), 220.f, 50.f, 1.3f, FLinearColor(1.f, 0.82f, 0.62f) } };  // warm from below
	for (int32 I = 0; I < UE_ARRAY_COUNT(L); ++I)
	{
		URectLightComponent* R = CreateDefaultSubobject<URectLightComponent>(*FString::Printf(TEXT("Lamp%d"), I));
		R->SetupAttachment(RootComponent);
		R->SetRelativeLocationAndRotation(L[I].At, (-L[I].At).Rotation());
		R->SourceWidth = L[I].W;
		R->SourceHeight = L[I].H;
		R->BarnDoorAngle = 88.f;
		R->IntensityUnits = ELightUnits::Candelas;
		R->Intensity = L[I].I;
		R->LightColor = L[I].C.ToFColor(true);
		R->AttenuationRadius = 420.f;
		R->LightingChannels.bChannel0 = false;
		R->LightingChannels.bChannel1 = true;
		R->CastShadows = I == 0;
		R->SetVisibility(false);
		Lamps.Add(R);
		Bright.Add(L[I].I);
	}
	// the case and the floor it lands on
	auto Part = [this](const TCHAR* N, USceneComponent* To)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(N);
		C->SetupAttachment(To);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetLightingChannels(false, true, false);
		C->SetVisibility(false);
		return C;
	};
	Base = Part(TEXT("CrateBase"), RootComponent);
	Lid = Part(TEXT("CrateLid"), Base);
	Latch[0] = Part(TEXT("CrateLatchL"), Base);
	Latch[1] = Part(TEXT("CrateLatchR"), Base);
	Rays = Part(TEXT("CrateRays"), Base);
	Rays->SetCastShadow(false);
	Floor = Part(TEXT("CrateFloor"), RootComponent);
	Floor->SetCastShadow(false);
	Inside = CreateDefaultSubobject<UPointLightComponent>(TEXT("CrateLight"));
	Inside->SetupAttachment(Base);
	Inside->IntensityUnits = ELightUnits::Candelas;
	Inside->SourceRadius = 2.f;
	Inside->SourceLength = 90.f; // a tube along the whole opening
	Inside->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
	Inside->LightingChannels.bChannel0 = false;
	Inside->LightingChannels.bChannel1 = true;
	Inside->CastShadows = true;
	Inside->SetVisibility(false);
}

namespace
{
	/** The case as it is modelled, in cm: how wide, how high its tray, where the lid hinges and the latches turn. */
	constexpr float CrW = 121.4f, CrH = 12.8f, CrHinge = 24.3f, CrLatchX = -24.4f, CrLatchY = 24.f, CrLatchZ = 5.8f;
	float CrSoft(float X) { X = FMath::Clamp(X, 0.f, 1.f); return X * X * (3.f - 2.f * X); }
	/** Goes a little too far and comes back. */
	float CrSnap(float X) { X = FMath::Clamp(X, 0.f, 1.f) - 1.f; return 1.f + 2.4f * X * X * X + 1.4f * X * X; }
}

void ABSShow::CrateShow(bool bShow)
{
	for (UStaticMeshComponent* C : { Base.Get(), Lid.Get(), Latch[0].Get(), Latch[1].Get(), Rays.Get(), Floor.Get() }) { C->SetVisibility(bShow); }
	Inside->SetVisibility(bShow);
}

bool ABSShow::Crate(const FLinearColor& Shell, const FLinearColor& Trim, bool bBare)
{
	UBSAssets* As = UBSAssets::Get(this);
	UStaticMesh* B = As ? As->Mesh(TEXT("P_crate_base")) : nullptr;
	if (!B)
	{
		return false;
	}
	if (Base->GetStaticMesh() != B)
	{
		Base->SetStaticMesh(B);
		Lid->SetStaticMesh(As->Mesh(TEXT("P_crate_lid")));
		Latch[0]->SetStaticMesh(As->Mesh(TEXT("P_crate_latch")));
		Latch[1]->SetStaticMesh(As->Mesh(TEXT("P_crate_latch")));
		Rays->SetStaticMesh(As->Mesh(TEXT("P_crate_rays")));
		Floor->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")));
		if (UMaterialInterface* M = As->Material(TEXT("I/MI_V_crate_floor"))) { Floor->SetMaterial(0, M); }
		RayPaint = Rays->CreateDynamicMaterialInstance(0);
		for (UStaticMeshComponent* C : { Base.Get(), Lid.Get() })
		{
			const int32 I = C->GetMaterialIndex(TEXT("V_crate_poly"));
			if (I != INDEX_NONE) { if (UMaterialInstanceDynamic* D = C->CreateDynamicMaterialInstance(I)) { ShellPaint.Add(D); } }
		}
		const int32 Tr = Lid->GetMaterialIndex(TEXT("V_crate_trim"));
		TrimPaint = Tr != INDEX_NONE ? Lid->CreateDynamicMaterialInstance(Tr) : nullptr;
		for (UStaticMeshComponent* C : { Base.Get(), Lid.Get(), Latch[0].Get(), Latch[1].Get(), Rays.Get(), Floor.Get() }) { Camera->ShowOnlyComponents.Add(C); }
	}
	for (UMaterialInstanceDynamic* D : ShellPaint) { D->SetVectorParameterValue(TEXT("Color"), Shell); }
	if (TrimPaint) { TrimPaint->SetVectorParameterValue(TEXT("Color"), Trim); }
	bCrate = true;
	bEmpty = bBare;
	CrT = 0.f; CrEnd = 9.f; CrSince = 9.f; CrClimb = -1;
	LidA = Leak = Push = 0.f;
	CrateShow(true);
	CrateTick(0.f);
	return true;
}

bool ABSShow::CrateFor(const FString& Case, bool bBare)
{
	const FBSCase* C = UBSProfile::Cases().FindByPredicate([&Case](const FBSCase& X) { return X.Id == Case; });
	const FLinearColor Tone = C ? C->Colour : FLinearColor(0.3f, 0.3f, 0.25f);
	if (bCard) { Half = FVector(20.f, 50.f, 15.f); }
	return Crate(FMath::Lerp(FLinearColor(0.021f, 0.023f, 0.020f), Tone * 0.2f, 0.42f), Tone * 0.8f, bBare);
}

void ABSShow::CrateAt(float T, float End, int32 Climb, float Since)
{
	CrT = T; CrEnd = End; CrClimb = Climb; CrSince = Since;
}

void ABSShow::CrateAway()
{
	if (!bCrate) { return; }
	bCrate = false;
	CrateShow(false);
	Mesh->SetVisibility(true);
	for (int32 I = 0; I < Lamps.Num(); ++I) { Lamps[I]->SetIntensity(Bright[I]); }
	Camera->SetRelativeRotation(FRotator::ZeroRotator);
	Wall->SetRelativeRotation(FRotator(0.f, 90.f, 90.f));
}

/** The case for this moment, the weapon in it or on its way up, and the camera going from the one to the other. */
void ABSShow::CrateTick(float Dt)
{
	const float S = FMath::Max(Half.Y * 2.44f, 46.f) / CrW, W = CrW * S, T = CrT, O = T - CrEnd, Down = -W * 0.62f;
	const float Beat = CrClimb < 0 ? 0.f : FMath::Exp(-CrSince * 5.f);
	// it falls, lands on one edge and settles; later every step of the light jolts it
	const float D = FMath::Clamp(T / 0.42f, 0.f, 1.f), L = FMath::Max(0.f, T - 0.42f);
	const float Hop = (1.f - D * D) * W * 0.7f + (T > 0.42f ? W * 0.022f * FMath::Abs(FMath::Sin(L * 15.f)) * FMath::Exp(-L * 8.f) : 0.f);
	const float Lean = (1.f - D) * 7.f + (T > 0.42f ? 1.3f * FMath::Sin(L * 28.f) * FMath::Exp(-L * 7.f) : 0.f);
	const float Shake = O < 0.f && CrClimb >= 0 ? W * 0.0011f * (1.f + CrClimb) * (0.35f + 1.6f * Beat) : 0.f;
	// a knock from each latch
	const float Knock = 0.5f * (FMath::Exp(-FMath::Abs(T - 1.09f) * 22.f) + FMath::Exp(-FMath::Abs(T - 1.40f) * 22.f));
	Base->SetRelativeScale3D(FVector(S));
	Base->SetRelativeLocationAndRotation(FVector(FMath::Sin(T * 71.f) * Shake * 0.6f, FMath::Sin(T * 59.f) * Shake, Down - W * 0.7f * CrSoft((O - 0.75f) / 0.5f) + Hop + FMath::Abs(FMath::Sin(T * 83.f)) * Shake * 0.7f), FRotator(Knock * 0.5f, -9.f + 4.f * CrSoft(T / 3.f), Lean));
	for (int32 I = 0; I < 2; ++I)
	{
		const float A = 128.f * CrSnap((T - (I ? 1.36f : 1.05f)) / 0.17f) * (T > (I ? 1.36f : 1.05f) ? 1.f : 0.f);
		Latch[I]->SetRelativeLocationAndRotation(FVector(CrLatchX, I ? CrLatchY : -CrLatchY, CrLatchZ), FRotator(A, 0.f, 0.f));
	}
	// the lid: a crack, a little more with every step, and then all the way
	const float Goal_ = T < 1.62f ? 0.f : 2.2f + 1.9f * (CrClimb + 1) + 2.6f * Beat;
	LidA = O < 0.f ? FMath::FInterpTo(LidA, Goal_, Dt, 14.f) : FMath::Lerp(LidA, 114.f, Dt > 0.f ? FMath::Min(1.f, Dt * 13.f) : 0.f);
	const float Slam = O > 0.f ? 5.f * FMath::Sin(O * 20.f) * FMath::Exp(-O * 6.f) * CrSoft(O / 0.25f) : 0.f;
	Lid->SetRelativeLocationAndRotation(FVector(CrHinge, 0.f, CrH), FRotator(-(LidA + Slam), 0.f, 0.f));
	// the light inside
	const float Want = T < 1.75f ? 0.f : O < 0.f ? 0.10f + 0.16f * (CrClimb + 1) + 0.55f * Beat : 0.32f * (1.f - CrSoft((O - 0.55f) / 0.6f)) + 1.7f * FMath::Exp(-O * 4.2f);
	Leak = FMath::FInterpTo(Leak, Want * (1.f - Hush), Dt, Hush > 0.f ? 30.f : 18.f);
	const float Open = FMath::Clamp(LidA / 90.f, 0.f, 1.f);
	Inside->SetRelativeLocation(FVector(O < 0.f ? -21.f : -2.f, 0.f, CrH + (O < 0.f ? 1.5f : 6.f)));
	Inside->SetLightColor(CrClimb < 0 ? FLinearColor(1.f, 0.9f, 0.75f) : Goal);
	Inside->SetIntensity(Leak * (O < 0.f ? 10.f : 18.f) * S * S);
	Inside->SetSourceLength(96.f * S);
	Inside->SetAttenuationRadius(260.f * S);
	Rays->SetRelativeLocation(FVector(0.f, 0.f, CrH - 1.f));
	Rays->SetRelativeScale3D(FVector(1.f, 1.f, 0.10f + 0.9f * Open));
	if (RayPaint)
	{
		RayPaint->SetVectorParameterValue(TEXT("Color"), CrClimb < 0 ? FLinearColor(1.f, 0.9f, 0.75f) : Goal);
		RayPaint->SetScalarParameterValue(TEXT("K"), Leak * (O < 0.f ? 0.9f : 0.6f));
	}
	Floor->SetRelativeLocation(FVector(300.f, 0.f, Down - W * 3.f * FMath::Square(CrSoft((O - 0.35f) / 0.9f)))); // away before the camera is level with it
	Floor->SetRelativeScale3D(FVector(24.f, 24.f, 1.f));
	// the weapon: flat in the foam, then up and round to face you
	const float R = CrSoft((O - 0.04f) / 1.4f), Up = 1.f - FMath::Pow(1.f - FMath::Clamp((O - 0.02f) / 1.2f, 0.f, 1.f), 2.3f), Eye = 1.f - FMath::Pow(1.f - FMath::Clamp((O - 0.1f) / 1.3f, 0.f, 1.f), 2.3f);
	Mesh->SetVisibility(O > 0.03f && !bEmpty); // not a glimpse of it before the lid is up
	const FQuat Tilt = FRotator(0.f, (1.f - R) * -214.f + FMath::Sin(R * PI) * 12.f, 0.f).Quaternion() * FRotator(-90.f * (1.f - R), 0.f, 0.f).Quaternion() * Pose;
	Mesh->SetRelativeLocationAndRotation(Tilt.RotateVector(-Middle) + FVector(0.f, 0.f, FMath::Lerp(Down + 9.f * S, 0.f, Up)), Tilt);
	Yaw = Pitch = YawV = 0.f;
	Idle = 9.f;
	// the camera: down at the case, leaning in with every step, then level with the weapon
	Push = FMath::FInterpTo(Push, float(CrClimb + 1), Dt, 3.f);
	const float Q = FMath::Tan(FMath::DegreesToRadians(12.f)), C = CrSoft((O - 0.05f) / 1.2f);
	const bool bWhole = Aspect > 1.5f && Px_.Y > 700;
	const float Far = FMath::Lerp(W * 0.86f * (1.f - 0.022f * Push - 0.012f * Beat) / Q, Reach() * Near * (bWhole ? 1.18f : 1.f) / Q, C), P = FMath::Lerp(25.f, 0.f, C);
	const FVector At = FMath::Lerp(FVector(0.f, 0.f, Down + CrH * S * 0.9f + (O > 0.f ? W * 0.05f : 0.f)), FVector(0.f, 0.f, bWhole ? -float(Half.Y) * 0.09f * Near : 0.f), double(Eye));
	// it goes slowly round the case, and is in front of the weapon when that has turned
	const FQuat Aim = FRotator(-P, FMath::Lerp(-15.f + 3.3f * FMath::Min(T, 8.f), 0.f, C), 0.f).Quaternion();
	Camera->SetRelativeLocationAndRotation(At - Aim.GetForwardVector() * Far, Aim);
	const float Back = FMath::Lerp(760.f, 160.f, C), Wide = (Far + Back) * Q * 2.f;
	Wall->SetRelativeLocationAndRotation(At + Aim.GetForwardVector() * Back, Aim * FRotator(0.f, 90.f, 90.f).Quaternion());
	Wall->SetRelativeScale3D(FVector(Wide * 1.04f / 100.f, Wide * 1.04f / Aspect / 100.f, 1.f));
	for (int32 I = 0; I < Lamps.Num(); ++I) { Lamps[I]->SetIntensity(Bright[I] * (bCard ? 2.2f : 1.f) * FMath::Lerp((I == 0 ? 0.62f : 0.38f) * (1.f - 0.75f * Hush), 1.f, C)); }
	if (bCard) { Floor->SetVisibility(false); }
	Wall->SetVisibility(!bCard);
	if (O > 1.6f && !bEmpty) { CrateAway(); }
	else if (O > 1.25f && Base->GetVisibleFlag()) { CrateShow(false); }
}

ABSShow* ABSShow::Get(const UObject* Context)
{
	UWorld* W = Context ? Context->GetWorld() : nullptr;
	if (!W || W->bIsTearingDown)
	{
		return nullptr;
	}
	for (TActorIterator<ABSShow> It(W); It; ++It)
	{
		return *It;
	}
	FActorSpawnParameters P;
	P.ObjectFlags |= RF_Transient;
	return W->SpawnActor<ABSShow>(ABSShow::StaticClass(), FTransform(FVector(0.f, 0.f, -30000.f)), P);
}

void ABSShow::BeginPlay()
{
	Super::BeginPlay();
	Film = NewObject<UTextureRenderTarget2D>(this);
	Film->ClearColor = FLinearColor::Black;
	Film->InitCustomFormat(1440, 720, PF_B8G8R8A8, false);
	Film->UpdateResourceImmediate(true);
	Camera->TextureTarget = Film;
	Camera->ShowOnlyComponents.Add(Mesh);
	Camera->ShowOnlyComponents.Add(Wall);
	Wall->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")));
	if (UBSAssets* As = UBSAssets::Get(this))
	{
		if (UMaterialInterface* M = As->Material(TEXT("M_Studio")))
		{
			WallPaint = UMaterialInstanceDynamic::Create(M, this);
			Wall->SetMaterial(0, WallPaint);
		}
	}
	Pic = MakeShared<FSlateBrush>();
	Pic->SetResourceObject(Film);
	Pic->ImageSize = FVector2D(1440.f, 720.f);
	Pic->DrawAs = ESlateBrushDrawType::Image;
}

void ABSShow::Put(int32 Item, const FString& Finish, const TArray<FString>& Four)
{
	CrateAway();
	UBSAssets* As = UBSAssets::Get(this);
	if (!As || (Item == Item_ && Finish == Finish_ && Four == Four_) || Item < 0 || Item >= BSGuns::Num)
	{
		return;
	}
	if (Item != Item_)
	{
		Mesh->SetStaticMesh(As->Mesh(FString(TEXT("TP_")) + BSGuns::List[Item].Key));
		Rest();
		Yaw = Pitch = 0.f;
		Near = NearGoal;
		Pan = PanGoal;
	}
	Item_ = Item;
	Finish_ = Finish;
	Idle = 9.f;
	As->Paint(Mesh, Finish, BSGuns::List[Item].Key);
	Four_ = Four;
	As->Stick(Mesh, Four);
	for (USceneComponent* K : Mesh->GetAttachChildren()) { if (UStaticMeshComponent* Q = Cast<UStaticMeshComponent>(K)) { Camera->ShowOnlyComponents.AddUnique(Q); Q->LightingChannels = Mesh->LightingChannels; Q->MarkRenderStateDirty(); } }
	if (Mesh->GetStaticMesh())
	{
		// the models lie the way a hand holds them; this turns each one side on
		struct FLie { FQuat Q = FQuat::Identity; FVector Mid = FVector::ZeroVector, Half = FVector(20.f); };
		static TMap<FString, FLie> All;
		if (!All.Num())
		{
			FString Text;
			TSharedPtr<FJsonObject> J;
			All.Add(FString(), FLie());
			if (FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / TEXT("Data/poses.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) && J.IsValid())
			{
				for (const auto& P : J->Values)
				{
					const TArray<TSharedPtr<FJsonValue>>& A = P.Value->AsArray();
					if (A.Num() >= 10)
					{
						FLie& L = All.Add(FString(P.Key));
						L.Q = FQuat(A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber(), A[3]->AsNumber()).GetNormalized();
						L.Mid = FVector(A[4]->AsNumber(), A[5]->AsNumber(), A[6]->AsNumber());
						L.Half = FVector(A[7]->AsNumber(), A[8]->AsNumber(), A[9]->AsNumber());
					}
				}
			}
		}
		const FLie* Q = All.Find(BSGuns::List[Item].Key);
		const FLie Use = Q ? *Q : FLie();
		Pose = Use.Q;
		Middle = Use.Mid;
		Half = Use.Half;
	}
}

void ABSShow::Turn(const FVector2D& By)
{
	if (bCrate) { return; }
	Yaw -= float(By.X) * 0.45f;
	YawV = -float(By.X) * 0.45f * 60.f;
	Pitch = FMath::Clamp(Pitch + float(By.Y) * 0.35f, -85.f, 85.f);
	Idle = 0.f;
	bTouched = true;
}

/** Half the width of the picture, in cm at the weapon, with nothing zoomed. */
float ABSShow::Reach() const
{
	return FMath::Max(Half.Y * 1.14f, Half.Z * 1.6f * Aspect);
}

void ABSShow::Zoom(float By, const FVector2D& At)
{
	if (bCrate) { return; }
	const float Was = NearGoal;
	NearGoal = FMath::Clamp(NearGoal * (1.f - By * 0.13f), 0.22f, 1.15f);
	PanGoal += FVector2D(At.X, -At.Y / Aspect) * Reach() * (Was - NearGoal);
	Slide(FVector2D::ZeroVector);
}

void ABSShow::Slide(const FVector2D& By)
{
	const float Room = FMath::Clamp(1.1f - NearGoal, 0.f, 1.f);
	PanGoal += FVector2D(-By.X, By.Y) * Reach() * NearGoal * 2.f / FMath::Max(1, Px_.X);
	PanGoal.X = FMath::Clamp(PanGoal.X, -Half.Y * Room * 1.2f, Half.Y * Room * 1.2f);
	PanGoal.Y = FMath::Clamp(PanGoal.Y, -Half.Z * Room * 1.6f, Half.Z * Room * 1.6f);
	Idle = 0.f;
	bTouched = true;
}

void ABSShow::Rest()
{
	bTouched = false;
	YawV = 0.f;
	NearGoal = 1.f;
	PanGoal = FVector2D::ZeroVector;
	Idle = 9.f;
}

void ABSShow::Sit()
{
	bCard = bTouched = true;
	Rest();
	bTouched = true;
	Yaw = 14.f; Pitch = 5.f; YawV = 0.f; Idle = 0.f;
	Near = NearGoal = 0.98f;
	Pan = PanGoal;
	Frame(FIntPoint(1280, 640));
	Look();
}

bool ABSShow::Photo(const FString& File)
{
	if (!Film || !Mesh->GetStaticMesh()) { return false; }
	TArray<FColor> C;
	TArray<FLinearColor> Z;
	if (!Film->GameThread_GetRenderTargetResource()->ReadPixels(C)) { return false; }
	// how far away everything is tells what is weapon and what is nothing
	UTextureRenderTarget2D* Deep = NewObject<UTextureRenderTarget2D>(this);
	Deep->InitCustomFormat(Px_.X, Px_.Y, PF_FloatRGBA, true);
	Deep->UpdateResourceImmediate(true);
	const ESceneCaptureSource Was = Camera->CaptureSource;
	Camera->TextureTarget = Deep;
	Camera->CaptureSource = ESceneCaptureSource::SCS_SceneDepth;
	Camera->CaptureScene();
	FReadSurfaceDataFlags How(RCM_MinMax);
	const bool bGot = Deep->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Z, How);
	Camera->TextureTarget = Film;
	Camera->CaptureSource = Was;
	if (!bGot || Z.Num() != C.Num() || Px_.X != 1280 || Px_.Y != 640) { return false; }
	TArray<FColor> Out;
	Out.SetNum(640 * 320);
	for (int32 Y = 0; Y < 320; ++Y)
	{
		for (int32 X = 0; X < 640; ++X)
		{
			float R = 0.f, G = 0.f, B = 0.f, A = 0.f;
			for (int32 K = 0; K < 4; ++K)
			{
				const int32 I = (Y * 2 + K / 2) * 1280 + X * 2 + K % 2;
				const float On = Z[I].R > 1.f && Z[I].R < 5000.f ? 1.f : 0.f;
				R += C[I].R * On; G += C[I].G * On; B += C[I].B * On; A += On;
			}
			const float D = FMath::Max(1.f, A);
			Out[Y * 640 + X] = FColor(uint8(R / D), uint8(G / D), uint8(B / D), uint8(A * 63.75f));
		}
	}
	TArray64<uint8> Png;
	FImageUtils::PNGCompressImageArray(640, 320, Out, Png);
	return FFileHelper::SaveArrayToFile(Png, *File);
}

void ABSShow::Frame(const FIntPoint& Px)
{
	// a size of its own for every place it hangs, never more than it needs
	const FIntPoint P(FMath::Clamp((Px.X + 7) / 8 * 8, 64, 2560), FMath::Clamp((Px.Y + 7) / 8 * 8, 64, 1440));
	if (Film && P != Px_)
	{
		Px_ = P;
		Film->ResizeTarget(P.X, P.Y);
		Pic->ImageSize = FVector2D(P);
	}
	Aspect = float(Px_.X) / Px_.Y;
}

void ABSShow::Tick(float Dt)
{
	Super::Tick(Dt);
	Seen -= Dt;
	const bool bOn = Seen > 0.f && (Mesh->GetStaticMesh() || bCrate);
	for (URectLightComponent* R : Lamps)
	{
		if (R->GetVisibleFlag() != bOn)
		{
			R->SetVisibility(bOn);
		}
	}
	if (!bOn)
	{
		return;
	}
	Idle += Dt;
	// let go of it and it runs on a little
	if (Idle > 0.03f) { Yaw += YawV * Dt; YawV *= FMath::Exp(-Dt * 4.5f); }
	Near = FMath::FInterpTo(Near, NearGoal, Dt, 10.f);
	Now = FMath::Lerp(Now, Goal, 1.f - FMath::Exp(-Dt * 6.f));
	Pan += (PanGoal - Pan) * (1.f - FMath::Exp(-Dt * 12.f));
	if (bCrate)
	{
		CrateTick(FMath::Min(Dt, 0.05f));
		if (bCrate)
		{
			if (WallPaint) { WallPaint->SetVectorParameterValue(TEXT("Tint"), Now.Desaturate(0.55f) * 1.35f * CrSoft((CrT - CrEnd) / 0.6f)); }
			Camera->CaptureScene();
			return;
		}
	}
	if (!bTouched)
	{
		// until someone takes hold of it, it swings slowly from side to side, never quite edge on
		Yaw = FMath::FInterpTo(FRotator::NormalizeAxis(Yaw), FMath::Sin(float(GetWorld()->GetRealTimeSeconds()) * 0.5f) * 38.f, Dt, 1.6f);
		Pitch = FMath::FInterpTo(Pitch, FMath::Sin(float(GetWorld()->GetRealTimeSeconds()) * 0.33f) * 9.f, Dt, 1.6f);
	}
	const FQuat Q = FRotator(0.f, Yaw, 0.f).Quaternion();
	const FQuat Tilt = FRotator(Pitch, 0.f, 0.f).Quaternion() * Q * Pose;
	Mesh->SetRelativeLocationAndRotation(Tilt.RotateVector(-Middle), Tilt);
	const float T = FMath::Tan(FMath::DegreesToRadians(12.f)), D = Reach() * Near / T;
	const bool bWhole = Aspect > 1.5f && Px_.Y > 700; // over the whole screen the name stands below it
	const FVector Off(0.f, Pan.X, Pan.Y + (bWhole ? -float(Half.Y) * 0.09f * Near : 0.f));
	Camera->SetRelativeLocation(FVector(-D * (bWhole ? 1.18f : 1.f), 0.f, 0.f) + Off);
	Wall->SetVisibility(!bCard);
	const float Back = 160.f, Wide = (D * (bWhole ? 1.18f : 1.f) + Back) * T * 2.f;
	Wall->SetRelativeLocation(FVector(Back, 0.f, 0.f) + Off);
	Wall->SetRelativeScale3D(FVector(Wide * 1.04f / 100.f, Wide * 1.04f / Aspect / 100.f, 1.f));
	if (WallPaint) { WallPaint->SetVectorParameterValue(TEXT("Tint"), Now.Desaturate(0.55f) * 1.35f); }
	Camera->CaptureScene();
}
