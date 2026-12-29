#pragma once

#include "CoreMinimal.h"
#include "Data/AetherboundDataTypes.h"

class UStaticMeshComponent;

/** Coloured engine shapes so everything is visible before real art exists. */
namespace PlaceholderVisuals
{
	/** Uses the engine basic shape (100 cm) scaled to Size, centred on the component. */
	AETHERBOUND_API void Apply(UStaticMeshComponent* Component, EPlaceholderShape Shape, const FVector& Size, const FLinearColor& Color);
	AETHERBOUND_API void SetColor(UStaticMeshComponent* Component, const FLinearColor& Color);
}
