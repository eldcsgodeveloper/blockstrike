#include "BSGame.h"
#include "BSAnim.h"
#include "BSAssets.h"
#include "BSCharacter.h"
#include "BSFx.h"
#include "BSGuns.h"
#include "BSKillCam.h"
#include "BSRig.h"
#include "BSWorld.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "HAL/FileManager.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UnrealClient.h"

/*
 * Films the opening of the game. Content/Data/reel.json is the script: every shot has a camera, stand-ins that run,
 * shoot and fall, and a speed. Pictures are taken one by one at sixty a second of film, however long each takes to draw,
 * and end up in Saved/Shots/reel_<shot>.mjpg. Tests only: "dunes-reel" on the tour.
 */

namespace
{
	double Num(const FJsonObject& O, const TCHAR* K, double Else) { double V = Else; O.TryGetNumberField(FString(K), V); return V; }
	/** [x, height, z] in metres, as everywhere in the map files. */
	FVector Spot(const FJsonObject& O, const TCHAR* K, const FVector& Else)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		return O.TryGetArrayField(FString(K), A) && A->Num() == 3 ? FVector((*A)[0]->AsNumber(), (*A)[2]->AsNumber(), (*A)[1]->AsNumber()) * 100.0 : Else;
	}
	TArray<double> List(const FJsonObject& O, const TCHAR* K)
	{
		TArray<double> L;
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (O.TryGetArrayField(FString(K), A)) { for (const TSharedPtr<FJsonValue>& V : *A) { L.Add(V->AsNumber()); } }
		return L;
	}
	struct FActor_
	{
		TWeakObjectPtr<ABSPuppet> Man;
		TSharedPtr<FJsonObject> Do;
		FBSMan M;
		FVector Last = FVector::ZeroVector;
		int32 Fired = 0;
	};
	struct FReel
	{
		TArray<TSharedPtr<FJsonObject>> Shots;
		TArray<FActor_> Cast;
		TArray<TWeakObjectPtr<AActor>> Props;
		TWeakObjectPtr<UPointLightComponent> Led;
		TArray<uint8> Film;
		TArray<double> Hits;
		int32 K = -1, Frame = 0, Took = 0;
		float T = 0.f, Wait = 0.f;
		bool bGo = false;
	} Reel;
}

