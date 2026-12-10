// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/CharacterSelectMenu.h"
#include "UI/LoadingScreen.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Components/TextBlock.h"
#include "Actor/BalancedPlayerDataAsset.h"
#include "Components/Image.h"

DEFINE_LOG_CATEGORY_STATIC(LogCharacterSelect, Log, All);

UCharacterSelectMenu::UCharacterSelectMenu()
{
	ZOrderLayer = 0;
}

void UCharacterSelectMenu::NativePreConstruct()
{
	Super::NativePreConstruct();
	GI = Cast<UUGI_SUGameInstance>(GetGameInstance());
}

void UCharacterSelectMenu::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	GI = Cast<UUGI_SUGameInstance>(GetGameInstance());
	if (CharacterOption_1 && CharacterOption_2 && CharacterOption_3 && CharacterOption_4) {
		CharacterOption_1->CodeButtonClick.AddDynamic(this, &UCharacterSelectMenu::ChooseCharacterV);
		CharacterOption_2->CodeButtonClick.AddDynamic(this, &UCharacterSelectMenu::ChooseCharacterF);
		CharacterOption_3->CodeButtonClick.AddDynamic(this, &UCharacterSelectMenu::ChooseCharacterR);
		CharacterOption_4->CodeButtonClick.AddDynamic(this, &UCharacterSelectMenu::ChooseCharacterW);
		if (BackUpgradeButton && PlayButton && NormalDifficulty && HardDifficulty && GI) {
			//PlayButton->CodeButtonClick.AddDynamic(GI, &UUGI_SUGameInstance::LoadFirstLevel);
			//PlayButton is now binded to this new function, which spawns a widget that displays the loading screen.
			//After a half second delay, it should actually load the level. The reason is because on good hardware, it loads the level super fast.
			PlayButton->CodeButtonClick.AddDynamic(this, &UCharacterSelectMenu::CreateLoadingScreenandLoadFirstLevel);
			BackUpgradeButton->CodeButtonClick.AddDynamic(this, &UCharacterSelectMenu::BackButton);
			NormalDifficulty->CodeButtonClick.AddDynamic(this, &UCharacterSelectMenu::NormalDiffButton);
			HardDifficulty->CodeButtonClick.AddDynamic(this, &UCharacterSelectMenu::HardDiffButton);
		}
		if (CharacterImage2 && CharacterImage3 && CharacterImage4) {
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
				if (Data2 && Data3 && Data4) {
					CharacterOption_2->SetPriceText(FText::FromString("Cost: " + FString::FromInt((int)Data2->UnlockCost)));
					CharacterOption_3->SetPriceText(FText::FromString("Cost: " + FString::FromInt((int)Data3->UnlockCost)));
					CharacterOption_4->SetPriceText(FText::FromString("Cost: " + FString::FromInt((int)Data4->UnlockCost)));
				}
				if (GI->GetLastDifficulty() == GI->HardMulti) {
					HardDiffButton();
				}
				else {
					NormalDiffButton();
				}
			}
		}
		CharacterLock();
	}
	RefreshPoints();
	ShowSelection();
}

