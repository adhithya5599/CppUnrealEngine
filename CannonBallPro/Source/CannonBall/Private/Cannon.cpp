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

// ======= Local minimal Command objects  =======
class IFireCommand
{
    // #TODO: 
    public:
        virtual ~IFireCommand() = default;
        virtual void Execute(ACannon&) = 0;
};

// #TODO: CmdFireNormal,CmdFireRapid, CmdFireCharged here
class FireNormalCommand : public IFireCommand
{
    public:
        void Execute(ACannon& Cannon) override
        {
            Cannon.Fire(Cannon.CurrentAngleDeg, Cannon.CurrentSpeedMS);
        }
};

class FireRapidCommand : public IFireCommand
{
    public:
        void Execute(ACannon& Cannon) override
        {
            Cannon.OnRapidFirePressed();
        }
};

class FireChargedCommand : public IFireCommand
{
    public:
        void Execute(ACannon& Cannon) override
        {
            Cannon.Fire(Cannon.CurrentAngleDeg, Cannon.CurrentSpeedMS);
        }
};

// ======= Local minimal State objects (Enter/Update/Exit + color feedback) =======
// #TODO: ICannonState with Enter, Update and Exit
class ICannonState
{
    public:
        virtual ~ICannonState() = default;
        virtual void Enter(ACannon&) = 0;
        virtual void Update(ACannon&, float) = 0;
        virtual void Exit(ACannon&) = 0;
};


namespace CannonColors
{
    static const FLinearColor Idle = FLinearColor(0.2f, 0.8f, 0.2f);
    static const FLinearColor Aiming = FLinearColor(0.2f, 0.6f, 1.0f);
    static const FLinearColor Reloading = FLinearColor(1.0f, 0.8f, 0.2f);
    static const FLinearColor Overheated = FLinearColor(1.0f, 0.2f, 0.2f);
}

// #TODO: Implement classes State_Idle, State_Aiming, State_Reloading and State_Overheated
// each with their overriden definitions for Enter and Exit (can be empty bodies)
class State_Idle : public ICannonState
{
    public:
        void Enter(ACannon& Cannon) override
        {
            Cannon.SetCannonColor(CannonColors::Idle);
            Cannon.BlockFiring(false);
            
        }

        void Update(ACannon& Cannon, float DeltaSeconds) override
        {
            Cannon.AddHeat(-DeltaSeconds * 0.1f);
            if (Cannon.GetHeat() <= 0.0f)
            {
                Cannon.ResetHeat();
            }
        }

        void Exit(ACannon& Cannon) override
        {
        }
};

class State_Aiming : public ICannonState
{
    public:
        void Enter(ACannon& Cannon) override
        {
            Cannon.SetCannonColor(CannonColors::Aiming);
        }

        void Update(ACannon& Cannon, float) override
        {

        }

        void Exit(ACannon& Cannon) override
        {

        }
};

class State_Reloading : public ICannonState
{
    public:
		float time = 0.0f;
        void Enter(ACannon& Cannon) override
        {
            Cannon.SetCannonColor(CannonColors::Reloading);
        }

        void Update(ACannon& Cannon, float DeltaSeconds) override
        {
			time += DeltaSeconds;
            if (time > 1.5f)
            {
                Cannon.ChangeState(Cannon.GetIdleState());
            }
        }

        void Exit(ACannon& Cannon) override
        {
		    time = 0.0f;
        }

};

class State_Overheated : public ICannonState
{
    public:
        void Enter(ACannon& Cannon) override
        {
            Cannon.SetCannonColor(CannonColors::Overheated);
            Cannon.BlockFiring(true);
        }

        void Update(ACannon& Cannon, float DeltaSeconds) override
        {
            Cannon.AddHeat(-DeltaSeconds * 0.3f);
            if (Cannon.GetHeat() <= 0.f)
            {
                Cannon.ChangeState(Cannon.GetIdleState());
			}
        }

        void Exit(ACannon& Cannon) override
        {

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
    // #TODO: create instances of State_Idle, State_Aiming, State_Reloading and State_Overheated
    Idle = new State_Idle();
    Aiming = new State_Aiming();
    Reload = new State_Reloading();
    Overheated = new State_Overheated();
}

void ACannon::BeginPlay()
{
    Super::BeginPlay();

    // Create a DMI for color feedback (on Body slot 0)
    // #TODO:
    BodyDMI = Body->CreateDynamicMaterialInstance(0);
    //Body->SetMaterial(0, BodyDMI);

    // Enter Idle state at start
    // #TODO:
    ChangeState(Idle);
}

void ACannon::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    AlignProp();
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

