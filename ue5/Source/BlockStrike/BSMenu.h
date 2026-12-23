#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class ABSPlayerController;
class SBox;
class SEditableTextBox;
struct FSlateBrush;

/** The menu. Tabs on the left, one page at a time on the right, the chosen map behind it all. */
class SBSMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBSMenu) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ABSPlayerController>, Owner)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);
	virtual bool SupportsKeyboardFocus() const override { return true; }
	/** For the test pictures: "case:<finish>", "store:<case>", "look:<finish>", "market". Nothing is bought or saved. */
	void Test(const FString& What);
	virtual void Tick(const FGeometry& G, const double Now, const float Dt) override;

private:
	enum ETab { Play, Loadout, Store, Challenges, Profile, Settings, Market };
	typedef TSharedRef<SWidget> W;
	void Go(int32 Tab);
	W PagePlay();
	W PageLoadout();
	W PageStore();
	W PageChallenges();
	W PageProfile();
	W PageSettings();
	W PageMarket();
	W SetControls();
	W SetAudio();
	W SetVideo();
	W SetCross();
	W SetAbout();
	W History();
	W RunsList();
	void Inspect(const FString& Id);
	W Button(const FString& Text, TFunction<void()> Do, bool bStrong = false, float Width = 220.f);
	W Label(const FString& Text, float Px, const FLinearColor& C, bool bBold = true);
	W Slide(const FString& Text, TFunction<float()> Get, TFunction<void(float)> Set, float Min, float Max);
	W Choice(const FString& Text, TArray<FString> Names, TFunction<int32()> Get, TFunction<void(int32)> Set, float Width = 460.f);
	/** A picture card. Line is the colour along its foot. */
	W Card(const FString& Picture, const FString& Title, const FString& Small, const FLinearColor& Line, bool bOn, float Dim, TFunction<void()> Do, float Width = 220.f);
	W Panel(W Inside, float Pad = 14.f, float Alpha = 0.72f);
	const FSlateBrush* Picture(const FString& Name) const;
	void Click(const TCHAR* Sound = TEXT("ui_click")) const;

	void Start(bool bHost);
	void Join();
	void FindMyAddress();
	void OpenCase(const FString& Pretend = FString());

	TWeakObjectPtr<ABSPlayerController> Owner;
	TSharedPtr<SEditableTextBox> Address;
	TSharedPtr<SBox> Page;
	TSharedPtr<SBox> Over;
	int32 Tab = Play;
	/** Which page of the settings. */
	int32 Sub = 0;
	FString Slot = TEXT("ak"), Case;
	/** The finish about to be put on the market, and its price. */
	FString Selling;
	float Asking = 100.f;
	int32 MarketSeen = 0;
	/** Opening a case: what was won, how far the show has got, and the light climbing through the rarities. */
	FString Won;
	float ShowT = 0.f, EndT = 0.f;
	int32 Climb = -1, WonRank = 0;
	int32 Cue = 0;
};
