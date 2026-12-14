#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Suturing/SutureScoringTypes.h"
#include "SutureTrainingComponent.generated.h"

class USutureRubricDataAsset;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSutureStateChanged, ESutureTrainingState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSutureAttemptFinished, int32, TotalPoints);

/**
 * Runtime state machine for a Simple Interrupted Suture attempt.
 *
 * Ready → NeedleHeld → EntryRegistered → ExitRegistered → PullThrough →
 * KnotReady → KnotLocked → CutComplete → EvaluateStitch → ReadyNextStitch | AttemptComplete
 *
 * Deterministic and testable: all metric capture happens through explicit
 * Blueprint-visible methods, and scoring is deferred to USutureRubricDataAsset.
 */
UCLASS(ClassGroup = (SutureLab), meta = (BlueprintSpawnableComponent))
class SUTURELABVR_API USutureTrainingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USutureTrainingComponent();

	// ── Configuration ──────────────────────────────────────────────────────
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Training")
	TObjectPtr<USutureRubricDataAsset> Rubric;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Training")
	FName NeedleTipTag = TEXT("NeedleTip");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Training")
	FName WoundSurfaceTag = TEXT("WoundSurface");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Training")
	FName WoundSideATag = TEXT("WoundSideA");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Training")
	FName WoundSideBTag = TEXT("WoundSideB");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Training")
	float EntryExitSideDifferenceMaxMm = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Training")
	float KnotDwellTimeSeconds = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Training")
	float KnotRadiusCm = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Training")
	float CutZoneOverlapCm = 5.0f;

	/** Difficulty settings override (defaults applied when BeginAttempt is called). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Training")
	FSutureDifficultySettings DifficultySettings;

	/** All stitches must alternate A/B sides; entry must be on the opposite side of the previous exit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Training")
	bool bRequireAlternatingSides = true;

	/** How much one stitch closes the wound (0..100 %). Tension outside the ideal range reduces this. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Closure")
	float StitchClosurePct = 12.0f;

	/** Ideal tension range for clean closure (%). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Closure")
	float IdealTensionMinPct = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Closure")
	float IdealTensionMaxPct = 70.0f;

	/** Extra tissue deformation applied when tension exceeds the ideal max (mm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|Closure")
	float OverTensionDeformationMm = 2.0f;

	// ── State ──────────────────────────────────────────────────────────────
	UPROPERTY(BlueprintReadOnly, Category = "SutureLab|Training")
	ESutureTrainingState CurrentState = ESutureTrainingState::Ready;

	UPROPERTY(BlueprintReadOnly, Category = "SutureLab|Training")
	int32 CompletedStitchCount = 0;

	/** How much of the wound is closed (0..100 %), driven by stitch closure + tension. */
	UPROPERTY(BlueprintReadOnly, Category = "SutureLab|Closure")
	float WoundClosurePct = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "SutureLab|Training")
	int32 ProceduralErrorCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "SutureLab|Training")
	int32 WrongOrderCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "SutureLab|Training")
	int32 WrongPokeCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "SutureLab|Training")
	bool bNeedleHolderUsed = false;

	UPROPERTY(BlueprintReadOnly, Category = "SutureLab|Training")
	bool bDirectHandGrabUsed = false;

	// ── Events ─────────────────────────────────────────────────────────────
	UPROPERTY(BlueprintAssignable, Category = "SutureLab|Training")
	FSutureStateChanged OnStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "SutureLab|Training")
	FSutureAttemptFinished OnAttemptFinished;

	// ── Lifecycle ──────────────────────────────────────────────────────────
	UFUNCTION(BlueprintCallable, Category = "SutureLab|Training")
	void BeginAttempt(const FString& ScenarioId, ESutureDifficulty Difficulty);

	UFUNCTION(BlueprintCallable, Category = "SutureLab|Training")
	void EndAttempt();

	// ── Explicit state transitions (Blueprint-driven, deterministic) ───────
	UFUNCTION(BlueprintCallable, Category = "SutureLab|Training")
	void OnNeedleGrabbed(bool bViaHolder);

	UFUNCTION(BlueprintCallable, Category = "SutureLab|Training")
	void OnNeedleReleased();

	/** Register a needle-tip hit on the wound surface. Fast sweep is handled by USutureNeedleTipComponent. */
	UFUNCTION(BlueprintCallable, Category = "SutureLab|Training")
	void RegisterNeedleHit(const FVector& HitLocation, const FVector& HitNormal, ESutureWoundSide Side);

	/** Set the bite distance (distance from wound edge) for the current stitch. */
	UFUNCTION(BlueprintCallable, Category = "SutureLab|Training")
	void SetCurrentStitchBiteDistanceMm(float BiteDistanceMm);

	/** Set the path deviation of the needle through tissue for the current stitch. */
	UFUNCTION(BlueprintCallable, Category = "SutureLab|Training")
	void SetCurrentStitchPathDeviationMm(float PathDeviationMm);

	/** Feed the live penetration depth from the needle tip (cm). Pull-through is only accepted once it reaches the required depth. */
	UFUNCTION(BlueprintCallable, Category = "SutureLab|Training")
	void SetCurrentPenetrationDepthCm(float DepthCm);

	/** Current penetration depth of the in-progress stitch (cm). */
	UFUNCTION(BlueprintPure, Category = "SutureLab|Training")
	float GetCurrentPenetrationDepthCm() const { return CurrentPenetrationDepthCm; }

	/** True when the needle has penetrated deep enough for the current difficulty. */
	UFUNCTION(BlueprintPure, Category = "SutureLab|Training")
	bool HasRequiredPenetration() const { return CurrentPenetrationDepthCm >= DifficultySettings.RequiredPenetrationDepthCm; }

	/** Current wound closure progress (0..100 %). */
	UFUNCTION(BlueprintPure, Category = "SutureLab|Closure")
	float GetWoundClosurePct() const { return WoundClosurePct; }

	/** Accumulated tissue deformation (mm) from over-tensioning. */
	UFUNCTION(BlueprintPure, Category = "SutureLab|Closure")
	float GetTissueDeformationMm() const { return DeformationMm; }

	/** Final wound gap after closure (mm). */
	UFUNCTION(BlueprintPure, Category = "SutureLab|Closure")
	float GetFinalWoundGapMm() const { return FinalWoundGapMm; }

	/** Current thread tension (0..100 %) of the in-progress stitch. */
	UFUNCTION(BlueprintPure, Category = "SutureLab|Closure")
	float GetTensionPct() const { return TensionPct; }

	UFUNCTION(BlueprintCallable, Category = "SutureLab|Training")
	void RegisterPullThrough(float TensionPct, float WoundGapMm, float TissueDeformationMm);

	UFUNCTION(BlueprintCallable, Category = "SutureLab|Training")
	void RegisterThreadEndsDwell(bool bBothEndsHeld, float HolderDistanceCm);

	UFUNCTION(BlueprintCallable, Category = "SutureLab|Training")
	void RegisterScissorsCut(bool bInCutZone, bool bKnotExists);

	UFUNCTION(BlueprintCallable, Category = "SutureLab|Training")
	void RegisterToolError();

	UFUNCTION(BlueprintCallable, Category = "SutureLab|Training")
	void RegisterOutOfTarget();

	UFUNCTION(BlueprintCallable, Category = "SutureLab|Training")
	void RegisterWrongPoke();

	UFUNCTION(BlueprintCallable, Category = "SutureLab|Training")
	void RegisterWrongCollision();

	UFUNCTION(BlueprintCallable, Category = "SutureLab|Training")
	void RegisterSevereWarning();

	// ── Simulation tick (dwell/continuity capture) ─────────────────────────
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

	/** Advance the knot-dwell timer (called by TickComponent; public for tests). */
	UFUNCTION(BlueprintCallable, Category = "SutureLab|Training")
	void AdvanceKnotDwell(float DeltaSeconds);

	// ── Scoring ────────────────────────────────────────────────────────────
	UFUNCTION(BlueprintCallable, Category = "SutureLab|Training")
	FSutureAttemptRecord BuildAttemptRecord() const;

	UFUNCTION(BlueprintPure, Category = "SutureLab|Training")
	bool IsStateValidForScoring() const;

	/** Call after EndAttempt to evaluate the rubric. */
	UFUNCTION(BlueprintCallable, Category = "SutureLab|Training")
	int32 ScoreCurrentAttempt(TArray<FSutureScoreCategoryResult>& OutCategoryResults);

