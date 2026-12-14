#pragma once

#include "CoreMinimal.h"
#include "Subsystems/EngineSubsystem.h"
#include "Suturing/SutureScoringTypes.h"
#include "SutureProfileSubsystem.generated.h"

class USutureTrainingSaveGame;

/**
 * Engine-level profile subsystem: loads the local save once, exposes history
 * and average, and persists every completed attempt to slot SutureLab_Profile_v1.
 */
UCLASS()
class SUTURELABVR_API USutureProfileSubsystem : public UEngineSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "SutureLab|Profile")
	void SaveAttempt(const FSutureAttemptRecord& Record);

	UFUNCTION(BlueprintPure, Category = "SutureLab|Profile")
	const TArray<FSutureAttemptRecord>& GetHistory() const;

	UFUNCTION(BlueprintPure, Category = "SutureLab|Profile")
	int32 GetAverageScore() const;

	UFUNCTION(BlueprintCallable, Category = "SutureLab|Profile")
	void ClearHistory();

	UFUNCTION(BlueprintPure, Category = "SutureLab|Profile")
	bool HasHistory() const;

	static const FString SaveSlotName;

private:
	UPROPERTY()
	TObjectPtr<USutureTrainingSaveGame> SaveGame = nullptr;

	void Load();
	void Save() const;
};