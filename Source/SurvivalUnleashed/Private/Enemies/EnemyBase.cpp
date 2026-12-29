// Fill out your copyright notice in the Description page of Project Settings.


#include "Enemies/EnemyBase.h"
#include "Enemies/EnemyData.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponentPoolMethodEnum.h"
#include "UI/DamageNumbersUI.h"
#include "Sound/SoundConcurrency.h"
#include "Framework/ObjectPoolSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Enemies/HordeSubsystem.h"
#include "Actor/EXP_PickUp.h"
#include "Debug/SUDebug.h"
#include "DrawDebugHelpers.h"
#include "Framework/UGI_SUGameInstance.h"
#include "Audio/Interfaces/AudioManagerInterface.h"
#include "Framework/SUCollision.h"
#include "Enemies/FlowField.h"
#include "Utility/PlayerStatsComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogEnemy, Log, All);

namespace EliteTuning
{
	constexpr float HealthMultiplier = 3.f;
	constexpr int32 ExperienceMultiplier = 5;
	constexpr float HealthDropChance = 0.5f;
	constexpr float Scale = 1.3f;
	constexpr float SwiftSpeedMultiplier = 1.5f;
	constexpr float ArmoredDamageTaken = 0.5f;

	// Outline colors (A is the glow strength the material multiplies by)
	const FLinearColor SwiftColor(0.f, 0.9f, 1.f, 1.f);          // cyan
	const FLinearColor ArmoredColor(0.62f, 0.68f, 0.75f, 1.f);   // steel grey
	const FLinearColor VampiricColor(0.86f, 0.05f, 0.15f, 1.f);  // crimson
}


float AEnemyBase::LargestSeparationRadius = 0.f;

// Sets default values
AEnemyBase::AEnemyBase()
{
	PrimaryActorTick.bCanEverTick = true;

	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	Capsule->InitCapsuleSize(40.f, 90.f);
	Capsule->SetCollisionProfileName(TEXT("Enemy"));
	Capsule->SetGenerateOverlapEvents(true);
	RootComponent = Capsule;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Capsule);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

}

// Called when the game starts or when spawned
void AEnemyBase::BeginPlay()
{
	Super::BeginPlay();

	if (!EnemyData)
	{
		UE_LOG(LogEnemy, Warning, TEXT("%s has no EnemyData assigned"), *GetName());
	}

	KnockbackResistance = EnemyData->KnockbackResistance;
	Capsule->OnComponentBeginOverlap.AddDynamic(this, &AEnemyBase::OnCapsuleBeginOverlap);
	Capsule->OnComponentEndOverlap.AddDynamic(this, &AEnemyBase::OnCapsuleEndOverlap);

	TInlineComponentArray<UMeshComponent*> Meshes(this);
	MeshComponents.Reset();
	for (UMeshComponent* MeshComp : Meshes)
	{
		MeshComponents.Add(MeshComp);
	}

	Horde = GetWorld()->GetSubsystem<UHordeSubsystem>();
	if (Horde)
	{
		Horde->RegisterEnemy(this);
	}

	BaseScale = GetActorScale3D();

	// Pooled enemies run BeginPlay once, so this is one lookup per enemy for the whole run
	FlowField = Cast<AFlowField>(UGameplayStatics::GetActorOfClass(this, AFlowField::StaticClass()));
	LargestSeparationRadius = FMath::Max(LargestSeparationRadius, SeparationRadius);

	ResetState();
}

void AEnemyBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Horde)
	{
		Horde->UnregisterEnemy(this);
	}

	Super::EndPlay(EndPlayReason);
}

float AEnemyBase::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	//SoundEffect played...
	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		if (I->GetLibrary()->SFX_EnemyHurt) {

			if (ConcurrencySetup) {
				I->PlaySound(I->GetLibrary()->SFX_EnemyHurt, FAudioLocationInfo(), 1.f, ConcurrencySetup);
			}
		}
	}

	if (bIsDead)
	{
		return 0.f;
	}

	float Damage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (EliteModifier == EEliteModifier::Armored)
	{
		Damage *= EliteTuning::ArmoredDamageTaken; // before the hit is reported, so damage numbers show what it took
	}
	if (Damage <= 0.f)
	{
		return 0.f;
	}

	EnemyFlash();
	CurrentHealth -= Damage;
	OnHit.Broadcast(this, Damage, DamageCauser);

	if (CurrentHealth <= 0.f)
	{
		if (NiagaraDeathComponent)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, NiagaraDeathComponent, this->GetActorLocation(), this->GetActorRotation(),
				this->GetActorScale(), true, true, ENCPoolMethod::AutoRelease, true);
		}

		Die();
	}

	return Damage;
}

