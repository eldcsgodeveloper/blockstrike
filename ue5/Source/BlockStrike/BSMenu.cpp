#include "BSMenu.h"
#include "BSAssets.h"
#include "BSGame.h"
#include "BSGuns.h"
#include "BSOnline.h"
#include "BSProfile.h"
#include "BSWorld.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/ConfigCacheIni.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	const FLinearColor Ink(0.86f, 0.84f, 0.78f), Dim(0.42f, 0.42f, 0.39f), Sand(0.78f, 0.5f, 0.17f), Dark(0.006f, 0.007f, 0.008f), Green(0.25f, 0.6f, 0.3f);
	const FSlateBrush* White() { return FCoreStyle::Get().GetBrush("GenericWhiteBox"); }
	FSlateFontInfo Font(float Px, bool bBold = true) { return FCoreStyle::GetDefaultFontStyle(bBold ? "BoldCondensed" : "Regular", FMath::RoundToInt(Px * 0.75f)); }
	/** Buttons without the engine's grey bevel. */
	const FButtonStyle& Flat(bool bStrong)
	{
		static TMap<bool, FButtonStyle> S;
		if (!S.Num())
		{
			for (int32 K = 0; K < 2; ++K)
			{
				const FLinearColor C = K ? FLinearColor(0.62f, 0.36f, 0.09f, 0.95f) : FLinearColor(0.012f, 0.014f, 0.016f, 0.82f);
				auto B = [](const FLinearColor& Q) { FSlateBrush R; R.DrawAs = ESlateBrushDrawType::Box; R.TintColor = Q; R.SetResourceObject(nullptr); R = *White(); R.TintColor = Q; return R; };
				FButtonStyle F;
				F.SetNormal(B(C)).SetHovered(B(K ? C * 1.25f : FLinearColor(0.05f, 0.052f, 0.055f, 0.92f))).SetPressed(B(C * 0.8f)).SetDisabled(B(FLinearColor(0.02f, 0.02f, 0.02f, 0.5f))).SetNormalPadding(0.f).SetPressedPadding(0.f);
				S.Add(K == 1, F);
			}
		}
		return S[bStrong];
	}
	struct FSlotRow { const TCHAR* Key; const TCHAR* Name; };
	const FSlotRow Slots[] = { { TEXT("ak"), TEXT("AK-47") }, { TEXT("m4"), TEXT("M4A1-S") }, { TEXT("awp"), TEXT("AWP") }, { TEXT("deagle"), TEXT("Desert Eagle") }, { TEXT("karambit"), TEXT("Karambit") }, { TEXT("m9"), TEXT("M9 Bayonet") }, { TEXT("butterfly"), TEXT("Butterfly Knife") }, { TEXT("flip"), TEXT("Flip Knife") }, { TEXT("stiletto"), TEXT("Stiletto") }, { TEXT("bowie"), TEXT("Bowie Knife") }, { TEXT("glove"), TEXT("Gloves") } };
}

const FSlateBrush* SBSMenu::Picture(const FString& Name) const
{
	UBSAssets* As = UBSAssets::Get(Owner.Get());
	return As ? As->Picture(Name) : nullptr;
}

void SBSMenu::Click(const TCHAR* Sound) const
{
	if (UBSAssets* As = UBSAssets::Get(Owner.Get()))
	{
		As->Play(Owner.Get(), Sound, FVector::ZeroVector, 0.4f, true);
	}
}

SBSMenu::W SBSMenu::Label(const FString& Text, float Px, const FLinearColor& C, bool bBold)
{
	return SNew(STextBlock).Text(FText::FromString(Text)).Font(Font(Px, bBold)).ColorAndOpacity(C);
}

SBSMenu::W SBSMenu::Panel(W Inside, float Pad, float Alpha)
{
	return SNew(SBorder).BorderImage(White()).BorderBackgroundColor(FLinearColor(Dark.R, Dark.G, Dark.B, Alpha)).Padding(Pad)[Inside];
}

SBSMenu::W SBSMenu::Button(const FString& Text, TFunction<void()> Do, bool bStrong, float Width)
{
	return SNew(SBox).HeightOverride(50.f).WidthOverride(Width)
	[
		SNew(SButton).ButtonStyle(&Flat(bStrong)).HAlign(HAlign_Center).VAlign(VAlign_Center)
		.OnClicked_Lambda([this, Do]() { Click(); Do(); return FReply::Handled(); })
		[
			Label(Text, 24.f, Ink)
		]
	];
}

SBSMenu::W SBSMenu::Slide(const FString& Text, TFunction<float()> Get, TFunction<void(float)> Set, float Min, float Max)
{
	return SNew(SBox).WidthOverride(460.f).Padding(FMargin(0.f, 0.f, 0.f, 14.f))
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)[Label(Text, 22.f, Ink)]
			+ SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Font(Font(22.f)).ColorAndOpacity(Sand).Text_Lambda([Get]() { return FText::FromString(FString::Printf(TEXT("%.2f"), Get())); })]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
		[
			SNew(SSlider).MinValue(Min).MaxValue(Max).StepSize((Max - Min) / 100.f).SliderBarColor(Dim).SliderHandleColor(Sand)
			.Value_Lambda([Get]() { return Get(); })
			.OnValueChanged_Lambda([Set](float V) { Set(V); })
			.OnMouseCaptureEnd_Lambda([this]() { if (Owner.IsValid()) { Owner->SaveMouse(); } })
		]
	];
}

