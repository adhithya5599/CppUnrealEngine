#include "Cannon.h"
#include "ProjectileBall.h"
#include "Components/ArrowComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "AimPreviewComponent.h"
#include "HealthComponent.h"
#include "CBGameMode.h"
#include "Components/SphereComponent.h"

// ======= Local Command objects  =======
class IFireCommand
{
public:
    virtual ~IFireCommand() = default;
    virtual void Execute(class ACannon& Cannon) = 0;
};

class CmdFireNormal : public IFireCommand
{
public:
    virtual void Execute(ACannon& Cannon) override
    {
        Cannon.Fire(45.f, 800.f);
    }
};

class CmdFireRapid : public IFireCommand
{
public:
    virtual void Execute(ACannon& Cannon) override
    {
        Cannon.OnRapidFirePressed();
    }
};

class CmdFireCharged : public IFireCommand
{
public:
    virtual void Execute(ACannon& Cannon) override
    {
        // Slightly stronger shot (example), still uses existing Fire pipeline
        Cannon.Fire(45.f, 1100.f);
    }
};

// ======= Local State objects (Enter/Update/Exit + color feedback) =======
class ICannonState
{
public:
    virtual ~ICannonState() = default;
    virtual void Enter(class ACannon& Cannon) = 0;
    virtual void Update(class ACannon& Cannon, float /*DeltaTime*/) { (void)Cannon; }
    virtual void Exit(class ACannon& Cannon) = 0;
};

namespace CannonColors
{
    static const FLinearColor Idle = FLinearColor(0.2f, 0.8f, 0.2f);
    static const FLinearColor Aiming = FLinearColor(0.2f, 0.6f, 1.0f);
    static const FLinearColor Reloading = FLinearColor(1.0f, 0.8f, 0.2f);
    static const FLinearColor Overheated = FLinearColor(1.0f, 0.2f, 0.2f);
}

class State_Idle : public ICannonState
{
public:
    virtual void Enter(ACannon& Cannon) override { Cannon.SetCannonColor(CannonColors::Idle); }
    virtual void Exit(ACannon& /*Cannon*/) override {}
};

class State_Aiming : public ICannonState
{
public:
    virtual void Enter(ACannon& Cannon) override { Cannon.SetCannonColor(CannonColors::Aiming); }
    virtual void Exit(ACannon& /*Cannon*/) override {}
};

class State_Reloading : public ICannonState
{
    float Elapsed = 0.f;
    float ReloadTime = 0.45f;
public:
    virtual void Enter(ACannon& Cannon) override
    {
        Elapsed = 0.f;
        Cannon.SetCannonColor(CannonColors::Reloading);
    }
    virtual void Update(ACannon& Cannon, float DeltaTime) override
    {
        Elapsed += DeltaTime;
        if (Elapsed >= ReloadTime)
        {
            Cannon.ChangeState(Cannon.GetIdleState());
        }
    }
    virtual void Exit(ACannon& /*Cannon*/) override {}
};

class State_Overheated : public ICannonState
{
    float Elapsed = 0.f;
    float Cooldown = 2.0f;
public:
    virtual void Enter(ACannon& Cannon) override
    {
        Elapsed = 0.f;
        Cannon.SetCannonColor(CannonColors::Overheated);
        Cannon.BlockFiring(true);
    }
    virtual void Update(ACannon& Cannon, float DeltaTime) override
    {
        Elapsed += DeltaTime;
        if (Elapsed >= Cooldown)
        {
            Cannon.BlockFiring(false);
            Cannon.ResetHeat();
            Cannon.ChangeState(Cannon.GetIdleState());
        }
    }
    virtual void Exit(ACannon& Cannon) override 
    {
        Cannon.BlockFiring(false);
    }
};

ACannon::ACannon()
{
    PrimaryActorTick.bCanEverTick = true;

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

    // Create states (kept local to file)
    StateIdle = new State_Idle();
    StateAiming = new State_Aiming();
    StateReloading = new State_Reloading();
    StateOverheated = new State_Overheated();

    ProximityTrigger = CreateDefaultSubobject<USphereComponent>(TEXT("ProximityTrigger"));
    ProximityTrigger->SetupAttachment(RootComponent);
    ProximityTrigger->InitSphereRadius(250.0f);
    ProximityTrigger->SetCollisionProfileName(TEXT("OverlapAll"));
    ProximityTrigger->SetGenerateOverlapEvents(true);
}

