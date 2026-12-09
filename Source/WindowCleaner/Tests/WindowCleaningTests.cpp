#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/CameraComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "SprayTool.h"
#include "Variant_Horror/HorrorCharacter.h"
#include "Window.h"
#include "WiperTool.h"

#if WITH_EDITOR
#include "Editor.h"
#include "Engine/SceneCapture2D.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FPrepareWindowInteractionCommand, FAutomationTestBase*, Test);

bool FPrepareWindowInteractionCommand::Update()
{
	UWorld* World = GEditor ? GEditor->PlayWorld : nullptr;
	APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	AHorrorCharacter* Character = Controller ? Cast<AHorrorCharacter>(Controller->GetPawn()) : nullptr;
	if (Test->TestNotNull(TEXT("PIE character"), Character))
	{
		Character->GetCharacterMovement()->DisableMovement();
		Character->SetActorLocation(FVector(100000.0, 100000.0, 100000.0));
		Controller->SetControlRotation(FRotator::ZeroRotator);
		const FVector CameraLocation = Character->GetFirstPersonCameraComponent()->GetComponentLocation();
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Test->TestNotNull(TEXT("PIE interaction window"),
			World->SpawnActor<AWindow>(AWindow::StaticClass(), CameraLocation + FVector(150.0, 0.0, 0.0),
				FRotator::ZeroRotator, SpawnParameters));
	}
	return true;
}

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

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FCheckWiperAngleCommand, FAutomationTestBase*, Test, float, Angle);

bool FCheckWiperAngleCommand::Update()
{
	UWorld* World = GEditor ? GEditor->PlayWorld : nullptr;
	APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	AHorrorCharacter* Character = Controller ? Cast<AHorrorCharacter>(Controller->GetPawn()) : nullptr;
	AWiperTool* Wiper = Character ? Character->GetWiperTool() : nullptr;
	if (Test->TestNotNull(TEXT("PIE wiper"), Wiper))
	{
		Test->TestTrue(TEXT("Mouse wheel changes wiper angle"), FMath::IsNearlyEqual(Wiper->GetWiperRotationAngle(), Angle));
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
	ADD_LATENT_AUTOMATION_COMMAND(FPrepareWindowInteractionCommand(this));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.3f));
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
	ADD_LATENT_AUTOMATION_COMMAND(FWindowInteractionInputCommand(this, EKeys::MouseScrollUp, true));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.1f));
	ADD_LATENT_AUTOMATION_COMMAND(FWindowInteractionInputCommand(this, EKeys::MouseScrollUp, false));
	ADD_LATENT_AUTOMATION_COMMAND(FCheckWiperAngleCommand(this, 5.0f));
	ADD_LATENT_AUTOMATION_COMMAND(FWindowInteractionInputCommand(this, EKeys::MouseScrollDown, true));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.1f));
	ADD_LATENT_AUTOMATION_COMMAND(FWindowInteractionInputCommand(this, EKeys::MouseScrollDown, false));
	ADD_LATENT_AUTOMATION_COMMAND(FCheckWiperAngleCommand(this, 0.0f));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

struct FWindowMaskRenderState
{
	TWeakObjectPtr<AWindow> Window;
	TWeakObjectPtr<ASceneCapture2D> CaptureActor;
	TArray<FColor> Before;
	int32 Stage = 0;
};

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FPrepareMaskRenderCommand, FAutomationTestBase*, Test, TSharedPtr<FWindowMaskRenderState>, State);