SBSMenu::W SBSMenu::Choice(const FString& Text, TArray<FString> Names, TFunction<int32()> Get, TFunction<void(int32)> Set)
{
	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	for (int32 I = 0; I < Names.Num(); ++I)
	{
		Row->AddSlot().FillWidth(1.f).Padding(I ? 4.f : 0.f, 0.f, 0.f, 0.f)
		[
			SNew(SButton).ButtonStyle(&Flat(false)).HAlign(HAlign_Center).VAlign(VAlign_Center)
			.OnClicked_Lambda([this, Set, I]() { Click(); Set(I); return FReply::Handled(); })
			[
				SNew(STextBlock).Text(FText::FromString(Names[I])).Font(Font(20.f)).ColorAndOpacity_Lambda([Get, I]() { return FSlateColor(Get() == I ? Sand : Dim); })
			]
		];
	}
	return SNew(SBox).WidthOverride(460.f).Padding(FMargin(0.f, 0.f, 0.f, 14.f))
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Text.IsEmpty() ? 0.f : 5.f)[Label(Text, 22.f, Ink)]
		+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(42.f)[Row]]
	];
}

SBSMenu::W SBSMenu::Card(const FString& Pic, const FString& Title, const FString& Small, const FLinearColor& Line, bool bOn, float Fade, TFunction<void()> Do, float Width)
{
	const FSlateBrush* B = Picture(Pic);
	TSharedRef<SWidget> Art = B ? StaticCastSharedRef<SWidget>(SNew(SScaleBox).Stretch(EStretch::ScaleToFill).Clipping(EWidgetClipping::ClipToBounds)[SNew(SImage).Image(B).ColorAndOpacity(FLinearColor(Fade, Fade, Fade, 0.35f + 0.65f * Fade))]) : StaticCastSharedRef<SWidget>(SNew(SSpacer));
	return SNew(SBox).WidthOverride(Width).HeightOverride(Width * 0.72f)
	[
		SNew(SButton).ButtonStyle(&Flat(false)).HAlign(HAlign_Fill).VAlign(VAlign_Fill)
		.OnClicked_Lambda([this, Do]() { Click(); Do(); return FReply::Handled(); })
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().FillHeight(1.f)[Art]
			+ SVerticalBox::Slot().AutoHeight().Padding(10.f, 4.f, 10.f, 6.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)[SNew(STextBlock).Text(FText::FromString(Title)).Font(Font(19.f)).ColorAndOpacity(bOn ? Sand : Ink * FMath::Max(Fade, 0.5f)).OverflowPolicy(ETextOverflowPolicy::Ellipsis)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Label(Small, 16.f, Dim, false)]
			]
			+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(bOn ? 5.f : 3.f)[SNew(SImage).Image(White()).ColorAndOpacity(bOn ? Sand : Line)]]
		]
	];
}

void SBSMenu::Construct(const FArguments& Args)
{
	Owner = Args._Owner;
	UBSAssets* As = UBSAssets::Get(Owner.Get());
	const bool bIn = As && As->bInMatch;
	if (As && !bIn)
	{
		if (As->MapId.IsEmpty())
		{
			GConfig->GetString(TEXT("BlockStrike"), TEXT("Map"), As->MapId, GGameUserSettingsIni);
			GConfig->GetBool(TEXT("BlockStrike"), TEXT("Deathmatch"), As->bDeathmatch, GGameUserSettingsIni);
			GConfig->GetInt(TEXT("BlockStrike"), TEXT("Level"), As->Level, GGameUserSettingsIni);
		}
		if (!FBSMap::Find(As->MapId))
		{
			As->MapId = TEXT("dunes");
		}
	}
	Tab = bIn ? int32(Settings) : As ? As->MenuTab : int32(Play);

	TSharedRef<SVerticalBox> Nav = SNew(SVerticalBox);
	Nav->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 34.f)[Label(TEXT("BLOCK STRIKE"), 46.f, Ink)];
	auto Tb = [&](const TCHAR* Text, int32 T)
	{
		Nav->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
		[
			SNew(SBox).WidthOverride(250.f).HeightOverride(52.f)
			[
				SNew(SButton).ButtonStyle(&Flat(false)).HAlign(HAlign_Left).VAlign(VAlign_Center).ContentPadding(FMargin(18.f, 0.f))
				.OnClicked_Lambda([this, T]() { Click(TEXT("ui_switch")); Go(T); return FReply::Handled(); })
				[
					SNew(STextBlock).Text(FText::FromString(Text)).Font(Font(27.f)).ColorAndOpacity_Lambda([this, T]() { return FSlateColor(Tab == T ? Sand : Ink); })
				]
			]
		];
	};
	if (bIn)
	{
		Nav->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)[Button(TEXT("Resume"), [this]() { if (Owner.IsValid()) { Owner->ToggleMenu(false); } }, true, 250.f)];
	}
	else
	{
		Tb(TEXT("Play"), Play);
	}
	Tb(TEXT("Loadout"), Loadout);
	if (!bIn)
	{
		Tb(TEXT("Store"), Store);
		Tb(TEXT("Challenges"), Challenges);
		Tb(TEXT("Profile"), Profile);
	}
	if (bIn)
	{
		Tb(TEXT("Market"), Market);
	}
	Tb(TEXT("Settings"), Settings);
	Nav->AddSlot().AutoHeight().Padding(0.f, 26.f, 0.f, 4.f)
	[
		Button(bIn ? TEXT("Leave") : TEXT("Quit"), [this, bIn]()
		{
			UBSAssets* X = UBSAssets::Get(Owner.Get());
			if (!bIn || !X)
			{
				UKismetSystemLibrary::QuitGame(Owner.Get(), Owner.Get(), EQuitPreference::Quit, false);
				return;
			}
			X->bInMatch = false;
			X->bHosting = false;
			if (UBSOnline* On = UBSOnline::Get(Owner.Get()))
			{
				On->StopHosting();
			}
			UGameplayStatics::OpenLevel(Owner.Get(), TEXT("/Game/BS/Maps/Arena"));
		}, false, 250.f)
	];
	Nav->AddSlot().AutoHeight().Padding(2.f, 18.f, 0.f, 0.f)
	[
		SNew(SBox).WidthOverride(250.f)
		[
			SNew(STextBlock).Font(Font(19.f)).ColorAndOpacity(Sand).AutoWrapText(true)
			.Text_Lambda([this]()
			{
				const UBSAssets* X = UBSAssets::Get(Owner.Get());
				const UBSOnline* On = UBSOnline::Get(Owner.Get());
				FString S;
				if (On && !On->Code.IsEmpty())
				{
					S = FString(TEXT("Your code: ")) + On->Code;
				}
				else if (On && !On->Status.IsEmpty())
				{
					S = On->Status;
				}
				else if (X && X->bHosting)
				{
					S = X->PublicIP.IsEmpty() ? FString(TEXT("Finding your address...")) : FString::Printf(TEXT("Your address: %s"), *X->PublicIP);
				}
				else if (X)
				{
					S = X->LastProblem;
				}
				return FText::FromString(S);
			})
		]
	];
	const UBSOnline* Epic = UBSOnline::Get(Owner.Get());
	if (bIn && As->bHosting && !(Epic && const_cast<UBSOnline*>(Epic)->HasKeys()))
	{
		FindMyAddress();
	}

	ChildSlot
	[
		// everything is laid out for a 1080-line screen and scaled to the real one
		SNew(SDPIScaler).DPIScale_Lambda([]() { FVector2D V(1920.f, 1080.f); if (GEngine && GEngine->GameViewport) { GEngine->GameViewport->GetViewportSize(V); } return float(FMath::Clamp(FMath::Min(V.Y / 1080.0, V.X / 1720.0), 0.4, 3.0)); })
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SImage).Image(White()).ColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, bIn ? 0.5f : 0.3f))]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Fill)
			[
				SNew(SBorder).BorderImage(White()).BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.45f)).Padding(FMargin(56.f, 70.f, 40.f, 40.f))[Nav]
			]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Fill).Padding(400.f, 70.f, 40.f, 40.f)[SAssignNew(Page, SBox)]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, 26.f, 50.f, 0.f)
			[
				SNew(STextBlock).Font(Font(26.f)).ColorAndOpacity(Sand).Text_Lambda([this]() { const UBSProfile* P = UBSProfile::Get(Owner.Get()); return FText::FromString(P ? FString::Printf(TEXT("%d coins"), P->Coins) : FString()); })
			]
			+ SOverlay::Slot()[SAssignNew(Over, SBox)]
		]
	];
	Go(Tab);
}