void AEnemyBase::OnPoolAcquire_Implementation()
{
	ResetState();
}

void AEnemyBase::OnPoolRelease_Implementation()
{
	bIsDead = true;
	GetWorldTimerManager().ClearTimer(ContactDamageHandle);
	ClearElite();
}

void AEnemyBase::ResetState()
{
	bIsDead = false;
	bKilledByPlayer = true;
	FullHealth = EnemyData ? EnemyData->MaxHealth : 1.f;
	CurrentHealth = FullHealth;
	DamageMultiplier = 1.f;
	CurrentVelocity = FVector::ZeroVector;
	KnockbackVelocity = FVector::ZeroVector;
	KnockbackTimeRemaining = 0.f;

	MoveAmount = 0.f;
	LastSentMoveAmount = 0.f;
	SetMaterialData(EnemyMaterialData::AnimPhase, FMath::FRandRange(0.f, UE_TWO_PI));
	SetMaterialData(EnemyMaterialData::MoveAmount, 0.f);
	SetMaterialData(EnemyMaterialData::HitFlash, 0.f);
	ClearStatuses();

	GetWorldTimerManager().ClearTimer(ContactDamageHandle);
	Detour = FObstacleDetour();
	StuckTime = 0.f;
}

void AEnemyBase::Die(bool bInKilledByPlayer)
{
	bIsDead = true;
	bKilledByPlayer = bInKilledByPlayer;
	GetWorldTimerManager().ClearTimer(ContactDamageHandle);

	// Broadcast before releasing so listeners can still read location and data
	OnDied.Broadcast(this);
	if (bKilledByPlayer)
	{
		DropLoot();
	}

	if (UObjectPoolSubsystem* Pool = GetWorld()->GetSubsystem<UObjectPoolSubsystem>())
	{
		Pool->Release(this);
	}
}

void AEnemyBase::DealContactDamage()
{
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (bIsDead || !Player || !EnemyData || IsDisabled())
	{
		return;
	}
	// Vampiric heals by what actually landed. The player's damage handler doesn't report a dodge or Evasion,
		// so compare their health before and after.
	UPlayerStatsComponent* Stats = EliteModifier == EEliteModifier::Vampiric ? Player->FindComponentByClass<UPlayerStatsComponent>() : nullptr;
	const float HealthBefore = Stats ? Stats->GetCurrentHealth() : 0.f;

	UGameplayStatics::ApplyDamage(Player, GetContactDamage() * DamageMultiplier, nullptr, this, nullptr);

	if (Stats && !bIsDead)
	{
		Heal(HealthBefore - Stats->GetCurrentHealth());
	}
}

float AEnemyBase::GetContactDamage() const
{
	return EnemyData ? EnemyData->ContactDamage : 0.f;
}

float AEnemyBase::GetMoveSpeed() const
{
	const float Speed = EnemyData ? EnemyData->MoveSpeed : 0.f;
	return EliteModifier == EEliteModifier::Swift ? Speed * EliteTuning::SwiftSpeedMultiplier : Speed;
}

float AEnemyBase::GetHealthDropChance() const
{
	const float Chance = EnemyData ? EnemyData->HealthDropChance : 0.f;
	return IsElite() ? FMath::Max(Chance, EliteTuning::HealthDropChance) : Chance;
}

