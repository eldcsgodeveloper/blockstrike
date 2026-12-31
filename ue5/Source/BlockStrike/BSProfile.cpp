#include "BSProfile.h"
#include "BSFace.h"
#include "Misc/SecureHash.h"
#include "BSGuns.h"
#include "Dom/JsonObject.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Async/Async.h"
#include "HAL/FileManager.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "HAL/PlatformProcess.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Misc/ScopeLock.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	const TCHAR* Rar[] = { TEXT("blue"), TEXT("purple"), TEXT("pink"), TEXT("red"), TEXT("gold"), TEXT("ch"), TEXT("rank"), TEXT("dev") };
	const TCHAR* RarName[] = { TEXT("Mil-Spec"), TEXT("Restricted"), TEXT("Classified"), TEXT("Covert"), TEXT("Rare Special"), TEXT("Challenge"), TEXT("Ranked"), TEXT("Developer") };
	const TCHAR* RarHex[] = { TEXT("4b69ff"), TEXT("8847ff"), TEXT("d32ce6"), TEXT("eb4b4b"), TEXT("e4ae39"), TEXT("f2ead2"), TEXT("ffb54a"), TEXT("ff7a1f") };
	const float RarOdds[] = { 70.f, 20.f, 7.f, 2.4f, 0.6f, 0.f, 0.f, 0.f };
	const int32 RarSell[] = { 15, 40, 100, 250, 800, 0, 0, 0 };
	constexpr int32 CasePrice = 100;

	struct FBook { TMap<FString, FBSSkin> Skins; TArray<FString> Order; TArray<FBSCase> Cases; TArray<FBSChallenge> Challenges; };
	const FBook& Book()
	{
		static FBook B;
		static bool bRead = false;
		if (bRead)
		{
			return B;
		}
		bRead = true;
		FString Text;
		TSharedPtr<FJsonObject> J;
		if (!FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / TEXT("Data/skins.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid())
		{
			return B;
		}
		for (const TSharedPtr<FJsonValue>& V : J->GetArrayField(TEXT("skins")))
		{
			const TSharedPtr<FJsonObject> O = V->AsObject();
			FBSSkin S;
			S.Id = O->GetStringField(TEXT("id"));
			S.Weapon = O->GetStringField(TEXT("w"));
			S.Name = O->GetStringField(TEXT("name"));
			S.Rarity = O->GetStringField(TEXT("r"));
			O->TryGetStringField(TEXT("cs"), S.Case);
			O->TryGetStringField(TEXT("fam"), S.Fam);
			O->TryGetBoolField(TEXT("anim"), S.bAnim);
			O->TryGetBoolField(TEXT("gen"), S.bGen);
			O->TryGetBoolField(TEXT("glow"), S.bGlow);
			double D;
			S.Coat = O->TryGetNumberField(TEXT("coat"), D) ? float(D) : S.Coat;
			S.Relief = O->TryGetNumberField(TEXT("rel"), D) ? float(D) : S.Relief;
			S.Brush = O->TryGetNumberField(TEXT("br"), D) ? float(D) : 0.f;
			S.Wear = O->TryGetNumberField(TEXT("wear"), D) ? float(D) : S.Wear;
			if (O->TryGetStringField(TEXT("fx"), S.Fx))
			{
				auto List = [&O](const TCHAR* K, TArray<float>& L) { for (const TSharedPtr<FJsonValue>& X : O->GetArrayField(K)) { L.Add(float(X->AsNumber())); } };
				List(TEXT("c"), S.C);
				List(TEXT("v"), S.V);
				List(TEXT("q"), S.Q);
				List(TEXT("b"), S.B);
				List(TEXT("off"), S.Off);
			}
			B.Order.Add(S.Id);
			B.Skins.Add(S.Id, S);
		}
		for (const TSharedPtr<FJsonValue>& V : J->GetArrayField(TEXT("cases")))
		{
			const TSharedPtr<FJsonObject> O = V->AsObject();
			B.Cases.Add({ O->GetStringField(TEXT("id")), O->GetStringField(TEXT("name")), FLinearColor(FColor::FromHex(O->GetStringField(TEXT("col")))) });
		}
		for (const TSharedPtr<FJsonValue>& V : J->GetArrayField(TEXT("chal")))
		{
			const TSharedPtr<FJsonObject> O = V->AsObject();
			FBSChallenge C;
			C.Key = O->GetStringField(TEXT("k"));
			C.Skin = O->GetStringField(TEXT("skin"));
			C.Goal = O->GetIntegerField(TEXT("goal"));
			C.Name = O->GetStringField(TEXT("name"));
			C.How = O->GetStringField(TEXT("how"));
			B.Challenges.Add(C);
		}
		return B;
	}
	FString GTestDir; // set only while TestDisk runs
	FString File() { return (GTestDir.IsEmpty() ? BSSave::Folder() : GTestDir) / TEXT("Profile.json"); }
	/** A second copy among his documents, where backups and a new PC will find it. */
	FString Spare() { return !GTestDir.IsEmpty() ? GTestDir / TEXT("Spare.json") : FString(FPlatformProcess::UserDir()) / TEXT("Scarline/Profile.json"); }
}

FString BSSave::Folder()
{
	static const FString F = FString(FPlatformProcess::UserSettingsDir()) / TEXT("BlockStrike");
	return F;
}

bool BSSave::IsTest()
{
	FString Net;
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("BSShots")) || FParse::Value(FCommandLine::Get(), TEXT("BSNet="), Net) || IsRunningCommandlet();
	return bTest;
}

const FString& BSSave::Ini()
{
	static FString Path;
	if (Path.IsEmpty())
	{
		Path = Folder() / TEXT("Settings.ini");
		if (!FPaths::FileExists(Path))
		{
			TArray<FString> L;
			GConfig->GetSection(TEXT("BlockStrike"), L, GGameUserSettingsIni);
			FString Text = TEXT("[BlockStrike]\r\n");
			for (const FString& S : L) { if (!S.StartsWith(TEXT("Tuned"))) { Text += S + TEXT("\r\n"); } }
			FFileHelper::SaveStringToFile(Text, *Path);
		}
		Path = FConfigCacheIni::NormalizeConfigIniPath(Path);
		GConfig->LoadFile(Path);
	}
	return Path;
}

UBSProfile* UBSProfile::Get(const UObject* Context)
{
	const UWorld* W = Context ? Context->GetWorld() : nullptr;
	return W && W->GetGameInstance() ? W->GetGameInstance()->GetSubsystem<UBSProfile>() : nullptr;
}

const TMap<FString, FBSSkin>& UBSProfile::Skins() { return Book().Skins; }
const TArray<FString>& UBSProfile::Order() { return Book().Order; }
const TArray<FBSCase>& UBSProfile::Cases() { return Book().Cases; }
const TArray<FBSChallenge>& UBSProfile::Challenges() { return Book().Challenges; }

