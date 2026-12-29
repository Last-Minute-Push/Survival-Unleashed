// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

#include "Engine/GameInstance.h"
#include "Components/AudioComponent.h"
#include "Audio/Interfaces/AudioManagerInterface.h"
#include "Core/RunResults.h"
#include "Core/LeaderboardEntry.h"
#include "Weapons/WeaponData.h" // Focus enum
#include "Utility/PlayerStatsComponent.h" // EPlayerStats
#include "UI/ControlsMenu.h"
#include "UGI_SUGameInstance.generated.h"

// Fires whenever the player's upgrade points change (a run ends, a rank is bought, Refund All, an unlock). Native: bind with AddUObject.
DECLARE_MULTICAST_DELEGATE_OneParam(FOnUpgradePointsChanged, int32 /*Points*/);

class UDebugOverlayDatabase;
class UPermanentUpgradeRules;

// Activates the audio test
#define AUDIO_MANAGER_TEST 0

/**
 *
 */
class UEnhancedInputUserSettings;
class UInputMappingContext;
class UInputAction;

UCLASS()
class SURVIVALUNLEASHED_API UUGI_SUGameInstance : public UGameInstance, public IAudioManagerInterface
{
	GENERATED_BODY()

protected:

	// - AudioManager -
	FTimerHandle MusicFadeInTimer;
	FTimerHandle DestackResumeTimer;
	FTimerHandle SoundFadeOutTimer;

	UPROPERTY(Transient) TObjectPtr<UAudioComponent> CurrentMusic;
	UPROPERTY(Transient) TArray<TObjectPtr<UAudioComponent>> MusicStack;     // paused songs, last in first out
	UPROPERTY(Transient) TArray<TObjectPtr<UAudioComponent>> FadingOutMusic; // old songs finishing their fade-out
	UPROPERTY(Transient) TArray<TObjectPtr<UAudioComponent>> ActiveSounds;   // tracked sounds (can be paused/stopped)


	UPROPERTY(EditDefaultsOnly, Category = Audio) TSubclassOf<UAudioLibrary> AudioLibraryClass; //! SET IN EDITOR (BP_AudioLibrary)

	UPROPERTY(Transient) TWeakObjectPtr<UAudioLibrary> AudioLibrary;

	UAudioComponent* CreateAudio(USoundBase* Sound, const FAudioLocationInfo& Info, float VolumeMultiplier, float PitchMultiplier,
		USoundConcurrency* ConcurrencySettings, bool bPersistAcrossLevels);

	void ApplyMusicVolume();
	void ApplySoundVolume();

	// - Debug Overlay Database -
	UPROPERTY(EditDefaultsOnly, Category = "Debug") TObjectPtr<UDebugOverlayDatabase> OverlayDatabase;



	// - Weapon Database -
	UPROPERTY(EditDefaultsOnly, Category = "Weapons") UWeaponDatabase* Database;


	// - Level Handling -
	int32 CurrentLevel = 0;
	UPROPERTY(EditDefaultsOnly, Category = Levels) int32 FirstLevelIndex = 1;
	UPROPERTY(EditDefaultsOnly, Category = Levels) int32 MainMenuIndex = 0;
	UPROPERTY(EditDefaultsOnly, Category = Levels) TArray<FName> GameLevels; //! SET IN EDITOR!


	// - Save / Run Results -
	UPROPERTY(EditDefaultsOnly, Category = Save) FString SaveSlotName = TEXT("SU_Progress");

	static constexpr int32 SaveUserIndex = 0;
	UPROPERTY() TObjectPtr<class USUSaveGame> SaveData;
	UPROPERTY() FRunResults LastRunResults;

	// Costs, rank cap, focus rule and per-rank bonuses
	UPROPERTY(EditDefaultsOnly, Category = "Permanent Upgrades") TObjectPtr<UPermanentUpgradeRules> UpgradeRules; //! SET IN EDITOR (DA_PermanentUpgrades)

	

	// Inserts a run in order and trims the board to 10. Returns its rank (1-10), or 0 if it didn't make it. Doesn't save.
	int32 AddToLeaderboard(const FLeaderboardEntry & Entry);
	FLeaderboardEntry MakeLeaderboardEntry(const FRunResults & Results) const;

public:
	void LoadOrCreateSave();

	UUGI_SUGameInstance();

	virtual void Init() override;

