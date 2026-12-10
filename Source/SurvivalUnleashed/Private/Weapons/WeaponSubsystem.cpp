// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapons/WeaponSubsystem.h"
#include "Framework/UGI_SUGameInstance.h"
#include "Audio/Interfaces/AudioManagerInterface.h"
#include "Utility/PlayerStatsComponent.h"
#include "Weapons/BaseWeapon.h"
#include "Enemies/HordeSubsystem.h"
#include "Weapons/WeaponDatabase.h"
#include "Enemies/EnemyBase.h"
#include "Actor/UC_Player.h"

DEFINE_LOG_CATEGORY_STATIC(LogWeaponSubsystem, Log, All);

void UWeaponSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	UUGI_SUGameInstance* GI = Cast<UUGI_SUGameInstance>(InWorld.GetGameInstance());
	if (!GI)
	{
		UE_LOG(LogWeaponSubsystem, Error, TEXT("Failed to retrieve UGI_SUGameInstance!"));
		return;
	}
	UWeaponDatabase* DB = GI->GetWeaponDatabase();
	if (!DB)
	{
		UE_LOG(LogWeaponSubsystem, Error, TEXT("Failed to retrieve Weapon Database!"));
		return;
	}
	Database = DB;

	UHordeSubsystem* H = GetWorld()->GetSubsystem<UHordeSubsystem>();
	if (!H)
	{
		UE_LOG(LogWeaponSubsystem, Error, TEXT("Failed to retrieve Horde Subsystem!"));
		return;
	}
	Horde = H;
}

#pragma region WeaponSubsystemTest
void UWeaponSubsystem::WeaponSubsystemTest(FWeaponCreateParams& Params, TMap<EWeaponCategory, UChildActorComponent*>& Inventory)
{
	Params.Type = EWeaponCategory::EBP_Sword;
	Params.Player->SetInventoryMaxSlots(2);

	UE_LOG(LogWeaponSubsystem, Warning, TEXT("- START OF WEAPON SUBSYSTEM TEST -"));
	if (SetWeapon(Params, Inventory) == EWeaponUpgradeStatus::E_Success)
	{

		UE_LOG(LogWeaponSubsystem, Warning, TEXT("Tree branch has been added."));
	}

	Params.DebugUpgrade = -1;
	Params.Type = EWeaponCategory::EBP_Sword;
	if (SetWeapon(Params, Inventory) == EWeaponUpgradeStatus::E_Success)
	{
		UE_LOG(LogWeaponSubsystem, Warning, TEXT("Tree branch has been upgraded to a surdy branch."));
	}

	Params.DebugUpgrade = -1;
	Params.Type = EWeaponCategory::EBP_Sword;
	if (SetWeapon(Params, Inventory) == EWeaponUpgradeStatus::E_Success)
	{
		UE_LOG(LogWeaponSubsystem, Warning, TEXT("Sturdy branch has been upgraded to a wooden sword."));
	}

	Params.DebugUpgrade = -1;
	Params.Type = EWeaponCategory::EBP_Sword;
	if (SetWeapon(Params, Inventory) == EWeaponUpgradeStatus::E_MaxUpgrade)
	{
		UE_LOG(LogWeaponSubsystem, Warning, TEXT("E_MAXUPGRADE: Wooden sword is the last upgrade, and cannot be upgraded any more."));
	}

	Params.DebugUpgrade = 1;
	Params.Type = EWeaponCategory::EBP_Sword;
	if (SetWeapon(Params, Inventory) == EWeaponUpgradeStatus::E_Success)
	{
		UE_LOG(LogWeaponSubsystem, Warning, TEXT("Wooden sword was downgraded into a sturdy branch (via debug upgrade)."));
	}

	Params.DebugUpgrade = 2;
	Params.Type = EWeaponCategory::EBP_Sword;
	if (SetWeapon(Params, Inventory) == EWeaponUpgradeStatus::E_Success)
	{
		UE_LOG(LogWeaponSubsystem, Warning, TEXT("Sturdy branch was upgraded into a wooden sword (via debug upgrade)."));
	}

	Params.DebugUpgrade = 0;
	Params.Type = EWeaponCategory::EBP_Sword;
	if (SetWeapon(Params, Inventory) == EWeaponUpgradeStatus::E_Success)
	{
		UE_LOG(LogWeaponSubsystem, Warning, TEXT("Wooden sword was downgraded into a tree branch (via debug upgrade)."));
	}

	Params.DebugUpgrade = -3;
	Params.Type = EWeaponCategory::EBP_Sword;
	if (SetWeapon(Params, Inventory) == EWeaponUpgradeStatus::E_Success)
	{
		UE_LOG(LogWeaponSubsystem, Warning, TEXT("Tree branch is the lowest upgrade type. Did not change the type (via debug upgrade)."));
	}

	Params.DebugUpgrade = 5;
	Params.Type = EWeaponCategory::EBP_Sword;
	if (SetWeapon(Params, Inventory) == EWeaponUpgradeStatus::E_Success)
	{
		UE_LOG(LogWeaponSubsystem, Warning, TEXT("Tree branch was upgraded into a wooden sword (via debug upgrade)."));
	}

	Params.DebugUpgrade = -1;
	Params.Type = EWeaponCategory::EBP_BowToGun;
	if (SetWeapon(Params, Inventory) == EWeaponUpgradeStatus::E_Success)
	{
		UE_LOG(LogWeaponSubsystem, Warning, TEXT("Bow and Arrow has been added."));
	}

	Params.DebugUpgrade = -1;
	Params.Type = EWeaponCategory::EBP_Axe;
	if (SetWeapon(Params, Inventory) == EWeaponUpgradeStatus::E_MaxSlots)
	{
		UE_LOG(LogWeaponSubsystem, Warning, TEXT("E_MAXSLOTS: Axe cannot be added."));
		UE_LOG(LogWeaponSubsystem, Warning, TEXT("- END OF WEAPON SUBSYSTEM TEST -"));
	}
}
#pragma endregion

