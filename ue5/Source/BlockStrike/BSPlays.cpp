#include "BSPlays.h"
#include "BSDemo.h"
#include "BSProfile.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

static FString OwnFile() { return BSSave::Folder() / TEXT("Plays.json"); }

FString FBSPlays::Base(const FString& MapId)
{
	FString Id = MapId;
	for (const TCHAR* E : { TEXT("_scars"), TEXT("_night"), TEXT("_rain"), TEXT("_snow") }) { Id.RemoveFromEnd(E); }
	return Id;
}

TMap<FString, FBSPlays::FMapPlays>& FBSPlays::Own()
{
	static TMap<FString, FMapPlays> M;
	static bool bRead = false;
	// a test run knows only what everybody gets, so two runs can be compared
	if (!bRead) { bRead = true; if (!BSSave::IsTest()) { Read(OwnFile(), M); } }
	return M;
}

TMap<FString, FBSPlays::FMapPlays>& FBSPlays::All()
{
	static TMap<FString, FMapPlays> M;
	static bool bRead = false;
	if (!bRead)
	{
		bRead = true;
		Read(FPaths::ProjectContentDir() / TEXT("Data/plays.json"), M);
		for (const auto& P : Own()) { FMapPlays& Q = M.FindOrAdd(P.Key); Q.Plays.Append(P.Value.Plays); Q.Angles.Append(P.Value.Angles); }
		int32 N = 0;
		for (const auto& P : M) { N += P.Value.Plays.Num(); }
		UE_LOG(LogTemp, Display, TEXT("Scarline: %d rounds of real players on %d maps for the bots"), N, M.Num());
	}
	return M;
}

const FBSPlays::FMapPlays& FBSPlays::Of(const FString& MapId)
{
	static const FMapPlays None;
	const FMapPlays* P = All().Find(Base(MapId));
	return P ? *P : None;
}

void FBSPlays::Read(const FString& File, TMap<FString, FMapPlays>& To)
{
	FString Text;
	TSharedPtr<FJsonObject> J;
	if (!FFileHelper::LoadFileToString(Text, *File) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid()) { return; }
	for (const auto& P : J->Values)
	{
		const TSharedPtr<FJsonObject>* O;
		if (!P.Value->TryGetObject(O)) { continue; }
		FMapPlays& M = To.FindOrAdd(FString(P.Key));
		const TArray<TSharedPtr<FJsonValue>>* L;
		if ((*O)->TryGetArrayField(TEXT("plays"), L))
		{
			for (const TSharedPtr<FJsonValue>& V : *L)
			{
				const TSharedPtr<FJsonObject>* Q;
				const TArray<TSharedPtr<FJsonValue>>* W;
				if (!V->TryGetObject(Q) || !(*Q)->TryGetArrayField(TEXT("p"), W) || W->Num() < 6) { continue; }
				FBSPlay& B = M.Plays.AddDefaulted_GetRef();
				double D = 0.0;
				auto Num = [&](const TCHAR* K) { D = 0.0; (*Q)->TryGetNumberField(K, D); return D; };
				B.Team = Num(TEXT("t")) > 0.5 ? 1 : 0;
				B.Gun = uint8(FMath::Clamp(Num(TEXT("g")), 0.0, 40.0));
				B.Kills = uint8(FMath::Clamp(Num(TEXT("k")), 0.0, 8.0));
				B.Hold = float(FMath::Clamp(Num(TEXT("h")), 0.5, 15.0));
				B.Yaw = float(Num(TEXT("y")));
				for (int32 I = 0; I + 1 < FMath::Min(W->Num(), 400); I += 2) { B.Way.Add(FVector2f(float((*W)[I]->AsNumber()), float((*W)[I + 1]->AsNumber()))); }
			}
		}
		if ((*O)->TryGetArrayField(TEXT("angles"), L))
		{
			for (const TSharedPtr<FJsonValue>& V : *L)
			{
				const TArray<TSharedPtr<FJsonValue>>* A;
				if (V->TryGetArray(A) && A->Num() > 3) { M.Angles.Add({ FVector2f(float((*A)[0]->AsNumber()), float((*A)[1]->AsNumber())), float((*A)[2]->AsNumber()), uint8((*A)[3]->AsNumber()) }); }
			}
		}
	}
}

void FBSPlays::Write()
{
	if (BSSave::IsTest()) { return; }
	const TSharedRef<FJsonObject> J = MakeShared<FJsonObject>();
	auto Num = [](double V) { return MakeShared<FJsonValueNumber>(FMath::RoundToDouble(V * 10.0) / 10.0); };
	for (const auto& P : Own())
	{
		TArray<TSharedPtr<FJsonValue>> Ps, As;
		for (const FBSPlay& B : P.Value.Plays)
		{
			const TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
			O->SetNumberField(TEXT("t"), B.Team); O->SetNumberField(TEXT("g"), B.Gun); O->SetNumberField(TEXT("k"), B.Kills);
			O->SetField(TEXT("h"), Num(B.Hold)); O->SetNumberField(TEXT("y"), FMath::RoundToInt32(B.Yaw));
			TArray<TSharedPtr<FJsonValue>> W;
			for (const FVector2f& Q : B.Way) { W.Add(Num(FMath::RoundToInt32(Q.X))); W.Add(Num(FMath::RoundToInt32(Q.Y))); }
			O->SetArrayField(TEXT("p"), W);
			Ps.Add(MakeShared<FJsonValueObject>(O));
		}
		for (const FBSAngle& A : P.Value.Angles)
		{
			TArray<TSharedPtr<FJsonValue>> L = { Num(FMath::RoundToInt32(A.At.X)), Num(FMath::RoundToInt32(A.At.Y)), Num(FMath::RoundToInt32(A.Yaw)), Num(A.Gun) };
			As.Add(MakeShared<FJsonValueArray>(L));
		}
		const TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
		O->SetArrayField(TEXT("plays"), Ps);
		O->SetArrayField(TEXT("angles"), As);
		J->SetObjectField(P.Key, O);
	}
	FString Text;
	FJsonSerializer::Serialize(J, TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Text));
	const FString New = OwnFile() + TEXT(".new");
	if (FFileHelper::SaveStringToFile(Text, *New)) { IFileManager::Get().Move(*OwnFile(), *New, true, true); }
}

