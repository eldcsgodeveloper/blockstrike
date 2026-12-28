#include "BSOnline.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Containers/Ticker.h"
#include "HAL/PlatformProcess.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#include "EOSShared.h"
#include "EOSSharedTypes.h"
#include "IEOSSDKManager.h"
#include "SocketSubsystemEOS.h"
#include "SocketSubsystemEOSUtils.h"

#include "eos_sdk.h"
#include "eos_common.h"
#include "eos_connect.h"
#include "eos_lobby.h"
#include "eos_p2p.h"
#include "Misc/SecureHash.h"

DEFINE_LOG_CATEGORY_STATIC(LogBSOnline, Log, All);

/** Tells Unreal's Epic sockets who is playing. */
class FBSSocketUtils : public ISocketSubsystemEOSUtils
{
public:
	virtual EOS_ProductUserId GetLocalUserId() override { return User; }
	virtual FString GetSessionId() override { return FString(); }
	virtual FName GetSubsystemInstanceName() override { return NAME_None; }
	virtual bool IsLoggedIn() override { return User != nullptr; }
	EOS_ProductUserId User = nullptr;
};

struct UBSOnline::FImpl
{
	IEOSPlatformHandlePtr Platform;
	TSharedPtr<FBSSocketUtils, ESPMode::ThreadSafe> Utils;
	TSharedPtr<FSocketSubsystemEOS> Sockets;
	EOS_HConnect Connect = nullptr;
	EOS_HLobby Lobby = nullptr;
	FString LobbyId;
	bool bWatching = false;
	EOS_HP2P P2P = nullptr;
	EOS_NotificationId Knock = EOS_INVALID_NOTIFICATIONID;
	bool bBeacon = false, bOpening = false;
	TMap<FString, EOS_ProductUserId> Known;
};

namespace
{
	/** Carries a C++ function through the kit's C callbacks. */
	template <typename Info>
	struct TCall
	{
		TWeakObjectPtr<UBSOnline> Owner;
		TFunction<void(const Info*)> Do;
		static void EOS_CALL Run(const Info* Data)
		{
			TCall* C = static_cast<TCall*>(Data->ClientData);
			if (C->Owner.IsValid())
			{
				C->Do(Data);
			}
			delete C;
		}
	};

	FString Words(EOS_EResult R) { return FString(UTF8_TO_TCHAR(EOS_EResult_ToString(R))); }
}

UBSOnline* UBSOnline::Get(const UObject* Context)
{
	const UWorld* W = Context ? Context->GetWorld() : nullptr;
	const UGameInstance* GI = W ? W->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UBSOnline>() : nullptr;
}

static bool ReadKeys(TMap<FString, FString>& Out)
{
	TArray<FString> Lines;
	// a packaged copy has them in a file of its own, outside the archives, so an update never carries them
	if (!FFileHelper::LoadFileToStringArray(Lines, *(FPaths::ProjectContentDir() / TEXT("Online/epic.key"))))
	{
		FFileHelper::LoadFileToStringArray(Lines, *(FPaths::ProjectContentDir() / TEXT("Online/EpicKeys.ini")));
	}
	for (const FString& L : Lines)
	{
		FString K, V;
		if (!L.StartsWith(TEXT(";")) && L.Split(TEXT("="), &K, &V))
		{
			Out.Add(K.TrimStartAndEnd(), V.TrimStartAndEnd());
		}
	}
	for (const TCHAR* K : { TEXT("ProductId"), TEXT("SandboxId"), TEXT("DeploymentId"), TEXT("ClientId"), TEXT("ClientSecret") })
	{
		const FString* V = Out.Find(K);
		if (!V || V->IsEmpty())
		{
			return false;
		}
	}
	return true;
}

bool UBSOnline::HasKeys()
{
	TMap<FString, FString> K;
	return ReadKeys(K);
}

