#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Widgets/SCompoundWidget.h"

class ABSPlayerController;
class SBox;
class SEditableTextBox;
struct FSlateBrush;

/** The menu, laid out like the browser game's: a plain list on the left, the chosen map behind it all, one bar along the foot to start a match. */
class SBSMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBSMenu) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ABSPlayerController>, Owner)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);
	virtual bool SupportsKeyboardFocus() const override { return true; }
	/** For the test pictures: "case:<finish>", "store:<case>", "look:<finish>", "market". Nothing is bought or saved. */
	/** For the pictures: how far the opening of a case has got, and when its lid flies up. */
	float CaseT() const { return ShowT; }
	float CaseEnd() const { return EndT; }
	void Test(const FString& What);
	virtual void Tick(const FGeometry& G, const double Now, const float Dt) override;
	/** Escape: closes whatever is open on top. False when there was nothing. */
	bool Back();
	/** The page again, because what it shows has changed. */
	void Redo() { Go(Tab); }

private:
	enum ETab { Play, Loadout, Store, Challenges, Profile, Settings, Market, Online, Ranked };
	typedef TSharedRef<SWidget> W;
	/** What stands on a card. */
	struct FItem
	{
		FString Pic, Kicker, Name, Badge, Note;
		FLinearColor Tint = FLinearColor(0.15f, 0.15f, 0.13f);
		bool bOn = false;
		float Dim = 1.f, High = 100.f;
	};
	void Go(int32 Tab);
	void Shut();
	W Top();
	void Banner(struct FBSPen& P) const;
	W Code();
	FString Word() const;
	W PagePlay();
	W People();
	bool Guest() const;
	W PageOnline();
	W PageLoadout();
	W PageStore();
	W PageChallenges();
	W PageProfile();
	W PageRanked();
	/** Choosing the picture beside your name. */
	void Pictures();
	/** How a match went: where people died, the rounds, and how it ran for everybody. */
	void Report(const struct FBSReport& R);
	/** Plays a recorded match. */
	void Watch(const FString& File, const FString& Map);
	void Upload();
	FString FaceWord;
	const FSlateBrush* MyFace() const;
	/** Four places for stickers on the chosen gun, and the one being filled, or -1. */
	W Places();
	W SpareKey();
	bool bSure = false;
	void SkipCase();
	int32 Place = -1;
	/** A price or a sum with the ember beside it. */
	W Money(const FString& Before, int32 Sum, float Size = 20.f);
	W PageSettings();
	W PageMarket();
	W SetControls();
	W SetAudio();
	W SetVideo();
	W SetCross();
	W SetAbout();
	W History();
	W RunsList();
	void Inspect(const FString& Id, int32 Item = -1);

	W Say(const FString& Text, const FSlateFontInfo& F, const FLinearColor& C);
	W Wrap(const FString& Text, const FSlateFontInfo& F, const FLinearColor& C);
	W Head(const FString& Text, W Side);
	W Small(const FString& Text);
	/** Width 0 takes all there is. */
	W Button(const FString& Text, TFunction<void()> Do, bool bStrong = false, float Width = 220.f, float High = 50.f);
	W Slide(const FString& Text, TFunction<float()> Get, TFunction<void(float)> Set, float Min, float Max);
	W Choice(const FString& Text, TArray<FString> Names, TFunction<int32()> Get, TFunction<void(int32)> Set);
	W Grid(const TArray<W>& Cells, int32 Cols, float Gap);
	W Item(const FItem& T, TFunction<void()> Do);
	W Bar(float Part, const FLinearColor& C, float High);
	W Ticks(const FString& Case);
	TArray<FString> Inside(const FString& Case) const;
	int32 OwnedOf(const TArray<FString>& L) const;
	const FSlateBrush* Picture(const FString& Name) const;
	void Click(const TCHAR* Sound = TEXT("ui_click")) const;

	void Start(bool bHost);
	void Join();
	/** Into the lobby with this code, out of whatever is open here. */
	void JoinCode(const FString& Where);
	void FillFriends();
	void OpenTalk(const FString& Key);
	void FillTalk();
	void AskDrop(const FString& Key, const FString& Name);
	W News_();
	TSharedPtr<SBox> FriendBox, TalkBox;
	TSharedPtr<class SScrollBox> Lines_;
	TSharedPtr<SEditableTextBox> Write, FriendCode_;
	FString TalkTo, LinesFor, FriendWord;
	int32 FriendSeen = 0;
	bool bRefocus = false;
	void FindMyAddress();
	void OpenCase(const FString& Pretend = FString());

	TWeakObjectPtr<ABSPlayerController> Owner;
	TSharedPtr<SEditableTextBox> Address;
	TSharedPtr<SBox> Page;
	TSharedPtr<SBox> Over;
	int32 Tab = Play;
	/** Which page of the settings. */
	int32 Sub = 0;
	FString Slot = TEXT("ak"), Case, CaseWas;
	/** The finish on the case page whose knives are laid out. */
	FString Fam;
	bool bMaps = false, bOver = false;
	/** The side whose knife is being chosen: 0 T, 1 CT. */
	int32 KnifeSide = 1;
	/** Since the page and the overlay came up; how far the map has stepped back; the coins as they are being counted. */
	TSharedPtr<SBox> Bar_;
	/** Into a match: since the press on PLAY, or -1. How much of the menu has come up after the opening. */
	float CutT = -1.f, TimeT = 0.f, Risen = 1.f;
	bool bCut = false;
	float PageT = 0.f, OverT = 0.f, Veil = 0.f, Purse = -1.f;
	/** The finish about to be put on the market, and its price. */
	FString Selling;
	float Asking = 100.f;
	int32 MarketSeen = 0;
	/** Opening a case: what was won, how far the show has got, and the light climbing through the rarities. */
	FString Won;
	float ShowT = 0.f, EndT = 0.f, StepT = 9.f, HoldT = 0.f;
	int32 Climb = -1, WonRank = 0;
	int32 Cue = 0;
};

/** The line for writing to a friend in the middle of a match. */
TSharedRef<SWidget> BSQuickTalk(class ABSPlayerController* Pc, TFunction<void()> Close, TSharedPtr<SWidget>& Focus, bool bTeam = false);
