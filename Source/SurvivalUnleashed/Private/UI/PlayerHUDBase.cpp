// Fill out your copyright notice in the Description page of Project Settings.

#define LOCTEXT_NAMESPACE "MyNamespace"

#include "UI/PlayerHUDBase.h"
#include "UI/WeaponSlotsUI.h"
#include "Components/ProgressBar.h"
#include "Components/VerticalBox.h"
#include "Components/HorizontalBox.h"
#include "CommonNumericTextBlock.h"
#include "Components/Image.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Blueprint/WidgetTree.h"
#include "Enemies/BossEventSubsystem.h"
#include "Audio/Interfaces/AudioManagerInterface.h"
#include "Framework/UGM_SUPlayAreaGameMode.h"

DEFINE_LOG_CATEGORY_STATIC(LogPlayerHUD, Log, All);


void UPlayerHUDBase::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	OnWarningFinish.BindDynamic(this, &UPlayerHUDBase::SpawnBossInfo);

	BindToAnimationFinished(BossWarningAnimation, OnWarningFinish);
}

void UPlayerHUDBase::NativeConstruct()
{
	Super::NativeConstruct();

	Timer = 0;
	UpdateTimer(Timer);
	RankIndex.Reserve(6);
	BossHUDHolder->SetVisibility(ESlateVisibility::Hidden);

	isPaused = false;
}

void UPlayerHUDBase::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// The same clock as the Spawn Director: 00:00 through the countdown, frozen while paused
	if (const AUGM_SUPlayAreaGameMode* GameMode = GetWorld()->GetAuthGameMode<AUGM_SUPlayAreaGameMode>())
	{
		Timer = GameMode->GetRunTime();
	}
	UpdateTimer(Timer);
}

void UPlayerHUDBase::UpdateTimer(float TimePassed)
{
	FTimespan CurrentSeconds = FTimespan::FromSeconds(Timer);

	TimerText->SetText(FText::Format(FText::FromString(TEXT("{0} {1}")), FText::FromString("Timer: "), FText::AsTimespan(CurrentSeconds)));

}

FText UPlayerHUDBase::GetRankName(EPlayerStats Stats)
{
	FText Result;
	switch (Stats)
	{
	case EPlayerStats::EPS_Attack:
		Result = FText::FromString("Attack : ");
		return Result;
		break;
	case EPlayerStats::EPS_Health:
		Result = FText::FromString("Health : ");
		return Result;
		break;
	case EPlayerStats::EPS_Defense:
		Result = FText::FromString("Defense : ");
		return Result;
		break;
	case EPlayerStats::EPS_WeaponAttack:
		Result = FText::FromString("Weapon Attack : ");
		return Result;
		break;
	case EPlayerStats::EPS_AttackSpeed:
		Result = FText::FromString("Attack Speed : ");
		return Result;
		break;
	case EPlayerStats::EPS_Reflect:
		Result = FText::FromString("Reflect : ");
		return Result;
		break;
	case EPlayerStats::EPS_DashCooldown:
		Result = FText::FromString("Dash Cooldown : ");
		return Result;
		break;
	case EPlayerStats::EPS_DashLength:
		Result = FText::FromString("Dash Length : ");
		return Result;
		break;
	case EPlayerStats::EPS_Regen:
		Result = FText::FromString("Regen : ");
		return Result;
		break;
	case EPlayerStats::EPS_LifeSteal:
		Result = FText::FromString("Life Steal : ");
		return Result;
		break;
	case EPlayerStats::EPS_EXPGain:
		Result = FText::FromString("EXP Gain : ");
		return Result;
		break;
	case EPlayerStats::EPS_Evasion:
		Result = FText::FromString("Envasion : ");
		return Result;
		break;
	case EPlayerStats::EPS_PickupRange:
		Result = FText::FromString("Pick Up Range : ");
		return Result;
		break;
	case EPlayerStats::EPS_ProjectileAmount:
		Result = FText::FromString("Projectile Amount : ");
		return Result;
		break;
	case EPlayerStats::EPS_ProjectileSpeed:
		Result = FText::FromString("Projectile Speed : ");
		return Result;
		break;
	case EPlayerStats::EPS_HealAmount:
		Result = FText::FromString("Heal Amount : ");
		return Result;
		break;

	}

	Result = FText::FromString("Error :");
	return Result;
}