void AEnemyBase::MakeElite(EEliteModifier Modifier)
{
	if (Modifier == EEliteModifier::None || bIsDead || IsElite())
	{
		return;
	}
	EliteModifier = Modifier;

	// On top of time scaling, which ApplyDifficulty already put in FullHealth
	FullHealth *= EliteTuning::HealthMultiplier;
	CurrentHealth = FullHealth;

	// Bigger, lifted by the extra half height so the bigger capsule still stands on the ground
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	SetActorScale3D(BaseScale * EliteTuning::Scale);
	AddActorWorldOffset(FVector(0.f, 0.f, HalfHeight * (EliteTuning::Scale - 1.f)));

	const FLinearColor Outline = Modifier == EEliteModifier::Swift ? EliteTuning::SwiftColor
		: Modifier == EEliteModifier::Armored ? EliteTuning::ArmoredColor
		: EliteTuning::VampiricColor;
	SetMaterialColor(EnemyMaterialData::EliteOutline, Outline);

	// Elites ignore tornado pull
	Statuses[static_cast<int32>(EEnemyStatus::Pull)] = FStatusState();
}

void AEnemyBase::ClearElite()
{
	if (EliteModifier != EEliteModifier::None)
	{
		SetActorScale3D(BaseScale);
	}
	EliteModifier = EEliteModifier::None;
	SetMaterialColor(EnemyMaterialData::EliteOutline, FLinearColor::Transparent);
}

void AEnemyBase::ApplyDifficulty(float InHealthMultiplier, float InDamageMultiplier)
{
	DamageMultiplier = FMath::Max(InDamageMultiplier, 0.f);
	FullHealth = (EnemyData ? EnemyData->MaxHealth : 1.f) * FMath::Max(InHealthMultiplier, 0.01f);
	CurrentHealth = FullHealth;
}

float AEnemyBase::Heal(float Amount)
{
	if (bIsDead || Amount <= 0.f)
	{
		return 0.f;
	}
	const float Before = CurrentHealth;
	CurrentHealth = FMath::Min(CurrentHealth + Amount, FullHealth);
	return CurrentHealth - Before;
}

void AEnemyBase::ApplyKnockback(const FVector& SourceLocation, float Distance)
{
	if (bIsDead || Distance <= 0.f)
	{
		return;
	}

	const float Effective = Distance * (1.f - KnockbackResistance);
	if (Effective <= KINDA_SMALL_NUMBER)
	{
		return; // immune
	}

	FVector Direction = GetActorLocation() - SourceLocation;
	Direction.Z = 0.f;
	Direction = Direction.GetSafeNormal();
	if (Direction.IsNearlyZero())
	{
		Direction = -GetActorForwardVector(); // source exactly on top of us: push backward
	}

	// Speed starts at 2x average and fades to 0, so the total distance still comes out to Effective
	KnockbackVelocity = Direction * (2.f * Effective / EnemyData->KnockbackDuration);
	KnockbackTimeRemaining = EnemyData->KnockbackDuration; // a new hit replaces any knockback in progress
}

void AEnemyBase::ApplyStatus(EEnemyStatus Status, float Duration, float Magnitude, AActor* Source, FVector PullCenter)
{
	if (bIsDead || Duration <= 0.f || Status == EEnemyStatus::Count)
	{
		return;
	}
	if (Status == EEnemyStatus::Pull && ((EnemyData && EnemyData->bIgnoresPull) || IsElite()))
	{
		return;
	}

	FStatusState& S = Statuses[static_cast<int32>(Status)];
	// Refresh, don't stack: keep the longer duration and the stronger effect
	S.TimeRemaining = FMath::Max(S.TimeRemaining, Duration);
	S.Magnitude = FMath::Max(S.Magnitude, Magnitude);
	S.Causer = Source;
	S.Instigator = Source ? Source->GetInstigatorController() : nullptr;
	if (Status == EEnemyStatus::Pull)
	{
		S.PullCenter = PullCenter; // the latest tornado wins
	}
	RefreshStatusTint();
	RefreshAnimHold();
}

bool AEnemyBase::IsStatusActive(EEnemyStatus Status) const
{
	return Status != EEnemyStatus::Count && Statuses[static_cast<int32>(Status)].TimeRemaining > 0.f;
}

