#if WITH_DEV_AUTOMATION_TESTS

#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "RopeAnchorPoint.h"
#include "RopeMovement.h"
#include "Camera/CameraComponent.h"
#include "SprayTool.h"
#include "Variant_Horror/HorrorCharacter.h"
#include "Window.h"
#include "WindowCleanerCharacter.h"
#include "WiperTool.h"

#if WITH_EDITOR
#include "Editor.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FPlaceRopePlayerCommand, FAutomationTestBase*, Test);

bool FPlaceRopePlayerCommand::Update()
{
	APlayerController* Controller = GEditor && GEditor->PlayWorld ? GEditor->PlayWorld->GetFirstPlayerController() : nullptr;
	AWindowCleanerCharacter* Character = Controller ? Cast<AWindowCleanerCharacter>(Controller->GetPawn()) : nullptr;
	if (Test->TestNotNull(TEXT("PIE character"), Character))
	{
		ARopeAnchorPoint* Anchor = nullptr;
		AWindow* Window = nullptr;
		for (TActorIterator<ARopeAnchorPoint> It(GEditor->PlayWorld); It; ++It)
		{
			Anchor = *It;
			break;
		}
		for (TActorIterator<AWindow> It(GEditor->PlayWorld); It; ++It)
		{
			Window = *It;
			break;
		}
		if (!Test->TestNotNull(TEXT("Rope anchor"), Anchor) || !Test->TestNotNull(TEXT("Window"), Window))
		{
			return true;
		}
		Character->GetCharacterMovement()->StopMovementImmediately();
		const FVector Position = Anchor->GetRopeStartPosition()
			+ Window->CleaningSurface->GetForwardVector() * 130.0f - FVector(0.0f, 0.0f, 2.0f);
		Character->SetActorLocation(Position, false, nullptr, ETeleportType::TeleportPhysics);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_THREE_PARAMETER(FRopeInputCommand,
	FAutomationTestBase*, Test, FKey, Key, bool, bPressed);

bool FRopeInputCommand::Update()
{
	APlayerController* Controller = GEditor && GEditor->PlayWorld ? GEditor->PlayWorld->GetFirstPlayerController() : nullptr;
	if (Test->TestNotNull(TEXT("PIE controller"), Controller))
	{
		Controller->InputKey(FInputKeyEventArgs::CreateSimulated(
			Key, bPressed ? IE_Pressed : IE_Released, bPressed ? 1.0f : 0.0f));
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_THREE_PARAMETER(FCheckRopePlayerCommand,
	FAutomationTestBase*, Test, bool, bAttached, bool, bDescended);

bool FCheckRopePlayerCommand::Update()
{
	APlayerController* Controller = GEditor && GEditor->PlayWorld ? GEditor->PlayWorld->GetFirstPlayerController() : nullptr;
	AWindowCleanerCharacter* Character = Controller ? Cast<AWindowCleanerCharacter>(Controller->GetPawn()) : nullptr;
	if (Test->TestNotNull(TEXT("PIE character"), Character))
	{
		URopeMovementComponent* Rope = Character->GetRopeMovementComponent();
		if (Test->TestNotNull(TEXT("Rope component"), Rope))
		{
			Test->TestEqual(TEXT("R toggles attachment"), Rope->IsOnRope(), bAttached);
			if (bDescended)
			{
				Test->TestTrue(TEXT("S descends in the level"), Rope->GetCurrentRopeProgress() > 0.05f);
				Test->TestTrue(TEXT("Character remains outside the wall"), Character->GetActorLocation().Y > 1034.0);
			}
		}
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FAimAtRopeWindowCommand, FAutomationTestBase*, Test);

bool FAimAtRopeWindowCommand::Update()
{
	APlayerController* Controller = GEditor && GEditor->PlayWorld ? GEditor->PlayWorld->GetFirstPlayerController() : nullptr;
	AHorrorCharacter* Character = Controller ? Cast<AHorrorCharacter>(Controller->GetPawn()) : nullptr;
	AWindow* Window = nullptr;
	if (GEditor && GEditor->PlayWorld)
	{
		for (TActorIterator<AWindow> It(GEditor->PlayWorld); It; ++It)
		{
			Window = *It;
			break;
		}
	}
	if (Test->TestNotNull(TEXT("PIE character"), Character) && Test->TestNotNull(TEXT("Window"), Window))
	{
		const FVector CameraLocation = Character->GetFirstPersonCameraComponent()->GetComponentLocation();
		Controller->SetControlRotation((Window->CleaningSurface->GetComponentLocation() - CameraLocation).Rotation());
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FCheckRopeWindowTraceCommand, FAutomationTestBase*, Test);

bool FCheckRopeWindowTraceCommand::Update()
{
	APlayerController* Controller = GEditor && GEditor->PlayWorld ? GEditor->PlayWorld->GetFirstPlayerController() : nullptr;
	AHorrorCharacter* Character = Controller ? Cast<AHorrorCharacter>(Controller->GetPawn()) : nullptr;
	if (Test->TestNotNull(TEXT("PIE character"), Character))
	{
		const UCameraComponent* Camera = Character->GetFirstPersonCameraComponent();
		FCollisionQueryParams Params(SCENE_QUERY_STAT(RopeWindowTest), false, Character);
		Params.AddIgnoredActor(Character->GetSprayTool());
		Params.AddIgnoredActor(Character->GetWiperTool());
		FHitResult Hit;
		const FVector Start = Camera->GetComponentLocation();
		Character->GetWorld()->LineTraceSingleByChannel(Hit, Start, Start + Camera->GetForwardVector() * 350.0f, ECC_Visibility, Params);
		Test->AddInfo(FString::Printf(TEXT("Rope window trace: camera=%s direction=%s hit=%s component=%s progress=%.3f"),
			*Start.ToString(), *Camera->GetForwardVector().ToString(), *GetNameSafe(Hit.GetActor()),
			*GetNameSafe(Hit.GetComponent()), Character->GetRopeMovementComponent()->GetCurrentRopeProgress()));
		Test->TestNotNull(TEXT("Window visible from rope"), Cast<AWindow>(Hit.GetActor()));
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_THREE_PARAMETER(FCheckRopeCleaningCommand,
	FAutomationTestBase*, Test, bool, bCleaning, bool, bProgress);

bool FCheckRopeCleaningCommand::Update()
{
	APlayerController* Controller = GEditor && GEditor->PlayWorld ? GEditor->PlayWorld->GetFirstPlayerController() : nullptr;
	AHorrorCharacter* Character = Controller ? Cast<AHorrorCharacter>(Controller->GetPawn()) : nullptr;
	if (Test->TestNotNull(TEXT("PIE character"), Character))
	{
		Test->TestTrue(TEXT("Character stays attached while cleaning"), Character->GetRopeMovementComponent()->IsOnRope());
		Test->TestEqual(TEXT("Cleaning mode"), Character->IsCleaningWindow(), bCleaning);
		if (bProgress)
		{
			AWindow* Window = Cast<AWindow>(Controller->GetViewTarget());
			if (Test->TestNotNull(TEXT("Cleaning window"), Window))
			{
				FVector2D Point;
				const UCameraComponent* Camera = Window->CleaningCamera;
				if (Test->TestTrue(TEXT("Window camera points at cleaning surface"),
					Window->ProjectRayToSurface(Camera->GetComponentLocation(), Camera->GetForwardVector(), Point)))
				{
					Window->ApplyBrush(Point, Point, true);
					Test->TestTrue(TEXT("Window accepts cleaning while player is on rope"), Window->GetCleaningProgress() > 0.0f);
				}
			}
		}
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FCheckRopeResumedCommand, FAutomationTestBase*, Test);

bool FCheckRopeResumedCommand::Update()
{
	APlayerController* Controller = GEditor && GEditor->PlayWorld ? GEditor->PlayWorld->GetFirstPlayerController() : nullptr;
	AWindowCleanerCharacter* Character = Controller ? Cast<AWindowCleanerCharacter>(Controller->GetPawn()) : nullptr;
	if (Test->TestNotNull(TEXT("PIE character"), Character))
	{
		Test->TestTrue(TEXT("Rope traversal resumes after cleaning"),
			Character->GetRopeMovementComponent()->GetCurrentRopeProgress() > 0.6f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRopeWindowPIETest, "WindowCleaner.Rope.WindowCleaning",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRopeWindowPIETest::RunTest(const FString& Parameters)
{
	FAutomationEditorCommonUtils::LoadMap(TEXT("/Game/Variant_Horror/Lvl_Horror"));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.0f));
	ADD_LATENT_AUTOMATION_COMMAND(FPlaceRopePlayerCommand(this));
	ADD_LATENT_AUTOMATION_COMMAND(FRopeInputCommand(this, EKeys::R, true));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.1f));
	ADD_LATENT_AUTOMATION_COMMAND(FRopeInputCommand(this, EKeys::R, false));
	ADD_LATENT_AUTOMATION_COMMAND(FRopeInputCommand(this, EKeys::S, true));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.5f));
	ADD_LATENT_AUTOMATION_COMMAND(FRopeInputCommand(this, EKeys::S, false));
	ADD_LATENT_AUTOMATION_COMMAND(FAimAtRopeWindowCommand(this));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.2f));
	ADD_LATENT_AUTOMATION_COMMAND(FCheckRopeWindowTraceCommand(this));
	ADD_LATENT_AUTOMATION_COMMAND(FRopeInputCommand(this, EKeys::E, true));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.1f));
	ADD_LATENT_AUTOMATION_COMMAND(FRopeInputCommand(this, EKeys::E, false));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
	ADD_LATENT_AUTOMATION_COMMAND(FCheckRopeCleaningCommand(this, true, false));
	ADD_LATENT_AUTOMATION_COMMAND(FRopeInputCommand(this, EKeys::R, true));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.1f));
	ADD_LATENT_AUTOMATION_COMMAND(FRopeInputCommand(this, EKeys::R, false));
	ADD_LATENT_AUTOMATION_COMMAND(FCheckRopeCleaningCommand(this, true, false));
	ADD_LATENT_AUTOMATION_COMMAND(FCheckRopeCleaningCommand(this, true, true));
	ADD_LATENT_AUTOMATION_COMMAND(FRopeInputCommand(this, EKeys::E, true));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.1f));
	ADD_LATENT_AUTOMATION_COMMAND(FRopeInputCommand(this, EKeys::E, false));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.3f));
	ADD_LATENT_AUTOMATION_COMMAND(FCheckRopeCleaningCommand(this, false, false));
	ADD_LATENT_AUTOMATION_COMMAND(FRopeInputCommand(this, EKeys::S, true));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.6f));
	ADD_LATENT_AUTOMATION_COMMAND(FRopeInputCommand(this, EKeys::S, false));
	ADD_LATENT_AUTOMATION_COMMAND(FCheckRopeResumedCommand(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRopePIEInteractionTest, "WindowCleaner.Rope.PIEInteraction",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRopePIEInteractionTest::RunTest(const FString& Parameters)
{
	FAutomationEditorCommonUtils::LoadMap(TEXT("/Game/Variant_Horror/Lvl_Horror"));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.0f));
	ADD_LATENT_AUTOMATION_COMMAND(FPlaceRopePlayerCommand(this));
	ADD_LATENT_AUTOMATION_COMMAND(FRopeInputCommand(this, EKeys::R, true));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.1f));
	ADD_LATENT_AUTOMATION_COMMAND(FRopeInputCommand(this, EKeys::R, false));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.2f));
	ADD_LATENT_AUTOMATION_COMMAND(FCheckRopePlayerCommand(this, true, false));
	ADD_LATENT_AUTOMATION_COMMAND(FRopeInputCommand(this, EKeys::S, true));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.6f));
	ADD_LATENT_AUTOMATION_COMMAND(FRopeInputCommand(this, EKeys::S, false));
	ADD_LATENT_AUTOMATION_COMMAND(FCheckRopePlayerCommand(this, true, true));
	ADD_LATENT_AUTOMATION_COMMAND(FRopeInputCommand(this, EKeys::R, true));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.1f));
	ADD_LATENT_AUTOMATION_COMMAND(FRopeInputCommand(this, EKeys::R, false));
	ADD_LATENT_AUTOMATION_COMMAND(FCheckRopePlayerCommand(this, false, false));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}
