// Copyright Epic Games, Inc. All Rights Reserved.

#include "TP_ThirdPersonCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Weapon.h"
#include "Net/UnrealNetwork.h"

ATP_ThirdPersonCharacter::ATP_ThirdPersonCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

USkeletalMeshComponent* ATP_ThirdPersonCharacter::GetSkeletalMesh_Implementation() const
{
	return GetMesh();
}

void ATP_ThirdPersonCharacter::LoadBullets_Implementation(float bulletsCount)
{
	BulletsCount = bulletsCount;
	GEngine->AddOnScreenDebugMessage(
		-1,
		5.f,
		FColor::Orange,
		FString::Printf(TEXT("Bullets: %f"), BulletsCount)
	);
}

void ATP_ThirdPersonCharacter::UpdatePickupCount_Implementation()
{
	++PickupCount;
}

void ATP_ThirdPersonCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Add timer to ensure we have an owning net connection in case begin play is too early
	GetWorldTimerManager().SetTimer(RPCDelayTimer, this, &ATP_ThirdPersonCharacter::OnRPCDelay, 5.0f, false);

	/*Weapon = GetWorld()->SpawnActor<AWeapon>(weaponClass);
	if (Weapon)
	{
		Weapon->SetOwner(this);
		Weapon->AttachToComponent(GetMesh(), FAttachmentTransformRules::KeepRelativeTransform, TEXT("WeaponSocket"));
	}*/
}


void ATP_ThirdPersonCharacter::Shoot(const FInputActionValue& Value)
{
	bool isTriggerPressed = Value.Get<bool>();
	if (Weapon && isTriggerPressed)
	{
		Weapon->PullTrigger();
	}
}

void ATP_ThirdPersonCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ATP_ThirdPersonCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &ATP_ThirdPersonCharacter::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ATP_ThirdPersonCharacter::Look);

		EnhancedInputComponent->BindAction(ShootAction, ETriggerEvent::Started, this, &ATP_ThirdPersonCharacter::Shoot);

		EnhancedInputComponent->BindAction(CheckReplicationAction, ETriggerEvent::Started, this, &ATP_ThirdPersonCharacter::OnCheckReplication);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void ATP_ThirdPersonCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void ATP_ThirdPersonCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// route the input
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void ATP_ThirdPersonCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void ATP_ThirdPersonCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void ATP_ThirdPersonCharacter::DoJumpStart()
{
	// signal the character to jump
	Jump();
}

void ATP_ThirdPersonCharacter::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}

void ATP_ThirdPersonCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	//DOREPLIFETIME(ThisClass, BulletsCount);
	DOREPLIFETIME(ThisClass, PickupCount);

	DOREPLIFETIME_CONDITION(ThisClass, BulletsCount, COND_Custom);
}

void ATP_ThirdPersonCharacter::PreReplication(IRepChangedPropertyTracker& ChangedPropertyTracker)
{
	Super::PreReplication(ChangedPropertyTracker);

	// NOTE: bReplicatePickupCount value is relevant only to the Server 
	// because of the nature of replication
	DOREPLIFETIME_ACTIVE_OVERRIDE(ThisClass, PickupCount, bReplicatePickupCount);
}

void ATP_ThirdPersonCharacter::OnCheckReplication()
{
	bReplicatePickupCount = !bReplicatePickupCount;
	FString repStatus = bReplicatePickupCount? TEXT("true") : TEXT("false");
	GEngine->AddOnScreenDebugMessage(
		-1,
		5.f,
		FColor::Cyan,
		FString::Printf(TEXT("bReplicatePickupCount: %s"), *repStatus)
	);
}

void ATP_ThirdPersonCharacter::OnRep_BulletsCount()
{
	GEngine->AddOnScreenDebugMessage(
		-1,
		5.f,
		FColor::Blue,
		FString::Printf(TEXT("Bullets: %f"), BulletsCount)
	);
}

void ATP_ThirdPersonCharacter::OnRep_PickupCount(int32 OldValue)
{
	GEngine->AddOnScreenDebugMessage(
		-1,
		5.f,
		FColor::Yellow,
		FString::Printf(TEXT("Old Pickup Count: %d"), OldValue)
	);

	GEngine->AddOnScreenDebugMessage(
		-1,
		5.f,
		FColor::Red,
		FString::Printf(TEXT("Pickup Count: %d"), PickupCount)
	);
}

void ATP_ThirdPersonCharacter::OnRPCDelay()
{
	if (HasAuthority())
	{
		Client_EchoMessage("Echo from the owning Client!");
	}
}

void ATP_ThirdPersonCharacter::Client_EchoMessage_Implementation(const FString& Message)
{
	FString ResultString = HasAuthority() ? "Server: " : "Client: ";
	ResultString += Message;

	GEngine->AddOnScreenDebugMessage(
		-1,
		5.f,
		FColor::Cyan,
		ResultString);
}
