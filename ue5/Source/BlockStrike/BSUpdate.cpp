#include "BSUpdate.h"
#include "BSAssets.h"

#include "Async/Async.h"
#include "Async/ParallelFor.h"
#include "Compression/OodleDataCompression.h"
#include "Dom/JsonObject.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

static const TCHAR* Shelf = TEXT("https://raw.githubusercontent.com/eldcsgodeveloper/blockstrike/ue5-update/");

namespace BSPatch
{
	static const uint32 Least = 64 * 1024, Most = 1024 * 1024;
	static const uint64 Mask = 0xFFFFC00000000000ull; // 18 bits: 256 KB on average

	static void Print(FArchive& Ar, FBlake3Hash& H) { Ar.Serialize(H.GetBytes(), 32); }

	bool FManifest::Serialize(FArchive& Ar)
	{
		uint32 Magic = 0x31555342; // BSU1
		Ar << Magic;
		if (Magic != 0x31555342) { return false; }
		Ar << Version;
		int32 N = Pieces.Num(), M = Files.Num(), K = Packs.Num();
		Ar << N << M << K;
		if (Ar.IsError() || N < 0 || M < 0 || K < 0 || N > 4000000 || M > 100000 || K > 100000) { return false; }
		Pieces.SetNum(N); Files.SetNum(M); Packs.SetNum(K);
		for (FPiece& P : Pieces)
		{
			Print(Ar, P.Hash); Ar << P.Size << P.Pack;
			if (P.Pack >= 0) { Ar << P.At << P.Packed; }
			if (Ar.IsError() || P.Pack >= K || P.Size == 0 || P.Size > Most || P.Packed > P.Size) { return false; }
		}
		for (FFile& F : Files)
		{
			Ar << F.Path << F.Size << F.Pieces;
			if (Ar.IsError() || !IsSafe(F.Path)) { return false; }
			int64 S = 0;
			for (int32 I : F.Pieces)
			{
				if (!Pieces.IsValidIndex(I)) { return false; }
				S += Pieces[I].Size;
			}
			if (S != F.Size) { return false; }
		}
		for (FPack& P : Packs) { Print(Ar, P.Hash); Ar << P.Size; }
		return !Ar.IsError();
	}

	bool IsSafe(const FString& Path)
	{
		if (Path.IsEmpty() || Path.Len() > 200 || Path.StartsWith(TEXT("/")) || Path.StartsWith(TEXT("Update/")) || Path.Contains(TEXT(".."))) { return false; }
		for (const TCHAR C : Path)
		{
			if (!((C >= 'a' && C <= 'z') || (C >= 'A' && C <= 'Z') || (C >= '0' && C <= '9') || C == '/' || C == '.' || C == '_' || C == '-')) { return false; }
		}
		return true;
	}

	bool Newer(const FString& A, const FString& B)
	{
		TArray<FString> X, Y;
		A.ParseIntoArray(X, TEXT(".")); B.ParseIntoArray(Y, TEXT("."));
		for (int32 I = 0; I < FMath::Max(X.Num(), Y.Num()); ++I)
		{
			const int32 P = X.IsValidIndex(I) ? FCString::Atoi(*X[I]) : 0, Q = Y.IsValidIndex(I) ? FCString::Atoi(*Y[I]) : 0;
			if (P != Q) { return P > Q; }
		}
		return false;
	}

	bool Cut(const FString& File, TArray<FCut>& Out, TFunctionRef<void(int64)> Read)
	{
		static const TArray<uint64> Gear = []()
		{
			TArray<uint64> G;
			uint64 X = 0x426c6f636b537472ull;
			for (int32 I = 0; I < 256; ++I)
			{
				X += 0x9E3779B97F4A7C15ull;
				uint64 Z = X;
				Z = (Z ^ (Z >> 30)) * 0xBF58476D1CE4E5B9ull;
				Z = (Z ^ (Z >> 27)) * 0x94D049BB133111EBull;
				G.Add(Z ^ (Z >> 31));
			}
			return G;
		}();
		const uint64* G = Gear.GetData();
		TUniquePtr<IFileHandle> F(IPlatformFile::GetPlatformPhysical().OpenRead(*File, true));
		if (!F) { return false; }
		const int64 Size = F->Size();
		TArray64<uint8> Buf;
		Buf.SetNumUninitialized(16 * 1024 * 1024);
		int64 Base = 0, Got = 0, At = 0; // the buffer holds Got bytes from Base; the next piece starts at At
		while (At < Size)
		{
			if (Base + Got < Size && Base + Got - At < Most)
			{
				const int64 Keep = Base + Got - At;
				FMemory::Memmove(Buf.GetData(), Buf.GetData() + (At - Base), Keep);
				Base = At;
				const int64 N = FMath::Min<int64>(Buf.Num() - Keep, Size - Base - Keep);
				if (!F->Read(Buf.GetData() + Keep, N)) { return false; }
				Got = Keep + N;
				Read(N);
			}
			const uint8* P = Buf.GetData() + (At - Base);
			const uint32 Room = uint32(FMath::Min<int64>(Most, Base + Got - At));
			uint32 L = FMath::Min(Room, Least);
			for (uint64 H = 0; L < Room;)
			{
				H = (H << 1) + G[P[L++]];
				if (!(H & Mask)) { break; }
			}
			Out.Add({ FBlake3::HashBuffer(P, L), At, L });
			At += L;
		}
		return true;
	}
}

