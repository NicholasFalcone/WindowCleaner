// Copyright Epic Games, Inc. All Rights Reserved.

#include "WindowCleanerCharacter.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "RopeMovement.h"
#include "RopeAnchorPoint.h"
#include "WindowCleaner.h"
#include "Kismet/GameplayStatics.h"

AWindowCleanerCharacter::AWindowCleanerCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);
	
	// Create the first person mesh that will be viewed only by this character's owner
	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("First Person Mesh"));

	FirstPersonMesh->SetupAttachment(GetMesh());
	FirstPersonMesh->SetOnlyOwnerSee(true);
	FirstPersonMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	FirstPersonMesh->SetCollisionProfileName(FName("NoCollision"));

	// Create the Camera Component	
	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("First Person Camera"));
	FirstPersonCameraComponent->SetupAttachment(FirstPersonMesh, FName("head"));
	FirstPersonCameraComponent->SetRelativeLocationAndRotation(FVector(-2.8f, 5.89f, 0.0f), FRotator(0.0f, 90.0f, -90.0f));
	FirstPersonCameraComponent->bUsePawnControlRotation = true;
	FirstPersonCameraComponent->bEnableFirstPersonFieldOfView = true;
	FirstPersonCameraComponent->bEnableFirstPersonScale = true;
	FirstPersonCameraComponent->FirstPersonFieldOfView = 70.0f;
	FirstPersonCameraComponent->FirstPersonScale = 0.6f;

	// configure the character comps
	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;

	GetCapsuleComponent()->SetCapsuleSize(34.0f, 96.0f);

	// Configure character movement
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
	GetCharacterMovement()->AirControl = 0.5f;

	// Create rope movement component
	RopeMovementComponent = CreateDefaultSubobject<URopeMovementComponent>(TEXT("Rope Movement"));

	// Enable ticking for rope highlight updates
	PrimaryActorTick.bCanEverTick = true;
}

void AWindowCleanerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{	
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AWindowCleanerCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AWindowCleanerCharacter::DoJumpEnd);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AWindowCleanerCharacter::MoveInput);
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Completed, this, &AWindowCleanerCharacter::StopMoveInput);
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Canceled, this, &AWindowCleanerCharacter::StopMoveInput);

		// Looking/Aiming
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AWindowCleanerCharacter::LookInput);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AWindowCleanerCharacter::LookInput);

		// Rope Interaction
		if (RopeInteractionAction)
		{
			EnhancedInputComponent->BindAction(RopeInteractionAction, ETriggerEvent::Started, this, &AWindowCleanerCharacter::DoRopeInteraction);
		}
	}
	else
	{
		UE_LOG(LogWindowCleaner, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AWindowCleanerCharacter::StopMoveInput(const FInputActionValue& Value)
{
	if (RopeMovementComponent)
	{
		RopeMovementComponent->UpdateRopeProgress(0.0f);
		RopeMovementComponent->UpdateRopeSwing(0.0f);
	}
}


void AWindowCleanerCharacter::MoveInput(const FInputActionValue& Value)
{
	// get the Vector2D move axis
	FVector2D MovementVector = Value.Get<FVector2D>();

	// pass the axis values to the move input
	DoMove(MovementVector.X, MovementVector.Y);

}

void AWindowCleanerCharacter::LookInput(const FInputActionValue& Value)
{
	// get the Vector2D look axis
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// pass the axis values to the aim input
	DoAim(LookAxisVector.X, LookAxisVector.Y);

}

void AWindowCleanerCharacter::DoAim(float Yaw, float Pitch)
{
	if (GetController())
	{
		// pass the rotation inputs
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AWindowCleanerCharacter::DoMove(float Right, float Forward)
{
	if (GetController())
	{
		// If on rope, convert input to rope movement
		if (RopeMovementComponent && RopeMovementComponent->IsOnRope())
		{
			RopeMovementComponent->UpdateRopeProgress(Forward);  // W/S moves along rope
			RopeMovementComponent->UpdateRopeSwing(Right);       // A/D swings
		}
		else
		{
			// Normal movement
			AddMovementInput(GetActorRightVector(), Right);
			AddMovementInput(GetActorForwardVector(), Forward);
		}
	}
}

void AWindowCleanerCharacter::DoJumpStart()
{
	// pass Jump to the character
	Jump();
}

void AWindowCleanerCharacter::DoJumpEnd()
{
	// pass StopJumping to the character
	StopJumping();
}

void AWindowCleanerCharacter::DoRopeInteraction()
{
	if (!RopeMovementComponent)
	{
		return;
	}

	// If already on rope, detach
	if (RopeMovementComponent->IsOnRope())
	{
		RopeMovementComponent->DetachFromRope();
		return;
	}

	// Look for nearby rope anchor
	ARopeAnchorPoint* NearbyAnchor = GetNearbyRopeAnchor();
	if (NearbyAnchor)
	{
		RopeMovementComponent->AttachToRope(NearbyAnchor);
	}
}

ARopeAnchorPoint* AWindowCleanerCharacter::GetNearbyRopeAnchor() const
{
	if (!GetWorld())
	{
		return nullptr;
	}

	ARopeAnchorPoint* NearestAnchor = nullptr;
	float NearestDistance = RopeDetectionRadius;

	for (TActorIterator<ARopeAnchorPoint> ActorIter(GetWorld()); ActorIter; ++ActorIter)
	{
		ARopeAnchorPoint* Anchor = *ActorIter;
		if (Anchor)
		{
			float Distance = FVector::Dist(GetActorLocation(), Anchor->GetRopeStartPosition());
			if (Anchor->IsPlayerInRange(this) && Distance < NearestDistance)
			{
				NearestDistance = Distance;
				NearestAnchor = Anchor;
			}
		}
	}

	return NearestAnchor;
}

void AWindowCleanerCharacter::UpdateRopeAnchorHighlight()
{
	ARopeAnchorPoint* NearbyAnchor = GetNearbyRopeAnchor();

	// If the nearest anchor changed, update highlights
	if (NearbyAnchor != CurrentHighlightedAnchor)
	{
		// Unhighlight the previously highlighted anchor
		if (CurrentHighlightedAnchor)
		{
			CurrentHighlightedAnchor->OnUnhighlight();
		}

		// Highlight the new anchor
		if (NearbyAnchor)
		{
			NearbyAnchor->OnHighlight();
		}

		CurrentHighlightedAnchor = NearbyAnchor;
	}
}

void AWindowCleanerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Update rope anchor highlighting based on proximity
	UpdateRopeAnchorHighlight();
}
