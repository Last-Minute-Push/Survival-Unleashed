// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/BossArrowWidget.h"
#include "Enemies/BossEventSubsystem.h"
#include "Components/Image.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"

void UBossArrowWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// Covers the whole screen, so it must never catch the mouse
	SetVisibility(ESlateVisibility::HitTestInvisible);
	SetArrowShown(false);
}

void UBossArrowWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	bool bIsChest = false;
	const AActor* Target = GetTarget(bIsChest);
	const FVector2D Size = MyGeometry.GetLocalSize();
	if (!Arrow || !Target || Size.X <= 0.f || Size.Y <= 0.f)
	{
		SetArrowShown(false);
		return;
	}

	const FVector2D Center = Size * 0.5f;
	FVector2D Offset; // from the screen center toward the target

	FVector2D TargetPosition;
	if (ProjectToWidget(Target->GetActorLocation(), TargetPosition))
	{
		// On screen: the player can already see it
		if (TargetPosition.X >= 0.f && TargetPosition.X <= Size.X && TargetPosition.Y >= 0.f && TargetPosition.Y <= Size.Y)
		{
			SetArrowShown(false);
			return;
		}
		Offset = TargetPosition - Center;
	}
	else
	{
		// Too far behind the camera to project: aim along the ground direction from the player instead
		const APlayerController* PC = GetOwningPlayer();
		const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		FVector2D PlayerPosition, AheadPosition;
		if (!Pawn)
		{
			SetArrowShown(false);
			return;
		}
		const FVector PlayerLocation = Pawn->GetActorLocation();
		const FVector Toward = (Target->GetActorLocation() - PlayerLocation).GetSafeNormal2D();
		if (!ProjectToWidget(PlayerLocation, PlayerPosition) || !ProjectToWidget(PlayerLocation + Toward * 100.f, AheadPosition))
		{
			SetArrowShown(false);
			return;
		}
		Offset = (AheadPosition - PlayerPosition) * 1000.f; // only the direction matters; this lands it on the edge
	}

	if (Offset.IsNearlyZero())
	{
		SetArrowShown(false);
		return;
	}

	// Slide out from the center along the direction until it meets the edge, minus that side's margin
	const FVector2D Reach(
		FMath::Max(Offset.X > 0.f ? Size.X - EdgeMargins.Right - Center.X : Center.X - EdgeMargins.Left, 0.f),
		FMath::Max(Offset.Y > 0.f ? Size.Y - EdgeMargins.Bottom - Center.Y : Center.Y - EdgeMargins.Top, 0.f));
	const float ScaleX = Reach.X / FMath::Max(FMath::Abs(Offset.X), KINDA_SMALL_NUMBER);
	const float ScaleY = Reach.Y / FMath::Max(FMath::Abs(Offset.Y), KINDA_SMALL_NUMBER);
	const FVector2D EdgeOffset = Offset * FMath::Min3(ScaleX, ScaleY, 1.f);

	// Render transform, not the canvas slot: moving it every frame then doesn't redo the layout
	const float AngleDegrees = FMath::RadiansToDegrees(FMath::Atan2(Offset.Y, Offset.X));
	Arrow->SetRenderTransform(FWidgetTransform(EdgeOffset, FVector2D::UnitVector, FVector2D::ZeroVector, AngleDegrees));
	Arrow->SetColorAndOpacity(bIsChest ? ChestColor : BossColor);
	SetArrowShown(true);
}

AActor* UBossArrowWidget::GetTarget(bool& bOutIsChest) const
{
	bOutIsChest = false;
	const UWorld* World = GetWorld();
	const UBossEventSubsystem* Events = World ? World->GetSubsystem<UBossEventSubsystem>() : nullptr;
	if (!Events)
	{
		return nullptr;
	}

	// The boss first: a chest left from an earlier fight waits until the current boss is dead
	if (Events->IsBossActive())
	{
		if (AActor* Boss = Events->GetBoss()) // null during a fake fight from the debug commands
		{
			return Boss;
		}
	}

	// Every uncollected chest counts (bosses can die faster than their chests get picked up); aim at the closest
	const APawn * Pawn = GetOwningPlayerPawn();
	if (AActor* Chest = Pawn ? Events->GetNearestBossChest(Pawn->GetActorLocation()) : nullptr)
	{
		bOutIsChest = true;
		return Chest;
	}
	return nullptr;
}

bool UBossArrowWidget::ProjectToWidget(const FVector& WorldLocation, FVector2D& OutPosition) const
{
	APlayerController* PC = GetOwningPlayer();
	// Viewport space in UI units, which is this widget's space since it fills the viewport
	return PC && UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(PC, WorldLocation, OutPosition, false);
}

void UBossArrowWidget::SetArrowShown(bool bShown)
{
	if (!Arrow || bShown == bArrowShown)
	{
		return;
	}
	bArrowShown = bShown;
	Arrow->SetVisibility(bShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
}
