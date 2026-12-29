// Fill out your copyright notice in the Description page of Project Settings.


#include "Framework/UGI_SUGameInstance.h"
#include "Sound/SoundBase.h"
#include "AudioDevice.h"
#include "Core/SUSaveGame.h"
#include "Kismet/GameplayStatics.h"
#include "EnhancedInputSubsystems.h"
#include "UserSettings/EnhancedInputUserSettings.h"
#include "Actor/UC_Player.h"
#include "Actor/EXP_PickUp.h"
#include "Core/PermanentUpgradeRules.h"

#ifndef UINT64_MAX
#define UINT64_MAX 0xffffffffffffffffui64
#endif // !UINT64_MAX

DEFINE_LOG_CATEGORY_STATIC(LogGameInstance, Log, All);

UUGI_SUGameInstance::UUGI_SUGameInstance() : AudioLibraryClass(UAudioLibrary::StaticClass()) {}

void UUGI_SUGameInstance::Init()
{
	Super::Init();
	//LoadOrCreateSave();
}


//----------------------------------------------------------------------//
// Level Handling
//----------------------------------------------------------------------//

void UUGI_SUGameInstance::LoadLevel(const int32 LevelIndex)
{
	UWorld* World = GetWorld();

	if (!World)
	{
		UE_LOG(LogGameInstance, Error, TEXT("Failed to retrieve world!"));
		return;
	}
	else if (!GEngine)
	{
		UE_LOG(LogGameInstance, Error, TEXT("GEngine is nullptr!"));
		return;
	}

	// Setting travel type and retrieving World Context
	const ETravelType TravelType = TRAVEL_Absolute;

	// Retrieving level name
	if (GameLevels.Num() == 0)
	{
		UE_LOG(LogGameInstance, Error, TEXT("No levels are present in the GameLevels array from the GameInstance!"));
		return;
	}

	FString LevelName = GameLevels[LevelIndex].ToString();

	// Verifying the level exists if it's a local file
	FURL TestURL(&WorldContext->LastURL, *LevelName, TravelType);
	if (TestURL.IsLocalInternal() && !GEngine->MakeSureMapNameIsValid(TestURL.Map))
	{
		UE_LOG(LogGameInstance, Error, TEXT("The level \"%s\" could not be found!"), *TestURL.Map);
		return;
	}
	CurrentLevel = LevelIndex;

	// Allows the client to travel to the level.
	GEngine->SetClientTravel(World, *LevelName, TravelType);
}

void UUGI_SUGameInstance::LoadLevelSafe(const int32 LevelIndex)
{
	if (GameLevels.IsValidIndex(LevelIndex)) LoadLevel(LevelIndex);
	else UE_LOG(LogGameInstance, Error, TEXT("The level index (%i) is not a valid index in the game instance!"), CurrentLevel);
}


void UUGI_SUGameInstance::ReloadLevel()
{
	LoadLevelSafe(CurrentLevel);
}

void UUGI_SUGameInstance::QuitToMenu()
{
	LoadLevelSafe(MainMenuIndex);
}

void UUGI_SUGameInstance::QuitTheGame()
{
	UWorld* World = GetWorld();

	if (!World)
	{
		UE_LOG(LogGameInstance, Error, TEXT("Failed to retrieve world!"));
		return;
	}
	else if (World->GetGameInstance() != this) // Also checks if GameInstance is nullptr. "this" can't ever be nullptr.
	{
		UE_LOG(LogGameInstance, Error, TEXT("Failed to retrieve game instance or not using same instance!"));
	}

	// Retrieve the controller and send the shutdown command to it
	for (ULocalPlayer* LP : LocalPlayers)
	{
		if (APlayerController* PC = LP->PlayerController)
		{
			PC->ConsoleCommand("quit force");
			return;
		}
	}
}

bool UUGI_SUGameInstance::AddEXPtoNearestOne(FVector EnemyLocation, int32 EXPvalue)
{
	EXPActors.RemoveAll([](const TWeakObjectPtr<AActor>& Gem) { return !Gem.IsValid(); });

	AEXP_PickUp* Nearest = nullptr;
	float NearestDistSq = TNumericLimits<float>::Max();
	for (const TWeakObjectPtr<AActor>& Weak : EXPActors)
	{
		AEXP_PickUp* Gem = Cast<AEXP_PickUp>(Weak.Get());

		// Skip gems sitting in the pool and gems already flying to the player
		if (!Gem || Gem->IsHidden() || (PlayerItself && PlayerItself->AttractedActors.Contains(Weak)))
		{
			continue;
		}

		const float DistSq = FVector::DistSquared(Gem->GetActorLocation(), EnemyLocation);
		if (DistSq < NearestDistSq)
		{
			NearestDistSq = DistSq;
			Nearest = Gem;
		}
	}

	if (!Nearest)
	{
		return false;
	}
	Nearest->SetExpValue(Nearest->GetEXPValue() + EXPvalue);
	ClosestEXPActor = Nearest;
	return true;
}

void UUGI_SUGameInstance::EnableMerge()
{
	if (calledMerge == false) {
		bool check = false;
		for (int i = 0; i < EXPActors.Num(); i++) {
			AEXP_PickUp* EXP = Cast<AEXP_PickUp>(EXPActors[i]);
			if (EXP) {
				if (EXP->MergeMode) {
					check = true;
				}
			}
		}
		if (check == false) {
			if (EXPActors.Num() > 1) {
				if (EXPActors[0].Get()) {
					AEXP_PickUp* EXP = Cast<AEXP_PickUp>(EXPActors[0]);
					if (EXP) {
						EXP->MergetoSelf();
						EXP->ForceMergeTime();
						calledMerge = true;
					}
				}
			}
		}
	}
}

