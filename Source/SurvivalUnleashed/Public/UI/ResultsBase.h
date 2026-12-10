// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/HUDBase.h"
#include "Components/WidgetSwitcher.h"
#include "Components/VerticalBox.h"
#include "Components/TextBlock.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "Framework/UGI_SUGameInstance.h"
#include "ResultsBase.generated.h"

/**
 * 
 */
UCLASS()
class SURVIVALUNLEASHED_API UResultsBase : public UHUDBase
{
	GENERATED_BODY()

	virtual void NativeOnInitialized() override;

protected:

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	class UButtonBase* QuitButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	class UButtonBase* AgainButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	class UTextBlock* Timer_TextBlock;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	class UTextBlock* EnemyKilled_TextBlock;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	class UTextBlock* LevelReached_TextBlock;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	class UTextBlock* Score_TextBlock;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) class UTextBlock* Title_TextBlock;        // DEATH UNLEASHED, or VICTORY in gold
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) class UTextBlock* Banner_TextBlock;       // NEW PERSONAL BEST!, or the gap to it
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) class UTextBlock* EndedBy_TextBlock;      // "Ended by the Hive Queen"
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) class UTextBlock* Bosses_TextBlock;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) class UTextBlock* Focus_TextBlock;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) class UTextBlock* PointsLabels_TextBlock; // one source per line
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) class UTextBlock* PointsValues_TextBlock; // the matching values, right-aligned
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) class UTextBlock* PointsTotal_TextBlock;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) class UTextBlock* Leaderboard_TextBlock;
	
	UPROPERTY(EditDefaultsOnly, Category = "Results") FSlateColor GoldColor = FSlateColor(FLinearColor(FColor(226, 180, 74)));
	UPROPERTY(EditDefaultsOnly, Category = "Results") FSlateColor BoneColor = FSlateColor(FLinearColor(FColor(236, 229, 211)));
	

	UPROPERTY(EditDefaultsOnly)
	FTimerHandle RestTimer;
public:
	UResultsBase();

	// Fills every line from the recorded run. TotalPoints = the upgrade points the player has now.
	void ShowResults(const FRunResults & Results, int32 TotalPoints);

	void SetTextTimer(FText timer);
	void SetTextEnemyKilled(FText enemy);
	void SetTextlevelReached(FText level);
	void SetTextScore(FText score);

	
	UFUNCTION() void StopResultsMusic();
};
