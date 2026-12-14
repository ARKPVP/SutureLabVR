#include "Suturing/SutureProfileSubsystem.h"

#include "Suturing/SutureTrainingSaveGame.h"

#include "Kismet/GameplayStatics.h"

const FString USutureProfileSubsystem::SaveSlotName = TEXT("SutureLab_Profile_v1");

void USutureProfileSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Load();
}

void USutureProfileSubsystem::Deinitialize()
{
	Save();
	Super::Deinitialize();
}

void USutureProfileSubsystem::Load()
{
	SaveGame = Cast<USutureTrainingSaveGame>(UGameplayStatics::LoadGameFromSlot(SaveSlotName, 0));

	if (!SaveGame)
	{
		SaveGame = NewObject<USutureTrainingSaveGame>(this);
		Save();
	}
}

void USutureProfileSubsystem::Save() const
{
	if (SaveGame)
	{
		UGameplayStatics::SaveGameToSlot(SaveGame, SaveSlotName, 0);
	}
}

void USutureProfileSubsystem::SaveAttempt(const FSutureAttemptRecord& Record)
{
	if (!SaveGame)
	{
		Load();
	}
	SaveGame->AddAttempt(Record);
	Save();
}

const TArray<FSutureAttemptRecord>& USutureProfileSubsystem::GetHistory() const
{
	static const TArray<FSutureAttemptRecord> EmptyHistory;
	return SaveGame ? SaveGame->Attempts : EmptyHistory;
}

int32 USutureProfileSubsystem::GetAverageScore() const
{
	return SaveGame ? SaveGame->GetAverageScore() : 0;
}

void USutureProfileSubsystem::ClearHistory()
{
	if (SaveGame)
	{
		SaveGame->Attempts.Reset();
		Save();
	}
}

bool USutureProfileSubsystem::HasHistory() const
{
	return SaveGame && SaveGame->Attempts.Num() > 0;
}