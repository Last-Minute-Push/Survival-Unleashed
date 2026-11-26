// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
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

class AUC_Player;
class AEnemyBase;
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
	TArray<AEnemyBase*> Nearby;
	TArray<int32> Priority;
};

/**
 *
 */
UCLASS()
class SURVIVALUNLEASHED_API UWeaponSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

	uint64 LastFrame = 0;
	int32 WeaponIDAccum = 0;
	float LastMaxRange = 0.f;
	UHordeSubsystem* Horde;
	UWeaponDatabase* Database;
	TArray<int32> PriorityTemplate;
	TMap<AUC_Player*, FNearbyPlayer> NearbyEnemies;

	EWeaponUpgradeStatus CreateWeapon(FWeaponCreateParams& Params, TMap<EWeaponCategory, UChildActorComponent*>& Inventory, TArray<TSubclassOf<ABaseWeapon>>& Upgrades);
	EWeaponUpgradeStatus UpgradeWeapon(FWeaponCreateParams& Params, TMap<EWeaponCategory, UChildActorComponent*>& Inventory, TWeakObjectPtr<UChildActorComponent> WeaponComponent, TArray<TSubclassOf<ABaseWeapon>>& Upgrades);
	void PlayWeaponPickUpSFX();
	void PlayUpgradeSFX();
public:

	UPROPERTY() FOnWeaponsUI OnWeaponsUIUpdate;

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	UFUNCTION(BlueprintCallable, Category = "Tests") void WeaponSubsystemTest(FWeaponCreateParams& Params, TMap<EWeaponCategory, UChildActorComponent*>& Inventory);
	UFUNCTION(BlueprintCallable, Category = "Weapon") bool GetCategoryUpgrades(EWeaponCategory Category, TArray<TSubclassOf<ABaseWeapon>>& Upgrades);
	UFUNCTION(BlueprintCallable, Category = "Weapon") int32 GetCategoryUpgradeSize(EWeaponCategory Category);
	UFUNCTION(BlueprintCallable, Category = "Weapon") FUpgradeCardInfo GetWeaponInfo(EWeaponCategory Category, int32 UpgradeLevel);
	UFUNCTION(BlueprintCallable, Category = "Weapon") void GetAvailableUpgrades(const TArray<FOwnedWeapon>& OwnedWeapons, const TMap<EPlayerStats, int32>& OwnedStats, TArray<FUpgradeOffer>& OutEvolutions);
	UFUNCTION(BlueprintCallable, Category = "Weapon") EWeaponUpgradeStatus SetWeapon(FWeaponCreateParams& Params, TMap<EWeaponCategory, UChildActorComponent*>& Inventory);
	UFUNCTION(BlueprintCallable, Category = "Weapon") AEnemyBase* GetEnemyNearPlayer(AUC_Player* Player, float MaxRange, int32 WeaponID);
};