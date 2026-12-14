#pragma once

#include "CoreMinimal.h"
#include "Suturing/SutureScoringTypes.h"
#include "SutureWoundMorphTypes.generated.h"

/** Which morph channel a wound vertex deformation belongs to. */
UENUM(BlueprintType)
enum class ESutureWoundMorphChannel : uint8
{
	/** Wound-edge closure per section (Close_Sxx). */
	Close,
	/** Needle indentation on a bank (Indent_L/R_Sxx). */
	Indent,
	/** Tissue pucker around the stitch (Pucker_Sxx). */
	Pucker
};

/**
 * Maps the reference wound morphology
 * to morph-target names the runtime can blend per stitch.
 *
 * Per difficulty the wound is split into sections:
 *   Easy  -> 3 sections, 14 morph targets
 *   Medium-> 10 sections, 42 morph targets
 *   Hard  -> 18 sections, 74 morph targets
 *
 * Morph naming (per bank L/R):
 *   Close_Sxx        — wound edge closure per section (xx = 01..N)
 *   Indent_L/R_Sxx   — needle indentation per bank/section
 *   Pucker_Sxx       — tissue pucker per section
 *   Gap_Closed / Gap_Wide — global gap shapes
 *
 * Bones: Edge_L, Edge_R, WoundRoot. WoundSideA = left bank, WoundSideB = right bank.
 */
UCLASS(BlueprintType)
class SUTURELABVR_API USutureWoundMorphInfo : public UObject
{
	GENERATED_BODY()

public:
	/** Number of wound sections for this difficulty (Easy 3 / Medium 10 / Hard 18). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|WoundMorph")
	int32 SectionCount = 3;

	/** Total morph targets declared in the manifest for this difficulty. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SutureLab|WoundMorph")
	int32 MorphCount = 14;

	/** Morph name for a wound edge closure section (Close_Sxx). */
	UFUNCTION(BlueprintPure, Category = "SutureLab|WoundMorph")
	FName GetCloseMorphName(int32 SectionIndex) const;

	/** Morph name for needle indentation on a bank (Indent_L/R_Sxx). */
	UFUNCTION(BlueprintPure, Category = "SutureLab|WoundMorph")
	FName GetIndentMorphName(ESutureWoundSide Side, int32 SectionIndex) const;

	/** Morph name for tissue pucker around a stitch (Pucker_Sxx). */
	UFUNCTION(BlueprintPure, Category = "SutureLab|WoundMorph")
	FName GetPuckerMorphName(int32 SectionIndex) const;

	/** Global gap shape morphs (Gap_Closed / Gap_Wide). */
	UFUNCTION(BlueprintPure, Category = "SutureLab|WoundMorph")
	FName GetGapMorphName(bool bClosed) const;

	/** Returns the morph profile for a difficulty (matches the reference layout). */
	UFUNCTION(BlueprintPure, Category = "SutureLab|WoundMorph")
	static USutureWoundMorphInfo* ForDifficulty(ESutureDifficulty Difficulty);
};