void AEnemyBase::UpdateStatuses(float DeltaTime)
{
	bool bChanged = false;
	for (int32 i = 0; i < static_cast<int32>(EEnemyStatus::Count); ++i)
	{
		FStatusState& S = Statuses[i];
		if (S.TimeRemaining <= 0.f)
		{
			continue;
		}

		const float Step = FMath::Min(DeltaTime, S.TimeRemaining);
		S.TimeRemaining -= Step;

		// Burn and Freeze deal damage every 0.5 s. The small tolerance keeps float drift
		// from dropping the last tick (3 s of burn = exactly 6 ticks).
		const bool bDealsDamage = (i == static_cast<int32>(EEnemyStatus::Burn) || i == static_cast<int32>(EEnemyStatus::Freeze));
		if (bDealsDamage && S.Magnitude > 0.f)
		{
			S.TickAccumulator += Step;
			while (S.TickAccumulator >= StatusTickInterval - KINDA_SMALL_NUMBER)
			{
				S.TickAccumulator -= StatusTickInterval;

				// Through TakeDamage with the weapon as causer, so kills, drops, hit flash, and damage numbers all work
				TakeDamage(S.Magnitude, FDamageEvent(UDamageType::StaticClass()), S.Instigator.Get(), S.Causer.Get());
				if (bIsDead)
				{
					return; // released to the pool; ResetState will clear the rest on reuse
				}
			}
		}
		if (S.TimeRemaining <= 0.f)
		{
			S = FStatusState();
			bChanged = true;
		}
	}
	if (bChanged)
	{
		RefreshStatusTint();
		RefreshAnimHold();
	}
}

void AEnemyBase::ClearStatuses()
{
	for (FStatusState& S : Statuses)
	{
		S = FStatusState();
	}
	LastTintStatus = INDEX_NONE;
	SetMaterialColor(EnemyMaterialData::StatusTint, FLinearColor::Transparent); // (0,0,0,0) = no tint

	AnimHoldStart = 0.f;
	AnimTimeLost = 0.f;
	bAnimTwitching = false;
	SetMaterialData(EnemyMaterialData::AnimHold, 0.f);
	SetMaterialData(EnemyMaterialData::AnimTimeOffset, 0.f);
	SetMaterialData(EnemyMaterialData::AnimTwitch, 0.f);
}

void AEnemyBase::RefreshStatusTint()
{
	// One tint at a time: Freeze reads strongest, then Burn, then Stun
	int32 TintStatus = INDEX_NONE;
	FLinearColor Tint = FLinearColor::Transparent;
	if (IsStatusActive(EEnemyStatus::Freeze)) { TintStatus = static_cast<int32>(EEnemyStatus::Freeze); Tint = FreezeTint; }
	else if (IsStatusActive(EEnemyStatus::Burn)) { TintStatus = static_cast<int32>(EEnemyStatus::Burn);   Tint = BurnTint; }
	else if (IsStatusActive(EEnemyStatus::Stun)) { TintStatus = static_cast<int32>(EEnemyStatus::Stun);   Tint = StunTint; }

	// Only send to the renderer when the tint actually changes
	if (TintStatus != LastTintStatus)
	{
		LastTintStatus = TintStatus;
		SetMaterialColor(EnemyMaterialData::StatusTint, Tint);
	}
}

void AEnemyBase::RefreshAnimHold()
{
	const bool bFrozen = IsStatusActive(EEnemyStatus::Freeze);
	const bool bStunned = IsStatusActive(EEnemyStatus::Stun);
	const float Now = GetWorld()->GetTimeSeconds();

	if ((bFrozen || bStunned) && AnimHoldStart <= 0.f)
	{
		// The material's Time node runs on this same world time, so the pose stops exactly where it is
		AnimHoldStart = FMath::Max(Now, KINDA_SMALL_NUMBER); // 0 means "not held"
		SetMaterialData(EnemyMaterialData::AnimHold, AnimHoldStart);
	}
	else if (!bFrozen && !bStunned && AnimHoldStart > 0.f)
	{
		// Resume from the held pose instead of jumping ahead by the time spent held
		AnimTimeLost += Now - AnimHoldStart;
		AnimHoldStart = 0.f;
		SetMaterialData(EnemyMaterialData::AnimTimeOffset, AnimTimeLost);
		SetMaterialData(EnemyMaterialData::AnimHold, 0.f);
	}

	// Frozen is perfectly still, even when also Stunned
	const bool bTwitch = bStunned && !bFrozen;
	if (bTwitch != bAnimTwitching)
	{
		bAnimTwitching = bTwitch;
		SetMaterialData(EnemyMaterialData::AnimTwitch, bTwitch ? 1.f : 0.f);
	}
}

