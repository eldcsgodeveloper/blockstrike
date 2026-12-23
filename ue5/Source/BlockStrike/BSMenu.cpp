#include "BSMenu.h"
#include "BSAssets.h"
#include "BSGame.h"
#include "BSOnline.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/ConfigCacheIni.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define T_(S) FText::FromString(TEXT(S))

TSharedRef<SWidget> SBSMenu::Item(const FText& Label, TFunction<void()> Do)
{
	return SNew(SBox).HeightOverride(52.f).WidthOverride(320.f)
	[
		SNew(SButton)
		.ButtonColorAndOpacity(FLinearColor(0.02f, 0.025f, 0.03f, 0.85f))
		.VAlign(VAlign_Center)
		.ContentPadding(FMargin(18.f, 4.f))
		.OnClicked_Lambda([Do]() { Do(); return FReply::Handled(); })
		[
			SNew(STextBlock).Text(Label).Font(FCoreStyle::GetDefaultFontStyle("Bold", 18)).ColorAndOpacity(FLinearColor(0.93f, 0.9f, 0.82f))
		]
	];
}

void SBSMenu::Construct(const FArguments& Args)
{
	Owner = Args._Owner;
	UBSAssets* As = UBSAssets::Get(Owner.Get());
	const bool bIn = As && As->bInMatch;
	FString Last;
	GConfig->GetString(TEXT("BlockStrike"), TEXT("LastAddress"), Last, GGameUserSettingsIni);

	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	auto Add = [&List](TSharedRef<SWidget> W) { List->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)[W]; };
	List->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 26.f)
	[
		SNew(STextBlock).Text(T_("BLOCK STRIKE")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 40)).ColorAndOpacity(FLinearColor(0.95f, 0.92f, 0.85f))
	];
	if (bIn)
	{
		Add(Item(T_("Resume"), [this]() { if (Owner.IsValid()) { Owner->ToggleMenu(false); } }));
		Add(Item(T_("Leave"), [this]()
		{
			if (UBSAssets* X = UBSAssets::Get(Owner.Get()))
			{
				X->bInMatch = false;
				X->bHosting = false;
				if (UBSOnline* On = UBSOnline::Get(Owner.Get()))
				{
					On->StopHosting();
				}
				UGameplayStatics::OpenLevel(Owner.Get(), TEXT("/Game/BS/Maps/Harbor"));
			}
		}));
	}
	else
	{
		Add(Item(T_("Play"), [this]() { Start(false); }));
		Add(Item(T_("Host"), [this]() { Start(true); }));
		List->AddSlot().AutoHeight().Padding(0.f, 14.f, 0.f, 6.f)
		[
			SNew(SBox).HeightOverride(44.f).WidthOverride(320.f)
			[
				SAssignNew(Address, SEditableTextBox).Text(FText::FromString(Last)).HintText(T_("Friend's code")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
				.OnTextCommitted_Lambda([this](const FText&, ETextCommit::Type How) { if (How == ETextCommit::OnEnter) { Join(); } })
			]
		];
		Add(Item(T_("Join"), [this]() { Join(); }));
	}
	Add(Item(T_("Quit"), [this]() { UKismetSystemLibrary::QuitGame(Owner.Get(), Owner.Get(), EQuitPreference::Quit, false); }));
	List->AddSlot().AutoHeight().Padding(2.f, 12.f)
	[
		SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 13)).ColorAndOpacity(FLinearColor(0.85f, 0.75f, 0.5f)).AutoWrapText(true)
		.Text_Lambda([this]()
		{
			const UBSAssets* X = UBSAssets::Get(Owner.Get());
			if (!X)
			{
				return FText::GetEmpty();
			}
			const UBSOnline* On = UBSOnline::Get(Owner.Get());
			if (On && !On->Code.IsEmpty())
			{
				return FText::FromString(FString(TEXT("Your code: ")) + On->Code);
			}
			if (On && !On->Status.IsEmpty())
			{
				return FText::FromString(On->Status);
			}
			if (X->bHosting)
			{
				return FText::FromString(X->PublicIP.IsEmpty() ? FString(TEXT("Finding your address...")) : FString::Printf(TEXT("Your address: %s"), *X->PublicIP));
			}
			return FText::FromString(X->LastProblem);
		})
	];
	UBSOnline* Epic = UBSOnline::Get(Owner.Get());
	if (bIn && As->bHosting && !(Epic && Epic->HasKeys()))
	{
		FindMyAddress();
	}

	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SImage).Image(FCoreStyle::Get().GetBrush("GenericWhiteBox")).ColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, bIn ? 0.45f : 0.28f))
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(90.f, 0.f)
		[
			List
		]
	];
}