//----------------------------------------------------------------------//
// Save / Run Results
//----------------------------------------------------------------------//

void UUGI_SUGameInstance::LoadOrCreateSave()
{
	if (UGameplayStatics::DoesSaveGameExist(SaveSlotName, SaveUserIndex))
	{
		SaveData = Cast<USUSaveGame>(UGameplayStatics::LoadGameFromSlot(SaveSlotName, SaveUserIndex));
		if (!SaveData) UE_LOG(LogGameInstance, Warning, TEXT("Save \"%s\" exists but could not be loaded. Creating a new one."), *SaveSlotName);
	}

	if (!SaveData)
	{
		SaveData = Cast<USUSaveGame>(UGameplayStatics::CreateSaveGameObject(USUSaveGame::StaticClass()));
		UE_LOG(LogGameInstance, Log, TEXT("Created new save \"%s\"."), *SaveSlotName);
		SaveProgress();
		return;
	}

	if (SaveData->SaveVersion < USUSaveGame::LatestVersion)
	{
		// Fix up older saves one version at a time
		if (SaveData->SaveVersion < 2)
		{
			// v1 had no way to buy ranks, so nothing has been spent yet
			SaveData->SpentPoints = 0;
		}
	}
	// v3 added UnlockedCharacters and LastCharacter: empty is right for an old save (only the Villager)
	// v4 added Leaderboard: an old save starts with an empty board

	// The last difficulty picked, so the select screen and the next run start on it
	DifficultyMultiplier = SaveData->LastDifficulty;

	// Mark it current, or the fixups above run again on every load (and would wipe SpentPoints each time)
	SaveData->SaveVersion = USUSaveGame::LatestVersion;
	SaveProgress();

	UE_LOG(LogGameInstance, Log, TEXT("Loaded save \"%s\": %d points, best time %.1f s."), *SaveSlotName, SaveData->UpgradePoints, SaveData->BestTime);
}

float UUGI_SUGameInstance::GetLastDifficulty()
{
	return SaveData ? SaveData->LastDifficulty : NormalMulti;
}

void UUGI_SUGameInstance::SetLastDifficulty(float Difficulty)
{
	if (!SaveData || SaveData->LastDifficulty == Difficulty) return;
	SaveData->LastDifficulty = Difficulty;
	SaveProgress();
}

void UUGI_SUGameInstance::SetDifficultyNormal()
{
	DifficultyMultiplier = NormalMulti;
}

void UUGI_SUGameInstance::SetDifficultyHard()
{
	DifficultyMultiplier = HardMulti;
}

void UUGI_SUGameInstance::SaveProgress()
{
	if (!SaveData) return;

	if (!UGameplayStatics::SaveGameToSlot(SaveData, SaveSlotName, SaveUserIndex))
		UE_LOG(LogGameInstance, Error, TEXT("Failed to write save \"%s\"!"), *SaveSlotName);
}

void UUGI_SUGameInstance::RecordRunResults(const FRunResults& Results)
{
	LastRunResults = Results;
	if (!SaveData) return;

	LastRunResults.PreviousBestTime = SaveData->BestTime;
	LastRunResults.PreviousBestKills = SaveData->BestKills;
	LastRunResults.PreviousBestLevel = SaveData->BestLevel;
	LastRunResults.PreviousBestScore = SaveData->BestScore;
	LastRunResults.bNewPersonalBest = Results.bVictory || Results.TimeSurvived > SaveData->BestTime;
	LastRunResults.PointsEarned = FMath::FloorToInt(Results.CalculatePoints() * DifficultyMultiplier);
	LastRunResults.Difficulty = DifficultyMultiplier > NormalMulti ? FName(TEXT("Hard")) : FName(TEXT("Normal"));

	SaveData->UpgradePoints += LastRunResults.PointsEarned;
	SaveData->BestTime = FMath::Max(SaveData->BestTime, Results.TimeSurvived);
	SaveData->BestKills = FMath::Max(SaveData->BestKills, Results.Kills);
	SaveData->BestLevel = FMath::Max(SaveData->BestLevel, Results.LevelReached);
	SaveData->BestScore = FMath::Max(SaveData->BestScore, static_cast<float>(LastRunResults.PointsEarned));
	LastRunResults.LeaderboardRank = AddToLeaderboard(MakeLeaderboardEntry(LastRunResults));
	SaveProgress();
	NotifyPointsChanged();
}

//----------------------------------------------------------------------//
// Leaderboard
//----------------------------------------------------------------------//

const TArray<FLeaderboardEntry>& UUGI_SUGameInstance::GetLeaderboard() const
{
	static const TArray<FLeaderboardEntry> NoRuns;
	return SaveData ? SaveData->Leaderboard : NoRuns;
}

FLeaderboardEntry UUGI_SUGameInstance::MakeLeaderboardEntry(const FRunResults& Results) const
{
	FLeaderboardEntry Entry;
	Entry.TimeSurvived = Results.TimeSurvived;
	Entry.Kills = Results.Kills;
	Entry.Score = Results.PointsEarned;
	Entry.LevelReached = Results.LevelReached;
	Entry.Character = GetLastCharacter(); // set when Play is pressed, and unchanged by Retry
	Entry.Difficulty = Results.Difficulty;
	Entry.bVictory = Results.bVictory;
	Entry.Date = FDateTime::Now();
	return Entry;
}

int32 UUGI_SUGameInstance::AddToLeaderboard(const FLeaderboardEntry& Entry)
{
	if (!SaveData) return 0;

	TArray<FLeaderboardEntry>& Board = SaveData->Leaderboard;

	// Goes in front of the first run it beats, so it lands behind any run it only ties
	int32 Index = Board.IndexOfByPredicate([&Entry](const FLeaderboardEntry& Other) { return Entry.IsBetterThan(Other); });
	if (Index == INDEX_NONE) Index = Board.Num();
	if (Index >= USUSaveGame::MaxLeaderboardEntries) return 0; // worse than every run on a full board

	Board.Insert(Entry, Index);
	if (Board.Num() > USUSaveGame::MaxLeaderboardEntries)
	{
		Board.SetNum(USUSaveGame::MaxLeaderboardEntries); // drops the run pushed down to 11th
	}
	return Index + 1;
}

