// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/MainMenu.h"
#include "UI/ButtonBase.h"
#include "UI/OptionsMenuBase.h"
#include "UI/PermaUpgradeMenu.h"
#include "Components/Image.h"
#include "UI/CharacterSelectMenu.h"
#include "UI/Credits.h"
#include "UI/QuitConfirmation.h"
#include "UI/LoadingScreen.h"
#include "UI/LeaderboardMenu.h"
#include "Framework/UPC_SUMainMenuPlayerController.h"
#include "Core/SUSaveGame.h"
#include "Components/TextBlock.h"
#include "Audio/Interfaces/AudioManagerInterface.h"
#include"../SurvivalUnleashed.h"

DEFINE_LOG_CATEGORY_STATIC(LogMainMenu, Log, All);

void UMainMenu::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (UUGI_SUGameInstance* GI = Cast<UUGI_SUGameInstance>(GetGameInstance()))
	{
		if (GI->GetSaveData() == nullptr) {
			GI->LoadOrCreateSave();
			UE_LOG(LogMainMenu, Error, TEXT("SaveData was Null!"));
		}
	}

	PlayAnimation(OpenFade);
	
	if (GetOwningLocalPlayer()->GetPlayerController(GetWorld()))
	{
		MainMenuController = Cast<AUPC_SUMainMenuPlayerController>(GetOwningLocalPlayer()->GetPlayerController(GetWorld()));
	}

	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		I->PlayMusic(I->GetLibrary()->BGM_MainMenuSong);
	}

	if (UUGI_SUGameInstance* GI = Cast<UUGI_SUGameInstance>(GetGameInstance()))
	{
		if (PlayButton && QuitButton && PlayButton && SettingsButton && UpgradeButton && QuitButton && CreditsButton)
		{
			PlayButton->CodeButtonClick.AddDynamic(this, &UMainMenu::PlayButtonPressed);
			UpgradeButton->CodeButtonClick.AddDynamic(this, &UMainMenu::UpgradeButtonPressed);
			SettingsButton->CodeButtonClick.AddDynamic(this, &UMainMenu::SettingsButtonPressed);
			LeaderboardButton->CodeButtonClick.AddDynamic(this, &UMainMenu::LeaderboardButtonPressed);
			QuitButton->CodeButtonClick.AddDynamic(this, &UMainMenu::QuitButtonPressed);
			CreditsButton->CodeButtonClick.AddDynamic(this, &UMainMenu::CreditsButtonPressed);
		}
		else UE_LOG(LogMainMenu, Error, TEXT("PlayButton and/or QuitButton not bound to the widget!"));
	}
	else UE_LOG(LogMainMenu, Error, TEXT("Failed to cast the GameInstance because of an incorrect socketed GameInstance!"));

	ZOrderLayer = 0;
}

void UMainMenu::NativeConstruct()
{
	Super::NativeConstruct();

	RefreshPersonalBest();
	if (UUGI_SUGameInstance* GI = Cast<UUGI_SUGameInstance>(GetGameInstance()))
	{
		RefreshUpgradePoints(GI->GetUpgradePoints());
		GI->OnUpgradePointsChanged.AddUObject(this, &UMainMenu::RefreshUpgradePoints);
	}
}

void UMainMenu::NativeDestruct()
{
	// The game instance outlives this menu
	if (UUGI_SUGameInstance* GI = Cast<UUGI_SUGameInstance>(GetGameInstance()))
	{
		GI->OnUpgradePointsChanged.RemoveAll(this);
	}
	Super::NativeDestruct();
}