void SBSMenu::Go(int32 T)
{
	Tab = T;
	if (UBSAssets* As = UBSAssets::Get(Owner.Get()))
	{
		As->MenuTab = As->bInMatch ? As->MenuTab : T;
	}
	Page->SetContent(T == Play ? PagePlay() : T == Loadout ? PageLoadout() : T == Store ? PageStore() : T == Challenges ? PageChallenges() : T == Profile ? PageProfile() : T == Market ? PageMarket() : PageSettings());
}

// ---------------------------------------------------------------- play

SBSMenu::W SBSMenu::PagePlay()
{
	UBSAssets* As = UBSAssets::Get(Owner.Get());
	TSharedRef<SWrapBox> Maps = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(10.f, 10.f));
	for (const FBSMap::FEntry& E : FBSMap::All())
	{
		if (!E.bListed)
		{
			continue;
		}
		const FString Id = E.Id;
		Maps->AddSlot()[Card(TEXT("map_") + Id, E.Name, FString(), FLinearColor(1.f, 1.f, 1.f, 0.08f), As && As->MapId == Id, 1.f, [this, Id]()
		{
			if (UBSAssets* X = UBSAssets::Get(Owner.Get()))
			{
				X->MapId = Id;
				Go(Play);
			}
		}, 232.f)];
	}
	FString Last;
	GConfig->GetString(TEXT("BlockStrike"), TEXT("LastAddress"), Last, GGameUserSettingsIni);
	return SNew(SBox).WidthOverride(1230.f)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().FillHeight(1.f)[SNew(SScrollBox) + SScrollBox::Slot()[Maps]]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 18.f, 0.f, 0.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 14.f, 0.f)[Choice(FString(), { TEXT("Bomb"), TEXT("Deathmatch") }, [this]() { const UBSAssets* X = UBSAssets::Get(Owner.Get()); return X && X->bDeathmatch ? 1 : 0; }, [this](int32 V) { if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->bDeathmatch = V == 1; } })]
			+ SHorizontalBox::Slot().AutoWidth()[Choice(FString(), { TEXT("Easy"), TEXT("Normal"), TEXT("Hard") }, [this]() { const UBSAssets* X = UBSAssets::Get(Owner.Get()); return X ? X->Level : 1; }, [this](int32 V) { if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->Level = V; } })]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 10.f, 0.f)[Button(TEXT("Play"), [this]() { Start(false); }, true, 225.f)]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 34.f, 0.f)[Button(TEXT("Host for friends"), [this]() { Start(true); }, false, 225.f)]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 10.f, 0.f)
			[
				SNew(SBox).WidthOverride(250.f).HeightOverride(50.f)
				[
					SAssignNew(Address, SEditableTextBox).Text(FText::FromString(Last)).HintText(FText::FromString(TEXT("Friend's code"))).Font(Font(22.f, false))
					.OnTextCommitted_Lambda([this](const FText&, ETextCommit::Type How) { if (How == ETextCommit::OnEnter) { Join(); } })
				]
			]
			+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Join"), [this]() { Join(); }, false, 150.f)]
		]
	];
}