//----------------------------------------------------------------------//
// Permanent Upgrades
//----------------------------------------------------------------------//

int32 UUGI_SUGameInstance::GetUpgradePoints() const
{
	return SaveData ? SaveData->UpgradePoints : 0;
}

int32 UUGI_SUGameInstance::GetPermanentRank(FName Stat) const
{
	return SaveData ? SaveData->PermanentRanks.FindRef(Stat) : 0;
}

int32 UUGI_SUGameInstance::GetTotalPermanentRanks() const
{
	int32 Total = 0;
	if (SaveData)
	{
		for (const TPair<FName, int32>& Rank : SaveData->PermanentRanks)
		{
			Total += Rank.Value;
		}
	}
	return Total;
}

int32 UUGI_SUGameInstance::GetPermanentFocus(Focus FocusStat) const
{
	if (!SaveData) return 0;

	switch (FocusStat)
	{
	case Focus::Intelligence: return SaveData->FocusIntelligence;
	case Focus::Barbaric:     return SaveData->FocusBarbaric;
	case Focus::Modern:       return SaveData->FocusModern;
	default:                  return 0;
	}
}

int32 UUGI_SUGameInstance::GetFocusPointsSpent() const
{
	return SaveData ? SaveData->FocusIntelligence + SaveData->FocusBarbaric + SaveData->FocusModern : 0;
}

bool UUGI_SUGameInstance::TryBuyRank(FName Stat, int32 Cost, int32 MaxRank)
{
	if (!SaveData || Stat.IsNone() || Cost < 0) return false;

	// FindRef doesn't add an entry, so a refused purchase leaves the map untouched
	const int32 Rank = SaveData->PermanentRanks.FindRef(Stat);
	if (Rank >= MaxRank || SaveData->UpgradePoints < Cost) return false;

	SaveData->PermanentRanks.Add(Stat, Rank + 1);
	SaveData->UpgradePoints -= Cost;
	SaveData->SpentPoints += Cost;
	SaveProgress();
	NotifyPointsChanged();
	return true;
}

bool UUGI_SUGameInstance::TrySpendFocusPoint(Focus FocusStat, int32 FocusPointsEarned)
{
	if (!SaveData || GetFocusPointsSpent() >= FocusPointsEarned) return false;

	switch (FocusStat)
	{
	case Focus::Intelligence: ++SaveData->FocusIntelligence; break;
	case Focus::Barbaric:     ++SaveData->FocusBarbaric;     break;
	case Focus::Modern:       ++SaveData->FocusModern;       break;
	default:                  return false;
	}

	SaveProgress();
	return true;
}

void UUGI_SUGameInstance::RefundAllRanks()
{
	if (!SaveData) return;

	SaveData->UpgradePoints += SaveData->SpentPoints;
	SaveData->SpentPoints = 0;
	SaveData->PermanentRanks.Empty();

	// Permanent focus points come from ranks, so they're refunded with them
	SaveData->FocusIntelligence = 0;
	SaveData->FocusBarbaric = 0;
	SaveData->FocusModern = 0;

	SaveProgress();
	NotifyPointsChanged();
}

void UUGI_SUGameInstance::UpdatePlayerKeyBinds()
{
	if (PlayerItself) {
		SaveKeyBinds();
		PlayerItself->UpdateKeyBinds();
	}
}
void UUGI_SUGameInstance::SaveKeyBinds() {
	if (SaveData && PlayerMappingContext) {
		TArray<FEnhancedActionKeyMapping>& AllMappings = const_cast<TArray<FEnhancedActionKeyMapping>&>(PlayerMappingContext->GetMappings());
		for (int32 i = 0; i < AllMappings.Num(); i++) {
			if (AllMappings[i].Action == MoveAction) {
				switch (i) {
				case 0:
					SaveData->ForwardInput.Key = AllMappings[i].Key;
					break;
				case 1:
					SaveData->DownInput.Key = AllMappings[i].Key;
					break;
				case 2:
					SaveData->LeftInput.Key = AllMappings[i].Key;
					break;
				case 3:
					SaveData->RightInput.Key = AllMappings[i].Key;
					break;
				}
			}
			if (AllMappings[i].Action == DashAction) {
				SaveData->DashInput.Key = AllMappings[i].Key;
			}
		}
		SaveProgress();
	}
}
void UUGI_SUGameInstance::LoadKeyBinds() {
	if (SaveData && PlayerMappingContext) {
		TArray<FEnhancedActionKeyMapping>& AllMappings = const_cast<TArray<FEnhancedActionKeyMapping>&>(PlayerMappingContext->GetMappings());
		for (int32 i = 0; i < AllMappings.Num(); i++) {
			if (AllMappings[i].Action == MoveAction) {
				switch (i) {
				case 0:
					AllMappings[i].Key = SaveData->ForwardInput.Key;
					break;
				case 1:
					AllMappings[i].Key = SaveData->DownInput.Key;
					break;
				case 2:
					AllMappings[i].Key = SaveData->LeftInput.Key;
					break;
				case 3:
					AllMappings[i].Key = SaveData->RightInput.Key;
					break;
				}
			}
			if (AllMappings[i].Action == DashAction) {
				AllMappings[i].Key = SaveData->DashInput.Key;
			}
		}
		UpdatePlayerKeyBinds();
	}
}

