#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BSReport.generated.h"

/** What a match was like: the rounds, where people died, and how it ran on everybody's PC. The host writes it and sends it round. */
struct FBSReport
{
	struct FRound { uint8 Won = 0; FString Why; float Secs = 0.f; int32 Site = -1; float Planted = 0.f; };
	/** Bits: 1 the head, 2 a person died, 4 a person did it. */
	struct FDeath { float X = 0.f, Y = 0.f, Kx = 0.f, Ky = 0.f; uint8 Team = 0, Gun = 0, Bits = 0, Round = 0; float T = 0.f; };
	struct FMan { FString Key, Name, Pc; uint8 Team = 0; bool bBot = false; int32 Kills = 0, Deaths = 0; float Ping = 0.f, PingMax = 0.f; int32 PingN = 0; float Fps = 0.f, Low = 0.f, Worst = 0.f; int32 Hitches = 0, Stalls = 0, Drops = 0, Crashes = 0; };
	FString Map, Kind, Version;
	int64 At = 0;
	float Secs = 0.f;
	int32 T = 0, CT = 0;
	bool bWhole = false;
	TArray<FRound> Rounds;
	TArray<FDeath> Deaths;
	TArray<FMan> Men;

	/** What each person made of it: one to five, and a few words. */
	struct FNote { FString Name; int32 Stars = 0; FString Text; };
	TArray<FNote> Notes;
	FMan& Man(const FString& Key);
	FString Json() const;
	bool Read(const FString& Text);
	/** The same in words, to paste somewhere. */
	FString Words() const;
	/** Small enough to send: at most 2000 numbers. */
	TArray<uint32> Pack() const;
	bool Unpack(const TArray<uint32>& P);
};

/** What somebody thought of a match or a mission: kept apart from the reports, and carried to the PC the game is made on. */
struct FBSNote
{
	int64 At = 0;
	FString Who, Version, Map, Kind, About, Text;
	int32 Stars = 0;
	/** Already handed over. */
	bool bGiven = false;
	FString Json() const;
	bool Read(const FString& Line);
};

/** How the game runs on this PC, sent to the host after every round. */
USTRUCT()
struct FBSHow
{
	GENERATED_BODY()
	UPROPERTY() FString Pc;
	UPROPERTY() float Fps = 0.f;
	UPROPERTY() float Low = 0.f;
	UPROPERTY() float Worst = 0.f;
	UPROPERTY() uint16 Hitches = 0;
	UPROPERTY() uint16 Stalls = 0;
	UPROPERTY() uint16 Crashes = 0;
};

/** Keeps the reports of the last sixty matches, and notices when the game didn't close as it should. */
UCLASS()
class UBSReports : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UBSReports* Get(const UObject* Context);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	void Keep(const FBSReport& R);
	/** Somebody has said how the last match was. */
	void Rate(const FString& Name, int32 Stars, const FString& About, const FString& Text, const FString& Map, const FString& Kind);
	/** The same later, from the list of matches. */
	void RateOld(const FString& Name, const FBSReport& R, const FString& Text);
	/** What has been said on this PC and not handed over yet, one a line, at most 7000 letters. */
	FString Unsent();
	/** What was said on somebody else's PC. */
	void TakeNotes(const FString& Lines);
	/** The game is made on this PC: feedback comes together here. */
	static bool IsHome();
	/** What a note can be about. */
	static const TCHAR* Abouts[6];
	/** Every match of the last twelve hours, in words. */
	FString Lately() const;
	/** The report of a match that ended about then on this map, or null. */
	const FBSReport* Find(const FString& Map, int64 When) const;
	/** Rounds won by each side on this map, over every report kept here. */
	FIntPoint Sides(const FString& Map) const;
	/** What was going on, for the note that is left if the game stops here. */
	void Doing(const FString& What);
	int32 Crashes = 0;
	/** The last time it stopped by itself: what it was doing and what it said. */
	FString Last;
	/** This PC in a few words. */
	static FString Pc();

	/** One frame of a match. */
	void Frame(float Dt);
	void Fresh();
	FBSHow How() const;
	int32 Stalls = 0;

private:
	TArray<FBSReport> All;
	TArray<FBSNote> Said;
	void Put(const FBSNote& N);
	void SaveNotes() const;
	static FString Dir();
	static void Write(const FBSReport& R);
	static FString Flag();
	uint32 Bins[400] = {};
	uint32 N = 0;
	double Sum = 0.0;
	float Worst = 0.f;
	int32 Hitches = 0;
	FDelegateHandle Bad;
};
