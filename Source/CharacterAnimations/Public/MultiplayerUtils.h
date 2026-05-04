// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MultiplayerUtils.generated.h"


UCLASS()
class CHARACTERANIMATIONS_API UMultiplayerUtils : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

	UFUNCTION(BlueprintCallable, Category="Multiplayer Utils")
	static void PrintLocalNetRole(AActor* Actor);
	
	UFUNCTION(BlueprintCallable, Category = "Multiplayer Utils")
	static void PrintRemoteNetRole(AActor* Actor);
};
