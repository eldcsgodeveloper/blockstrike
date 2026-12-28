#include "BSFriends.h"
#include "BSAssets.h"
#include "BSFace.h"
#include "BSGame.h"
#include "BSOnline.h"
#include "BSProfile.h"
#include "BSWorld.h"
#include "Dom/JsonObject.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/Base64.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Sockets.h"
#include "SocketSubsystem.h"

namespace
{
	/** Epic keeps 32 connections at a time. */
	constexpr int32 FrMost = 30, FrAsks = 12, FrLines = 120, FrLong = 240, FrBytes = 1100;
	const TCHAR* TestIds[] = { TEXT("testhost"), TEXT("testfriend") };

	/** Nothing in it but letters: no line breaks, nothing that turns the text round. */
	FString FrClean(const FString& S, int32 Max)
	{
		FString R;
		for (const TCHAR C : S)
		{
			const bool bBad = C < 32 || C == 127 || (C >= 0x200B && C <= 0x200F && C != 0x200D) || (C >= 0x202A && C <= 0x202E) || (C >= 0x2060 && C <= 0x206F) || C == 0xFEFF;
			if (!bBad) { R.AppendChar(C); } else if (C == '\n' || C == '\t') { R.AppendChar(' '); }
		}
		return R.TrimStartAndEnd().Left(Max);
	}
	FString FrPlain(const FString& Code)
	{
		FString R;
		for (const TCHAR C : Code.ToUpper()) { if (FChar::IsAlnum(C) && C < 128) { R.AppendChar(C); } }
		return R;
	}
	int64 FrNow() { return FDateTime::UtcNow().ToUnixTimestamp(); }
	FString FrFile() { return BSSave::Folder() / TEXT("Friends.json"); }
	FString FrFace(const FString& Code) { return BSSave::Folder() / TEXT("Friends") / (FrPlain(Code) + TEXT(".jpg")); }
}

UBSFriends* UBSFriends::Get(const UObject* Context)
{
	const UWorld* W = Context ? Context->GetWorld() : nullptr;
	const UGameInstance* GI = W ? W->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UBSFriends>() : nullptr;
}

void UBSFriends::Initialize(FSubsystemCollectionBase& C)
{
	Super::Initialize(C);
	C.InitializeDependency<UBSOnline>();
	C.InitializeDependency<UBSAssets>();
	C.InitializeDependency<UBSProfile>();
	FString Net;
	if (FParse::Value(FCommandLine::Get(), TEXT("BSNet="), Net))
	{
		Test = Net == TEXT("host") ? 1 : 2;
		Me = TestIds[Test - 1];
		if (ISocketSubsystem* S = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))
		{
			Wire = S->CreateSocket(NAME_DGram, TEXT("friends test"), false);
			const TSharedRef<FInternetAddr> A = S->CreateInternetAddr();
			bool bOk = false;
			A->SetIp(TEXT("127.0.0.1"), bOk);
			A->SetPort(17900 + Test);
			if (Wire) { Wire->SetNonBlocking(true); Wire->Bind(*A); }
		}
	}
	Load();
	if (UBSOnline* On = GetGameInstance()->GetSubsystem<UBSOnline>())
	{
		// strangers may knock, to ask; not those who were sent away
		On->Allow = [this](const FString& Id) { return !Blocked.Contains(UBSOnline::FriendCode(Id)); };
	}
	Tick_ = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UBSFriends::Tick), 0.1f);
}

void UBSFriends::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(Tick_);
	for (const FBSFriend& F : List) { if (F.bOn && F.State == FBSFriend::Friend) { Put(F.Id, Make(TEXT("bye"))); } }
	if (SaveT >= 0.f) { Save(); }
	if (UBSOnline* On = GetGameInstance()->GetSubsystem<UBSOnline>()) { On->Allow = nullptr; }
	if (Wire) { Wire->Close(); ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->DestroySocket(Wire); Wire = nullptr; }
	Super::Deinitialize();
}

bool UBSFriends::CanWork() const
{
	UBSOnline* On = GetGameInstance()->GetSubsystem<UBSOnline>();
	return Test || bPretend || (On && On->HasKeys());
}

FString UBSFriends::Mine() const
{
	if (Me.IsEmpty()) { return FString(); }
	const FString C = UBSOnline::FriendCode(Me);
	return C.Left(4) + TEXT("-") + C.Mid(4);
}

FBSFriend* UBSFriends::Find(const FString& Key) { return List.FindByPredicate([&Key](const FBSFriend& F) { return F.Code == Key; }); }
FBSFriend* UBSFriends::ById(const FString& Id) { return List.FindByPredicate([&Id](const FBSFriend& F) { return F.Id == Id; }); }
int32 UBSFriends::Unread() const { int32 K = 0; for (const FBSFriend& F : List) { K += F.State == FBSFriend::Asking ? 1 : F.Unread; } return K; }
int32 UBSFriends::Here() const { int32 K = 0; for (const FBSFriend& F : List) { K += F.State == FBSFriend::Friend && F.bOn ? 1 : 0; } return K; }

