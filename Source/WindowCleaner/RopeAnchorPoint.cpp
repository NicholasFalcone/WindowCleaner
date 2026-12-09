// Copyright Epic Games, Inc. All Rights Reserved.

#include "RopeAnchorPoint.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Components/WidgetComponent.h"
#include "WindowCleaner.h"
#include "InteractionPrompt.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

ARopeAnchorPoint::ARopeAnchorPoint()
{
	PrimaryActorTick.bCanEverTick = false;

	// Create root component (detection sphere)
	DetectionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("Detection Sphere"));
	RootComponent = DetectionSphere;
	DetectionSphere->SetSphereRadius(DetectionRadius);
	DetectionSphere->SetCollisionProfileName(FName("OverlapOnlyPawn"));

	// Create mesh component for visual representation
	MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComp"));
	MeshComp->SetMobility(EComponentMobility::Movable);
	MeshComp->SetupAttachment(RootComponent);

	// Create interaction widget component
	InteractionWidgetComp = CreateDefaultSubobject<UWidgetComponent>(TEXT("InteractionWidgetComp"));
	InteractionWidgetComp->SetupAttachment(RootComponent);
	InteractionWidgetComp->SetWidgetSpace(EWidgetSpace::World);
	InteractionWidgetComp->SetDrawSize(FVector2D(200.0f, 50.0f));
	InteractionWidgetComp->SetVisibility(false);

	// Create audio component for interaction sounds
	AudioComp = CreateDefaultSubobject<UAudioComponent>(TEXT("AudioComp"));
	AudioComp->SetupAttachment(RootComponent);

	// Set default interaction prompt
	InteractionPromptData.InteractionPrompt = NSLOCTEXT("Interaction", "RopePrompt", "Press E to climb rope");
}

void ARopeAnchorPoint::BeginPlay()
{
	Super::BeginPlay();
	
	UpdateDetectionSphere();
	PrimaryActorTick.bCanEverTick = true;

	// Initialize interaction widget
	InteractionWidgetComp->SetRelativeLocation(InteractionPromptData.InteractionPromptOffset);
	if (InteractionPromptClass)
	{
		InteractionWidgetComp->SetWidgetClass(InteractionPromptClass);
		InteractionWidgetComp->InitWidget();
		if (UInteractionPrompt* PromptWidget = Cast<UInteractionPrompt>(InteractionWidgetComp->GetUserWidgetObject()))
		{
			PromptWidget->SetPromptText(InteractionPromptData.InteractionPrompt);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("Could not initialize interaction prompt for %s"), *GetName());
		}
	}
}

void ARopeAnchorPoint::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bShowVisualizer)
	{
		// Draw rope start point (green sphere)
		DrawDebugSphere(GetWorld(), GetRopeStartPosition(), 15.0f, 8, FColor::Green, false, -1.0f, 0, 2.0f);

		// Draw rope end point (red sphere)
		DrawDebugSphere(GetWorld(), GetRopeEndPosition(), 15.0f, 8, FColor::Red, false, -1.0f, 0, 2.0f);

		// Draw rope line
		DrawDebugLine(GetWorld(), GetRopeStartPosition(), GetRopeEndPosition(), FColor::Yellow, false, -1.0f, 0, 3.0f);

		// Draw detection radius
		DrawDebugSphere(GetWorld(), GetActorLocation(), DetectionRadius, 16, FColor::Cyan, false, -1.0f, 0, 1.0f);
	}

	// Orient widget towards camera
	if (InteractionWidgetComp->IsVisible())
	{
		const APlayerController* PC = GetWorld()->GetFirstPlayerController();
		if (PC && PC->PlayerCameraManager)
		{
			const FVector Direction = PC->PlayerCameraManager->GetCameraLocation() - InteractionWidgetComp->GetComponentLocation();
			InteractionWidgetComp->SetWorldRotation(Direction.Rotation());
		}
	}
}

void ARopeAnchorPoint::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateDetectionSphere();
}

void ARopeAnchorPoint::UpdateDetectionSphere()
{
	if (DetectionSphere)
	{
		DetectionSphere->SetSphereRadius(DetectionRadius);
		DetectionSphere->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	}
}

FVector ARopeAnchorPoint::GetRopeDirection() const
{
	FVector Direction = GetRopeEndPosition() - GetRopeStartPosition();
	return Direction.GetSafeNormal();
}

float ARopeAnchorPoint::GetRopeLength() const
{
	return FVector::Dist(GetRopeStartPosition(), GetRopeEndPosition());
}

FVector ARopeAnchorPoint::GetPositionOnRope(float Progress) const
{
	// Progress: 0.0 = at start, 1.0 = at end
	Progress = FMath::Clamp(Progress, 0.0f, 1.0f);
	return FMath::Lerp(GetRopeStartPosition(), GetRopeEndPosition(), Progress);
}

bool ARopeAnchorPoint::IsPlayerInRange(const AActor* Player) const
{
	if (!Player)
	{
		return false;
	}

	float Distance = FVector::Dist(GetRopeStartPosition(), Player->GetActorLocation());
	return Distance <= DetectionRadius;
}

void ARopeAnchorPoint::OnHighlight()
{
	if (!bIsInteractable)
	{
		return;
	}

	// Show interaction widget
	InteractionWidgetComp->SetVisibility(InteractionPromptData.bShowInteractionPrompt && InteractionPromptClass != nullptr);

	// Apply outline material if configured
	if (bUseOutlineMaterial && OutlineOverlayMaterial && MeshComp)
	{
		MeshComp->SetOverlayMaterial(OutlineOverlayMaterial);
	}
}

void ARopeAnchorPoint::OnUnhighlight()
{
	InteractionWidgetComp->SetVisibility(false);

	// Remove outline material
	if (bUseOutlineMaterial && MeshComp)
	{
		MeshComp->SetOverlayMaterial(nullptr);
	}
}

void ARopeAnchorPoint::OnInteract()
{
	if (!bIsInteractable)
	{
		return;
	}

	OnUnhighlight();
	OnRopeInteractDelegate.Broadcast();
}

void ARopeAnchorPoint::OnEndInteract()
{
	// Called when interaction ends
}

void ARopeAnchorPoint::ChangeInteractionPromptText(const FText& NewText)
{
	InteractionPromptData.InteractionPrompt = NewText;
	if (InteractionWidgetComp)
	{
		UInteractionPrompt* PromptWidget = Cast<UInteractionPrompt>(InteractionWidgetComp->GetUserWidgetObject());
		if (PromptWidget)
		{
			PromptWidget->SetPromptText(NewText);
		}
	}
}

#if WITH_EDITOR
void ARopeAnchorPoint::PostActorCreated()
{
	Super::PostActorCreated();
	UpdateDetectionSphere();
}

void ARopeAnchorPoint::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (PropertyChangedEvent.GetPropertyName() == FName("DetectionRadius") ||
		PropertyChangedEvent.GetPropertyName() == FName("RopeStartOffset") ||
		PropertyChangedEvent.GetPropertyName() == FName("RopeEndOffset"))
	{
		UpdateDetectionSphere();
	}
}
#endif
