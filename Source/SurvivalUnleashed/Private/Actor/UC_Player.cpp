// Fill out your copyright notice in the Description page of Project Settings.


#include "Actor/UC_Player.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/ChildActorComponent.h"
#include "Components/SphereComponent.h"
#include "Components/CapsuleComponent.h"
#include "Weapons/BaseWeapon.h"
#include "Actor/EXP_PickUp.h"
#include "UI/LevelUpScreen.h"
#include "Weapons/WeaponSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Actor/Health_PickUp.h"
#include "Actor/Magnet_PickUp.h"
#include "GenericPlatform/GenericPlatformMath.h"
#include "Audio/Interfaces/AudioManagerInterface.h"
#include "Debug/DebugOverlaySubsystem.h"
#include "Engine/LocalPlayer.h" 
#include "UserSettings/EnhancedInputUserSettings.h"
#include "Components/AudioComponent.h"
#include "NiagaraFunctionLibrary.h"

#include "InputMappingContext.h"

DEFINE_LOG_CATEGORY_STATIC(LogPlayer, Log, All);

// Sets default values
AUC_Player::AUC_Player()
{
	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	PrimaryActorTick.bTickEvenWhenPaused = false;

	PlayerStatsComponent = CreateDefaultSubobject<UPlayerStatsComponent>("PlayerStatsComponent");

	this->GetCharacterMovement()->bOrientRotationToMovement = true;
	this->GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	bUseControllerRotationYaw = false;
	GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -90.0f));
	GetMesh()->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	SpringArm = CreateDefaultSubobject<USpringArmComponent>("SpringArm");
	SpringArm->SetupAttachment(GetRootComponent());
	SpringArm->SetUsingAbsoluteRotation(true);
	SpringArm->SetRelativeRotation(FRotator(-60.0f, 0.0f, 0.0f));
	SpringArm->TargetArmLength = 1200.0f;
	SpringArm->TargetOffset = FVector(0.0f, 0.0f, 90.0f);
	SpringArm->bDoCollisionTest = false;
	SpringArm->bUsePawnControlRotation = false;
	SpringArm->bInheritPitch = false;
	SpringArm->bInheritRoll = false;
	SpringArm->bInheritYaw = false;
	Camera = CreateDefaultSubobject<UCameraComponent>("Camera");
	Camera->SetupAttachment(SpringArm);
	Camera->bUsePawnControlRotation = false;
	PickUpRadius = CreateDefaultSubobject<USphereComponent>("PickUpRadius");
	PickUpRadius->SetupAttachment(GetRootComponent());
	PickUpRadius->SetCollisionProfileName(FName("PickupRadius"));
	PickUpRadius->OnComponentBeginOverlap.AddDynamic(this, &AUC_Player::HandlePickUpOverlap);
}