// ---------------------------------------------------------------- loadout

SBSMenu::W SBSMenu::PageLoadout()
{
	UBSProfile* P = UBSProfile::Get(Owner.Get());
	const ABSPlayerController* Pc = Owner.Get();
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	auto InUse = [Pc](const FString& Key) { return Key == TEXT("deagle") || Key == TEXT("glove") || UBSProfile::WeaponKey(Pc->Rifle) == Key || UBSProfile::WeaponKey(Pc->Knife) == Key; };
	for (const FSlotRow& R : Slots)
	{
		const FString Key = R.Key;
		List->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
		[
			SNew(SBox).WidthOverride(240.f).HeightOverride(46.f)
			[
				SNew(SButton).ButtonStyle(&Flat(false)).HAlign(HAlign_Fill).VAlign(VAlign_Center).ContentPadding(FMargin(14.f, 0.f))
				.OnClicked_Lambda([this, Key]() { Click(); Slot = Key; Go(Loadout); return FReply::Handled(); })
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f)[Label(R.Name, 22.f, Slot == Key ? Sand : Ink)]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(8.f).HeightOverride(8.f)[SNew(SImage).Image(White()).ColorAndOpacity(InUse(Key) ? Sand : FLinearColor::Transparent)]]
				]
			]
		];
	}
	TSharedRef<SWrapBox> Grid = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(10.f, 10.f));
	if (!P)
	{
		return List;
	}
	// which weapon to carry: the gun itself, or its second model
	TArray<int32> Models;
	for (int32 I = 0; I < BSGuns::HE; ++I)
	{
		if (UBSProfile::WeaponKey(I) == Slot)
		{
			Models.Add(I);
		}
	}
	const FString Worn = P->Worn(Slot);
	if (Slot == TEXT("glove"))
	{
		Grid->AddSlot()[Card(TEXT("def_glove"), TEXT("Issued"), FString(), FLinearColor(1.f, 1.f, 1.f, 0.08f), Worn.IsEmpty(), 1.f, [this]() { if (UBSProfile* Q = UBSProfile::Get(Owner.Get())) { Q->Unequip(TEXT("glove")); Owner->SendWorn(); Go(Loadout); } }, 232.f)];
	}
	for (const int32 I : Models)
	{
		const bool bAlt = I == BSGuns::G3 || I == BSGuns::G36 || I == BSGuns::R700;
		const FString Pic = I == BSGuns::G3 ? TEXT("ak_g3") : I == BSGuns::G36 ? TEXT("m4_36") : I == BSGuns::R700 ? TEXT("awp_r7") : TEXT("def_") + Slot;
		const bool bCarry = Slot == TEXT("deagle") || Pc->Rifle == I || Pc->Knife == I;
		Grid->AddSlot()[Card(Pic, BSGuns::List[I].Name, bCarry ? TEXT("Carried") : FString(), FLinearColor(1.f, 1.f, 1.f, 0.08f), bCarry && (bAlt || Models.Num() > 1 || Worn.IsEmpty()), 1.f, [this, I]()
		{
			UBSProfile* Q = UBSProfile::Get(Owner.Get());
			if (Owner.IsValid() && BSGuns::List[I].Slot != 2)
			{
				const bool bWas = Owner->Rifle == I || Owner->Knife == I;
				Owner->Choose(I);
				if (bWas && Q)
				{
					Q->Unequip(Slot);
				}
			}
			else if (Q)
			{
				Q->Unequip(Slot);
			}
			Owner->SendWorn();
			Go(Loadout);
		}, 232.f)];
	}
	TArray<FBSOwned> Mine = P->Items.FilterByPredicate([this](const FBSOwned& O) { const FBSSkin* S = UBSProfile::Find(O.Skin); return S && S->Weapon == Slot; });
	Mine.Sort([](const FBSOwned& A, const FBSOwned& B) { return UBSProfile::RarityRank(UBSProfile::Find(A.Skin)->Rarity) > UBSProfile::RarityRank(UBSProfile::Find(B.Skin)->Rarity); });
	TSet<FString> Seen;
	for (const FBSOwned& O : Mine)
	{
		if (Seen.Contains(O.Skin))
		{
			continue;
		}
		Seen.Add(O.Skin);
		const FBSSkin* S = UBSProfile::Find(O.Skin);
		FString Base, Number;
		O.Skin.Split(TEXT("#"), &Base, &Number);
		const int32 N = Mine.FilterByPredicate([&O](const FBSOwned& Q) { return Q.Skin == O.Skin; }).Num();
		const FString Id = O.Skin, Uid = O.Uid;
		TSharedRef<SVerticalBox> Cell = SNew(SVerticalBox);
		Cell->AddSlot().AutoHeight()[Card(S->Id, S->Name, Number.IsEmpty() ? (N > 1 ? FString::Printf(TEXT("x%d"), N) : FString()) : TEXT("#") + Number, UBSProfile::RarityColour(S->Rarity), Worn == Id, 1.f, [this, Id]()
		{
			if (UBSProfile* Q = UBSProfile::Get(Owner.Get()))
			{
				Q->Equip(Id);
				Owner->SendWorn();
				Go(Loadout);
			}
		}, 232.f)];
		if (N > 1 && UBSProfile::SellPrice(Id) > 0)
		{
			Cell->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(34.f)[Button(FString::Printf(TEXT("Sell one  %d"), UBSProfile::SellPrice(Id)), [this, Uid]() { if (UBSProfile* Q = UBSProfile::Get(Owner.Get())) { Q->Sell(Uid); Go(Loadout); } }, false, 232.f)]];
		}
		Grid->AddSlot()[Cell];
	}
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 20.f, 0.f)[List]
		+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(980.f)[SNew(SScrollBox) + SScrollBox::Slot()[Grid]]];
}

