#pragma once
#include "CoreMinimal.h"
class AS47Web;
class UStaticMesh;
class UMaterialInterface;
namespace S47SaroSurfaces
{
 // Single planar finish, with disjoint asphalt/concrete interiors. Gameplay stays at -.600m.
 constexpr double Height=-.576;
 UStaticMesh* Mesh(AS47Web* Web,UMaterialInterface* Material,bool Concrete);
 // SARO-HERO-20261126: a flat mesh of the given triangles (Three X/Z metres, three points each) at a height, built as the paving is;
 // and whether a point lies on the asphalt's own triangles.
 UStaticMesh* Flat(AS47Web* Web,UMaterialInterface* Material,const TArray<FVector2D>& Triangles,double AtHeight);
 bool OnAsphalt(double X,double Z);
}
