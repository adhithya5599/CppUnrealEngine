// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "TP_ThirdPersonCharacter.h"
#include "SwatCharacter.generated.h"

class AWeapon;
class UEnhancedInputComponent;
/**
 * 
 */
UCLASS()
class CHARACTERANIMATIONS_API ASwatCharacter : public ATP_ThirdPersonCharacter
{
	GENERATED_BODY()
	
public:
	ASwatCharacter();

	UPROPERTY(EditAnywhere, Category = "Weapon")
	TSubclassOf<AWeapon> WeaponClass;

	AWeapon* Weapon;

	UPROPERTY(EditAnywhere, Category = "Input|Shoot")
	UInputAction* ShootAction;

	void Shoot(const FInputActionValue& Value);

protected:
	virtual void BeginPlay() override;

protected:
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
};