#if AUDIO_MANAGER_TEST
void UUGI_SUGameInstance::AudioManagerTest()
{
	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(this/*GetWorld()->GetGameInstance()*/))
	{
		float Delay = 5.f;
		float Volume = 1.f;
		float OldSongFadeOut = 1.f;
		float NewSongFadeIn = 1.f;
		FTimerHandle D1, D2, D3, D4, D5, D6, D7, D8, D9, D10, D11, D12, D13, D14, D15, D16, D17, D18, D19, D20, D21;

		UE_LOG(LogGameInstance, Log, TEXT("- START OF AUDIO MANAGER TEST -"));

		// Play Music
		I->PlayMusic(I->GetLibrary()->BGM_TestSong2, NewSongFadeIn, 0.f, Volume);
		UE_LOG(LogGameInstance, Log, TEXT("Playing song 2"));

		// Replace Music
		GetTimerManager().SetTimer(D1, [I, NewSongFadeIn, OldSongFadeOut, Volume]
			{
				I->PlayMusic(I->GetLibrary()->BGM_TestSong1, NewSongFadeIn, OldSongFadeOut, Volume);
				UE_LOG(LogGameInstance, Log, TEXT("Stopping current song and playing song 1"));
			}, Delay, false);

		// Pause and Resume
		Delay = 15.f;
		GetTimerManager().SetTimer(D2, [I]
			{
				I->SetMusicPause(true);
				UE_LOG(LogGameInstance, Log, TEXT("Paused song"));
			}, Delay, false);

		Delay = 17.f;
		GetTimerManager().SetTimer(D3, [I]
			{
				I->SetMusicPause(false);
				UE_LOG(LogGameInstance, Log, TEXT("Resumed song"));
			}, Delay, false);

		// Stacking and destacking (useful for pause menu music, for instance)
		Delay = 20.f;
		GetTimerManager().SetTimer(D4, [I, NewSongFadeIn, OldSongFadeOut, Volume]
			{
				I->StackMusic(I->GetLibrary()->BGM_TestSong2, NewSongFadeIn, Volume);
				UE_LOG(LogGameInstance, Log, TEXT("Stacking and playing song 2"));
			}, Delay, false);

		Delay = 25.f;
		GetTimerManager().SetTimer(D5, [I, NewSongFadeIn, OldSongFadeOut, Volume]
			{
				I->StackMusic(I->GetLibrary()->BGM_TestSong3, NewSongFadeIn, Volume);
				UE_LOG(LogGameInstance, Log, TEXT("Stacking and playing song 3"));
			}, Delay, false);

		Delay = 30.f;
		GetTimerManager().SetTimer(D6, [I, OldSongFadeOut]
			{
				I->DestackMusic(OldSongFadeOut);
				UE_LOG(LogGameInstance, Log, TEXT("Destacking and playing song 2"));
			}, Delay, false);

		Delay = 35.f;
		GetTimerManager().SetTimer(D7, [I, OldSongFadeOut, this]
			{
				I->DestackMusic(OldSongFadeOut);
				UE_LOG(LogGameInstance, Log, TEXT("Destacking and playing song 1"));
			}, Delay, false);


		// Stop Music
		Delay = 40.f;
		GetTimerManager().SetTimer(D8, [I, OldSongFadeOut]
			{
				I->StopMusic(OldSongFadeOut);
				UE_LOG(LogGameInstance, Log, TEXT("Stopping playback for song 1"));
			}, Delay, false);

		// Playing Sound (No interruptions)
		Delay = 45.f;
		GetTimerManager().SetTimer(D9, [I, Volume]
			{
				I->PlaySound(I->GetLibrary()->SFX_TestSound1, Volume);
				UE_LOG(LogGameInstance, Log, TEXT("Playing sound 1"));
			}, Delay, false);


		Delay = 45.5f;
		GetTimerManager().SetTimer(D10, [I, Volume]
			{
				I->PlaySound(I->GetLibrary()->SFX_TestSound1, Volume);
				UE_LOG(LogGameInstance, Log, TEXT("Repeating sound (no interruption)"));
			}, Delay, false);

		// Playing Sound (with interrutpions)
		Delay = 50.f;
		GetTimerManager().SetTimer(D11, [I, Volume]
			{
				I->PlaySound(I->GetLibrary()->SFX_TestSound1, Volume);
				UE_LOG(LogGameInstance, Log, TEXT("Playing sound 1"));
			}, Delay, false);

		Delay = 50.5f;
		GetTimerManager().SetTimer(D12, [I, Volume]
			{
				I->PlaySoundInterrupt(I->GetLibrary()->SFX_TestSound1, Volume);
				UE_LOG(LogGameInstance, Log, TEXT("Repeating sound (interrupted)"));
			}, Delay, false);

		// Pausing Sound
		Delay = 55.f;
		GetTimerManager().SetTimer(D13, [I, Volume]
			{
				I->PlaySound(I->GetLibrary()->SFX_TestSound1, Volume);
				UE_LOG(LogGameInstance, Log, TEXT("Playing sound 1"));
			}, Delay, false);

		Delay = 55.5f;
		GetTimerManager().SetTimer(D14, [I, Volume]
			{
				I->PlaySound(I->GetLibrary()->SFX_TestSound2, Volume);
				UE_LOG(LogGameInstance, Log, TEXT("Playing sound 2"));
			}, Delay, false);

		Delay = 56.f;
		GetTimerManager().SetTimer(D15, [I]
			{
				I->SetAllSoundPause(true);
				UE_LOG(LogGameInstance, Log, TEXT("Sounds paused"));
			}, Delay, false);

		Delay = 57.f;
		GetTimerManager().SetTimer(D16, [I]
			{
				I->SetAllSoundPause(false);
				UE_LOG(LogGameInstance, Log, TEXT("Sounds Resumed"));
			}, Delay, false);

		// Stopping Sound
		Delay = 60.f;
		GetTimerManager().SetTimer(D17, [I, Volume]
			{
				I->PlaySound(I->GetLibrary()->SFX_TestSound1, Volume);
				UE_LOG(LogGameInstance, Log, TEXT("Playing sound 1"));
			}, Delay, false);

		Delay = 60.5f;
		GetTimerManager().SetTimer(D18, [I, Volume]
			{
				I->PlaySound(I->GetLibrary()->SFX_TestSound2, Volume);
				UE_LOG(LogGameInstance, Log, TEXT("Playing sound 2"));
			}, Delay, false);

		Delay = 61.f;
		GetTimerManager().SetTimer(D19, [I]
			{
				I->StopAllSound();
				UE_LOG(LogGameInstance, Log, TEXT("Sounds stopped"));
			}, Delay, false);

		Delay = 62.f;
		GetTimerManager().SetTimer(D20, [I]
			{
				I->SetAllSoundPause(true);
				UE_LOG(LogGameInstance, Log, TEXT("Pause sanity"));
			}, Delay, false);

		Delay = 63.f;
		GetTimerManager().SetTimer(D21, [I]
			{
				I->StopAllSound();
				UE_LOG(LogGameInstance, Log, TEXT("Stop sanity"));
				UE_LOG(LogGameInstance, Log, TEXT("- END OF AUDIO MANAGER TEST -"));
			}, Delay, false);
	}
}
#endif

