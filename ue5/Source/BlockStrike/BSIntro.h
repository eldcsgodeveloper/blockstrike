#pragma once

#include "CoreMinimal.h"

class ABSPlayerController;

/** The opening film. It plays over the menu while that gets ready behind it; any key ends it. */
namespace BSIntro
{
	/** Starts it if it is due. */
	void Begin(ABSPlayerController* For);
	/** The short one from now on today. */
	FString Today();
}
