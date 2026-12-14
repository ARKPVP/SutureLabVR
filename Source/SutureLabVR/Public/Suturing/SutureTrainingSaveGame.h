#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Suturing/SutureScoringTypes.h"
#include "SutureTrainingSaveGame.generated.h"

/**
 * Local persistence for completed attempts. Slot: SutureLab_Profile_v1.
 * Stores newest-first history plus a bounded record count to keep the save small.
 */
UCLASS()
class SUTURELABVR_API USutureTrainingSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, Category = "SutureLab|Save")
	int32 SchemaVersion = 1;

	UPROPERTY(VisibleAnywhere, Category = "SutureLab|Save")
	FString ProfileName = TEXT("Player");

	/** Newest first. */
	UPROPERTY(VisibleAnywhere, Category = "SutureLab|Save")
	TArray<FSutureAttemptRecord> Attempts;

	/** Keeps the last N attempts only (0 = unlimited). */
	UPROPERTY(EditAnywhere, Category = "SutureLab|Save")
	int32 MaxRecordCount = 50;

	void AddAttempt(const FSutureAttemptRecord& Record)
	{
		Attempts.Insert(Record, 0);
		if (MaxRecordCount > 0 && Attempts.Num() > MaxRecordCount)
		{
			Attempts.SetNum(MaxRecordCount);
		}
	}

	/** Average of all stored attempts, or 0 when empty. */
	int32 GetAverageScore() const
	{
		if (Attempts.Num() == 0)
		{
			return 0;
		}
		int32 Sum = 0;
		for (const FSutureAttemptRecord& Attempt : Attempts)
		{
			Sum += Attempt.TotalPoints;
		}
		return FMath::RoundToInt(static_cast<float>(Sum) / static_cast<float>(Attempts.Num()));
	}
};