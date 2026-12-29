#include "BSRivals.h"
#include "BSGuns.h"
#include "BSProfile.h"
#include "BSWorld.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

const TCHAR* FBSRivals::Name(int32 I)
{
	static const TCHAR* N[] = { TEXT("Vex"), TEXT("Marrow"), TEXT("Tallow"), TEXT("Sable") };
	return N[FMath::Clamp(I, 0, Num - 1)];
}

TArray<FString> FBSRivals::Kit(int32 I)
{
	static const TArray<FString> K[] = {
		{ TEXT("ak=mw_ak_turned"), TEXT("m4=mw_m4_carbon"), TEXT("deagle=mw_dg_rose"), TEXT("karambit=mw_kar_damascus"), TEXT("glove=gl_hazard") },
		{ TEXT("awp=mw_awp_opal"), TEXT("deagle=mw_dg_titan"), TEXT("stiletto=mw_st_opal"), TEXT("glove=gl_web") },
		{ TEXT("ak=mw_ak_deep"), TEXT("m4=mw_m4_wave"), TEXT("m9=mw_m9_damascus"), TEXT("glove=gl_viper") },
		{ TEXT("ak=ak_synth"), TEXT("m4=m4_vapor"), TEXT("deagle=de_blaze"), TEXT("butterfly=bf_slaughter"), TEXT("glove=gl_kintsugi") } };
	return K[FMath::Clamp(I, 0, Num - 1)];
}

int32 FBSRivals::Gun(int32 I, uint8 Team)
{
	return I == Marrow ? int32(BSGuns::AWP) : Team == 0 ? int32(BSGuns::AK) : int32(BSGuns::M4);
}

int32 FBSRivals::Knife(int32 I)
{
	return I == Vex ? int32(BSGuns::Karambit) : I == Marrow ? int32(BSGuns::Stiletto) : I == Sable ? int32(BSGuns::Butterfly) : int32(BSGuns::M9);
}

FString FBSRivals::Key(const FBSMap& M)
{
	FString Id = M.Id;
	Id.RemoveFromEnd(TEXT("_scars"));
	return Id;
}


using FTable = TPair<const TCHAR*, TMap<int32, float>*>;
template <class T> static TArray<FTable> Tables(T& M)
{
	return { { TEXT("t"), &M.Spots[0] }, { TEXT("ct"), &M.Spots[1] }, { TEXT("fell_t"), &M.Fell[0] }, { TEXT("fell_ct"), &M.Fell[1] }, { TEXT("did_t"), &M.Did[0] }, { TEXT("did_ct"), &M.Did[1] }, { TEXT("he"), &M.Util[0] }, { TEXT("flash"), &M.Util[1] }, { TEXT("smoke"), &M.Util[2] } };
}