bool UBSOnline::Start()
{
	if (Impl.IsValid())
	{
		return Impl->Platform.IsValid();
	}
	TMap<FString, FString> K;
	IEOSSDKManager* Kit = IEOSSDKManager::Get();
	if (!ReadKeys(K) || !Kit || !Kit->IsInitialized())
	{
		UE_LOG(LogBSOnline, Warning, TEXT("Epic's kit isn't available: keys %d, kit %d"), HasKeys() ? 1 : 0, Kit && Kit->IsInitialized() ? 1 : 0);
		return false;
	}
	FEOSSDKPlatformConfig C;
	C.Name = TEXT("BlockStrike");
	C.ProductId = K[TEXT("ProductId")];
	C.SandboxId = K[TEXT("SandboxId")];
	C.DeploymentId = K[TEXT("DeploymentId")];
	C.ClientId = K[TEXT("ClientId")];
	C.ClientSecret = K[TEXT("ClientSecret")];
	C.bDisableOverlay = true;
	C.bDisableSocialOverlay = true;
	C.bEnableRTC = false;
	Kit->AddPlatformConfig(C, true);
	Impl = MakeShared<FImpl>();
	Impl->Platform = Kit->CreatePlatform(C.Name);
	if (!Impl->Platform.IsValid())
	{
		UE_LOG(LogBSOnline, Warning, TEXT("Epic's kit refused the keys"));
		return false;
	}
	const EOS_HPlatform H = *Impl->Platform;
	Impl->Connect = EOS_Platform_GetConnectInterface(H);
	Impl->Lobby = EOS_Platform_GetLobbyInterface(H);
	Impl->P2P = EOS_Platform_GetP2PInterface(H);
	Impl->Utils = MakeShared<FBSSocketUtils, ESPMode::ThreadSafe>();
	Impl->Sockets = MakeShared<FSocketSubsystemEOS>(Impl->Platform, Impl->Utils);
	// called through the base class, because the derived ones are not exported
	ISocketSubsystem* Base = Impl->Sockets.Get();
	FString Err;
	Base->Init(Err);
	return true;
}

void UBSOnline::Deinitialize()
{
	StopHosting();
	if (Impl.IsValid() && Impl->P2P && Impl->Knock != EOS_INVALID_NOTIFICATIONID) { EOS_P2P_RemoveNotifyPeerConnectionRequest(Impl->P2P, Impl->Knock); }
	if (Impl.IsValid() && Impl->bBeacon && Impl->Utils->User)
	{
		const FTCHARToUTF8 Id(*(TEXT("BSFR-") + FriendCode(MyId())));
		EOS_Lobby_DestroyLobbyOptions O = {};
		O.ApiVersion = 1;
		O.LocalUserId = Impl->Utils->User;
		O.LobbyId = Id.Get();
		EOS_Lobby_DestroyLobby(Impl->Lobby, &O, nullptr, [](const EOS_Lobby_DestroyLobbyCallbackInfo*) {});
	}
	if (Impl.IsValid() && Impl->Sockets.IsValid())
	{
		ISocketSubsystem* Base = Impl->Sockets.Get();
		Base->Shutdown();
	}
	Impl.Reset();
	Super::Deinitialize();
}

void UBSOnline::SignIn(TFunction<void(bool)> Then, int32 Try)
{
	SignInOnce([this, Then, Try](bool bOk)
	{
		if (bOk || Try >= 3 || !Impl.IsValid() || !Impl->Platform.IsValid())
		{
			if (!bOk) { Status = TEXT("Epic's servers aren't answering."); }
			Then(bOk);
			return;
		}
		Status = FString::Printf(TEXT("Epic isn't answering, trying again (%d of 3)"), Try + 1);
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this, Then, Try](float) { SignIn(Then, Try + 1); return false; }), 2.f);
	});
}

