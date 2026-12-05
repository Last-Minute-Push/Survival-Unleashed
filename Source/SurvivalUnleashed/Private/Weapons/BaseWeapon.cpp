// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapons/BaseWeapon.h"
#include "Weapons/WeaponData.h"
#include "Engine/DamageEvents.h"
#include "Enemies/EnemyBase.h"
#include "Actor/UC_Player.h"
#include "Weapons/WeaponSubsystem.h"
#include "Utility/PlayerStatsComponent.h"
#include "Debug/DebugOverlaySubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogBaseWeapon, Log, All);

// Sets default values
ABaseWeapon::ABaseWeapon()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Pivot = CreateDefaultSubobject<USceneComponent>("Pivot");
	Mesh = CreateDefaultSubobject<USkeletalMeshComponent>("Mesh");
	
	SetRootComponent(Pivot);
	Mesh->SetupAttachment(Pivot);

	bIsActive = false;
	bAbsoluteRotation = false;
}

// Called when the game starts or when spawned
void ABaseWeapon::BeginPlay()
{
	Super::BeginPlay();

	OnWeaponHit.AddDynamic(this, &ABaseWeapon::PlayerLifeSteal);

	if (Data)
	{
		Type = Data->WeaponType;
	}

	if (UWeaponSubsystem* WSS = GetWorld()->GetSubsystem<UWeaponSubsystem>())
	{
		WeaponSystem = WSS;
	}
	else UE_LOG(LogBaseWeapon, Error, TEXT("Failed to retrieve Weapon Subsystem!"));

#if UE_WITH_CHEAT_MANAGER
	if (UDebugOverlaySubsystem* Ovl = GetWorld()->GetSubsystem<UDebugOverlaySubsystem>())
	{
		FString WeaponName = StaticEnum<EWeaponCategory>()->GetDisplayNameTextByIndex(static_cast<int64>(Type)).ToString();

		Ovl->AttachToOverlay("General", "Performance and Balance", FName(WeaponName + " DPS"),
			FOnOverlayUpdateFloat::CreateUFunction(this, "GetDamagePerSecond"), FOnOverlayResetValue::CreateUFunction(this, "ResetDamagePerSecond"));

		Ovl->AttachToOverlay("Weapon Aim Priority", "Weapons", FName(WeaponName), FOnOverlayUpdateInt32::CreateUFunction(this, "GetAimPriority"));
    }
#endif
}


// Called every frame
void ABaseWeapon::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ABaseWeapon::SetParent(AUC_Player* P)
{
	Parent = P;
	ParentStats = P->GetPlayerStatsComp();
}

/*static*/float ABaseWeapon::ComputeWeaponHit(UWeaponData* W, UPlayerStatsComponent* P/*, UEnemyStats* E*/)
{
	return W ? ComputeHitFromBase(W->Damage == 0 ? W->ProjectileDamage : W->Damage, P) : 0.f;
	
}

/*static*/float ABaseWeapon::ComputeHitFromBase(float BaseDamage, UPlayerStatsComponent * P)
{
	if (IsValid(P)/*&& E*/)
	{
		// Attack and Weapon Attack are multipliers (1.0 = no bonus, 1.05 = +5%), and both already include their focus bonuses
		float damage = BaseDamage * P->GetAttack() * P->GetWeaponAttack();
		//if (e.IsElite and e.Modifier == Armored) damage *= 0.5;
		return damage;
	}

	return 0.f;
}

float ABaseWeapon::GetHitDamage() const
{
	return ComputeWeaponHit(Data, ParentStats);
}

void ABaseWeapon::StartWeapon()
{
	bIsActive = true;
	SetActorTickEnabled(true);
}

void ABaseWeapon::StopWeapon()
{
	bIsActive = false;
	SetActorTickEnabled(false);
}

void ABaseWeapon::ApplyDamage(AActor* Source, AActor* Target)
{
	if (AEnemyBase* E = Cast<AEnemyBase>(Target))
	{
		//if (UEnemyData* EnemyData = E->GetEnemyData()) // For Elite and Armored enemy states - unused for now
        //{
		    float Damage = GetHitDamage();

     		TSubclassOf<UDamageType> const ValidDamageTypeClass = TSubclassOf<UDamageType>(UDamageType::StaticClass());
	    	FDamageEvent DamageEvent(ValidDamageTypeClass);

			if (ParentStats->GetLifeStealStat() > 0.0f)
			{
				float chance = FMath::FRand();
				if (ParentStats->GetLifeStealStat() > chance)
				{
					if (float HealAmount = ParentStats->GetHealAmount() > 0.0f)
					{
						Parent->TakeDamage(Parent->GetLifeStealHealAmount() * HealAmount, DamageEvent, GetInstigatorController(), this);
					}
					else
					{
						Parent->TakeDamage(Parent->GetLifeStealHealAmount(), DamageEvent, GetInstigatorController(), this);
					}
				}
			}

	    	Target->TakeDamage(Damage, DamageEvent, GetInstigatorController(), Source);
	    	E->ApplyKnockback(Parent->GetActorLocation(), Data ? Data->Knockback : 0.f);

	    	OnWeaponHit.Broadcast(Damage);
		//}
	}
}

void ABaseWeapon::PlayerLifeSteal(float Damage)
{
	if (ParentStats->GetLifeStealStat() > 0.0f)
	{
		float chance = FMath::FRand();
		if (ParentStats->GetLifeStealStat() > chance)
		{
			TSubclassOf<UDamageType> const ValidDamageTypeClass = TSubclassOf<UDamageType>(UDamageType::StaticClass());
			FDamageEvent DamageEvent(ValidDamageTypeClass);

			if (float HealAmount = ParentStats->GetHealAmount() > 0.0f)
			{
				Parent->TakeDamage(Parent->GetLifeStealHealAmount() * HealAmount, DamageEvent, GetInstigatorController(), this);
			}
			else
			{
				Parent->TakeDamage(Parent->GetLifeStealHealAmount(), DamageEvent, GetInstigatorController(), this);
			}
		}
	}
}

bool ABaseWeapon::FaceNearestEnemy(USceneComponent* ToRotate, AActor* WeaponParent,
	              float ProjectileReach, bool bFlipRotation, bool bForce)
{
	if (!IsValid(ToRotate) || !IsValid(WeaponParent))
	{
		return false;
	}

	FAimPriority Aim;
	Aim.Player = Parent;
	Aim.bNearest = false;
	Aim.WeaponID = GetWeaponID();
	Aim.MaxRange = ProjectileReach;
	const AEnemyBase* Nearest = WeaponSystem->GetEnemyNearPlayer(Aim);

	if (!Nearest)
	{
		return false;
	}
	
	// We create a normalized directional vector
	FRotator Direction = FVector(WeaponParent->GetActorLocation() - Nearest->GetActorLocation()).GetSafeNormal2D().Rotation();

	if (Direction.IsNearlyZero())
	{
		return false;
	}

	// We then find the angle in the directional vector and apply the rotation to the component
	if (bForce)
	{
		Direction.Yaw += bFlipRotation ? 90.f : -90.f;
		ToRotate->SetWorldRotation(Direction);
	}
	else
	{
		// maybe rotate it gradually (using add and not set) instead of instantly snapping into position?
		// linearly slowing down the rotation speed would look even fancier...
	}

	return true;
}