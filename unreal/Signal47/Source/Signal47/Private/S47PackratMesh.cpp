#include "S47PackratMesh.h"

#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "StaticMeshResources.h"

namespace
{
	enum EColour { Coat, Belly, Ear, Eye, Nose, Colours };
	struct FRing { float X,Y,Z, Width,Height; };
	struct FBody
	{
		TArray<FVector3f> Point, Normal;
		TArray<uint32> Faces[Colours];

		void Loft(EColour Colour, const TArray<FRing>& Rings, int32 Sides = 14)
		{
			const uint32 Start = Point.Num();
			for (const FRing& Ring : Rings)
				for (int32 Side=0; Side<Sides; ++Side)
				{
					const float Angle=2.f*UE_PI*Side/Sides;
					Point.Add({Ring.X,Ring.Y+Ring.Width*FMath::Cos(Angle),Ring.Z+Ring.Height*FMath::Sin(Angle)});
					Normal.Add(FVector3f::ZeroVector);
				}
			auto Triangle=[&](uint32 A,uint32 B,uint32 C)
			{
				const FVector3f N=FVector3f::CrossProduct(Point[B]-Point[A],Point[C]-Point[A]);
				Normal[A]+=N; Normal[B]+=N; Normal[C]+=N;
				Faces[Colour].Append({A,C,B}); // clockwise winding in Unreal's coordinate system
			};
			for (int32 I=0; I+1<Rings.Num(); ++I)
				for (int32 Side=0; Side<Sides; ++Side)
				{
					const uint32 A=Start+I*Sides+Side, B=Start+I*Sides+(Side+1)%Sides;
					Triangle(A,B,B+Sides); Triangle(A,B+Sides,A+Sides);
				}
		}
		void Oval(EColour Colour, FVector3f Center, FVector3f Radii)
		{
			TArray<FRing> Rings;
			for (int I=0; I<=8; ++I)
			{
				const float Angle=-UE_PI*.5f+I*UE_PI/8.f;
				const float Section=FMath::Max(.004f,FMath::Cos(Angle));
				Rings.Add({Center.X+Radii.X*FMath::Sin(Angle),Center.Y,Center.Z,
					Radii.Y*Section,Radii.Z*Section});
			}
			Loft(Colour,Rings,12);
		}
	};
}

UStaticMesh* S47MakePackratMesh(UObject* Outer)
{
	FBody Rat;
	Rat.Loft(Coat,{{-13,0,7,.05f,.1f},{-11,0,7.3f,3.8f,4.6f},{-7,0,7.7f,5.7f,6.6f},
		{-2,0,7.6f,6.2f,6.7f},{3,0,7.4f,5.3f,6.1f},{7,0,8.5f,4.3f,4.8f},
		{10,0,8.5f,3.5f,3.7f},{13.2f,0,7.4f,2.2f,2.1f},{16.1f,0,7.f,.55f,.7f},{16.4f,0,7,.1f,.15f}},24);
	Rat.Loft(Coat,{{-32,-3.1f,2.4f,.08f,.08f},{-29,-4.3f,2.7f,.45f,.55f},
		{-25,-4.6f,2.8f,.78f,.85f},{-21,-2.5f,2.7f,.9f,1.0f},{-17,-.6f,3.2f,1.f,1.f},
		{-13,0,4.2f,1.2f,1.2f},{-9,0,5.6f,1.5f,1.3f}});
	Rat.Oval(Belly,{1.7f,0,4.6f},{8.7f,4.55f,2.9f});
	Rat.Oval(Nose,{16.05f,0,7.2f},{.78f,.9f,.6f});
	for (float Sign : {-1.f,1.f})
	{
		Rat.Oval(Coat,{6.55f,3.7f*Sign,12.3f},{2.35f,1.0f,3.9f});
		Rat.Oval(Ear,{6.9f,4.48f*Sign,12.55f},{1.45f,.4f,2.55f});
		Rat.Oval(Eye,{10.55f,3.08f*Sign,9.9f},{.85f,.53f,.83f});
		Rat.Oval(Coat,{-6.0f,4.0f*Sign,4.2f},{4.f,2.5f,3.8f});
		Rat.Oval(Belly,{-3.9f,4.15f*Sign,1.15f},{3.5f,1.35f,.95f});
		Rat.Oval(Belly,{6.1f,3.15f*Sign,1.55f},{2.8f,1.f,1.15f});
	}
	const FLinearColor Tints[Colours]={{.16f,.105f,.071f},{.35f,.28f,.20f},{.37f,.19f,.15f},
		{.009f,.007f,.006f},{.25f,.15f,.14f}};
	auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!Base) return nullptr;
	auto* Mesh=NewObject<UStaticMesh>(Outer,NAME_None,RF_Transient);
	Mesh->NeverStream=true; Mesh->bSupportRayTracing=false;
	auto Data=MakeUnique<FStaticMeshRenderData>(); Data->AllocateLODResources(1);
	Data->ScreenSize[0].Default=1; Data->NumInlinedLODs=1; Data->bReadyForStreaming=false;
	auto& LOD=Data->LODResources[0]; const uint32 N=Rat.Point.Num();
	LOD.VertexBuffers.PositionVertexBuffer.Init(N,true);
	auto& Tangents=LOD.VertexBuffers.StaticMeshVertexBuffer; Tangents.Init(N,1,true);
	FBox Bounds(ForceInit); TArray<uint32> Index;
	for (uint32 I=0; I<N; ++I)
	{
		const FVector3f P=Rat.Point[I]; Bounds+=FVector(P); LOD.VertexBuffers.PositionVertexBuffer.VertexPosition(I)=P;
		const FVector3f Up=Rat.Normal[I].GetSafeNormal();
		const FVector3f Right=FVector3f::CrossProduct(FMath::Abs(Up.Z)<.85f ? FVector3f::UpVector : FVector3f::RightVector,Up).GetSafeNormal();
		Tangents.SetVertexTangents(I,Right,FVector3f::CrossProduct(Up,Right),Up);
		Tangents.SetVertexUV(I,0,{P.X*.04f,P.Z*.05f});
	}
	for (int Slot=0; Slot<Colours; ++Slot)
	{
		auto* Mat=UMaterialInstanceDynamic::Create(Base,Mesh);
		Mat->SetVectorParameterValue(TEXT("Color"),Tints[Slot]);
		FStaticMaterial Surface(Mat); Surface.UVChannelData=FMeshUVChannelInfo(1.f); Mesh->GetStaticMaterials().Add(Surface);
		FStaticMeshSection Section; Section.MaterialIndex=Slot; Section.FirstIndex=Index.Num();
		Section.NumTriangles=Rat.Faces[Slot].Num()/3; Section.MinVertexIndex=0; Section.MaxVertexIndex=N-1;
		Section.bEnableCollision=false; Section.bCastShadow=true; LOD.Sections.Add(Section);
		Index.Append(Rat.Faces[Slot]);
	}
	LOD.bBuffersInlined=true; LOD.bIsOptionalLOD=false;
	LOD.SourceMeshBounds=FBoxSphereBounds(Bounds);
	LOD.IndexBuffer.TrySetAllowCPUAccess(true); LOD.IndexBuffer.SetIndices(Index,EIndexBufferStride::Force32Bit);
	Data->Bounds=FBoxSphereBounds(Bounds); Mesh->SetRenderData(MoveTemp(Data)); Mesh->SetExtendedBounds(FBoxSphereBounds(Bounds));
	Mesh->InitResources(); return Mesh;
}
