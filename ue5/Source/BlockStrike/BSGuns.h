#pragma once

#include "CoreMinimal.h"

/** The same numbers as the browser game. Distances in cm, angles in degrees. */
struct FBSGun
{
	const TCHAR* Key;
	const TCHAR* Name;
	int32 Slot; // 1 rifle, 2 pistol, 3 knife
	int32 Mag, Reserve;
	float Interval, Damage, Reload, Speed, Base, Move, Air, PScale, YawAmp, Kick, KickRot, Falloff;
	bool bSniper, bSemi;
};

namespace BSGuns
{
	enum { AK, M4, AWP, Deagle, Karambit, M9, Num };
	inline const FBSGun List[Num] = {
		{ TEXT("ak"), TEXT("AK-47"), 1, 30, 90, 0.1f, 36.f, 2.45f, 600.f, 0.12f, 4.6f, 7.f, 1.f, 3.2f, 0.045f, 0.05f, 0.98f, false, false },
		{ TEXT("m4"), TEXT("M4A1-S"), 1, 25, 75, 0.09f, 33.f, 3.f, 625.f, 0.09f, 3.9f, 7.f, 0.74f, 2.2f, 0.045f, 0.05f, 0.98f, false, false },
		{ TEXT("awp"), TEXT("AWP"), 1, 5, 30, 1.45f, 115.f, 3.6f, 520.f, 0.03f, 9.f, 14.f, 0.2f, 0.f, 0.09f, 0.14f, 0.98f, true, false },
		{ TEXT("deagle"), TEXT("Desert Eagle"), 2, 7, 35, 0.24f, 38.f, 2.2f, 640.f, 0.35f, 5.5f, 11.f, 0.f, 0.f, 0.08f, 0.3f, 0.92f, false, true },
		{ TEXT("karambit"), TEXT("Karambit"), 3, 0, 0, 0.45f, 40.f, 0.f, 700.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 1.f, false, false },
		{ TEXT("m9"), TEXT("M9 Bayonet"), 3, 0, 0, 0.45f, 40.f, 0.f, 700.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 1.f, false, false } };
}
