// Copyright Epic Games, Inc. All Rights Reserved.

#include "RopeMovement.h"
#include "RopeAnchorPoint.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "WindowCleaner.h"

URopeMovementComponent::URopeMovementComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void URopeMovementComponent::BeginPlay()
{
	Super::BeginPlay();
	if (const ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		AddTickPrerequisiteComponent(Character->GetCharacterMovement());
	}
}

void URopeMovementComponent::AttachToRope(ARopeAnchorPoint* AnchorPoint)
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!IsValid(AnchorPoint) || !Character || !GetWorld())
	{
		UE_LOG(LogWindowCleaner, Warning, TEXT("Cannot attach to rope: invalid character or anchor"));
		return;
	}

	const FVector Start = AnchorPoint->GetRopeStartPosition();
	const FVector End = AnchorPoint->GetRopeEndPosition();
	if (Start.Z <= End.Z || AnchorPoint->GetRopeLength() <= KINDA_SMALL_NUMBER)
	{
		UE_LOG(LogWindowCleaner, Warning, TEXT("Cannot attach to %s: start must be above end"), *AnchorPoint->GetName());
		return;
	}

	UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RopeAttach), false, Character);
	FCollisionResponseParams ResponseParams;
	Capsule->InitSweepCollisionParams(QueryParams, ResponseParams);
	FHitResult Hit;
	const FVector Location = Character->GetActorLocation();
	if (GetWorld()->SweepSingleByChannel(Hit, Location, Start, Capsule->GetComponentQuat(),
		Capsule->GetCollisionObjectType(), Capsule->GetCollisionShape(), QueryParams, ResponseParams))
	{
		UE_LOG(LogWindowCleaner, Warning, TEXT("Cannot attach to %s: path to rope start is blocked"), *AnchorPoint->GetName());
		return;
	}

	const FVector Direction = AnchorPoint->GetRopeDirection();
	SwingRight = FVector::VectorPlaneProject(Character->GetActorRightVector(), Direction).GetSafeNormal();
	if (SwingRight.IsNearlyZero())
	{
		SwingRight = FVector::CrossProduct(Direction, FVector::UpVector).GetSafeNormal();
	}

	Character->GetCharacterMovement()->StopMovementImmediately();
	Character->ConsumeMovementInputVector();
	Character->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
	Character->SetActorLocation(Start, true);
	CurrentAnchor = AnchorPoint;
	CurrentRopeProgress = 0.0f;
	SwingAngle = 0.0f;
	DesiredSwingVelocity = 0.0f;
	TraversalInput = 0.0f;
	SwingInput = 0.0f;
	RopeMovementState = ERopeMovementState::OnRope;
}

void URopeMovementComponent::DetachFromRope()
{
	if (!IsOnRope())
	{
		return;
	}

	RopeMovementState = ERopeMovementState::Normal;
	CurrentAnchor = nullptr;
	TraversalInput = 0.0f;
	SwingInput = 0.0f;
	DesiredSwingVelocity = 0.0f;
	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		Character->GetCharacterMovement()->StopMovementImmediately();
		Character->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	}
}

void URopeMovementComponent::UpdateRopeProgress(float InputValue)
{
	TraversalInput = FMath::Clamp(InputValue, -1.0f, 1.0f);
}

void URopeMovementComponent::UpdateRopeSwing(float InputValue)
{
	SwingInput = FMath::Clamp(InputValue, -1.0f, 1.0f);
}

void URopeMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!IsOnRope() || DeltaTime <= 0.0f)
	{
		return;
	}

	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character || !IsValid(CurrentAnchor) || CurrentAnchor->GetRopeLength() <= KINDA_SMALL_NUMBER)
	{
		UE_LOG(LogWindowCleaner, Warning, TEXT("Rope anchor or character became invalid; detaching"));
		DetachFromRope();
		return;
	}
	if (Character->GetController() && Character->GetController()->IsMoveInputIgnored())
	{
		TraversalInput = 0.0f;
		SwingInput = 0.0f;
		DesiredSwingVelocity = 0.0f;
		return;
	}

	const float Length = CurrentAnchor->GetRopeLength();
	const float NewProgress = FMath::Clamp(CurrentRopeProgress - TraversalInput * MaxTraversalSpeed * DeltaTime / Length, 0.0f, 1.0f);
	// A damped pendulum returns to the rope path after the input is released.
	const float PendulumLength = FMath::Max(NewProgress * Length, 100.0f);
	const float RestoringAcceleration = -980.0f / PendulumLength * FMath::Sin(FMath::DegreesToRadians(SwingAngle)) * (180.0f / PI);
	DesiredSwingVelocity += (SwingInput * SwingAcceleration + RestoringAcceleration) * DeltaTime;
	DesiredSwingVelocity *= FMath::Exp(-SwingDamping * DeltaTime);
	DesiredSwingVelocity = FMath::Clamp(DesiredSwingVelocity, -MaxSwingSpeed, MaxSwingSpeed);
	const float NewAngle = FMath::Clamp(SwingAngle + DesiredSwingVelocity * DeltaTime, -MaxSwingAngle, MaxSwingAngle);
	const float Radians = FMath::DegreesToRadians(NewAngle);
	const FVector Direction = CurrentAnchor->GetRopeDirection();
	const FVector Target = CurrentAnchor->GetRopeStartPosition()
		+ (Direction * FMath::Cos(Radians) + SwingRight * FMath::Sin(Radians)) * (Length * NewProgress);

	FHitResult Hit;
	Character->SetActorLocation(Target, true, &Hit);
	const float Fraction = Hit.bBlockingHit ? Hit.Time : 1.0f;
	CurrentRopeProgress = FMath::Lerp(CurrentRopeProgress, NewProgress, Fraction);
	SwingAngle = FMath::Lerp(SwingAngle, NewAngle, Fraction);
	if (Hit.bBlockingHit || FMath::Abs(NewAngle) >= MaxSwingAngle)
	{
		DesiredSwingVelocity = 0.0f;
	}
}
