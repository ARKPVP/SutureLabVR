#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

#include "Suturing/SutureRubricDataAsset.h"
#include "Suturing/SutureTrainingSaveGame.h"

/**
 * Rubric boundary tests — exact thresholds for scoring.
 * A perfect synthetic attempt must score exactly 100; each threshold edge
 * must return the expected points.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSutureRubricPerfectScoreTest,
	"SutureLab.Rubric.PerfectScoreIs100",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSutureRubricPerfectScoreTest::RunTest(const FString& Parameters)
{
	USutureRubricDataAsset* Rubric = NewObject<USutureRubricDataAsset>();

	FSutureScoreInputs Inputs;
	Inputs.Difficulty = ESutureDifficulty::Easy;
	Inputs.BiteDistanceFromEdgeMm = 7.5f;        // full: 5.0-10.0
	Inputs.EntryExitSideDifferenceMm = 1.0f;     // full: <=2.0
	Inputs.OutOfTargetCount = 0;                 // full: 0
	Inputs.StitchSpacingMm = 7.5f;               // full: 5.0-10.0
	Inputs.SpacingVariationMm = 1.0f;            // full: <=2.0
	Inputs.AlignmentDeviationMm = 1.0f;          // full: <=3.0
	Inputs.NeedleAngleDeg = 90.0f;               // full: 75-105
	Inputs.PathDeviationMm = 1.0f;               // full: <=3.0
	Inputs.WrongPokeCount = 0;                   // full: 0
	Inputs.WoundGapAfterTensionMm = 1.0f;        // full: <=2.0
	Inputs.SimulatedTensionPct = 55.0f;          // full: 40-70
	Inputs.TissueDeformationMm = 1.0f;           // full: <=3.0
	Inputs.MissingStepCount = 0;                 // full: 0
	Inputs.WrongOrderCount = 0;                  // full: 0
	Inputs.WrongToolUseCount = 0;                // full: 0
	Inputs.WrongCollisionCount = 0;              // full: 0
	Inputs.SevereWarningCount = 0;               // full: 0
	Inputs.ExcessTissueSeconds = 1.0f;           // full: <=3.0
	Inputs.DurationSeconds = 240.0f;             // full: <=300 (easy)
	Inputs.MaxPauseSeconds = 10.0f;              // full: <=30
	Inputs.FinalWoundGapMm = 1.0f;               // full: <=4.0
	Inputs.bStitchLineEven = true;               // full
	Inputs.bKnotComplete = true;                 // full

	TArray<FSutureScoreCategoryResult> Results;
	const int32 Total = Rubric->ScoreInputs(Inputs, Results);

	TestEqual(TEXT("Perfect synthetic attempt must score exactly 100"), Total, 100);

	// Verify each category earned its full allocation.
	TestEqual(TEXT("Category 1 EntryExitPosition full"), Results[0].EarnedPoints, 15);
	TestEqual(TEXT("Category 2 StitchSpacing full"), Results[1].EarnedPoints, 15);
	TestEqual(TEXT("Category 3 NeedleAnglePath full"), Results[2].EarnedPoints, 15);
	TestEqual(TEXT("Category 4 TensionApproximation full"), Results[3].EarnedPoints, 15);
	TestEqual(TEXT("Category 5 ProcedureSequence full"), Results[4].EarnedPoints, 10);
	TestEqual(TEXT("Category 6 InstrumentUse full"), Results[5].EarnedPoints, 10);
	TestEqual(TEXT("Category 7 TissueSafety full"), Results[6].EarnedPoints, 10);
	TestEqual(TEXT("Category 8 TimeContinuity full"), Results[7].EarnedPoints, 5);
	TestEqual(TEXT("Category 9 FinalResult full"), Results[8].EarnedPoints, 5);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSutureRubricBoundaryTest,
	"SutureLab.Rubric.ThresholdBoundaries",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSutureRubricBoundaryTest::RunTest(const FString& Parameters)
{
	USutureRubricDataAsset* Rubric = NewObject<USutureRubricDataAsset>();

	// Baseline where every metric scores 0 points, so we can isolate one metric.
	auto WorstInputs = []()
	{
		FSutureScoreInputs Inputs;
		Inputs.BiteDistanceFromEdgeMm = 1.9f;          // 0
		Inputs.EntryExitSideDifferenceMm = 6.1f;       // 0
		Inputs.OutOfTargetCount = 2;                   // 0
		Inputs.StitchSpacingMm = 1.9f;                 // 0
		Inputs.SpacingVariationMm = 6.1f;              // 0
		Inputs.AlignmentDeviationMm = 5.1f;            // 0
		Inputs.NeedleAngleDeg = 44.0f;                 // 0
		Inputs.PathDeviationMm = 5.1f;                 // 0
		Inputs.WrongPokeCount = 3;                     // 0
		Inputs.WoundGapAfterTensionMm = 6.1f;          // 0
		Inputs.SimulatedTensionPct = 19.0f;            // 0
		Inputs.TissueDeformationMm = 7.1f;             // 0
		Inputs.MissingStepCount = 3;                   // 0
		Inputs.WrongOrderCount = 3;                    // 0
		Inputs.WrongToolUseCount = 3;                  // 0
		Inputs.WrongCollisionCount = 5;                // 0
		Inputs.SevereWarningCount = 3;                 // 0
		Inputs.ExcessTissueSeconds = 7.1f;             // 0
		Inputs.DurationSeconds = 99999.0f;             // 0
		Inputs.MaxPauseSeconds = 61.0f;                // 0
		Inputs.FinalWoundGapMm = 4.1f;                 // 0
		Inputs.bStitchLineEven = false;                // 0
		Inputs.bKnotComplete = false;                  // 0
		return Inputs;
	};

	// Score inputs and return the earned points of a specific category.
	auto CategoryPoints = [Rubric](FSutureScoreInputs Inputs, ESutureScoreCategory Category)
	{
		TArray<FSutureScoreCategoryResult> Results;
		Rubric->ScoreInputs(Inputs, Results);
		for (const FSutureScoreCategoryResult& Result : Results)
		{
			if (Result.Category == Category)
			{
				return Result.EarnedPoints;
			}
		}
		return 0;
	};

	// Bite distance from wound edge: full 6 @ 5.0-10.0, partial 4 @ 10.1-12.0, zero below 2.0.
	{
		FSutureScoreInputs Inputs = WorstInputs();
		Inputs.BiteDistanceFromEdgeMm = 4.9f;
		TestEqual(TEXT("Bite 4.9mm -> 4 pts (partial1)"),
			CategoryPoints(Inputs, ESutureScoreCategory::EntryExitPosition), 4);
	}
	{
		FSutureScoreInputs Inputs = WorstInputs();
		Inputs.BiteDistanceFromEdgeMm = 10.0f;
		TestEqual(TEXT("Bite 10.0mm -> 6 pts (full)"),
			CategoryPoints(Inputs, ESutureScoreCategory::EntryExitPosition), 6);
	}
	{
		FSutureScoreInputs Inputs = WorstInputs();
		Inputs.BiteDistanceFromEdgeMm = 1.9f;
		TestEqual(TEXT("Bite 1.9mm -> 0 pts"),
			CategoryPoints(Inputs, ESutureScoreCategory::EntryExitPosition), 0);
	}

	// Entry/exit symmetry: full 5 @ <=2.0, partial 3 @ <=4.0, partial 1 @ <=6.0.
	{
		FSutureScoreInputs Inputs = WorstInputs();
		Inputs.EntryExitSideDifferenceMm = 2.0f;
		TestEqual(TEXT("Symmetry 2.0mm -> 5 pts (full)"),
			CategoryPoints(Inputs, ESutureScoreCategory::EntryExitPosition), 5);
	}
	{
		FSutureScoreInputs Inputs = WorstInputs();
		Inputs.EntryExitSideDifferenceMm = 4.1f;
		TestEqual(TEXT("Symmetry 4.1mm -> 1 pt"),
			CategoryPoints(Inputs, ESutureScoreCategory::EntryExitPosition), 1);
	}

	// Needle angle: full 5 @ 75-105, partial 3 @ 60-74, partial 1 @ 45-59, zero outside.
	{
		FSutureScoreInputs Inputs = WorstInputs();
		Inputs.NeedleAngleDeg = 75.0f;
		TestEqual(TEXT("Angle 75deg -> 5 pts (full)"),
			CategoryPoints(Inputs, ESutureScoreCategory::NeedleAnglePath), 5);
	}
	{
		FSutureScoreInputs Inputs = WorstInputs();
		Inputs.NeedleAngleDeg = 74.0f;
		TestEqual(TEXT("Angle 74deg -> 3 pts"),
			CategoryPoints(Inputs, ESutureScoreCategory::NeedleAnglePath), 3);
	}
	{
		FSutureScoreInputs Inputs = WorstInputs();
		Inputs.NeedleAngleDeg = 44.0f;
		TestEqual(TEXT("Angle 44deg -> 0 pts"),
			CategoryPoints(Inputs, ESutureScoreCategory::NeedleAnglePath), 0);
	}

	// Tension: full 5 @ 40-70, partial 3 @ 30-39, partial 1 @ 20-29, zero below 20.
	{
		FSutureScoreInputs Inputs = WorstInputs();
		Inputs.SimulatedTensionPct = 40.0f;
		TestEqual(TEXT("Tension 40% -> 5 pts (full)"),
			CategoryPoints(Inputs, ESutureScoreCategory::TensionApproximation), 5);
	}
	{
		FSutureScoreInputs Inputs = WorstInputs();
		Inputs.SimulatedTensionPct = 39.0f;
		TestEqual(TEXT("Tension 39% -> 3 pts"),
			CategoryPoints(Inputs, ESutureScoreCategory::TensionApproximation), 3);
	}
	{
		FSutureScoreInputs Inputs = WorstInputs();
		Inputs.SimulatedTensionPct = 19.0f;
		TestEqual(TEXT("Tension 19% -> 0 pts"),
			CategoryPoints(Inputs, ESutureScoreCategory::TensionApproximation), 0);
	}

	// Time by difficulty: easy full 3 @ <=300s, partial 2 @ <=540s.
	{
		FSutureScoreInputs Inputs = WorstInputs();
		Inputs.Difficulty = ESutureDifficulty::Easy;
		Inputs.DurationSeconds = 301.0f;
		TestEqual(TEXT("Easy 301s -> 2 pts (partial)"),
			CategoryPoints(Inputs, ESutureScoreCategory::TimeContinuity), 2);
	}
	{
		FSutureScoreInputs Inputs = WorstInputs();
		Inputs.Difficulty = ESutureDifficulty::Hard;
		Inputs.DurationSeconds = 721.0f;
		TestEqual(TEXT("Hard 721s -> 2 pts (partial)"),
			CategoryPoints(Inputs, ESutureScoreCategory::TimeContinuity), 2);
	}

	// Wrong-poke count: 0 -> 5, 1 -> 3, 2 -> 1, 3+ -> 0.
	{
		FSutureScoreInputs Inputs = WorstInputs();
		Inputs.WrongPokeCount = 1;
		TestEqual(TEXT("WrongPoke 1 -> 3 pts"),
			CategoryPoints(Inputs, ESutureScoreCategory::NeedleAnglePath), 3);
	}
	{
		FSutureScoreInputs Inputs = WorstInputs();
		Inputs.WrongPokeCount = 3;
		TestEqual(TEXT("WrongPoke 3 -> 0 pts"),
			CategoryPoints(Inputs, ESutureScoreCategory::NeedleAnglePath), 0);
	}

	return true;
}

/**
 * SaveGame average + bounded history tests.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSutureSaveGameAverageTest,
	"SutureLab.SaveGame.AverageAndHistory",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSutureSaveGameAverageTest::RunTest(const FString& Parameters)
{
	USutureTrainingSaveGame* Save = NewObject<USutureTrainingSaveGame>();

	FSutureAttemptRecord A;
	A.TotalPoints = 80;
	FSutureAttemptRecord B;
	B.TotalPoints = 100;

	Save->AddAttempt(A);
	Save->AddAttempt(B);

	TestEqual(TEXT("Newest-first ordering"), Save->Attempts[0].TotalPoints, 100);
	TestEqual(TEXT("Oldest last"), Save->Attempts[1].TotalPoints, 80);
	TestEqual(TEXT("Average of 80 and 100"), Save->GetAverageScore(), 90);

	// Bounded history: cap at 2, add a third, oldest must be dropped.
	Save->MaxRecordCount = 2;
	FSutureAttemptRecord C;
	C.TotalPoints = 60;
	Save->AddAttempt(C);
	TestEqual(TEXT("History capped at 2"), Save->Attempts.Num(), 2);
	TestEqual(TEXT("Newest preserved"), Save->Attempts[0].TotalPoints, 60);
	TestEqual(TEXT("Oldest dropped"), Save->Attempts[1].TotalPoints, 100);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS