#include "BSDemo.h"
#include "BSPlays.h"
#include "BSAssets.h"
#include "BSCharacter.h"
#include "BSFx.h"
#include "BSGame.h"
#include "BSGuns.h"
#include "BSNade.h"
#include "BSProfile.h"
#include "BSRivals.h"
#include "BSWorld.h"
#include "Async/Async.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Misc/Compression.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace
{
	constexpr uint32 Magic = 0x31524353; // SCR1
	constexpr int32 KeepN = 12;
	constexpr float Fuse = 40.f;
	int16 Ang(double A) { return int16(FMath::RoundToInt32(FRotator::NormalizeAxis(A) * 32767.0 / 180.0)); }
	double Deg(int16 A) { return A * 180.0 / 32767.0; }
	int16 Cm(double V) { return int16(FMath::Clamp(V, -32000.0, 32000.0)); }
}

// ---------------------------------------------------------------- the file

/** Both ways. Every number is written as the step from the one before, which packs to a third. */
void FBSDemo::Turn(FArchive& A)
{
	const bool bIn = A.IsLoading();
	auto Num = [&](int32 N, int32 Most) { A << N; if (N < 0 || N > Most) { A.SetError(); N = 0; } return A.IsError() ? 0 : N; };
	auto Str = [&](FString& S)
	{
		FTCHARToUTF8 U(*S);
		uint8 L = uint8(FMath::Min(U.Length(), 200));
		A << L;
		ANSICHAR B[256] = {};
		if (!bIn) { FMemory::Memcpy(B, U.Get(), L); }
		A.Serialize(B, L);
		if (bIn) { B[L <= 200 ? L : 200] = 0; S = FString(UTF8_TO_TCHAR(B)); }
	};
	Str(Map); Str(Version);
	A << At;
	auto Size = [&](auto& L, int32 Most) { const int32 N = Num(L.Num(), Most); if (bIn) { L.SetNum(N); } };
	Size(Men, 200);
	for (FMan& M : Men) { Str(M.Name); uint8 B = M.bBot ? 1 : 0; A << B; M.bBot = B != 0; }
	Size(Fins, 255);
	for (FString& S : Fins) { Str(S); }
	Size(Rounds, 80);
	for (FRound& R : Rounds) { A << R.From << R.To << R.Planted << R.Won << R.T << R.CT << R.Bomb.X << R.Bomb.Y << R.Bomb.Z; }
	Size(Kills, 4000);
	for (FKill& K : Kills) { uint8 H = K.bHead; A << K.T << K.By << K.Man << K.Gun << K.Team << H; K.bHead = H != 0; }
	Size(Events, 60000);
	for (FEvent& E : Events) { uint8 H = E.bHead; A << E.T << E.What << E.By << H << E.At.X << E.At.Y << E.At.Z; E.bHead = H != 0; }
	Size(Snaps, 200000);
	for (FSnap& S : Snaps)
	{
		A << S.T;
		uint8 N = uint8(S.Men.Num());
		A << N;
		if (N > 40) { A.SetError(); }
		if (A.IsError()) { return; }
		if (bIn) { S.Men.SetNum(N); }
	}
	// one column after another, and each man against himself
	auto Col = [&](auto Get)
	{
		TMap<uint8, int32> Last;
		for (FSnap& S : Snaps)
		{
			for (FMove& M : S.Men)
			{
				auto& V = Get(M);
				int32& L = Last.FindOrAdd(M.Who);
				using X = std::decay_t<decltype(V)>;
				X Step = X(int32(V) - L);
				A << Step;
				if (bIn) { V = X(L + int32(Step)); }
				L = int32(V);
			}
		}
	};
	{
		// who stands in which place hardly changes from one picture to the next
		for (FSnap& S : Snaps) { for (FMove& M : S.Men) { A << M.Who; } }
	}
	Col([](FMove& M) -> uint8& { return M.Held; });
	Col([](FMove& M) -> uint8& { return M.Bits; });
	Col([](FMove& M) -> uint8& { return M.Shots; });
	Col([](FMove& M) -> uint8& { return M.Fin; });
	Col([](FMove& M) -> uint8& { return M.Glare; });
	Col([](FMove& M) -> int16& { return M.X; });
	Col([](FMove& M) -> int16& { return M.Y; });
	Col([](FMove& M) -> int16& { return M.Z; });
	Col([](FMove& M) -> int16& { return M.Yaw; });
	Col([](FMove& M) -> int16& { return M.Pitch; });
}

