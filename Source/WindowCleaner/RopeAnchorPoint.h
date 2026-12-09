// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractionPromptData.h"
#include "RopeAnchorPoint.generated.h"

class AWindowCleanerCharacter;
class USphereComponent;
class UStaticMeshComponent;
class UWidgetComponent;
class UAudioComponent;
class UInteractionPrompt;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRopeInteractDelegate);

/**
 * Defines a rope path with START and END positions.
 * The rope extends from StartPosition (top) to EndPosition (bottom).
 * The player can traverse from START to END by using W/S input.
 * Provides interaction feedback through highlight system and UI prompts.
 */
UCLASS()
class WINDOWCLEANER_API ARopeAnchorPoint : public AActor
{
	GENERATED_BODY()

public:
	ARopeAnchorPoint();

	virtual void BeginPlay() override;

	virtual void Tick(float DeltaTime) override;

	/** Get detection radius for rope interaction */
	UFUNCTION(BlueprintCallable, Category = "Rope Anchor")
	float GetDetectionRadius() const { return DetectionRadius; }

	/** Get rope start position (top of the rope) */
	UFUNCTION(BlueprintCallable, Category = "Rope Anchor")
	FVector GetRopeStartPosition() const { return GetActorLocation() + RopeStartOffset; }

	/** Get rope end position (bottom of the rope) */
	UFUNCTION(BlueprintCallable, Category = "Rope Anchor")
	FVector GetRopeEndPosition() const { return GetActorLocation() + RopeEndOffset; }

	/** Get the direction of the rope (normalized) */
	UFUNCTION(BlueprintCallable, Category = "Rope Anchor")
	FVector GetRopeDirection() const;

	/** Get the total rope length */
	UFUNCTION(BlueprintCallable, Category = "Rope Anchor")
	float GetRopeLength() const;

	/** Check if player is in detection range */
	bool IsPlayerInRange(const AActor* Player) const;

	/** Get position on rope at given progress (0.0 = start, 1.0 = end) */
	FVector GetPositionOnRope(float Progress) const;

	/** Highlight this rope point with outline and UI */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	virtual void OnHighlight();

	/** Remove highlight from this rope point */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	virtual void OnUnhighlight();

	/** Called when player interacts with this rope point */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	virtual void OnInteract();

	/** Called when player ends interaction with this rope point */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	virtual void OnEndInteract();

	UPROPERTY(BlueprintAssignable, Category = "Interaction")
	FOnRopeInteractDelegate OnRopeInteractDelegate;

	/** Change the interaction prompt text */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void ChangeInteractionPromptText(const FText& NewText);

protected:

	/** Detection sphere component - root component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	class USphereComponent* DetectionSphere;

	/** Mesh component for rope visualization */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MeshComp;

	/** Audio component for interaction sounds */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UAudioComponent> AudioComp;

	/** Widget component for interaction UI prompt */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UWidgetComponent> InteractionWidgetComp;

	/** Offset from actor location to rope start (top/entry point) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rope Anchor|Rope Path")
	FVector RopeStartOffset = FVector(0.0f, 0.0f, 0.0f);

	/** Offset from actor location to rope end (bottom/exit point) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rope Anchor|Rope Path")
	FVector RopeEndOffset = FVector(0.0f, 0.0f, -400.0f);

	/** Radius for player detection to show interaction prompt */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rope Anchor|Configuration")
	float DetectionRadius = 200.0f;

	/** Visual indicator for the anchor point */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rope Anchor|Visuals")
	bool bShowVisualizer = true;

	/** Outline material for highlight effect */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Highlight")
	TObjectPtr<UMaterialInterface> OutlineOverlayMaterial;

	/** Whether to use outline material for highlighting */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Highlight")
	bool bUseOutlineMaterial = true;

	/** Interaction prompt data */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prompt Data")
	FInteractionPromptData InteractionPromptData;

	/** Interaction prompt widget class */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prompt Data")
	TSubclassOf<UInteractionPrompt> InteractionPromptClass;

	/** Whether this rope anchor can be interacted with */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	bool bIsInteractable = true;

	virtual void OnConstruction(const FTransform& Transform) override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual void PostActorCreated() override;
#endif

private:

	void CreateVisualizerComponents();
	void UpdateDetectionSphere();
};
