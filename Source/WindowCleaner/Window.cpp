#include "Window.h"

#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture2D.h"
#include "UObject/ConstructorHelpers.h"
#include "Variant_Horror/HorrorCharacter.h"
#include "Materials/WindowCleaningTextures.h"
#include "WindowCleaner.h"

AWindow::AWindow()
{
	CleaningSurface = CreateDefaultSubobject<USceneComponent>(TEXT("CleaningSurface"));
	CleaningSurface->SetupAttachment(RootComponent);

	InteractionSurface = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionSurface"));
	InteractionSurface->SetupAttachment(CleaningSurface);
	InteractionSurface->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionSurface->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionSurface->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	CleaningCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("CleaningCamera"));
	CleaningCamera->SetupAttachment(CleaningSurface);
	CleaningCamera->SetFieldOfView(60.0f);

	SurfaceOverlay = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SurfaceOverlay"));
	SurfaceOverlay->SetupAttachment(CleaningSurface);
	SurfaceOverlay->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SurfaceOverlay->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (Cube.Succeeded())
	{
		MeshComp->SetStaticMesh(Cube.Object);
	}
	if (Plane.Succeeded())
	{
		SurfaceOverlay->SetStaticMesh(Plane.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Game/WindowCleaning/M_WindowCleaningMask.M_WindowCleaningMask"));
	if (Material.Succeeded())
	{
		StateMaterial = Material.Object;
	}
}

void AWindow::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	CleaningSurface->SetRelativeLocation(FVector(SurfaceOffset, 0.0, 0.0));
	InteractionSurface->SetBoxExtent(FVector(1.0, FMath::Max(SurfaceWidth, 1.0f) * 0.5, FMath::Max(SurfaceHeight, 1.0f) * 0.5));
	CleaningCamera->SetRelativeLocation(FVector(-FMath::Max(CameraDistance, 1.0f), 0.0, 0.0));
	CleaningCamera->SetRelativeRotation(FRotator::ZeroRotator);
	SurfaceOverlay->SetRelativeLocation(FVector(-0.75f, 0.0f, 0.0f));
	SurfaceOverlay->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
	SurfaceOverlay->SetRelativeScale3D(FVector(FMath::Max(SurfaceHeight, 1.0f) / 100.0f,
		FMath::Max(SurfaceWidth, 1.0f) / 100.0f, 1.0f));
}

void AWindow::BeginPlay()
{
	Super::BeginPlay();
	InitializeSurface();
}

void AWindow::InitializeSurface()
{
	if (!StateMaterial || !SurfaceOverlay->GetStaticMesh())
	{
		UE_LOG(LogWindowCleaner, Error, TEXT("%s cannot display cleaning surface: plane mesh or mask material is missing"), *GetName());
		return;
	}

	SurfaceMaterial = SurfaceOverlay->CreateDynamicMaterialInstance(0, StateMaterial);
	SurfaceMask = UTexture2D::CreateTransient(MaskResolution, MaskResolution, PF_B8G8R8A8);
	if (!SurfaceMaterial || !SurfaceMask)
	{
		UE_LOG(LogWindowCleaner, Error, TEXT("%s cannot create the window cleaning mask"), *GetName());
		return;
	}
	SurfaceMask->SRGB = false;
	SurfaceMask->NeverStream = true;
	SurfaceMask->Filter = TF_Bilinear;
	SurfaceMask->AddressX = TA_Clamp;
	SurfaceMask->AddressY = TA_Clamp;
	SurfaceMaskPixels.Init(FColor(255, 0, 0, 255), MaskResolution * MaskResolution);
	SurfaceMask->UpdateResource();
	SurfaceMaterial->SetTextureParameterValue(TEXT("WindowMask"), SurfaceMask);
	SurfaceMaterial->SetVectorParameterValue(TEXT("DirtTint"), DirtTintColor);
	SurfaceMaterial->SetVectorParameterValue(TEXT("SoapTint"), SoapTintColor);
	
	// Apply tileable pattern textures
	ApplyPatternTextures();
	
	Cells.Init(ECellState::Dirty, CoverageGridSize * CoverageGridSize);
	UploadMaskRegion(FIntRect(0, 0, MaskResolution, MaskResolution));
}

float AWindow::GetCleaningProgress() const
{
	if (CleaningPhase == EWindowCleaningPhase::Complete)
	{
		return 1.0f;
	}
	return Cells.IsEmpty() ? 0.0f : static_cast<float>(CleaningPhase == EWindowCleaningPhase::Soaping ? SoapedCount : CleanCount) / Cells.Num();
}