void ABSPlayerController::TickReel(float Dt)
{
	constexpr float Rate = 60.f;
	UBSAssets* As = UBSAssets::Get(this);
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	UGameViewportClient* V = GetWorld()->GetGameViewport();
	if (!As || !Gs || !Gs->Map().IsValid() || !V) { return; }
	Reel.Wait += float(FApp::GetDeltaTime());
	if (Reel.Wait < 9.f) { return; }
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
	{
		It->Health = 100.f; It->SetActorHiddenInGame(true); It->SetActorEnableCollision(false); It->SetActorTickEnabled(false);
		if (AController* C = It->GetController(); C && C != this) { C->SetActorTickEnabled(false); }
	}
	if (AHUD* H = GetHUD()) { H->bShowHUD = false; }
	if (!Reel.bGo)
	{
		Reel.bGo = true;
		FString Text;
		TSharedPtr<FJsonObject> Root;
		if (FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / TEXT("Data/reel.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) && Root.IsValid())
		{
			for (const TSharedPtr<FJsonValue>& S : Root->GetArrayField(TEXT("shots"))) { if (Num(*S->AsObject(), TEXT("skip"), 0) < 1) { Reel.Shots.Add(S->AsObject()); } }
		}
		ConsoleCommand(TEXT("r.SetRes 1920x1080w"));
		ConsoleCommand(TEXT("r.MotionBlurQuality 4"));
		ConsoleCommand(TEXT("r.DepthOfFieldQuality 4"));
		ConsoleCommand(TEXT("r.ScreenPercentage 100"));
		FApp::SetUseFixedTimeStep(true);
		FApp::SetFixedDeltaTime(1.0 / Rate);
		GEngine->bUseFixedFrameRate = true; GEngine->FixedFrameRate = Rate;
		ConsoleCommand(TEXT("t.OverrideFPS 60"));
		if (!Lens) { Lens = GetWorld()->SpawnActor<ACameraActor>(); Lens->GetCameraComponent()->bConstrainAspectRatio = false; }
		SetViewTarget(Lens);
		V->OnScreenshotCaptured().Clear();
		V->OnScreenshotCaptured().AddWeakLambda(this, [](int32 W, int32 H, const TArray<FColor>& Px)
		{
			IImageWrapperModule& Mod = FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
			const TSharedPtr<IImageWrapper> J = Mod.CreateImageWrapper(EImageFormat::JPEG);
			if (J.IsValid() && J->SetRaw(Px.GetData(), Px.Num() * sizeof(FColor), W, H, ERGBFormat::BGRA, 8)) { const TArray64<uint8> D = J->GetCompressed(93); Reel.Film.Append(D.GetData(), int32(D.Num())); ++Reel.Took; }
			if (Reel.Took == 1) { UE_LOG(LogTemp, Display, TEXT("Block Strike: reel picture %d x %d"), W, H); }
		});
		UE_LOG(LogTemp, Display, TEXT("Block Strike: reel, %d shots"), Reel.Shots.Num());
	}
	ABSFx* Fx = ABSFx::Get(this);
	auto Strike = [&]()
	{
		for (FActor_& A : Reel.Cast) { if (A.Man.IsValid()) { A.Man->Destroy(); } }
		for (TWeakObjectPtr<AActor>& P : Reel.Props) { if (P.IsValid()) { P->Destroy(); } }
		Reel.Cast.Reset(); Reel.Props.Reset(); Reel.Led = nullptr;
	};
	const FJsonObject* S = Reel.Shots.IsValidIndex(Reel.K) ? Reel.Shots[Reel.K].Get() : nullptr;
	if (!S || Reel.Frame > FMath::RoundToInt32(Num(*S, TEXT("len"), 1) * Rate) + 1)
	{
		if (S)
		{
			FString Name = TEXT("x");
			S->TryGetStringField(TEXT("name"), Name);
			FFileHelper::SaveArrayToFile(Reel.Film, *(FPaths::ProjectSavedDir() / TEXT("Shots") / FString::Printf(TEXT("reel_%s.mjpg"), *Name)));
			UE_LOG(LogTemp, Display, TEXT("Block Strike: reel shot %s, %d pictures, %.1f MB"), *Name, Reel.Took, Reel.Film.Num() / 1048576.0);
		}
		Strike();
		Reel.Film.Reset(); Reel.Took = Reel.Frame = 0;
		if (!Reel.Shots.IsValidIndex(++Reel.K))
		{
			V->OnScreenshotCaptured().Clear();
			FApp::SetUseFixedTimeStep(false);
			GEngine->bUseFixedFrameRate = false;
			ConsoleCommand(TEXT("t.OverrideFPS 0"));
			UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
			NextOnTour();
			return;
		}
		S = Reel.Shots[Reel.K].Get();
		Reel.T = -float(Num(*S, TEXT("warm"), 1.5));
		Reel.Hits = List(*S, TEXT("hits"));
		const TArray<TSharedPtr<FJsonValue>>* Men = nullptr;
		if (S->TryGetArrayField(TEXT("men"), Men))
		{
			for (const TSharedPtr<FJsonValue>& X : *Men)
			{
				FActor_& A = Reel.Cast.AddDefaulted_GetRef();
				A.Do = X->AsObject();
				A.Man = GetWorld()->SpawnActor<ABSPuppet>();
				A.M.Team = uint8(Num(*A.Do, TEXT("team"), 0)); A.M.Held = uint8(Num(*A.Do, TEXT("gun"), 0));
				A.Last = Spot(*A.Do, TEXT("at"), FVector::ZeroVector);
				A.Do->TryGetStringField(TEXT("skin"), A.M.Finish);
			}
		}
		if (S->HasField(TEXT("bomb")))
		{
			AStaticMeshActor* B = GetWorld()->SpawnActor<AStaticMeshActor>();
			B->SetMobility(EComponentMobility::Movable);
			B->GetStaticMeshComponent()->SetStaticMesh(As->Mesh(TEXT("P_charge")));
			B->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			B->SetActorLocationAndRotation(Spot(*S, TEXT("bomb"), FVector::ZeroVector), FRotator(0.f, Num(*S, TEXT("bombYaw"), 0), 0.f));
			UPointLightComponent* L = NewObject<UPointLightComponent>(B);
			L->SetupAttachment(B->GetRootComponent());
			L->RegisterComponent();
			L->SetRelativeLocation(FVector(0.f, 0.f, 24.f));
			L->SetLightColor(FLinearColor(1.f, 0.05f, 0.02f)); L->SetIntensityUnits(ELightUnits::Lumens); L->SetIntensity(0.f); L->SetAttenuationRadius(300.f);
			Reel.Led = L;
			Reel.Props.Add(B);
		}
	}
	// how fast the world moves: a list of [film second, speed] pairs, one after the other
	const float Out = Reel.Frame / Rate, Len = float(Num(*S, TEXT("len"), 1));
	const TArray<double> Sp = List(*S, TEXT("speed"));
	float Pace = Sp.Num() > 1 ? float(Sp[1]) : 1.f;
	for (int32 I = 0; I + 3 < Sp.Num(); I += 2)
	{
		if (Out >= Sp[I]) { Pace = float(FMath::Lerp(Sp[I + 1], Sp[I + 3], FMath::SmoothStep(Sp[I], Sp[I + 2], double(Out)))); }
	}
	UGameplayStatics::SetGlobalTimeDilation(this, Reel.T < 0.f ? 1.f : FMath::Max(Pace, 0.01f));
	Reel.T += Dt;
	if (Reel.Frame == 10) { UE_LOG(LogTemp, Display, TEXT("Block Strike: reel step %.4f at pace %.2f"), Dt, Pace); }
	const float T = Reel.T;
	for (FActor_& A : Reel.Cast)
	{
		if (!A.Man.IsValid()) { continue; }
		const FJsonObject& D = *A.Do;
		// he stands, then runs from "at" to "to" from "go" on, at "run" metres a second
		const FVector From = Spot(D, TEXT("at"), FVector::ZeroVector), To = Spot(D, TEXT("to"), From);
		const float Go = float(Num(D, TEXT("go"), -9)), Dist = float(FVector::Dist(From, To)), DieAt = float(Num(D, TEXT("dieAt"), 99)), Walked = FMath::Clamp((FMath::Min(T, DieAt) - Go) * float(Num(D, TEXT("run"), 5)) * 100.f, 0.f, Dist);
		const FVector P = Dist > 1.f ? FMath::Lerp(From, To, Walked / Dist) : From;
		const float Yaw0 = float(Num(D, TEXT("yaw"), 0)), Yaw1 = float(Num(D, TEXT("yawTo"), Yaw0)), TurnAt = float(Num(D, TEXT("turnAt"), 0)), Turn = FMath::SmoothStep(TurnAt, TurnAt + float(Num(D, TEXT("turnFor"), 0.35)), T);
		const float P0 = float(Num(D, TEXT("pitch"), 0)), P1 = float(Num(D, TEXT("pitchTo"), P0));
		A.M.P = P;
		A.M.Look = FRotator(FMath::Lerp(P0, P1, Turn), Yaw0 + FRotator::NormalizeAxis(Yaw1 - Yaw0) * Turn, 0.f);
		A.M.bCrouch = T >= Num(D, TEXT("downAt"), 99) && T < Num(D, TEXT("upAt"), 99);
		A.M.bReload = T >= Num(D, TEXT("reloadAt"), 99);
		A.M.bBusy = T >= Num(D, TEXT("busyAt"), 99) && T < Num(D, TEXT("freeAt"), 99);
		if (T >= DieAt && !A.M.bDead && Fx) { Fx->Blood(P + FVector(0.f, 0.f, 135.f), FVector(-1.f, 0.f, 0.1f), false); }
		A.M.bDead = T >= DieAt;
		const TArray<double> Fire = List(D, TEXT("fire"));
		int32 N = 0;
		for (const double F : Fire) { N += T >= F ? 1 : 0; }
		A.Man->Set(A.M, Dt > 0.f ? (P - A.Last) / Dt : FVector::ZeroVector, Dt, false);
		if (N > A.Fired)
		{
			A.Fired = N;
			A.M.Shots = uint8(N);
			A.Man->Set(A.M, Dt > 0.f ? (P - A.Last) / Dt : FVector::ZeroVector, 0.f, false);
			const FVector O = A.Man->Camera->GetComponentLocation(), Fw = A.M.Look.Vector();
			FHitResult H;
			if (Fx && GetWorld()->LineTraceSingleByChannel(H, O, O + Fw * 9000.f, ECC_Visibility)) { Fx->Hit(H.ImpactPoint, H.ImpactNormal, uint8(Num(D, TEXT("kind"), 0))); }
			if (Fx) { Fx->Case(O + Fw * 45.f + A.M.Look.RotateVector(FVector(0.f, 12.f, -8.f)), A.M.Look.RotateVector(FVector(FMath::FRandRange(-60.f, 20.f), FMath::FRandRange(180.f, 260.f), FMath::FRandRange(120.f, 200.f))), A.M.Held); }
		}
		A.Last = P;
	}
	// bullets that hit something next to somebody: [when, x, height, z, normal x, normal z, kind] over and over
	while (Reel.Hits.Num() >= 7 && T >= Reel.Hits[0])
	{
		const FVector At(Reel.Hits[1] * 100.0, Reel.Hits[3] * 100.0, Reel.Hits[2] * 100.0), Nm(Reel.Hits[4], Reel.Hits[5], 0.15);
		if (Fx) { Fx->Hit(At, Nm.GetSafeNormal(), uint8(Reel.Hits[6]), float(Num(*S, TEXT("big"), 1.4))); Fx->Tracer(At + Nm.GetSafeNormal() * 1500.f + FVector(0.f, 0.f, 60.f), At); }
		Reel.Hits.RemoveAt(0, 7);
	}
	if (Reel.Led.IsValid())
	{
		const float Every = float(Num(*S, TEXT("beepEvery"), 0.45)), Q = FMath::Fmod(T + 90.f * Every, Every), Off = float(Num(*S, TEXT("beepOff"), 99));
		Reel.Led->SetIntensity(T < Off && Q < FMath::Min(0.12f, Every * 0.5f) ? float(Num(*S, TEXT("led"), 90)) : 0.f);
	}
	// the camera: from one place to another, looking from one point to another, with a little life in the hand
	const float Q = Len > 0.f ? FMath::Clamp(Out / Len, 0.f, 1.f) : 0.f, Ease = FMath::Lerp(Q, FMath::InterpEaseOut(0.f, 1.f, Q, 2.f), float(Num(*S, TEXT("ease"), 0)));
	const FVector C0 = Spot(*S, TEXT("cam"), FVector::ZeroVector), C1 = Spot(*S, TEXT("camTo"), C0), L0 = Spot(*S, TEXT("look"), FVector::ZeroVector), L1 = Spot(*S, TEXT("lookTo"), L0);
	const float Sh = float(Num(*S, TEXT("shake"), 0.4)), W = Reel.K * 7.3f + Out;
	const FVector Eye = FMath::Lerp(C0, C1, Ease) + FVector(FMath::PerlinNoise1D(W * 2.3f), FMath::PerlinNoise1D(W * 2.7f + 40.f), FMath::PerlinNoise1D(W * 3.1f + 80.f)) * 3.f * Sh, At = FMath::Lerp(L0, L1, Ease);
	FRotator Look = (At - Eye).Rotation();
	Look += FRotator(FMath::PerlinNoise1D(W * 5.1f + 9.f), FMath::PerlinNoise1D(W * 4.3f + 19.f), FMath::PerlinNoise1D(W * 3.7f + 29.f)) * Sh;
	Look.Roll += float(Num(*S, TEXT("roll"), 0));
	Lens->SetActorLocationAndRotation(Eye, Look);
	UCameraComponent* Cam = Lens->GetCameraComponent();
	Cam->SetFieldOfView(float(FMath::Lerp(Num(*S, TEXT("fov"), 50), Num(*S, TEXT("fovTo"), Num(*S, TEXT("fov"), 50)), double(Ease))));
	FPostProcessSettings& Pp = Cam->PostProcessSettings;
	Cam->PostProcessBlendWeight = 1.f;
	const FVector F0 = Spot(*S, TEXT("focus"), L0), F1 = Spot(*S, TEXT("focusTo"), F0);
	Pp.bOverride_DepthOfFieldFocalDistance = Pp.bOverride_DepthOfFieldFstop = Pp.bOverride_DepthOfFieldSensorWidth = Pp.bOverride_MotionBlurAmount = Pp.bOverride_MotionBlurMax = Pp.bOverride_MotionBlurTargetFPS = Pp.bOverride_BloomIntensity = true;
	Pp.DepthOfFieldFocalDistance = float(FVector::Dist(Eye, FMath::Lerp(F0, F1, Ease)));
	Pp.DepthOfFieldFstop = float(Num(*S, TEXT("fstop"), 2.0));
	Pp.DepthOfFieldSensorWidth = 36.f;
	Pp.MotionBlurAmount = float(Num(*S, TEXT("blur"), 0.5)); Pp.MotionBlurMax = 6.f; Pp.MotionBlurTargetFPS = 0;
	Pp.BloomIntensity = float(Num(*S, TEXT("bloom"), 0.7));
	if (Reel.T >= 0.f)
	{
		++Reel.Frame;
		FScreenshotRequest::RequestScreenshot(FString(), false, false);
	}
}