void AEnemyBase::SetMaterialColor(int32 Index, const FLinearColor& Value)
{
	for (UMeshComponent* MeshComp : MeshComponents)
	{
		if (MeshComp)
		{
			MeshComp->SetCustomPrimitiveDataVector4(Index, FVector4(Value));
		}
	}
}

void AEnemyBase::UpdateKnockback(float DeltaTime)
{
	const float Step = FMath::Min(DeltaTime, KnockbackTimeRemaining);

	// Ease-out: full speed at the hit, slowing linearly to a stop
	const float Alpha = KnockbackTimeRemaining / EnemyData->KnockbackDuration;
	CurrentVelocity = KnockbackVelocity * Alpha;
	MoveWithSlide(CurrentVelocity * Step);

	KnockbackTimeRemaining -= Step;
}

void AEnemyBase::DropLoot()
{
	if (!ExperiencePickupClass || !EnemyData || EnemyData->ExperienceValue <= 0)
	{
		return;
	}

	const int32 Experience = EnemyData->ExperienceValue * (IsElite() ? EliteTuning::ExperienceMultiplier : 1);

	UObjectPoolSubsystem* Pool = GetWorld()->GetSubsystem<UObjectPoolSubsystem>();
	if (!Pool)
	{
		return;
	}

	const FTransform DropTransform(FRotator::ZeroRotator, GetLootLocation());
	//if reached EXP amount limit add exp value directly to nearest gem, no spawnin!
	UUGI_SUGameInstance* GI = Cast<UUGI_SUGameInstance>(GetGameInstance());
	// At the gem limit, add to the nearest gem instead of dropping a new one. With no gem to add to, drop one anyway.
	if (GI && GI->EXPActors.Num() >= GI->EXPLimit && GI->AddEXPtoNearestOne(GetActorLocation(), Experience))
	{
		return;
	}

	// The gem ignores pickups until it has a value, so setting it after Acquire is safe
	if (AEXP_PickUp* Gem = Pool->AcquireAs<AEXP_PickUp>(ExperiencePickupClass, DropTransform))
	{
		Gem->SetExpValue(Experience);
	}
}

void AEnemyBase::OnCapsuleBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bIsDead || OtherActor != UGameplayStatics::GetPlayerPawn(this, 0))
	{
		return;
	}

	DealContactDamage();

	const float Interval = EnemyData ? EnemyData->ContactDamageInterval : 0.5f;
	GetWorldTimerManager().SetTimer(ContactDamageHandle, this, &AEnemyBase::DealContactDamage, Interval, true);
}

void AEnemyBase::OnCapsuleEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (OtherActor == UGameplayStatics::GetPlayerPawn(this, 0))
	{
		GetWorldTimerManager().ClearTimer(ContactDamageHandle);
	}
}

void AEnemyBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateStatuses(DeltaTime);
	if (bIsDead)
	{
		return; // a burn or freeze tick killed us and we've been released to the pool
	}

#if ENABLE_DRAW_DEBUG
	if (SUDebug::IsAIDebugEnabled())
	{
		DrawDebugSeparation(); // before the early returns below, so knocked-back and pulled enemies still draw
		DrawDebugDetour();
	}