void UBSOnline::SignInOnce(TFunction<void(bool)> Asked)
{
	// one sign-in at a time; whoever asks meanwhile gets the same answer
	Waiting.Add(Asked);
	if (Waiting.Num() > 1) { return; }
	auto Then = [this](bool bOk) { const TArray<TFunction<void(bool)>> L = MoveTemp(Waiting); Waiting.Reset(); for (const TFunction<void(bool)>& F : L) { F(bOk); } };
	if (!Start())
	{
		Then(false);
		return;
	}
	if (Impl->Utils->User)
	{
		Then(true);
		return;
	}
	// an anonymous identity kept on this PC
	EOS_Connect_CreateDeviceIdOptions O = {};
	O.ApiVersion = 1;
	O.DeviceModel = "PC";
	using FCall = TCall<EOS_Connect_CreateDeviceIdCallbackInfo>;
	FCall* C = new FCall{ this, [this, Then](const EOS_Connect_CreateDeviceIdCallbackInfo* D)
	{
		if (D->ResultCode == EOS_EResult::EOS_Success || D->ResultCode == EOS_EResult::EOS_DuplicateNotAllowed)
		{
			Login(Then, true);
		}
		else
		{
			Status = FString::Printf(TEXT("Epic sign-in failed: %s"), *Words(D->ResultCode));
			UE_LOG(LogBSOnline, Warning, TEXT("%s"), *Status);
			Then(false);
		}
	} };
	EOS_Connect_CreateDeviceId(Impl->Connect, &O, C, &FCall::Run);
}

void UBSOnline::Login(TFunction<void(bool)> Then, bool bRetry)
{
	EOS_Connect_Credentials Cr = {};
	Cr.ApiVersion = 1;
	Cr.Token = nullptr;
	Cr.Type = EOS_EExternalCredentialType::EOS_ECT_DEVICEID_ACCESS_TOKEN;
	const FTCHARToUTF8 Name(*FString(FPlatformProcess::UserName()).Left(32));
	EOS_Connect_UserLoginInfo Us = {};
	Us.ApiVersion = 2;
	Us.DisplayName = Name.Length() ? Name.Get() : "Player";
	Us.NsaIdToken = nullptr;
	EOS_Connect_LoginOptions O = {};
	O.ApiVersion = 2;
	O.Credentials = &Cr;
	O.UserLoginInfo = &Us;
	using FCall = TCall<EOS_Connect_LoginCallbackInfo>;
	FCall* C = new FCall{ this, [this, Then, bRetry](const EOS_Connect_LoginCallbackInfo* D)
	{
		if (D->ResultCode == EOS_EResult::EOS_Success)
		{
			Impl->Utils->User = D->LocalUserId;
			if (!Impl->bWatching)
			{
				// Epic asks for a fresh sign-in about every hour
				Impl->bWatching = true;
				EOS_Connect_AddNotifyAuthExpirationOptions N = {};
				N.ApiVersion = 1;
				EOS_Connect_AddNotifyAuthExpiration(Impl->Connect, &N, this, [](const EOS_Connect_AuthExpirationCallbackInfo* E)
				{
					UBSOnline* Me = static_cast<UBSOnline*>(E->ClientData);
					if (IsValid(Me) && Me->Impl.IsValid())
					{
						Me->Login([](bool) {}, false);
					}
				});
			}
			Then(true);
		}
		else if (D->ResultCode == EOS_EResult::EOS_InvalidUser && D->ContinuanceToken && bRetry)
		{
			EOS_Connect_CreateUserOptions U = {};
			U.ApiVersion = 1;
			U.ContinuanceToken = D->ContinuanceToken;
			using FMake = TCall<EOS_Connect_CreateUserCallbackInfo>;
			FMake* M = new FMake{ this, [this, Then](const EOS_Connect_CreateUserCallbackInfo* X)
			{
				if (X->ResultCode == EOS_EResult::EOS_Success)
				{
					Login(Then, false);
				}
				else
				{
					Status = FString::Printf(TEXT("Epic sign-in failed: %s"), *Words(X->ResultCode));
					Then(false);
				}
			} };
			EOS_Connect_CreateUser(Impl->Connect, &U, M, &FMake::Run);
		}
		else
		{
			Status = FString::Printf(TEXT("Epic sign-in failed: %s"), *Words(D->ResultCode));
			UE_LOG(LogBSOnline, Warning, TEXT("%s"), *Status);
			Then(false);
		}
	} };
	EOS_Connect_Login(Impl->Connect, &O, C, &FCall::Run);
}