void ACannon::BeginPlay()
{
    Super::BeginPlay();

    // Create a DMI for color feedback (on Body slot 0)
    if (Body && Body->GetNumMaterials() > 0)
    {
        BodyDMI = Body->CreateAndSetMaterialInstanceDynamic(0);
    }

    // Enter Idle state at start
    ChangeState(GetIdleState());

    // #TODO:
    ProximityTrigger->OnComponentBeginOverlap.AddDynamic(this, &ACannon::OnProximityBeginOverlap);

    if (Body && Body->GetNumMaterials() > 0)
    {
        DynMaterial = Body->CreateAndSetMaterialInstanceDynamic(0);
        DynMaterial->GetVectorParameterValue(TEXT("BaseEmissive"), OriginalEmissiveColor);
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

void ACannon::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (bCharging)
    {
        ChargeTime = FMath::Min(ChargeTime + DeltaTime, MaxChargeTime);

        // live-charged speed for the preview
        const float Alpha = (MaxChargeTime > 0.f) ? FMath::Clamp(ChargeTime / MaxChargeTime, 0.f, 1.f) : 1.f;
        const float LiveSpeed = FMath::Lerp(ChargedMinSpeedMS, ChargedMaxSpeedMS, Alpha);

        // Read current aim angle (from your AimPreview if available)
        float AngleDeg = CurrentAngleDeg;
        if (AimPreview)
        {
            AngleDeg = AimPreview->GetAngleDeg();
            AimPreview->SetAim(AngleDeg, LiveSpeed);   // <-- feed preview continuously
        }
    }

    if (CurrentState)
    {
        CurrentState->Update(*this, DeltaTime);
    }
}

void ACannon::PossessedBy(AController* NewController)
{
    Super::PossessedBy(NewController);

    if (APlayerController* PC = Cast<APlayerController>(NewController))
    {
        PC->SetViewTarget(this);
    }
}

void ACannon::AlignProp()
{
    if (!HeadAnchor || !HeadProp) return;

    // Final = HeadAnchorWorld (A) * PropOffset (B). “Apply A then B” as per slides.
    const FTransform A = HeadAnchor->GetComponentTransform();
    const FTransform B = PropOffset;

    const FTransform Final =
        FTransform(B.GetRotation() * A.GetRotation(),
            A.TransformPosition(B.GetLocation()),
            A.GetScale3D() * B.GetScale3D());

    HeadProp->SetWorldTransform(Final);
}

// #TODO: implement OnProximityBeginOverlap() here
void ACannon::OnProximityBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    if (!OtherActor) return;

    AProjectileBall* ProjectileBall = Cast<AProjectileBall>(OtherActor);
    if (!ProjectileBall) return;

    if (!ProjectileBall->GetShooter()) return;
 
    //Ignore self shots
    if (this == ProjectileBall->GetShooter()) return;

    AController* CurrentController = this->GetInstigatorController();
    AController* OtherController = ProjectileBall->GetShooter()->GetInstigatorController();

    if (OtherController == CurrentController) return;
    
    ++HitCount;
    if (HitCount >= ParalysisThreshold && !bParalyzed)
    {
        SetParalyzed(true);
        GetWorld()->GetTimerManager().SetTimer(BlinkTimerHandle, this, &ACannon::RecoverFromParalysis, ParalysisCooldown, false);
    }

}

// #TODO: implement SetParalyzed() here
void ACannon::SetParalyzed(bool bIsParalyzed)
{
    bParalyzed = bIsParalyzed;
    
    if (!DynMaterial) return;
    
    static const FName Param(TEXT("BaseEmissive"));
    bParalyzed ? DynMaterial->SetVectorParameterValue(Param, FLinearColor::White) : DynMaterial->SetVectorParameterValue(Param, OriginalEmissiveColor);
}

void ACannon::RecoverFromParalysis()
{
    UE_LOG(LogTemp, Warning, TEXT("%s recovered from paralysis!"), *GetName());
    // #TODO:
    SetParalyzed(false);
    HitCount = 0;
    GetWorld()->GetTimerManager().ClearTimer(BlinkTimerHandle);
}

