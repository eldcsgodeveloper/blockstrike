#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BSProfile.generated.h"

/** One finish, from Content/Data/skins.json. */
struct FBSSkin
{
	FString Id, Weapon, Name, Rarity, Case;
	/** The first of the same finish on other knives. */
	FString Fam;
	bool bAnim = false, bGen = false;
	float Coat = 0.4f, Relief = 1.f, Wear = 0.2f, Brush = 0.f;
	bool bGlow = false;
	/** A finish that moves: its shader and the numbers it wants. */
	FString Fx;
	TArray<float> C, V, Q, B, Off;
};

/** What the number of a finish makes of it: how much fade, which kind of Doppler, how blue. */
struct FBSLook
{
	/** Has a picture of its own under this name; and what it is called. */
	FString Key, Word;
	float Worth = 1.f;
	bool bRare = false;
	TArray<float> C, V;
	/** The part of the pattern the knife is cut from. */
	float X = 0.f, Y = 0.f;
};
struct FBSCase { FString Id, Name; FLinearColor Colour; };
struct FBSChallenge { FString Key, Skin; int32 Goal = 1; FString Name, How; };
/** One line of the match history, and one Kill House run. */
struct FBSLog { FString Mode, Map, Result, Score; int32 Kills = 0, Deaths = 0, Change = 0; int64 When = 0; int32 Shots = 0, Hits = 0, Heads = 0; };
struct FBSRun { int32 Wave = 0, Kills = 0; FString With; int64 When = 0; };
struct FBSOwned { FString Uid, Skin; };

/** Where this player's things are kept: one folder for every copy of the game on this PC, so a new version or the packed one carries on where the last left off. */
namespace BSSave
{
	FString Folder();
	/** The settings file; made from the old one the first time. */
	const FString& Ini();
	/** A test run: it may look, but nothing is written. */
	bool IsTest();
}

