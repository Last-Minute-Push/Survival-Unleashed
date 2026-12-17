// Fill out your copyright notice in the Description page of Project Settings.


#include "Framework/UGM_SUPlayAreaGameMode.h"
#include "Framework/UGI_SUGameInstance.h"
#include "EngineUtils.h"
#include "Framework/UPC_SUPlayAreaPlayerController.h"
#include "Actor/UC_Player.h"
#include "Enemies/SpawnDirector.h"
#include "Enemies/BossBase.h"
#include "Enemies/GaiasAvatar.h"
#include "Enemies/BossEventSubsystem.h"
#include "Core/SUSaveGame.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "UI/CountdownWidget.h"
#include "UI/BossArrowWidget.h"
#include "Utility/PlayerStatsComponent.h"

namespace
{
	// Kills Gaia's Avatar and lands a lethal hit on the player in the same frame.
	//   SU_VictoryTie    -> Gaia dies first (tests the invincibility)
	//   SU_VictoryTie 1  -> player is hit first (tests the one-frame wait)
	FAutoConsoleCommandWithWorldAndArgs VictoryTieCmd(
		TEXT("SU_VictoryTie"),
		TEXT("Kill Gaia's Avatar and the player in the same frame. Arg 1 = the player is hit first."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
			{
				if (!World)
				{
					return;
				}
				AGaiasAvatar* Gaia = nullptr;
				for (TActorIterator<AGaiasAvatar> It(World); It; ++It)
				{
					if (!It->IsHidden()) // hidden = sitting in the pool
					{
						Gaia = *It;
						break;
					}
				}
				APawn* Player = UGameplayStatics::GetPlayerPawn(World, 0);
				if (!Gaia || !Player)
				{
					UE_LOG(LogTemp, Warning, TEXT("SU_VictoryTie: needs Gaia's Avatar on the field and a player"));
					return;
				}

				APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
				const bool bPlayerFirst = Args.Num() > 0 && Args[0].ToBool();
				auto KillGaia = [&]() { UGameplayStatics::ApplyDamage(Gaia, 1.e9f, PC, nullptr, nullptr); };
				auto KillPlayer = [&]() { UGameplayStatics::ApplyDamage(Player, 1.e9f, nullptr, Gaia, nullptr); };

				if (bPlayerFirst) { KillPlayer(); KillGaia(); }
				else { KillGaia();  KillPlayer(); }
			}));
}


AUGM_SUPlayAreaGameMode::AUGM_SUPlayAreaGameMode()
{
	PlayerControllerClass = AUPC_SUPlayAreaPlayerController::StaticClass();
}

