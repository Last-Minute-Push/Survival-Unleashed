// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/BossBase.h"
#include "HiveQueen.generated.h"

class UDecalComponent;
class UMaterialInstanceDynamic;
class UBossSummonRing;
class AHiveQueen;

// Native hooks for VFX and sounds: bind with AddUObject
DECLARE_MULTICAST_DELEGATE_OneParam(FOnHiveQueenEvent, AHiveQueen*);

/**
 * Third boss (15:00). She never moves: she floods the arena with Hornet Swarms until the player pushes through to her.
 *  - Spawn Swarm: 8 hornets around her every 4 s, while fewer than 60 of hers are alive
 *  - Royal Buzz: when the player is within BuzzRadius, her wings flare gold for BuzzFlareTime, then a shockwave
 *    damages and knocks back a player who's still inside
 * The swarm is a shared component (UBossSummonRing), run by ABossBase; the Royal Buzz is her own.
 * Freeze and Stun pause both timers. Her hornets stay and keep fighting after she dies.
 * Health, contact damage, XP, knockback resistance, move speed 0 and bIgnoresPull come from her EnemyData.
 *
 * AttackPose for the material: 0 -> 1 over the flare (wings spread and glow), 1 -> 0 after the buzz.
 */
UCLASS()
class SURVIVALUNLEASHED_API AHiveQueen : public ABossBase
{
	GENERATED_BODY()

public:
	AHiveQueen();

	virtual void Tick(float DeltaTime) override;

	// The flare starts (the telegraph), and the shockwave goes off
	FOnHiveQueenEvent OnRoyalBuzzFlare;
	FOnHiveQueenEvent OnRoyalBuzz;

	int32 GetSwarmCount() const;

protected:
	virtual void BeginPlay() override;
	virtual FVector GetDesiredDirection() const override { return FVector::ZeroVector; }
	virtual void OnFightStarted() override;
	virtual void OnFightEnded() override;

	// ---- Arrival

	// She moves this far from the player when the fight starts, off screen, so the player has to go to her.
	// Shorter distances are tried if the spot is blocked or outside the play area.
	UPROPERTY(EditDefaultsOnly, Category = "Hive Queen|Arrival", meta = (ClampMin = "0"))
	float ArrivalDistance = 1800.f;

	// ---- Spawn Swarm

	// Set its Summon Class to the Hornet. Her defaults (8 every 4 s, cap 60) are set in the constructor.
	UPROPERTY(VisibleAnywhere, Category = "Attacks")
	TObjectPtr<UBossSummonRing> Swarm;

	// ---- Royal Buzz

	// Same kind of decal material as the Treant's slam and the Jaguar's pounce: a ring with a scalar "Progress" (0 to 1)
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UDecalComponent> BuzzDecal;

	UPROPERTY(EditDefaultsOnly, Category = "Hive Queen|Royal Buzz", meta = (ClampMin = "0.1"))
	float BuzzInterval = 5.f;

	UPROPERTY(EditDefaultsOnly, Category = "Hive Queen|Royal Buzz", meta = (ClampMin = "0"))
	float BuzzRadius = 400.f;

	UPROPERTY(EditDefaultsOnly, Category = "Hive Queen|Royal Buzz", meta = (ClampMin = "0.01"))
	float BuzzFlareTime = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Hive Queen|Royal Buzz", meta = (ClampMin = "0"))
	float BuzzDamage = 10.f;

	// Roughly how far the player is thrown (uu), as a launch with a small hop
	UPROPERTY(EditDefaultsOnly, Category = "Hive Queen|Royal Buzz", meta = (ClampMin = "0"))
	float BuzzKnockback = 800.f;

	// The wings settle back over this long after the buzz
	UPROPERTY(EditDefaultsOnly, Category = "Hive Queen|Royal Buzz", meta = (ClampMin = "0.01"))
	float BuzzSettleTime = 0.4f;

	UPROPERTY(EditDefaultsOnly, Category = "Hive Queen|Sounds", meta = (ClampMin = "0.1"))
	float HiveSoundPitchMin = 1.f;

	UPROPERTY(EditDefaultsOnly, Category = "Hive Queen|Sounds", meta = (ClampMin = "0.1"))
	float HiveSoundPitchMax = 1.3f;

	UPROPERTY(EditDefaultsOnly, Category = "Hive Queen|Sounds", meta = (ClampMin = "0.1"))
	float HiveSoundFadeOutTime = 1.f;

private:
	enum class EBuzzState : uint8
	{
		Idle,
		Flare,  // telegraph: the wings spread and glow, the ring fills
		Settle  // after the shockwave: the wings fold back
	};

	EBuzzState BuzzState = EBuzzState::Idle;
	float BuzzElapsed = 0.f;
	float BuzzCooldown = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BuzzDecalMaterial;

	uint64 SoundID_Hive;
	TObjectPtr<UAudioComponent> HiveSounds;

	void MoveToArrivalSpot();

	void StartFlare();
	void ReleaseBuzz();
	void SetBuzzTelegraph(bool bVisible, float Progress = 0.f);
	void SetHiveSoundPitch(float PitchMutliplier);
	// The player if they're inside the ring, otherwise null
	APawn* GetPlayerInBuzzRange() const;
};
