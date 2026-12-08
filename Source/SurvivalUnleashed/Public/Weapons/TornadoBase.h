// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Weapons/ProjectileBase.h"
#include "TornadoBase.generated.h"

class UHordeSubsystem;

UENUM(BlueprintType)
enum class EState : uint8
{
	Default = 0,
	Pulsing
};

USTRUCT(BlueprintType)
struct FTornadoLaunchParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tornado")             FProjectileLaunchParams BaseParams;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tornado")             float ActiveTime;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tornado")             float DamageCooldown;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tornado|DamagePulse") float PulseLength;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tornado|Pull")        float PullRadius;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tornado|Pull")        float PullStrength;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tornado|Pull")        float PullStrengthMax;
};

UCLASS()
class SURVIVALUNLEASHED_API ATornadoBase : public AProjectileBase
{
	GENERATED_BODY()
	
	// Damage Pulse
	float PulseLength;
	float PulseRemaining;
	FTimerHandle TApplyDamage;
	
	// Pull
	float PullRadius;
	float PullStrength;
	float PullStrengthMax;
	
	// Misc.
	float ActiveTime;
	float DamageCooldown;
	EState ActiveState = EState::Default;
	UHordeSubsystem* Horde;

	void ApplyDamagePulse();
	bool ReleaseIfPossible();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

public:
	// Acquire a tornado from the pool and launch it. Returns nullptr if it couldn't.
	static ATornadoBase* Fire(UWorld* World, TSubclassOf<ATornadoBase> ProjectileClass, AActor* OwningWeapon,
		const FTornadoLaunchParams& Params, FOnProjectileHit OnHit);

	// Launches the tornado. Called by Fire() after acquiring from the pool.
	void Launch(AActor* OwningWeapon, const FTornadoLaunchParams& Params, FOnProjectileHit OnHit);
};