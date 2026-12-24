#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "BurnoutGameState.h"
#include "BurnoutHUD.generated.h"

UCLASS()
class BURNOUTREVENGE_API ABurnoutHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
	virtual void BeginPlay() override;

	void FlashNearMiss();
	void FlashTakedown();

	bool bShowLevelSelect = false;
	int32 SelectedLevel = 0;

private:
	void LoadCity(int32 Index);
	void DrawBar(float X, float Y, float Width, float Height, float Fill, FLinearColor Color);
	void DrawLevelSelect();
	void DrawGameHUD();
	void DrawDebugOverlay();

	UFUNCTION()
	void HandleKeyDown(FKey Key);

	float NearMissFlashTimer = 0.f;
	float TakedownFlashTimer = 0.f;
	int32 LastTakedownCount  = 0;
	int32 LastNearMissCount  = 0;

	bool bShowDebug = false;

	static const TArray<TPair<FString, FString>>& GetLevels();
};
