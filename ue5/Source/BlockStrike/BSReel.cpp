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
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/ExponentialHeightFog.h"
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
	/** A value that changes: [when, how much] pairs, straight lines between them. */
	float Along(const TArray<double>& L, float T, float Else)
	{
		if (L.Num() < 2) { return Else; }
		if (T <= L[0]) { return float(L[1]); }
		for (int32 I = 0; I + 3 < L.Num(); I += 2) { if (T < L[I + 2]) { return float(FMath::Lerp(L[I + 1], L[I + 3], (T - L[I]) / FMath::Max(1e-4, L[I + 2] - L[I]))); } }
		return float(L[L.Num() - 1]);
	}
	FRotator Turn3(const FJsonObject& O, const TCHAR* K) { const TArray<double> L = List(O, K); return L.Num() == 3 ? FRotator(L[0], L[1], L[2]) : FRotator::ZeroRotator; }
	struct FThing { TWeakObjectPtr<AActor> A; TWeakObjectPtr<USceneComponent> C; TSharedPtr<FJsonObject> Do; float Full = 0.f; };
	struct FReel
	{
		TArray<TSharedPtr<FJsonObject>> Shots;
		TArray<FActor_> Cast;
		TArray<TWeakObjectPtr<AActor>> Props;
		TWeakObjectPtr<UPointLightComponent> Led;
		TArray<FThing> Things, Lamps;
		bool bDark = false;
		FVector Off = FVector::ZeroVector;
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
		for (TArray<FThing>* L : { &Reel.Things, &Reel.Lamps }) { for (FThing& X : *L) { if (X.A.IsValid()) { X.A->Destroy(); } } L->Reset(); }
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
				A.Man->bBare = A.Do->HasField(TEXT("bare"));
				A.M.Team = uint8(Num(*A.Do, TEXT("team"), 0)); A.M.Held = uint8(Num(*A.Do, TEXT("gun"), 0));
				A.Last = Spot(*A.Do, TEXT("at"), FVector::ZeroVector);
				A.Do->TryGetStringField(TEXT("skin"), A.M.Finish);
			}
		}
		if (S->HasField(TEXT("dark")) && !Reel.bDark && Gs->Built)
		{
			// an empty black studio: the map, its sky and its light are put away for the rest of the film
			Reel.bDark = true;
			TInlineComponentArray<USceneComponent*> All(Gs->Built);
			for (USceneComponent* C : All) { if (!C->GetName().StartsWith(TEXT("Look"))) { C->SetVisibility(false, true); } }
			for (TActorIterator<AActor> It(GetWorld()); It; ++It)
			{
				TInlineComponentArray<ULightComponentBase*> Li(*It);
				for (ULightComponentBase* C : Li) { if (!It->IsA<ABSFx>() && !It->IsA<ABSPuppet>()) { C->SetVisibility(false); } }
			}
		}
		const TArray<TSharedPtr<FJsonValue>>* More = nullptr;
		if (S->TryGetArrayField(TEXT("lights"), More))
		{
			for (const TSharedPtr<FJsonValue>& X : *More)
			{
				FThing& L = Reel.Lamps.AddDefaulted_GetRef();
				L.Do = X->AsObject();
				AActor* A = GetWorld()->SpawnActor<AActor>();
				const bool bSpot = L.Do->HasField(TEXT("cone"));
				ULocalLightComponent* C = bSpot ? static_cast<ULocalLightComponent*>(NewObject<USpotLightComponent>(A)) : static_cast<ULocalLightComponent*>(NewObject<URectLightComponent>(A));
				A->SetRootComponent(C);
				C->SetMobility(EComponentMobility::Movable);
				if (USpotLightComponent* Sl = Cast<USpotLightComponent>(C)) { Sl->OuterConeAngle = float(Num(*L.Do, TEXT("cone"), 30)); Sl->InnerConeAngle = Sl->OuterConeAngle * 0.6f; Sl->SourceRadius = float(Num(*L.Do, TEXT("src"), 4)); }
				if (URectLightComponent* Rl = Cast<URectLightComponent>(C)) { Rl->SourceWidth = float(Num(*L.Do, TEXT("w"), 60)); Rl->SourceHeight = float(Num(*L.Do, TEXT("h"), 60)); Rl->BarnDoorAngle = 88.f; }
				C->IntensityUnits = ELightUnits::Candelas;
				L.Full = float(Num(*L.Do, TEXT("cd"), 20));
				const TArray<double> Co = List(*L.Do, TEXT("col"));
				C->LightColor = (Co.Num() == 3 ? FLinearColor(Co[0], Co[1], Co[2]) : FLinearColor::White).ToFColor(true);
				C->AttenuationRadius = float(Num(*L.Do, TEXT("reach"), 900));
				C->VolumetricScatteringIntensity = float(Num(*L.Do, TEXT("air"), 1));
				C->SetCastShadows(Num(*L.Do, TEXT("shadow"), 1) > 0);
				C->RegisterComponent();
				L.A = A; L.C = C;
			}
		}
		if (S->HasField(TEXT("haze")))
		{
			AExponentialHeightFog* F = GetWorld()->SpawnActor<AExponentialHeightFog>();
			UExponentialHeightFogComponent* C = F->GetComponent();
			C->SetMobility(EComponentMobility::Movable);
			C->SetFogDensity(float(Num(*S, TEXT("haze"), 0.05))); C->SetFogHeightFalloff(0.02f); C->SetFogInscatteringColor(FLinearColor::Black);
			C->SetVolumetricFog(true); C->SetVolumetricFogDistance(3500.f); C->SetVolumetricFogExtinctionScale(float(Num(*S, TEXT("hazeK"), 1))); C->SetVolumetricFogScatteringDistribution(0.35f);
			Reel.Props.Add(F);
		}
		if (S->TryGetArrayField(TEXT("things"), More))
		{
			for (const TSharedPtr<FJsonValue>& X : *More)
			{
				FThing& L = Reel.Things.AddDefaulted_GetRef();
				L.Do = X->AsObject();
				FString N, Mat, Skin;
				L.Do->TryGetStringField(TEXT("mesh"), N); L.Do->TryGetStringField(TEXT("mat"), Mat); L.Do->TryGetStringField(TEXT("skin"), Skin);
				AStaticMeshActor* A = GetWorld()->SpawnActor<AStaticMeshActor>();
				A->SetMobility(EComponentMobility::Movable);
				UStaticMeshComponent* C = A->GetStaticMeshComponent();
				C->SetStaticMesh(N == TEXT("plane") ? LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")) : As->Mesh(N));
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				if (!Mat.IsEmpty()) { if (UMaterialInterface* M = As->Material(Mat)) { for (int32 I = 0; I < C->GetNumMaterials(); ++I) { C->SetMaterial(I, M); } } }
				if (!Skin.IsEmpty()) { As->Paint(C, Skin, N.RightChop(3)); }
				A->SetActorScale3D(FVector(Num(*L.Do, TEXT("scale"), 1)));
				L.A = A;
				if (!C->GetStaticMesh()) { UE_LOG(LogTemp, Display, TEXT("Block Strike: reel has no mesh %s"), *N); }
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
		if (T >= DieAt && !A.M.bDead && Fx && !Reel.bDark) { Fx->Blood(P + FVector(0.f, 0.f, 135.f), FVector(-1.f, 0.f, 0.1f), false); }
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
	if (Out <= 0.f || T < 0.f)
	{
		// a shot of a face is written around the first man's head, wherever his pose has put it
		Reel.Off = FVector::ZeroVector;
		if (S->HasField(TEXT("head")) && Reel.Cast.Num() && Reel.Cast[0].Man.IsValid())
		{
			if (const USkeletalMeshComponent* Sk = Reel.Cast[0].Man->FindComponentByClass<USkeletalMeshComponent>()) { Reel.Off = Sk->GetSocketLocation(TEXT("Head")) - (Spot(*Reel.Cast[0].Do, TEXT("at"), FVector::ZeroVector) + FVector(0.f, 0.f, 160.f)); }
		}
	}
	for (FThing& L : Reel.Lamps)
	{
		ULocalLightComponent* C = Cast<ULocalLightComponent>(L.C.Get());
		if (!C) { continue; }
		const FVector P0 = Spot(*L.Do, TEXT("at"), FVector::ZeroVector), P1 = Spot(*L.Do, TEXT("to"), P0), A0 = Spot(*L.Do, TEXT("aim"), FVector::ZeroVector), A1 = Spot(*L.Do, TEXT("aimTo"), A0);
		const float K = FMath::Clamp(Len > 0.f ? Out / Len : 0.f, 0.f, 1.f);
		const FVector P = FMath::Lerp(P0, P1, K);
		L.A->SetActorLocationAndRotation(P + Reel.Off, (FMath::Lerp(A0, A1, K) - P).Rotation());
		float B = Along(List(*L.Do, TEXT("keys")), T, 1.f);
		for (const double F : List(*L.Do, TEXT("flash"))) { B += T >= F ? FMath::Exp(-(T - F) * float(Num(*L.Do, TEXT("die"), 30))) : 0.f; }
		C->SetIntensity(L.Full * FMath::Max(0.f, B));
	}
	for (FThing& X : Reel.Things)
	{
		if (!X.A.IsValid()) { continue; }
		const FVector P0 = Spot(*X.Do, TEXT("at"), FVector::ZeroVector), P1 = Spot(*X.Do, TEXT("to"), P0), Sp3 = Spot(*X.Do, TEXT("v"), FVector::ZeroVector);
		const float K = FMath::Clamp(Len > 0.f ? Out / Len : 0.f, 0.f, 1.f), G = float(Num(*X.Do, TEXT("g"), 0)) * 100.f;
		const FRotator R0 = Turn3(*X.Do, TEXT("rot")), W = Turn3(*X.Do, TEXT("spin"));
		FQuat Q3 = FRotator(W.Pitch * T, W.Yaw * T, W.Roll * T).Quaternion() * R0.Quaternion();
		FVector Mid = FVector::ZeroVector;
		if (const AStaticMeshActor* Sa = Cast<AStaticMeshActor>(X.A.Get()); Sa && X.Do->HasField(TEXT("mid")) && Sa->GetStaticMeshComponent()->GetStaticMesh())
		{
			// about its own middle; a weapon lies in the hand's space, so it is turned to point along x with its top up first
			FString N;
			X.Do->TryGetStringField(TEXT("mesh"), N);
			if (N.StartsWith(TEXT("TP_"))) { Q3 = Q3 * FRotationMatrix::MakeFromXZ(FVector(0.008f, 0.565f, 0.825f), FVector(0.012f, 0.825f, -0.566f)).ToQuat().Inverse(); }
			Mid = Q3.RotateVector(Sa->GetStaticMeshComponent()->GetStaticMesh()->GetBounds().Origin * Sa->GetActorScale3D());
		}
		X.A->SetActorLocationAndRotation(FMath::Lerp(P0, P1, K) + Sp3 * T - FVector(0.f, 0.f, 0.5f * G * T * T) - Mid, Q3);
	}
	// the camera: from one place to another, looking from one point to another, with a little life in the hand
	const float Q = Len > 0.f ? FMath::Clamp(Out / Len, 0.f, 1.f) : 0.f, Ease = FMath::Lerp(Q, FMath::InterpEaseOut(0.f, 1.f, Q, 2.f), float(Num(*S, TEXT("ease"), 0)));
	const FVector C0 = Spot(*S, TEXT("cam"), FVector::ZeroVector) + Reel.Off, C1 = Spot(*S, TEXT("camTo"), C0 - Reel.Off) + Reel.Off, L0 = Spot(*S, TEXT("look"), FVector::ZeroVector) + Reel.Off, L1 = Spot(*S, TEXT("lookTo"), L0 - Reel.Off) + Reel.Off;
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
	const FVector F0 = Spot(*S, TEXT("focus"), L0 - Reel.Off) + Reel.Off, F1 = Spot(*S, TEXT("focusTo"), F0 - Reel.Off) + Reel.Off;
	Pp.bOverride_DepthOfFieldFocalDistance = Pp.bOverride_DepthOfFieldFstop = Pp.bOverride_DepthOfFieldSensorWidth = Pp.bOverride_MotionBlurAmount = Pp.bOverride_MotionBlurMax = Pp.bOverride_MotionBlurTargetFPS = Pp.bOverride_BloomIntensity = true;
	Pp.DepthOfFieldFocalDistance = float(FVector::Dist(Eye, FMath::Lerp(F0, F1, Ease)));
	Pp.DepthOfFieldFstop = float(Num(*S, TEXT("fstop"), 2.0));
	Pp.DepthOfFieldSensorWidth = 36.f;
	Pp.MotionBlurAmount = float(Num(*S, TEXT("blur"), 0.5)); Pp.MotionBlurMax = 6.f; Pp.MotionBlurTargetFPS = 0;
	Pp.BloomIntensity = float(Num(*S, TEXT("bloom"), 0.7));
	if (Reel.bDark)
	{
		// nothing adjusts itself: what is dark stays dark
		Pp.bOverride_AutoExposureMinBrightness = Pp.bOverride_AutoExposureMaxBrightness = Pp.bOverride_AutoExposureBias = Pp.bOverride_LocalExposureShadowContrastScale = Pp.bOverride_LocalExposureHighlightContrastScale = Pp.bOverride_VignetteIntensity = Pp.bOverride_FilmGrainIntensity = true;
		Pp.AutoExposureMinBrightness = Pp.AutoExposureMaxBrightness = float(Num(*S, TEXT("ev"), 0)); Pp.AutoExposureBias = 0.f;
		Pp.LocalExposureShadowContrastScale = Pp.LocalExposureHighlightContrastScale = 1.f; Pp.VignetteIntensity = 0.f; Pp.FilmGrainIntensity = 0.f;
	}
	if (Reel.T >= 0.f)
	{
		++Reel.Frame;
		FScreenshotRequest::RequestScreenshot(FString(), false, false);
	}
}