protected:
	virtual void BeginPlay() override;

private:
	void SetState(ESutureTrainingState NewState);

	/** Applies one stitch's wound closure based on the recorded tension (called on stitch completion). */
	void ApplyStitchClosure();

	// Metric capture
	FString AttemptScenarioId;
	ESutureDifficulty AttemptDifficulty = ESutureDifficulty::Easy;
	int64 AttemptStartTimestamp = 0;
	int64 AttemptFinishTimestamp = 0;
	float AttemptDurationSeconds = 0.0f;

	// Entry/Exit handling
	FVector PendingEntryLocal = FVector::ZeroVector;
	FVector PendingEntryNormal = FVector::ZeroVector;
	ESutureWoundSide PendingEntrySide = ESutureWoundSide::None;
	bool bEntryPending = false;

	// Stitch accumulation
	float AccumulatedSpacingMm = 0.0f;
	float LastExitLocation = 0.0f; // longitudinal coordinate of the previous exit (for spacing)
	TArray<FSutureStitchRecord> StitchRecords;
	FSutureStitchRecord CurrentStitch;

	// Penetration (live, from USutureNeedleTipComponent)
	float CurrentPenetrationDepthCm = 0.0f;

	// Tension/wound state
	float TensionPct = 0.0f;
	float WoundGapMm = 0.0f;
	float DeformationMm = 0.0f;
	bool bKnotLocked = false;

	// Error counters
	int32 OutOfTargetCount = 0;
	int32 WrongCollisionCount = 0;
	int32 SevereWarningCount = 0;
	int32 MissingStepCount = 0;
	int32 WrongToolUseCount = 0;

	// Continuity
	float MaxPauseSeconds = 0.0f;
	float CurrentPauseSeconds = 0.0f;
	float KnotDwellSeconds = 0.0f;
	bool bKnotDwellActive = false;

	// Final result
	float FinalWoundGapMm = 0.0f;
	bool bStitchLineEven = true;
	bool bKnotComplete = false;
};