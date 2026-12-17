#pragma once

#include "CoreMinimal.h"
#include "RunResults.generated.h"

/** Summary of one finished run. Filled by the GameMode, held by the GameInstance, read by the results screen. */
USTRUCT(BlueprintType)
struct FRunResults
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Run Results")
	float TimeSurvived = 0.f; // seconds

	UPROPERTY(BlueprintReadOnly, Category = "Run Results")
	int32 Kills = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Run Results")
	int32 LevelReached = 1;

	UPROPERTY(BlueprintReadOnly, Category = "Run Results")
	int32 BossesKilled = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Run Results")
	int32 ElitesKilled = 0;

	// Intelligence + Barbaric + Modern at the end of the run, permanent focus points included
	UPROPERTY(BlueprintReadOnly, Category = "Run Results")
	int32 FocusPointsSpent = 0;

	// The boss that was alive when the player died; empty if none was, or on a victory (SCRUM-711)
	UPROPERTY(BlueprintReadOnly, Category = "Run Results")
	FText EndedBy;

	UPROPERTY(BlueprintReadOnly, Category = "Run Results")
	bool bVictory = false;

	// Set by the GameMode
	UPROPERTY(BlueprintReadOnly, Category = "Run Results")
	FName Difficulty = FName(TEXT("Normal"));

	// Filled in by the GameInstance when the run is recorded
	UPROPERTY(BlueprintReadOnly, Category = "Run Results")
	int32 PointsEarned = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Run Results")
	float PreviousBestTime = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Run Results")
	float PreviousBestKills = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Run Results")
	float PreviousBestLevel = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Run Results")
	float PreviousBestScore = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Run Results")
	bool bNewPersonalBest = false;

	// 1-10 if the run made the leaderboard, 0 if it didn't
	UPROPERTY(BlueprintReadOnly, Category = "Run Results")
	int32 LeaderboardRank = 0;

	// Each source of upgrade points, for the results screen's breakdown
	int32 GetTimePoints() const { return FMath::FloorToInt(TimeSurvived / 30.f); } // 1 per 30 s
	int32 GetKillPoints() const { return Kills / 50; }                            // 1 per 50 kills
	int32 GetElitePoints() const { return ElitesKilled * 3; }
	int32 GetBossPoints() const { return BossesKilled * 15; }
	int32 GetVictoryPoints() const { return bVictory ? 50 : 0; }

	/** floor(T/30) + floor(Kills/50) + 3 per Elite + 15 per boss (+50 victory). Before the difficulty multiplier. */
	int32 CalculatePoints() const
	{
		return GetTimePoints() + GetKillPoints() + GetElitePoints() + GetBossPoints() + GetVictoryPoints();
	}
};