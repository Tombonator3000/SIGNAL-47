#include "S47FarmDressing.h"
#include "S47FabFactory.h"
#include "S47FarmBuildings.h"
#include "S47FarmHouse.h"
#include "S47FarmHouseV2.h"
#include "S47FarmWindmill.h"
#include "S47FarmWorld.h"
#include "S47HighwayLandscape.h"
#include "S47Three.h"
#include "S47Web.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"

namespace
{
 struct FPropRow{const TCHAR* Name;const TCHAR* Mesh;double X,Z,Yaw;int32 Flags;double Cull;};
 struct FRunRow{const TCHAR* Name;const TCHAR* Mesh;double X0,Z0,X1,Z1,Span;int32 Flags;double Cull;};
 struct FSetRow{const TCHAR* Name;const TCHAR* Mesh;const TCHAR* Site;const TCHAR* When;int32 Flags;double Cull;};
 struct FSolidRow{bool bCircle;double A,B,C,D;const TCHAR* Owner;};
 struct FClearRow{double X,Z,R;const TCHAR* What;};
#include "S47FarmDressingRows.inl"
#include "S47FarmDressingFabRows.inl"
 constexpr int32 Cover=1,Fit=2,NoShadow=4,Open=8;
 const TCHAR* const PostMesh=TEXT("/Game/Lived/Farmyard/SM_Yard_FencePost.SM_Yard_FencePost");
 const TCHAR* const OwnPrefix=TEXT("/Game/Lived/Farmyard/");
 enum class EKind:uint8{Prop,Run,Set,Post};
 // Road: where its origin stands. Pivot: the point of the mesh that stands there (the origin, or for another kit's mesh the middle of its foot).
 struct FPiece{TWeakObjectPtr<UStaticMeshComponent> C;FString Name;EKind Kind=EKind::Prop;int32 Flags=0;bool bFab=false;FVector Road=FVector::ZeroVector,Pivot=FVector::ZeroVector,Scale=FVector::OneVector;double Pitch=0,Yaw=0;};
 TArray<FPiece> Pieces;TWeakObjectPtr<AS47Web> Built,Applied;FString AppliedArea;bool bAppliedOn=false,bAppliedFab=false;int32 Expected=0,Failed=0;
 bool Off(){static const bool bOff=FParse::Param(FCommandLine::Get(),TEXT("S47FarmDressingOff"));return bOff;}
 bool Has(const TCHAR* Mesh){return FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Mesh)));}
 const S47FarmBuildings::FSite* SiteNamed(const TCHAR* Name)
 {
  for(const S47FarmBuildings::FSite& S:S47FarmBuildings::Sites())if(FCString::Stricmp(S.Name,Name)==0)return &S;
  return nullptr;
 }
 // Which house stands is asked when the farm is built (S47FarmHouseV2::Has is read then, and tests force the reserve): the one-storey
 // house's set hangs on its plan's walls, the two-storey shell's on plan.py's.
 bool SetStands(const FSetRow& Row)
 {
  if(Off()||!Has(Row.Mesh)||!S47FarmBuildings::Available()||!SiteNamed(Row.Site))return false;
  if(FCString::Stricmp(Row.When,TEXT("v1"))==0)return S47FarmHouse::HasModel()&&!S47FarmHouseV2::Has();
  if(FCString::Stricmp(Row.When,TEXT("v2"))==0)return S47FarmHouseV2::Has();
  return true;
 }
 // The rows whose own mesh is imported, by name: each stands or not by itself, and its solids with it. (A set of the house carries no
 // solid, so which house stands does not come into this.)
 const TSet<FString>& Standing()
 {
  static const TSet<FString> Data=[]
  {
   TSet<FString> Out;if(Off())return Out;
   for(const FPropRow& R:PropRows)if(Has(R.Mesh))Out.Add(R.Name);
   for(const FPropRow& R:FabPropRows)if(Has(R.Mesh))Out.Add(R.Name); // FAB-FACTORY-20261120: imported; drawn only while S47FabFactory::On()
   for(const FRunRow& R:RunRows)if(Has(R.Mesh))Out.Add(R.Name);
   for(const FSetRow& R:SetRows)if(Has(R.Mesh)&&S47FarmBuildings::Available()&&SiteNamed(R.Site))Out.Add(R.Name);
   return Out;
  }();
  return Data;
 }
 // FAB-FACTORY-20261120: the generated rows and the FAB pack's hand-written ones together, for the checks.
 const TArray<FPropRow>& AllProps(){static const TArray<FPropRow> A=[]{TArray<FPropRow> O(PropRows,UE_ARRAY_COUNT(PropRows));O.Append(FabPropRows,UE_ARRAY_COUNT(FabPropRows));return O;}();return A;}
 // FIT-SOLIDS-20261125 (Looks M6, the farm: "drive saro#381" the hay rake's one circle 47 % bare, "#386" the bale stack's circle a
 // metre past its end): layout.py's circles on the rake's wheels and along the stack in the place of those rows' own.
 TAutoConsoleVariable<int32> CvFitSolids(TEXT("s47.farm.FitSolids"),1,
  TEXT("FIT-SOLIDS-20261125: 1 the farmyard's hay rake holds the truck and one on foot by circles on its five wheels, its tyres and its drawbar (0.6 m round, along the slanted row), and the bale stack by three circles along it that end with it (1.3 m round); 0 the rake's one 1.6 m circle and the stack's three 1.5 m circles reaching a metre past its ends, as before. Read once, when the farm's lists are first made."));
 bool Fitted(const TCHAR* Owner){for(const TCHAR* F:FitOwners)if(FCString::Strcmp(F,Owner)==0)return true;return false;}
 const TArray<FSolidRow>& AllSolids()
 {
  static const TArray<FSolidRow> A=[]
  {
   const bool bFit=CvFitSolids.GetValueOnAnyThread()!=0;TArray<FSolidRow> O;
   for(const FSolidRow& R:SolidRows)if(!bFit||!Fitted(R.Owner))O.Add(R);
   if(bFit)O.Append(FitSolidRows,UE_ARRAY_COUNT(FitSolidRows));
   O.Append(FabSolidRows,UE_ARRAY_COUNT(FabSolidRows));return O;
  }();
  return A;
 }
  bool FabRow(const FString& Name){for(const FPropRow& R:FabPropRows)if(Name==R.Name)return true;return false;}
 void DitchBasis(FVector2D& OutCenter,FVector2D& OutAcross,FVector2D& OutDir,double& OutYawDeg)
 {
  OutCenter=FVector2D(86.5,228.5);
  const FVector2D Shed(84.5,206.5);
  OutDir=(OutCenter-Shed).GetSafeNormal();
  OutAcross=FVector2D(OutDir.Y,-OutDir.X);
  OutYawDeg=FMath::RadiansToDegrees(FMath::Atan2(OutAcross.Y,OutAcross.X));
 }
 TArray<FSolidRow> DitchBermSolids()
 {
  FVector2D Center,Across,Dir;double YawDeg=0;
  DitchBasis(Center,Across,Dir,YawDeg);
  TArray<FSolidRow> Out;
  for(const double U:{-1.6,0.,1.6})
  {
   const FVector2D Pt=Center+Across*U;
   Out.Add({true,Pt.X,Pt.Y,0.65,0,TEXT("ditch")});
  }
  return Out;
 }
 UMaterialInterface* LoadDitchMat(AS47Web* W,const TArray<const TCHAR*>& Paths,uint32 FallbackRgb,float FallbackRough)
 {
  for(const TCHAR* Path:Paths)if(Has(Path))if(auto* Loaded=LoadObject<UMaterialInterface>(nullptr,Path))return Loaded;
  if(auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque")))
  {
   auto* Mid=UMaterialInstanceDynamic::Create(Base,W);
   Mid->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(FallbackRgb));
   Mid->SetScalarParameterValue(TEXT("Roughness"),FallbackRough);
   Mid->SetScalarParameterValue(TEXT("NativeLighting"),1.f);
   return Mid;
  }
  return nullptr;
 }
 UMaterialInterface* DitchTintMat(AS47Web* W,uint32 Rgb,float Rough)
 {
  if(auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque")))
  {
   auto* Mid=UMaterialInstanceDynamic::Create(Base,W);
   Mid->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Rgb));
   Mid->SetScalarParameterValue(TEXT("Roughness"),Rough);
   Mid->SetScalarParameterValue(TEXT("NativeLighting"),1.f);
   return Mid;
  }
  return nullptr;
 }
 void Setup(AS47Web* W,UStaticMeshComponent* C,UStaticMesh* Mesh,const FString& Node,int32 Flags,double Cull)
 {
  C->SetupAttachment(W->GetRootComponent());C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);
  // Big enough to hide behind: a ray and a look stop at it, as at the buildings' walls. What holds feet and wheels is Solids().
  if(Flags&Cover){C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);}
  C->SetReceivesDecals(false);C->SetCastShadow(!(Flags&NoShadow));
  if(Cull>0)C->SetCullDistance(float(Cull*100));
  C->ComponentTags.Add(S47FarmDressing::Tag());
  C->SetVisibility(false);C->RegisterComponent();W->AdoptNode(C,INDEX_NONE,Node);
 }
 void BuildDitch(AS47Web* W)
 {
  UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
  UStaticMesh* Cyl=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
  UStaticMesh* Ball=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
  if(!Cube)return;
  UMaterialInterface* EarthMat=LoadDitchMat(W,{TEXT("/Game/FarmBuildings/Materials/M_Farm_Dirt.M_Farm_Dirt"),TEXT("/Game/CalicheStreet/Ground/Materials/M_CS_CalicheSoil.M_CS_CalicheSoil")},0x6f5b46,0.95f);
  UMaterialInterface* SoilMat=LoadDitchMat(W,{TEXT("/Game/CalicheStreet/Ground/Materials/M_CS_CalicheSoil.M_CS_CalicheSoil"),TEXT("/Game/FarmBuildings/Materials/M_Farm_Dirt.M_Farm_Dirt")},0x7d6850,0.96f);
  UMaterialInterface* LipMat=LoadDitchMat(W,{TEXT("/Game/CalicheStreet/Ground/Materials/M_CS_DryPlant.M_CS_DryPlant"),TEXT("/Game/CalicheStreet/Ground/Materials/M_CS_PeaGravel.M_CS_PeaGravel")},0x5e5742,0.94f);
  UMaterialInterface* ConcreteMat=LoadDitchMat(W,{TEXT("/Game/FarmBuildings/Materials/M_Farm_Concrete.M_Farm_Concrete"),TEXT("/Game/CalicheStreet/Ground/Materials/M_CS_Limestone.M_CS_Limestone")},0x8a857c,0.9f);
  UMaterialInterface* CulvertMat=LoadDitchMat(W,{TEXT("/Game/Lived/Farmyard/Materials/M_Yard_Galv.M_Yard_Galv"),TEXT("/Game/FarmBuildings/Materials/M_Farm_Concrete.M_Farm_Concrete")},0x6e7378,0.65f);
  UMaterialInterface* TroughMat=DitchTintMat(W,0x1d1915,0.98f);
  UMaterialInterface* ShadowMat=LoadDitchMat(W,{TEXT("/Game/Lived/Farmyard/Materials/M_Yard_Black.M_Yard_Black")},0x0c0b0a,0.98f);
  if(!TroughMat)TroughMat=EarthMat;
  if(!ShadowMat)ShadowMat=TroughMat;
  FVector2D Center,Across,Dir;double DitchYaw=0;
  DitchBasis(Center,Across,Dir,DitchYaw);
  int32 PartSeq=0;
  auto AddPart=[&](UStaticMesh* Mesh,UMaterialInterface* Mat,double U,double V,double HOff,const FVector& ScaleM,int32 PieceFlags,double PitchDeg=0.,double ExtraYaw=0.)
  {
   if(!Mesh)return;
   ++Expected;
   auto* Comp=NewObject<UStaticMeshComponent>(W);
   Setup(W,Comp,Mesh,FString::Printf(TEXT("farm:dressing:ditch_%d"),PartSeq++),PieceFlags,320.);
   if(Mat)Comp->SetMaterial(0,Mat);
   const FVector2D XZ=Center+Across*U+Dir*V;
   const double GroundY=S47FarmWorld::FloorRoad(XZ.X,XZ.Y);
   FPiece Piece;
   Piece.C=Comp;Piece.Name=TEXT("ditch");Piece.Kind=EKind::Run;Piece.Flags=PieceFlags;
   Piece.Road=FVector(XZ.X,GroundY+HOff,XZ.Y);
   Piece.Scale=ScaleM;Piece.Pitch=PitchDeg;Piece.Yaw=DitchYaw+ExtraYaw;
   Pieces.Add(Piece);
  };
  // Earthen roadside berm on the shed-facing side (cover + sight-line break when crouched behind it).
  AddPart(Cube,EarthMat,0.,0.,0.24,FVector(6.0,1.35,0.96),Cover);
  AddPart(Cube,SoilMat,0.,-0.04,0.68,FVector(5.2,0.72,0.36),Cover);
  AddPart(Cube,EarthMat,-2.85,0.,0.14,FVector(1.1,1.15,0.62),Cover,14.);
  AddPart(Cube,EarthMat,2.85,0.,0.14,FVector(1.1,1.15,0.62),Cover,-14.);
  // Dark sunken trough floor (walkable, no solid collision) + deep center shadow channel.
  AddPart(Cube,TroughMat,0.,1.65,0.005,FVector(6.8,1.65,0.04),Open|NoShadow);
  AddPart(Cube,ShadowMat,0.,1.65,0.018,FVector(6.4,0.95,0.025),Open|NoShadow);
  // Outer ditch lip / dry roadside grass-earth rim.
  AddPart(Cube,LipMat,0.,2.62,0.06,FVector(6.4,0.75,0.42),Open);
  // Sunken culvert mouth & concrete headwall collar at the west end of the trough.
  if(Cyl)
  {
   AddPart(Cyl,CulvertMat,-2.65,1.65,0.24,FVector(0.68,0.68,1.45),Open,90.);
   AddPart(Cyl,ShadowMat,-2.05,1.65,0.24,FVector(0.58,0.58,0.35),Open|NoShadow,90.);
  }
  AddPart(Cube,ConcreteMat,-1.92,1.65,0.22,FVector(0.24,1.15,0.72),Cover);
  // Low roadside stones along the berm toe and outer ditch lip.
  if(Ball)
  {
   for(const double StoneU:{-1.1,0.4,1.7})AddPart(Ball,ConcreteMat,StoneU,0.76,0.05,FVector(0.38,0.28,0.20),Open,0.,StoneU*27.);
   for(const double StoneU:{-0.6,1.2,2.3})AddPart(Ball,LipMat,StoneU,2.35,0.04,FVector(0.34,0.26,0.18),Open,0.,StoneU*41.);
  }
 }
 bool Add(AS47Web* W,const TCHAR* Name,EKind Kind,const TCHAR* Path,int32 Flags,double Cull,FPiece& Out)
 {
  ++Expected;
  auto* Mesh=LoadObject<UStaticMesh>(nullptr,Path);
  if(!Mesh){++Failed;UE_LOG(LogTemp,Error,TEXT("S47: farm dressing %s is imported and did not load (%s)"),Name,Path);return false;}
  auto* C=NewObject<UStaticMeshComponent>(W);
  Setup(W,C,Mesh,FString::Printf(TEXT("farm:dressing:%s%s"),Name,Kind==EKind::Post?TEXT(":post"):TEXT("")),Flags,Cull);
  Out=FPiece();Out.C=C;Out.Name=Name;Out.Kind=Kind;Out.Flags=Flags;
  if(Flags&Fit)
  {
   // Another kit's mesh: its own origin and facing are not ours. Stood on the foot of its bounds, its long side along the row's yaw.
   const FBox B=Mesh->GetBoundingBox();const FVector Mid=B.GetCenter();
   Out.Pivot=FVector(Mid.X,Mid.Y,B.Min.Z);if(B.GetSize().Y>B.GetSize().X)Out.Yaw=-90;
  }
  return true;
 }
 void Build(AS47Web* W)
 {
  if(Built==W)return;Built=W;Pieces.Reset();Applied.Reset();Expected=0;Failed=0;
  if(!S47FarmDressing::Available())return;
  const bool bBaked=W->HasBakedOutposts();
  const TSet<FString>& Stand=Standing();
  if(!bBaked)for(const FPropRow& R:PropRows)
  {
   if(!Stand.Contains(R.Name))continue;
   FPiece P;if(!Add(W,R.Name,EKind::Prop,R.Mesh,R.Flags,R.Cull,P))continue;
   P.Road=FVector(R.X,S47FarmWorld::FloorRoad(R.X,R.Z),R.Z);P.Yaw+=-R.Yaw;Pieces.Add(P);
  }
  // FAB-FACTORY-20261120: built whenever the pack is here, drawn while s47.fab.Factory is on; the moss of the pack's material off.
  for(const FPropRow& R:FabPropRows)
  {
   if(!Stand.Contains(R.Name))continue;
   FPiece P;if(!Add(W,R.Name,EKind::Prop,R.Mesh,R.Flags,R.Cull,P))continue;
   P.bFab=true;S47FabFactory::MossOff(P.C.Get());
   P.Road=FVector(R.X,S47FarmWorld::FloorRoad(R.X,R.Z),R.Z);P.Yaw+=-R.Yaw;Pieces.Add(P);
  }
  if(!bBaked)for(const FRunRow& R:RunRows)
  {
   // Whole spans from one end to the other, each a little longer or shorter than the mesh so they meet, each tipped to the next one's
   // ground. One component a run, the spans its instances: a fence of thirty spans is one thing to draw and to cull.
   if(!Stand.Contains(R.Name))continue;
   const FVector2D A(R.X0,R.Z0),B(R.X1,R.Z1);const double Len=FVector2D::Distance(A,B);if(Len<.1||R.Span<=0)continue;
   ++Expected;
   auto* Mesh=LoadObject<UStaticMesh>(nullptr,R.Mesh);
   if(!Mesh){++Failed;UE_LOG(LogTemp,Error,TEXT("S47: farm dressing %s is imported and did not load (%s)"),R.Name,R.Mesh);continue;}
   const int32 Count=FMath::Max(1,FMath::RoundToInt32(Len/R.Span));const double Step=Len/Count;const FVector2D Dir=(B-A)/Len;
   const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(Dir.Y,Dir.X)),Base=S47FarmWorld::FloorRoad(A.X,A.Y);
   auto* H=NewObject<UHierarchicalInstancedStaticMeshComponent>(W);
   Setup(W,H,Mesh,FString::Printf(TEXT("farm:dressing:%s"),R.Name),R.Flags,R.Cull);
   if(R.Cull>0)H->SetCullDistances(0,int32(R.Cull*100));
   for(int32 I=0;I<Count;++I)
   {
    const FVector2D At=A+Dir*(Step*I),Next=A+Dir*(Step*(I+1));
    const double Y0=S47FarmWorld::FloorRoad(At.X,At.Y),Y1=S47FarmWorld::FloorRoad(Next.X,Next.Y);
    // In the run's own frame: x along it, z up.
    H->AddInstance(FTransform(FRotator(FMath::RadiansToDegrees(FMath::Atan2(Y1-Y0,Step)),0,0),FVector(Step*I*100,0,(Y0-Base)*100),FVector(FMath::Sqrt(Step*Step+(Y1-Y0)*(Y1-Y0))/R.Span,1,1)),false);
   }
   FPiece P;P.C=H;P.Name=R.Name;P.Kind=EKind::Run;P.Flags=R.Flags;P.Road=FVector(A.X,Base,A.Y);P.Yaw=Yaw;Pieces.Add(P);
   // A wire fence ends on a post of its own.
   if(FCString::Strstr(R.Mesh,TEXT("BarbedSpan"))&&Has(PostMesh))
   {
    FPiece Post;if(Add(W,R.Name,EKind::Post,PostMesh,R.Flags,R.Cull,Post)){Post.Road=FVector(B.X,S47FarmWorld::FloorRoad(B.X,B.Y),B.Y);Post.Yaw=Yaw;Pieces.Add(Post);}
   }
  }
  if(!bBaked)for(const FSetRow& R:SetRows)
  {
   if(!SetStands(R))continue;
   const S47FarmBuildings::FSite* Site=SiteNamed(R.Site);
   FPiece P;if(!Add(W,R.Name,EKind::Set,R.Mesh,R.Flags,R.Cull,P))continue;
   // Exactly where S47FarmWorld puts the building itself: the set is modelled in the building's own metres.
   P.Road=S47FarmBuildings::Anchor(*Site);P.Yaw=FMath::RadiansToDegrees(-Site->Yaw);Pieces.Add(P);
  }
  if(!bBaked)BuildDitch(W);
  UE_LOG(LogTemp,Display,TEXT("S47: farm dressing: %d of %d pieces placed (%d props, %d runs, %d sets in the tables; %d rows imported); %d solids; house set %s"),
   Pieces.Num(),Expected,int32(UE_ARRAY_COUNT(PropRows)),int32(UE_ARRAY_COUNT(RunRows)),int32(UE_ARRAY_COUNT(SetRows)),Stand.Num(),S47FarmDressing::Solids().Num(),S47FarmHouseV2::Has()?TEXT("V2"):TEXT("v1"));
 }
 bool Reaches(const FSolidRow& S,double X,double Z,double R)
 {
  if(S.bCircle)return FMath::Square(S.A-X)+FMath::Square(S.B-Z)<FMath::Square(S.C+R);
  const double Dx=X-FMath::Clamp(X,S.A,S.B),Dz=Z-FMath::Clamp(Z,S.C,S.D);return Dx*Dx+Dz*Dz<R*R;
 }
 // A solid against a rectangle widened by Margin.
 bool Meets(const FSolidRow& S,const FBox2D& B,double Margin)
 {
  if(!S.bCircle)return S.A<B.Max.X+Margin&&S.B>B.Min.X-Margin&&S.C<B.Max.Y+Margin&&S.D>B.Min.Y-Margin;
  const double Dx=S.A-FMath::Clamp(S.A,B.Min.X,B.Max.X),Dz=S.B-FMath::Clamp(S.B,B.Min.Y,B.Max.Y);return Dx*Dx+Dz*Dz<FMath::Square(S.C+Margin);
 }
}

