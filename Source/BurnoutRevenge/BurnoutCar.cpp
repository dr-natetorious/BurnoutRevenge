#include "BurnoutCar.h"
#include "BurnoutGameMode.h"
#include "CrashCameraComponent.h"
#include "NearMissComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InputComponent.h"
#include "Components/AudioComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

ABurnoutCar::ABurnoutCar()
{
	PrimaryActorTick.bCanEverTick = true;

	// ── Physics body ──────────────────────────────────────────────────────────
	CarMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CarMesh"));
	RootComponent = CarMesh;
	CarMesh->SetSimulatePhysics(true);
	CarMesh->SetCollisionProfileName(TEXT("PhysicsActor"));
	CarMesh->SetLinearDamping(0.05f);   // low — we handle drag in Tick
	CarMesh->SetAngularDamping(10.f);   // high — damps wobble; yaw set directly
	// Lock pitch and roll so the car can't tip over
	CarMesh->BodyInstance.bLockXRotation = true;
	CarMesh->BodyInstance.bLockYRotation = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
	{
		CarMesh->SetStaticMesh(CubeFinder.Object);
		// 4m long × 2m wide × 1m tall — rough car silhouette
		CarMesh->SetRelativeScale3D(FVector(4.f, 2.f, 1.f));
	}

	// ── Camera ────────────────────────────────────────────────────────────────
	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->TargetArmLength = 700.f;
	SpringArm->SetRelativeLocation(FVector(0.f, 0.f, 200.f));  // raised clear of box roof
	SpringArm->SetRelativeRotation(FRotator(-15.f, 0.f, 0.f));
	SpringArm->bUsePawnControlRotation = false;
	SpringArm->bInheritPitch = false;
	SpringArm->bInheritRoll  = false;
	SpringArm->bInheritYaw   = true;
	SpringArm->bDoCollisionTest = false;  // prevents camera clipping into geometry

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);

	// ── Game components ───────────────────────────────────────────────────────
	CrashCamera = CreateDefaultSubobject<UCrashCameraComponent>(TEXT("CrashCamera"));

	NearMiss = CreateDefaultSubobject<UNearMissComponent>(TEXT("NearMiss"));
	NearMiss->SetupAttachment(RootComponent);

	EngineAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("EngineAudio"));
	EngineAudio->SetupAttachment(RootComponent);
	EngineAudio->bAutoActivate = false;

	BoostAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("BoostAudio"));
	BoostAudio->SetupAttachment(RootComponent);
	BoostAudio->bAutoActivate = false;

	// ── Enhanced Input actions ────────────────────────────────────────────────
	IA_Forward    = CreateDefaultSubobject<UInputAction>(TEXT("IA_Forward"));
	IA_Forward->ValueType = EInputActionValueType::Boolean;

	IA_Brake      = CreateDefaultSubobject<UInputAction>(TEXT("IA_Brake"));
	IA_Brake->ValueType = EInputActionValueType::Boolean;

	IA_SteerLeft  = CreateDefaultSubobject<UInputAction>(TEXT("IA_SteerLeft"));
	IA_SteerLeft->ValueType = EInputActionValueType::Boolean;

	IA_SteerRight = CreateDefaultSubobject<UInputAction>(TEXT("IA_SteerRight"));
	IA_SteerRight->ValueType = EInputActionValueType::Boolean;

	IA_Boost      = CreateDefaultSubobject<UInputAction>(TEXT("IA_Boost"));
	IA_Boost->ValueType = EInputActionValueType::Boolean;

	IA_Restart    = CreateDefaultSubobject<UInputAction>(TEXT("IA_Restart"));
	IA_Restart->ValueType = EInputActionValueType::Boolean;

	IA_CamPitchUp   = CreateDefaultSubobject<UInputAction>(TEXT("IA_CamPitchUp"));
	IA_CamPitchUp->ValueType = EInputActionValueType::Boolean;
	IA_CamPitchDown = CreateDefaultSubobject<UInputAction>(TEXT("IA_CamPitchDown"));
	IA_CamPitchDown->ValueType = EInputActionValueType::Boolean;
	IA_CamYawLeft   = CreateDefaultSubobject<UInputAction>(TEXT("IA_CamYawLeft"));
	IA_CamYawLeft->ValueType = EInputActionValueType::Boolean;
	IA_CamYawRight  = CreateDefaultSubobject<UInputAction>(TEXT("IA_CamYawRight"));
	IA_CamYawRight->ValueType = EInputActionValueType::Boolean;

	IMC_Car = CreateDefaultSubobject<UInputMappingContext>(TEXT("IMC_Car"));
	IMC_Car->MapKey(IA_Forward,      EKeys::W);
	IMC_Car->MapKey(IA_Brake,        EKeys::S);
	IMC_Car->MapKey(IA_SteerLeft,    EKeys::A);
	IMC_Car->MapKey(IA_SteerRight,   EKeys::D);
	IMC_Car->MapKey(IA_Boost,        EKeys::SpaceBar);
	IMC_Car->MapKey(IA_Boost,        EKeys::LeftShift);
	IMC_Car->MapKey(IA_Restart,      EKeys::R);
	IMC_Car->MapKey(IA_CamPitchUp,   EKeys::I);
	IMC_Car->MapKey(IA_CamPitchDown, EKeys::K);
	IMC_Car->MapKey(IA_CamYawLeft,   EKeys::J);
	IMC_Car->MapKey(IA_CamYawRight,  EKeys::L);

	AutoPossessPlayer = EAutoReceiveInput::Player0;
}

