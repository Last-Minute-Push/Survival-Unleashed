
// Fill out your copyright notice in the Description page of Project Settings.


#include "Enemies/SpawnDirector.h"
#include "Enemies/SpawnTimeline.h"
#include "Framework/ObjectPoolSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Engine/OverlapResult.h"
#include "DrawDebugHelpers.h"
#include "Components/CapsuleComponent.h"
#include "Engine/DamageEvents.h"
#include "Debug/SUDebug.h"
#include "Enemies/EnemyData.h"
#include "HAL/IConsoleManager.h"
#include "Framework/SUCollision.h"
#include "Enemies/BossBase.h"
#include "Enemies/BossEventSubsystem.h"
#include "Framework/UGM_SUPlayAreaGameMode.h"
#include "Debug/DebugOverlaySubsystem.h"
#include "Framework/UGI_SUGameInstance.h"

DEFINE_LOG_CATEGORY_STATIC(LogSpawnDirector, Log, All);

static TAutoConsoleVariable<bool> CVarForceHealthDrops(
	TEXT("su.ForceHealthDrops"), false,
	TEXT("Every enemy death drops a health pickup"),
	ECVF_Cheat);

#if !UE_BUILD_SHIPPING
static FAutoConsoleCommandWithWorldAndArgs CmdEliteNext(
	TEXT("su.Elite.Next"),
	TEXT("The next enemy the Spawn Director spawns is an Elite. Args: [Swift|Armored|Vampiric] (random if left out)"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			ASpawnDirector* Director = World ? Cast<ASpawnDirector>(UGameplayStatics::GetActorOfClass(World, ASpawnDirector::StaticClass())) : nullptr;
			if (!Director)
			{
				UE_LOG(LogSpawnDirector, Warning, TEXT("su.Elite.Next: no Spawn Director in this world. Run it during play."));
				return;
			}

			EEliteModifier Modifier = static_cast<EEliteModifier>(FMath::RandRange(1, 3));
			if (Args.Num() > 0)
			{
				const FString& Name = Args[0];
				Modifier = Name.Equals(TEXT("Swift"), ESearchCase::IgnoreCase) ? EEliteModifier::Swift
					: Name.Equals(TEXT("Armored"), ESearchCase::IgnoreCase) ? EEliteModifier::Armored
					: Name.Equals(TEXT("Vampiric"), ESearchCase::IgnoreCase) ? EEliteModifier::Vampiric
					: EEliteModifier::None;
				if (Modifier == EEliteModifier::None)
				{
					UE_LOG(LogSpawnDirector, Warning, TEXT("su.Elite.Next: unknown modifier '%s'. Use Swift, Armored or Vampiric."), *Name);
					return;
				}
			}
			Director->ForceNextElite(Modifier);
			UE_LOG(LogSpawnDirector, Log, TEXT("su.Elite.Next: the next spawn is a %s Elite"), *UEnum::GetDisplayValueAsText(Modifier).ToString());
		}));
#endif

// Sets default values
ASpawnDirector::ASpawnDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false; // SpawnTick turns it on while su.DebugAI is set
}

// Called when the game starts or when spawned
void ASpawnDirector::BeginPlay()
{
	Super::BeginPlay();

	GI = Cast<UUGI_SUGameInstance>(GetGameInstance());

	if (UBossEventSubsystem* BossEvents = GetWorld()->GetSubsystem<UBossEventSubsystem>())
	{
		BossEvents->OnBossSpawned.AddUObject(this, &ASpawnDirector::HandleBossSpawned);
		BossEvents->OnBossDied.AddUObject(this, &ASpawnDirector::HandleBossDied);
	}

	if (!EnemyClass && !Timeline)
	{
		UE_LOG(LogSpawnDirector, Warning, TEXT("%s has no Timeline or EnemyClass set"), *GetName());
		return;
	}

	// Spawn the whole pool up front so there are no hitches mid-run
	if (UObjectPoolSubsystem* Pool = GetWorld()->GetSubsystem<UObjectPoolSubsystem>())
	{
		if (Timeline)
		{
			TSet<TSubclassOf<AEnemyBase>> Classes;
			Timeline->GetAllEnemyClasses(Classes);
			for (const TSubclassOf<AEnemyBase>& Class : Classes)
			{
				// Sized from the timeline, so common enemies never run out mid-run and rare ones don't waste memory
				Pool->Prewarm(Class, FMath::Max(1, GetPrewarmCount(Class)));
			}
		}
		else
		{
			Pool->Prewarm(EnemyClass, MaxActiveEnemies);
		}

		if (HealthPickupClass)
		{
			Pool->Prewarm(HealthPickupClass, HealthPickupPrewarm);
		}
	}

	if (bStartOnBeginPlay)
	{
		StartSpawning();
	}

	if (UDebugOverlaySubsystem* Ovl = GetWorld()->GetSubsystem<UDebugOverlaySubsystem>())
	{
		Ovl->AttachToOverlay("General", "Performance and Balance", "Active Enemies",
			FOnOverlayUpdateInt32::CreateUFunction(this, "GetActiveEnemyCount"));


	}

}

