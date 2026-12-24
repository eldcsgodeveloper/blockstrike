#pragma once

#include "CoreMinimal.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"
#include "Misc/Paths.h"

/** The game's letters: Barlow, as in the browser game. B is plain, C is narrow, the number is how heavy. */
namespace BSFont
{
	enum EFace { B4, B5, B6, C5, C6, C7 };

	/** Px is the size in pixels on a 1080-line screen; Spread is extra room between letters in thousandths. */
	inline FSlateFontInfo Get(float Px, EFace Face = C6, int32 Spread = 0)
	{
		static const TCHAR* Names[] = { TEXT("B4"), TEXT("B5"), TEXT("B6"), TEXT("C5"), TEXT("C6"), TEXT("C7") };
		static TSharedPtr<FStandaloneCompositeFont> Font;
		if (!Font.IsValid())
		{
			static const TCHAR* Files[] = { TEXT("Barlow_400Regular"), TEXT("Barlow_500Medium"), TEXT("Barlow_600SemiBold"), TEXT("BarlowCondensed_500Medium"), TEXT("BarlowCondensed_600SemiBold"), TEXT("BarlowCondensed_700Bold") };
			Font = MakeShared<FStandaloneCompositeFont>();
			for (int32 I = 0; I < UE_ARRAY_COUNT(Files); ++I)
			{
				Font->DefaultTypeface.AppendFont(FName(Names[I]), FPaths::ProjectContentDir() / TEXT("Data/Fonts") / Files[I] + TEXT(".ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
			}
			// names of friends may hold letters that Barlow doesn't have
			Font->FallbackTypeface.Typeface.AppendFont(TEXT("Regular"), FPaths::EngineContentDir() / TEXT("Slate/Fonts/Roboto-Regular.ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
		}
		FSlateFontInfo F(Font, FMath::Max(4.f, Px * 0.75f), FName(Names[Face]));
		F.LetterSpacing = Spread;
		return F;
	}
}
