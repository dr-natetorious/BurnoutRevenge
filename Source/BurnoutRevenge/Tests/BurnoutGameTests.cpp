#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "BurnoutRevenge/BurnoutCar.h"
#include "BurnoutRevenge/LevelGenerator.h"

// Tier 1 & 2 in-game tests — require PIE (ApplicationContextMask covers this)
// Run: Session Frontend > Automation > BurnoutRevenge.Game.*
// These use latent commands so they run over multiple frames.

// ── Helpers ───────────────────────────────────────────────────────────────────

static UWorld* GetTestWorld()
{
	for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
		if (Ctx.WorldType == EWorldType::PIE)
			return Ctx.World();
	return nullptr;
}

static ABurnoutCar* GetPlayerCar(UWorld* W)
{
	return W ? Cast<ABurnoutCar>(UGameplayStatics::GetPlayerPawn(W, 0)) : nullptr;
}

// ── Tier 1: Spawn ─────────────────────────────────────────────────────────────

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCarSpawns, "BurnoutRevenge.Game.Tier1.CarSpawns",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGameCarSpawns::RunTest(const FString&)
{
	UWorld* W = GetTestWorld();
	if (!W)
	{
		AddError(TEXT("No PIE world — press Play before running game tests"));
		return false;
	}

	ABurnoutCar* Car = GetPlayerCar(W);
	TestNotNull(TEXT("BurnoutCar exists as player pawn"), Car);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCarAboveGround, "BurnoutRevenge.Game.Tier1.CarAboveGround",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGameCarAboveGround::RunTest(const FString&)
{
	UWorld* W = GetTestWorld();
	ABurnoutCar* Car = GetPlayerCar(W);
	if (!TestNotNull(TEXT("BurnoutCar exists"), Car)) return false;

	float Z = Car->GetActorLocation().Z;
	TestTrue(FString::Printf(TEXT("Car Z=%.1fcm is above -50cm (not fallen through floor)"), Z), Z > -50.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCarNotEmbedded, "BurnoutRevenge.Game.Tier1.CarNotEmbeddedInGeometry",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGameCarNotEmbedded::RunTest(const FString&)
{
	UWorld* W = GetTestWorld();
	ABurnoutCar* Car = GetPlayerCar(W);
	if (!TestNotNull(TEXT("BurnoutCar exists"), Car)) return false;

	// If the car is embedded in a building it will typically be pushed upward or have zero velocity
	// and its Z will be wildly wrong. A sane spawn is within 500cm of the ground plane.
	float Z = Car->GetActorLocation().Z;
	TestTrue(FString::Printf(TEXT("Car Z=%.1fcm is within reasonable spawn range (<500cm)"), Z), Z < 500.f);
	return true;
}

// ── Tier 2: Movement ──────────────────────────────────────────────────────────

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLevelGeneratorExists, "BurnoutRevenge.Game.Tier1.LevelGeneratorExists",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGameLevelGeneratorExists::RunTest(const FString&)
{
	UWorld* W = GetTestWorld();
	if (!TestNotNull(TEXT("PIE world"), W)) return false;

	TArray<AActor*> Gens;
	UGameplayStatics::GetAllActorsOfClass(W, ALevelGenerator::StaticClass(), Gens);
	TestTrue(TEXT("At least one LevelGenerator actor exists"), Gens.Num() > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameProfileLoaded, "BurnoutRevenge.Game.Tier3.ProfileIsLoaded",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGameProfileLoaded::RunTest(const FString&)
{
	UWorld* W = GetTestWorld();
	if (!TestNotNull(TEXT("PIE world"), W)) return false;

	TArray<AActor*> Gens;
	UGameplayStatics::GetAllActorsOfClass(W, ALevelGenerator::StaticClass(), Gens);
	if (!TestTrue(TEXT("LevelGenerator exists"), Gens.Num() > 0)) return false;

	ALevelGenerator* Gen = Cast<ALevelGenerator>(Gens[0]);
	TestTrue(TEXT("Profile is marked ready (IsReady)"), Gen->IsReady());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoadingProgressAdvances, "BurnoutRevenge.Game.Tier3.LoadingProgressIsValid",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGameLoadingProgressAdvances::RunTest(const FString&)
{
	UWorld* W = GetTestWorld();
	if (!TestNotNull(TEXT("PIE world"), W)) return false;

	TArray<AActor*> Gens;
	UGameplayStatics::GetAllActorsOfClass(W, ALevelGenerator::StaticClass(), Gens);
	if (!TestTrue(TEXT("LevelGenerator exists"), Gens.Num() > 0)) return false;

	ALevelGenerator* Gen = Cast<ALevelGenerator>(Gens[0]);
	float Progress = Gen->GetLoadingProgress();

	// Once IsReady, progress should be 1.0; while loading it should be 0..1
	TestTrue(FString::Printf(TEXT("Progress %.2f is in [0,1]"), Progress),
		Progress >= 0.f && Progress <= 1.f);

	if (Gen->IsReady())
		TestEqual(TEXT("Ready means progress == 1.0"), FMath::RoundToInt(Progress * 100), 100);

	return true;
}
