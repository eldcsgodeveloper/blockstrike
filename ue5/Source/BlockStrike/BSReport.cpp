#include "BSReport.h"
#include "BSFace.h"
#include "BSGuns.h"
#include "BSProfile.h"
#include "BSWorld.h"
#include "Dom/JsonObject.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/App.h"
#include "Misc/Compression.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDeviceError.h"
#include "Misc/Paths.h"
#include "RHI.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	FString GameVersion() { FString V; GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), V, GGameIni); return V; }
	TSharedPtr<FJsonValue> Num(double V, int32 Places = 0) { const double K = FMath::Pow(10.0, double(Places)); return MakeShared<FJsonValueNumber>(FMath::RoundToDouble(V * K) / K); }
	TSharedPtr<FJsonValue> Str(const FString& S) { return MakeShared<FJsonValueString>(S); }
	typedef TArray<TSharedPtr<FJsonValue>> FList;
	/** Reads a list that somebody else may have written: whatever is missing is nothing. */
	struct FTake
	{
		const FList& L;
		int32 I = 0;
		double Num() { double V = 0.0; if (L.IsValidIndex(I) && L[I].IsValid()) { L[I]->TryGetNumber(V); } ++I; return FMath::IsFinite(V) ? FMath::Clamp(V, -1.0e7, 1.0e7) : 0.0; }
		FString Str(int32 Most) { FString S; if (L.IsValidIndex(I) && L[I].IsValid()) { L[I]->TryGetString(S); } ++I; return S.Left(Most); }
	};
	FString Clock(float S) { return FString::Printf(TEXT("%d:%02d"), int32(S) / 60, int32(S) % 60); }
}

FBSReport::FMan& FBSReport::Man(const FString& Key)
{
	for (FMan& M : Men) { if (M.Key == Key) { return M; } }
	FMan& M = Men.AddDefaulted_GetRef();
	M.Key = Key;
	return M;
}

FString FBSReport::Json() const
{
	const TSharedRef<FJsonObject> J = MakeShared<FJsonObject>();
	J->SetStringField(TEXT("map"), Map); J->SetStringField(TEXT("kind"), Kind); J->SetStringField(TEXT("version"), Version);
	J->SetNumberField(TEXT("at"), double(At)); J->SetNumberField(TEXT("secs"), FMath::RoundToInt32(Secs)); J->SetNumberField(TEXT("t"), T); J->SetNumberField(TEXT("ct"), CT); J->SetBoolField(TEXT("whole"), bWhole);
	FList A, B, C;
	for (const FRound& R : Rounds) { A.Add(MakeShared<FJsonValueArray>(FList{ Num(R.Won), Str(R.Why), Num(R.Secs), Num(R.Site), Num(R.Planted) })); }
	for (const FDeath& D : Deaths) { B.Add(MakeShared<FJsonValueArray>(FList{ Num(D.X / 10.f), Num(D.Y / 10.f), Num(D.Kx / 10.f), Num(D.Ky / 10.f), Num(D.Team), Num(D.Gun), Num(D.Bits), Num(D.Round), Num(D.T) })); }
	for (const FMan& M : Men) { C.Add(MakeShared<FJsonValueArray>(FList{ Str(M.Name), Str(M.Pc), Num(M.Team), Num(M.bBot ? 1 : 0), Num(M.Kills), Num(M.Deaths), Num(M.Ping), Num(M.PingMax), Num(M.Fps), Num(M.Low), Num(M.Worst), Num(M.Hitches), Num(M.Stalls), Num(M.Drops), Num(M.Crashes) })); }
	J->SetArrayField(TEXT("rounds"), A); J->SetArrayField(TEXT("deaths"), B); J->SetArrayField(TEXT("men"), C);
	FList Nt;
	for (const FNote& N : Notes) { Nt.Add(MakeShared<FJsonValueArray>(FList{ Str(N.Name), Num(N.Stars), Str(N.Text) })); }
	J->SetArrayField(TEXT("notes"), Nt);
	FString Out;
	const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> W = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Out);
	FJsonSerializer::Serialize(J, W);
	return Out;
}

