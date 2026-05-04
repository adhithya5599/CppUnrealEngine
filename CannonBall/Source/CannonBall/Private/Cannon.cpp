#include "Cannon.h"
#include "ProjectileBall.h"
#include "Components/ArrowComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "AimPreviewComponent.h"
#include "CBGameMode.h"

ACannon::ACannon()
{
    PrimaryActorTick.bCanEverTick = false;

    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);

    Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
    Body->SetupAttachment(Root);
    Body->SetCollisionProfileName(TEXT("BlockAll"));
    Body->SetSimulatePhysics(false);

    Muzzle = CreateDefaultSubobject<USceneComponent>(TEXT("Muzzle"));
    Muzzle->SetupAttachment(Body);

    MuzzleArrow = CreateDefaultSubobject<UArrowComponent>(TEXT("MuzzleArrow"));
    MuzzleArrow->SetupAttachment(Muzzle);
    MuzzleArrow->ArrowSize = 1.5f;

    SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
    SpringArm->SetupAttachment(Body);
    SpringArm->TargetArmLength = 800.f;
    SpringArm->SetRelativeRotation(FRotator(-30.f, 0.f, 0.f));
    SpringArm->bUsePawnControlRotation = false;
    SpringArm->bDoCollisionTest = false;
    SpringArm->bEnableCameraLag = true;
    SpringArm->CameraLagSpeed = 10.f;
    SpringArm->CameraLagMaxDistance = 50.f;

    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
    Camera->bUsePawnControlRotation = false;
    Camera->SetFieldOfView(NormalFOV);

    Movement = CreateDefaultSubobject<UFloatingPawnMovement>(TEXT("Movement"));
    Movement->UpdatedComponent = Body;

    // #TODO (HINT): Create the AimPreview component and set its Muzzle pointer.
    AimPreview = CreateDefaultSubobject<UAimPreviewComponent>(TEXT("AimPreview"));
    AimPreview->Muzzle = Muzzle;

    AutoPossessPlayer = EAutoReceiveInput::Player0;
}

void ACannon::BeginPlay()
{
    Super::BeginPlay();
    if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
    {
        if (PC->GetViewTarget() != this)
        {
            PC->SetViewTarget(this);
        }
    }
}

void ACannon::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
#if WITH_EDITOR
    if (bDebugDraw && GetWorld())
    {
        const FVector S = Muzzle->GetComponentLocation(); // #TODO (HINT): use Muzzle->GetComponentLocation()
        DrawDebugSphere(GetWorld(), S, 12.f, 12, FColor::Cyan, true, 0.f, 0, 1.5f);
        // #TODO (HINT): draw a short forward line from the muzzle (Muzzle->GetForwardVector() * 200.f)
        DrawDebugLine(GetWorld(), S, S + Muzzle->GetForwardVector(), FColor::Magenta, true, 0.f, 0, 1.5f);
    }
#endif
}

void ACannon::Fire(float AngleDeg, float SpeedMS)
{
    if (!bCanFire || !GetWorld()) return;
    if (!ProjectileClass)
    {
        UE_LOG(LogTemp, Error, TEXT("ProjectileClass not set on %s"), *GetName());
        return;
    }

    bCanFire = false;

    const FRotator LaunchRot = Muzzle->GetComponentRotation();
    const FRotator AimRot = LaunchRot + FRotator(AngleDeg, 0.f, 0.f);
    const FVector  Dir = AimRot.Vector();

    FTransform Xf = Muzzle->GetComponentTransform();
    Xf.AddToTranslation(Muzzle->GetForwardVector() * 20.f);

    FActorSpawnParameters Params;
    Params.Owner = this;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    if (AProjectileBall* Proj = GetWorld()->SpawnActor<AProjectileBall>(ProjectileClass, Xf, Params))
    {
        Proj->InitVelocity(Dir * SpeedMS);
        if (UPrimitiveComponent* RootPrim = Cast<UPrimitiveComponent>(Proj->GetRootComponent()))
        {
            RootPrim->IgnoreActorWhenMoving(this, true);
        }
    }

    // Notify GameMode that a shot was fired
    if (AGameModeBase* GM = GetWorld()->GetAuthGameMode())
    {
        if (ACBGameMode* CBGM = Cast<ACBGameMode>(GM))
        {
            CBGM->NotifyShotFired();
        }
    }

    // Update preview component’s aim (so HUD-only changes also reflect if you fire via keyboard)
    // #TODO (HINT): Keep the preview in sync with last fired values:
    // if (AimPreview) AimPreview-> Do Something;
    if (AimPreview)
    {
        AimPreview->SetAim(AngleDeg, SpeedMS);
    }

    FTimerHandle H;
    GetWorldTimerManager().SetTimer(H, this, &ACannon::ResetCanFire, FireCooldown, false);
}

