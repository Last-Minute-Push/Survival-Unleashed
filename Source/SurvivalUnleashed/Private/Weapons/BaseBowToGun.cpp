// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapons/BaseBowToGun.h"
#include "Weapons/ProjectileBase.h"
#include "Weapons/WeaponData.h"
#include "Enemies/EnemyBase.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "Actor/UC_Player.h"
#include "Weapons/WeaponSubsystem.h"
#include "Enemies/HordeSubsystem.h"
#include "Curves/CurveLinearColor.h"
#include "Debug/DebugOverlaySubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogBowToGun, Log, All);

ABaseBowToGun::ABaseBowToGun()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;

    // Initialization
	DisplayProjectile = CreateDefaultSubobject<USkeletalMeshComponent>("DisplayProjectile");

	// Bow Properties
	Height                       = 75.f;
	Range                        = 140.f;
	ProjectileDisappearingHeight = 1000.f;

    // Attachments
	DisplayProjectile->SetupAttachment(Mesh);

	bAbsoluteRotation = true;
}

void ABaseBowToGun::BeginPlay()
{
	Super::BeginPlay();

	if (UHordeSubsystem* H = GetWorld()->GetSubsystem<UHordeSubsystem>())
	{
		Horde = H;
	}
	else UE_LOG(LogBowToGun, Error, TEXT("Failed to retrieve the horde subsystem!"));

	// Bow Properties
	if (Data)
	{
		Range          = Data->ProjectileRange;
		Damage         = Data->ProjectileDamage;
		Height         = Data->Height;
		Radius         = Data->DistanceFromPlayer;
		Cooldown       = Data->Cooldown * 0.5f;
		Knockback      = Data->ProjectileKnockback;
		Speed          = Data->ProjectileSpeed;
		Pierce         = Data->ProjectilePierce;
		EvolutionLevel = Data->EvolutionLevel;
		//NiBoltColor    = Data->NiDefaultColor;
		//NiImpactColor  = Data->NiDefaultImpactColor;
		//NiSparkColor   = Data->NiDefaultSparkColor;
		//NiLingeringColor = Data->NiDefaultLingeringColor;
	}
	else
	{
		UE_LOG(LogBowToGun, Error, TEXT("ABaseBowToGun's WeaponData asset was not set!"));

		Range = 0.f;
		Damage = 0.f;
		Cooldown = 0.f;
		Knockback = 0.f;
		EvolutionLevel = 0;
	}

	ProjectileHitFunction = (Type == EWeaponCategory::EBP_BowToGun && EvolutionLevel > 0) ? "StormRifle" : "ApplyDamage";

	// Location
	Mesh->SetRelativeLocation(FVector(0.f, Radius, Height));
	Mesh->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
	HideProjectile(true);
}

void ABaseBowToGun::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	FaceNearestEnemy(Mesh, (AActor*)Parent, Range/*, false*/);
}

void ABaseBowToGun::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(TFireCooldown);
	GetWorldTimerManager().ClearTimer(TAimDelay);

	Super::EndPlay(EndPlayReason);
}

void ABaseBowToGun::StartAim()
{
	HideProjectile(false);

	GetWorldTimerManager().SetTimer(TAimDelay, this, &ABaseBowToGun::StopAim, Cooldown);
}

void ABaseBowToGun::StopAim()
{
	// Projectile Properties
	FVector SpawnLocation = GetActorLocation();

	FRotator SpawnDirection = Mesh->GetRelativeRotation();
	SpawnDirection.Yaw += 180.f;

	FProjectileLaunchParams Params;
	Params.Origin = SpawnLocation;
	Params.Direction = SpawnDirection.Vector();
	Params.Speed = Speed * ParentStats->GetAttackSpeed();
	Params.Pierce = Pierce;
	Params.Range = Range;

	FOnProjectileHit Hit;
	Hit.BindUFunction(this, ProjectileHitFunction);

	// Launch the projectile.
	AProjectileBase::Fire(GetWorld(), Data->ProjectileType, this, Params, Hit);

	OnWeaponAttack.Broadcast();
	HideProjectile(true);

	GetWorldTimerManager().SetTimer(TFireCooldown, this, &ABaseBowToGun::StartAim, Cooldown);
}

void ABaseBowToGun::StartWeapon()
{
	Super::StartWeapon();

	// Location
	Mesh->SetRelativeLocation(FVector(0.f, Radius, Height));
	Mesh->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));

	StartAim();
}

void ABaseBowToGun::StopWeapon()
{
	GetWorldTimerManager().ClearTimer(TAimDelay);
	GetWorldTimerManager().ClearTimer(TFireCooldown);

	Super::StopWeapon();
}

void ABaseBowToGun::StormRifle(AActor* Source, AActor* Target)
{
	const FVector BoltOrigin = Target->GetActorLocation();
	const AEnemyBase* Enemy = Cast<AEnemyBase>(Target);
	AProjectileBase* Projectile = Cast<AProjectileBase>(Source);
	if (!Enemy || !Projectile) return;

	ApplyDamage(this, Target);

	TArray<const AEnemyBase*> Chained;
	if (Horde) Horde->GetNearestEnemies(BoltOrigin, DamageChainRange, -1, Chained);

	Chained.RemoveAll([Projectile](const AEnemyBase* E)->bool 
		{ 
			return Projectile->HasBeenHit(E); 
		});

	for (int I = 0; I < DamageChainCountMax && I < Chained.Num(); ++I)
	{
		const AEnemyBase* E = Chained[I];

		if (E->IsDead()) continue;
		Projectile->AddToHitList(E);
		ApplyDamage(this, const_cast<AEnemyBase*>(E));
		
		if (UNiagaraComponent* NS = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), Data->NiagaraDefault, BoltOrigin))
		{
			NS->SetVariableVec3("BoltStartPoint", BoltOrigin);
			NS->SetVariableVec3("BoltEndPoint", E->GetActorLocation());

			// Uses defaults from NS_Lightning
			//NS->SetVariableObject("BoltColor", NiBoltColor.Get());
			//NS->SetVariableLinearColor("ImpactColor", NiImpactColor);
			//NS->SetVariableLinearColor("SparkColor", NiSparkColor);
			//NS->SetVariableLinearColor("ImpactColor", NiImpactColor);
		}
	}
}