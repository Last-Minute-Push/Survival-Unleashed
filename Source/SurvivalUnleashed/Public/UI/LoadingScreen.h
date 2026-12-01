// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/HUDBase.h"
#include "LoadingScreen.generated.h"

/**
 * 
 */
UCLASS()
class SURVIVALUNLEASHED_API ULoadingScreen : public UHUDBase
{
	GENERATED_BODY()

	ULoadingScreen();

	virtual void NativeOnInitialized() override;

protected:

	UFUNCTION() FText ShakeandPickATip();

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget)) class UTextBlock* TipText;

	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnim)) class UWidgetAnimation* LoadIconSpin;

	UPROPERTY(EditDefaultsOnly) TArray<FText> TipJar;

	UPROPERTY(EditDefaultsOnly) int TipIndexCustom;
	
};
