#include "Suturing/SutureTrainingComponent.h"

#include "Suturing/SutureRubricDataAsset.h"

#include "Engine/World.h"
#include "Misc/DateTime.h"
#include "TimerManager.h"

USutureTrainingComponent::USutureTrainingComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void USutureTrainingComponent::BeginPlay()
{
	Super::BeginPlay();
	SetState(ESutureTrainingState::Ready);
}

void USutureTrainingComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (CurrentState == ESutureTrainingState::Ready || CurrentState == ESutureTrainingState::AttemptComplete)
	{
		return;
	}

	// Continuity: track the longest pause while the attempt is in progress.
	if (CurrentState != ESutureTrainingState::KnotLocked)
	{
		CurrentPauseSeconds += DeltaTime;
		MaxPauseSeconds = FMath::Max(MaxPauseSeconds, CurrentPauseSeconds);
	}

	// Knot dwell: once both ends are held in range, require the dwell time.
	AdvanceKnotDwell(DeltaTime);
}

void USutureTrainingComponent::AdvanceKnotDwell(float DeltaSeconds)
{
	if (bKnotDwellActive && CurrentState == ESutureTrainingState::KnotReady)
	{
		KnotDwellSeconds += DeltaSeconds;
		if (KnotDwellSeconds >= KnotDwellTimeSeconds)
		{
			SetState(ESutureTrainingState::KnotLocked);
			bKnotLocked = true;
			bKnotDwellActive = false;
		}
	}
}

void USutureTrainingComponent::SetState(ESutureTrainingState NewState)
{
	if (CurrentState == NewState)
	{
		return;
	}
	CurrentState = NewState;
	OnStateChanged.Broadcast(CurrentState);
}

void USutureTrainingComponent::BeginAttempt(const FString& ScenarioId, ESutureDifficulty Difficulty)
{
	AttemptScenarioId = ScenarioId;
	AttemptDifficulty = Difficulty;
	DifficultySettings = FSutureDifficultySettings::MakeDefault(Difficulty);
	AttemptStartTimestamp = FDateTime::UtcNow().ToUnixTimestamp();
	AttemptDurationSeconds = 0.0f;
	AttemptFinishTimestamp = 0;

	CompletedStitchCount = 0;
	ProceduralErrorCount = 0;
	OutOfTargetCount = 0;
	WrongPokeCount = 0;
	WrongCollisionCount = 0;
	SevereWarningCount = 0;
	WrongOrderCount = 0;
	MissingStepCount = 0;
	WrongToolUseCount = 0;
	MaxPauseSeconds = 0.0f;
	CurrentPauseSeconds = 0.0f;
	KnotDwellSeconds = 0.0f;
	bKnotDwellActive = false;
	bKnotLocked = false;
	bNeedleHolderUsed = false;
	bDirectHandGrabUsed = false;
	bEntryPending = false;
	StitchRecords.Reset();
	CurrentStitch = FSutureStitchRecord();
	CurrentPenetrationDepthCm = 0.0f;
	WoundClosurePct = 0.0f;
	FinalWoundGapMm = 0.0f;
	bStitchLineEven = true;
	bKnotComplete = false;

	SetState(ESutureTrainingState::Ready);
}

void USutureTrainingComponent::EndAttempt()
{
	AttemptFinishTimestamp = FDateTime::UtcNow().ToUnixTimestamp();
	AttemptDurationSeconds = static_cast<float>(FMath::Max(0, AttemptFinishTimestamp - AttemptStartTimestamp));
	FinalWoundGapMm = WoundGapMm;
	SetState(ESutureTrainingState::AttemptComplete);
}

void USutureTrainingComponent::OnNeedleGrabbed(bool bViaHolder)
{
	bNeedleHolderUsed = bNeedleHolderUsed || bViaHolder;
	if (!bViaHolder)
	{
		bDirectHandGrabUsed = true;
	}

	switch (CurrentState)
	{
	case ESutureTrainingState::Ready:
	case ESutureTrainingState::ReadyNextStitch:
		SetState(ESutureTrainingState::NeedleHeld);
		break;
	default:
		// Grabbing while already holding is a procedural error.
		++WrongOrderCount;
		++ProceduralErrorCount;
		break;
	}
}

void USutureTrainingComponent::OnNeedleReleased()
{
	if (CurrentState == ESutureTrainingState::NeedleHeld)
	{
		// Returning to Ready is allowed; any captured entry is discarded.
		SetState(ESutureTrainingState::Ready);
	}
}

