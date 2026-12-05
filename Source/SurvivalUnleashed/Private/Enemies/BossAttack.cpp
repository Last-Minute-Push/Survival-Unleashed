// Fill out your copyright notice in the Description page of Project Settings.

#include "Enemies/BossAttack.h"
#include "Enemies/BossBase.h"
#include "Components/DecalComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	// Material parameter the telegraph decal uses to fill the ring
	const FName TelegraphProgressParam(TEXT("Progress"));
}

UBossAttack::UBossAttack()
{
	// The boss drives every attack from its own Tick
	PrimaryComponentTick.bCanEverTick = false;
}

void UBossAttack::StartFight()
{
	Cooldown = GetFirstDelay();
	OnFightStarted();
}

void UBossAttack::EndFight()
{
	OnFightEnded();
}

void UBossAttack::AdvanceCooldown(float DeltaTime)
{
	if (bEnabled)
	{
		Cooldown -= DeltaTime;
		TickIdle(DeltaTime);
	}
}

bool UBossAttack::TryStart()
{
	if (!IsReady() || !StartAttack())
	{
		return false;
	}

	// Attacks that measure their interval from the end instead (the Pounce, from its landing) set it again later
	Cooldown = Interval;
	return true;
}

void UBossAttack::SetEnabled(bool bInEnabled)
{
	if (bEnabled == bInEnabled)
	{
		return;
	}

	bEnabled = bInEnabled;
	if (bEnabled)
	{
		Cooldown = GetFirstDelay();
	}
	else
	{
		Cancel();
	}
}

ABossBase* UBossAttack::GetBoss() const
{
	return Cast<ABossBase>(GetOwner());
}

APawn* UBossAttack::GetPlayer() const
{
	return UGameplayStatics::GetPlayerPawn(this, 0);
}

void UBossAttack::SetPose(float Value) const
{
	if (ABossBase* Boss = GetBoss())
	{
		Boss->SetMaterialData(PoseSlot, Value);
	}
}

// ---------------------------------------------------------------- Telegraph

void UBossAttack::CreateTelegraph(float Radius, float Depth, bool bFollowBoss)
{
	AActor* Owner = GetOwner();
	if (!Owner || !TelegraphMaterial || Telegraph)
	{
		return;
	}

	// Made at runtime so each attack brings its own ring: a boss with three ground attacks gets three
	Telegraph = NewObject<UDecalComponent>(Owner);
	Telegraph->SetupAttachment(Owner->GetRootComponent());
	Telegraph->SetUsingAbsoluteRotation(true);
	Telegraph->SetUsingAbsoluteLocation(!bFollowBoss);
	Telegraph->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f)); // project straight down
	Telegraph->SetDecalMaterial(TelegraphMaterial);
	Telegraph->DecalSize = FVector(Depth, Radius, Radius); // half size: X is the projection depth
	Telegraph->SetFadeScreenSize(0.f);
	Telegraph->SetVisibility(false);
	Telegraph->RegisterComponent();

	TelegraphMaterialInstance = Telegraph->CreateDynamicMaterialInstance();
}

void UBossAttack::PlaceTelegraph(const FVector& Ground)
{
	if (Telegraph)
	{
		Telegraph->SetWorldLocation(Ground);
	}
}

void UBossAttack::ShowTelegraph(float Progress)
{
	if (!Telegraph)
	{
		return;
	}
	Telegraph->SetVisibility(true);
	if (TelegraphMaterialInstance)
	{
		TelegraphMaterialInstance->SetScalarParameterValue(TelegraphProgressParam, FMath::Clamp(Progress, 0.f, 1.f));
	}
}

void UBossAttack::HideTelegraph()
{
	if (Telegraph)
	{
		Telegraph->SetVisibility(false);
	}
}
