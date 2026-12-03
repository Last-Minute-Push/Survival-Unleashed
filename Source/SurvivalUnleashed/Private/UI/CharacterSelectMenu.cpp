// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/CharacterSelectMenu.h"
#include "Components/TextBlock.h"
#include "Actor/BalancedPlayerDataAsset.h"
#include "Components/Image.h"


void UCharacterSelectMenu::NativePreConstruct()
{
	GI = Cast<UUGI_SUGameInstance>(GetGameInstance());
}

void UCharacterSelectMenu::NativeOnInitialized()
{
	GI = Cast<UUGI_SUGameInstance>(GetGameInstance());
	if (CharacterOption_1 && CharacterOption_2 && CharacterOption_3 && CharacterOption_4) {
		CharacterOption_1->CodeButtonClick.AddDynamic(this, &UCharacterSelectMenu::ChooseCharacterV);
		CharacterOption_2->CodeButtonClick.AddDynamic(this, &UCharacterSelectMenu::ChooseCharacterF);
		CharacterOption_3->CodeButtonClick.AddDynamic(this, &UCharacterSelectMenu::ChooseCharacterR);
		CharacterOption_4->CodeButtonClick.AddDynamic(this, &UCharacterSelectMenu::ChooseCharacterW);
		if (BackUpgradeButton && PlayButton && GI) {
			PlayButton->CodeButtonClick.AddDynamic(GI, &UUGI_SUGameInstance::LoadFirstLevel);
			BackUpgradeButton->CodeButtonClick.AddDynamic(this, &UCharacterSelectMenu::BackButton);
		}
		if (CharacterImage2&& CharacterImage3 && CharacterImage4 ){
			CharacterOption_2->CharacterImage->SetBrushFromTexture(CharacterImage2);
			CharacterOption_3->CharacterImage->SetBrushFromTexture(CharacterImage3);
			CharacterOption_4->CharacterImage->SetBrushFromTexture(CharacterImage4);
			if (GI) {
				UBalancedPlayerDataAsset* Data2 = Cast<UBalancedPlayerDataAsset>(GI->FighterData);
				UBalancedPlayerDataAsset* Data3 = Cast<UBalancedPlayerDataAsset>(GI->RangerData);
				UBalancedPlayerDataAsset* Data4 = Cast<UBalancedPlayerDataAsset>(GI->WizardData);
				if (GI->GetLastCharacter() == FName("CHR_Villager")) {
					GI->PlayerData = GI->VillagerData;
				}
				if (GI->GetLastCharacter() == FName("CHR_Fighter")) {
					GI->PlayerData = GI->FighterData;
				}
				if (GI->GetLastCharacter() == FName("CHR_Ranger")) {
					GI->PlayerData = GI->RangerData;
				}
				if (GI->GetLastCharacter() == FName("CHR_Wizard")) {
					GI->PlayerData = GI->WizardData;
				}
				if (GI->IsCharacterUnlocked(FName("CHR_Fighter"))) {
					Data2->Unlocked = true;
				}
				if (GI->IsCharacterUnlocked(FName("CHR_Ranger"))) {
					Data3->Unlocked = true;
				}
				if (GI->IsCharacterUnlocked(FName("CHR_Wizard"))) {
					Data4->Unlocked = true;
				}
				CharacterOption_2->SetPriceText(FText::FromString("Cost: " + FString::FromInt((int)Data2->UnlockCost)));
				CharacterOption_3->SetPriceText(FText::FromString("Cost: " + FString::FromInt((int)Data3->UnlockCost)));
				CharacterOption_4->SetPriceText(FText::FromString("Cost: " + FString::FromInt((int)Data4->UnlockCost)));
			}
		}
		CharacterLock();
	}
	RefreshPoints();
	ShowSelection();
}

void UCharacterSelectMenu::CharacterLock()
{
	if (CharacterOption_2 && CharacterOption_3 && CharacterOption_4) {
		UBalancedPlayerDataAsset* Data2 = Cast<UBalancedPlayerDataAsset>(GI->FighterData);
		UBalancedPlayerDataAsset* Data3 = Cast<UBalancedPlayerDataAsset>(GI->RangerData);
		UBalancedPlayerDataAsset* Data4 = Cast<UBalancedPlayerDataAsset>(GI->WizardData);
		if (Data2->Unlocked) {
			CharacterOption_2->Locked = false;
		}
		CharacterOption_2->LockCheck();
		if (Data3->Unlocked) {
			CharacterOption_3->Locked = false;
		}
		CharacterOption_3->LockCheck();
		if (Data4->Unlocked) {
			CharacterOption_4->Locked = false;
		}
		CharacterOption_4->LockCheck();
	}
}

void UCharacterSelectMenu::ChooseCharacterV()
{

	if (GI) {
		GI->PlayerData = GI->VillagerData;
	}
	ShowSelection();
	RefreshPoints();
}

void UCharacterSelectMenu::ChooseCharacterF()
{
	if (CharacterOption_2->Locked) {
		UBalancedPlayerDataAsset* Data = Cast<UBalancedPlayerDataAsset>(GI->FighterData);

		GI->TryUnlockCharacter(FName("CHR_Fighter"), Data->UnlockCost);
		CharacterLock();
	}
	else {
		if (GI) {
			GI->PlayerData = GI->FighterData;
		}
	}
	ShowSelection();
	RefreshPoints();
}

void UCharacterSelectMenu::ChooseCharacterR()
{
	if (CharacterOption_3->Locked) {

		UBalancedPlayerDataAsset* Data = Cast<UBalancedPlayerDataAsset>(GI->RangerData);

		GI->TryUnlockCharacter(FName("CHR_Ranger"), Data->UnlockCost);
		CharacterLock();
	}
	else {
		if (GI) {
			GI->PlayerData = GI->RangerData;
		}
	}
	ShowSelection();
	RefreshPoints();
}

void UCharacterSelectMenu::ChooseCharacterW()
{
	if (CharacterOption_4->Locked) {

		UBalancedPlayerDataAsset* Data = Cast<UBalancedPlayerDataAsset>(GI->WizardData);
		GI->TryUnlockCharacter(FName("CHR_Wizard"), Data->UnlockCost);
		CharacterLock();
	}
	else {
		if (GI) {
			GI->PlayerData = GI->WizardData;
		}
	}
	ShowSelection();
	RefreshPoints();
}

void UCharacterSelectMenu::BackButton()
{
	RemoveFromParent();
	OnClosed.Broadcast();
}


void UCharacterSelectMenu::SetPointsText(int Ppoints)
{
	FText text;
	text = FText::FromString("Perma Points: " + FString::SanitizeFloat(Ppoints));
	if (Points) {
		Points->SetText(text);
	}
}

void UCharacterSelectMenu::SetCharSelText(FString name)
{
	FText text;
	text = FText::FromString("You have selected: " + name +"!");
	if (CharSelected) {
		CharSelected->SetText(text);
	}
}

void UCharacterSelectMenu::ShowSelection()
{
	if (GI->PlayerData == GI->VillagerData) {
		SetCharSelText("Villager");
	}
	else if (GI->PlayerData == GI->FighterData) {
		SetCharSelText("Fighter");
	}
	else if (GI->PlayerData == GI->RangerData) {
		SetCharSelText("Ranger");
	}
	else {
		SetCharSelText("Wizard");
	}
}

void UCharacterSelectMenu::RefreshPoints()
{
	if (Points) {
		SetPointsText(GI->GetUpgradePoints());
	}
}
