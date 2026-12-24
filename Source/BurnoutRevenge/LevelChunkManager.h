#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CityData.h"
#include "CityProfile.h"
#include "LevelChunkManager.generated.h"

class UProceduralMeshComponent;
class UInstancedStaticMeshComponent;
class UStaticMesh;

// Computed geometry for one chunk, produced on a background thread
struct FChunkGeometry
{
	int64  Key     = 0;
	uint32 LoadGen = 0;

	// Road mesh sections: 0=motorway, 1=primary, 2=other
	TArray<FVector>   RoadVerts[3];
	TArray<int32>     RoadTris[3];
	TArray<FVector>   RoadNormals[3];
	TArray<FVector2D> RoadUVs[3];

	TArray<FTransform> LowBuildingTransforms;   // < 2000cm
	TArray<FTransform> HighBuildingTransforms;  // >= 2000cm
};

struct FLoadedChunk
{
	int64 Key = 0;
	UProceduralMeshComponent*      RoadMesh = nullptr;
	UInstancedStaticMeshComponent* LowISM   = nullptr;
	UInstancedStaticMeshComponent* HighISM  = nullptr;
};

UCLASS(ClassGroup="BurnoutRevenge", meta=(BlueprintSpawnableComponent))
class BURNOUTREVENGE_API ULevelChunkManager : public UActorComponent
{
	GENERATED_BODY()

public:
	ULevelChunkManager();

	UPROPERTY(EditAnywhere, Category="Chunks")
	UStaticMesh* BuildingMesh = nullptr;

	// Load city from a profile JSON (synchronous — file is tiny)
	void LoadProfile(const FString& ProfilePath);

	bool  IsReady()          const { return bProfileReady; }
	bool  IsLoading()        const { return bLoading; }
	float GetLoadingProgress() const
	{
		if (InitialChunkTarget == 0) return 0.f;
		return FMath::Clamp((float)InitialChunksApplied / (float)InitialChunkTarget, 0.f, 1.f);
	}
	int32 GetInitialChunkTarget()   const { return InitialChunkTarget; }
	int32 GetInitialChunksApplied() const { return InitialChunksApplied; }
	int32 GetLoadedChunkCount()     const { return LoadedChunks.Num(); }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;

private:
	FCityProfile    CurrentProfile;
	bool            bProfileReady  = false;
	uint32          LoadGeneration = 0;

	TMap<int64, FLoadedChunk>       LoadedChunks;
	TQueue<TSharedPtr<FChunkGeometry>, EQueueMode::Spsc> ReadyChunks;

	float StreamCheckTimer    = 0.f;
	bool  bLoading            = false;
	bool  bInitialStreamDone  = false;
	int32 InitialChunkTarget  = 0;
	int32 InitialChunksApplied= 0;

	void   StreamChunks();
	void   LoadChunk(int32 GX, int32 GY);
	void   UnloadChunk(int64 Key);
	void   ApplyChunkGeometry(TSharedPtr<FChunkGeometry> Geo);

	UMaterialInstanceDynamic* MakeMat(const FLinearColor& Color);
};
