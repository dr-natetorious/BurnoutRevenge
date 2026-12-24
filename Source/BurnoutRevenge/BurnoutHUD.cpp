#include "BurnoutHUD.h"
#include "BurnoutCar.h"
#include "BurnoutGameMode.h"
#include "BurnoutGameState.h"
#include "LevelGenerator.h"
#include "LevelChunkManager.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"

const TArray<TPair<FString, FString>>& ABurnoutHUD::GetLevels()
{
	static TArray<TPair<FString, FString>> Levels = {
		{ TEXT("NYC Chinatown"),         TEXT("CityProfiles/nyc_chinatown.json") },
		{ TEXT("Hong Kong Nathan Road"), TEXT("CityProfiles/hk_nathan_road.json") },
		{ TEXT("Tokyo Shibuya"),         TEXT("CityProfiles/tokyo_shibuya.json") },
		{ TEXT("London City"),           TEXT("CityProfiles/london_city.json") },
		{ TEXT("Paris Champs-Elysees"), TEXT("CityProfiles/paris_champs.json") },
		{ TEXT("Chicago The Loop"),      TEXT("CityProfiles/chicago_loop.json") },
		{ TEXT("San Francisco"),         TEXT("CityProfiles/sf_downtown.json") },
		{ TEXT("Las Vegas Strip"),       TEXT("CityProfiles/lasvegas_strip.json") },
		{ TEXT("Miami South Beach"),     TEXT("CityProfiles/miami_southbeach.json") },
		{ TEXT("Singapore Marina Bay"), TEXT("CityProfiles/singapore_marina.json") },
		{ TEXT("Dubai Downtown"),        TEXT("CityProfiles/dubai_downtown.json") },
		{ TEXT("Sydney CBD"),            TEXT("CityProfiles/sydney_cbd.json") },
		{ TEXT("Barcelona Gothic"),      TEXT("CityProfiles/barcelona_gothic.json") },
		{ TEXT("Rome Colosseum"),        TEXT("CityProfiles/rome_colosseum.json") },
		{ TEXT("Seoul Gangnam"),         TEXT("CityProfiles/seoul_gangnam.json") },
		{ TEXT("Montreal Old Town"),     TEXT("CityProfiles/montreal_oldtown.json") },
		{ TEXT("Sao Paulo Paulista"),    TEXT("CityProfiles/saopaulo_paulista.json") },
		{ TEXT("Mumbai Marine Drive"),   TEXT("CityProfiles/mumbai_marinedrive.json") },
		{ TEXT("Bangkok Sukhumvit"),     TEXT("CityProfiles/bangkok_sukhumvit.json") },
		{ TEXT("Tokyo Odaiba"),          TEXT("CityProfiles/tokyo_odaiba.json") },
	};
	return Levels;
}

void ABurnoutHUD::BeginPlay()
{
	Super::BeginPlay();

	if (APlayerController* PC = GetOwningPlayerController())
	{
		PC->SetShowMouseCursor(false);
		PC->SetInputMode(FInputModeGameOnly());

		// Tab toggles city select overlay; Up/Down/Enter only used when overlay is open
		PC->InputComponent->BindKey(EKeys::Tab,   IE_Pressed, this, &ABurnoutHUD::HandleKeyDown);
		PC->InputComponent->BindKey(EKeys::Up,    IE_Pressed, this, &ABurnoutHUD::HandleKeyDown);
		PC->InputComponent->BindKey(EKeys::Down,  IE_Pressed, this, &ABurnoutHUD::HandleKeyDown);
		PC->InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &ABurnoutHUD::HandleKeyDown);
		PC->InputComponent->BindKey(EKeys::F1,    IE_Pressed, this, &ABurnoutHUD::HandleKeyDown);
	}

	// Auto-load NYC so the car can drive immediately
	bShowLevelSelect = false;
	LoadCity(0);
}

void ABurnoutHUD::LoadCity(int32 Index)
{
	const auto& Lvl = GetLevels()[Index];
	TArray<AActor*> Gens;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ALevelGenerator::StaticClass(), Gens);
	ALevelGenerator* Gen = Gens.Num() > 0
		? Cast<ALevelGenerator>(Gens[0])
		: GetWorld()->SpawnActor<ALevelGenerator>(ALevelGenerator::StaticClass(), FTransform::Identity);
	if (Gen)
		Gen->LoadCity(Lvl.Value, FPaths::GetBaseFilename(Lvl.Value));
}

