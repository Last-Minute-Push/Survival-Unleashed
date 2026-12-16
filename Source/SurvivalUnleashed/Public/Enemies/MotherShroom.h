// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/EnemyBase.h"
#include "MotherShroom.generated.h"

class AMotherShroom;
class UNiagaraSystem;
class USoundBase;
class USoundConcurrency;

// Native hook for VFX and sounds, once per heal pulse (bind with AddUObject). Healed: how many enemies gained health.
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnHealPulse, AMotherShroom* /*Shroom*/, int32 /*Healed*/);

/**
 * Support enemy (13:00). Teaches target priority: she hangs back behind the horde and heals everything around her.
 *  - Keeps MinDistance to MaxDistance from the player. Too close, she backs away; too far, she comes in.
 *    In between she drifts to just behind the nearest group of enemies, so the horde stands between her and the player.
 *    Backing into an obstacle or the jungle wall corners her.
 *  - Heal Aura: every HealInterval, every enemy within HealRadius heals HealFraction of its max health.
 *    Bosses are never healed, and neither is she.
 * Freeze and Stun pause the aura as well as her movement.
 * Health, speed, contact damage, XP and the Healing Fruit chance come from her EnemyData, like any enemy.
 *
 * AttackPose for the material: 1 on each heal pulse, fading to 0 over PulseFadeTime (her cap glows brighter).
 */
UCLASS()
class SURVIVALUNLEASHED_API AMotherShroom : public AEnemyBase
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual void OnPoolAcquire_Implementation() override;

	FOnHealPulse OnHealPulse;

	// For VFX: the aura's ring should match this
	float GetHealRadius() const { return HealRadius; }

protected:
	virtual FVector GetDesiredDirection() const override;

	// ---- Keeping her distance

	UPROPERTY(EditDefaultsOnly, Category = "Mother Shroom|Distance", meta = (ClampMin = "0"))
	float MinDistance = 700.f;

	UPROPERTY(EditDefaultsOnly, Category = "Mother Shroom|Distance", meta = (ClampMin = "0"))
	float MaxDistance = 1000.f;

	// Enemies within this distance of her count as the group she hides behind
	UPROPERTY(EditDefaultsOnly, Category = "Mother Shroom|Distance", meta = (ClampMin = "0"))
	float GroupRadius = 800.f;

	// How far behind the group's center (away from the player) she tries to stand
	UPROPERTY(EditDefaultsOnly, Category = "Mother Shroom|Distance", meta = (ClampMin = "0"))
	float BehindGroupOffset = 250.f;

	// How hard she drifts toward that spot while in range (1 = full speed)
	UPROPERTY(EditDefaultsOnly, Category = "Mother Shroom|Distance", meta = (ClampMin = "0", ClampMax = "1"))
	float DriftWeight = 0.5f;

	// ---- Heal Aura

	UPROPERTY(EditDefaultsOnly, Category = "Mother Shroom|Heal Aura", meta = (ClampMin = "0.1"))
	float HealInterval = 2.f;

	UPROPERTY(EditDefaultsOnly, Category = "Mother Shroom|Heal Aura", meta = (ClampMin = "0"))
	float HealRadius = 400.f;

	// Of each enemy's own max health (after time scaling)
	UPROPERTY(EditDefaultsOnly, Category = "Mother Shroom|Heal Aura", meta = (ClampMin = "0", ClampMax = "1"))
	float HealFraction = 0.05f;

	// The cap's glow fades back over this long after each pulse
	UPROPERTY(EditDefaultsOnly, Category = "Mother Shroom|Heal Aura", meta = (ClampMin = "0.01"))
	float PulseFadeTime = 0.6f;

	// ---- Heal pulse feedback, played from OnHealPulse
	
	// NS_ShroomHealPulse. Receives User.Radius = HealRadius, so the ring always matches the aura.
	UPROPERTY(EditDefaultsOnly, Category = "Mother Shroom|Heal Aura|Feedback")
	TObjectPtr<UNiagaraSystem> HealPulseVFX;
	
	UPROPERTY(EditDefaultsOnly, Category = "Mother Shroom|Heal Aura|Feedback")
	TObjectPtr<USoundBase> HealPulseSound;
	
	// Stops several shrooms pulsing together from stacking into one loud chime
	UPROPERTY(EditDefaultsOnly, Category = "Mother Shroom|Heal Aura|Feedback")
	TObjectPtr<USoundConcurrency> HealPulseConcurrency;
	
	virtual void BeginPlay() override;

private:
	float HealCooldown = 0.f;
	float PulseGlow = 0.f;

	// Reused for every neighbor search, so nothing is allocated per frame
	mutable TArray<const AEnemyBase*> NearbyScratch;

	void HealPulse();
	void SetPulseGlow(float Value);
	void PlayPulseFeedback(AMotherShroom* Shroom, int32 Healed);

	// Where she'd like to stand while in range: just behind the nearest group, as seen from the player. False if alone.
	bool FindSpotBehindGroup(const FVector& PlayerLocation, FVector& OutSpot) const;
};
