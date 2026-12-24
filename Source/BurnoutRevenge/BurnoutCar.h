#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "BurnoutCar.generated.h"

class UCrashCameraComponent;
class UNearMissComponent;
class UAudioComponent;
class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;

UCLASS()
class BURNOUTREVENGE_API ABurnoutCar : public APawn
{
	GENERATED_BODY()

public:
	ABurnoutCar();

	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;
	virtual void NotifyHit(UPrimitiveComponent* MyComp, AActor* Other, UPrimitiveComponent* OtherComp,
		bool bSelfMoved, FVector HitLocation, FVector HitNormal, FVector NormalImpulse, const FHitResult& Hit) override;

	// ── Components ────────────────────────────────────────────────────────────
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UStaticMeshComponent* CarMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USpringArmComponent* SpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UCameraComponent* Camera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UCrashCameraComponent* CrashCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UNearMissComponent* NearMiss;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UAudioComponent* EngineAudio;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UAudioComponent* BoostAudio;

	// ── Physics tuning ────────────────────────────────────────────────────────
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics")
	float ThrottleAccel = 5000.f;     // cm/s² forward acceleration

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics")
	float BrakeAccel = 3000.f;        // cm/s² braking deceleration

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics")
	float SteerSpeed = 100.f;         // deg/s max yaw rate

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics")
	float LinearDamping = 0.3f;       // velocity drag coefficient

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics")
	float LateralFriction = 12.f;     // lateral grip (higher = less drift)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics")
	float Downforce = 300.f;          // cm/s² downward acceleration

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics")
	float MaxSpeedCmS = 5500.f;       // ~200 km/h

	// ── Boost ─────────────────────────────────────────────────────────────────
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boost")
	float BoostMultiplier = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boost")
	float BoostMaxCharge = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boost")
	float BoostDrainRate = 25.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Boost")
	float BoostChargePerNearMiss = 20.f;

	UPROPERTY(BlueprintReadOnly, Category="Boost")
	float BoostCharge = 0.f;

	UPROPERTY(BlueprintReadOnly, Category="Boost")
	bool bIsBoosting = false;

	// ── Audio ─────────────────────────────────────────────────────────────────
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio")
	float EnginePitchMin = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio")
	float EnginePitchMax = 1.8f;

	// ── Enhanced Input ────────────────────────────────────────────────────────
	UPROPERTY(VisibleAnywhere, Category="Input")
	UInputMappingContext* IMC_Car;

	UPROPERTY(VisibleAnywhere, Category="Input")
	UInputAction* IA_Forward;

	UPROPERTY(VisibleAnywhere, Category="Input")
	UInputAction* IA_Brake;

	UPROPERTY(VisibleAnywhere, Category="Input")
	UInputAction* IA_SteerLeft;

	UPROPERTY(VisibleAnywhere, Category="Input")
	UInputAction* IA_SteerRight;

	UPROPERTY(VisibleAnywhere, Category="Input")
	UInputAction* IA_Boost;

	UPROPERTY(VisibleAnywhere, Category="Input")
	UInputAction* IA_Restart;

	UPROPERTY(VisibleAnywhere, Category="Input")
	UInputAction* IA_CamPitchUp;

	UPROPERTY(VisibleAnywhere, Category="Input")
	UInputAction* IA_CamPitchDown;

	UPROPERTY(VisibleAnywhere, Category="Input")
	UInputAction* IA_CamYawLeft;

	UPROPERTY(VisibleAnywhere, Category="Input")
	UInputAction* IA_CamYawRight;

	// ── Public API ────────────────────────────────────────────────────────────
	float GetSpeedCmS()      const;
	float GetThrottleInput() const { return ThrottleInput; }
	float GetSteerInput()    const { return SteerInput; }
	float GetBrakeInput()    const { return BrakeInput; }
	bool  IsPhysicsActive()  const;
	void  AddBoostCharge(float Amount);

	// Used by AI subclass to drive the car
	void SetThrottleInput(float Val)  { ThrottleInput = FMath::Clamp(Val, -1.f, 1.f); }
	void SetSteeringInput(float Val)  { SteerInput    = FMath::Clamp(Val, -1.f, 1.f); }
	void SetBrakeInput(float Val)     { BrakeInput    = FMath::Clamp(Val,  0.f, 1.f); }

protected:
	virtual void BeginPlay() override;

private:
	float ThrottleInput  = 0.f;
	float SteerInput     = 0.f;
	float BrakeInput     = 0.f;
	int32 DebugTickCount = 0;

	// Camera orbit state (IJKL)
	float CamRelPitch   = -15.f;
	float CamRelYaw     = 0.f;
	float CamPitchInput = 0.f;
	float CamYawInput   = 0.f;

	void OnForwardPressed();
	void OnForwardReleased();
	void OnReversePressed();
	void OnReverseReleased();
	void OnSteerLeftPressed();
	void OnSteerLeftReleased();
	void OnSteerRightPressed();
	void OnSteerRightReleased();
	void OnBoostPressed();
	void OnBoostReleased();
	void OnRestartPressed();

	void OnCamPitchUpPressed();
	void OnCamPitchUpReleased();
	void OnCamPitchDownPressed();
	void OnCamPitchDownReleased();
	void OnCamYawLeftPressed();
	void OnCamYawLeftReleased();
	void OnCamYawRightPressed();
	void OnCamYawRightReleased();
};
