// Copyright Epic Games, Inc. All Rights Reserved.

#include "RopeAnchorPoint.h"
#include "Components/SphereComponent.h"
#include "WindowCleaner.h"

ARopeAnchorPoint::ARopeAnchorPoint()
{
	PrimaryActorTick.bCanEverTick = false;

	// Create root component
	DetectionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("Detection Sphere"));
	RootComponent = DetectionSphere;
	DetectionSphere->SetSphereRadius(DetectionRadius);
	DetectionSphere->SetCollisionProfileName(FName("OverlapOnlyPawn"));
}

void ARopeAnchorPoint::BeginPlay()
{
	Super::BeginPlay();
	UpdateDetectionSphere();
	PrimaryActorTick.bCanEverTick = true;
}

void ARopeAnchorPoint::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bShowVisualizer)
	{
		// Draw rope start point (green sphere)
		DrawDebugSphere(GetWorld(), GetRopeStartPosition(), 15.0f, 8, FColor::Green, false, -1.0f, 0, 2.0f);

		// Draw rope end point (red sphere)
		DrawDebugSphere(GetWorld(), GetRopeEndPosition(), 15.0f, 8, FColor::Red, false, -1.0f, 0, 2.0f);

		// Draw rope line
		DrawDebugLine(GetWorld(), GetRopeStartPosition(), GetRopeEndPosition(), FColor::Yellow, false, -1.0f, 0, 3.0f);

		// Draw detection radius
		DrawDebugSphere(GetWorld(), GetActorLocation(), DetectionRadius, 16, FColor::Cyan, false, -1.0f, 0, 1.0f);
	}
}

void ARopeAnchorPoint::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateDetectionSphere();
}

void ARopeAnchorPoint::UpdateDetectionSphere()
{
	if (DetectionSphere)
	{
		DetectionSphere->SetSphereRadius(DetectionRadius);
		DetectionSphere->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	}
}

FVector ARopeAnchorPoint::GetRopeDirection() const
{
	FVector Direction = GetRopeEndPosition() - GetRopeStartPosition();
	return Direction.GetSafeNormal();
}

float ARopeAnchorPoint::GetRopeLength() const
{
	return FVector::Dist(GetRopeStartPosition(), GetRopeEndPosition());
}

FVector ARopeAnchorPoint::GetPositionOnRope(float Progress) const
{
	// Progress: 0.0 = at start, 1.0 = at end
	Progress = FMath::Clamp(Progress, 0.0f, 1.0f);
	return FMath::Lerp(GetRopeStartPosition(), GetRopeEndPosition(), Progress);
}

bool ARopeAnchorPoint::IsPlayerInRange(const AActor* Player) const
{
	if (!Player)
	{
		return false;
	}

	float Distance = FVector::Dist(GetRopeStartPosition(), Player->GetActorLocation());
	return Distance <= DetectionRadius;
}

#if WITH_EDITOR
void ARopeAnchorPoint::PostActorCreated()
{
	Super::PostActorCreated();
	UpdateDetectionSphere();
}

void ARopeAnchorPoint::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (PropertyChangedEvent.GetPropertyName() == FName("DetectionRadius") ||
		PropertyChangedEvent.GetPropertyName() == FName("RopeStartOffset") ||
		PropertyChangedEvent.GetPropertyName() == FName("RopeEndOffset"))
	{
		UpdateDetectionSphere();
	}
}
#endif
