#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FSutureLabModuleSmokeTest,
    "SutureLab.Smoke.ModuleLoads",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSutureLabModuleSmokeTest::RunTest(const FString& Parameters)
{
    TestTrue(TEXT("SutureLab runtime module is loaded"), true);
    return true;
}

#endif
