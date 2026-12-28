#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BSOnline.generated.h"

/**
 * Hosting through Epic Online Services: no open ports and no account to sign in to.
 * The host gets a six-letter code; a friend types it in. Players connect to each other
 * directly, or through Epic's relay when their routers won't allow that.
 */
UCLASS()
class UBSOnline : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UBSOnline* Get(const UObject* Context);
	virtual void Deinitialize() override;

	/** Whether the keys from dev.epicgames.com are filled in. */
	bool HasKeys();
	/** Signs in, then opens the map for friends and makes a code. Then runs with false when it can't. */
	void Host(TFunction<void(bool)> Then);
	void Join(const FString& Code, TFunction<void(bool, FString)> Then);
	/** Call once the hosted map is up. */
	void Announce();
	void StopHosting();
	/** Loads Epic's kit without signing in: the online test opens a match the way it goes when Epic is down. */
	bool Ready() { return Start(); }

	// ---- friends: small packets straight between two players, and a code to be found by
	/** Signs in without a word to the player, then can be found by his friend code for as long as the game runs. */
	void Beacon(TFunction<void(bool)> Then);
	/** This player as Epic knows him; empty until signed in. It stays the same on this PC. */
	FString MyId() const;
	/** Eight letters made from who somebody is, so a code can't be claimed by anyone else. */
	static FString FriendCode(const FString& Id);
	/** Who has this code; empty when he isn't there now. */
	void Lookup(const FString& Friend, TFunction<void(FString)> Then);
	bool Send(const FString& To, const TArray<uint8>& B, bool bSure);
	void Pump(TFunctionRef<void(const FString&, const TArray<uint8>&)> Do);
	/** Whether somebody may reach this PC at all. */
	TFunction<bool(const FString&)> Allow;

	FString Code;
	FString Status;
	/** Epic wouldn't answer: the match is open under this PC's own address instead. */
	bool bDirect = false;

private:
	/** Tries a few times: Epic's servers have bad minutes. */
	void SignIn(TFunction<void(bool)> Then, int32 Try = 1);
	void SignInOnce(TFunction<void(bool)> Then);
	void Login(TFunction<void(bool)> Then, bool bRetry);
	void Find(const FString& Id, TFunction<void(bool, FString)> Then, bool bQuiet = false);
	void OpenBeacon();
	TArray<TFunction<void(bool)>> Waiting;
	bool Start();
	struct FImpl;
	TSharedPtr<FImpl> Impl;
};
