#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "Containers/Ticker.h"
#include "Hash/Blake3.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include <atomic>
#include "BSUpdate.generated.h"

/** A version of the game as a list of files cut into pieces. The cuts follow what is in the file, so a change in one place leaves the pieces around it as they were. */
namespace BSPatch
{
	struct FPiece
	{
		FBlake3Hash Hash;
		uint32 Size = 0;
		/** Where it can be fetched; pack -1: everyone who has the game already has it. Packed == Size: stored as it is. */
		int32 Pack = -1;
		uint32 At = 0, Packed = 0;
	};
	struct FFile
	{
		FString Path;
		int64 Size = 0;
		TArray<int32> Pieces;
	};
	struct FPack
	{
		FBlake3Hash Hash;
		uint32 Size = 0;
		FString Name() const { return LexToString(Hash).ToLower() + TEXT(".bin"); }
	};
	struct FManifest
	{
		FString Version;
		TArray<FPiece> Pieces;
		TArray<FFile> Files;
		TArray<FPack> Packs;
		bool Serialize(FArchive& Ar);
	};
	/** One piece of a file on this disk. */
	struct FCut { FBlake3Hash Hash; int64 At = 0; uint32 Size = 0; };
	bool Cut(const FString& File, TArray<FCut>& Out, TFunctionRef<void(int64)> Read);
	/** Whether A comes after B: 1.10 after 1.9. */
	bool Newer(const FString& A, const FString& B);
	/** Nothing in a list of files may lead out of the game's own folder. */
	bool IsSafe(const FString& Path);
}

/** Looks on GitHub for a newer version, fetches the pieces that this copy lacks, puts the new files together beside the old ones and swaps them once the game has closed. */
UCLASS()
class UBSUpdate : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	enum class EState : uint8 { Quiet, Asking, Newest, Ready, Files, Fetching, Building, Waiting, Closing, Failed };

	static UBSUpdate* Get(const UObject* Context);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static FString Mine();
	void Look();
	/** The button: fetches and installs, then starts the game again. */
	void Go();
	EState State() const { return Now; }
	bool Busy() const { return Now >= EState::Files && Now <= EState::Closing; }
	/** 0..1 through the present stage. */
	float Part() const;
	/** For the button. */
	FString Label() const;
	FString Problem, Next, Notes;
	int32 Megabytes = 0;
	/** For the test pictures. */
	void Pretend(EState S, float Part_);

private:
	typedef TSharedPtr<BSPatch::FManifest, ESPMode::ThreadSafe> FBook;
	void Fail(const FString& Why);
	void Ask(const FString& Url, TFunction<void(const TArray<uint8>&)> Then, TFunction<void(const FString&)> Else, int32 Tries = 3);
	void Scan();
	void Fetch();
	void Build();
	void Swap(const TArray<int32>& Changed, const TArray<FString>& Gone);
	void Close();
	void Tidy();
	FString Root() const;

	EState Now = EState::Quiet;
	FBook Book;
	/** Every piece on this disk, and the files whose content is already right. */
	struct FHave { FString File; int64 At = 0; };
	TMap<FBlake3Hash, FHave> Have;
	TSet<int32> Right;
	TArray<int32> Queue;
	int32 Flying = 0;
	int64 FetchAll = 0;
	std::atomic<int64> Done{0}, All{1};
	TSharedPtr<std::atomic<bool>, ESPMode::ThreadSafe> Alive;
	FString BookUrl, BookHash;
	FTSTicker::FDelegateHandle Tick_;
	double Asked = -1e9;
	bool bPretend = false;
};

/** Run by "4 Make File For Friend" once the game is packaged: compares it with the versions already out and writes what an update needs into ForFriend/Update. */
UCLASS()
class UBSReleaseCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	virtual int32 Main(const FString& Params) override;
};
