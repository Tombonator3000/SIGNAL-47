#include "S47ExteriorFixtures.h"
#include "S47Web.h"
#include "S47Obj.h"
#include "S47Three.h"
#include "S47Main.h"
#include "S47SaroNight.h"
#include "S47SaroPower.h"
#include "S47SaroLight.h"
#include "S47SaroYardReadable.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/MaterialBillboardComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "StaticMeshResources.h"
#include "RenderUtils.h"
#include "Misc/CommandLine.h"

namespace S47ExteriorFixtures
{
namespace
{
 const TCHAR* AssetNames[]={TEXT("SM_Exterior_WallPack"),TEXT("SM_Exterior_Canopy"),TEXT("SM_Exterior_SignWash")};
 const FVector EmitterAt[]={{0,-.037298783088,.18516261028},{0,-.105,0},{0,.117325901808,.057325901808}};
 const FVector LensNormal[]={{0,-.287347886,.957826285},{0,-1,0},{0,.707106781187,.707106781187}};
 const FVector2D LensSize[]={{.285,.18},{.51,.18},{.16,.068}};
 const FVector BoundsMin[]={{-.18,-.149400011,0},{-.30,-.099174999,-.12},{-.103174999,0,-.076942571}};
 const FVector BoundsMax[]={{.18,.148,.213571727},{.30,0,.12},{.103174999,.148085043,.088085048}};
 const int32 Triangles[][3]={{4428,1808,480},{2820,1292,508},{3356,1628,692}};
 bool Disabled(){return FParse::Param(FCommandLine::Get(),TEXT("S47ExteriorFixturesOff"));}
 UStaticMesh* Asset(EKind Kind)
 {
  const TCHAR* Name=AssetNames[int32(Kind)];
  auto* M=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Signal47/Art/ExteriorFixtures/%s.%s"),Name,Name));
  if(!M||!M->GetRenderData()||M->GetRenderData()->LODResources.Num()!=3||M->GetStaticMaterials().Num()!=5)return nullptr;
  for(int32 L=0;L<3;++L)if(M->GetNumTriangles(L)!=Triangles[int32(Kind)][L])return nullptr;
  const FVector Center=S47Three::ToUE((BoundsMin[int32(Kind)]+BoundsMax[int32(Kind)])*.5);
  const FVector Extent=S47Three::ToUE((BoundsMax[int32(Kind)]-BoundsMin[int32(Kind)])*.5);
  if(!M->GetBounds().Origin.Equals(Center,.1)||!M->GetBounds().BoxExtent.Equals(Extent,.1))return nullptr;
  const int32 Slot=M->GetMaterialIndex(TEXT("M_ExteriorFixtures_Lens"));
  FLinearColor Emission;
  if(Slot<0||!M->GetMaterial(Slot)||M->GetMaterial(Slot)->GetBlendMode()!=BLEND_Opaque||
     !M->GetMaterial(Slot)->GetVectorParameterValue(FMaterialParameterInfo(TEXT("EmissiveFactor")),Emission))return nullptr;
  return M;
 }
 struct FPatch { UStaticMeshComponent* Component=nullptr;UStaticMesh* Cut=nullptr;int32 Removed=0; };
 // Immutable export boxes. Bounds are Three metres, measured from the original GLB.
 // YARD-READABLE-20261121: Extra boxes (S47SaroYard::RailCutBoxes) go in the same cut, each exactly ExtraTris triangles.
 bool Patch(AS47Web* W,int32 Geo,int32 OriginalTris,const TArray<FBox>& Boxes,FPatch& Out,const TArray<FBox>& Extra=TArray<FBox>(),int32 ExtraTris=0)
 {
  UStaticMeshComponent* C=nullptr;
  for(int32 I=0;I<W->PartCount();++I)if(const auto* N=W->Node(I);N&&N->Geo==Geo)
  {
   if(C||!W->NodeWorldThree(I).Equals(FTransform::Identity,.0001))return false;
   C=Cast<UStaticMeshComponent>(N->Comp.Get());
  }
  UStaticMesh* Original=C?C->GetStaticMesh():nullptr;
  if(!Original||!Original->bAllowCPUAccess||!Original->GetRenderData()||Original->GetRenderData()->LODResources.Num()!=1)return false;
  const auto& Src=Original->GetRenderData()->LODResources[0];const auto& B=Src.VertexBuffers;
  if(Src.GetNumTriangles()!=OriginalTris||!B.PositionVertexBuffer.GetVertexData()||
     !B.StaticMeshVertexBuffer.GetTangentData()||!B.StaticMeshVertexBuffer.GetTexCoordData()||Src.IndexBuffer.GetIndexDataSize()==0)return false;
  TArray<uint32> Old,Keep;Src.IndexBuffer.GetCopy(Old);Keep.Reserve(Old.Num());
  TArray<int32> Counts;Counts.Init(0,Boxes.Num());TArray<int32> ExtraCounts;ExtraCounts.Init(0,Extra.Num());TArray<FStaticMeshSection> Sections;
  for(const FStaticMeshSection& Section:Src.Sections)
  {
   FStaticMeshSection Copy=Section;Copy.FirstIndex=Keep.Num();Copy.NumTriangles=0;
   for(uint32 I=Section.FirstIndex;I<Section.FirstIndex+Section.NumTriangles*3;I+=3)
   {
    if(I+2>=uint32(Old.Num()))return false;
    const uint32 A=Old[I],Bb=Old[I+1],Cc=Old[I+2];
    if(FMath::Max3(A,Bb,Cc)>=B.PositionVertexBuffer.GetNumVertices())return false;
    int32 Box=-1;
    for(int32 J=0;J<Boxes.Num();++J)if(Boxes[J].ExpandBy(.0002).IsInsideOrOn(S47Three::ToThree(FVector(B.PositionVertexBuffer.VertexPosition(A))))&&
      Boxes[J].ExpandBy(.0002).IsInsideOrOn(S47Three::ToThree(FVector(B.PositionVertexBuffer.VertexPosition(Bb))))&&
      Boxes[J].ExpandBy(.0002).IsInsideOrOn(S47Three::ToThree(FVector(B.PositionVertexBuffer.VertexPosition(Cc))))){Box=J;break;}
    if(Box>=0){++Counts[Box];continue;}
    for(int32 J=0;J<Extra.Num()&&Box<0;++J)if(Extra[J].IsInsideOrOn(S47Three::ToThree(FVector(B.PositionVertexBuffer.VertexPosition(A))))&&
      Extra[J].IsInsideOrOn(S47Three::ToThree(FVector(B.PositionVertexBuffer.VertexPosition(Bb))))&&
      Extra[J].IsInsideOrOn(S47Three::ToThree(FVector(B.PositionVertexBuffer.VertexPosition(Cc))))){Box=J;++ExtraCounts[J];}
    if(Box>=0)continue;
    Keep.Append({A,Bb,Cc});++Copy.NumTriangles;
   }
   if(Copy.NumTriangles)Sections.Add(Copy);
  }
  for(int32 Count:Counts)if(Count!=12)return false;
  for(int32 Count:ExtraCounts)if(Count!=ExtraTris)return false;
  if(Keep.Num()+Boxes.Num()*36+Extra.Num()*ExtraTris*3!=Old.Num())return false;
  // Same measured runtime render-data clone as S47SaroArrival's concrete trim. Keep the
  // original collision body, all retained vertices/normals/UVs/colours/slots and native RT.
  auto* Cut=NewObject<UStaticMesh>(W,NAME_None,RF_Transient);
  Cut->bAllowCPUAccess=true;Cut->NeverStream=true;Cut->bSupportRayTracing=true;
  Cut->GetStaticMaterials()=Original->GetStaticMaterials();Cut->SetBodySetup(Original->GetBodySetup());
  auto Data=MakeUnique<FStaticMeshRenderData>();Data->AllocateLODResources(1);
  Data->Bounds=Original->GetRenderData()->Bounds;Data->ScreenSize[0].Default=1;
  Data->NumInlinedLODs=1;Data->CurrentFirstLODIdx=0;Data->bReadyForStreaming=false;
  auto& Dst=Data->LODResources[0];Dst.Sections.Append(Sections);
  Dst.VertexBuffers.PositionVertexBuffer.Init(B.PositionVertexBuffer,true);
  auto& Tangents=Dst.VertexBuffers.StaticMeshVertexBuffer;
  Tangents.SetUseHighPrecisionTangentBasis(B.StaticMeshVertexBuffer.GetUseHighPrecisionTangentBasis());
  Tangents.SetUseFullPrecisionUVs(B.StaticMeshVertexBuffer.GetUseFullPrecisionUVs());
  Tangents.Init(B.StaticMeshVertexBuffer.GetNumVertices(),B.StaticMeshVertexBuffer.GetNumTexCoords(),true);
  for(uint32 I=0;I<B.StaticMeshVertexBuffer.GetNumVertices();++I)
  {
   Tangents.SetVertexTangents(I,FVector3f(B.StaticMeshVertexBuffer.VertexTangentX(I)),B.StaticMeshVertexBuffer.VertexTangentY(I),FVector3f(B.StaticMeshVertexBuffer.VertexTangentZ(I)));
   for(uint32 U=0;U<B.StaticMeshVertexBuffer.GetNumTexCoords();++U)Tangents.SetVertexUV(I,U,B.StaticMeshVertexBuffer.GetVertexUV(I,U));
  }
  const uint32 Colors=B.ColorVertexBuffer.GetNumVertices();
  if(Colors)
  {
   if(!B.ColorVertexBuffer.GetVertexData())return false;
   Dst.VertexBuffers.ColorVertexBuffer.Init(Colors,true);
   for(uint32 I=0;I<Colors;++I)Dst.VertexBuffers.ColorVertexBuffer.VertexColor(I)=B.ColorVertexBuffer.VertexColor(I);
  }
  Dst.bHasColorVertexData=Colors>0;Dst.bBuffersInlined=true;Dst.bIsOptionalLOD=false;
  Dst.SourceMeshBounds=Data->Bounds;Dst.MaxDeviation=0;Dst.IndexBuffer.SetIndices(Keep,EIndexBufferStride::Force32Bit);
  bool InitRT=Cut->bSupportRayTracing;
#if !WITH_EDITOR
  InitRT=InitRT&&IsRayTracingAllowed();
#endif
  if(InitRT)Data->InitializeRayTracingRepresentationFromRenderingLODs();
  Cut->SetRenderData(MoveTemp(Data));Cut->SetExtendedBounds(Original->GetBounds());
  Out={C,Cut,Boxes.Num()*12+Extra.Num()*ExtraTris};return true;
 }
 // M_ExteriorFixtures_Lens multiplies EmissiveFactor by T_M_ExteriorFixtures_Lens_base_color (~0.51 linear);
 // 8.0 pushes HDR emissive (~4.0) cleanly above the night BloomThreshold (1.14) while remaining 0 when unpowered.
 constexpr float LensHdrGain = 8.0f;
 struct FLegacyEntry
 {
  int32 Slot = -1;
  bool bCanopy = false;
  FFixture Fixture;
 };
 TMap<TWeakObjectPtr<AS47Web>, TArray<FLegacyEntry>>& LegacyMap()
 {
  static TMap<TWeakObjectPtr<AS47Web>, TArray<FLegacyEntry>> Map;
  return Map;
 }
 void AttachLensHalo(AS47Web* W, FFixture& F, const TCHAR* Name, bool bCanopy)
 {
  UStaticMeshComponent* M = F.Mesh.Get();
  if (!W || !M) return;
  UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_WebGlow.M_WebGlow"));
  if (!Glow) return;
  UMaterialBillboardComponent* B = NewObject<UMaterialBillboardComponent>(W, *FString::Printf(TEXT("S47FixtureHalo_%s"), Name));
  B->SetupAttachment(M);
  B->SetMobility(EComponentMobility::Movable);
  UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Glow, W);
  D->SetVectorParameterValue(TEXT("Color"), FLinearColor::Black);
  D->SetScalarParameterValue(TEXT("Brightness"), 1.f);
  const float SizeM = bCanopy ? 0.24f : 0.26f;
  F.HaloAcross = SizeM * (bCanopy ? 2.0f : 1.35f);
  F.HaloUp = SizeM;
  B->AddElement(D, nullptr, false, F.HaloUp * 50.f, F.HaloAcross * 50.f, nullptr);
  B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  B->SetCastShadow(false);
  B->bVisibleInRayTracing = false;
  B->bVisibleInReflectionCaptures = false;
  B->bVisibleInRealTimeSkyCaptures = false;
  B->SetVisibility(false);
  B->RegisterComponent();
  const FVector NormalUE = S47Three::DirToUE(F.Normal).GetSafeNormal();
  B->SetWorldLocation(S47Three::ToUE(F.Aperture) + NormalUE * 1.2f);
  F.Halo = B;
  F.HaloMid = D;
 }
 void UpdateLensHalo(FFixture& F, bool bShown, float Power, const FLinearColor& Hue, const FVector& EyeUE, bool bHasEye, bool bCanopy)
 {
  UMaterialBillboardComponent* B = F.Halo.Get();
  if (!B) return;
  const float SizeM = bCanopy ? 0.24f : 0.26f;
  const float Wide = bCanopy ? 2.0f : 1.35f;
  float Across = SizeM * Wide, Up = SizeM, Bright = 1.f;
  if (bHasEye)
  {
   const FVector LensUE = S47Three::ToUE(F.Aperture);
   const FVector NormalUE = S47Three::DirToUE(F.Normal).GetSafeNormal();
   if (!FS47SaroLight::HaloFaceAt(LensUE, NormalUE, EyeUE, SizeM, Wide, Across, Up, Bright))
   {
    const float Facing = float(FVector::DotProduct(NormalUE, (EyeUE - LensUE).GetSafeNormal()));
    Bright = FMath::SmoothStep(.2f, .6f, Facing);
    Across = SizeM * Wide;
    Up = FMath::Max(SizeM * FMath::Clamp(Facing, 0.f, 1.f), Across * .25f);
   }
  }
  const float GlowK = 0.22f * Power * Bright;
  const bool bWant = bShown && GlowK > 0.002f;
  if (bWant)
  {
   if (UMaterialInstanceDynamic* D = F.HaloMid.Get())
   {
    const FLinearColor Want(Hue.R * GlowK, Hue.G * GlowK, Hue.B * GlowK, 1.f);
    if (!D->K2_GetVectorParameterValue(TEXT("Color")).Equals(Want, 0.0005f)) D->SetVectorParameterValue(TEXT("Color"), Want);
   }
   if (B->Elements.Num() && (!FMath::IsNearlyEqual(Across, F.HaloAcross, 0.01f) || !FMath::IsNearlyEqual(Up, F.HaloUp, 0.015f)))
   {
    B->Elements[0].BaseSizeX = Up * 50.f;
    B->Elements[0].BaseSizeY = Across * 50.f;
    F.HaloAcross = Across;
    F.HaloUp = Up;
    B->UpdateBounds();
    B->MarkRenderStateDirty();
   }
  }
  if (B->GetVisibleFlag() != bWant) B->SetVisibility(bWant);
 }
}