void UBSFriends::Toast(const FString& Key, const FString& Head, const FString& Body)
{
	// one of each person at a time, the newest
	Toasts.RemoveAll([&Key](const FToast& Q) { return Q.Key == Key; });
	if (Toasts.Num() > 2) { Toasts.RemoveAt(0); }
	FToast Q;
	Q.Key = Key; Q.Head = Head; Q.Body = Body;
	Toasts.Add(Q);
	const UWorld* W = GetGameInstance()->GetWorld();
	if (UBSAssets* As = UBSAssets::Get(W)) { As->Play(W, TEXT("ui_switch"), FVector::ZeroVector, 0.7f, true); }
}

// ---------------------------------------------------------------- what the player does

FString UBSFriends::Add(const FString& Typed, const FString& Name)
{
	const FString C = FrPlain(Typed);
	if (C.Len() != 8) { return TEXT("A friend code has eight letters."); }
	if (!Me.IsEmpty() && C == UBSOnline::FriendCode(Me)) { return TEXT("That is your own code."); }
	Blocked.Remove(C);
	if (FBSFriend* F = Find(C))
	{
		if (F->State == FBSFriend::Asking) { Accept(C); return F->Name + TEXT(" is now your friend."); }
		return F->State == FBSFriend::Friend ? FString(TEXT("Already on your list.")) : FString(TEXT("Already asked."));
	}
	if (List.Num() >= FrMost) { return FString::Printf(TEXT("%d friends is the most."), FrMost); }
	FBSFriend F;
	F.Code = C;
	F.Name = FrClean(Name, 16);
	F.State = FBSFriend::Asked;
	List.Add(F);
	Met.RemoveAll([&C](const FMet& Q) { return Q.Code == C; });
	++N;
	SaveT = 0.5f;
	return TEXT("Asked. It arrives when you are both playing.");
}

void UBSFriends::Accept(const FString& Key)
{
	if (FBSFriend* F = Find(Key))
	{
		F->State = FBSFriend::Friend;
		Put(F->Id, Make(TEXT("yes")));
		Hello(*F, false);
		Toasts.RemoveAll([&Key](const FToast& Q) { return Q.Key == Key; });
		++N;
		SaveT = 0.5f;
	}
}

void UBSFriends::Drop(const FString& Key, bool bBlock)
{
	if (bBlock) { Blocked.Add(Key); }
	if (FBSFriend* F = Find(Key)) { if (!F->Id.IsEmpty() && F->State == FBSFriend::Friend) { Put(F->Id, Make(TEXT("bye"))); } }
	List.RemoveAll([&Key](const FBSFriend& F) { return F.Code == Key; });
	Toasts.RemoveAll([&Key](const FToast& Q) { return Q.Key == Key; });
	if (!BSSave::IsTest()) { IFileManager::Get().Delete(*FrFace(Key), false, true, true); }
	++N;
	SaveT = 0.5f;
}

void UBSFriends::Say(const FString& Key, const FString& Text)
{
	FBSFriend* F = Find(Key);
	FBSLine L;
	L.Text = FrClean(Text, FrLong);
	if (!F || F->State != FBSFriend::Friend || L.Text.IsEmpty()) { return; }
	L.Id = FGuid::NewGuid().ToString().Left(12);
	L.At = FrNow();
	L.bMine = true;
	F->Talk.Add(L);
	if (F->Talk.Num() > FrLines) { F->Talk.RemoveAt(0, F->Talk.Num() - FrLines); }
	F->Tried = -1000.0;
	++N;
	SaveT = 0.5f;
}

void UBSFriends::Invite(const FString& Key)
{
	const UBSOnline* On = GetGameInstance()->GetSubsystem<UBSOnline>();
	const FString Code = bPretend || Test ? FString(TEXT("TEST22")) : On ? On->Code : FString();
	FBSFriend* F = Find(Key);
	if (!F || F->State != FBSFriend::Friend || Code.IsEmpty()) { return; }
	// a new one takes the place of the last
	F->Talk.RemoveAll([](const FBSLine& L) { return L.bMine && !L.Lobby.IsEmpty(); });
	FBSLine L;
	L.Lobby = Code;
	L.Text = TEXT("Invited to your lobby");
	L.Id = FGuid::NewGuid().ToString().Left(12);
	L.At = FrNow();
	L.bMine = true;
	F->Talk.Add(L);
	F->Tried = -1000.0;
	++N;
}

void UBSFriends::Read(const FString& Key)
{
	if (FBSFriend* F = Find(Key); F && F->Unread) { F->Unread = 0; ++N; SaveT = 2.f; }
	Toasts.RemoveAll([&Key](const FToast& Q) { return Q.Key == Key; });
}

