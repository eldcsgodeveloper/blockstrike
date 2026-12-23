#include "BSMarket.h"
#include "BSProfile.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

static FString MarketFile() { return FPaths::ProjectSavedDir() / TEXT("Market.json"); }

FBSMarket& FBSMarket::Get()
{
	static FBSMarket M;
	return M;
}

FBSMarket::FBSMarket()
{
	FString Text;
	TSharedPtr<FJsonObject> J;
	if (!FFileHelper::LoadFileToString(Text, *MarketFile()) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid())
	{
		return;
	}
	Next = J->GetIntegerField(TEXT("next"));
	for (const TSharedPtr<FJsonValue>& V : J->GetArrayField(TEXT("list")))
	{
		const TSharedPtr<FJsonObject> O = V->AsObject();
		FBSListing& L = List.AddDefaulted_GetRef();
		L.Id = O->GetIntegerField(TEXT("id"));
		L.Seller = O->GetStringField(TEXT("who"));
		L.Name = O->GetStringField(TEXT("name"));
		L.Skin = O->GetStringField(TEXT("skin"));
		L.Price = O->GetIntegerField(TEXT("price"));
	}
	for (const TSharedPtr<FJsonValue>& V : J->GetArrayField(TEXT("owed")))
	{
		const TSharedPtr<FJsonObject> O = V->AsObject();
		Owed.Add({ int32(O->GetIntegerField(TEXT("n"))), O->GetStringField(TEXT("who")), int32(O->GetIntegerField(TEXT("coins"))), O->GetStringField(TEXT("skin")) });
	}
}

void FBSMarket::Save() const
{
	TSharedRef<FJsonObject> J = MakeShared<FJsonObject>();
	TArray<TSharedPtr<FJsonValue>> A, B;
	for (const FBSListing& L : List)
	{
		TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
		O->SetNumberField(TEXT("id"), L.Id);
		O->SetStringField(TEXT("who"), L.Seller);
		O->SetStringField(TEXT("name"), L.Name);
		O->SetStringField(TEXT("skin"), L.Skin);
		O->SetNumberField(TEXT("price"), L.Price);
		A.Add(MakeShared<FJsonValueObject>(O));
	}
	for (const FOwed& W : Owed)
	{
		TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
		O->SetNumberField(TEXT("n"), W.N);
		O->SetStringField(TEXT("who"), W.Who);
		O->SetNumberField(TEXT("coins"), W.Coins);
		O->SetStringField(TEXT("skin"), W.Skin);
		B.Add(MakeShared<FJsonValueObject>(O));
	}
	J->SetNumberField(TEXT("next"), Next);
	J->SetArrayField(TEXT("list"), A);
	J->SetArrayField(TEXT("owed"), B);
	FString Text;
	FJsonSerializer::Serialize(J, TJsonWriterFactory<>::Create(&Text));
	const FString New = MarketFile() + TEXT(".new");
	if (FFileHelper::SaveStringToFile(Text, *New, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		IFileManager::Get().Move(*MarketFile(), *New, true, true);
	}
}

void FBSMarket::Sell(const FString& Who, const FString& Name, const FString& Skin, int32 Price)
{
	const FBSSkin* S = UBSProfile::Find(Skin);
	if (Who.IsEmpty() || !S || S->Rarity == TEXT("ch"))
	{
		return;
	}
	FBSListing& L = List.AddDefaulted_GetRef();
	L.Id = Next++;
	L.Seller = Who;
	L.Name = Name.Left(16);
	L.Skin = Skin.Left(60);
	L.Price = FMath::Clamp(Price, 1, 100000);
	Save();
}

bool FBSMarket::Buy(const FString& Who, int32 Id)
{
	const int32 I = List.IndexOfByPredicate([Id](const FBSListing& L) { return L.Id == Id; });
	if (I == INDEX_NONE || Who.IsEmpty())
	{
		return false;
	}
	const FBSListing L = List[I];
	List.RemoveAt(I);
	const bool bOwn = L.Seller == Who;
	Owed.Add({ Next++, Who, bOwn ? 0 : -L.Price, L.Skin });
	if (!bOwn)
	{
		Owed.Add({ Next++, L.Seller, L.Price, FString() });
	}
	Save();
	return true;
}

void FBSMarket::Have(const FString& Who, int32 N)
{
	if (Owed.RemoveAll([&](const FOwed& W) { return W.N == N && W.Who == Who; }))
	{
		Save();
	}
}
