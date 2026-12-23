#pragma once

#include "CoreMinimal.h"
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

	UStaticMesh* Mesh(const FString& Name);
	USkeletalMesh* Soldier(bool bCT);
	UAnimSequence* Clip(bool bCT, FName Name);
	UMaterialInterface* Material(const FString& Name);

	/** Plays a random take of a sound, such as "own_ak". Loc is ignored when bFlat. */
	void Play(const UObject* Context, const FString& Name, const FVector& Loc, float Volume = 1.f, bool bFlat = false, float Radius = 4000.f);

	/** Set once a match has been chosen, so the menu doesn't open again after the level loads. */
	bool bInMatch = false;
	bool bHosting = false;
	FString PublicIP;
	FString LastProblem;

private:
	UObject* Load(const FString& Path);

	UPROPERTY(Transient) TMap<FString, TObjectPtr<UObject>> Kept;
	UPROPERTY(Transient) TMap<int32, TObjectPtr<USoundAttenuation>> Falloff;
	TMap<FString, int32> Takes;
	void OnNetError(UWorld* World, class UNetDriver* Driver, ENetworkFailure::Type Type, const FString& Text);
};