void ASpawnDirector::StartSpawning()
{
	if (!EnemyClass && !Timeline)
	{
		return;
	}

	if (!bRunStarted)
	{
		bRunStarted = true;
		RunStartTime = GetWorld()->GetTimeSeconds();

		NextEventTimes.Reset();
		if (Timeline)
		{
			for (const FSpawnEvent& Event : Timeline->Events)
			{
				NextEventTimes.Add(Event.Time);
			}
		}
	}

	GetWorldTimerManager().SetTimer(SpawnTimer, this, &ASpawnDirector::SpawnTick, SpawnInterval, true);
	GetWorldTimerManager().SetTimer(RecycleTimer, this, &ASpawnDirector::RecycleCheck, RecycleCheckInterval, true);
}

void ASpawnDirector::StopSpawning()
{
	GetWorldTimerManager().ClearTimer(SpawnTimer);
	GetWorldTimerManager().ClearTimer(RecycleTimer);
}

void ASpawnDirector::SpawnTick()
{
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	UObjectPoolSubsystem* Pool = GetWorld()->GetSubsystem<UObjectPoolSubsystem>();
	if (!Player || !Pool)
	{
		return;
	}

#if ENABLE_DRAW_DEBUG
	// Picks up su.DebugAI changes within one spawn interval
	SetActorTickEnabled(SUDebug::IsAIDebugEnabled());
#endif

	const FVector PlayerLocation = Player->GetActorLocation();

	// Without a timeline this is the original fixed behavior
	int32 Target = MaxActiveEnemies;
	int32 BatchSize = SpawnBatchSize;
	const FSpawnPhase* Phase = nullptr;

	if (Timeline)
	{
		const float RunTime = GetRunTime();
		ProcessEvents(RunTime, PlayerLocation);

		Phase = Timeline->GetPhaseAt(RunTime);
		if (!Phase)
		{
			return; // no phase has started yet
		}
		Target = FMath::Min(Phase->TargetActive, MaxActiveEnemies);
		BatchSize = Phase->BatchSize;
	}

	if (bBossFightActive)
	{
		Target = FMath::FloorToInt(Target * BossFightTargetScale);
	}

	const int32 ToSpawn = FMath::Clamp(Target - ActiveEnemyCount, 0, BatchSize);

	for (int32 i = 0; i < ToSpawn; ++i)
	{
		const TSubclassOf<AEnemyBase> Class = Phase ? USpawnTimeline::PickEnemy(*Phase) : EnemyClass;
		if (!Class)
		{
			continue;
		}
		FVector GroundLocation;
		if (FindSpawnLocation(PlayerLocation, GetSpawnClearance(Class), GroundLocation))
		{
			SpawnFromTimeline(Class, GroundLocation, PlayerLocation);
		}
	}
}

AEnemyBase* ASpawnDirector::SpawnFromTimeline(TSubclassOf<AEnemyBase> Class, const FVector& GroundLocation, const FVector& PlayerLocation)
{
	AEnemyBase* Enemy = SpawnEnemy(Class, GroundLocation, PlayerLocation);
	if (!Enemy || Enemy->IsA<ABossBase>())
	{
		return Enemy; // never a boss
	}

	EEliteModifier Modifier = ForcedElite;
	ForcedElite = EEliteModifier::None;
	if (Modifier == EEliteModifier::None && FMath::FRand() < GetEliteChance())
	{
		Modifier = static_cast<EEliteModifier>(FMath::RandRange(1, 3)); // Swift, Armored or Vampiric, evenly
	}
	Enemy->MakeElite(Modifier); // does nothing for None
	return Enemy;
}

