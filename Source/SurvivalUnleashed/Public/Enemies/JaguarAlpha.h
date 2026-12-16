// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/BossBase.h"
#include "JaguarAlpha.generated.h"

class UBossPounce;
class UBossCallPack;

/**
 * Second boss (10:00). Tests dodging:
 *  - Stalk: circles the player at StalkRadius, switching direction every few seconds
 *  - Pounce: crouches with a ring on the landing spot, then leaps there and hits the player if they're still inside
 *  - Call the Pack: Jungle Cats that surround the player, circle, then lunge together
 * Pounce and Call the Pack are shared components (BossAttacks.h), run by ABossBase; the stalk is the Jaguar's own.
 * Freeze and Stun pause the stalk and the attack timers. A leap that has started always finishes.
 * Health, speed, contact damage, XP and knockback resistance come from its EnemyData, like any enemy.
 * AttackPose for the material: see UBossPounce.
 */
UCLASS()
class SURVIVALUNLEASHED_API AJaguarAlpha : public ABossBase
{
	GENERATED_BODY()

public:
	AJaguarAlpha();

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;
	virtual FVector GetDesiredDirection() const override;
	virtual void OnFightStarted() override;

	// ---- Stalk

	UPROPERTY(EditDefaultsOnly, Category = "Jaguar|Stalk", meta = (ClampMin = "0"))
	float StalkRadius = 600.f;

	// How far off the circle it can drift before it heads straight back to it
	UPROPERTY(EditDefaultsOnly, Category = "Jaguar|Stalk", meta = (ClampMin = "1"))
	float StalkCorrection = 150.f;

	// Seconds between changes of circling direction (random in this range)
	UPROPERTY(EditDefaultsOnly, Category = "Jaguar|Stalk", meta = (ClampMin = "0.5"))
	float StalkFlipMin = 4.f;

	UPROPERTY(EditDefaultsOnly, Category = "Jaguar|Stalk", meta = (ClampMin = "0.5"))
	float StalkFlipMax = 7.f;

	// ---- Attacks

	UPROPERTY(VisibleAnywhere, Category = "Attacks")
	TObjectPtr<UBossPounce> Pounce;

	// Set its Cat Class to the Jungle Cat
	UPROPERTY(VisibleAnywhere, Category = "Attacks")
	TObjectPtr<UBossCallPack> CallPack;

private:
	float FlipCooldown = 0.f;
	float OrbitSign = 1.f; // +1 counterclockwise, -1 clockwise

	// The player is behind cover: circle the other way to get around it
	void HandlePounceBlocked();
	void ResetFlipTimer();
};