using namespace BSPatch;

// ---------------------------------------------------------------- in the game

UBSUpdate* UBSUpdate::Get(const UObject* Context)
{
	const UWorld* W = Context ? Context->GetWorld() : nullptr;
	const UGameInstance* GI = W ? W->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UBSUpdate>() : nullptr;
}

FString UBSUpdate::Mine()
{
	FString V;
	GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), V, GGameIni);
	return V;
}

FString UBSUpdate::Root() const { return FPaths::ConvertRelativePathToFull(FPaths::RootDir()); }

void UBSUpdate::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Alive = MakeShared<std::atomic<bool>, ESPMode::ThreadSafe>(true);
#if !WITH_EDITOR
	if (FParse::Param(FCommandLine::Get(), TEXT("BSUpdateFailed")))
	{
		Fail(TEXT("The update could not be put in place. Close any other copy of the game and try again."));
	}
	FFileHelper::SaveStringToFile(Mine(), *(Root() / TEXT("version.txt")));
	Tick_ = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this, bClean = false, bPress = FParse::Param(FCommandLine::Get(), TEXT("BSUpdateNow"))](float) mutable
	{
		const double T = FPlatformTime::Seconds();
		if (Now == EState::Quiet || ((Now == EState::Newest || Now == EState::Ready) && T - Asked > 1200.0)) { Look(); }
		if (bPress && Now == EState::Ready) { bPress = false; Go(); } // the owner's test
		// the last version is kept until this one has run for a while
		if (!bClean && !Busy() && T - GStartTime > 25.0) { bClean = true; Tidy(); }
		return true;
	}), 2.f);
#endif
}

void UBSUpdate::Deinitialize()
{
	*Alive = false;
	FTSTicker::GetCoreTicker().RemoveTicker(Tick_);
	Super::Deinitialize();
}

void UBSUpdate::Tidy()
{
	Async(EAsyncExecution::ThreadPool, [Dir = Root() / TEXT("Update")]() { IFileManager::Get().DeleteDirectory(*Dir, false, true); });
}

void UBSUpdate::Pretend(EState S, float Part_)
{
	bPretend = true;
	Now = S; Next = TEXT("1.1"); Megabytes = 64;
	All = 1000; Done = int64(Part_ * 1000.f);
}

void UBSUpdate::Fail(const FString& Why)
{
	UE_LOG(LogTemp, Error, TEXT("Block Strike: update: %s"), *Why);
	Problem = Why;
	Now = EState::Failed;
	Queue.Empty();
}

float UBSUpdate::Part() const { return FMath::Clamp(float(double(Done.load()) / double(FMath::Max<int64>(1, All.load()))), 0.f, 1.f); }

FString UBSUpdate::Label() const
{
	const int32 P = FMath::FloorToInt32(Part() * 100.f);
	switch (Now)
	{
	case EState::Ready: return TEXT("Update ") + Next;
	case EState::Files: return FString::Printf(TEXT("Checking files  %d%%"), P);
	case EState::Fetching: return FString::Printf(TEXT("Downloading  %d%%"), P);
	case EState::Building: return FString::Printf(TEXT("Installing  %d%%"), P);
	case EState::Waiting: return TEXT("Installs after the match");
	case EState::Closing: return TEXT("Restarting");
	case EState::Failed: return TEXT("Try update again");
	default: return FString();
	}
}

void UBSUpdate::Ask(const FString& Url, TFunction<void(const TArray<uint8>&)> Then, TFunction<void(const FString&)> Else, int32 Tries)
{
	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Rq = FHttpModule::Get().CreateRequest();
	Rq->SetURL(Url);
	Rq->SetVerb(TEXT("GET"));
	TSharedRef<uint64> Seen = MakeShared<uint64>(0);
	Rq->OnRequestProgress64().BindWeakLambda(this, [this, Seen](FHttpRequestPtr, uint64, uint64 Got)
	{
		if (Now == EState::Fetching) { Done += int64(Got) - int64(*Seen); *Seen = Got; }
	});
	Rq->OnProcessRequestComplete().BindWeakLambda(this, [this, Seen, Url, Then, Else, Tries](FHttpRequestPtr, FHttpResponsePtr Rs, bool bOk)
	{
		if (bOk && Rs.IsValid() && Rs->GetResponseCode() == 200)
		{
			Then(Rs->GetContent());
			return;
		}
		if (Now == EState::Fetching) { Done -= int64(*Seen); }
		if (Tries > 1)
		{
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this, Url, Then, Else, Tries](float) { Ask(Url, Then, Else, Tries - 1); return false; }), 1.5f);
			return;
		}
		Else(Rs.IsValid() ? FString::Printf(TEXT("The download answered %d. Try again in a few minutes."), Rs->GetResponseCode()) : FString(TEXT("The download could not be reached. Check your internet.")));
	});
	Rq->ProcessRequest();
}