bool FBSDemo::Save(const FString& File) const
{
	TArray<uint8> Raw;
	FMemoryWriter W(Raw);
	const_cast<FBSDemo*>(this)->Turn(W);
	int64 Sz = 0;
	if (W.IsError() || !FCompression::CompressMemoryBound(NAME_Zlib, Sz, Raw.Num())) { return false; }
	TArray<uint8> Out;
	Out.SetNumUninitialized(Sz + 8);
	if (!FCompression::CompressMemory(NAME_Zlib, Out.GetData() + 8, Sz, Raw.GetData(), Raw.Num())) { return false; }
	const uint32 Head[2] = { Magic, uint32(Raw.Num()) };
	FMemory::Memcpy(Out.GetData(), Head, 8);
	Out.SetNum(Sz + 8);
	return FFileHelper::SaveArrayToFile(Out, *File);
}

bool FBSDemo::Load(const FString& File)
{
	*this = FBSDemo();
	TArray<uint8> In;
	if (!FFileHelper::LoadFileToArray(In, *File) || In.Num() < 16) { return false; }
	uint32 Head[2];
	FMemory::Memcpy(Head, In.GetData(), 8);
	if (Head[0] != Magic || Head[1] < 16 || Head[1] > 200u << 20) { return false; }
	TArray<uint8> Raw;
	Raw.SetNumUninitialized(Head[1]);
	if (!FCompression::UncompressMemory(NAME_Zlib, Raw.GetData(), Raw.Num(), In.GetData() + 8, In.Num() - 8)) { return false; }
	FMemoryReader R(Raw);
	Turn(R);
	return !R.IsError() && Snaps.Num() > 1 && Rounds.Num() > 0;
}

FString FBSDemo::Dir() { return (BSSave::IsTest() ? FPaths::ProjectSavedDir() : BSSave::Folder()) / TEXT("Tapes"); }

FString FBSDemo::Find(const FString& Map, int64 When)
{
	TArray<FString> L;
	IFileManager::Get().FindFiles(L, *(Dir() / TEXT("*.tape")), true, false);
	FString Best;
	int64 Off = When > 0 ? 600 : MAX_int64; // 0: the newest there is
	if (When <= 0) { When = FDateTime::UtcNow().ToUnixTimestamp(); }
	for (const FString& F : L)
	{
		// 1798500000_dunes.tape
		FString A, B;
		if (!F.LeftChop(5).Split(TEXT("_"), &A, &B) || B != Map) { continue; }
		const int64 D = FMath::Abs(FCString::Atoi64(*A) - When);
		if (D < Off) { Off = D; Best = Dir() / F; }
	}
	return Best;
}

