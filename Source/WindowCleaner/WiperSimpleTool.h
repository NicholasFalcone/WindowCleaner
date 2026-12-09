#pragma once

#include "CoreMinimal.h"
#include "Tool.h"
#include "WiperSimpleTool.generated.h"

/** Classic wiper: round brush, no rotation. */
UCLASS(Blueprintable)
class WINDOWCLEANER_API AWiperSimpleTool : public AATool
{
	GENERATED_BODY()

public:
	AWiperSimpleTool()
	{
		WindowContactPoint = FVector(0.0, 0.0, 66.0);
		WindowRotation = FRotator(0.0, 90.0, 0.0);
		WindowSurfaceDistance = 1.0f;
	}
};
