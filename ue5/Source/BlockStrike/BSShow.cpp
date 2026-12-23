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
	Mesh->SetLightingChannels(false, true, false); // the sun of the map doesn't reach in here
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
	Camera->ShowFlags.SetSkyLighting(false);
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
	P.AutoExposureBias = 0.f;
	P.bOverride_VignetteIntensity = true;
	P.VignetteIntensity = 0.f;
	P.bOverride_LocalExposureHighlightContrastScale = true;
	P.LocalExposureHighlightContrastScale = 1.f;
	P.bOverride_LocalExposureShadowContrastScale = true;
	P.LocalExposureShadowContrastScale = 1.f;
	// key from above and the left, two long strips for the edges, one low fill
	struct FLamp { FVector At; float W, H, I; FLinearColor C; };
	const FLamp L[] = {
		{ FVector(-90.f, -90.f, 120.f), 110.f, 70.f, 5.f, FLinearColor(1.f, 0.95f, 0.88f) },
		{ FVector(60.f, 0.f, 130.f), 220.f, 26.f, 6.f, FLinearColor(0.86f, 0.93f, 1.f) },
		{ FVector(-120.f, 110.f, 10.f), 60.f, 130.f, 3.2f, FLinearColor(0.75f, 0.86f, 1.f) },
		{ FVector(-90.f, 0.f, -110.f), 200.f, 60.f, 2.f, FLinearColor(1.f, 0.85f, 0.68f) } };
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
		Near = 1.f;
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
		// what the frame has to hold: the length across it, or the height at twice its share
		Size = FMath::Max(Use.Half.Y, Use.Half.Z * 2.f);
	}
}

void ABSShow::Turn(const FVector2D& By)
{
	Yaw -= float(By.X) * 0.45f;
	Pitch = FMath::Clamp(Pitch + float(By.Y) * 0.35f, -70.f, 70.f);
	Idle = 0.f;
}

void ABSShow::Zoom(float By)
{
	Near = FMath::Clamp(Near * (1.f - By * 0.1f), 0.4f, 1.2f);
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
	if (Idle > 2.5f)
	{
		// left alone it swings slowly from side to side, never quite edge on
		Yaw = FMath::FInterpTo(FRotator::NormalizeAxis(Yaw), FMath::Sin(float(GetWorld()->GetRealTimeSeconds()) * 0.5f) * 38.f, Dt, 1.6f);
		Pitch = FMath::FInterpTo(Pitch, FMath::Sin(float(GetWorld()->GetRealTimeSeconds()) * 0.33f) * 9.f, Dt, 1.6f);
	}
	const FQuat Q = FRotator(0.f, Yaw, 0.f).Quaternion();
	const FQuat Tilt = FRotator(Pitch, 0.f, 0.f).Quaternion() * Q * Pose;
	Mesh->SetRelativeLocationAndRotation(Tilt.RotateVector(-Middle), Tilt);
	const float D = Size * 1.12f * Near / FMath::Tan(FMath::DegreesToRadians(12.f));
	Camera->SetRelativeLocation(FVector(-D, 0.f, 0.f));
	Camera->CaptureScene();
}