void FBSDemo::Teach(const FBSMap& M, FBSRivals& R) const
{
	auto Real = [this](uint8 I) { return Men.IsValidIndex(I) && !Men[I].bBot; };
	auto P = [](const FMove& Q) { return FVector(Q.X, Q.Y, Q.Z + 90.0); };
	int32 I = 0;
	for (const FRound& Rd : Rounds)
	{
		float Live = Rd.From;
		bool bHit = false, bHold = false;
		for (; I < Snaps.Num() && Snaps[I].T <= Rd.To; ++I)
		{
			const FSnap& S = Snaps[I];
			if (S.T < Rd.From) { continue; }
			for (const FMove& Q : S.Men)
			{
				if (!Real(Q.Who) || (Q.Bits & 2)) { continue; }
				const bool bCT = (Q.Bits & 128) != 0;
				int32 Site = -1;
				double Near = bCT ? 1700.0 : 900.0;
				for (int32 K = 0; K < M.Sites.Num(); ++K) { const double Ds = FVector2D::Distance(FVector2D(M.Sites[K].At.X, M.Sites[K].At.Y), FVector2D(P(Q))); if (Ds < Near) { Near = Ds; Site = K; } }
				if (!bCT && !bHit && Site >= 0) { bHit = true; R.SawHit(M, Site); R.SawTime(M, S.T - Live); }
				if (bCT && S.T - Live > 14.f && !bHold) { R.SawHold(M, Site < 0 ? 2 : Site); }
			}
			bHold = bHold || S.T - Live > 14.f;
		}
		for (const FKill& K : Kills)
		{
			if (K.T < Rd.From || K.T > Rd.To || !Real(K.By)) { continue; }
			const FSnap* S = nullptr;
			for (int32 J = FMath::Max(0, Algo::LowerBoundBy(Snaps, K.T, [](const FSnap& Q) { return Q.T; }) - 1); J < Snaps.Num() && !S; ++J) { S = &Snaps[J]; }
			if (!S) { continue; }
			for (const FMove& Q : S->Men) { if (Q.Who == K.By) { R.SawKill(M, K.Team, P(Q)); } if (Q.Who == K.Man) { R.SawFell(M, K.Team ^ 1, P(Q)); } }
		}
		for (const FEvent& E : Events) { if (E.T >= Rd.From && E.T <= Rd.To && E.What != ABSKillCam::Hit && Real(E.By)) { R.SawNade(M, E.What == ABSKillCam::He ? 0 : E.What == ABSKillCam::Pop ? 1 : 2, FVector(E.At)); } }
		R.Fade(M);
	}
}

// ---------------------------------------------------------------- writing it

void FBSScribe::Snap(const FBSKillSnap& S, const ABSGameState* Gs)
{
	if (!D || !Gs || !(Gs->Phase == EBSPhase::Live || Gs->Phase == EBSPhase::Planted || Gs->Phase == EBSPhase::Over)) { return; }
	FBSDemo::FSnap& O = D->Snaps.AddDefaulted_GetRef();
	O.T = S.T;
	for (const FBSMan& M : S.Men)
	{
		uint8 Slot = 255;
		if (const uint8* K = Slots.Find(M.Id)) { Slot = *K; }
		else
		{
			const APlayerState* Ps = M.Who.IsValid() ? M.Who->GetPlayerState() : nullptr;
			if (!Ps) { continue; }
			const FString Name = Ps->GetPlayerName();
			const bool bBot = Ps->IsABot();
			int32 I = D->Men.IndexOfByPredicate([&](const FBSDemo::FMan& Q) { return Q.Name == Name && Q.bBot == bBot; });
			if (I < 0 && D->Men.Num() < 200) { I = D->Men.Add({ Name, bBot }); }
			if (I < 0) { continue; }
			Slot = uint8(I);
			Slots.Add(M.Id, Slot);
		}
		int32 F = D->Fins.Find(M.Finish);
		if (F < 0) { F = D->Fins.Num() < 254 ? D->Fins.Add(M.Finish) : 0; }
		FBSDemo::FMove& Q = O.Men.AddDefaulted_GetRef();
		Q.Who = Slot; Q.Held = M.Held; Q.Shots = M.Shots; Q.Fin = uint8(F);
		Q.Glare = uint8(FMath::Clamp(M.Glare, 0.f, 1.f) * 255.f);
		Q.Bits = uint8((M.bCrouch ? 1 : 0) | (M.bDead ? 2 : 0) | (M.bGround ? 4 : 0) | (M.bReload ? 8 : 0) | (M.bBusy ? 16 : 0) | (FMath::Min<int32>(M.Scope, 3) << 5) | (M.Team == 1 ? 128 : 0));
		Q.X = Cm(M.P.X); Q.Y = Cm(M.P.Y); Q.Z = Cm(M.P.Z); Q.Yaw = Ang(M.Look.Yaw); Q.Pitch = Ang(M.Look.Pitch);
	}
}

