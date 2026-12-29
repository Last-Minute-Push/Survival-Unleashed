// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/BossAttack.h"
#include "BossAttacks.generated.h"

class ARootWall;
class AJungleCat;

// The attacks the bosses share. Defaults are the GDD numbers; a boss's constructor sets anything that differs.

/**
 * Ground Slam (Elder Treant, Gaia): stands still and telegraphs a ring around itself, then damages and launches
 * the player if they're still inside.
 * Pose: 0 at rest -> 1 arms raised -> swings down for the strike -> ImpactPose (below rest) on impact -> eases back to 0.
 */
UCLASS(ClassGroup = (Boss), meta = (BlueprintSpawnableComponent))
class SURVIVALUNLEASHED_API UBossGroundSlam : public UBossAttack
{
	GENERATED_BODY()

public:
	UBossGroundSlam();

	UPROPERTY(EditDefaultsOnly, Category = "Ground Slam", meta = (ClampMin = "0"))
	float TelegraphTime = 1.2f;

	UPROPERTY(EditDefaultsOnly, Category = "Ground Slam", meta = (ClampMin = "0"))
	float Radius = 500.f;

	UPROPERTY(EditDefaultsOnly, Category = "Ground Slam", meta = (ClampMin = "0"))
	float Damage = 30.f;

	UPROPERTY(EditDefaultsOnly, Category = "Ground Slam", meta = (ClampMin = "0"))
	float LaunchSpeed = 1400.f;

	UPROPERTY(EditDefaultsOnly, Category = "Ground Slam", meta = (ClampMin = "0"))
	float LaunchZ = 200.f;

	// On impact the pose jumps to this (below rest) and eases back to 0 over RecoverTime
	UPROPERTY(EditDefaultsOnly, Category = "Ground Slam")
	float ImpactPose = -0.35f;

	UPROPERTY(EditDefaultsOnly, Category = "Ground Slam", meta = (ClampMin = "0.01"))
	float RecoverTime = 0.4f;

	// The last part of the telegraph, in which the arms swing down to land exactly when the slam hits.
	// Capped at half the telegraph so there's always time to raise them first.
	UPROPERTY(EditDefaultsOnly, Category = "Ground Slam", meta = (ClampMin = "0"))
	float StrikeTime = 0.2f;

	virtual bool IsInProgress() const override { return WindupRemaining > 0.f; }
	virtual void UpdateInProgress(float DeltaTime) override;
	virtual void Cancel() override;

protected:
	virtual void BeginPlay() override;
	virtual bool StartAttack() override;
	virtual void TickIdle(float DeltaTime) override;

private:
	float WindupRemaining = 0.f;
	float RecoverRemaining = 0.f;

	void Resolve();

	// Arm pose for the current point in the telegraph: rising, then swinging down for the strike
	float GetWindupPose() const;
};

/**
 * Root Walls (Elder Treant, Gaia): walls on the sides of a square around the player, at a random rotation,
 * with the corners left open as escape gaps.
 */
UCLASS(ClassGroup = (Boss), meta = (BlueprintSpawnableComponent))
class SURVIVALUNLEASHED_API UBossRootWalls : public UBossAttack
{
	GENERATED_BODY()

public:
	UBossRootWalls();

	UPROPERTY(EditDefaultsOnly, Category = "Root Walls")
	TSubclassOf<ARootWall> RootWallClass;

	UPROPERTY(EditDefaultsOnly, Category = "Root Walls", meta = (ClampMin = "1"))
	int32 Count = 4;

	// From the player to each wall's center
	UPROPERTY(EditDefaultsOnly, Category = "Root Walls", meta = (ClampMin = "0"))
	float Distance = 400.f;

protected:
	virtual void BeginPlay() override;
	virtual bool StartAttack() override;
};

/**
 * Summon (the Elder Treant's Vine Crawlers, the Hive Queen's and Gaia's Hornet Swarms): enemies on a ring around
 * the boss, spawned through the Spawn Director so they count as active enemies, scale with time and drop loot.
 * With a Cap, the boss keeps count of its living summons and never has more than Cap at once.
 * Summons stay and keep fighting as normal enemies after the boss dies.
 */