void UBSOnline::Host(TFunction<void(bool)> Then)
{
	if (Status.StartsWith(TEXT("Connecting")) || Status.Contains(TEXT("trying again"))) { return; } // already at it
	Status = TEXT("Connecting to Epic...");
	bDirect = false;
	SignIn([this, Then](bool bOk)
	{
		bDirect = !bOk;
		Status = bOk ? FString() : FString(TEXT("Epic's servers aren't answering. Friends can join with your address if UDP port 7777 is open."));
		Then(bOk);
	});
}

void UBSOnline::Announce()
{
	if (!Impl.IsValid() || !Impl->Utils.IsValid() || !Impl->Utils->User || !Impl->LobbyId.IsEmpty())
	{
		return;
	}
	static const TCHAR Letters[] = TEXT("23456789ABCDEFGHJKMNPQRSTUVWXYZ"); // nothing that looks like something else
	FString Mine;
	for (int32 I = 0; I < 6; ++I)
	{
		Mine.AppendChar(Letters[FMath::RandHelper(UE_ARRAY_COUNT(Letters) - 1)]);
	}
	Impl->LobbyId = TEXT("BSUE-") + Mine;
	const FTCHARToUTF8 Id(*Impl->LobbyId);
	EOS_Lobby_CreateLobbyOptions O = {};
	O.ApiVersion = 10;
	O.LocalUserId = Impl->Utils->User;
	O.MaxLobbyMembers = 10;
	O.PermissionLevel = EOS_ELobbyPermissionLevel::EOS_LPL_PUBLICADVERTISED;
	O.bPresenceEnabled = EOS_FALSE;
	O.bAllowInvites = EOS_FALSE;
	O.BucketId = "BlockStrike";
	O.bDisableHostMigration = EOS_TRUE;
	O.bEnableRTCRoom = EOS_FALSE;
	O.LobbyId = Id.Get();
	O.bEnableJoinById = EOS_TRUE;
	using FCall = TCall<EOS_Lobby_CreateLobbyCallbackInfo>;
	FCall* C = new FCall{ this, [this, Mine](const EOS_Lobby_CreateLobbyCallbackInfo* D)
	{
		if (D->ResultCode == EOS_EResult::EOS_Success)
		{
			Code = Mine;
			Status.Empty();
			UE_LOG(LogBSOnline, Display, TEXT("Hosting, code %s"), *Code);
		}
		else
		{
			Impl->LobbyId.Empty();
			Status = FString::Printf(TEXT("Epic wouldn't make a code: %s"), *Words(D->ResultCode));
			UE_LOG(LogBSOnline, Warning, TEXT("%s"), *Status);
		}
	} };
	EOS_Lobby_CreateLobby(Impl->Lobby, &O, C, &FCall::Run);
}

void UBSOnline::StopHosting()
{
	Code.Empty();
	if (bDirect) { bDirect = false; Status.Empty(); }
	if (!Impl.IsValid() || Impl->LobbyId.IsEmpty() || !Impl->Utils->User)
	{
		return;
	}
	const FTCHARToUTF8 Id(*Impl->LobbyId);
	EOS_Lobby_DestroyLobbyOptions O = {};
	O.ApiVersion = 1;
	O.LocalUserId = Impl->Utils->User;
	O.LobbyId = Id.Get();
	EOS_Lobby_DestroyLobby(Impl->Lobby, &O, nullptr, [](const EOS_Lobby_DestroyLobbyCallbackInfo*) {});
	Impl->LobbyId.Empty();
}

void UBSOnline::Join(const FString& Typed, TFunction<void(bool, FString)> Then)
{
	const FString Id = TEXT("BSUE-") + Typed.TrimStartAndEnd().ToUpper();
	Status = TEXT("Connecting to Epic...");
	SignIn([this, Id, Then](bool bOk)
	{
		if (!bOk)
		{
			Then(false, Status);
			return;
		}
		Find(Id, Then);
	});
}