void FBSScribe::Note(uint8 What, const FVector& P, uint32 By, bool bHead, float T)
{
	if (D && D->Events.Num() < 60000) { D->Events.Add({ T, What, uint8(Of(By)), bHead, FVector3f(P) }); }
}

void FBSScribe::Kill(uint32 By, uint32 Man, uint8 Gun, uint8 Team, bool bHead, float T)
{
	if (D && Of(By) < 255 && Of(Man) < 255) { D->Kills.Add({ T, uint8(Of(By)), uint8(Of(Man)), Gun, Team, bHead }); }
}

void FBSScribe::Watch(const UObject* Context, const ABSGameState* Gs)
{
	const uint8 P = uint8(Gs->Phase);
	const float T = Context->GetWorld()->GetTimeSeconds();
	if (D && Gs->Phase == EBSPhase::Planted && D->Rounds.Num() && D->Rounds.Last().Planted <= 0.f && Gs->Bomb && Gs->Bomb->bPlanted)
	{
		D->Rounds.Last().Planted = T;
		D->Rounds.Last().Bomb = FVector3f(Gs->Bomb->GetActorLocation());
	}
	if (P == Was) { return; }
	const UBSAssets* As = UBSAssets::Get(Context);
	if (Gs->Phase == EBSPhase::Live && Gs->Mode == EBSMode::Bomb && As && As->WatchFile.IsEmpty())
	{
		if (!D || Gs->Round <= 1) { D = MakeUnique<FBSDemo>(); D->Map = Gs->MapId; D->Fins.Add(FString()); }
		Slots.Reset();
		FBSDemo::FRound& R = D->Rounds.AddDefaulted_GetRef();
		R.From = R.To = T; R.T = Gs->ScoreT; R.CT = Gs->ScoreCT;
		WasT = Gs->ScoreT; WasCT = Gs->ScoreCT;
	}
	else if (D && D->Rounds.Num() && D->Rounds.Last().Won == 255 && (Gs->Phase == EBSPhase::Over || Gs->Phase == EBSPhase::Done))
	{
		D->Rounds.Last().To = T;
		D->Rounds.Last().Won = Gs->ScoreCT > WasCT ? 1 : Gs->ScoreT > WasT ? 0 : 255;
	}
	if (Gs->Phase == EBSPhase::Done || Gs->Phase == EBSPhase::Lobby) { Close(Context); }
	Was = P;
}