bool AWindow::ProjectRayToSurface(const FVector& Origin, const FVector& Direction, FVector2D& OutPosition, bool* OutIsWithinSurface) const
{
	if (OutIsWithinSurface)
	{
		*OutIsWithinSurface = false;
	}
	const FTransform SurfaceTransform = CleaningSurface->GetComponentTransform();
	const FVector LocalOrigin = SurfaceTransform.InverseTransformPosition(Origin);
	const FVector LocalDirection = SurfaceTransform.InverseTransformVector(Direction);
	if (FMath::IsNearlyZero(LocalDirection.X))
	{
		return false;
	}
	const double Distance = -LocalOrigin.X / LocalDirection.X;
	if (Distance < 0.0)
	{
		return false;
	}
	const FVector Hit = LocalOrigin + LocalDirection * Distance;
	const bool bIsWithinSurface = FMath::Abs(Hit.Y) <= SurfaceWidth * 0.5 && FMath::Abs(Hit.Z) <= SurfaceHeight * 0.5;
	if (OutIsWithinSurface)
	{
		*OutIsWithinSurface = bIsWithinSurface;
	}
	else if (!bIsWithinSurface)
	{
		return false;
	}
	OutPosition = FVector2D(Hit.Y, Hit.Z);
	return true;
}

void AWindow::ApplyBrush(const FVector2D& Start, const FVector2D& End, bool bSpray, float RadiusMultiplier, float WiperRotationAngle, bool bLineBlade)
{
	if (Cells.IsEmpty() || CleaningPhase == EWindowCleaningPhase::Complete
		|| (bSpray != (CleaningPhase == EWindowCleaningPhase::Soaping)))
	{
		return;
	}

	const float Width = FMath::Max(SurfaceWidth, 1.0f);
	const float Height = FMath::Max(SurfaceHeight, 1.0f);
	const float Radius = FMath::Max(BrushRadius * RadiusMultiplier, 1.0f);
	const float CellWidth = Width / CoverageGridSize;
	const float CellHeight = Height / CoverageGridSize;
	const float Feather = FMath::Max(0.5f, FMath::Min(Width, Height) / MaskResolution * 1.25f);
	const float HalfThickness = FMath::Max(CellWidth, CellHeight) * 0.75f;
	const bool bRound = bSpray || !bLineBlade;
	const float StrokeFeather = bRound ? Feather : FMath::Min(Feather, HalfThickness * 0.5f);
	const double Angle = FMath::DegreesToRadians(static_cast<double>(WiperRotationAngle));
	const FVector2D Blade(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius);
	const FVector2D Corners[] = { Start - Blade, Start + Blade, End + Blade, End - Blade };
	const FVector2D Movement = End - Start;
	const FVector2D BladeSpan = Blade * 2.0;
	const double Determinant = FVector2D::CrossProduct(Movement, BladeSpan);
	auto DistanceToStroke = [&](const FVector2D& Point) -> double
	{
		if (bRound)
		{
			return FMath::Sqrt(FMath::PointDistToSegmentSquared(
				FVector(Point.X, Point.Y, 0.0), FVector(Start.X, Start.Y, 0.0), FVector(End.X, End.Y, 0.0)));
		}

		if (!FMath::IsNearlyZero(Determinant))
		{
			const FVector2D Relative = Point - Corners[0];
			const double AlongMovement = FVector2D::CrossProduct(Relative, BladeSpan) / Determinant;
			const double AlongBlade = FVector2D::CrossProduct(Movement, Relative) / Determinant;
			if (AlongMovement >= 0.0 && AlongMovement <= 1.0 && AlongBlade >= 0.0 && AlongBlade <= 1.0)
			{
				return 0.0;
			}
		}
		double DistanceSquared = TNumericLimits<double>::Max();
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const FVector2D& A = Corners[Index];
			const FVector2D& B = Corners[(Index + 1) % 4];
			DistanceSquared = FMath::Min(DistanceSquared, FMath::PointDistToSegmentSquared(
				FVector(Point.X, Point.Y, 0.0), FVector(A.X, A.Y, 0.0), FVector(B.X, B.Y, 0.0)));
		}
		return FMath::Sqrt(DistanceSquared);
	};
	const float StrokeRadius = bRound ? Radius : HalfThickness;
	const FVector2D Extent = bRound ? FVector2D(Radius, Radius)
		: FVector2D(FMath::Abs(Blade.X) + HalfThickness + StrokeFeather, FMath::Abs(Blade.Y) + HalfThickness + StrokeFeather);
	const double MinX = FMath::Min(Start.X, End.X) - Extent.X;
	const double MaxX = FMath::Max(Start.X, End.X) + Extent.X;
	const double MinY = FMath::Min(Start.Y, End.Y) - Extent.Y;
	const double MaxY = FMath::Max(Start.Y, End.Y) + Extent.Y;
	const int32 MinCellX = FMath::Clamp(FMath::FloorToInt((MinX + Width * 0.5f) / CellWidth), 0, CoverageGridSize - 1);
	const int32 MaxCellX = FMath::Clamp(FMath::CeilToInt((MaxX + Width * 0.5f) / CellWidth), 0, CoverageGridSize);
	const int32 MinCellY = FMath::Clamp(FMath::FloorToInt((MinY + Height * 0.5f) / CellHeight), 0, CoverageGridSize - 1);
	const int32 MaxCellY = FMath::Clamp(FMath::CeilToInt((MaxY + Height * 0.5f) / CellHeight), 0, CoverageGridSize);
	bool bChanged = false;
	for (int32 Row = MinCellY; Row < MaxCellY; ++Row)
	{
		for (int32 Column = MinCellX; Column < MaxCellX; ++Column)
		{
			const FVector2D Point(-Width * 0.5f + (Column + 0.5f) * CellWidth,
				-Height * 0.5f + (Row + 0.5f) * CellHeight);
			if (DistanceToStroke(Point) > StrokeRadius)
			{
				continue;
			}
			const int32 Index = Row * CoverageGridSize + Column;
			const ECellState Required = bSpray ? ECellState::Dirty : ECellState::Soaped;
			if (Cells[Index] != Required)
			{
				continue;
			}
			if (bSpray)
			{
				Cells[Index] = ECellState::Soaped;
				++SoapedCount;
			}
			else
			{
				Cells[Index] = ECellState::Clean;
				++CleanCount;
			}
			bChanged = true;
		}
	}

	const float MaskWidth = FMath::Max(SurfaceWidth, 1.0f);
	const float MaskHeight = FMath::Max(SurfaceHeight, 1.0f);
	const int32 MinPixelX = FMath::Clamp(FMath::FloorToInt((MinX + MaskWidth * 0.5f) / MaskWidth * MaskResolution), 0, MaskResolution - 1);
	const int32 MaxPixelX = FMath::Clamp(FMath::CeilToInt((MaxX + MaskWidth * 0.5f) / MaskWidth * MaskResolution), 0, MaskResolution);
	const int32 MinPixelY = FMath::Clamp(FMath::FloorToInt((MinY + MaskHeight * 0.5f) / MaskHeight * MaskResolution), 0, MaskResolution - 1);
	const int32 MaxPixelY = FMath::Clamp(FMath::CeilToInt((MaxY + MaskHeight * 0.5f) / MaskHeight * MaskResolution), 0, MaskResolution);
	bool bMaskChanged = false;
	for (int32 PixelY = MinPixelY; PixelY < MaxPixelY; ++PixelY)
	{
		for (int32 PixelX = MinPixelX; PixelX < MaxPixelX; ++PixelX)
		{
			const FVector2D Point(
				-Width * 0.5f + (PixelX + 0.5f) * Width / MaskResolution,
				-Height * 0.5f + (PixelY + 0.5f) * Height / MaskResolution);
			const float Distance = static_cast<float>(DistanceToStroke(Point));
			const float Coverage = 1.0f - FMath::SmoothStep(StrokeRadius - StrokeFeather, StrokeRadius + StrokeFeather, Distance);
			if (Coverage <= 0.0f)
			{
				continue;
			}
			FColor& Pixel = SurfaceMaskPixels[PixelY * MaskResolution + PixelX];
			const uint8 PreviousDirt = Pixel.R;
			const uint8 PreviousSoap = Pixel.G;
			if (bSpray)
			{
				Pixel.R = static_cast<uint8>(FMath::RoundToInt(Pixel.R * (1.0f - Coverage)));
				Pixel.G = static_cast<uint8>(FMath::RoundToInt(Pixel.G + (255 - Pixel.G) * Coverage));
			}
			else
			{
				Pixel.G = static_cast<uint8>(FMath::RoundToInt(Pixel.G * (1.0f - Coverage)));
			}
			bMaskChanged |= Pixel.R != PreviousDirt || Pixel.G != PreviousSoap;
		}
	}
	if (bChanged && bSpray && static_cast<float>(SoapedCount) / Cells.Num() >= CompletionThreshold)
	{
		Cells.Init(ECellState::Soaped, Cells.Num());
		SoapedCount = Cells.Num();
		SurfaceMaskPixels.Init(FColor(0, 255, 0, 255), SurfaceMaskPixels.Num());
		CleaningPhase = EWindowCleaningPhase::Wiping;
		UploadMaskRegion(FIntRect(0, 0, MaskResolution, MaskResolution));
	}
	else if (bChanged && !bSpray && static_cast<float>(CleanCount) / Cells.Num() >= CompletionThreshold)
	{
		Cells.Init(ECellState::Clean, Cells.Num());
		CleanCount = Cells.Num();
		SurfaceMaskPixels.Init(FColor(0, 0, 0, 255), SurfaceMaskPixels.Num());
		CleaningPhase = EWindowCleaningPhase::Complete;
		UploadMaskRegion(FIntRect(0, 0, MaskResolution, MaskResolution));
	}
	else if (bMaskChanged)
	{
		UploadMaskRegion(FIntRect(MinPixelX, MinPixelY, MaxPixelX, MaxPixelY));
	}
	if (bChanged)
	{
		OnCleaningProgress.Broadcast(CleaningPhase, GetCleaningProgress());
		if (CleaningPhase == EWindowCleaningPhase::Complete)
		{
			OnCleaningComplete.Broadcast();
		}
	}
}

