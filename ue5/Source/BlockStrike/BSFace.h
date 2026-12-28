#pragma once

#include "CoreMinimal.h"

class UTexture2D;

/** Pictures of players: chosen from the PC, cut square, made small, and sent to the others in the match. */
namespace BSFace
{
	/** Where this player's own picture is kept. */
	FString File();
	/** Asks for a picture. True: Jpeg holds it, 128 across. Problem says why not; empty when he only changed his mind. */
	bool Choose(TArray<uint8>& Jpeg, FString& Problem);
	/** The same from a file that is known. */
	bool Make(const FString& Path, TArray<uint8>& Jpeg, FString& Problem);
	/** Anything a stranger might send is looked at first: small, a jpeg, no more than 256 across. Null otherwise. */
	UTexture2D* Decode(const TArray<uint8>& Jpeg);
	constexpr int32 Most = 7600;
	/** Four bytes to a number: a list that is sent to others may only be so many entries long. */
	TArray<uint32> Pack(const TArray<uint8>& B);
	TArray<uint8> Unpack(const TArray<uint32>& P);
}