void ACannon::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    check(PlayerInputComponent);
    PlayerInputComponent->BindAxis("MoveForward", this, &ACannon::MoveForward);
    PlayerInputComponent->BindAxis("MoveRight", this, &ACannon::MoveRight);
    PlayerInputComponent->BindAxis("Turn", this, &ACannon::TurnYaw);
    PlayerInputComponent->BindAxis("Zoom", this, &ACannon::ZoomAxis);

    PlayerInputComponent->BindAction("Fire", IE_Pressed, this, &ACannon::OnFirePressed);
    PlayerInputComponent->BindAction("Aim", IE_Pressed, this, &ACannon::OnAimPressed);
    PlayerInputComponent->BindAction("Aim", IE_Released, this, &ACannon::OnAimReleased);
}

void ACannon::OnFirePressed()
{
    // #TODO (HINT): Call Fire() and also update AimPreview.
    // if (AimPreview) AimPreview-> Do Something;
    Fire(DefaultAngleDeg, DefaultSpeedMS);
    if (AimPreview)
    {
        AimPreview->SetAim(DefaultAngleDeg, DefaultAngleDeg);
    }
}

void ACannon::MoveForward(float Value)
{
    if (FMath::IsNearlyZero(Value)) return;
    AddMovementInput(GetActorForwardVector(), Value);
}

void ACannon::MoveRight(float Value)
{
    if (FMath::IsNearlyZero(Value)) return;
    AddMovementInput(GetActorRightVector(), Value);
}

void ACannon::TurnYaw(float Value)
{
    if (FMath::IsNearlyZero(Value)) return;
    const float DeltaYaw = Value * TurnSpeedDegPerSec * GetWorld()->GetDeltaSeconds();
    AddActorWorldRotation(FRotator(0.f, DeltaYaw, 0.f));
}

void ACannon::ZoomAxis(float Value)
{
    if (FMath::IsNearlyZero(Value)) return;
    const float NewLen = FMath::Clamp(SpringArm->TargetArmLength - (Value * ZoomStep),
        MinArmLen, MaxArmLen);
    SpringArm->TargetArmLength = NewLen;
}

void ACannon::ApplyAimMode(bool bAiming)
{
    if (!Camera) return;
    Camera->SetFieldOfView(bAiming ? AimFOV : NormalFOV);
    TurnSpeedDegPerSec = bAiming ? AimTurnSpeed : NormalTurnSpeed;
}

void ACannon::OnAimPressed()
{
    ApplyAimMode(true);
    if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
    {
        PC->bShowMouseCursor = false;
        FInputModeGameOnly Mode;
        PC->SetInputMode(Mode);
        PC->SetIgnoreLookInput(false);
    }
}

void ACannon::OnAimReleased()
{
    ApplyAimMode(false);
    if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
    {
        PC->bShowMouseCursor = true;
        FInputModeGameAndUI Mode;
        Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PC->SetInputMode(Mode);
    }
}