void UMainMenu::RefreshPersonalBest()
{
	if (!PersonalBest_TextBlock)
	{
		return;
	}

	const UUGI_SUGameInstance* GI = Cast<UUGI_SUGameInstance>(GetGameInstance());
	const USUSaveGame* Save = GI ? GI->GetSaveData() : nullptr;
	if (!Save || Save->BestTime <= 0.f)
	{
		PersonalBest_TextBlock->SetVisibility(ESlateVisibility::Collapsed); // no runs yet
		return;
	}

	const int32 Seconds = FMath::FloorToInt(Save->BestTime);
	const FText Time = FText::FromString(FString::Printf(TEXT("%d:%02d"), Seconds / 60, Seconds % 60));
	PersonalBest_TextBlock->SetText(FText::Format(INVTEXT("Best time: {0}  �  Most kills: {1}  �  Highest level: {2}"),
		Time, FText::AsNumber(Save->BestKills), FText::AsNumber(Save->BestLevel)));
	PersonalBest_TextBlock->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UMainMenu::RefreshUpgradePoints(int32 Points)
{
	if (!UpgradePoints_TextBlock)
	{
		return;
	}

	if (Points <= 0)
	{
		UpgradePoints_TextBlock->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	UpgradePoints_TextBlock->SetText(FText::Format(INVTEXT("{0} upgrade {0}|plural(one=point,other=points) to spend"), Points));
	UpgradePoints_TextBlock->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UMainMenu::PlayButtonPressed()
{
	if (LoadingScreenClass)
	{
		LoadingScreenHud = CreateWidget<ULoadingScreen>(GetOwningPlayer(), LoadingScreenClass);

		if (LoadingScreenHud)
		{
			LoadingScreenHud->AddToViewport();
			GetOwningPlayer()->GetWorldTimerManager().SetTimer(LoadTimerHandle, this, &UMainMenu::CreateCharacterMenu, .5f);
		}
		else
		{
			UE_LOG(LogMainMenu, Error, TEXT("Loading Screen Hud has not been properly created. Check back on PlayButtonPressed Function in MainMenu.cpp"))
		}
	}
	else
	{
		UE_LOG(LogMainMenu, Error, TEXT("The Loading Screen Class is not set.Please check the Main Menu Blueprint and make sure the class is set!"))
	}
}

void UMainMenu::CreateCharacterMenu()
{
	if (!CharacterSelectHud)
	{
		CharacterSelectHud = CreateWidget<UCharacterSelectMenu>(GetOwningPlayer(), CharSelectHUDClass);
		if (!CharacterSelectHud)
		{
			UE_LOG(LogMainMenu, Error, TEXT("Could not create the Character Select menu; is CharSelectClass set?"));
			return;
		}
		UUGI_SUGameInstance* GI = Cast<UUGI_SUGameInstance>(GetGameInstance());
		if (CharacterSelectHud->PlayButton) {
			CharacterSelectHud->PlayButton->CodeButtonClick.AddUniqueDynamic(this, &UMainMenu::EndMainMenuMusic);
			//CharacterSelectHud->PlayButton->CodeButtonClick.AddUniqueDynamic(GI, &UUGI_SUGameInstance::LoadFirstLevel);
		}
		CharacterSelectHud->SetIsFocusable(true);
		CharacterSelectHud->OnClosed.AddDynamic(this, &UMainMenu::UnHideMainMenuButtons);
	}

	SetVisibility(ESlateVisibility::Collapsed); // hide the main menu
	CharacterSelectHud->RefreshPoints();
	CharacterSelectHud->AddToViewport();

	if (LoadingScreenHud)
	{
		LoadingScreenHud->RemoveFromParent();
	}
}

void UMainMenu::SettingsButtonPressed()
{
	if (!OptionHud)
	{
		OptionHud = CreateWidget<UOptionsMenuBase>(GetOwningPlayer(), OptionHUDClass);
		if (!OptionHud)
		{
			UE_LOG(LogMainMenu, Error, TEXT("Could not create the Options menu; is OptionHUDClass set?"));
			return;
		}
		OptionHud->SetIsFocusable(true);
		OptionHud->OnClosed.AddDynamic(this, &UMainMenu::UnHideMainMenuButtons);
	}

	SetVisibility(ESlateVisibility::Collapsed); // hide the main menu
	OptionHud->AddToViewport();
}

void UMainMenu::UpgradeButtonPressed()
{
	if (!UpgradeHud)
	{
		UpgradeHud = CreateWidget<UPermaUpgradeMenu>(GetOwningPlayer(), UpgradeHUDClass);
		if (!UpgradeHud)
		{
			UE_LOG(LogMainMenu, Error, TEXT("Could not create the Upgrade menu; is UpgradeHUDClass set?"));
			return;
		}
		UpgradeHud->SetIsFocusable(true);
		UpgradeHud->OnUpgradeClose.AddDynamic(this, &UMainMenu::UnHideMainMenuButtons);
	}

	SetVisibility(ESlateVisibility::Collapsed); // hide the main menu
	UpgradeHud->AddToViewport();
}

void UMainMenu::EndMainMenuMusic()
{

	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		if (I->GetLibrary()->BGM_MainMenuSong) {
			I->StopMusic();
		}
		else
		{
			UE_LOG(LogMainMenu, Error, TEXT("BGM_TestSong4 is not set or null!"))
		}
	}
	else
	{
		UE_LOG(LogMainMenu, Error, TEXT("No Audio Library Instance has been found!"))
	}
}

void UMainMenu::CreditsButtonPressed()
{
	if (!CreditsHud)
	{
		CreditsHud = CreateWidget<UCredits>(GetOwningPlayer(), CreditsHUDClass);
		if (!CreditsHud)
		{
			UE_LOG(LogMainMenu, Error, TEXT("Could not create the Upgrade menu; is UpgradeHUDClass set?"));
			return;
		}
		CreditsHud->SetIsFocusable(true);
		CreditsHud->OnCreditsClose.AddDynamic(this, &UMainMenu::UnHideMainMenuButtons);
	}

	SetVisibility(ESlateVisibility::Collapsed); // hide the main menu
	CreditsHud->AddToViewport();
}

void UMainMenu::QuitButtonPressed()
{
	if (!QuitHud)
	{
		QuitHud = CreateWidget<UQuitConfirmation>(GetOwningPlayer(), QuitHUDClass);
		if (!QuitHud)
		{
			UE_LOG(LogMainMenu, Error, TEXT("Could not create the Quit menu; is QuitHUDClass set?"));
			return;
		}
		QuitHud->SetIsFocusable(true);
		QuitHud->SetKeyboardFocus();
		QuitHud->OnQuitClosed.AddDynamic(this, &UMainMenu::UnHideMainMenuButtons);
		if (MainMenuController)
		{
			MainMenuController->OnExitHUD.AddDynamic(QuitHud, &UQuitConfirmation::NoButtonPressed);
		}
	}

	SetVisibility(ESlateVisibility::Collapsed); // hide the main menu
	QuitHud->AddToViewport();
}

void UMainMenu::LeaderboardButtonPressed()
{
	if (!LeaderboardScreenHud)
	{
		LeaderboardScreenHud = CreateWidget<ULeaderboardMenu>(GetOwningPlayer(), LeaderboardScreenClass);
		if (!LeaderboardScreenHud)
		{
			UE_LOG(LogMainMenu, Error, TEXT("Could not create the Leaderboard menu; is LeaderboardScreenClass set?"));
			return;
		}

		LeaderboardScreenHud->BackButton->CodeButtonClick.AddDynamic(this, &UMainMenu::UnHideMainMenuButtons);

		LeaderboardScreenHud->SetIsFocusable(true);
		LeaderboardScreenHud->SetKeyboardFocus();
	}

	SetVisibility(ESlateVisibility::Collapsed); // hide the main menu
	LeaderboardScreenHud->AddToViewport();
}

void UMainMenu::UnHideMainMenuButtons()
{
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UMainMenu::Testing()
{
	UE_LOG(LogMainMenu, Error, TEXT("Testing Input Baby!!!"))
}