const FBSSkin* UBSProfile::Find(const FString& Id)
{
	FString Base, Number;
	return Book().Skins.Find(Id.Split(TEXT("#"), &Base, &Number) ? Base : Id);
}

namespace
{
	/** A number between 0 and 1 that belongs to this number. Never change this: it is what people own. */
	float Lot(int32 N, uint32 Of) { uint32 X = uint32(N) * 2654435761u ^ Of * 2246822519u; X ^= X >> 15; X *= 2246822519u; X ^= X >> 13; X *= 3266489917u; X ^= X >> 16; return float(X & 0xffffff) / 16777216.f; }
	void Ink3(TArray<float>& C, int32 I, float R, float G, float B) { C[I * 3] = R; C[I * 3 + 1] = G; C[I * 3 + 2] = B; }
}

FBSLook UBSProfile::LookOf(const FString& Id)
{
	FBSLook L;
	FString Base, Number;
	const FBSSkin* S = Find(Id);
	if (!S) { return L; }
	L.C = S->C;
	L.V = S->V;
	if (!S->bGen || L.C.Num() < 12 || L.V.Num() < 4 || S->Q.Num() < 4 || !Id.Split(TEXT("#"), &Base, &Number)) { return L; }
	const int32 N = FCString::Atoi(*Number);
	const float A = Lot(N, 1), B = Lot(N, 2);
	L.X = FMath::Floor(Lot(N, 3) * 40.f) * 0.7f;
	L.Y = FMath::Floor(Lot(N, 4) * 40.f) * 0.7f;
	auto Swap3 = [&L](int32 I, int32 J) { for (int32 K = 0; K < 3; ++K) { Swap(L.C[I * 3 + K], L.C[J * 3 + K]); } };
	if (S->Fx == TEXT("lx_fade"))
	{
		// 80 to 100: how far down the blade the colours come
		const int32 P = A > 0.985f ? 100 : 80 + FMath::FloorToInt32(A / 0.985f * 20.f);
		L.V[3] /= FMath::Lerp(0.58f, 1.f, (P - 80) / 20.f);
		L.Word = FString::Printf(TEXT("%d%%"), P);
		L.bRare = P >= 99;
		L.Worth = P == 100 ? 3.f : P == 99 ? 2.f : P >= 95 ? 1.3f : 1.f;
		L.X = L.Y = 0.f;
	}
	else if (S->Fx == TEXT("lx_doppler"))
	{
		if (A >= 0.93f)
		{
			L.bRare = true;
			const bool bRuby = A < 0.955f, bSapphire = !bRuby && A < 0.98f, bPearl = !bRuby && !bSapphire && A < 0.993f;
			L.Word = bRuby ? TEXT("Ruby") : bSapphire ? TEXT("Sapphire") : bPearl ? TEXT("Black Pearl") : TEXT("Emerald");
			L.Key = bRuby ? TEXT("ruby") : bSapphire ? TEXT("sapphire") : bPearl ? TEXT("pearl") : TEXT("emerald");
			L.Worth = bRuby || bSapphire ? 4.f : bPearl ? 5.f : 8.f;
			if (bRuby) { Ink3(L.C, 0, 0.16f, 0.f, 0.006f); Ink3(L.C, 1, 0.62f, 0.004f, 0.02f); Ink3(L.C, 2, 0.95f, 0.02f, 0.05f); Ink3(L.C, 3, 1.f, 0.22f, 0.2f); }
			else if (bSapphire) { Ink3(L.C, 0, 0.f, 0.012f, 0.17f); Ink3(L.C, 1, 0.004f, 0.07f, 0.72f); Ink3(L.C, 2, 0.01f, 0.2f, 1.f); Ink3(L.C, 3, 0.2f, 0.62f, 1.f); }
			else if (bPearl) { Ink3(L.C, 0, 0.006f, 0.005f, 0.012f); Ink3(L.C, 1, 0.05f, 0.016f, 0.1f); Ink3(L.C, 2, 0.22f, 0.06f, 0.36f); Ink3(L.C, 3, 0.42f, 0.36f, 0.62f); }
			else { Ink3(L.C, 0, 0.f, 0.05f, 0.016f); Ink3(L.C, 1, 0.f, 0.32f, 0.08f); Ink3(L.C, 2, 0.02f, 0.72f, 0.16f); Ink3(L.C, 3, 0.4f, 1.f, 0.5f); }
		}
		else
		{
			const int32 P = A < 0.24f ? 1 : A < 0.48f ? 2 : A < 0.72f ? 3 : 4;
			L.Word = FString::Printf(TEXT("Phase %d"), P);
			if (P > 1) { L.Key = FString::Printf(TEXT("p%d"), P); }
			if (P == 2) { Swap3(1, 2); for (int32 K = 3; K < 6; ++K) { L.C[K] = FMath::Min(1.f, L.C[K] * 1.5f); } }
			if (P == 3) { Ink3(L.C, 1, 0.004f, 0.2f, 0.26f); Ink3(L.C, 2, 0.02f, 0.05f, 0.55f); Ink3(L.C, 3, 0.05f, 0.6f, 0.5f); }
			if (P == 4) { Ink3(L.C, 0, 0.004f, 0.01f, 0.07f); Ink3(L.C, 1, 0.02f, 0.11f, 0.62f); Ink3(L.C, 3, 0.12f, 0.7f, 0.95f); }
			L.Worth = P == 2 || P == 4 ? 1.3f : 1.f;
		}
	}
	else if (S->Fx == TEXT("lx_marbled"))
	{
		if (A >= 0.96f)
		{
			L.bRare = true; L.Word = TEXT("Fire and Ice"); L.Key = TEXT("ice"); L.Worth = 4.f;
			Ink3(L.C, 0, 0.8f, 0.012f, 0.012f); Ink3(L.C, 1, 0.012f, 0.085f, 0.86f); Ink3(L.C, 2, 0.8f, 0.012f, 0.012f); Ink3(L.C, 3, 0.55f, 0.5f, 0.75f);
		}
		else if (B < 0.33f) { Swap3(0, 1); }
		else if (B < 0.66f) { Swap3(1, 2); }
	}
	else if (S->Fx == TEXT("lx_deepfield"))
	{
		if (A >= 0.96f)
		{
			L.bRare = true; L.Word = TEXT("Supernova"); L.Key = TEXT("nova"); L.Worth = 4.f;
			Ink3(L.C, 1, 0.75f, 0.09f, 0.01f); Ink3(L.C, 2, 1.f, 0.42f, 0.05f); Ink3(L.C, 3, 1.f, 0.9f, 0.62f);
		}
		else
		{
			const int32 P = 20 + FMath::FloorToInt32(B * 80.f);
			L.Word = FString::Printf(TEXT("%d%%"), P);
			for (int32 K = 3; K < 12; ++K) { L.C[K] *= FMath::Lerp(0.55f, 1.3f, (P - 20) / 80.f); }
			L.Worth = P >= 95 ? 1.5f : 1.f;
		}
	}
	else if (S->Fx == TEXT("lx_casehard"))
	{
		// mostly gold and purple; now and then nearly all blue
		const int32 P = A >= 0.98f ? 90 + FMath::FloorToInt32(B * 10.f) : 8 + FMath::FloorToInt32(FMath::Pow(A / 0.98f, 1.6f) * 62.f);
		const float K = FMath::Clamp((P - 25) / 65.f, 0.f, 1.f);
		for (int32 I = 1; I < 4; ++I) { for (int32 J = 0; J < 3; ++J) { L.C[I * 3 + J] = FMath::Lerp(L.C[I * 3 + J], L.C[J] * (I == 3 ? 1.7f : I == 2 ? 1.2f : 0.7f), K * (I == 1 ? 0.9f : 1.f)); } }
		L.Word = FString::Printf(TEXT("%d%% blue"), P);
		L.bRare = P >= 90;
		if (L.bRare) { L.Key = TEXT("blue"); }
		L.Worth = L.bRare ? 5.f : P >= 55 ? 1.5f : 1.f;
	}
	return L;
}