// ---------------------------------------------------------------- store

SBSMenu::W SBSMenu::PageStore()
{
	UBSProfile* P = UBSProfile::Get(Owner.Get());
	TSharedRef<SWrapBox> Grid = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(10.f, 10.f));
	if (!P)
	{
		return Grid;
	}
	auto Owned = [P](const FString& C, int32& All) { int32 N = 0; All = 0; for (const FString& Id : UBSProfile::Order()) { if (UBSProfile::Skins()[Id].Case == C) { ++All; N += P->CountOf(Id) > 0 ? 1 : 0; } } return N; };
	const FBSCase* Open = UBSProfile::Cases().FindByPredicate([this](const FBSCase& C) { return C.Id == Case; });
	if (!Open)
	{
		for (const FBSCase& C : UBSProfile::Cases())
		{
			int32 All = 0;
			const int32 N = Owned(C.Id, All);
			if (All)
			{
				Grid->AddSlot()[Card(TEXT("case_") + C.Id, C.Name, FString::Printf(TEXT("%d / %d"), N, All), C.Colour, false, 1.f, [this, Id = C.Id]() { Case = Id; Go(Store); }, 290.f)];
			}
		}
		return SNew(SBox).WidthOverride(1230.f)[SNew(SScrollBox) + SScrollBox::Slot()[Grid]];
	}
	TArray<FString> L = UBSProfile::Order().FilterByPredicate([this](const FString& Id) { return UBSProfile::Skins()[Id].Case == Case; });
	L.StableSort([](const FString& A, const FString& B) { return UBSProfile::RarityRank(UBSProfile::Skins()[A].Rarity) > UBSProfile::RarityRank(UBSProfile::Skins()[B].Rarity); });
	for (const FString& Id : L)
	{
		const FBSSkin& S = UBSProfile::Skins()[Id];
		const int32 N = P->CountOf(Id);
		Grid->AddSlot()[Card(Id, S.Name, N > 1 ? FString::Printf(TEXT("x%d"), N) : N ? TEXT("Owned") : FString(), UBSProfile::RarityColour(S.Rarity), false, N ? 1.f : 0.45f, []() {}, 196.f)];
	}
	const bool bCan = P->Coins >= 100;
	return SNew(SBox).WidthOverride(1250.f)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 18.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(330.f).HeightOverride(180.f)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SNew(SImage).Image(Picture(TEXT("case_") + Case))]]]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(24.f, 0.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)[Label(Open->Name, 40.f, Ink)]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 10.f, 0.f)[SNew(SBox).IsEnabled(bCan)[Button(TEXT("Open  100"), [this]() { OpenCase(); }, bCan, 220.f)]]
					+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Back"), [this]() { Case.Empty(); Go(Store); }, false, 140.f)]
				]
			]
		]
		+ SVerticalBox::Slot().FillHeight(1.f)[SNew(SScrollBox) + SScrollBox::Slot()[Grid]]
	];
}

