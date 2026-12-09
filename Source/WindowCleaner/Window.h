#pragma once

#include "CoreMinimal.h"
#include "BaseInteractable.h"
#include "Window.generated.h"

class AHorrorCharacter;
class UBoxComponent;
class UCameraComponent;
class USceneComponent;
class UTexture2D;
class UMaterialInstanceDynamic;

UENUM(BlueprintType)
enum class EWindowCleaningPhase : uint8
{
	Soaping,
	Wiping,
	Complete
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWindowCleaningProgress, EWindowCleaningPhase, Phase, float, Progress);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWindowCleaningComplete);

UCLASS()
class WINDOWCLEANER_API AWindow : public ABaseInteractable
{
	GENERATED_BODY()

public:
	AWindow();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Window|Components")
	TObjectPtr<USceneComponent> CleaningSurface;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Window|Components")
	TObjectPtr<UBoxComponent> InteractionSurface;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Window|Components")
	TObjectPtr<UCameraComponent> CleaningCamera;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Window|Surface", meta = (ClampMin = "1.0", Units = "cm"))
	float SurfaceWidth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Window|Surface", meta = (ClampMin = "1.0", Units = "cm"))
	float SurfaceHeight = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Window|Surface", meta = (Units = "cm"))
	float SurfaceOffset = -51.0f;

	/** Base brush radius in surface-local centimeters; each tool can multiply it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Window|Surface", meta = (ClampMin = "1.0", Units = "cm"))
	float BrushRadius = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Window|Camera", meta = (ClampMin = "1.0", Units = "cm"))
	float CameraDistance = 180.0f;

	UPROPERTY(BlueprintAssignable, Category = "Window|Cleaning")
	FWindowCleaningProgress OnCleaningProgress;

	UPROPERTY(BlueprintAssignable, Category = "Window|Cleaning")
	FWindowCleaningComplete OnCleaningComplete;

	UFUNCTION(BlueprintPure, Category = "Window|Cleaning")
	EWindowCleaningPhase GetCleaningPhase() const { return CleaningPhase; }

	UFUNCTION(BlueprintPure, Category = "Window|Cleaning")
	float GetCleaningProgress() const;

	/** If OutIsWithinSurface is provided, also project rays outside the window bounds. */
	bool ProjectRayToSurface(const FVector& Origin, const FVector& Direction, FVector2D& OutPosition, bool* OutIsWithinSurface = nullptr) const;
	void ApplyBrush(const FVector2D& Start, const FVector2D& End, bool bSpray, float RadiusMultiplier = 1.0f, float WiperRotationAngle = 0.0f, bool bLineBlade = true);
	bool BeginCleaning(AHorrorCharacter* Character);
	void EndCleaning(AHorrorCharacter* Character);

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
#if WITH_DEV_AUTOMATION_TESTS
	friend class FWindowCleaningTest;
	friend class FWindowToolPositionTest;
#endif

	static constexpr int32 CoverageGridSize = 128;
	static constexpr int32 MaskResolution = 512;
	enum class ECellState : uint8 { Dirty, Soaped, Clean };

	UPROPERTY(VisibleAnywhere, Category = "Window|Components")
	TObjectPtr<UStaticMeshComponent> SurfaceOverlay;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> StateMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> SurfaceMask;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> SurfaceMaterial;

	TArray<FColor> SurfaceMaskPixels;
	TArray<ECellState> Cells;
	TWeakObjectPtr<AHorrorCharacter> ActiveCleaner;
	EWindowCleaningPhase CleaningPhase = EWindowCleaningPhase::Soaping;
	int32 SoapedCount = 0;
	int32 CleanCount = 0;

	void InitializeSurface();
	void UploadMaskRegion(const FIntRect& Region);
	void ApplyPatternTextures();


public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Window|Surface")
	FLinearColor DirtTintColor;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Window|Surface")	
	FLinearColor SoapTintColor;

	/** Scale factor for tiling pattern textures (1.0 = 1 tile, 4.0 = 4 tiles across surface) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Window|Surface", meta = (ClampMin = "1.0", ClampMax = "16.0"))
	float PatternTileScale = 4.0f;

	/** Fraction of cells required to complete each cleaning phase. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Window|Cleaning", meta = (ClampMin = "0.9", ClampMax = "1.0"))
	float CompletionThreshold = 0.98f;
};
