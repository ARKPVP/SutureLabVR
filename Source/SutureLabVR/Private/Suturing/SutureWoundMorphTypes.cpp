#include "Suturing/SutureWoundMorphTypes.h"

FName USutureWoundMorphInfo::GetCloseMorphName(int32 SectionIndex) const
{
	const int32 Clamped = FMath::Clamp(SectionIndex, 1, SectionCount);
	return FName(*FString::Printf(TEXT("Close_S%02d"), Clamped));
}

FName USutureWoundMorphInfo::GetIndentMorphName(ESutureWoundSide Side, int32 SectionIndex) const
{
	const int32 Clamped = FMath::Clamp(SectionIndex, 1, SectionCount);
	const TCHAR* Bank = (Side == ESutureWoundSide::SideB) ? TEXT("R") : TEXT("L");
	return FName(*FString::Printf(TEXT("Indent_%s_S%02d"), Bank, Clamped));
}

FName USutureWoundMorphInfo::GetPuckerMorphName(int32 SectionIndex) const
{
	const int32 Clamped = FMath::Clamp(SectionIndex, 1, SectionCount);
	return FName(*FString::Printf(TEXT("Pucker_S%02d"), Clamped));
}

FName USutureWoundMorphInfo::GetGapMorphName(bool bClosed) const
{
	return bClosed ? FName(TEXT("Gap_Closed")) : FName(TEXT("Gap_Wide"));
}

USutureWoundMorphInfo* USutureWoundMorphInfo::ForDifficulty(ESutureDifficulty Difficulty)
{
	USutureWoundMorphInfo* Info = NewObject<USutureWoundMorphInfo>();
	switch (Difficulty)
	{
	case ESutureDifficulty::Easy:
		Info->SectionCount = 3;
		Info->MorphCount = 14;
		break;
	case ESutureDifficulty::Medium:
		Info->SectionCount = 10;
		Info->MorphCount = 42;
		break;
	case ESutureDifficulty::Hard:
		Info->SectionCount = 18;
		Info->MorphCount = 74;
		break;
	default:
		break; // Easy defaults
	}
	return Info;
}