#pragma once
#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Interaction.generated.h"

UINTERFACE()
class UInteraction : public UInterface
{
	GENERATED_BODY()
};

class CHARACTERANIMATIONS_API IInteraction
{
	GENERATED_BODY()
	
public:

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	USkeletalMeshComponent* GetSkeletalMesh() const;

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void LoadBullets(float BulletsCount);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void UpdatePickupCount();
};