void FBSScribe::Close(const UObject* Context)
{
	const TSharedPtr<FBSDemo> K(D.Release());
	if (!K.IsValid() || !Context) { return; }
	// a round that didn't end is no round
	while (K->Rounds.Num() && K->Rounds.Last().To <= K->Rounds.Last().From) { K->Rounds.Pop(); }
	if (K->Rounds.Num() < 1 || K->Snaps.Num() < 40) { return; }
	const float End = K->Rounds.Last().To + 3.f;
	while (K->Snaps.Num() && K->Snaps.Last().T > End) { K->Snaps.Pop(); }
	K->At = FDateTime::UtcNow().ToUnixTimestamp();
	GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), K->Version, GGameIni);
	const UWorld* W = Context->GetWorld();
	if (const TSharedPtr<FBSMap> M = FBSMap::Get(K->Map); M.IsValid() && !BSSave::IsTest() && K->Men.ContainsByPredicate([](const FBSDemo::FMan& Q) { return !Q.bBot; }))
	{
		// every bot on this PC looks at it. Whoever has played in it has already learned from it
		const ABSGameMode* Gm = W ? W->GetAuthGameMode<ABSGameMode>() : nullptr;
		for (const TCHAR* F : { TEXT("Rivals.json"), TEXT("Habits.json") })
		{
			if (Gm && (Gm->bRivals || Gm->bLearn) && Gm->Rivals.File == F) { continue; }
			FBSRivals R;
			R.File = F;
			R.Load();
			K->Teach(*M, R);
			R.Save();
		}
	}
	if (K->Men.ContainsByPredicate([](const FBSDemo::FMan& Q) { return !Q.bBot; })) { FBSPlays::Learn(*K); }
	const FString Name = FString::Printf(TEXT("%lld_%s.tape"), K->At, *K->Map), To = FBSDemo::Dir();
	const bool bCopy = !BSSave::IsTest() && FPaths::FileExists(TEXT("D:/Games/BlockStrikeUE/BlockStrikeUE.uproject"));
	Async(EAsyncExecution::ThreadPool, [K, To, Name, bCopy]()
	{
		const bool bGood = K->Save(To / Name);
		if (bCopy && bGood) { IFileManager::Get().Copy(*(FString(TEXT("D:/Games/BlockStrikeUE/Saved/Matches/")) + Name), *(To / Name)); }
		TArray<FString> L;
		IFileManager::Get().FindFiles(L, *(To / TEXT("*.tape")), true, false);
		L.Sort();
		for (int32 I = 0; I < L.Num() - KeepN; ++I) { IFileManager::Get().Delete(*(To / L[I])); }
		UE_LOG(LogTemp, Display, TEXT("Block Strike: tape %s %d, %d rounds, %d pictures, %d men, %lld bytes"), *Name, bGood ? 1 : 0, K->Rounds.Num(), K->Snaps.Num(), K->Men.Num(), IFileManager::Get().FileSize(*(To / Name)));
	});
}

// ---------------------------------------------------------------- watching it

ABSCinema::ABSCinema()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics; // ahead of the camera, or the rifle is a picture behind it
}

ABSCinema* ABSCinema::Get(const UObject* Context, bool bMake)
{
	UWorld* W = Context ? Context->GetWorld() : nullptr;
	if (!W || W->bIsTearingDown) { return nullptr; }
	for (TActorIterator<ABSCinema> It(W); It; ++It) { return *It; }
	return bMake ? W->SpawnActor<ABSCinema>() : nullptr;
}

bool ABSCinema::Open(const FString& File)
{
	if (!D.Load(File)) { return false; }
	Round = 0;
	// through a person's eyes first
	Star = D.Men.IndexOfByPredicate([](const FBSDemo::FMan& M) { return !M.bBot; });
	Seek(D.Rounds[0].From);
	if (!Now(Star)) { Step(1); }
	return true;
}

void ABSCinema::Clear()
{
	for (const auto& P : Men) { if (P.Value.IsValid()) { P.Value->Destroy(); } }
	for (const auto& T : Things) { if (T.IsValid()) { T->Destroy(); } }
	if (Bomb.IsValid()) { Bomb->Destroy(); }
	Men.Reset();
	Things.Reset();
	Bomb.Reset();
	bBoom = false;
}

void ABSCinema::Seek(float To)
{
	Clear();
	const float Last = D.Rounds.Last().To + 2.5f;
	At = FMath::Clamp(To, D.Rounds[0].From, Last - 0.1f);
	Round = 0;
	while (Round + 1 < D.Rounds.Num() && D.Rounds[Round + 1].From <= At) { ++Round; }
	const float End = D.Rounds[Round].To + 2.5f;
	if (At > End && Round + 1 < D.Rounds.Num()) { At = D.Rounds[++Round].From; }
	Snap = FMath::Clamp(int32(Algo::LowerBoundBy(D.Snaps, At, [](const FBSDemo::FSnap& S) { return S.T; })) - 1, 0, D.Snaps.Num() - 2);
	// smoke that was already there
	for (const FBSDemo::FEvent& E : D.Events) { if (E.What == ABSKillCam::Smoke && E.T <= At && E.T > At - 14.f && E.T >= D.Rounds[Round].From) { Things.Add(GetWorld()->SpawnActor<ABSSmoke>(ABSSmoke::StaticClass(), FTransform(FVector(E.At)))); } }
}