float ASpawnDirector::GetEliteChance() const
{
	const float RunTime = GetRunTime();
	if (RunTime < EliteStartTime)
	{
		return 0.f;
	}
	const float Minutes = (RunTime - EliteStartTime) / 60.f;
	return FMath::Min(EliteChanceAtStart + EliteChancePerMinute * Minutes, EliteChanceMax);
}

AEnemyBase* ASpawnDirector::SpawnEnemy(TSubclassOf<AEnemyBase> Class, const FVector& GroundLocation, const FVector& PlayerLocation)
{
	UObjectPoolSubsystem* Pool = GetWorld()->GetSubsystem<UObjectPoolSubsystem>();
	if (!Pool || !Class)
	{
		return nullptr;
	}

	AEnemyBase* Enemy = Pool->AcquireAs<AEnemyBase>(Class, GetSpawnTransform(Class, GroundLocation, PlayerLocation));
	if (!Enemy)
	{
		return nullptr;
	}

	// Unique: pooled enemies keep their bindings when reused
	Enemy->OnHit.AddUniqueDynamic(this, &ASpawnDirector::HandleEnemyHit);
	Enemy->OnDied.AddUniqueDynamic(this, &ASpawnDirector::HandleEnemyDied);
	++ActiveEnemyCount;
	ActiveEnemies.Add(Enemy);

	if (Timeline && !Enemy->IsA<ABossBase>())
	{
		const float Minutes = GetRunTime() / 60.f;
		if (GI) {
			Enemy->ApplyDifficulty(1.f + (Timeline->HealthScalePerMinute * GI->DiffcultyMultilpier) * Minutes,
				1.f + (Timeline->DamageScalePerMinute * GI->DiffcultyMultilpier) * Minutes);
		}
		else {
			Enemy->ApplyDifficulty(1.f + (Timeline->HealthScalePerMinute ) * Minutes,
				1.f + (Timeline->DamageScalePerMinute ) * Minutes);
		}
	}
	return Enemy;
}

void ASpawnDirector::ProcessEvents(float RunTime, const FVector& PlayerLocation)
{
	// A boss's fight starts on its first Tick, so also block a second boss due in this same call
	bool bBossSpawnedNow = false;

	for (int32 i = 0; i < Timeline->Events.Num() && i < NextEventTimes.Num(); ++i)
	{
		if (RunTime < NextEventTimes[i])
		{
			continue;
		}

		const FSpawnEvent& Event = Timeline->Events[i];
		if (!Event.EnemyClass)
		{
			continue;
		}

		// One boss at a time: a boss that comes due mid-fight stays due until the current one dies
		const bool bIsBoss = Event.EnemyClass->IsChildOf(ABossBase::StaticClass());
		if (bIsBoss && (bBossFightActive || bBossSpawnedNow))
		{
			continue;
		}

		// The whole group shares one ring point. If none is found, try again next tick.
		const float Clearance = GetSpawnClearance(Event.EnemyClass);
		FVector Center;
		if (!FindSpawnLocation(PlayerLocation, Clearance, Center))
		{
			continue;
		}

		NextEventTimes[i] = Event.RepeatInterval > 0.f
			? NextEventTimes[i] + Event.RepeatInterval
			: TNumericLimits<float>::Max(); // one-shot: never again

		for (int32 n = 0; n < Event.Count; ++n)
		{
			const FVector2D Offset = FMath::RandPointInCircle(Event.ClusterRadius);
			FVector MemberLocation = Center + FVector(Offset.X, Offset.Y, 0.f);

			// The center is known to be clear; a member whose offset lands in an obstacle starts there instead
			if (!IsSpawnPointClear(MemberLocation, Clearance))
			{
				MemberLocation = Center;
			}
			SpawnFromTimeline(Event.EnemyClass, MemberLocation, PlayerLocation);
		}
		bBossSpawnedNow |= bIsBoss;
	}
}

