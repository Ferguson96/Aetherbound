#include "Core/PlaceholderVisuals.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace PlaceholderVisuals
{
	void Apply(UStaticMeshComponent* Component, EPlaceholderShape Shape, const FVector& Size, const FLinearColor& Color)
	{
		if (!Component)
		{
			return;
		}

		const TCHAR* Path = TEXT("/Engine/BasicShapes/Cube.Cube");
		switch (Shape)
		{
		case EPlaceholderShape::Sphere:		Path = TEXT("/Engine/BasicShapes/Sphere.Sphere"); break;
		case EPlaceholderShape::Cylinder:	Path = TEXT("/Engine/BasicShapes/Cylinder.Cylinder"); break;
		case EPlaceholderShape::Cone:		Path = TEXT("/Engine/BasicShapes/Cone.Cone"); break;
		default: break;
		}

		Component->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Path));
		Component->SetRelativeScale3D(Size / 100.f);
		SetColor(Component, Color);
	}

	void SetColor(UStaticMeshComponent* Component, const FLinearColor& Color)
	{
		if (!Component)
		{
			return;
		}

		UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Component->GetMaterial(0));
		if (!Material)
		{
			UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
			Material = Base ? UMaterialInstanceDynamic::Create(Base, Component) : nullptr;
			if (!Material)
			{
				return;
			}
			Component->SetMaterial(0, Material);
		}
		Material->SetVectorParameterValue(TEXT("Color"), Color);
	}
}
