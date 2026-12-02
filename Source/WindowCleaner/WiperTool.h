#pragma once

#include "CoreMinimal.h"
#include "Tool.h"
#include "WiperTool.generated.h"

UCLASS(Blueprintable)
class WINDOWCLEANER_API AWiperTool : public AATool
{
	GENERATED_BODY()

public:
	AWiperTool()
	{
		WindowContactPoint = FVector(0.0, 0.0, 66.0);
		WindowRotation = FRotator(0.0, 90.0, 0.0);
		WindowSurfaceDistance = 1.0f;
	}
};