float ASpawnDirector::GetRunTime() const
{
	if (const AUGM_SUPlayAreaGameMode* GameMode = GetWorld()->GetAuthGameMode<AUGM_SUPlayAreaGameMode>())
	{
		return GameMode->GetRunTime();
	}
	return bRunStarted ? GetWorld()->GetTimeSeconds() - RunStartTime : 0.f;
}

bool ASpawnDirector::FindSpawnLocation(const FVector& PlayerLocation, float ClearanceRadius, FVector& OutLocation) const
{
	FVector2D Corners[4];
	const bool bHaveView = GetVisibleGround(PlayerLocation, Corners);

	constexpr int32 MaxAttempts = 12; // near a wall, about half the ring is outside the map

	for (int32 Attempt = 0; Attempt < MaxAttempts; ++Attempt)
	{
		const float Angle = FMath::FRandRange(0.f, UE_TWO_PI);
		const FVector2D Dir(FMath::Cos(Angle), FMath::Sin(Angle));

		// Just past where this direction leaves the screen; a plain circle if the view couldn't be measured
		float Distance = FallbackSpawnRadius;
		if (bHaveView)
		{
			const float Exit = GetExitDistance(FVector2D(PlayerLocation), Dir, Corners);
			if (Exit < MAX_flt)
			{
				Distance = Exit + SpawnMargin;
			}
		}
		const FVector Candidate = PlayerLocation + FVector(Dir, 0.f) * Distance;

		// Trace down for ground or the top of an obstacle; points off the edge of the map hit nothing and get retried
		FCollisionObjectQueryParams GroundOrObstacle(ECC_WorldStatic);
		GroundOrObstacle.AddObjectTypesToQuery(SUCollision::Obstacle);
		FHitResult Hit;
		const FVector TraceStart = Candidate + FVector(0.f, 0.f, 1000.f);
		const FVector TraceEnd = Candidate - FVector(0.f, 0.f, 2000.f);

		if (!GetWorld()->LineTraceSingleByObjectType(Hit, TraceStart, TraceEnd, GroundOrObstacle))
		{
			continue;
		}

		// Landed on top of a pillar, tree, log, boulder, or the jungle wall, or the body would clip into one
		const bool bOnObstacle = Hit.GetComponent() && Hit.GetComponent()->GetCollisionObjectType() == SUCollision::Obstacle;
		if (bOnObstacle || !IsSpawnPointClear(Hit.ImpactPoint, ClearanceRadius))
		{
#if ENABLE_DRAW_DEBUG
			if (SUDebug::IsAIDebugEnabled()) DrawDebugSphere(GetWorld(), Hit.ImpactPoint, ClearanceRadius, 8, FColor::Red, false, 2.f);
#endif
			continue;
		}

#if ENABLE_DRAW_DEBUG
		if (SUDebug::IsAIDebugEnabled()) DrawDebugSphere(GetWorld(), Hit.ImpactPoint, ClearanceRadius, 8, FColor::Green, false, 2.f);
#endif
		OutLocation = Hit.ImpactPoint;
		return true;
	}

	return false;
}

bool ASpawnDirector::IsSpawnPointClear(const FVector& GroundLocation, float ClearanceRadius) const
{
	const FVector Center = GroundLocation + FVector(0.f, 0.f, ClearanceRadius);
	return !GetWorld()->OverlapAnyTestByObjectType(Center, FQuat::Identity,
		FCollisionObjectQueryParams(SUCollision::Obstacle), FCollisionShape::MakeSphere(ClearanceRadius));
}

UCapsuleComponent* ASpawnDirector::GetDefaultCapsule(TSubclassOf<AEnemyBase> Class)
{
	// The class defaults' components are never registered, so measure the capsule's own
		// stored size instead of asking the actor for its collision bounds
	return Class ? Cast<UCapsuleComponent>(Class->GetDefaultObject<AEnemyBase>()->GetRootComponent()) : nullptr;
}

float ASpawnDirector::GetSpawnClearance(TSubclassOf<AEnemyBase> Class) const
{
	const UCapsuleComponent* Capsule = GetDefaultCapsule(Class);
	return (Capsule ? Capsule->GetScaledCapsuleRadius() : 0.f) + ClearancePadding;
}

