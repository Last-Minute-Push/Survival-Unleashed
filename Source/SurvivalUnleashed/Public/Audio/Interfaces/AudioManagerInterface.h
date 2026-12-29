// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

#include "UObject/Interface.h"
#include "Audio/Helpers/AudioLibrary.h"

#include "AudioManagerInterface.generated.h"

USTRUCT(BlueprintType)
struct FAudioLocationInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere) bool bVectorLocation = false;
	UPROPERTY(EditAnywhere) USceneComponent* AudioAttachment = nullptr;
	UPROPERTY(EditAnywhere) FName AttachPoint = NAME_None;
	UPROPERTY(EditAnywhere) FVector AudioLocation = FVector::ZeroVector;

	FAudioLocationInfo() {};

	FAudioLocationInfo(const FVector& Location)
	{
		bVectorLocation = true;
		AudioLocation = Location;
	}

	FAudioLocationInfo(USceneComponent* Attachment)
	{
		Attachment ? AudioAttachment = Attachment : nullptr;
	}

	FAudioLocationInfo(USceneComponent* Attachment, FName AttachPointName)
	{
		Attachment ? AudioAttachment = Attachment : nullptr;
		AttachPoint = AttachPointName;
	}
};

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UAudioManagerInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class SURVIVALUNLEASHED_API IAudioManagerInterface
{
	GENERATED_BODY()

public:

	// General
	virtual const UAudioLibrary* GetLibrary() = 0;
	virtual USoundBase* GetRandomSound(TArray<USoundBase*> Sounds) const = 0;
	virtual float GetMasterVolume() const = 0;
	virtual float GetMusicVolume(bool bRaw = false) const = 0;
	virtual float GetSoundVolume(bool bRaw = false) const = 0;
	virtual void SetMasterVolume(float Volume) = 0;
	virtual void SetMusicVolume(float Volume) = 0;
	virtual void SetSoundVolume(float Volume) = 0;


	// Music
	UFUNCTION() virtual uint64 PlayMusic(USoundBase* Music, const float NewFadeIn = 0, const float OldFadeOut = 0, const float PitchMultiplier = 1, USoundConcurrency* ConcurrencySettings = nullptr) = 0;
	UFUNCTION() virtual void SetMusicPause(const bool bPaused) = 0;
	UFUNCTION() virtual uint64 StackMusic(USoundBase* Music, const float FadeIn = 0, const float PitchMultiplier = 1, USoundConcurrency* ConcurrencySettings = nullptr) = 0;
	UFUNCTION() virtual void DestackMusic(const float FadeOut = 0.f, const bool bSkipResume = false) = 0;
	UFUNCTION() virtual void ResetStack() = 0;
	UFUNCTION() virtual void StopMusic(const float FadeOut = 0) = 0;

	// Sounds
	UFUNCTION() virtual UAudioComponent* GetAudioComponent(uint64 AudioComponentID) = 0;

	// Cheapest option: returns no ID and can't be paused or stopped. Use for hits, pickups, UI clicks.
	UFUNCTION() virtual void PlaySoundOneShot(USoundBase * Sound, const float PitchMultiplier = 1, USoundConcurrency* ConcurrencySettings = nullptr) = 0;

	UFUNCTION() virtual uint64 PlaySound(USoundBase* Sound, const FAudioLocationInfo& Info = FAudioLocationInfo(), const float PitchMultiplier = 1, USoundConcurrency* ConcurrencySettings = nullptr) = 0;
	UFUNCTION() virtual uint64 PlaySoundInterrupt(USoundBase* Sound, const FAudioLocationInfo& Info = FAudioLocationInfo(), const float PitchMultiplier = 1, USoundConcurrency* ConcurrencySettings = nullptr) = 0;
	UFUNCTION() virtual void SetSoundPause(USoundBase const* Sound, const bool bPaused) = 0;
	UFUNCTION() virtual void SetOneSoundPause(const uint64 AudioComponentID, const bool bPaused) = 0;
	UFUNCTION() virtual void SetAllSoundPause(const bool bPaused) = 0;
	UFUNCTION() virtual void StopSound(USoundBase const* Sound, const float FadeOut = 0.f) = 0;
	UFUNCTION() virtual void StopOneSound(const uint64 AudioComponentID, const float FadeOut = 0.f) = 0;
	UFUNCTION() virtual void StopAllSound(const float FadeOut = 0.f) = 0;
};
