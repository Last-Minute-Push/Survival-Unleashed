// Fill out your copyright notice in the Description page of Project Settings.

#include "Enemies/MotherShroom.h"
#include "Enemies/BossBase.h"
#include "Enemies/HordeSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "Audio/Interfaces/AudioManagerInterface.h"
#include "DrawDebugHelpers.h"

#if !UE_BUILD_SHIPPING
static TAutoConsoleVariable<bool> CVarShowShroomRadius(
	TEXT("su.Shroom.ShowRadius"), false,
	TEXT("Draws the Mother Shroom's real heal radius on each pulse, to check the ring against."));
#endif

void AMotherShroom::BeginPlay()
{
	Super::BeginPlay();

	// Pooled: BeginPlay runs once per actor, so this binds once
	OnHealPulse.AddUObject(this, &AMotherShroom::PlayPulseFeedback);
}

void AMotherShroom::OnPoolAcquire_Implementation()
{
	Super::OnPoolAcquire_Implementation();

	// The first pulse comes one full interval after she appears
	HealCooldown = HealInterval;
	SetPulseGlow(0.f);
}

void AMotherShroom::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (IsDead())
	{
		return;
	}

	// The glow fades even while she's frozen, so it never sticks on
	if (PulseGlow > 0.f)
	{
		SetPulseGlow(FMath::Max(0.f, PulseGlow - DeltaTime / PulseFadeTime));
	}

	// Frozen or stunned: the aura waits too
	if (IsStatusActive(EEnemyStatus::Freeze) || IsStatusActive(EEnemyStatus::Stun))
	{
		return;
	}

	HealCooldown -= DeltaTime;
	if (HealCooldown <= 0.f)
	{
		HealCooldown += HealInterval;
		HealPulse();
	}
}

// ---------------------------------------------------------------- Movement

FVector AMotherShroom::GetDesiredDirection() const
{
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player)
	{
		return FVector::ZeroVector;
	}

	const FVector PlayerLocation = Player->GetActorLocation();
	FVector ToPlayer = PlayerLocation - GetActorLocation();
	ToPlayer.Z = 0.f;
	const float Distance = ToPlayer.Size();

	// Too far: come in like any enemy (around obstacles through the flow field, if there is one)
	if (Distance > MaxDistance)
	{
		return Super::GetDesiredDirection();
	}

	// Too close: back away. Into a wall or obstacle, she's cornered, and that's the player's chance.
	if (Distance < MinDistance)
	{
		const FVector Away = Distance > KINDA_SMALL_NUMBER ? -ToPlayer / Distance : -GetActorForwardVector();
		return (Away + ComputeSeparation() * SeparationWeight).GetClampedToMaxSize2D(1.f);
	}

	// In range: drift to just behind the nearest group, so the horde stands between her and the player
	FVector Drift = FVector::ZeroVector;
	FVector Spot;
	if (FindSpotBehindGroup(PlayerLocation, Spot))
	{
		FVector ToSpot = Spot - GetActorLocation();
		ToSpot.Z = 0.f;
		// Slows down as she arrives, so she settles instead of circling the spot
		Drift = ToSpot.GetSafeNormal() * FMath::Clamp(ToSpot.Size() / 150.f, 0.f, 1.f) * DriftWeight;
	}
	return (Drift + ComputeSeparation() * SeparationWeight).GetClampedToMaxSize2D(1.f);
}

bool AMotherShroom::FindSpotBehindGroup(const FVector& PlayerLocation, FVector& OutSpot) const
{
	UHordeSubsystem* HordeSubsystem = GetHorde();
	if (!HordeSubsystem)
	{
		return false;
	}

	NearbyScratch.Reset();
	HordeSubsystem->GetEnemiesInRadius(GetActorLocation(), GroupRadius, NearbyScratch);

	FVector Sum = FVector::ZeroVector;
	int32 Count = 0;
	for (const AEnemyBase* Other : NearbyScratch)
	{
		if (Other != this && !Other->IsA<AMotherShroom>())
		{
			Sum += Other->GetActorLocation();
			++Count;
		}
	}
	if (Count == 0)
	{
		return false;
	}

	const FVector Center = Sum / Count;
	const FVector AwayFromPlayer = (Center - PlayerLocation).GetSafeNormal2D();
	OutSpot = Center + AwayFromPlayer * BehindGroupOffset;
	OutSpot.Z = GetActorLocation().Z;
	return true;
}

// ---------------------------------------------------------------- Heal Aura

void AMotherShroom::HealPulse()
{
	int32 Healed = 0;
	if (UHordeSubsystem* HordeSubsystem = GetHorde())
	{
		NearbyScratch.Reset();
		HordeSubsystem->GetEnemiesInRadius(GetActorLocation(), HealRadius, NearbyScratch);
		for (const AEnemyBase* Other : NearbyScratch)
		{
			// Not herself (killing her stays the priority), never a boss
			if (Other == this || Other->IsA<ABossBase>())
			{
				continue;
			}

			// The horde search hands out const pointers; healing is the one change she makes to them
			AEnemyBase* Target = const_cast<AEnemyBase*>(Other);
			if (Target->Heal(Target->GetMaxHealth() * HealFraction) > 0.f)
			{
				++Healed;
			}
		}
	}

	// Every pulse shows, healed or not, so the player learns what the ring means
	SetPulseGlow(1.f);
	OnHealPulse.Broadcast(this, Healed);
}

void AMotherShroom::SetPulseGlow(float Value)
{
	// Only changes for the PulseFadeTime after each pulse, so sending it every frame then is cheap
	PulseGlow = Value;
	SetMaterialData(EnemyMaterialData::AttackPose, Value);
}

void AMotherShroom::PlayPulseFeedback(AMotherShroom* /*Shroom*/, int32 /*Healed*/)
{
	// On the floor under her, slightly raised so the flat ring doesn't z-fight with the ground
	const FVector Ground = GetActorLocation() - FVector(0.f, 0.f, GetSimpleCollisionHalfHeight() - 2.f);

	if (HealPulseVFX)
	{
		// Spawned inactive so the radius is set before the first particle exists.
		// Not attached: an Elite's bigger scale can't stretch the ring past the real radius.
		if (UNiagaraComponent* Ring = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, HealPulseVFX, Ground,
			FRotator::ZeroRotator, FVector::OneVector, true, false, ENCPoolMethod::AutoRelease))
		{
			Ring->SetVariableFloat(FName("User.Radius"), HealRadius);
			Ring->Activate(true);
		}
	}

	if (HealPulseSound)
	{
		if (IAudioManagerInterface* Audio = Cast<IAudioManagerInterface>(GetGameInstance()))
		{
			// A little pitch variety so back-to-back pulses don't sound copy-pasted
			Audio->PlaySoundOneShot(HealPulseSound, FMath::FRandRange(0.95f, 1.05f), HealPulseConcurrency);
		}
	}

#if !UE_BUILD_SHIPPING
	if (CVarShowShroomRadius.GetValueOnGameThread())
	{
		// Flat circle: drawn in the plane of the X and Y axes
		DrawDebugCircle(GetWorld(), Ground, HealRadius, 64, FColor::Yellow, false, 1.f, 0, 3.f,
			FVector(1.f, 0.f, 0.f), FVector(0.f, 1.f, 0.f), false);
	}
#endif
}