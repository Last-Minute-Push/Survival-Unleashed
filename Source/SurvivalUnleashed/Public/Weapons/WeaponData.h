// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Utility/PlayerStatsComponent.h" // EPlayerStats
#include "Weapons/WeaponDatabase.h"       // EWeaponCategory
#include "WeaponData.generated.h"

class UImage;
class UNiagaraSystem;
class AProjectileBase;
class UCurveLinearColor;

UENUM(BlueprintType)
enum class Focus : uint8
{
	Barbaric     UMETA(DisplayName = "Barbaric"),
	Intelligence UMETA(DisplayName = "Intelligence"),
	Modern       UMETA(DisplayName = "Modern"),
};

/**
 * 
 */
UCLASS()
class SURVIVALUNLEASHED_API UWeaponData : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditDefaultsOnly, Category = "Defaults")                                           EWeaponCategory WeaponType;
	UPROPERTY(EditDefaultsOnly, Category = "Defaults|UpgradeCard")                               FText Name = FText::GetEmpty();
	UPROPERTY(EditDefaultsOnly, Category = "Defaults|UpgradeCard")                               FText Description = FText::GetEmpty();

	UPROPERTY(EditDefaultsOnly, Category = "Defaults|UpgradeCard")                               TObjectPtr<UTexture2D> Icon;
	UPROPERTY(EditDefaultsOnly, Category = "Evolution")                                          int32 EvolutionLevel;
	UPROPERTY(EditDefaultsOnly, Category = "Evolution")                                          TMap<EPlayerStats, int32> EvolutionRequirements;
	UPROPERTY(EditDefaultsOnly, Category = "DefaultStats", meta = (ClampMin = "0"))              float Damage;
	UPROPERTY(EditDefaultsOnly, Category = "DefaultStats", meta = (ClampMin = "0.1"))            float Cooldown;
	UPROPERTY(EditDefaultsOnly, Category = "DefaultStats", meta = (ClampMin = "0.1"))            float Range;
	UPROPERTY(EditDefaultsOnly, Category = "DefaultStats", meta = (ClampMin = "0"))              float Knockback;
	UPROPERTY(EditDefaultsOnly, Category = "DefaultStats", meta = (ClampMin = "0"))              float AttackSpeed;
	UPROPERTY(EditDefaultsOnly, Transient, Category = "DefaultStats")                            Focus Alignment;

	UPROPERTY(EditDefaultsOnly, Category = "EvolutionStats", meta = (ClampMin = "0"))            float HealAmount;

	UPROPERTY(EditDefaultsOnly, Category = "Properties|Mesh", meta = (ClampMin = "0"))           float Height;
	UPROPERTY(EditDefaultsOnly, Category = "Properties|Mesh", meta = (ClampMin = "0"))           float DistanceFromPlayer;
	UPROPERTY(EditDefaultsOnly, Category = "Properties|ProjectileMesh")                          TSubclassOf<AProjectileBase> ProjectileType;
	UPROPERTY(EditDefaultsOnly, Category = "Properties|Projectile", meta = (ClampMin = "0"))     float ProjectileDamage;
	UPROPERTY(EditDefaultsOnly, Category = "Properties|Projectile", meta = (ClampMin = "-1"))    int32 ProjectilePierce;
	UPROPERTY(EditDefaultsOnly, Category = "Properties|Projectile", meta = (ClampMin = "0"))     float ProjectileSpeed;
	UPROPERTY(EditDefaultsOnly, Category = "Properties|Projectile", meta = (ClampMin = "0"))     float ProjectileKnockback;
	UPROPERTY(EditDefaultsOnly, Category = "Properties|Projectile", meta = (ClampMin = "0"))     float ProjectileRange;

	UPROPERTY(EditDefaultsOnly, Category = "Properties|Niagara|Default")                         TObjectPtr<UNiagaraSystem> NiagaraDefault;

	UPROPERTY(EditDefaultsOnly, Category = "Properties|Niagara|Default")                         TObjectPtr<UCurveLinearColor> NiDefaultColor;

	UPROPERTY(EditDefaultsOnly, Category = "Properties|Niagara|Default")                         FLinearColor NiDefaultImpactColor;

	UPROPERTY(EditDefaultsOnly, Category = "Properties|Niagara|Default")                         FLinearColor NiDefaultSparkColor;

	UPROPERTY(EditDefaultsOnly, Category = "Properties|Niagara|Default")                         FLinearColor NiDefaultLingeringColor;

	UPROPERTY(EditDefaultsOnly, Category = "Properties|Niagara|Trails")                          TObjectPtr<UNiagaraSystem> NiagaraTrail;
	UPROPERTY(EditDefaultsOnly, Category = "Properties|Niagara|Trails", meta = (ClampMin = "0")) float NiTrailWidth;
	UPROPERTY(EditDefaultsOnly, Category = "Properties|Niagara|Trails")                          FLinearColor NiTrailColor;
	UPROPERTY(EditDefaultsOnly, Category = "Properties|Niagara|Trails", meta = (ClampMin = "0")) float NiTrailLifespan;

};