/** What this player owns and has done. Kept in BSSave::Folder()/Profile.json, with the last good copy beside it. */
UCLASS()
class UBSProfile : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UBSProfile* Get(const UObject* Context);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static const TMap<FString, FBSSkin>& Skins();
	static const TArray<FString>& Order(); // the finishes in the order they were listed
	static const TArray<FBSCase>& Cases();
	static const TArray<FBSChallenge>& Challenges();
	/** A pattern number after a # belongs to the item, not the design. */
	static const FBSSkin* Find(const FString& Id);
	/** Always the same for the same number, on every PC. */
	static FBSLook LookOf(const FString& Id);
	/** "Fade 97%", "Doppler Ruby". */
	static FString NameOf(const FString& Id);
	/** Its picture: a rare look has one of its own. */
	static FString PicOf(const FString& Id);
	/** Every look that needs a picture of its own, as numbered ids. */
	static TArray<FString> Looks();
	static FLinearColor RarityColour(const FString& R);
	static FString RarityName(const FString& R);
	static int32 RarityRank(const FString& R); // 0 blue .. 4 gold, 5 challenge, 6 ranked, 7 the makers' own
	/** What a case costs. */
	static int32 Price(const FString& Case);
	/** How good ranked bots are for this rating, 0 easy, 1 normal, 2 hard and on to 3; and what to call it. */
	static float BotSkill(int32 Mmr);
	static FString BotWord(int32 Mmr);
	/** What reaching a rank gives, from Iron up, and what a number of ranked wins gives. */
	struct FStep { const TCHAR* Rank; int32 At; const TCHAR* Skin; };
	struct FWins { int32 At, Pays; };
	static TArrayView<const FStep> Steps();
	static TArrayView<const FWins> WinSteps();
	void Reward();
	static int32 SellPrice(const FString& Id);
	static FString WeaponKey(int32 Item);
	/** "Gold II", its colour, and how far through it. */
	static FString RankName(int32 Mmr, bool bPlaced, FLinearColor* Colour = nullptr, float* Part = nullptr);

	/** Written a moment later and off the game's own thread, so a kill never waits for the disk. */
	void Save() { bDirty = true; }
	void Flush(bool bNow);
	/** A test: nothing is written. */
	bool bPretend = false;
	void AddCoins(int32 N, const FString& Why);
	bool Gift(const FString& Mark, int32 N, const FString& Why);
	/** Pays for a case and draws from it. Returns an empty id when there aren't enough coins. */
	FString Open(const FString& Case);
	int32 Sell(const FString& Uid);
	/** Two of the same: numbered finishes count as one, but not a rare number. */
	static FString Kin(const FString& Skin);
	static bool Rare(const FString& Skin);
	/** Everything he has more than one of, one of each left: what is worn, on a gun, rare or can't be sold stays. */
	TArray<FString> Spares(const FString& Weapon = FString()) const;
	/** What they bring; sold in one go. */
	int32 SellAll(const TArray<FString>& Uids, bool bReally);
	void Equip(const FString& Skin);
	void Unequip(const FString& Weapon);
	FString Worn(const FString& Weapon) const { const FString* S = Equipped.Find(Weapon); return S ? *S : FString(); }
	int32 CountOf(const FString& Skin) const;
	/** Stickers: which copy is on which place of which gun ("ak:0"). A copy is in one place at a time and can be taken off again. */
	TMap<FString, FString> Stuck;
	FString StuckAt(const FString& Weapon, int32 Place) const;
	/** Copies not on any gun. */
	int32 Loose(const FString& Sticker) const;
	bool StickOn(const FString& Weapon, int32 Place, const FString& Sticker);
	void StickOff(const FString& Weapon, int32 Place);
	/** The picture beside his name: "photo", a sticker's id, or empty. */
	FString Pic;
	TArray<uint8> Photo;
	void SetPhoto(const TArray<uint8>& Jpeg);
	/** A code that opens something, once. */
	bool Redeem(const FString& Code);
	/** Codes made after this version came out: asks the list on GitHub, which holds only what codes turn into. Coins, once for each profile. */
	void RedeemOnline(const FString& Code, TFunction<void(bool)> Then);
	void Count(const FString& Challenge, int32 N = 1);
	int32 Done(const FBSChallenge& C) const;
	/** The campaign: how well mission I went, 0 to 3. */
	int32 Stars(int32 I) const { const int32* V = Counts.Find(FString::Printf(TEXT("cm%d"), I)); return V ? *V : 0; }
	bool MayPlay(int32 I) const { return I <= 0 || Stars(I - 1) > 0; }
	void EndMatch(bool bWon, int32 Theirs, float Margin, bool bRanked);
	void Note(const FBSLog& L);
	void Run(const FBSRun& R);
	/** Newest first, and the best runs first. */
	TArray<FBSLog> Log;
	TArray<FBSRun> Runs;
	bool Placed() const { return Played >= 5; }
	/** Every kind of match; Played and Wins are the ranked ones. */
	int32 Total = 0, TotalWins = 0;

	int32 Coins = 300, Mmr = 1000, Peak = 1000, Played = 0, Wins = 0, LastChange = 0, Kills = 0, Deaths = 0;
	FString Name;
	/** Who this is, for the market; made once. */
	FString Pid;
	/** Market receipts already taken, by host and number. */
	TSet<FString> Receipts;
	bool TakeReceipt(const FString& Host, int32 N, int32 Paid, const FString& Skin);
	TArray<FBSOwned> Items;
	TMap<FString, FString> Equipped;
	TMap<FString, int32> Counts;
	/** Shown on screen for a moment. */
	TArray<TPair<FString, float>> Notes;

private:
	bool Read(const FString& Path, bool bMore);
	void Adopt(const FString& Path);
	void TestDisk();
	FString Text() const;
	bool bDirty = false;
	double WroteAt = 0.0;
	FTSTicker::FDelegateHandle Tick_;
};
