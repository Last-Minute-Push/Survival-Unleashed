// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Framework/Poolable.h"
#include "EnemyBase.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnEnemyHit, AEnemyBase*, Enemy, float, Damage, AActor*, DamageCauser);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEnemyDied, AEnemyBase*, Enemy);

// Custom Primitive Data slots used by enemy materials
namespace EnemyMaterialData
{
	constexpr int32 AnimPhase = 0;
	constexpr int32 MoveAmount = 1;
	constexpr int32 HitFlash = 2;
	constexpr int32 StatusTint = 3; // slots 3-6: tint RGB + strength (A = 0 means no tint)
	constexpr int32 AttackPose = 7;
	constexpr int32 EliteOutline = 8; // slots 8-11: outline RGB + strength (A = 0 means not an Elite)
	// 12-14 are Gaia's own
	constexpr int32 AnimHold = 15;       // world time the animation stopped at; 0 while it runs
	constexpr int32 AnimTimeOffset = 16; // seconds of animation lost to earlier holds
	constexpr int32 AnimTwitch = 17;     // 1 while Stunned: a small shake around the held pose
}

// An Elite's one modifier. None = a normal enemy.
UENUM(BlueprintType)
enum class EEliteModifier : uint8
{
	None,
	Swift,     // +50% move speed
	Armored,   // takes 50% less damage
	Vampiric   // heals itself by the contact damage it deals
};

UENUM(BlueprintType)
enum class EEnemyStatus : uint8
{
	Burn,
	Freeze,
	Stun,
	Pull,
	Count UMETA(Hidden)
};

class UEnemyData;
class UHordeSubsystem;
class AEXP_PickUp;
class UCapsuleComponent;
class UStaticMeshComponent;
class AFlowField;