void UBSOnline::Find(const FString& Id, TFunction<void(bool, FString)> Then, bool bQuiet)
{
	EOS_Lobby_CreateLobbySearchOptions So = {};
	So.ApiVersion = 1;
	So.MaxResults = 1;
	EOS_HLobbySearch Search = nullptr;
	if (EOS_Lobby_CreateLobbySearch(Impl->Lobby, &So, &Search) != EOS_EResult::EOS_Success)
	{
		Then(false, TEXT("Epic's search didn't start"));
		return;
	}
	const FTCHARToUTF8 Text(*Id);
	EOS_LobbySearch_SetLobbyIdOptions Io = {};
	Io.ApiVersion = 1;
	Io.LobbyId = Text.Get();
	EOS_LobbySearch_SetLobbyId(Search, &Io);
	EOS_LobbySearch_FindOptions Fo = {};
	Fo.ApiVersion = 1;
	Fo.LocalUserId = Impl->Utils->User;
	using FCall = TCall<EOS_LobbySearch_FindCallbackInfo>;
	FCall* C = new FCall{ this, [this, Search, Then, bQuiet](const EOS_LobbySearch_FindCallbackInfo* D)
	{
		FString Where;
		if (D->ResultCode == EOS_EResult::EOS_Success)
		{
			EOS_LobbySearch_CopySearchResultByIndexOptions Co = {};
			Co.ApiVersion = 1;
			Co.LobbyIndex = 0;
			EOS_HLobbyDetails Det = nullptr;
			if (EOS_LobbySearch_CopySearchResultByIndex(Search, &Co, &Det) == EOS_EResult::EOS_Success)
			{
				EOS_LobbyDetails_GetLobbyOwnerOptions Oo = {};
				Oo.ApiVersion = 1;
				const EOS_ProductUserId HostId = EOS_LobbyDetails_GetLobbyOwner(Det, &Oo);
				char Buf[EOS_PRODUCTUSERID_MAX_LENGTH + 1] = {};
				int32_t Len = sizeof(Buf);
				if (EOS_ProductUserId_ToString(HostId, Buf, &Len) == EOS_EResult::EOS_Success)
				{
					Where = FString(TEXT("[EOS:")) + UTF8_TO_TCHAR(Buf) + TEXT("]"); // without the brackets Unreal takes it for the name of a map
				}
				EOS_LobbyDetails_Release(Det);
			}
		}
		else if (!bQuiet)
		{
			UE_LOG(LogBSOnline, Warning, TEXT("Search: %s"), *Words(D->ResultCode));
		}
		EOS_LobbySearch_Release(Search);
		if (!bQuiet) { Status.Empty(); }
		Then(!Where.IsEmpty(), Where.IsEmpty() ? FString(TEXT("No game with that code.")) : Where);
	} };
	EOS_LobbySearch_Find(Search, &Fo, C, &FCall::Run);
}

// ---------------------------------------------------------------- friends

namespace
{
	const char* TalkName = "ScarlineFriends";
	/** Unreal reads the channel named after its own socket; this one is another. */
	uint8 TalkChannel() { return uint8(uint8(GetTypeHash(FString(TEXT("GameNetDriver")))) + 97); }
	EOS_P2P_SocketId TalkSocket() { EOS_P2P_SocketId S = {}; S.ApiVersion = EOS_P2P_SOCKETID_API_LATEST; FCStringAnsi::Strncpy(S.SocketName, TalkName, sizeof(S.SocketName)); return S; }
	FString IdText(EOS_ProductUserId Id)
	{
		char Buf[EOS_PRODUCTUSERID_MAX_LENGTH + 1] = {};
		int32_t Len = sizeof(Buf);
		return Id && EOS_ProductUserId_ToString(Id, Buf, &Len) == EOS_EResult::EOS_Success ? FString(UTF8_TO_TCHAR(Buf)) : FString();
	}
}

