// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RopeMovement.generated.h"

class ARopeAnchorPoint;

UENUM(BlueprintType)
enum class ERopeMovementState : uint8
{
	Normal UMETA(DisplayName = "Normal Movement"),
	OnRope UMETA(DisplayName = "On Rope"),
	Transitioning UMETA(DisplayName = "Transitioning")
};

/**
 * Custom character movement component for rope climbing mechanics.
 * Player traverses a rope from START to END position using W/S input.
 * Can swing left/right with A/D input.
 */
UCLASS()
class WINDOWCLEANER_API URopeMovementComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URopeMovementComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Attach to rope and start climbing */
	void AttachToRope(ARopeAnchorPoint* AnchorPoint);

	/** Detach from rope and return to normal movement */
	void DetachFromRope();

	/** Update position along rope (positive = up, negative = down) */
	void UpdateRopeProgress(float InputValue);

	/** Update swing angle (A/D input: positive = right, negative = left) */
	void UpdateRopeSwing(float InputValue);

	/** Get current movement state */
	UFUNCTION(BlueprintCallable, Category = "Rope Movement")
	ERopeMovementState GetRopeMovementState() const { return RopeMovementState; }

	/** Check if player is on rope */
	UFUNCTION(BlueprintCallable, Category = "Rope Movement")
	bool IsOnRope() const { return RopeMovementState == ERopeMovementState::OnRope; }

	/** Get current rope progress (0 = start, 1 = end) */
	UFUNCTION(BlueprintCallable, Category = "Rope Movement")
	float GetCurrentRopeProgress() const { return CurrentRopeProgress; }

	/** Get swing angle in degrees */
	UFUNCTION(BlueprintCallable, Category = "Rope Movement")
	float GetSwingAngle() const { return SwingAngle; }

protected:

	/** Current movement state */
	UPROPERTY(BlueprintReadOnly, Category = "Rope Movement")
	ERopeMovementState RopeMovementState;

	/** Rope anchor point we're attached to */
	UPROPERTY(BlueprintReadOnly, Category = "Rope Movement")
	ARopeAnchorPoint* CurrentAnchor;

	/** Current progress along rope (0 = start, 1 = end) */
	UPROPERTY(BlueprintReadOnly, Category = "Rope Movement")
	float CurrentRopeProgress = 0.0f;

	/** Current swing angle in degrees (-90 to 90) */
	UPROPERTY(BlueprintReadOnly, Category = "Rope Movement")
	float SwingAngle = 0.0f;

	/** Swing velocity in degrees per second */
	UPROPERTY(BlueprintReadOnly, Category = "Rope Movement")
	float DesiredSwingVelocity = 0.0f;

	/** Traversal speed in Unreal units per second, independent of rope length */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rope Movement|Physics", meta = (ClampMin = "0.0"))
	float MaxTraversalSpeed = 150.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rope Movement|Physics", meta = (ClampMin = "0.0"))
	float SwingAcceleration = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rope Movement|Physics", meta = (ClampMin = "0.0"))
	float MaxSwingSpeed = 90.0f;

	/** Damping per second */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rope Movement|Physics", meta = (ClampMin = "0.0"))
	float SwingDamping = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rope Movement|Physics", meta = (ClampMin = "0.0", ClampMax = "80.0"))
	float MaxSwingAngle = 30.0f;

private:
	float TraversalInput = 0.0f;
	float SwingInput = 0.0f;
	FVector SwingRight = FVector::RightVector;
};