void UUGI_SUGameInstance::ApplyMusicVolume()
{
	if (IsValid(CurrentMusic))
	{
		CurrentMusic->SetVolumeMultiplier(GetMusicVolume());
	}

	MusicStack.RemoveAll([](const TObjectPtr<UAudioComponent>& Song) { return !IsValid(Song); });
	for (TObjectPtr<UAudioComponent>& Song : MusicStack)
	{
		if (IsValid(Song))
		{
			Song->SetVolumeMultiplier(GetMusicVolume()); // Master volume is already factored into the music volume
		}
	}
}

void UUGI_SUGameInstance::ApplySoundVolume()
{
	for (TObjectPtr<UAudioComponent>& Sound : ActiveSounds)
	{
		if (IsValid(Sound))
		{
			Sound->SetVolumeMultiplier(GetSoundVolume()); // Master volume is already factored into the sound volume
		}
	}
}

//----------------------------------------------------------------------//
// IAudioManagerInterface
//----------------------------------------------------------------------//

namespace
{
	// Drops components that were destroyed or have finished/stopped playing (paused ones stay active)
	void PruneFinished(TArray<TObjectPtr<UAudioComponent>>& List)
	{
		List.RemoveAll([](const TObjectPtr<UAudioComponent>& Audio) { return !IsValid(Audio) || !Audio->IsActive(); });
	}
}

UAudioComponent* UUGI_SUGameInstance::CreateAudio(USoundBase* Sound, const FAudioLocationInfo& Info, float VolumeMultiplier, float PitchMultiplier,
	USoundConcurrency* ConcurrencySettings, bool bPersistAcrossLevels)
{
	if (!Sound)
	{
		UE_LOG(LogGameInstance, Error, TEXT("No valid sound was provided!"));
		return nullptr;
	}

	UAudioComponent* Audio = nullptr;
	if (Info.bVectorLocation)
	{
		Audio = UGameplayStatics::SpawnSoundAtLocation(this, Sound, Info.AudioLocation, FRotator::ZeroRotator, GetSoundVolume(), PitchMultiplier, 0.f, nullptr, ConcurrencySettings);
	}
	else if (IsValid(Info.AudioAttachment))
	{
		Audio = UGameplayStatics::SpawnSoundAttached(Sound, Info.AudioAttachment, Info.AttachPoint, FVector::ZeroVector,
			EAttachLocation::Type::KeepRelativeOffset, true, GetSoundVolume(), PitchMultiplier, 0.f, nullptr, ConcurrencySettings);
	}
	else
	{
		Audio = UGameplayStatics::CreateSound2D(this, Sound, GetSoundVolume(), PitchMultiplier, 0.f, ConcurrencySettings);
	}

	if (!Audio)
	{
		UE_LOG(LogGameInstance, Error, TEXT("Could not create audio for %s"), *Sound->GetName());
	}
	return Audio;
}

float UUGI_SUGameInstance::GetMasterVolume() const
{
	return SaveData->MasterVolume;
}

float UUGI_SUGameInstance::GetMusicVolume(bool bRaw) const
{
	return bRaw ? SaveData->MusicVolume : SaveData->MasterVolume * SaveData->MusicVolume;
}

float UUGI_SUGameInstance::GetSoundVolume(bool bRaw) const
{
	return bRaw ? SaveData->SoundVolume : SaveData->MasterVolume * SaveData->SoundVolume;
}

void UUGI_SUGameInstance::SetMasterVolume(float Volume)
{
	SaveData->MasterVolume = FMath::Clamp(Volume, 0.f, 1.f);

	ApplyMusicVolume();
	ApplySoundVolume();
}

void UUGI_SUGameInstance::SetMusicVolume(float Volume)
{
	SaveData->MusicVolume = FMath::Clamp(Volume, 0.f, 1.f);

	ApplyMusicVolume();
}

void UUGI_SUGameInstance::SetSoundVolume(float Volume)
{
	SaveData->SoundVolume = FMath::Clamp(Volume, 0.f, 1.f);

	ApplySoundVolume();
}

// - Music -