UCLASS(ClassGroup = (Boss), meta = (BlueprintSpawnableComponent))
class SURVIVALUNLEASHED_API UBossSummonRing : public UBossAttack
{
	GENERATED_BODY()

public:
	UBossSummonRing();

	UPROPERTY(EditDefaultsOnly, Category = "Summon")
	TSubclassOf<AEnemyBase> SummonClass;

	UPROPERTY(EditDefaultsOnly, Category = "Summon", meta = (ClampMin = "1"))
	int32 Count = 8;

	UPROPERTY(EditDefaultsOnly, Category = "Summon", meta = (ClampMin = "0"))
	float Radius = 300.f;

	// No new summons while this many of the boss's are alive. 0: no cap, and nothing is tracked.
	UPROPERTY(EditDefaultsOnly, Category = "Summon", meta = (ClampMin = "0"))
	int32 Cap = 0;

	// Summons made up front, topped up only if the pool has fewer, so a summon never spawns new actors mid-fight
	UPROPERTY(EditDefaultsOnly, Category = "Summon", meta = (ClampMin = "0"))
	int32 Prewarm = 0;

	// Living summons (only tracked with a Cap)
	int32 GetTrackedCount() const { return Tracked.Num(); }

protected:
	virtual void BeginPlay() override;
	virtual bool StartAttack() override;
	virtual void OnFightStarted() override { Forget(); }
	virtual void OnFightEnded() override { Forget(); }

private:
	TArray<TWeakObjectPtr<AEnemyBase>> Tracked;

	void Prune();
	void Forget();

	// Dynamic delegate (OnDied), so it has to be a UFUNCTION
	UFUNCTION()
	void HandleSummonDied(AEnemyBase* Summon);
};

DECLARE_MULTICAST_DELEGATE(FOnPounceBlocked);

struct FBossPounceSounds
{
	USoundBase* PrePounce;
	TArray<TObjectPtr<USoundBase>> Pounce;
	TArray<TObjectPtr<USoundBase>> Thud;

	FBossPounceSounds(USoundBase* _PrePounce, const TArray<TObjectPtr<USoundBase>>& _Pounce, 
		const TArray<TObjectPtr<USoundBase>>& _Thud)
	{
		PrePounce = _PrePounce;
		Pounce = _Pounce;
		Thud = _Thud;
	}
};

/**
 * Pounce (Jaguar Alpha, Gaia): crouches with a ring on the landing spot, then leaps there and damages the player
 * if they're still inside. The landing spot is locked when the crouch starts.
 * The boss never leaves the ground: the material draws the arc, so drops and the chest land where they should
 * even if it dies mid-leap. A leap that has started always finishes, even if the boss is frozen.
 * Pose:  0 -> 0.5 crouch,  0.5 -> 1 leap (arc height from (Pose - 0.5) * 2),  -1 -> 0 landing.
 */
UCLASS(ClassGroup = (Boss), meta = (BlueprintSpawnableComponent))
class SURVIVALUNLEASHED_API UBossPounce : public UBossAttack
{
	GENERATED_BODY()

public:
	UBossPounce();

	UPROPERTY(EditDefaultsOnly, Category = "Pounce", meta = (ClampMin = "0"))
	float MinRange = 300.f;

	UPROPERTY(EditDefaultsOnly, Category = "Pounce", meta = (ClampMin = "0"))
	float MaxRange = 900.f;

	UPROPERTY(EditDefaultsOnly, Category = "Pounce", meta = (ClampMin = "0.01"))
	float CrouchTime = 0.6f;

	UPROPERTY(EditDefaultsOnly, Category = "Pounce", meta = (ClampMin = "0.01"))
	float LeapTime = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Pounce", meta = (ClampMin = "0"))
	float Radius = 200.f;

	UPROPERTY(EditDefaultsOnly, Category = "Pounce", meta = (ClampMin = "0"))
	float Damage = 25.f;

