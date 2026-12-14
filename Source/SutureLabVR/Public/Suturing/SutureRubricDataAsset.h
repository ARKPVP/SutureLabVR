#pragma once

#include "CoreMinimal.h"
#include "Suturing/SutureScoringTypes.h"
#include "SutureRubricDataAsset.generated.h"

/** Raw inputs collected during one attempt, consumed by the rubric. */
USTRUCT(BlueprintType)
struct FSutureScoreInputs
{
	GENERATED_BODY()

	// Entry/Exit position (15)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	float BiteDistanceFromEdgeMm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	float EntryExitSideDifferenceMm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	int32 OutOfTargetCount = 0;

	// Stitch spacing / consistency (15)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	float StitchSpacingMm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	float SpacingVariationMm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	float AlignmentDeviationMm = 0.0f;

	// Needle angle / path (15)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	float NeedleAngleDeg = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	float PathDeviationMm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	int32 WrongPokeCount = 0;

	// Tension / wound approximation (15)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	float WoundGapAfterTensionMm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	float SimulatedTensionPct = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	float TissueDeformationMm = 0.0f;

	// Procedure sequence (10)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	int32 MissingStepCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	int32 WrongOrderCount = 0;

	// Instrument use (10)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	int32 WrongToolUseCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	int32 WrongCollisionCount = 0;

	// Tissue safety (10)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	int32 SevereWarningCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	float ExcessTissueSeconds = 0.0f;

	// Time / continuity (5)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	float DurationSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	float MaxPauseSeconds = 0.0f;

	// Final result (5)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	float FinalWoundGapMm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	bool bStitchLineEven = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	bool bKnotComplete = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Scoring")
	ESutureDifficulty Difficulty = ESutureDifficulty::Easy;
};

/** Data-driven rubric: exact thresholds for training. */
UCLASS(BlueprintType)
class SUTURELABVR_API USutureRubricDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Evaluate all nine categories from raw inputs. Returns total 0-100. */
	UFUNCTION(BlueprintCallable, Category = "SutureLab|Scoring")
	int32 ScoreInputs(const FSutureScoreInputs& Inputs, TArray<FSutureScoreCategoryResult>& OutCategoryResults) const;

	/** Full points for a category (table 6.1). */
	UFUNCTION(BlueprintPure, Category = "SutureLab|Scoring")
	static int32 GetCategoryFullPoints(ESutureScoreCategory Category);

	/** Total of all categories. */
	UFUNCTION(BlueprintPure, Category = "SutureLab|Scoring")
	static int32 GetTotalFullPoints() { return 100; }

	// ---- Category 1: Entry/Exit position (15) ----
	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|EntryExit")
	float BiteDistanceMinMm = 5.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|EntryExit")
	float BiteDistanceMaxMm = 10.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|EntryExit")
	float BiteDistancePartial1Min = 3.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|EntryExit")
	float BiteDistancePartial1Max = 4.9f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|EntryExit")
	float BiteDistancePartial2Min = 10.1f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|EntryExit")
	float BiteDistancePartial2Max = 12.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|EntryExit")
	float BiteDistancePartial3Min = 2.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|EntryExit")
	float BiteDistancePartial3Max = 2.9f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|EntryExit")
	float BiteDistancePartial4Min = 12.1f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|EntryExit")
	float BiteDistancePartial4Max = 15.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|EntryExit")
	float EntryExitSymmetryFullMm = 2.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|EntryExit")
	float EntryExitSymmetryPartial1Mm = 4.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|EntryExit")
	float EntryExitSymmetryPartial2Mm = 6.0f;

	// ---- Category 2: Stitch spacing / consistency (15) ----
	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Spacing")
	float StitchSpacingMinMm = 5.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Spacing")
	float StitchSpacingMaxMm = 10.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Spacing")
	float SpacingVariationFullMm = 2.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Spacing")
	float SpacingVariationPartial1Mm = 4.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Spacing")
	float SpacingVariationPartial2Mm = 6.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Spacing")
	float AlignmentDeviationFullMm = 3.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Spacing")
	float AlignmentDeviationPartialMm = 5.0f;

	// ---- Category 3: Needle angle / path (15) ----
	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Needle")
	float NeedleAngleMinDeg = 75.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Needle")
	float NeedleAngleMaxDeg = 105.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Needle")
	float NeedleAnglePartial1MinDeg = 60.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Needle")
	float NeedleAnglePartial1MaxDeg = 74.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Needle")
	float NeedleAnglePartial2MinDeg = 106.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Needle")
	float NeedleAnglePartial2MaxDeg = 120.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Needle")
	float NeedleAnglePartial3MinDeg = 45.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Needle")
	float NeedleAnglePartial3MaxDeg = 59.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Needle")
	float NeedleAnglePartial4MinDeg = 121.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Needle")
	float NeedleAnglePartial4MaxDeg = 135.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Needle")
	float PathDeviationFullMm = 3.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Needle")
	float PathDeviationPartialMm = 5.0f;

	// ---- Category 4: Tension / wound approximation (15) ----
	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Tension")
	float WoundGapFullMm = 2.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Tension")
	float WoundGapPartial1Mm = 4.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Tension")
	float WoundGapPartial2Mm = 6.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Tension")
	float TensionMinPct = 40.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Tension")
	float TensionMaxPct = 70.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Tension")
	float TensionPartial1MinPct = 30.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Tension")
	float TensionPartial1MaxPct = 39.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Tension")
	float TensionPartial2MinPct = 71.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Tension")
	float TensionPartial2MaxPct = 80.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Tension")
	float TensionPartial3MinPct = 20.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Tension")
	float TensionPartial3MaxPct = 29.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Tension")
	float TensionPartial4MinPct = 81.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Tension")
	float TensionPartial4MaxPct = 90.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Tension")
	float DeformationFullMm = 3.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Tension")
	float DeformationPartial1Mm = 5.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Tension")
	float DeformationPartial2Mm = 7.0f;

	// ---- Category 8: Time / continuity (5) ----
	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Time")
	float EasyTimeLimitSeconds = 300.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Time")
	float MediumTimeLimitSeconds = 480.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Time")
	float HardTimeLimitSeconds = 720.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Time")
	float EasyTimePartialSeconds = 540.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Time")
	float MediumTimePartialSeconds = 720.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Time")
	float HardTimePartialSeconds = 1080.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Time")
	float MaxPauseFullSeconds = 30.0f;

	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Time")
	float MaxPausePartialSeconds = 60.0f;

	// ---- Category 9: Final result (5) ----
	UPROPERTY(EditDefaultsOnly, Category = "SutureLab|Rubric|Final")
	float FinalWoundGapFullMm = 4.0f;
};