void UBSUpdate::Look()
{
	if (Busy() || Now == EState::Asking || bPretend) { return; }
	Asked = FPlatformTime::Seconds();
	Now = EState::Asking;
	Ask(FString(Shelf) + TEXT("latest.json"), [this](const TArray<uint8>& D)
	{
		TSharedPtr<FJsonObject> J;
		const FString S(FUtf8StringView(reinterpret_cast<const UTF8CHAR*>(D.GetData()), D.Num()));
		FString V;
		if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S), J) || !J.IsValid() || !J->TryGetStringField(TEXT("version"), V) || !J->TryGetStringField(TEXT("manifest"), BookUrl) || !J->TryGetStringField(TEXT("hash"), BookHash) || !IsSafe(BookUrl))
		{
			Now = EState::Newest;
			return;
		}
		J->TryGetStringField(TEXT("notes"), Notes);
		double Mb = 0.0;
		J->TryGetNumberField(TEXT("mb"), Mb);
		Megabytes = int32(Mb);
		Next = V;
		Now = Newer(V, Mine()) ? EState::Ready : EState::Newest;
		UE_LOG(LogTemp, Display, TEXT("Block Strike: this is %s, the newest is %s"), *Mine(), *V);
	}, [this](const FString&) { Now = EState::Newest; }); // no internet: nothing to say
}

void UBSUpdate::Go()
{
	if (Busy() || bPretend) { return; }
	if (Now == EState::Failed && BookUrl.IsEmpty())
	{
		// it failed before the last start: ask again first
		Now = EState::Newest;
		Look();
		return;
	}
	if (Now != EState::Ready && Now != EState::Failed) { return; }
	Problem.Empty();
	Now = EState::Files;
	Done = 0; All = 1;
	const FString Try = Root() / TEXT("Update/try.txt");
	if (!FFileHelper::SaveStringToFile(TEXT("ok"), *Try))
	{
		Fail(TEXT("The game's folder can't be written to. Move it out of Program Files and try again."));
		return;
	}
	Ask(FString(Shelf) + BookUrl, [this](const TArray<uint8>& D)
	{
		FBook B = MakeShared<FManifest, ESPMode::ThreadSafe>();
		FMemoryReader Ar(D, true);
		if (LexToString(FBlake3::HashBuffer(D.GetData(), D.Num())).ToLower() != BookHash.ToLower() || !B->Serialize(Ar))
		{
			Fail(TEXT("The download was damaged. Try again."));
			return;
		}
		Book = B;
		Scan();
	}, [this](const FString& Why) { Fail(Why); });
}

/** What is already here? */
void UBSUpdate::Scan()
{
	const FString Dir = Root();
	int64 Sum = 1;
	for (const FFile& F : Book->Files) { Sum += FMath::Max<int64>(0, IFileManager::Get().FileSize(*(Dir / F.Path))); }
	All = Sum; Done = 0;
	Async(EAsyncExecution::Thread, [this, Weak = TWeakObjectPtr<UBSUpdate>(this), Live = Alive, B = Book, Dir]()
	{
		struct FOne { TArray<FCut> Cuts; bool bThere = false; };
		TArray<FOne> L;
		L.SetNum(B->Files.Num());
		ParallelFor(L.Num(), [&](int32 I)
		{
			L[I].bThere = *Live && Cut(Dir / B->Files[I].Path, L[I].Cuts, [this, &Live](int64 N) { if (*Live) { Done += N; } });
		}, EParallelForFlags::Unbalanced | EParallelForFlags::BackgroundPriority);
		TMap<FBlake3Hash, FHave> H;
		TSet<int32> Ok;
		for (int32 I = 0; I < L.Num(); ++I)
		{
			const FFile& F = B->Files[I];
			bool bSame = L[I].bThere && L[I].Cuts.Num() == F.Pieces.Num();
			for (int32 K = 0; K < L[I].Cuts.Num(); ++K)
			{
				const FCut& C = L[I].Cuts[K];
				if (!H.Contains(C.Hash)) { H.Add(C.Hash, { F.Path, C.At }); }
				bSame = bSame && B->Pieces[F.Pieces[K]].Hash == C.Hash;
			}
			if (bSame) { Ok.Add(I); }
		}
		AsyncTask(ENamedThreads::GameThread, [Weak, H = MoveTemp(H), Ok = MoveTemp(Ok)]() mutable
		{
			if (UBSUpdate* U = Weak.Get()) { U->Have = MoveTemp(H); U->Right = MoveTemp(Ok); U->Fetch(); }
		});
	});
}

