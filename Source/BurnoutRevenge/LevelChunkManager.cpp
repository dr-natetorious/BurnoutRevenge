#include "LevelChunkManager.h"
#include "CityProfile.h"
#include "ProceduralCityBuilder.h"
#include "ProceduralMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Async/Async.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

ULevelChunkManager::ULevelChunkManager()
{
	PrimaryComponentTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
		BuildingMesh = CubeFinder.Object;
}

// ── City load ─────────────────────────────────────────────────────────────────

void ULevelChunkManager::LoadProfile(const FString& ProfilePath)
{
	// Unload any existing city — destroy components directly, then empty map.
	// Cannot call UnloadChunk() here: it calls LoadedChunks.Remove() which
	// corrupts the range-for iterator (SparseArray assert).
	for (auto& KV : LoadedChunks)
	{
		if (KV.Value.RoadMesh) KV.Value.RoadMesh->DestroyComponent();
		if (KV.Value.LowISM)   KV.Value.LowISM->DestroyComponent();
		if (KV.Value.HighISM)  KV.Value.HighISM->DestroyComponent();
	}
	LoadedChunks.Empty();

	// Drain pending geometry from previous city (prevent stale chunks applying)
	TSharedPtr<FChunkGeometry> Discard;
	while (ReadyChunks.Dequeue(Discard)) {}

	bProfileReady = false;
	LoadGeneration++;

	CurrentProfile = LoadCityProfile(ProfilePath);
	bProfileReady       = true;
	bLoading            = true;   // stays true until initial chunks apply
	bInitialStreamDone  = false;
	InitialChunkTarget  = 0;
	InitialChunksApplied= 0;

	UE_LOG(LogTemp, Log, TEXT("LevelChunkManager: loaded profile '%s' (layout=%d, block=%.0fx%.0fm, radius=%.0fm)"),
	       *CurrentProfile.Name,
	       (int32)CurrentProfile.Layout,
	       CurrentProfile.BlockWM,
	       CurrentProfile.BlockHM,
	       CurrentProfile.CityRadiusM);
}

// ── Tick ──────────────────────────────────────────────────────────────────────

void ULevelChunkManager::TickComponent(float DeltaTime, ELevelTick TickType,
                                        FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Apply up to 2 completed chunks per frame
	int32 Applied = 0;
	TSharedPtr<FChunkGeometry> Geo;
	while (Applied < 2 && ReadyChunks.Dequeue(Geo))
	{
		ApplyChunkGeometry(Geo);
		Applied++;
	}

	if (!bProfileReady)
		return;

	StreamCheckTimer -= DeltaTime;
	if (StreamCheckTimer > 0.f)
		return;
	StreamCheckTimer = 0.3f;

	StreamChunks();
}

// ── Streaming ─────────────────────────────────────────────────────────────────

void ULevelChunkManager::StreamChunks()
{
	APawn* Player = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	if (!Player)
		return;

	FVector Pos = Player->GetActorLocation();
	FIntPoint PlayerChunk = FCityData::WorldToChunk(Pos.X, Pos.Y);

	// Build desired set — every chunk within radius, procedurally generated on demand
	TSet<int64> Desired;
	for (int32 DX = -StreamRadiusChunks; DX <= StreamRadiusChunks; DX++)
	for (int32 DY = -StreamRadiusChunks; DY <= StreamRadiusChunks; DY++)
	{
		int32 GX = PlayerChunk.X + DX;
		int32 GY = PlayerChunk.Y + DY;
		Desired.Add(FCityData::ChunkKey(GX, GY));
	}

	// Unload out-of-range
	TArray<int64> ToRemove;
	for (auto& KV : LoadedChunks)
		if (!Desired.Contains(KV.Key))
			ToRemove.Add(KV.Key);
	for (int64 K : ToRemove)
		UnloadChunk(K);

	// Load new chunks
	int32 NewChunks = 0;
	for (int64 Key : Desired)
	{
		if (!LoadedChunks.Contains(Key))
		{
			int32 GX = (int32)(uint32)(Key & 0xFFFFFFFF);
			int32 GY = (int32)(uint32)((Key >> 32) & 0xFFFFFFFF);
			LoadChunk(GX, GY);
			NewChunks++;
		}
	}

	// Record how many chunks the initial stream kicked off
	if (!bInitialStreamDone)
	{
		bInitialStreamDone = true;
		InitialChunkTarget = NewChunks;
	}
}

// ── Chunk load/unload ─────────────────────────────────────────────────────────

void ULevelChunkManager::LoadChunk(int32 GX, int32 GY)
{
	TSharedPtr<FChunkGeometry> Geo = MakeShared<FChunkGeometry>();
	Geo->Key     = FCityData::ChunkKey(GX, GY);
	Geo->LoadGen = LoadGeneration;

	FCityProfile ProfileCopy = CurrentProfile;
	TQueue<TSharedPtr<FChunkGeometry>, EQueueMode::Spsc>* Q = &ReadyChunks;

	Async(EAsyncExecution::ThreadPool, [Geo, GX, GY, ProfileCopy = MoveTemp(ProfileCopy), Q]()
	{
		FProceduralCityBuilder::BuildChunk(GX, GY, ProfileCopy, *Geo);
		Q->Enqueue(Geo);
	});
}