void ABurnoutHUD::HandleKeyDown(FKey Key)
{
	if (Key == EKeys::F1)    { bShowDebug = !bShowDebug; return; }
	if (Key == EKeys::Tab)   { bShowLevelSelect = !bShowLevelSelect; return; }

	if (!bShowLevelSelect)
		return;

	const int32 Num = GetLevels().Num();
	if (Key == EKeys::Up)
		SelectedLevel = (SelectedLevel - 1 + Num) % Num;
	else if (Key == EKeys::Down)
		SelectedLevel = (SelectedLevel + 1) % Num;
	else if (Key == EKeys::Enter)
	{
		LoadCity(SelectedLevel);
		bShowLevelSelect = false;
	}
}

void ABurnoutHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
		return;

	if (bShowLevelSelect)
	{
		DrawLevelSelect();
		return;
	}

	// Show loading screen while city parses + first chunks stream in
	TArray<AActor*> Gens;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ALevelGenerator::StaticClass(), Gens);
	ALevelGenerator* Gen = Gens.Num() > 0 ? Cast<ALevelGenerator>(Gens[0]) : nullptr;
	if (Gen && Gen->IsLoading())
	{
		float W = Canvas->SizeX, H = Canvas->SizeY;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.9f), 0.f, 0.f, W, H);

		float Progress  = Gen->GetLoadingProgress();
		int32 Pct       = FMath::RoundToInt(Progress * 100.f);
		int32 Applied   = Gen->GetChunksApplied();
		int32 Target    = Gen->GetChunkTarget();

		float BarW = 400.f, BarH = 24.f;
		float BarX = W / 2.f - BarW / 2.f, BarY = H / 2.f + 20.f;
		DrawRect(FLinearColor(0.2f, 0.2f, 0.2f, 1.f), BarX, BarY, BarW, BarH);
		DrawRect(FLinearColor(1.f, 0.5f, 0.f, 1.f),   BarX + 2.f, BarY + 2.f, (BarW - 4.f) * Progress, BarH - 4.f);

		DrawText(FString::Printf(TEXT("GENERATING CITY  %d%%  (%d / %d chunks)"), Pct, Applied, Target),
			FLinearColor::White, W / 2.f - 200.f, H / 2.f - 20.f, GEngine->GetLargeFont(), 1.3f);

		if (bShowDebug)
			DrawDebugOverlay();
		return;
	}

	DrawGameHUD();

	if (bShowDebug)
		DrawDebugOverlay();
}

void ABurnoutHUD::DrawLevelSelect()
{
	float W = Canvas->SizeX;
	float H = Canvas->SizeY;

	// Dark overlay
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.85f), 0.f, 0.f, W, H);

	DrawText(TEXT("BURNOUT REVENGE"), FLinearColor(1.f, 0.3f, 0.f),
		W / 2.f - 200.f, 60.f, GEngine->GetLargeFont(), 2.5f);
	DrawText(TEXT("SELECT CITY"), FLinearColor::White,
		W / 2.f - 90.f, 140.f, GEngine->GetLargeFont(), 1.2f);
	DrawText(TEXT("UP / DOWN to choose    ENTER to load    TAB to close"),
		FLinearColor(0.6f, 0.6f, 0.6f), W / 2.f - 200.f, 175.f, nullptr, 1.f);

	const auto& Levels = GetLevels();
	float StartY = 220.f;
	float RowH = 36.f;

	for (int32 i = 0; i < Levels.Num(); i++)
	{
		bool bSelected = i == SelectedLevel;
		FLinearColor Color = bSelected ? FLinearColor(1.f, 0.8f, 0.f) : FLinearColor(0.8f, 0.8f, 0.8f);
		float Scale = bSelected ? 1.3f : 1.f;

		if (bSelected)
			DrawRect(FLinearColor(0.2f, 0.1f, 0.f, 0.7f), W / 2.f - 220.f, StartY + i * RowH - 4.f, 440.f, RowH);

		FString Label = bSelected ? FString(TEXT("> ")) + Levels[i].Key : TEXT("  ") + Levels[i].Key;
		DrawText(Label, Color, W / 2.f - 200.f, StartY + i * RowH, GEngine->GetLargeFont(), Scale);
	}
}

