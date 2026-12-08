// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/HUDBase.h"
#include "UI/CharacterButton.h"
#include "Framework/UGI_SUGameInstance.h"
#include "Engine/Texture2D.h"
#include "UI/ButtonBase.h"
#include "Core/PermanentUpgradeRules.h"
#include "CharacterSelectMenu.generated.h"


/**
 * 
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCharacterSelectClosed);
UCLASS()
class SURVIVALUNLEASHED_API UCharacterSelectMenu : public UHUDBase
{
	GENERATED_BODY()
	
	UCharacterSelectMenu();

	virtual void NativePreConstruct() override;

	virtual void NativeOnInitialized() override;

	void CharacterLock();

	UFUNCTION() void ChooseCharacterV();
	UFUNCTION() void ChooseCharacterF();
	UFUNCTION() void ChooseCharacterR();
	UFUNCTION() void ChooseCharacterW();
	UFUNCTION() void BackButton();
	UFUNCTION() void CreateLoadingScreenandLoadFirstLevel();
	UFUNCTION() void LoadLevelFromMenu();


	UFUNCTION() void NormalDiffButton();
	UFUNCTION() void HardDiffButton();

	void ChooseOrUnlock(UCharacterButton* Option, class UBalancedPlayerDataAsset* Data, FName CharacterId);

	UPROPERTY() UUGI_SUGameInstance* GI;

	UPROPERTY(EditDefaultsOnly) TSubclassOf<UUserWidget> LoadScreenClass;
	UPROPERTY() TObjectPtr<class ULoadingScreen> LoadingScreenHud;

	FTimerHandle Timer;

public:


	UPROPERTY(BlueprintReadOnly, meta = (BindWidget)) UCharacterButton* CharacterOption_1;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget)) UCharacterButton* CharacterOption_2;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget)) UCharacterButton* CharacterOption_3;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget)) UCharacterButton* CharacterOption_4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)  UTexture2D* CharacterImage2;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)  UTexture2D* CharacterImage3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)  UTexture2D* CharacterImage4;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget)) class UTextBlock* Points;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget)) class UTextBlock* CharSelected;


	UPROPERTY(BlueprintReadOnly, meta = (BindWidget)) class UButtonBase* BackUpgradeButton;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget)) class UButtonBase* PlayButton;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget)) class UButtonBase* NormalDifficulty;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget)) class UButtonBase* HardDifficulty;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FLinearColor NormalSelectedColor;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FLinearColor NormalUnselectedColor;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FLinearColor HardSelectedColor;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FLinearColor HardUnselectedColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText PointsInfo;

	UFUNCTION() void SetPointsText(int Ppoints);

	UFUNCTION() void SetCharSelText(FString name);

	UFUNCTION() void ShowSelection();

	UFUNCTION() void RefreshPoints();



	UPROPERTY(BlueprintAssignable, Category = "Character Select")
	FOnCharacterSelectClosed OnClosed;

};
