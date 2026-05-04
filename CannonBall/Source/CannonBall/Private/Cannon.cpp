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

    // head anchor + prop
    HeadAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("HeadAnchor"));
    HeadAnchor->SetupAttachment(Body);
    HeadAnchor->SetRelativeLocation(FVector(0, 0, 80));   // tweak as needed

    HeadProp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadProp"));
    HeadProp->SetupAttachment(HeadAnchor);
    HeadProp->SetCollisionProfileName(TEXT("NoCollision"));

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
    AlignProp(); // compute prop final transform each construction
#if WITH_EDITOR
    if (bDebugDraw && GetWorld())
    {
        const FVector S = Muzzle->GetComponentLocation();
        DrawDebugSphere(GetWorld(), S, 12.f, 12, FColor::Cyan, true, 0.f, 0, 1.5f);
        DrawDebugLine(GetWorld(), S, S + Muzzle->GetForwardVector() * 200.f, FColor::Yellow, true, 0.f, 0, 2.f);
    }
#endif
}

void ACannon::AlignProp()
{
    if (!HeadAnchor || !HeadProp) return;

    // Final = HeadAnchorWorld (A) * PropOffset (B). “Apply A then B”
    const FTransform A = HeadAnchor->GetComponentTransform();
    const FTransform B = PropOffset;

    const FTransform Final =
        FTransform(B.GetRotation() * A.GetRotation(),
            A.TransformPosition(B.GetLocation()),
            A.GetScale3D() * B.GetScale3D());

    HeadProp->SetWorldTransform(Final);
}

// (Fire/Movement/Input code unchanged
void ACannon::Fire(float AngleDeg, float SpeedMS)
{
    // #TODO: hook CurrentAngleDeg, CurrentSpeedMS up with the class member variables
    // after you have defined in Cannon.h
    CurrentAngleDeg = AngleDeg;
    CurrentSpeedMS = SpeedMS;

    if (!bCanFire || !GetWorld()) return;
    if (!ProjectileClass) { UE_LOG(LogTemp, Error, TEXT("ProjectileClass not set on %s"), *GetName()); return; }

    bCanFire = false;

    // do the actual spawn/notify
    SpawnOneProjectile(AngleDeg, SpeedMS);

    // normal fire cooldown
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
    // #TODO:
    PlayerInputComponent->BindAction("RapidFire", IE_Pressed, this, &ACannon::OnRapidFirePressed);
}

void ACannon::OnFirePressed()
{
    Fire(DefaultAngleDeg, DefaultSpeedMS);
    if (AimPreview) AimPreview->SetAim(DefaultAngleDeg, DefaultSpeedMS);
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

// #TODO: uncomment after defining in Cannon.h
bool ACannon::IsRapidFireReady() const
{
    const UWorld* W = GetWorld();
    const double Now = W ? W->GetTimeSeconds() : 0.0;
    return Now >= NextRapidFireReadyTime && !GetWorld()->GetTimerManager().IsTimerActive(RapidFireTimerHandle);
}

// #TODO: uncomment after defining in Cannon.h
void ACannon::OnRapidFirePressed()
{
    if (!IsRapidFireReady()) return;

    // Snapshot the current GUI aim *now*
    if (AimPreview)
    {
        this->CurrentAngleDeg = AimPreview->GetAngleDeg();
        this->CurrentSpeedMS = AimPreview->GetSpeedMS();
    }

    // #TODO:
    RapidFireShotsRemaining = RapidFireCount;
    this->SpawnOneProjectile(CurrentAngleDeg, CurrentSpeedMS);
    --RapidFireShotsRemaining;
    if (RapidFireShotsRemaining > 0)
    {
        GetWorldTimerManager().SetTimer(RapidFireTimerHandle, this, &ACannon::DoRapidFireShot, RapidFireShotInterval, true);
    }  
    NextRapidFireReadyTime = GetWorld()->GetTimeSeconds() + RapidFireCooldown;
}

void ACannon::DoRapidFireShot()
{
    // #TODO:
    this->SpawnOneProjectile(CurrentAngleDeg, CurrentSpeedMS);
    --RapidFireShotsRemaining;
    if (RapidFireShotsRemaining <= 0)
    {
        GetWorldTimerManager().ClearTimer(RapidFireTimerHandle);
    }
}

void ACannon::SpawnOneProjectile(float AngleDeg, float SpeedMS)
{
    if (!GetWorld() || !ProjectileClass || !Muzzle) return;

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

    // Notify GameMode (same as Fire)
    if (AGameModeBase* GM = GetWorld()->GetAuthGameMode())
    {
        if (ACBGameMode* CBGM = Cast<ACBGameMode>(GM))
        {
            CBGM->NotifyShotFired();
        }
    }
}

bool ACannon::IsRapidFireReadBP() const
{
    return false;
}

float ACannon::GetRapidFireCoolDown() const
{
    return 0.0f;
}

// #TODO: uncomment after defining in Cannon.h
float ACannon::GetRapidFireRemaining() const
{
    // #TODO:
   return static_cast<float>(FMath::Max(0.f, NextRapidFireReadyTime - GetWorld()->GetTimeSeconds()));
}

float ACannon::GetRapidFireProgress() const
{
    // #TODO:
    if (RapidFireCooldown <= 0.f)
    {
        return 1.f;
    }
    float Progress = 1.f - FMath::Clamp(GetRapidFireRemaining() / RapidFireCooldown, 0, 1);
    UE_LOG(LogTemp, Display, TEXT("Progress is %f"), Progress);
    return Progress;
}