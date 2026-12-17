// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/HUDBase.h"
#include "Framework/UGI_SUGameInstance.h"
#include "MainMenu.generated.h"

/**
 * 
 */
UCLASS()
class SURVIVALUNLEASHED_API UMainMenu : public UHUDBase
{
	GENERATED_BODY()

protected:

	UPROPERTY() class AUPC_SUMainMenuPlayerController* MainMenuController;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget)) class UButtonBase* PlayButton;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget)) class UButtonBase* UpgradeButton;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget)) class UButtonBase* SettingsButton;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget)) class UButtonBase* LeaderboardButton;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget)) class UButtonBase* CreditsButton;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget)) class UButtonBase* QuitButton;
	UPROPERTY(Transient, meta = (BindWidgetAnim)) class UWidgetAnimation* OpenFade;

	UPROPERTY(meta = (BindWidgetOptional)) class UTextBlock* PersonalBest_TextBlock;
	UPROPERTY(meta = (BindWidgetOptional)) class UTextBlock* UpgradePoints_TextBlock;
	UPROPERTY() TObjectPtr<class UOptionsMenuBase> OptionHud;
	UPROPERTY() TObjectPtr<class UPermaUpgradeMenu> UpgradeHud;
	UPROPERTY() TObjectPtr<class UCredits> CreditsHud;
	UPROPERTY() TObjectPtr<class UCharacterSelectMenu> CharacterSelectHud;
	UPROPERTY() TObjectPtr<class ULoadingScreen> LoadingScreenHud;
	UPROPERTY() TObjectPtr<class ULeaderboardMenu> LeaderboardScreenHud;

	UPROPERTY() TObjectPtr<class UQuitConfirmation> QuitHud;

	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	
	void RefreshPersonalBest();
	void RefreshUpgradePoints(int32 Points);

	UFUNCTION()
	void PlayButtonPressed();
	void CreateCharacterMenu();
	UFUNCTION()
	void SettingsButtonPressed();

	UFUNCTION()
	void UpgradeButtonPressed();

	UFUNCTION()
	void EndMainMenuMusic();

	UFUNCTION()
	void CreditsButtonPressed();

	UFUNCTION()
	void QuitButtonPressed();

	UFUNCTION()
	void LeaderboardButtonPressed();

	FTimerHandle LoadTimerHandle;

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "UI")
	TSubclassOf<UUserWidget> OptionHUDClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "UI")
	TSubclassOf<UUserWidget> UpgradeHUDClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "UI")
	TSubclassOf<UUserWidget> CreditsHUDClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "UI")
	TSubclassOf<UUserWidget> QuitHUDClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "UI")
	TSubclassOf<UUserWidget> CharSelectHUDClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "UI")
	TSubclassOf<UUserWidget> LoadingScreenClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "UI")
	TSubclassOf<UUserWidget> LeaderboardScreenClass;

	UFUNCTION()
	void UnHideMainMenuButtons();

	FWidgetAnimationDynamicEvent OnFadeFinish;
	UFUNCTION()
	void Testing();

};