void AUGM_SUPlayAreaGameMode::BeginPlay() {
	Super::BeginPlay();
	for (TActorIterator<AUC_Player> It(GetWorld()); It; ++It)
	{
		AUC_Player* Player = *It;
		if (Player)
		{
			CurrentPlayer = Player;
			CurrentPlayer->OPL.AddDynamic(this, &AUGM_SUPlayAreaGameMode::RemovePlayer);
			OnRunStarted.AddUFunction(CurrentPlayer, FName("StartWeapons"));
		}
	}

	for (TActorIterator<AActor> It(GetWorld(), PlayerControllerClass); It; ++It)
	{
		AActor* Actor = *It;
		APlayerController* PlayerController = Cast<APlayerController>(Actor);
		ResultScreenObject = CreateWidget<UResultsBase>(PlayerController, HUDClassRS);
		LevelUpScreenObject = CreateWidget<ULevelUpScreen>(PlayerController, HUDClassLU);
		if (LevelUpScreenObject) {
			LevelUpScreenObject->Player = CurrentPlayer;
			LevelUpScreenObject->CurrentStatsComp = CurrentPlayer->GetPlayerStatsComp();
			CurrentPlayer->CurrentLvlScreen = LevelUpScreenObject;
			CurrentPlayer->GetPlayerStatsComp()->CurrentLvlScreen = LevelUpScreenObject;
			LevelUpScreenObject->CurrentStatsComp->OPLU.AddDynamic(this, &AUGM_SUPlayAreaGameMode::PlayerLevelUp);
			LevelUpScreenObject->CurrentStatsComp->OPFU.AddDynamic(this, &AUGM_SUPlayAreaGameMode::PlayerFocusUp);
			LevelUpScreenObject->CurrentStatsComp->OPLUE.AddDynamic(this, &AUGM_SUPlayAreaGameMode::ClearLevelUpScreen);
			LevelUpScreenObject->CurrentStatsComp->OPFUE.AddDynamic(this, &AUGM_SUPlayAreaGameMode::SwapFromFocustoLevel);
		}
	}

	SpawnDirector = Cast<ASpawnDirector>(UGameplayStatics::GetActorOfClass(this, ASpawnDirector::StaticClass()));
	if (SpawnDirector)
	{
		SpawnDirector->OnAnyEnemyDied.AddDynamic(this, &AUGM_SUPlayAreaGameMode::HandleEnemyDied);
	}

	if (BossArrowClass)
	{
		BossArrow = CreateWidget<UBossArrowWidget>(GetWorld()->GetFirstPlayerController(), BossArrowClass);
		if (BossArrow)
		{
			BossArrow->AddToViewport();
		}
	}

	// Countdown last, so the director is found before the run can start
	SetPlayerControl(false);
	CountdownRemaining = CountdownSeconds;
	if (CountdownClass && CountdownRemaining > 0)
	{
		if (UCountdownWidget* Countdown = CreateWidget<UCountdownWidget>(GetWorld()->GetFirstPlayerController(), CountdownClass))
		{
			Countdown->AddToViewport();
		}
	}
	if (CountdownRemaining <= 0)
	{
		StartRun();
	}
	else
	{
		OnCountdownTick.Broadcast(CountdownRemaining);
		GetWorldTimerManager().SetTimer(CountdownTimer, this, &AUGM_SUPlayAreaGameMode::CountdownTick, 1.f, true);
	}
}

void AUGM_SUPlayAreaGameMode::CountdownTick()
{
	--CountdownRemaining;
	OnCountdownTick.Broadcast(CountdownRemaining); // 0 = "SURVIVE!"
	if (CountdownRemaining <= 0)
	{
		GetWorldTimerManager().ClearTimer(CountdownTimer);
		StartRun();
	}
}

void AUGM_SUPlayAreaGameMode::StartRun()
{
	bRunStarted = true;
	RunStartTime = GetWorld()->GetTimeSeconds();
	SetPlayerControl(true);
	if (SpawnDirector)
	{
		SpawnDirector->StartSpawning();
	}
	OnRunStarted.Broadcast();
}

void AUGM_SUPlayAreaGameMode::SetPlayerControl(bool bEnabled)
{
	APlayerController* PC = CurrentPlayer ? Cast<APlayerController>(CurrentPlayer->GetController()) : nullptr;
	if (!PC)
	{
		return;
	}
	if (bEnabled)
	{
		CurrentPlayer->EnableInput(PC);
	}
	else
	{
		CurrentPlayer->DisableInput(PC);
	}
}

float AUGM_SUPlayAreaGameMode::GetRunTime() const
{
	if (VictoryRunTime >= 0.f)
	{
		return VictoryRunTime;
	}

	return bRunStarted ? GetWorld()->GetTimeSeconds() - RunStartTime : 0.f;
}

void AUGM_SUPlayAreaGameMode::RemovePlayer()
{
	if (bVictoryPending)
	{
		return;
	}
	// A lethal hit can land in the same frame Gaia dies but before her death is reported. Wait a frame so the win takes the tie.
	GetWorldTimerManager().SetTimerForNextTick(this, &AUGM_SUPlayAreaGameMode::ConfirmPlayerDeath);
}

void AUGM_SUPlayAreaGameMode::ConfirmPlayerDeath()
{
	if (!bVictoryPending)
	{
		EndRun(false);
	}
}

