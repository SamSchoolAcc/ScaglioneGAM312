// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PlayerWidget.generated.h"

/**
 * 
 */
UCLASS()
class GAM312_SCAGLIONE_API UPlayerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "UI")
	void UpdateBars(float Health1, float Hunger1, float Stamina1);

protected:
	UPROPERTY(meta = (BindWidget), BlueprintReadOnly)
	class UProgressBar* healthBar;

protected:
	UPROPERTY(meta = (BindWidget), BlueprintReadOnly)
	class UProgressBar* hungerBar;

protected:
	UPROPERTY(meta = (BindWidget), BlueprintReadOnly)
	class UProgressBar* staminaBar;
	
};