bool FPrepareMaskRenderCommand::Update()
{
	UWorld* World = GEditor ? GEditor->PlayWorld : nullptr;
	if (!Test->TestNotNull(TEXT("PIE world"), World))
	{
		return true;
	}
	UClass* WindowClass = LoadClass<AWindow>(nullptr, TEXT("/Game/Blueprints/BP_Window.BP_Window_C"));
	AWindow* Window = WindowClass
		? World->SpawnActor<AWindow>(WindowClass, FVector(100000.0, 100000.0, 100000.0), FRotator::ZeroRotator)
		: nullptr;
	ASceneCapture2D* CaptureActor = World->SpawnActor<ASceneCapture2D>();
	UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(CaptureActor);
	if (Test->TestNotNull(TEXT("Window"), Window) && Test->TestNotNull(TEXT("Capture actor"), CaptureActor)
		&& Test->TestNotNull(TEXT("Render target"), Target))
	{
		State->Window = Window;
		State->CaptureActor = CaptureActor;
		Target->RenderTargetFormat = RTF_RGBA8;
		Target->InitAutoFormat(128, 128);
		Target->UpdateResourceImmediate(true);
		USceneCaptureComponent2D* Capture = CaptureActor->GetCaptureComponent2D();
		Capture->TextureTarget = Target;
		Capture->CaptureSource = SCS_FinalColorLDR;
		Capture->FOVAngle = 60.0f;
		Capture->bCaptureEveryFrame = false;
		Capture->bCaptureOnMovement = false;
		Capture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
		Capture->ShowOnlyActors.Add(Window);
		Capture->SetWorldLocationAndRotation(Window->CleaningCamera->GetComponentLocation(), Window->CleaningCamera->GetComponentRotation());
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FCheckMaskRenderCommand, FAutomationTestBase*, Test, TSharedPtr<FWindowMaskRenderState>, State);

bool FCheckMaskRenderCommand::Update()
{
	AWindow* Window = State->Window.Get();
	ASceneCapture2D* Actor = State->CaptureActor.Get();
	if (!Test->TestNotNull(TEXT("Window"), Window) || !Test->TestNotNull(TEXT("Capture actor"), Actor))
	{
		return true;
	}
	USceneCaptureComponent2D* Capture = Actor->GetCaptureComponent2D();
	Capture->CaptureScene();
	TArray<FColor> Pixels;
	const bool bRead = Capture->TextureTarget->GameThread_GetRenderTargetResource()->ReadPixels(Pixels);
	if (!Test->TestTrue(TEXT("Read render target"), bRead) || !Test->TestEqual(TEXT("Capture size"), Pixels.Num(), 128 * 128))
	{
		return true;
	}
	if (State->Stage == 0)
	{
		State->Before = MoveTemp(Pixels);
		Window->ApplyBrush(FVector2D(20.0, 10.0), FVector2D(20.0, 10.0), true);
	}
	else if (State->Stage == 1)
	{
		const FColor Previous = State->Before[58 * 128 + 76];
		const FColor Sprayed = Pixels[58 * 128 + 76];
		const FColor Untouched = Pixels[70 * 128 + 52];
		Test->TestTrue(TEXT("Spray appears at the cursor"), Sprayed.G > Previous.G + 30);
		Test->TestTrue(TEXT("Opposite side remains dirty"), Untouched.G < Sprayed.G - 30);
		for (int32 Row = 0; Row < 16; ++Row)
		{
			const double Height = -49.0 + Row * 98.0 / 15.0;
			Window->ApplyBrush(FVector2D(-49.0, Height), FVector2D(49.0, Height), true);
		}
		Test->TestTrue(TEXT("Soaping completed"), Window->GetCleaningPhase() == EWindowCleaningPhase::Wiping);
	}
	else if (State->Stage == 2)
	{
		State->Before = MoveTemp(Pixels);
		Window->ApplyBrush(FVector2D(20.0, 10.0), FVector2D(20.0, 10.0), false);
	}
	else
	{
		const FColor BeforeWipe = State->Before[58 * 128 + 76];
		const FColor AfterWipe = Pixels[58 * 128 + 76];
		const FColor Untouched = Pixels[70 * 128 + 52];
		Test->TestTrue(TEXT("Wiper removes soap at the cursor"), BeforeWipe.G > AfterWipe.G + 30);
		Test->TestTrue(TEXT("Soap remains away from the wiper"), Untouched.G > AfterWipe.G + 30);
	}
	++State->Stage;
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWindowMaskRenderTest, "WindowCleaner.Gameplay.MaskRendering",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter | EAutomationTestFlags::NonNullRHI)

bool FWindowMaskRenderTest::RunTest(const FString& Parameters)
{
	FAutomationEditorCommonUtils::LoadMap(TEXT("/Game/Variant_Horror/Lvl_Horror"));
	const TSharedPtr<FWindowMaskRenderState> State = MakeShared<FWindowMaskRenderState>();
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.0f));
	ADD_LATENT_AUTOMATION_COMMAND(FPrepareMaskRenderCommand(this, State));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
	ADD_LATENT_AUTOMATION_COMMAND(FCheckMaskRenderCommand(this, State));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
	ADD_LATENT_AUTOMATION_COMMAND(FCheckMaskRenderCommand(this, State));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
	ADD_LATENT_AUTOMATION_COMMAND(FCheckMaskRenderCommand(this, State));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
	ADD_LATENT_AUTOMATION_COMMAND(FCheckMaskRenderCommand(this, State));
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
			TestFalse(TEXT("Tool remains visible before the first projected position"), Spray->IsHidden());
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
			AWindow* StrokeReference = World->SpawnActor<AWindow>();
			if (TestNotNull(TEXT("Reference window for continuous strokes"), StrokeReference))
			{
				StrokeReference->DispatchBeginPlay();
				StrokeReference->ApplyBrush(Point, Point, true, Spray->BrushRadiusMultiplier);
			}
			const FVector OutsideHit = Surface.TransformPosition(FVector(0.0, 80.0, 0.0));
			Character->UpdateWindowToolAtRay(OutsideHit + TowardCamera * 100.0, Direction);
			TestFalse(TEXT("Tool remains visible outside the window"), Spray->IsHidden());
			TestTrue(TEXT("Tool follows the cursor outside the window"),
				ContactPoint(Spray).Equals(OutsideHit + TowardCamera * Spray->WindowSurfaceDistance, 0.01));
			if (StrokeReference)
			{
				StrokeReference->ApplyBrush(Point, FVector2D(80.0, 0.0), true, Spray->BrushRadiusMultiplier);
				TestEqual(TEXT("Fast exit paints continuously to the edge"),
					Window->GetCleaningProgress(), StrokeReference->GetCleaningProgress());
			}
			const int32 EdgePixel = FMath::FloorToInt(((-8.0 + 50.0) / 100.0) * 512) * 512
				+ FMath::FloorToInt(((49.0 + 50.0) / 100.0) * 512);
			TestTrue(TEXT("Fast exit soaps the visible edge"),
				Window->SurfaceMaskPixels[EdgePixel].R == 0 && Window->SurfaceMaskPixels[EdgePixel].G == 255);
			TestTrue(TEXT("Leaving the window preserves the brush stroke"), Character->bHasPreviousBrushPoint);

			const float ProgressOutside = Window->GetCleaningProgress();
			const FVector FarOutsideHit = Surface.TransformPosition(FVector(0.0, 120.0, 0.0));
			Character->UpdateWindowToolAtRay(FarOutsideHit + TowardCamera * 100.0, Direction);
			TestEqual(TEXT("Movement entirely away from the surface does not soap"), Window->GetCleaningProgress(), ProgressOutside);
			const FVector OppositeOutsideHit = Surface.TransformPosition(FVector(0.0, -80.0, 0.0));
			Character->UpdateWindowToolAtRay(OppositeOutsideHit + TowardCamera * 100.0, Direction);
			if (StrokeReference)
			{
				StrokeReference->ApplyBrush(FVector2D(120.0, 0.0), FVector2D(-80.0, 0.0), true, Spray->BrushRadiusMultiplier);
				TestEqual(TEXT("Fast movement across the window paints between outside samples"),
					Window->GetCleaningProgress(), StrokeReference->GetCleaningProgress());
			}
			const FVector ReentryHit = Surface.TransformPosition(FVector(0.0, -20.0, -15.0));
			Character->UpdateWindowToolAtRay(ReentryHit + TowardCamera * 100.0, Direction);
			if (StrokeReference)
			{
				StrokeReference->ApplyBrush(FVector2D(-80.0, 0.0), FVector2D(-20.0, -15.0), true, Spray->BrushRadiusMultiplier);
				TestEqual(TEXT("Fast reentry paints continuously from the edge"),
					Window->GetCleaningProgress(), StrokeReference->GetCleaningProgress());
			}
			Character->UpdateWindowToolAtRay(ReentryHit + TowardCamera * 100.0, TowardCamera);
			TestFalse(TEXT("An invalid ray does not hide the tool"), Spray->IsHidden());
			TestFalse(TEXT("An invalid ray ends the brush stroke"), Character->bHasPreviousBrushPoint);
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
			Character->OnWiperRotateUp();
			Character->UpdateWindowToolAtRay(Hit + TowardCamera * 100.0, Direction);
			const FQuat Rotated = Window->CleaningCamera->GetComponentQuat()
				* FQuat(FVector::ForwardVector, FMath::DegreesToRadians(5.0f))
				* Wiper->WindowRotation.Quaternion();
			TestTrue(TEXT("Wiper rotates with the scroll input"), Wiper->GetActorQuat().Equals(Rotated, 0.001));
			TestTrue(TEXT("Rotated wiper stays anchored at the cursor"),
				ContactPoint(Wiper).Equals(Hit + TowardCamera * Wiper->WindowSurfaceDistance, 0.01));
			Character->OnWiperRotateDown();
			TestTrue(TEXT("Reverse scroll restores the angle"), FMath::IsNearlyZero(Wiper->GetWiperRotationAngle()));
			const FVector NextHit = Surface.TransformPosition(FVector(0.0, -25.0, 10.0));
			Character->UpdateWindowToolAtRay(NextHit + TowardCamera * 100.0, Direction);
			TestTrue(TEXT("Wiper follows movement to another point"),
				ContactPoint(Wiper).Equals(NextHit + TowardCamera * Wiper->WindowSurfaceDistance, 0.01));
			Character->UpdateWindowToolAtRay(OutsideHit + TowardCamera * 100.0, Direction);
			TestTrue(TEXT("Wiper remains visible and follows the cursor outside"),
				!Wiper->IsHidden() && ContactPoint(Wiper).Equals(OutsideHit + TowardCamera * Wiper->WindowSurfaceDistance, 0.01));
			Window->ApplyBrush(FVector2D::ZeroVector, FVector2D::ZeroVector, true, 10.0f);
			TestTrue(TEXT("Window is soaped before fast wiping"), Window->GetCleaningPhase() == EWindowCleaningPhase::Wiping);
			Character->bToolHeld = true;
			const FVector AboveHit = Surface.TransformPosition(FVector(0.0, 20.0, -80.0));
			const FVector BelowHit = Surface.TransformPosition(FVector(0.0, 20.0, 80.0));
			Character->UpdateWindowToolAtRay(AboveHit + TowardCamera * 100.0, Direction);
			Character->UpdateWindowToolAtRay(BelowHit + TowardCamera * 100.0, Direction);
			TestTrue(TEXT("Fast wipe between outside samples reaches the whole surface height"),
				Window->GetCleaningProgress() > 0.15f);
			const int32 TopWipedPixel = 1 * 512 + FMath::FloorToInt((20.0 + 50.0) / 100.0 * 512);
			const int32 BottomWipedPixel = 510 * 512 + FMath::FloorToInt((20.0 + 50.0) / 100.0 * 512);
			TestTrue(TEXT("Fast wipe clears soap at both edges"),
				Window->SurfaceMaskPixels[TopWipedPixel].G == 0 && Window->SurfaceMaskPixels[BottomWipedPixel].G == 0);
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
		TestTrue(TEXT("High-resolution cleaning mask is initialized"),
			Window->SurfaceMask && Window->SurfaceMaskPixels.Num() == 512 * 512);
		TestTrue(TEXT("The untouched surface starts covered in dirt"),
			Window->SurfaceMaskPixels[256 * 512 + 256].R == 255 && Window->SurfaceMaskPixels[256 * 512 + 256].G == 0);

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
		TestTrue(TEXT("Base brush covers a precise partial area"),
			Window->GetCleaningProgress() > 0.0f && Window->GetCleaningProgress() < 0.1f);
		TestTrue(TEXT("Brush edge is antialiased"), Window->SurfaceMaskPixels.ContainsByPredicate(
			[](const FColor& Pixel) { return Pixel.R > 0 && Pixel.G > 0; }));
		TestTrue(TEXT("Brush center is fully soaped"),
			Window->SurfaceMaskPixels[256 * 512 + 256].R == 0 && Window->SurfaceMaskPixels[256 * 512 + 256].G == 255);
		AWindow* WideWindow = World->SpawnActor<AWindow>(AWindow::StaticClass(), FVector(500.0, 0.0, 0.0), FRotator::ZeroRotator);
		if (TestNotNull(TEXT("Window for wider brush"), WideWindow))
		{
			WideWindow->DispatchBeginPlay();
			WideWindow->ApplyBrush(FVector2D::ZeroVector, FVector2D::ZeroVector, true, 2.0f);
			TestTrue(TEXT("Double radius covers substantially more area"),
				WideWindow->GetCleaningProgress() > Window->GetCleaningProgress() * 2.5f);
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
		TestTrue(TEXT("Wiper removes a precise partial area"),
			Window->GetCleaningProgress() > 0.0f && Window->GetCleaningProgress() < 0.1f);
		TestTrue(TEXT("Wiper edge is antialiased"), Window->SurfaceMaskPixels.ContainsByPredicate(
			[](const FColor& Pixel) { return Pixel.G > 0 && Pixel.G < 255; }));
		TestEqual(TEXT("Wiper clears the stroke center"),
			static_cast<int32>(Window->SurfaceMaskPixels[256 * 512 + 256].G), 0);

		auto MaskSoapAt = [Window](double X, double Y)
		{
			const int32 Column = FMath::FloorToInt((X + 50.0) / 100.0 * 512);
			const int32 Row = FMath::FloorToInt((Y + 50.0) / 100.0 * 512);
			return Window->SurfaceMaskPixels[Row * 512 + Column].G;
		};
		TestTrue(TEXT("Stationary blade clears along its length"), MaskSoapAt(8.0, 0.0) < 10);
		TestTrue(TEXT("Stationary blade does not clear a circle"), MaskSoapAt(0.0, 5.0) > 240);
		Window->ApplyBrush(FVector2D(-25.0, -25.0), FVector2D(-5.0, -25.0), false, 1.0f, 45.0f);
		TestTrue(TEXT("Angled blade sweeps its parallelogram"), MaskSoapAt(-15.0, -19.0) < 10);
		TestTrue(TEXT("Area outside the angled sweep remains soaped"), MaskSoapAt(-25.0, -19.0) > 240);
		Window->ApplyBrush(FVector2D(25.0, -25.0), FVector2D(25.0, -25.0), false, 1.0f, 90.0f);
		TestTrue(TEXT("Rotated blade clears vertically"), MaskSoapAt(25.0, -17.0) < 10);
		TestTrue(TEXT("Rotated blade does not clear horizontally"), MaskSoapAt(30.0, -25.0) > 240);
		Window->ApplyBrush(FVector2D(0.0, 30.0), FVector2D(0.0, 30.0), false, 1.0f, 0.0f, false);
		TestTrue(TEXT("Simple wiper clears a round area"), MaskSoapAt(0.0, 35.0) < 10 && MaskSoapAt(5.0, 30.0) < 10);

		for (int32 Column = 0; Column < 16; ++Column)
		{
			const double X = -49.0 + Column * 98.0 / 15.0;
			Window->ApplyBrush(FVector2D(X, -50.0), FVector2D(X, 50.0), false);
		}
		TestTrue(TEXT("Wiping reaches completion"), Window->GetCleaningPhase() == EWindowCleaningPhase::Complete);
		TestEqual(TEXT("Completed progress"), Window->GetCleaningProgress(), 1.0f);
		Window->EndCleaning(Character);
	}

	AWindow* ThresholdWindow = World->SpawnActor<AWindow>();
	if (TestNotNull(TEXT("Window for phase thresholds"), ThresholdWindow))
	{
		ThresholdWindow->DispatchBeginPlay();
		const int32 CellCount = ThresholdWindow->Cells.Num();
		const int32 RemainingCells = CellCount - FMath::CeilToInt(CellCount * ThresholdWindow->CompletionThreshold) + 1;
		ThresholdWindow->Cells.Init(AWindow::ECellState::Soaped, CellCount);
		for (int32 Index = 0; Index < RemainingCells; ++Index)
		{
			ThresholdWindow->Cells[Index] = AWindow::ECellState::Dirty;
		}
		ThresholdWindow->SoapedCount = CellCount - RemainingCells;
		TestTrue(TEXT("Soaping begins below threshold"), ThresholdWindow->GetCleaningProgress() < ThresholdWindow->CompletionThreshold);
		ThresholdWindow->ApplyBrush(FVector2D(-49.0, -49.0), FVector2D(-49.0, -49.0), true);
		TestTrue(TEXT("Soaping threshold starts wiping"), ThresholdWindow->GetCleaningPhase() == EWindowCleaningPhase::Wiping);
		TestTrue(TEXT("Soaping transition normalizes every cell"), !ThresholdWindow->Cells.ContainsByPredicate(
			[](AWindow::ECellState Cell) { return Cell != AWindow::ECellState::Soaped; }));
		TestTrue(TEXT("Soaping transition removes all dirt and fills soap mask"), !ThresholdWindow->SurfaceMaskPixels.ContainsByPredicate(
			[](const FColor& Pixel) { return Pixel.R != 0 || Pixel.G != 255; }));
		TestEqual(TEXT("Wiping begins at zero progress after threshold"), ThresholdWindow->GetCleaningProgress(), 0.0f);

		ThresholdWindow->Cells.Init(AWindow::ECellState::Clean, CellCount);
		for (int32 Index = CellCount - RemainingCells; Index < CellCount; ++Index)
		{
			ThresholdWindow->Cells[Index] = AWindow::ECellState::Soaped;
		}
		ThresholdWindow->CleanCount = CellCount - RemainingCells;
		TestTrue(TEXT("Wiping begins below threshold"), ThresholdWindow->GetCleaningProgress() < ThresholdWindow->CompletionThreshold);
		ThresholdWindow->ApplyBrush(FVector2D(49.0, 49.0), FVector2D(49.0, 49.0), false);
		TestTrue(TEXT("Wiping threshold completes window"), ThresholdWindow->GetCleaningPhase() == EWindowCleaningPhase::Complete);
		TestTrue(TEXT("Wiping transition normalizes every cell"), !ThresholdWindow->Cells.ContainsByPredicate(
			[](AWindow::ECellState Cell) { return Cell != AWindow::ECellState::Clean; }));
		TestTrue(TEXT("Completed window has no dirt or soap anywhere"), !ThresholdWindow->SurfaceMaskPixels.ContainsByPredicate(
			[](const FColor& Pixel) { return Pixel.R != 0 || Pixel.G != 0; }));
		TestEqual(TEXT("Completed threshold progress"), ThresholdWindow->GetCleaningProgress(), 1.0f);
	}

	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

#endif