/** The draw is made and saved first; then the light climbs through the rarities and stops at what is inside. */
void SBSMenu::OpenCase()
{
	UBSProfile* P = UBSProfile::Get(Owner.Get());
	Won = P ? P->Open(Case) : FString();
	const FBSSkin* S = UBSProfile::Find(Won);
	if (!S)
	{
		return;
	}
	WonRank = FMath::Min(UBSProfile::RarityRank(S->Rarity), 4);
	ShowT = 0.f;
	Cue = 0;
	Climb = -1;
	EndT = 2.05f;
	for (int32 I = 0; I <= WonRank; ++I)
	{
		EndT += 0.66f + I * 0.17f;
	}
	static const FLinearColor Light[] = { FLinearColor(0.05f, 0.13f, 1.f), FLinearColor(0.25f, 0.05f, 1.f), FLinearColor(1.f, 0.03f, 0.7f), FLinearColor(1.f, 0.02f, 0.015f), FLinearColor(1.f, 0.46f, 0.03f) };
	const FString Name = S->Name, Id = S->Id, Kind = UBSProfile::RarityName(S->Rarity);
	const FLinearColor Col = UBSProfile::RarityColour(S->Rarity);
	FString Weapon;
	for (const FSlotRow& R : Slots)
	{
		Weapon = S->Weapon == R.Key ? FString(R.Name) : Weapon;
	}
	FString Base, Number;
	Won.Split(TEXT("#"), &Base, &Number);
	auto Shown = [this]() { return ShowT >= EndT ? EVisibility::Visible : EVisibility::Collapsed; };
	Over->SetContent(SNew(SOverlay)
		+ SOverlay::Slot()[SNew(SImage).Image(White()).ColorAndOpacity(FLinearColor(0.004f, 0.004f, 0.004f, 0.97f))]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			// a soft light behind it, brighter with every step
			SNew(SBox).WidthOverride(1500.f).HeightOverride(1000.f)
			[
				SNew(SImage).Image(Picture(TEXT("glow"))).ColorAndOpacity_Lambda([this]()
				{
					FLinearColor C = Climb < 0 ? FLinearColor::Transparent : Light[Climb];
					const float Open = ShowT >= EndT ? 0.5f + 0.5f * FMath::Exp(-(ShowT - EndT) * 2.5f) : 0.f;
					C.A = Climb < 0 ? 0.f : FMath::Max(Open, 0.12f + 0.07f * Climb + 0.05f * FMath::Sin(ShowT * 9.f));
					return FSlateColor(C);
				})
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(760.f).HeightOverride(380.f).Visibility_Lambda([this]() { return ShowT < EndT ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			.RenderTransformPivot(FVector2D(0.5f, 0.5f))
			.RenderTransform_Lambda([this]() -> TOptional<FSlateRenderTransform>
			{
				const float D = FMath::Clamp(ShowT / 0.42f, 0.f, 1.f), J = Climb < 0 ? 0.f : 1.5f + 1.5f * Climb;
				return FSlateRenderTransform(FVector2f(FMath::Sin(ShowT * 61.f) * J, (D * D - 1.f) * 500.f + FMath::Cos(ShowT * 53.f) * J));
			})
			[
				SNew(SImage).Image(Picture(TEXT("case_") + Case))
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SVerticalBox).Visibility_Lambda(Shown)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SBox).WidthOverride(960.f).HeightOverride(480.f).RenderTransformPivot(FVector2D(0.5f, 0.5f))
				.RenderTransform_Lambda([this]() -> TOptional<FSlateRenderTransform> { const float K = 1.f - FMath::Pow(1.f - FMath::Clamp((ShowT - EndT) / 0.7f, 0.f, 1.f), 3.f); return FSlateRenderTransform(0.45f + 0.55f * K, FVector2f(0.f, 60.f * (1.f - K))); })
				[
					SNew(SImage).Image(Picture(Id))
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Label(Kind + (Number.IsEmpty() ? FString() : TEXT("   #") + Number), 24.f, Col)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Label(Name, 54.f, Ink)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 24.f)[Label(Weapon, 24.f, Dim)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(5.f, 0.f)[Button(TEXT("Equip"), [this]() { if (UBSProfile* Q = UBSProfile::Get(Owner.Get())) { Q->Equip(Won); Owner->SendWorn(); } Over->SetContent(SNullWidget::NullWidget); Won.Empty(); Go(Store); }, true, 200.f)]
				+ SHorizontalBox::Slot().AutoWidth().Padding(5.f, 0.f)[SNew(SBox).IsEnabled(P->Coins >= 100)[Button(TEXT("Open another  100"), [this]() { OpenCase(); }, false, 250.f)]]
				+ SHorizontalBox::Slot().AutoWidth().Padding(5.f, 0.f)[Button(TEXT("Close"), [this]() { Over->SetContent(SNullWidget::NullWidget); Won.Empty(); Go(Store); }, false, 160.f)]
			]
		]);
}

void SBSMenu::Tick(const FGeometry& G, const double Now, const float Dt)
{
	SCompoundWidget::Tick(G, Now, Dt);
	if (Tab == Market && Owner.IsValid() && Owner->MarketN != MarketSeen)
	{
		Go(Market);
	}
	if (Won.IsEmpty())
	{
		return;
	}
	ShowT += FMath::Min(Dt, 0.05f);
	// the sounds, in order
	struct FCue { float At; FString Snd; };
	TArray<FCue> L = { { 0.42f, TEXT("case_thud") }, { 1.05f, TEXT("case_latch1") }, { 1.36f, TEXT("case_latch2") }, { 1.62f, TEXT("case_creak") } };
	float T = 2.05f;
	int32 At = -1;
	for (int32 I = 0; I <= WonRank; ++I)
	{
		L.Add({ T, FString::Printf(TEXT("case_step%d"), I + 1) });
		At = ShowT >= T ? I : At;
		T += 0.66f + I * 0.17f;
	}
	static const TCHAR* End[] = { TEXT("case_blue"), TEXT("case_purple"), TEXT("case_pink"), TEXT("case_red"), TEXT("case_gold") };
	L.Add({ EndT, End[WonRank] });
	Climb = At;
	while (Cue < L.Num() && L[Cue].At <= ShowT)
	{
		if (UBSAssets* As = UBSAssets::Get(Owner.Get()))
		{
			As->Play(Owner.Get(), L[Cue].Snd, FVector::ZeroVector, 0.8f, true);
		}
		++Cue;
	}
}

// ---------------------------------------------------------------- challenges, profile, settings

SBSMenu::W SBSMenu::PageChallenges()
{
	UBSProfile* P = UBSProfile::Get(Owner.Get());
	TSharedRef<SWrapBox> Grid = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(12.f, 12.f));
	for (const FBSChallenge& C : UBSProfile::Challenges())
	{
		const int32 N = P ? FMath::Min(P->Done(C), C.Goal) : 0;
		const FBSSkin* S = UBSProfile::Find(C.Skin);
		Grid->AddSlot()
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Card(C.Skin, S ? S->Name : C.Name, FString::Printf(TEXT("%d / %d"), N, C.Goal), FLinearColor(1.f, 1.f, 1.f, 0.08f), N >= C.Goal, N >= C.Goal ? 1.f : 0.5f, []() {}, 290.f)]
			+ SVerticalBox::Slot().AutoHeight()
			[
				Panel(SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)[Label(C.How, 17.f, Dim, false)]
					+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).WidthOverride(270.f).HeightOverride(4.f)[SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(FMath::Max(0.001f, float(N) / C.Goal))[SNew(SImage).Image(White()).ColorAndOpacity(Sand)]
						+ SHorizontalBox::Slot().FillWidth(FMath::Max(0.001f, 1.f - float(N) / C.Goal))[SNew(SImage).Image(White()).ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.08f))]]], 10.f)
			]
		];
	}
	return SNew(SBox).WidthOverride(1240.f)[SNew(SScrollBox) + SScrollBox::Slot()[Grid]];
}