void AUGM_SUPlayAreaGameMode::EndRun(bool bVictory)
{
	if (bRunEnded) return;
	bRunEnded = true;

	if (SpawnDirector) SpawnDirector->StopSpawning();
	if (BossArrow) BossArrow->RemoveFromParent();
	const FRunResults Results = RecordRun(bVictory); // before the results screen is added, so it can read the results

	// A win freezes the world, so nothing still on the field can kill the player behind the results screen.
	if (bVictory)
	{
		UGameplayStatics::SetGamePaused(this, true);
	}

	if (ResultScreenObject) {
		if (UUGI_SUGameInstance* GI = Cast<UUGI_SUGameInstance>(GetGameInstance()))
		{
			ResultScreenObject->ShowResults(GI->GetLastRunResults(), GI->GetUpgradePoints());
			ResultScreenObject->AddToViewport();
			CurrentPlayer->PlayerLost();
			FInputModeUIOnly InputModeData;
			InputModeData.SetWidgetToFocus(ResultScreenObject->TakeWidget());
			InputModeData.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
			ResultScreenObject->GetOwningPlayer()->SetInputMode(InputModeData);
			ResultScreenObject->GetOwningPlayer()->bShowMouseCursor = true;
		}
	}
}

void AUGM_SUPlayAreaGameMode::PlayerLevelUp()
{
	if (bVictoryPending || bRunEnded)
	{
		return;
	}

	CurrentPlayer->LevelUpPause();
	LevelUpScreenObject->SetFourUpgrades();
	LevelUpScreenObject->SetBossChestPick(CurrentPlayer->GetPlayerStatsComp()->GetBossChestPick(), UPlayerStatsComponent::BossChestPicks);
	LevelUpScreenObject->EnableLevelUpScreen();
	LevelUpScreenObject->AddToViewport();
	FInputModeUIOnly InputModeData;
	InputModeData.SetWidgetToFocus(LevelUpScreenObject->TakeWidget());
	InputModeData.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
	LevelUpScreenObject->GetOwningPlayer()->SetInputMode(InputModeData);
	LevelUpScreenObject->GetOwningPlayer()->bShowMouseCursor = true;
}

void AUGM_SUPlayAreaGameMode::PlayerFocusUp()
{
	if (bVictoryPending || bRunEnded)
	{
		return;
	}

	CurrentPlayer->LevelUpPause();
	LevelUpScreenObject->EnabledFocusScreen();
	LevelUpScreenObject->AddToViewport();
	FInputModeUIOnly InputModeData;
	InputModeData.SetWidgetToFocus(LevelUpScreenObject->TakeWidget());
	InputModeData.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
	LevelUpScreenObject->GetOwningPlayer()->SetInputMode(InputModeData);
	LevelUpScreenObject->GetOwningPlayer()->bShowMouseCursor = true;
}

void AUGM_SUPlayAreaGameMode::ClearLevelUpScreen()
{
	LevelUpScreenObject->RemoveFromParent();

	// More menus waiting (a Boss Chest, or several levels at once): open the next one while still paused
	if (CurrentPlayer->GetPlayerStatsComp()->OpenNextLevelUp())
	{
		return;
	}

	CurrentPlayer->LevelUpResume();
	FInputModeGameOnly InputModeData;
	LevelUpScreenObject->GetOwningPlayer()->SetInputMode(InputModeData);
	LevelUpScreenObject->GetOwningPlayer()->bShowMouseCursor = false;
}

void AUGM_SUPlayAreaGameMode::SwapFromFocustoLevel()
{
	LevelUpScreenObject->SetFourUpgrades();
	LevelUpScreenObject->SetBossChestPick(0, UPlayerStatsComponent::BossChestPicks);
	LevelUpScreenObject->EnableLevelUpScreen();
}