	// Standing still after landing, while the material eases out of the landing pose
	UPROPERTY(EditDefaultsOnly, Category = "Pounce", meta = (ClampMin = "0.01"))
	float RecoverTime = 0.3f;

	// The leap clears anything shorter than this (logs, boulders). Anything taller (pillars, trees, the jungle wall)
	// stops it: it lands in front instead. Set just above the tallest obstacle it should jump.
	UPROPERTY(EditDefaultsOnly, Category = "Pounce", meta = (ClampMin = "0"))
	float LeapClearHeight = 90.f;

	// The player is behind cover, so close that there's no real leap (the Jaguar circles the other way)
	FOnPounceBlocked OnBlocked;

	virtual bool IsInProgress() const override { return State != EPounceState::Idle; }
	virtual void UpdateInProgress(float DeltaTime) override;
	virtual bool PausesWhenFrozen() const override { return State != EPounceState::Leap; }
	virtual bool BlocksContactDamage() const override { return State == EPounceState::Leap; }
	virtual void Cancel() override;

	void SetSFX(const FBossPounceSounds& Sounds);

protected:
	virtual void BeginPlay() override;
	virtual bool StartAttack() override;

private:
	enum class EPounceState : uint8
	{
		Idle,
		Crouch,  // the ring is down, the landing spot is locked
		Leap,    // committed: always finishes
		Recover  // just landed
	};

	EPounceState State = EPounceState::Idle;
	float StateElapsed = 0.f;
	FVector LeapStart = FVector::ZeroVector;
	FVector LeapEnd = FVector::ZeroVector; // capsule center at the landing spot

	TObjectPtr<USoundBase> SFX_PrePounce;
	TArray<TObjectPtr<USoundBase>> SFX_Pounce, SFX_Thud;
	uint64 SoundID_PrePounce;

	void StartLeap();
	void UpdateLeap();
	void Land();

	// The landing point nearest Target, along the line back to Start, with room for the capsule
	bool FindLandingSpot(const FVector& Start, const FVector& Target, FVector& OutCenter) const;

	// Shortens a leap that would pass through something taller than LeapClearHeight
	void ClipLeapToObstacles(const FVector& Start, FVector& InOutTarget) const;
};

/**
 * Call the Pack (Jaguar Alpha, Gaia): Jungle Cats appear around the boss, run to places on a circle around
 * the player, circle, then lunge together. Released to a normal chase when the boss's fight ends.
 */
UCLASS(ClassGroup = (Boss), meta = (BlueprintSpawnableComponent))
class SURVIVALUNLEASHED_API UBossCallPack : public UBossAttack
{
	GENERATED_BODY()

public:
	UBossCallPack();

	UPROPERTY(EditDefaultsOnly, Category = "Pack")
	TSubclassOf<AJungleCat> CatClass;

	UPROPERTY(EditDefaultsOnly, Category = "Pack", meta = (ClampMin = "1"))
	int32 PackSize = 4;

	// Cats appear this far from the boss, then run to their places around the player
	UPROPERTY(EditDefaultsOnly, Category = "Pack", meta = (ClampMin = "0"))
	float SpawnRadius = 300.f;

	// Time for the cats to reach the circle, then time spent circling before the shared lunge
	UPROPERTY(EditDefaultsOnly, Category = "Pack", meta = (ClampMin = "0"))
	float GatherTime = 1.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Pack", meta = (ClampMin = "0"))
	float CircleTime = 3.f;

	// Cats made up front, only if the pool has none yet (shared by every boss that calls a pack)
	UPROPERTY(EditDefaultsOnly, Category = "Pack", meta = (ClampMin = "0"))
	int32 Prewarm = 8;

protected:
	virtual void BeginPlay() override;
	virtual bool StartAttack() override;
	virtual void OnFightStarted() override { Pack.Reset(); }
	virtual void OnFightEnded() override { ReleasePack(); }

private:
	// The cats from the latest call
	TArray<TWeakObjectPtr<AJungleCat>> Pack;

	void ReleasePack();
};
