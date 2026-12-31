// Fill out your copyright notice in the Description page of Project Settings.

#include "Enemies/BossBase.h"
#include "Enemies/BossAttack.h"
#include "Enemies/BossEventSubsystem.h"
#include "Framework/ObjectPoolSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Enemies/SpawnDirector.h"
#include "Framework/SUCollision.h"
#include "Kismet/GameplayStatics.h"
#include "Actor/BossChest.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

void ABossBase::BeginPlay()
{
	Super::BeginPlay();

	// Components from C++ and any added in a Blueprint. Stable sort, so equal priorities keep their order.
	TArray<UBossAttack*> Found;
	GetComponents<UBossAttack>(Found);
	Found.StableSort([](const UBossAttack& A, const UBossAttack& B) { return A.Priority < B.Priority; });
	Attacks.Reset();
	Attacks.Append(Found);
}

float ABossBase::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	if (bFightPending)
	{
		StartFight();
	}

	if (bFightActive)
	{
		LastLocation = GetActorLocation();
	}

	const float Result = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	// If dying released us to the pool, OnPoolRelease has already ended the fight
	if (bFightActive)
	{
		if (UBossEventSubsystem* Events = GetBossEvents())
		{
			Events->ReportBossHealth(GetCurrentHealth());
		}
		if (IsDead())
		{
			EndFight(true);
		}
	}
	return Result;
}

void ABossBase::OnPoolAcquire_Implementation()
{
	Super::OnPoolAcquire_Implementation();
	bFightPending = true;
	bFightActive = false;
}

void ABossBase::OnPoolRelease_Implementation()
{
	if (bFightActive)
	{
		EndFight(IsDead());
	}
	bFightPending = false;

	Super::OnPoolRelease_Implementation();
}

void ABossBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bFightPending && !IsDead())
	{
		StartFight();
	}
	if (bFightActive)
	{
		LastLocation = GetActorLocation();
		if (!IsDead())
		{
			UpdateAttacks(DeltaTime);
		}
	}
}

float ABossBase::GetContactDamage() const
{
	for (const UBossAttack* Attack : Attacks)
	{
		if (Attack && Attack->BlocksContactDamage())
		{
			return 0.f;
		}
	}
	return Super::GetContactDamage();
}

FVector ABossBase::GetDesiredDirection() const
{
	// Plants its feet: a ring stays where it was shown, and a leap moves the boss itself
	return IsAttacking() ? FVector::ZeroVector : Super::GetDesiredDirection();
}

void ABossBase::StartFight()
{
	bFightPending = false;
	bFightActive = true;
	LastLocation = GetActorLocation();

	// Bosses skip time scaling, so current health is the full health
	FightMaxHealth = GetCurrentHealth();

	// Attacks first, so a subclass can switch some off in OnFightStarted (Gaia's later phases)
	for (UBossAttack* Attack : Attacks)
	{
		Attack->StartFight();
	}
	OnFightStarted();

	if (UBossEventSubsystem* Events = GetBossEvents())
	{
		Events->ReportBossSpawned(this, BossName, FightMaxHealth, GetPhaseThresholds(), BossTheme);
	}
}

void ABossBase::EndFight(bool bDied)
{
	// Cleared first so a release during this call can't end the fight twice
	bFightActive = false;

	for (UBossAttack* Attack : Attacks)
	{
		Attack->EndFight();
	}
	OnFightEnded();

	if (bDied)
	{
		OnBossDefeated();
		SpawnBossChest();
	}

	// Also sent when the boss leaves without dying, so the HUD bar never sticks
	if (UBossEventSubsystem* Events = GetBossEvents())
	{
		Events->ReportBossDied(IsFinalBoss());
	}
}

void ABossBase::SpawnBossChest() const
{
	UObjectPoolSubsystem* Pool = GetWorld() ? GetWorld()->GetSubsystem<UObjectPoolSubsystem>() : nullptr;
	if (!BossChestClass || !Pool)
	{
		return;
	}

	// LastLocation is the capsule's center, so drop it to the ground
	const UCapsuleComponent* CapsuleComp = Cast<UCapsuleComponent>(GetRootComponent());
	const float HalfHeight = CapsuleComp ? CapsuleComp->GetScaledCapsuleHalfHeight() : 0.f;
	AActor* Chest = Pool->Acquire(BossChestClass, FTransform(LastLocation - FVector(0.f, 0.f, HalfHeight)));
	if (UBossEventSubsystem* Events = GetBossEvents())
	{
		Events->ReportBossChest(Chest);
	}
}

UBossEventSubsystem* ABossBase::GetBossEvents() const
{
	return GetWorld() ? GetWorld()->GetSubsystem<UBossEventSubsystem>() : nullptr;
}

