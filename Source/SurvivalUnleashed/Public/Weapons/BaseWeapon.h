// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

#include "WeaponDatabase.h"
#include "GameFramework/Actor.h"

#include "BaseWeapon.generated.h"

class AEnemyBase;
class UWeaponData;
class USceneComponent;
class AProjectileBase;
class UWeaponSubsystem;
class UPlayerStatsComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWeaponHit, float, Damage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnWeaponAttack);

UCLASS(Abstract)
class SURVIVALUNLEASHED_API ABaseWeapon : public AActor
{
	GENERATED_BODY()
	
	bool bIsActive;
	int32 WeaponID;
	int32 CurrentAimPriority;
	float DamagePerSecond = 0.f;
	FTimerHandle TStartTimerTest, TStartTimerTest2;

public:

	// Sets default values for this actor's properties
	ABaseWeapon();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;


	UPROPERTY(BlueprintAssignable, Category = "Damage") FOnWeaponHit OnWeaponHit;
	UPROPERTY(BlueprintAssignable, Category = "Damage") FOnWeaponAttack OnWeaponAttack;
	UFUNCTION(BlueprintCallable, Category = "Weapon") inline bool AbsoluteRotation() const { return bAbsoluteRotation; }
	UFUNCTION(BlueprintCallable, Category = "Weapon") inline bool GetActiveStatus() const { return bIsActive; }
	UFUNCTION(BlueprintCallable, Category = "Weapon") static float ComputeWeaponHit(UWeaponData* W, UPlayerStatsComponent* P/*, UEnemyStats* E*/);
	UFUNCTION(BlueprintCallable, Category = "Weapon") virtual void StartWeapon(); // Overrride to prepare or start all weapon functions
	UFUNCTION(BlueprintCallable, Category = "Weapon") virtual void StopWeapon(); // Override to stop all weapon functions


	UFUNCTION(BlueprintCallable, Category = "WeaponType") inline EWeaponCategory GetEWeaponCategory() const { return Type; }
	inline void SetWeaponCategory(EWeaponCategory InType) { Type = InType; }
	UFUNCTION(BlueprintCallable, Category = "WeaponType") inline int32 GetWeaponUpgrade() const { return Upgrade; }
	UFUNCTION(BlueprintCallable, Category = "WeaponType") inline void SetWeaponUpgrade(int32 U) { Upgrade = U; }
	UFUNCTION(BlueprintCallable, Category = "WeaponType") inline int32 GetWeaponID() const { return WeaponID; }
	inline void SetWeaponID(int32 ID) { WeaponID = ID; }
	static float ComputeHitFromBase(float BaseDamage, UPlayerStatsComponent* P); // same formula, for weapons whose damage changes per level
	UFUNCTION(BlueprintCallable, Category = "WeaponType") virtual int32 GetShotCount() const { return 1; } // Override if weapon will shoot more than one projectile
	UFUNCTION(BlueprintCallable, Category = "WeaponType") virtual bool CanAim() const { return false; } // Override if weapon will be able to shoot aimed projectiles at enemies

	UFUNCTION(BlueprintCallable, Category = "Stats") void SetParent(AUC_Player* P);
	UFUNCTION(BlueprintCallable, Category = "Stats") inline UWeaponData* GetWeaponData() const { return Data; }

	UFUNCTION(BlueprintCallable, Category = "Damage") void PlayerLifeSteal(float Damage);
	UFUNCTION(BlueprintCallable, Category = "Damage") inline float GetDamagePerSecond() const { return DamagePerSecond; }
	UFUNCTION(BlueprintCallable, Category = "Damage") inline void AddToDamagePerSecond(float Damage) { DamagePerSecond += Damage; }
	UFUNCTION(BlueprintCallable, Category = "Damage") inline void ResetDamagePerSecond() { DamagePerSecond = 0.f; }
	UFUNCTION(BlueprintCallable, Category = "Damage") virtual void ApplyDamage(AActor* Source, AActor* Target); // Override if damage is handled differently

	UFUNCTION(BlueprintCallable, Category = "Aiming") bool FaceNearestEnemy(USceneComponent* ToRotate, AActor * WeaponParent,
		                                                                    float ProjectileReach, bool bFlipRotation = false, bool bForce = true);
	UFUNCTION(BlueprintCallable, Category = "Aiming") inline int32 GetAimPriority() const { return CurrentAimPriority; }
	UFUNCTION(BlueprintCallable, Category = "Aiming") void SetAimPriority(const int32 NewAimPriority) { CurrentAimPriority = NewAimPriority; }

protected:
	UPROPERTY() UWeaponSubsystem* WeaponSystem;
	UPROPERTY(EditDefaultsOnly, Category = "Properties") bool bAbsoluteRotation;                  // Rotates on its own regard
	UPROPERTY(VisibleAnywhere, Category = "Properties|WeaponType") EWeaponCategory Type;          // Identifies the category of this weapon
	UPROPERTY(VisibleAnywhere, Category = "Properties|WeaponType") int32 Upgrade;                 // Identifies the upgrade of this weapon
	UPROPERTY(VisibleAnywhere, Category = "Properties|Mesh") TObjectPtr<USkeletalMeshComponent> Mesh;        // Weapon's mesh
	UPROPERTY(EditDefaultsOnly, Category = "Properties|Stats") TObjectPtr<UWeaponData> Data;                 // Weapon's own data
	UPROPERTY(VisibleAnywhere, Category = "Properties|Stats") TObjectPtr<AUC_Player> Parent;                 // Reference to the player parent 
	UPROPERTY(VisibleAnywhere, Category = "Properties|Stats") TObjectPtr<UPlayerStatsComponent> ParentStats; // Reference to the player parent's stats component
	UPROPERTY(VisibleAnywhere, Category = "Properties|Components") TObjectPtr<USceneComponent> Pivot;        // Pivot used for the swinging motion; rotates only the sword and collision box


	// Damage for one hit before the target. Override when damage doesn't come straight from Data->Damage.
	virtual float GetHitDamage() const;
};