void UCharacterSelectMenu::CharacterLock()
{
	// The save is the only record of what's unlocked
	if (GI && CharacterOption_2 && CharacterOption_3 && CharacterOption_4)
	{
		CharacterOption_2->Locked = !GI->IsCharacterUnlocked(FName("CHR_Fighter"));
		CharacterOption_2->LockCheck();
		CharacterOption_3->Locked = !GI->IsCharacterUnlocked(FName("CHR_Ranger"));
		CharacterOption_3->LockCheck();
		CharacterOption_4->Locked = !GI->IsCharacterUnlocked(FName("CHR_Wizard"));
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
	if (GI)
	{
		ChooseOrUnlock(CharacterOption_2, Cast<UBalancedPlayerDataAsset>(GI->FighterData), FName("CHR_Fighter"));
	}
}

void UCharacterSelectMenu::ChooseCharacterR()
{
	if (GI)
	{
		ChooseOrUnlock(CharacterOption_3, Cast<UBalancedPlayerDataAsset>(GI->RangerData), FName("CHR_Ranger"));
	}
}

void UCharacterSelectMenu::ChooseCharacterW()
{
	if (GI)
	{
		ChooseOrUnlock(CharacterOption_4, Cast<UBalancedPlayerDataAsset>(GI->WizardData), FName("CHR_Wizard"));
	}
}

void UCharacterSelectMenu::BackButton()
{
	RemoveFromParent();
	OnClosed.Broadcast();
}

void UCharacterSelectMenu::NormalDiffButton()
{
	if (GI && NormalDifficulty && HardDifficulty) {
		GI->SetDifficultyNormal();
		NormalDifficulty->SetSelected(true);
		NormalDifficulty->TheButton->SetColorAndOpacity(NormalSelectedColor);
		HardDifficulty->SetSelected(false);
		HardDifficulty->TheButton->SetColorAndOpacity(HardUnselectedColor);
	}
}

void UCharacterSelectMenu::HardDiffButton()
{
	if (GI && NormalDifficulty && HardDifficulty) {
		GI->SetDifficultyHard();
		NormalDifficulty->SetSelected(false);
		NormalDifficulty->TheButton->SetColorAndOpacity(NormalUnselectedColor);
		HardDifficulty->SetSelected(true);
		HardDifficulty->TheButton->SetColorAndOpacity(HardSelectedColor);
	}
}

void UCharacterSelectMenu::CreateLoadingScreenandLoadFirstLevel()
{
	LoadingScreenHud = CreateWidget<ULoadingScreen>(GetOwningPlayer(), LoadScreenClass);

	if (LoadingScreenHud)
	{
		LoadingScreenHud->AddToViewport();
		GetOwningPlayer()->GetWorldTimerManager().SetTimer(Timer, this, &UCharacterSelectMenu::LoadLevelFromMenu, .5f);
	}
	else
	{
		UE_LOG(LogCharacterSelect, Error, TEXT("Could not create the Loading Screen Hud; is LoadScreenClass set?"));
		GI->LoadFirstLevel();
	}
}

void UCharacterSelectMenu::LoadLevelFromMenu()
{
	if (GI)
	{
		GI->LoadFirstLevel();
	}
}

void UCharacterSelectMenu::SetPointsText(int Ppoints)
{
	FText text;
	text = FText::FromString("Perma Points: " + FString::FromInt(Ppoints));
	if (Points) {
		Points->SetText(text);
	}
}

void UCharacterSelectMenu::SetCharSelText(FString name)
{
	FText text;
	text = FText::FromString("You have selected: " + name + "!");
	if (CharSelected) {
		CharSelected->SetText(text);
	}
}

void UCharacterSelectMenu::ShowSelection()
{
	if (!GI) {
		return;
	}

	if (GI->PlayerData == GI->VillagerData) {
		SetCharSelText("Villager");
	}
	else if (GI->PlayerData == GI->FighterData) {
		SetCharSelText("Fighter");
	}
	else if (GI->PlayerData == GI->RangerData) {
		SetCharSelText("Ranger");
	}
	else if (GI->PlayerData == GI->WizardData) {
		SetCharSelText("Wizard");
	}

	// Light up the picked card, clear the rest
	if (CharacterOption_1 && CharacterOption_2 && CharacterOption_3 && CharacterOption_4) {
		CharacterOption_1->SetSelected(GI->PlayerData == GI->VillagerData);
		CharacterOption_2->SetSelected(GI->PlayerData == GI->FighterData);
		CharacterOption_3->SetSelected(GI->PlayerData == GI->RangerData);
		CharacterOption_4->SetSelected(GI->PlayerData == GI->WizardData);
		
	}
}

void UCharacterSelectMenu::RefreshPoints()
{
	if (Points && GI) {
		SetPointsText(GI->GetUpgradePoints());
	}
}

void UCharacterSelectMenu::ChooseOrUnlock(UCharacterButton* Option, UBalancedPlayerDataAsset* Data, FName CharacterId)
{
	if (!GI || !Option || !Data) {
		return;

	}

	if (Option->Locked) {
		GI->TryUnlockCharacter(CharacterId, Data->UnlockCost);
		CharacterLock();

	}

	// Picks it as soon as it's unlocked, including on the click that bought it
	if (!Option->Locked) {
		GI->PlayerData = Data;

	}

	ShowSelection();
	RefreshPoints();
}