uint64 UUGI_SUGameInstance::PlayMusic(USoundBase* Music, const float NewFadeIn, const float OldFadeOut, const float PitchMultiplier, USoundConcurrency* ConcurrencySettings)
{
	StopMusic(OldFadeOut); // the old song fades and stops itself; it no longer affects the new one

	CurrentMusic = CreateAudio(Music, FAudioLocationInfo(), GetMusicVolume(), PitchMultiplier, ConcurrencySettings, /*bPersistAcrossLevels*/ true);
	if (!CurrentMusic)
	{
		return UINT64_MAX;
	}

	if (OldFadeOut > 0.f)
	{
		// Start once the old song is gone. Weak pointer: the song may be stopped before the timer fires.
		TWeakObjectPtr<UAudioComponent> Song = CurrentMusic;
		GetTimerManager().SetTimer(MusicFadeInTimer, [Song, NewFadeIn]
			{
				if (Song.IsValid()) Song->FadeIn(NewFadeIn);
			}, OldFadeOut, false);
	}
	else
	{
		CurrentMusic->FadeIn(NewFadeIn);
	}

	return CurrentMusic->GetAudioComponentID();
}

void UUGI_SUGameInstance::SetMusicPause(const bool bPaused)
{
	if (IsValid(CurrentMusic)) CurrentMusic->SetPaused(bPaused);
	else UE_LOG(LogGameInstance, Warning, TEXT("There is no music present that can be paused now!"));
}

uint64 UUGI_SUGameInstance::StackMusic(USoundBase* Music, const float FadeIn, const float PitchMultiplier, USoundConcurrency* ConcurrencySettings)
{
	if (IsValid(CurrentMusic))
	{
		GetTimerManager().ClearTimer(MusicFadeInTimer);
		CurrentMusic->SetPaused(true);
		MusicStack.Push(CurrentMusic);
		CurrentMusic = nullptr;
	}
	else UE_LOG(LogGameInstance, Warning, TEXT("No music to stack; playing the new song only."));

	return PlayMusic(Music, FadeIn, 0.f, PitchMultiplier, ConcurrencySettings);
}

void UUGI_SUGameInstance::DestackMusic(const float FadeOut, const bool bSkipResume)
{
	StopMusic(FadeOut);

	MusicStack.RemoveAll([](const TObjectPtr<UAudioComponent>& Song) { return !IsValid(Song); });
	if (MusicStack.IsEmpty())
	{
		UE_LOG(LogGameInstance, Warning, TEXT("There is no music present in the MusicStack!"));
		return;
	}

	CurrentMusic = MusicStack.Pop();
	if (bSkipResume)
	{
		return; // stays paused until SetMusicPause(false)
	}

	if (FadeOut > 0.f)
	{
		TWeakObjectPtr<UAudioComponent> Song = CurrentMusic;
		GetTimerManager().SetTimer(DestackResumeTimer, [Song]
			{
				if (Song.IsValid()) Song->SetPaused(false);
			}, FadeOut, false);
	}
	else
	{
		CurrentMusic->SetPaused(false);
	}
}

void UUGI_SUGameInstance::ResetStack()
{
	for (UAudioComponent* Song : MusicStack)
	{
		if (IsValid(Song)) Song->Stop(); // paused songs would otherwise live forever
	}
	MusicStack.Reset();
}

void UUGI_SUGameInstance::StopMusic(const float FadeOut)
{
	// A song waiting to fade in or resume shouldn't start after being stopped
	GetTimerManager().ClearTimer(MusicFadeInTimer);
	GetTimerManager().ClearTimer(DestackResumeTimer);

	UAudioComponent* Song = CurrentMusic;
	CurrentMusic = nullptr;
	if (!IsValid(Song))
	{
		return;
	}

	if (FadeOut > 0.f)
	{
		Song->FadeOut(FadeOut, 0.f); // stops itself when the fade ends
		PruneFinished(FadingOutMusic);
		FadingOutMusic.Add(Song);    // keep it referenced until then
	}
	else
	{
		Song->Stop();
	}
}

// - Sounds -

UAudioComponent* UUGI_SUGameInstance::GetAudioComponent(uint64 AudioComponentID)
{
	PruneFinished(ActiveSounds);
	for (UAudioComponent* Audio : ActiveSounds)
	{
		if (Audio->GetAudioComponentID() == AudioComponentID)
		{
			return Audio;
		}
	}
	UE_LOG(LogGameInstance, Warning, TEXT("Audio Component not found!"));

	return nullptr;
}

void UUGI_SUGameInstance::PlaySoundOneShot(USoundBase* Sound, const float PitchMultiplier, USoundConcurrency* ConcurrencySettings)
{
	if (Sound)
	{
		UGameplayStatics::PlaySound2D(this, Sound, GetSoundVolume(), PitchMultiplier, 0.f, ConcurrencySettings);
	}
}

uint64 UUGI_SUGameInstance::PlaySound(USoundBase* Sound, const FAudioLocationInfo& Info, const float PitchMultiplier, USoundConcurrency* ConcurrencySettings)
{
	PruneFinished(ActiveSounds);

	UAudioComponent* Audio = CreateAudio(Sound, Info, GetSoundVolume(), PitchMultiplier, ConcurrencySettings, /*bPersistAcrossLevels*/ false);
	if (!Audio)
	{
		return UINT64_MAX;
	}

	ActiveSounds.Add(Audio);
	Audio->Play();
	return Audio->GetAudioComponentID();
}

uint64 UUGI_SUGameInstance::PlaySoundInterrupt(USoundBase* Sound, const FAudioLocationInfo& Info, const float PitchMultiplier, USoundConcurrency* ConcurrencySettings)
{
	StopSound(Sound);
	return PlaySound(Sound, Info, PitchMultiplier, ConcurrencySettings);
}

void UUGI_SUGameInstance::SetSoundPause(USoundBase const* Sound, const bool bPaused)
{
	PruneFinished(ActiveSounds);
	for (UAudioComponent* Audio : ActiveSounds)
	{
		if (Audio->Sound.Get() == Sound) Audio->SetPaused(bPaused);
	}
}