void ABurnoutCar::BeginPlay()
{
	Super::BeginPlay();
	BoostCharge = BoostMaxCharge * 0.3f;
	if (EngineAudio->Sound)
		EngineAudio->Play();

	// ── Bright car material so the box is unmissable ─────────────────────────
	if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(
		nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial_Inst.BasicShapeMaterial_Inst")))
	{
		UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Base, this);
		Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.35f, 0.f)); // orange
		CarMesh->SetMaterial(0, Mat);
	}

	// ── Register Enhanced Input mapping context ────────────────────────────────
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Sub =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Sub->AddMappingContext(IMC_Car, 0);
			UE_LOG(LogTemp, Warning, TEXT("[BurnoutCar] Enhanced Input mapping context registered"));
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("[BurnoutCar] No EnhancedInputLocalPlayerSubsystem — input will not work!"));
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[BurnoutCar] No PlayerController in BeginPlay — mapping context not registered!"));
	}

	// ── Spawn diagnostics ─────────────────────────────────────────────────────
	FVector Loc = GetActorLocation();
	UE_LOG(LogTemp, Warning, TEXT("[BurnoutCar] BeginPlay — location=(%.0f, %.0f, %.0f)"), Loc.X, Loc.Y, Loc.Z);
	UE_LOG(LogTemp, Warning, TEXT("[BurnoutCar] Controller=%s"), *GetNameSafe(GetController()));
	UE_LOG(LogTemp, Warning, TEXT("[BurnoutCar] SimulatingPhysics=%d"), CarMesh->IsSimulatingPhysics() ? 1 : 0);

	TArray<AActor*> AllPawns;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APawn::StaticClass(), AllPawns);
	UE_LOG(LogTemp, Warning, TEXT("[BurnoutCar] Total pawns in world: %d"), AllPawns.Num());
}