	//----------------------------------------------------------------------//
	// Level Handling
	//----------------------------------------------------------------------//
	void LoadLevel(const int32 LevelIndex);
	void LoadLevelSafe(const int32 LevelIndex);
	UFUNCTION() inline void LoadFirstLevel() 
	{
		//for saving the last used player correctly, sorry it ruins the inline being one line!
		if (PlayerData == VillagerData) {
			SetLastCharacter(FName("CHR_Villager"));
		}
		else if (PlayerData == FighterData) {
			SetLastCharacter(FName("CHR_Fighter"));
		}
		else if (PlayerData == RangerData) {
			SetLastCharacter(FName("CHR_Ranger"));
		}
		else {
			SetLastCharacter(FName("CHR_Wizard"));
		}
		SetLastDifficulty(DifficultyMultiplier);
		LoadLevelSafe(FirstLevelIndex);
	}
	UFUNCTION() void ReloadLevel();
	UFUNCTION() void QuitToMenu();
	UFUNCTION() void QuitTheGame();

	//----------------------------------------------------------------------//
	//EXP Merge Handling
	//----------------------------------------------------------------------//

	UPROPERTY()
	TArray<TWeakObjectPtr<AActor>> EXPActors;
	UPROPERTY()
	TWeakObjectPtr<AActor> ClosestEXPActor;
	UPROPERTY(EditDefaultsOnly)
	float EXPLimit = 300;
	// Adds the XP to the nearest gem on the field. False if there's no gem to add it to, so the caller drops one instead.
	bool AddEXPtoNearestOne(FVector EnemyLocation, int32 EXPvalue);
	void EnableMerge();

	bool calledMerge = false;

	//----------------------------------------------------------------------//
	//Loading Player for later
	//----------------------------------------------------------------------//

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UDataAsset* PlayerData;

	//----------------------------------------------------------------------//
	//Loading Player all possible data player could be EARLY
	//----------------------------------------------------------------------//

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UDataAsset* VillagerData;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UDataAsset* FighterData;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UDataAsset* RangerData;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UDataAsset* WizardData;

	//----------------------------------------------------------------------//
    // Weapon Database
    //----------------------------------------------------------------------//
	UFUNCTION() inline UWeaponDatabase* GetWeaponDatabase() const { return Database; }

	//----------------------------------------------------------------------//
		// Debug Overlay Database
		//----------------------------------------------------------------------//
	UFUNCTION() inline UDebugOverlayDatabase* GetOverlayDatabase() const { return OverlayDatabase; }

	//----------------------------------------------------------------------//
	// Level Handling
	//----------------------------------------------------------------------//
	float GetLastDifficulty();
	void SetLastDifficulty(float Difficulty);
	void SetDifficultyNormal();
	void SetDifficultyHard();
	float DifficultyMultiplier = 1.0;
	UPROPERTY(EditDefaultsOnly, Category = "Difficulty") float NormalMulti = 1.0f; //Keep 1 
	UPROPERTY(EditDefaultsOnly, Category = "Difficulty") float HardMulti = 1.5f;


	//----------------------------------------------------------------------//
	// Save / Run Results
	//----------------------------------------------------------------------//
	// Writes SaveData to disk. Call after anything in SaveData changes.
	UFUNCTION(BlueprintCallable, Category = Save) void SaveProgress();
	// Called by the GameMode when a run ends. Fills in points and personal best, then saves.
	void RecordRunResults(const FRunResults& Results);

	UFUNCTION(BlueprintPure, Category = Save) USUSaveGame* GetSaveData() const { return SaveData; }
	UFUNCTION(BlueprintPure, Category = "Run Results") FRunResults GetLastRunResults() const { return LastRunResults; }

	//----------------------------------------------------------------------//
	// Leaderboard
	//----------------------------------------------------------------------//
	// The best runs on this computer, best first (empty before the first run). For the leaderboard screen.
	const TArray<FLeaderboardEntry>&GetLeaderboard() const;

	//----------------------------------------------------------------------//
	// Permanent Upgrades
	// Stores and saves the ranks. Costs, the rank cap and the focus rule come from UpgradeRules.
	// The upgrade screen should use the EPlayerStats functions below; the FName ones are the storage layer under them.
	//----------------------------------------------------------------------//
	UFUNCTION(BlueprintPure, Category = "Permanent Upgrades") int32 GetUpgradePoints() const;
	UFUNCTION(BlueprintPure, Category = "Permanent Upgrades") int32 GetPermanentRank(FName Stat) const;
	UFUNCTION(BlueprintPure, Category = "Permanent Upgrades") int32 GetTotalPermanentRanks() const;
	UFUNCTION(BlueprintPure, Category = "Permanent Upgrades") int32 GetPermanentFocus(Focus FocusStat) const;
	UFUNCTION(BlueprintPure, Category = "Permanent Upgrades") int32 GetFocusPointsSpent() const;

