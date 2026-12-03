#include "WindowCleaningTextures.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "WindowCleaner.h"

UWindowCleaningTextures::UWindowCleaningTextures()
{
	LoadTexturesFromGame();
}

void UWindowCleaningTextures::ApplyTexturesToMaterial(UMaterialInstanceDynamic* MaterialInstance,
	const FLinearColor& DirtTint, const FLinearColor& SoapTint)
{
	if (!MaterialInstance)
	{
		UE_LOG(LogWindowCleaner, Warning, TEXT("Cannot apply textures: MaterialInstance is null"));
		return;
	}

	if (!GetDirtPatternTexture() || !GetSoapPatternTexture())
	{
		UE_LOG(LogWindowCleaner, Warning, TEXT("Cannot apply textures: Pattern textures not loaded"));
		return;
	}

	MaterialInstance->SetTextureParameterValue(TEXT("DirtPattern"), GetDirtPatternTexture());
	MaterialInstance->SetTextureParameterValue(TEXT("SoapPattern"), GetSoapPatternTexture());
	MaterialInstance->SetVectorParameterValue(TEXT("DirtTint"), DirtTint);
	MaterialInstance->SetVectorParameterValue(TEXT("SoapTint"), SoapTint);
	MaterialInstance->SetScalarParameterValue(TEXT("TileScale"), TileScale);
}

bool UWindowCleaningTextures::LoadTexturesFromGame()
{
	const FString DirtPath = TEXT("/Game/WindowCleaning/T_DirtPattern");
	const FString SoapPath = TEXT("/Game/WindowCleaning/T_SoapPattern");

	DirtPatternTexture = Cast<UTexture2D>(StaticLoadObject(UTexture2D::StaticClass(), nullptr, *DirtPath));
	SoapPatternTexture = Cast<UTexture2D>(StaticLoadObject(UTexture2D::StaticClass(), nullptr, *SoapPath));

	if (!DirtPatternTexture || !SoapPatternTexture)
	{
		UE_LOG(LogWindowCleaner, Warning, TEXT("Failed to load one or more pattern textures from /Game/WindowCleaning/"));
		return false;
	}

	UE_LOG(LogWindowCleaner, Log, TEXT("Successfully loaded window cleaning pattern textures"));
	return true;
}

UTexture2D* UWindowCleaningTextures::GetDirtPatternTexture()
{
	if (!DirtPatternTexture)
	{
		LoadTexturesFromGame();
	}
	return DirtPatternTexture;
}

UTexture2D* UWindowCleaningTextures::GetSoapPatternTexture()
{
	if (!SoapPatternTexture)
	{
		LoadTexturesFromGame();
	}
	return SoapPatternTexture;
}

void UWindowCleaningTextures::UpdateTileScale(UMaterialInstanceDynamic* MaterialInstance, float NewScale)
{
	if (!MaterialInstance)
	{
		return;
	}

	TileScale = FMath::Clamp(NewScale, 1.0f, 16.0f);
	MaterialInstance->SetScalarParameterValue(TEXT("TileScale"), TileScale);
}
