// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/ButtonBase.h"
#include "Audio/Interfaces/AudioManagerInterface.h"
#include "../SurvivalUnleashed.h"

DEFINE_LOG_CATEGORY_STATIC(LogButtonBase, Log, All);

namespace
{
	// Flat rounded box: tint is the fill, outline drawn inside the edge
	void StyleBrush(FSlateBrush& Brush, const FLinearColor& Fill, const FLinearColor& Outline, float Width, float Radius)
	{
		Brush.SetResourceObject(nullptr);
		Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
		Brush.TintColor = FSlateColor(Fill);
		Brush.OutlineSettings.Color = FSlateColor(Outline);
		Brush.OutlineSettings.Width = Width;
		Brush.OutlineSettings.CornerRadii = FVector4(Radius, Radius, Radius, Radius);
		Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	}
}

void UButtonBase::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (Info)
	{
		SetButtonText(CodeInfo);
		SetButtonFont(FInfo);
		SetButtonClickSFX(ButtonClickedSFX);
	}

	ApplyAppearance();
}

void UButtonBase::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (TheButton)
	{
		TheButton->OnClicked.AddDynamic(this, &UButtonBase::HandleBackgroundClick);
		TheButton->OnHovered.AddDynamic(this, &UButtonBase::HandleHoverSFX);
		NormalColor = TheButton->GetBackgroundColor();
	}
}

void UButtonBase::HandleBackgroundClick()
{
	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		if (CurrentButtonClicked) {

			I->PlaySound(CurrentButtonClicked);
		}
		else
		{
			UE_LOG(LogButtonBase, Error, TEXT("The SFX for Button Hover is not set or null!"));
		}
	}
	else
	{
		UE_LOG(LogButtonBase, Error, TEXT("No Audio Library Instance has been found!"));
	}

	CodeButtonClick.Broadcast();

}

void UButtonBase::HandleHoverSFX()
{
	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		if (ButtonHoverSFX) {
			I->PlaySound(ButtonHoverSFX);
		}
		else
		{
			UE_LOG(LogButtonBase, Error, TEXT("The SFX for Button Hover is not set or null!"));
		}
	}
	else
	{
		UE_LOG(LogButtonBase, Error, TEXT("No Audio Library Instance has been found!"));
	}
}

void UButtonBase::SetButtonText(FText text)
{
	Info->SetText(text);
}

void UButtonBase::SetButtonFont(FSlateFontInfo FontInfo)
{
	Info->SetFont(FontInfo);
}

void UButtonBase::SetButtonClickSFX(USoundBase* SFX)
{
	CurrentButtonClicked = SFX;
}

void UButtonBase::SetSelected(bool bSelected)
{
	if (TheButton)
	{
		TheButton->SetBackgroundColor(bSelected ? SelectedColor : NormalColor);
	}
}

void UButtonBase::ApplyAppearance()
{
	if (Info && bOverrideTextColor)
	{
		Info->SetColorAndOpacity(TextColor);
	}

	if (TheButton && bOverrideButtonStyle)
	{
		FButtonStyle Style = TheButton->GetStyle();
		StyleBrush(Style.Normal, NormalFill, OutlineColor, OutlineWidth, CornerRadius);
		StyleBrush(Style.Hovered, HoveredFill, HoveredOutlineColor, OutlineWidth, CornerRadius);
		StyleBrush(Style.Pressed, PressedFill, HoveredOutlineColor, OutlineWidth, CornerRadius);
		TheButton->SetStyle(Style);
	}
}