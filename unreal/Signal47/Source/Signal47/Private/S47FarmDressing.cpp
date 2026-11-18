#include "S47FarmDressing.h"
#include "S47FarmBuildings.h"
#include "S47FarmHouse.h"
#include "S47FarmHouseV2.h"
#include "S47FarmWorld.h"
#include "S47HighwayLandscape.h"
#include "S47Three.h"
#include "S47Web.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"

namespace
{
 struct FPropRow{const TCHAR* Name;const TCHAR* Mesh;double X,Z,Yaw;int32 Flags;double Cull;};
 struct FRunRow{const TCHAR* Name;const TCHAR* Mesh;double X0,Z0,X1,Z1,Span;int32 Flags;double Cull;};
 struct FSetRow{const TCHAR* Name;const TCHAR* Mesh;const TCHAR* Site;int32 Flags;double Cull;};
 struct FSolidRow{bool bCircle;double A,B,C,D;};
 struct FClearRow{double X,Z,R;const TCHAR* What;};
#include "S47FarmDressingRows.inl"
 constexpr int32 Cover=1,Fit=2,NoShadow=4;
 // Road: where its origin stands. Pivot: the point of the mesh that stands there (the origin, or for another kit's mesh the middle of its foot).
 struct FPiece{TWeakObjectPtr<UStaticMeshComponent> C;FVector Road=FVector::ZeroVector,Pivot=FVector::ZeroVector,Scale=FVector::OneVector;double Pitch=0,Yaw=0;bool bCover=false;};
 TArray<FPiece> Pieces;TWeakObjectPtr<AS47Web> Built,Applied;FString AppliedArea;bool bAppliedOn=false;
 bool Off(){static const bool bOff=FParse::Param(FCommandLine::Get(),TEXT("S47FarmDressingOff"));return bOff;}
 bool Has(const TCHAR* Mesh){return FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Mesh)));}
 const S47FarmBuildings::FSite* SiteNamed(const TCHAR* Name)
 {
  for(const S47FarmBuildings::FSite& S:S47FarmBuildings::Sites())if(FCString::Stricmp(S.Name,Name)==0)return &S;
  return nullptr;
 }
 // The house's set hangs on the walls of the one-storey house (S47FarmHouse's plan). Tom's two-storey shell (ALDERETE-V2) has other walls.
 bool SetStands(const FSetRow& Row)
 {
  if(!S47FarmBuildings::Available()||!SiteNamed(Row.Site))return false;
  if(FCString::Stricmp(Row.Site,TEXT("house"))==0)return S47FarmHouse::HasModel()&&!S47FarmHouseV2::Has();
  return true;
 }
 UStaticMeshComponent* Add(AS47Web* W,const TCHAR* Name,int32 Index,const TCHAR* Path,int32 Flags,double Cull,FPiece& Out)
 {
  auto* Mesh=LoadObject<UStaticMesh>(nullptr,Path);
  if(!Mesh){UE_LOG(LogTemp,Error,TEXT("S47: farm dressing %s did not load (%s)"),Name,Path);return nullptr;}
  auto* C=NewObject<UStaticMeshComponent>(W);C->SetupAttachment(W->GetRootComponent());C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);
  // Big enough to hide behind: a ray and a look stop at it, as at the buildings' walls. What holds feet and wheels is Solids().
  if(Flags&Cover){C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);}
  C->SetReceivesDecals(false);C->SetCastShadow(!(Flags&NoShadow));
  if(Cull>0)C->SetCullDistance(float(Cull*100));
  C->SetVisibility(false);C->RegisterComponent();
  W->AdoptNode(C,INDEX_NONE,Index<0?FString::Printf(TEXT("farm:dressing:%s"),Name):FString::Printf(TEXT("farm:dressing:%s:%d"),Name,Index));
  Out=FPiece();Out.C=C;Out.bCover=(Flags&Cover)!=0;
  if(Flags&Fit)
  {
   // Another kit's mesh: its own origin and facing are not ours. Stood on the foot of its bounds, its long side along the row's yaw.
   const FBox B=Mesh->GetBoundingBox();const FVector Mid=B.GetCenter();
   Out.Pivot=FVector(Mid.X,Mid.Y,B.Min.Z);if(B.GetSize().Y>B.GetSize().X)Out.Yaw=-90;
  }
  return C;
 }
 void Build(AS47Web* W)
 {
  if(Built==W)return;Built=W;Pieces.Reset();Applied.Reset();
  if(!S47FarmDressing::Available())return;
  for(const FPropRow& R:PropRows)
  {
   FPiece P;if(!Add(W,R.Name,-1,R.Mesh,R.Flags,R.Cull,P))continue;
   P.Road=FVector(R.X,S47FarmWorld::FloorRoad(R.X,R.Z),R.Z);P.Yaw+=-R.Yaw;Pieces.Add(P);
  }
  for(const FRunRow& R:RunRows)
  {
   // Whole spans from one end to the other, each a little longer or shorter than the mesh so they meet, each tipped to the next one's ground.
   const FVector2D A(R.X0,R.Z0),B(R.X1,R.Z1);const double Len=FVector2D::Distance(A,B);if(Len<.1||R.Span<=0)continue;
   const int32 Count=FMath::Max(1,FMath::RoundToInt32(Len/R.Span));const double Step=Len/Count;const FVector2D Dir=(B-A)/Len;
   const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(Dir.Y,Dir.X));
   for(int32 I=0;I<Count;++I)
   {
    const FVector2D At=A+Dir*(Step*I),Next=A+Dir*(Step*(I+1));
    const double Y0=S47FarmWorld::FloorRoad(At.X,At.Y),Y1=S47FarmWorld::FloorRoad(Next.X,Next.Y);
    FPiece P;if(!Add(W,R.Name,I,R.Mesh,R.Flags,R.Cull,P))break;
    P.Road=FVector(At.X,Y0,At.Y);P.Yaw=Yaw;P.Pitch=FMath::RadiansToDegrees(FMath::Atan2(Y1-Y0,Step));
    P.Scale=FVector(FMath::Sqrt(Step*Step+(Y1-Y0)*(Y1-Y0))/R.Span,1,1);Pieces.Add(P);
   }
   // A wire fence ends on a post of its own.
   if(FCString::Strstr(R.Mesh,TEXT("BarbedSpan")))
   {
    FPiece P;if(Add(W,R.Name,Count,TEXT("/Game/Lived/Farmyard/SM_Yard_FencePost.SM_Yard_FencePost"),R.Flags,R.Cull,P)){P.Road=FVector(B.X,S47FarmWorld::FloorRoad(B.X,B.Y),B.Y);P.Yaw=Yaw;Pieces.Add(P);}
   }
  }
  for(const FSetRow& R:SetRows)
  {
   if(!SetStands(R))continue;
   const S47FarmBuildings::FSite* Site=SiteNamed(R.Site);
   FPiece P;if(!Add(W,R.Name,-1,R.Mesh,R.Flags,R.Cull,P))continue;
   // Exactly where S47FarmWorld puts the building itself: the set is modelled in the building's own metres.
   P.Road=S47FarmBuildings::Anchor(*Site);P.Yaw=FMath::RadiansToDegrees(-Site->Yaw);Pieces.Add(P);
  }
  UE_LOG(LogTemp,Display,TEXT("S47: farm dressing: %d pieces from %d props, %d runs and %d sets; %d solids"),Pieces.Num(),int32(UE_ARRAY_COUNT(PropRows)),int32(UE_ARRAY_COUNT(RunRows)),int32(UE_ARRAY_COUNT(SetRows)),S47FarmDressing::Solids().Num());
 }
}