    // #TODO:
    CurrentState->Update(*this, DeltaTime);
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

// ======= tiny helpers for state machine =======
// #TODO:
void ACannon::SetCannonColor(const FLinearColor& Color)
{
    if (BodyDMI != nullptr)
    {
        BodyDMI->SetVectorParameterValue(FName(TEXT("TintColor")), Color);
    }
}

// #TODO:
void ACannon::ChangeState(ICannonState* NextState)
{
    if (CurrentState == NextState)
    { 
        return;
    }
    if (CurrentState)
    {
        CurrentState->Exit(*this);
    }
    CurrentState = NextState;
    CurrentState->Enter(*this);
}

// #TODO: create getters for each state

ICannonState* ACannon::GetIdleState() const
{
    return Idle;
}

ICannonState* ACannon::GetAimingState() const
{
    return Aiming;
}

ICannonState* ACannon::GetReloadState() const
{
    return Reload;
}

ICannonState* ACannon::GetOverheatedState() const
{
    return Overheated;
}

// ======= firing logic with tiny state hooks (heat + transitions) =======
void ACannon::Fire(float AngleDeg, float SpeedMS)
{
    CurrentAngleDeg = AngleDeg;
    CurrentSpeedMS = SpeedMS;

    if (!bCanFire || !GetWorld()) return;
    if (!ProjectileClass) { UE_LOG(LogTemp, Error, TEXT("ProjectileClass not set on %s"), *GetName()); return; }
    if (IsFiringBlocked()) return;

    bCanFire = false;

    // do the actual spawn/notify
    SpawnOneProjectile(AngleDeg, SpeedMS);

    // Add heat and check Overheated
    // #TODO:
    AddHeat(HeatPerShot);
    if (Heat >= OverheatThreshold)
    {
        BlockFiring(true);
        ChangeState(GetOverheatedState());
    }
    else
    {
        ChangeState(GetReloadState());
    }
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
    PlayerInputComponent->BindAction("RapidFire", IE_Pressed, this, &ACannon::OnRapidFirePressed);
    // # TODO: bind the ChargedFire Pressed and Released delegates here
    PlayerInputComponent->BindAction("ChargedFire", IE_Repeat, this, &ACannon::OnChargedFirePressed);
    PlayerInputComponent->BindAction("ChargedFire", IE_Released, this, &ACannon::OnChargedFireReleased);

    // Command pattern binds (maps actions to objects)
    BindCommands();
}

void ACannon::BindCommands()
{
    // Keep objects around for the session
    // #TODO:
    IFireCommand* NormalFire = new FireNormalCommand();
    IFireCommand* RapidFire = new FireRapidCommand();
    IFireCommand* ChargedFire = new FireChargedCommand();

    if (!CommandBindings.IsEmpty())
    {
        CommandBindings.Empty();
    }

    CommandBindings.Add(FName(TEXT("FireNormal")), NormalFire);
    CommandBindings.Add(FName(TEXT("FireRapid")), RapidFire);
    CommandBindings.Add(FName(TEXT("FireCharged")), ChargedFire);
}

void ACannon::HandleAction(FName Action)
{
    // #TODO:
    if (CommandBindings.Contains(Action))
    {
        if (CurrentState != GetOverheatedState() || CurrentState != GetReloadState())
        {
            CommandBindings[Action]->Execute(*this);
        }
        else
        {
            UE_LOG(LogTemp, Display, TEXT("Player not ready to fire"));
        }
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("Action Key not found in the Command Bindings"));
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
    // #TODO:
    if (CurrentState == GetOverheatedState() || CurrentState == GetReloadState())
    {
        return;
    }
    bAiming ? ChangeState(GetAimingState()) : ChangeState(GetIdleState());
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

    // #TODO:
    ChangeState(GetReloadState());
    if (Heat >= OverheatThreshold)
    {
        BlockFiring(true);
        ChangeState(GetOverheatedState());
        GetWorld()->GetTimerManager().ClearTimer(RapidFireTimerHandle);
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
        // #TODO:
        if (Heat >= OverheatThreshold)
        {
			BlockFiring(true);
            ChangeState(GetOverheatedState());
        }
        else
        {
            ChangeState(GetIdleState());
        }
    }

    // #TODO:
    if (Heat >= OverheatThreshold)
    {
        BlockFiring(true);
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

// #TODO:
void ACannon::OnChargedFirePressed()
{
    if (!bIsCharging)
    {
        bIsCharging = true;
        ChargeStartTime = GetWorld()->GetTimeSeconds();
        CurrentChargeSpeedMs = AimPreview->GetSpeedMS();
    }
    if (AimPreview != nullptr)
    {
        float HoldTime = FMath::Clamp(GetWorld()->GetTimeSeconds() - ChargeStartTime, 0.f, MaxChargeSeconds);
        ChargePreviewScale = FMath::Lerp(MinChargeMultiplier, MaxChargeMultiplier, (HoldTime / MaxChargeSeconds));

        AimPreview->SetAim(AimPreview->GetAngleDeg(), CurrentChargeSpeedMs * ChargePreviewScale);
    }  
}

// #TODO:
void ACannon::OnChargedFireReleased()
{
	bIsCharging = false;

    if (AimPreview != nullptr)
    {
        Fire(AimPreview->GetAngleDeg(), AimPreview->GetSpeedMS());
        AimPreview->SetAim(AimPreview->GetAngleDeg(), CurrentChargeSpeedMs);
    }
    
    AddHeat(ChargedHeatPerShot);
    if (Heat >= OverheatThreshold)
    {
        BlockFiring(true);
        ChangeState(GetOverheatedState());
    }
    else
    {
        ChangeState(GetReloadState());
    }
}