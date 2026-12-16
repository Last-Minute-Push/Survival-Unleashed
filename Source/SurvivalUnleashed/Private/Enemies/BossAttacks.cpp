// Fill out your copyright notice in the Description page of Project Settings.

#include "Enemies/BossAttacks.h"
#include "Enemies/BossBase.h"
#include "Enemies/JungleCat.h"
#include "Enemies/RootWall.h"
#include "Enemies/SpawnDirector.h"
#include "Framework/ObjectPoolSubsystem.h"
#include "Framework/SUCollision.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Audio/Interfaces/AudioManagerInterface.h"
#include "Engine/World.h"

// ================================================================ Ground Slam

UBossGroundSlam::UBossGroundSlam()
{
	Interval = 6.f;
	Priority = 2;
}

void UBossGroundSlam::BeginPlay()
{
	Super::BeginPlay();

	// Follows the boss, which stands still while it telegraphs. Deep enough to reach the ground from the capsule's center.
	const ABossBase* Boss = GetBoss();
	const float Depth = (Boss && Boss->GetCapsule() ? Boss->GetCapsule()->GetScaledCapsuleHalfHeight() : 200.f) + 100.f;
	CreateTelegraph(Radius, Depth, true);
}

bool UBossGroundSlam::StartAttack()
{
	if (TelegraphTime <= 0.f)
	{
		Resolve();
		return true;
	}
	WindupRemaining = TelegraphTime;
	ShowTelegraph(0.f);
	return true;
}

void UBossGroundSlam::UpdateInProgress(float DeltaTime)
{
	WindupRemaining -= DeltaTime;
	if (WindupRemaining <= 0.f)
	{
		Resolve();
		return;
	}
	ShowTelegraph(1.f - WindupRemaining / TelegraphTime);
	SetPose(GetWindupPose());
}

void UBossGroundSlam::TickIdle(float DeltaTime)
{
	// Eases the arms back from the impact pose to rest
	if (RecoverRemaining <= 0.f)
	{
		return;
	}
	RecoverRemaining = FMath::Max(0.f, RecoverRemaining - DeltaTime);
	const float Alpha = 1.f - RecoverRemaining / RecoverTime;
	SetPose(FMath::Lerp(ImpactPose, 0.f, FMath::InterpEaseOut(0.f, 1.f, Alpha, 2.f)));
}

void UBossGroundSlam::Cancel()
{
	WindupRemaining = 0.f;
	RecoverRemaining = 0.f;
	HideTelegraph();
	SetPose(0.f);
}

void UBossGroundSlam::Resolve()
{
	WindupRemaining = 0.f;
	HideTelegraph();

	// Arms snap down past rest on impact, then TickIdle eases them back
	SetPose(ImpactPose);
	RecoverRemaining = RecoverTime;

	ABossBase* Boss = GetBoss();
	ACharacter* Player = Cast<ACharacter>(GetPlayer());
	if (!Boss || !Player)
	{
		return;
	}

	FVector Away = Player->GetActorLocation() - Boss->GetActorLocation();
	Away.Z = 0.f;
	if (Away.SizeSquared() > FMath::Square(Radius))
	{
		return; // dodged
	}

	// Same path as contact damage, so Defense, Evasion and Thorns all apply
	UGameplayStatics::ApplyDamage(Player, Damage, nullptr, Boss, nullptr);

	const FVector Direction = Away.IsNearlyZero() ? Boss->GetActorForwardVector() : Away.GetSafeNormal();
	Player->LaunchCharacter(Direction * LaunchSpeed + FVector(0.f, 0.f, LaunchZ), true, true);
}

float UBossGroundSlam::GetWindupPose() const
{
	const float Elapsed = TelegraphTime - WindupRemaining;
	const float Strike = FMath::Min(StrikeTime, TelegraphTime * 0.5f);
	const float RaiseEnd = TelegraphTime - Strike;

	// Rising: fast at first, slowing near the top
	if (Elapsed < RaiseEnd || Strike <= 0.f)
	{
		return FMath::InterpEaseOut(0.f, 1.f, FMath::Clamp(Elapsed / RaiseEnd, 0.f, 1.f), 2.f);
	}

	// Striking: accelerates down so the hands are moving fastest when they land
	const float Alpha = FMath::Clamp((Elapsed - RaiseEnd) / Strike, 0.f, 1.f);
	return 1.f - FMath::InterpEaseIn(0.f, 1.f, Alpha, 2.f);
}

