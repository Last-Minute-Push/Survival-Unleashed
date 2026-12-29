// Fill out your copyright notice in the Description page of Project Settings.

#include "Enemies/HiveQueen.h"
#include "Enemies/BossAttacks.h"
#include "Utility/PlayerStatsComponent.h"
#include "Components/DecalComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Audio/Interfaces/AudioManagerInterface.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

namespace
{
	const FName BuzzProgressParam(TEXT("Progress"));
}

AHiveQueen::AHiveQueen()
{
	// She never moves or turns, so the ring can stay attached to her
	BuzzDecal = CreateDefaultSubobject<UDecalComponent>(TEXT("BuzzDecal"));
	BuzzDecal->SetupAttachment(GetRootComponent());
	BuzzDecal->SetUsingAbsoluteRotation(true);
	BuzzDecal->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f)); // project straight down
	BuzzDecal->SetFadeScreenSize(0.f);
	BuzzDecal->SetVisibility(false);

	// Her swarm: 8 hornets 250 uu from her every 4 s, the first after 1 s, never more than 60 of hers alive
	Swarm = CreateDefaultSubobject<UBossSummonRing>(TEXT("Swarm"));
	Swarm->Interval = 4.f;
	Swarm->FirstDelay = 1.f;
	Swarm->Count = 8;
	Swarm->Radius = 250.f;
	Swarm->Cap = 60;
	Swarm->Prewarm = 40; // the timeline's Hornet events prewarm some; this tops the pool up
}

int32 AHiveQueen::GetSwarmCount() const
{
	return Swarm->GetTrackedCount();
}

void AHiveQueen::BeginPlay()
{
	Super::BeginPlay();

	// Sized here so a Blueprint's BuzzRadius is used. X is the projection depth.
	BuzzDecal->DecalSize = FVector(200.f, BuzzRadius, BuzzRadius);
	BuzzDecal->MarkRenderStateDirty();
	BuzzDecalMaterial = BuzzDecal->CreateDynamicMaterialInstance();
}

void AHiveQueen::OnFightStarted()
{
	BuzzState = EBuzzState::Idle;
	BuzzElapsed = 0.f;
	BuzzCooldown = BuzzInterval;

	SetBuzzTelegraph(false);
	SetMaterialData(EnemyMaterialData::AttackPose, 0.f);

	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		SoundID_Hive = I->PlaySound(I->GetLibrary()->SFX_Hive, FAudioLocationInfo(GetCapsule()));
		HiveSounds = I->GetAudioComponent(SoundID_Hive);
	}

	MoveToArrivalSpot();
}

void AHiveQueen::OnFightEnded()
{
	SetBuzzTelegraph(false);
	SetMaterialData(EnemyMaterialData::AttackPose, 0.f);

	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		I->StopOneSound(SoundID_Hive, HiveSoundFadeOutTime);
	}
}

void AHiveQueen::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// The swarm runs in ABossBase; the buzz runs here, alongside it
	if (!IsFightActive() || IsDead() || IsFrozenOrStunned())
	{
		return;
	}

	BuzzElapsed += DeltaTime;
	switch (BuzzState)
	{
	case EBuzzState::Idle:
	{
		BuzzCooldown -= DeltaTime;
		if (BuzzCooldown <= 0.f && GetPlayerInBuzzRange())
		{
			StartFlare();
		}
		break;
	}

	case EBuzzState::Flare:
	{
		const float Alpha = FMath::Clamp(BuzzElapsed / BuzzFlareTime, 0.f, 1.f);
		SetMaterialData(EnemyMaterialData::AttackPose, Alpha);
		SetHiveSoundPitch(FMath::LerpStable<float>(HiveSoundPitchMin, HiveSoundPitchMax, Alpha));
		SetBuzzTelegraph(true, Alpha);
		if (Alpha >= 1.f)
		{
			ReleaseBuzz();
		}
		break;
	}

	case EBuzzState::Settle:
	{
		const float Alpha = FMath::Clamp(BuzzElapsed / BuzzSettleTime, 0.f, 1.f);
		SetMaterialData(EnemyMaterialData::AttackPose, 1.f - FMath::InterpEaseOut(0.f, 1.f, Alpha, 2.f));
		if (Alpha >= 1.f)
		{
			BuzzState = EBuzzState::Idle;
		}
		break;
	}
	}
}

