#include "Suturing/SutureRubricDataAsset.h"

#include "Suturing/SutureScoringTypes.h"

namespace SutureRubricImpl
{
	/** Add a feedback line when a category is not at full score. */
	void AddFeedbackIfNeeded(TArray<FSutureScoreCategoryResult>& Results, ESutureScoreCategory Category,
		const FString& Feedback)
	{
		for (FSutureScoreCategoryResult& Result : Results)
		{
			if (Result.Category == Category)
			{
				if (Result.EarnedPoints < Result.FullPoints && !Feedback.IsEmpty())
				{
					Result.Feedback.Add(FText::FromString(Feedback));
				}
				return;
			}
		}
	}
}

int32 USutureRubricDataAsset::GetCategoryFullPoints(ESutureScoreCategory Category)
{
	switch (Category)
	{
	case ESutureScoreCategory::EntryExitPosition:
		return 15;
	case ESutureScoreCategory::StitchSpacing:
		return 15;
	case ESutureScoreCategory::NeedleAnglePath:
		return 15;
	case ESutureScoreCategory::TensionApproximation:
		return 15;
	case ESutureScoreCategory::ProcedureSequence:
		return 10;
	case ESutureScoreCategory::InstrumentUse:
		return 10;
	case ESutureScoreCategory::TissueSafety:
		return 10;
	case ESutureScoreCategory::TimeContinuity:
		return 5;
	case ESutureScoreCategory::FinalResult:
		return 5;
	default:
		return 0;
	}
}