// ---------------------------------------------------------------- packets

TSharedRef<FJsonObject> UBSFriends::Make(const TCHAR* Kind) const
{
	const TSharedRef<FJsonObject> J = MakeShared<FJsonObject>();
	J->SetStringField(TEXT("t"), Kind);
	const UBSProfile* P = GetGameInstance()->GetSubsystem<UBSProfile>();
	J->SetStringField(TEXT("n"), FrClean(Test ? FString(Test == 1 ? TEXT("Host") : TEXT("Friend")) : P && !P->Name.IsEmpty() ? P->Name : FString(TEXT("Player")), 16));
	return J;
}

bool UBSFriends::Put(const FString& To, const TSharedRef<FJsonObject>& J, bool bSure)
{
	if (To.IsEmpty() || Me.IsEmpty() || bPretend) { return false; }
	FString S;
	const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> W = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&S);
	FJsonSerializer::Serialize(J, W);
	const FTCHARToUTF8 U(*S);
	if (U.Length() > FrBytes) { UE_LOG(LogTemp, Warning, TEXT("Scarline: a packet of %d bytes is too long"), U.Length()); return false; }
	const TArray<uint8> B(reinterpret_cast<const uint8*>(U.Get()), U.Length());
	if (Test)
	{
		const int32 Him = To == TestIds[0] ? 1 : 2;
		const TSharedRef<FInternetAddr> A = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->CreateInternetAddr();
		bool bOk = false;
		A->SetIp(TEXT("127.0.0.1"), bOk);
		A->SetPort(17900 + Him);
		int32 Sent = 0;
		return Wire && Wire->SendTo(B.GetData(), B.Num(), Sent, *A);
	}
	UBSOnline* On = GetGameInstance()->GetSubsystem<UBSOnline>();
	return On && On->Send(To, B, bSure);
}

void UBSFriends::Hello(FBSFriend& F, bool bAnswer)
{
	const UBSAssets* As = GetGameInstance()->GetSubsystem<UBSAssets>();
	const UBSOnline* On = GetGameInstance()->GetSubsystem<UBSOnline>();
	const UBSProfile* P = GetGameInstance()->GetSubsystem<UBSProfile>();
	const TSharedRef<FJsonObject> J = Make(F.State == FBSFriend::Asked ? TEXT("add") : TEXT("hi"));
	if (F.State == FBSFriend::Friend)
	{
		const FBSMap::FEntry* M = As ? FBSMap::Find(As->MapId) : nullptr;
		J->SetStringField(TEXT("d"), !As ? FString() : As->bInMatch ? (M ? FString::Printf(TEXT("Playing, %s"), M->Name) : FString(TEXT("Playing"))) : As->bLobby ? TEXT("In a lobby") : TEXT("In the menu"));
		if (On && As && As->bHosting && !On->Code.IsEmpty()) { J->SetStringField(TEXT("c"), On->Code); }
	}
	if (P)
	{
		const bool bPhoto = P->Pic == TEXT("photo") && P->Photo.Num() && P->Photo.Num() <= BSFace::Most;
		J->SetStringField(TEXT("p"), bPhoto ? FString(TEXT("photo")) : P->Pic.StartsWith(TEXT("st_")) ? P->Pic : FString());
		if (bPhoto) { J->SetStringField(TEXT("s"), FString::Printf(TEXT("%u"), FCrc::MemCrc32(P->Photo.GetData(), P->Photo.Num()))); }
	}
	if (bAnswer) { J->SetBoolField(TEXT("r"), true); }
	F.Knocked = FPlatformTime::Seconds();
	Put(F.Id, J, false);
}

