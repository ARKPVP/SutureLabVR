#include "Suturing/SutureNeedleTipComponent.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "DrawDebugHelpers.h"

USutureNeedleTipComponent::USutureNeedleTipComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void USutureNeedleTipComponent::BeginPlay()
{
	Super::BeginPlay();
	ResetTrace();
}

void USutureNeedleTipComponent::ResetTrace()
{
	bHasPreviousLocation = false;
	bHasLastHit = false;
	LastVelocity = FVector::ZeroVector;
	CurrentPenetrationDepthCm = 0.0f;
	SurfacePoint = FVector::ZeroVector;
	SurfaceNormal = FVector::ZeroVector;
}

void USutureNeedleTipComponent::UpdatePenetration(const FVector& TipLocation)
{
	if (SurfaceNormal.IsNearlyZero())
	{
		return;
	}

	// Depth = how far the tip has moved past the surface point along the inward normal.
	const FVector FromSurface = TipLocation - SurfacePoint;
	const float Depth = FVector::DotProduct(FromSurface, SurfaceNormal);
	CurrentPenetrationDepthCm = FMath::Clamp(Depth, 0.0f, FMath::Max(0.1f, MaxPenetrationDepthCm));

	OnPenetrationUpdate.Broadcast(CurrentPenetrationDepthCm, MaxPenetrationDepthCm);
}

void USutureNeedleTipComponent::SetTipWorldLocation(const FVector& WorldLocation, const FVector& WorldVelocity)
{
	LastVelocity = WorldVelocity;
	PreviousTipLocation = WorldLocation;
	if (!bHasPreviousLocation)
	{
		bHasPreviousLocation = true;
	}
}

void USutureNeedleTipComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bHasPreviousLocation)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector Current = PreviousTipLocation; // refreshed by SetTipWorldLocation before tick
	const FVector Start = bHasLastHit ? LastHitLocation : PreviousTipLocation;
	const FVector End = PreviousTipLocation;

	if (Start.Equals(End))
	{
		return;
	}

	const float Speed = LastVelocity.Size();
	if (Speed > 0.0f && Speed < MinSpeedToDetectCmPerSec)
	{
		return;
	}

	FCollisionQueryParams Params(TEXT("SutureNeedleTipSweep"), /*bTraceComplex=*/false);
	Params.bReturnPhysicalMaterial = false;
	Params.bFindInitialOverlaps = true;

	TArray<FHitResult> Hits;
	const float Radius = FMath::Max(0.1f, SweepRadiusCm);
	World->SweepMultiByChannel(Hits, Start, End, FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(Radius), Params);

	for (const FHitResult& Hit : Hits)
	{
		const UPrimitiveComponent* HitComponent = Hit.GetComponent();
		if (!HitComponent)
		{
			continue;
		}

		const ESutureWoundSide Side = ResolveSide(HitComponent);
		if (Side == ESutureWoundSide::None)
		{
			continue;
		}

		LastHitLocation = Hit.Location;
		bHasLastHit = true;
		OnNeedleHit.Broadcast(Hit.Location, Hit.Normal, Side);

		// Start tracking penetration from the point the tip crossed the surface.
		SurfacePoint = Hit.Location;
		SurfaceNormal = Hit.Normal.GetSafeNormal();
		CurrentPenetrationDepthCm = 0.0f;
		break;
	}

	// Track how deep the tip is inside the tissue (only when inside).
	if (bHasLastHit)
	{
		UpdatePenetration(End);
	}

#if ENABLE_DRAW_DEBUG
	if (bHasLastHit)
	{
		DrawDebugSphere(World, LastHitLocation, Radius, 8, FColor::Green, false, 0.5f);
	}
#endif
}

ESutureWoundSide USutureNeedleTipComponent::ResolveSide(const UPrimitiveComponent* HitComponent) const
{
	if (HitComponent->ComponentHasTag(WoundSideATag))
	{
		return ESutureWoundSide::SideA;
	}
	if (HitComponent->ComponentHasTag(WoundSideBTag))
	{
		return ESutureWoundSide::SideB;
	}
	return ESutureWoundSide::None;
}