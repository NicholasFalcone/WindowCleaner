#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "WindowCleaningTextures.generated.h"

/**
 * Helper class for managing window cleaning textures
 * Provides easy access to dirt and soap pattern textures
 * and handles material parameter updates
 */
UCLASS(Blueprintable, BlueprintType)
class WINDOWCLEANER_API UWindowCleaningTextures : public UObject
{
	GENERATED_BODY()

public:
	UWindowCleaningTextures();

	/** Dirt pattern texture (tileable) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Textures")
	TObjectPtr<UTexture2D> DirtPatternTexture;

	/** Soap pattern texture (tileable) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Textures")
	TObjectPtr<UTexture2D> SoapPatternTexture;

	/** Tiling scale for the patterns (default: 4.0 = 4 tiles across surface) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Textures", meta = (ClampMin = "1.0", ClampMax = "16.0"))
	float TileScale = 4.0f;

	/**
	 * Apply the dirt and soap textures to a material instance
	 * @param MaterialInstance The dynamic material instance to update
	 * @param DirtTint Color to tint the dirt pattern
	 * @param SoapTint Color to tint the soap pattern
	 */
	UFUNCTION(BlueprintCallable, Category = "Textures")
	void ApplyTexturesToMaterial(UMaterialInstanceDynamic* MaterialInstance, 
		const FLinearColor& DirtTint, const FLinearColor& SoapTint);

	/**
	 * Load textures from the content directory
	 * Attempts to load T_DirtPattern and T_SoapPattern from /Game/WindowCleaning/
	 */
	UFUNCTION(BlueprintCallable, Category = "Textures")
	bool LoadTexturesFromGame();

	/**
	 * Get the dirt pattern texture, loading if necessary
	 */
	UFUNCTION(BlueprintPure, Category = "Textures")
	UTexture2D* GetDirtPatternTexture();

	/**
	 * Get the soap pattern texture, loading if necessary
	 */
	UFUNCTION(BlueprintPure, Category = "Textures")
	UTexture2D* GetSoapPatternTexture();

	/**
	 * Update the tiling scale on a material
	 */
	UFUNCTION(BlueprintCallable, Category = "Textures")
	void UpdateTileScale(UMaterialInstanceDynamic* MaterialInstance, float NewScale);
};