void UBSFriends::Hear(const FString& From, const TArray<uint8>& B)
{
	if (From.IsEmpty() || From == Me || B.Num() < 2 || B.Num() > 1200) { return; }
	const FString Code = UBSOnline::FriendCode(From);
	if (Blocked.Contains(Code)) { return; }
	const FUTF8ToTCHAR T8(reinterpret_cast<const ANSICHAR*>(B.GetData()), B.Num());
	TSharedPtr<FJsonObject> J;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(FString(T8.Length(), T8.Get())), J) || !J.IsValid()) { return; }
	auto Str = [&J](const TCHAR* K) { FString S; J->TryGetStringField(K, S); return S; };
	const FString Kind = Str(TEXT("t")), Name = FrClean(Str(TEXT("n")), 16);
	const double Now = FPlatformTime::Seconds();
	FBSFriend* F = Find(Code);
	if (!F)
	{
		// a stranger may only ask, and not in a flood
		if (Kind != TEXT("add") || Now - LastStranger < 1.0) { return; }
		LastStranger = Now;
		if (List.FilterByPredicate([](const FBSFriend& Q) { return Q.State == FBSFriend::Asking; }).Num() >= FrAsks || List.Num() >= FrMost) { return; }
		FBSFriend Q;
		Q.Id = From; Q.Code = Code; Q.Name = Name.IsEmpty() ? FString(TEXT("Player")) : Name; Q.State = FBSFriend::Asking;
		const FString Pic = Str(TEXT("p"));
		Q.Pic = Pic.StartsWith(TEXT("st_")) ? Pic.Left(24) : FString();
		List.Add(Q);
		Met.RemoveAll([&Code](const FMet& M) { return M.Code == Code; });
		Toast(Code, Q.Name, TEXT("wants to be your friend"));
		++N;
		SaveT = 0.5f;
		return;
	}
	// nobody needs more than a few packets a second; a picture comes in ten
	F->Rate = FMath::Max(0.0, F->Rate - (Now - F->Heard) * 8.0) + 1.0;
	const bool bFlood = F->Rate > 60.0;
	if (F->Id != From) { F->Id = From; SaveT = 0.5f; }
	const bool bWas = F->bOn;
	F->Heard = Now;
	if (bFlood) { return; }
	if (!Name.IsEmpty() && F->Name != Name) { F->Name = Name; ++N; SaveT = 0.5f; }
	if (Kind == TEXT("add"))
	{
		if (F->State == FBSFriend::Asking) { return; }
		// both have asked, or he lost his list: that is a yes
		const bool bNew = F->State == FBSFriend::Asked;
		F->State = FBSFriend::Friend;
		Put(F->Id, Make(TEXT("yes")));
		if (bNew) { Toast(Code, F->Name, TEXT("is now your friend")); }
		Hello(*F, false);
		++N;
		SaveT = 0.5f;
		return;
	}
	if (Kind == TEXT("yes"))
	{
		if (F->State == FBSFriend::Asked)
		{
			F->State = FBSFriend::Friend;
			Toast(Code, F->Name, TEXT("is now your friend"));
			Hello(*F, false);
			++N;
			SaveT = 0.5f;
		}
		return;
	}
	if (F->State != FBSFriend::Friend) { return; }
	if (Kind == TEXT("bye"))
	{
		if (F->bOn) { F->bOn = false; F->Heard = -1000.0; F->Lobby.Empty(); ++N; }
		return;
	}
	F->bOn = true;
	if (!bWas)
	{
		++N;
		F->Tried = -1000.0; // whatever waited for him goes now
		if (Toasts.IsEmpty()) { Toast(Code, F->Name, TEXT("is playing")); }
	}
	if (Kind == TEXT("hi"))
	{
		const FString Doing = FrClean(Str(TEXT("d")), 40), Lobby = FrPlain(Str(TEXT("c"))).Left(8), Pic = Str(TEXT("p"));
		if (Doing != F->Doing || Lobby != F->Lobby) { F->Doing = Doing; F->Lobby = Lobby; ++N; }
		const FString Good = Pic == TEXT("photo") || Pic.StartsWith(TEXT("st_")) ? Pic.Left(24) : FString();
		if (Good != F->Pic) { F->Pic = Good; ++N; SaveT = 0.5f; }
		if (Good == TEXT("photo"))
		{
			const uint32 Sum = uint32(FCString::Strtoui64(*Str(TEXT("s")), nullptr, 10));
			if (Sum != F->PhotoSum || !F->Photo.Num()) { F->PhotoSum = Sum; F->Parts.Reset(); Put(F->Id, Make(TEXT("pic?"))); }
		}
		bool bR = false;
		if (!J->TryGetBoolField(TEXT("r"), bR) || !bR) { Hello(*F, true); }
		return;
	}
	if (Kind == TEXT("pic?"))
	{
		const UBSProfile* P = GetGameInstance()->GetSubsystem<UBSProfile>();
		if (!P || !P->Photo.Num() || P->Photo.Num() > BSFace::Most) { return; }
		constexpr int32 Bit = 660;
		const int32 Of = (P->Photo.Num() + Bit - 1) / Bit;
		for (int32 I = 0; I < Of; ++I)
		{
			const TSharedRef<FJsonObject> Q = Make(TEXT("pic"));
			Q->SetNumberField(TEXT("i"), I);
			Q->SetNumberField(TEXT("of"), Of);
			Q->SetStringField(TEXT("b"), FBase64::Encode(P->Photo.GetData() + I * Bit, FMath::Min(Bit, P->Photo.Num() - I * Bit)));
			Put(F->Id, Q);
		}
		return;
	}
	if (Kind == TEXT("pic"))
	{
		int32 I = 0, Of = 0;
		if (!J->TryGetNumberField(TEXT("i"), I) || !J->TryGetNumberField(TEXT("of"), Of) || Of < 1 || Of > 12 || I < 0 || I >= Of) { return; }
		if (F->Parts.Num() != Of) { F->Parts.Reset(); F->Parts.SetNum(Of); }
		F->Parts[I] = Str(TEXT("b"));
		TArray<uint8> All;
		for (const FString& Q : F->Parts)
		{
			TArray<uint8> One;
			if (Q.IsEmpty() || !FBase64::Decode(Q, One)) { return; }
			All.Append(One);
		}
		F->Parts.Reset();
		if (FCrc::MemCrc32(All.GetData(), All.Num()) != F->PhotoSum || !BSFace::Decode(All)) { return; }
		F->Photo = All;
		if (!BSSave::IsTest()) { FFileHelper::SaveArrayToFile(All, *FrFace(Code)); }
		++N;
		return;
	}
	const FString Id = Str(TEXT("i")).Left(16);
	if (Kind == TEXT("got"))
	{
		for (FBSLine& L : F->Talk) { if (L.bMine && !L.bThere && L.Id == Id) { L.bThere = true; ++N; SaveT = 1.f; } }
		return;
	}
	if (Kind == TEXT("msg") && !Id.IsEmpty())
	{
		// told every time, shown once: the answer may have been lost
		const TSharedRef<FJsonObject> Q = Make(TEXT("got"));
		Q->SetStringField(TEXT("i"), Id);
		Put(F->Id, Q);
		if (F->Had.Contains(Id)) { return; }
		F->Had.Add(Id);
		if (F->Had.Num() > 200) { F->Had.RemoveAt(0, 50); }
		FBSLine L;
		L.Id = Id;
		L.Lobby = FrPlain(Str(TEXT("c"))).Left(8);
		L.Text = L.Lobby.IsEmpty() ? FrClean(Str(TEXT("x")), FrLong) : FString(TEXT("Invited you to a lobby"));
		L.At = FrNow();
		L.bThere = true;
		if (L.Text.IsEmpty()) { return; }
		if (!L.Lobby.IsEmpty()) { F->Talk.RemoveAll([](const FBSLine& O) { return !O.bMine && !O.Lobby.IsEmpty(); }); }
		F->Talk.Add(L);
		if (F->Talk.Num() > FrLines) { F->Talk.RemoveAt(0, F->Talk.Num() - FrLines); }
		LastFrom = Code;
		if (Open != Code) { ++F->Unread; Toast(Code, F->Name, L.Text); }
		++N;
		SaveT = 1.f;
	}
}