bool ASpawnDirector::GetVisibleGround(const FVector& PlayerLocation, FVector2D(&OutCorners)[4]) const
{
	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	int32 SizeX = 0, SizeY = 0;
	if (!PC)
	{
		return false;
	}

	PC->GetViewportSize(SizeX, SizeY);
	if (SizeX <= 0 || SizeY <= 0)
	{
		return false;
	}

	// In order around the screen, so each corner and the next one form an edge
	const FVector2D ScreenCorners[4] = {
	FVector2D(0, 0), FVector2D(SizeX, 0), FVector2D(SizeX, SizeY), FVector2D(0, SizeY) };

	for (int32 i = 0; i < 4; ++i)
	{
		FVector WorldPos, WorldDir;
		if (!PC->DeprojectScreenPositionToWorld(ScreenCorners[i].X, ScreenCorners[i].Y, WorldPos, WorldDir)
			|| WorldDir.Z >= -KINDA_SMALL_NUMBER)
		{
			return false; // this corner looks at the sky, so there's no ground shape
		}

		// Where this corner's ray hits the ground plane at the player's height
		const float T = (PlayerLocation.Z - WorldPos.Z) / WorldDir.Z;
		OutCorners[i] = FVector2D(WorldPos + WorldDir * T);
	}
	return true;
}

float ASpawnDirector::GetExitDistance(const FVector2D& Origin, const FVector2D& Dir, const FVector2D(&Corners)[4])
{
	// Solve Origin + t*Dir = A + s*(B - A) for each edge; the exit is the nearest t > 0 with s in [0, 1]
	float Best = MAX_flt;
	for (int32 i = 0; i < 4; ++i)
	{
		const FVector2D A = Corners[i];
		const FVector2D Edge = Corners[(i + 1) % 4] - A;

		const float Denom = FVector2D::CrossProduct(Dir, Edge);
		if (FMath::IsNearlyZero(Denom))
		{
			continue; // parallel to this edge
		}

		const FVector2D ToA = A - Origin;
		const float T = FVector2D::CrossProduct(ToA, Edge) / Denom; // distance along Dir
		const float S = FVector2D::CrossProduct(ToA, Dir) / Denom;  // position along the edge

		if (T > 0.f && S >= 0.f && S <= 1.f)
		{
			Best = FMath::Min(Best, T);
		}
	}
	return Best;
}

void ASpawnDirector::HandleEnemyHit(AEnemyBase* Enemy, float Damage, AActor* DamageCauser)
{
	OnAnyEnemyHit.Broadcast(Enemy, Damage, DamageCauser);
}

void ASpawnDirector::HandleEnemyDied(AEnemyBase* Enemy)
{
	if (Enemy && Enemy->WasKilledByPlayer())
	{
		TryDropHealthPickup(Enemy);
	}
	ActiveEnemyCount = FMath::Max(0, ActiveEnemyCount - 1);
	ActiveEnemies.RemoveSingleSwap(Enemy);
	OnAnyEnemyDied.Broadcast(Enemy);
}

void ASpawnDirector::TryDropHealthPickup(const AEnemyBase* Enemy)
{
	const UEnemyData* Data = Enemy ? Enemy->GetEnemyData() : nullptr;
	if (!HealthPickupClass || !Data)
	{
		return;
	}

	const float Chance = CVarForceHealthDrops.GetValueOnGameThread() ? 1.f : Enemy->GetHealthDropChance(); // 50% for Elites
	if (FMath::FRand() >= Chance) // did we win the dice roll?
	{
		return; // we lost so don't drop the item
	}

	UObjectPoolSubsystem* Pool = GetWorld()->GetSubsystem<UObjectPoolSubsystem>();
	if (!Pool)
	{
		return;
	}

	// Off to a random side so it doesn't land on top of the XP gem
	const FVector Offset = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * HealthDropOffset;
	Pool->Acquire(HealthPickupClass, FTransform(FRotator::ZeroRotator, Enemy->GetLootLocation() + Offset));
}

FTransform ASpawnDirector::GetSpawnTransform(TSubclassOf<AEnemyBase> Class, const FVector& GroundLocation, const FVector& PlayerLocation) const
{
	const UCapsuleComponent* Capsule = GetDefaultCapsule(Class);
	const float HalfHeight = Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 0.f;
	const FVector Location = GroundLocation + FVector(0.f, 0.f, HalfHeight + 2.f);
	const FRotator FacePlayer(0.f, (PlayerLocation - Location).Rotation().Yaw, 0.f);
	return FTransform(FacePlayer, Location);
}

