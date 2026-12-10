// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/ResultsBase.h"
#include "UI/ButtonBase.h"
#include "Audio/Interfaces/AudioManagerInterface.h"

namespace
{
	FString FormatTime(float Seconds)
	{
		const int32 Total = FMath::Max(0, FMath::FloorToInt(Seconds));
		return FString::Printf(TEXT("%d:%02d"), Total / 60, Total % 60);
	}

	// Sets a line, and hides it when there's nothing to say
	void SetLine(UTextBlock* Block, const FString& Text)
	{
		if (!Block) return;
		Block->SetText(FText::FromString(Text));
		Block->SetVisibility(Text.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}

UResultsBase::UResultsBase()
{
	ZOrderLayer = 2;
}

void UResultsBase::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	UUGI_SUGameInstance* GameInsta = Cast<UUGI_SUGameInstance>(GetGameInstance());

	if (GameInsta)
	{
		QuitButton->CodeButtonClick.AddDynamic(this, &UResultsBase::StopResultsMusic);
		QuitButton->CodeButtonClick.AddDynamic(GameInsta, &UUGI_SUGameInstance::QuitToMenu);
		AgainButton->CodeButtonClick.AddDynamic(this, &UResultsBase::StopResultsMusic);
		AgainButton->CodeButtonClick.AddDynamic(GameInsta, &UUGI_SUGameInstance::ReloadLevel);
	}
	else
	{
		//UE_LOG(Game, Log, TEXT(">>>>Error: Wrong Game Instance"))
	}
}

void UResultsBase::ShowResults(const FRunResults& R, int32 TotalPoints)
{
	// Title: VICTORY in gold for a win, otherwise the usual title
	if (Title_TextBlock)
	{
		Title_TextBlock->SetText(FText::FromString(R.bVictory ? TEXT("VICTORY") : TEXT("DEATH UNLEASHED")));
		Title_TextBlock->SetColorAndOpacity(R.bVictory ? GoldColor : BoneColor);
	}

	// Banner: a new best in gold, otherwise how far short (a first run always counts as a new best)
	if (Banner_TextBlock)
	{
		Banner_TextBlock->SetText(FText::FromString(R.bNewPersonalBest ? FString(TEXT("NEW PERSONAL BEST!"))
			: FString::Printf(TEXT("%s short of your best"), *FormatTime(R.PreviousBestTime - R.TimeSurvived))));
		Banner_TextBlock->SetColorAndOpacity(R.bNewPersonalBest ? GoldColor : BoneColor);
	}
	SetLine(EndedBy_TextBlock, R.EndedBy.IsEmpty() ? FString() : FString::Printf(TEXT("Ended by %s"), *R.EndedBy.ToString()));

	// Run stats: time next to the best, then level, kills, bosses and focus
	SetLine(Timer_TextBlock, FString::Printf(TEXT("Time survived: %s   %s"), *FormatTime(R.TimeSurvived),
		R.TimeSurvived > R.PreviousBestTime ? TEXT("New best!") : *FString::Printf(TEXT("(best %s)"), *FormatTime(R.PreviousBestTime))));
	SetLine(LevelReached_TextBlock, FString::Printf(TEXT("Level reached: %d%s"), R.LevelReached,
		R.LevelReached > R.PreviousBestLevel ? TEXT("   New best!") : TEXT("")));
	SetLine(EnemyKilled_TextBlock, FString::Printf(TEXT("Enemies killed: %s%s"), *FText::AsNumber(R.Kills).ToString(),
		R.Kills > R.PreviousBestKills ? TEXT("   New best!") : TEXT("")));
	SetLine(Bosses_TextBlock, FString::Printf(TEXT("Bosses defeated: %d"), R.BossesKilled));
	SetLine(Focus_TextBlock, FString::Printf(TEXT("Focus points spent: %d"), R.FocusPointsSpent));

	// Points by source, in two columns so the numbers line up. Time and kills always show; the rest only when earned.
	FString Labels, Values;
	const auto AddSource = [&Labels, &Values](const TCHAR* Label, int32 Points, bool bAlways)
		{
			if (Points <= 0 && !bAlways) return;
			Labels += FString(Label) + TEXT("\n");
			Values += FString::Printf(TEXT("+%d\n"), Points);
		};
	AddSource(TEXT("Time survived"), R.GetTimePoints(), true);
	AddSource(TEXT("Kills"), R.GetKillPoints(), true);
	AddSource(TEXT("Elites"), R.GetElitePoints(), false);
	AddSource(TEXT("Bosses"), R.GetBossPoints(), false);
	AddSource(TEXT("Gaia's Avatar defeated"), R.GetVictoryPoints(), false);
	AddSource(TEXT("Hard difficulty"), R.PointsEarned - R.CalculatePoints(), false); // the multiplier's share
	Labels.TrimEndInline();
	Values.TrimEndInline();
	SetLine(PointsLabels_TextBlock, Labels);
	SetLine(PointsValues_TextBlock, Values);

	SetLine(PointsTotal_TextBlock, FString::Printf(TEXT("+%d upgrade points   ·   %d total"), R.PointsEarned, TotalPoints));
	SetLine(Leaderboard_TextBlock, R.LeaderboardRank > 0 ? FString::Printf(TEXT("#%d on your leaderboard"), R.LeaderboardRank) : FString());

	// The breakdown replaces the old single Score line; it stays as a fallback until the new blocks are in the widget
	SetLine(Score_TextBlock, PointsTotal_TextBlock ? FString() : FString::Printf(TEXT("Score: %d"), R.PointsEarned));
}

void UResultsBase::SetTextTimer(FText timer)
{
	Timer_TextBlock->SetText(timer);
}

void UResultsBase::SetTextEnemyKilled(FText enemy)
{
	EnemyKilled_TextBlock->SetText(enemy);
}

void UResultsBase::SetTextlevelReached(FText level)
{
	LevelReached_TextBlock->SetText(level);
}

void UResultsBase::SetTextScore(FText score)
{
	Score_TextBlock->SetText(score);
}

void UResultsBase::StopResultsMusic()
{
	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		I->StopMusic();
	}
}