void USutureTrainingComponent::RegisterNeedleHit(const FVector& HitLocation, const FVector& HitNormal,
	ESutureWoundSide Side)
{
	CurrentPauseSeconds = 0.0f; // interaction resets the idle timer

	// Entry is valid while holding the needle; exit is valid after the entry is registered.
	if (CurrentState != ESutureTrainingState::NeedleHeld &&
		CurrentState != ESutureTrainingState::EntryRegistered)
	{
		++WrongOrderCount;
		++ProceduralErrorCount;
		return;
	}

	if (Side == ESutureWoundSide::None)
	{
		++WrongPokeCount;
		++ProceduralErrorCount;
		return;
	}

	if (!bEntryPending)
	{
		// First hit of this stitch: entry.
		PendingEntryLocal = HitLocation;
		PendingEntryNormal = HitNormal;
		PendingEntrySide = Side;
		bEntryPending = true;
		SetState(ESutureTrainingState::EntryRegistered);
		return;
	}

	// Second hit: exit. Must alternate sides when required.
	if (bRequireAlternatingSides && Side == PendingEntrySide)
	{
		++WrongPokeCount;
		++ProceduralErrorCount;
		return;
	}

	CurrentStitch.EntryLocal = PendingEntryLocal;
	CurrentStitch.ExitLocal = HitLocation;
	CurrentStitch.EntryExitSideDifferenceMm = FVector::Dist(PendingEntryLocal, HitLocation);
	CurrentStitch.NeedleAngleDeg = FMath::RadiansToDegrees(FMath::Acos(
		FVector::DotProduct(PendingEntryNormal, (HitLocation - PendingEntryLocal).GetSafeNormal())));
	PendingEntrySide = Side;
	SetState(ESutureTrainingState::ExitRegistered);
}

void USutureTrainingComponent::SetCurrentStitchBiteDistanceMm(float BiteDistanceMm)
{
	CurrentStitch.BiteDistanceFromEdgeMm = BiteDistanceMm;
}

void USutureTrainingComponent::SetCurrentStitchPathDeviationMm(float PathDeviationMm)
{
	CurrentStitch.AlignmentDeviationMm = PathDeviationMm;
}

void USutureTrainingComponent::SetCurrentPenetrationDepthCm(float DepthCm)
{
	CurrentPenetrationDepthCm = FMath::Max(0.0f, DepthCm);
	CurrentStitch.TissueDeformationMm = FMath::Max(CurrentStitch.TissueDeformationMm, CurrentPenetrationDepthCm * 10.0f); // cm -> mm approximation for feedback
}

void USutureTrainingComponent::RegisterPullThrough(float TensionPercent, float GapMm, float TissueDeformationMm)
{
	CurrentPauseSeconds = 0.0f;

	if (CurrentState != ESutureTrainingState::ExitRegistered)
	{
		++WrongOrderCount;
		++ProceduralErrorCount;
		return;
	}

	// The needle must actually penetrate to the required depth for the chosen difficulty
	// before the thread can be pulled through.
	if (CurrentPenetrationDepthCm < DifficultySettings.RequiredPenetrationDepthCm)
	{
		++WrongOrderCount;
		++ProceduralErrorCount;
		return;
	}

	TensionPct = TensionPercent;
	WoundGapMm = GapMm;
	DeformationMm = TissueDeformationMm;
	CurrentStitch.WoundGapAfterTensionMm = GapMm;
	CurrentStitch.SimulatedTensionPct = TensionPercent;
	CurrentStitch.TissueDeformationMm = TissueDeformationMm;
	SetState(ESutureTrainingState::PullThrough);
}

void USutureTrainingComponent::RegisterThreadEndsDwell(bool bBothEndsHeld, float HolderDistanceCm)
{
	CurrentPauseSeconds = 0.0f;

	if (CurrentState != ESutureTrainingState::PullThrough)
	{
		bKnotDwellActive = false;
		KnotDwellSeconds = 0.0f;
		return;
	}

	if (bBothEndsHeld && HolderDistanceCm <= KnotRadiusCm)
	{
		bKnotDwellActive = true;
		if (KnotDwellSeconds == 0.0f)
		{
			SetState(ESutureTrainingState::KnotReady);
		}
	}
	else
	{
		bKnotDwellActive = false;
		KnotDwellSeconds = 0.0f;
	}
}

void USutureTrainingComponent::RegisterScissorsCut(bool bInCutZone, bool bKnotExists)
{
	CurrentPauseSeconds = 0.0f;

	if (CurrentState != ESutureTrainingState::KnotLocked)
	{
		++WrongOrderCount;
		++ProceduralErrorCount;
		return;
	}

	if (!bInCutZone || !bKnotExists)
	{
		++WrongCollisionCount;
		++ProceduralErrorCount;
		return;
	}

	// Stitch is complete: capture metrics and evaluate closure.
	FSutureStitchRecord Completed = CurrentStitch;
	CompletedStitchCount++;

	// Stitch spacing: distance between the previous exit and this entry, along the wound line.
	if (StitchRecords.Num() > 0)
	{
		const float Spacing = FVector::Dist(StitchRecords.Last().ExitLocal, Completed.EntryLocal);
		Completed.StitchSpacingMm = Spacing;
		AccumulatedSpacingMm += Spacing;
	}

	StitchRecords.Add(Completed);
	ApplyStitchClosure();

	// Reset for the next stitch.
	CurrentStitch = FSutureStitchRecord();
	bEntryPending = false;
	bKnotLocked = false;
	KnotDwellSeconds = 0.0f;
	bKnotDwellActive = false;

	SetState(ESutureTrainingState::ReadyNextStitch);
}

