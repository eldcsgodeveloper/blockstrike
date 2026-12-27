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
		for (int32 T = 0; T < 2; ++T)
		{
			const TArray<TSharedPtr<FJsonValue>>* A;
			if ((*O)->TryGetArrayField(T ? TEXT("ct") : TEXT("t"), A)) { for (int32 I = 0; I + 1 < A->Num(); I += 2) { Me.Spots[T].Add(int32((*A)[I]->AsNumber()), FMath::Clamp(float((*A)[I + 1]->AsNumber()), 0.f, 200.f)); } }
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
	auto Num = [](double V) { return MakeShared<FJsonValueNumber>(FMath::RoundToDouble(V * 100.0) / 100.0); };
	for (const auto& P : Maps)
	{
		const TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
		TArray<TSharedPtr<FJsonValue>> H, G;
		for (float V : P.Value.Hold) { H.Add(Num(V)); }
		for (float V : P.Value.Hit) { G.Add(Num(V)); }
		O->SetArrayField(TEXT("hold"), H);
		O->SetArrayField(TEXT("hit"), G);
		for (int32 T = 0; T < 2; ++T)
		{
			TArray<TSharedPtr<FJsonValue>> S;
			for (const auto& Q : P.Value.Spots[T]) { S.Add(Num(Q.Key)); S.Add(Num(Q.Value)); }
			O->SetArrayField(T ? TEXT("ct") : TEXT("t"), S);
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

void FBSRivals::SawHold(const FBSMap& M, int32 Site) { if (Site >= 0 && Site < 3) { Maps.FindOrAdd(Key(M)).Hold[Site] += 1.f; } }
void FBSRivals::SawHit(const FBSMap& M, int32 Site) { if (Site >= 0 && Site < 2) { Maps.FindOrAdd(Key(M)).Hit[Site] += 1.f; } }
void FBSRivals::SawKill(const FBSMap& M, uint8 Team, const FVector& From) { Maps.FindOrAdd(Key(M)).Spots[Team & 1].FindOrAdd(M.Cell(From)) += 1.f; }

void FBSRivals::Fade(const FBSMap& M)
{
	FMemory& Me = Maps.FindOrAdd(Key(M));
	for (float& V : Me.Hold) { V *= 0.94f; }
	for (float& V : Me.Hit) { V *= 0.94f; }
	for (TMap<int32, float>& S : Me.Spots)
	{
		for (auto It = S.CreateIterator(); It; ++It)
		{
			It.Value() *= 0.96f;
			if (It.Value() < 0.12f) { It.RemoveCurrent(); }
		}
	}
}

/** Attack where fewer people wait. Never quite certain, or they could be led by the nose. */
int32 FBSRivals::PickSite(const FBSMap& M, bool& bKnew) const
{
	const FMemory* Me = Of(M);
	const float A = Me ? Me->Hold[0] : 0.f, B = Me ? Me->Hold[1] : 0.f, All = A + B;
	const float ToA = FMath::Clamp(0.5f + 0.75f * (B - A) / (All + 3.f), 0.12f, 0.88f);
	bKnew = All > 2.5f && FMath::Abs(ToA - 0.5f) > 0.14f;
	return FMath::FRand() < ToA ? 0 : 1;
}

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
	const float A = Me ? Me->Hit[0] : 0.f, B = Me ? Me->Hit[1] : 0.f, All = A + B, Lean = (A - B) / (All + 3.f);
	bKnew = All > 2.5f && FMath::Abs(Lean) > 0.2f;
	if (!bKnew)
	{
		return -1;
	}
	const int32 Main = Lean > 0.f ? 0 : 1;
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
	if (Me) { S += FString::Printf(TEXT(", hold %.1f %.1f %.1f, hit %.1f %.1f, spots %d %d"), Me->Hold[0], Me->Hold[1], Me->Hold[2], Me->Hit[0], Me->Hit[1], Me->Spots[0].Num(), Me->Spots[1].Num()); }
	return S;
}