/** What everyone here has put up for sale, and your own finishes to add. */
SBSMenu::W SBSMenu::PageMarket()
{
	UBSProfile* P = UBSProfile::Get(Owner.Get());
	TSharedRef<SVerticalBox> Col = SNew(SVerticalBox);
	if (!P || !Owner.IsValid())
	{
		return Col;
	}
	MarketSeen = Owner->MarketN;
	TSharedRef<SWrapBox> Shop = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(10.f, 10.f));
	for (const FBSListing& L : Owner->Market)
	{
		const FBSSkin* S = UBSProfile::Find(L.Skin);
		if (!S)
		{
			continue;
		}
		const bool bOwn = L.Seller == P->Pid, bCan = bOwn || P->Coins >= L.Price;
		Shop->AddSlot()
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Card(S->Id, S->Name, bOwn ? TEXT("Yours") : L.Name, UBSProfile::RarityColour(S->Rarity), false, 1.f, []() {}, 232.f)]
			+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(38.f).IsEnabled(bCan)[Button(bOwn ? FString::Printf(TEXT("Take back  (%d)"), L.Price) : FString::Printf(TEXT("Buy  %d"), L.Price), [this, Id = L.Id]() { if (Owner.IsValid()) { Owner->ServerBuy(Id); } }, bCan && !bOwn, 232.f)]]
		];
	}
	if (!Owner->Market.Num())
	{
		Shop->AddSlot()[Label(TEXT("Nothing for sale yet."), 24.f, Dim)];
	}
	TSharedRef<SWrapBox> Mine = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(10.f, 10.f));
	for (const FBSOwned& O : P->Items)
	{
		const FBSSkin* S = UBSProfile::Find(O.Skin);
		if (S && S->Rarity != TEXT("ch"))
		{
			Mine->AddSlot()[Card(S->Id, S->Name, FString(), UBSProfile::RarityColour(S->Rarity), Selling == O.Uid, 1.f, [this, Uid = O.Uid, Sk = O.Skin]() { Selling = Uid; Asking = FMath::Max(10.f, UBSProfile::SellPrice(Sk) * 2.f); Go(Market); }, 180.f)];
		}
	}
	Col->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)[Label(TEXT("For sale"), 30.f, Ink)];
	Col->AddSlot().FillHeight(1.2f)[SNew(SScrollBox) + SScrollBox::Slot()[Shop]];
	Col->AddSlot().AutoHeight().Padding(0.f, 14.f, 0.f, 12.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 30.f, 0.f)[Label(TEXT("Yours"), 30.f, Ink)]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 20.f, 0.f)[SNew(SBox).Visibility(Selling.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible)[Slide(TEXT("Price"), [this]() { return Asking; }, [this](float V) { Asking = FMath::RoundToFloat(V / 5.f) * 5.f; }, 5.f, 3000.f)]]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).Visibility(Selling.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible)[Button(TEXT("Put up for sale"), [this]()
		{
			UBSProfile* Q = UBSProfile::Get(Owner.Get());
			const int32 I = Q ? Q->Items.IndexOfByPredicate([this](const FBSOwned& X) { return X.Uid == Selling; }) : INDEX_NONE;
			if (I != INDEX_NONE)
			{
				// it leaves the locker first; the host holds it until somebody takes it
				const FString Sk = Q->Items[I].Skin;
				Q->Items.RemoveAt(I);
				const FBSSkin* S = UBSProfile::Find(Sk);
				if (S && Q->Worn(S->Weapon) == Sk && !Q->Items.ContainsByPredicate([&Sk](const FBSOwned& X) { return X.Skin == Sk; }))
				{
					Q->Equipped.Remove(S->Weapon);
				}
				Q->Save();
				Owner->ServerSell(Sk, FMath::RoundToInt32(Asking));
				Owner->SendWorn();
			}
			Selling.Empty();
			Go(Market);
		}, true, 220.f)]]
	];
	Col->AddSlot().FillHeight(1.f)[SNew(SScrollBox) + SScrollBox::Slot()[Mine]];
	return SNew(SBox).WidthOverride(1230.f)[Col];
}

SBSMenu::W SBSMenu::PageProfile()
{
	UBSProfile* P = UBSProfile::Get(Owner.Get());
	if (!P)
	{
		return SNew(SSpacer);
	}
	FLinearColor Col;
	float Part = 0.f;
	const FString Rank = UBSProfile::RankName(P->Mmr, P->Placed(), &Col, &Part);
	FString First, Rest;
	const FString Badge = TEXT("rank_") + (Rank.Split(TEXT(" "), &First, &Rest) ? First : Rank).ToLower();
	auto Stat = [this](const FString& K, const FString& V) { return SNew(SBox).WidthOverride(190.f)[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Label(V, 40.f, Ink)] + SVerticalBox::Slot().AutoHeight()[Label(K, 18.f, Dim, false)]]; };
	return SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Panel(SNew(SBox).WidthOverride(820.f)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 26.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(200.f).HeightOverride(200.f)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SNew(SImage).Image(Picture(Badge))]]]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(30.f, 0.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)
				[
					SNew(SBox).HeightOverride(46.f)
					[
						SNew(SEditableTextBox).Text(FText::FromString(P->Name)).HintText(FText::FromString(TEXT("Your name"))).Font(Font(26.f))
						.OnTextCommitted_Lambda([this](const FText& T, ETextCommit::Type) { if (UBSProfile* Q = UBSProfile::Get(Owner.Get())) { Q->Name = T.ToString().TrimStartAndEnd().Left(16); Q->Save(); Owner->SendWorn(); } })
					]
				]
				+ SVerticalBox::Slot().AutoHeight()[Label(P->Placed() ? FString::Printf(TEXT("%s   %d"), *Rank, P->Mmr) : FString::Printf(TEXT("Unranked   %d of 5"), P->Played), 34.f, Col)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)[SNew(SBox).HeightOverride(6.f)[SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(FMath::Max(0.001f, Part))[SNew(SImage).Image(White()).ColorAndOpacity(Col)]
					+ SHorizontalBox::Slot().FillWidth(FMath::Max(0.001f, 1.f - Part))[SNew(SImage).Image(White()).ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.08f))]]]
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Stat(TEXT("Matches"), FString::FromInt(P->Played))]
			+ SHorizontalBox::Slot().AutoWidth()[Stat(TEXT("Wins"), FString::FromInt(P->Wins))]
			+ SHorizontalBox::Slot().AutoWidth()[Stat(TEXT("Kills"), FString::FromInt(P->Kills))]
			+ SHorizontalBox::Slot().AutoWidth()[Stat(TEXT("Peak"), FString::FromInt(P->Peak))]
		]
	], 34.f)];
}

