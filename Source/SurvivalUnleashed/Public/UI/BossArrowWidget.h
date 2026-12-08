// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BossArrowWidget.generated.h"

class UImage;

/**
 * An arrow on the screen edge that points at the boss while it's off screen, then at its Boss Chest until the chest
 * is collected. Everything comes from UBossEventSubsystem, so no boss needs any setup.
 *
 * The GameMode adds it to the viewport (BossArrowClass), so it fills the screen and sits under the menus.
 *
 * Widget Blueprint (WBP_BossArrow, parent class BossArrowWidget):
 *   - Root: a Canvas Panel.
 *   - An Image named "Arrow": anchored to the center, Alignment (0.5, 0.5), Position (0, 0), about 48 x 48.
 *     Its texture must point RIGHT; the code rotates it from there.
 */
UCLASS()
class SURVIVALUNLEASHED_API UBossArrowWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Arrow;

	// How far the arrow's center sits in from each screen edge, in UI units (1080p).
	// Make a side bigger to keep the arrow clear of the HUD along it (the XP bar on top, for example).
	UPROPERTY(EditAnywhere, Category = "Boss Arrow")
	FMargin EdgeMargins = FMargin(60.f, 110.f, 60.f, 60.f);

	UPROPERTY(EditAnywhere, Category = "Boss Arrow")
	FLinearColor BossColor = FLinearColor(0.85f, 0.1f, 0.1f);

	UPROPERTY(EditAnywhere, Category = "Boss Arrow")
	FLinearColor ChestColor = FLinearColor(1.f, 0.78f, 0.2f);

private:
	// The living boss, else the uncollected Boss Chest, else null
	AActor* GetTarget(bool& bOutIsChest) const;

	// Where a world location lands in this widget (which fills the screen). False if it can't be projected.
	bool ProjectToWidget(const FVector& WorldLocation, FVector2D& OutPosition) const;

	void SetArrowShown(bool bShown);
	bool bArrowShown = true;
};
