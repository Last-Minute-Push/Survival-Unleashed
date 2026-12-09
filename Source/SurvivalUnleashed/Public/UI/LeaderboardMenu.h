// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/HUDBase.h"
#include "LeaderboardMenu.generated.h"

/**
 * 
 */
UCLASS()
class SURVIVALUNLEASHED_API ULeaderboardMenu : public UHUDBase
{
	GENERATED_BODY()
	
	virtual void NativeOnInitialized() override;

protected:

	UPROPERTY() class UButtonBase* BackButton;

	UPROPERTY() class UEditableTextBox* PositionOne;
	UPROPERTY() class UEditableTextBox* PositionTwo;
	UPROPERTY() class UEditableTextBox* PositionThree;
	UPROPERTY() class UEditableTextBox* PositionFour;
	UPROPERTY() class UEditableTextBox* PositionFive;
	UPROPERTY() class UEditableTextBox* PositionSix;
	UPROPERTY() class UEditableTextBox* PositionSeven;
	UPROPERTY() class UEditableTextBox* PositionEight;
	UPROPERTY() class UEditableTextBox* PositionNine;
	UPROPERTY() class UEditableTextBox* PositionTen;

};
