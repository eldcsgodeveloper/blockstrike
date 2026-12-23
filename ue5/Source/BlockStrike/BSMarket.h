#pragma once

#include "CoreMinimal.h"
#include "BSMarket.generated.h"

/** Something for sale on the host's market. */
USTRUCT()
struct FBSListing
{
	GENERATED_BODY()
	UPROPERTY() int32 Id = 0;
	UPROPERTY() FString Seller;
	UPROPERTY() FString Name;
	UPROPERTY() FString Skin;
	UPROPERTY() int32 Price = 0;
};

/**
 * The market lives on the host's PC, in Saved/Market.json. Whatever a player is owed waits there as a numbered receipt until his game
 * says it has it, so a lost connection can neither lose nor double anything.
 */
class FBSMarket
{
public:
	struct FOwed { int32 N = 0; FString Who; int32 Coins = 0; FString Skin; };
	static FBSMarket& Get();
	TArray<FBSListing> List;
	TArray<FOwed> Owed;
	void Sell(const FString& Who, const FString& Name, const FString& Skin, int32 Price);
	/** The buyer pays by a receipt with a minus sign. Taking your own listing back costs nothing. */
	bool Buy(const FString& Who, int32 Id);
	void Have(const FString& Who, int32 N);

private:
	FBSMarket();
	void Save() const;
	int32 Next = 1;
};