FFixture Make(AS47Web* W,const TCHAR* Name,EKind Kind,const FVector& Mount,const FQuat& Rotation,int32 Parent)
{
 FFixture F;if(!W||Disabled())return F;
 UStaticMesh* M=Asset(Kind);const auto* P=W->Node(Parent);if(!M||!P||!P->Comp.IsValid())return F;
 USceneComponent* ParentComponent=P->Comp.Get();
 auto* C=NewObject<UStaticMeshComponent>(W,*FString::Printf(TEXT("S47Fixture_%s"),Name));
 C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(ParentComponent);C->SetStaticMesh(M);
 C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);
 C->SetCastShadow(true);C->RegisterComponent();
 double Matrix[16];S47Three::Compose(Mount,Rotation,FVector::OneVector,Matrix);C->SetWorldTransform(S47Three::MatToUE(Matrix));
 const int32 Slot=M->GetMaterialIndex(TEXT("M_ExteriorFixtures_Lens"));
 auto* Lens=UMaterialInstanceDynamic::Create(M->GetMaterial(Slot),W);Lens->SetVectorParameterValue(TEXT("EmissiveFactor"),FLinearColor::Black);C->SetMaterial(Slot,Lens);
 W->AdoptNode(C,Parent,FString(TEXT("exteriorFixture:"))+Name);
 const FVector Normal=Rotation.RotateVector(LensNormal[int32(Kind)]).GetSafeNormal();
 F.Mesh=C;F.Lens=Lens;F.Normal=Normal;F.Aperture=Mount+Rotation.RotateVector(EmitterAt[int32(Kind)]);
 F.Width=LensSize[int32(Kind)].X*100;F.Height=LensSize[int32(Kind)].Y*100;
 return F;
}
void FFixture::Update(bool Shown,float Power,const FLinearColor& Color) const
{
 if(auto* C=Mesh.Get())C->SetVisibility(Shown,false);
 if(auto* D=Lens.Get())
 {
  const float P=Shown?FMath::Clamp(Power,0.f,1.5f):0.f;
  const float Peak=FMath::Max3(Color.R,Color.G,Color.B);
  const FLinearColor Hue=Peak>1e-4f?Color/Peak:Color;
  D->SetVectorParameterValue(TEXT("EmissiveFactor"),Hue*(LensHdrGain*P));
 }
}
float SaroPower(AS47Web* W)
{
 const auto* M=US47Main::Get(W);
 return M&&M->SaroNight&&M->SaroNight->Power?float(FMath::Clamp(M->SaroNight->Power->Sodium,0.,1.)):1.f;
}
TMap<FName,FFixture> ReplaceLegacy(AS47Web* W)
{
 TMap<FName,FFixture> Result;if(!W||Disabled()||!Asset(EKind::WallPack)||!Asset(EKind::Canopy))return Result;
 LegacyMap().Remove(W);
 const int32 Ext=W->Handle(TEXT("ext.group")),Annex=W->Handle(TEXT("annex.group")),Yard=W->Handle(TEXT("yard.group"));
 if(Ext<0||Annex<0||Yard<0)return Result;
 FPatch ExtPatch,AnnexPatch,YardPatch;
 // YARD-READABLE-20261121: the truck pad's two railing lines leave the yard's steel batch with the lab door's old housing (one cut of
 // g234); S47SaroYard rebuilds them with openings. Should they not measure as exported, the housing's cut goes on alone.
 const TArray<FBox> YardBox{FBox(FVector(12.33,2.65,-2.1),FVector(12.63,2.85,-1.9))},Rails=S47SaroYard::RailCutBoxes();
 bool bRails=!Rails.IsEmpty()&&Patch(W,234,1896,YardBox,YardPatch,Rails,S47SaroYard::RailCutTriangles);
 if(!bRails&&!Rails.IsEmpty())UE_LOG(LogTemp,Warning,TEXT("S47: SARO yard readable: the pad's railings in g234 differ from the export; they stay whole"));
 if(!Patch(W,18,72,TArray<FBox>{FBox(FVector(-6.575,2.475,1.875),FVector(-6.225,2.725,2.125)),
    FBox(FVector(-6.575,2.475,-3.125),FVector(-6.225,2.725,-2.875)),
    FBox(FVector(20.725,2.675,5.675),FVector(21.075,2.925,5.925)),
    FBox(FVector(30.225,2.675,5.675),FVector(30.575,2.925,5.925))},ExtPatch)||
    !(bRails||Patch(W,234,1896,YardBox,YardPatch))||
    !Patch(W,314,84,TArray<FBox>{FBox(FVector(-2.175,2.275,10.795),FVector(-1.825,2.525,11.045)),
    FBox(FVector(-6.6,2.22,5.4),FVector(-6.3,2.28,6.))},AnnexPatch))
 {UE_LOG(LogTemp,Warning,TEXT("S47: exterior fixture legacy geometry differs or lacks CPU data; original housings retained"));return Result;}
 const FQuat West=S47Three::Euler(0,-UE_DOUBLE_PI/2,0),Front=FQuat::Identity;
 Result.Add(TEXT("WestSouth"),Make(W,TEXT("WestSouth"),EKind::WallPack,{-6.3,2.6,2},West,Ext));
 Result.Add(TEXT("WestNorth"),Make(W,TEXT("WestNorth"),EKind::WallPack,{-6.3,2.6,-3},West,Ext));
 Result.Add(TEXT("WingWest"),Make(W,TEXT("WingWest"),EKind::WallPack,{20.9,2.8,5.5},Front,Ext));
 // Move clear of the sign backing so the complete mounting plate bears on masonry.
 Result.Add(TEXT("WingEast"),Make(W,TEXT("WingEast"),EKind::WallPack,{30.8,2.8,5.5},Front,Ext));
 Result.Add(TEXT("LabDoor"),Make(W,TEXT("LabDoor"),EKind::WallPack,{12.6,2.58,-2},West,Yard));
 Result.Add(TEXT("AnnexSouth"),Make(W,TEXT("AnnexSouth"),EKind::WallPack,{-2,2.4,10.8},Front,Annex));
 Result.Add(TEXT("FireExit"),Make(W,TEXT("EntranceCanopy"),EKind::Canopy,{-7.05,2.4,5.7},Front,Annex));
 for(const auto& Pair:Result)if(!Pair.Value)
 {
  for(const auto& Built:Result)if(auto* C=Built.Value.Mesh.Get())C->DestroyComponent();
  return {};
 }
 for(const FPatch& P:{ExtPatch,YardPatch,AnnexPatch}){P.Cut->InitResources();P.Component->SetStaticMesh(P.Cut);}
 if(bRails)S47SaroYard::RailsCut(W);
 TArray<FLegacyEntry>& Track=LegacyMap().FindOrAdd(W);
 Track.Reset();
 const auto SlotOf=[](const FName& K)->int32
 {
  if(K==TEXT("WestSouth")||K==TEXT("WestNorth"))return 8;
  if(K==TEXT("WingWest")||K==TEXT("WingEast"))return 9;
  if(K==TEXT("LabDoor"))return 17;
  if(K==TEXT("AnnexSouth"))return 18;
  return 19;
 };
 for(auto& Pair:Result)
 {
  const bool bCanopy=Pair.Key==TEXT("FireExit");
  AttachLensHalo(W,Pair.Value,*Pair.Key.ToString(),bCanopy);
  Track.Add({SlotOf(Pair.Key),bCanopy,Pair.Value});
 }
 UE_LOG(LogTemp,Display,TEXT("S47: detailed exterior fixtures ready=7; exact old housings removed=84tri; retained triangles, collision, materials and RT preserved"));
 return Result;
}
void UpdateLegacyLenses(AS47Web* W)
{
 if(!W)return;
 for(auto It=LegacyMap().CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();
 TArray<FLegacyEntry>* List=LegacyMap().Find(W);
 if(!List||List->IsEmpty())return;
 const int32 Site=W->FloodSet(TEXT("site"));
 FVector EyeUE=FVector::ZeroVector;
 bool bHasEye=false;
 if(const UWorld* World=W->GetWorld())
  if(const APlayerController* PC=World->GetFirstPlayerController();PC&&PC->PlayerCameraManager)
   {EyeUE=PC->PlayerCameraManager->GetCameraLocation();bHasEye=true;}
 for(FLegacyEntry& E:*List)
 {
  UStaticMeshComponent* M=E.Fixture.Mesh.Get();
  UMaterialInstanceDynamic* D=E.Fixture.Lens.Get();
  if(!M||!D)continue;
  FLinearColor Cur=FLinearColor::Black;
  D->GetVectorParameterValue(FMaterialParameterInfo(TEXT("EmissiveFactor")),Cur);
  const float CurPeak=FMath::Max3(Cur.R,Cur.G,Cur.B);
  const bool bShown=M->IsVisible()&&CurPeak>1e-4f;
  if(!bShown)
  {
   if(CurPeak>0.f)D->SetVectorParameterValue(TEXT("EmissiveFactor"),FLinearColor::Black);
   UpdateLensHalo(E.Fixture,false,0.f,FLinearColor::Black,EyeUE,bHasEye,E.bCanopy);
   continue;
  }
  const FLinearColor FloodC=Site>=0?W->FloodCol(Site,E.Slot):FLinearColor::White;
  const float RefPeak=FMath::Max(0.05f,FMath::Max3(FloodC.R,FloodC.G,FloodC.B));
  const float Power=FMath::Clamp(CurPeak/(1.5f*RefPeak),0.f,1.5f);
  const FLinearColor Hue=Cur/CurPeak;
  D->SetVectorParameterValue(TEXT("EmissiveFactor"),Hue*(LensHdrGain*Power));
  UpdateLensHalo(E.Fixture,true,Power,Hue,EyeUE,bHasEye,E.bCanopy);
 }
}
}