// Called when the game starts or when spawned
void AUC_Player::BeginPlay()
{
	Super::BeginPlay();
	UUGI_SUGameInstance* GI = Cast<UUGI_SUGameInstance>(GetGameInstance());
	if (GI) {
		GI->PlayerItself = this;
		PlayerData = GI->PlayerData;
		GI->LoadKeyBinds();
	}
	LoadPlayerData();
	EXPPitch = 0.8;
	EXPPitchTimer = 0;
	APC = Cast<APlayerController>(GetController());
	APCP = Cast<APlayerController>(GetController());
	if (IsValid(APC)) {
		if (IsValid(HUDClass)) {
			UUW = CreateWidget(APC, HUDClass);
			PlayerHUD = Cast<UPlayerHUDBase>(UUW);
			PauseHUD = CreateWidget<UPauseMenuBase>(APC, PauseClass);
			if (PlayerHUD) {
				PlayerHUD->AddToViewport();
				PlayerHUD->SetHealth(1);
				PlayerHUD->SetTextHealth(PlayerStatsComponent->GetCurrentHealth(), PlayerStatsComponent->GetMaxHealth());
				PlayerStatsComponent->OnHealthUIEffect.AddDynamic(PlayerHUD, &UPlayerHUDBase::SetTextHealth);
				PlayerStatsComponent->OnHurt.BindDynamic(PlayerHUD, &UPlayerHUDBase::SetHealth);
				PlayerStatsComponent->OnHeal.BindDynamic(PlayerHUD, &UPlayerHUDBase::SetHealth);
				PlayerStatsComponent->OnHurtEffect.BindDynamic(PlayerHUD, &UPlayerHUDBase::PlayHurtFeedback);
				PlayerStatsComponent->OnHealEffect.BindDynamic(PlayerHUD, &UPlayerHUDBase::PlayHealFeedback);
				PlayerStatsComponent->OnDeath.BindDynamic(PlayerHUD, &UPlayerHUDBase::SetHealth);
				PlayerStatsComponent->OnEXPPickUp.BindDynamic(PlayerHUD, &UPlayerHUDBase::SetExperience);
				PlayerStatsComponent->OnEXPEffect.BindDynamic(this, &AUC_Player::PlayEXPSound);
				PlayerStatsComponent->OnLevelUp.BindDynamic(PlayerHUD, &UPlayerHUDBase::SetLevelAndExp);
				PlayerStatsComponent->OnLevelUp.BindDynamic(PlayerHUD, &UPlayerHUDBase::SetLevelAndExp);
				PlayerStatsComponent->OnRadUpdate.BindDynamic(this, &AUC_Player::UpdatePickUpRadius);
				PlayerStatsComponent->OnWeaponUpgrade.AddDynamic(this, &AUC_Player::SetWeapon);
				PlayerStatsComponent->OnStatUI.AddDynamic(PlayerHUD, &UPlayerHUDBase::SetStatsText);


				isPaused = false;

				if (!PauseHUD)
				{
					UE_LOG(LogPlayer, Error, TEXT("PauseMenu Creation Does not work"));
				}
			}
			else {
				//HUD NOT VALID
			}
		}
		else {
			//HUD CLASS NOT VALID			
		}
	}
	else {
		//PLAYER CONTROLLER NOT VALID
	}

	if (UWeaponSubsystem* SS = GetWorld()->GetSubsystem<UWeaponSubsystem>())
	{
		WeaponSubsystem = SS;
		WeaponSubsystem->OnWeaponsUIUpdate.AddDynamic(PlayerHUD, &UPlayerHUDBase::SetWeaponSlots);
	}
	WeaponInventory.Reserve(InventoryMaxSlots);
	if (!StartingWeapons.IsEmpty())
	{
		FWeaponCreateParams Params;
		Params.Attachment = GetCapsuleComponent();
		Params.Player = this;
		Params.bStartWeapon = false;

		for (auto It = StartingWeapons.begin(); It != StartingWeapons.end(); ++It)
		{
			Params.Type = It->Key;
			Params.DebugUpgrade = It->Value;
			WeaponSubsystem->SetWeapon(Params, WeaponInventory);
		}
	}
	else UE_LOG(LogPlayer, Warning, TEXT("No WeaponComponents have been initialized!\nPlayer will not have any weapons!"));

	/*- Uncomment to activate WeaponSubsystemTest -*/
	//FWeaponCreateParams Params;
	//Params.Attachment = GetCapsuleComponent();
	//Params.Player = this;
	//WeaponSubsystem->WeaponSubsystemTest(Params, WeaponInventory);

	CurrentLvlScreen->OnSetOwnedWeapons.AddDynamic(this, &AUC_Player::SetOwnedWeapons);

	StartGameplayMusic(0.f, 0.f);

	UpdatePickUpRadius(GetPlayerStatsComp()->GetPickupRange());


	if (UBossEventSubsystem* BS = GetWorld()->GetSubsystem<UBossEventSubsystem>())
	{
		BossEventSubsystem = BS;
	}

	if (BossEventSubsystem)
	{
		if (GI) BossEventSubsystem->SetBossTestMusic(GI->BossTestMusic);

		BossEventSubsystem->OnBossSpawned.AddUObject(PlayerHUD, &UPlayerHUDBase::SetBossWarning);
		BossEventSubsystem->OnBossMusicChanged.BindUObject(this, &AUC_Player::PlayBossMusic);
		BossEventSubsystem->OnBossSting.BindUObject(this, &AUC_Player::StartBossSting);
		BossEventSubsystem->OnBossHealthChanged.AddUObject(PlayerHUD, &UPlayerHUDBase::ChangeBossHealth);
		BossEventSubsystem->OnBossDied.AddUObject(PlayerHUD, &UPlayerHUDBase::BossDeathInfo);
		BossEventSubsystem->OnBossDied.AddUObject(this, &AUC_Player::StopBossMusic);
	}
}
// Called every frame
void AUC_Player::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	EXPPitchTimer += DeltaTime;

	for (int32 i = 0; i < AttractedActors.Num(); i++) {
		AActor* Actor = AttractedActors[i].Get();
		if (Actor) {
			FVector Direction = (this->GetActorLocation() - Actor->GetActorLocation()).GetSafeNormal();
			FVector Offset = Direction * 400.0f * DeltaTime;
			Actor->AddActorLocalOffset(Offset, false);
		}
	}

	// Opens the first waiting menu; the rest open one after another as each menu closes
	GetPlayerStatsComp()->OpenNextLevelUp();

	if (GetPlayerStatsComp()->GetRegen() > 0) {
		RegenTimer += DeltaTime;
		if (RegenTimer >= GetPlayerStatsComp()->GetRegen()) {
			// Nothing to heal at full health. The causer stays `this`: that's how the stats component knows it's regen.
			if (GetPlayerStatsComp()->GetCurrentHealth() < GetPlayerStatsComp()->GetMaxHealth()) {
				if (GetPlayerStatsComp()->GetHealAmount() > 0) {
					UGameplayStatics::ApplyDamage(this, -2 * GetPlayerStatsComp()->GetHealAmount(), nullptr, this, nullptr);

				}
				else {
					UGameplayStatics::ApplyDamage(this, -2, nullptr, this, nullptr);
				}
			}
			RegenTimer = 0;
		}
	}
	if (IsDashing == false) {
		clearDirectionTimer += DeltaTime;
		if (clearDirectionTimer > directionhold) {
			LastKnownInput = FVector2D::Zero();
		}

		DashCDTimer += DeltaTime;
		if (DashCDTimer >= GetPlayerStatsComp()->GetDashCooldown()) {
			CanDash = true;
		}
	}

	if (IsDashing == true) {
		DashlengthTimer += DeltaTime;
		if (!(DashlengthTimer >= GetPlayerStatsComp()->GetDashLength())) {
			FVector Direction = (Forward * LastKnownInput.Y) + (Right * LastKnownInput.X);
			FVector Offset = Direction.GetSafeNormal() * this->GetCharacterMovement()->MaxWalkSpeed * DeltaTime;
			this->AddActorWorldOffset(Offset, true);
		}
		else {
			SetPlayerSpeed(GetPlayerStatsComp()->GetMoveSpeed());
			IsDashing = false;
			DashCDTimer = 0;
			DashlengthTimer = 0;
		}
	}
	if (Magnet == true) {
		MagnetTimer += DeltaTime;
		if (MagnetTimer > 1.0f) {
			UpdatePickUpRadius(GetPlayerStatsComp()->GetPickupRange());
			MagnetTimer = 0;
			Magnet = false;
		}
	}
}

