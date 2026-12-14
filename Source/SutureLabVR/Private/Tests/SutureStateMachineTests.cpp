#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

#include "Suturing/SutureTrainingComponent.h"
#include "Suturing/SutureWoundMorphTypes.h"

/**
 * State machine tests — verify the Ready → … → AttemptComplete transitions,
 * invalid-sequence rejection, side alternation, knot dwell and cut gating.
 * (Plan 3.1: "invalid sequence rejection, completion rule".)
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSutureStateMachineValidSequenceTest,
	"SutureLab.StateMachine.ValidSequence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSutureStateMachineValidSequenceTest::RunTest(const FString& Parameters)
{
	USutureTrainingComponent* Component = NewObject<USutureTrainingComponent>();
	Component->BeginAttempt(TEXT("scenario-001"), ESutureDifficulty::Easy);

	TestEqual(TEXT("BeginAttempt -> Ready"), Component->CurrentState, ESutureTrainingState::Ready);

	Component->OnNeedleGrabbed(true);
	TestEqual(TEXT("Grab via holder -> NeedleHeld"), Component->CurrentState, ESutureTrainingState::NeedleHeld);
	TestTrue(TEXT("Holder used flagged"), Component->bNeedleHolderUsed);

	Component->RegisterNeedleHit(FVector(0, 0, 10), FVector::UpVector, ESutureWoundSide::SideA);
	TestEqual(TEXT("Entry on SideA -> EntryRegistered"), Component->CurrentState, ESutureTrainingState::EntryRegistered);

	Component->RegisterNeedleHit(FVector(0, 10, 10), FVector::UpVector, ESutureWoundSide::SideB);
	TestEqual(TEXT("Exit on SideB -> ExitRegistered"), Component->CurrentState, ESutureTrainingState::ExitRegistered);

	Component->SetCurrentPenetrationDepthCm(1.0f); // Easy requires >= 0.8cm
	Component->RegisterPullThrough(55.0f, 1.5f, 1.0f);
	TestEqual(TEXT("Pull-through -> PullThrough"), Component->CurrentState, ESutureTrainingState::PullThrough);

	Component->RegisterThreadEndsDwell(true, 2.0f);
	TestEqual(TEXT("Both ends in knot radius -> KnotReady"), Component->CurrentState, ESutureTrainingState::KnotReady);

	// Advance the dwell timer manually (TickComponent path).
	Component->AdvanceKnotDwell(1.5f);
	TestEqual(TEXT("Dwell elapsed -> KnotLocked"), Component->CurrentState, ESutureTrainingState::KnotLocked);

	Component->RegisterScissorsCut(true, true);
	TestEqual(TEXT("Cut in zone with knot -> ReadyNextStitch"), Component->CurrentState, ESutureTrainingState::ReadyNextStitch);
	TestEqual(TEXT("One stitch completed"), Component->CompletedStitchCount, 1);
	TestEqual(TEXT("No procedural errors in valid sequence"), Component->ProceduralErrorCount, 0);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSutureStateMachineInvalidSequenceTest,
	"SutureLab.StateMachine.InvalidSequenceRejected",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSutureStateMachineInvalidSequenceTest::RunTest(const FString& Parameters)
{
	USutureTrainingComponent* Component = NewObject<USutureTrainingComponent>();
	Component->BeginAttempt(TEXT("scenario-002"), ESutureDifficulty::Medium);

	// Cut before any needle work must be rejected and logged.
	Component->RegisterScissorsCut(true, true);
	TestEqual(TEXT("Cut before knot -> still Ready"), Component->CurrentState, ESutureTrainingState::Ready);
	TestEqual(TEXT("Wrong-order error recorded"), Component->WrongOrderCount, 1);
	TestEqual(TEXT("Procedural error recorded"), Component->ProceduralErrorCount, 1);

	// Needle hit while not holding the needle must be rejected.
	Component->RegisterNeedleHit(FVector(0, 0, 10), FVector::UpVector, ESutureWoundSide::SideA);
	TestEqual(TEXT("Hit without holding -> rejected"), Component->CurrentState, ESutureTrainingState::Ready);
	TestEqual(TEXT("Wrong-order error incremented"), Component->WrongOrderCount, 2);

	// Same-side exit must be rejected (alternation required).
	Component->OnNeedleGrabbed(true);
	Component->RegisterNeedleHit(FVector(0, 0, 10), FVector::UpVector, ESutureWoundSide::SideA);
	Component->RegisterNeedleHit(FVector(0, 5, 10), FVector::UpVector, ESutureWoundSide::SideA);
	TestEqual(TEXT("Same-side exit rejected -> stays EntryRegistered"), Component->CurrentState, ESutureTrainingState::EntryRegistered);
	TestEqual(TEXT("Wrong-poke error recorded"), Component->WrongPokeCount, 1);

	// Cut before knot lock (after pull-through, before dwell) must be rejected.
	Component->RegisterNeedleHit(FVector(0, 8, 10), FVector::UpVector, ESutureWoundSide::SideB);
	Component->SetCurrentPenetrationDepthCm(1.2f); // Medium requires >= 1.0cm
	Component->RegisterPullThrough(50.0f, 2.0f, 1.0f);
	Component->RegisterScissorsCut(true, true);
	TestEqual(TEXT("Cut before knot locked -> rejected"), Component->CurrentState, ESutureTrainingState::PullThrough);
	TestEqual(TEXT("Wrong-order error incremented again"), Component->WrongOrderCount, 3);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSutureStateMachineCompletionRuleTest,
	"SutureLab.StateMachine.CompletionRule",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSutureStateMachineCompletionRuleTest::RunTest(const FString& Parameters)
{
	USutureTrainingComponent* Component = NewObject<USutureTrainingComponent>();
	Component->BeginAttempt(TEXT("scenario-003"), ESutureDifficulty::Hard);

	// Complete two full stitches.
	for (int32 i = 0; i < 2; ++i)
	{
		Component->OnNeedleGrabbed(true);
		Component->RegisterNeedleHit(FVector(0, 0, 10 + i * 10), FVector::UpVector, ESutureWoundSide::SideA);
		Component->RegisterNeedleHit(FVector(0, 10, 10 + i * 10), FVector::UpVector, ESutureWoundSide::SideB);
		Component->SetCurrentPenetrationDepthCm(1.5f); // Hard requires >= 1.4cm
		Component->RegisterPullThrough(50.0f, 1.5f, 1.0f);
		Component->RegisterThreadEndsDwell(true, 2.0f);
		Component->AdvanceKnotDwell(1.5f);
		Component->RegisterScissorsCut(true, true);
	}

	TestEqual(TEXT("Two stitches completed"), Component->CompletedStitchCount, 2);
	TestEqual(TEXT("State backs to ReadyNextStitch after stitches"), Component->CurrentState, ESutureTrainingState::ReadyNextStitch);

	// End attempt and verify the record is buildable with both stitches.
	Component->EndAttempt();
	TestEqual(TEXT("EndAttempt -> AttemptComplete"), Component->CurrentState, ESutureTrainingState::AttemptComplete);

	const FSutureAttemptRecord Record = Component->BuildAttemptRecord();
	TestEqual(TEXT("Record carries both stitches"), Record.Stitches.Num(), 2);
	TestEqual(TEXT("Record difficulty preserved"), Record.Difficulty, ESutureDifficulty::Hard);
	TestTrue(TEXT("Record has start timestamp"), Record.StartedTimestamp > 0);
	TestTrue(TEXT("Record has finish timestamp"), Record.FinishedTimestamp > 0);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSuturePenetrationGateTest,
	"SutureLab.StateMachine.PenetrationGate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSuturePenetrationGateTest::RunTest(const FString& Parameters)
{
	USutureTrainingComponent* Component = NewObject<USutureTrainingComponent>();
	Component->BeginAttempt(TEXT("scenario-004"), ESutureDifficulty::Easy); // requires >= 0.8cm

	Component->OnNeedleGrabbed(true);
	Component->RegisterNeedleHit(FVector(0, 0, 10), FVector::UpVector, ESutureWoundSide::SideA);
	Component->RegisterNeedleHit(FVector(0, 10, 10), FVector::UpVector, ESutureWoundSide::SideB);

	// Too shallow: pull-through must be rejected.
	Component->SetCurrentPenetrationDepthCm(0.3f);
	Component->RegisterPullThrough(50.0f, 1.5f, 1.0f);
	TestEqual(TEXT("Shallow penetration -> pull-through rejected"), Component->CurrentState, ESutureTrainingState::ExitRegistered);
	TestEqual(TEXT("Rejection recorded as wrong-order"), Component->WrongOrderCount, 1);
	TestEqual(TEXT("Rejection recorded as procedural error"), Component->ProceduralErrorCount, 1);

	// Deep enough: pull-through accepted.
	Component->SetCurrentPenetrationDepthCm(0.9f);
	Component->RegisterPullThrough(50.0f, 1.5f, 1.0f);
	TestEqual(TEXT("Sufficient penetration -> PullThrough"), Component->CurrentState, ESutureTrainingState::PullThrough);

	// Difficulty defaults: Easy vs Hard required depth.
	Component->EndAttempt();
	Component->BeginAttempt(TEXT("scenario-005"), ESutureDifficulty::Hard); // requires >= 1.4cm
	TestTrue(TEXT("Hard difficulty has stricter required depth"),
		Component->DifficultySettings.RequiredPenetrationDepthCm > 1.0f);
	TestTrue(TEXT("Easy difficulty has more forgiving bite tolerance"),
		FSutureDifficultySettings::MakeDefault(ESutureDifficulty::Easy).BiteToleranceMm
		> FSutureDifficultySettings::MakeDefault(ESutureDifficulty::Hard).BiteToleranceMm);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSutureWoundClosureTest,
	"SutureLab.StateMachine.WoundClosure",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSutureWoundClosureTest::RunTest(const FString& Parameters)
{
	// Ideal tension: each stitch applies full StitchClosurePct.
	{
		USutureTrainingComponent* Component = NewObject<USutureTrainingComponent>();
		Component->BeginAttempt(TEXT("closure-ideal"), ESutureDifficulty::Easy);

		Component->OnNeedleGrabbed(true);
		Component->RegisterNeedleHit(FVector(0, 0, 10), FVector::UpVector, ESutureWoundSide::SideA);
		Component->RegisterNeedleHit(FVector(0, 10, 10), FVector::UpVector, ESutureWoundSide::SideB);
		Component->SetCurrentPenetrationDepthCm(1.0f);
		Component->RegisterPullThrough(55.0f, 10.0f, 1.0f); // ideal tension
		Component->RegisterThreadEndsDwell(true, 2.0f);
		Component->AdvanceKnotDwell(1.5f);
		Component->RegisterScissorsCut(true, true);

		TestEqual(TEXT("Ideal tension closes wound by StitchClosurePct"), Component->WoundClosurePct, 12.0f);
		TestEqual(TEXT("Final gap reduced by closure"), Component->GetFinalWoundGapMm(), 8.8f); // 10 * (1 - 0.12)
		TestEqual(TEXT("Tension getter returns pull-through value"), Component->GetTensionPct(), 55.0f);
	}

	// Under-tension: closure contribution is scaled down by tension ratio.
	{
		USutureTrainingComponent* Component = NewObject<USutureTrainingComponent>();
		Component->BeginAttempt(TEXT("closure-undertension"), ESutureDifficulty::Easy);

		Component->OnNeedleGrabbed(true);
		Component->RegisterNeedleHit(FVector(0, 0, 10), FVector::UpVector, ESutureWoundSide::SideA);
		Component->RegisterNeedleHit(FVector(0, 10, 10), FVector::UpVector, ESutureWoundSide::SideB);
		Component->SetCurrentPenetrationDepthCm(1.0f);
		Component->RegisterPullThrough(20.0f, 10.0f, 1.0f); // below ideal min (40)
		Component->RegisterThreadEndsDwell(true, 2.0f);
		Component->AdvanceKnotDwell(1.5f);
		Component->RegisterScissorsCut(true, true);

		// 20/40 = 0.5 -> closure = 12 * 0.5 = 6
		TestEqual(TEXT("Under-tension scales closure down"), Component->WoundClosurePct, 6.0f);
	}

	// Over-tension: full closure but deformation penalty.
	{
		USutureTrainingComponent* Component = NewObject<USutureTrainingComponent>();
		Component->BeginAttempt(TEXT("closure-overtension"), ESutureDifficulty::Easy);

		Component->OnNeedleGrabbed(true);
		Component->RegisterNeedleHit(FVector(0, 0, 10), FVector::UpVector, ESutureWoundSide::SideA);
		Component->RegisterNeedleHit(FVector(0, 10, 10), FVector::UpVector, ESutureWoundSide::SideB);
		Component->SetCurrentPenetrationDepthCm(1.0f);
		Component->RegisterPullThrough(90.0f, 10.0f, 1.0f); // above ideal max (70)
		Component->RegisterThreadEndsDwell(true, 2.0f);
		Component->AdvanceKnotDwell(1.5f);
		Component->RegisterScissorsCut(true, true);

		TestEqual(TEXT("Over-tension still closes wound fully"), Component->WoundClosurePct, 12.0f);
		TestTrue(TEXT("Over-tension adds tissue deformation"), Component->GetTissueDeformationMm() > 1.0f);
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSutureWoundMorphMappingTest,
	"SutureLab.WoundMorph.Mapping",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSutureWoundMorphMappingTest::RunTest(const FString& Parameters)
{
	USutureWoundMorphInfo* Easy = USutureWoundMorphInfo::ForDifficulty(ESutureDifficulty::Easy);
	USutureWoundMorphInfo* Medium = USutureWoundMorphInfo::ForDifficulty(ESutureDifficulty::Medium);
	USutureWoundMorphInfo* Hard = USutureWoundMorphInfo::ForDifficulty(ESutureDifficulty::Hard);

	// Section counts match the reference section counts (Easy 3 / Medium 10 / Hard 18).
	TestEqual(TEXT("Easy has 3 sections"), Easy->SectionCount, 3);
	TestEqual(TEXT("Medium has 10 sections"), Medium->SectionCount, 10);
	TestEqual(TEXT("Hard has 18 sections"), Hard->SectionCount, 18);

	// Morph counts match the manifest (Easy 14 / Medium 42 / Hard 74).
	TestEqual(TEXT("Easy morph count"), Easy->MorphCount, 14);
	TestEqual(TEXT("Medium morph count"), Medium->MorphCount, 42);
	TestEqual(TEXT("Hard morph count"), Hard->MorphCount, 74);

	// Morph name format matches the manifest naming (Close_S01, Indent_L_S01, Indent_R_S01, Pucker_S01, Gap_Closed/Wide).
	TestEqual(TEXT("Close morph S01"), Easy->GetCloseMorphName(1), FName(TEXT("Close_S01")));
	TestEqual(TEXT("Close morph last section"), Easy->GetCloseMorphName(3), FName(TEXT("Close_S03")));
	TestEqual(TEXT("Indent left bank S02"), Easy->GetIndentMorphName(ESutureWoundSide::SideA, 2), FName(TEXT("Indent_L_S02")));
	TestEqual(TEXT("Indent right bank S02"), Easy->GetIndentMorphName(ESutureWoundSide::SideB, 2), FName(TEXT("Indent_R_S02")));
	TestEqual(TEXT("Pucker morph S03"), Easy->GetPuckerMorphName(3), FName(TEXT("Pucker_S03")));
	TestEqual(TEXT("Gap closed"), Easy->GetGapMorphName(true), FName(TEXT("Gap_Closed")));
	TestEqual(TEXT("Gap wide"), Easy->GetGapMorphName(false), FName(TEXT("Gap_Wide")));

	// Section index out of range clamps to the last valid section.
	TestEqual(TEXT("Clamp beyond last section"), Easy->GetCloseMorphName(99), FName(TEXT("Close_S03")));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS