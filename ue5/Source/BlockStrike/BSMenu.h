#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class ABSPlayerController;
class SEditableTextBox;

/** The menu: play, host, join, quit. */
class SBSMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBSMenu) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ABSPlayerController>, Owner)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);
	virtual bool SupportsKeyboardFocus() const override { return true; }

private:
	TSharedRef<SWidget> Item(const FText& Label, TFunction<void()> Do);
	TSharedRef<SWidget> Slide(const FText& Label, TFunction<float&(ABSPlayerController&)> Value, float Min, float Max);
	void Start(bool bHost);
	void Join();
	void FindMyAddress();
	TWeakObjectPtr<ABSPlayerController> Owner;
	TSharedPtr<SEditableTextBox> Address;
};
