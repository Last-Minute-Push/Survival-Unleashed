// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/LoadingScreen.h"
#include "Components/TextBlock.h"

ULoadingScreen::ULoadingScreen()
{
	ZOrderLayer = 0;
}



void ULoadingScreen::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	TipText->SetText(ShakeandPickATip());

	PlayAnimation(LoadIconSpin, 0, 0);
}

FText ULoadingScreen::ShakeandPickATip()
{
	int TipIndex = rand() % (TipJar.Num() - 1) ;

	if (TipJar.IsValidIndex(TipIndex))
	{
		return TipJar[TipIndex];
	}

	return FText::FromString("Tip : Your Logic is stupid, check the LoadingScreen.cpp again dumbass!");
}
