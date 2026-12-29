// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

#include "UObject/NoExportTypes.h"

#include "AudioLibrary.generated.h"

/**
 * 
 */
UCLASS(Blueprintable)
class SURVIVALUNLEASHED_API UAudioLibrary : public UObject
{
	GENERATED_BODY()

public:

	//---MUSIC---
	
	// Test Music
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Music|Test") TObjectPtr<USoundBase> BGM_TestSong1;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Music|Test") TObjectPtr<USoundBase> BGM_TestSong2;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Music|Test") TObjectPtr<USoundBase> BGM_TestSong3;

	// Menu Music
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Music|Menu") TObjectPtr<USoundBase> BGM_MainMenuSong;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Music|Menu") TObjectPtr<USoundBase> BGM_ResultsMenuSong;

	// Level Music
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Music|Gameplay") TObjectPtr<USoundBase> BGM_GameplaySong;


	//---SOUNDS---

	// Test Sounds
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Test") TObjectPtr<USoundBase> SFX_TestSound1;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Test") TObjectPtr<USoundBase> SFX_TestSound2;

	// Player SFX
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Player") TObjectPtr<USoundBase> SFX_PlayerDash;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Player") TObjectPtr<USoundBase> SFX_PlayerHurt;

	// Button SFX
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Button") TObjectPtr<USoundBase> SFX_ButtonHover;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Button") TObjectPtr<USoundBase> SFX_NeutralButtonClicked;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Button") TObjectPtr<USoundBase> SFX_BackButtonClicked;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Button") TObjectPtr<USoundBase> SFX_UpgradeButtonClicked;

	// Enemy SFX
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Enemy") TObjectPtr<USoundBase> SFX_EnemyHurt;

	// Jaguar Alpha SFX
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Enemy|JaguarAlpha") TObjectPtr<USoundBase> SFX_JaguarPrePounce;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Enemy|JaguarAlpha") TArray<TObjectPtr<USoundBase>> SFX_JaguarPounce;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Enemy|JaguarAlpha") TArray<TObjectPtr<USoundBase>> SFX_JaguarThud;

	// Jungle Cat SFX
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Enemy|JungleCat") TArray<TObjectPtr<USoundBase>> SFX_CatsYowl;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Enemy|JungleCat") TArray<TObjectPtr<USoundBase>> SFX_CatsHiss;

	// Hive Queen SFX
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Enemy|HiveQueen") TObjectPtr<USoundBase> SFX_Hive;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Enemy|HiveQueen") TArray<TObjectPtr<USoundBase>> SFX_HiveThud;

	// Gaia's Avatar SFX
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Enemy|GaiasAvatar") TObjectPtr<USoundBase> SFX_GaiaPrePounce;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Enemy|GaiasAvatar") TArray<TObjectPtr<USoundBase>> SFX_GaiaPounce;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Enemy|GaiasAvatar") TArray<TObjectPtr<USoundBase>> SFX_GaiaThud;

	// Weapon SFX
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Weapon") TObjectPtr<USoundBase> SFX_ProjectileShoot;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Weapon") TObjectPtr<USoundBase> SFX_MeleeSwing;

	// PickUp SFX
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Pickup") TObjectPtr<USoundBase> SFX_EXPPickUp;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Pickup") TObjectPtr<USoundBase> SFX_HealthPickUp;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Sound|Pickup") TObjectPtr<USoundBase> SFX_WeaponPickUp;
};