#endif

	// Being knocked back: skip steering until it ends
	if (KnockbackTimeRemaining > 0.f)
	{
		UpdateKnockback(DeltaTime);
		UpdateMoveAmount(DeltaTime);
		return;
	}

	// Pulled: move toward the pull center instead of the player (wins over Freeze and Stun)
	if (IsStatusActive(EEnemyStatus::Pull))
	{
		const FStatusState& Pull = Statuses[static_cast<int32>(EEnemyStatus::Pull)];
		FVector ToCenter = Pull.PullCenter - GetActorLocation();
		ToCenter.Z = 0.f;

		// Keep separation so pulled enemies ring the center instead of stacking on one point
		const FVector PullDir = (ToCenter.GetSafeNormal2D() + ComputeSeparation() * SeparationWeight).GetClampedToMaxSize2D(1.f);
		const float Step = FMath::Min(Pull.Magnitude * DeltaTime, ToCenter.Size2D());

		CurrentVelocity = PullDir * Pull.Magnitude;
		MoveWithSlide(PullDir * Step);
		UpdateMoveAmount(DeltaTime);
		return;
	}

	// Frozen or stunned: stand still
	if (IsDisabled())
	{
		CurrentVelocity = FVector::ZeroVector;
		UpdateMoveAmount(DeltaTime);
		return;
	}


	// Update movement
	const FVector Desired = (bIsDead || !EnemyData) ? FVector::ZeroVector : GetDesiredDirection();

	// If the direction is very small, stop moving to avoid jittering
	if (Desired.SizeSquared2D() < FMath::Square(0.1f))
	{
		CurrentVelocity = FVector::ZeroVector;
		Detour.bActive = false; // stopped on purpose (a crouch, an attack): nothing to go around
		StuckTime = 0.f;
	}
	else
	{
		// Going around a long obstacle: aim past its end instead, at the same strength
		const FVector Direction = Detour.bActive ? GetDetourDirection(Desired, DeltaTime) : Desired;
		const FVector Start = GetActorLocation();

		// Move the enemy in the desired direction
		CurrentVelocity = Direction * GetMoveSpeed();
		FHitResult ObstacleHit;
		MoveWithSlide(CurrentVelocity * DeltaTime, &ObstacleHit);

		if (!Detour.bActive)
		{
			UpdateStuck(Desired, GetActorLocation() - Start, ObstacleHit, DeltaTime);
		}

		// Rotate the enemy to face the desired direction
		const FRotator TargetRotation(0.f, Direction.Rotation().Yaw, 0.f);
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), TargetRotation, DeltaTime, TurnSpeed));
	}

	// Update the move amount for animation purposes
	UpdateMoveAmount(DeltaTime);
}

FVector AEnemyBase::GetDesiredDirection() const
{
	FVector Seek = FVector::ZeroVector;
	if (const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		const FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
		if (ToPlayer.SizeSquared2D() > FMath::Square(StopDistance))
		{
			// Around obstacles through the flow field, or straight at the player if there isn't one
			const AFlowField* Field = FlowField.Get();
			Seek = Field ? Field->GetSeekDirection(GetActorLocation(), Player->GetActorLocation()) : ToPlayer.GetSafeNormal2D();
		}
	}

	const FVector Desired = Seek * SeekWeight + ComputeSeparation() * SeparationWeight;
	return Desired.GetClampedToMaxSize2D(1.f);
}

FVector AEnemyBase::ComputeSeparation() const
{
	if (!Horde)
	{
		return FVector::ZeroVector;
	}

	const FVector MyLocation = GetActorLocation();

	// Far enough to find the biggest neighbor that could be pushing on us
	const float QueryRadius = (SeparationRadius + LargestSeparationRadius) * 0.5f;
	Horde->GetNeighbors(MyLocation, QueryRadius, NeighborScratch);

	FVector Push = FVector::ZeroVector;
	for (const AEnemyBase* Other : NeighborScratch)
	{
		if (Other == this)
		{
			continue;
		}

		FVector Away = MyLocation - Other->GetActorLocation();
		Away.Z = 0.f;
		const float Dist = Away.Size();

		// A pair starts pushing at the average of their personal-space radii
		const float PairRadius = (SeparationRadius + Other->SeparationRadius) * 0.5f;
		if (Dist >= PairRadius)
		{
			continue;
		}
		const float MassRatio = Other->Mass / Mass;

		if (Dist < KINDA_SMALL_NUMBER)
		{
			// Exactly on top of each other: push in a direction unique to this enemy
			const float Angle = FMath::DegreesToRadians(static_cast<float>(GetUniqueID() % 360));
			Push += FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * MassRatio;
			continue;
		}

		// Closer and heavier neighbors push harder; fades to 0 at the pair radius
		Push += (Away / Dist) * (1.f - Dist / PairRadius) * MassRatio;
	}

	return Push.GetClampedToMaxSize2D(1.f);
}

