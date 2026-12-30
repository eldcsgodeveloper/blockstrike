#include "BSCamp.h"

const TCHAR* FBSMission::Name() const
{
	static const TCHAR* N[] = { TEXT("ATTACK"), TEXT("DEFEND"), TEXT("RETAKE"), TEXT("HOLD"), TEXT("HUNT"), TEXT("LAST STAND") };
	return Rule == Pistols ? TEXT("PISTOLS ONLY") : Rule == Snipers ? TEXT("SNIPERS ONLY") : bMirror ? TEXT("MIRROR") : N[Kind];
}

const TCHAR* FBSMission::Task() const
{
	static const TCHAR* N[] = { TEXT("Plant the bomb"), TEXT("Stop the bomb"), TEXT("Defuse the bomb at %s"), TEXT("Guard the bomb at %s"), TEXT("%s is at %s"), TEXT("They keep coming") };
	return N[Kind];
}

const FBSMission& BSCamp::Mission(int32 I)
{
	using M = FBSMission;
	static const M L[Num] = {
		{ TEXT("dunes"), M::Defend, 4, 3, 0.8f },
		{ TEXT("souk"), M::Retake, 4, 3, 0.9f },
		{ TEXT("tube"), M::Attack, 4, 4, 1.f },

		{ TEXT("harbor_night"), M::Hold, 4, 4, 1.15f },
		{ TEXT("office"), M::Attack, 4, 4, 1.15f, M::Pistols },
		{ TEXT("tramline_rain"), M::Hunt, 4, 4, 1.25f },

		{ TEXT("alpine_snow"), M::Attack, 4, 4, 1.4f, M::Any, true },
		{ TEXT("castle"), M::Defend, 4, 4, 1.4f, M::Snipers },
		{ TEXT("villa"), M::Stand, 4, 6, 1.2f },

		{ TEXT("foundry"), M::Hold, 4, 6, 1.6f },
		{ TEXT("storm"), M::Retake, 4, 4, 1.7f, M::Any, false, 3, 32.f },
		{ TEXT("tramline"), M::Hunt, 4, 5, 1.8f },

		{ TEXT("hanok"), M::Attack, 4, 4, 2.1f },
		{ TEXT("harbor"), M::Retake, 4, 3, 2.1f },
		{ TEXT("dunes"), M::Attack, 4, 4, 2.4f, M::Any, false, 5, 45.f, true },
	};
	return L[FMath::Clamp(I, 0, Num - 1)];
}

const FBSSquad& BSCamp::Squad(int32 I)
{
	static const FBSSquad L[Squads] = {
		{ TEXT("STRAYS"), TEXT("cp_ak"), { TEXT("Rook"), TEXT("Jackal"), TEXT("Mutt"), TEXT("Burr"), TEXT("Fleck"), TEXT("Scab") }, TEXT("This street is ours."), TEXT("Keep the street."), 0xc9a25a },
		{ TEXT("NIGHTSHIFT"), TEXT("cp_deagle"), { TEXT("Moth"), TEXT("Soot"), TEXT("Wick"), TEXT("Hush"), TEXT("Owl"), TEXT("Lull") }, TEXT("You won't see us. You'll hear us."), TEXT("Lights on, then."), 0x7f8fd6 },
		{ TEXT("LONGWATCH"), TEXT("cp_awp"), { TEXT("Heron"), TEXT("Frost"), TEXT("Pike"), TEXT("Larch"), TEXT("Vale"), TEXT("Sleet") }, TEXT("We have watched you since you landed."), TEXT("Good eyes."), 0x9cc7d8 },
		{ TEXT("IRONWORKS"), TEXT("cp_m4"), { TEXT("Anvil"), TEXT("Slag"), TEXT("Rivet"), TEXT("Crane"), TEXT("Tong"), TEXT("Clinker") }, TEXT("Bring more men."), TEXT("You bent us. Nobody bends us."), 0xe07a3c },
		{ TEXT("RIVALS"), TEXT("cp_kar"), { TEXT("Vex"), TEXT("Marrow"), TEXT("Tallow"), TEXT("Sable"), TEXT("Echo"), TEXT("Double") }, TEXT("So you found the way here."), TEXT("Next season, then."), 0xd8503f },
	};
	return L[FMath::Clamp(I, 0, Squads - 1)];
}
