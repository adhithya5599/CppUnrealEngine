// Fill out your copyright notice in the Description page of Project Settings.


#include "SwatCharacter.h"
#include "Weapon.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

ASwatCharacter::ASwatCharacter()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ASwatCharacter::BeginPlay()
{
	Super::BeginPlay();

	Weapon = GetWorld()->SpawnActor<AWeapon>(WeaponClass);

	if (Weapon)
	{
		Weapon->SetOwner(this);
		Weapon->AttachToComponent(GetMesh(), FAttachmentTransformRules::KeepRelativeTransform, TEXT("WeaponSocket"));
	}
}

void ASwatCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) 
	{
		// Shooting
		EnhancedInputComponent->BindAction(ShootAction, ETriggerEvent::Started, this, &ASwatCharacter::Shoot);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void ASwatCharacter::Shoot(const FInputActionValue& Value)
{
	bool isTriggerPressed = Value.Get<bool>();
	if (Weapon && isTriggerPressed)
	{
		Weapon->PullTrigger();
	}
}
