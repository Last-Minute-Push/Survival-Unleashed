// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/BossBase.h"
#include "GaiasAvatar.generated.h"

class UBossGroundSlam;
class UBossRootWalls;
class UBossPounce;
class UBossCallPack;
class UBossSummonRing;
class AGaiasAvatar;

// Gaia's own Custom Primitive Data slots, on top of EnemyMaterialData (8-11 are left free for the Elite outline)
namespace GaiaMaterialData
{
	constexpr int32 Phase = 12;       // 1, 2, 3: the heart and flowers change color
	constexpr int32 PouncePose = 13;  // the Pounce's pose; the Ground Slam keeps AttackPose (7)
	constexpr int32 Roar = 14;        // 0 -> 1 over the roar, then back to 0
}

// Native hooks for VFX and sounds: bind with AddUObject
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnGaiaRoar, AGaiasAvatar* /*Gaia*/, int32 /*NewPhase*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnGaiaDefeated, AGaiasAvatar* /*Gaia*/);

/**
 * Final boss (20:00). Gaia takes form and fights with the earlier bosses' attacks, in three phases:
 *  - Phase 1 (100-66% health): the Treant's Ground Slam and Root Walls
 *  - Phase 2 (66-33%): adds the Jaguar's Pounce and Call the Pack
 *  - Phase 3 (33-0%): adds the Hive Queen's swarm, with the same cap of 60
 * Each phase change is a roar: RoarTime of standing still, invulnerable, after a blast that knocks back the player
 * and nearby enemies. A hit that crosses both thresholds goes straight to phase 3, with one roar.
 * The attacks are the shared components (BossAttacks.h) with the original bosses' numbers.
 * Defeating her wins the run (OnDefeated). No Boss Chest: leave Boss Chest Class empty.
 * Health (12,000), speed (200), contact damage, 100% knockback resistance and bIgnoresPull come from her EnemyData.
 */
UCLASS()
class SURVIVALUNLEASHED_API AGaiasAvatar : public ABossBase
{
	GENERATED_BODY()

public:
	AGaiasAvatar();

	virtual void Tick(float DeltaTime) override;

	// Takes nothing during the roar (no damage, flash or number), and checks for a phase change after every hit
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) override;

	virtual TArray<float> GetPhaseThresholds() const override { return { Phase2Threshold, Phase3Threshold }; }

	int32 GetPhase() const { return Phase; }
	bool IsRoaring() const { return RoarRemaining > 0.f; }

	// A phase change: the roar starts (NewPhase is 2 or 3)
	FOnGaiaRoar OnRoar;

	// She died: the run is won
	FOnGaiaDefeated OnDefeated;

protected:
	virtual void OnFightStarted() override;
	virtual void OnBossDefeated() override;
	virtual bool AreAttacksPaused() const override { return IsRoaring(); }
	virtual FVector GetDesiredDirection() const override;
	virtual bool IsFinalBoss() const override { return true; }

	// ---- Phases

	UPROPERTY(EditDefaultsOnly, Category = "Gaia|Phases", meta = (ClampMin = "0", ClampMax = "1"))
	float Phase2Threshold = 0.66f;

	UPROPERTY(EditDefaultsOnly, Category = "Gaia|Phases", meta = (ClampMin = "0", ClampMax = "1"))
	float Phase3Threshold = 0.33f;

	// ---- Roar

	UPROPERTY(EditDefaultsOnly, Category = "Gaia|Roar", meta = (ClampMin = "0.1"))
	float RoarTime = 2.f;

	// The player and enemies within this distance are knocked back when the roar starts
	UPROPERTY(EditDefaultsOnly, Category = "Gaia|Roar", meta = (ClampMin = "0"))
	float RoarRadius = 800.f;

	// Roughly how far the player is thrown (uu)
	UPROPERTY(EditDefaultsOnly, Category = "Gaia|Roar", meta = (ClampMin = "0"))
	float RoarPlayerKnockback = 600.f;

	// Before each enemy's knockback resistance
	UPROPERTY(EditDefaultsOnly, Category = "Gaia|Roar", meta = (ClampMin = "0"))
	float RoarEnemyKnockback = 600.f;

	// ---- Attacks (the original bosses' numbers; only the classes and decal materials need setting)

	UPROPERTY(VisibleAnywhere, Category = "Attacks")
	TObjectPtr<UBossGroundSlam> GroundSlam;

	UPROPERTY(VisibleAnywhere, Category = "Attacks")
	TObjectPtr<UBossRootWalls> RootWalls;

	UPROPERTY(VisibleAnywhere, Category = "Attacks")
	TObjectPtr<UBossPounce> Pounce;

	UPROPERTY(VisibleAnywhere, Category = "Attacks")
	TObjectPtr<UBossCallPack> CallPack;

	UPROPERTY(VisibleAnywhere, Category = "Attacks")
	TObjectPtr<UBossSummonRing> Swarm;

private:
	int32 Phase = 1;
	float RoarRemaining = 0.f;

	int32 GetPhaseForHealth() const;
	void EnterPhase(int32 NewPhase);

	// Switches on the attacks this phase adds. Newly switched-on attacks wait their FirstDelay.
	void ApplyPhaseAttacks();

	void KnockBackAround();
};