FString UBSProfile::NameOf(const FString& Id)
{
	const FBSSkin* S = Find(Id);
	if (!S) { return FString(); }
	const FString W = LookOf(Id).Word;
	return W.IsEmpty() ? S->Name : S->Name + TEXT(" ") + W;
}

FString UBSProfile::PicOf(const FString& Id)
{
	const FBSSkin* S = Find(Id);
	if (!S) { return Id; }
	const FString K = LookOf(Id).Key;
	return K.IsEmpty() ? S->Id : S->Id + TEXT("___") + K;
}

TArray<FString> UBSProfile::Looks()
{
	TArray<FString> L;
	for (const FString& Id : Order())
	{
		const FBSSkin& S = Skins()[Id];
		if (!S.bGen || !(S.Fx == TEXT("lx_doppler") || S.Fx == TEXT("lx_marbled") || S.Fx == TEXT("lx_deepfield") || S.Fx == TEXT("lx_casehard"))) { continue; }
		TSet<FString> Seen;
		for (int32 N = 1; N < 1000; ++N)
		{
			const FString One = FString::Printf(TEXT("%s#%d"), *Id, N), K = LookOf(One).Key;
			if (!K.IsEmpty() && !Seen.Contains(K)) { Seen.Add(K); L.Add(One); }
		}
	}
	return L;
}

int32 UBSProfile::RarityRank(const FString& R)
{
	for (int32 I = 0; I < UE_ARRAY_COUNT(Rar); ++I)
	{
		if (R == Rar[I])
		{
			return I;
		}
	}
	return 0;
}

FLinearColor UBSProfile::RarityColour(const FString& R) { return FLinearColor(FColor::FromHex(RarHex[RarityRank(R)])); }
FString UBSProfile::RarityName(const FString& R) { return RarName[RarityRank(R)]; }

int32 UBSProfile::SellPrice(const FString& Id)
{
	const FBSSkin* S = Find(Id);
	return S ? FMath::RoundToInt32(RarSell[RarityRank(S->Rarity)] * (S->Weapon == TEXT("sticker") ? 0.6f : 1.f) * LookOf(Id).Worth) : 0;
}

int32 UBSProfile::Price(const FString& Case) { return Case == TEXT("stickers1") ? 60 : CasePrice; }

float UBSProfile::BotSkill(int32 M)
{
	// every rank meets its own bots: gentle in Iron, normal by Gold, hard in Platinum, and past hard after that
	static const float At[][2] = { { 500.f, 0.f }, { 800.f, 0.3f }, { 950.f, 0.62f }, { 1100.f, 1.f }, { 1250.f, 1.4f }, { 1400.f, 1.8f }, { 1600.f, 2.2f }, { 1800.f, 2.55f }, { 2200.f, 3.f } };
	for (int32 I = 1; I < UE_ARRAY_COUNT(At); ++I) { if (M < At[I][0]) { return FMath::Lerp(At[I - 1][1], At[I][1], FMath::Clamp((M - At[I - 1][0]) / (At[I][0] - At[I - 1][0]), 0.f, 1.f)); } }
	return 3.f;
}

FString UBSProfile::BotWord(int32 M)
{
	const float S = BotSkill(M);
	return S < 0.35f ? TEXT("Recruits") : S < 0.8f ? TEXT("Regulars") : S < 1.3f ? TEXT("Veterans") : S < 1.75f ? TEXT("Specialists") : S < 2.2f ? TEXT("Elite units") : TEXT("The best there are");
}

TArrayView<const UBSProfile::FStep> UBSProfile::Steps()
{
	static const FStep L[] = { { TEXT("Iron"), 0, TEXT("rk_iron") }, { TEXT("Bronze"), 800, TEXT("rk_bronze") }, { TEXT("Silver"), 950, TEXT("rk_silver") }, { TEXT("Gold"), 1100, TEXT("rk_gold") }, { TEXT("Platinum"), 1250, TEXT("rk_plat") }, { TEXT("Diamond"), 1400, TEXT("rk_diamond") }, { TEXT("Master"), 1600, TEXT("rk_master") }, { TEXT("Elite"), 1800, TEXT("rk_elite") } };
	return MakeArrayView(L);
}

TArrayView<const UBSProfile::FWins> UBSProfile::WinSteps()
{
	static const FWins L[] = { { 5, 100 }, { 10, 150 }, { 25, 300 }, { 50, 500 }, { 100, 1000 } };
	return MakeArrayView(L);
}

/** Everything his rank and his wins have earned and he has not had yet. */
void UBSProfile::Reward()
{
	for (const FStep& R : Steps())
	{
		const FString Uid = FString(TEXT("rk_")) + FString(R.Rank).ToLower();
		const FBSSkin* S = Find(R.Skin);
		if (!S || !Placed() || Peak < R.At || Receipts.Contains(Uid)) { continue; }
		Receipts.Add(Uid);
		Items.Add({ Uid, R.Skin });
		Notes.Add({ FString::Printf(TEXT("%s reward  %s"), R.Rank, *S->Name), 7.f });
		bDirty = true;
	}
	for (const FWins& R : WinSteps())
	{
		const FString Mark = FString::Printf(TEXT("rkwins:%d"), R.At);
		if (Wins < R.At || Receipts.Contains(Mark)) { continue; }
		Receipts.Add(Mark);
		AddCoins(R.Pays, FString::Printf(TEXT("%d ranked wins"), R.At));
	}
}

