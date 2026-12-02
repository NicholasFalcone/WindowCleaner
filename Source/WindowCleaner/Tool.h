#pragma once

#include "CoreMinimal.h"
#include "BaseInteractable.h"
#include "Tool.generated.h"

class ACharacter;
class UAudioComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnToolUsed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnToolEquipped);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnToolDropped);

UCLASS()
class WINDOWCLEANER_API AATool : public ABaseInteractable
{
	GENERATED_BODY()

public:
	AATool();

	UPROPERTY(BlueprintAssignable, Category = "Tool")
	FOnToolUsed OnToolUsed;

	UPROPERTY(BlueprintAssignable, Category = "Tool")
	FOnToolEquipped OnToolEquipped;

	UPROPERTY(BlueprintAssignable, Category = "Tool")
	FOnToolDropped OnToolDropped;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tool")
	bool bIsEquipped = false;

	/** Contact point in the tool's local space, aligned with the cursor on the window. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tool|Window")
	FVector WindowContactPoint = FVector::ZeroVector;

	/** Tool orientation relative to the window's cleaning camera. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tool|Window")
	FRotator WindowRotation = FRotator::ZeroRotator;

	/** Distance from the surface toward the cleaning camera. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tool|Window", meta = (ClampMin = "0.0", Units = "cm"))
	float WindowSurfaceDistance = 30.0f;

	/** Distance from the surface toward the cleaning camera. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tool|Window", meta = (Units = "cm"))
	FVector WindowSurfaceOffset = FVector(0.0f, 0.0f, 0.0f);

	/** Multiplies the window's brush radius for this tool. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tool|Window", meta = (ClampMin = "0.1", UIMin = "0.1"))
	float BrushRadiusMultiplier = 1.0f;

	UFUNCTION(BlueprintCallable, Category = "Tool")
	virtual void OnEquipped(ACharacter* InOwnerCharacter);

	UFUNCTION(BlueprintCallable, Category = "Tool")
	virtual void OnUnequipped();

	UFUNCTION(BlueprintCallable, Category = "Tool")
	virtual void OnUsed();

	UFUNCTION(BlueprintImplementableEvent, Category = "Tool")
	void CallOnToolUsed();

	UFUNCTION(BlueprintCallable, Category = "Tool")
	virtual void OnDropped(ACharacter* InDroppedByCharacter);

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool")
	FVector SocketOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool")
	FRotator SocketRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool")
	FName AttachSocketName = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UAudioComponent> OnUsedAudioComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UAudioComponent> OnEquippedAudioComp;
};