bool FBSReport::Read(const FString& Text)
{
	TSharedPtr<FJsonObject> J;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid()) { return false; }
	*this = FBSReport();
	double V = 0.0;
	J->TryGetStringField(TEXT("map"), Map); J->TryGetStringField(TEXT("kind"), Kind); J->TryGetStringField(TEXT("version"), Version);
	Map = Map.Left(40); Kind = Kind.Left(20); Version = Version.Left(20);
	if (J->TryGetNumberField(TEXT("at"), V)) { At = int64(V); }
	if (J->TryGetNumberField(TEXT("secs"), V)) { Secs = float(FMath::Clamp(V, 0.0, 1.0e6)); }
	if (J->TryGetNumberField(TEXT("t"), V)) { T = FMath::Clamp(int32(V), 0, 99); }
	if (J->TryGetNumberField(TEXT("ct"), V)) { CT = FMath::Clamp(int32(V), 0, 99); }
	J->TryGetBoolField(TEXT("whole"), bWhole);
	const FList* L = nullptr;
	const FList* Q = nullptr;
	if (J->TryGetArrayField(TEXT("rounds"), L)) { for (const auto& E : *L) { if (Rounds.Num() < 60 && E.IsValid() && E->TryGetArray(Q)) { FTake K{ *Q }; FRound& R = Rounds.AddDefaulted_GetRef(); R.Won = uint8(int32(K.Num()) & 1); R.Why = K.Str(40); R.Secs = float(K.Num()); R.Site = int32(K.Num()); R.Planted = float(K.Num()); } } }
	if (J->TryGetArrayField(TEXT("deaths"), L)) { for (const auto& E : *L) { if (Deaths.Num() < 600 && E.IsValid() && E->TryGetArray(Q)) { FTake K{ *Q }; FDeath& D = Deaths.AddDefaulted_GetRef(); D.X = float(K.Num()) * 10.f; D.Y = float(K.Num()) * 10.f; D.Kx = float(K.Num()) * 10.f; D.Ky = float(K.Num()) * 10.f; D.Team = uint8(int32(K.Num()) & 1); D.Gun = uint8(FMath::Clamp(int32(K.Num()), 0, 255)); D.Bits = uint8(int32(K.Num()) & 7); D.Round = uint8(FMath::Clamp(int32(K.Num()), 0, 255)); D.T = float(K.Num()); } } }
	if (J->TryGetArrayField(TEXT("men"), L)) { for (const auto& E : *L) { if (Men.Num() < 24 && E.IsValid() && E->TryGetArray(Q)) { FTake K{ *Q }; FMan& M = Men.AddDefaulted_GetRef(); M.Name = K.Str(24); M.Pc = K.Str(80); M.Team = uint8(int32(K.Num()) & 1); M.bBot = K.Num() > 0.5; M.Kills = int32(K.Num()); M.Deaths = int32(K.Num()); M.Ping = float(K.Num()); M.PingMax = float(K.Num()); M.Fps = float(K.Num()); M.Low = float(K.Num()); M.Worst = float(K.Num()); M.Hitches = int32(K.Num()); M.Stalls = int32(K.Num()); M.Drops = int32(K.Num()); M.Crashes = int32(K.Num()); M.Key = M.Name; } } }
	if (J->TryGetArrayField(TEXT("notes"), L)) { for (const auto& E : *L) { if (Notes.Num() < 24 && E.IsValid() && E->TryGetArray(Q)) { FTake K{ *Q }; FNote& N = Notes.AddDefaulted_GetRef(); N.Name = K.Str(24); N.Stars = FMath::Clamp(int32(K.Num()), 0, 5); N.Text = K.Str(1200); } } }
	return !Map.IsEmpty();
}