// ---------------------------------------------------------------- as time goes

bool UBSFriends::Tick(float Dt)
{
	const double Clock_ = FPlatformTime::Seconds(); // the engine hands over the length of one frame, however long ago the last call was
	Dt = LastTick > 0.0 ? float(FMath::Min(Clock_ - LastTick, 1.0)) : 0.1f;
	LastTick = Clock_;
	if (bPretend) { return true; }
	for (int32 I = Toasts.Num() - 1; I >= 0; --I) { if ((Toasts[I].T -= Dt) <= 0.f) { Toasts.RemoveAt(I); } }
	if (SaveT >= 0.f && (SaveT -= Dt) < 0.f) { Save(); }
	UBSOnline* On = GetGameInstance()->GetSubsystem<UBSOnline>();
	if (!On || (!Test && (BSSave::IsTest() || !On->HasKeys()))) { return true; }
	if (Me.IsEmpty())
	{
		if (!bAsking && (SignT -= Dt) <= 0.f)
		{
			bAsking = true;
			SignT = 60.f;
			On->Beacon([this, On](bool bOk)
			{
				bAsking = false;
				if (!bOk) { return; }
				Me = On->MyId();
				++N;
				if (ABSPlayerController* Pc = Cast<ABSPlayerController>(GetGameInstance()->GetFirstLocalPlayerController())) { Pc->SendWorn(); }
			});
		}
		return true;
	}
	if (Test)
	{
		uint32 Size = 0;
		while (Wire && Wire->HasPendingData(Size))
		{
			TArray<uint8> B;
			B.SetNumUninitialized(int32(FMath::Min(Size, 2048u)));
			const TSharedRef<FInternetAddr> A = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->CreateInternetAddr();
			int32 Got = 0;
			if (!Wire->RecvFrom(B.GetData(), B.Num(), Got, *A)) { break; }
			B.SetNum(Got);
			Hear(TestIds[A->GetPort() == 17901 ? 0 : 1], B);
		}
		TestStep(Dt);
	}
	else
	{
		On->Pump([this](const FString& From, const TArray<uint8>& B) { Hear(From, B); });
	}
	const double Now = FPlatformTime::Seconds();
	// a change of what this player is doing is told at once
	if ((StateT -= Dt) <= 0.f)
	{
		StateT = 1.f;
		const UBSAssets* As = GetGameInstance()->GetSubsystem<UBSAssets>();
		const FString State = As ? FString::Printf(TEXT("%d%d%d%s%s"), As->bInMatch, As->bLobby, As->bHosting, *As->MapId, *On->Code) : FString();
		if (State != Told) { Told = State; for (FBSFriend& F : List) { if (F.bOn) { F.Knocked = -1000.0; } } }
	}
	for (FBSFriend& F : List)
	{
		if (F.bOn && Now - F.Heard > 50.0) { F.bOn = false; F.Lobby.Empty(); ++N; }
	}
	// one of them a tick, so that a long list doesn't all go out at once
	if (List.Num())
	{
		FBSFriend& F = List[Round++ % List.Num()];
		if (F.Id.IsEmpty())
		{
			// a code nobody has answered to: is he there now?
			if (Now - F.Knocked > 30.0)
			{
				F.Knocked = Now;
				const FString Code = F.Code;
				auto Then = [this, Code](FString Id)
				{
					FBSFriend* Q = Find(Code);
					if (Q && Q->Id.IsEmpty() && !Id.IsEmpty()) { Q->Id = Id; Q->Knocked = -1000.0; SaveT = 0.5f; }
				};
				if (Test) { const FString Him = TestIds[2 - Test]; Then(UBSOnline::FriendCode(Him) == Code ? Him : FString()); } else { On->Lookup(Code, Then); }
			}
		}
		else if (F.State != FBSFriend::Asking && Now - F.Knocked > (F.bOn ? 15.0 : F.State == FBSFriend::Asked ? 20.0 : 40.0)) { Hello(F, false); }
		if (F.bOn && Now - F.Tried > 5.0)
		{
			F.Tried = Now;
			int32 Out = 0;
			for (const FBSLine& L : F.Talk)
			{
				if (!L.bMine || L.bThere) { continue; }
				const TSharedRef<FJsonObject> J = Make(TEXT("msg"));
				J->SetStringField(TEXT("i"), L.Id);
				J->SetStringField(TEXT("x"), L.Text);
				if (!L.Lobby.IsEmpty()) { J->SetStringField(TEXT("c"), L.Lobby); }
				Put(F.Id, J);
				if (++Out >= 10) { break; }
			}
		}
	}
	// who else is in this match
	if ((MetT -= Dt) <= 0.f)
	{
		MetT = 3.f;
		const UWorld* W = GetGameInstance()->GetWorld();
		const ABSGameState* Gs = W ? W->GetGameState<ABSGameState>() : nullptr;
		if (Gs)
		{
			for (const APlayerState* Q : Gs->PlayerArray)
			{
				const ABSPlayerState* S = Cast<ABSPlayerState>(Q);
				const FString C = S && !S->IsABot() ? FrPlain(S->Finish(TEXT("fc"))) : FString();
				if (C.Len() != 8 || C == UBSOnline::FriendCode(Me) || Find(C) || Blocked.Contains(C)) { continue; }
				const FString Name = FrClean(S->GetPlayerName(), 16);
				if (Met.Num() && Met[0].Code == C && Met[0].Name == Name) { continue; }
				if (Met.ContainsByPredicate([&](const FMet& M) { return M.Code == C && M.Name == Name; })) { continue; }
				Met.RemoveAll([&C](const FMet& M) { return M.Code == C; });
				Met.Insert({ C, Name }, 0);
				Met.SetNum(FMath::Min(Met.Num(), 6));
				++N;
				SaveT = 1.f;
			}
		}
	}
	return true;
}