int32 USutureRubricDataAsset::ScoreInputs(const FSutureScoreInputs& Inputs,
	TArray<FSutureScoreCategoryResult>& OutCategoryResults) const
{
	OutCategoryResults.Reset();

	auto MakeResult = [](ESutureScoreCategory Category)
	{
		FSutureScoreCategoryResult Result;
		Result.Category = Category;
		Result.FullPoints = GetCategoryFullPoints(Category);
		return Result;
	};

	const int32 NumCategories = 9;
	OutCategoryResults.Reserve(NumCategories);
	for (int32 i = 0; i < NumCategories; ++i)
	{
		OutCategoryResults.Add(MakeResult(static_cast<ESutureScoreCategory>(i)));
	}

	auto Earn = [&OutCategoryResults](ESutureScoreCategory Category, int32 Points)
	{
		for (FSutureScoreCategoryResult& Result : OutCategoryResults)
		{
			if (Result.Category == Category)
			{
				Result.EarnedPoints += Points;
				return;
			}
		}
	};

	// ── Category 1: Entry/Exit position (15) ──────────────────────────────
	// Sub-criteria: bite distance (6), entry/exit symmetry (5), in-target area (4).
	{
		const float Bite = Inputs.BiteDistanceFromEdgeMm;
		int32 BitePoints = 0;
		if (Bite >= BiteDistanceMinMm && Bite <= BiteDistanceMaxMm)
		{
			BitePoints = 6;
		}
		else if ((Bite >= BiteDistancePartial1Min && Bite <= BiteDistancePartial1Max) ||
				 (Bite >= BiteDistancePartial2Min && Bite <= BiteDistancePartial2Max))
		{
			BitePoints = 4;
		}
		else if ((Bite >= BiteDistancePartial3Min && Bite <= BiteDistancePartial3Max) ||
				 (Bite >= BiteDistancePartial4Min && Bite <= BiteDistancePartial4Max))
		{
			BitePoints = 2;
		}
		Earn(ESutureScoreCategory::EntryExitPosition, BitePoints);

		const float Symmetry = Inputs.EntryExitSideDifferenceMm;
		int32 SymmetryPoints = 0;
		if (Symmetry <= EntryExitSymmetryFullMm)
		{
			SymmetryPoints = 5;
		}
		else if (Symmetry <= EntryExitSymmetryPartial1Mm)
		{
			SymmetryPoints = 3;
		}
		else if (Symmetry <= EntryExitSymmetryPartial2Mm)
		{
			SymmetryPoints = 1;
		}
		Earn(ESutureScoreCategory::EntryExitPosition, SymmetryPoints);

		const int32 TargetPoints = Inputs.OutOfTargetCount == 0 ? 4 : (Inputs.OutOfTargetCount == 1 ? 2 : 0);
		Earn(ESutureScoreCategory::EntryExitPosition, TargetPoints);
	}

	// ── Category 2: Stitch spacing / consistency (15) ─────────────────────
	// Sub-criteria: spacing (6), spacing consistency (5), alignment with wound line (4).
	{
		const float Spacing = Inputs.StitchSpacingMm;
		int32 SpacingPoints = 0;
		if (Spacing >= StitchSpacingMinMm && Spacing <= StitchSpacingMaxMm)
		{
			SpacingPoints = 6;
		}
		else if ((Spacing >= BiteDistancePartial1Min && Spacing <= BiteDistancePartial1Max) ||
				 (Spacing >= BiteDistancePartial2Min && Spacing <= BiteDistancePartial2Max))
		{
			SpacingPoints = 4;
		}
		else if ((Spacing >= BiteDistancePartial3Min && Spacing <= BiteDistancePartial3Max) ||
				 (Spacing >= BiteDistancePartial4Min && Spacing <= BiteDistancePartial4Max))
		{
			SpacingPoints = 2;
		}
		Earn(ESutureScoreCategory::StitchSpacing, SpacingPoints);

		const float Variation = Inputs.SpacingVariationMm;
		int32 VariationPoints = 0;
		if (Variation <= SpacingVariationFullMm)
		{
			VariationPoints = 5;
		}
		else if (Variation <= SpacingVariationPartial1Mm)
		{
			VariationPoints = 3;
		}
		else if (Variation <= SpacingVariationPartial2Mm)
		{
			VariationPoints = 1;
		}
		Earn(ESutureScoreCategory::StitchSpacing, VariationPoints);

		const float Alignment = Inputs.AlignmentDeviationMm;
		int32 AlignmentPoints = 0;
		if (Alignment <= AlignmentDeviationFullMm)
		{
			AlignmentPoints = 4;
		}
		else if (Alignment <= AlignmentDeviationPartialMm)
		{
			AlignmentPoints = 2;
		}
		Earn(ESutureScoreCategory::StitchSpacing, AlignmentPoints);
	}

	// ── Category 3: Needle angle / path (15) ──────────────────────────────
	// Sub-criteria: angle (5), path (5), wrong-poke count (5).
	{
		const float Angle = Inputs.NeedleAngleDeg;
		int32 AnglePoints = 0;
		if (Angle >= NeedleAngleMinDeg && Angle <= NeedleAngleMaxDeg)
		{
			AnglePoints = 5;
		}
		else if ((Angle >= NeedleAnglePartial1MinDeg && Angle <= NeedleAnglePartial1MaxDeg) ||
				 (Angle >= NeedleAnglePartial2MinDeg && Angle <= NeedleAnglePartial2MaxDeg))
		{
			AnglePoints = 3;
		}
		else if ((Angle >= NeedleAnglePartial3MinDeg && Angle <= NeedleAnglePartial3MaxDeg) ||
				 (Angle >= NeedleAnglePartial4MinDeg && Angle <= NeedleAnglePartial4MaxDeg))
		{
			AnglePoints = 1;
		}
		Earn(ESutureScoreCategory::NeedleAnglePath, AnglePoints);

		const float Path = Inputs.PathDeviationMm;
		int32 PathPoints = 0;
		if (Path <= PathDeviationFullMm)
		{
			PathPoints = 5;
		}
		else if (Path <= PathDeviationPartialMm)
		{
			PathPoints = 3;
		}
		Earn(ESutureScoreCategory::NeedleAnglePath, PathPoints);

		const int32 WrongPokePoints = Inputs.WrongPokeCount == 0 ? 5 : (Inputs.WrongPokeCount == 1 ? 3 : (Inputs.WrongPokeCount == 2 ? 1 : 0));
		Earn(ESutureScoreCategory::NeedleAnglePath, WrongPokePoints);
	}

	// ── Category 4: Tension / wound approximation (15) ────────────────────
	// Sub-criteria: wound gap (5), tension (5), tissue deformation (5).
	{
		const float Gap = Inputs.WoundGapAfterTensionMm;
		int32 GapPoints = 0;
		if (Gap <= WoundGapFullMm)
		{
			GapPoints = 5;
		}
		else if (Gap <= WoundGapPartial1Mm)
		{
			GapPoints = 3;
		}
		else if (Gap <= WoundGapPartial2Mm)
		{
			GapPoints = 1;
		}
		Earn(ESutureScoreCategory::TensionApproximation, GapPoints);

		const float Tension = Inputs.SimulatedTensionPct;
		int32 TensionPoints = 0;
		if (Tension >= TensionMinPct && Tension <= TensionMaxPct)
		{
			TensionPoints = 5;
		}
		else if ((Tension >= TensionPartial1MinPct && Tension <= TensionPartial1MaxPct) ||
				 (Tension >= TensionPartial2MinPct && Tension <= TensionPartial2MaxPct))
		{
			TensionPoints = 3;
		}
		else if ((Tension >= TensionPartial3MinPct && Tension <= TensionPartial3MaxPct) ||
				 (Tension >= TensionPartial4MinPct && Tension <= TensionPartial4MaxPct))
		{
			TensionPoints = 1;
		}
		Earn(ESutureScoreCategory::TensionApproximation, TensionPoints);

		const float Deformation = Inputs.TissueDeformationMm;
		int32 DeformationPoints = 0;
		if (Deformation <= DeformationFullMm)
		{
			DeformationPoints = 5;
		}
		else if (Deformation <= DeformationPartial1Mm)
		{
			DeformationPoints = 3;
		}
		else if (Deformation <= DeformationPartial2Mm)
		{
			DeformationPoints = 1;
		}
		Earn(ESutureScoreCategory::TensionApproximation, DeformationPoints);
	}

	// ── Category 5: Procedure sequence (10) ───────────────────────────────
	// Sub-criteria: all key steps done (5), correct order (5).
	{
		const int32 Missing = Inputs.MissingStepCount;
		const int32 StepPoints = Missing == 0 ? 5 : (Missing == 1 ? 3 : (Missing == 2 ? 1 : 0));
		Earn(ESutureScoreCategory::ProcedureSequence, StepPoints);

		const int32 WrongOrder = Inputs.WrongOrderCount;
		const int32 OrderPoints = WrongOrder == 0 ? 5 : (WrongOrder == 1 ? 3 : (WrongOrder == 2 ? 1 : 0));
		Earn(ESutureScoreCategory::ProcedureSequence, OrderPoints);
	}

	// ── Category 6: Instrument use (10) ───────────────────────────────────
	// Sub-criteria: correct tool usage (5), control/collision (5).
	{
		const int32 WrongTool = Inputs.WrongToolUseCount;
		const int32 ToolPoints = WrongTool == 0 ? 5 : (WrongTool == 1 ? 3 : (WrongTool == 2 ? 1 : 0));
		Earn(ESutureScoreCategory::InstrumentUse, ToolPoints);

		const int32 Collision = Inputs.WrongCollisionCount;
		const int32 CollisionPoints = Collision == 0 ? 5 : (Collision <= 2 ? 3 : (Collision <= 4 ? 1 : 0));
		Earn(ESutureScoreCategory::InstrumentUse, CollisionPoints);
	}

	// ── Category 7: Tissue safety (10) ────────────────────────────────────
	// Sub-criteria: severe warnings (5), excess press/pinch/pull (5).
	{
		const int32 Warning = Inputs.SevereWarningCount;
		const int32 WarningPoints = Warning == 0 ? 5 : (Warning == 1 ? 3 : (Warning == 2 ? 1 : 0));
		Earn(ESutureScoreCategory::TissueSafety, WarningPoints);

		const float Excess = Inputs.ExcessTissueSeconds;
		int32 ExcessPoints = 0;
		if (Excess <= 3.0f)
		{
			ExcessPoints = 5;
		}
		else if (Excess <= 5.0f)
		{
			ExcessPoints = 3;
		}
		else if (Excess <= 7.0f)
		{
			ExcessPoints = 1;
		}
		Earn(ESutureScoreCategory::TissueSafety, ExcessPoints);
	}

	// ── Category 8: Time / continuity (5) ─────────────────────────────────
	// Sub-criteria: duration by difficulty (3), pause (2).
	{
		float TimeLimit = EasyTimeLimitSeconds;
		float TimePartial = EasyTimePartialSeconds;
		switch (Inputs.Difficulty)
		{
		case ESutureDifficulty::Medium:
			TimeLimit = MediumTimeLimitSeconds;
			TimePartial = MediumTimePartialSeconds;
			break;
		case ESutureDifficulty::Hard:
			TimeLimit = HardTimeLimitSeconds;
			TimePartial = HardTimePartialSeconds;
			break;
		default:
			break;
		}

		int32 TimePoints = 0;
		if (Inputs.DurationSeconds <= TimeLimit)
		{
			TimePoints = 3;
		}
		else if (Inputs.DurationSeconds <= TimePartial)
		{
			TimePoints = 2; // ง่าย 5.01–9 นาที ช่วงแรกของ partial → 2 คะแนน
		}
		Earn(ESutureScoreCategory::TimeContinuity, TimePoints);

		const float Pause = Inputs.MaxPauseSeconds;
		int32 PausePoints = 0;
		if (Pause <= MaxPauseFullSeconds)
		{
			PausePoints = 2;
		}
		else if (Pause <= MaxPausePartialSeconds)
		{
			PausePoints = 1;
		}
		Earn(ESutureScoreCategory::TimeContinuity, PausePoints);
	}

	// ── Category 9: Final result (5) ──────────────────────────────────────
	// Sub-criteria: wound edge (2), stitch line evenness (2), knot (1).
	{
		const float FinalGap = Inputs.FinalWoundGapMm;
		int32 EdgePoints = 0;
		if (FinalGap <= FinalWoundGapFullMm)
		{
			EdgePoints = 2;
		}
		else if (FinalGap <= 4.0f + 1.0f) // เปิดเล็กน้อยแต่ไม่เกิน 4.0 มม. → 1 คะแนน
		{
			EdgePoints = 1;
		}
		Earn(ESutureScoreCategory::FinalResult, EdgePoints);

		Earn(ESutureScoreCategory::FinalResult, Inputs.bStitchLineEven ? 2 : 0);
		Earn(ESutureScoreCategory::FinalResult, Inputs.bKnotComplete ? 1 : 0);
	}

	// ── Feedback for deficient categories ─────────────────────────────────
	SutureRubricImpl::AddFeedbackIfNeeded(OutCategoryResults, ESutureScoreCategory::EntryExitPosition,
		TEXT("ตรวจสอบระยะห่างจากขอบแผล 5-10 มม. และความสมมาตรของจุดแทง/จุดออก"));
	SutureRubricImpl::AddFeedbackIfNeeded(OutCategoryResults, ESutureScoreCategory::StitchSpacing,
		TEXT("รักษาระยะฝีเข็ม 5-10 มม. และความสม่ำเสมอไม่เกิน 2 มม."));
	SutureRubricImpl::AddFeedbackIfNeeded(OutCategoryResults, ESutureScoreCategory::NeedleAnglePath,
		TEXT("แทงเข็มด้วยมุม 75-105 องศา และหลีกเลี่ยงการแทงผิดตำแหน่ง"));
	SutureRubricImpl::AddFeedbackIfNeeded(OutCategoryResults, ESutureScoreCategory::TensionApproximation,
		TEXT("ควบคุมแรงดึงไหม 40-70% ให้ช่องว่างขอบแผลไม่เกิน 2 มม."));
	SutureRubricImpl::AddFeedbackIfNeeded(OutCategoryResults, ESutureScoreCategory::ProcedureSequence,
		TEXT("ทำขั้นตอนให้ครบและถูกต้องตามลำดับ"));
	SutureRubricImpl::AddFeedbackIfNeeded(OutCategoryResults, ESutureScoreCategory::InstrumentUse,
		TEXT("ใช้เครื่องมือให้ถูกหน้าที่และหลีกเลี่ยงการชนผิดจุด"));
	SutureRubricImpl::AddFeedbackIfNeeded(OutCategoryResults, ESutureScoreCategory::TissueSafety,
		TEXT("หลีกเลี่ยงการกด/บีบ/ดึงเนื้อเยื่อเกินเกณฑ์"));
	SutureRubricImpl::AddFeedbackIfNeeded(OutCategoryResults, ESutureScoreCategory::TimeContinuity,
		TEXT("ทำตามเวลาที่กำหนดและลดการหยุดค้างระหว่างขั้นตอน"));
	SutureRubricImpl::AddFeedbackIfNeeded(OutCategoryResults, ESutureScoreCategory::FinalResult,
		TEXT("ปิดขอบแผลให้เรียบร้อย ปมไหมสมบูรณ์ แนวฝีเข็มสม่ำเสมอ"));

	int32 Total = 0;
	for (const FSutureScoreCategoryResult& Result : OutCategoryResults)
	{
		Total += Result.EarnedPoints;
	}
	return Total;
}