SBSMenu::W SBSMenu::PageSettings()
{
	UGameUserSettings* Gs = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	auto Mouse = [this](float ABSPlayerController::* M) { return [this, M]() { return Owner.IsValid() ? Owner.Get()->*M : 1.f; }; };
	auto SetTo = [this](float ABSPlayerController::* M) { return [this, M](float V) { if (Owner.IsValid()) { Owner.Get()->*M = V; } }; };
	return SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Panel(SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 50.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Slide(TEXT("Mouse"), Mouse(&ABSPlayerController::Sens), SetTo(&ABSPlayerController::Sens), 0.05f, 4.f)]
			+ SVerticalBox::Slot().AutoHeight()[Slide(TEXT("Mouse in a scope"), Mouse(&ABSPlayerController::ScopeSens), SetTo(&ABSPlayerController::ScopeSens), 0.1f, 2.f)]
			+ SVerticalBox::Slot().AutoHeight()[Slide(TEXT("Volume"), [this]() { const UBSAssets* X = UBSAssets::Get(Owner.Get()); return X ? X->Loudness : 1.f; }, [this](float V) { if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->SetVolume(V); } }, 0.f, 1.f)]
			+ SVerticalBox::Slot().AutoHeight()[Slide(TEXT("Ambience"), [this]() { const UBSAssets* X = UBSAssets::Get(Owner.Get()); return X ? X->Ambience : 1.f; }, [this](float V) { if (UBSAssets* X = UBSAssets::Get(Owner.Get())) { X->Ambience = V; } }, 0.f, 1.f)]
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Choice(TEXT("Window"), { TEXT("Full screen"), TEXT("Window") }, [Gs]() { return Gs && Gs->GetFullscreenMode() == EWindowMode::Windowed ? 1 : 0; }, [Gs](int32 V) { if (Gs) { Gs->SetFullscreenMode(V ? EWindowMode::Windowed : EWindowMode::WindowedFullscreen); Gs->SetScreenResolution(V ? FIntPoint(1600, 900) : Gs->GetDesktopResolution()); Gs->ApplySettings(false); } })]
			+ SVerticalBox::Slot().AutoHeight()[Choice(TEXT("Graphics"), { TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Epic") }, [Gs]() { return Gs ? FMath::Clamp(Gs->GetOverallScalabilityLevel() < 0 ? 3 : Gs->GetOverallScalabilityLevel(), 0, 3) : 3; }, [Gs](int32 V) { if (Gs) { Gs->SetOverallScalabilityLevel(V); Gs->ApplySettings(false); } })]
			+ SVerticalBox::Slot().AutoHeight()[Choice(TEXT("Sharpness"), { TEXT("50%"), TEXT("67%"), TEXT("80%"), TEXT("100%") }, [Gs]() { const float R = Gs ? Gs->GetResolutionScaleNormalized() * 100.f : 67.f; return R < 58.f ? 0 : R < 74.f ? 1 : R < 90.f ? 2 : 3; }, [Gs](int32 V) { static const float K[] = { 0.5f, 0.67f, 0.8f, 1.f }; if (Gs) { Gs->SetResolutionScaleNormalized(K[V]); Gs->ApplySettings(false); } })]
			+ SVerticalBox::Slot().AutoHeight()[Choice(TEXT("V-Sync"), { TEXT("Off"), TEXT("On") }, [Gs]() { return Gs && Gs->IsVSyncEnabled() ? 1 : 0; }, [Gs](int32 V) { if (Gs) { Gs->SetVSyncEnabled(V == 1); Gs->ApplySettings(false); } })]
		], 34.f)];
}

// ---------------------------------------------------------------- starting and joining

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
			GConfig->SetString(TEXT("BlockStrike"), TEXT("Map"), *X->MapId, GGameUserSettingsIni);
			GConfig->SetBool(TEXT("BlockStrike"), TEXT("Deathmatch"), X->bDeathmatch, GGameUserSettingsIni);
			GConfig->SetInt(TEXT("BlockStrike"), TEXT("Level"), X->Level, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
			UGameplayStatics::OpenLevel(Who.Get(), TEXT("/Game/BS/Maps/Arena"), true, TEXT("bsmap=") + X->MapId + (X->bDeathmatch ? TEXT("?bsmode=dm") : TEXT("")) + FString::Printf(TEXT("?bslevel=%d"), X->Level) + (bHost ? TEXT("?listen") : TEXT("")));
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

