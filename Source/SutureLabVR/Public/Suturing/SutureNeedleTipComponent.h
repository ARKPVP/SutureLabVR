#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Suturing/SutureScoringTypes.h"
#include "SutureNeedleTipComponent.generated.h"

class UPrimitiveComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FSutureNeedleHit, const FVector&, HitLocation, const FVector&, HitNormal,
	ESutureWoundSide, Side);

/** Reports continuous penetration depth while the needle is inside tissue. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSuturePenetrationUpdate, float, DepthCm, float, MaxDepthCm);

/**
 * Swept needle-tip detector.
 *
 * Each frame, the previous tip position is swept to the current tip position
 * with a sphere trace, so fast needle motion cannot tunnel through tissue.
 * The wound surface is identified by component tag; the side is determined by
 * the wound-side tags (A/B). Reports Entry/Exit with hit location, normal,
 * velocity and angle against the surface normal.
 *
 * Penetration: once the tip crosses the surface it keeps tracking how deep
 * the tip is inside the tissue (distance along the surface normal), so the
 * training component can require a real penetration depth before pull-through.
 */
UCLASS(ClassGroup = (SutureLab), meta = (BlueprintSpawnableComponent))
class SUTURELABVR_API USutureNeedleTipComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USutureNeedleTipComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|NeedleTip")
	FName WoundSurfaceTag = TEXT("WoundSurface");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|NeedleTip")
	FName WoundSideATag = TEXT("WoundSideA");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|NeedleTip")
	FName WoundSideBTag = TEXT("WoundSideB");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|NeedleTip")
	float SweepRadiusCm = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|NeedleTip")
	float MinSpeedToDetectCmPerSec = 1.0f;

	/** Max penetration depth tracked before the needle is considered fully embedded. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SutureLab|NeedleTip")
	float MaxPenetrationDepthCm = 3.0f;

	UPROPERTY(BlueprintAssignable, Category = "SutureLab|NeedleTip")
	FSutureNeedleHit OnNeedleHit;

	UPROPERTY(BlueprintAssignable, Category = "SutureLab|NeedleTip")
	FSuturePenetrationUpdate OnPenetrationUpdate;

	/** Set the tip origin (world space) each frame, e.g. from the needle mesh socket. */
	UFUNCTION(BlueprintCallable, Category = "SutureLab|NeedleTip")
	void SetTipWorldLocation(const FVector& WorldLocation, const FVector& WorldVelocity);

	/** Reset the cached previous position (call when the needle is grabbed/released). */
	UFUNCTION(BlueprintCallable, Category = "SutureLab|NeedleTip")
	void ResetTrace();

	/** Current penetration depth in cm (0 = not inside tissue). */
	UFUNCTION(BlueprintPure, Category = "SutureLab|NeedleTip")
	float GetCurrentPenetrationDepthCm() const { return CurrentPenetrationDepthCm; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

private:
	FVector PreviousTipLocation = FVector::ZeroVector;
	bool bHasPreviousLocation = false;
	FVector LastVelocity = FVector::ZeroVector;
	FVector LastHitLocation = FVector::ZeroVector;
	bool bHasLastHit = false;

	FVector SurfacePoint = FVector::ZeroVector;
	FVector SurfaceNormal = FVector::ZeroVector;
	float CurrentPenetrationDepthCm = 0.0f;

	ESutureWoundSide ResolveSide(const UPrimitiveComponent* HitComponent) const;
	void UpdatePenetration(const FVector& TipLocation);
};