// ---------------------------------------------------------------- on disk

void UBSFriends::Save()
{
	SaveT = -1.f;
	if (BSSave::IsTest()) { return; }
	const TSharedRef<FJsonObject> J = MakeShared<FJsonObject>();
	TArray<TSharedPtr<FJsonValue>> L, Bl, Mt;
	for (const FBSFriend& F : List)
	{
		const TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
		O->SetStringField(TEXT("id"), F.Id);
		O->SetStringField(TEXT("code"), F.Code);
		O->SetStringField(TEXT("name"), F.Name);
		O->SetNumberField(TEXT("state"), F.State);
		O->SetNumberField(TEXT("unread"), F.Unread);
		O->SetStringField(TEXT("pic"), F.Pic);
		TArray<TSharedPtr<FJsonValue>> Tk;
		for (const FBSLine& Q : F.Talk)
		{
			// a lobby is gone by the next time
			if (!Q.Lobby.IsEmpty()) { continue; }
			const TSharedRef<FJsonObject> P = MakeShared<FJsonObject>();
			P->SetStringField(TEXT("i"), Q.Id);
			P->SetStringField(TEXT("x"), Q.Text);
			P->SetNumberField(TEXT("at"), double(Q.At));
			P->SetBoolField(TEXT("me"), Q.bMine);
			P->SetBoolField(TEXT("ok"), Q.bThere);
			Tk.Add(MakeShared<FJsonValueObject>(P));
		}
		O->SetArrayField(TEXT("talk"), Tk);
		L.Add(MakeShared<FJsonValueObject>(O));
	}
	for (const FString& B : Blocked) { Bl.Add(MakeShared<FJsonValueString>(B)); }
	for (const FMet& M : Met) { Mt.Add(MakeShared<FJsonValueString>(M.Code + TEXT(" ") + M.Name)); }
	J->SetArrayField(TEXT("friends"), L);
	J->SetArrayField(TEXT("blocked"), Bl);
	J->SetArrayField(TEXT("met"), Mt);
	FString S;
	FJsonSerializer::Serialize(J, TJsonWriterFactory<>::Create(&S));
	// written beside and moved over, so a crash in the middle loses nothing
	const FString Tmp = FrFile() + TEXT(".new");
	if (FFileHelper::SaveStringToFile(S, *Tmp, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) { IFileManager::Get().Move(*FrFile(), *Tmp, true, true); }
}

void UBSFriends::Load()
{
	FString S;
	TSharedPtr<FJsonObject> J;
	if (BSSave::IsTest() || !FFileHelper::LoadFileToString(S, *FrFile()) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S), J) || !J.IsValid()) { return; }
	const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
	if (J->TryGetArrayField(TEXT("friends"), A))
	{
		for (const TSharedPtr<FJsonValue>& V : *A)
		{
			const TSharedPtr<FJsonObject>* O = nullptr;
			if (!V->TryGetObject(O) || List.Num() >= FrMost) { continue; }
			FBSFriend F;
			(*O)->TryGetStringField(TEXT("id"), F.Id);
			(*O)->TryGetStringField(TEXT("code"), F.Code);
			(*O)->TryGetStringField(TEXT("name"), F.Name);
			(*O)->TryGetStringField(TEXT("pic"), F.Pic);
			(*O)->TryGetNumberField(TEXT("state"), F.State);
			(*O)->TryGetNumberField(TEXT("unread"), F.Unread);
			F.State = FMath::Clamp(F.State, 0, 2);
			if (F.Code.Len() != 8) { continue; }
			const TArray<TSharedPtr<FJsonValue>>* Tk = nullptr;
			if ((*O)->TryGetArrayField(TEXT("talk"), Tk))
			{
				for (const TSharedPtr<FJsonValue>& Q : *Tk)
				{
					const TSharedPtr<FJsonObject>* P = nullptr;
					if (!Q->TryGetObject(P)) { continue; }
					FBSLine L;
					double At = 0.0;
					(*P)->TryGetStringField(TEXT("i"), L.Id);
					(*P)->TryGetStringField(TEXT("x"), L.Text);
					(*P)->TryGetNumberField(TEXT("at"), At);
					(*P)->TryGetBoolField(TEXT("me"), L.bMine);
					(*P)->TryGetBoolField(TEXT("ok"), L.bThere);
					L.At = int64(At);
					if (!L.bMine) { F.Had.Add(L.Id); }
					F.Talk.Add(L);
				}
			}
			if (F.Pic == TEXT("photo") && FFileHelper::LoadFileToArray(F.Photo, *FrFace(F.Code), FILEREAD_Silent)) { F.PhotoSum = FCrc::MemCrc32(F.Photo.GetData(), F.Photo.Num()); }
			List.Add(F);
		}
	}
	if (J->TryGetArrayField(TEXT("blocked"), A)) { for (const TSharedPtr<FJsonValue>& V : *A) { Blocked.Add(V->AsString()); } }
	if (J->TryGetArrayField(TEXT("met"), A)) { for (const TSharedPtr<FJsonValue>& V : *A) { FMet M; if (V->AsString().Split(TEXT(" "), &M.Code, &M.Name)) { Met.Add(M); } } }
}