namespace S47FarmDressing
{
 FName Tag(){static const FName Name(TEXT("S47FarmDressing"));return Name;}

 bool Available(){return Standing().Num()>0;}

 const TArray<FSolid>& Solids()
 {
  // FAB-FACTORY-20261120: with the FAB pack's rows while they are drawn (S47FabFactory::On, read as an area's lists are made).
  const auto Make=[](bool bFab)
  {
   TArray<FSolid> Out;const TSet<FString>& Stand=Standing();
   for(const FSolidRow& R:AllSolids())
   {
    if(!Stand.Contains(R.Owner))continue; // (its own thing is not imported: nothing unseen holds anyone)
    if(!bFab&&FabRow(R.Owner))continue;
    FSolid S;S.bCircle=R.bCircle;
    if(R.bCircle){S.X=R.A;S.Z=R.B;S.R=R.C;}else{S.MinX=R.A;S.MaxX=R.B;S.MinZ=R.C;S.MaxZ=R.D;}
    Out.Add(S);
   }
   if(!Off()&&S47FarmDressing::Available())
   {
    for(const FSolidRow& R:DitchBermSolids())
    {
     FSolid S;S.bCircle=true;S.X=R.A;S.Z=R.B;S.R=R.C;
     Out.Add(S);
    }
   }
   return Out;
  };
  static const TArray<FSolid> Plain=Make(false),WithFab=Make(true);
  return S47FabFactory::On()?WithFab:Plain;
 }