UCLASS(Abstract)
class SURVIVALUNLEASHED_API AEnemyBase : public AActor, public IPoolable
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AEnemyBase();

	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) override;

	virtual void OnPoolAcquire_Implementation() override;
	virtual void OnPoolRelease_Implementation() override;

	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual FVector GetVelocity() const override { return CurrentVelocity; }

	UFUNCTION(BlueprintPure, Category = "Enemy")
	UEnemyData* GetEnemyData() const { return EnemyData; }

	UFUNCTION(BlueprintPure, Category = "Enemy")
	float GetCurrentHealth() const { return CurrentHealth; }

	// Full health for this life: EnemyData's MaxHealth with time scaling applied
	float GetMaxHealth() const { return FullHealth; }

	// Adds Amount, up to full health. Returns how much it actually healed (0 if dead or already full).
	// Doesn't report to the boss bar: bosses aren't healed.
	float Heal(float Amount);

	// Damage per contact hit. Subclasses can change it with their state (the Boar's charge uses 0 and rams instead).
	virtual float GetContactDamage() const;

	// EnemyData's MoveSpeed, +50% for a Swift Elite
	float GetMoveSpeed() const;

	// ---- Elites
	// Turns this enemy into an Elite with one modifier: 3x health, 5x XP, a 50% Healing Fruit chance, 1.3x scale,
	// a glowing outline, and no tornado pull. Call right after ApplyDifficulty (the Spawn Director does).
	// Going back to the pool undoes all of it.
	void MakeElite(EEliteModifier Modifier);

	bool IsElite() const { return EliteModifier != EEliteModifier::None; }
	EEliteModifier GetEliteModifier() const { return EliteModifier; }

	// EnemyData's HealthDropChance, raised to 50% for an Elite
	float GetHealthDropChance() const;

	UFUNCTION(BlueprintPure, Category = "Boss")
	virtual bool IsFinalBoss() const { return false; }

	UFUNCTION(BlueprintPure, Category = "Enemy")
	bool IsDead() const { return bIsDead; }

	// Whether weapons and horde queries should consider this enemy at all 
	virtual bool IsTargetable() const { return !bIsDead; }

	// Where drops should appear: near the ground under this enemy, however tall its capsule is
	FVector GetLootLocation() const;

	// False when the enemy died on its own: no kill credit, no gem, no health drop.
	// Valid while OnDied is broadcasting.
	bool WasKilledByPlayer() const { return bKilledByPlayer; }

	// Magnitude: damage per 0.5 s for Burn/Freeze, pull speed for Pull, unused for Stun.
	// Reapplying refreshes the duration. It never stacks.
	UFUNCTION(BlueprintCallable, Category = "Enemy|Status")
	void ApplyStatus(EEnemyStatus Status, float Duration, float Magnitude, AActor* Source = nullptr,
		FVector PullCenter = FVector::ZeroVector);

	UFUNCTION(BlueprintPure, Category = "Enemy|Status")
	bool IsStatusActive(EEnemyStatus Status) const;

	UFUNCTION(BlueprintCallable, Category = "Enemy|Material")
	void SetMaterialData(int32 Index, float Value);

	// Scales this enemy for the current run time. Call right after acquiring it from the pool.
	void ApplyDifficulty(float InHealthMultiplier, float InDamageMultiplier);

	// Pushes this enemy away from SourceLocation by Distance, reduced by KnockbackResistance
	UFUNCTION(BlueprintCallable, Category = "Enemy|Combat")
	void ApplyKnockback(const FVector& SourceLocation, float Distance);

	UPROPERTY(BlueprintAssignable, Category = "Enemy|Events")
	FOnEnemyHit OnHit;

	UPROPERTY(BlueprintAssignable, Category = "Enemy|Events")
	FOnEnemyDied OnDied;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UCapsuleComponent> Capsule;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy")
	TObjectPtr<UEnemyData> EnemyData;

	float KnockbackResistance;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Movement", meta = (ClampMin = "0"))
	float StopDistance = 50.f;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Movement", meta = (ClampMin = "0"))
	float TurnSpeed = 10.f;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Animation", meta = (ClampMin = "0"))
	float MoveAmountInterpSpeed = 5.f;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|HitFlash")
	float HitFlashDuration = 0.1f;

	// Returns the desired movement direction for the enemy
	virtual FVector GetDesiredDirection() const;

	FVector ComputeSeparation() const;

	// For subclasses that need their own neighbor queries (flocking)
	UHordeSubsystem* GetHorde() const { return Horde; }

	// Death: broadcasts OnDied and returns this enemy to the pool. bKilledByPlayer = false for deaths the player
	// didn't cause: no loot, and listeners can skip kill credit via WasKilledByPlayer.
	void Die(bool bInKilledByPlayer = true);

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Steering", meta = (ClampMin = "0"))
	float SeekWeight = 1.f;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Steering", meta = (ClampMin = "0"))
	float SeparationWeight = 1.5f;

	// Roughly 2x the capsule radius works well
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Steering", meta = (ClampMin = "1"))
	float SeparationRadius = 100.f;

	// Push priority: lighter enemies get out of the way of heavier ones
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Steering", meta = (ClampMin = "0.1"))
	float Mass = 1.f;

	// How long an enemy pushes into an obstacle without getting anywhere before it picks a side to go around
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Steering", meta = (ClampMin = "0"))
	float StuckTimeBeforeDetour = 0.3f;

	// A detour gives up after this long, and the enemy steers normally again
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Steering", meta = (ClampMin = "0.1"))
	float MaxDetourTime = 3.f;

	// Status tints: RGB is the color, A is how much it replaces the base color
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Status")
	FLinearColor BurnTint = FLinearColor(1.f, 0.35f, 0.f, 0.6f);

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Status")
	FLinearColor FreezeTint = FLinearColor(0.55f, 0.85f, 1.f, 0.7f);

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Status")
	FLinearColor StunTint = FLinearColor(1.f, 0.9f, 0.2f, 0.5f);

	// Dropped on death, carrying EnemyData->ExperienceValue
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Loot")
	TSubclassOf<AEXP_PickUp> ExperiencePickupClass;

	UPROPERTY(EditDefaultsOnly, Category = "Enemy|HurtAudioConcurrency")
	USoundConcurrency* ConcurrencySetup;
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|DeathParticles")
	class UNiagaraSystem* NiagaraDeathComponent;

