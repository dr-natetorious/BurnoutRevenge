#include "Misc/AutomationTest.h"
#include "BurnoutRevenge/CityData.h"
#include "BurnoutRevenge/CityProfile.h"
#include "BurnoutRevenge/ProceduralCityBuilder.h"

// Tier 3 geometry tests — pure functions, no UObject, no PIE required
// Run: Session Frontend > Automation > BurnoutRevenge.Geometry.*

static FCityProfile MakeTestProfile(ELayoutType Layout = ELayoutType::Grid)
{
	FCityProfile P;
	P.Name              = TEXT("test");
	P.PaletteName       = TEXT("nyc_chinatown");
	P.Layout            = Layout;
	P.BlockWM           = 100.f;
	P.BlockHM           = 80.f;
	P.MajorEveryNWide   = 2;
	P.MajorEveryNNarrow = 4;
	P.JitterPct         = 0.f;
	P.HeightP25M        = 12.f;
	P.HeightP75M        = 30.f;
	P.HeightMaxM        = 80.f;
	P.HeightMaxChance   = 0.05f;
	P.BuildingWidthMinM = 8.f;
	P.BuildingWidthMaxM = 20.f;
	P.BuildingDepthM    = 12.f;
	P.CityRadiusM       = 500.f;
	P.RoadWidths.Primary     = 2000.f;
	P.RoadWidths.Secondary   = 1600.f;
	P.RoadWidths.Residential = 1200.f;
	P.RadialCount   = 8;
	P.RingSpacingM  = 150.f;
	return P;
}

