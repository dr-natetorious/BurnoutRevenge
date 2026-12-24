#pragma once
#include "CoreMinimal.h"
#include "CityData.h"

enum class ELayoutType : uint8 { Grid, Organic, Radial };

struct FRoadWidths
{
	float Primary    = 2000.f;  // cm
	float Secondary  = 1600.f;
	float Residential= 1200.f;
};

struct FLandmark
{
	FString  Type;           // "tower_cluster" | "open_plaza"
	FVector2D OffsetM;       // meters from city center
	float    RadiusM  = 80.f;
	float    HeightM  = 0.f; // for tower_cluster
};

struct FCityProfile
{
	FString      Name;
	FString      Label;
	ELayoutType  Layout      = ELayoutType::Grid;
	float        GridAngleDeg= 0.f;

	float        BlockWM     = 100.f;  // wide-axis road spacing (m)
	float        BlockHM     = 100.f;  // narrow-axis road spacing (m)
	int32        MajorEveryNWide   = 2;
	int32        MajorEveryNNarrow = 4;
	float        JitterPct   = 0.f;    // 0-1 organic noise

	float        HeightP25M  = 12.f;
	float        HeightP75M  = 30.f;
	float        HeightMaxM  = 100.f;
	float        HeightMaxChance = 0.05f;

	float        BuildingWidthMinM = 8.f;
	float        BuildingWidthMaxM = 25.f;
	float        BuildingDepthM    = 14.f;

	float        CityRadiusM = 800.f;
	FRoadWidths  RoadWidths;

	// Radial-layout only
	int32        RadialCount    = 8;
	float        RingSpacingM   = 150.f;

	TArray<FLandmark> Landmarks;
	FString      PaletteName;
};

FCityProfile LoadCityProfile(const FString& JsonPath);
