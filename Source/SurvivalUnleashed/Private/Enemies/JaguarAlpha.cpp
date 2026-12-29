// Fill out your copyright notice in the Description page of Project Settings.

#include "Enemies/JaguarAlpha.h"
#include "Enemies/BossAttacks.h"
#include "Kismet/GameplayStatics.h"
#include "Audio/Interfaces/AudioManagerInterface.h"

AJaguarAlpha::AJaguarAlpha()
{
	// The attack defaults are the Jaguar's GDD numbers. Priority: the pack first, it's the rarer one.
	Pounce = CreateDefaultSubobject<UBossPounce>(TEXT("Pounce"));
	CallPack = CreateDefaultSubobject<UBossCallPack>(TEXT("CallPack"));
}

void AJaguarAlpha::BeginPlay()
{
	Super::BeginPlay();

	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		const UAudioLibrary* Library = I->GetLibrary();
		Pounce->SetSFX(FBossPounceSounds(Library->SFX_JaguarPrePounce, Library->SFX_JaguarPounce, Library->SFX_JaguarThud));
	}

	// Pooled actors run BeginPlay once, so this binds once
	Pounce->OnBlocked.AddUObject(this, &AJaguarAlpha::HandlePounceBlocked);
}

void AJaguarAlpha::OnFightStarted()
{
	// The attacks wait one full interval, so the fight opens with the Jaguar circling in
	OrbitSign = FMath::RandBool() ? 1.f : -1.f;
	ResetFlipTimer();
}

void AJaguarAlpha::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Only while stalking: not during an attack, and not while frozen or stunned
	if (!IsFightActive() || IsDead() || IsAttacking() || IsFrozenOrStunned())
	{
		return;
	}

	FlipCooldown -= DeltaTime;
	if (FlipCooldown <= 0.f)
	{
		OrbitSign = -OrbitSign;
		ResetFlipTimer();
	}
}

FVector AJaguarAlpha::GetDesiredDirection() const
{
	// Only moves on its own while stalking; the leap is moved by the Pounce
	if (IsAttacking())
	{
		return FVector::ZeroVector;
	}

	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player)
	{
		return FVector::ZeroVector;
	}

	FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
	ToPlayer.Z = 0.f;
	const float Distance = ToPlayer.Size();
	if (Distance < KINDA_SMALL_NUMBER)
	{
		return Super::GetDesiredDirection();
	}

	// Around the circle, steering in or out by how far off it we are:
	// right on the circle it runs sideways, StalkCorrection or more off it heads straight in or out
	const FVector In = ToPlayer / Distance;
	const FVector Around = FVector::CrossProduct(FVector::UpVector, In) * OrbitSign;
	const float Off = FMath::Clamp((Distance - StalkRadius) / StalkCorrection, -1.f, 1.f);

	const FVector Desired = (Around * (1.f - FMath::Abs(Off)) + In * Off).GetSafeNormal2D();
	return (Desired * SeekWeight + ComputeSeparation() * SeparationWeight).GetClampedToMaxSize2D(1.f);
}

void AJaguarAlpha::HandlePounceBlocked()
{
	OrbitSign = -OrbitSign;
	ResetFlipTimer();
}

void AJaguarAlpha::ResetFlipTimer()
{
	FlipCooldown = FMath::FRandRange(StalkFlipMin, FMath::Max(StalkFlipMin, StalkFlipMax));
}
