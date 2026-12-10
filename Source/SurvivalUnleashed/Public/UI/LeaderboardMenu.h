// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/HUDBase.h"
#include "Core/LeaderboardEntry.h"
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

	UPROPERTY() class UVerticalBox* LeaderboardBox;

	UFUNCTION() void DisplayLeaderboard(TArray<FLeaderboardEntry> Leaderboard);

	UFUNCTION() void OnLeaderClosed();

	FText ChangeCharacterID(FName CharacterID);

	UPROPERTY(EditDefaultsOnly) FSlateColor HardModeColor;

	UPROPERTY(EditDefaultsOnly) FSlateColor NormalModeColor;

public:
	UPROPERTY() class UButtonBase* BackButton;
};
