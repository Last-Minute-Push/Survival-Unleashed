// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Weapons/BaseWeapon.h"
#include "BaseGauntlets.generated.h"

class UBoxComponent;
class UGauntletData;
class UHordeSubsystem;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnStartState, UGauntletData* /*Gauntlet*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnUpdateState, UGauntletData* /*Gauntlet*/, float /*DeltaTime*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnExitState, UGauntletData* /*Gauntlet*/);

// Change the parameters from & to *, createdefaultsubobject the UGauntletData (hope it works), and make sure it's pointing to the same memory address by checking if lol changed

USTRUCT(BlueprintType)
struct FGauntletState
{
	GENERATED_BODY()

	FOnStartState Start;
	FOnUpdateState Update;
	FOnExitState Exit;

	FGauntletState() {};

	FGauntletState(UObject* UserObject, FName StartName, FName UpdateName, FName ExitName)
	{
		Start.AddUFunction(UserObject, StartName);
		Update.AddUFunction(UserObject, UpdateName);
		Exit.AddUFunction(UserObject, ExitName);
	}

	~FGauntletState()
	{
		Start.Clear();
		Update.Clear();
		Exit.Clear();
	}
};

UCLASS()
class SURVIVALUNLEASHED_API ABaseGauntlets : public ABaseWeapon
{
	GENERATED_BODY() 

	int32 PunchCount = 0;

	float ShardHalfLaunchAngle;

	UPROPERTY(EditDefaultsOnly, Category = "Properties") TObjectPtr<UGauntletData> Left;
	UPROPERTY(EditDefaultsOnly, Category = "Properties") TObjectPtr<UGauntletData> Right;
	UPROPERTY(EditDefaultsOnly, Category = "Properties") TObjectPtr<UGauntletData> First;

	UFUNCTION(BlueprintCallable) void BrambleFists(UGauntletData* Gauntlet);

	UGauntletData* GetOther(UGauntletData* Gauntlet) { return (Gauntlet == Left) ? Right : Left; }
	void SetState(UGauntletData* Gauntlet, FGauntletState* State);

	// Start Functions
	UFUNCTION(BlueprintCallable) void Punch(UGauntletData* Gauntlet);                          // STATE_PUNCHING
	UFUNCTION(BlueprintCallable) void Retreat(UGauntletData* Gauntlet);                        // STATE_RETREAT

	// Update Functions
	UFUNCTION(BlueprintCallable) void MoveGauntlets(UGauntletData* Gauntlet, float DeltaTime); // STATE_PUNCHING, STATE_RETREAT

	// Exit Functions
	UFUNCTION(BlueprintCallable) void EndPunch(UGauntletData* Gauntlet);                       // STATE_PUNCHING
	UFUNCTION(BlueprintCallable) void EndRetreat(UGauntletData* Gauntlet);		               // STATE_RETREAT

	UFUNCTION(BlueprintCallable) void ApplyDamageCollision(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		                                                   int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

protected:
	float Range;     // Data->Range	
	float Height;    // Data->Height
	float Radius;    // Data->Radius
	float Cooldown;  // Data->Cooldown
	uint32 EvolutionLevel;
	FTimerHandle TPunchCooldown;


	UPROPERTY(Transient) TObjectPtr<UHordeSubsystem> Horde;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Properties|States")                                FGauntletState StatePunch;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Properties|States")                                FGauntletState StateHitDelay;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Properties|States")                                FGauntletState StateRetreat;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Properties|States")                                FGauntletState StateCooldown;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Properties|Punching", meta = (ClampMin = "1"))     int32 PunchCountMax = 2;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Properties|Punching", meta = (ClampMin = "0"))     float ArcRadius = 60.f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Properties|Punching", meta = (ClampMin = "0"))     float PunchHitDelay = 0.25f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Properties|Punching", meta = (ClampMin = "0"))     float EnemyFacingReach = 2400.f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Properties|Punching")                              TObjectPtr<USceneComponent> GauntletPivotLeft;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Properties|Punching")                              TObjectPtr<USceneComponent> GauntletPivotRight;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Properties|BrambleFists")                          bool bLaunchAtPunchStart;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Properties|BrambleFists", meta = (ClampMin = "1")) int32 ShardAmount;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Properties|BrambleFists")                          float ShardLaunchAngle;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Properties|Mesh")                                  float DistanceBetweenGauntlets = 20.f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Properties|Mesh")                                  TObjectPtr<USkeletalMeshComponent> MeshLeft;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Properties|Mesh")                                  TObjectPtr<USkeletalMeshComponent> MeshRight;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Properties|Collision")                             TObjectPtr<UBoxComponent> BoxCollisionLeft;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Properties|Collision")                             TObjectPtr<UBoxComponent> BoxCollisionRight;
	UPROPERTY(VisibleAnywhere, Transient, Category = "Properties|Collision")                                      TArray<TObjectPtr<AActor>> HitActors;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

public:
	ABaseGauntlets();

	virtual void StartWeapon() override;
	virtual void StopWeapon() override;
	virtual bool CanAim() const override { return true; }
};