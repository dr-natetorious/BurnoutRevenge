#pragma once
#include "CoreMinimal.h"
#include "CityProfile.h"
#include "LevelChunkManager.h"

class BURNOUTREVENGE_API FProceduralCityBuilder
{
public:
	// Entry point — called on a background thread per chunk
	static void BuildChunk(int32 GX, int32 GY, const FCityProfile& Profile, FChunkGeometry& Out);

private:
	static void BuildGrid   (int32 GX, int32 GY, const FCityProfile& P, FChunkGeometry& Out);
	static void BuildRadial (int32 GX, int32 GY, const FCityProfile& P, FChunkGeometry& Out);

	static void AddRoadSegment(FChunkGeometry& Out,
	                           FVector2D StartCm, FVector2D EndCm,
	                           float WidthCm, ERoadType Type);

	static void AddBlockBuildings(int32 BlockI, int32 BlockJ,
	                              FVector2D BLCm, FVector2D TRCm,
	                              float RoadHalfWidthCm,
	                              const FCityProfile& P,
	                              FChunkGeometry& Out);

	static float SampleHeight(int32 Seed, const FCityProfile& P);
	static float DHash(int32 Seed);
	static float DHashRange(int32 Seed, float Min, float Max);

	// Landmark check — returns true if world point (cm) is inside any landmark zone
	static bool InLandmarkZone(FVector2D WorldCm, const FCityProfile& P);
	static float LandmarkHeightOverride(FVector2D WorldCm, const FCityProfile& P);
};
