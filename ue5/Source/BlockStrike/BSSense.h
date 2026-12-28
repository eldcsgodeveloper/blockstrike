#pragma once

#include "CoreMinimal.h"

struct FBSMap;

/** What can be seen from where on a map: worked out once, asked many times a second. */
class FBSSense
{
public:
	static TSharedPtr<FBSSense> Of(const FBSMap& M);
	/** Can a man on one square see a man standing on the other? */
	bool Sees(int32 A, int32 B) const;
	/** The cheapest way, where a step costs one and whatever Extra says on top. */
	bool Path(const FBSMap& M, int32 From, int32 To, TFunctionRef<float(int32)> Extra, TArray<FVector>& Out) const;
	/** The nearest square a few steps away that can't be seen from there. -1: none. */
	int32 Hide(const FBSMap& M, int32 From, int32 Threat, int32 Steps) const;
	/** A square near me from which the foe can be seen, from another side than my mate sees him. */
	int32 Flank(const FBSMap& M, int32 From, int32 Mate, int32 Foe, int32 Steps) const;
	/** The next angle: what comes into view a few steps on that can't be seen yet, the worst of it. Heat says how bad a square is. */
	bool Angle(const FBSMap& M, int32 From, int32 Ahead, const FVector& Dir, const TMap<int32, float>& Heat, FVector& Out) const;

private:
	int32 W = 0, H = 0, N = 0;
	TArray<int32> Idx, Cells;
	TArray<uint32> Bits;
	/** Squares within so many steps on foot, with how many. */
	void Around(const FBSMap& M, int32 From, int32 Steps, TArray<TPair<int32, int32>>& Out) const;
};
