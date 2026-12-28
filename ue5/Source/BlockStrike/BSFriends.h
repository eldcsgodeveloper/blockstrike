#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BSFriends.generated.h"

class FSocket;

/** One line of a conversation. */
struct FBSLine
{
	FString Text, Id;
	/** Set on an invitation: the code of the lobby. */
	FString Lobby;
	int64 At = 0;
	bool bMine = false;
	/** He has it. Until then it waits here and is sent again when he is there. */
	bool bThere = false;
};

struct FBSFriend
{
	enum EState { Friend, Asked, Asking };
	/** Who he is to Epic; empty for a code nobody has answered to yet. */
	FString Id, Code, Name;
	/** Asked: this player wrote to him. Asking: he wrote here. */
	int32 State = Friend;
	/** What he is doing, and the lobby that can be joined. */
	FString Doing, Lobby;
	FString Pic;
	TArray<uint8> Photo;
	TArray<FBSLine> Talk;
	int32 Unread = 0;
	bool bOn = false;
	double Heard = -1000.0, Knocked = -1000.0, Tried = -1000.0;
	uint32 PhotoSum = 0;
	TArray<FString> Parts;
	/** The last things he sent, so that nothing is shown twice, and how fast he sends. */
	TArray<FString> Had;
	double Rate = 0.0;
	/** What the page calls him by. */
	const FString& Key() const { return Code; }
};

/**
 * Friends, and messages between them. There is no server in the middle: packets go straight from one
 * player to the other through Epic, so a message waits on this PC until the other one is playing too.
 */
UCLASS()
class UBSFriends : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UBSFriends* Get(const UObject* Context);
	virtual void Initialize(FSubsystemCollectionBase& C) override;
	virtual void Deinitialize() override;

	TArray<FBSFriend> List;
	struct FMet { FString Code, Name; };
	/** People from the last matches who aren't friends yet. */
	TArray<FMet> Met;
	struct FToast { FString Key, Head, Body; float T = 7.f; };
	TArray<FToast> Toasts;
	/** Goes up whenever something to be seen has changed. */
	int32 N = 0;
	/** The code to give away, as "ABCD-EFGH"; empty until Epic has answered. */
	FString Mine() const;
	bool CanWork() const;
	/** The conversation that is open on the screen: what comes in there is read at once. */
	FString Open;
	FString LastFrom;

	FBSFriend* Find(const FString& Key);
	/** Returns what to tell the player. */
	FString Add(const FString& Typed, const FString& Name = FString());
	void Accept(const FString& Key);
	/** Off the list; with bBlock he can't ask again. */
	void Drop(const FString& Key, bool bBlock = false);
	void Say(const FString& Key, const FString& Text);
	/** Sends him the code of the lobby that is open here. */
	void Invite(const FString& Key);
	void Read(const FString& Key);
	int32 Unread() const;
	int32 Here() const;
	/** Pictures of the pages only. */
	void Pretend();

private:
	bool Tick(float Dt);
	void Hear(const FString& From, const TArray<uint8>& B);
	bool Put(const FString& To, const TSharedRef<class FJsonObject>& J, bool bSure = true);
	void Hello(FBSFriend& F, bool bAnswer);
	void Toast(const FString& Key, const FString& Head, const FString& Body);
	void Save();
	void Load();
	FBSFriend* ById(const FString& Id);
	TSharedRef<class FJsonObject> Make(const TCHAR* Kind) const;
	void TestStep(float Dt);

	FString Me;
	TSet<FString> Blocked;
	FTSTicker::FDelegateHandle Tick_;
	double LastTick = 0.0;
	float T = 0.f, SignT = 3.f, SaveT = -1.f, MetT = 0.f, StateT = 0.f;
	int32 Round = 0;
	bool bAsking = false, bPretend = false;
	FString Told;
	double LastStranger = -100.0;
	/** The test on one PC: two copies talk over this PC's own network instead. 1 host, 2 friend. */
	int32 Test = 0;
	FSocket* Wire = nullptr;
	float TestT = 0.f;
	int32 TestAt = 0;
};