bool UWeaponSubsystem::GetCategoryUpgrades(EWeaponCategory Category, TArray<TSubclassOf<ABaseWeapon>>& Upgrades)
{
	switch (Category)
	{
	case EWeaponCategory::EBP_Sword:
		Upgrades = Database->SwordUpgrades;
		break;
	case EWeaponCategory::EBP_BowToGun:
		Upgrades = Database->BowToGunUpgrades;
		break;
	case EWeaponCategory::EBP_Axe:
		Upgrades = Database->AxeUpgrades;
		break;
	case EWeaponCategory::EBP_Spear:
		Upgrades = Database->SpearUpgrades;
		break;
	case EWeaponCategory::EBP_Gauntlets:
		Upgrades = Database->GauntletsUpgrades;
		break;
	case EWeaponCategory::EBP_FireStaff:
		Upgrades = Database->FireStaffUpgrades;
		break;
	case EWeaponCategory::EBP_IceStaff:
		Upgrades = Database->IceStaffUpgrades;
		break;
	case EWeaponCategory::EBP_LightningStaff:
		Upgrades = Database->LightningStaffUpgrades;
		break;
	case EWeaponCategory::EBP_EarthStaff:
		Upgrades = Database->EarthStaffUpgrades;
		break;
	default:
		return false;
	}

	return true;
}


int32 UWeaponSubsystem::GetCategoryUpgradeSize(EWeaponCategory Category)
{
	TArray<TSubclassOf<ABaseWeapon>> Upgrades;
	if (GetCategoryUpgrades(Category, Upgrades))
	{
		return Upgrades.Num() - 1;
	}

	return -1;
}

FUpgradeCardInfo UWeaponSubsystem::GetWeaponInfo(EWeaponCategory Category, int32 UpgradeLevel)
{
	FUpgradeCardInfo OutInfo;
	TArray<TSubclassOf<ABaseWeapon>> Upgrades;
	if (!GetCategoryUpgrades(Category, Upgrades) && UpgradeLevel >= Upgrades.Num()) return OutInfo;
	
	if (UWeaponData* Data = Upgrades[UpgradeLevel]->GetDefaultObject<ABaseWeapon>()->GetWeaponData())
	{
		OutInfo.Name = Data->Name;
		OutInfo.Description = Data->Description;
		OutInfo.Icon = Data->Icon;
	}

	return OutInfo;
}