void UBSUpdate::Fetch()
{
	TSet<int32> Need;
	int64 New = 0;
	for (int32 I = 0; I < Book->Files.Num(); ++I)
	{
		if (Right.Contains(I)) { continue; }
		New += Book->Files[I].Size;
		for (const int32 K : Book->Files[I].Pieces)
		{
			const FPiece& P = Book->Pieces[K];
			if (Have.Contains(P.Hash)) { continue; }
			if (P.Pack < 0)
			{
				// a file of the first version is missing or was changed by hand
				Fail(TEXT("This copy of the game is damaged. Unzip a fresh one."));
				return;
			}
			Need.Add(P.Pack);
		}
	}
	const FString Dir = Root() / TEXT("Update");
	Queue.Empty();
	FetchAll = 0;
	for (const int32 I : Need)
	{
		const FPack& P = Book->Packs[I];
		TArray<uint8> D;
		const FString F = Dir / P.Name();
		// from a try that was cut short
		if (IFileManager::Get().FileSize(*F) == P.Size && FFileHelper::LoadFileToArray(D, *F) && FBlake3::HashBuffer(D.GetData(), D.Num()) == P.Hash) { continue; }
		Queue.Add(I);
		FetchAll += P.Size;
	}
	uint64 Total = 0, Free = 0;
	if (FPlatformMisc::GetDiskTotalAndFreeSpace(Root(), Total, Free) && Free < uint64(New + FetchAll) + (200ull << 20))
	{
		Fail(FString::Printf(TEXT("The update needs %.1f GB free on this disk for a moment."), double(New + FetchAll + (200ll << 20)) / double(1ll << 30)));
		return;
	}
	UE_LOG(LogTemp, Display, TEXT("Block Strike: update to %s: %d of %d files change, %d packs, %.1f MB to fetch"), *Book->Version, Book->Files.Num() - Right.Num(), Book->Files.Num(), Queue.Num(), FetchAll / 1048576.0);
	Now = EState::Fetching;
	All = FMath::Max<int64>(1, FetchAll); Done = 0;
	Flying = 0;
	if (!Queue.Num()) { Build(); return; }
	TSharedRef<TFunction<void()>> More = MakeShared<TFunction<void()>>();
	TWeakPtr<TFunction<void()>> Again = More;
	*More = [this, Again, Dir]()
	{
		TSharedPtr<TFunction<void()>> Self = Again.Pin();
		while (Self && Flying < 4 && Queue.Num() && Now == EState::Fetching)
		{
			const int32 I = Queue.Pop();
			const FPack P = Book->Packs[I];
			++Flying;
			Ask(FString(Shelf) + TEXT("packs/") + P.Name(), [this, Self, P, Dir](const TArray<uint8>& D)
			{
				--Flying;
				if (Now != EState::Fetching) { return; }
				if (FBlake3::HashBuffer(D.GetData(), D.Num()) != P.Hash || !FFileHelper::SaveArrayToFile(D, *(Dir / P.Name())))
				{
					Fail(TEXT("The download was damaged. Try again."));
					return;
				}
				if (Queue.Num()) { (*Self)(); }
				else if (!Flying) { Build(); }
			}, [this](const FString& Why) { --Flying; if (Now == EState::Fetching) { Fail(Why); } });
		}
	};
	(*More)();
}