	// For any screen that shows the point total: read GetUpgradePoints() once when it opens, then bind this
	FOnUpgradePointsChanged OnUpgradePointsChanged;

	void NotifyPointsChanged();

	//----------------------------------------------------------------------//
	// Characters
	// Stores and saves only. Each character's ID and cost come from its data asset.
	//----------------------------------------------------------------------//
	// True if the character was bought. A character that costs 0 (the Villager) is always available: check its cost first.
	UFUNCTION(BlueprintPure, Category = "Characters") bool IsCharacterUnlocked(FName CharacterId) const;
	// Unlocks a character for Cost points if the player can afford it and doesn't own it yet. Saves on success.
	UFUNCTION(BlueprintCallable, Category = "Characters") bool TryUnlockCharacter(FName CharacterId, int32 Cost);
	UFUNCTION(BlueprintPure, Category = "Characters") FName GetLastCharacter() const;
	// Call when a run starts with this character. Saves.
	UFUNCTION(BlueprintCallable, Category = "Characters") void SetLastCharacter(FName CharacterId);

	// Buys one rank if the player can afford it and it's below MaxRank. Saves on success.
	UFUNCTION(BlueprintCallable, Category = "Permanent Upgrades") bool TryBuyRank(FName Stat, int32 Cost, int32 MaxRank);
	// Spends one permanent focus point if fewer than FocusPointsEarned are spent. Saves on success.
	UFUNCTION(BlueprintCallable, Category = "Permanent Upgrades") bool TrySpendFocusPoint(Focus FocusStat, int32 FocusPointsEarned);
	// Returns every spent point and clears all ranks and focus points. Saves.
	UFUNCTION(BlueprintCallable, Category = "Permanent Upgrades") void RefundAllRanks();

	UFUNCTION(BlueprintPure, Category = "Permanent Upgrades") UPermanentUpgradeRules* GetUpgradeRules() const { return UpgradeRules; }
	UFUNCTION(BlueprintPure, Category = "Permanent Upgrades") int32 GetStatRank(EPlayerStats Stat) const;
	// The next rank's cost, or -1 if the stat is maxed
	UFUNCTION(BlueprintPure, Category = "Permanent Upgrades") int32 GetNextStatRankCost(EPlayerStats Stat) const;
	// Buys the next rank at the rules' price, if it's affordable and below the cap. Saves on success.
	UFUNCTION(BlueprintCallable, Category = "Permanent Upgrades") bool TryBuyStatRank(EPlayerStats Stat);
	// One for every RanksPerFocusPoint ranks bought
	UFUNCTION(BlueprintPure, Category = "Permanent Upgrades") int32 GetPermanentFocusPointsEarned() const;
	UFUNCTION(BlueprintCallable, Category = "Permanent Upgrades") bool TrySpendPermanentFocusPoint(Focus FocusStat);
	
	// Debug, from the console: SU_GivePoints 100, SU_BuyRank Health, SU_RefundAll, SU_ShowRanks
	UFUNCTION(Exec) void SU_GivePoints(int32 Points);
	UFUNCTION(Exec) void SU_BuyRank(const FString & Stat);
	UFUNCTION(Exec) void SU_RefundAll();
	UFUNCTION(Exec) void SU_ShowRanks();
	UFUNCTION(Exec) void SU_SpendFocus(const FString& FocusName);

	// Leaderboard testing: SU_AddRun 600 250 (seconds, kills), SU_ShowLeaderboard, SU_ClearLeaderboard
	UFUNCTION(Exec) void SU_AddRun(float Seconds, int32 Kills);
	UFUNCTION(Exec) void SU_ShowLeaderboard();
	UFUNCTION(Exec) void SU_ClearLeaderboard();

	// The player's controls. Owned here so gameplay never depends on the controls menu having been opened.
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> PlayerMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> DashAction;

