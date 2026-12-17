// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Weapons/BaseWeapon.h"
#include "Enemies/HordeSubsystem.h"
#include "BaseBowToGun.generated.h"

class UHordeSubsystem;

/**
 * 
 */
UCLASS()
class SURVIVALUNLEASHED_API ABaseBowToGun : public ABaseWeapon
{
	GENERATED_BODY()

	FName ProjectileHitFunction;

	void StartAim(); // Begins aiming
	void StopAim();  // Stops aiming and fires the projectile
	inline void HideProjectile(bool bHide) { DisplayProjectile->AddLocalOffset(FVector(0.f, 0.f, bHide ? ProjectileDisappearingHeight : -ProjectileDisappearingHeight)); }

	UFUNCTION(Category = "Attack") void StormRifle(AActor* Source, AActor* Target);

public:
	ABaseBowToGun();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void StartWeapon() override;
	virtual void StopWeapon() override;
	virtual bool CanAim() const override { return true; }

protected:
	float Radius;    // Data->DistanceFromPlayer
	float Range;     // Data->Range	
	float Height;    // Data->Height
	float Damage;    // Data->Damage
	float Cooldown;  // Data->Cooldown * 0.5f (one half for TFireCooldown, the other half for TAimDelay)
	float Knockback; // Data->Knockback
	float Speed;     // Data->AttackSpeed
	float Pierce;    // Data->Pierce
	int32 EvolutionLevel;
	//TObjectPtr<UCurveLinearColor> NiBoltColor;
	//FLinearColor NiImpactColor;
	//FLinearColor NiSparkColor;
	//FLinearColor NiLingeringColor;
	FTimerHandle TFireCooldown, TAimDelay;
	UHordeSubsystem* Horde;
	UPROPERTY(VisibleAnywhere, Category = "Properties|ProjectileMesh")  TObjectPtr<USkeletalMeshComponent> DisplayProjectile; // Mesh for the display arrow that appears before spawning the real moving projectile arrow
	UPROPERTY(EditDefaultsOnly, Category = "Properties|ProjectileMesh") float ProjectileDisappearingHeight;                   // Height the arrow mesh will travel to "disappear"
	UPROPERTY(EditDefaultsOnly, Category = "Properties|StormRifle") float DamageChainRange;                                   // How far the enemyes should be to trigger the damage chain
	UPROPERTY(EditDefaultsOnly, Category = "Properties|StormRifle") int32 DamageChainCountMax;                                // Max number of enemies that can be affected by the chain
};