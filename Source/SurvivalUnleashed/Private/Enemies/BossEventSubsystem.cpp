// Fill out your copyright notice in the Description page of Project Settings.

#include "Enemies/BossEventSubsystem.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"

void UBossEventSubsystem::ReportBossSpawned(AActor* InBoss, const FText& InBossName, float MaxHealth,
	TConstArrayView<float> InPhaseThresholds, USoundBase* InBossTheme)
{
	if (bBossActive)
	{
		UE_LOG(LogTemp, Warning, TEXT("Boss '%s' spawned while '%s' is still active. Replacing it."),
			*InBossName.ToString(), *BossName.ToString());
	}

	bool bChangedTheme;
	if (IsValid(InBoss))
	{
		bChangedTheme = (BossTheme != InBossTheme);
		BossTheme = InBossTheme;
	}
	else
	{
		bChangedTheme = (BossTheme != BossTestTheme);
		BossTheme = BossTestTheme;
	}

	Boss = InBoss;
	BossName = InBossName;
	BossMaxHealth = FMath::Max(MaxHealth, 1.f);
	BossHealth = BossMaxHealth;
	bBossActive = true;

	OnBossSting.ExecuteIfBound();
	if (bChangedTheme) OnBossMusicChanged.ExecuteIfBound(BossTheme);

	// Set before the broadcast, so the HUD can place the phase markers when it builds the bar
	PhaseThresholds.Reset();
	PhaseThresholds.Append(InPhaseThresholds.GetData(), InPhaseThresholds.Num());
	BossPhase = 1;

	OnBossSpawned.Broadcast(BossName, BossMaxHealth);
}

void UBossEventSubsystem::ReportBossHealth(float CurrentHealth)
{
	if (!bBossActive)
	{
		return;
	}

	const float Clamped = FMath::Clamp(CurrentHealth, 0.f, BossMaxHealth);
	if (FMath::IsNearlyEqual(Clamped, BossHealth))
	{
		return;
	}

	BossHealth = Clamped;
	OnBossHealthChanged.Broadcast(BossHealth, BossMaxHealth);
}

void UBossEventSubsystem::ReportBossDied(bool bFinalBoss)
{
	if (!bBossActive)
	{
		return;
	}

	// Clear state before broadcasting so listeners already see IsBossActive() == false
	BossHealth = 0.f;
	BossTheme = nullptr;
	bBossActive = false;
	Boss.Reset();
	PhaseThresholds.Reset();
	BossPhase = 0;

	OnBossDied.Broadcast(bFinalBoss);
}

void UBossEventSubsystem::ReportBossPhase(int32 Phase)
{
	if (!bBossActive || Phase <= BossPhase)
	{
		return;
	}

	BossPhase = Phase;
	OnBossPhaseChanged.Broadcast(BossPhase);
}

namespace
{
	// Collected chests go back to the pool hidden
	bool IsChestWaiting(const AActor* Chest) { return Chest && !Chest->IsHidden(); }
}

void UBossEventSubsystem::ReportBossChest(AActor* Chest)
{
	// Forget collected chests first. A pooled chest can come back for a later boss, so AddUnique keeps it listed once.
	BossChests.RemoveAll([](const TWeakObjectPtr<AActor>& Weak) { return !IsChestWaiting(Weak.Get()); });
	if (Chest)
	{
		BossChests.AddUnique(Chest);
	}
}

AActor* UBossEventSubsystem::GetNearestBossChest(const FVector& Location) const
{
	AActor* Nearest = nullptr;
	float NearestDistSq = TNumericLimits<float>::Max();
	for (const TWeakObjectPtr<AActor>& Weak : BossChests)
	{
		AActor* Chest = Weak.Get();
		if (!IsChestWaiting(Chest))
		{
			continue;
		}
		const float DistSq = FVector::DistSquared2D(Chest->GetActorLocation(), Location);
		if (DistSq < NearestDistSq)
		{
			NearestDistSq = DistSq;
			Nearest = Chest;
		}
	}
	return Nearest;
}

