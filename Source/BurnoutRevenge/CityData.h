#pragma once
#include "CoreMinimal.h"

static constexpr float ChunkSizeCm    = 10000.f;  // 100m per chunk
static constexpr int32 StreamRadiusChunks = 3;    // 3-chunk radius = 300m

enum class ERoadType : uint8 { Motorway, Primary, Secondary, Residential, Other };

struct FRoadData
{
	TArray<FVector2D> Points;
	float             WidthCm = 700.f;
	ERoadType         Type    = ERoadType::Other;
};

struct FBuildingData
{
	float Cx, Cy, WidthCm, DepthCm, HeightCm;
};

struct FCityPalette
{
	FLinearColor Motorway     = FLinearColor(0.08f, 0.08f, 0.08f);
	FLinearColor Primary      = FLinearColor(0.14f, 0.14f, 0.14f);
	FLinearColor Residential  = FLinearColor(0.22f, 0.22f, 0.22f);
	FLinearColor BuildingLow  = FLinearColor(0.35f, 0.30f, 0.25f);
	FLinearColor BuildingHigh = FLinearColor(0.55f, 0.55f, 0.60f);
};

struct FCityChunk
{
	TArray<int32> RoadIndices;
	TArray<int32> BuildingIndices;
};

struct FCityData
{
	TArray<FRoadData>      Roads;
	TArray<FBuildingData>  Buildings;
	TMap<int64, FCityChunk> Chunks;
	FCityPalette           Palette;
	FString                Name;
	FThreadSafeBool        bReady;

	static int64 ChunkKey(int32 X, int32 Y)
	{
		return (int64)(uint32)X | ((int64)(uint32)Y << 32);
	}
	static FIntPoint WorldToChunk(float Cx, float Cy)
	{
		return FIntPoint(FMath::FloorToInt(Cx / ChunkSizeCm),
		                 FMath::FloorToInt(Cy / ChunkSizeCm));
	}
};

// ── Per-city palettes ─────────────────────────────────────────────────────────
inline FCityPalette GetCityPalette(const FString& CityName)
{
	static const TMap<FString, FCityPalette> P = {
		// name                  Motorway                     Primary                      Residential                  BuildingLow                   BuildingHigh
		{ TEXT("nyc_chinatown"),       { {0.07f,0.07f,0.07f}, {0.13f,0.13f,0.13f}, {0.20f,0.20f,0.20f}, {0.38f,0.28f,0.22f}, {0.50f,0.48f,0.45f} } },
		{ TEXT("hk_nathan_road"),      { {0.06f,0.06f,0.07f}, {0.12f,0.12f,0.14f}, {0.20f,0.20f,0.22f}, {0.60f,0.60f,0.62f}, {0.72f,0.72f,0.78f} } },
		{ TEXT("tokyo_shibuya"),       { {0.09f,0.09f,0.10f}, {0.16f,0.16f,0.17f}, {0.24f,0.24f,0.25f}, {0.65f,0.65f,0.68f}, {0.80f,0.80f,0.85f} } },
		{ TEXT("london_city"),         { {0.08f,0.08f,0.08f}, {0.14f,0.14f,0.14f}, {0.21f,0.21f,0.21f}, {0.62f,0.56f,0.42f}, {0.68f,0.72f,0.78f} } },
		{ TEXT("paris_champs"),        { {0.10f,0.10f,0.09f}, {0.17f,0.17f,0.15f}, {0.26f,0.25f,0.22f}, {0.72f,0.68f,0.55f}, {0.78f,0.75f,0.68f} } },
		{ TEXT("chicago_loop"),        { {0.06f,0.06f,0.06f}, {0.12f,0.12f,0.12f}, {0.19f,0.19f,0.19f}, {0.28f,0.22f,0.18f}, {0.48f,0.48f,0.50f} } },
		{ TEXT("sf_downtown"),         { {0.10f,0.10f,0.10f}, {0.17f,0.17f,0.17f}, {0.26f,0.25f,0.23f}, {0.55f,0.52f,0.48f}, {0.70f,0.68f,0.65f} } },
		{ TEXT("lasvegas_strip"),      { {0.12f,0.11f,0.09f}, {0.20f,0.19f,0.15f}, {0.30f,0.28f,0.22f}, {0.72f,0.65f,0.45f}, {0.82f,0.78f,0.60f} } },
		{ TEXT("miami_southbeach"),    { {0.14f,0.13f,0.12f}, {0.22f,0.21f,0.19f}, {0.32f,0.30f,0.27f}, {0.88f,0.72f,0.62f}, {0.90f,0.88f,0.80f} } },
		{ TEXT("singapore_marina"),    { {0.06f,0.07f,0.08f}, {0.12f,0.13f,0.15f}, {0.20f,0.21f,0.24f}, {0.55f,0.58f,0.62f}, {0.72f,0.76f,0.82f} } },
		{ TEXT("dubai_downtown"),      { {0.14f,0.13f,0.11f}, {0.22f,0.21f,0.18f}, {0.32f,0.30f,0.26f}, {0.88f,0.84f,0.72f}, {0.92f,0.92f,0.95f} } },
		{ TEXT("sydney_cbd"),          { {0.09f,0.09f,0.09f}, {0.16f,0.16f,0.16f}, {0.24f,0.24f,0.24f}, {0.58f,0.52f,0.45f}, {0.72f,0.72f,0.75f} } },
		{ TEXT("barcelona_gothic"),    { {0.11f,0.10f,0.09f}, {0.18f,0.17f,0.15f}, {0.28f,0.26f,0.22f}, {0.72f,0.62f,0.42f}, {0.80f,0.72f,0.55f} } },
		{ TEXT("rome_colosseum"),      { {0.12f,0.11f,0.09f}, {0.20f,0.18f,0.14f}, {0.30f,0.27f,0.21f}, {0.75f,0.65f,0.42f}, {0.82f,0.75f,0.58f} } },
		{ TEXT("seoul_gangnam"),       { {0.07f,0.07f,0.08f}, {0.13f,0.13f,0.15f}, {0.21f,0.21f,0.24f}, {0.52f,0.52f,0.55f}, {0.70f,0.72f,0.78f} } },
		{ TEXT("montreal_oldtown"),    { {0.08f,0.08f,0.08f}, {0.14f,0.14f,0.14f}, {0.22f,0.22f,0.22f}, {0.45f,0.42f,0.38f}, {0.62f,0.60f,0.58f} } },
		{ TEXT("saopaulo_paulista"),   { {0.07f,0.07f,0.07f}, {0.13f,0.13f,0.13f}, {0.20f,0.20f,0.20f}, {0.42f,0.40f,0.38f}, {0.58f,0.56f,0.54f} } },
		{ TEXT("mumbai_marinedrive"),  { {0.10f,0.09f,0.08f}, {0.17f,0.16f,0.14f}, {0.26f,0.24f,0.21f}, {0.68f,0.60f,0.48f}, {0.78f,0.72f,0.62f} } },
		{ TEXT("bangkok_sukhumvit"),   { {0.09f,0.08f,0.07f}, {0.16f,0.15f,0.13f}, {0.25f,0.23f,0.20f}, {0.65f,0.58f,0.45f}, {0.75f,0.70f,0.58f} } },
		{ TEXT("tokyo_odaiba"),        { {0.07f,0.07f,0.09f}, {0.13f,0.13f,0.16f}, {0.21f,0.21f,0.26f}, {0.58f,0.60f,0.65f}, {0.75f,0.78f,0.85f} } },
	};

	const FCityPalette* Found = P.Find(CityName);
	return Found ? *Found : FCityPalette{};
}