FString FBSReport::Words() const
{
	const FBSMap::FEntry* E = FBSMap::Find(Map);
	FString S = FString::Printf(TEXT("Scarline %s, %s, %s, %s\n%s, T %d - %d CT%s\n"), *Version, E ? E->Name : *Map, *Kind, *FDateTime::FromUnixTimestamp(At).ToString(TEXT("%Y-%m-%d %H:%M")), *Clock(Secs), T, CT, bWhole ? TEXT("") : TEXT(", not finished"));
	if (Rounds.Num())
	{
		int32 W[2] = { 0, 0 };
		float Sum = 0.f;
		for (const FRound& R : Rounds) { ++W[R.Won & 1]; Sum += R.Secs; }
		S += FString::Printf(TEXT("Rounds won attacking %d, defending %d, %.0f s each\n"), W[0], W[1], Sum / Rounds.Num());
		for (int32 I = 0; I < Rounds.Num(); ++I) { const FRound& R = Rounds[I]; S += FString::Printf(TEXT("  %d %s, %s, %.0f s%s\n"), I + 1, R.Won ? TEXT("CT") : TEXT("T"), *R.Why, R.Secs, R.Planted > 0.f ? *FString::Printf(TEXT(", planted %s at %.0f s"), R.Site == 1 ? TEXT("B") : TEXT("A"), R.Planted) : TEXT("")); }
	}
	for (const FMan& M : Men)
	{
		S += FString::Printf(TEXT("%s%s: %d kills, %d deaths"), *M.Name, M.bBot ? TEXT(" (bot)") : TEXT(""), M.Kills, M.Deaths);
		if (!M.bBot) { S += FString::Printf(TEXT(", ping %.0f (most %.0f), %.0f fps (slowest 1%% %.0f, worst frame %.0f ms, %d hitches), %d stalls, %d drops, %d crashes, %s"), M.Ping, M.PingMax, M.Fps, M.Low, M.Worst, M.Hitches, M.Stalls, M.Drops, M.Crashes, *M.Pc); }
		S += TEXT("\n");
	}
	for (const FNote& N : Notes) { S += FString::Printf(TEXT("Feedback from %s: %d of 5. %s\n"), *N.Name, N.Stars, *N.Text); }
	S += TEXT("Deaths (metres x,y < from x,y, side, gun, round, seconds):\n");
	for (const FDeath& D : Deaths) { S += FString::Printf(TEXT("%.0f,%.0f<%.0f,%.0f %s %s%s r%d %.0f\n"), D.X / 100.f, D.Y / 100.f, D.Kx / 100.f, D.Ky / 100.f, D.Team ? TEXT("CT") : TEXT("T"), D.Gun < BSGuns::Num ? BSGuns::List[D.Gun].Key : TEXT("bomb"), D.Bits & 1 ? TEXT("*") : TEXT(""), D.Round, D.T); }
	return S;
}

TArray<uint32> FBSReport::Pack() const
{
	FBSReport R = *this;
	for (;;)
	{
		const FTCHARToUTF8 U(*R.Json());
		const int32 Raw = U.Length();
		int64 Sz = 0;
		if (!FCompression::CompressMemoryBound(NAME_Zlib, Sz, Raw)) { return {}; }
		TArray<uint8> B;
		B.SetNumUninitialized(Sz + 4);
		if (!FCompression::CompressMemory(NAME_Zlib, B.GetData() + 4, Sz, U.Get(), Raw)) { return {}; }
		FMemory::Memcpy(B.GetData(), &Raw, 4);
		B.SetNum(Sz + 4);
		if (B.Num() <= BSFace::Most) { return BSFace::Pack(B); }
		if (R.Deaths.Num() < 20) { return {}; }
		R.Deaths.RemoveAt(0, R.Deaths.Num() / 4); // too much to send: the first deaths go
	}
}

bool FBSReport::Unpack(const TArray<uint32>& P)
{
	const TArray<uint8> B = BSFace::Unpack(P);
	int32 Raw = 0;
	if (B.Num() < 8) { return false; }
	FMemory::Memcpy(&Raw, B.GetData(), 4);
	if (Raw < 2 || Raw > 200000) { return false; }
	TArray<uint8> Out;
	Out.SetNumZeroed(Raw + 1);
	if (!FCompression::UncompressMemory(NAME_Zlib, Out.GetData(), Raw, B.GetData() + 4, B.Num() - 4)) { return false; }
	return Read(FString(FUTF8ToTCHAR(reinterpret_cast<const ANSICHAR*>(Out.GetData()), Raw).Get()).Left(Raw));
}

// ---------------------------------------------------------------- kept on this PC

UBSReports* UBSReports::Get(const UObject* Context)
{
	const UWorld* W = Context && GEngine ? GEngine->GetWorldFromContextObject(Context, EGetWorldErrorMode::ReturnNull) : nullptr;
	return W && W->GetGameInstance() ? W->GetGameInstance()->GetSubsystem<UBSReports>() : nullptr;
}

FString UBSReports::Dir() { return (BSSave::IsTest() ? FPaths::ProjectSavedDir() : BSSave::Folder()) / TEXT("Reports"); }
FString UBSReports::Flag() { return Dir() / FString::Printf(TEXT("Open_%u.txt"), FPlatformProcess::GetCurrentProcessId()); }