FString UBSOnline::MyId() const { return Impl.IsValid() && Impl->Utils.IsValid() ? IdText(Impl->Utils->User) : FString(); }

FString UBSOnline::FriendCode(const FString& Id)
{
	static const TCHAR Letters[] = TEXT("23456789ABCDEFGHJKMNPQRSTUVWXYZ");
	const FTCHARToUTF8 T(*(TEXT("scarline friend ") + Id.ToLower()));
	uint8 H[FSHA1::DigestSize];
	FSHA1::HashBuffer(T.Get(), T.Length(), H);
	uint64 V = 0;
	for (int32 I = 0; I < 8; ++I) { V = (V << 8) | H[I]; }
	FString C;
	for (int32 I = 0; I < 8; ++I) { C.AppendChar(Letters[V % 31]); V /= 31; }
	return C;
}

void UBSOnline::Beacon(TFunction<void(bool)> Then)
{
	const FString Was = Status;
	SignInOnce([this, Then, Was](bool bOk)
	{
		if (!bOk) { Status = Was; Then(false); return; }
		if (Impl->Knock == EOS_INVALID_NOTIFICATIONID)
		{
			static const EOS_P2P_SocketId S = TalkSocket();
			EOS_P2P_AddNotifyPeerConnectionRequestOptions O = {};
			O.ApiVersion = EOS_P2P_ADDNOTIFYPEERCONNECTIONREQUEST_API_LATEST;
			O.LocalUserId = Impl->Utils->User;
			O.SocketId = &S;
			Impl->Knock = EOS_P2P_AddNotifyPeerConnectionRequest(Impl->P2P, &O, this, [](const EOS_P2P_OnIncomingConnectionRequestInfo* D)
			{
				UBSOnline* Me = static_cast<UBSOnline*>(D->ClientData);
				if (!IsValid(Me) || !Me->Impl.IsValid() || !D->SocketId || FCStringAnsi::Strcmp(D->SocketId->SocketName, TalkName) != 0) { return; }
				const FString From = IdText(D->RemoteUserId);
				if (From.IsEmpty() || (Me->Allow && !Me->Allow(From))) { return; }
				const EOS_P2P_SocketId Sk = TalkSocket();
				EOS_P2P_AcceptConnectionOptions A = {};
				A.ApiVersion = EOS_P2P_ACCEPTCONNECTION_API_LATEST;
				A.LocalUserId = D->LocalUserId;
				A.RemoteUserId = D->RemoteUserId;
				A.SocketId = &Sk;
				EOS_P2P_AcceptConnection(Me->Impl->P2P, &A);
			});
		}
		OpenBeacon();
		Then(true);
	});
}

/** An empty room under the friend code. Nobody goes in; it only says who the code belongs to. */
void UBSOnline::OpenBeacon()
{
	if (Impl->bBeacon || Impl->bOpening) { return; }
	Impl->bOpening = true;
	const FTCHARToUTF8 Id(*(TEXT("BSFR-") + FriendCode(MyId())));
	EOS_Lobby_CreateLobbyOptions O = {};
	O.ApiVersion = 10;
	O.LocalUserId = Impl->Utils->User;
	O.MaxLobbyMembers = 2;
	O.PermissionLevel = EOS_ELobbyPermissionLevel::EOS_LPL_PUBLICADVERTISED;
	O.bPresenceEnabled = EOS_FALSE;
	O.bAllowInvites = EOS_FALSE;
	O.BucketId = "Friends";
	O.bDisableHostMigration = EOS_TRUE;
	O.bEnableRTCRoom = EOS_FALSE;
	O.LobbyId = Id.Get();
	O.bEnableJoinById = EOS_TRUE;
	using FCall = TCall<EOS_Lobby_CreateLobbyCallbackInfo>;
	FCall* C = new FCall{ this, [this](const EOS_Lobby_CreateLobbyCallbackInfo* D)
	{
		if (!Impl.IsValid()) { return; }
		Impl->bOpening = false;
		Impl->bBeacon = D->ResultCode == EOS_EResult::EOS_Success;
		UE_LOG(LogBSOnline, Display, TEXT("Friend code: %s"), *Words(D->ResultCode));
		if (!Impl->bBeacon)
		{
			// the room of a game that crashed stays for a while
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this](float) { if (Impl.IsValid() && Impl->Utils->User) { OpenBeacon(); } return false; }), 60.f);
		}
	} };
	EOS_Lobby_CreateLobby(Impl->Lobby, &O, C, &FCall::Run);
}