void FBSRivals::Load()
{
	FString Text;
	TSharedPtr<FJsonObject> J;
	if (!FFileHelper::LoadFileToString(Text, *(BSSave::Folder() / File)) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid())
	{
		return;
	}
	J->TryGetNumberField(TEXT("won"), Won);
	J->TryGetNumberField(TEXT("lost"), Lost);
	J->TryGetNumberField(TEXT("season"), Season); Season = FMath::Clamp(Season, 1, 999);
	J->TryGetNumberField(TEXT("swon"), SWon); SWon = FMath::Clamp(SWon, 0, ToWin - 1);
	J->TryGetNumberField(TEXT("slost"), SLost); SLost = FMath::Clamp(SLost, 0, ToWin - 1);
	for (int32 I = 0; I < Num; ++I)
	{
		const FString N = Name(I);
		J->TryGetNumberField(N + TEXT("_fell"), Fell_[I]);
		J->TryGetNumberField(N + TEXT("_got"), Got[I]);
		J->TryGetStringField(N + TEXT("_hates"), Hates[I]);
	}
	const TSharedPtr<FJsonObject>* All;
	if (!J->TryGetObjectField(TEXT("maps"), All))
	{
		return;
	}
	for (const auto& P : (*All)->Values)
	{
		const TSharedPtr<FJsonObject>* O;
		if (!P.Value->TryGetObject(O))
		{
			continue;
		}
		FMemory& Me = Maps.Add(FString(P.Key));
		auto Read = [&](const TCHAR* Field, float* To, int32 N)
		{
			const TArray<TSharedPtr<FJsonValue>>* A;
			if ((*O)->TryGetArrayField(Field, A)) { for (int32 I = 0; I < FMath::Min(N, A->Num()); ++I) { To[I] = FMath::Clamp(float((*A)[I]->AsNumber()), 0.f, 200.f); } }
		};
		Read(TEXT("hold"), Me.Hold, 3);
		Read(TEXT("hit"), Me.Hit, 2);
		Read(TEXT("hold2"), Me.Hold2, 3);
		Read(TEXT("hit2"), Me.Hit2, 2);
		Read(TEXT("when"), Me.When, 2);
		Read(TEXT("plan"), Me.Plan, 48);
		for (const FTable& T : Tables(Me))
		{
			const TArray<TSharedPtr<FJsonValue>>* A;
			if ((*O)->TryGetArrayField(T.Key, A)) { for (int32 I = 0; I + 1 < A->Num(); I += 2) { T.Value->Add(int32((*A)[I]->AsNumber()), FMath::Clamp(float((*A)[I + 1]->AsNumber()), 0.f, 200.f)); } }
		}
	}
}

void FBSRivals::Save() const
{
	if (BSSave::IsTest())
	{
		return;
	}
	const TSharedRef<FJsonObject> J = MakeShared<FJsonObject>(), All = MakeShared<FJsonObject>();
	J->SetNumberField(TEXT("won"), Won);
	J->SetNumberField(TEXT("lost"), Lost);
	J->SetNumberField(TEXT("season"), Season);
	J->SetNumberField(TEXT("swon"), SWon);
	J->SetNumberField(TEXT("slost"), SLost);
	for (int32 I = 0; I < FBSRivals::Num; ++I)
	{
		const FString N = Name(I);
		J->SetNumberField(N + TEXT("_fell"), Fell_[I]);
		J->SetNumberField(N + TEXT("_got"), Got[I]);
		J->SetStringField(N + TEXT("_hates"), Hates[I]);
	}
	auto Num = [](double V) { return MakeShared<FJsonValueNumber>(FMath::RoundToDouble(V * 100.0) / 100.0); };
	for (const auto& P : Maps)
	{
		const TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
		auto Put = [&](const TCHAR* Field, const float* V, int32 N) { TArray<TSharedPtr<FJsonValue>> L; for (int32 I = 0; I < N; ++I) { L.Add(Num(V[I])); } O->SetArrayField(Field, L); };
		Put(TEXT("hold"), P.Value.Hold, 3);
		Put(TEXT("hit"), P.Value.Hit, 2);
		Put(TEXT("hold2"), P.Value.Hold2, 3);
		Put(TEXT("hit2"), P.Value.Hit2, 2);
		Put(TEXT("when"), P.Value.When, 2);
		Put(TEXT("plan"), P.Value.Plan, 48);
		for (const FTable& T : Tables(const_cast<FMemory&>(P.Value)))
		{
			TArray<TSharedPtr<FJsonValue>> S;
			for (const auto& Q : *T.Value) { S.Add(Num(Q.Key)); S.Add(Num(Q.Value)); }
			O->SetArrayField(T.Key, S);
		}
		All->SetObjectField(P.Key, O);
	}
	J->SetObjectField(TEXT("maps"), All);
	FString Text;
	FJsonSerializer::Serialize(J, TJsonWriterFactory<>::Create(&Text));
	// beside it first, so a power cut never leaves half a file
	if (BSSave::IsTest()) { return; }
	const FString F = BSSave::Folder() / File, New = F + TEXT(".new");
	if (FFileHelper::SaveStringToFile(Text, *New)) { IFileManager::Get().Move(*F, *New, true, true); }
}