void UBSReports::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	IFileManager& Fm = IFileManager::Get();
	TArray<FString> L;
	Fm.FindFiles(L, *(Dir() / TEXT("*.json")), true, false);
	L.Sort();
	while (L.Num() > 60) { Fm.Delete(*(Dir() / L[0])); L.RemoveAt(0); }
	for (const FString& F : L)
	{
		FString S;
		FBSReport R;
		if (FFileHelper::LoadFileToString(S, *(Dir() / F)) && R.Read(S)) { All.Add(MoveTemp(R)); }
	}
	{
		TArray<FString> Ls;
		FFileHelper::LoadFileToStringArray(Ls, *(Dir() / TEXT("Feedback.txt")));
		for (const FString& S : Ls) { FBSNote Q; if (Q.Read(S)) { Said.Add(Q); } }
	}
	if (BSSave::IsTest() || GIsEditor) { return; }
	// a note from a copy that is no longer running: it didn't get as far as closing
	const FString List = Dir() / TEXT("Crashes.txt"), Mine = GameVersion();
	L.Reset();
	Fm.FindFiles(L, *(Dir() / TEXT("Open_*.txt")), true, false);
	for (const FString& F : L)
	{
		if (FPlatformProcess::IsApplicationRunning(uint32(FCString::Strtoui64(*F.Mid(5), nullptr, 10)))) { continue; }
		FString S;
		FFileHelper::LoadFileToString(S, *(Dir() / F));
		Fm.Delete(*(Dir() / F));
		FFileHelper::SaveStringToFile(S.Replace(TEXT("\r"), TEXT("")).Replace(TEXT("\n"), TEXT(" | ")).Left(1500) + TEXT("\n"), *List, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &Fm, FILEWRITE_Append);
	}
	TArray<FString> Lines;
	FFileHelper::LoadFileToStringArray(Lines, *List);
	for (const FString& S : Lines) { if (S.StartsWith(Mine + TEXT(" "))) { ++Crashes; Last = S; } }
	Doing(TEXT("menu"));
	Bad = FCoreDelegates::OnHandleSystemError.AddLambda([]()
	{
		FFileHelper::SaveStringToFile(FString(TEXT("\n")) + FString(GErrorHist).Left(1200), *Flag(), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
	});
}

void UBSReports::Deinitialize()
{
	if (Bad.IsValid()) { FCoreDelegates::OnHandleSystemError.Remove(Bad); IFileManager::Get().Delete(*Flag(), false, false, true); }
	Super::Deinitialize();
}

void UBSReports::Doing(const FString& What)
{
	if (BSSave::IsTest() || GIsEditor) { return; }
	FFileHelper::SaveStringToFile(GameVersion() + TEXT(" ") + FDateTime::UtcNow().ToString(TEXT("%Y-%m-%d %H:%M")) + TEXT(" ") + What, *Flag(), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

void UBSReports::Keep(const FBSReport& R)
{
	if (R.Map.IsEmpty()) { return; }
	All.Add(R);
	Write(R);
}

const TCHAR* UBSReports::Abouts[6] = { TEXT("Map"), TEXT("Bots"), TEXT("Guns"), TEXT("Sound"), TEXT("Lag"), TEXT("Other") };

FString FBSNote::Json() const
{
	const TSharedRef<FJsonObject> J = MakeShared<FJsonObject>();
	J->SetNumberField(TEXT("at"), double(At)); J->SetStringField(TEXT("who"), Who); J->SetStringField(TEXT("version"), Version); J->SetStringField(TEXT("map"), Map); J->SetStringField(TEXT("kind"), Kind);
	J->SetNumberField(TEXT("stars"), Stars); J->SetStringField(TEXT("about"), About); J->SetStringField(TEXT("text"), Text); J->SetBoolField(TEXT("given"), bGiven);
	FString Out;
	const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> W = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Out);
	FJsonSerializer::Serialize(J, W);
	return Out;
}

bool FBSNote::Read(const FString& Line)
{
	TSharedPtr<FJsonObject> J;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Line), J) || !J.IsValid()) { return false; }
	double V = 0.0;
	*this = FBSNote();
	if (J->TryGetNumberField(TEXT("at"), V)) { At = int64(FMath::Clamp(V, 0.0, 1.0e11)); }
	if (J->TryGetNumberField(TEXT("stars"), V)) { Stars = FMath::Clamp(int32(V), 0, 5); }
	J->TryGetStringField(TEXT("who"), Who); J->TryGetStringField(TEXT("version"), Version); J->TryGetStringField(TEXT("map"), Map); J->TryGetStringField(TEXT("kind"), Kind); J->TryGetStringField(TEXT("about"), About); J->TryGetStringField(TEXT("text"), Text);
	J->TryGetBoolField(TEXT("given"), bGiven);
	Who = Who.Left(24); Version = Version.Left(20); Map = Map.Left(40); Kind = Kind.Left(20); About = About.Left(60); Text = Text.Left(1600);
	return At > 0 && !Who.IsEmpty() && (Stars > 0 || !Text.IsEmpty());
}

