// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Enemies/EnemyBase.h"
#include "BossAttack.generated.h"

class ABossBase;
class APawn;
class UDecalComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

/**
 * One boss attack, as a component, so bosses share attacks instead of copying them.
 * ABossBase finds every UBossAttack on itself and runs them:
 *  - each has its own cooldown; when two are ready on the same frame, the lower Priority goes first
 *  - one attack at a time: while one is in progress (a telegraph, a leap), the boss stands still and nothing else starts
 *  - Freeze and Stun pause everything, except an attack that has committed (PausesWhenFrozen() false)
 * Subclasses implement StartAttack, and UpdateInProgress if the attack lasts more than a frame.
 * Doesn't tick on its own: the boss drives it.
 */
UCLASS(Abstract)
class SURVIVALUNLEASHED_API UBossAttack : public UActorComponent
{
	GENERATED_BODY()

public:
	UBossAttack();

	// ---- Settings (public so a boss's constructor can set its own defaults)

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0.1"))
	float Interval = 5.f;

	// The first use comes this long after the fight starts, or after the attack is switched on. Below 0: one full Interval.
	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	float FirstDelay = -1.f;

	// When two attacks are ready on the same frame, the lower number goes first
	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	int32 Priority = 0;

	// Custom Primitive Data slot this attack sends its pose to. Bosses with several posed attacks give each its own slot.
	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	int32 PoseSlot = EnemyMaterialData::AttackPose;

	// A deferred decal for attacks that telegraph on the ground: a ring with a scalar "Progress" (0 to 1).
	// Attacks without a ring ignore it.
	UPROPERTY(EditDefaultsOnly, Category = "Attack|Telegraph")
	TObjectPtr<UMaterialInterface> TelegraphMaterial;

	// ---- Called by ABossBase

	void StartFight();
	void EndFight();
	void AdvanceCooldown(float DeltaTime);
	bool IsReady() const { return bEnabled && Cooldown <= 0.f; }

	// False if it can't start right now (out of range, nowhere to land): the next attack gets a turn
	bool TryStart();

	// Switched off, it never starts, and one in progress is cancelled. Switched back on, it waits FirstDelay.
	void SetEnabled(bool bInEnabled);
	bool IsEnabled() const { return bEnabled; }

	// A telegraph or action is under way
	virtual bool IsInProgress() const { return false; }
	virtual void UpdateInProgress(float DeltaTime) {}

	// False once the attack has committed, so it finishes even if the boss is frozen (the Pounce's leap)
	virtual bool PausesWhenFrozen() const { return true; }

	// True while the boss shouldn't deal contact damage (mid-leap: the landing is the hit)
	virtual bool BlocksContactDamage() const { return false; }

	// Stops anything in progress and puts the pose and telegraph back. Cooldown is kept.
	virtual void Cancel() {}

protected:
	// Do the attack, or start its telegraph. Return false to try again next frame.
	virtual bool StartAttack() PURE_VIRTUAL(UBossAttack::StartAttack, return false;);

	// Every frame the boss isn't frozen, in progress or not (easing a pose back after an attack)
	virtual void TickIdle(float DeltaTime) {}

	// Pooled bosses are reused: reset state here (cooldown is reset for you)
	virtual void OnFightStarted() { Cancel(); }

	// The boss died or left: clean up anything it left in the world
	virtual void OnFightEnded() { Cancel(); }

	void SetCooldown(float Seconds) { Cooldown = Seconds; }
	ABossBase* GetBoss() const;
	APawn* GetPlayer() const;
	void SetPose(float Value) const;

	// ---- Ground ring telegraph (needs TelegraphMaterial)

	// Call from BeginPlay. Depth is how far down it projects. With bFollowBoss false it stays where PlaceTelegraph puts it.
	void CreateTelegraph(float Radius, float Depth, bool bFollowBoss);
	void PlaceTelegraph(const FVector& Ground);
	void ShowTelegraph(float Progress);
	void HideTelegraph();

private:
	float GetFirstDelay() const { return FirstDelay < 0.f ? Interval : FirstDelay; }

	float Cooldown = 0.f;
	bool bEnabled = true;

	UPROPERTY(Transient)
	TObjectPtr<UDecalComponent> Telegraph;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> TelegraphMaterialInstance;
};