const FBSDemo::FMove* ABSCinema::Now(int32 Who) const
{
	return D.Snaps.IsValidIndex(Snap) ? D.Snaps[Snap].Men.FindByPredicate([Who](const FBSDemo::FMove& M) { return M.Who == Who; }) : nullptr;
}

void ABSCinema::Step(int32 Dir)
{
	if (!D.Snaps.IsValidIndex(Snap)) { return; }
	// round the living, one side after the other
	TArray<FBSDemo::FMove> L = D.Snaps[Snap].Men.FilterByPredicate([](const FBSDemo::FMove& M) { return !(M.Bits & 2); });
	if (!L.Num()) { return; }
	L.Sort([](const FBSDemo::FMove& A, const FBSDemo::FMove& B) { return (A.Bits & 128) != (B.Bits & 128) ? (A.Bits & 128) < (B.Bits & 128) : A.Who < B.Who; });
	const int32 I = L.IndexOfByPredicate([this](const FBSDemo::FMove& M) { return M.Who == Star; }), Old = Star;
	Star = L[I < 0 ? 0 : (I + Dir + L.Num()) % L.Num()].Who;
	bFree = false;
	// his rifle is set up for his own eyes when he is made
	for (const int32 K : { Old, Star }) { if (TWeakObjectPtr<ABSPuppet>* P = Men.Find(K)) { if (P->IsValid()) { (*P)->Destroy(); } Men.Remove(K); } }
}

void ABSCinema::Control(ABSPlayerController* Pc, float Dt)
{
	if (!D.Rounds.Num()) { return; }
	auto Hit = [Pc](const FKey& K) { return Pc->WasInputKeyJustPressed(K); };
	if (Hit(EKeys::LeftMouseButton)) { Step(1); }
	if (Hit(EKeys::RightMouseButton)) { Step(-1); }
	if (Hit(EKeys::SpaceBar)) { bPause = !bPause; }
	if (Hit(EKeys::Left)) { Seek(At - 5.f); }
	if (Hit(EKeys::Right)) { Seek(At + 5.f); }
	if (Hit(EKeys::Q)) { Seek(D.Rounds[FMath::Max(0, At - D.Rounds[Round].From > 3.f ? Round : Round - 1)].From); }
	if (Hit(EKeys::E) && Round + 1 < D.Rounds.Num()) { Seek(D.Rounds[Round + 1].From); }
	if (Hit(EKeys::Up) || Hit(EKeys::MouseScrollUp)) { Rate = FMath::Min(4.f, Rate * 2.f); }
	if (Hit(EKeys::Down) || Hit(EKeys::MouseScrollDown)) { Rate = FMath::Max(0.25f, Rate * 0.5f); }
	if (Hit(EKeys::F))
	{
		bFree = !bFree;
		if (bFree)
		{
			FVector P;
			FRotator R;
			Pc->GetPlayerViewPoint(P, R);
			if (!Fly) { Fly = GetWorld()->SpawnActor<ACameraActor>(); Fly->GetCameraComponent()->SetFieldOfView(95.f); Fly->GetCameraComponent()->bConstrainAspectRatio = false; }
			Fly->SetActorLocationAndRotation(P, FRotator(R.Pitch, R.Yaw, 0.f));
			Pc->SetViewTarget(Fly);
			if (TWeakObjectPtr<ABSPuppet>* Q = Men.Find(Star)) { if (Q->IsValid()) { (*Q)->Destroy(); } Men.Remove(Star); }
		}
	}
	if (bFree && Fly)
	{
		float X = 0.f, Y = 0.f;
		Pc->GetInputMouseDelta(X, Y);
		FRotator R = Fly->GetActorRotation();
		R.Yaw += X * 1.6f;
		R.Pitch = FMath::Clamp(R.Pitch + Y * 1.6f, -88.0, 88.0);
		const FRotationMatrix M(R);
		const FVector F = M.GetUnitAxis(EAxis::X), S = M.GetUnitAxis(EAxis::Y);
		FVector V = FVector::ZeroVector;
		if (Pc->IsInputKeyDown(EKeys::W)) { V += F; }
		if (Pc->IsInputKeyDown(EKeys::S)) { V -= F; }
		if (Pc->IsInputKeyDown(EKeys::D)) { V += S; }
		if (Pc->IsInputKeyDown(EKeys::A)) { V -= S; }
		Fly->SetActorLocationAndRotation(Fly->GetActorLocation() + V.GetSafeNormal() * Dt * (Pc->IsInputKeyDown(EKeys::LeftShift) ? 2600.f : 1100.f), R);
	}
}