void ASpawnDirector::RecycleCheck()
{
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player)
	{
		return;
	}
	const FVector PlayerLocation = Player->GetActorLocation();

	const float Distance = GetRecycleDistance(PlayerLocation);
	const float DistanceSq = Distance * Distance;

	int32 Recycled = 0;
	for (int32 i = ActiveEnemies.Num() - 1; i >= 0 && Recycled < MaxRecyclesPerCheck; --i)
	{
		AEnemyBase* Enemy = ActiveEnemies[i].Get();
		if (!Enemy)
		{
			ActiveEnemies.RemoveAtSwap(i); // destroyed outside the pool (level change)
			continue;
		}
		if (Enemy->IsDead() || FVector::DistSquared2D(Enemy->GetActorLocation(), PlayerLocation) <= DistanceSq)
		{
			continue;
		}

		FVector Ground;
		if (!FindSpawnLocation(PlayerLocation, GetSpawnClearance(Enemy->GetClass()), Ground))
		{
			continue; // no clear spot this time; it gets another chance next check
		}

#if ENABLE_DRAW_DEBUG
		const FVector OldLocation = Enemy->GetActorLocation();
#endif
		// A teleport, not a death: health, statuses, and the active count are all unchanged
		Enemy->SetActorTransform(GetSpawnTransform(Enemy->GetClass(), Ground, PlayerLocation),
			false, nullptr, ETeleportType::TeleportPhysics);
		++Recycled;

#if ENABLE_DRAW_DEBUG
		if (SUDebug::IsAIDebugEnabled()) DrawDebugLine(GetWorld(), OldLocation, Enemy->GetActorLocation(), FColor::Yellow, false, 2.f, 0, 6.f);
#endif
	}
}

int32 ASpawnDirector::SpawnEnemiesNow(TSubclassOf<AEnemyBase> Class, int32 Count)
{
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player || !Class)
	{
		return 0;
	}

	// Same path as normal spawns: on the ring, clear of obstacles, scaled for the run time, and the Elite roll
		// (so su.Elite.Next followed by a cheat spawn gives an Elite right away).
	// Ignores MaxActiveEnemies on purpose so stress tests can go past it.
	const FVector PlayerLocation = Player->GetActorLocation();
	const float Clearance = GetSpawnClearance(Class);
	int32 Spawned = 0;
	for (int32 i = 0; i < Count; ++i)
	{
		FVector Ground;
		if (FindSpawnLocation(PlayerLocation, Clearance, Ground) && SpawnFromTimeline(Class, Ground, PlayerLocation))
		{
			++Spawned;
		}
	}
	return Spawned;
}

int32 ASpawnDirector::KillAllEnemies()
{
	// Copy first: each death removes itself from ActiveEnemies
	const TArray<TWeakObjectPtr<AEnemyBase>> ToKill = ActiveEnemies;
	int32 Killed = 0;
	for (const TWeakObjectPtr<AEnemyBase>& Weak : ToKill)
	{
		AEnemyBase* Enemy = Weak.Get();
		if (Enemy && !Enemy->IsDead())
		{
			int Damage = Enemy->GetCurrentHealth() + 1.f;

			if (Enemy->GetEliteModifier() == EEliteModifier::Armored)
				Damage *= 2;

			// Through TakeDamage, so loot drops and the kill counts
			Enemy->TakeDamage(Damage, FDamageEvent(UDamageType::StaticClass()), nullptr, nullptr);
			++Killed;
		}
	}
	return Killed;
}