// ======= tiny helpers for state machine =======
void ACannon::SetCannonColor(const FLinearColor& Color)
{
    if (BodyDMI)
    {
        static const FName Param(TEXT("TintColor"));
        BodyDMI->SetVectorParameterValue(Param, Color);
    }
}

void ACannon::ChangeState(ICannonState* NextState)
{
    if (CurrentState == NextState) return;
    if (CurrentState) CurrentState->Exit(*this);
    CurrentState = NextState;

    // SAFETY: when going to Idle, guarantee the fire gates are open
    if (CurrentState == GetIdleState())
    {
        BlockFiring(false);
        ResetCanFire();
    }

    if (CurrentState) CurrentState->Enter(*this);
}

ICannonState* ACannon::GetIdleState() { return StateIdle; }
ICannonState* ACannon::GetAimingState() { return StateAiming; }
ICannonState* ACannon::GetReloadingState() { return StateReloading; }
ICannonState* ACannon::GetOverheatedState() { return StateOverheated; }

// ======= ORIGINAL firing logic with tiny state hooks (heat + transitions) =======
void ACannon::Fire(float AngleDeg, float SpeedMS)
{
    //TODO:
    if (bParalyzed)
    {
        UE_LOG(LogTemp, Log, TEXT("Cannon is Paralyzed"));
        return;
    }

    CurrentAngleDeg = AngleDeg;
    CurrentSpeedMS = SpeedMS;

    if (!GetWorld())
    {
        return;
    }
    if (!ProjectileClass)
    {
        return;
    }
    if (!bCanFire)
    {
        return;
    }
    if (IsFiringBlocked())
    {
        return;
    }

    bCanFire = false;

    // Internal-only spawn
    bInternalSpawnGuard = true;
    SpawnOneProjectile(AngleDeg, SpeedMS);
    bInternalSpawnGuard = false;

    // Heat/state handling
    AddHeat(HeatPerShot);
    if (GetHeat() >= 1.0f)
    {
        ChangeState(GetOverheatedState());
    }
    else
    {
        ChangeState(GetReloadingState());
    }

    // Fire cooldown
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
    PlayerInputComponent->BindAction("RapidFire", IE_Pressed, this, &ACannon::OnRapidFirePressed);
    PlayerInputComponent->BindAction("ChargedFire", IE_Pressed, this, &ACannon::OnChargedFirePressed);
    PlayerInputComponent->BindAction("ChargedFire", IE_Released, this, &ACannon::OnChargedFireReleased);


    // Command pattern binds (maps actions to objects)
    BindCommands();
}

void ACannon::BindCommands()
{
    // Keep objects around for the session
    CommandBindings.Add("FireNormal", new CmdFireNormal());
    CommandBindings.Add("FireRapid", new CmdFireRapid());
    CommandBindings.Add("FireCharged", new CmdFireCharged());
}

void ACannon::HandleAction(FName Action)
{
    if (IFireCommand** Cmd = CommandBindings.Find(Action))
    {
        if (*Cmd)
        {
            (*Cmd)->Execute(*this);
        }
    }
}

// Optional mappers if you want to bind actions in project settings:
void ACannon::OnFireNormal() { HandleAction("FireNormal"); }
void ACannon::OnFireRapid() { HandleAction("FireRapid"); }
void ACannon::OnFireCharged() { HandleAction("FireCharged"); }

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

    // State hint: move to Aiming while held, Idle when released
    ChangeState(bAiming ? GetAimingState() : GetIdleState());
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

bool ACannon::IsRapidFireReady() const
{
    const UWorld* W = GetWorld();
    const double Now = W ? W->GetTimeSeconds() : 0.0;
    return Now >= NextRapidFireReadyTime && !GetWorld()->GetTimerManager().IsTimerActive(RapidFireTimerHandle);
}