/** The new files are written out whole beside the old ones, each piece checked on the way. */
void UBSUpdate::Build()
{
	Now = EState::Building;
	int64 Sum = 1;
	for (int32 I = 0; I < Book->Files.Num(); ++I) { Sum += Right.Contains(I) ? 0 : Book->Files[I].Size; }
	All = Sum; Done = 0;
	Async(EAsyncExecution::Thread, [this, Weak = TWeakObjectPtr<UBSUpdate>(this), Live = Alive, B = Book, H = Have, Ok = Right, Dir = Root()]()
	{
		FString Why;
		TArray<int32> Changed;
		IPlatformFile& Disk = IPlatformFile::GetPlatformPhysical();
		Disk.CreateDirectoryTree(*(Dir / TEXT("Update/new")));
		Disk.CreateDirectoryTree(*(Dir / TEXT("Update/old")));
		TMap<FString, TUniquePtr<IFileHandle>> Open;
		auto From = [&](const FString& F) -> IFileHandle*
		{
			TUniquePtr<IFileHandle>* X = Open.Find(F);
			return X ? X->Get() : Open.Add(F, TUniquePtr<IFileHandle>(Disk.OpenRead(*F, true))).Get();
		};
		TArray<uint8> Raw, Tight;
		for (int32 I = 0; I < B->Files.Num() && Why.IsEmpty() && *Live; ++I)
		{
			if (Ok.Contains(I)) { continue; }
			const FFile& F = B->Files[I];
			TUniquePtr<IFileHandle> Out(Disk.OpenWrite(*(Dir / FString::Printf(TEXT("Update/new/%d"), I))));
			if (!Out) { Why = TEXT("The new files could not be written."); break; }
			for (const int32 K : F.Pieces)
			{
				const FPiece& P = B->Pieces[K];
				Raw.SetNumUninitialized(P.Size, EAllowShrinking::No);
				bool bGood = false;
				if (const FHave* X = H.Find(P.Hash))
				{
					IFileHandle* R = From(Dir / X->File);
					bGood = R && R->Seek(X->At) && R->Read(Raw.GetData(), P.Size);
				}
				else if (P.Pack >= 0)
				{
					IFileHandle* R = From(Dir / TEXT("Update") / B->Packs[P.Pack].Name());
					Tight.SetNumUninitialized(P.Packed, EAllowShrinking::No);
					bGood = R && R->Seek(P.At) && R->Read(P.Packed == P.Size ? Raw.GetData() : Tight.GetData(), P.Packed) && (P.Packed == P.Size || FOodleDataCompression::Decompress(Raw.GetData(), P.Size, Tight.GetData(), P.Packed));
				}
				if (!bGood || FBlake3::HashBuffer(Raw.GetData(), P.Size) != P.Hash) { Why = TEXT("A piece of the update did not fit. Try again."); break; }
				if (!Out->Write(Raw.GetData(), P.Size)) { Why = TEXT("The new files could not be written. Is the disk full?"); break; }
				if (!*Live) { return; }
				Done += P.Size;
			}
			if (Why.IsEmpty() && !Out->Flush(true)) { Why = TEXT("The new files could not be written. Is the disk full?"); }
			Changed.Add(I);
		}
		// archives that the new version no longer has would still be read, so they go
		TArray<FString> Gone, Paks;
		const FString Sub = TEXT("BlockStrikeUE/Content/Paks");
		IFileManager::Get().FindFiles(Paks, *(Dir / Sub / TEXT("*")), true, false);
		for (const FString& P : Paks)
		{
			const FString R = Sub / P;
			if (IsSafe(R) && !B->Files.ContainsByPredicate([&R](const FFile& F) { return F.Path == R; })) { Gone.Add(R); }
		}
		AsyncTask(ENamedThreads::GameThread, [Weak, Why, Changed, Gone]()
		{
			if (UBSUpdate* U = Weak.Get()) { if (Why.IsEmpty()) { U->Swap(Changed, Gone); } else { U->Fail(Why); } }
		});
	});
}

