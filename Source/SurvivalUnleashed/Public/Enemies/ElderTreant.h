// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/BossBase.h"
#include "ElderTreant.generated.h"

class UBossGroundSlam;
class UBossSummonRing;
class UBossRootWalls;

/**
 * First boss (05:00). Walks at the player slowly and cycles three attacks on their own timers:
 *  - Ground Slam: stops, telegraphs a ring, then damages and launches the player if inside it
 *  - Summon: Vine Crawlers on a ring around itself, spawned through the Spawn Director
 *  - Root Walls: four walls around the player with gaps at the corners
 * The attacks are shared components (BossAttacks.h), run by ABossBase. Freeze and Stun pause them.
 * Health, speed, contact damage, XP and knockback resistance come from its EnemyData, like any enemy.
 */
UCLASS()
class SURVIVALUNLEASHED_API AElderTreant : public ABossBase
{
	GENERATED_BODY()

public:
	AElderTreant();

protected:
	UPROPERTY(VisibleAnywhere, Category = "Attacks")
	TObjectPtr<UBossGroundSlam> GroundSlam;

	// Set its Summon Class to the Vine Crawler
	UPROPERTY(VisibleAnywhere, Category = "Attacks")
	TObjectPtr<UBossSummonRing> SummonVines;

	UPROPERTY(VisibleAnywhere, Category = "Attacks")
	TObjectPtr<UBossRootWalls> RootWalls;
};
