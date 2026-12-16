#pragma once

#include "CoreMinimal.h"
#include "LeaderboardEntry.generated.h"

/** One run on the local leaderboard. Saved in USUSaveGame::Leaderboard, best first. */
USTRUCT(BlueprintType)
struct FLeaderboardEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Leaderboard")
	float TimeSurvived = 0.f; // seconds

	UPROPERTY(BlueprintReadOnly, Category = "Leaderboard")
	int32 Kills = 0;

	// The upgrade points the run earned (the game has no other score)
	UPROPERTY(BlueprintReadOnly, Category = "Leaderboard")
	int32 Score = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Leaderboard")
	int32 LevelReached = 1;

	// Character ID, for example "CHR_Wizard"
	UPROPERTY(BlueprintReadOnly, Category = "Leaderboard")
	FName Character;

	UPROPERTY(BlueprintReadOnly, Category = "Leaderboard")
	FName Difficulty;

	UPROPERTY(BlueprintReadOnly, Category = "Leaderboard")
	bool bVictory = false;

	// Local time the run ended
	UPROPERTY(BlueprintReadOnly, Category = "Leaderboard")
	FDateTime Date;

	/** A win beats any death, then the longer run, then more kills. Equal runs return false, so the older one stays ahead. */
	bool IsBetterThan(const FLeaderboardEntry& Other) const
	{
		if (bVictory != Other.bVictory)
		{
			return bVictory;
		}
		if (TimeSurvived != Other.TimeSurvived)
		{
			return TimeSurvived > Other.TimeSurvived;
		}
		return Kills > Other.Kills;
	}
};
