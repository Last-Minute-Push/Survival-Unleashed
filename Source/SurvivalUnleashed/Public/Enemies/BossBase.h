// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/EnemyBase.h"
#include "BossBase.generated.h"

class UBossEventSubsystem;
class UBossAttack;
class ASpawnDirector;
class ABossChest;
class ACharacter;

/**
 * Every boss reports the fight to UBossEventSubsystem,
 * drops a Boss Chest where it dies, and skips time scaling.
 * Attacks are UBossAttack components (see BossAttack.h): the boss finds them at BeginPlay and runs them.
 * Subclasses add the components, plus anything of their own (the Jaguar's stalk, the Queen's Royal Buzz).
 */
UCLASS(Abstract)
class SURVIVALUNLEASHED_API ABossBase : public AEnemyBase
{
	GENERATED_BODY()

public:
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) override;

	virtual void OnPoolAcquire_Implementation() override;
	virtual void OnPoolRelease_Implementation() override;

	virtual void Tick(float DeltaTime) override;

	// No contact damage while an attack says so (mid-leap: the landing is the hit)
	virtual float GetContactDamage() const override;

	// Health at the start of the fight. Bosses skip time scaling, so this is the full health.
	float GetFightMaxHealth() const { return FightMaxHealth; }

	// Fractions of full health where the boss changes phase, highest first (Gaia: 0.66, 0.33). Empty: no phases.
	virtual TArray<float> GetPhaseThresholds() const { return {}; }

	// ---- For attack components

	UCapsuleComponent* GetCapsule() const;

	// Traces down for the floor at Point. With bMustBeClear, fails on top of an obstacle or within Clearance of one.
	bool FindGround(const FVector & Point, bool bMustBeClear, FVector & OutGround, float Clearance = 60.f) const;

	// Summons go through the director, so they count as active enemies, scale with time and drop loot
	ASpawnDirector * GetSpawnDirector();

	// Turns toward Point at TurnSpeed
	void TurnTowards(const FVector& Point, float DeltaTime);

	// Throws the player roughly Distance uu straight away from From, with a small hop
	static void LaunchPlayerAway(ACharacter* Player, const FVector& From, float Distance);

protected:
	virtual void BeginPlay() override;

	// Stands still while an attack is under way
	virtual FVector GetDesiredDirection() const override;

	// Shown on the HUD boss bar
	UPROPERTY(EditDefaultsOnly, Category = "Boss")
	FText BossName;

	// Spawned from the pool where the boss dies.
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Loot")
	TSubclassOf<ABossChest> BossChestClass;

	// Plays on spawn
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Music")
	TObjectPtr<USoundBase> BossTheme;

	bool IsFightActive() const { return bFightActive; }

	// Reset attack timers here: pooled bosses are reused
	virtual void OnFightStarted() {}

	// Cancel anything in progress (telegraphs, casts). Attack components clean up on their own.
	virtual void OnFightEnded() {}

	// Once, when the boss dies in a fight (not when it leaves without dying)
	virtual void OnBossDefeated() {}

	// Return true to hold every attack, cooldowns included (Gaia's roar)
	virtual bool AreAttacksPaused() const { return false; }

	// An attack is telegraphing or under way
	bool IsAttacking() const { return GetAttackInProgress() != nullptr; }

	// Stops any attack in progress. Cooldowns keep their time.
	void CancelAttacks();

	bool IsFrozenOrStunned() const;

	UBossEventSubsystem* GetBossEvents() const;

private:
	void StartFight();
	void EndFight(bool bDied);
	void SpawnBossChest() const;

	void UpdateAttacks(float DeltaTime);
	UBossAttack* GetAttackInProgress() const;

	// Every attack component on this boss, by Priority
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBossAttack>> Attacks;

	float FightMaxHealth = 0.f;

	// Set on acquire, started on the first Tick, after the Spawn Director has finished setting us up
	bool bFightPending = false;
	bool bFightActive = false;

	// Updated before anything that can kill us
	FVector LastLocation = FVector::ZeroVector;

	TWeakObjectPtr<ASpawnDirector> SpawnDirector;
};
