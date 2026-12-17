#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Core/LeaderboardEntry.h"
#include "SUSaveGame.generated.h"

/** Permanent progress. Only UPROPERTY fields are written to disk. */
UCLASS()
class SURVIVALUNLEASHED_API USUSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr int32 LatestVersion = 4;
	static constexpr int32 MaxLeaderboardEntries = 10;

	UPROPERTY()
	int32 SaveVersion = LatestVersion;

	UPROPERTY(BlueprintReadOnly, Category = "Progress")
	int32 UpgradePoints = 0;

	// Total points paid for ranks, so Refund All returns exactly what was spent
	UPROPERTY()
	int32 SpentPoints = 0;

	/** Stat name -> permanent rank (0-5) */
	UPROPERTY(BlueprintReadOnly, Category = "Progress")
	TMap<FName, int32> PermanentRanks;

	UPROPERTY(BlueprintReadOnly, Category = "Progress")
	int32 FocusIntelligence = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Progress")
	int32 FocusBarbaric = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Progress")
	int32 FocusModern = 0;

	// Characters bought with upgrade points, by ID ("CHR_Wizard"). Free characters (the Villager) aren't listed.
	// Refund All never touches this: unlocks are permanent.
	UPROPERTY(BlueprintReadOnly, Category = "Progress")
	TArray<FName> UnlockedCharacters;
	
	// The character picked for the last run, so the select screen opens on it
	UPROPERTY(BlueprintReadOnly, Category = "Progress")
	FName LastCharacter = FName("CHR_Villager");

	UPROPERTY(BlueprintReadOnly, Category = "Records")
	float BestTime = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Records")
	int32 BestKills = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Records")
	int32 BestLevel = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Records")
	float BestScore = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Difficulty")
	float LastDifficulty = 1.0f;
	// The best runs on this computer, best first, at most MaxLeaderboardEntries
	UPROPERTY(BlueprintReadOnly, Category = "Records")
	TArray<FLeaderboardEntry> Leaderboard;

	UPROPERTY(BlueprintReadOnly, Category = "Settings")
	float MasterVolume = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Settings")
	float MusicVolume = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Settings")
	float SfxVolume = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Settings")
	float SoundVolume = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Settings")
	FInputChord ForwardInput = FInputChord(EKeys::W);

	UPROPERTY(BlueprintReadOnly, Category = "Settings")
	FInputChord LeftInput = FInputChord(EKeys::A);

	UPROPERTY(BlueprintReadOnly, Category = "Settings")
	FInputChord DownInput = FInputChord(EKeys::S);

	UPROPERTY(BlueprintReadOnly, Category = "Settings")
	FInputChord RightInput = FInputChord(EKeys::D);
	
	UPROPERTY(BlueprintReadOnly, Category = "Settings")
	FInputChord DashInput = FInputChord(EKeys::SpaceBar);
};