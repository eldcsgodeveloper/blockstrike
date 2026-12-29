#pragma once

#include "CoreMinimal.h"

struct FBSMap;

/** Four bots with names who remember how the people here play: where they wait, where they go, where they kill from. Kept in BSSave::Folder()/Rivals.json on the host's PC. */
class FBSRivals
{
public:
	enum { Vex, Marrow, Tallow, Sable, Num };
	static const TCHAR* Name(int32 I);
	/** What he carries: weapon=finish. */
	static TArray<FString> Kit(int32 I);
	static int32 Gun(int32 I, uint8 Team);
	static int32 Knife(int32 I);

	/** The file: the four have their own memory, every other bot shares one. */
	FString File = TEXT("Rivals.json");
	void Load();
	void Save() const;
	/** People against them, matches. */
	int32 Won = 0, Lost = 0;
	/** 2 is hard: they start there, train after a defeat, and never go back to being beginners. */
	float Skill() const { return FMath::Clamp(2.f + 0.12f * (Season - 1) + 0.17f * (Won - Lost) + 0.03f * (Won + Lost), 1.75f, 3.f); }

	/** A season goes to whoever wins five matches first. The next one starts with better opponents. */
	enum { ToWin = 5 };
	int32 Season = 1, SWon = 0, SLost = 0;
	/** This season, against each of them: how often people killed him, and how often he killed people. */
	int32 Fell_[Num] = {}, Got[Num] = {};
	/** Whom each of them has it in for: the person who killed him most, last match. */
	FString Hates[Num];
	void SawDuel(int32 Who, const FString& Person, bool bHeDied);
	/** The match is over. Returns 1 if the people have won the season with it, -1 if they have lost it, 0 otherwise. */
	int32 EndMatch(bool bPeople);
	FString Greeting() const { return Season == 1 && !SWon && !SLost ? FString(TEXT("Vex, Marrow, Tallow and Sable")) : FString::Printf(TEXT("Season %d.  You %d, them %d"), Season, SWon, SLost); }

	// what they see; site 0 A, 1 B, 2 the middle; weight 1 is one round
	void SawHold(const FBSMap& M, int32 Site);
	void SawHit(const FBSMap& M, int32 Site);
	void SawKill(const FBSMap& M, uint8 Team, const FVector& From);
	/** A person with the bomb side reached a site, so many seconds in. */
	void SawTime(const FBSMap& M, float Seconds);
	/** A bot fell to a person here, or got one from here. */
	void SawFell(const FBSMap& M, uint8 Team, const FVector& At);
	void SawDid(const FBSMap& M, uint8 Team, const FVector& At);
	/** A person's grenade came down here; kind 0 explosive, 1 flash, 2 smoke. */
	void SawNade(const FBSMap& M, int32 Kind, const FVector& At);
	/** One of their own plans, and whether it worked. */
	void SawPlan(const FBSMap& M, int32 Site, int32 Way, int32 Tactic, bool bWon);
	/** Older things count for less. */
	void Fade(const FBSMap& M);

	// what they make of it
	int32 PickSite(const FBSMap& M, bool& bKnew) const;
	int32 PickWay(const FBSMap& M, int32 Site) const;
	int32 PickPost(const FBSMap& M, int32 Number, bool& bKnew) const;
	/** Site, way and manner together: what has worked against these people, away from where they wait, and now and then something new. */
	void PickPlan(const FBSMap& M, int32& Site, int32& Way, int32& Tactic, bool& bKnew) const;
	/** How good a place to stand this has been, 1 to begin with. */
	float Worth(const FBSMap& M, uint8 Team, const FVector& At) const;
	/** How often their grenades of that kind come down near here. */
	float Usual(const FBSMap& M, int32 Kind, const FVector& At, float Near = 700.f) const;
	/** When they usually arrive, in seconds; 0: not known yet. */
	float Arrive(const FBSMap& M) const;
	/** Where the people of this side like to shoot from, the worst first. */
	TArray<FVector> Hot(const FBSMap& M, uint8 Team) const;
	FString Tell(const FBSMap& M) const;

private:
	struct FMemory
	{
		float Hold[3] = { 0.f, 0.f, 0.f }, Hit[2] = { 0.f, 0.f };
		/** The last few rounds only, so a change of mind is noticed. */
		float Hold2[3] = { 0.f, 0.f, 0.f }, Hit2[2] = { 0.f, 0.f };
		/** Mean time of arrival, and how many it was made from. */
		float When[2] = { 0.f, 0.f };
		/** For each site, way (4) and manner (3): how often it worked and how often not. */
		float Plan[48] = {};
		/** Spots: where people shoot from. Fell and Did: where bots of a side die and kill. Util: where people's grenades land. */
		TMap<int32, float> Spots[2], Fell[2], Did[2], Util[3];
	};
	TMap<FString, FMemory> Maps;
	/** This match only. */
	TMap<FString, int32> Beat[Num];
	static FString Key(const FBSMap& M);
	const FMemory* Of(const FBSMap& M) const { return Maps.Find(Key(M)); }
};