void FBSPlays::Learn(const FBSDemo& D)
{
	if (BSSave::IsTest()) { return; }
	const FString Key = Base(D.Map);
	FMapPlays New;
	struct FAt { float T; const FBSDemo::FMove* M; };
	auto Yaw = [](const FBSDemo::FMove& M) { return M.Yaw * 360.f / 65536.f; };
	auto Far = [](const FBSDemo::FMove& A, const FBSDemo::FMove& B) { return FMath::Sqrt(FMath::Square(float(A.X) - B.X) + FMath::Square(float(A.Y) - B.Y)); };
	for (const FBSDemo::FRound& R : D.Rounds)
	{
		for (int32 W = 0; W < D.Men.Num(); ++W)
		{
			if (D.Men[W].bBot) { continue; }
			TArray<FAt> L;
			for (const FBSDemo::FSnap& S : D.Snaps)
			{
				if (S.T < R.From || S.T > R.To) { continue; }
				const FBSDemo::FMove* M = S.Men.FindByPredicate([W](const FBSDemo::FMove& Q) { return Q.Who == W; });
				if (M && !(M->Bits & 2)) { L.Add({ S.T, M }); }
			}
			if (L.Num() < 120) { continue; }
			const float End = L.Last().T;
			TArray<const FBSDemo::FKill*> Ks;
			for (const FBSDemo::FKill& K : D.Kills) { if (K.By == W && K.Man != W && K.T >= R.From && K.T <= End + 0.1f) { Ks.Add(&K); } }
			for (const FBSDemo::FKill* K : Ks)
			{
				const FAt* Best = &L[0];
				for (const FAt& Q : L) { if (FMath::Abs(Q.T - K->T) < FMath::Abs(Best->T - K->T)) { Best = &Q; } }
				New.Angles.Add({ FVector2f(Best->M->X, Best->M->Y), Yaw(*Best->M), K->Gun });
			}
			// where he stood still, the place that paid best first
			int32 At = -1, Got = -1;
			float Long = 0.f, Way = 0.f;
			for (int32 I = 0; I < L.Num(); )
			{
				int32 J = I;
				while (J + 1 < L.Num() && Far(*L[J + 1].M, *L[I].M) < 70.f) { ++J; }
				const float Stay = L[J].T - L[I].T;
				if (Stay >= 1.2f && L[I].T - R.From > 1.5f && L[I].T - R.From < 40.f)
				{
					int32 N = 0;
					for (const FBSDemo::FKill* K : Ks) { N += K->T >= L[I].T - 0.5f && K->T <= L[J].T + 1.f ? 1 : 0; }
					if (N > Got || (N == Got && Stay > Long))
					{
						FVector2f Sum = FVector2f::ZeroVector;
						for (int32 Q = I; Q <= J; ++Q) { const float A = FMath::DegreesToRadians(Yaw(*L[Q].M)); Sum += FVector2f(FMath::Cos(A), FMath::Sin(A)); }
						At = I; Got = N; Long = Stay; Way = FMath::RadiansToDegrees(FMath::Atan2(Sum.Y, Sum.X));
					}
				}
				I = FMath::Max(J, I) + 1;
			}
			if (At < 0 || (!Ks.Num() && End - R.From < 22.f)) { continue; }
			FBSPlay P;
			P.Team = L[0].M->Bits & 128 ? 1 : 0; P.Gun = L[At].M->Held; P.Kills = uint8(Ks.Num()); P.Hold = FMath::Min(Long, 15.f); P.Yaw = Way;
			FVector2f Last(L[0].M->X, L[0].M->Y);
			for (int32 Q = 0; Q <= At; ++Q)
			{
				const FVector2f X(L[Q].M->X, L[Q].M->Y);
				if (FVector2f::Distance(X, Last) > (Q == At ? 40.f : 260.f)) { P.Way.Add(X); Last = X; }
			}
			if (P.Way.Num() >= 3) { New.Plays.Add(P); }
		}
	}
	if (!New.Plays.Num() && !New.Angles.Num()) { return; }
	FMapPlays& A = All().FindOrAdd(Key); // first, or it would read what is added below a second time
	FMapPlays& M = Own().FindOrAdd(Key);
	for (FMapPlays* To : { &A, &M }) { To->Plays.Append(New.Plays); To->Angles.Append(New.Angles); }
	// what has been done lately counts, not what was done weeks ago
	if (M.Plays.Num() > 60) { M.Plays.RemoveAt(0, M.Plays.Num() - 60); }
	if (M.Angles.Num() > 200) { M.Angles.RemoveAt(0, M.Angles.Num() - 200); }
	Write();
	UE_LOG(LogTemp, Display, TEXT("Scarline: learned %d rounds and %d angles on %s"), New.Plays.Num(), New.Angles.Num(), *Key);
}