void FBSRivals::SawDuel(int32 Who, const FString& Person, bool bHeDied)
{
	if (Who < 0 || Who >= Num) { return; }
	++(bHeDied ? Fell_ : Got)[Who];
	if (bHeDied) { ++Beat[Who].FindOrAdd(Person); }
}

int32 FBSRivals::EndMatch(bool bPeople)
{
	++(bPeople ? Won : Lost);
	++(bPeople ? SWon : SLost);
	for (int32 I = 0; I < Num; ++I)
	{
		// four times by the same man is something one doesn't forget; an old score is settled by a match without
		int32 Most = 3;
		FString Who;
		for (const auto& P : Beat[I]) { if (P.Value > Most) { Most = P.Value; Who = P.Key; } }
		Hates[I] = Who;
		Beat[I].Reset();
	}
	if (SWon < ToWin && SLost < ToWin) { return 0; }
	const int32 R = SWon >= ToWin ? 1 : -1;
	++Season;
	SWon = SLost = 0;
	for (int32 I = 0; I < Num; ++I) { Fell_[I] = Got[I] = 0; }
	return R;
}

/** What one round is worth: twice what it was, so that a habit shows after two or three. */
static constexpr float Take = 2.f;
void FBSRivals::SawHold(const FBSMap& M, int32 Site) { if (Site >= 0 && Site < 3) { FMemory& Me = Maps.FindOrAdd(Key(M)); Me.Hold[Site] += Take; Me.Hold2[Site] += Take; } }
void FBSRivals::SawHit(const FBSMap& M, int32 Site) { if (Site >= 0 && Site < 2) { FMemory& Me = Maps.FindOrAdd(Key(M)); Me.Hit[Site] += Take; Me.Hit2[Site] += Take; } }
void FBSRivals::SawKill(const FBSMap& M, uint8 Team, const FVector& From) { Maps.FindOrAdd(Key(M)).Spots[Team & 1].FindOrAdd(M.Cell(From)) += Take; }
void FBSRivals::SawFell(const FBSMap& M, uint8 Team, const FVector& At) { Maps.FindOrAdd(Key(M)).Fell[Team & 1].FindOrAdd(M.Cell(At)) += Take; }
void FBSRivals::SawDid(const FBSMap& M, uint8 Team, const FVector& At) { Maps.FindOrAdd(Key(M)).Did[Team & 1].FindOrAdd(M.Cell(At)) += Take; }
void FBSRivals::SawNade(const FBSMap& M, int32 Kind, const FVector& At) { if (Kind >= 0 && Kind < 3) { Maps.FindOrAdd(Key(M)).Util[Kind].FindOrAdd(M.Cell(At)) += Take; } }
void FBSRivals::SawTime(const FBSMap& M, float Seconds)
{
	FMemory& Me = Maps.FindOrAdd(Key(M));
	Me.When[1] = FMath::Min(Me.When[1] + 1.f, 6.f);
	Me.When[0] += (FMath::Clamp(Seconds, 1.f, 115.f) - Me.When[0]) / Me.When[1];
}
void FBSRivals::SawPlan(const FBSMap& M, int32 Site, int32 Way, int32 Tactic, bool bWon) { Maps.FindOrAdd(Key(M)).Plan[((Site & 1) * 12 + (Way & 3) * 3 + FMath::Clamp(Tactic, 0, 2)) * 2 + (bWon ? 0 : 1)] += Take; }

void FBSRivals::Fade(const FBSMap& M)
{
	FMemory& Me = Maps.FindOrAdd(Key(M));
	for (float& V : Me.Hold) { V *= 0.94f; }
	for (float& V : Me.Hit) { V *= 0.94f; }
	for (float& V : Me.Hold2) { V *= 0.66f; }
	for (float& V : Me.Hit2) { V *= 0.66f; }
	for (float& V : Me.Plan) { V *= 0.975f; }
	for (const FTable& T : Tables(Me))
	{
		for (auto It = T.Value->CreateIterator(); It; ++It)
		{
			It.Value() *= 0.96f;
			if (It.Value() < 0.12f) { It.RemoveCurrent(); }
		}
	}
}