// Called to bind functionality to input
void AUC_Player::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EnhancedInputComponent->BindAction(Moves, ETriggerEvent::Triggered, this, &AUC_Player::Move);
		EnhancedInputComponent->BindAction(Dashes, ETriggerEvent::Started, this, &AUC_Player::Dash);
		EnhancedInputComponent->BindAction(Paused, ETriggerEvent::Started, this, &AUC_Player::PlayerPause);

		// - Debug Overlay -
#if UE_WITH_CHEAT_MANAGER
		EnhancedInputComponent->BindAction(OverlayNext, ETriggerEvent::Started, this, &AUC_Player::NextOverlay);
		EnhancedInputComponent->BindAction(OverlayPrev, ETriggerEvent::Started, this, &AUC_Player::PreviousOverlay);
		EnhancedInputComponent->BindAction(OverlayTrigger, ETriggerEvent::Started, this, &AUC_Player::TriggerOverlay);
#endif
	}
}

void AUC_Player::SetOwnedWeapons(TArray<FOwnedWeapon>& OwnedWeapons)
{
	OwnedWeapons.Reset();
	for (auto It = WeaponInventory.begin(); It != WeaponInventory.end(); ++It)
	{
		if (ABaseWeapon* W = Cast<ABaseWeapon>(It->Value->GetChildActor()))
		{
			FOwnedWeapon Owned;
			Owned.Data = It->Key;
			Owned.Level = W->GetWeaponUpgrade();
			Owned.MaxLevel = WeaponSubsystem->GetCategoryUpgradeSize(It->Key);
			OwnedWeapons.Add(Owned);
		}
	}
}

void AUC_Player::MagnetEnable()
{
	Magnet = true;
	UpdatePickUpRadius(9999);
}

void AUC_Player::PlayerLost()
{
	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		if (I->GetLibrary()->BGM_GameplaySong) {
			I->StopSound(I->GetLibrary()->BGM_GameplaySong);
		}

		if (I->GetLibrary()->BGM_ResultsMenuSong) {
			I->PlayMusic(I->GetLibrary()->BGM_ResultsMenuSong);
		}
	}
	else
	{
		UE_LOG(LogPlayer, Error, TEXT("No Audio Library Instance has been found!"));
	}

	if (APC) {
		APC->bShowMouseCursor = true;
		if (PlayerHUD) {
			PlayerHUD->RemoveFromParent();
		}
	}
}

UPlayerStatsComponent* AUC_Player::GetPlayerStatsComp() const
{
	return PlayerStatsComponent;
}

void AUC_Player::StartWeapons()
{
	for (auto It = WeaponInventory.begin(); It != WeaponInventory.end(); ++It)
		if (ABaseWeapon* W = Cast<ABaseWeapon>(It->Value->GetChildActor()))
			W->StartWeapon();
}

void AUC_Player::SetWeapon(EWeaponCategory Type)
{
	FWeaponCreateParams P;
	P.Attachment = GetCapsuleComponent();
	P.bStartWeapon = true;
	P.Player = this;
	P.Type = Type;

	WeaponSubsystem->SetWeapon(P, WeaponInventory);
}

void AUC_Player::Move(const FInputActionValue& Value)
{
	const FVector2D Input = Value.Get<FVector2D>();
	if (IsDashing == false) {
		LastKnownInput = Input;
		AddMovementInput(Forward, Input.Y);
		AddMovementInput(Right, Input.X);
		clearDirectionTimer = 0;
	}

}
void AUC_Player::Dash(const FInputActionValue& Value)
{
	if (CanDash == true && LastKnownInput != FVector2D::Zero()) {
		IsDashing = true;
		CanDash = false;
		GetPlayerStatsComp()->GrantInvincibility(FMath::Max(DashInvincibilityTime, GetPlayerStatsComp()->GetDashLength()));
		SetPlayerSpeed(GetPlayerStatsComp()->GetMoveSpeed() * 4);

		if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
		{
			I->PlaySoundInterrupt(I->GetLibrary()->SFX_PlayerDash);
		}
	}

}

// - Debug Overlay -
#if UE_WITH_CHEAT_MANAGER
void AUC_Player::NextOverlay(const FInputActionValue& Value)
{
	if (UDebugOverlaySubsystem* Ovl = GetWorld()->GetSubsystem<UDebugOverlaySubsystem>())
		Ovl->SwitchOverlay(Ovl->GetOverlayIndex() + 1);
}

void AUC_Player::PreviousOverlay(const FInputActionValue& Value)
{
	if (UDebugOverlaySubsystem* Ovl = GetWorld()->GetSubsystem<UDebugOverlaySubsystem>())
		Ovl->SwitchOverlay(Ovl->GetOverlayIndex() - 1);
}

void AUC_Player::TriggerOverlay(const FInputActionValue& Value)
{
	if (UDebugOverlaySubsystem* Ovl = GetWorld()->GetSubsystem<UDebugOverlaySubsystem>())
		Ovl->TriggerOverlay();
}
#endif

void AUC_Player::PlayerPause(const FInputActionValue& Value)
{
	if (isPaused)
	{
		ResumeGame();
	}
	else
	{
		PauseGame();
	}
}

void AUC_Player::SetPlayerSpeed(float value)
{
	this->GetCharacterMovement()->MaxWalkSpeed = value;
}

void AUC_Player::LevelUpPause()
{
	APlayerController* PController = Cast<APlayerController>(GetController());
	if (!PController)
	{
		UE_LOG(LogPlayer, Error, TEXT("Error: Player Controller Cast failed!!!"));
		return;
	}
	if (isPaused)
	{
		return;
	}
	PController->SetPause(true);
	isPaused = true;

}

void AUC_Player::LevelUpResume()
{
	APlayerController* PController = Cast<APlayerController>(GetController());
	if (!PController || !isPaused)
	{
		return;
	}

	PController->SetPause(false);
	isPaused = false;

	SpawnLevelUX();
}

