// Survival Unleashed - data for the elemental staves (SCRUM: Add elemental staffs)

#pragma once

#include "CoreMinimal.h"
#include "Weapons/WeaponData.h"
#include "Enemies/EnemyBase.h" // EEnemyStatus
#include "StaffData.generated.h"

class UNiagaraSystem;

// One asset per element (DA_FireStaff, DA_IceStaff, ...). Every level of a staff uses the same asset;
// the weapon's upgrade index (0 = level 1) picks the row from the per-level arrays.
// Inherited fields used: Cooldown, Range, Knockback, Alignment, ProjectileType.
UCLASS()
class SURVIVALUNLEASHED_API UStaffData : public UWeaponData
{
	GENERATED_BODY()

public:
	// Damage per hit before player stats. Index 0 = level 1; past the end, the last entry is used.
	UPROPERTY(EditDefaultsOnly, Category = "Staff|Levels")
	TArray<float> DamagePerLevel = { 6.f, 8.f, 10.f, 13.f, 16.f, 20.f };

	// Projectiles (or zaps) per attack, before the player's Projectile Amount stat
	UPROPERTY(EditDefaultsOnly, Category = "Staff|Levels")
	TArray<int32> ProjectilesPerLevel = { 1, 1, 2, 3, 3, 4 };

	// Level required for tornado upgrade.
	UPROPERTY(EditDefaultsOnly, Category = "Staff|Levels", meta = (ClampMin = "0"))
	int32 TornadoLevel = 7;

	// Above 0: the first hit explodes and hits everything in this radius (Fire Staff)
	UPROPERTY(EditDefaultsOnly, Category = "Staff|Effect", meta = (ClampMin = "0"))
	float ExplosionRadius = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "Staff|Effect")
	bool bAppliesStatus = false;

	UPROPERTY(EditDefaultsOnly, Category = "Staff|Effect", meta = (EditCondition = "bAppliesStatus"))
	EEnemyStatus Status = EEnemyStatus::Burn;

	UPROPERTY(EditDefaultsOnly, Category = "Staff|Effect", meta = (EditCondition = "bAppliesStatus", ClampMin = "0"))
	float StatusDuration = 3.f;

	// Damage every 0.5 s for Burn and Freeze; unused for Stun
	UPROPERTY(EditDefaultsOnly, Category = "Staff|Effect", meta = (EditCondition = "bAppliesStatus", ClampMin = "0"))
	float StatusMagnitude = 2.f;

	// Optional. Projectile staves: spawned where a projectile hits (the Fire Staff's explosion).
	// Lightning: a beam system with a Vector user parameter named "BeamEnd".
	UPROPERTY(EditDefaultsOnly, Category = "Staff|Effect")
	TObjectPtr<UNiagaraSystem> HitEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Staff|Tornado") 
	TSubclassOf<AProjectileBase> TornadoType;

	UPROPERTY(EditDefaultsOnly, Category = "Staff|Tornado")
	UMaterialInterface* TornadoMaterial;

	// Length of the tornado's pulse.
	// Damage is handled between pulses.
	// The tornado will deal damage to overlapping enemies only during pulses.
	UPROPERTY(EditDefaultsOnly, Category = "Staff|Tornado", meta = (ClampMin = "0.1"))
	float PulseLength;

	// Scalar for the tornado effect's color under an active pulse.
	UPROPERTY(EditDefaultsOnly, Category = "Staff|Tornado", meta = (ClampMin = "0.0"))
	float PulseScalar;

	// Radius of the tornado's pull. 
	UPROPERTY(EditDefaultsOnly, Category = "Staff|Tornado", meta = (ClampMin = "0.0"))
	float PullRadius;

	// Strength of the tornado's pull; capped at PullSpeedMax.
	UPROPERTY(EditDefaultsOnly, Category = "Staff|Tornado", meta = (ClampMin = "0.0"))
	float PullStrength;


	// Minimum strength of the tornado's pull.
	UPROPERTY(EditDefaultsOnly, Category = "Staff|Tornado", meta = (ClampMin = "0.0"))
	float PullStrengthMin;

	// Maximum strength of the tornado's pull.
	UPROPERTY(EditDefaultsOnly, Category = "Staff|Tornado", meta = (ClampMin = "0.0"))
	float PullStrengthMax;

	// 
	UPROPERTY(EditDefaultsOnly, Category = "Staff|Tornado", meta = (ClampMin = "0.0"))
	float PullEffectOffset;

	UPROPERTY(EditDefaultsOnly, Category = "Staff|Tornado")
	float PullEffectSpeed;

	UPROPERTY(EditDefaultsOnly, Category = "Staff|Tornado", meta = (ClampMin = "0.0"))
	float SpawnInterval;

	// Period of time the tornado will be active.
	UPROPERTY(EditDefaultsOnly, Category = "Staff|Tornado", meta = (ClampMin = "0.0"))
	float LifeTime;

	// Cooldown for the damage pulse.
	UPROPERTY(EditDefaultsOnly, Category = "Staff|Tornado", meta = (ClampMin = "0.0"))
	float DamageCooldown;

	float GetLevelDamage(int32 Upgrade) const
	{
		return DamagePerLevel.IsEmpty() ? Damage : DamagePerLevel[FMath::Clamp(Upgrade, 0, DamagePerLevel.Num() - 1)];
	}

	int32 GetLevelProjectiles(int32 Upgrade) const
	{
		return ProjectilesPerLevel.IsEmpty() ? 1 : ProjectilesPerLevel[FMath::Clamp(Upgrade, 0, ProjectilesPerLevel.Num() - 1)];
	}
};
