#include "BSIntro.h"
#include "BSAssets.h"
#include "BSGame.h"
#include "BSProfile.h"
#include "BSWorld.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Kismet/GameplayStatics.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Sound/SoundWave.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"

class SBSIntro : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBSIntro) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ABSPlayerController>, Owner)
		SLATE_ARGUMENT(bool, Short)
	SLATE_END_ARGS()

	void Construct(const FArguments& A)
	{
		Owner = A._Owner;
		bShort = A._Short;
		SetCanTick(true);
		SetCursor(EMouseCursor::None);
		Brush.DrawAs = ESlateBrushDrawType::Image;
		Brush.ImageSize = FVector2D(1920.f, 1080.f);
		ChildSlot
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox")).BorderBackgroundColor(FLinearColor(FColor(5, 6, 7)))]
			+ SOverlay::Slot()[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SAssignNew(Picture, SImage).Image(&Brush).Visibility(EVisibility::Hidden)]]
		];
	}

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent& E) override { Skip(); return FReply::Handled(); }
	virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override { Skip(); return FReply::Handled(); }

	virtual void Tick(const FGeometry&, const double, const float Dt) override
	{
		if (bOver) { return; }
		if (!HasKeyboardFocus()) { FSlateApplication::Get().SetKeyboardFocus(AsShared(), EFocusCause::SetDirectly); }
		ABSPlayerController* Pc = Owner.Get();
		UBSAssets* As = UBSAssets::Get(Pc);
		if (!Pc || !As) { return; }
		T += FMath::Min(Dt, 0.1f);
		if (!Player.IsValid())
		{
			// the menu's map is built first; a film that stutters is worse than a second of black
			const ABSGameState* Gs = Pc->GetWorld()->GetGameState<ABSGameState>();
			if (T < 0.6f || !Gs || !Gs->Map().IsValid()) { return; }
			if (Dt > 0.05f && T < 4.f) { return; }
			Player = TStrongObjectPtr<UMediaPlayer>(NewObject<UMediaPlayer>());
			Player->PlayOnOpen = true;
			Film = TStrongObjectPtr<UMediaTexture>(NewObject<UMediaTexture>());
			Film->AutoClear = true;
			Film->ClearColor = FLinearColor::Black;
			Film->SetMediaPlayer(Player.Get());
			Film->UpdateResource();
			Brush.SetResourceObject(Film.Get());
			const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Movies") / (bShort ? TEXT("intro_short.mp4") : TEXT("intro.mp4")));
			bBad = !FPaths::FileExists(File) || !Player->OpenFile(File);
			T = 0.f;
			return;
		}
		if (!bSound)
		{
			if (Player->IsPlaying() && Player->GetTime().GetTotalMilliseconds() > 0.0)
			{
				bSound = true;
				T = 0.f;
				Picture->SetVisibility(EVisibility::HitTestInvisible);
				if (USoundWave* W = LoadObject<USoundWave>(nullptr, bShort ? TEXT("/Game/BS/Sounds/ui_opening_short_0.ui_opening_short_0") : TEXT("/Game/BS/Sounds/ui_opening_0.ui_opening_0")))
				{
					Sound = UGameplayStatics::SpawnSound2D(Pc, W, As->Kinds[5] * FMath::Sqrt(As->Kinds[5]), 1.f, 0.f, nullptr, false, true);
				}
				UE_LOG(LogTemp, Display, TEXT("Block Strike: opening plays, %.2f s"), Player->GetDuration().GetTotalSeconds());
			}
			else if (bBad || T > 3.f)
			{
				UE_LOG(LogTemp, Warning, TEXT("Block Strike: opening could not play"));
				End();
			}
			return;
		}
		const double Left = Player->GetDuration().GetTotalSeconds() - Player->GetTime().GetTotalSeconds();
		// the last half second stands still on the name: the map behind wakes up under it
		if (Left < 0.55 && GEngine && GEngine->GameViewport) { GEngine->GameViewport->bDisableWorldRendering = false; }
		if (Left < 0.03 || T > Player->GetDuration().GetTotalSeconds() + 0.2 || (T > 0.5f && !Player->IsPlaying())) { End(); }
	}

private:
	void Skip()
	{
		if (T < 0.15f && !bSound) { return; }
		if (UAudioComponent* C = Sound.Get()) { C->FadeOut(0.25f, 0.f); }
		End();
	}
	void End()
	{
		if (bOver) { return; }
		bOver = true;
		TSharedRef<SWidget> Keep = AsShared();
		if (Player.IsValid()) { Player->Close(); }
		if (GEngine && GEngine->GameViewport)
		{
			GEngine->GameViewport->bDisableWorldRendering = false;
			GEngine->GameViewport->RemoveViewportWidgetContent(Keep);
		}
		ABSPlayerController* Pc = Owner.Get();
		if (UBSAssets* As = UBSAssets::Get(Pc))
		{
			As->bIntroOn = false;
			As->RevealT = 0.f;
			As->Play(Pc, TEXT("ui_cut"), FVector::ZeroVector, 0.5f, true);
		}
	}

	TWeakObjectPtr<ABSPlayerController> Owner;
	TStrongObjectPtr<UMediaPlayer> Player;
	TStrongObjectPtr<UMediaTexture> Film;
	TWeakObjectPtr<UAudioComponent> Sound;
	TSharedPtr<SImage> Picture;
	FSlateBrush Brush;
	float T = 0.f;
	bool bShort = false, bSound = false, bBad = false, bOver = false;
};

// the last part is the film's number: a new film is shown in full even if the old one ran today
FString BSIntro::Today() { return FDateTime::Now().ToString(TEXT("%Y-%m-%d")) + TEXT(" film 2"); }

void BSIntro::Begin(ABSPlayerController* For)
{
	UBSAssets* As = UBSAssets::Get(For);
	if (!As || As->bIntroDone || !GEngine || !GEngine->GameViewport) { return; }
	As->bIntroDone = true;
	FString Seen;
	GConfig->GetInt(TEXT("BlockStrike"), TEXT("Intro"), As->Intro, BSSave::Ini());
	GConfig->GetString(TEXT("BlockStrike"), TEXT("OpeningSeen"), Seen, BSSave::Ini());
	const bool bShort = As->Intro == 0 || (As->Intro == 1 && Seen == Today() && !FParse::Param(FCommandLine::Get(), TEXT("BSIntroFull")));
	// a test run doesn't use up the owner's film for today
	if (!FParse::Param(FCommandLine::Get(), TEXT("BSShots")))
	{
		GConfig->SetString(TEXT("BlockStrike"), TEXT("OpeningSeen"), *Today(), BSSave::Ini());
		GConfig->Flush(false, BSSave::Ini());
	}
	As->bIntroOn = true;
	As->RevealT = 0.f;
	GEngine->GameViewport->bDisableWorldRendering = true;
	GEngine->GameViewport->AddViewportWidgetContent(SNew(SBSIntro).Owner(TWeakObjectPtr<ABSPlayerController>(For)).Short(bShort), 200);
}