void UPlayerHUDBase::SetHealth(float ratio)
{
	HealthBar->SetPercent(ratio);

	FLinearColor ShiftColor = FLinearColor::LerpUsingHSV(HealthBarBeginColor, HealthBarEndColor, HealthBar->GetPercent());
	HealthBar->SetFillColorAndOpacity(ShiftColor);
}

void UPlayerHUDBase::SetTextHealth(float current, float max)
{
	HealthCounter->SetText(FText::Format(FText::FromString(TEXT("{0} {1} {2} {3}")), FText::FromString("Health : "),
		FText::AsNumber(FMath::CeilToInt(current)), FText::FromString("/"), FText::AsNumber(FMath::CeilToInt(max))));
}

void UPlayerHUDBase::SetExperience(float ratio, float Max)
{
	if (Max == 0)
	{
		EXPBar->SetPercent(0);
	}
	else
		EXPBar->SetPercent(ratio / Max);

	FLinearColor ShiftColor = FLinearColor::LerpUsingHSV(EXPBarBeginColor, EXPBarEndColor, EXPBar->GetPercent());

	EXPBar->SetFillColorAndOpacity(ShiftColor);
}

void UPlayerHUDBase::SetLevelAndExp(float Level, float EXP)
{
	LevelCounter->SetText(FText::Format(FText::FromString(TEXT("{0} {1}")), FText::FromString("Level: "), FText::AsNumber(Level)));
	EXPGainCounter->SetText(FText::Format(FText::FromString(TEXT("{0} {1}")), FText::FromString("EXP: "), FText::AsNumber(EXP)));

	
}

void UPlayerHUDBase::SetPersonalBestTime(FText Time)
{
	PersonalBest->SetText(FText::Format(FText::FromString(TEXT("{0} {1}")), FText::FromString("Personal Best: "), Time));
}

void UPlayerHUDBase::PlayHurtFeedback()
{
	if (Fading)
		PlayAnimation(Fading);

	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		if (I->GetLibrary()->SFX_PlayerHurt) {

			I->PlaySound(I->GetLibrary()->SFX_PlayerHurt);
		}

	}
}

void UPlayerHUDBase::PlayHealFeedback()
{

	if (FadingHeal)
	PlayAnimation(FadingHeal);

	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		if (I->GetLibrary()->SFX_HealthPickUp) {

			I->PlaySound(I->GetLibrary()->SFX_HealthPickUp);
		}

	}
}

void UPlayerHUDBase::SpawnBossInfo()
{
	BossHUDHolder->SetVisibility(ESlateVisibility::Visible);
	BossNameText->SetText(CurrentBossName);
	BossHealthBar->SetPercent(1.f);
	BossHealthCounter->SetText(FText::Format(FText::FromString(TEXT("{0} {1} {2} {3}")), FText::FromString("Health : "),
		FText::AsNumber(FMath::CeilToInt(CurrentMaxHealth)), FText::FromString("/"), FText::AsNumber(FMath::CeilToInt(CurrentMaxHealth))));
	BuildPhaseMarkers();
}

void UPlayerHUDBase::ChangeBossHealth(float CurrentHealth, float MaxHealth)
{
	if (BossHUDHolder->Visibility == ESlateVisibility::Visible) {
		BossHealthBar->SetPercent(CurrentHealth / MaxHealth);
		BossHealthCounter->SetText(FText::Format(FText::FromString(TEXT("{0} {1} {2} {3}")), FText::FromString("Health : "),
			FText::AsNumber(FMath::CeilToInt(CurrentHealth)), FText::FromString("/"), FText::AsNumber(FMath::CeilToInt(MaxHealth))));
		UpdatePhaseMarkers(MaxHealth > 0.f ? CurrentHealth / MaxHealth : 0.f);
	}
}

void UPlayerHUDBase::BossDeathInfo(bool bFinalBoss)
{
	PlayAnimation(BossDefeatAnimation);
	BossHUDHolder->SetVisibility(ESlateVisibility::Hidden);
	ClearPhaseMarkers();
}