/** The archives are locked while the game runs, so a small script waits for it to close, moves the files and starts it again. If any file won't move, all of them go back. */
void UBSUpdate::Swap(const TArray<int32>& Changed, const TArray<FString>& Gone)
{
	const FString Sys = TEXT("%SystemRoot%\\System32\\");
	FString Do, Undo;
	auto Win = [](FString P) { P.ReplaceInline(TEXT("/"), TEXT("\\")); return P; };
	for (const int32 I : Changed)
	{
		const FString P = Win(Book->Files[I].Path), D = Win(FPaths::GetPath(Book->Files[I].Path));
		const bool bNew = !IFileManager::Get().FileExists(*(Root() / Book->Files[I].Path));
		if (bNew && !D.IsEmpty()) { Do += FString::Printf(TEXT("if not exist \"%s\" mkdir \"%s\"\r\n"), *D, *D); }
		if (!bNew) { Do += FString::Printf(TEXT("call :mv \"%s\" \"Update\\old\\%d\" || goto undo\r\n"), *P, I); }
		Do += FString::Printf(TEXT("call :mv \"Update\\new\\%d\" \"%s\" || goto undo\r\n"), I, *P);
		Undo += bNew ? FString::Printf(TEXT("if not exist \"Update\\new\\%d\" del \"%s\"\r\n"), I, *P) : FString::Printf(TEXT("if exist \"Update\\old\\%d\" move /y \"Update\\old\\%d\" \"%s\" >nul\r\n"), I, I, *P);
	}
	for (int32 I = 0; I < Gone.Num(); ++I)
	{
		Do += FString::Printf(TEXT("call :mv \"%s\" \"Update\\old\\x%d\" || goto undo\r\n"), *Win(Gone[I]), I);
		Undo += FString::Printf(TEXT("if exist \"Update\\old\\x%d\" move /y \"Update\\old\\x%d\" \"%s\" >nul\r\n"), I, I, *Win(Gone[I]));
	}
	const FString S = FString::Printf(TEXT("@echo off\r\nset N=0\r\n:wait\r\n%stasklist.exe /fi \"pid eq %u\" /nh 2>nul | %sfind.exe \"%u\" >nul\r\nif errorlevel 1 goto go\r\nset /a N+=1\r\nif %%N%% gtr 60 exit\r\n%sping.exe -n 2 127.0.0.1 >nul\r\ngoto wait\r\n:go\r\n"), *Sys, FPlatformProcess::GetCurrentProcessId(), *Sys, FPlatformProcess::GetCurrentProcessId(), *Sys)
		+ Do + TEXT("echo ok> Update\\done.txt\r\nstart \"\" \"BlockStrike.exe\" -BSUpdated\r\nexit\r\n:undo\r\n") + Undo
		+ TEXT("start \"\" \"BlockStrike.exe\" -BSUpdateFailed\r\nexit\r\n:mv\r\nset K=0\r\n:mv2\r\nmove /y %1 %2 >nul 2>nul && exit /b 0\r\nset /a K+=1\r\nif %K% gtr 12 exit /b 1\r\n") + Sys + TEXT("ping.exe -n 2 127.0.0.1 >nul\r\ngoto mv2\r\n");
	const FString Dir = Root();
	if (!FFileHelper::SaveStringToFile(S, *(Dir / TEXT("Update/swap.cmd")), FFileHelper::EEncodingOptions::ForceAnsi))
	{
		Fail(TEXT("The new files could not be written."));
		return;
	}
	Now = EState::Closing;
	const UBSAssets* As = GetGameInstance()->GetSubsystem<UBSAssets>();
	if (As && As->bInMatch)
	{
		// nobody is thrown out of a match for it
		Now = EState::Waiting;
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this, As](float) { if (As->bInMatch) { return true; } Close(); return false; }), 1.f);
		return;
	}
	Close();
}

void UBSUpdate::Close()
{
	Now = EState::Closing;
	const FString Dir = Root();
	// backslashes only: cmd takes a / in its own path for an option, and /cmd.exe for "run md .exe"
	const FString Shell = FPlatformMisc::GetEnvironmentVariable(TEXT("SystemRoot")).Replace(TEXT("/"), TEXT("\\")) + TEXT("\\System32\\cmd.exe");
	FProcHandle H = FPlatformProcess::CreateProc(*Shell, TEXT("/d /c Update\\swap.cmd"), true, true, true, nullptr, 0, *Dir, nullptr);
	if (!H.IsValid())
	{
		Fail(TEXT("The update could not be started."));
		return;
	}
	FPlatformProcess::CloseProc(H);
	UE_LOG(LogTemp, Display, TEXT("Block Strike: closing for the update"));
	UKismetSystemLibrary::QuitGame(GetGameInstance(), nullptr, EQuitPreference::Quit, true);
}

// ---------------------------------------------------------------- on the owner's PC