void AUC_Player::PauseGame()
{
	APlayerController* PController = Cast<APlayerController>(GetController());
	if (!PController)
	{
		UE_LOG(LogPlayer, Error, TEXT("Error: Player Controller Cast failed!!!"));
		return;
	}
	if (isPaused)
	{
		return;
	}

	PController->SetPause(true);
	isPaused = true;

	if (PlayerHUD)
	{
		PlayerHUD->isPaused = true;
		PlayerHUD->SetVisibility(ESlateVisibility::Hidden);
	}

	if (PauseHUD && !PauseHUD->IsInViewport())
	{
		PauseHUD->AddToViewport();
	}

	// Game And UI: the mouse can click the buttons, and Esc/P still reaches IA_Pause to resume
	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	PController->SetInputMode(InputMode);
	PController->bShowMouseCursor = true;
}

void AUC_Player::ResumeGame()
{

	APlayerController* PController = Cast<APlayerController>(GetController());
	if (!PController || !isPaused)
	{
		return;
	}
	OnResume.ExecuteIfBound();
	PController->SetPause(false);
	isPaused = false;

	if (PlayerHUD)
	{
		PlayerHUD->isPaused = false;
		PlayerHUD->SetVisibility(ESlateVisibility::Visible);
	}

	if (PauseHUD && PauseHUD->IsInViewport())
	{
		PauseHUD->RemoveFromParent();
	}

	PController->SetInputMode(FInputModeGameOnly());
	PController->bShowMouseCursor = false;
}

void AUC_Player::UpdatePickUpRadius(float value)
{
	PickUpRadius->SetSphereRadius(value);
}

void AUC_Player::HandlePickUpOverlap(UPrimitiveComponent* OverlapComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int OtherBodyIndex, bool FromSweep, const FHitResult& SweepResult)
{
	if (OtherActor) {
		AEXP_PickUp* EXP_PickUp = Cast<AEXP_PickUp>(OtherActor);
		AHealth_PickUp* Health_PickUp = Cast<AHealth_PickUp>(OtherActor);
		AMagnet_PickUp* Magnet_PickUp = Cast<AMagnet_PickUp>(OtherActor);


		if (EXP_PickUp || Health_PickUp || Magnet_PickUp) {
			AttractedActors.Add(OtherActor);
		}
		else {
			return;
		}
	}
}

void AUC_Player::PlayEXPSound()
{
	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		if (I->GetLibrary()->SFX_EXPPickUp) {

			if (EXPPitchTimer >= 3)
			{
				EXPPitchTimer = 0;
				EXPPitch = 0.8;
			}
			else
			{
				EXPPitchTimer = 0;
			}

			EXPPitch = EXPPitch + 0.2f;
			I->PlaySound(I->GetLibrary()->SFX_EXPPickUp, EXPPitch);
		}

	}
}

void AUC_Player::PassiveEnable(EPassives ThePassive)
{
	switch (ThePassive) {
	case(EPassives::Villager):
		GetPlayerStatsComp()->BalancedPassive = true;
		break;
	case(EPassives::Wizard):
		GetPlayerStatsComp()->WizardPassive = true;
		break;
	case(EPassives::Fighter):
		GetPlayerStatsComp()->WarriorPassive = true;
		break;
	case(EPassives::Ranger):
		GetPlayerStatsComp()->ModernPassive = true;
		break;
	}
}

void AUC_Player::UpdateKeyBinds()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	ULocalPlayer* LocalPlayer = PC ? PC->GetLocalPlayer() : nullptr;
	if (!LocalPlayer) return;
	UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	UUGI_SUGameInstance* GI = Cast<UUGI_SUGameInstance>(GetGameInstance());
	if (InputSubsystem && GI && GI->PlayerMappingContext)
	{
		UEnhancedInputUserSettings* UserSettings = InputSubsystem->GetUserSettings();
		InputSubsystem->ClearAllMappings();
		InputSubsystem->AddMappingContext(GI->PlayerMappingContext, 0);
		if (UserSettings)
		{
			UserSettings->ApplySettings();
			UserSettings->AsyncSaveSettings();
		}
	}
}