void UUGI_SUGameInstance::SetOneSoundPause(const uint64 AudioComponentID, const bool bPaused)
{
	PruneFinished(ActiveSounds);
	for (UAudioComponent* Audio : ActiveSounds)
	{
		if (Audio->GetAudioComponentID() == AudioComponentID)
		{
			Audio->SetPaused(bPaused);
			return;
		}
	}
	UE_LOG(LogGameInstance, Warning, TEXT("Cannot pause or resume a sound that is not currently playing!"));
}

void UUGI_SUGameInstance::SetAllSoundPause(const bool bPaused)
{
	PruneFinished(ActiveSounds);
	for (UAudioComponent* Audio : ActiveSounds)
	{
		Audio->SetPaused(bPaused);
	}
}

void UUGI_SUGameInstance::StopSound(USoundBase const* Sound, const float FadeOut)
{
	bool bFading = FadeOut > 0.f;
	for (UAudioComponent* Audio : ActiveSounds)
		if (IsValid(Audio) && Audio->Sound.Get() == Sound)
			bFading ? Audio->FadeOut(FadeOut, 0.f) : Audio->Stop();

	if (bFading)
	{
		GetTimerManager().SetTimer(SoundFadeOutTimer, [this]
			{
				PruneFinished(ActiveSounds);
			}, FadeOut, false);
	}
	else PruneFinished(ActiveSounds); // removal happens after the loop, never during it
}

void UUGI_SUGameInstance::StopOneSound(const uint64 AudioComponentID, const float FadeOut)
{
	bool bFading = FadeOut > 0.f;
	for (UAudioComponent* Audio : ActiveSounds)
	{
		if (IsValid(Audio) && Audio->GetAudioComponentID() == AudioComponentID)
		{
			if (bFading)
			{
				Audio->FadeOut(FadeOut, 0.f);
				GetTimerManager().SetTimer(SoundFadeOutTimer, [this]
					{
						PruneFinished(ActiveSounds);
					}, FadeOut, false);
			}
			else
			{
				Audio->Stop();
				PruneFinished(ActiveSounds); // removal happens after the loop, never during it
			}
			break;
		}
	}	
}

void UUGI_SUGameInstance::StopAllSound(const float FadeOut)
{
	if (FadeOut > 0.f)
	{
		for (UAudioComponent* Audio : ActiveSounds)
			if (IsValid(Audio)) Audio->FadeOut(FadeOut, 0.f);

		GetTimerManager().SetTimer(SoundFadeOutTimer, [this]
			{
				ActiveSounds.Reset();
			}, FadeOut, false);
	}
	else
	{
		for (UAudioComponent* Audio : ActiveSounds)
			if (IsValid(Audio)) Audio->Stop();

		ActiveSounds.Reset();
	}
}

void UUGI_SUGameInstance::NotifyPointsChanged()
{
	OnUpgradePointsChanged.Broadcast(GetUpgradePoints());
}

bool UUGI_SUGameInstance::IsCharacterUnlocked(FName CharacterId) const
{
	return SaveData && SaveData->UnlockedCharacters.Contains(CharacterId);
}

bool UUGI_SUGameInstance::TryUnlockCharacter(FName CharacterId, int32 Cost)
{
	if (!SaveData || CharacterId.IsNone() || Cost < 0) return false;
	if (SaveData->UnlockedCharacters.Contains(CharacterId)) return false; // already owned: don't charge twice
	if (SaveData->UpgradePoints < Cost) return false;

	// Not added to SpentPoints, so Refund All gives back ranks but never re-locks a character
	SaveData->UpgradePoints -= Cost;
	SaveData->UnlockedCharacters.Add(CharacterId);

	//for setting the character after buying it initially
	if (CharacterId == FName("CHR_Fighter")) {
		PlayerData = FighterData;
		UBalancedPlayerDataAsset* Data = Cast<UBalancedPlayerDataAsset>(FighterData);
		Data->Unlocked = true;
	}
	else if (CharacterId == FName("CHR_Ranger")) {
		PlayerData = RangerData;
		UBalancedPlayerDataAsset* Data = Cast<UBalancedPlayerDataAsset>(RangerData);
		Data->Unlocked = true;
	}
	else if (CharacterId == FName("CHR_Wizard")) {
		PlayerData = WizardData;
		UBalancedPlayerDataAsset* Data = Cast<UBalancedPlayerDataAsset>(WizardData);
		Data->Unlocked = true;
	}
	SaveProgress();
	NotifyPointsChanged();
	return true;
}

FName UUGI_SUGameInstance::GetLastCharacter() const
{
	return SaveData ? SaveData->LastCharacter : NAME_None;
}

void UUGI_SUGameInstance::SetLastCharacter(FName CharacterId)
{
	if (!SaveData || SaveData->LastCharacter == CharacterId) return;
	SaveData->LastCharacter = CharacterId;
	SaveProgress();
}

int32 UUGI_SUGameInstance::GetStatRank(EPlayerStats Stat) const
{
	return GetPermanentRank(UPermanentUpgradeRules::GetStatKey(Stat));
}

int32 UUGI_SUGameInstance::GetNextStatRankCost(EPlayerStats Stat) const
{
	return UpgradeRules ? UpgradeRules->GetNextRankCost(GetStatRank(Stat)) : -1;
}

bool UUGI_SUGameInstance::TryBuyStatRank(EPlayerStats Stat)
{
	const int32 Cost = GetNextStatRankCost(Stat);
	if (Cost < 0 || Stat == EPlayerStats::EPS_Count) return false;

	// TryBuyRank still checks the cap and the points, so a 6th rank or an unaffordable one is refused there
	return TryBuyRank(UPermanentUpgradeRules::GetStatKey(Stat), Cost, UpgradeRules->GetMaxRank());
}