FString UBSProfile::StuckAt(const FString& Weapon, int32 Place) const
{
	const FString* Uid = Stuck.Find(FString::Printf(TEXT("%s:%d"), *Weapon, Place));
	const FBSOwned* O = Uid ? Items.FindByPredicate([Uid](const FBSOwned& Q) { return Q.Uid == *Uid; }) : nullptr;
	return O ? O->Skin : FString();
}

int32 UBSProfile::Loose(const FString& Id) const
{
	const FBSSkin* S = Find(Id);
	int32 N = 0;
	for (const FBSOwned& O : Items)
	{
		if (O.Skin != Id) { continue; }
		if (S && S->Rarity == TEXT("dev")) { return 99; } // a signature goes on as often as its owner likes
		bool bUsed = false;
		for (const auto& Q : Stuck) { bUsed = bUsed || Q.Value == O.Uid; }
		N += bUsed ? 0 : 1;
	}
	return N;
}

bool UBSProfile::StickOn(const FString& Weapon, int32 Place, const FString& Id)
{
	const FBSSkin* S = Find(Id);
	if (!S || S->Weapon != TEXT("sticker") || Place < 0 || Place > 3) { return false; }
	const bool bDev = S->Rarity == TEXT("dev");
	for (const FBSOwned& O : Items)
	{
		bool bUsed = false;
		for (const auto& Q : Stuck) { bUsed = bUsed || (!bDev && Q.Value == O.Uid); }
		if (O.Skin == Id && !bUsed) { Stuck.Add(FString::Printf(TEXT("%s:%d"), *Weapon, Place), O.Uid); Save(); return true; }
	}
	return false;
}

void UBSProfile::StickOff(const FString& Weapon, int32 Place) { Stuck.Remove(FString::Printf(TEXT("%s:%d"), *Weapon, Place)); Save(); }

void UBSProfile::SetPhoto(const TArray<uint8>& Jpeg)
{
	Photo = Jpeg;
	Pic = TEXT("photo");
	if (!BSSave::IsTest()) { FFileHelper::SaveArrayToFile(Photo, *BSFace::File()); }
	Save();
}

bool UBSProfile::Redeem(const FString& Code)
{
	// only what a code turns into is in the game, never the code
	static const TCHAR* Known[] = { TEXT("4EBD2EBAAED368CB21E648C141F19FE4DD8EFDBC"), TEXT("42D6A7D87B5536DF3F9212AC3F705C337CE82381") };
	const FTCHARToUTF8 T(*(TEXT("scarline:") + Code.TrimStartAndEnd().ToUpper()));
	uint8 H[FSHA1::DigestSize];
	FSHA1::HashBuffer(T.Get(), T.Length(), H);
	const FString Got = BytesToHex(H, FSHA1::DigestSize);
	if (Got == TEXT("F2BB53C405D9302DAC5A9DAB19BD7E8CA7E3934C"))
	{
		// once for each profile
		if (!Gift(TEXT("code:ember1"), 10000, TEXT("Code"))) { return false; }
		Save();
		return true;
	}
	if (Got == TEXT("A98B111661C9763C9EE3C1638D011B7BA763F758"))
	{
		// a knife, once for each profile
		static const FString Mark = TEXT("code:tiger1");
		if (Receipts.Contains(Mark)) { return false; }
		Receipts.Add(Mark);
		const FString Id = TEXT("kar_tiger__kestrel#417");
		Items.Add({ FGuid::NewGuid().ToString().Left(12), Id });
		Notes.Add({ TEXT("Kestrel  ") + NameOf(Id), 9.f });
		Save();
		return true;
	}
	if (Got != Known[0] && Got != Known[1]) { return false; }
	for (const TCHAR* Id : { TEXT("st_young"), TEXT("st_gould") }) { if (!CountOf(Id)) { Items.Add({ FString(TEXT("dev_")) + Id, Id }); } }
	Notes.Add({ TEXT("Developer stickers"), 6.f });
	Save();
	return true;
}

void UBSProfile::RedeemOnline(const FString& Code, TFunction<void(bool)> Then)
{
	const FString Clean = Code.TrimStartAndEnd().ToUpper();
	if (Clean.Len() < 12) { Then(false); return; }
	// slow on purpose, so that nobody finds a code by trying them all
	FString Got;
	{
		const FTCHARToUTF8 T(*(TEXT("scarline:") + Clean));
		uint8 H[FSHA1::DigestSize];
		FSHA1::HashBuffer(T.Get(), T.Length(), H);
		for (int32 I = 0; I < 200000; ++I) { FSHA1::HashBuffer(H, FSHA1::DigestSize, H); }
		Got = BytesToHex(H, FSHA1::DigestSize);
	}
	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Rq = FHttpModule::Get().CreateRequest();
	Rq->SetURL(TEXT("https://raw.githubusercontent.com/eldcsgodeveloper/blockstrike/main/ue5/codes.json"));
	Rq->SetVerb(TEXT("GET"));
	Rq->SetTimeout(12.f);
	Rq->OnProcessRequestComplete().BindWeakLambda(this, [this, Got, Then](FHttpRequestPtr, FHttpResponsePtr Rs, bool bOk)
	{
		TSharedPtr<FJsonObject> J;
		const TSharedPtr<FJsonObject>* E = nullptr;
		FString Mark;
		double N = 0.0;
		const bool bGood = bOk && Rs.IsValid() && Rs->GetResponseCode() == 200 && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Rs->GetContentAsString()), J) && J.IsValid()
			&& J->TryGetObjectField(Got, E) && (*E)->TryGetStringField(TEXT("mark"), Mark) && Mark.StartsWith(TEXT("code:")) && (*E)->TryGetNumberField(TEXT("coins"), N) && N > 0.0 && N <= 50000.0;
		const bool bPaid = bGood && Gift(Mark, int32(N), TEXT("Code"));
		if (bPaid) { Save(); }
		Then(bPaid);
	});
	Rq->ProcessRequest();
}

/** Second models share their finishes with the gun they stand for. */
FString UBSProfile::WeaponKey(int32 I)
{
	return I == BSGuns::G3 ? TEXT("ak") : I == BSGuns::G36 ? TEXT("m4") : I == BSGuns::R700 ? TEXT("awp") : I >= 0 && I < BSGuns::Num ? BSGuns::List[I].Key : TEXT("");
}

