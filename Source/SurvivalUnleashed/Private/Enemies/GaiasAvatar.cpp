// Fill out your copyright notice in the Description page of Project Settings.

#include "Enemies/GaiasAvatar.h"
#include "Enemies/BossAttacks.h"
#include "Enemies/BossEventSubsystem.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Audio/Interfaces/AudioManagerInterface.h"
#include "EngineUtils.h"

AGaiasAvatar::AGaiasAvatar()
{
	// The original bosses' numbers are the components' defaults. Only what differs for Gaia is set here.

	// Phase 1
	GroundSlam = CreateDefaultSubobject<UBossGroundSlam>(TEXT("GroundSlam"));
	RootWalls = CreateDefaultSubobject<UBossRootWalls>(TEXT("RootWalls"));

	// Phase 2. Coming right after a roar, they start sooner than one full interval.
	Pounce = CreateDefaultSubobject<UBossPounce>(TEXT("Pounce"));
	Pounce->PoseSlot = GaiaMaterialData::PouncePose; // her slam already uses AttackPose
	Pounce->FirstDelay = 2.f;

	CallPack = CreateDefaultSubobject<UBossCallPack>(TEXT("CallPack"));
	CallPack->FirstDelay = 3.f;

	// Phase 3: the Hive Queen's swarm, same numbers and cap
	Swarm = CreateDefaultSubobject<UBossSummonRing>(TEXT("Swarm"));
	Swarm->Interval = 4.f;
	Swarm->FirstDelay = 1.f;
	Swarm->Count = 8;
	Swarm->Radius = 250.f;
	Swarm->Cap = 60;
	Swarm->Prewarm = 40;
}

void AGaiasAvatar::BeginPlay()
{
	Super::BeginPlay();

	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		const UAudioLibrary* Library = I->GetLibrary();
		Pounce->SetSFX(FBossPounceSounds(Library->SFX_GaiaPrePounce, Library->SFX_GaiaPounce, Library->SFX_GaiaThud));
	}
}

void AGaiasAvatar::OnFightStarted()
{
	Phase = 1;
	RoarRemaining = 0.f;
	ApplyPhaseAttacks();

	SetMaterialData(GaiaMaterialData::Phase, 1.f);
	SetMaterialData(GaiaMaterialData::Roar, 0.f);
}

void AGaiasAvatar::OnBossDefeated()
{
	RoarRemaining = 0.f;
	SetMaterialData(GaiaMaterialData::Roar, 0.f);
	OnDefeated.Broadcast(this);
}

float AGaiasAvatar::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	// Invulnerable through the roar: no damage, no hit flash, no damage number
	if (IsRoaring())
	{
		return 0.f;
	}

	const float Result = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	// A hit across both thresholds goes straight to phase 3, with one roar. A killing hit has no roar.
	if (IsFightActive() && !IsDead())
	{
		const int32 NewPhase = GetPhaseForHealth();
		if (NewPhase > Phase)
		{
			EnterPhase(NewPhase);
		}
	}
	return Result;
}

void AGaiasAvatar::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!IsFightActive() || IsDead() || !IsRoaring())
	{
		return;
	}

	// The roar always runs its full length, frozen or not: she's invulnerable and the attacks are paused anyway
	RoarRemaining = FMath::Max(0.f, RoarRemaining - DeltaTime);
	SetMaterialData(GaiaMaterialData::Roar, IsRoaring() ? 1.f - RoarRemaining / RoarTime : 0.f);
}

FVector AGaiasAvatar::GetDesiredDirection() const
{
	return IsRoaring() ? FVector::ZeroVector : Super::GetDesiredDirection();
}

// ---------------------------------------------------------------- Phases

int32 AGaiasAvatar::GetPhaseForHealth() const
{
	const float Fraction = GetFightMaxHealth() > 0.f ? GetCurrentHealth() / GetFightMaxHealth() : 1.f;
	if (Fraction <= Phase3Threshold)
	{
		return 3;
	}
	return Fraction <= Phase2Threshold ? 2 : 1;
}

void AGaiasAvatar::EnterPhase(int32 NewPhase)
{
	Phase = NewPhase;

	// The roar takes over: a slam or pounce in progress is dropped
	CancelAttacks();
	ApplyPhaseAttacks();

	RoarRemaining = RoarTime;
	SetMaterialData(GaiaMaterialData::Phase, static_cast<float>(Phase));
	SetMaterialData(GaiaMaterialData::Roar, 0.001f);
	KnockBackAround();

	if (UBossEventSubsystem* Events = GetBossEvents())
	{
		Events->ReportBossPhase(Phase);
	}
	OnRoar.Broadcast(this, Phase);
}

void AGaiasAvatar::ApplyPhaseAttacks()
{
	GroundSlam->SetEnabled(true);
	RootWalls->SetEnabled(true);
	Pounce->SetEnabled(Phase >= 2);
	CallPack->SetEnabled(Phase >= 2);
	Swarm->SetEnabled(Phase >= 3);
}

void AGaiasAvatar::KnockBackAround()
{
	const FVector Center = GetActorLocation();
	const float RadiusSquared = FMath::Square(RoarRadius);

	if (ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0))
	{
		if (FVector::DistSquared2D(Player->GetActorLocation(), Center) <= RadiusSquared)
		{
			LaunchPlayerAway(Player, Center, RoarPlayerKnockback);
		}
	}

	// Twice a fight, so a full pass over the enemies is fine. Pooled enemies waiting in the pool are hidden.
	for (TActorIterator<AEnemyBase> It(GetWorld()); It; ++It)
	{
		AEnemyBase* Enemy = *It;
		if (Enemy == this || Enemy->IsDead() || Enemy->IsHidden())
		{
			continue;
		}
		if (FVector::DistSquared2D(Enemy->GetActorLocation(), Center) <= RadiusSquared)
		{
			Enemy->ApplyKnockback(Center, RoarEnemyKnockback);
		}
	}
}
