// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Actor/UC_Player.h"           // Function inlining
#include "UI/UpgradeCard.h"            // FUpgradeCardInfo
#include "WeaponSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnWeaponsUI, EWeaponCategory, Category, int, Level);

UENUM(BlueprintType)
enum class EWeaponUpgradeStatus : uint8
{
	E_Success    UMETA(DisplayName = "Success"),
	E_MaxUpgrade UMETA(DisplayName = "Max Upgrade"),
	E_MaxSlots   UMETA(DisplayName = "MaxSlots"),
	E_Error      UMETA(DisplayName = "Error")
};

class AEnemyBase;
class ABaseWeapon;
class UHordeSubsystem;

USTRUCT(BlueprintType)
struct FWeaponCreateParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere) TWeakObjectPtr<USceneComponent> Attachment;
	UPROPERTY(EditAnywhere) TWeakObjectPtr<AUC_Player> Player;
	UPROPERTY(EditAnywhere) EWeaponCategory Type;
	UPROPERTY(EditAnywhere) int32 DebugUpgrade = -1; // Left at negative one if not debugging a weapon
	UPROPERTY(EditAnywhere) bool bStartWeapon;
};

struct FNearbyPlayer
{
	TArray<const AEnemyBase*> Nearby;

	// TArray Index: WeaponID
	// TTuple Key:   Index for the weapon's aim priority (WeaponID + Accumulator)
	// TTuple Value: Weapon associated to the WeaponID
	TArray<TTuple<int32, TWeakObjectPtr<const ABaseWeapon>>> Priority;
};

struct FAimPriority
{
	int32 WeaponID; // Use Weapon->GetWeaponID()
	float MaxRange; // Max range for the calculation the weapon will ever use.
	TWeakObjectPtr<const AUC_Player> Player; // Use Parent
	bool bNearest; // Forcibly retrieve the nearest enemy(ies); disregards aim priority.

	bool bFillToCount; // Only used for retrieveing multiple enemies
	int32 EnemyCount;  // Only used for retrieveing multiple enemies
};

/**
 *
 */
UCLASS()
class SURVIVALUNLEASHED_API UWeaponSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

	uint64 LastFrame = 0;
	float LastMaxRange = 0.f;
	UHordeSubsystem* Horde = nullptr;
	UWeaponDatabase* Database = nullptr;
	TMap<const AUC_Player*, FNearbyPlayer> NearbyEnemies;

	EWeaponUpgradeStatus CreateWeapon(FWeaponCreateParams& Params, TMap<EWeaponCategory, UChildActorComponent*>& Inventory, int32 WeaponID, TArray<TSubclassOf<ABaseWeapon>>& Upgrades);
	EWeaponUpgradeStatus UpgradeWeapon(FWeaponCreateParams& Params, TMap<EWeaponCategory, UChildActorComponent*>& Inventory, TWeakObjectPtr<UChildActorComponent> WeaponComponent, TArray<TSubclassOf<ABaseWeapon>>& Upgrades);
	void UpdateAimPriority(const AUC_Player* Player, FNearbyPlayer* LastNearby);
	void SetAimPriority(const AUC_Player* Player, const ABaseWeapon* Weapon);
	bool GetNearestEnemies(const FAimPriority& Params, FNearbyPlayer* LastNearby);
	void PlayWeaponPickUpSFX();
	void PlayUpgradeSFX();
public:

	UPROPERTY() FOnWeaponsUI OnWeaponsUIUpdate;

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	void WeaponSubsystemTest(FWeaponCreateParams& Params, TMap<EWeaponCategory, UChildActorComponent*>& Inventory);
	bool GetCategoryUpgrades(EWeaponCategory Category, TArray<TSubclassOf<ABaseWeapon>>& Upgrades);
	int32 GetCategoryUpgradeSize(EWeaponCategory Category);
	void GetAvailableUpgrades(const TArray<FOwnedWeapon>& OwnedWeapons, const TMap<EPlayerStats, int32>& OwnedStats, TArray<FUpgradeOffer>& OutEvolutions);
	EWeaponUpgradeStatus SetWeapon(FWeaponCreateParams& Params, TMap<EWeaponCategory, UChildActorComponent*>& Inventory);
	UFUNCTION(BlueprintCallable, Category = "Upgrade") FUpgradeCardInfo GetWeaponInfo(EWeaponCategory Category, int32 UpgradeLevel);

	UFUNCTION(BlueprintCallable, Category = "Aiming") void UpdateAimPriority(const AUC_Player* Player, int32 NotUsed = 0);
	bool GetNearestEnemies(const FAimPriority& Params, TArray<const AEnemyBase*>& OutEnemies);
	const AEnemyBase* GetEnemyNearPlayer(const FAimPriority& Params);
};