void UWeaponSubsystem::GetAvailableUpgrades(const TArray<FOwnedWeapon>& OwnedWeapons, const TMap<EPlayerStats, int32>& OwnedStats, TArray<FUpgradeOffer>& OutEvolutions)
{
	for (const FOwnedWeapon& OwnedWeapon : OwnedWeapons)
	{
		TArray<TSubclassOf<ABaseWeapon>> Upgrades;

		// We check before validation.
		if (OwnedWeapon.Level >= OwnedWeapon.MaxLevel ||          // The weapon cannot be at its max upgrade.
			!GetCategoryUpgrades(OwnedWeapon.Data, Upgrades))     // This weapon must have upgrades (should always return true; upgrades missing?).
			continue;

		ABaseWeapon* W = Upgrades[OwnedWeapon.Level + 1].GetDefaultObject();
		if (!W) continue;
		UWeaponData* Data = W->GetWeaponData();
		if (!Data) continue;

		// We validate!
		bool bPassed = true;
		for (auto It = Data->EvolutionRequirements.begin(); It != Data->EvolutionRequirements.end(); ++It)
		{
			const int32* OwnedStatLevel = OwnedStats.Find(It->Key);
			if (!OwnedStatLevel || *OwnedStatLevel < It->Value)
			{
				bPassed = false; // Failed to pass the stat requirements
				break;
			}
		}
		if (!bPassed) continue;

		// Upgrade can be offered!
		FUpgradeOffer Offer;
		Offer.Kind = EUpgradeKind::Weapon;
		Offer.Weapon = Data->WeaponType;
		Offer.CurrentLevel = OwnedWeapon.Level + 1;

		OutEvolutions.Add(Offer);
	}
}

EWeaponUpgradeStatus UWeaponSubsystem::SetWeapon(FWeaponCreateParams& Params, TMap<EWeaponCategory, UChildActorComponent*>& Inventory)
{
	// We will check if our parameter inputs are valid before proceeding.
	TArray<TSubclassOf<ABaseWeapon>> Upgrades;
	if (!GetCategoryUpgrades(Params.Type, Upgrades))
	{
		return EWeaponUpgradeStatus::E_Error;
	}

	if (!Params.Attachment.IsValid())
	{
		return EWeaponUpgradeStatus::E_Error;
	}

	if (!Params.Player.IsValid())
	{
		return EWeaponUpgradeStatus::E_Error;
	}

	// We search through the inventory for an existing weapon with the same EWeaponCategory.
	TWeakObjectPtr<UChildActorComponent> WC;
	for (auto It = Inventory.begin(); It != Inventory.end(); ++It)
	{
		if (It->Key == Params.Type)
		{
			WC = It->Value;
			break;
		}
	}


	if (WC.IsValid()) // We upgrade/modify the existing weapon if it exists
	{
		ABaseWeapon* W = Cast<ABaseWeapon>(WC->GetChildActor());

		// We'll check if the weapon can be upgraded further or if will be modified
		if (W && W->GetWeaponUpgrade() < Upgrades.Num() - 1 || Params.DebugUpgrade != -1)
		{
			PlayUpgradeSFX();
			return UpgradeWeapon(Params, Inventory, WC, Upgrades);
		}
		else // We cannot upgrade the weapon any further. Womp womp.
		{
			return EWeaponUpgradeStatus::E_MaxUpgrade;
		}
	}
	else if (Inventory.Num() < Params.Player->GetInventoryMaxSlots()) // Otherwise, we create one!
	{
		PlayWeaponPickUpSFX();
		return CreateWeapon(Params, Inventory, Inventory.Num(), Upgrades);
	}

	return EWeaponUpgradeStatus::E_MaxSlots; // No space is left for another weapon on the Inventory. Womp womp.
}

EWeaponUpgradeStatus UWeaponSubsystem::UpgradeWeapon(FWeaponCreateParams& Params, TMap<EWeaponCategory, UChildActorComponent*>& Inventory, TWeakObjectPtr<UChildActorComponent> WeaponComponent, TArray<TSubclassOf<ABaseWeapon>>& Upgrades)
{
	if (!WeaponComponent.IsValid()) return EWeaponUpgradeStatus::E_Error;

	// We end all activity from the old weapon
	int32 WeaponID = 0;
	if (ABaseWeapon* W = Cast<ABaseWeapon>(WeaponComponent->GetChildActor()))
	{
		W->StopWeapon();

		Params.Type = W->GetEWeaponCategory();

		/*
		 * DebugUpgrade is a variable that will store the value for the next upgrade availbale to the weapon.
		 *
		 * It gets its name from your ability to override the weapon upgrading system and allowing you to
		 * choose which upgrade from the weapon type you'd like to pick.
		 *
		 * If DebugUpgrade is negative one     -> Automatically assigned to the next upgrade number.
		 * If DebugUpgrade is any other number -> You pick the upgrade we will get regardless of the upgrade requirements.
		 * 
		 * This function does not handle weapon evolution criteria.
		 */
		Params.DebugUpgrade = (Params.DebugUpgrade == -1) ? W->GetWeaponUpgrade() + 1 : Params.DebugUpgrade;

		Params.Player->OPL.Remove(W, TEXT("StopWeapon"));

		WeaponID = W->GetWeaponID();
	}

	WeaponComponent->DestroyChildActor();
	WeaponComponent->UnregisterComponent();

	Inventory.Remove(Params.Type);

	// ...and create its replacement!
	return CreateWeapon(Params, Inventory, WeaponID, Upgrades);
}

