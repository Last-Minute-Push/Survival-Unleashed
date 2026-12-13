//// Fill out your copyright notice in the Description page of Project Settings.
//
//
#include "Weapons/TornadoBase.h"
#include "Enemies/EnemyBase.h"
#include "Enemies/EnemyData.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Framework/ObjectPoolSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Enemies/HordeSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogTornado, Log, All);

ATornadoBase::ATornadoBase()
{
	PivotComponent = CreateDefaultSubobject<USceneComponent>("PivotCompoennt");
	PullComponent = CreateDefaultSubobject<USceneComponent>("PullComponent");

	PivotComponent->SetupAttachment(Mesh);
	PullComponent->SetupAttachment(PivotComponent);
}

void ATornadoBase::BeginPlay()
{
	Super::BeginPlay();

	if (UHordeSubsystem* H = GetWorld()->GetSubsystem<UHordeSubsystem>())
	{
		Horde = H;
	}

	PullComponent->AddLocalOffset(FVector(0.f, PullEffectOffset, 0.f));

	Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);

}

void ATornadoBase::Tick(float DeltaTime)
{
	AActor::Tick(DeltaTime);

	TArray<const AEnemyBase*> InRadius;
	Horde->GetEnemiesInRadius(GetActorLocation(), PullRadius, InRadius);

	InRadius.RemoveAllSwap([](const AEnemyBase* E)->bool { return E->GetEnemyData()->bIgnoresPull; });

	FVector PullOrigin = PullComponent->GetComponentLocation();
	for (const AEnemyBase* Enemy : InRadius)
	{
		// We get the distance between the enemy and center of the tornado.
		float Distance = FVector::Dist2D(Enemy->GetActorLocation(), PullOrigin);

		// We increase speed the closer the enemy is from the tornado.
		float PullSpeed = PullStrengthMax * FMath::Min(1.f, FMath::Max(PullStrengthMin, Distance / PullStrength)) * DeltaTime;

		// We get the correct direction to the tornado.
		FVector TornadoDirection = PullOrigin - Enemy->GetActorLocation();

		// We finally pull the enemy toward the tornado.
		const_cast<AEnemyBase*>(Enemy)->AddActorWorldOffset(TornadoDirection.GetSafeNormal2D() * PullSpeed);
	}

	PivotComponent->AddLocalRotation(FQuat(0.f, 0.f, PullEffectSpeed * DeltaTime, 1.f));


	LifeTime -= DeltaTime;
	switch (ActiveState)
	{
	case EState::Default:
		ReleaseIfPossible();
		break;

	case EState::Pulsing:
		// Damage all enemies until the pulse time runs out.
		PulseRemaining -= DeltaTime;

		// Update the pulse effect.
		//if (Material)
		//{
		//	Material->SetScalarParameterValue("Timer", PulseRemaining);
		//}

		// Only release to the pool after pulsing is complete.
		if (PulseRemaining <= KINDA_SMALL_NUMBER && !ReleaseIfPossible())
		{
			ActiveState = EState::Default;
			Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			GetWorldTimerManager().SetTimer(TApplyDamage, this, &ATornadoBase::ApplyDamagePulse, DamageCooldown, false);

			// Reset the pulse effect after the pulse is completed.
			//if (Material)
			//{
			//	Material->SetScalarParameterValue("Timer", 0.f);
			//}
		}
	}
}

bool ATornadoBase::ReleaseIfPossible()
{
	if (LifeTime <= KINDA_SMALL_NUMBER)
	{
		GetWorldTimerManager().ClearTimer(TApplyDamage);
		ReleaseToPool();
		return true;
	}
	
	return false;
}

void ATornadoBase::ApplyDamagePulse()
{
	ResetAlreadyHit();
	ActiveState = EState::Pulsing;
	PulseRemaining = PulseLength;
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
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
	ATornadoBase* Projectile = Pool->AcquireAs<ATornadoBase>(ProjectileClass.Get(), SpawnTransform);
	if (Projectile)
	{
		Projectile->Launch(OwningWeapon, Params, MoveTemp(OnHit));
	}
	return Projectile;
}

void ATornadoBase::Launch(AActor* OwningWeapon, const FTornadoLaunchParams& Params, FOnProjectileHit OnHit)
{
	PulseScalar      = Params.PulseScalar;
	PulseLength      = Params.PulseLength;
	PullStrength     = (Params.PullStrength > KINDA_SMALL_NUMBER) ? Params.PullStrength : 1.f;
	PullRadius       = Params.PullRadius;
	LifeTime         = Params.LifeTime;
	DamageCooldown   = Params.DamageCooldown;
	PullStrengthMax  = Params.PullStrengthMax;
	PullEffectOffset = Params.PullEffectOffset;
	PullEffectSpeed  = Params.PullEffectSpeed;

	if (IsValid(Params.TornadoMaterial))
	{
		Mesh->SetMaterial(0, Params.TornadoMaterial);
	}

	//if (Material)
	//{
		//Material->SetScalarParameterValue("TimeMax", PulseLength);
		//Material->SetScalarParameterValue("Scalar", PulseScalar);
	//}

	Super::Launch(OwningWeapon, Params.BaseParams, OnHit);
	DrawDebugSphere(GetWorld(), GetActorLocation(), PullRadius, -1.0f, FColor::White, false, LifeTime);
	GetWorldTimerManager().SetTimer(TApplyDamage, this, &ATornadoBase::ApplyDamagePulse, DamageCooldown, false);
}