void AWindow::UploadMaskRegion(const FIntRect& Region)
{
	if (!SurfaceMask || Region.IsEmpty())
	{
		return;
	}

	const int32 RegionWidth = Region.Width();
	const int32 RegionHeight = Region.Height();
	const uint32 SourcePitch = RegionWidth * sizeof(FColor);
	uint8* SourceData = new uint8[SourcePitch * RegionHeight];
	for (int32 Row = 0; Row < RegionHeight; ++Row)
	{
		FMemory::Memcpy(SourceData + Row * SourcePitch,
			SurfaceMaskPixels.GetData() + (Region.Min.Y + Row) * MaskResolution + Region.Min.X,
			SourcePitch);
	}

	FUpdateTextureRegion2D* UpdateRegion = new FUpdateTextureRegion2D(
		Region.Min.X, Region.Min.Y, 0, 0, RegionWidth, RegionHeight);
	SurfaceMask->UpdateTextureRegions(0, 1, UpdateRegion, SourcePitch, sizeof(FColor), SourceData,
		[](uint8* Data, const FUpdateTextureRegion2D* Regions)
		{
			delete[] Data;
			delete Regions;
		});
}

void AWindow::ApplyPatternTextures()
{
	if (!SurfaceMaterial)
	{
		return;
	}

	// Try to load the helper object to apply pattern textures
	UWindowCleaningTextures* TextureHelper = NewObject<UWindowCleaningTextures>();
	if (TextureHelper && TextureHelper->LoadTexturesFromGame())
	{
		TextureHelper->ApplyTexturesToMaterial(SurfaceMaterial, DirtTintColor, SoapTintColor);
		TextureHelper->UpdateTileScale(SurfaceMaterial, PatternTileScale);
		UE_LOG(LogWindowCleaner, Log, TEXT("%s: Applied pattern textures successfully"), *GetName());
	}
	else
	{
		UE_LOG(LogWindowCleaner, Warning, TEXT("%s: Could not load pattern textures from /Game/WindowCleaning/"), *GetName());
	}
}

bool AWindow::BeginCleaning(AHorrorCharacter* Character)
{
	if (!IsValid(Character) || !bIsInteractable || Cells.IsEmpty() || ActiveCleaner.IsValid())
	{
		return false;
	}
	ActiveCleaner = Character;
	OnInteract();
	return true;
}

void AWindow::EndCleaning(AHorrorCharacter* Character)
{
	if (ActiveCleaner.Get() == Character)
	{
		ActiveCleaner.Reset();
		OnEndInteract();
	}
}

void AWindow::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AHorrorCharacter* Character = ActiveCleaner.Get())
	{
		Character->ExitWindowCleaning();
	}
	Super::EndPlay(EndPlayReason);
}