bool UBSReports::IsHome()
{
	static const bool b = FPaths::FileExists(TEXT("D:/Games/BlockStrikeUE/BlockStrikeUE.uproject"));
	return b;
}

void UBSReports::SaveNotes() const
{
	FString S;
	for (const FBSNote& Q : Said) { S += Q.Json() + TEXT("\n"); }
	FFileHelper::SaveStringToFile(S, *(Dir() / TEXT("Feedback.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	if (IsHome() && !BSSave::IsTest()) { FFileHelper::SaveStringToFile(S, TEXT("D:/Games/BlockStrikeUE/Saved/Matches/Feedback.txt"), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM); }
}

/** The same man on the same map within ten minutes is the same note: two PCs have both written it down. */
void UBSReports::Put(const FBSNote& Nt)
{
	FBSNote* Old = Said.FindByPredicate([&Nt](const FBSNote& Q) { return Q.Who == Nt.Who && Q.Map == Nt.Map && Q.Kind == Nt.Kind && FMath::Abs(Q.At - Nt.At) < 600; });
	if (!Old) { Said.Add(Nt); if (Said.Num() > 2000) { Said.RemoveAt(0, Said.Num() - 2000); } return; }
	if (Nt.Stars > 0 && Nt.Stars != Old->Stars) { Old->Stars = Nt.Stars; Old->bGiven = false; }
	if (!Nt.About.IsEmpty() && !Old->About.Contains(Nt.About)) { Old->About = (Old->About.IsEmpty() ? Nt.About : Old->About + TEXT(", ") + Nt.About).Left(60); Old->bGiven = false; }
	if (!Nt.Text.IsEmpty() && !Old->Text.Contains(Nt.Text))
	{
		Old->Text = Old->Text.IsEmpty() || Nt.Text.Contains(Old->Text) ? Nt.Text : (Old->Text + TEXT(" / ") + Nt.Text).Left(1600);
		Old->bGiven = false;
	}
}

FString UBSReports::Unsent()
{
	FString S;
	for (int32 I = Said.Num() - 1; I >= 0; --I)
	{
		if (Said[I].bGiven) { continue; }
		const FString L = Said[I].Json();
		if (S.Len() + L.Len() > 7000) { break; }
		S += L + TEXT("\n");
		Said[I].bGiven = true;
	}
	if (!S.IsEmpty()) { SaveNotes(); }
	return S;
}

void UBSReports::TakeNotes(const FString& Lines)
{
	TArray<FString> L;
	Lines.Left(8000).ParseIntoArrayLines(L);
	int32 Had = 0;
	for (const FString& S : L)
	{
		FBSNote Q;
		if (++Had > 80 || !Q.Read(S)) { continue; }
		Q.bGiven = true;
		Put(Q);
	}
	if (L.Num()) { UE_LOG(LogTemp, Display, TEXT("Scarline: %d notes came, %d kept here"), L.Num(), Said.Num()); SaveNotes(); }
}

void UBSReports::RateOld(const FString& Name, const FBSReport& R, const FString& Text)
{
	FBSNote Q;
	Q.At = R.At; Q.Who = Name.Left(24); Q.Version = R.Version; Q.Map = R.Map; Q.Kind = R.Kind; Q.Text = Text.Left(500);
	Put(Q);
	SaveNotes();
}

void UBSReports::Rate(const FString& Name, int32 Stars, const FString& About, const FString& Text, const FString& Map, const FString& Kind)
{
	{
		FBSNote Q;
		Q.At = FDateTime::UtcNow().ToUnixTimestamp(); Q.Who = Name.Left(24); Q.Version = GameVersion(); Q.Map = Map; Q.Kind = Kind; Q.Stars = FMath::Clamp(Stars, 0, 5); Q.About = About; Q.Text = Text;
		Put(Q);
		SaveNotes();
	}
	if (!All.Num() || FMath::Abs(All.Last().At - FDateTime::UtcNow().ToUnixTimestamp()) > 180) { return; }
	FBSReport& R = All.Last();
	FBSReport::FNote* Nt = R.Notes.FindByPredicate([&Name](const FBSReport::FNote& Q) { return Q.Name == Name; });
	if (!Nt) { Nt = &R.Notes.AddDefaulted_GetRef(); Nt->Name = Name; }
	if (Stars > 0) { Nt->Stars = FMath::Clamp(Stars, 1, 5); }
	if (!Text.IsEmpty()) { Nt->Text = (Nt->Text + (Nt->Text.IsEmpty() ? TEXT("") : TEXT(" / ")) + Text).Left(1200); }
	Write(R);
}

FString UBSReports::Lately() const
{
	FString S;
	for (const FBSReport& R : All) { if (FDateTime::UtcNow().ToUnixTimestamp() - R.At < 12 * 3600) { S += R.Words() + TEXT("\n"); } }
	return S;
}

void UBSReports::Write(const FBSReport& R)
{
	const FString Name = FDateTime::FromUnixTimestamp(R.At).ToString(TEXT("%Y%m%d_%H%M%S_")) + FPaths::MakeValidFileName(R.Map) + TEXT(".json");
	FFileHelper::SaveStringToFile(R.Json(), *(Dir() / Name), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	// on the PC the game is made on, a copy where it can be read and learned from
	static const FString Home = TEXT("D:/Games/BlockStrikeUE/");
	if (!BSSave::IsTest() && FPaths::FileExists(Home + TEXT("BlockStrikeUE.uproject"))) { FFileHelper::SaveStringToFile(R.Json(), *(Home + TEXT("Saved/Matches/") + Name), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM); }
}

const FBSReport* UBSReports::Find(const FString& Map, int64 When) const
{
	const FBSReport* Best = nullptr;
	for (const FBSReport& R : All)
	{
		const int64 D = FMath::Abs(R.At - When);
		if (R.Map == Map && D < 600 && (!Best || D < FMath::Abs(Best->At - When))) { Best = &R; }
	}
	return Best;
}

FIntPoint UBSReports::Sides(const FString& Map) const
{
	FIntPoint P(0, 0);
	for (const FBSReport& R : All) { if (R.Map == Map) { for (const FBSReport::FRound& Q : R.Rounds) { ++(Q.Won ? P.Y : P.X); } } }
	return P;
}

FString UBSReports::Pc()
{
	FVector2D V(0.f, 0.f);
	if (GEngine && GEngine->GameViewport) { GEngine->GameViewport->GetViewportSize(V); }
	const UGameUserSettings* S = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	return FString::Printf(TEXT("%s, %dx%d, light %d shadow %d effects %d, %.0f%%"), *GRHIAdapterName.Replace(TEXT("NVIDIA GeForce "), TEXT("")).Left(30), int32(V.X), int32(V.Y), S ? S->GetGlobalIlluminationQuality() : -1, S ? S->GetShadowQuality() : -1, S ? S->GetVisualEffectQuality() : -1, S ? S->GetResolutionScaleNormalized() * 100.f : 0.f);
}

void UBSReports::Fresh()
{
	FMemory::Memzero(Bins);
	N = 0; Sum = 0.0; Worst = 0.f; Hitches = 0; Stalls = 0;
}

void UBSReports::Frame(float Dt)
{
	const float Ms = Dt * 1000.f;
	++Bins[FMath::Clamp(int32(Ms * 4.f), 0, int32(UE_ARRAY_COUNT(Bins)) - 1)];
	++N;
	Sum += Dt;
	Worst = FMath::Max(Worst, Ms);
	Hitches += Ms > 50.f ? 1 : 0;
}

FBSHow UBSReports::How() const
{
	FBSHow H;
	H.Pc = Pc();
	H.Fps = Sum > 0.0 ? float(N / Sum) : 0.f;
	// the slowest frame in a hundred
	uint32 Left = FMath::Max(1u, N / 100);
	for (int32 I = UE_ARRAY_COUNT(Bins) - 1; N && I >= 0; --I) { if (Bins[I] >= Left) { H.Low = 1000.f / ((I + 0.5f) * 0.25f); break; } Left -= Bins[I]; }
	H.Worst = Worst;
	H.Hitches = uint16(FMath::Min(Hitches, 60000));
	H.Stalls = uint16(FMath::Min(Stalls, 60000));
	H.Crashes = uint16(FMath::Min(Crashes, 60000));
	return H;
}