bool ABossBase::FindGround(const FVector& Point, bool bMustBeClear, FVector& OutGround, float Clearance) const
{
	// With bMustBeClear, also hit obstacles so landing on one can be rejected.
		// Without it (root walls), go straight through them to the floor.
	FCollisionObjectQueryParams Query(ECC_WorldStatic);
	if (bMustBeClear)
	{
		Query.AddObjectTypesToQuery(SUCollision::Obstacle);
	}

	FHitResult Hit;
	if (!GetWorld()->LineTraceSingleByObjectType(Hit, Point + FVector(0.f, 0.f, 1000.f),
		Point - FVector(0.f, 0.f, 2000.f), Query))
	{
		return false;
	}

	if (bMustBeClear)
	{
		const bool bOnObstacle = Hit.GetComponent() && Hit.GetComponent()->GetCollisionObjectType() == SUCollision::Obstacle;
		if (bOnObstacle || GetWorld()->OverlapAnyTestByObjectType(Hit.ImpactPoint + FVector(0.f, 0.f, Clearance),
			FQuat::Identity, FCollisionObjectQueryParams(SUCollision::Obstacle), FCollisionShape::MakeSphere(Clearance)))
		{
			return false;
		}
	}

	OutGround = Hit.ImpactPoint;
	return true;
}

ASpawnDirector* ABossBase::GetSpawnDirector()
{
	if (!SpawnDirector.IsValid())
	{
		SpawnDirector = Cast<ASpawnDirector>(UGameplayStatics::GetActorOfClass(this, ASpawnDirector::StaticClass()));
	}
	return SpawnDirector.Get();
}

UCapsuleComponent* ABossBase::GetCapsule() const
{
	return Capsule;
}

void ABossBase::TurnTowards(const FVector& Point, float DeltaTime)
{
	const FVector Direction = (Point - GetActorLocation()).GetSafeNormal2D();
	if (!Direction.IsNearlyZero())
	{
		const FRotator Target(0.f, Direction.Rotation().Yaw, 0.f);
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), Target, DeltaTime, TurnSpeed));
	}
}

void ABossBase::LaunchPlayerAway(ACharacter* Player, const FVector& From, float Distance)
{
	if (!Player || Distance <= 0.f)
	{
		return;
	}

	FVector Away = (Player->GetActorLocation() - From).GetSafeNormal2D();
	if (Away.IsNearlyZero())
	{
		Away = FVector::ForwardVector;
	}

	// Launched with a hop of 0.3 x the horizontal speed: friction stops a grounded launch almost at once.
	// Air time = 2 * 0.3v / g, so distance = 0.6 v^2 / g, and v = sqrt(distance * g / 0.6).
	const float Gravity = FMath::Max(1.f, FMath::Abs(Player->GetCharacterMovement()->GetGravityZ()));
	const float Speed = FMath::Sqrt(Distance * Gravity / 0.6f);
	Player->LaunchCharacter(Away * Speed + FVector(0.f, 0.f, Speed * 0.3f), true, true);
}

bool ABossBase::IsFrozenOrStunned() const
{
	return IsStatusActive(EEnemyStatus::Freeze) || IsStatusActive(EEnemyStatus::Stun);
}

// ---------------------------------------------------------------- Attacks

void ABossBase::UpdateAttacks(float DeltaTime)
{
	if (AreAttacksPaused())
	{
		return;
	}

	// Frozen or stunned: everything waits, so the elemental staves matter in boss fights.
	// The exception is an attack that has committed (a leap in the air): it finishes.
	const bool bFrozen = IsFrozenOrStunned();
	UBossAttack* InProgress = GetAttackInProgress();
	if (bFrozen && (!InProgress || InProgress->PausesWhenFrozen()))
	{
		return;
	}

	if (!bFrozen)
	{
		for (UBossAttack* Attack : Attacks)
		{
			Attack->AdvanceCooldown(DeltaTime);
		}
	}

	// One attack at a time
	if (InProgress)
	{
		InProgress->UpdateInProgress(DeltaTime);
		return;
	}

	// At most one new attack per frame, by priority. One that can't start right now (out of range) lets the next one try.
	for (UBossAttack* Attack : Attacks)
	{
		if (Attack->IsReady() && Attack->TryStart())
		{
			break;
		}
	}
}

UBossAttack* ABossBase::GetAttackInProgress() const
{
	for (UBossAttack* Attack : Attacks)
	{
		if (Attack && Attack->IsInProgress())
		{
			return Attack;
		}
	}
	return nullptr;
}

void ABossBase::CancelAttacks()
{
	for (UBossAttack* Attack : Attacks)
	{
		Attack->Cancel();
	}
}
