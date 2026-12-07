#include "WiperTool.h"

AWiperTool::AWiperTool()
{
	WindowContactPoint = FVector(0.0, 0.0, 66.0);
	WindowRotation = FRotator(0.0, 90.0, 0.0);
	WindowSurfaceDistance = 1.0f;
}

void AWiperTool::AdjustRotation(float DeltaRotation)
{
	WiperRotationAngle = FMath::Fmod(WiperRotationAngle + DeltaRotation, 360.0f);
	if (WiperRotationAngle < 0.0f)
	{
		WiperRotationAngle += 360.0f;
	}
}

float AWiperTool::GetWiperRotationAngle() const
{
	return WiperRotationAngle;
}
