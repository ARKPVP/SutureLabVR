#pragma once

#include "CoreMinimal.h"
#include "SutureScoringTypes.generated.h"

/** Score categories (9 categories, 100 points total). */
UENUM(BlueprintType)
enum class ESutureScoreCategory : uint8
{
	EntryExitPosition     = 0, // 15
	StitchSpacing         = 1, // 15
	NeedleAnglePath       = 2, // 15
	TensionApproximation  = 3, // 15
	ProcedureSequence     = 4, // 10
	InstrumentUse         = 5, // 10
	TissueSafety          = 6, // 10
	TimeContinuity        = 7, //  5
	FinalResult           = 8  //  5
};

UENUM(BlueprintType)
enum class ESutureTrainingState : uint8
{
	Ready,
	NeedleHeld,
	EntryRegistered,
	ExitRegistered,
	PullThrough,
	KnotReady,
	KnotLocked,
	CutComplete,
	EvaluateStitch,
	ReadyNextStitch,
	AttemptComplete
};

UENUM(BlueprintType)
enum class ESutureWoundSide : uint8
{
	None,
	SideA,
	SideB
};

UENUM(BlueprintType)
enum class ESutureDifficulty : uint8
{
	Easy,
	Medium,
	Hard
};

/** Per-difficulty tuning parameters.
 *  The reference models are split by difficulty (easy/medium/hard);
 *  these values drive how deep the needle must penetrate, how much tissue
 *  resistance it meets, and how strict the scoring tolerances are. */
USTRUCT(BlueprintType)
struct FSutureDifficultySettings
{
	GENERATED_BODY()

	/** How deep the needle tip must go before pull-through is accepted (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Difficulty")
	float RequiredPenetrationDepthCm = 1.0f;

	/** Target depth for a full-score pass (cm) — used for angle/depth feedback. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Difficulty")
	float IdealPenetrationDepthCm = 1.5f;

	/** Max tissue resistance force before the needle jams (arbitrary units). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Difficulty")
	float MaxResistanceForce = 100.0f;

	/** Time limit for one stitch attempt (seconds); 0 = unlimited. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Difficulty")
	float StitchTimeLimitSeconds = 0.0f;

	/** Multiplier applied to all score tolerances (1.0 = strict, >1 = forgiving). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Difficulty")
	float ToleranceMultiplier = 1.0f;

	/** Acceptable bite-distance deviation from wound edge (mm) before penalty. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Difficulty")
	float BiteToleranceMm = 3.0f;

	/** Returns the default set per difficulty. */
	static FSutureDifficultySettings MakeDefault(ESutureDifficulty Difficulty)
	{
		FSutureDifficultySettings S;
		switch (Difficulty)
		{
		case ESutureDifficulty::Easy:
			S.RequiredPenetrationDepthCm = 0.8f;
			S.IdealPenetrationDepthCm = 1.2f;
			S.MaxResistanceForce = 60.0f;
			S.StitchTimeLimitSeconds = 60.0f;
			S.ToleranceMultiplier = 1.5f;
			S.BiteToleranceMm = 5.0f;
			break;
		case ESutureDifficulty::Hard:
			S.RequiredPenetrationDepthCm = 1.4f;
			S.IdealPenetrationDepthCm = 2.0f;
			S.MaxResistanceForce = 150.0f;
			S.StitchTimeLimitSeconds = 30.0f;
			S.ToleranceMultiplier = 0.75f;
			S.BiteToleranceMm = 2.0f;
			break;
		case ESutureDifficulty::Medium:
		default:
			break; // keep defaults (1.0 / 1.5 / 100 / 0 / 1.0 / 3.0)
		}
		return S;
	}
};

/** One continuous (banded) metric, e.g. bite distance from wound edge. */
USTRUCT(BlueprintType)
struct FSutureScoreBand
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Rubric")
	float MinValue = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Rubric")
	float MaxValue = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Rubric")
	float Points = 0.0f;

	/** Inclusive range check. */
	bool Contains(float Value) const
	{
		return Value >= MinValue && Value <= MaxValue;
	}
};

/** A metric with named id and ordered score bands (first match wins). */
USTRUCT(BlueprintType)
struct FSutureMetricSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Rubric")
	FName MetricId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Rubric")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Rubric")
	float MaxPoints = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Rubric")
	TArray<FSutureScoreBand> Bands;

	/** Evaluate a value against the bands. Returns 0 when no band matches. */
	float ScoreValue(float Value) const
	{
		for (const FSutureScoreBand& Band : Bands)
		{
			if (Band.Contains(Value))
			{
				return Band.Points;
			}
		}
		return 0.0f;
	}
};

/** Per-category result: earned points out of full points plus per-metric detail. */
USTRUCT(BlueprintType)
struct FSutureScoreCategoryResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	ESutureScoreCategory Category = ESutureScoreCategory::EntryExitPosition;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	int32 FullPoints = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	int32 EarnedPoints = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	TArray<FName> WeakMetricIds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	TArray<FText> Feedback;
};

/** Metrics captured for one complete stitch. */
USTRUCT(BlueprintType)
struct FSutureStitchRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	FVector EntryLocal = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	FVector ExitLocal = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	float BiteDistanceFromEdgeMm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	float EntryExitSideDifferenceMm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	float StitchSpacingMm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	float AlignmentDeviationMm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	float NeedleAngleDeg = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	float WoundGapAfterTensionMm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	float SimulatedTensionPct = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	float TissueDeformationMm = 0.0f;
};

/** One completed training attempt (synthetic record for persistence + scoring). */
USTRUCT(BlueprintType)
struct FSutureAttemptRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	FString ScenarioId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	ESutureDifficulty Difficulty = ESutureDifficulty::Easy;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	int64 StartedTimestamp = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	int64 FinishedTimestamp = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	float DurationSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	int32 TotalPoints = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	TArray<FSutureScoreCategoryResult> CategoryResults;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|Scoring")
	TArray<FSutureStitchRecord> Stitches;
};
