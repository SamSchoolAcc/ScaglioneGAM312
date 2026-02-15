// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerWidget.h"
#include "Components/ProgressBar.h"

void UPlayerWidget::UpdateBars(float Health1, float Hunger1, float Stamina1)
{
	if (healthBar)
	{
		healthBar->SetPercent(Health1);
	}

	if (hungerBar)
	{
		hungerBar->SetPercent(Hunger1);
	}

	if (staminaBar)
	{
		staminaBar->SetPercent(Stamina1);
	}
}
