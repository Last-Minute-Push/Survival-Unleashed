// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "ButtonBase.generated.h"

/**
 *
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnButtonClick);
UCLASS()
class SURVIVALUNLEASHED_API UButtonBase : public UUserWidget
{
	GENERATED_BODY()

	virtual void NativePreConstruct() override;

	virtual void NativeOnInitialized() override;

protected:

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget)) class UTextBlock* Info;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) USoundBase* ButtonHoverSFX;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) USoundBase* ButtonClickedSFX;
	USoundBase* CurrentButtonClicked;

public:

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget)) class UButton* TheButton;
	UPROPERTY(BlueprintAssignable) FOnButtonClick CodeButtonClick;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText CodeInfo;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FSlateFontInfo FInfo;

	UFUNCTION(BlueprintCallable) void HandleBackgroundClick();
	UFUNCTION() void HandleHoverSFX();
	UFUNCTION() void SetButtonText(FText text);
	UFUNCTION() void SetButtonFont(FSlateFontInfo FontInfo);
	UFUNCTION() void SetButtonClickSFX(USoundBase* SFX);
	UFUNCTION() void SetSelected(bool bSelected);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Selection") FLinearColor NormalColor;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Selection") FLinearColor SelectedColor = FLinearColor(0.1f, 0.1f, 0.1f);

	UPROPERTY(EditAnywhere, Category = "Appearance", meta = (InlineEditConditionToggle)) bool bOverrideTextColor = false;
	UPROPERTY(EditAnywhere, Category = "Appearance", meta = (EditCondition = "bOverrideTextColor")) FSlateColor TextColor = FSlateColor(FLinearColor(FColor(236, 229, 211)));

	UPROPERTY(EditAnywhere, Category = "Appearance") bool bOverrideButtonStyle = false;
	UPROPERTY(EditAnywhere, Category = "Appearance", meta = (EditCondition = "bOverrideButtonStyle", EditConditionHides)) FLinearColor NormalFill = FLinearColor(FColor(36, 69, 47));
	UPROPERTY(EditAnywhere, Category = "Appearance", meta = (EditCondition = "bOverrideButtonStyle", EditConditionHides)) FLinearColor HoveredFill = FLinearColor(FColor(46, 88, 60));
	UPROPERTY(EditAnywhere, Category = "Appearance", meta = (EditCondition = "bOverrideButtonStyle", EditConditionHides)) FLinearColor PressedFill = FLinearColor(FColor(26, 42, 32));
	UPROPERTY(EditAnywhere, Category = "Appearance", meta = (EditCondition = "bOverrideButtonStyle", EditConditionHides)) FLinearColor OutlineColor = FLinearColor(FColor(36, 69, 47));
	UPROPERTY(EditAnywhere, Category = "Appearance", meta = (EditCondition = "bOverrideButtonStyle", EditConditionHides)) FLinearColor HoveredOutlineColor = FLinearColor(FColor(226, 180, 74));
	UPROPERTY(EditAnywhere, Category = "Appearance", meta = (EditCondition = "bOverrideButtonStyle", EditConditionHides, ClampMin = "0")) float OutlineWidth = 3.f;
	UPROPERTY(EditAnywhere, Category = "Appearance", meta = (EditCondition = "bOverrideButtonStyle", EditConditionHides, ClampMin = "0")) float CornerRadius = 10.f;

private:
	void ApplyAppearance();

};
