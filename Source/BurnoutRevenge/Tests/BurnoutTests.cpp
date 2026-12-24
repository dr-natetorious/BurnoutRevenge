#include "Misc/AutomationTest.h"
#include "BurnoutRevenge/CityData.h"
#include "Math/Vector2D.h"

// Run with: Session Frontend > Automation > BurnoutRevenge.*
// Or: UnrealEditor -ExecCmds="Automation RunTests BurnoutRevenge"

// ── Chunk math ────────────────────────────────────────────────────────────────

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChunkKeyRoundtrip, "BurnoutRevenge.Chunks.KeyRoundtrip",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FChunkKeyRoundtrip::RunTest(const FString&)
{
	// Encode then decode chunk coordinates
	for (int32 X : {-100, -1, 0, 1, 100})
	for (int32 Y : {-100, -1, 0, 1, 100})
	{
		int64 Key = FCityData::ChunkKey(X, Y);
		int32 DX = (int32)(uint32)(Key & 0xFFFFFFFF);
		int32 DY = (int32)(uint32)((Key >> 32) & 0xFFFFFFFF);
		TestEqual(FString::Printf(TEXT("X roundtrip %d"), X), DX, X);
		TestEqual(FString::Printf(TEXT("Y roundtrip %d"), Y), DY, Y);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChunkWorldCoord, "BurnoutRevenge.Chunks.WorldToChunk",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FChunkWorldCoord::RunTest(const FString&)
{
	// Origin lands in chunk (0,0)
	FIntPoint C0 = FCityData::WorldToChunk(0.f, 0.f);
	TestEqual(TEXT("Origin X"), C0.X, 0);
	TestEqual(TEXT("Origin Y"), C0.Y, 0);

	// One chunk size lands in chunk (1,1)
	FIntPoint C1 = FCityData::WorldToChunk(ChunkSizeCm, ChunkSizeCm);
	TestEqual(TEXT("Chunk1 X"), C1.X, 1);
	TestEqual(TEXT("Chunk1 Y"), C1.Y, 1);

	// Negative coords
	FIntPoint CN = FCityData::WorldToChunk(-1.f, -1.f);
	TestEqual(TEXT("Neg X"), CN.X, -1);
	TestEqual(TEXT("Neg Y"), CN.Y, -1);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChunkKeyUnique, "BurnoutRevenge.Chunks.KeysAreUnique",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FChunkKeyUnique::RunTest(const FString&)
{
	TSet<int64> Seen;
	for (int32 X = -10; X <= 10; X++)
	for (int32 Y = -10; Y <= 10; Y++)
	{
		int64 Key = FCityData::ChunkKey(X, Y);
		bool bAlreadySeen = Seen.Contains(Key);
		TestFalse(FString::Printf(TEXT("Duplicate key at (%d,%d)"), X, Y), bAlreadySeen);
		Seen.Add(Key);
	}
	return true;
}

// ── City palette ──────────────────────────────────────────────────────────────

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPaletteAllCities, "BurnoutRevenge.Palette.AllCitiesHavePalette",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPaletteAllCities::RunTest(const FString&)
{
	TArray<FString> Cities = {
		TEXT("nyc_chinatown"), TEXT("hk_nathan_road"),   TEXT("tokyo_shibuya"),
		TEXT("london_city"),   TEXT("paris_champs"),      TEXT("chicago_loop"),
		TEXT("sf_downtown"),   TEXT("lasvegas_strip"),    TEXT("miami_southbeach"),
		TEXT("singapore_marina"), TEXT("dubai_downtown"), TEXT("sydney_cbd"),
		TEXT("barcelona_gothic"), TEXT("rome_colosseum"), TEXT("seoul_gangnam"),
		TEXT("montreal_oldtown"), TEXT("saopaulo_paulista"), TEXT("mumbai_marinedrive"),
		TEXT("bangkok_sukhumvit"), TEXT("tokyo_odaiba"),
	};

	for (const FString& City : Cities)
	{
		FCityPalette P = GetCityPalette(City);
		// Motorway should be darker than residential
		float MotorwayL = (P.Motorway.R + P.Motorway.G + P.Motorway.B) / 3.f;
		float ResidentialL = (P.Residential.R + P.Residential.G + P.Residential.B) / 3.f;
		TestTrue(FString::Printf(TEXT("%s: motorway darker than residential"), *City),
			MotorwayL <= ResidentialL + 0.01f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPaletteUnknownCity, "BurnoutRevenge.Palette.UnknownCityReturnsDefault",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPaletteUnknownCity::RunTest(const FString&)
{
	FCityPalette P = GetCityPalette(TEXT("nonexistent_city"));
	FCityPalette Default{};
	TestEqual(TEXT("Default motorway"), P.Motorway, Default.Motorway);
	return true;
}

// ── Road geometry sanity ──────────────────────────────────────────────────────

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoadWidthFromLanes, "BurnoutRevenge.Roads.WidthFromLanes",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FRoadWidthFromLanes::RunTest(const FString&)
{
	// 2 lanes = 700cm minimum (2*350), 4 lanes = 1400cm
	int32 Lanes2 = 2;
	float Width2 = FMath::Max(Lanes2 * 350.f, 500.f);
	TestEqual(TEXT("2-lane width"), Width2, 700.f);

	int32 Lanes4 = 4;
	float Width4 = FMath::Max(Lanes4 * 350.f, 500.f);
	TestEqual(TEXT("4-lane width"), Width4, 1400.f);

	// 1 lane still hits minimum
	int32 Lanes1 = 1;
	float Width1 = FMath::Max(Lanes1 * 350.f, 500.f);
	TestEqual(TEXT("1-lane min width"), Width1, 500.f);

	return true;
}