void AEnemyBase::EnemyFlash()
{
	SetMaterialData(EnemyMaterialData::HitFlash, 1.f);
	GetWorldTimerManager().SetTimer(HitFlashDurationHandle, this, &AEnemyBase::RevertFlash, HitFlashDuration, false);
}

void AEnemyBase::RevertFlash()
{
	SetMaterialData(EnemyMaterialData::HitFlash, 0.f);
}

void AEnemyBase::UpdateMoveAmount(float DeltaTime)
{
	if (AnimHoldStart > 0.f) return;

	const float MaxSpeed = GetMoveSpeed();
	const float Target = MaxSpeed > 0.f ? FMath::Clamp(CurrentVelocity.Size() / MaxSpeed, 0.f, 1.f) : 0.f;
	MoveAmount = FMath::FInterpTo(MoveAmount, Target, DeltaTime, MoveAmountInterpSpeed);

	// Only send to the renderer when the value has noticeably changed (for performance)
	if (FMath::Abs(MoveAmount - LastSentMoveAmount) > 0.02f)
	{
		LastSentMoveAmount = MoveAmount;
		SetMaterialData(EnemyMaterialData::MoveAmount, MoveAmount);
	}
}

void AEnemyBase::SetMaterialData(int32 Index, float Value)
{
	for (UMeshComponent* MeshComp : MeshComponents)
	{
		if (MeshComp)
		{
			MeshComp->SetCustomPrimitiveDataFloat(Index, Value);
		}
	}
}

void AEnemyBase::DrawDebugSeparation() const
{
#if ENABLE_DRAW_DEBUG
	const FVector Location = GetActorLocation();

	// Half the radius: a pair pushes at the average of both radii, so two circles touch exactly when they start pushing
	DrawDebugCircle(GetWorld(), Location, SeparationRadius * 0.5f, 24, FColor::Yellow, false, -1.f, 0, 2.f,
		FVector(1.f, 0.f, 0.f), FVector(0.f, 1.f, 0.f), false);

	// The push this enemy feels right now (debug only, so the extra neighbor query is fine)
	const FVector Push = ComputeSeparation();
	if (!Push.IsNearlyZero())
	{
		DrawDebugLine(GetWorld(), Location, Location + Push * SeparationRadius, FColor::Orange, false, -1.f, 0, 2.f);
	}
#endif
}

void AEnemyBase::MoveWithSlide(const FVector& Delta, FHitResult* OutObstacleHit)
{
	FHitResult Hit;
	AddActorWorldOffset(Delta, true, &Hit);
	if (Hit.bBlockingHit && !Hit.bStartPenetrating)
	{
		if (OutObstacleHit && Hit.GetComponent() && Hit.GetComponent()->GetCollisionObjectType() == SUCollision::Obstacle)
		{
			*OutObstacleHit = Hit;
		}
		FVector Remaining = FVector::VectorPlaneProject(Delta * (1.f - Hit.Time), Hit.Normal);
		Remaining.Z = 0.f;
		AddActorWorldOffset(Remaining, true);
	}
}

FVector AEnemyBase::GetLootLocation() const
{
	// Small enemies keep dropping at their center, as they always have. Tall ones drop at most MaxLootHeight above the ground, inside the player's pickup range.
	constexpr float MaxLootHeight = 60.f;
	const float HalfHeight = Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 0.f;
	return GetActorLocation() - FVector(0.f, 0.f, FMath::Max(0.f, HalfHeight - MaxLootHeight));
}

void AEnemyBase::UpdateStuck(const FVector& Desired, const FVector& Moved, const FHitResult& ObstacleHit, float DeltaTime)
{
	// Progress is measured along where we wanted to go: sliding sideways along a log doesn't count
	const float Intended = GetMoveSpeed() * Desired.Size2D() * DeltaTime;
	const float Progress = FVector::DotProduct(Moved, Desired.GetSafeNormal2D());

	if (ObstacleHit.bBlockingHit && Progress < Intended * 0.25f)
	{
		StuckTime += DeltaTime;
		if (StuckTime >= StuckTimeBeforeDetour)
		{
			StartDetour(ObstacleHit);
		}
	}
	else
	{
		StuckTime = 0.f;
	}
}