void ABurnoutCar::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Log first 5 ticks to confirm physics + input are live
	if (DebugTickCount < 5)
	{
		UE_LOG(LogTemp, Warning, TEXT("[BurnoutCar] Tick %d — SimPhysics=%d Controller=%s Throttle=%.2f"),
			DebugTickCount, CarMesh->IsSimulatingPhysics() ? 1 : 0,
			*GetNameSafe(GetController()), ThrottleInput);
		DebugTickCount++;
	}

	FVector Velocity = CarMesh->GetPhysicsLinearVelocity();
	float   Speed    = Velocity.Size();
	FVector Forward  = GetActorForwardVector();
	FVector Right    = GetActorRightVector();

	// ── Throttle / reverse ────────────────────────────────────────────────────
	float BoostMult = (bIsBoosting && BoostCharge > 0.f) ? BoostMultiplier : 1.f;
	if (ThrottleInput != 0.f)
		CarMesh->AddForce(Forward * ThrottleInput * ThrottleAccel * BoostMult, NAME_None, true);

	// ── Braking ───────────────────────────────────────────────────────────────
	if (BrakeInput > 0.f && Speed > 10.f)
		CarMesh->AddForce(-Velocity.GetSafeNormal() * BrakeInput * BrakeAccel, NAME_None, true);

	// ── Lateral friction (grip) ───────────────────────────────────────────────
	float LateralVel = FVector::DotProduct(Velocity, Right);
	CarMesh->AddForce(-Right * LateralVel * LateralFriction, NAME_None, true);

	// ── Linear drag (terminal velocity) ───────────────────────────────────────
	CarMesh->AddForce(-Velocity * LinearDamping, NAME_None, true);

	// ── Downforce (keep glued to ground) ─────────────────────────────────────
	CarMesh->AddForce(FVector::DownVector * Downforce, NAME_None, true);

	// ── Steering — set yaw rate directly for snappy arcade response ───────────
	if (Speed > 50.f)
	{
		float SpeedFraction = FMath::Clamp(Speed / 2000.f, 0.2f, 1.f);
		float YawRate = SteerInput * SteerSpeed * SpeedFraction;
		FVector AngVel = CarMesh->GetPhysicsAngularVelocityInDegrees();
		CarMesh->SetPhysicsAngularVelocityInDegrees(FVector(AngVel.X, AngVel.Y, YawRate));
	}

	// ── Speed cap ─────────────────────────────────────────────────────────────
	if (Speed > MaxSpeedCmS)
		CarMesh->SetPhysicsLinearVelocity(Velocity.GetSafeNormal() * MaxSpeedCmS);

	// ── Camera orbit (IJKL) ──────────────────────────────────────────────────
	if (CamPitchInput != 0.f || CamYawInput != 0.f)
	{
		CamRelPitch = FMath::Clamp(CamRelPitch + CamPitchInput * 60.f * DeltaTime, -80.f, -2.f);
		CamRelYaw  += CamYawInput * 90.f * DeltaTime;
		SpringArm->SetRelativeRotation(FRotator(CamRelPitch, CamRelYaw, 0.f));
	}

	// ── Boost drain ───────────────────────────────────────────────────────────
	if (bIsBoosting && BoostCharge > 0.f)
	{
		BoostCharge = FMath::Max(0.f, BoostCharge - BoostDrainRate * DeltaTime);
		if (BoostCharge <= 0.f)
		{
			bIsBoosting = false;
			if (BoostAudio->IsPlaying()) BoostAudio->Stop();
		}
	}

	// ── Engine audio pitch ────────────────────────────────────────────────────
	if (EngineAudio->IsPlaying())
	{
		float Pitch = FMath::Lerp(EnginePitchMin, EnginePitchMax,
			FMath::Clamp(Speed / MaxSpeedCmS, 0.f, 1.f));
		EngineAudio->SetPitchMultiplier(Pitch);
	}
}

float ABurnoutCar::GetSpeedCmS() const
{
	return CarMesh->GetPhysicsLinearVelocity().Size();
}

bool ABurnoutCar::IsPhysicsActive() const
{
	return CarMesh && CarMesh->IsSimulatingPhysics();
}

void ABurnoutCar::NotifyHit(UPrimitiveComponent* MyComp, AActor* Other, UPrimitiveComponent* OtherComp,
	bool bSelfMoved, FVector HitLocation, FVector HitNormal, FVector NormalImpulse, const FHitResult& Hit)
{
	Super::NotifyHit(MyComp, Other, OtherComp, bSelfMoved, HitLocation, HitNormal, NormalImpulse, Hit);
	CrashCamera->TriggerCrash(NormalImpulse);
}

void ABurnoutCar::SetupPlayerInputComponent(UInputComponent* InputComponent)
{
	UE_LOG(LogTemp, Warning, TEXT("[BurnoutCar] SetupPlayerInputComponent — %s"), *GetNameSafe(InputComponent));

	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent);
	if (!EIC)
	{
		UE_LOG(LogTemp, Error, TEXT("[BurnoutCar] InputComponent is NOT UEnhancedInputComponent — bindings skipped!"));
		return;
	}

	EIC->BindAction(IA_Forward,    ETriggerEvent::Started,   this, &ABurnoutCar::OnForwardPressed);
	EIC->BindAction(IA_Forward,    ETriggerEvent::Completed, this, &ABurnoutCar::OnForwardReleased);
	EIC->BindAction(IA_Brake,      ETriggerEvent::Started,   this, &ABurnoutCar::OnReversePressed);
	EIC->BindAction(IA_Brake,      ETriggerEvent::Completed, this, &ABurnoutCar::OnReverseReleased);
	EIC->BindAction(IA_SteerLeft,  ETriggerEvent::Started,   this, &ABurnoutCar::OnSteerLeftPressed);
	EIC->BindAction(IA_SteerLeft,  ETriggerEvent::Completed, this, &ABurnoutCar::OnSteerLeftReleased);
	EIC->BindAction(IA_SteerRight, ETriggerEvent::Started,   this, &ABurnoutCar::OnSteerRightPressed);
	EIC->BindAction(IA_SteerRight, ETriggerEvent::Completed, this, &ABurnoutCar::OnSteerRightReleased);
	EIC->BindAction(IA_Boost,      ETriggerEvent::Started,   this, &ABurnoutCar::OnBoostPressed);
	EIC->BindAction(IA_Boost,      ETriggerEvent::Completed, this, &ABurnoutCar::OnBoostReleased);
	EIC->BindAction(IA_Restart,      ETriggerEvent::Started,   this, &ABurnoutCar::OnRestartPressed);
	EIC->BindAction(IA_CamPitchUp,   ETriggerEvent::Started,   this, &ABurnoutCar::OnCamPitchUpPressed);
	EIC->BindAction(IA_CamPitchUp,   ETriggerEvent::Completed, this, &ABurnoutCar::OnCamPitchUpReleased);
	EIC->BindAction(IA_CamPitchDown, ETriggerEvent::Started,   this, &ABurnoutCar::OnCamPitchDownPressed);
	EIC->BindAction(IA_CamPitchDown, ETriggerEvent::Completed, this, &ABurnoutCar::OnCamPitchDownReleased);
	EIC->BindAction(IA_CamYawLeft,   ETriggerEvent::Started,   this, &ABurnoutCar::OnCamYawLeftPressed);
	EIC->BindAction(IA_CamYawLeft,   ETriggerEvent::Completed, this, &ABurnoutCar::OnCamYawLeftReleased);
	EIC->BindAction(IA_CamYawRight,  ETriggerEvent::Started,   this, &ABurnoutCar::OnCamYawRightPressed);
	EIC->BindAction(IA_CamYawRight,  ETriggerEvent::Completed, this, &ABurnoutCar::OnCamYawRightReleased);

	UE_LOG(LogTemp, Warning, TEXT("[BurnoutCar] Enhanced Input bindings registered"));
}