FString UBSProfile::RankName(int32 M, bool bPlaced, FLinearColor* Colour, float* Part)
{
	static const struct { int32 At; const TCHAR* Name; const TCHAR* Hex; } R[] = { { 0, TEXT("Iron"), TEXT("8a8f99") }, { 800, TEXT("Bronze"), TEXT("c58a4a") }, { 950, TEXT("Silver"), TEXT("c9d3de") }, { 1100, TEXT("Gold"), TEXT("ffd23f") }, { 1250, TEXT("Platinum"), TEXT("5ee0c9") }, { 1400, TEXT("Diamond"), TEXT("7db3ff") }, { 1600, TEXT("Master"), TEXT("c58cff") }, { 1800, TEXT("Elite"), TEXT("ff6b5b") } };
	int32 I = 0;
	for (int32 K = 0; K < UE_ARRAY_COUNT(R); ++K)
	{
		I = M >= R[K].At ? K : I;
	}
	if (Colour)
	{
		*Colour = FLinearColor(FColor::FromHex(bPlaced ? R[I].Hex : R[0].Hex));
	}
	if (!bPlaced)
	{
		if (Part) { *Part = 0.f; }
		return TEXT("Unranked");
	}
	if (I == UE_ARRAY_COUNT(R) - 1)
	{
		if (Part) { *Part = FMath::Clamp((M - R[I].At) / 400.f, 0.f, 1.f); }
		return R[I].Name;
	}
	const float From = I == 0 ? 500.f : R[I].At, Span = (R[I + 1].At - From) / 3.f;
	const int32 D = FMath::Clamp(FMath::FloorToInt32((M - From) / Span), 0, 2);
	if (Part) { *Part = FMath::Clamp((M - From - Span * D) / Span, 0.f, 1.f); }
	static const TCHAR* Div[] = { TEXT(" III"), TEXT(" II"), TEXT(" I") };
	return FString(R[I].Name) + Div[D];
}

void UBSProfile::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Pid = FGuid::NewGuid().ToString();
	const FString Mine = File(), Good = Mine + TEXT(".bak");
	const bool bHad = Read(Mine, false) || Read(Good, false);
	if (!bHad && Read(Spare(), false))
	{
		bDirty = true;
		UE_LOG(LogTemp, Display, TEXT("Block Strike: profile brought back from the copy in Documents"));
	}
	else if (!bHad)
	{
		// the first start with one folder for all: gather up what the copies on this PC had each saved for themselves
		const FString Here = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Profile.json")), Packed = FString(FPlatformProcess::UserSettingsDir()) / TEXT("BlockStrikeUE/Saved/Profile.json");
		bool bAny = Read(Here, false);
		if (!FPaths::IsSamePath(Here, Packed)) { bAny = Read(Packed, bAny) || bAny; }
		// evenings when nobody fired a shot that counted were pictures being taken, not matches
		Log.RemoveAll([](const FBSLog& L) { return L.Kills == 0 && L.Deaths == 0; });
		bDirty = bAny;
		UE_LOG(LogTemp, Display, TEXT("Block Strike: profile gathered: %d coins, %d finishes, %d kills"), Coins, Items.Num(), Kills);
	}
	if (bHad)
	{
		// a copy in the project folder that the first gathering never saw, because the packaged game was started first
		for (const FString& Old : { FPaths::ProjectSavedDir() / TEXT("Profile.json"), FPaths::RootDir() / TEXT("../../Saved/Profile.json") }) { Adopt(FPaths::ConvertRelativePathToFull(Old)); }
	}
	Total = FMath::Max3(Total, Played, Log.Num());
	TotalWins = FMath::Min(Total, FMath::Max3(TotalWins, Wins, Log.FilterByPredicate([](const FBSLog& L) { return L.Result == TEXT("W"); }).Num()));
	if (FParse::Param(FCommandLine::Get(), TEXT("BSShots"))) { TestDisk(); }
	if (!BSSave::IsTest()) { Gift(TEXT("gift:2026-12-26"), 3000, TEXT("A gift for everyone")); }
	if (BSSave::IsTest()) { bPretend = true; Pid = FGuid::NewGuid().ToString(); }
	FFileHelper::LoadFileToArray(Photo, *BSFace::File(), FILEREAD_Silent);
	if (!BSSave::IsTest()) { Reward(); }
	Tick_ = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this](float) { Flush(false); return true; }), 0.5f);
}

/** Coins for everybody, once each: the mark is kept among the receipts, so restarts, updates and joined profiles don't pay twice. */
bool UBSProfile::Gift(const FString& Mark, int32 N, const FString& Why)
{
	if (Receipts.Contains(Mark)) { return false; }
	Receipts.Add(Mark);
	Coins += N;
	Notes.Add({ FString::Printf(TEXT("+%d  %s"), N, *Why), 9.f });
	bDirty = true;
	UE_LOG(LogTemp, Display, TEXT("Block Strike: gift %s, %d coins now"), *Mark, Coins);
	return true;
}

/** Adds an older profile once; its id is kept among the receipts so it can't be added twice. */
void UBSProfile::Adopt(const FString& Path)
{
	UBSProfile* O = NewObject<UBSProfile>(GetOuter());
	if (FPaths::IsSamePath(Path, File()) || !O->Read(Path, false) || O->Pid.IsEmpty() || O->Pid == Pid) { return; }
	const FString Mark = TEXT("old:") + O->Pid;
	if (Receipts.Contains(Mark)) { return; }
	Read(Path, true);
	Receipts.Add(Mark);
	bDirty = true;
	UE_LOG(LogTemp, Display, TEXT("Block Strike: older profile added: %d finishes, %d coins"), O->Items.Num(), O->Coins);
}

/** Saves, damages and restores a made-up profile in a scratch folder. The real one is only looked at. */
void UBSProfile::TestDisk()
{
	IFileManager& M = IFileManager::Get();
	const FString Real = File();
	FString Out = FString::Printf(TEXT("real: %lld bytes, saved %s, bak %d, copy %d\nnow: %d finishes, %d coins, %d kills\n"), M.FileSize(*Real), *M.GetTimeStamp(*Real).ToString(), M.FileExists(*(Real + TEXT(".bak"))), M.FileExists(*Spare()), Items.Num(), Coins, Kills);
	GTestDir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("ProfileTest"));
	M.DeleteDirectory(*GTestDir, false, true);
	auto Save_ = [this](int32 C)
	{
		UBSProfile* P = NewObject<UBSProfile>(GetOuter());
		P->Pid = TEXT("test"); P->Coins = C; P->Mmr = 1234; P->Items.Add({ TEXT("u1"), TEXT("ak_fire") }); P->Equipped.Add(TEXT("ak"), TEXT("ak_fire")); P->Counts.Add(TEXT("hsb"), 7);
		P->bDirty = true;
		P->Flush(true);
	};
	auto Load = [this](const FString& From, int32 C)
	{
		UBSProfile* P = NewObject<UBSProfile>(GetOuter());
		return P->Read(From, false) && P->Coins == C && P->Mmr == 1234 && P->Items.Num() == 1 && P->Equipped.FindRef(TEXT("ak")) == TEXT("ak_fire") && P->Counts.FindRef(TEXT("hsb")) == 7;
	};
	auto Say = [&Out](const TCHAR* What, bool bOk) { Out += FString::Printf(TEXT("%s: %s\n"), What, bOk ? TEXT("ok") : TEXT("FAILED")); };
	const FString Mine = File(), Good = Mine + TEXT(".bak");
	Save_(111); Say(TEXT("saved and read back"), Load(Mine, 111));
	Save_(222); Say(TEXT("saved again"), Load(Mine, 222)); Say(TEXT("previous kept"), Load(Good, 111));
	FFileHelper::SaveStringToFile(TEXT("{ \"coins\": 5, "), *Mine);
	Say(TEXT("half-written file refused"), !Load(Mine, 222)); Say(TEXT("previous still there"), Load(Good, 111));
	Say(TEXT("copy in Documents"), Load(Spare(), 222));
	GTestDir.Empty();
	FFileHelper::SaveStringToFile(Out, *(FPaths::ProjectSavedDir() / TEXT("profile_test.txt")));
}