bool UBossEventSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

#if !UE_BUILD_SHIPPING
namespace BossEventDebug
{
	static UBossEventSubsystem* Get(UWorld* World)
	{
		UBossEventSubsystem* Events = World ? World->GetSubsystem<UBossEventSubsystem>() : nullptr;
		if (!Events)
		{
			UE_LOG(LogTemp, Warning, TEXT("su.Boss: no BossEventSubsystem in this world. Run it during play."));
		}
		return Events;
	}

	static FAutoConsoleCommandWithWorldAndArgs FakeSpawn(
		TEXT("su.Boss.FakeSpawn"),
		TEXT("Starts a fake boss fight for testing listeners. Args: [MaxHealth=3000] [Name=Elder Treant]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
			{
				UBossEventSubsystem* Events = Get(World);
				if (!Events)
				{
					return;
				}

				const float MaxHealth = Args.Num() > 0 ? FCString::Atof(*Args[0]) : 3000.f;

				// Names can have spaces, so everything after the health is the name
				FString Name;
				for (int32 i = 1; i < Args.Num(); ++i)
				{
					Name += (i > 1 ? TEXT(" ") : TEXT("")) + Args[i];
				}
				if (Name.IsEmpty())
				{
					Name = TEXT("Elder Treant");
				}

				Events->ReportBossSpawned(nullptr, FText::FromString(Name), MaxHealth);
			}));

	static FAutoConsoleCommandWithWorldAndArgs FakeDamage(
		TEXT("su.Boss.FakeDamage"),
		TEXT("Damages the active boss for testing listeners. Kills it at 0. Args: <Amount>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
			{
				UBossEventSubsystem* Events = Get(World);
				if (!Events || !Events->IsBossActive() || Args.Num() == 0)
				{
					return;
				}

				Events->ReportBossHealth(Events->GetBossHealth() - FCString::Atof(*Args[0]));

				// Phase 1 + however many thresholds the health is now below, like a real boss with phases
				const float Fraction = Events->GetBossHealth() / Events->GetBossMaxHealth();
				int32 Phase = 1;
				for (const float Threshold : Events->GetPhaseThresholds())
				{
					Phase += Fraction <= Threshold ? 1 : 0;
				}
				Events->ReportBossPhase(Phase);

				if (Events->GetBossHealth() <= 0.f)
				{
					Events->ReportBossDied();
				}
			}));

	static FAutoConsoleCommandWithWorldAndArgs FakePhased(
		TEXT("su.Boss.FakePhased"),
		TEXT("Starts a fake boss fight with phases at 66% and 33%, for testing the phase markers. Args: [MaxHealth=12000]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
			{
				if (UBossEventSubsystem* Events = Get(World))
				{
					const float MaxHealth = Args.Num() > 0 ? FCString::Atof(*Args[0]) : 12000.f;
					Events->ReportBossSpawned(nullptr, FText::FromString(TEXT("Gaia's Avatar")), MaxHealth, TArray<float>({ 0.66f, 0.33f }));
				}
			}));

	static FAutoConsoleCommandWithWorldAndArgs DamageBoss(
		TEXT("su.Boss.Damage"),
		TEXT("Deals real damage to the boss in the current fight, through its normal damage path. Args: <Amount>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
			{
				UBossEventSubsystem* Events = Get(World);
				AActor* Boss = Events ? Events->GetBoss() : nullptr;
				if (!Boss || Args.Num() == 0)
				{
					UE_LOG(LogTemp, Warning, TEXT("su.Boss.Damage: no real boss fight running, or no amount given."));
					return;
				}
				UGameplayStatics::ApplyDamage(Boss, FCString::Atof(*Args[0]), nullptr, nullptr, nullptr);
			}));

	static FAutoConsoleCommandWithWorldAndArgs FakeDie(
		TEXT("su.Boss.FakeDie"),
		TEXT("Kills the active boss for testing listeners."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
			{
				if (UBossEventSubsystem* Events = Get(World))
				{
					Events->ReportBossDied();
				}
			}));
}
#endif