void AEnemyBase::StartDetour(const FHitResult& ObstacleHit)
{
	UPrimitiveComponent* Obstacle = ObstacleHit.GetComponent();
	FVector Normal = ObstacleHit.ImpactNormal;
	Normal.Z = 0.f;
	Normal = Normal.GetSafeNormal();
	if (!Obstacle || Normal.IsNearlyZero())
	{
		return;
	}

	// Along the wall, and how far each end of the obstacle is from us in that direction.
	// Uses the obstacle's own box turned into the world, so a log lying at an angle still measures right.
	const FVector Along = FVector::CrossProduct(FVector::UpVector, Normal);
	const FVector Me = GetActorLocation();
	const FBox Local = Obstacle->CalcBounds(FTransform::Identity).GetBox();
	const FTransform& ToWorld = Obstacle->GetComponentTransform();

	float MinAlong = 0.f;
	float MaxAlong = 0.f;
	for (int32 i = 0; i < 8; ++i)
	{
		const FVector Corner((i & 1) ? Local.Max.X : Local.Min.X, (i & 2) ? Local.Max.Y : Local.Min.Y, (i & 4) ? Local.Max.Z : Local.Min.Z);
		const float Distance = FVector::DotProduct(ToWorld.TransformPosition(Corner) - Me, Along);
		MinAlong = FMath::Min(MinAlong, Distance);
		MaxAlong = FMath::Max(MaxAlong, Distance);
	}

	// The nearer end. Close to a tie (we're near the middle), go the way the player is.
	float Side = MaxAlong < -MinAlong ? 1.f : -1.f;
	if (FMath::Abs(MaxAlong + MinAlong) < 50.f)
	{
		if (const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0))
		{
			Side = FVector::DotProduct(Player->GetActorLocation() - Me, Along) >= 0.f ? 1.f : -1.f;
		}
	}
	const float EndDistance = Side > 0.f ? MaxAlong : -MinAlong;

	// Just past that end, one capsule-width out from the wall so we clear the corner
	const float Radius = Capsule->GetScaledCapsuleRadius();
	Detour.Point = Me + Along * Side * (EndDistance + Radius * 2.f) + Normal * Radius;
	Detour.Point.Z = Me.Z;
	Detour.TimeRemaining = MaxDetourTime;
	Detour.bActive = true;
	StuckTime = 0.f;
}

FVector AEnemyBase::GetDetourDirection(const FVector& Desired, float DeltaTime)
{
	Detour.TimeRemaining -= DeltaTime;

	const FVector Me = GetActorLocation();
	FVector ToPoint = Detour.Point - Me;
	ToPoint.Z = 0.f;
	const float Radius = Capsule->GetScaledCapsuleRadius();
	const bool bReached = ToPoint.SizeSquared() < FMath::Square(Radius * 1.5f);

	// The one extra trace: low, near the ground, so a short log still blocks it.
	// Once nothing is in the way to the player, normal steering takes over.
	bool bClearToPlayer = false;
	if (const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		const FVector Low(0.f, 0.f, Capsule->GetScaledCapsuleHalfHeight() - 20.f);
		const FVector From = Me - Low;
		const FVector To(Player->GetActorLocation().X, Player->GetActorLocation().Y, From.Z);
		bClearToPlayer = !GetWorld()->LineTraceTestByObjectType(From, To, FCollisionObjectQueryParams(SUCollision::Obstacle));
	}

	if (bReached || bClearToPlayer || Detour.TimeRemaining <= 0.f)
	{
		Detour.bActive = false;
		StuckTime = 0.f;
		return Desired;
	}

	// Same strength as the normal steering (slow states stay slow), pointed at the detour point
	return ToPoint.GetSafeNormal() * Desired.Size2D();
}

void AEnemyBase::DrawDebugDetour() const
{
#if ENABLE_DRAW_DEBUG
	if (Detour.bActive)
	{
		DrawDebugLine(GetWorld(), GetActorLocation(), Detour.Point, FColor::Cyan, false, -1.f, 0, 3.f);
		DrawDebugSphere(GetWorld(), Detour.Point, 25.f, 8, FColor::Cyan, false, -1.f, 0, 2.f);
	}
#endif
}