void USutureTrainingComponent::RegisterToolError()
{
	++WrongToolUseCount;
	++ProceduralErrorCount;
}

void USutureTrainingComponent::ApplyStitchClosure()
{
	// Ideal tension closes the wound fully; too little tension leaves the wound
	// open; too much tension still closes it but adds tissue deformation.
	float ClosureThisStitch = StitchClosurePct;
	if (TensionPct < IdealTensionMinPct)
	{
		// Linear falloff: 0% tension -> 0% closure contribution.
		ClosureThisStitch *= FMath::Clamp(TensionPct / FMath::Max(1.0f, IdealTensionMinPct), 0.0f, 1.0f);
	}
	else if (TensionPct > IdealTensionMaxPct)
	{
		// Over-tension: full closure but tissue deformation penalty.
		DeformationMm += OverTensionDeformationMm;
		CurrentStitch.TissueDeformationMm = FMath::Max(CurrentStitch.TissueDeformationMm, DeformationMm);
	}

	WoundClosurePct = FMath::Clamp(WoundClosurePct + ClosureThisStitch, 0.0f, 100.0f);
	FinalWoundGapMm = FMath::Max(0.0f, WoundGapMm * (1.0f - WoundClosurePct / 100.0f));
}

void USutureTrainingComponent::RegisterOutOfTarget()
{
	++OutOfTargetCount;
	++ProceduralErrorCount;
}

void USutureTrainingComponent::RegisterWrongPoke()
{
	++WrongPokeCount;
	++ProceduralErrorCount;
}

void USutureTrainingComponent::RegisterWrongCollision()
{
	++WrongCollisionCount;
	++ProceduralErrorCount;
}

void USutureTrainingComponent::RegisterSevereWarning()
{
	++SevereWarningCount;
	++ProceduralErrorCount;
}

bool USutureTrainingComponent::IsStateValidForScoring() const
{
	return CompletedStitchCount > 0;
}

FSutureAttemptRecord USutureTrainingComponent::BuildAttemptRecord() const
{
	FSutureAttemptRecord Record;
	Record.ScenarioId = AttemptScenarioId;
	Record.Difficulty = AttemptDifficulty;
	Record.StartedTimestamp = AttemptStartTimestamp;
	Record.FinishedTimestamp = AttemptFinishTimestamp;
	Record.DurationSeconds = AttemptDurationSeconds;
	Record.Stitches = StitchRecords;
	return Record;
}

int32 USutureTrainingComponent::ScoreCurrentAttempt(TArray<FSutureScoreCategoryResult>& OutCategoryResults)
{
	if (!Rubric)
	{
		UE_LOG(LogTemp, Error, TEXT("SutureTrainingComponent: no Rubric data asset assigned."));
		return 0;
	}

	FSutureScoreInputs Inputs;
	Inputs.Difficulty = AttemptDifficulty;
	Inputs.DurationSeconds = AttemptDurationSeconds;
	Inputs.MaxPauseSeconds = MaxPauseSeconds;
	Inputs.OutOfTargetCount = OutOfTargetCount;
	Inputs.WrongPokeCount = WrongPokeCount;
	Inputs.WrongCollisionCount = WrongCollisionCount;
	Inputs.SevereWarningCount = SevereWarningCount;
	Inputs.WrongOrderCount = WrongOrderCount;
	Inputs.MissingStepCount = MissingStepCount;
	Inputs.WrongToolUseCount = WrongToolUseCount;
	Inputs.WoundGapAfterTensionMm = WoundGapMm;
	Inputs.SimulatedTensionPct = TensionPct;
	Inputs.TissueDeformationMm = DeformationMm;
	Inputs.FinalWoundGapMm = FinalWoundGapMm;
	Inputs.bStitchLineEven = bStitchLineEven;
	Inputs.bKnotComplete = bKnotComplete;

	// Aggregate first stitch metrics where relevant (spacing/consistency need ≥2 stitches).
	if (StitchRecords.Num() >= 1)
	{
		Inputs.BiteDistanceFromEdgeMm = StitchRecords[0].BiteDistanceFromEdgeMm;
		Inputs.EntryExitSideDifferenceMm = StitchRecords[0].EntryExitSideDifferenceMm;
		Inputs.NeedleAngleDeg = StitchRecords[0].NeedleAngleDeg;
	}
	if (StitchRecords.Num() >= 2)
	{
		Inputs.StitchSpacingMm = AccumulatedSpacingMm / FMath::Max(1, StitchRecords.Num() - 1);
	}

	const int32 Total = Rubric->ScoreInputs(Inputs, OutCategoryResults);
	if (OnAttemptFinished.IsBound())
	{
		OnAttemptFinished.Broadcast(Total);
	}
	return Total;
}