void AUGM_SUPlayAreaGameMode::HandleEnemyDied(AEnemyBase* Enemy)
{
	if (!bRunEnded && Enemy && Enemy->WasKilledByPlayer())
	{
		++RunKills;
		if (Enemy->IsA<ABossBase>())
		{
			++RunBossKills;
		}

		if (Enemy->IsElite())
		{
			++RunEliteKills; // +3 points each
		}
	}

	if (!bRunEnded && Enemy && Enemy->IsA<AGaiasAvatar>())
	{
		BeginVictory();
	}
}

FRunResults AUGM_SUPlayAreaGameMode::RecordRun(bool bVictory)
{
	FRunResults Results;
	Results.TimeSurvived = GetRunTime();
	Results.Kills = RunKills;
	Results.BossesKilled = RunBossKills;
	Results.ElitesKilled = RunEliteKills;
	Results.bVictory = bVictory;
	Results.LevelReached = CurrentPlayer->GetPlayerStatsComp()->GetCurrLevel();

	UPlayerStatsComponent* Stats = CurrentPlayer->GetPlayerStatsComp();
	Results.FocusPointsSpent = FMath::RoundToInt(Stats->GetIntelligence() + Stats->GetBarbaric() + Stats->GetModern());

	// A death during a boss fight remembers who did it (SCRUM-711)
	const UBossEventSubsystem* BossEvents = GetWorld()->GetSubsystem<UBossEventSubsystem>();
	if (!bVictory && BossEvents && BossEvents->IsBossActive())
	{
		Results.EndedBy = BossEvents->GetBossName();
	}

	UE_LOG(LogTemp, Log, TEXT("Run ended (%s): %.1f s, %d kills, %d points"), bVictory ? TEXT("victory") : TEXT("death"),
		Results.TimeSurvived, Results.Kills, Results.CalculatePoints());

	if (UUGI_SUGameInstance* GI = Cast<UUGI_SUGameInstance>(GetGameInstance()))
	{
		GI->RecordRunResults(Results);
	}
	return Results;
}

void AUGM_SUPlayAreaGameMode::BeginVictory()
{
	if (bRunEnded || bVictoryPending)
	{
		return;
	}
	bVictoryPending = true;
	VictoryRunTime = GetRunTime();

	// From this moment nothing on the field can hurt the player. The game is paused once the results are up,
	// so an hour of invincibility outlasts everything. GrantInvincibility never shortens a window, so a dash can't cut it short.
	if (CurrentPlayer)
	{
		CurrentPlayer->GetPlayerStatsComp()->GrantInvincibility(3600.f);
	}
	// SetPlayerControl(false); // Uncomment to disable player controls during victory fade
	if (SpawnDirector)
	{
		SpawnDirector->StopSpawning();
	}

	UGameplayStatics::SetGlobalTimeDilation(this, VictoryTimeDilation);

	// Timers run on slowed time, so scale the delay to get real seconds
	const float SlowMoGameSeconds = VictorySlowMoSeconds * VictoryTimeDilation;
	if (SlowMoGameSeconds > 0.f)
	{
		GetWorldTimerManager().SetTimer(VictoryTimer, this, &AUGM_SUPlayAreaGameMode::StartVictoryFade, SlowMoGameSeconds, false);
	}
	else
	{
		StartVictoryFade();
	}
}

void AUGM_SUPlayAreaGameMode::StartVictoryFade()
{
	UGameplayStatics::SetGlobalTimeDilation(this, 1.f);

	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (PC->PlayerCameraManager)
		{
			// Hold on black: the results screen draws over it
			PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, VictoryFadeSeconds, FLinearColor::Black, false, true);
		}
	}

	if (VictoryFadeSeconds > 0.f)
	{
		GetWorldTimerManager().SetTimer(VictoryTimer, this, &AUGM_SUPlayAreaGameMode::FinishVictory, VictoryFadeSeconds, false);
	}
	else
	{
		FinishVictory();
	}
}

void AUGM_SUPlayAreaGameMode::FinishVictory()
{
	EndRun(true); // saves, pauses, and shows the results as before
}