 bool Covers(double RoadX,double RoadZ,double Margin)
 {
  for(const FSolid& S:Solids())
  {
   if(S.bCircle){if(FMath::Square(S.X-RoadX)+FMath::Square(S.Z-RoadZ)<FMath::Square(S.R+Margin))return true;}
   else if(RoadX>S.MinX-Margin&&RoadX<S.MaxX+Margin&&RoadZ>S.MinZ-Margin&&RoadZ<S.MaxZ+Margin)return true;
  }
  return false;
 }

 void Reconcile(AS47Web* W,bool bOn)
 {
  if(!W)return;Build(W);
  const FString& Area=W->Area();
  const bool bFab=S47FabFactory::On();
  if(Applied==W&&AppliedArea==Area&&bAppliedOn==bOn&&bAppliedFab==bFab)return;
  Applied=W;AppliedArea=Area;bAppliedOn=bOn;bAppliedFab=bFab;
  const bool bDraw=bOn&&S47HighwayLandscape::Exterior(Area);const double Turn=Area==TEXT("station01")?90:0;
  for(const FPiece& P:Pieces)if(auto* C=P.C.Get())
  {
   const FRotator Rot(P.Pitch,P.Yaw+Turn,0);
   C->SetWorldScale3D(P.Scale);C->SetWorldRotation(Rot);
   C->SetWorldLocation(S47Three::ToUE(S47FarmWorld::RoadToArea(Area,P.Road))-Rot.RotateVector(P.Pivot*P.Scale));
   // Nothing that is not drawn stops a ray: in an interior area the farm is not there at all.
   const bool bThis=!P.bFab||bFab;
   C->SetVisibility(bDraw&&bThis);C->SetHiddenInGame(!bOn||!bThis);C->SetCollisionEnabled(bDraw&&bThis&&(P.Flags&Cover)?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
  }
 }

 int32 Shown()
 {
  int32 N=0;for(const FPiece& P:Pieces)if(const auto* C=P.C.Get())N+=C->IsVisible()?1:0;return N;
 }

 bool SelfTest(TArray<FString>& Lines)
 {
  int32 Faults=0;FString First;
  const auto Fault=[&](const FString& Why){++Faults;if(First.IsEmpty())First=Why;};
  TArray<FSolidRow> CheckedSolids=AllSolids();
  CheckedSolids.Append(DitchBermSolids());
  // 1. The tables, whether or not anything is imported: nothing that holds feet or wheels reaches into what the game uses (layout.py's list).
  for(const FSolidRow& S:CheckedSolids)
  {
   const double X0=S.bCircle?S.A-S.C:S.A,X1=S.bCircle?S.A+S.C:S.B,Z0=S.bCircle?S.B-S.C:S.C,Z1=S.bCircle?S.B+S.C:S.D;
   if(X0<27||X1>161||Z0<150||Z1>268)Fault(FString::Printf(TEXT("%s's solid at %.1f, %.1f lies outside the farm's open ground"),S.Owner,X0,Z0));
   for(const FClearRow& K:ClearRows)if(Reaches(S,K.X,K.Z,K.R))Fault(FString::Printf(TEXT("%s's solid reaches into %s at %.1f, %.1f"),S.Owner,K.What,K.X,K.Z));
   bool bOwner=FCString::Strcmp(S.Owner,TEXT("ditch"))==0;
   for(const FPropRow& R:AllProps())bOwner|=FCString::Strcmp(R.Name,S.Owner)==0;
   for(const FRunRow& R:RunRows)bOwner|=FCString::Strcmp(R.Name,S.Owner)==0;
   for(const FSetRow& R:SetRows)bOwner|=FCString::Strcmp(R.Name,S.Owner)==0;
   if(!bOwner)Fault(FString::Printf(TEXT("a solid belongs to %s, which is no row"),S.Owner));
  }
  // 2. The farm as the code has it now, not as layout.py copied it: the barn's aisle, the ranch road, the feed shed's doorway, the
  // windmill and its tank, both houses (the one-storey pad; V2's whole footprint with its outside stair) and every ground-floor door of
  // both, a walker's width to each side of it.
  constexpr double Walker=.27;
  for(const FSolidRow& S:CheckedSolids)
  {
   for(double Y=-8;Y<=5;Y+=.25){const FVector P=S47FarmBuildings::BarnPoint(1.3,Y);if(Reaches(S,P.X,P.Z,Walker+.3)){Fault(FString::Printf(TEXT("%s's solid stands in the barn's aisle"),S.Owner));break;}}
   for(double X=27;X<=126;X+=.5)if(Reaches(S,X,196+(X-15)*.012+FMath::Sin(X*.021)*1.2,2.2)){Fault(FString::Printf(TEXT("%s's solid stands in the ranch road at x %.0f"),S.Owner,X));break;}
   const FBox2D Shed=S47FarmBuildings::ShedDoorway();
   if(Meets(S,Shed,1.2))Fault(FString::Printf(TEXT("%s's solid stands in the feed shed's doorway"),S.Owner));
   for(const FBox2D& Foot:S47FarmWindmill::Footprints())if(Meets(S,Foot,.3))Fault(FString::Printf(TEXT("%s's solid stands in the windmill's foot"),S.Owner));
   const FVector3d Tank=S47FarmWindmill::TankRound();
   if(Reaches(S,Tank.X,Tank.Y,Tank.Z+.3))Fault(FString::Printf(TEXT("%s's solid stands in the stock tank"),S.Owner));
   const double Cx=S.bCircle?S.A:(S.A+S.B)*.5,Cz=S.bCircle?S.B:(S.C+S.D)*.5;
   if(S47FarmHouse::OnPad(Cx,Cz,0))Fault(FString::Printf(TEXT("%s's solid stands on the house's pad"),S.Owner));
   for(const FBox2D& Box:S47FarmHouseV2::TruckBoxes())if(Meets(S,Box,.1))Fault(FString::Printf(TEXT("%s's solid reaches into Alderete V2 (%.1f to %.1f, %.1f to %.1f)"),S.Owner,Box.Min.X,Box.Max.X,Box.Min.Y,Box.Max.Y));
   TArray<S47FarmHouse::FDoorPlan> Doors=S47FarmHouseV2::DoorPlans();Doors.Append(S47FarmHouse::DoorPlans());
   const double Pad=S47FarmHouse::PadY();
   for(const S47FarmHouse::FDoorPlan& D:Doors)
   {
    if(FMath::Abs(D.From.Y-Pad)>1)continue; // (upstairs: D07 opens on the stair's landing, inside V2's own box)
    const FVector2D A(D.From.X,D.From.Z),B(D.To.X,D.To.Z),Mid=(A+B)*.5,Along=(B-A).GetSafeNormal(),Out(-Along.Y,Along.X);
    for(const double K:{-1.2,0.,1.2}){const FVector2D P=Mid+Out*K;if(Reaches(S,P.X,P.Y,.75)){Fault(FString::Printf(TEXT("%s's solid stands in the way of the door %s"),S.Owner,*D.Name));break;}}
   }
  }
  bool bRuns=true;for(const FRunRow& R:RunRows)bRuns&=R.Span>0&&FVector2D::Distance(FVector2D(R.X0,R.Z0),FVector2D(R.X1,R.Z1))>=R.Span*.5;
  if(!bRuns)Fault(TEXT("a run is shorter than half a span"));
  if(S47FarmBuildings::Available())for(const FSetRow& R:SetRows)if(!SiteNamed(R.Site))Fault(FString::Printf(TEXT("the set %s names a building that is not there (%s)"),R.Name,R.Site));
  // 3. What is imported. Some of our own meshes there and others not is half an import: say so. Another kit's mesh that is missing only
  // leaves its own row out.
  int32 Own=0,OwnHave=0,Rows=0,RowsHave=0;const TCHAR* Missing=nullptr;
  const auto Count=[&](const TCHAR* Mesh){++Rows;const bool bHave=Has(Mesh);RowsHave+=bHave?1:0;if(FCString::Strncmp(Mesh,OwnPrefix,FCString::Strlen(OwnPrefix))==0){++Own;OwnHave+=bHave?1:0;if(!bHave&&!Missing)Missing=Mesh;}};
  for(const FPropRow& R:PropRows)Count(R.Mesh);
  for(const FRunRow& R:RunRows)Count(R.Mesh);
  for(const FSetRow& R:SetRows)Count(R.Mesh);
  Count(PostMesh);
  if(OwnHave>0&&OwnHave<Own)Fault(FString::Printf(TEXT("%d of %d own meshes are imported; missing %s"),OwnHave,Own,Missing));
  // 4. What stands in the world, when one has been built: every imported row placed, and each thing's solids under the thing itself
  // (by the mesh's own bounds: a prop moved in the table without its solids, or a mesh whose origin is not where the row thinks).
  int32 Placed=0,Measured=0;
  if(Built.IsValid()&&!Built->HasBakedOutposts()&&!Off())
  {
   for(const FPiece& P:Pieces)Placed+=P.C.IsValid()?1:0;
   if(Failed>0||Placed!=Expected)Fault(FString::Printf(TEXT("%d of %d imported pieces are placed (%d did not load)"),Placed,Expected,Failed));
   if(OwnHave>0&&Expected==0)Fault(TEXT("meshes are imported and no row places"));
   for(const FPiece& P:Pieces)
   {
    const UStaticMeshComponent* C=P.C.Get();if(!C||!C->GetStaticMesh()||P.Kind==EKind::Run||P.Kind==EKind::Post)continue;
    const FBox B=C->GetStaticMesh()->GetBoundingBox();const FVector Off2=FRotator(0,P.Yaw,0).RotateVector((B.GetCenter()-P.Pivot)*P.Scale);
    const double Cx=P.Road.X+Off2.X/100,Cz=P.Road.Z+Off2.Y/100,Reach=FVector2D(B.GetExtent().X,B.GetExtent().Y).Size()/100,High=B.GetSize().Z/100;
    int32 Mine=0;
    for(const FSolidRow& S:AllSolids())
    {
     if(P.Name!=S.Owner)continue;++Mine;
     const double Sx=S.bCircle?S.A:(S.A+S.B)*.5,Sz=S.bCircle?S.B:(S.C+S.D)*.5;
     if(FVector2D::Distance(FVector2D(Sx,Sz),FVector2D(Cx,Cz))>Reach+.5)Fault(FString::Printf(TEXT("%s's solid at %.1f, %.1f is not under its mesh (middle %.1f, %.1f, reach %.1f)"),*P.Name,Sx,Sz,Cx,Cz,Reach));
    }
    ++Measured;
    // Wide and high enough to walk into, and not something one walks through or under by design: it must hold.
    if(P.Kind==EKind::Prop&&!(P.Flags&Open)&&Mine==0&&FMath::Min(B.GetExtent().X,B.GetExtent().Y)/100>=.3&&Reach>=.6&&High>=.5)
     Fault(FString::Printf(TEXT("%s is %.1f m across and %.1f m high and has no solid"),*P.Name,Reach*2,High));
   }
  }
  if(!Off()&&S47FarmDressing::Available())
  {
   FVector2D DitchC,DitchA,DitchD;double DitchY=0;
   DitchBasis(DitchC,DitchA,DitchD,DitchY);
   const FVector2D Trough=DitchC+DitchD*1.65;
   if(!Covers(DitchC.X,DitchC.Y,0.))Fault(TEXT("the roadside ditch berm solid is missing"));
   if(Covers(Trough.X,Trough.Y,.35))Fault(TEXT("the roadside ditch trough stands inside a solid"));
  }
  const bool bOK=Faults==0;
  Lines.Add(FString::Printf(TEXT("%s farm dressing: %d props, %d runs, %d sets, %d solids against %d places and the live barn, road, sheds, windmill, both houses and their doors; %d of %d rows imported (%d of %d own); %s; faults %d%s%s"),
   bOK?TEXT("PASS"):TEXT("FAIL"),int32(UE_ARRAY_COUNT(PropRows)),int32(UE_ARRAY_COUNT(RunRows)),int32(UE_ARRAY_COUNT(SetRows)),int32(UE_ARRAY_COUNT(SolidRows)),int32(UE_ARRAY_COUNT(ClearRows)),
   RowsHave,Rows,OwnHave,Own,
   Off()?TEXT("-S47FarmDressingOff"):!Built.IsValid()?TEXT("no world built yet"):*FString::Printf(TEXT("%d of %d placed, %d measured against their solids, house set %s"),Placed,Expected,Measured,S47FarmHouseV2::Has()?TEXT("V2"):TEXT("v1")),
   Faults,First.IsEmpty()?TEXT(""):TEXT(": "),*First));
  return bOK;
 }
}
