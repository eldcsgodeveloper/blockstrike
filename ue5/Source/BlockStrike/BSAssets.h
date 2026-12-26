#pragma once

#include "CoreMinimal.h"
#include "BSCross.h"
#include "Engine/EngineBaseTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BSAssets.generated.h"

class UAnimSequence;
class UMaterialInterface;
class USkeletalMesh;
class USoundAttenuation;
class USoundWave;
class UStaticMesh;

/** Everything the import script put under /Game/BS, loaded once and kept. */
UCLASS()
class UBSAssets : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UBSAssets* Get(const UObject* Context);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Lists every weapon, sound, move and effect, so they can be read before the match and not in the middle of a fight. */
	void Warm();
	/** Reads on for about this long; true when nothing is left. */
	bool WarmStep(float Ms);
	/** The same for one finish that somebody in this match wears. */
	void WarmFinish(const FString& Skin, const FString& Gun);
	/** What had to be fetched on the spot since this was last asked, for the frame test. */
	FString TakeSlow() { FString S = MoveTemp(Slow); Slow.Reset(); return S; }
	/** A test: measure frame times. */
	bool bProbe = false;
	/** A test: pictures of every move and of falls. */
	bool bMotion = false;
	/** Pictures of weapons at work, stopped at exact moments. */
	bool bFilm = false;
	/** Taking the pictures for the menu's cards. */
	bool bCards = false;
	bool bSee = false, bReel = false, bOpening = false;
	/** A test: pictures of every page of the menu. */
	bool bPages = false;
	/** The same for the opening of a case. */
	bool bCaseFilm = false;

	UStaticMesh* Mesh(const FString& Name);
	USkeletalMesh* Soldier(bool bCT);
	/** The same soldier as weight and joints, for his fall. */
	class UPhysicsAsset* Body(bool bCT);
	USkeletalMesh* Skin(const FString& Name);
	UAnimSequence* Clip(bool bCT, FName Name);
	UMaterialInterface* Material(const FString& Name);
	/** Puts a finish on every paintable part of a weapon; an empty id takes it off. Gun is the model's own key. */
	void Paint(class UStaticMeshComponent* C, const FString& Skin, const FString& Gun);

	/** Plays a random take of a sound, such as "own_ak". Loc is ignored when bFlat. */
	void Play(const UObject* Context, const FString& Name, const FVector& Loc, float Volume = 1.f, bool bFlat = false, float Radius = 4000.f);

	/** Set once a match has been chosen, so the menu doesn't open again after the level loads. */
	bool bInMatch = false;
	bool bHosting = false;
	/** The map chosen in the menu, and how far a test tour has got. */
	FString MapId;
	int32 Tour = -1;
	/** A test: bots play by themselves, fast, and the log says what happened. */
	bool bSoak = false;
	bool bRivalTest = false;
	/** What the menu starts: ranked, casual, deathmatch, Kill House. */
	enum EPlay { Ranked, Casual, Deathmatch, House, Rivals };
	int32 PlayMode = Ranked;
	FBSCross Cross;
	/** Loudness of each kind of sound: weapons, footsteps, bomb and grenades, hits, music, menu. */
	float Kinds[6] = { 1.f, 1.f, 1.f, 1.f, 1.f, 1.f };
	/** How much is in view, in degrees from bottom to top, as in the browser game. */
	float Fov = 70.f;
	/** The same for a 16:9 camera, which is told its width. */
	float FovWide() const { return FMath::RadiansToDegrees(2.f * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(Fov * 0.5f)) * 16.f / 9.f)); }
	bool bFps = false, bWheelJumps = false;
	/** Which one key crouches: Ctrl, or C. */
	bool bCrouchC = false;
	/** The opening: 0 never, 1 once a day in full and short otherwise, 2 always in full. Whether it is on the screen, and how long ago it ended. */
	int32 Intro = 1;
	bool bIntroOn = false, bIntroDone = false;
	float RevealT = 99.f;
	int32 Level = 1;
	int32 MenuTab = 0, MenuSub = 0;
	/** Loudness of everything, and of the wind and machines on top. */
	float Loudness = 1.f, Ambience = 1.f;
	void SetVolume(float V);
	/** A menu picture from /Game/BS/UI, or null. */
	const struct FSlateBrush* Picture(const FString& Name);
	FString PublicIP;
	FString LastProblem;

private:
	UObject* Load(const FString& Path);
	TArray<FString> Queue;
	TArray<TPair<FString, FString>> QueueFin;
	class UMaterialInstanceDynamic* Finished(const FString& Skin, const FString& Gun);
	FString Slow;
	TSet<FString> Asked;

	UPROPERTY() TObjectPtr<class UPhysicsAsset> Bodies[2];
	UPROPERTY(Transient) TMap<FString, TObjectPtr<UObject>> Kept;
	UPROPERTY(Transient) TMap<int32, TObjectPtr<USoundAttenuation>> Falloff;
	UPROPERTY(Transient) TMap<FString, TObjectPtr<class UMaterialInstanceDynamic>> Paints;
	TMap<FString, TSharedPtr<struct FSlateBrush>> Pictures;
	TMap<FString, int32> Takes;
	void OnNetError(UWorld* World, class UNetDriver* Driver, ENetworkFailure::Type Type, const FString& Text);
};