void UBSOnline::Lookup(const FString& Friend, TFunction<void(FString)> Then)
{
	if (MyId().IsEmpty()) { Then(FString()); return; }
	Find(TEXT("BSFR-") + Friend, [Friend, Then](bool bOk, FString Where)
	{
		// "[EOS:0002...]"; whoever holds the room must be the one the code was made from
		FString Id = bOk ? Where.Mid(5).LeftChop(1) : FString();
		if (!Id.IsEmpty() && FriendCode(Id) != Friend) { Id.Empty(); }
		Then(Id);
	}, true);
}

bool UBSOnline::Send(const FString& To, const TArray<uint8>& B, bool bSure)
{
	if (!Impl.IsValid() || !Impl->P2P || !Impl->Utils->User || !B.Num() || B.Num() > EOS_P2P_MAX_PACKET_SIZE) { return false; }
	EOS_ProductUserId& Him = Impl->Known.FindOrAdd(To, nullptr);
	if (!Him) { Him = EOS_ProductUserId_FromString(TCHAR_TO_UTF8(*To)); }
	if (!EOS_ProductUserId_IsValid(Him)) { return false; }
	const EOS_P2P_SocketId Sk = TalkSocket();
	EOS_P2P_SendPacketOptions O = {};
	O.ApiVersion = EOS_P2P_SENDPACKET_API_LATEST;
	O.LocalUserId = Impl->Utils->User;
	O.RemoteUserId = Him;
	O.SocketId = &Sk;
	O.Channel = TalkChannel();
	O.DataLengthBytes = uint32(B.Num());
	O.Data = B.GetData();
	O.bAllowDelayedDelivery = EOS_TRUE;
	O.Reliability = bSure ? EOS_EPacketReliability::EOS_PR_ReliableOrdered : EOS_EPacketReliability::EOS_PR_UnreliableUnordered;
	O.bDisableAutoAcceptConnection = EOS_FALSE;
	return EOS_P2P_SendPacket(Impl->P2P, &O) == EOS_EResult::EOS_Success;
}

void UBSOnline::Pump(TFunctionRef<void(const FString&, const TArray<uint8>&)> Do)
{
	if (!Impl.IsValid() || !Impl->P2P || !Impl->Utils->User) { return; }
	const uint8 Ch = TalkChannel();
	for (int32 I = 0; I < 40; ++I)
	{
		TArray<uint8> B;
		B.SetNumUninitialized(EOS_P2P_MAX_PACKET_SIZE);
		EOS_P2P_ReceivePacketOptions O = {};
		O.ApiVersion = EOS_P2P_RECEIVEPACKET_API_LATEST;
		O.LocalUserId = Impl->Utils->User;
		O.MaxDataSizeBytes = uint32(B.Num());
		O.RequestedChannel = &Ch;
		EOS_ProductUserId From = nullptr;
		EOS_P2P_SocketId Sk = {};
		uint8_t C = 0;
		uint32_t N = 0;
		if (EOS_P2P_ReceivePacket(Impl->P2P, &O, &From, &Sk, &C, B.GetData(), &N) != EOS_EResult::EOS_Success) { break; }
		if (FCStringAnsi::Strcmp(Sk.SocketName, TalkName) != 0) { continue; }
		B.SetNum(int32(N));
		Do(IdText(From), B);
		if (!Impl.IsValid()) { break; }
	}
}