int32 UUGI_SUGameInstance::GetPermanentFocusPointsEarned() const
{
	return UpgradeRules ? GetTotalPermanentRanks() / FMath::Max(1, UpgradeRules->RanksPerFocusPoint) : 0;
}

bool UUGI_SUGameInstance::TrySpendPermanentFocusPoint(Focus FocusStat)
{
	return TrySpendFocusPoint(FocusStat, GetPermanentFocusPointsEarned());
}

void UUGI_SUGameInstance::SU_GivePoints(int32 Points)
{
	if (!SaveData) return;
	SaveData->UpgradePoints = FMath::Max(0, SaveData->UpgradePoints + Points);
	SaveProgress();
	UE_LOG(LogGameInstance, Display, TEXT("Upgrade points: %d"), SaveData->UpgradePoints);
}

void UUGI_SUGameInstance::SU_BuyRank(const FString& Stat)
{
	// "Health" -> EPS_Health
	const int64 Value = StaticEnum<EPlayerStats>()->GetValueByNameString(FString(TEXT("EPS_")) + Stat);
	if (Value == INDEX_NONE || Value >= static_cast<int64>(EPlayerStats::EPS_Count))
	{
		UE_LOG(LogGameInstance, Warning, TEXT("No stat called \"%s\""), *Stat);
		return;
	}

	const EPlayerStats PlayerStat = static_cast<EPlayerStats>(Value);
	const bool bBought = TryBuyStatRank(PlayerStat);
	UE_LOG(LogGameInstance, Display, TEXT("%s %s: rank %d, %d points left"),
		bBought ? TEXT("Bought") : TEXT("Refused"), *Stat, GetStatRank(PlayerStat), GetUpgradePoints());
}

void UUGI_SUGameInstance::SU_RefundAll()
{
	RefundAllRanks();
	UE_LOG(LogGameInstance, Display, TEXT("Refunded: %d points"), GetUpgradePoints());
}

void UUGI_SUGameInstance::SU_ShowRanks()
{
	for (int32 i = 0; i < static_cast<int32>(EPlayerStats::EPS_Count); ++i)
	{
		const EPlayerStats Stat = static_cast<EPlayerStats>(i);
		if (const int32 Rank = GetStatRank(Stat))
		{
			UE_LOG(LogGameInstance, Display, TEXT("%s: %d"), *UPermanentUpgradeRules::GetStatKey(Stat).ToString(), Rank);
		}
	}
	UE_LOG(LogGameInstance, Display, TEXT("%d points, %d ranks, focus %d earned / %d spent"),
		GetUpgradePoints(), GetTotalPermanentRanks(), GetPermanentFocusPointsEarned(), GetFocusPointsSpent());
}

void UUGI_SUGameInstance::SU_SpendFocus(const FString& FocusName)
{
	Focus FocusStat;
	if (FocusName.Equals(TEXT("Intelligence"), ESearchCase::IgnoreCase))  FocusStat = Focus::Intelligence;
	else if (FocusName.Equals(TEXT("Barbaric"), ESearchCase::IgnoreCase)) FocusStat = Focus::Barbaric;
	else if (FocusName.Equals(TEXT("Modern"), ESearchCase::IgnoreCase))   FocusStat = Focus::Modern;
	else
	{
		UE_LOG(LogGameInstance, Warning, TEXT("No focus stat called \"%s\""), *FocusName);
		return;
	}

	const bool bSpent = TrySpendPermanentFocusPoint(FocusStat);
	UE_LOG(LogGameInstance, Display, TEXT("%s %s: %d spent / %d earned"),
		bSpent ? TEXT("Spent") : TEXT("Refused"), *FocusName, GetFocusPointsSpent(), GetPermanentFocusPointsEarned());
}

void UUGI_SUGameInstance::SU_AddRun(float Seconds, int32 Kills)
{
	FRunResults Run;
	Run.TimeSurvived = Seconds;
	Run.Kills = Kills;
	Run.PointsEarned = Run.CalculatePoints();

	const int32 Rank = AddToLeaderboard(MakeLeaderboardEntry(Run));
	SaveProgress();
	if (Rank > 0) { UE_LOG(LogGameInstance, Display, TEXT("Run %.0f s, %d kills: rank %d"), Seconds, Kills, Rank); }
	else { UE_LOG(LogGameInstance, Display, TEXT("Run %.0f s, %d kills: didn't make the board"), Seconds, Kills); }
}

void UUGI_SUGameInstance::SU_ShowLeaderboard()
{
	const TArray<FLeaderboardEntry>& Board = GetLeaderboard();
	if (Board.IsEmpty())
	{
		UE_LOG(LogGameInstance, Display, TEXT("Leaderboard is empty"));
		return;
	}

	for (int32 i = 0; i < Board.Num(); ++i)
	{
		const FLeaderboardEntry& E = Board[i];
		const int32 Seconds = FMath::FloorToInt(E.TimeSurvived);
		UE_LOG(LogGameInstance, Display, TEXT("%2d. %02d:%02d%s  %d kills, %d pts, lv %d, %s, %s, %s"),
			+i + 1, Seconds / 60, Seconds % 60, E.bVictory ? TEXT(" WIN") : TEXT(""),
			+E.Kills, E.Score, E.LevelReached, *E.Character.ToString(), *E.Difficulty.ToString(),
			+*E.Date.ToString(TEXT("%Y-%m-%d %H:%M")));
	}
}

void UUGI_SUGameInstance::SU_ClearLeaderboard()
{
	if (!SaveData) return;
	SaveData->Leaderboard.Empty();
	SaveProgress();
	UE_LOG(LogGameInstance, Display, TEXT("Leaderboard cleared"));
}