int32 UBSReleaseCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	const FString Home = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("ForFriend")), From = Home / TEXT("Windows"), Out = Home / TEXT("Update");
	const FString V = UBSUpdate::Mine();
	auto Stop = [](const FString& Why) { UE_LOG(LogTemp, Error, TEXT("Block Strike: release: %s"), *Why); return 1; };
	if (V.IsEmpty()) { return Stop(TEXT("no version")); }

	// the versions that are out, from the first that anyone may still have
	FString Oldest;
	FFileHelper::LoadFileToString(Oldest, *(FPaths::ProjectDir() / TEXT("Setup/oldest.txt")));
	Oldest.TrimStartAndEndInline();
	TArray<TSharedPtr<FManifest>> Old;
	TArray<FString> Names;
	IFileManager::Get().FindFiles(Names, *(Out / TEXT("*.manifest")), true, false);
	for (const FString& N : Names)
	{
		TArray<uint8> D;
		TSharedPtr<FManifest> M = MakeShared<FManifest>();
		FFileHelper::LoadFileToArray(D, *(Out / N));
		FMemoryReader Ar(D, true);
		if (!M->Serialize(Ar)) { return Stop(TEXT("can't read ") + N); }
		if (M->Version == V) { continue; } // made again before it went out
		if (Newer(Oldest, M->Version)) { continue; } // nobody has that one any more
		if (!Newer(V, M->Version)) { return Stop(M->Version + TEXT(" is already out: raise ProjectVersion in DefaultGame.ini")); }
		Old.Add(M);
	}
	Old.Sort([](const TSharedPtr<FManifest>& A, const TSharedPtr<FManifest>& B) { return Newer(B->Version, A->Version); });

	// what must never leave this PC
	TArray<TArray<uint8>> Secret;
	TArray<FString> Lines;
	FFileHelper::LoadFileToStringArray(Lines, *(FPaths::ProjectContentDir() / TEXT("Online/EpicKeys.ini")));
	for (const FString& L : Lines)
	{
		FString K, X;
		if (L.StartsWith(TEXT(";")) || !L.Split(TEXT("="), &K, &X)) { continue; }
		X.TrimStartAndEndInline();
		if (X.Len() < 8) { continue; }
		TArray<uint8> A, W;
		for (const TCHAR C : X) { A.Add(uint8(C)); W.Add(uint8(C)); W.Add(0); }
		Secret.Add(A); Secret.Add(W);
	}

	FManifest M;
	M.Version = V;
	TArray<FString> All;
	IFileManager::Get().FindFilesRecursive(All, *From, TEXT("*"), true, false);
	All.Sort();
	struct FWhere { int32 File; int64 At; };
	TMap<FBlake3Hash, int32> Index;
	TArray<FWhere> Where;
	for (const FString& Full : All)
	{
		FString P = Full;
		FPaths::MakePathRelativeTo(P, *(From + TEXT("/")));
		if (P.EndsWith(TEXT(".pdb")) || P.StartsWith(TEXT("Manifest_")) || P == TEXT("version.txt") || P.StartsWith(TEXT("Update/")) || P.Contains(TEXT("/Content/Online/")) || P.Contains(TEXT("/Saved/"))) { continue; }
		if (!IsSafe(P)) { return Stop(TEXT("a name that can't be used: ") + P); }
		TArray<FCut> C;
		if (!Cut(Full, C, [](int64) {})) { return Stop(TEXT("can't read ") + P); }
		FFile& F = M.Files.AddDefaulted_GetRef();
		F.Path = P;
		for (const FCut& X : C)
		{
			const int32* I = Index.Find(X.Hash);
			int32 K = I ? *I : -1;
			if (K < 0)
			{
				FPiece N; N.Hash = X.Hash; N.Size = X.Size;
				K = M.Pieces.Add(N);
				Index.Add(X.Hash, K);
				Where.Add({ M.Files.Num() - 1, X.At });
			}
			F.Pieces.Add(K);
			F.Size += X.Size;
		}
	}
	if (M.Files.Num() < 5) { return Stop(TEXT("the packaged game is not there")); }
	const FFile* Exe = M.Files.FindByPredicate([](const FFile& F) { return F.Path.EndsWith(TEXT("Shipping.exe")); });
	if (!Exe) { return Stop(TEXT("no game among the files")); }

	// a piece that every version so far has is on every disk already
	TMap<FBlake3Hash, int32> Seen;
	TMap<FBlake3Hash, TPair<int32, int32>> Hosted; // release, piece
	for (int32 R = 0; R < Old.Num(); ++R)
	{
		for (int32 K = 0; K < Old[R]->Pieces.Num(); ++K)
		{
			const FPiece& P = Old[R]->Pieces[K];
			++Seen.FindOrAdd(P.Hash);
			if (P.Pack >= 0) { Hosted.Add(P.Hash, { R, K }); }
		}
	}
	TMap<FBlake3Hash, int32> PackOf;
	auto UsePack = [&](const FPack& P) { const int32* I = PackOf.Find(P.Hash); return I ? *I : PackOf.Add(P.Hash, M.Packs.Add(P)); };
	IFileManager::Get().MakeDirectory(*(Out / TEXT("packs")), true);
	int64 Fresh = 0, Raw = 0;
	int32 Reused = 0;
	TArray<uint8> Box;
	TArray<int32> InBox;
	auto Shut = [&]() -> bool
	{
		if (!Box.Num()) { return true; }
		FPack P; P.Hash = FBlake3::HashBuffer(Box.GetData(), Box.Num()); P.Size = Box.Num();
		const int32 I = UsePack(P);
		for (const int32 K : InBox) { M.Pieces[K].Pack = I; }
		Fresh += Box.Num();
		const bool bOk = FFileHelper::SaveArrayToFile(Box, *(Out / TEXT("packs") / P.Name()));
		Box.Reset(); InBox.Reset();
		return bOk;
	};
	TArray<int32> Todo;
	for (int32 K = 0; Old.Num() && K < M.Pieces.Num(); ++K)
	{
		FPiece& P = M.Pieces[K];
		if (Seen.FindRef(P.Hash) == Old.Num()) { continue; }
		if (const TPair<int32, int32>* H = Hosted.Find(P.Hash))
		{
			const FManifest& O = *Old[H->Key];
			const FPiece& Q = O.Pieces[H->Value];
			P.Pack = UsePack(O.Packs[Q.Pack]); P.At = Q.At; P.Packed = Q.Packed;
			++Reused;
			continue;
		}
		Todo.Add(K);
	}
	const int32 Batch = 64;
	for (int32 S = 0; S < Todo.Num(); S += Batch)
	{
		const int32 N = FMath::Min(Batch, Todo.Num() - S);
		TArray<TArray<uint8>> Tight;
		Tight.SetNum(N);
		std::atomic<int32> Bad{0}, Leak{0};
		ParallelFor(N, [&](int32 I)
		{
			const int32 K = Todo[S + I];
			const FPiece& P = M.Pieces[K];
			TArray<uint8> R;
			R.SetNumUninitialized(P.Size);
			TUniquePtr<IFileHandle> F(IPlatformFile::GetPlatformPhysical().OpenRead(*(From / M.Files[Where[K].File].Path)));
			if (!F || !F->Seek(Where[K].At) || !F->Read(R.GetData(), P.Size) || FBlake3::HashBuffer(R.GetData(), P.Size) != P.Hash) { ++Bad; return; }
			for (const TArray<uint8>& X : Secret)
			{
				for (const uint8* A = R.GetData(), *End = A + R.Num() - X.Num(); A <= End;)
				{
					A = static_cast<const uint8*>(memchr(A, X[0], size_t(End - A + 1)));
					if (!A) { break; }
					if (!FMemory::Memcmp(A, X.GetData(), X.Num())) { ++Leak; return; }
					++A;
				}
			}
			TArray<uint8>& T = Tight[I];
			T.SetNumUninitialized(FOodleDataCompression::CompressedBufferSizeNeeded(P.Size));
			const int64 L = FOodleDataCompression::Compress(T.GetData(), T.Num(), R.GetData(), P.Size, FOodleDataCompression::ECompressor::Kraken, FOodleDataCompression::ECompressionLevel::Optimal2);
			if (L > 0 && L < P.Size) { T.SetNum(int32(L)); } else { T = MoveTemp(R); }
		});
		if (Leak) { return Stop(TEXT("the Epic keys are inside the packaged game: nothing was written that may be published")); }
		if (Bad) { return Stop(TEXT("a file changed while it was read")); }
		for (int32 I = 0; I < N; ++I)
		{
			FPiece& P = M.Pieces[Todo[S + I]];
			Raw += P.Size;
			if (Box.Num() + Tight[I].Num() > 16 * 1024 * 1024 && !Shut()) { return Stop(TEXT("can't write a pack")); }
			P.At = Box.Num(); P.Packed = Tight[I].Num();
			Box.Append(Tight[I]);
			InBox.Add(Todo[S + I]);
		}
	}
	if (!Shut()) { return Stop(TEXT("can't write a pack")); }

	TArray<uint8> D;
	FMemoryWriter Ar(D, true);
	M.Serialize(Ar);
	FString Notes;
	FFileHelper::LoadFileToString(Notes, *(FPaths::ProjectDir() / TEXT("Setup/notes.txt")));
	TSharedRef<FJsonObject> J = MakeShared<FJsonObject>();
	J->SetStringField(TEXT("version"), V);
	J->SetStringField(TEXT("manifest"), V + TEXT(".manifest"));
	J->SetStringField(TEXT("hash"), LexToString(FBlake3::HashBuffer(D.GetData(), D.Num())).ToLower());
	J->SetNumberField(TEXT("mb"), FMath::CeilToInt32(Fresh / 1048576.0));
	J->SetStringField(TEXT("notes"), Notes.TrimStartAndEnd());
	TArray<TSharedPtr<FJsonValue>> Need;
	for (const FPack& P : M.Packs) { Need.Add(MakeShared<FJsonValueString>(P.Name())); }
	J->SetArrayField(TEXT("packs"), Need);
	FString Text;
	FJsonSerializer::Serialize(J, TJsonWriterFactory<>::Create(&Text));
	if (!FFileHelper::SaveArrayToFile(D, *(Out / V + TEXT(".manifest"))) || !FFileHelper::SaveStringToFile(Text, *(Out / TEXT("latest.json")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) { return Stop(TEXT("can't write the list")); }
	const FString Said = FString::Printf(TEXT("release %s: %d files, %d pieces, %d earlier versions; %d pieces new (%.1f MB, %.1f MB packed), %d reused, %d packs in all, keys checked: %d"), *V, M.Files.Num(), M.Pieces.Num(), Old.Num(), Todo.Num(), Raw / 1048576.0, Fresh / 1048576.0, Reused, M.Packs.Num(), Secret.Num() / 2);
	UE_LOG(LogTemp, Display, TEXT("Block Strike: %s"), *Said);
	FFileHelper::SaveStringToFile(Said, *(FPaths::ProjectSavedDir() / TEXT("release.txt")));
#endif
	return 0;
}
