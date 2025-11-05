#include "FlyingPlayerShip.h"

// Sets default values
AFlyingPlayerShip::AFlyingPlayerShip()
{
    // Create camera boom
    SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
    SpringArm->SetupAttachment(RootComponent);
    SpringArm->TargetArmLength = 500.f;
    SpringArm->bEnableCameraLag = true;
    SpringArm->CameraLagSpeed = 5.f;
    SpringArm->bUsePawnControlRotation = false; 
    SpringArm->bInheritPitch = true;
    SpringArm->bInheritYaw = true;
    SpringArm->bInheritRoll = true;

    // Create camera
    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(SpringArm);
    FollowCamera->bUsePawnControlRotation = false;

    // Initialize inputs
    ThrottleInput = 0.f;
    StrafeInput = 0.f;
    PitchInput = 0.f;
    YawInput = 0.f;
    RollInput = 0.f;
    VerticalInput = 0.f;

	ShipMesh->SetUsingAbsoluteRotation(false);
}

void AFlyingPlayerShip::BeginPlay()
{
    Super::BeginPlay();
}

void AFlyingPlayerShip::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // Use inherited flight functions instead of AddMovementInput
    if (ThrottleInput != 0.f)
    {
        AddThrust(ThrottleInput);
    }
    if (VerticalInput != 0.f) 
    {
        AddVerticalThrust(VerticalInput);
    }
    if (StrafeInput != 0.f)
    {
        AddStrafe(StrafeInput);
    }
    if (YawInput != 0.f)
    {
        AddYaw(YawInput);
    }
    if (PitchInput != 0.f)
    {
        AddPitch(PitchInput);
    }
    if (RollInput != 0.f)
    {
        AddRoll(RollInput);
    }
}

// Input setters
void AFlyingPlayerShip::SetThrottle(float Value) { ThrottleInput = Value; }
void AFlyingPlayerShip::SetStrafe(float Value) { StrafeInput = Value; }
void AFlyingPlayerShip::SetVerticalInput(float Value) { VerticalInput = Value; }
void AFlyingPlayerShip::SetPitchInput(float Value) { PitchInput = Value; }
void AFlyingPlayerShip::SetYawInput(float Value) { YawInput = Value; }
void AFlyingPlayerShip::SetRollInput(float Value) { RollInput = Value; }