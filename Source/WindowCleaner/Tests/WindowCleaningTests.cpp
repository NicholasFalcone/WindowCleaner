#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "SprayTool.h"
#include "Variant_Horror/HorrorCharacter.h"
#include "Window.h"
#include "WiperTool.h"

#if WITH_EDITOR
#include "Editor.h"
#include "GameFramework/PlayerController.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

DEFINE_LATENT_AUTOMATION_COMMAND_THREE_PARAMETER(FWindowInteractionInputCommand,
	FAutomationTestBase*, Test, FKey, Key, bool, bPressed);

bool FWindowInteractionInputCommand::Update()
{
	UWorld* World = GEditor ? GEditor->PlayWorld : nullptr;
	APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	if (Test->TestNotNull(TEXT("Local PIE player controller"), Controller))
	{
		Controller->InputKey(FInputKeyEventArgs::CreateSimulated(
			Key, bPressed ? IE_Pressed : IE_Released, bPressed ? 1.0f : 0.0f));
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FCheckWindowInteractionCommand,
	FAutomationTestBase*, Test, bool, bCleaning);

bool FCheckWindowInteractionCommand::Update()
{
	UWorld* World = GEditor ? GEditor->PlayWorld : nullptr;
	APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	AHorrorCharacter* Character = Controller ? Cast<AHorrorCharacter>(Controller->GetPawn()) : nullptr;
	if (Test->TestNotNull(TEXT("PIE Horror character"), Character))
	{
		Test->TestEqual(TEXT("E toggles window cleaning"), Character->IsCleaningWindow(), bCleaning);
		Test->TestEqual(TEXT("Mouse cursor matches cleaning mode"), Controller->bShowMouseCursor, bCleaning);
		Test->TestEqual(TEXT("Move input matches cleaning mode"), Controller->IsMoveInputIgnored(), bCleaning);
		Test->TestEqual(TEXT("Look input matches cleaning mode"), Controller->IsLookInputIgnored(), bCleaning);
		Test->TestEqual(TEXT("Player body hidden while cleaning"), Character->GetMesh()->bHiddenInGame, bCleaning);
		Test->TestEqual(TEXT("Player arms hidden while cleaning"), Character->GetFirstPersonMesh()->bHiddenInGame, bCleaning);
		if (bCleaning)
		{
			Test->TestNotNull(TEXT("Window is the camera target"), Cast<AWindow>(Controller->GetViewTarget()));
		}
		else
		{
			Test->TestTrue(TEXT("Player camera is restored"), Controller->GetViewTarget() == Character);
		}
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FCheckWiperSelectedCommand, FAutomationTestBase*, Test);

bool FCheckWiperSelectedCommand::Update()
{
	UWorld* World = GEditor ? GEditor->PlayWorld : nullptr;
	APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	AHorrorCharacter* Character = Controller ? Cast<AHorrorCharacter>(Controller->GetPawn()) : nullptr;
	if (Test->TestNotNull(TEXT("PIE Horror character"), Character))
	{
		Test->TestTrue(TEXT("Wiper is selected"), Character->GetSelectedTool() == Character->GetWiperTool());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWindowPIEInteractionTest, "WindowCleaner.Gameplay.PIEInteraction",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWindowPIEInteractionTest::RunTest(const FString& Parameters)
{
	FAutomationEditorCommonUtils::LoadMap(TEXT("/Game/Variant_Horror/Lvl_Horror"));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.0f));
	ADD_LATENT_AUTOMATION_COMMAND(FWindowInteractionInputCommand(this, EKeys::E, true));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.1f));
	ADD_LATENT_AUTOMATION_COMMAND(FWindowInteractionInputCommand(this, EKeys::E, false));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.3f));
	ADD_LATENT_AUTOMATION_COMMAND(FCheckWindowInteractionCommand(this, true));
	ADD_LATENT_AUTOMATION_COMMAND(FWindowInteractionInputCommand(this, EKeys::E, true));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.1f));
	ADD_LATENT_AUTOMATION_COMMAND(FWindowInteractionInputCommand(this, EKeys::E, false));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.3f));
	ADD_LATENT_AUTOMATION_COMMAND(FCheckWindowInteractionCommand(this, false));
	ADD_LATENT_AUTOMATION_COMMAND(FWindowInteractionInputCommand(this, EKeys::Two, true));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.1f));
	ADD_LATENT_AUTOMATION_COMMAND(FWindowInteractionInputCommand(this, EKeys::Two, false));
	ADD_LATENT_AUTOMATION_COMMAND(FCheckWiperSelectedCommand(this));
	ADD_LATENT_AUTOMATION_COMMAND(FWindowInteractionInputCommand(this, EKeys::E, true));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.1f));
	ADD_LATENT_AUTOMATION_COMMAND(FWindowInteractionInputCommand(this, EKeys::E, false));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.3f));
	ADD_LATENT_AUTOMATION_COMMAND(FCheckWindowInteractionCommand(this, true));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWindowToolPositionTest, "WindowCleaner.Gameplay.ToolPosition",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWindowToolPositionTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("Test world"), World))
	{
		return false;
	}
	FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
	Context.SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL());

	AWindow* Window = World->SpawnActor<AWindow>(AWindow::StaticClass(),
		FVector(300.0, 100.0, 200.0), FRotator(0.0, 40.0, 0.0));
	UClass* CharacterClass = LoadClass<AHorrorCharacter>(nullptr,
		TEXT("/Game/Variant_Horror/Blueprints/BP_HorrorCharacter.BP_HorrorCharacter_C"));
	AHorrorCharacter* Character = CharacterClass ? World->SpawnActor<AHorrorCharacter>(CharacterClass) : nullptr;
	if (TestNotNull(TEXT("Window"), Window) && TestNotNull(TEXT("Character"), Character))
	{
		Window->DispatchBeginPlay();
		Character->DispatchBeginPlay();
		ASprayTool* Spray = Character->GetSprayTool();
		AWiperTool* Wiper = Character->GetWiperTool();
		if (TestNotNull(TEXT("Spray"), Spray) && TestNotNull(TEXT("Wiper"), Wiper))
		{
			Window->SetActorScale3D(FVector(1.0, 1.5, 0.75));
			const FTransform Surface = Window->CleaningSurface->GetComponentTransform();
			const FVector TowardCamera = Surface.TransformVector(FVector(-1.0, 0.0, 0.0)).GetSafeNormal();
			const FVector Direction = -TowardCamera;
			const FVector2D Point(20.0, -15.0);
			const FVector Hit = Surface.TransformPosition(FVector(0.0, Point.X, Point.Y));
			const FTransform SprayOriginalWorld = Spray->GetActorTransform();
			Character->ActiveWindow = Window;
			Character->BeginWindowToolPositioning();
			Character->UpdateWindowToolAtRay(Hit + TowardCamera * 100.0, Direction);

			auto ContactPoint = [](const AATool* Tool)
			{
				return Tool->GetActorTransform().TransformPosition(Tool->WindowContactPoint);
			};
			TestTrue(TEXT("Spray follows the cursor with its offset"),
				ContactPoint(Spray).Equals(Hit + TowardCamera * Spray->WindowSurfaceDistance, 0.01));
			TestTrue(TEXT("Spray is visible on the window"), !Spray->IsHidden());
			TestEqual(TEXT("Moving without pressing does not soap"), Window->GetCleaningProgress(), 0.0f);

			Character->bToolHeld = true;
			Character->UpdateWindowToolAtRay(Hit + TowardCamera * 100.0, Direction);
			TestTrue(TEXT("Using spray still soaps"), Window->GetCleaningProgress() > 0.0f);
			AWindow* ReferenceWindow = World->SpawnActor<AWindow>(AWindow::StaticClass(), FVector(-500.0, 0.0, 0.0), FRotator::ZeroRotator);
			if (TestNotNull(TEXT("Reference window"), ReferenceWindow))
			{
				ReferenceWindow->DispatchBeginPlay();
				ReferenceWindow->ApplyBrush(Point, Point, true);
				TestTrue(TEXT("Selected spray covers more than the base radius"),
					Window->GetCleaningProgress() > ReferenceWindow->GetCleaningProgress() * 2.5f);
			}
			Character->UpdateWindowToolAtRay(Surface.TransformPosition(FVector(-100.0, 80.0, 0.0)), Direction);
			TestTrue(TEXT("Tool is hidden outside the window"), Spray->IsHidden());
			TestFalse(TEXT("Leaving the window ends the brush stroke"), Character->bHasPreviousBrushPoint);
			Character->ReleaseSelectedTool();

			Character->SelectWiperTool();
			TestTrue(TEXT("Switching restores the old tool attachment transform"),
				Spray->GetActorTransform().Equals(SprayOriginalWorld, 0.01));
			const FTransform WiperOriginal = Character->PreviousToolRelativeTransform;
			Character->UpdateWindowToolAtRay(Hit + TowardCamera * 100.0, Direction);
			TestTrue(TEXT("Wiper contact follows the cursor close to the window"),
				ContactPoint(Wiper).Equals(Hit + TowardCamera * Wiper->WindowSurfaceDistance, 0.01));
			TestTrue(TEXT("Spray is farther from the surface than wiper"),
				Spray->WindowSurfaceDistance > Wiper->WindowSurfaceDistance);
			TestTrue(TEXT("Wiper is visible on the window"), !Wiper->IsHidden());
			TestTrue(TEXT("Wiper is oriented relative to the window camera"),
				Wiper->GetActorQuat().Equals(Window->CleaningCamera->GetComponentQuat() * Wiper->WindowRotation.Quaternion(), 0.001));
			const FVector NextHit = Surface.TransformPosition(FVector(0.0, -25.0, 10.0));
			Character->UpdateWindowToolAtRay(NextHit + TowardCamera * 100.0, Direction);
			TestTrue(TEXT("Wiper follows movement to another point"),
				ContactPoint(Wiper).Equals(NextHit + TowardCamera * Wiper->WindowSurfaceDistance, 0.01));
			Character->ExitWindowCleaning();
			TestTrue(TEXT("Exiting restores the equipped tool transform"),
				Wiper->GetRootComponent()->GetRelativeTransform().Equals(WiperOriginal, 0.01));
			TestFalse(TEXT("Exiting restores visibility"), Wiper->IsHidden());
		}
	}
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWindowCleaningTest, "WindowCleaner.Gameplay.Window",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWindowCleaningTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("Test world"), World))
	{
		return false;
	}
	FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
	Context.SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL());

	AWindow* Window = World->SpawnActor<AWindow>();
	UClass* CharacterClass = LoadClass<AHorrorCharacter>(nullptr,
		TEXT("/Game/Variant_Horror/Blueprints/BP_HorrorCharacter.BP_HorrorCharacter_C"));
	AHorrorCharacter* Character = CharacterClass ? World->SpawnActor<AHorrorCharacter>(CharacterClass) : nullptr;
	if (TestNotNull(TEXT("Window"), Window) && TestNotNull(TEXT("Character"), Character))
	{
		Window->DispatchBeginPlay();
		TestTrue(TEXT("Window starts dirty"), Window->GetCleaningPhase() == EWindowCleaningPhase::Soaping);
		TestEqual(TEXT("Initial progress"), Window->GetCleaningProgress(), 0.0f);

		FVector2D Point;
		TestTrue(TEXT("Camera-facing ray hits the surface"), Window->ProjectRayToSurface(
			FVector(-200.0, 0.0, 0.0), FVector::ForwardVector, Point));
		TestTrue(TEXT("Ray hits center"), Point.IsNearlyZero());
		TestFalse(TEXT("Ray outside the surface is rejected"), Window->ProjectRayToSurface(
			FVector(-200.0, 60.0, 0.0), FVector::ForwardVector, Point));
		TestFalse(TEXT("Ray behind the surface is rejected"), Window->ProjectRayToSurface(
			FVector(-200.0, 0.0, 0.0), -FVector::ForwardVector, Point));

		TestTrue(TEXT("First player can begin cleaning"), Window->BeginCleaning(Character));
		TestFalse(TEXT("A second session cannot start on the same window"), Window->BeginCleaning(Character));
		Window->ApplyBrush(FVector2D::ZeroVector, FVector2D::ZeroVector, false);
		TestEqual(TEXT("Wiper cannot clean before soaping"), Window->GetCleaningProgress(), 0.0f);
		Window->ApplyBrush(FVector2D::ZeroVector, FVector2D::ZeroVector, true);
		TestEqual(TEXT("Base radius covers 12 cells"), Window->GetCleaningProgress(), 12.0f / 256.0f);
		AWindow* WideWindow = World->SpawnActor<AWindow>(AWindow::StaticClass(), FVector(500.0, 0.0, 0.0), FRotator::ZeroRotator);
		if (TestNotNull(TEXT("Window for wider brush"), WideWindow))
		{
			WideWindow->DispatchBeginPlay();
			WideWindow->ApplyBrush(FVector2D::ZeroVector, FVector2D::ZeroVector, true, 2.0f);
			TestEqual(TEXT("Double radius covers 52 cells"), WideWindow->GetCleaningProgress(), 52.0f / 256.0f);
		}
		const float PartialProgress = Window->GetCleaningProgress();
		Window->EndCleaning(Character);
		TestTrue(TEXT("Player can resume"), Window->BeginCleaning(Character));
		TestEqual(TEXT("Progress survives exit and return"), Window->GetCleaningProgress(), PartialProgress);

		for (int32 Row = 0; Row < 16; ++Row)
		{
			const double Height = -49.0 + Row * 98.0 / 15.0;
			Window->ApplyBrush(FVector2D(-49.0, Height), FVector2D(49.0, Height), true);
		}
		TestTrue(TEXT("Full soap coverage starts wiping phase"), Window->GetCleaningPhase() == EWindowCleaningPhase::Wiping);
		TestEqual(TEXT("Wiping starts at zero progress"), Window->GetCleaningProgress(), 0.0f);
		Window->ApplyBrush(FVector2D::ZeroVector, FVector2D::ZeroVector, true);
		TestEqual(TEXT("Spray cannot clean"), Window->GetCleaningProgress(), 0.0f);
		Window->ApplyBrush(FVector2D::ZeroVector, FVector2D::ZeroVector, false);
		TestEqual(TEXT("Base wiper radius still covers 12 cells"), Window->GetCleaningProgress(), 12.0f / 256.0f);

		for (int32 Row = 0; Row < 16; ++Row)
		{
			const double Height = -49.0 + Row * 98.0 / 15.0;
			Window->ApplyBrush(FVector2D(-49.0, Height), FVector2D(49.0, Height), false);
		}
		TestTrue(TEXT("Complete only after all cells are wiped"), Window->GetCleaningPhase() == EWindowCleaningPhase::Complete);
		TestEqual(TEXT("Completed progress"), Window->GetCleaningProgress(), 1.0f);
		Window->EndCleaning(Character);
	}

	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

#endif
