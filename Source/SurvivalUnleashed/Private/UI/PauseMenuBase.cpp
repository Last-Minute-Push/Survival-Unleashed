// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/PauseMenuBase.h"
#include "Actor/UC_Player.h"
#include "EngineUtils.h"
#include "UI/ButtonBase.h"
#include "UI/MenuConfirmation.h"
#include "../SurvivalUnleashed.h"
#include "Framework/UGM_SUPlayAreaGameMode.h"
#include "Utility/PlayerStatsComponent.h"
#include "Core/SUSaveGame.h"
#include "Core/RunResults.h"
#include "Components/TextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogPauseMenuBase, Log, All);

UPauseMenuBase::UPauseMenuBase()
{
	ZOrderLayer = 2;
}

void UPauseMenuBase::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	
	PlayerPawn = Cast<AUC_Player>(GetOwningPlayerPawn());

	if (UUGI_SUGameInstance* GI = Cast<UUGI_SUGameInstance>(GetGameInstance()))
	{
		if (ContinueButton && QuitButton && OptionsButton)
		{
			ContinueButton->CodeButtonClick.AddDynamic(this, &UPauseMenuBase::ResumeGame);
			OptionsButton->CodeButtonClick.AddDynamic(this, &UPauseMenuBase::OptionsButtonPressed);
			QuitButton->CodeButtonClick.AddDynamic(this, &UPauseMenuBase::MenuButtonPressed);
		}
		else UE_LOG(LogPauseMenuBase, Error, TEXT("PlayButton and/or QuitButton not bound to the widget!"));
	}
	else UE_LOG(LogPauseMenuBase, Error, TEXT("Failed to cast the GameInstance because of an incorrect socketed GameInstance!"));
}

void UPauseMenuBase::NativeConstruct()
{
	Super::NativeConstruct();
	RefreshRunInfo();
}

void UPauseMenuBase::RefreshRunInfo()
{
	if (!RunInfoLabels_TextBlock || !RunInfoValues_TextBlock)
	{
		return;
	}

	if (!PlayerPawn)
	{
		PlayerPawn = Cast<AUC_Player>(GetOwningPlayerPawn());
	}
	const AUGM_SUPlayAreaGameMode* GameMode = GetWorld()->GetAuthGameMode<AUGM_SUPlayAreaGameMode>();
	UPlayerStatsComponent* Stats = PlayerPawn ? PlayerPawn->GetPlayerStatsComp() : nullptr;
	if (!GameMode || !Stats)
	{
		return;
	}

	auto FormatTime = [](float InSeconds)
		{
			const int32 Seconds = FMath::FloorToInt(InSeconds);
			return FString::Printf(TEXT("%d:%02d"), Seconds / 60, Seconds % 60);
		};
	auto Number = [](int32 Value) { return FText::AsNumber(Value).ToString(); };

	FRunResults SoFar;
	SoFar.TimeSurvived = GameMode->GetRunTime();
	SoFar.Kills = GameMode->GetRunKills();
	SoFar.ElitesKilled = GameMode->GetRunEliteKills();
	SoFar.BossesKilled = GameMode->GetRunBossKills();
	SoFar.LevelReached = Stats->GetCurrLevel();

	const UUGI_SUGameInstance* GI = Cast<UUGI_SUGameInstance>(GetGameInstance());
	const float Multiplier = GI ? GI->DifficultyMultiplier : 1.f;
	const int32 PointsSoFar = FMath::FloorToInt(SoFar.CalculatePoints() * Multiplier);
	const int32 Focus = FMath::RoundToInt(Stats->GetIntelligence() + Stats->GetBarbaric() + Stats->GetModern());

	FString Time = FormatTime(SoFar.TimeSurvived);
	const USUSaveGame* Save = GI ? GI->GetSaveData() : nullptr;
	if (Save && Save->BestTime > 0.f)
	{
		Time += FString::Printf(TEXT("  (best %s)"), *FormatTime(Save->BestTime));
	}

	RunInfoLabels_TextBlock->SetText(FText::FromString(
		TEXT("Time\nLevel\nKills\nElites\nBosses defeated\nFocus points\nUpgrade points so far")));
	RunInfoValues_TextBlock->SetText(FText::FromString(FString::Printf(TEXT("%s\n%s\n%s\n%s\n%s\n%s\n+%s"),
		*Time, *Number(SoFar.LevelReached), *Number(SoFar.Kills), *Number(SoFar.ElitesKilled),
		*Number(SoFar.BossesKilled), *Number(Focus), *Number(PointsSoFar))));
}

void UPauseMenuBase::ResumeGame()
{
	for (TActorIterator<AUC_Player> It(GetWorld()); It; ++It)
	{
		AUC_Player* Player = *It;
		if (Player)
		{
			Player->ResumeGame();
		}
	}
}

void UPauseMenuBase::OptionsButtonPressed()
{
	// Created and bound once, then reused every time Options opens
	if (!OptionHud)
	{
		OptionHud = CreateWidget<UOptionsMenuBase>(GetOwningPlayer(), OptionHUDClass);
		if (!OptionHud)
		{
			UE_LOG(LogPauseMenuBase, Error, TEXT("Could not create the Options menu; is OptionHUDClass set?"));
			return;
		}
		OptionHud->OnClosed.AddDynamic(this, &UPauseMenuBase::UnHidePauseButtons);
	}

	SetVisibility(ESlateVisibility::Collapsed); // hide the pause menu
	OptionHud->AddToViewport();
}

void UPauseMenuBase::MenuButtonPressed()
{
	if (!MenuHud)
	{
		MenuHud = CreateWidget<UMenuConfirmation>(GetOwningPlayer(), MenuHUDClass);
		if (!MenuHud)
		{
			UE_LOG(LogPauseMenuBase, Error, TEXT("Could not create the Menu HUD; is MenuHUDClass set?"));
			return;
		}
		MenuHud->bIsFocusable = true;
		MenuHud->OnMenuClosed.AddDynamic(this, &UPauseMenuBase::UnHidePauseButtons);
		PlayerPawn->OnResume.BindUFunction(MenuHud, "NoMenuButtonPressed");
	}

	SetVisibility(ESlateVisibility::Collapsed); // hide the pause menu
	MenuHud->AddToViewport();
}

void UPauseMenuBase::UnHidePauseButtons()
{
	SetVisibility(ESlateVisibility::SelfHitTestInvisible); // a UserWidget's default visibility
}

void UPauseMenuBase::NativeDestruct()
{
	// Unpausing with Esc while Options is open removes the pause menu: close Options too,
	// and make sure the pause menu isn't still hidden the next time the game is paused
	if (OptionHud && OptionHud->IsInViewport())
	{
		OptionHud->RemoveFromParent();
	}
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	Super::NativeDestruct();
}