#pragma once

#include "CoreMinimal.h"
#include "Engine/AssetUserData.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "S47SaroSeam.generated.h"

class AS47Web;
class UStaticMesh;

// The editor builds two derived assets. Original Web/Motel meshes are never saved.
UCLASS()
class SIGNAL47_API US47SaroSeamProof : public UAssetUserData
{
 GENERATED_BODY()
public:
 UPROPERTY() TObjectPtr<UStaticMesh> Source;
 UPROPERTY() int32 Revision = 0;
 UPROPERTY() int32 SourceTriangles = 0;
 UPROPERTY() int32 Triangles = 0;
 UPROPERTY() FVector SourceMin;
 UPROPERTY() FVector SourceMax;
 UPROPERTY() FString SurfaceSignature;
 // Road proof only: unchanged, actually retained g4 triangles intersecting this small band.
 UPROPERTY() TObjectPtr<UStaticMesh> Underlay;
 UPROPERTY() int32 UnderlayTriangles = 0;
 UPROPERTY() TArray<FVector> UnderlayCorners; // corridor-local Three metres, three per face
};

UCLASS()
class SIGNAL47_API US47SaroSeamTools : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
#if WITH_EDITOR
 UFUNCTION(BlueprintCallable, Category="Signal47|Authoring")
 static FString ReadRenderSection(UStaticMesh* Mesh, int32 Section, TArray<FVector>& Vertices,
                                  TArray<int32>& Indices, TArray<FVector2D>& UV0);

 UFUNCTION(BlueprintCallable, Category="Signal47|Authoring")
 static FString ReadRenderBasis(UStaticMesh* Mesh, int32 LodIndex, int32& NumVertices,
                                int32& ZeroNormal, int32& ZeroTangent, int32& ZeroBinormal, int32& BadTangent);

 // Shift in thousandths of a centimetre. Does not save the asset or touch the original.
 UFUNCTION(BlueprintCallable, Category="Signal47|Authoring")
 static FString FitDeskCable(UStaticMesh* Source, UStaticMesh* Variant, int32 Shift, bool bVerifyOnly);
#endif
 UFUNCTION(BlueprintCallable, Category="Signal47|Authoring")
 static FString Prepare(UStaticMesh* SourceRoad, UStaticMesh* SourceGround, UStaticMesh* Underlay,
                        UStaticMesh* Road, UStaticMesh* Ground, bool bVerifyOnly);
};

namespace S47SaroSeam
{
 bool Build(AS47Web* Web);
 // Site metres. False leaves the caller's original floor/surface policy untouched.
 bool Height(const AS47Web* Web, double X, double Z, double& Y, bool* bRoad = nullptr);
 bool Audit(AS47Web* Web, TArray<FString>& Lines);
}
