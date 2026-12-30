#pragma once

#include "CoreMinimal.h"

/** One mission of the campaign: a map, a situation and the squad that waits there. First to Need rounds. */
struct FBSMission
{
	enum EKind { Attack, Defend, Retake, Hold, Hunt, Stand };
	enum ERule { Any, Pistols, Snipers };
	const TCHAR* Map;
	EKind Kind;
	/** Men on the people's side, and on the other. */
	int32 Mates, Foes;
	float Skill;
	int32 Rule = Any;
	/** They all carry long guns. */
	bool bScopes = false;
	int32 Need = 3;
	/** A bomb that is already down: its seconds. */
	float Fuse = 45.f;
	/** They are the people themselves: their finishes, guns and rounds. */
	bool bMirror = false;

	/** The side the people are on, all mission. */
	uint8 Home() const { return Kind == Attack || Kind == Hold || Kind == Hunt ? 0 : 1; }
	bool Down() const { return Kind == Retake || Kind == Hold; }
	const TCHAR* Name() const;
	/** What to do, in a few words. %s is a site or a man. */
	const TCHAR* Task() const;
	int32 Stars(int32 Lost) const { return Lost == 0 ? 3 : Lost < (Need + 1) / 2 ? 2 : 1; }
};

/** Three missions each; the last man standing is the first name. */
struct FBSSquad
{
	const TCHAR* Name;
	const TCHAR* Skin;
	const TCHAR* Men[6];
	const TCHAR* Hello;
	const TCHAR* Bye;
	uint32 Colour;
};

namespace BSCamp
{
	constexpr int32 Each = 3, Squads = 5, Num = Each * Squads;
	const FBSMission& Mission(int32 I);
	const FBSSquad& Squad(int32 I);
}
