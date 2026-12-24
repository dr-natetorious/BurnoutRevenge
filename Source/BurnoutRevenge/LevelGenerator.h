#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelGenerator.generated.h"

class ULevelChunkManager;

UCLASS()
class BURNOUTREVENGE_API ALevelGenerator : public AActor
{
	GENERATED_BODY()

public:
	ALevelGenerator();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	FString LevelDataPath;   // e.g. "Levels/nyc_chinatown.json"

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Level")
	ULevelChunkManager* ChunkManager;

	void  LoadCity(const FString& JsonPath, const FString& CityName);
	bool  IsLoading()              const;
	bool  IsReady()                const;
	float GetLoadingProgress()     const;
	int32 GetChunkTarget()         const;
	int32 GetChunksApplied()       const;
	int32 GetLoadedChunkCount()    const;

protected:
	virtual void BeginPlay() override;
};