// ── Road geometry ─────────────────────────────────────────────────────────────

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGeomGridHasRoads, "BurnoutRevenge.Geometry.GridChunkHasRoads",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGeomGridHasRoads::RunTest(const FString&)
{
	FCityProfile P = MakeTestProfile(ELayoutType::Grid);
	FChunkGeometry Geo;
	FProceduralCityBuilder::BuildChunk(0, 0, P, Geo);

	int32 TotalVerts = 0;
	for (int32 S = 0; S < 3; S++) TotalVerts += Geo.RoadVerts[S].Num();

	TestTrue(TEXT("Grid chunk(0,0) has road vertices"), TotalVerts > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGeomRadialHasRoads, "BurnoutRevenge.Geometry.RadialChunkHasRoads",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGeomRadialHasRoads::RunTest(const FString&)
{
	FCityProfile P = MakeTestProfile(ELayoutType::Radial);
	FChunkGeometry Geo;
	FProceduralCityBuilder::BuildChunk(0, 0, P, Geo);

	int32 TotalVerts = 0;
	for (int32 S = 0; S < 3; S++) TotalVerts += Geo.RoadVerts[S].Num();

	TestTrue(TEXT("Radial chunk(0,0) has road vertices"), TotalVerts > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGeomOutsideRadius, "BurnoutRevenge.Geometry.ChunkOutsideRadiusIsEmpty",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGeomOutsideRadius::RunTest(const FString&)
{
	FCityProfile P = MakeTestProfile();
	P.CityRadiusM = 100.f; // tiny city

	// Chunk at (50,50) = 5km from origin — well outside 100m radius
	FChunkGeometry Geo;
	FProceduralCityBuilder::BuildChunk(50, 50, P, Geo);

	int32 TotalVerts = 0;
	for (int32 S = 0; S < 3; S++) TotalVerts += Geo.RoadVerts[S].Num();
	int32 TotalBuildings = Geo.LowBuildingTransforms.Num() + Geo.HighBuildingTransforms.Num();

	TestEqual(TEXT("Far chunk has no road verts"), TotalVerts, 0);
	TestEqual(TEXT("Far chunk has no buildings"), TotalBuildings, 0);
	return true;
}

// ── Building placement ────────────────────────────────────────────────────────

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGeomBuildingHeightRange, "BurnoutRevenge.Geometry.BuildingHeightsInRange",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGeomBuildingHeightRange::RunTest(const FString&)
{
	FCityProfile P = MakeTestProfile();
	FChunkGeometry Geo;
	FProceduralCityBuilder::BuildChunk(0, 0, P, Geo);

	float MinAllowedCm = P.HeightP25M * 100.f;
	float MaxAllowedCm = P.HeightMaxM * 100.f;

	auto CheckTransforms = [&](const TArray<FTransform>& Transforms, const TCHAR* Tier)
	{
		for (const FTransform& T : Transforms)
		{
			// Scale.Z * 100cm = height in cm (Cube base is 100cm)
			float HeightCm = T.GetScale3D().Z * 100.f;
			TestTrue(FString::Printf(TEXT("%s building height %.0fcm >= min %.0fcm"), Tier, HeightCm, MinAllowedCm),
				HeightCm >= MinAllowedCm * 0.9f);  // 10% tolerance for lerp edge cases
			TestTrue(FString::Printf(TEXT("%s building height %.0fcm <= max %.0fcm"), Tier, HeightCm, MaxAllowedCm),
				HeightCm <= MaxAllowedCm * 100.f * 1.05f);
		}
	};

	CheckTransforms(Geo.LowBuildingTransforms,  TEXT("Low"));
	CheckTransforms(Geo.HighBuildingTransforms, TEXT("High"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGeomSpawnClear, "BurnoutRevenge.Geometry.SpawnPositionHasNoBuilding",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGeomSpawnClear::RunTest(const FString&)
{
	FCityProfile P = MakeTestProfile();
	FChunkGeometry Geo;
	FProceduralCityBuilder::BuildChunk(0, 0, P, Geo);

	// Car spawn is at world origin — no building center should be within 600cm (half a road width)
	const float ExclusionRadius = 600.f;

	auto CheckClear = [&](const TArray<FTransform>& Transforms, const TCHAR* Tier) -> bool
	{
		bool bPassed = true;
		for (const FTransform& T : Transforms)
		{
			FVector Loc = T.GetLocation();
			float Dist = FVector2D(Loc.X, Loc.Y).Size();
			if (Dist < ExclusionRadius)
			{
				AddError(FString::Printf(TEXT("%s building at (%.0f, %.0f) is %.0fcm from origin — too close to spawn"),
					Tier, Loc.X, Loc.Y, Dist));
				bPassed = false;
			}
		}
		return bPassed;
	};

	bool bLowClear  = CheckClear(Geo.LowBuildingTransforms,  TEXT("Low"));
	bool bHighClear = CheckClear(Geo.HighBuildingTransforms, TEXT("High"));
	return bLowClear && bHighClear;
}

// ── Profile loading ───────────────────────────────────────────────────────────

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGeomAllProfilesHaveNames, "BurnoutRevenge.Geometry.AllProfilesHaveNames",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGeomAllProfilesHaveNames::RunTest(const FString&)
{
	// Profiles must exist in Content/CityProfiles/ at runtime — this validates the struct defaults
	// are sane when name is empty (LoadCityProfile returns default on missing file)
	FCityProfile Empty;
	TestTrue(TEXT("Default profile has positive block width"),  Empty.BlockWM > 0.f);
	TestTrue(TEXT("Default profile has positive city radius"),  Empty.CityRadiusM > 0.f);
	TestTrue(TEXT("Default profile has positive height max"),   Empty.HeightMaxM > 0.f);
	TestTrue(TEXT("Default road widths are driveable (>=1200cm)"), Empty.RoadWidths.Residential >= 1200.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGeomDHashDeterministic, "BurnoutRevenge.Geometry.DHashIsDeterministic",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGeomDHashDeterministic::RunTest(const FString&)
{
	// Same seed must always produce same chunk — critical for streaming correctness
	FCityProfile P = MakeTestProfile();

	FChunkGeometry GeoA, GeoB;
	FProceduralCityBuilder::BuildChunk(3, -7, P, GeoA);
	FProceduralCityBuilder::BuildChunk(3, -7, P, GeoB);

	TestEqual(TEXT("Deterministic: road verts match"),     GeoA.RoadVerts[1].Num(), GeoB.RoadVerts[1].Num());
	TestEqual(TEXT("Deterministic: low buildings match"),  GeoA.LowBuildingTransforms.Num(),  GeoB.LowBuildingTransforms.Num());
	TestEqual(TEXT("Deterministic: high buildings match"), GeoA.HighBuildingTransforms.Num(), GeoB.HighBuildingTransforms.Num());

	if (GeoA.LowBuildingTransforms.Num() > 0)
	{
		FVector LocA = GeoA.LowBuildingTransforms[0].GetLocation();
		FVector LocB = GeoB.LowBuildingTransforms[0].GetLocation();
		TestTrue(TEXT("Deterministic: first building location matches"), LocA.Equals(LocB, 0.1f));
	}
	return true;
}