void UWeaponSubsystem::PlayWeaponPickUpSFX()
{
	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		if (I->GetLibrary()->SFX_WeaponPickUp) {
			I->PlaySound(I->GetLibrary()->SFX_WeaponPickUp);
		}
	}
}

void UWeaponSubsystem::PlayUpgradeSFX()
{
	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		if (I->GetLibrary()->SFX_UpgradeButtonClicked) {
			I->PlaySound(I->GetLibrary()->SFX_UpgradeButtonClicked);
		}
	}
}

EWeaponUpgradeStatus UWeaponSubsystem::CreateWeapon(FWeaponCreateParams& Params, TMap<EWeaponCategory, UChildActorComponent*>& Inventory, int32 WeaponID, TArray<TSubclassOf<ABaseWeapon>>& Upgrades)
{
	// We will check if our parameter inputs are valid before proceeding.
	if (Upgrades.IsEmpty())
	{
		return EWeaponUpgradeStatus::E_Error;
	}

	// We set DebugUpgrade to a number between zero and the size of the Upgrades .
	Params.DebugUpgrade = (Params.DebugUpgrade < 0) ? 0 : FMath::Min<int32>(Params.DebugUpgrade, Upgrades.Num() - 1);

	TSubclassOf<ABaseWeapon> Class = Upgrades[Params.DebugUpgrade];
	if (!IsValid(Class))
	{
		return EWeaponUpgradeStatus::E_Error;
	}

	if (!Params.Player.IsValid())
	{
		return EWeaponUpgradeStatus::E_Error;
	}

	// We initialize the weapon
	UChildActorComponent* WeaponComponent = NewObject<UChildActorComponent>(Params.Player.Get(), UChildActorComponent::StaticClass());
	Inventory.Add(Params.Type, WeaponComponent);

	// We register the correct weapon type and attach it to the player capsule
	WeaponComponent->RegisterComponent();
	WeaponComponent->AttachToComponent(Params.Attachment.Get(), FAttachmentTransformRules(EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, false));
	WeaponComponent->SetChildActorClass(Class);
	WeaponComponent->AddLocalRotation(FRotator(0.f, -90.f, 0.f));

	// We can safely cast here since the Class was validated and strictly takes in ABaseWeapon class types only.
	ABaseWeapon* Weapon = Cast<ABaseWeapon>(WeaponComponent->GetChildActor());

	// We stop the weapon when the player dies
	Params.Player->OPL.AddDynamic(Weapon, &ABaseWeapon::StopWeapon);

	// Setup the weapon's parent
	Weapon->SetParent(Params.Player.Get());

	// We set up extra properties
	Weapon->SetWeaponUpgrade((Params.DebugUpgrade));
	Weapon->SetWeaponCategory(Params.Type); // UpgradeWeapon reads this back to find the inventory slot
	Weapon->SetWeaponID(WeaponID);
	WeaponComponent->SetAbsolute(false, Weapon->AbsoluteRotation(), false);
	SetAimPriority(Params.Player.Get(), Weapon);

	OnWeaponsUIUpdate.Broadcast(Weapon->GetEWeaponCategory(), Weapon->GetWeaponUpgrade());
	if (Params.bStartWeapon)
	{
		Weapon->StartWeapon();
	}

	return EWeaponUpgradeStatus::E_Success;
}

void UWeaponSubsystem::UpdateAimPriority(const AUC_Player* Player, FNearbyPlayer* LastNearby)
{
	if (!IsValid(Player) || !LastNearby) return;

	int32 ShotCountAccum = 0, CannotAimAccum = 0;
	for (TTuple<int32, TWeakObjectPtr<const ABaseWeapon>>& P : LastNearby->Priority)
	{
		P.Key = FMath::Max(0, P.Value->GetWeaponID() + CannotAimAccum + ShotCountAccum);
		CannotAimAccum -= int32(!P.Value->CanAim());   // Added after the fact to not affect the current weapon
		ShotCountAccum += P.Value->GetShotCount() - 1;// 
	}
}

void UWeaponSubsystem::UpdateAimPriority(const AUC_Player* Player, int32 NotUsed)
{
	FNearbyPlayer* LastNearby = NearbyEnemies.Find(Player);
	UpdateAimPriority(Player, LastNearby);
}

