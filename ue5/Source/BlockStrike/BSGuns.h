#pragma once

#include "CoreMinimal.h"

/** The same numbers as the browser game. Distances in cm, angles in degrees. */
struct FBSGun
{
	const TCHAR* Key;
	const TCHAR* Name;
	const TCHAR* Snd; // whose sounds it borrows
	int32 Slot; // 1 rifle, 2 pistol, 3 knife, 4 grenade
	int32 Mag, Reserve;
	float Interval, Damage, Reload, Speed, Base, Move, Air, PScale, YawAmp, Kick, KickRot, Falloff, Pen, Loud;
	bool bSniper, bSemi, bQuiet;
};

namespace BSGuns
{
	enum { AK, G3, M4, G36, AWP, R700, Deagle, Karambit, M9, Butterfly, Flip, Stiletto, Bowie, Kestrel, HE, Flash, Smoke, Num };
#define BS_AK 1, 30, 90, 0.1f, 36.f, 2.45f, 600.f, 0.12f, 4.6f, 7.f, 0.8f, 2.1f, 0.045f, 0.05f, 0.98f, 1.f, 45.f, false, false, false
#define BS_M4 1, 25, 75, 0.09f, 33.f, 3.f, 625.f, 0.09f, 3.9f, 7.f, 0.6f, 1.5f, 0.045f, 0.05f, 0.98f, 0.92f, 16.f, false, false, true
#define BS_AWP 1, 5, 30, 1.45f, 115.f, 3.6f, 520.f, 0.03f, 9.f, 14.f, 0.2f, 0.f, 0.09f, 0.14f, 0.98f, 1.5f, 70.f, true, false, false
#define BS_KNIFE 3, 0, 0, 0.45f, 40.f, 0.f, 700.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, false, false, true
#define BS_NADE 4, 0, 0, 0.7f, 0.f, 0.f, 650.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, false, false, true
	inline const FBSGun List[Num] = {
		{ TEXT("ak"), TEXT("AK-47"), TEXT("ak"), BS_AK }, { TEXT("g3"), TEXT("G3A3"), TEXT("ak"), BS_AK },
		{ TEXT("m4"), TEXT("M4A1-S"), TEXT("m4"), BS_M4 }, { TEXT("g36"), TEXT("G36C"), TEXT("m4"), BS_M4 },
		{ TEXT("awp"), TEXT("AWP"), TEXT("awp"), BS_AWP }, { TEXT("r700"), TEXT("R700"), TEXT("awp"), BS_AWP },
		{ TEXT("deagle"), TEXT("Desert Eagle"), TEXT("deagle"), 2, 7, 35, 0.24f, 38.f, 2.2f, 640.f, 0.35f, 5.5f, 11.f, 0.f, 0.f, 0.08f, 0.3f, 0.92f, 1.05f, 55.f, false, true, false },
		{ TEXT("karambit"), TEXT("Karambit"), TEXT(""), BS_KNIFE }, { TEXT("m9"), TEXT("M9 Bayonet"), TEXT(""), BS_KNIFE }, { TEXT("butterfly"), TEXT("Butterfly Knife"), TEXT(""), BS_KNIFE },
		{ TEXT("flip"), TEXT("Flip Knife"), TEXT(""), BS_KNIFE }, { TEXT("stiletto"), TEXT("Stiletto"), TEXT(""), BS_KNIFE }, { TEXT("bowie"), TEXT("Bowie Knife"), TEXT(""), BS_KNIFE }, { TEXT("kestrel"), TEXT("Kestrel"), TEXT(""), BS_KNIFE },
		{ TEXT("he"), TEXT("HE grenade"), TEXT(""), BS_NADE }, { TEXT("flash"), TEXT("Flashbang"), TEXT(""), BS_NADE }, { TEXT("nade"), TEXT("Smoke grenade"), TEXT(""), BS_NADE } };
#undef BS_AK
#undef BS_M4
#undef BS_AWP
#undef BS_KNIFE
#undef BS_NADE
	/** Weapon number for "the bomb" in the kill feed. */
	constexpr int32 Bomb = 100;
}
