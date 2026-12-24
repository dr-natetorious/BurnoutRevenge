#include "LevelGenerator.h"
#include "LevelChunkManager.h"
#include "Misc/Paths.h"

ALevelGenerator::ALevelGenerator()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	ChunkManager  = CreateDefaultSubobject<ULevelChunkManager>(TEXT("ChunkManager"));
}

void ALevelGenerator::BeginPlay()
{
	Super::BeginPlay();
}

void ALevelGenerator::LoadCity(const FString& JsonPath, const FString& CityName)
{
	FString FullPath = FPaths::ProjectContentDir() / JsonPath;
	ChunkManager->LoadProfile(FullPath);
}

bool  ALevelGenerator::IsLoading()          const { return ChunkManager && ChunkManager->IsLoading(); }
bool  ALevelGenerator::IsReady()            const { return ChunkManager && ChunkManager->IsReady();   }
float ALevelGenerator::GetLoadingProgress() const { return ChunkManager ? ChunkManager->GetLoadingProgress()     : 0.f; }
int32 ALevelGenerator::GetChunkTarget()     const { return ChunkManager ? ChunkManager->GetInitialChunkTarget()  : 0; }
int32 ALevelGenerator::GetChunksApplied()   const { return ChunkManager ? ChunkManager->GetInitialChunksApplied(): 0; }
int32 ALevelGenerator::GetLoadedChunkCount()const { return ChunkManager ? ChunkManager->GetLoadedChunkCount()    : 0; }
