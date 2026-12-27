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
	/** 0 easy .. 2 hard and a little past it: they train after a defeat. */
	float Skill() const { return FMath::Clamp(1.f + 0.14f * (Won - Lost) + 0.02f * (Won + Lost), 0.6f, 2.3f); }

	// what they see; site 0 A, 1 B, 2 the middle; weight 1 is one round
	void SawHold(const FBSMap& M, int32 Site);
	void SawHit(const FBSMap& M, int32 Site);
	void SawKill(const FBSMap& M, uint8 Team, const FVector& From);
	/** Older things count for less. */
	void Fade(const FBSMap& M);

	// what they make of it
	int32 PickSite(const FBSMap& M, bool& bKnew) const;
	int32 PickWay(const FBSMap& M, int32 Site) const;
	int32 PickPost(const FBSMap& M, int32 Number, bool& bKnew) const;
	/** Where the people of this side like to shoot from, the worst first. */
	TArray<FVector> Hot(const FBSMap& M, uint8 Team) const;
	FString Tell(const FBSMap& M) const;

private:
	struct FMemory { float Hold[3] = { 0.f, 0.f, 0.f }, Hit[2] = { 0.f, 0.f }; TMap<int32, float> Spots[2]; };
	TMap<FString, FMemory> Maps;
	static FString Key(const FBSMap& M);
	const FMemory* Of(const FBSMap& M) const { return Maps.Find(Key(M)); }
};
