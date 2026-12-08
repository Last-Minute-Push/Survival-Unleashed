// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapons/TornadoBase.h"
#include "Enemies/EnemyBase.h"
#include "Framework/ObjectPoolSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Enemies/HordeSubsystem.h"

void ATornadoBase::BeginPlay()
{
	Super::BeginPlay();

	if (UHordeSubsystem* H = GetWorld()->GetSubsystem<UHordeSubsystem>())
	{
		Horde = H;
	}

	Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ATornadoBase::Tick(float DeltaTime)
{
	AActor::Tick(DeltaTime);

	TArray<const AEnemyBase*> InRadius;
	Horde->GetNearestEnemies(GetActorLocation(), PullRadius, InRadius);

	for (const AEnemyBase* Enemy : InRadius)
	{
		// We get the distance between the enemy and center of the tornado.
		float Distance = FVector::Dist2D(Enemy->GetActorLocation(), this->GetActorLocation());

		// We increase speed the closer the enemy is from the tornado.
		float PullSpeed = FMath::Min(PullStrengthMax, FMath::Max(0, PullStrength / Distance)) * DeltaTime;

		// We get the correct direction to the tornado.
		FVector TornadoDirection = Enemy->GetActorLocation() - this->GetActorLocation();

		// We finally pull the enemy toward the tornado.
		const_cast<AEnemyBase*>(Enemy)->AddActorWorldOffset(TornadoDirection.GetSafeNormal2D() * PullSpeed);
	}

	ActiveTime -= DeltaTime;
	switch (ActiveState)
	{
	case EState::Default:
		ReleaseIfPossible();
		break;

	case EState::Pulsing:
		// Damage all enemies until the pulse time runs out.
		PulseRemaining -= DeltaTime;

		// Only release to the pool after pulsing is complete.
		if (PulseRemaining <= KINDA_SMALL_NUMBER && !ReleaseIfPossible())
		{
			ActiveState = EState::Default;
			Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			GetWorldTimerManager().SetTimer(TApplyDamage, this, &ATornadoBase::ApplyDamagePulse, DamageCooldown, false);
		}
	}
}

void ATornadoBase::ApplyDamagePulse()
{
	ResetAlreadyHit();
	ActiveState = EState::Pulsing;
	PulseRemaining = PulseLength;
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

bool ATornadoBase::ReleaseIfPossible()
{
	if (ActiveTime <= KINDA_SMALL_NUMBER)
	{
		GetWorldTimerManager().ClearTimer(TApplyDamage);
		ReleaseToPool();
		return true;
	}
	
	return false;
}

/*static*/ ATornadoBase* ATornadoBase::Fire(UWorld* World, TSubclassOf<ATornadoBase> ProjectileClass, AActor* OwningWeapon,
	const FTornadoLaunchParams& Params, FOnProjectileHit OnHit)
{
	UObjectPoolSubsystem* Pool = World ? World->GetSubsystem<UObjectPoolSubsystem>() : nullptr;
	if (!Pool || !ProjectileClass)
	{
		return nullptr;
	}

	const FTransform SpawnTransform(Params.BaseParams.Direction.Rotation(), Params.BaseParams.Origin);
	ATornadoBase* Projectile = Pool->AcquireAs<ATornadoBase>(ProjectileClass, SpawnTransform);
	if (Projectile)
	{
		Projectile->Launch(OwningWeapon, Params, MoveTemp(OnHit));
	}
	return Projectile;
}

void ATornadoBase::Launch(AActor* OwningWeapon, const FTornadoLaunchParams& Params, FOnProjectileHit OnHit)
{
	PulseLength     = Params.PulseLength;
	PullStrength    = Params.PullStrength;
	PullRadius      = Params.PullRadius;
	ActiveTime      = Params.ActiveTime;
	DamageCooldown  = Params.DamageCooldown;
	PullStrengthMax = Params.PullStrengthMax;

	Super::Launch(OwningWeapon, Params.BaseParams, OnHit);
	GetWorldTimerManager().SetTimer(TApplyDamage, this, &ATornadoBase::ApplyDamagePulse, DamageCooldown, false);
}