/** Long habits, and what they did in the last few rounds, which counts three times over. */
static float Lean(const float* Long, const float* Short, float& All)
{
	const float A = Long[0] + 2.f * Short[0], B = Long[1] + 2.f * Short[1];
	All = A + B;
	return (B - A) / (All + 3.f);
}

/** Attack where fewer people wait. Never quite certain, or they could be led by the nose. */
int32 FBSRivals::PickSite(const FBSMap& M, bool& bKnew) const
{
	const FMemory* Me = Of(M);
	float All = 0.f;
	const float ToA = FMath::Clamp(0.5f + 0.75f * (Me ? Lean(Me->Hold, Me->Hold2, All) : 0.f), 0.12f, 0.88f);
	bKnew = All > 2.5f && FMath::Abs(ToA - 0.5f) > 0.14f;
	return FMath::FRand() < ToA ? 0 : 1;
}

void FBSRivals::PickPlan(const FBSMap& M, int32& Site, int32& Way, int32& Tactic, bool& bKnew) const
{
	const FMemory* Me = Of(M);
	float All = 0.f, Top = -9.f;
	const float ToA = Me ? Lean(Me->Hold, Me->Hold2, All) : 0.f;
	for (int32 S = 0; S < 2; ++S)
	{
		const int32 N = FMath::Min(4, M.Routes[S].Num());
		for (int32 W = 0; W < N; ++W)
		{
			// a way past places they shoot from is worth less
			float Bad = 0.f;
			const TArray<FVector>& R = M.Routes[S][W];
			if (Me) { for (const auto& Q : Me->Spots[1]) { const FVector P = M.Mid(Q.Key); for (int32 I = 0; I + 1 < R.Num(); ++I) { if (FMath::PointDistToSegment(P, R[I], R[I + 1]) < 700.f) { Bad += Q.Value; break; } } } }
			for (int32 T = 0; T < 3; ++T)
			{
				const float* L = Me ? &Me->Plan[(S * 12 + W * 3 + T) * 2] : nullptr;
				const float Won_ = L ? L[0] : 0.f, Lost_ = L ? L[1] : 0.f, Mean = (Won_ + 1.f) / (Won_ + Lost_ + 2.f), Wide = FMath::Sqrt(Mean * (1.f - Mean) / (Won_ + Lost_ + 3.f));
				// what is little tried is uncertain, so it gets its turn; what keeps failing doesn't
				const float Luck = (FMath::FRand() + FMath::FRand() + FMath::FRand() + FMath::FRand() - 2.f) * 1.73f;
				const float V = Mean + Wide * Luck + 0.45f * (S == 0 ? ToA : -ToA) - 0.05f * FMath::Min(Bad, 5.f) - (W ? 0.04f : 0.f);
				if (V > Top) { Top = V; Site = S; Way = W; Tactic = T; }
			}
		}
	}
	bKnew = All > 2.5f && FMath::Abs(ToA) > 0.18f;
}

float FBSRivals::Worth(const FBSMap& M, uint8 Team, const FVector& At) const
{
	const FMemory* Me = Of(M);
	if (!Me) { return 1.f; }
	auto Near = [&](const TMap<int32, float>& T, float R) { float S = 0.f; for (const auto& Q : T) { S += FVector::Dist2D(M.Mid(Q.Key), At) < R ? Q.Value : 0.f; } return S; };
	return (1.f + 0.7f * Near(Me->Did[Team & 1], 260.f)) / (1.f + 0.6f * Near(Me->Fell[Team & 1], 260.f) + 0.5f * Near(Me->Util[0], 450.f));
}

