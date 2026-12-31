// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputAction.h"
#include "UI/PlayerHUDBase.h"
#include "UI/PauseMenuBase.h"
#include "Enemies/BossEventSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Utility/PlayerStatsComponent.h"
#include "GameFramework/CheatManagerDefines.h"
#include "Actor/BalancedPlayerDataAsset.h"
#include "UC_Player.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPlayerLost);
DECLARE_DELEGATE(FOnResume);


class ABaseWeapon;
class ULevelUpScreen;
class UInputComponent;
class USphereComponent;
class UWeaponSubsystem;
class UCapsuleComponent;

UCLASS()
class SURVIVALUNLEASHED_API AUC_Player : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AUC_Player();

	virtual void Tick(float DeltaTime) override;


	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UUserWidget> HUDClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UPauseMenuBase> PauseClass;
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "UI")
	TObjectPtr<UPauseMenuBase> PauseHUD;
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "UI")
	TObjectPtr<UPlayerHUDBase> PlayerHUD;
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "PC")
	TObjectPtr<APlayerController> APC;
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "PC")
	APlayerController* APCP;
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "UI")
	TObjectPtr<UUserWidget> UUW;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	ULevelUpScreen* CurrentLvlScreen;
	UPROPERTY(VisibleAnywhere, BlueprintAssignable, BlueprintCallable, Category = "ReloadEnd")
	FOnPlayerLost OPL;

	void LevelUpPause();
	void LevelUpResume();
	void PauseGame();
	void ResumeGame();
	void PlayerLost();
	void MagnetEnable();

	UCapsuleComponent* GetCapsuleComponent();
	USphereComponent* GetRadiusComponent();

	UPlayerStatsComponent* GetPlayerStatsComp() const;

	UFUNCTION(BlueprintCallable, Category = "Stats")
	inline float GetLifeStealHealAmount() const { return LifeStealHeal; }
	UFUNCTION(BlueprintCallable, Category = "Weapons")
	inline int32 GetWeaponCount() const { return WeaponInventory.Num(); }
	UFUNCTION(BlueprintCallable, Category = "Weapons")
	inline int32 GetInventoryMaxSlots() const { return InventoryMaxSlots; }
	UFUNCTION(BlueprintCallable, Category = "Weapons")
	inline void SetInventoryMaxSlots(int32 Slots) { InventoryMaxSlots = Slots; }
	UFUNCTION(BlueprintCallable, Category = "Weapons")
	inline UWeaponSubsystem* GetWeaponSubsystem() const { return WeaponSubsystem; }
	
	UFUNCTION(BlueprintCallable, Category = "Weapons")
	void StartWeapons();
	UFUNCTION(BlueprintCallable, Category = "Weapons")
	void SetWeapon(EWeaponCategory Type);
	bool isPaused;

	UPROPERTY()
	TArray<TWeakObjectPtr<AActor>> AttractedActors;
	UFUNCTION()
	void UpdateKeyBinds();
	UFUNCTION()
	void LoadPlayerData();

	FOnResume OnResume;

	UFUNCTION() void SpawnLevelUX();

	UFUNCTION(BlueprintCallable, Category = "Sting")
	void StartBossSting();

	UFUNCTION(BlueprintCallable, Category = "Music")
	void StartGameplayMusic(float NewFadeIn = 0.f, float OldFadeOut = 1.f);

	UFUNCTION(BlueprintCallable, Category = "Music")
	void StartVictorySounds(float NewFadeIn, float OldFadeOut);

	UFUNCTION(BlueprintCallable, Category = "Music")
	void StopBossMusic(bool bFinalBoss);

	UFUNCTION(BlueprintCallable, Category = "Music")
	void StartBossMusic(USoundBase* BossTheme, float NewFadeIn = 0.f, float OldFadeOut = 1.f);

	UFUNCTION(BlueprintCallable, Category = "Music")
	inline void PlayBossMusic(USoundBase* BossTheme) { StartBossMusic(BossTheme, BossMusicFadeInTime, BossMusicFadeOutTime); }

protected:
	UPROPERTY(Category = Character, VisibleAnywhere)
	class USpringArmComponent* SpringArm;
	UPROPERTY(VisibleAnywhere, Category = Character)
	class UCameraComponent* Camera;
	UPROPERTY(VisibleAnywhere, Category = Character)
	class USphereComponent* PickUpRadius;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UInputAction* Moves;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UInputAction* Dashes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UDataAsset* PlayerData;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UInputAction* Paused;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UInputAction* OverlayNext;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UInputAction* OverlayPrev;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UInputAction* OverlayTrigger;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	float LifeStealHeal = -2;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Weapons")
	UWeaponSubsystem* WeaponSubsystem;
	UPROPERTY(VisibleAnywhere, Transient, Category = "Weapons")
	TMap<EWeaponCategory, UChildActorComponent*> WeaponInventory;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	UPlayerStatsComponent* PlayerStatsComponent;

	UPROPERTY(EditDefaultsOnly, Category = "PickUpAudioConcurrency")
	USoundConcurrency* PickUpConcurrency;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Boss")
	UBossEventSubsystem* BossEventSubsystem;
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "LevelUpUX")
	class UNiagaraSystem* NiagaraLevelComponent;

	UPROPERTY(EditDefaultsOnly, Category = "Music")
	float BossMusicFadeInTime = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "Music")
	float BossMusicFadeOutTime = 1.f;

	UPROPERTY(EditDefaultsOnly, Category = "Music")
	float VictoryFadeInTime = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "Music")
	float VictoryFadeOutTime = 4.f;

private:
	TMap<EWeaponCategory, int32> StartingWeapons;
	uint8 InventoryMaxSlots;
	FVector2D LastKnownInput;
	const FVector Forward = FVector::ForwardVector;
	const FVector Right = FVector::RightVector;
	float RegenTimer = 0;
	float DashCDTimer = 0;
	float DashlengthTimer = 0;
	float clearDirectionTimer = 0;
	float directionhold = 0.2f;
	bool IsDashing = false;
	bool CanDash = true;
	bool Magnet = false;
	float MagnetTimer = 0;
	float EXPPitch;
	float EXPPitchTimer;

	// Damage is blocked for this long from the start of each dash, or for the whole dash if that's longer
	UPROPERTY(EditDefaultsOnly, Category = "Dash", meta = (ClampMin = "0"))
	float DashInvincibilityTime = 0.25f;

	// - Debug Overlay -
#if UE_WITH_CHEAT_MANAGER
	void NextOverlay(const FInputActionValue& Value);
	void PreviousOverlay(const FInputActionValue& Value);
	void TriggerOverlay(const FInputActionValue& Value);
#endif

	UFUNCTION() 
	void SetOwnedWeapons(TArray<FOwnedWeapon>& OwnedWeapons);
	void Move(const FInputActionValue& Value);
	void Dash(const FInputActionValue& Value);
	void PlayerPause(const FInputActionValue& Value);
	void SetPlayerSpeed(float value);
	UFUNCTION()
	void UpdatePickUpRadius(float value);
	UFUNCTION()
	void HandlePickUpOverlap(UPrimitiveComponent* OverlapComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int OtherBodyIndex, bool FromSweep, const FHitResult& SweepResult);
	UFUNCTION() void PlayEXPSound();
	void PassiveEnable(EPassives ThePassive);
};
