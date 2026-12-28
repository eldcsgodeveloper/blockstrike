#include "BSFace.h"
#include "BSProfile.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "Widgets/SWindow.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include <commdlg.h>
#include "Windows/HideWindowsPlatformTypes.h"
#pragma comment(lib, "Comdlg32.lib")
#endif

static IImageWrapperModule& Wrap() { return FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper")); }

FString BSFace::File() { return BSSave::Folder() / TEXT("Picture.jpg"); }

bool BSFace::Make(const FString& Path, TArray<uint8>& Jpeg, FString& Problem)
{
	const int64 Size = IFileManager::Get().FileSize(*Path);
	TArray<uint8> In;
	if (Size <= 0 || Size > 40 * 1024 * 1024 || !FFileHelper::LoadFileToArray(In, *Path)) { Problem = TEXT("That picture can't be opened."); return false; }
	const EImageFormat Kind = Wrap().DetectImageFormat(In.GetData(), In.Num());
	const TSharedPtr<IImageWrapper> W = Kind == EImageFormat::JPEG || Kind == EImageFormat::PNG || Kind == EImageFormat::BMP ? Wrap().CreateImageWrapper(Kind) : nullptr;
	TArray64<uint8> Raw;
	if (!W.IsValid() || !W->SetCompressed(In.GetData(), In.Num()) || W->GetWidth() < 8 || W->GetHeight() < 8 || W->GetWidth() > 16384 || W->GetHeight() > 16384 || !W->GetRaw(ERGBFormat::BGRA, 8, Raw)) { Problem = TEXT("Choose a JPG or PNG picture."); return false; }
	// the middle square, each new pixel the mean of all it covers; what was see-through becomes the dark of the menu
	constexpr int32 N = 128;
	const int32 Wd = W->GetWidth(), Ht = W->GetHeight(), Sq = FMath::Min(Wd, Ht), X0 = (Wd - Sq) / 2, Y0 = (Ht - Sq) / 3;
	TArray<uint8> Out;
	Out.SetNumUninitialized(N * N * 4);
	for (int32 Y = 0; Y < N; ++Y)
	{
		for (int32 X = 0; X < N; ++X)
		{
			const int32 Ax = X0 + int32(int64(X) * Sq / N), Bx = FMath::Max(Ax + 1, X0 + int32(int64(X + 1) * Sq / N)), Ay = Y0 + int32(int64(Y) * Sq / N), By = FMath::Max(Ay + 1, Y0 + int32(int64(Y + 1) * Sq / N));
			int64 S[4] = { 0, 0, 0, 0 };
			int32 C = 0;
			for (int32 Yy = Ay; Yy < FMath::Min(By, Ht); ++Yy) { for (int32 Xx = Ax; Xx < FMath::Min(Bx, Wd); ++Xx) { const uint8* P = &Raw[(int64(Yy) * Wd + Xx) * 4]; const int32 A = P[3]; S[0] += (P[0] * A + 20 * (255 - A)) / 255; S[1] += (P[1] * A + 18 * (255 - A)) / 255; S[2] += (P[2] * A + 17 * (255 - A)) / 255; ++C; } }
			uint8* Q = &Out[(Y * N + X) * 4];
			for (int32 I = 0; I < 3; ++I) { Q[I] = uint8(S[I] / FMath::Max(1, C)); }
			Q[3] = 255;
		}
	}
	for (const int32 Good : { 86, 74, 60, 45, 30 })
	{
		const TSharedPtr<IImageWrapper> J = Wrap().CreateImageWrapper(EImageFormat::JPEG);
		if (!J.IsValid() || !J->SetRaw(Out.GetData(), Out.Num(), N, N, ERGBFormat::BGRA, 8)) { break; }
		const TArray64<uint8> Small = J->GetCompressed(Good);
		if (Small.Num() > 0 && Small.Num() <= Most) { Jpeg = TArray<uint8>(Small.GetData(), int32(Small.Num())); return true; }
	}
	Problem = TEXT("That picture could not be used.");
	return false;
}

bool BSFace::Choose(TArray<uint8>& Jpeg, FString& Problem)
{
	Problem.Empty();
#if PLATFORM_WINDOWS
	WCHAR Name[1024] = { 0 };
	OPENFILENAMEW O;
	FMemory::Memzero(O);
	O.lStructSize = sizeof(O);
	const TSharedPtr<SWindow> Win = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWindow() : nullptr;
	O.hwndOwner = Win.IsValid() && Win->GetNativeWindow().IsValid() ? HWND(Win->GetNativeWindow()->GetOSWindowHandle()) : nullptr;
	O.lpstrFilter = L"Pictures\0*.jpg;*.jpeg;*.png;*.bmp\0";
	O.lpstrFile = Name;
	O.nMaxFile = UE_ARRAY_COUNT(Name);
	O.lpstrTitle = L"Choose a picture";
	O.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY;
	if (!GetOpenFileNameW(&O)) { return false; }
	return Make(FString(Name), Jpeg, Problem);
#else
	return false;
#endif
}

UTexture2D* BSFace::Decode(const TArray<uint8>& B)
{
	if (B.Num() < 100 || B.Num() > Most || B[0] != 0xFF || B[1] != 0xD8) { return nullptr; }
	const TSharedPtr<IImageWrapper> W = Wrap().CreateImageWrapper(EImageFormat::JPEG);
	TArray64<uint8> Raw;
	if (!W.IsValid() || !W->SetCompressed(B.GetData(), B.Num()) || W->GetWidth() < 8 || W->GetHeight() < 8 || W->GetWidth() > 256 || W->GetHeight() > 256 || !W->GetRaw(ERGBFormat::BGRA, 8, Raw)) { return nullptr; }
	const int32 Wd = W->GetWidth(), Ht = W->GetHeight();
	if (Raw.Num() < int64(Wd) * Ht * 4) { return nullptr; }
	UTexture2D* T = UTexture2D::CreateTransient(Wd, Ht, PF_B8G8R8A8);
	if (!T) { return nullptr; }
	T->SRGB = true;
	T->LODGroup = TEXTUREGROUP_UI;
	void* To = T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
	FMemory::Memcpy(To, Raw.GetData(), int64(Wd) * Ht * 4);
	T->GetPlatformData()->Mips[0].BulkData.Unlock();
	T->UpdateResource();
	return T;
}

TArray<uint32> BSFace::Pack(const TArray<uint8>& B)
{
	TArray<uint32> P;
	P.Add(uint32(B.Num()));
	P.AddZeroed((B.Num() + 3) / 4);
	for (int32 I = 0; I < B.Num(); ++I) { P[1 + I / 4] |= uint32(B[I]) << (8 * (I % 4)); }
	return P;
}

TArray<uint8> BSFace::Unpack(const TArray<uint32>& P)
{
	TArray<uint8> B;
	if (!P.Num() || P[0] > uint32(Most) || P.Num() != 1 + int32(P[0] + 3) / 4) { return B; }
	B.SetNumUninitialized(int32(P[0]));
	for (int32 I = 0; I < B.Num(); ++I) { B[I] = uint8(P[1 + I / 4] >> (8 * (I % 4))); }
	return B;
}