// ---------------------------------------------------------------- Arrival

void AHiveQueen::MoveToArrivalSpot()
{
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	const UCapsuleComponent* CapsuleComp = Cast<UCapsuleComponent>(GetRootComponent());
	if (!Player || !CapsuleComp)
	{
		return;
	}

	// Keep the side the Spawn Director picked, and turn away from it only as far as needed to find clear ground
	const FVector PlayerLocation = Player->GetActorLocation();
	FVector Away = (GetActorLocation() - PlayerLocation).GetSafeNormal2D();
	if (Away.IsNearlyZero())
	{
		Away = FVector::ForwardVector;
	}
	const float BaseAngle = FMath::Atan2(Away.Y, Away.X);
	const float Radius = CapsuleComp->GetScaledCapsuleRadius();
	const float HalfHeight = CapsuleComp->GetScaledCapsuleHalfHeight();

	for (const float DistanceScale : { 1.f, 0.8f, 0.6f })
	{
		for (int32 Step = 0; Step <= 6; ++Step)
		{
			// 0, +30, -30, +60, -60, ... degrees
			const float Offset = FMath::DegreesToRadians(30.f * ((Step + 1) / 2)) * (Step % 2 == 0 ? -1.f : 1.f);
			const float Angle = BaseAngle + Offset;
			const FVector Point = PlayerLocation + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * ArrivalDistance * DistanceScale;

			FVector Ground;
			if (FindGround(Point, true, Ground, Radius + 20.f))
			{
				SetActorLocation(Ground + FVector(0.f, 0.f, HalfHeight));
				return;
			}
		}
	}
	// Nowhere clear: stay where the Spawn Director put her
}

// ---------------------------------------------------------------- Royal Buzz

void AHiveQueen::StartFlare()
{
	BuzzState = EBuzzState::Flare;
	BuzzElapsed = 0.f;
	SetBuzzTelegraph(true, 0.f);
	OnRoyalBuzzFlare.Broadcast(this);
}

void AHiveQueen::ReleaseBuzz()
{
	BuzzState = EBuzzState::Settle;
	BuzzElapsed = 0.f;
	BuzzCooldown = BuzzInterval;
	SetBuzzTelegraph(false);
	SetHiveSoundPitch(1.f);
	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		I->PlaySound(I->GetRandomSound(I->GetLibrary()->SFX_HiveThud), FAudioLocationInfo(GetCapsule()));
	}

	OnRoyalBuzz.Broadcast(this);

	// Only a player who stayed inside the ring through the flare gets hit
	APawn* Target = GetPlayerInBuzzRange();
	if (!Target)
	{
		return;
	}

	// Damage first: a dash or Evasion can block it, and a blocked hit doesn't knock them back either.
	// The player's damage handler doesn't report a dodge, so compare health before and after (as the Root Worm does).
	UPlayerStatsComponent* Stats = Target->FindComponentByClass<UPlayerStatsComponent>();
	const float HealthBefore = Stats ? Stats->GetCurrentHealth() : 0.f;
	UGameplayStatics::ApplyDamage(Target, BuzzDamage, nullptr, this, nullptr);
	const bool bLanded = !Stats || Stats->GetCurrentHealth() < HealthBefore;

	if (bLanded)
	{
		LaunchPlayerAway(Cast<ACharacter>(Target), GetActorLocation(), BuzzKnockback);
	}
}

APawn* AHiveQueen::GetPlayerInBuzzRange() const
{
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	return Player && FVector::Dist2D(Player->GetActorLocation(), GetActorLocation()) <= BuzzRadius ? Player : nullptr;
}

void AHiveQueen::SetBuzzTelegraph(bool bVisible, float Progress)
{
	BuzzDecal->SetVisibility(bVisible);
	if (BuzzDecalMaterial)
	{
		BuzzDecalMaterial->SetScalarParameterValue(BuzzProgressParam, FMath::Clamp(Progress, 0.f, 1.f));
	}
}

void AHiveQueen::SetHiveSoundPitch(float PitchMultiplier)
{
	if (IsValid(HiveSounds)) HiveSounds->SetPitchMultiplier(PitchMultiplier);
}