void UBSProfile::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(Tick_);
	Flush(true);
	Super::Deinitialize();
}

void UBSProfile::Flush(bool bNow)
{
	if (!bDirty || bPretend || (!bNow && FPlatformTime::Seconds() - WroteAt < 3.0))
	{
		return;
	}
	bDirty = false;
	WroteAt = FPlatformTime::Seconds();
	static double Spared = -1e9;
	const bool bSpare = bNow || WroteAt - Spared > 600.0;
	if (bSpare) { Spared = WroteAt; }
	auto Write = [Out = Text(), bSpare]()
	{
		static FCriticalSection Door;
		FScopeLock Lock(&Door);
		// written beside the old one and only then put in its place: a crash or a power cut can't leave half a file
		const FString Mine = File(), New = Mine + TEXT(".new");
		IFileManager& M = IFileManager::Get();
		if (!FFileHelper::SaveStringToFile(Out, *New, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
		{
			UE_LOG(LogTemp, Error, TEXT("Block Strike: the profile could not be saved to %s"), *New);
			return;
		}
		if (M.FileExists(*Mine)) { M.Move(*(Mine + TEXT(".bak")), *Mine, true, true); }
		M.Move(*Mine, *New, true, true);
		if (bSpare && !FFileHelper::SaveStringToFile(Out, *Spare(), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) { UE_LOG(LogTemp, Warning, TEXT("Block Strike: no second copy of the profile at %s"), *Spare()); }
	};
	if (bNow) { Write(); } else { Async(EAsyncExecution::ThreadPool, MoveTemp(Write)); }
}

/** bMore: added to what is already there. */
bool UBSProfile::Read(const FString& Path, bool bMore)
{
	FString Text;
	TSharedPtr<FJsonObject> J;
	if (!FFileHelper::LoadFileToString(Text, *Path) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid())
	{
		return false;
	}
	if (bMore)
	{
		UBSProfile* O = NewObject<UBSProfile>(GetOuter());
		if (!O->Read(Path, false)) { return false; }
		Coins += O->Coins; Kills += O->Kills; Deaths += O->Deaths;
		if (O->Played > Played) { Mmr = O->Mmr; Peak = O->Peak; Played = O->Played; Wins = O->Wins; LastChange = O->LastChange; }
		if (Name.IsEmpty()) { Name = O->Name; }
		for (const FBSOwned& I : O->Items) { if (!Items.ContainsByPredicate([&I](const FBSOwned& Q) { return Q.Uid == I.Uid; })) { Items.Add(I); } }
		for (const auto& E : O->Equipped) { if (!Equipped.Contains(E.Key)) { Equipped.Add(E.Key, E.Value); } }
		for (const auto& E : O->Counts) { int32& V = Counts.FindOrAdd(E.Key); V = E.Key == TEXT("khw") || E.Key.StartsWith(TEXT("cm")) ? FMath::Max(V, E.Value) : V + E.Value; }
		Log.Append(O->Log); Log.StableSort([](const FBSLog& A, const FBSLog& B) { return A.When > B.When; });
		Runs.Append(O->Runs); Runs.StableSort([](const FBSRun& A, const FBSRun& B) { return A.Wave != B.Wave ? A.Wave > B.Wave : A.Kills > B.Kills; });
		Receipts.Append(O->Receipts);
		return true;
	}
	auto Num = [&J](const TCHAR* K, int32& V) { double D; if (J->TryGetNumberField(K, D)) { V = int32(D); } };
	Num(TEXT("coins"), Coins);
	Num(TEXT("mmr"), Mmr);
	Num(TEXT("peak"), Peak);
	Num(TEXT("played"), Played);
	Num(TEXT("wins"), Wins);
	Num(TEXT("last"), LastChange);
	Num(TEXT("kills"), Kills);
	Num(TEXT("deaths"), Deaths);
	Num(TEXT("total"), Total);
	Num(TEXT("totalwins"), TotalWins);
	J->TryGetStringField(TEXT("name"), Name);
	J->TryGetStringField(TEXT("pid"), Pid);
	J->TryGetStringField(TEXT("pic"), Pic);
	TArray<FString> Got;
	J->TryGetStringArrayField(TEXT("receipts"), Got);
	Receipts.Append(Got);
	const TArray<TSharedPtr<FJsonValue>>* A;
	if (J->TryGetArrayField(TEXT("items"), A))
	{
		for (const TSharedPtr<FJsonValue>& V : *A)
		{
			Items.Add({ V->AsObject()->GetStringField(TEXT("u")), V->AsObject()->GetStringField(TEXT("s")) });
		}
	}
	auto Whole = [](const TSharedPtr<FJsonObject>& Q, const TCHAR* K) { double D = 0.0; Q->TryGetNumberField(K, D); return D; };
	auto Words = [](const TSharedPtr<FJsonObject>& Q, const TCHAR* K) { FString S; Q->TryGetStringField(K, S); return S; };
	if (J->TryGetArrayField(TEXT("log"), A))
	{
		for (const TSharedPtr<FJsonValue>& V : *A)
		{
			const TSharedPtr<FJsonObject> Q = V->AsObject();
			Log.Add({ Words(Q, TEXT("g")), Words(Q, TEXT("m")), Words(Q, TEXT("r")), Words(Q, TEXT("s")), int32(Whole(Q, TEXT("k"))), int32(Whole(Q, TEXT("x"))), int32(Whole(Q, TEXT("d"))), int64(Whole(Q, TEXT("t"))), int32(Whole(Q, TEXT("n"))), int32(Whole(Q, TEXT("h"))), int32(Whole(Q, TEXT("e"))) });
		}
	}
	if (J->TryGetArrayField(TEXT("runs"), A))
	{
		for (const TSharedPtr<FJsonValue>& V : *A)
		{
			const TSharedPtr<FJsonObject> Q = V->AsObject();
			Runs.Add({ int32(Whole(Q, TEXT("w"))), int32(Whole(Q, TEXT("k"))), Words(Q, TEXT("m")), int64(Whole(Q, TEXT("t"))) });
		}
	}
	const TSharedPtr<FJsonObject>* O;
	if (J->TryGetObjectField(TEXT("equip"), O))
	{
		for (const auto& P : (*O)->Values)
		{
			Equipped.Add(FString(P.Key), P.Value->AsString());
		}
	}
	if (J->TryGetObjectField(TEXT("stuck"), O)) { for (const auto& P : (*O)->Values) { Stuck.Add(FString(P.Key), P.Value->AsString()); } }
	if (J->TryGetObjectField(TEXT("counts"), O))
	{
		for (const auto& P : (*O)->Values)
		{
			Counts.Add(FString(P.Key), int32(P.Value->AsNumber()));
		}
	}
	return true;
}

FString UBSProfile::Text() const
{
	TSharedRef<FJsonObject> J = MakeShared<FJsonObject>();
	J->SetNumberField(TEXT("coins"), Coins);
	J->SetNumberField(TEXT("mmr"), Mmr);
	J->SetNumberField(TEXT("peak"), Peak);
	J->SetNumberField(TEXT("played"), Played);
	J->SetNumberField(TEXT("wins"), Wins);
	J->SetNumberField(TEXT("last"), LastChange);
	J->SetNumberField(TEXT("kills"), Kills);
	J->SetNumberField(TEXT("deaths"), Deaths);
	J->SetNumberField(TEXT("total"), Total);
	J->SetNumberField(TEXT("totalwins"), TotalWins);
	J->SetStringField(TEXT("name"), Name);
	J->SetStringField(TEXT("pid"), Pid);
	J->SetStringField(TEXT("pic"), Pic);
	TArray<TSharedPtr<FJsonValue>> Rc;
	for (const FString& R : Receipts)
	{
		Rc.Add(MakeShared<FJsonValueString>(R));
	}
	J->SetArrayField(TEXT("receipts"), Rc);
	TArray<TSharedPtr<FJsonValue>> A;
	for (const FBSOwned& I : Items)
	{
		TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
		O->SetStringField(TEXT("u"), I.Uid);
		O->SetStringField(TEXT("s"), I.Skin);
		A.Add(MakeShared<FJsonValueObject>(O));
	}
	J->SetArrayField(TEXT("items"), A);
	TArray<TSharedPtr<FJsonValue>> Lg, Rn;
	for (const FBSLog& I : Log)
	{
		TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
		O->SetStringField(TEXT("g"), I.Mode);
		O->SetStringField(TEXT("m"), I.Map);
		O->SetStringField(TEXT("r"), I.Result);
		O->SetStringField(TEXT("s"), I.Score);
		O->SetNumberField(TEXT("k"), I.Kills);
		O->SetNumberField(TEXT("x"), I.Deaths);
		O->SetNumberField(TEXT("d"), I.Change);
		O->SetNumberField(TEXT("t"), double(I.When));
		O->SetNumberField(TEXT("n"), I.Shots);
		O->SetNumberField(TEXT("h"), I.Hits);
		O->SetNumberField(TEXT("e"), I.Heads);
		Lg.Add(MakeShared<FJsonValueObject>(O));
	}
	for (const FBSRun& I : Runs)
	{
		TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
		O->SetNumberField(TEXT("w"), I.Wave);
		O->SetNumberField(TEXT("k"), I.Kills);
		O->SetStringField(TEXT("m"), I.With);
		O->SetNumberField(TEXT("t"), double(I.When));
		Rn.Add(MakeShared<FJsonValueObject>(O));
	}
	J->SetArrayField(TEXT("log"), Lg);
	J->SetArrayField(TEXT("runs"), Rn);
	TSharedRef<FJsonObject> E = MakeShared<FJsonObject>(), C = MakeShared<FJsonObject>();
	for (const auto& P : Equipped)
	{
		E->SetStringField(P.Key, P.Value);
	}
	for (const auto& P : Counts)
	{
		C->SetNumberField(P.Key, P.Value);
	}
	const TSharedRef<FJsonObject> Sk = MakeShared<FJsonObject>();
	for (const auto& P : Stuck) { Sk->SetStringField(P.Key, P.Value); }
	J->SetObjectField(TEXT("stuck"), Sk);
	J->SetObjectField(TEXT("equip"), E);
	J->SetObjectField(TEXT("counts"), C);
	FString Out;
	FJsonSerializer::Serialize(J, TJsonWriterFactory<>::Create(&Out));
	return Out;
}

/** Applied once, however often the host sends it. */
bool UBSProfile::TakeReceipt(const FString& Host, int32 N, int32 Paid, const FString& Skin)
{
	const FString Key = FString::Printf(TEXT("%s:%d"), *Host, N);
	if (Receipts.Contains(Key))
	{
		return false;
	}
	Receipts.Add(Key);
	Coins = FMath::Max(0, Coins + Paid);
	const FBSSkin* S = Skin.IsEmpty() ? nullptr : Find(Skin);
	if (S)
	{
		Items.Add({ FGuid::NewGuid().ToString().Left(12), Skin });
		Notes.Add({ S->Name, 5.f });
	}
	else if (Paid > 0)
	{
		Notes.Add({ FString::Printf(TEXT("+%d  Sold on the market"), Paid), 5.f });
	}
	Save();
	return true;
}

void UBSProfile::AddCoins(int32 N, const FString& Why)
{
	Coins += N;
	Notes.Add({ FString::Printf(TEXT("+%d  %s"), N, *Why), 2.5f });
	Save();
}

int32 UBSProfile::CountOf(const FString& Skin) const
{
	int32 N = 0;
	for (const FBSOwned& I : Items)
	{
		N += I.Skin == Skin || I.Skin.StartsWith(Skin + TEXT("#")) ? 1 : 0;
	}
	return N;
}

FString UBSProfile::Open(const FString& Case)
{
	const int32 Cost = Price(Case);
	if (Coins < Cost)
	{
		return FString();
	}
	float X = FMath::FRand() * 100.f;
	int32 R = 0;
	for (int32 I = 4; I >= 0; --I)
	{
		X -= RarOdds[I];
		if (X < 0.f)
		{
			R = I;
			break;
		}
	}
	TArray<FString> L;
	for (int32 T = R; T >= 0 && !L.Num(); --T)
	{
		for (const FString& Id : Order())
		{
			const FBSSkin& S = Skins()[Id];
			if (S.Case == Case && RarityRank(S.Rarity) == T)
			{
				L.Add(Id);
			}
		}
	}
	if (!L.Num())
	{
		return FString();
	}
	FString Won = L[FMath::RandHelper(L.Num())];
	if (Skins()[Won].bGen)
	{
		Won += FString::Printf(TEXT("#%d"), FMath::RandRange(1, 999));
	}
	Coins -= Cost;
	Items.Add({ FGuid::NewGuid().ToString().Left(12), Won });
	Save();
	return Won;
}

bool UBSProfile::Rare(const FString& Skin)
{
	FString Base, Number;
	if (!Skin.Split(TEXT("#"), &Base, &Number)) { return false; }
	const int32 N = FCString::Atoi(*Number);
	return N <= 10 || N % 111 == 0 || LookOf(Skin).bRare; // the first ten, and 111, 222 and so on; and what its number makes of it
}

FString UBSProfile::Kin(const FString& Skin)
{
	FString Base, Number;
	return Rare(Skin) || !Skin.Split(TEXT("#"), &Base, &Number) ? Skin : Base;
}

TArray<FString> UBSProfile::Spares(const FString& Weapon) const
{
	TMap<FString, int32> Left; // how many of each have to stay
	for (const FBSOwned& O : Items)
	{
		const FBSSkin* S = Find(O.Skin);
		if (!S) { continue; }
		int32& N = Left.FindOrAdd(Kin(O.Skin));
		N = FMath::Max(1, S->Weapon == TEXT("sticker") ? CountOf(O.Skin) - Loose(O.Skin) : 1);
	}
	TArray<FString> L;
	for (int32 Turn = 0; Turn < 2; ++Turn)
	{
		// first the ones that are worn take their places, then the rest
		for (const FBSOwned& O : Items)
		{
			const FBSSkin* S = Find(O.Skin);
			if (!S || Rare(O.Skin) || SellPrice(O.Skin) <= 0) { continue; }
			const bool bWorn = Worn(S->Weapon) == O.Skin;
			if (bWorn != (Turn == 0)) { continue; }
			int32& N = Left[Kin(O.Skin)];
			if (N > 0) { --N; continue; }
			if (Weapon.IsEmpty() || S->Weapon == Weapon) { L.Add(O.Uid); }
		}
	}
	return L;
}

int32 UBSProfile::SellAll(const TArray<FString>& Uids, bool bReally)
{
	const TSet<FString> Set(Uids);
	int32 Sum = 0;
	for (const FBSOwned& O : Items) { Sum += Set.Contains(O.Uid) ? SellPrice(O.Skin) : 0; }
	if (bReally && Sum > 0)
	{
		Items.RemoveAll([&Set](const FBSOwned& O) { return Set.Contains(O.Uid); });
		Coins += Sum;
		Save();
	}
	return Sum;
}

int32 UBSProfile::Sell(const FString& Uid)
{
	const int32 I = Items.IndexOfByPredicate([&Uid](const FBSOwned& O) { return O.Uid == Uid; });
	const int32 Price = I == INDEX_NONE ? 0 : SellPrice(Items[I].Skin);
	if (Price <= 0)
	{
		return 0;
	}
	const FString Skin = Items[I].Skin;
	Items.RemoveAt(I);
	const FBSSkin* S = Find(Skin);
	if (S && Worn(S->Weapon) == Skin && !Items.ContainsByPredicate([&Skin](const FBSOwned& O) { return O.Skin == Skin; }))
	{
		Equipped.Remove(S->Weapon);
	}
	Coins += Price;
	Save();
	return Price;
}

void UBSProfile::Equip(const FString& Skin)
{
	if (const FBSSkin* S = Find(Skin); S && S->Weapon != TEXT("sticker"))
	{
		Equipped.Add(S->Weapon, Skin);
		Save();
	}
}

void UBSProfile::Unequip(const FString& Weapon)
{
	Equipped.Remove(Weapon);
	Save();
}

int32 UBSProfile::Done(const FBSChallenge& C) const
{
	if (C.Key == TEXT("all"))
	{
		int32 N = 0;
		for (const FBSChallenge& Q : Challenges())
		{
			N += Q.Key != TEXT("all") && Done(Q) >= Q.Goal ? 1 : 0;
		}
		return N;
	}
	const int32* V = Counts.Find(C.Key);
	return V ? *V : 0;
}

void UBSProfile::Count(const FString& Key, int32 N)
{
	Counts.FindOrAdd(Key) += N;
	for (const FBSChallenge& C : Challenges())
	{
		const FString Uid = TEXT("ch_") + C.Key;
		if (Done(C) >= C.Goal && !Items.ContainsByPredicate([&Uid](const FBSOwned& O) { return O.Uid == Uid; }))
		{
			Items.Add({ Uid, C.Skin });
			const FBSSkin* S = Find(C.Skin);
			Notes.Add({ TEXT("Challenge complete  ") + (S ? S->Name : C.Name), 6.f });
		}
	}
	Save();
}

/** Elo on the averages, as in the browser game: placement matches move twice as far, a clear score a little more. */
void UBSProfile::Note(const FBSLog& L)
{
	if (L.Kills == 0 && L.Deaths == 0 && L.Change == 0) { return; } // looked in and left
	Log.Insert(L, 0);
	++Total;
	TotalWins += L.Result == TEXT("W") ? 1 : 0;
	Log.SetNum(FMath::Min(Log.Num(), 40));
	Save();
}

void UBSProfile::Run(const FBSRun& R)
{
	Runs.Add(R);
	Runs.StableSort([](const FBSRun& A, const FBSRun& B) { return A.Wave != B.Wave ? A.Wave > B.Wave : A.Kills > B.Kills; });
	Runs.SetNum(FMath::Min(Runs.Num(), 10));
	Save();
}

void UBSProfile::EndMatch(bool bWon, int32 Theirs, float Margin, bool bRanked)
{
	if (!bRanked)
	{
		AddCoins(bWon ? 40 : 10, bWon ? TEXT("Match won") : TEXT("Match played"));
		return;
	}
	const float Ex = 1.f / (1.f + FMath::Pow(10.f, (Theirs - Mmr) / 400.f));
	int32 D = FMath::RoundToInt32((Placed() ? 32.f : 64.f) * (1.f + Margin / 16.f) * ((bWon ? 1.f : 0.f) - Ex));
	D = bWon ? FMath::Max(D, 3) : FMath::Min(D, -2);
	Mmr = FMath::Clamp(Mmr + D, 0, 5000);
	Peak = FMath::Max(Peak, Mmr);
	LastChange = D;
	++Played;
	if (Played == 5) { Peak = Mmr; } // the highest counts from the end of placement on
	Wins += bWon ? 1 : 0;
	Notes.Add({ FString::Printf(TEXT("%s%d MMR"), D > 0 ? TEXT("+") : TEXT(""), D), 8.f });
	if (bWon)
	{
		Count(TEXT("rw"));
	}
	Reward();
	AddCoins(bWon ? 40 : 10, bWon ? TEXT("Match won") : TEXT("Match played"));
}
