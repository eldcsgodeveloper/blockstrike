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

	FString Code;
	FString Status;
	/** Epic wouldn't answer: the match is open under this PC's own address instead. */
	bool bDirect = false;

private:
	/** Tries a few times: Epic's servers have bad minutes. */
	void SignIn(TFunction<void(bool)> Then, int32 Try = 1);
	void SignInOnce(TFunction<void(bool)> Then);
	void Login(TFunction<void(bool)> Then, bool bRetry);
	void Find(const FString& Id, TFunction<void(bool, FString)> Then);
	bool Start();
	struct FImpl;
	TSharedPtr<FImpl> Impl;
};