void ABurnoutCar::OnForwardPressed()
{
	UE_LOG(LogTemp, Warning, TEXT("[BurnoutCar] W pressed — throttle=1"));
	ThrottleInput = 1.f;
	BrakeInput    = 0.f;
}
void ABurnoutCar::OnForwardReleased() { if (ThrottleInput > 0.f) ThrottleInput = 0.f; }

void ABurnoutCar::OnReversePressed()
{
	UE_LOG(LogTemp, Warning, TEXT("[BurnoutCar] S pressed — checking speed for brake/reverse"));
	float ForwardSpeed = FVector::DotProduct(CarMesh->GetPhysicsLinearVelocity(), GetActorForwardVector());
	if (ForwardSpeed > 100.f)
	{
		BrakeInput    = 1.f;   // braking
		ThrottleInput = 0.f;
	}
	else
	{
		ThrottleInput = -1.f;  // reversing
		BrakeInput    = 0.f;
	}
}
void ABurnoutCar::OnReverseReleased() { ThrottleInput = 0.f; BrakeInput = 0.f; }

void ABurnoutCar::OnSteerLeftPressed()   { SteerInput = -1.f; }
void ABurnoutCar::OnSteerLeftReleased()  { if (SteerInput < 0.f) SteerInput = 0.f; }
void ABurnoutCar::OnSteerRightPressed()  { SteerInput =  1.f; }
void ABurnoutCar::OnSteerRightReleased() { if (SteerInput > 0.f) SteerInput = 0.f; }

void ABurnoutCar::AddBoostCharge(float Amount)
{
	BoostCharge = FMath::Min(BoostMaxCharge, BoostCharge + Amount);
}

void ABurnoutCar::OnBoostPressed()
{
	if (BoostCharge > 0.f)
	{
		bIsBoosting = true;
		if (BoostAudio->Sound && !BoostAudio->IsPlaying())
			BoostAudio->Play();
	}
}

void ABurnoutCar::OnBoostReleased()
{
	bIsBoosting = false;
}

void ABurnoutCar::OnRestartPressed()
{
	if (ABurnoutGameMode* GM = Cast<ABurnoutGameMode>(UGameplayStatics::GetGameMode(GetWorld())))
		GM->RestartGame();
}

void ABurnoutCar::OnCamPitchUpPressed()   { CamPitchInput =  1.f; }
void ABurnoutCar::OnCamPitchUpReleased()  { if (CamPitchInput > 0.f) CamPitchInput = 0.f; }
void ABurnoutCar::OnCamPitchDownPressed() { CamPitchInput = -1.f; }
void ABurnoutCar::OnCamPitchDownReleased(){ if (CamPitchInput < 0.f) CamPitchInput = 0.f; }
void ABurnoutCar::OnCamYawLeftPressed()   { CamYawInput   = -1.f; }
void ABurnoutCar::OnCamYawLeftReleased()  { if (CamYawInput < 0.f) CamYawInput = 0.f; }
void ABurnoutCar::OnCamYawRightPressed()  { CamYawInput   =  1.f; }
void ABurnoutCar::OnCamYawRightReleased() { if (CamYawInput > 0.f) CamYawInput = 0.f; }