float FBSRivals::Usual(const FBSMap& M, int32 Kind, const FVector& At, float Near) const
{
	const FMemory* Me = Of(M);
	float S = 0.f;
	if (Me) { for (const auto& Q : Me->Util[FMath::Clamp(Kind, 0, 2)]) { S += FVector::Dist2D(M.Mid(Q.Key), At) < Near ? Q.Value : 0.f; } }
	return S;
}

float FBSRivals::Arrive(const FBSMap& M) const { const FMemory* Me = Of(M); return Me && Me->When[1] >= 2.f ? Me->When[0] : 0.f; }

/** The way in that leads past the fewest places we were shot from. */
int32 FBSRivals::PickWay(const FBSMap& M, int32 Site) const
{
	const FMemory* Me = Of(M);
	const int32 N = M.Routes[Site & 1].Num();
	if (!Me || N < 2 || FMath::FRand() < 0.25f)
	{
		return FMath::RandRange(0, 7);
	}
	TArray<float> W;
	float All = 0.f;
	for (const TArray<FVector>& R : M.Routes[Site & 1])
	{
		float Bad = 0.6f;
		for (const auto& S : Me->Spots[1])
		{
			const FVector P = M.Mid(S.Key);
			for (int32 I = 0; I + 1 < R.Num(); ++I)
			{
				if (FMath::PointDistToSegment(P, R[I], R[I + 1]) < 700.f) { Bad += S.Value; break; }
			}
		}
		W.Add(1.f / Bad);
		All += W.Last();
	}
	float Roll = FMath::FRand() * All;
	int32 Pick = 0;
	while (Pick < N - 1 && (Roll -= W[Pick]) > 0.f) { ++Pick; }
	// the rest of the game reads a way as a number from 0 to 7, counted round the ways there are
	const int32 Turns = (7 - Pick) / N;
	return Pick + N * FMath::RandRange(0, FMath::Max(0, Turns));
}

/** Two of them wait where the attack keeps coming; the third watches the rest. */
int32 FBSRivals::PickPost(const FBSMap& M, int32 Number, bool& bKnew) const
{
	const FMemory* Me = Of(M);
	float All = 0.f;
	const float To = Me ? -Lean(Me->Hit, Me->Hit2, All) : 0.f;
	bKnew = All > 2.5f && FMath::Abs(To) > 0.2f;
	if (!bKnew)
	{
		return -1;
	}
	const int32 Main = To > 0.f ? 0 : 1;
	return Number % 3 == 0 ? Main : Number % 3 == 1 ? (FMath::FRand() < 0.8f ? Main : 2) : 1 - Main;
}

TArray<FVector> FBSRivals::Hot(const FBSMap& M, uint8 Team) const
{
	TArray<FVector> Out;
	if (const FMemory* Me = Of(M))
	{
		TArray<TPair<float, int32>> L;
		for (const auto& S : Me->Spots[Team & 1]) { if (S.Value > 0.8f) { L.Emplace(S.Value, S.Key); } }
		L.Sort([](const TPair<float, int32>& X, const TPair<float, int32>& Y) { return X.Key > Y.Key; });
		for (int32 I = 0; I < FMath::Min(6, L.Num()); ++I) { Out.Add(M.Mid(L[I].Value)); }
	}
	return Out;
}

FString FBSRivals::Tell(const FBSMap& M) const
{
	const FMemory* Me = Of(M);
	FString S = FString::Printf(TEXT("won %d lost %d skill %.2f"), Won, Lost, Skill());
	if (Me) { S += FString::Printf(TEXT(", hold %.1f %.1f %.1f, hit %.1f %.1f, spots %d %d"), Me->Hold[0], Me->Hold[1], Me->Hold[2], Me->Hit[0], Me->Hit[1], Me->Spots[0].Num(), Me->Spots[1].Num());
		S += FString::Printf(TEXT(", now %.1f %.1f, arrive %.0f, he %d flash %d smoke %d"), Me->Hit2[0], Me->Hit2[1], Me->When[0], Me->Util[0].Num(), Me->Util[1].Num(), Me->Util[2].Num()); }
	return S;
}