void AUC_Player::LoadPlayerData()
{
	if (PlayerData) {
		if (GetPlayerStatsComp()) {
			UBalancedPlayerDataAsset* Data = Cast<UBalancedPlayerDataAsset>(PlayerData);
			if (Data) {
				PassiveEnable(Data->Passive);
				GetPlayerStatsComp()->SetAttack(Data->Attack);
				GetPlayerStatsComp()->SetMaxHealth(Data->MaxHealth);
				GetPlayerStatsComp()->SetDashCooldown(Data->DashCooldown);
				GetPlayerStatsComp()->SetDashingLength(Data->DashLength);
				GetPlayerStatsComp()->SetRegen(Data->Regen);
				GetPlayerStatsComp()->SetProjectileAmount(Data->ProjectileAmount);
				GetPlayerStatsComp()->SetProjectileSpeed(Data->ProjectileSpeed);
				GetPlayerStatsComp()->SetPickupRange(Data->PickupRange);
				GetPlayerStatsComp()->SetMoveSpeeds(Data->MoveSpeed);
				GetPlayerStatsComp()->SetEvasion(Data->Evasion);
				GetPlayerStatsComp()->SetLifeStealStat(Data->LifeSteal);
				GetPlayerStatsComp()->SetWeaponAttack(Data->WeaponAttack);
				GetPlayerStatsComp()->SetDefense(Data->Defense);
				GetPlayerStatsComp()->SetAttackSpeed(Data->AttackSpeed);
				GetPlayerStatsComp()->SetHealAmount(Data->HealAmount);
				GetPlayerStatsComp()->SetEXPGain(Data->EXPGain);
				GetPlayerStatsComp()->SetReflectStat(Data->Reflect);
				GetMesh()->SetSkeletalMeshAsset(Data->Model);
				GetMesh()->SetAnimInstanceClass(Data->Animation);
				StartingWeapons = Data->StartingWeapons;
				SetInventoryMaxSlots(Data->InventoryMaxSlots);
				GetCharacterMovement()->MaxWalkSpeed = PlayerStatsComponent->GetMoveSpeed();
				PickUpRadius->SetSphereRadius(PlayerStatsComponent->GetPickupRange());
			}
		}
	}
}

void AUC_Player::SpawnLevelUX()
{
	if (NiagaraLevelComponent != nullptr) {
		UE_LOG(LogPlayer, Log, TEXT("SpawnLevelUX Spawned!!!"));
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, NiagaraLevelComponent, this->GetActorLocation(), this->GetActorRotation(),
			this->GetActorScale(), true, true, ENCPoolMethod::AutoRelease, true);
	}
	else
	{
		UE_LOG(LogPlayer, Error, TEXT("LevelUX Niagara Component is not set!!!"));
	}
}

void AUC_Player::StartBossSting()
{
	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		I->PlaySoundInterrupt(I->GetLibrary()->SFX_BossSting);
	}
}

void AUC_Player::StartGameplayMusic(float NewFadeIn, float OldFadeOut)
{
	// Add more logic here if the gameplay music changes during a run.

	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		I->PlayMusic(I->GetLibrary()->BGM_GameplaySong, NewFadeIn, OldFadeOut);
	}
}

void AUC_Player::StartVictorySounds(float NewFadeIn, float OldFadeOut)
{
	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		// Play victory fanfare sounds here

		I->StopMusic(OldFadeOut);
	}
}

void AUC_Player::StopBossMusic(bool bFinalBoss)
{
	bFinalBoss ? StartVictorySounds(VictoryFadeInTime, VictoryFadeOutTime) : StartGameplayMusic(BossMusicFadeInTime, BossMusicFadeOutTime);
}

void AUC_Player::StartBossMusic(USoundBase* BossTheme, float NewFadeIn, float OldFadeOut)
{
	if (!IsValid(BossTheme)) UE_LOG(LogPlayer, Warning, TEXT("Boss does not have a BossTheme set; skipping playback."));

	if (IAudioManagerInterface* I = Cast<IAudioManagerInterface>(GetWorld()->GetGameInstance()))
	{
		I->PlayMusic(BossTheme, NewFadeIn, OldFadeOut);
	}
}

UCapsuleComponent* AUC_Player::GetCapsuleComponent()
{
	return FindComponentByClass<UCapsuleComponent>();
}

USphereComponent* AUC_Player::GetRadiusComponent()
{
	return PickUpRadius;
}