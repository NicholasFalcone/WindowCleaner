#pragma once

#include "CoreMinimal.h"
#include "Tool.h"
#include "WiperTool.generated.h"

UCLASS(Blueprintable)
class WINDOWCLEANER_API AWiperTool : public AATool
{
	GENERATED_BODY()

public:
	AWiperTool();

	/** Current rotation angle of the wiper in degrees (0-360) */
	UPROPERTY(BlueprintReadOnly, Category = "Wiper")
	float WiperRotationAngle = 0.0f;

	/** Adjusts the wiper rotation by delta degrees */
	UFUNCTION(BlueprintCallable, Category = "Wiper")
	void AdjustRotation(float DeltaRotation);

	/** Gets the current wiper rotation angle */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Wiper")
	float GetWiperRotationAngle() const;

	/** Resets the wiper rotation to 0 degrees */
	UFUNCTION(BlueprintCallable, Category = "Wiper")
	void ResetRotation() { WiperRotationAngle = 0.0f; }
};
