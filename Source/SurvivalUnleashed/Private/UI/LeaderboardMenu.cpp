// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/LeaderboardMenu.h"
#include "UI/ButtonBase.h"
#include "Framework/UGI_SUGameInstance.h"
#include "Components/VerticalBox.h"
#include "Components/HorizontalBox.h"
#include "Components/EditableTextBox.h"
#include "Components/Overlay.h"
#include "Components/TextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogLeaderboard, Log, All);

void ULeaderboardMenu::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (UUGI_SUGameInstance* GI = Cast<UUGI_SUGameInstance>(GetGameInstance()))
	{
		BackButton->CodeButtonClick.AddDynamic(this, &ULeaderboardMenu::OnLeaderClosed);
		DisplayLeaderboard(GI->GetLeaderboard());
	}
}

void ULeaderboardMenu::DisplayLeaderboard(TArray<FLeaderboardEntry> Leaderboard)
{
	for (int i = 0; i < Leaderboard.Num(); i++)
	{
		if (Leaderboard.IsValidIndex(i))
		{
			UOverlay* Over = Cast<UOverlay>(LeaderboardBox->GetChildAt(i+1));
			if (Over)
			{
				 UHorizontalBox* InfoBox = Cast<UHorizontalBox>(Over->GetChildAt(1));
				 if (InfoBox) {
					 UTextBlock* TimeText = Cast<UTextBlock>(InfoBox->GetChildAt(1));
					 UTextBlock* KillsText = Cast<UTextBlock>(InfoBox->GetChildAt(2));
					 UTextBlock* ScoreText = Cast<UTextBlock>(InfoBox->GetChildAt(3));
					 UTextBlock* LevelText = Cast<UTextBlock>(InfoBox->GetChildAt(4));
					 UTextBlock* CharacterText = Cast<UTextBlock>(InfoBox->GetChildAt(5));
					 UTextBlock* DifficultText = Cast<UTextBlock>(InfoBox->GetChildAt(6));
					 UTextBlock* DateText = Cast<UTextBlock>(InfoBox->GetChildAt(7));

					 if (TimeText && KillsText && ScoreText && LevelText && CharacterText && DifficultText && DateText)
					 {
						 FTimespan CurrentSeconds = FTimespan::FromSeconds(Leaderboard[i].TimeSurvived);
						 TimeText->SetText(FText::AsTimespan(CurrentSeconds));
						 KillsText->SetText(FText::AsNumber(Leaderboard[i].Kills));
						 ScoreText->SetText(FText::AsNumber(Leaderboard[i].Score));
						 LevelText->SetText(FText::AsNumber(Leaderboard[i].LevelReached));
						 CharacterText->SetText(ChangeCharacterID(Leaderboard[i].Character));
						 DifficultText->SetText(FText::FromName(Leaderboard[i].Difficulty));
						 DateText->SetText(FText::AsDate(Leaderboard[i].Date));

						 if (Leaderboard[i].Difficulty == FName("Normal"))
						 {
							 DifficultText->SetColorAndOpacity(NormalModeColor);
						 }
						 else
						 {
							 DifficultText->SetColorAndOpacity(HardModeColor);
						 }
					 }
					 else
					 {
						 UE_LOG(LogLeaderboard, Error, TEXT("One of the children of Horizontal Box didn't cast to Text Block"));
					 }
				 }
				 else
				 {
					 UE_LOG(LogLeaderboard, Error, TEXT("Overlay child not cast to Horizontal Box"));
				 }
			}
			else
			{
				UE_LOG(LogLeaderboard, Error, TEXT("Overlay wasn't cast"));
			}
		}
	}
}

void ULeaderboardMenu::OnLeaderClosed()
{
	RemoveFromParent();
}

FText ULeaderboardMenu::ChangeCharacterID(FName CharacterID)
{
	if (CharacterID == FName("CHR_Villager"))
	{
		return FText::FromString("Villager");
	}
	if (CharacterID == FName("CHR_Ranger"))
	{
		return FText::FromString("Ranger");
	}
	if (CharacterID == FName("CHR_Wizard"))
	{
		return FText::FromString("Wizard");
	}
	if (CharacterID == FName("CHR_Fighter"))
	{
		return FText::FromString("Fighter");
	}

	return FText::GetEmpty();
}