#endif

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRopeMovementTest, "WindowCleaner.Rope.Movement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRopeMovementTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("World"), World))
	{
		return false;
	}

	ACharacter* Character = World->SpawnActor<ACharacter>();
	ARopeAnchorPoint* Anchor = World->SpawnActor<ARopeAnchorPoint>();
	if (!TestNotNull(TEXT("Character"), Character) || !TestNotNull(TEXT("Anchor"), Anchor))
	{
		World->DestroyWorld(false);
		return false;
	}

	URopeMovementComponent* Rope = NewObject<URopeMovementComponent>(Character);
	Rope->RegisterComponent();
	Rope->AttachToRope(Anchor);
	TestTrue(TEXT("Attached at start"), Rope->IsOnRope());
	auto Tick = [&](float Seconds)
	{
		for (int32 Index = 0; Index < FMath::RoundToInt(Seconds / 0.01f); ++Index)
		{
			Rope->TickComponent(0.01f, LEVELTICK_All, nullptr);
		}
	};

	Rope->UpdateRopeProgress(-1.0f);
	Tick(0.5f);
	const float Descended = Character->GetActorLocation().Z;
	TestTrue(TEXT("S descends"), Descended < -70.0f);
	APlayerController* Controller = World->SpawnActor<APlayerController>();
	if (TestNotNull(TEXT("Controller"), Controller))
	{
		Controller->Possess(Character);
		Controller->SetIgnoreMoveInput(true);
		Tick(0.2f);
		TestTrue(TEXT("Ignored movement pauses traversal"), FMath::IsNearlyEqual(Character->GetActorLocation().Z, Descended, 0.1f));
		Controller->SetIgnoreMoveInput(false);
	}
	Rope->UpdateRopeProgress(0.0f);
	Tick(0.2f);
	TestTrue(TEXT("Release stops traversal"), FMath::IsNearlyEqual(Character->GetActorLocation().Z, Descended, 0.1f));
	Rope->UpdateRopeProgress(1.0f);
	Tick(0.2f);
	TestTrue(TEXT("W ascends"), Character->GetActorLocation().Z > Descended + 20.0f);
	Tick(2.0f);
	TestTrue(TEXT("Traversal is bounded at start"), FMath::IsNearlyZero(Rope->GetCurrentRopeProgress()));

	Rope->UpdateRopeProgress(-1.0f);
	Tick(1.0f);
	Rope->UpdateRopeProgress(0.0f);
	const float BeforeSwing = Character->GetActorLocation().Y;
	Rope->UpdateRopeSwing(1.0f);
	Tick(0.5f);
	TestTrue(TEXT("D moves the capsule sideways"), Character->GetActorLocation().Y > BeforeSwing + 1.0f);
	Rope->UpdateRopeSwing(0.0f);
	const float AngleAtRelease = Rope->GetSwingAngle();
	Tick(3.0f);
	TestTrue(TEXT("Pendulum settles after release"), FMath::Abs(Rope->GetSwingAngle()) < FMath::Abs(AngleAtRelease));
	Rope->UpdateRopeProgress(-1.0f);
	Tick(4.0f);
	TestTrue(TEXT("Traversal is bounded at end"), FMath::IsNearlyEqual(Rope->GetCurrentRopeProgress(), 1.0f));

	Rope->DetachFromRope();
	TestTrue(TEXT("Detach restores falling"), Character->GetCharacterMovement()->MovementMode == MOVE_Falling);

	AActor* Wall = World->SpawnActor<AActor>();
	UBoxComponent* WallCollision = NewObject<UBoxComponent>(Wall);
	Wall->SetRootComponent(WallCollision);
	WallCollision->SetBoxExtent(FVector(300.0f, 300.0f, 20.0f));
	WallCollision->SetCollisionProfileName(TEXT("BlockAll"));
	WallCollision->RegisterComponent();
	Wall->SetActorLocation(FVector(0.0f, 0.0f, -300.0f));
	Character->SetActorLocation(FVector::ZeroVector);
	Rope->AttachToRope(Anchor);
	Rope->UpdateRopeProgress(-1.0f);
	Tick(3.0f);
	const float BlockedHeight = Character->GetActorLocation().Z;
	TestTrue(TEXT("Capsule stops above blocking geometry"), BlockedHeight > -200.0f);
	TestTrue(TEXT("Blocked movement does not advance to the end"), Rope->GetCurrentRopeProgress() < 0.6f);
	Rope->UpdateRopeProgress(1.0f);
	Tick(0.5f);
	TestTrue(TEXT("Can move away after collision"), Character->GetActorLocation().Z > BlockedHeight + 20.0f);
	Rope->DetachFromRope();

	Character->SetActorLocation(FVector(0.0f, 0.0f, -500.0f));
	Rope->AttachToRope(Anchor);
	TestFalse(TEXT("Cannot attach through blocking geometry"), Rope->IsOnRope());
	TestTrue(TEXT("Blocked attachment does not move the character"),
		Character->GetActorLocation().Equals(FVector(0.0f, 0.0f, -500.0f), 0.1f));

	World->DestroyWorld(false);
	return true;
}

#endif