void ULevelChunkManager::UnloadChunk(int64 Key)
{
	FLoadedChunk* C = LoadedChunks.Find(Key);
	if (!C) return;

	if (C->RoadMesh) C->RoadMesh->DestroyComponent();
	if (C->LowISM)   C->LowISM->DestroyComponent();
	if (C->HighISM)  C->HighISM->DestroyComponent();

	LoadedChunks.Remove(Key);
}

void ULevelChunkManager::ApplyChunkGeometry(TSharedPtr<FChunkGeometry> Geo)
{
	// Discard stale geometry from a previous city load
	if (!bProfileReady)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Chunks] Discarded chunk 0x%llX — profile not ready"), Geo->Key);
		return;
	}
	if (Geo->LoadGen != LoadGeneration)
	{
		UE_LOG(LogTemp, Verbose, TEXT("[Chunks] Discarded chunk 0x%llX — stale gen %u vs %u"), Geo->Key, Geo->LoadGen, LoadGeneration);
		return;
	}
	if (LoadedChunks.Contains(Geo->Key))
	{
		UE_LOG(LogTemp, Verbose, TEXT("[Chunks] Discarded chunk 0x%llX — already loaded"), Geo->Key);
		return;
	}

	AActor* Owner = GetOwner();
	FLoadedChunk Chunk;
	Chunk.Key = Geo->Key;

	FCityPalette Palette = GetCityPalette(CurrentProfile.PaletteName);

	// ── Road procedural mesh ─────────────────────────────────────────────────
	UProceduralMeshComponent* PMC = NewObject<UProceduralMeshComponent>(Owner);
	PMC->SetupAttachment(Owner->GetRootComponent());
	PMC->bUseComplexAsSimpleCollision = false;
	PMC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PMC->SetCollisionProfileName(TEXT("NoCollision"));
	PMC->SetCastShadow(false);
	PMC->RegisterComponent();

	const FLinearColor SectionColors[3] = {
		Palette.Motorway,
		Palette.Primary,
		Palette.Residential
	};

	for (int32 S = 0; S < 3; S++)
	{
		if (Geo->RoadVerts[S].Num() == 0) continue;

		TArray<FLinearColor> VColors;
		VColors.SetNum(Geo->RoadVerts[S].Num());
		for (auto& C : VColors) C = SectionColors[S];

		PMC->CreateMeshSection_LinearColor(S,
			Geo->RoadVerts[S], Geo->RoadTris[S], Geo->RoadNormals[S],
			Geo->RoadUVs[S], VColors, {}, false);

		PMC->SetMaterial(S, MakeMat(SectionColors[S]));
	}
	Chunk.RoadMesh = PMC;

	// ── Building ISMs ────────────────────────────────────────────────────────
	auto MakeISM = [&](const TArray<FTransform>& Transforms, const FLinearColor& Color) -> UInstancedStaticMeshComponent*
	{
		if (Transforms.Num() == 0 || !BuildingMesh) return nullptr;

		UInstancedStaticMeshComponent* ISM = NewObject<UInstancedStaticMeshComponent>(Owner);
		ISM->SetupAttachment(Owner->GetRootComponent());
		ISM->SetStaticMesh(BuildingMesh);
		ISM->SetMaterial(0, MakeMat(Color));
		ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		ISM->SetCollisionProfileName(TEXT("NoCollision"));
		ISM->SetGenerateOverlapEvents(false);
		ISM->SetCastShadow(false);
		ISM->NumCustomDataFloats = 0;
		ISM->RegisterComponent();

		for (const FTransform& T : Transforms)
			ISM->AddInstance(T);

		return ISM;
	};

	Chunk.LowISM  = MakeISM(Geo->LowBuildingTransforms,  Palette.BuildingLow);
	Chunk.HighISM = MakeISM(Geo->HighBuildingTransforms, Palette.BuildingHigh);

	LoadedChunks.Add(Geo->Key, Chunk);

	// Track initial load completion
	if (bLoading)
	{
		InitialChunksApplied++;
		if (InitialChunkTarget > 0 && InitialChunksApplied >= InitialChunkTarget)
		{
			bLoading = false;
			UE_LOG(LogTemp, Log, TEXT("LevelChunkManager: initial load complete (%d chunks)"), InitialChunksApplied);
		}
	}

	int32 RoadVerts = 0;
	for (int32 S = 0; S < 3; S++) RoadVerts += Geo->RoadVerts[S].Num();
	int32 LowCount  = Chunk.LowISM  ? Chunk.LowISM->GetInstanceCount()  : 0;
	int32 HighCount = Chunk.HighISM ? Chunk.HighISM->GetInstanceCount() : 0;
	UE_LOG(LogTemp, Log, TEXT("Chunk 0x%llX applied: %d road verts, %d low buildings, %d high buildings  (total loaded: %d)"),
		Geo->Key, RoadVerts, LowCount, HighCount, LoadedChunks.Num());
}

UMaterialInstanceDynamic* ULevelChunkManager::MakeMat(const FLinearColor& Color)
{
	// Use the instance (not the base) — it exposes the "Color" vector parameter
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(
		nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial_Inst.BasicShapeMaterial_Inst"));
	if (!Base)
		Base = LoadObject<UMaterialInterface>(
			nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!Base) return nullptr;

	UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Base, GetOwner());
	Mat->SetVectorParameterValue(TEXT("Color"), Color);
	return Mat;
}