// ================================================================ Root Walls

UBossRootWalls::UBossRootWalls()
{
	Interval = 20.f;
	Priority = 0; // the rarest, and it shapes the next few seconds
}

void UBossRootWalls::BeginPlay()
{
	Super::BeginPlay();

	// Pooled bosses run BeginPlay once; one set of walls covers the run, shared by every boss that raises them
	UObjectPoolSubsystem* Pool = GetWorld()->GetSubsystem<UObjectPoolSubsystem>();
	if (Pool && RootWallClass)
	{
		const int32 Missing = Count - Pool->GetInactiveCount(RootWallClass);
		if (Missing > 0)
		{
			Pool->Prewarm(RootWallClass, Missing);
		}
	}
}

bool UBossRootWalls::StartAttack()
{
	ABossBase* Boss = GetBoss();
	UObjectPoolSubsystem* Pool = GetWorld()->GetSubsystem<UObjectPoolSubsystem>();
	const APawn* Player = GetPlayer();
	if (!Boss || !Pool || !Player || !RootWallClass)
	{
		return true; // nothing to do, but it counts as used so it doesn't retry every frame
	}

	const float HalfHeight = RootWallClass->GetDefaultObject<ARootWall>()->GetHalfHeight();
	const FVector Center = Player->GetActorLocation();

	// A square around the player at a random rotation. Each wall is shorter than the square's side,
	// so the corners stay open as escape gaps.
	const float BaseYaw = FMath::FRandRange(0.f, 360.f);
	for (int32 i = 0; i < Count; ++i)
	{
		const float Yaw = BaseYaw + 360.f * i / Count;
		const FVector Out = FRotator(0.f, Yaw, 0.f).Vector();

		FVector Ground;
		if (!Boss->FindGround(Center + Out * Distance, false, Ground))
		{
			continue; // off the edge of the map
		}

		// The wall's length (local X) runs across the line to the player
		const FTransform WallTransform(FRotator(0.f, Yaw + 90.f, 0.f), Ground + FVector(0.f, 0.f, HalfHeight));
		if (ARootWall* Wall = Pool->AcquireAs<ARootWall>(RootWallClass, WallTransform))
		{
			Wall->PushOutEnemies();
		}
	}
	return true;
}

// ================================================================ Summon

UBossSummonRing::UBossSummonRing()
{
	Interval = 15.f;
	Priority = 1;
}

void UBossSummonRing::BeginPlay()
{
	Super::BeginPlay();

	UObjectPoolSubsystem* Pool = GetWorld()->GetSubsystem<UObjectPoolSubsystem>();
	if (Pool && SummonClass && Prewarm > 0)
	{
		const int32 Missing = Prewarm - Pool->GetInactiveCount(SummonClass);
		if (Missing > 0)
		{
			Pool->Prewarm(SummonClass, Missing);
		}
	}
}

bool UBossSummonRing::StartAttack()
{
	ABossBase* Boss = GetBoss();
	ASpawnDirector* Director = Boss ? Boss->GetSpawnDirector() : nullptr;
	const APawn* Player = GetPlayer();
	if (!Director || !Player || !SummonClass)
	{
		return true;
	}

	int32 ToSpawn = Count;
	if (Cap > 0)
	{
		Prune();
		ToSpawn = FMath::Min(Count, Cap - Tracked.Num());
		if (ToSpawn <= 0)
		{
			return true; // at the cap: wait a full interval
		}
	}

	// Evenly around the boss, starting at a random angle; spots inside obstacles are skipped
	const FVector PlayerLocation = Player->GetActorLocation();
	const float StartAngle = FMath::FRandRange(0.f, UE_TWO_PI);
	for (int32 i = 0; i < ToSpawn; ++i)
	{
		const float Angle = StartAngle + UE_TWO_PI * i / ToSpawn;
		const FVector Point = Boss->GetActorLocation() + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * Radius;

		FVector Ground;
		if (!Boss->FindGround(Point, true, Ground))
		{
			continue;
		}

		AEnemyBase* Summon = Director->SpawnEnemy(SummonClass, Ground, PlayerLocation);
		if (Summon && Cap > 0)
		{
			Summon->OnDied.AddUniqueDynamic(this, &UBossSummonRing::HandleSummonDied);
			Tracked.Add(Summon);
		}
	}
	return true;
}