	// Player Controls
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class  UControlsMenu* ControlsMenu;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class AUC_Player* PlayerItself;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UEnhancedInputUserSettings* PlayerControls;
	void UpdatePlayerKeyBinds();
	void SaveKeyBinds();
	void LoadKeyBinds();

#if AUDIO_MANAGER_TEST
	void AudioManagerTest();
#endif
	//----------------------------------------------------------------------//
	// IAudioManagerInterface
	//----------------------------------------------------------------------//
	// - General -
	// The library is read-only data, so the Blueprint's class defaults are used directly
	virtual const UAudioLibrary* GetLibrary() override
	{
		return (AudioLibrary.IsValid()) ? AudioLibrary.Get() : (AudioLibrary = (AudioLibraryClass) ? AudioLibraryClass->GetDefaultObject<UAudioLibrary>() : nullptr).Get();
	}

	virtual USoundBase* GetRandomSound(TArray<USoundBase*> Sounds) const
	{
		return (!Sounds.IsEmpty()) ? Sounds[FMath::Rand() % Sounds.Num()] : nullptr;
	}

	virtual float GetMasterVolume() const;
	virtual float GetMusicVolume(bool bRaw = false) const;
	virtual float GetSoundVolume(bool bRaw = false) const;

	UFUNCTION() virtual void SetMasterVolume(float Volume);
	UFUNCTION() virtual void SetMusicVolume(float Volume);
	UFUNCTION() virtual void SetSoundVolume(float Volume);

	// - Music -

	// We play the new song
	UFUNCTION() virtual uint64 PlayMusic(USoundBase* Music, const float NewFadeIn = 0, const float OldFadeOut = 0, const float PitchMultiplier = 1, USoundConcurrency* ConcurrencySettings = nullptr) override;

	// We pause the current song
	UFUNCTION() virtual void SetMusicPause(const bool bPaused) override;
	// We pause the current song, place it on top of the stack of CDs, and play the new song
	UFUNCTION() virtual uint64 StackMusic(USoundBase* Music, const float FadeIn = 0, const float PitchMultiplier = 1, USoundConcurrency* ConcurrencySettings = nullptr) override;
	// We stop the current song and remove the top song from the music stack of CDs to play it
	UFUNCTION() virtual void DestackMusic(const float FadeOut = 0.f, const bool bSkipResume = false) override;
	// We clear the stack of CDs
	UFUNCTION() virtual void ResetStack() override;
	// We stop and destroy the current song and clean up the entire music stack of CDs
	UFUNCTION() virtual void StopMusic(const float FadeOut = 0) override;

	// - Sounds -

	// Get an Audio Component linked to an Audio Component ID
	UFUNCTION() virtual UAudioComponent* GetAudioComponent(uint64 AudioComponentID);

	// Fire and forget: no component, no ID. Use for anything you'll never pause or stop.
	UFUNCTION() virtual void PlaySoundOneShot(USoundBase* Sound, const float PitchMultiplier = 1, USoundConcurrency* ConcurrencySettings = nullptr) override;

	// We play a sound (regardless of audio spam)
	UFUNCTION() virtual uint64 PlaySound(USoundBase* Sound, const FAudioLocationInfo& Info = FAudioLocationInfo(), const float PitchMultiplier = 1, USoundConcurrency* ConcurrencySettings = nullptr) override;
	// We stop all instances of our sound to hear our sound play only once (handles audio spam)
	UFUNCTION() virtual uint64 PlaySoundInterrupt(USoundBase* Sound, const FAudioLocationInfo& Info = FAudioLocationInfo(), const float PitchMultiplier = 1, USoundConcurrency* ConcurrencySettings = nullptr) override;
	// We pause or resume all instances of our same sound
	UFUNCTION() virtual void SetSoundPause(USoundBase const* Sound, const bool bPaused) override;
	// We pause or resume only a specific sound linked to the AudioComponentID
	UFUNCTION() virtual void SetOneSoundPause(const uint64 AudioComponentID, const bool bPaused) override;
	// We pause or resume all sounds
	UFUNCTION() virtual void SetAllSoundPause(const bool bPaused) override;
	// We stop and destroy all instances of our sound
	UFUNCTION() virtual void StopSound(USoundBase const* Sound, const float FadeOut = 0.f) override;
	// We stop and destroy only a specific sound with an AudioComponentID
	UFUNCTION() virtual void StopOneSound(const uint64 AudioComponentID, const float FadeOut = 0.f) override;
	// We stop and destroy all sounds
	UFUNCTION() virtual void StopAllSound(const float FadeOut = 0.f) override;
};