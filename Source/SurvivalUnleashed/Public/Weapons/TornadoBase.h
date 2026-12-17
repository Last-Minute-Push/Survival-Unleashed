// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Weapons/ProjectileBase.h"
#include "TornadoBase.generated.h"

class UMaterialInterface;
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
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tornado")             TObjectPtr<UMaterialInterface> TornadoMaterial;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tornado")             float LifeTime;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tornado")             float DamageCooldown;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tornado|DamagePulse") float PulseScalar;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tornado|DamagePulse") float PulseLength;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tornado|Pull")        float PullRadius;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tornado|Pull")        float PullStrength;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tornado|Pull")        float PullStrengthMin;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tornado|Pull")        float PullStrengthMax;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tornado|Pull")        float PullEffectOffset;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tornado|Pull")        float PullEffectSpeed;
};

UCLASS()
class SURVIVALUNLEASHED_API ATornadoBase : public AProjectileBase
{
	GENERATED_BODY()
	
	// Damage Pulse
	float PulseScalar;
	float PulseLength;
	float PulseRemaining;
	FTimerHandle TApplyDamage;
	
	// Pull
	float PullRadius;
	float PullStrength;
	float PullStrengthMin;
	float PullStrengthMax;
	float PullEffectOffset;
	float PullEffectSpeed;
	
	// Misc.
	float LifeTime;
	float DamageCooldown;
	EState ActiveState = EState::Default;
	UHordeSubsystem* Horde;

	void ApplyDamagePulse();
	bool ReleaseIfPossible();

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Properties|Components") USceneComponent* PivotComponent;
	UPROPERTY(EditDefaultsOnly, Category = "Properties|Components") USceneComponent* PullComponent;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

public:
	ATornadoBase();

	// Acquire a tornado from the pool and launch it. Returns nullptr if it couldn't.
	static ATornadoBase* Fire(UWorld* World, TSubclassOf<ATornadoBase> ProjectileClass, AActor* OwningWeapon,
		const FTornadoLaunchParams& Params, FOnProjectileHit OnHit);

	// Launches the tornado. Called by Fire() after acquiring from the pool.
	void Launch(AActor* OwningWeapon, const FTornadoLaunchParams& Params, FOnProjectileHit OnHit);
};