void UBossSummonRing::HandleSummonDied(AEnemyBase* Summon)
{
	// Unbound, so this pooled enemy doesn't report back in a later life as an ordinary enemy
	if (Summon)
	{
		Summon->OnDied.RemoveDynamic(this, &UBossSummonRing::HandleSummonDied);
	}
	Tracked.Remove(Summon);
}

void UBossSummonRing::Prune()
{
	// A summon put back in the pool without dying (hidden) no longer counts toward the cap
	Tracked.RemoveAll([this](const TWeakObjectPtr<AEnemyBase>& Weak)
	{
		AEnemyBase* Summon = Weak.Get();
		if (!Summon || Summon->IsDead() || Summon->IsHidden())
		{
			if (Summon)
			{
				Summon->OnDied.RemoveDynamic(this, &UBossSummonRing::HandleSummonDied);
			}
			return true;
		}
		return false;
	});
}

void UBossSummonRing::Forget()
{
	// They keep fighting as normal enemies; the boss just stops counting them
	for (const TWeakObjectPtr<AEnemyBase>& Weak : Tracked)
	{
		if (AEnemyBase* Summon = Weak.Get())
		{
			Summon->OnDied.RemoveDynamic(this, &UBossSummonRing::HandleSummonDied);
		}
	}
	Tracked.Reset();
}

// ================================================================ Pounce

UBossPounce::UBossPounce()
{
	Interval = 3.f;
	Priority = 2;
}

void UBossPounce::BeginPlay()
{
	Super::BeginPlay();

	// Stays where it's placed (the landing spot) while the boss moves
	CreateTelegraph(Radius, 150.f, false);
}

bool UBossPounce::StartAttack()
{
	ABossBase* Boss = GetBoss();
	const APawn* Player = GetPlayer();
	if (!Boss || !Player || !Boss->GetCapsule())
	{
		return false;
	}

	const FVector Start = Boss->GetActorLocation();
	const FVector Target = Player->GetActorLocation();
	const float Distance = FVector::Dist2D(Start, Target);
	if (Distance < MinRange || Distance > MaxRange)
	{
		return false; // out of range: try again next frame
	}

	// Locked now: the ring shows exactly where it will land, and the player has the crouch to get out
	FVector LeapTarget(Target.X, Target.Y, Start.Z);
	ClipLeapToObstacles(Start, LeapTarget);

	// Blocked so close that there's no real leap left (the player is behind cover)
	if (FVector::Dist2D(Start, LeapTarget) < MinRange * 0.5f)
	{
		SetCooldown(1.f);
		OnBlocked.Broadcast();
		return false;
	}

	if (!FindLandingSpot(Start, LeapTarget, LeapEnd))
	{
		SetCooldown(1.f); // nowhere clear to land; look again shortly
		return false;
	}

	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		I->StopOneSound(SoundID_PostPounce);
		SoundID_PrePounce = I->PlaySound(I->GetLibrary()->SFX_JaguarPrePounce, FAudioLocationInfo(Boss->GetCapsule()));
	}

	State = EPounceState::Crouch;
	StateElapsed = 0.f;
	PlaceTelegraph(LeapEnd - FVector(0.f, 0.f, Boss->GetCapsule()->GetScaledCapsuleHalfHeight()));
	ShowTelegraph(0.f);
	return true;
}

void UBossPounce::PostPounceSound()
{
	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		SoundID_PrePounce = I->PlaySound(I->GetLibrary()->SFX_JaguarPostPounce, FAudioLocationInfo(GetBoss() ? GetBoss()->GetCapsule() : nullptr));
	}
}