void ABSCinema::Tick(float Dt)
{
	Super::Tick(Dt);
	APlayerController* Pc = GetWorld()->GetFirstPlayerController();
	UBSAssets* As = UBSAssets::Get(this);
	ABSFx* Fx = ABSFx::Get(this);
	if (!Pc || !As || !Fx || !D.Rounds.Num()) { return; }
	const float From = At, Go = bPause ? 0.f : Dt * Rate;
	At += Go;
	if (At > D.Rounds[Round].To + 2.5f)
	{
		if (Round + 1 < D.Rounds.Num()) { Seek(D.Rounds[Round + 1].From); return; }
		At = D.Rounds[Round].To + 2.5f;
		bPause = true;
	}
	while (Snap + 2 < D.Snaps.Num() && D.Snaps[Snap + 1].T <= At) { ++Snap; }
	const FBSDemo::FSnap& A = D.Snaps[Snap];
	const FBSDemo::FSnap& B = D.Snaps[Snap + 1];
	const float Gap = FMath::Max(B.T - A.T, 0.001f), K = FMath::Clamp((At - A.T) / Gap, 0.f, 1.f);
	Scope = 0;
	Glare = 0.f;
	const FBSDemo::FMove* Me = Now(Star);
	if ((!Me || (Me->Bits & 2)) && !bFree)
	{
		// he is dead: a moment on the ground, then the next one
		const FBSDemo::FKill* Last = D.Kills.FindByPredicate([&](const FBSDemo::FKill& Q) { return Q.Man == Star && Q.T <= At && Q.T > D.Rounds[Round].From; });
		if (!Last || At - Last->T > 1.4f)
		{
			const int32 By = Last ? Last->By : -1;
			const FBSDemo::FMove* His = Now(By);
			if (His && !(His->Bits & 2)) { Star = By; if (TWeakObjectPtr<ABSPuppet>* P = Men.Find(By)) { if (P->IsValid()) { (*P)->Destroy(); } Men.Remove(By); } } else { Step(1); }
		}
	}
	for (const FBSDemo::FMove& M : A.Men)
	{
		const FBSDemo::FMove* N = B.Men.FindByPredicate([&M](const FBSDemo::FMove& Q) { return Q.Who == M.Who; });
		TWeakObjectPtr<ABSPuppet>& P = Men.FindOrAdd(M.Who);
		const bool bEyes = !bFree && M.Who == Star;
		if (!P.IsValid())
		{
			P = GetWorld()->SpawnActor<ABSPuppet>();
			if (!P.IsValid()) { continue; }
		}
		FBSMan Q;
		Q.Id = M.Who;
		Q.P = FVector(M.X, M.Y, M.Z);
		Q.Look = FRotator(Deg(M.Pitch), Deg(M.Yaw), 0.0);
		Q.Held = M.Held; Q.Shots = M.Shots; Q.Team = M.Bits & 128 ? 1 : 0; Q.Scope = (M.Bits >> 5) & 3;
		Q.bCrouch = (M.Bits & 1) != 0; Q.bDead = (M.Bits & 2) != 0; Q.bGround = (M.Bits & 4) != 0; Q.bReload = (M.Bits & 8) != 0; Q.bBusy = (M.Bits & 16) != 0;
		Q.Glare = M.Glare / 255.f;
		Q.Finish = D.Fins.IsValidIndex(M.Fin) ? D.Fins[M.Fin] : FString();
		FVector V = FVector::ZeroVector;
		if (N)
		{
			const FVector To(N->X, N->Y, N->Z);
			const FRotator Look(Deg(N->Pitch), Deg(N->Yaw), 0.0);
			V = (To - Q.P) / Gap;
			if (V.Size() > 3000.0) { V = FVector::ZeroVector; }
			else { Q.P = FMath::Lerp(Q.P, To, double(K)); Q.Look = FQuat::Slerp(Q.Look.Quaternion(), Look.Quaternion(), K).Rotator(); }
			if (K > 0.5f) { Q.Shots = N->Shots; }
		}
		if (bEyes) { Scope = Q.Scope; Glare = Q.Glare; }
		P->Set(Q, Go > 0.f ? V : FVector::ZeroVector, Go, bEyes);
		if (bEyes && Pc->GetViewTarget() != P.Get()) { Pc->SetViewTarget(P.Get()); }
	}
	for (auto It = Men.CreateIterator(); It; ++It)
	{
		if (!A.Men.ContainsByPredicate([&It](const FBSDemo::FMove& M) { return M.Who == It.Key(); })) { if (It.Value().IsValid()) { It.Value()->Destroy(); } It.RemoveCurrent(); }
	}
	for (const FBSDemo::FEvent& E : D.Events)
	{
		if (E.T <= From || E.T > At) { continue; }
		const FVector P(E.At);
		if (E.What == ABSKillCam::Hit)
		{
			const TWeakObjectPtr<ABSPuppet>* By = Men.Find(E.By);
			Fx->Blood(P, By && By->IsValid() ? (P - (*By)->GetActorLocation() - FVector(0.f, 0.f, 120.f)).GetSafeNormal() : FVector::ForwardVector, E.bHead);
			if (E.By == Star && !bFree) { As->Play(this, E.bHead ? TEXT("body_head") : TEXT("body_hit"), FVector::ZeroVector, E.bHead ? 0.8f : 0.4f, true); }
		}
		else if (E.What == ABSKillCam::Pop) { Fx->FlashPop(P); As->Play(this, TEXT("big_flash"), P, 0.9f, false, 8000.f); }
		else if (E.What == ABSKillCam::He) { Fx->HeBlast(P); As->Play(this, TEXT("big_he"), P, 0.9f, false, 9000.f); }
		else { As->Play(this, TEXT("nade_smoke"), P, 0.8f, false, 3000.f); Things.Add(GetWorld()->SpawnActor<ABSSmoke>(ABSSmoke::StaticClass(), FTransform(P))); }
	}
	const FBSDemo::FRound& R = D.Rounds[Round];
	ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	if (Gs) { Gs->Phase = R.Planted > 0.f && At >= R.Planted && At < R.To ? EBSPhase::Planted : EBSPhase::Live; }
	if (R.Planted > 0.f && At >= R.Planted && Gs)
	{
		const float Left = R.Planted + Fuse - At;
		if (!Bomb.IsValid() && !bBoom)
		{
			Bomb = GetWorld()->SpawnActor<ABSBomb>(ABSBomb::StaticClass(), FTransform(FVector(R.Bomb)));
			if (Bomb.IsValid()) { Bomb->bPlanted = true; }
		}
		if (Bomb.IsValid()) { Bomb->BlowsAt = At < R.To ? Gs->Clock() + Left : Gs->Clock() + 999.f; }
		if (Left <= 0.f && !bBoom && R.Won == 0 && Bomb.IsValid()) { bBoom = true; Bomb->MultiBoom(); }
	}
}
