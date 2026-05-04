#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NoGoZone.generated.h"

class UBoxComponent;

UCLASS()
class CANNONBALL_API ANoGoZone : public AActor
{
    GENERATED_BODY()
public:
    ANoGoZone();

    UPROPERTY(VisibleAnywhere, Category = "Zone")
    UBoxComponent* Box;

    // Place a target Actor in the level to define the start transform (e.g., an empty Actor)
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone")
    AActor* StartSpotActor = nullptr;

protected:
    UFUNCTION()
    void OnOverlap(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp,
        int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep);

    virtual void BeginPlay() override;
};