void UBossPounce::UpdateInProgress(float DeltaTime)
{
	ABossBase* Boss = GetBoss();
	if (!Boss)
	{
		return;
	}

	StateElapsed += DeltaTime;
	switch (State)
	{
	case EPounceState::Crouch:
	{
		const float Alpha = FMath::Clamp(StateElapsed / CrouchTime, 0.f, 1.f);
		SetPose(0.5f * FMath::InterpEaseOut(0.f, 1.f, Alpha, 2.f));
		ShowTelegraph(Alpha);
		Boss->TurnTowards(LeapEnd, DeltaTime);
		if (Alpha >= 1.f)
		{
			StartLeap();
		}
		break;
	}

	case EPounceState::Leap:
		UpdateLeap();
		break;

	case EPounceState::Recover:
	{
		// From the landing pose (-1) back to standing (0)
		const float Alpha = FMath::Clamp(StateElapsed / RecoverTime, 0.f, 1.f);
		SetPose(-1.f + FMath::InterpEaseOut(0.f, 1.f, Alpha, 2.f));
		if (Alpha >= 1.f)
		{
			State = EPounceState::Idle;
			PostPounceSound();
			SetPose(0.f);
		}
		break;
	}

	default:
		break;
	}
}

void UBossPounce::Cancel()
{
	// Mid-leap it simply stops where it is: it's on the ground the whole way
	State = EPounceState::Idle;
	StateElapsed = 0.f;
	HideTelegraph();
	SetPose(0.f);
}

void UBossPounce::StartLeap()
{
	State = EPounceState::Leap;
	StateElapsed = 0.f;
	LeapStart = GetBoss()->GetActorLocation();
	ShowTelegraph(1.f); // the ring stays up, full, until the landing

	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		I->StopOneSound(SoundID_PrePounce);
		I->PlaySound(I->GetRandomSound(I->GetLibrary()->SFX_JaguarPounce), FAudioLocationInfo(GetBoss() ? GetBoss()->GetCapsule() : nullptr));
	}
}

void UBossPounce::UpdateLeap()
{
	ABossBase* Boss = GetBoss();
	const float Alpha = FMath::Clamp(StateElapsed / LeapTime, 0.f, 1.f);

	// Along the ground, no sweep: it's jumping over whatever is in the way. The material draws the arc.
	Boss->SetActorLocation(FMath::Lerp(LeapStart, LeapEnd, Alpha));
	SetPose(0.5f + 0.5f * Alpha);

	const FVector Direction = (LeapEnd - LeapStart).GetSafeNormal2D();
	if (!Direction.IsNearlyZero())
	{
		Boss->SetActorRotation(FRotator(0.f, Direction.Rotation().Yaw, 0.f));
	}

	if (Alpha >= 1.f)
	{
		Land();
	}
}

void UBossPounce::Land()
{
	ABossBase* Boss = GetBoss();
	Boss->SetActorLocation(LeapEnd);
	HideTelegraph();

	State = EPounceState::Recover;
	StateElapsed = 0.f;
	SetCooldown(Interval); // the interval counts from the landing
	SetPose(-1.f);

	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		I->PlaySound(I->GetLibrary()->SFX_JaguarThud, FAudioLocationInfo(Boss->GetCapsule()));
	}

	APawn* Player = GetPlayer();
	if (!Player)
	{
		return;
	}

	// Same flat-circle check as the other ground attacks: a player who left the ring takes nothing
	const FVector ToPlayer = Player->GetActorLocation() - LeapEnd;
	if (ToPlayer.SizeSquared2D() <= FMath::Square(Radius) && FMath::Abs(ToPlayer.Z) <= 200.f)
	{
		// Same path as contact damage, so Defense, Evasion and Thorns apply
		UGameplayStatics::ApplyDamage(Player, Damage, nullptr, Boss, nullptr);
	}
}

bool UBossPounce::FindLandingSpot(const FVector& Start, const FVector& Target, FVector& OutCenter) const
{
	const ABossBase* Boss = GetBoss();
	const float CapsuleRadius = Boss->GetCapsule()->GetScaledCapsuleRadius();
	const float HalfHeight = Boss->GetCapsule()->GetScaledCapsuleHalfHeight();

	FVector Path = Target - Start;
	Path.Z = 0.f;
	const float Length = Path.Size();
	const FVector Direction = Length > KINDA_SMALL_NUMBER ? Path / Length : Boss->GetActorForwardVector();

	// The target first, then one capsule radius at a time back toward the boss
	const float Step = FMath::Max(CapsuleRadius, 25.f);
	for (float Back = 0.f; Back <= Length; Back += Step)
	{
		FVector Ground;
		if (Boss->FindGround(Start + Direction * (Length - Back), true, Ground, CapsuleRadius + 10.f))
		{
			OutCenter = Ground + FVector(0.f, 0.f, HalfHeight);
			return true;
		}
	}
	return false;
}

