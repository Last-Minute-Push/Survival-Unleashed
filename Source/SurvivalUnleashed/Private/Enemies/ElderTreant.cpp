// Fill out your copyright notice in the Description page of Project Settings.

#include "Enemies/ElderTreant.h"
#include "Enemies/BossAttacks.h"

AElderTreant::AElderTreant()
{
	// The attack defaults are the Treant's GDD numbers. Priority: walls, then summon, then slam.
	GroundSlam = CreateDefaultSubobject<UBossGroundSlam>(TEXT("GroundSlam"));
	SummonVines = CreateDefaultSubobject<UBossSummonRing>(TEXT("SummonVines"));
	RootWalls = CreateDefaultSubobject<UBossRootWalls>(TEXT("RootWalls"));
}
