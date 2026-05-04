#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LANMenu.generated.h"

class UEditableTextBox;
class UButton;

UCLASS()
class CHARACTERANIMATIONS_API ULANMenu : public UUserWidget
{
	GENERATED_BODY()
public:
	virtual void NativeOnInitialized() override;
	
private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEditableTextBox> TextBox_IPAddress;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Host;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Join;

	UPROPERTY(EditDefaultsOnly)
	TSoftObjectPtr<UWorld> HostingLevel;

	UFUNCTION()
	void HostGame();

	UFUNCTION()
	void JoinGame();
};