void UBossPounce::ClipLeapToObstacles(const FVector& Start, FVector& InOutTarget) const
{
	const ABossBase* Boss = GetBoss();
	const float CapsuleRadius = Boss->GetCapsule()->GetScaledCapsuleRadius();

	// Swept at LeapClearHeight above the ground: short obstacles pass under the probe, tall ones stop it
	const FVector Probe(0.f, 0.f, LeapClearHeight - Boss->GetCapsule()->GetScaledCapsuleHalfHeight());
	FHitResult Hit;
	if (!GetWorld()->SweepSingleByObjectType(Hit, Start + Probe, InOutTarget + Probe, FQuat::Identity,
		FCollisionObjectQueryParams(SUCollision::Obstacle), FCollisionShape::MakeSphere(CapsuleRadius * 0.75f)))
	{
		return;
	}

	// Land a body-width short of it. FindLandingSpot then makes sure there's room there.
	const FVector Direction = (InOutTarget - Start).GetSafeNormal2D();
	const float Clear = FMath::Max(0.f, FVector::Dist2D(Start, Hit.Location) - CapsuleRadius);
	InOutTarget = Start + Direction * Clear;
}

// ================================================================ Call the Pack

UBossCallPack::UBossCallPack()
{
	Interval = 20.f;
	Priority = 0; // the rarer of the Jaguar's two
}

void UBossCallPack::BeginPlay()
{
	Super::BeginPlay();

	// Every pooled boss with a pack runs this, so only the first one fills the cat pool
	UObjectPoolSubsystem* Pool = GetWorld()->GetSubsystem<UObjectPoolSubsystem>();
	if (Pool && CatClass && Pool->GetInactiveCount(CatClass) == 0)
	{
		Pool->Prewarm(CatClass, Prewarm);
	}
}

bool UBossCallPack::StartAttack()
{
	ABossBase* Boss = GetBoss();
	ASpawnDirector* Director = Boss ? Boss->GetSpawnDirector() : nullptr;
	const APawn* Player = GetPlayer();
	if (!Director || !Player || !CatClass)
	{
		return true;
	}

	const FVector BossLocation = Boss->GetActorLocation();
	const FVector PlayerLocation = Player->GetActorLocation();
	const float LungeTime = GetWorld()->GetTimeSeconds() + GatherTime + CircleTime;

	// Places on the circle are spread evenly, starting on the boss's side, so the nearest cats go to the nearest places
	const FVector FromPlayer = BossLocation - PlayerLocation;
	const float BaseAngle = FMath::Atan2(FromPlayer.Y, FromPlayer.X);

	Pack.Reset(); // the last pack lunged long ago (the interval is much longer than the gather and circle)
	for (int32 i = 0; i < PackSize; ++i)
	{
		const float Angle = BaseAngle + UE_TWO_PI * i / PackSize;
		const FVector Point = BossLocation + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * SpawnRadius;

		FVector Ground;
		if (!Boss->FindGround(Point, true, Ground))
		{
			continue;
		}

		if (AJungleCat* Cat = Cast<AJungleCat>(Director->SpawnEnemy(CatClass, Ground, PlayerLocation)))
		{
			Cat->JoinPack(Angle, LungeTime);
			Pack.Add(Cat);
		}
	}

	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		I->PlaySound(I->GetRandomSound(I->GetLibrary()->SFX_CatsYowl));
	}
	return true;
}

void UBossCallPack::ReleasePack()
{
	for (const TWeakObjectPtr<AJungleCat>& Weak : Pack)
	{
		AJungleCat* Cat = Weak.Get();
		if (Cat && !Cat->IsDead())
		{
			Cat->LeavePack();
		}
	}
	Pack.Reset();
}
