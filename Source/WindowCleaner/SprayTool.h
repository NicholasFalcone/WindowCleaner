#pragma once

#include "CoreMinimal.h"
#include "Tool.h"
#include "SprayTool.generated.h"

UCLASS(Blueprintable)
class WINDOWCLEANER_API ASprayTool : public AATool
{
	GENERATED_BODY()

public:
	ASprayTool()
	{
		BrushRadiusMultiplier = 2.0f;
	}
};