void SBSMenu::Start(bool bHost)
{
	TWeakObjectPtr<ABSPlayerController> Who = Owner;
	auto Open = [Who, bHost](bool)
	{
		if (UBSAssets* X = UBSAssets::Get(Who.Get()))
		{
			X->bInMatch = true;
			X->bHosting = bHost;
			X->LastProblem.Empty();
			UGameplayStatics::OpenLevel(Who.Get(), TEXT("/Game/BS/Maps/Harbor"), true, bHost ? TEXT("listen") : TEXT(""));
		}
	};
	UBSOnline* On = UBSOnline::Get(Owner.Get());
	if (bHost && On && On->HasKeys())
	{
		// Epic first; if that fails the game still opens for people who can reach this PC directly
		On->Host(Open);
	}
	else
	{
		Open(true);
	}
}

void SBSMenu::Join()
{
	const FString Where = Address.IsValid() ? Address->GetText().ToString().TrimStartAndEnd() : FString();
	UBSAssets* X = UBSAssets::Get(Owner.Get());
	if (!X || Where.IsEmpty())
	{
		return;
	}
	GConfig->SetString(TEXT("BlockStrike"), TEXT("LastAddress"), *Where, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
	TWeakObjectPtr<ABSPlayerController> Who = Owner;
	auto Go = [Who](const FString& To)
	{
		UBSAssets* Y = UBSAssets::Get(Who.Get());
		if (Y)
		{
			Y->bInMatch = true;
			Y->bHosting = false;
			Y->LastProblem = TEXT("Connecting...");
			Who->ClientTravel(To, TRAVEL_Absolute);
		}
	};
	if (Where.Contains(TEXT(".")) || Where.Contains(TEXT(":")))
	{
		Go(Where); // a plain address
		return;
	}
	UBSOnline* On = UBSOnline::Get(Owner.Get());
	if (!On || !On->HasKeys())
	{
		X->LastProblem = TEXT("Codes need the Epic keys.");
		return;
	}
	On->Join(Where, [Who, Go](bool bOk, FString To)
	{
		if (bOk)
		{
			Go(To);
		}
		else if (UBSAssets* Y = UBSAssets::Get(Who.Get()))
		{
			Y->LastProblem = To;
		}
	});
}

void SBSMenu::FindMyAddress()
{
	TWeakObjectPtr<UBSAssets> Weak = UBSAssets::Get(Owner.Get());
	if (!Weak.IsValid() || !Weak->PublicIP.IsEmpty())
	{
		return;
	}
	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Rq = FHttpModule::Get().CreateRequest();
	Rq->SetURL(TEXT("https://api.ipify.org"));
	Rq->SetVerb(TEXT("GET"));
	Rq->OnProcessRequestComplete().BindLambda([Weak](FHttpRequestPtr, FHttpResponsePtr Rs, bool bOk)
	{
		if (Weak.IsValid())
		{
			Weak->PublicIP = bOk && Rs.IsValid() && Rs->GetResponseCode() == 200 ? Rs->GetContentAsString().Left(45) : FString(TEXT("could not be found"));
		}
	});
	Rq->ProcessRequest();
}

#undef T_