void ASpawnDirector::SkipTime(float Seconds)
{
	if (!bRunStarted || Seconds <= 0.f)
	{
		return;
	}

	RunStartTime -= Seconds;
	if (AUGM_SUPlayAreaGameMode* GameMode = GetWorld()->GetAuthGameMode<AUGM_SUPlayAreaGameMode>())
	{
		GameMode->SkipRunTime(Seconds);
	}
	const float Now = GetRunTime();

	// Repeating events jump to their next future time instead of firing once per tick to catch up.
		// One-shot events that were skipped (bosses) stay due and fire on the next tick.
	if (Timeline)
	{
		for (int32 i = 0; i < Timeline->Events.Num() && i < NextEventTimes.Num(); ++i)
		{
			const float Interval = Timeline->Events[i].RepeatInterval;
			if (Interval > 0.f && NextEventTimes[i] < Now)
			{
				NextEventTimes[i] += Interval * FMath::CeilToFloat((Now - NextEventTimes[i]) / Interval);
			}
		}
	}
}

void ASpawnDirector::GetSpawnableClasses(TArray<TSubclassOf<AEnemyBase>>& OutClasses) const
{
	OutClasses.Reset();
	if (Timeline)
	{
		TSet<TSubclassOf<AEnemyBase>> Classes;
		Timeline->GetAllEnemyClasses(Classes);
		OutClasses = Classes.Array();
	}
	if (EnemyClass)
	{
		OutClasses.AddUnique(EnemyClass);
	}
}

float ASpawnDirector::GetRecycleDistance(const FVector& PlayerLocation) const
{
	// Never recycle inside the spawn ring, whatever the window size or camera angle
	float MinDistance = FallbackSpawnRadius;
	FVector2D Corners[4];
	if (GetVisibleGround(PlayerLocation, Corners))
	{
		float FarthestSq = 0.f;
		for (const FVector2D& Corner : Corners)
		{
			FarthestSq = FMath::Max(FarthestSq, FVector2D::DistSquared(Corner, FVector2D(PlayerLocation)));
		}
		MinDistance = FMath::Sqrt(FarthestSq) + SpawnMargin;
	}
	return FMath::Max(RecycleDistance, MinDistance + 500.f);
}

void ASpawnDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

#if ENABLE_DRAW_DEBUG
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player || !SUDebug::IsAIDebugEnabled())
	{
		return;
	}
	const FVector PlayerLocation = Player->GetActorLocation();

	// The visible ground: spawns land just outside this outline
	FVector2D Corners[4];
	if (GetVisibleGround(PlayerLocation, Corners))
	{
		for (int32 i = 0; i < 4; ++i)
		{
			DrawDebugLine(GetWorld(), FVector(Corners[i], PlayerLocation.Z), FVector(Corners[(i + 1) % 4], PlayerLocation.Z),
				FColor::Cyan, false, -1.f, 0, 8.f);
		}
	}

	// Enemies outside this circle get recycled
	DrawDebugCircle(GetWorld(), PlayerLocation, GetRecycleDistance(PlayerLocation), 64, FColor::Magenta, false, -1.f, 0, 6.f,
		FVector(1.f, 0.f, 0.f), FVector(0.f, 1.f, 0.f), false);
#endif
}

void ASpawnDirector::HandleBossSpawned(const FText& BossName, float MaxHealth)
{
	bBossFightActive = true;
}

void ASpawnDirector::HandleBossDied()
{
	bBossFightActive = false;
}

int32 ASpawnDirector::GetPrewarmCount(TSubclassOf<AEnemyBase> Class) const
{
	// Phases: this class's weighted share of each phase's target, at the largest phase
	float Peak = 0.f;
	for (const FSpawnPhase& Phase : Timeline->Phases)
	{
		float Total = 0.f;
		float Mine = 0.f;
		for (const FSpawnEntry& Entry : Phase.Enemies)
		{
			Total += Entry.Weight;
			if (Entry.EnemyClass == Class)
			{
				Mine += Entry.Weight;
			}
		}
		if (Total > 0.f)
		{
			Peak = FMath::Max(Peak, FMath::Min(Phase.TargetActive, MaxActiveEnemies) * Mine / Total);
		}
	}

	// Events: whole groups, two of a repeating one in case the last group is still alive (bosses come out as 1)
	int32 FromEvents = 0;
	for (const FSpawnEvent& Event : Timeline->Events)
	{
		if (Event.EnemyClass == Class)
		{
			FromEvents += Event.Count * (Event.RepeatInterval > 0.f ? 2 : 1);
		}
	}

	// 25% extra for the random mix and boss summons (the Treant's Vine Crawlers come from this pool too)
	return FMath::CeilToInt(Peak * 1.25f) + FromEvents;
}