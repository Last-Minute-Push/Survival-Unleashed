// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Actor/UC_Player.h"
#include "UI/ResultsBase.h"
#include "UI/LevelUpScreen.h"
#include "UGM_SUPlayAreaGameMode.generated.h"

class ASpawnDirector;
class AEnemyBase;

// SecondsLeft counts 3, 2, 1, then 0 = "SURVIVE!"
DECLARE_MULTICAST_DELEGATE_OneParam(FOnCountdownTick, int32 /*SecondsLeft*/);
DECLARE_MULTICAST_DELEGATE(FOnRunStarted);
DECLARE_MULTICAST_DELEGATE(FOnRunVictory);

/**
 * 
 */
UCLASS()
class SURVIVALUNLEASHED_API AUGM_SUPlayAreaGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:

	FOnCountdownTick OnCountdownTick;
	FOnRunStarted OnRunStarted;
	
	bool HasRunStarted() const { return bRunStarted; }
	int32 GetCountdownRemaining() const { return CountdownRemaining; } // for widgets created mid-countdown
	float GetRunTime() const; // 0 until the countdown ends; pauses with the game
	void SkipRunTime(float Seconds) { if (bRunStarted) { RunStartTime -= Seconds; } }

	// For the pause menu's run info
	int32 GetRunKills() const { return RunKills; }
	int32 GetRunBossKills() const { return RunBossKills; }
	int32 GetRunEliteKills() const { return RunEliteKills; }

protected:
	AUGM_SUPlayAreaGameMode();
	virtual void BeginPlay() override;
	AUC_Player* CurrentPlayer;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "UI")
	TSubclassOf<UUserWidget> HUDClassRS;
	UPROPERTY()
	UResultsBase* ResultScreenObject;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "UI")
	TSubclassOf<UUserWidget> HUDClassLU;
	UPROPERTY()
	ULevelUpScreen* LevelUpScreenObject;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "UI")
	TSubclassOf<UUserWidget> CGPCClass;
	UFUNCTION()
	void RemovePlayer();

	UFUNCTION()
	void PlayerLevelUp(); //add to view and make the player pause the game so they can make a choice
	UFUNCTION()
	void PlayerFocusUp(); //add to view and make the player pause the game so they can make a choice for focus stat then go to level up screen
	UFUNCTION()
	void ClearLevelUpScreen(); //remove from view once a non focus stat upgrade was chosen.
	UFUNCTION()
	void SwapFromFocustoLevel();




	// - Run tracking -
	UPROPERTY() TObjectPtr<ASpawnDirector> SpawnDirector;
	float RunStartTime = 0.f;
	int32 RunKills = 0;
	int32 RunBossKills = 0;
	int32 RunEliteKills = 0;
	bool bRunEnded = false;

	UPROPERTY(EditDefaultsOnly, Category = "Run", meta = (ClampMin = "0"))
	int32 CountdownSeconds = 3;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<class UCountdownWidget> CountdownClass;

	// The off-screen boss and Boss Chest arrow (WBP_BossArrow)
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<class UBossArrowWidget> BossArrowClass;
	
	UPROPERTY()
	TObjectPtr<UBossArrowWidget> BossArrow;
	
	FTimerHandle CountdownTimer;
	int32 CountdownRemaining = 0;
	bool bRunStarted = false;
	
	void CountdownTick();
	void StartRun();
	void SetPlayerControl(bool bEnabled);
	
	UFUNCTION() void HandleEnemyDied(AEnemyBase * Enemy);
	
	// Ends the run once: a death (from the player's OPL) or a victory (Gaia's Avatar dying)
	void EndRun(bool bVictory);

	// - Victory sequence: Gaia falls -> player invincible -> slow motion -> fade -> results -
	UPROPERTY(EditDefaultsOnly, Category = "Run|Victory", meta = (ClampMin = "0.01", ClampMax = "1"))
	float VictoryTimeDilation = 0.25f;
	UPROPERTY(EditDefaultsOnly, Category = "Run|Victory", meta = (ClampMin = "0"))
	float VictorySlowMoSeconds = 2.f; // real seconds, not slowed ones
	UPROPERTY(EditDefaultsOnly, Category = "Run|Victory", meta = (ClampMin = "0"))
	float VictoryFadeSeconds = 1.f;
	
	FTimerHandle VictoryTimer;
	bool bVictoryPending = false;
	float VictoryRunTime = -1.f; // the run clock stops the moment she falls
	
	void BeginVictory();
	void StartVictoryFade();
	void FinishVictory();
	
	// Runs one frame after the player dies, so a win in that same frame takes priority
	void ConfirmPlayerDeath();
	
	// Saves the run and returns what was saved, so the results screen shows the same numbers
	FRunResults RecordRun(bool bVictory);
};
