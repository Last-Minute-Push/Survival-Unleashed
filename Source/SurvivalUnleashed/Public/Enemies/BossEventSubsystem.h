// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BossEventSubsystem.generated.h"

// Fires once when a boss fight starts
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnBossSpawned, const FText& /*BossName*/, float /*MaxHealth*/);
DECLARE_DELEGATE_OneParam(FOnBossMusicChanged, USoundBase* /*BossTheme*/);
DECLARE_DELEGATE(FOnBossSting);

// Fires every time the boss's health changes (damage or healing)
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnBossHealthChanged, float /*CurrentHealth*/, float /*MaxHealth*/);

// Fires once when the boss dies
DECLARE_MULTICAST_DELEGATE_OneParam(FOnBossDied, bool /*bFinalBoss*/);

// Fires when a boss with phases enters a new one (Gaia: 2, then 3). Every fight starts in phase 1 without a broadcast.
DECLARE_MULTICAST_DELEGATE_OneParam(FOnBossPhaseChanged, int32 /*Phase*/);

/**
 * One place for boss fight events, so listeners (HUD, Spawn Director) can bind before any boss exists.
 * Bosses report in and listeners never need a pointer to the boss. One boss at a time.
 *
 * Debug (non-shipping builds), for testing listeners without a real boss:
 *   su.Boss.FakeSpawn [MaxHealth] [Name]   e.g. su.Boss.FakeSpawn 3000 Elder Treant
 *   su.Boss.FakeDamage <Amount>            kills the fake boss when it reaches 0
 *   su.Boss.FakeDie
 *   su.Boss.FakePhased [MaxHealth]         a fake boss with phases at 66% and 33%; FakeDamage moves it through them
 * And for a real boss:
 *   su.Boss.Damage <Amount>                real damage through the boss's TakeDamage (Gaia: su.Boss.Damage 9000 -> phase 3)
 */
UCLASS()
class SURVIVALUNLEASHED_API UBossEventSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	FOnBossSpawned OnBossSpawned;
	FOnBossMusicChanged OnBossMusicChanged;
	FOnBossSting OnBossSting;
	FOnBossHealthChanged OnBossHealthChanged;
	FOnBossDied OnBossDied;
	FOnBossPhaseChanged OnBossPhaseChanged;

	// Called by a boss when its fight starts. Starts at full health, in phase 1. Replaces any boss still active.
	// PhaseThresholds: fractions of full health where the phases change, highest first. Empty for a boss without phases.
	void ReportBossSpawned(AActor* Boss, const FText& BossName, float MaxHealth, TConstArrayView<float> PhaseThresholds = {}, USoundBase* InBossTheme = nullptr);

	// Called by the boss after its health changes. Ignored when no boss is active.
	void ReportBossHealth(float CurrentHealth);

	// Called by the boss when it dies. Ignored when no boss is active, so a double death can't fire twice.
	void ReportBossDied(bool bFinalBoss = false);

	// Called by a boss with phases when it enters a later one. Ignored when no boss is active or the phase isn't new.
	void ReportBossPhase(int32 Phase);

	// For listeners created mid-fight (a HUD rebuilt after a resolution change, for example)
	bool IsBossActive() const { return bBossActive; }
	const FText& GetBossName() const { return BossName; }
	float GetBossHealth() const { return BossHealth; }
	float GetBossMaxHealth() const { return BossMaxHealth; }

	// For the boss bar's phase markers. Valid from OnBossSpawned on: empty for a boss without phases.
	const TArray<float>& GetPhaseThresholds() const { return PhaseThresholds; }
	int32 GetBossPhase() const { return BossPhase; }

	// Null during a fake fight from the debug commands
	AActor* GetBoss() const { return Boss.Get(); }

	// Called by a boss when it drops its Boss Chest.
	void ReportBossChest(AActor * Chest);
	
	// The uncollected Boss Chest nearest to Location, or null if none are left.
	// A collected chest goes back to the pool hidden, so it counts as gone.
	AActor * GetNearestBossChest(const FVector & Location) const;

	// Sets the testing music for su.Boss.FakeSpawn
	inline void SetBossTestMusic(USoundBase* InTestTheme) { BossTestTheme = InTestTheme; }

protected:
	// Only real game worlds, not editor preview worlds
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	TWeakObjectPtr<AActor> Boss;
	FText BossName;
	float BossHealth = 0.f;
	float BossMaxHealth = 0.f;
	bool bBossActive = false;
	TArray<float> PhaseThresholds;
	int32 BossPhase = 0;
	TObjectPtr<USoundBase> BossTheme;
	TObjectPtr<USoundBase> BossTestTheme;
	TArray<TWeakObjectPtr<AActor>> BossChests;
};
