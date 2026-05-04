// Fill out your copyright notice in the Description page of Project Settings.


#include "MultiplayerUtils.h"

void UMultiplayerUtils::PrintLocalNetRole(AActor* Actor)
{
	if (Actor->HasAuthority())
	{
		UE_LOG(LogTemp, Warning, TEXT("Actor %s has Authority!"), *Actor->GetName());
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Actor %s does NOT have Authority!"), *Actor->GetName());
	}

	switch (Actor->GetLocalRole())
	{
	case ROLE_None:
		UE_LOG(LogTemp, Warning, TEXT("Actor %s Local Net Role: NONE"), *Actor->GetName());
		break;

	case ROLE_SimulatedProxy:
		UE_LOG(LogTemp, Warning, TEXT("Actor %s Local Net Role: SIMULATED PROXY"), *Actor->GetName());
		break;

	case ROLE_AutonomousProxy:
		UE_LOG(LogTemp, Warning, TEXT("Actor %s Local Net Role: AUTONOMOUS PROXY"), *Actor->GetName());
		break;

	case ROLE_Authority:
		UE_LOG(LogTemp, Warning, TEXT("Actor %s Local Net Role: AUTHORITY"), *Actor->GetName());
		break;

	case ROLE_MAX:
		UE_LOG(LogTemp, Warning, TEXT("Actor %s Local Net Role: MAX"), *Actor->GetName());
		break;
	}
}

void UMultiplayerUtils::PrintRemoteNetRole(AActor* Actor)
{
	if (Actor->HasAuthority())
	{
		UE_LOG(LogTemp, Warning, TEXT("Actor %s has Authority!"), *Actor->GetName());
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Actor %s does NOT have Authority!"), *Actor->GetName());
	}

	switch (Actor->GetRemoteRole())
	{
	case ROLE_None:
		UE_LOG(LogTemp, Warning, TEXT("Actor %s Remote Net Role: NONE"), *Actor->GetName());
		break;

	case ROLE_SimulatedProxy:
		UE_LOG(LogTemp, Warning, TEXT("Actor %s Remote Net Role: SIMULATED PROXY"), *Actor->GetName());
		break;

	case ROLE_AutonomousProxy:
		UE_LOG(LogTemp, Warning, TEXT("Actor %s Remote Net Role: AUTONOMOUS PROXY"), *Actor->GetName());
		break;

	case ROLE_Authority:
		UE_LOG(LogTemp, Warning, TEXT("Actor %s Remote Net Role: AUTHORITY"), *Actor->GetName());
		break;

	case ROLE_MAX:
		UE_LOG(LogTemp, Warning, TEXT("Actor %s Remote Net Role: MAX"), *Actor->GetName());
		break;
	}
}