void ABurnoutHUD::DrawGameHUD()
{
	ABurnoutCar* Car = Cast<ABurnoutCar>(GetOwningPawn());
	ABurnoutGameState* GS = GetWorld()->GetGameState<ABurnoutGameState>();
	ABurnoutGameMode* GM = Cast<ABurnoutGameMode>(UGameplayStatics::GetGameMode(GetWorld()));

	float W = Canvas->SizeX;
	float H = Canvas->SizeY;
	float DT = GetWorld()->GetDeltaSeconds();

	if (GS)
	{
		if (GS->TakedownCount > LastTakedownCount) { TakedownFlashTimer = 1.f; LastTakedownCount = GS->TakedownCount; }
		if (GS->NearMissCount > LastNearMissCount) { NearMissFlashTimer = 0.5f; LastNearMissCount = GS->NearMissCount; }
		TakedownFlashTimer = FMath::Max(0.f, TakedownFlashTimer - DT);
		NearMissFlashTimer = FMath::Max(0.f, NearMissFlashTimer - DT);
	}

	if (NearMissFlashTimer > 0.f)
		DrawText(TEXT("NEAR MISS!"), FLinearColor(1.f, 1.f, 0.f, NearMissFlashTimer * 2.f),
			W / 2.f - 80.f, H / 2.f - 80.f, GEngine->GetLargeFont(), 1.8f);

	if (TakedownFlashTimer > 0.f)
		DrawText(TEXT("TAKEDOWN!"), FLinearColor(1.f, 0.2f, 0.f, TakedownFlashTimer),
			W / 2.f - 80.f, H / 2.f - 110.f, GEngine->GetLargeFont(), 2.f);

	if (Car)
	{
		float SpeedKMH = Car->GetSpeedCmS() * 0.036f;

		DrawText(FString::Printf(TEXT("%d km/h"), FMath::RoundToInt(SpeedKMH)),
			FLinearColor::White, W - 220.f, H - 80.f, GEngine->GetLargeFont(), 1.5f);

		float Fill = Car->BoostMaxCharge > 0.f ? Car->BoostCharge / Car->BoostMaxCharge : 0.f;
		FLinearColor BoostColor = Car->bIsBoosting ? FLinearColor(1.f, 0.5f, 0.f) : FLinearColor(0.f, 0.8f, 1.f);
		DrawText(TEXT("BOOST"), FLinearColor::White, W - 220.f, H - 120.f, nullptr, 1.f);
		DrawBar(W - 220.f, H - 105.f, 180.f, 18.f, Fill, BoostColor);
	}

	if (!GS)
		return;

	DrawText(FString::Printf(TEXT("TAKEDOWNS: %d"), GS->TakedownCount),
		FLinearColor(1.f, 0.3f, 0.f), 30.f, 30.f, GEngine->GetLargeFont(), 1.2f);
	DrawText(FString::Printf(TEXT("SCORE: %d"), GS->GetScore()),
		FLinearColor::White, 30.f, 60.f, nullptr, 1.f);

	if (GM && GM->GameType == EBurnoutGameType::RoadRage)
	{
		int32 Secs = FMath::CeilToInt(GS->TimeRemaining);
		DrawText(FString::Printf(TEXT("%d:%02d"), Secs / 60, Secs % 60),
			Secs < 30 ? FLinearColor::Red : FLinearColor::White,
			W / 2.f - 40.f, 30.f, GEngine->GetLargeFont(), 1.5f);
	}

	if (GS->bGameOver)
	{
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), 0.f, 0.f, W, H);
		DrawText(TEXT("GAME OVER"), FLinearColor::Red, W / 2.f - 150.f, H / 2.f - 60.f, GEngine->GetLargeFont(), 3.f);
		DrawText(FString::Printf(TEXT("SCORE: %d"), GS->GetScore()),
			FLinearColor::White, W / 2.f - 80.f, H / 2.f + 20.f, GEngine->GetLargeFont(), 1.5f);
		DrawText(FString::Printf(TEXT("TAKEDOWNS: %d"), GS->TakedownCount),
			FLinearColor(1.f, 0.3f, 0.f), W / 2.f - 80.f, H / 2.f + 60.f, nullptr, 1.f);
		DrawText(TEXT("Press R to Restart"), FLinearColor::White, W / 2.f - 100.f, H / 2.f + 90.f, nullptr, 1.f);
	}
}

