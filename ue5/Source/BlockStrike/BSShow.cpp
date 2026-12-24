#include "BSShow.h"
#include "BSAssets.h"
#include "BSGuns.h"
#include "Components/RectLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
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
	P.AutoExposureBias = -1.1f;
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
		{ FVector(-110.f, -100.f, 110.f), 90.f, 60.f, 9.f, FLinearColor(1.f, 0.95f, 0.88f) }, // key
		{ FVector(50.f, 0.f, 130.f), 240.f, 22.f, 16.f, FLinearColor(0.86f, 0.93f, 1.f) },     // a strip above and behind, along the top edge
		{ FVector(-150.f, 0.f, 70.f), 260.f, 14.f, 5.f, FLinearColor(1.f, 1.f, 1.f) },          // a long thin one in front: the line of light on a barrel
		{ FVector(-120.f, 130.f, 0.f), 40.f, 130.f, 4.f, FLinearColor(0.7f, 0.84f, 1.f) },      // cool from the right
		{ FVector(-70.f, 0.f, -120.f), 220.f, 50.f, 2.5f, FLinearColor(1.f, 0.82f, 0.62f) } };  // warm from below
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
	}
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

void ABSShow::Put(int32 Item, const FString& Finish)
{
	UBSAssets* As = UBSAssets::Get(this);
	if (!As || (Item == Item_ && Finish == Finish_) || Item < 0 || Item >= BSGuns::Num)
	{
		return;
	}
	if (Item != Item_)
	{
		Mesh->SetStaticMesh(As->Mesh(FString(TEXT("TP_")) + BSGuns::List[Item].Key));
		Yaw = 0.f;
		Pitch = 0.f;
		Near = NearGoal = 1.f;
		YawV = 0.f;
	}
	Item_ = Item;
	Finish_ = Finish;
	Idle = 9.f;
	As->Paint(Mesh, Finish, BSGuns::List[Item].Key);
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
	Yaw -= float(By.X) * 0.45f;
	YawV = -float(By.X) * 0.45f * 60.f;
	Pitch = FMath::Clamp(Pitch + float(By.Y) * 0.35f, -70.f, 70.f);
	Idle = 0.f;
}

void ABSShow::Zoom(float By)
{
	NearGoal = FMath::Clamp(NearGoal * (1.f - By * 0.13f), 0.35f, 1.2f);
	Idle = 0.f;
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
	const bool bOn = Seen > 0.f && Mesh->GetStaticMesh();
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
	if (Idle > 2.5f)
	{
		// left alone it swings slowly from side to side, never quite edge on
		Yaw = FMath::FInterpTo(FRotator::NormalizeAxis(Yaw), FMath::Sin(float(GetWorld()->GetRealTimeSeconds()) * 0.5f) * 38.f, Dt, 1.6f);
		Pitch = FMath::FInterpTo(Pitch, FMath::Sin(float(GetWorld()->GetRealTimeSeconds()) * 0.33f) * 9.f, Dt, 1.6f);
	}
	const FQuat Q = FRotator(0.f, Yaw, 0.f).Quaternion();
	const FQuat Tilt = FRotator(Pitch, 0.f, 0.f).Quaternion() * Q * Pose;
	Mesh->SetRelativeLocationAndRotation(Tilt.RotateVector(-Middle), Tilt);
	const float T = FMath::Tan(FMath::DegreesToRadians(12.f)), D = FMath::Max(Half.Y * 1.14f, Half.Z * 1.6f * Aspect) * Near / T;
	const bool bWhole = Aspect > 1.5f && Px_.Y > 700; // over the whole screen the name stands below it
	Camera->SetRelativeLocation(FVector(-D * (bWhole ? 1.18f : 1.f), 0.f, bWhole ? -float(Half.Y) * 0.09f : 0.f));
	const float Back = 160.f, Wide = (D * (bWhole ? 1.18f : 1.f) + Back) * T * 2.f;
	Wall->SetRelativeLocation(FVector(Back, 0.f, bWhole ? -float(Half.Y) * 0.09f : 0.f));
	Wall->SetRelativeScale3D(FVector(Wide * 1.04f / 100.f, Wide * 1.04f / Aspect / 100.f, 1.f));
	if (WallPaint) { WallPaint->SetVectorParameterValue(TEXT("Tint"), Now * 1.8f); }
	Camera->CaptureScene();
}
