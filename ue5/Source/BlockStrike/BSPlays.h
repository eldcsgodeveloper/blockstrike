#pragma once

#include "CoreMinimal.h"

struct FBSDemo;

/** Rounds real players have played, for bots to follow: the way one went, where he stopped, which way he looked. Shipped in Content/Data/plays.json (made by tools/plays.py); every match with a person in it adds its own to BSSave::Folder()/Plays.json. */
struct FBSPlay
{
	uint8 Team = 0, Gun = 0, Kills = 0;
	/** Seconds he stayed there, and which way he looked. */
	float Hold = 2.f, Yaw = 0.f;
	TArray<FVector2f> Way;
	bool Snipes() const { return Gun == 4 || Gun == 5; }
};
/** A place somebody has been killed from. */
struct FBSAngle { FVector2f At; float Yaw = 0.f; uint8 Gun = 0; };

class FBSPlays
{
public:
	struct FMapPlays { TArray<FBSPlay> Plays; TArray<FBSAngle> Angles; };
	static const FMapPlays& Of(const FString& MapId);
	static void Learn(const FBSDemo& D);
	/** The same place by day, by night, in the rain. */
	static FString Base(const FString& MapId);

private:
	static TMap<FString, FMapPlays>& Own();
	static TMap<FString, FMapPlays>& All();
	static void Read(const FString& File, TMap<FString, FMapPlays>& To);
	static void Write();
};