void ABurnoutHUD::DrawDebugOverlay()
{
	const float X = 20.f;
	float Y = 20.f;
	const float LineH = 22.f;
	const FLinearColor BG(0.f, 0.f, 0.f, 0.7f);
	const FLinearColor OK(0.2f, 1.f, 0.2f);
	const FLinearColor BAD(1.f, 0.3f, 0.3f);
	const FLinearColor INFO(1.f, 1.f, 0.f);

	auto Line = [&](const FString& Txt, FLinearColor Col)
	{
		DrawRect(BG, X - 4.f, Y - 2.f, 460.f, LineH);
		DrawText(Txt, Col, X, Y, nullptr, 1.f);
		Y += LineH;
	};

	Line(TEXT("── F1 to hide debug ─────────────────────"), INFO);

	// ── Car ──────────────────────────────────────────────────────────────────
	ABurnoutCar* Car = Cast<ABurnoutCar>(GetOwningPawn());
	if (Car)
	{
		FVector Loc = Car->GetActorLocation();
		FVector Vel = Car->CarMesh->GetPhysicsLinearVelocity();
		float SpeedKMH = Car->GetSpeedCmS() * 0.036f;

		Line(FString::Printf(TEXT("CAR  loc=(%.0f, %.0f, %.0f)"), Loc.X, Loc.Y, Loc.Z), INFO);
		Line(FString::Printf(TEXT("     vel=(%.0f, %.0f, %.0f)  %.0f km/h"), Vel.X, Vel.Y, Vel.Z, SpeedKMH), INFO);
		Line(FString::Printf(TEXT("     throttle=%.2f  steer=%.2f  brake=%.2f"),
			Car->GetThrottleInput(), Car->GetSteerInput(), Car->GetBrakeInput()), INFO);
		Line(FString::Printf(TEXT("     physics=%s  possessed=%s"),
			Car->IsPhysicsActive() ? TEXT("YES") : TEXT("NO"),
			Car->GetController() ? TEXT("YES") : TEXT("NO")),
			Car->IsPhysicsActive() && Car->GetController() ? OK : BAD);
	}
	else
	{
		Line(TEXT("CAR  not found / not possessed"), BAD);

		// Show what pawn the controller actually has
		if (APlayerController* PC = GetOwningPlayerController())
		{
			APawn* Possessed = PC->GetPawn();
			Line(FString::Printf(TEXT("     PC possesses: %s"), *GetNameSafe(Possessed)), BAD);
		}
	}

	Y += 4.f;

	// ── Chunks ───────────────────────────────────────────────────────────────
	TArray<AActor*> Gens;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ALevelGenerator::StaticClass(), Gens);
	if (Gens.Num() > 0)
	{
		ALevelGenerator* Gen = Cast<ALevelGenerator>(Gens[0]);
		Line(FString::Printf(TEXT("CITY  ready=%s  loading=%s"),
			Gen->IsReady()   ? TEXT("YES") : TEXT("NO"),
			Gen->IsLoading() ? TEXT("YES") : TEXT("NO")),
			Gen->IsReady() ? OK : INFO);
		Line(FString::Printf(TEXT("      chunks: %d applied / %d target  (%d loaded)"),
			Gen->GetChunksApplied(), Gen->GetChunkTarget(), Gen->GetLoadedChunkCount()), INFO);
	}
	else
	{
		Line(TEXT("CITY  no LevelGenerator found"), BAD);
	}
}

void ABurnoutHUD::DrawBar(float X, float Y, float Width, float Height, float Fill, FLinearColor Color)
{
	DrawRect(FLinearColor(0.1f, 0.1f, 0.1f, 0.8f), X, Y, Width, Height);
	DrawRect(Color, X + 2.f, Y + 2.f, (Width - 4.f) * Fill, Height - 4.f);
}

void ABurnoutHUD::FlashNearMiss() { NearMissFlashTimer = 0.5f; }
void ABurnoutHUD::FlashTakedown() { TakedownFlashTimer = 1.f; }