private:
	struct FStatusState
	{
		float TimeRemaining = 0.f;
		float Magnitude = 0.f;
		float TickAccumulator = 0.f;
		FVector PullCenter = FVector::ZeroVector;
		TWeakObjectPtr<AActor> Causer;
		TWeakObjectPtr<AController> Instigator;
	};

	// Going around a long obstacle: heads for a point just past its nearer end, and never switches sides on the way
	struct FObstacleDetour
	{
		bool bActive = false;
		FVector Point = FVector::ZeroVector;
		float TimeRemaining = 0.f;
	};
	FObstacleDetour Detour;
	float StuckTime = 0.f;

	void UpdateStuck(const FVector& Desired, const FVector& Moved, const FHitResult& ObstacleHit, float DeltaTime);
	void StartDetour(const FHitResult& ObstacleHit);

	// The direction to move while detouring. Ends the detour (and returns Desired) once it's no longer needed.
	FVector GetDetourDirection(const FVector& Desired, float DeltaTime);

	void DrawDebugDetour() const;

	static constexpr float StatusTickInterval = 0.5f;
	FStatusState Statuses[static_cast<int32>(EEnemyStatus::Count)];
	int32 LastTintStatus = INDEX_NONE; // whose tint is on the material right now

	void SetMaterialColor(int32 Index, const FLinearColor& Value);

	void UpdateStatuses(float DeltaTime);
	void ClearStatuses();
	void RefreshStatusTint();
	bool IsDisabled() const { return IsStatusActive(EEnemyStatus::Freeze) || IsStatusActive(EEnemyStatus::Stun); }

	// Freeze and Stun hold the WPO animation still; Stun adds a twitch. Sends to the material only when something changes.
	void RefreshAnimHold();
	float AnimHoldStart = 0.f;  // world time the hold began; 0 while animating
	float AnimTimeLost = 0.f;   // seconds of animation lost to holds so far, so it resumes where it stopped
	bool bAnimTwitching = false;


	// Largest SeparationRadius of any enemy that has begun play; widens neighbor searches
	// so small enemies can find big ones. Shared by all enemies and only ever grows.
	static float LargestSeparationRadius;

	float CurrentHealth = 0.f;
	float FullHealth = 0.f;
	EEliteModifier EliteModifier = EEliteModifier::None;
	FVector BaseScale = FVector::OneVector; // the scale it was spawned with, before any Elite scaling
	float DamageMultiplier = 1.f;
	bool bIsDead = false;
	bool bKilledByPlayer = true;
	FVector CurrentVelocity = FVector::ZeroVector;
	FTimerHandle ContactDamageHandle;
	FTimerHandle HitFlashDurationHandle;

	FVector KnockbackVelocity = FVector::ZeroVector;
	float KnockbackTimeRemaining = 0.f;

	UPROPERTY(Transient)
	TArray<UMeshComponent*> MeshComponents;

	UPROPERTY(Transient)
	UHordeSubsystem* Horde;

	// Found once at BeginPlay. Without one in the level, enemies seek in a straight line as before.
	TWeakObjectPtr<AFlowField> FlowField;

	// Reused every frame to avoid allocating a new array per enemy per frame
	mutable TArray<const AEnemyBase*> NeighborScratch;

	float MoveAmount = 0.f;
	float LastSentMoveAmount = 0.f;

	// Flashes the enemy for a short period of time
	void EnemyFlash();
	void RevertFlash();

	void UpdateMoveAmount(float DeltaTime);

	void DrawDebugSeparation() const;

	// Moves the enemy along its current knockback
	void UpdateKnockback(float DeltaTime);

	// Resets the enemy's state to its initial values
	void ResetState();

	// Revert to a normal enemy
	void ClearElite();

	// Deals contact damage to the player
	void DealContactDamage();

	// Spawns this enemy's drops at its location
	void DropLoot();

	// Handles the capsule's begin overlap event
	UFUNCTION()
	void OnCapsuleBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	// Handles the capsule's end overlap event
	UFUNCTION()
	void OnCapsuleEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	// Swept move that slides the leftover distance along whatever it hits (pillars, walls), staying flat.
	// If the first thing it hits is an Obstacle, that hit goes in OutObstacleHit.
	void MoveWithSlide(const FVector& Delta, FHitResult* OutObstacleHit = nullptr);
};