namespace S47FarmDressing
{
 bool Available()
 {
  static const bool bHave=[]
  {
   if(Off()){UE_LOG(LogTemp,Display,TEXT("S47: farm dressing: -S47FarmDressingOff, the farm stands as before"));return false;}
   int32 Missing=0;const TCHAR* First=nullptr;
   const auto Need=[&](const TCHAR* Mesh){if(!Has(Mesh)){++Missing;if(!First)First=Mesh;}};
   for(const FPropRow& R:PropRows)Need(R.Mesh);
   for(const FRunRow& R:RunRows)Need(R.Mesh);
   for(const FSetRow& R:SetRows)Need(R.Mesh);
   Need(TEXT("/Game/Lived/Farmyard/SM_Yard_FencePost.SM_Yard_FencePost"));
   if(Missing)UE_LOG(LogTemp,Display,TEXT("S47: farm dressing: %d meshes are not imported (first %s), the farm stands as before"),Missing,First);
   return Missing==0;
  }();
  return bHave;
 }

 const TArray<FSolid>& Solids()
 {
  static const TArray<FSolid> Data=[]
  {
   TArray<FSolid> Out;if(!Available())return Out;
   for(const FSolidRow& R:SolidRows)
   {
    FSolid S;S.bCircle=R.bCircle;
    if(R.bCircle){S.X=R.A;S.Z=R.B;S.R=R.C;}else{S.MinX=R.A;S.MaxX=R.B;S.MinZ=R.C;S.MaxZ=R.D;}
    Out.Add(S);
   }
   return Out;
  }();
  return Data;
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
  if(Applied==W&&AppliedArea==Area&&bAppliedOn==bOn)return;
  Applied=W;AppliedArea=Area;bAppliedOn=bOn;
  const bool bDraw=bOn&&S47HighwayLandscape::Exterior(Area);const double Turn=Area==TEXT("station01")?90:0;
  for(const FPiece& P:Pieces)if(auto* C=P.C.Get())
  {
   const FRotator Rot(P.Pitch,P.Yaw+Turn,0);
   C->SetWorldScale3D(P.Scale);C->SetWorldRotation(Rot);
   C->SetWorldLocation(S47Three::ToUE(S47FarmWorld::RoadToArea(Area,P.Road))-Rot.RotateVector(P.Pivot*P.Scale));
   C->SetVisibility(bDraw);C->SetHiddenInGame(!bOn);C->SetCollisionEnabled(bOn&&P.bCover?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
  }
 }

 int32 Shown()
 {
  int32 N=0;for(const FPiece& P:Pieces)if(const auto* C=P.C.Get())N+=C->IsVisible()?1:0;return N;
 }

 bool SelfTest(TArray<FString>& Lines)
 {
  // The tables themselves, whether or not the meshes are imported: nothing that holds feet or wheels reaches into what the game uses.
  const auto Reaches=[](const FSolidRow& S,double X,double Z,double R)
  {
   if(S.bCircle)return FMath::Square(S.A-X)+FMath::Square(S.B-Z)<FMath::Square(S.C+R);
   const double Dx=X-FMath::Clamp(X,S.A,S.B),Dz=Z-FMath::Clamp(Z,S.C,S.D);return Dx*Dx+Dz*Dz<R*R;
  };
  int32 Faults=0;FString First;
  for(const FSolidRow& S:SolidRows)
  {
   const double X0=S.bCircle?S.A-S.C:S.A,X1=S.bCircle?S.A+S.C:S.B,Z0=S.bCircle?S.B-S.C:S.C,Z1=S.bCircle?S.B+S.C:S.D;
   if(X0<27||X1>161||Z0<150||Z1>268){++Faults;if(First.IsEmpty())First=FString::Printf(TEXT("a solid at %.1f, %.1f lies outside the farm's open ground"),X0,Z0);}
   for(const FClearRow& K:ClearRows)if(Reaches(S,K.X,K.Z,K.R)){++Faults;if(First.IsEmpty())First=FString::Printf(TEXT("a solid reaches into %s at %.1f, %.1f"),K.What,K.X,K.Z);}
  }
  // Against the buildings as they stand now (the rows were written from layout.py's copy of their places): the aisle the game walks
  // in through the barn's doors, the ranch road past the house, and the open bay of the machine shed.
  constexpr double Walker=.27;
  bool bAisle=true,bRoad=true;
  for(double Y=-8;Y<=5;Y+=.25){const FVector P=S47FarmBuildings::BarnPoint(1.3,Y);for(const FSolidRow& S:SolidRows)bAisle&=!Reaches(S,P.X,P.Z,Walker+.3);}
  for(double X=27;X<=126;X+=.5)for(const FSolidRow& S:SolidRows)bRoad&=!Reaches(S,X,196+(X-15)*.012+FMath::Sin(X*.021)*1.2,2.2);
  bool bRuns=true;for(const FRunRow& R:RunRows)bRuns&=R.Span>0&&FVector2D::Distance(FVector2D(R.X0,R.Z0),FVector2D(R.X1,R.Z1))>=R.Span*.5;
  bool bSets=true;for(const FSetRow& R:SetRows)bSets&=!S47FarmBuildings::Available()||SiteNamed(R.Site)!=nullptr;
  const bool bOK=Faults==0&&bAisle&&bRoad&&bRuns&&bSets;
  Lines.Add(FString::Printf(TEXT("%s farm dressing: %d props, %d runs, %d sets, %d solids against %d places the game uses; faults %d%s%s; aisle %d, road %d; %s"),
   bOK?TEXT("PASS"):TEXT("FAIL"),int32(UE_ARRAY_COUNT(PropRows)),int32(UE_ARRAY_COUNT(RunRows)),int32(UE_ARRAY_COUNT(SetRows)),int32(UE_ARRAY_COUNT(SolidRows)),int32(UE_ARRAY_COUNT(ClearRows)),
   Faults,First.IsEmpty()?TEXT(""):TEXT(": "),*First,int32(bAisle),int32(bRoad),Off()?TEXT("-S47FarmDressingOff"):Available()?TEXT("imported and drawn in Freeform"):TEXT("not imported, the farm stands as before")));
  return bOK;
 }
}