// ---------------------------------------------------------------- tests

/** Two copies on one PC: ask, accept, write both ways, send a picture, write to someone who isn't there, block. */
void UBSFriends::TestStep(float Dt)
{
	TestT += Dt;
	const FString Him = UBSOnline::FriendCode(TestIds[2 - Test]);
	FBSFriend* F = Find(Him);
	auto Log = [this](const FString& S) { UE_LOG(LogTemp, Display, TEXT("Scarline: friends %s %.0f s: %s"), Test == 1 ? TEXT("host") : TEXT("friend"), TestT, *S); };
	if (Test == 1)
	{
		// he asks before the other copy has even started, and writes as soon as he may
		if (TestAt == 0 && TestT > 1.f) { ++TestAt; Log(Add(UBSOnline::FriendCode(Me))); Log(Add(TEXT("abc"))); Log(Add(Him.Left(4) + TEXT("-") + Him.Mid(4).ToLower())); }
		if (TestAt == 1 && F && F->State == FBSFriend::Friend) { ++TestAt; Log(TEXT("friend: ") + F->Name); Say(Him, TEXT("Hello \"there\" \\ €uro 😀")); Say(Him, FString::ChrN(400, 'x')); Invite(Him); }
	}
	else
	{
		if (TestAt == 0 && F && F->State == FBSFriend::Asking) { ++TestAt; Log(TEXT("asked by ") + F->Name); Accept(Him); }
		if (TestAt == 1 && F && F->Talk.Num() >= 3) { ++TestAt; for (const FBSLine& L : F->Talk) { Log(FString::Printf(TEXT("got %d letters, lobby '%s': %s"), L.Text.Len(), *L.Lobby, *L.Text.Left(40))); } Say(Him, TEXT("Got them")); }
	}
	// later, in the second match: lines come in, and the box for answering opens
	ABSPlayerController* Pc = Cast<ABSPlayerController>(GetGameInstance()->GetFirstLocalPlayerController());
	const UBSAssets* As = GetGameInstance()->GetSubsystem<UBSAssets>();
	static float In = 0.f;
	static int32 Lines2 = 0;
	In = As && As->bInMatch ? In + Dt : 0.f;
	if (In > 11.f + Lines2 * 6.f && Lines2 < 9) { ++Lines2; Say(Him, FString::Printf(TEXT("Line %d, they are pushing B, come over here"), Lines2)); }
	if (Pc && In > 20.f && In < 30.f && !Pc->Quick.IsValid()) { Pc->QuickTalk(true); Log(TEXT("quick open")); }
	if (Pc && In > 31.f && Pc->Quick.IsValid()) { Pc->QuickTalk(false); Log(TEXT("quick closed")); }
	static float Next = 10.f;
	if (TestT > Next && F)
	{
		Next += 15.f;
		int32 There = 0, Out = 0;
		for (const FBSLine& L : F->Talk) { if (L.bMine) { ++Out; There += L.bThere ? 1 : 0; } }
		Log(FString::Printf(TEXT("state %d on %d doing '%s' talk %d, mine %d there %d, unread %d, photo %d"), F->State, F->bOn ? 1 : 0, *F->Doing, F->Talk.Num(), Out, There, F->Unread, F->Photo.Num()));
	}
}