void UWeaponSubsystem::SetAimPriority(const AUC_Player* Player, const ABaseWeapon* Weapon)
{
	if (!IsValid(Weapon) || !IsValid(Player)) return;

	// We set the new/updated weapon.
	FNearbyPlayer* LastNearby = NearbyEnemies.Find(Player);
	if (!LastNearby)
	{
		LastNearby = &NearbyEnemies.Emplace(Player);
		Player->GetPlayerStatsComp()->OnProjectileUpdate.AddUFunction(this, "UpdateAimPriority");
	}
	
	// We set the new weapon to its priority tuple or create a new entry.
	if (!LastNearby->Priority.IsValidIndex(Weapon->GetWeaponID()))
	{
		LastNearby->Priority.Add(TTuple<int32, TWeakObjectPtr<const ABaseWeapon>>(-1, Weapon));
	}
	else LastNearby->Priority[Weapon->GetWeaponID()].Value = Weapon;
	
	UpdateAimPriority(Player, LastNearby);
}

bool UWeaponSubsystem::GetNearestEnemies(const FAimPriority& Params, FNearbyPlayer* LastNearby)
{
	bool bCanRun = false;
	if (LastFrame != GFrameCounter)
	{
		LastFrame = GFrameCounter;
		bCanRun = true;
	}
	if (LastMaxRange < Params.MaxRange)
	{
		LastMaxRange = Params.MaxRange;
		bCanRun = true;
	}

	const AUC_Player* Player = Params.Player.Get();
	if (bCanRun && Player)
	{
		Horde->GetNearestEnemies(Player->GetActorLocation(), LastMaxRange, -1, LastNearby->Nearby);
	}

	return bCanRun;
}

bool UWeaponSubsystem::GetNearestEnemies(const FAimPriority& Params, TArray<const AEnemyBase*>& OutEnemies)
{
	// We ensure the player is valid.
	const AUC_Player* Player = Params.Player.Get();
	if (!Player) return false;

	// We retrieve the latest nearby calculation.
	FNearbyPlayer* LastNearby = NearbyEnemies.Find(Player);
	if (!LastNearby) return false;
	
	// We need to return at least one enemy.
	bool bCouldRun = GetNearestEnemies(Params, LastNearby);
	if (LastNearby->Nearby.IsEmpty()) return false;
	OutEnemies.Reset();

	// We collect the enemies starting from the first aim priority.
	// Modulo initialized; always returns an enemy.
	auto& Priority = LastNearby->Priority[Params.WeaponID];
	int32 Start = (Params.bNearest) ? 0 : Priority.Key % LastNearby->Nearby.Num();

#if UE_WITH_CHEAT_MANAGER
	// Our debug overlay needs to display the weapon's first aim priority.
	const_cast<ABaseWeapon*>(Priority.Value.Get())->SetAimPriority(Start);
#endif

	// We offset the EnemyCount by Start to count proprely
	const int32 Count = Params.EnemyCount + Start;

	// We add all enemies the weapon will prioritize.
	if (Params.bFillToCount)
	{   // Loops around the list until we fill the output.
		for (int32 Idx = Start; Idx < Count; ++Idx)
		{
			OutEnemies.Add(LastNearby->Nearby[Idx % LastNearby->Nearby.Num()]);
		}
	}
	else
	{   // Retrieves until we either fill the output or reach the end of the list.
		for (int32 Idx = Start; Idx < Count && Idx < LastNearby->Nearby.Num(); ++Idx)
		{
			OutEnemies.Add(LastNearby->Nearby[Idx]);
		}
	}
	return bCouldRun;
}

const AEnemyBase* UWeaponSubsystem::GetEnemyNearPlayer(const FAimPriority& Params)
{
	if (Params.WeaponID < 0) return nullptr;

	// We retrieve the last known nearby calculation.
	FNearbyPlayer* LastNearby = NearbyEnemies.Find(Params.Player.Get());
	if (!LastNearby) return nullptr;

	// We retrieve the nearest enemies
	GetNearestEnemies(Params, LastNearby);
	if (LastNearby->Nearby.IsEmpty()) return nullptr;
	if (Params.bNearest) return LastNearby->Nearby[0];

	// We retrieve the weapon's aim priority
	auto& Priority = LastNearby->Priority[Params.WeaponID];
	const int32 Idx = Priority.Key % LastNearby->Nearby.Num();

#if UE_WITH_CHEAT_MANAGER
	// We update the debug overlay to display the weapon's aim priority.
	const_cast<ABaseWeapon*>(Priority.Value.Get())->SetAimPriority(Idx);
#endif

	// We return the weapon's aim priority to the weapon's aim priority.
	// Modulo cycles around the list.
	if (Idx >= LastNearby->Nearby.Num())
		return nullptr;

	return LastNearby->Nearby[Idx];
}