void ACannon::OnRapidFirePressed()
{
    if (!IsRapidFireReady()) return;
    if (IsFiringBlocked()) return;

    // Snapshot the current GUI aim *now*
    if (AimPreview)
    {
        CurrentAngleDeg = AimPreview->GetAngleDeg();
        CurrentSpeedMS = AimPreview->GetSpeedMS();
    }

    RapidFireShotsRemaining = RapidFireCount;

    // first shot immediately with the snapshot
    SpawnOneProjectile(CurrentAngleDeg, CurrentSpeedMS);
    AddHeat(HeatPerShotRapid);
    RapidFireShotsRemaining--;

    if (GetHeat() >= 1.0f)
    {
        ChangeState(GetOverheatedState());
        return;
    }

    if (RapidFireShotsRemaining > 0)
    {
        GetWorld()->GetTimerManager().SetTimer(
            RapidFireTimerHandle, this, &ACannon::DoRapidFireShot,
            RapidFireShotInterval, true);
    }

    NextRapidFireReadyTime = GetWorld()->GetTimeSeconds() + RapidFireCooldown;
}

void ACannon::DoRapidFireShot()
{
    if (IsFiringBlocked())
    {
        GetWorld()->GetTimerManager().ClearTimer(RapidFireTimerHandle);
        return;
    }

    SpawnOneProjectile(CurrentAngleDeg, CurrentSpeedMS);
    AddHeat(HeatPerShotRapid);

    RapidFireShotsRemaining--;
    if (RapidFireShotsRemaining <= 0)
    {
        GetWorld()->GetTimerManager().ClearTimer(RapidFireTimerHandle);
        ChangeState(GetReloadingState());
    }

    if (GetHeat() >= 1.0f)
    {
        GetWorld()->GetTimerManager().ClearTimer(RapidFireTimerHandle);
        ChangeState(GetOverheatedState());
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
        Proj->SetOwner(this);                                
        Proj->SetShooter(this);
        Proj->InitVelocity(Dir * SpeedMS);

        if (UPrimitiveComponent* RootPrim = Cast<UPrimitiveComponent>(Proj->GetRootComponent()))
        {
            RootPrim->IgnoreActorWhenMoving(this, true);
        }
    }

    // Notify GameMode (already correct)
    // #TODO:
    ACBGameMode* GM = Cast<ACBGameMode>(GetWorld()->GetAuthGameMode());
    if (!GM) return;

    GM->bLastShotByAI = bIsAI;
    GM->bLastShotByAI ? GM->NotifyAIShotFired() : GM->NotifyShotFired();
}

float ACannon::GetRapidFireRemaining() const
{
    const UWorld* W = GetWorld();
    const double Now = W ? W->GetTimeSeconds() : 0.0;
    return FMath::Max(0.f, float(NextRapidFireReadyTime - Now));
}

float ACannon::GetRapidFireProgress() const
{
    const float Total = RapidFireCooldown;
    if (Total <= 0.f) return 1.f;
    const float Remaining = GetRapidFireRemaining();
    return 1.f - FMath::Clamp(Remaining / Total, 0.f, 1.f);
}

void ACannon::OnChargedFirePressed()
{
    if (IsFiringBlocked() || !bCanFire)
    {
        return;
    }

    bCharging = true;
    ChargeTime = 0.0f;

    // seed the preview with the minimum charged speed right away
    if (AimPreview)
    {
        const float AngleDeg = AimPreview->GetAngleDeg();
        AimPreview->SetAim(AngleDeg, ChargedMinSpeedMS);
    }

    ChangeState(GetAimingState());
}

void ACannon::OnChargedFireReleased()
{
    if (!bCharging)
    {
        return;
    }

    bCharging = false;

    // Compute charge alpha [0..1]
    const float Alpha = (MaxChargeTime > 0.f) ? FMath::Clamp(ChargeTime / MaxChargeTime, 0.f, 1.f) : 1.f;

    // Read latest aim if available
    float AngleDeg = CurrentAngleDeg;
    if (AimPreview)
    {
        AngleDeg = AimPreview->GetAngleDeg();
    }

    // Map alpha to speed range
    const float LaunchSpeed = FMath::Lerp(ChargedMinSpeedMS, ChargedMaxSpeedMS, Alpha);

    // Use existing Fire pipeline (handles cooldown, heat, state transitions)
    Fire(AngleDeg, LaunchSpeed);

    // Reset timer
    ChargeTime = 0.0f;
}