void UBSFriends::Pretend()
{
	if (bPretend || !BSSave::IsTest()) { return; }
	bPretend = true;
	Me = TEXT("pretend");
	auto One = [this](const TCHAR* Code, const TCHAR* Name, int32 State, bool bOn, const TCHAR* Doing, const TCHAR* Lobby, const TCHAR* Pic, int32 Un)
	{
		FBSFriend F;
		F.Id = Code; F.Code = Code; F.Name = Name; F.State = State; F.bOn = bOn; F.Doing = Doing; F.Lobby = Lobby; F.Pic = Pic; F.Unread = Un;
		List.Add(F);
	};
	One(TEXT("AAAA2222"), TEXT("Marsh"), FBSFriend::Asking, false, TEXT(""), TEXT(""), TEXT("st_claw"), 0);
	One(TEXT("BBBB2222"), TEXT("G0ouldy"), FBSFriend::Friend, true, TEXT("In a lobby"), TEXT("K7PM2X"), TEXT("st_hanok"), 2);
	One(TEXT("CCCC2222"), TEXT("Tomasz"), FBSFriend::Friend, true, TEXT("Playing, Foundry"), TEXT(""), TEXT("st_foundry"), 0);
	One(TEXT("DDDD2222"), TEXT("Ellie"), FBSFriend::Friend, false, TEXT(""), TEXT(""), TEXT("st_dunes"), 0);
	One(TEXT("EEEE2222"), TEXT(""), FBSFriend::Asked, false, TEXT(""), TEXT(""), TEXT(""), 0);
	FBSFriend& G = List[1];
	auto Line = [&G](bool bMine, const TCHAR* Text, int32 Ago, bool bThere = true, const TCHAR* Lobby = TEXT("")) { FBSLine L; L.bMine = bMine; L.Text = Text; L.At = FrNow() - Ago; L.bThere = bThere; L.Lobby = Lobby; G.Talk.Add(L); };
	Line(false, TEXT("on in 10?"), 1500);
	Line(true, TEXT("yep, just finishing one on Hanok"), 1440);
	Line(true, TEXT("ranked or rivals?"), 1430);
	Line(false, TEXT("Rivals first, they beat us three times yesterday and I want that back. Then ranked."), 1300);
	Line(true, TEXT("deal"), 1280);
	Line(false, TEXT("Invited you to a lobby"), 40, true, TEXT("K7PM2X"));
	Line(true, TEXT("coming"), 8, false);
	Met = { { TEXT("FFFF2222"), TEXT("Rook") } };
	Open = TEXT("BBBB2222");
	++N;
}