void UPlayerHUDBase::SetStatsText(EPlayerStats ChosenStats, int32 Ranks)
{
	FText CurrentString = FText::Format(FText::FromString(TEXT("{0} {1}")), GetRankName(ChosenStats), Ranks);

	if (RankIndex.Num() != 5) {

		if (RankIndex.IsEmpty())
		{
			RankIndex.Push(ChosenStats);
			UTextBlock* IndexPip = Cast<UTextBlock>(StatsBox->GetChildAt(0));
			IndexPip->SetText(CurrentString);
			UE_LOG(LogPlayerHUD, Log, TEXT("First Stat has been Pushed!"))
		}
		else {
			for (int i = 0; i < RankIndex.Num(); i++)
			{

				if (RankIndex[i] == ChosenStats)
				{
					UTextBlock* IndexPip = Cast<UTextBlock>(StatsBox->GetChildAt(i));
					IndexPip->SetText(CurrentString);
					UE_LOG(LogPlayerHUD, Log, TEXT("Existing Stat has been updated!"))
						break;
				}
				else if (i == RankIndex.Num() - 1)
				{
					RankIndex.Push(ChosenStats);
					UTextBlock* IndexPip = Cast<UTextBlock>(StatsBox->GetChildAt(i + 1));
					IndexPip->SetText(CurrentString);
					UE_LOG(LogPlayerHUD, Log, TEXT("New Stat has been pushed!"))
				}

			}
		}
	}
	else
	{
		for (int i = 0; i < RankIndex.Num(); i++)
		{
			if (RankIndex.IsValidIndex(i))
			{
				if (RankIndex[i] == ChosenStats)
				{
					UTextBlock* IndexPip = Cast<UTextBlock>(StatsBox->GetChildAt(i));
					IndexPip->SetText(CurrentString);
				}
			}
		}
	}

}

void UPlayerHUDBase::SetWeaponSlots(EWeaponCategory category, int level)
{
	WeaponSlots->SetWeaponSlot(category, level);
}

void UPlayerHUDBase::SetBossWarning(const FText& BossName, float MaxHealth)
{
	CurrentBossName = BossName;
	CurrentMaxHealth = MaxHealth;
	FText CurrentString = FText::Format(FText::FromString(TEXT("Incoming : {0}")), BossName);
	BossWarningText->SetText(CurrentString);
	PlayAnimation(BossWarningAnimation);	
}

void UPlayerHUDBase::BuildPhaseMarkers()
{
	ClearPhaseMarkers();

	const UBossEventSubsystem* Events = GetWorld()->GetSubsystem<UBossEventSubsystem>();
	if (!BossPhaseMarkers || !Events)
	{
		return;
	}

	for (const float Threshold : Events->GetPhaseThresholds())
	{
		UImage* Marker = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		Marker->SetColorAndOpacity(PhaseMarkerColor);

		if (UCanvasPanelSlot* MarkerSlot = BossPhaseMarkers->AddChildToCanvas(Marker))
		{
			// Anchored at the threshold's fraction of the bar and stretched to its height, so it holds at any resolution.
			// With anchors stretched vertically, the offsets are: left, top inset, width, bottom inset.
			MarkerSlot->SetAnchors(FAnchors(Threshold, 0.f, Threshold, 1.f));
			MarkerSlot->SetAlignment(FVector2D(0.5f, 0.f));
			MarkerSlot->SetOffsets(FMargin(0.f, 0.f, PhaseMarkerWidth, 0.f));
		}

		PhaseMarkerImages.Add(Marker);
		PhaseMarkerThresholds.Add(Threshold);
	}
}

void UPlayerHUDBase::UpdatePhaseMarkers(float HealthFraction)
{
	for (int32 i = 0; i < PhaseMarkerImages.Num(); ++i)
	{
		const bool bPassed = HealthFraction <= PhaseMarkerThresholds[i];
		PhaseMarkerImages[i]->SetColorAndOpacity(bPassed ? PassedPhaseMarkerColor : PhaseMarkerColor);
	}
}

void UPlayerHUDBase::ClearPhaseMarkers()
{
	if (BossPhaseMarkers)
	{
		BossPhaseMarkers->ClearChildren();
	}
	PhaseMarkerImages.Reset();
	PhaseMarkerThresholds.Reset();
}

FText UPlayerHUDBase::GetCurrentTimer()
{
	return TimerText->GetText();
}
