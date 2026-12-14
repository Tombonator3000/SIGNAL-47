// MOTEL-ROUTE-FREEFORM (skive H, 19 November 2026): the Sierra Motor Court's routes walked in Freeform (S47MotelV2RouteTest.h).
#include "S47MotelV2RouteTest.h"
#include "S47MotelV2.h"
#include "S47Places.h"
#include "S47Main.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Predecessor.h"
#include "S47FreeformDirector.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47Walker.h"
#include "S47Inter.h"
#include "S47Startup.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Json.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#if WITH_EDITOR
#include "Engine/Level.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "StaticMeshResources.h"
#endif
#include "UnrealClient.h"

namespace
{
 bool MotelKeyRoute(){return FParse::Param(FCommandLine::Get(),TEXT("S47MotelV2ReyesKey"));}
 const TCHAR* const Saro=TEXT("saro");
 // SARO's x and z, metres (Tools/motelv2/runtime_layout.json): the lot's asphalt x -40.8..-30.2, the covered walk -43.6..-40.76 with a
 // post on the kerb at every fifth z, the door recesses at x -43.15 on z 680..715 (room 6 at 705), the office door on z 674.1.
 constexpr double Aisle=-41.9,Recess=-43.15,Lot=-33.,Room6Z=705.;
 enum class EKind : uint8 { Walk, Look, Bell };
 struct FWp { double X=0,Z=0;EKind Kind=EKind::Walk;const TCHAR* Proxy=nullptr; };
 FWp W(double X,double Z){FWp P;P.X=X;P.Z=Z;return P;}
 // Stopped here, the eye on the motel's proxy of that name: what a closer look answers must be that thing.
 FWp Look(double X,double Z,const TCHAR* Proxy){FWp P=W(X,Z);P.Kind=EKind::Look;P.Proxy=Proxy;return P;}
 // Stopped a metre out from the office's night bell (FS47Places::MotelDesk): E reaches it (the point's own x and z are not used).
 FWp Bell(){FWp P;P.Kind=EKind::Bell;return P;}
 struct FRoute { FString Name;TArray<FWp> Wps; };

 TArray<FWp> Back(const TArray<FWp>& In)
 {
  TArray<FWp> Out;for(int32 I=In.Num()-1;I>=0;--I){FWp P=In[I];if(P.Kind==EKind::Bell)continue;P.Kind=EKind::Walk;P.Proxy=nullptr;Out.Add(P);}
  return Out;
 }
 const TArray<FRoute>& Routes()
 {
  static const TArray<FRoute> Data=[]
  {
   TArray<FRoute> Out;
   const auto Add=[&Out](const TCHAR* Name,const TArray<FWp>& Wps){FRoute R;R.Name=Name;R.Wps=Wps;Out.Add(MoveTemp(R));};
   const auto Both=[&Add](const TCHAR* There,const TCHAR* BackName,const TArray<FWp>& Wps){Add(There,Wps);Add(BackName,Back(Wps));};
   // (1) the lot, the bell on the walk, the office: the register, the key board, the crank telephone
   Both(TEXT("1 plass sor-klokka-kontor"),TEXT("1b kontor-plass sor"),{W(Lot,676),W(Aisle,676),Bell(),W(-42,674.1),Look(-44.8,674.1,TEXT("register")),W(-44.8,673),
    Look(-46.1,673,TEXT("keyBoard")),Look(-45.4,673,TEXT("officePhone"))});
   // (2) the office, then every room door from the walk (in to the recess and out again before the next chair or pot), 1 to 8
   {
    TArray<FWp> Doors={W(-44.8,674.1),W(-42,674.1),W(-42.25,674.1),W(-42.25,680)};
    for(int32 I=0;I<8;++I){const double Z=680+5*I;Doors.Add(W(Aisle,Z));Doors.Add(Look(Recess,Z,Z==Room6Z?TEXT("room6Door"):TEXT("otherDoors")));Doors.Add(W(Aisle,Z));}
    Both(TEXT("2 kontor-romdorene nordover"),TEXT("2b romdorene sorover-kontor"),Doors);
   }
   // (3) the lot straight to room 6 between the parked cars, and (4) the other way out of it, north along the walk
   Both(TEXT("3 plass midt-rom 6"),TEXT("3b rom 6-plass midt"),{W(Lot,697.5),W(Aisle,697.5),W(Aisle,Room6Z),Look(Recess,Room6Z,TEXT("room6Door"))});
   Both(TEXT("4 rom 6-plass nord"),TEXT("4b plass nord-rom 6"),{W(Recess,Room6Z),W(Aisle,Room6Z),W(Aisle,717.5),W(Lot,717.5)});
   // (5) the office to the south walk: the telephone and the ice machine
   Both(TEXT("5 kontor-telefon-ismaskin"),TEXT("5b ismaskin-kontor"),{W(-44.8,674.1),W(-42,674.1),W(-42,671),W(-42.3,671),W(-42.3,670.35),W(-43.25,670.35),
    Look(-44.7,670.35,TEXT("iceMachine")),W(-46,670.35)});
   // (6) the south walk round the back to the pool, inside its fence and round the water
   Both(TEXT("6 sorgangen-bakveien-bassenget"),TEXT("6b bassenget-bakveien-sorgangen"),{W(-46,670.35),W(-53.2,670.55),W(-53.2,695.7),W(-53.2,705.6),W(-55.5,705.6),
    W(-55.5,692.3),W(-64.2,692.3),W(-64.2,704.5),W(-55.5,704.5)});
   // (7) from room 6 without the lot: along the walk, past the office, the south walk and round the back
   Both(TEXT("7 rom 6-kontor-bakveien"),TEXT("7b bakveien-kontor-rom 6"),{W(Recess,Room6Z),W(Aisle,Room6Z),W(Aisle,680),W(-42.25,680),W(-42.25,674.1),W(-42,674.1),W(-42,671),
    W(-42.3,671),W(-42.3,670.55),W(-53.2,670.55),W(-53.2,695.7)});
   return Out;
  }();
  return Data;
 }

 struct FRun
 {
  bool Started=false,Done=false,bAdvance=false,RouteBad=false,HaveLast=false;
  int32 Stage=0,Route=0,Wp=0,Phase=0,Ran=0,Passed=0,Total=0,Shots=0,Looks=0,FloorRays=0;
  double Began=0,At=0,PhaseAt=0,Best=1e9,BestAt=0,Walked=0,RouteWalked=0,FloorLo=0,FloorHi=0,ShotAt=0,Hold=0;
#if WITH_EDITOR
  FVector2D BedSaved=FVector2D::ZeroVector;bool bBedLoaded=false;
#endif
  FVector Last=FVector::ZeroVector;FString Root,Only;TArray<FString> Results,Pending,Shot;TArray<TSharedPtr<FJsonValue>> Evidence;
 };
 FRun S;

#if WITH_EDITOR
 // Editor screenshot experiment. No attachments, new collision, imported assets or persistent changes.
 bool Backdrop(){return FParse::Param(FCommandLine::Get(),TEXT("S47Room6Backdrop"));}
 TArray<TWeakObjectPtr<UStaticMeshComponent>> Projections;
 void ClearBackdrop()
 {
  for(auto Weak:Projections)if(auto* C=Weak.Get())C->DestroyComponent();
  Projections.Reset();
 }
 bool ProjectBackdrop(AS47Web* Web)
 {
  TArray<ULevel*> Levels;
  Web->CollectLoadedTerrainRoadsLevels(Levels,true);
  ULevel* Motel=Web->BakedOutpostsMainLevel();
  if(!Projections.IsEmpty()||Levels.Num()!=1||!Levels[0]||!Motel||Web->AreaName()!=TEXT("saro"))return false;
  auto Unique=[](ULevel* Level,const TCHAR* Name)->UStaticMeshComponent*
  {
   UStaticMeshComponent* Found=nullptr;
   for(AActor* A:Level->Actors)if(IsValid(A)&&!A->IsHidden())
   {
    auto* C=Cast<UStaticMeshComponent>(A->GetRootComponent());
    if(!C||!C->GetStaticMesh()||C->GetStaticMesh()->GetName()!=Name)continue;
    if(Found)return nullptr;
    Found=C;
   }
   return Found;
  };
  const auto* N=Web->Node(7);
  UStaticMeshComponent* Floor=N?Cast<UStaticMeshComponent>(N->Comp.Get()):nullptr;
  if(!Floor||!Floor->GetStaticMesh()||Floor->GetStaticMesh()->GetName()!=TEXT("SM_FF_Ground_Saro"))return false;
  UStaticMeshComponent* Parts[]={Floor,Unique(Levels[0],TEXT("SM_S47_NatureRange")),Unique(Levels[0],TEXT("SM_S47_Mesas")),
    Unique(Motel,TEXT("SM_Sierra_Room07")),Unique(Motel,TEXT("SM_Sierra_CourtSurface"))};
  const FVector Site(-4590.,67490.,-209.85684);
  const FQuat Turn=FRotator(0.,90.,0.).Quaternion();
  for(int32 I=0;I<5;++I)
  {
   auto* C=Parts[I];
   if(!IsValid(C)||!C->IsRegistered()||!C->IsVisible()||C->bHiddenInGame||!C->GetOwner()||C->GetOwner()->IsHidden()||C->GetNumMaterials()<1)
   {UE_LOG(LogTemp,Display,TEXT("S47 Room6Backdrop unavailable index=%d"),I);return false;}
   FVector Pos=FVector(2870.,-799935.7,0.)+Turn.RotateVector(C->GetComponentLocation()-Site);
   if(I>=3)
   {
    if(!C->GetComponentTransform().Equals(FTransform(FQuat::Identity,Site),.01))return false;
    Pos=I==3?FVector(3043.,-799941.2,-3.):FVector(2870.,-800225.7,0.);
   }
   auto* Copy=NewObject<UStaticMeshComponent>(Web,NAME_None,RF_Transient);
   Projections.Add(Copy);
   Copy->SetMobility(EComponentMobility::Movable);
   Copy->SetCanEverAffectNavigation(false);
   Copy->SetGenerateOverlapEvents(false);
   Copy->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Copy->SetCollisionResponseToAllChannels(ECR_Ignore);
   Copy->SetStaticMesh(C->GetStaticMesh());
   for(int32 Slot=0;Slot<C->GetNumMaterials();++Slot)
   {
    if(!C->GetMaterial(Slot))return false;
    Copy->SetMaterial(Slot,C->GetMaterial(Slot));
   }
   Copy->SetCastShadow(C->CastShadow);
   Copy->SetWorldTransform(FTransform(Turn*C->GetComponentQuat(),Pos,C->GetComponentScale()));
   Copy->RegisterComponent();
   UE_LOG(LogTemp,Display,TEXT("S47 Room6Backdrop i=%d src=%s mesh=%s from=%s to=%s"),I,*C->GetPathName(),*C->GetStaticMesh()->GetPathName(),*C->GetComponentLocation().ToString(),*Pos.ToString());
  }
  return true;
 }
 bool BackdropLive(AS47Web* Web)
 {
  if(Projections.Num()!=5||Web->IsHidden())return false;
  for(auto Weak:Projections)
  {
   auto* C=Weak.Get();
   if(!C||C->GetOwner()!=Web||!C->GetStaticMesh()||!C->IsRegistered()||!C->IsVisible()||C->bHiddenInGame||C->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)return false;
  }
  return true;
 }
 bool Room6Sight(){return FParse::Param(FCommandLine::Get(),TEXT("S47Room6Sight"));}
 bool BedContinue(){return FParse::Param(FCommandLine::Get(),TEXT("S47Room6BedContinue"));}
 bool BedAudit(){return FParse::Param(FCommandLine::Get(),TEXT("S47Room6BedAudit"));}
 bool BedModel(AS47Web* W,bool Fallback)
 {
  const int32 Id=W->Handle(TEXT("world.room6.objs.bed"));
  const auto* Root=W->Node(Id);
  if(!Root||!W->WorldUE(Id).Equals(FVector(108,-800156,0),.01)||Root->Children.Num()!=(Fallback?4:5))return false;
  int32 Models=0,Leaves=0,Blocks=0;
  for(int32 I:Root->Children)
  {
   const auto* N=W->Node(I);
   auto* C=N?Cast<UStaticMeshComponent>(N->Comp.Get()):nullptr;
   if(!C||!C->IsRegistered()||C->GetOwner()!=W||C->GetAttachParent()!=Root->Comp.Get()||!C->GetVisibleFlag()||!C->GetStaticMesh())return false;
   if(N->Name==TEXT("prop:bed"))
   {
    if(!C->IsVisible()||C->bHiddenInGame||C->GetStaticMesh()->GetPathName()!=TEXT("/Game/Free/Motel/motel_bed/StaticMeshes/motel_bed.motel_bed")
       ||!C->GetComponentLocation().Equals(FVector(108,-800176,0),.01))return false;
    ++Models;
   }
   else
   {
    // Exported Room6 bed leaves, WebData/manifest.json, not the runtime node indices.
    if(N->Geo<1129||N->Geo>1132||bool(C->bHiddenInGame)==Fallback||C->IsVisible()!=Fallback
       ||!C->GetComponentLocation().Equals(FVector(108,-800156,0),.01)
       ||C->GetStaticMesh()->GetName()!=FString::Printf(TEXT("g%d"),N->Geo))return false;
    Leaves|=1<<(N->Geo-1129);
   }
  }
  for(const auto& R:W->Colliders())if(R.bEnabled&&R.MinZ< -8001.56&&R.MaxZ> -8001.56&&R.MaxX>0.1)
  {
   if(FMath::Abs(R.MinX-.11)>.0001||FMath::Abs(R.MaxX-2.08)>.0001||FMath::Abs(R.MinZ+8002.98)>.0001||FMath::Abs(R.MaxZ+8000.38)>.0001)return false;
   ++Blocks;
  }
  const int32 Proxy=W->Handle(TEXT("world.room6.proxies.bed"));
  return Leaves==15&&Models==int32(!Fallback)&&Blocks==1&&Proxy>=0&&W->WorldUE(Proxy).Equals(FVector(108,-800156,43),.01);
 }

 // No V2 route or V2 result: PropsOff removes the entire court floor kit.
 void BedFallback(US47Main* M,AS47Web* W)
 {
  const auto Done=[](bool Ok)
  {
   S.Done=true;
   UE_LOG(LogTemp,Display,TEXT("S47 Room6BedFallback %s"),Ok?TEXT("PARTIAL originals=4 model=0 xcm=108"):TEXT("FAIL"));
   FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);
  };
  const double Now=FPlatformTime::Seconds();
  if(!S.Began)S.Began=Now;
  if(Now-S.Began>90){Done(false);return;}
  if(!M||!M->World||!M->Story||!M->Player||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||M->World->bBusy||M->Mode!=US47Main::EMode::Play)return;
  if(!S.Stage)
  {
   FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
   if(!User.StartsWith(TEXT("/tmp/"))||!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),FPaths::ConvertRelativePathToFull(User))
      ||!M->IsFreeform()||!M->Freeform||!M->Freeform->Active()||!M->Flow->bDevRun||M->Flow->CaseId!=0||M->World->Area!=Saro
      ||!FParse::Param(FCommandLine::Get(),TEXT("S47PropsOff"))||FMath::IsFinite(FS47MotelV2::FloorAt(Aisle,Room6Z))||BedAudit()
      ||FParse::Param(FCommandLine::Get(),TEXT("S47MotelV2RouteTest"))){Done(false);return;}
   M->World->GoRoom6();S.At=Now;S.Stage=1;return;
  }
  if(Now-S.At<2.)return;
  if(S.Stage==1)
  {
   if(M->World->Area!=TEXT("room6")||!BedModel(W,true)){Done(false);return;}
   M->World->LeaveRoom6();S.At=Now;S.Stage=2;return;
  }
  Done(M->World->Area==Saro);
 }

 bool Room6CaptureRequested(){return FParse::Param(FCommandLine::Get(),TEXT("S47Room6Capture"));}
 bool CaptureRoom6(AS47Web* Web,const TCHAR* Phase,bool bInside)
 {
  // assembly.json, world.room6.group. Read the live components, including the light driver's overrides.
  struct FExpected{const TCHAR* Name;int32 Tris[3];int32 Slots;};
  const FExpected Expected[]={
   {TEXT("SM_Town_Motel_Room6Shell"),{230,230,230},5},
   {TEXT("SM_Town_Motel_Room6Interior"),{1240,1072,960},9},
   {TEXT("SM_Town_Motel_Room6Fixtures"),{144,96,72},2},
   {TEXT("SM_Town_Motel_Bathroom"),{1296,888,624},6}
  };
  auto Pose=[](const FTransform& T)
  {
   auto J=S47J::New();const FVector P=T.GetLocation(),Scale=T.GetScale3D();const FQuat Q=T.GetRotation();
   S47J::Set(J,TEXT("cm"),TArray<double>{P.X,P.Y,P.Z});S47J::Set(J,TEXT("xyzw"),TArray<double>{Q.X,Q.Y,Q.Z,Q.W});
   S47J::Set(J,TEXT("scale"),TArray<double>{Scale.X,Scale.Y,Scale.Z});return J;
  };
  const int32 Parent=Web->Handle(TEXT("world.room6.group"));const auto* Root=Web->Node(Parent);
  if(!Root||!Root->Comp.IsValid()||!Root->Comp->IsRegistered())return false;
  const FTransform Base=Root->Comp->GetComponentTransform();
  auto O=S47J::New();S47J::Set(O,TEXT("phase"),Phase);S47J::Set(O,TEXT("parent"),TEXT("world.room6.group"));
  S47J::Set(O,TEXT("parentNode"),Parent);S47J::Set(O,TEXT("parentComponent"),Root->Comp->GetPathName());S47J::Set(O,TEXT("parentWorld"),Pose(Base));
  bool bOk=true;auto Parts=S47J::New();
  for(const auto& E:Expected)
  {
   const FString Name(E.Name),Key=TEXT("town-production:")+Name;int32 I=INDEX_NONE;
   for(int32 J=0;J<Web->PartCount();++J)if(Web->Node(J)->Name==Key){if(I!=INDEX_NONE)return false;I=J;}
   const auto* N=Web->Node(I);auto* C=N?Cast<UStaticMeshComponent>(N->Comp.Get()):nullptr;
   UStaticMesh* Mesh=C?C->GetStaticMesh():nullptr;
   if(!Mesh||!Mesh->GetRenderData()||!C->IsRegistered()||C->GetOwner()!=Web||Web->NodeOf(C)!=I||Web->IsDetachedBakedOutpostsNode(I)
      ||N->Parent!=Parent||N->Root!=Root->Root||!Root->Children.Contains(I)||C->GetAttachParent()!=Root->Comp.Get())return false;
   const FTransform Local=C->GetRelativeTransform(),World=C->GetComponentTransform();
   if(Local.ContainsNaN()||World.ContainsNaN()||!(Local*Base).Equals(World,.01))return false;
   auto R=S47J::New();S47J::Set(Parts,E.Name,R);S47J::Set(R,TEXT("node"),I);S47J::Set(R,TEXT("key"),Key);
   S47J::Set(R,TEXT("mesh"),Mesh->GetPathName());S47J::Set(R,TEXT("component"),C->GetPathName());
   S47J::Set(R,TEXT("world"),Pose(World));S47J::Set(R,TEXT("local"),Pose(Local));
   S47J::Set(R,TEXT("visible"),C->IsVisible());S47J::Set(R,TEXT("nodeVisible"),N->bVis);S47J::Set(R,TEXT("outOfArea"),Web->OutOfArea(C));
   S47J::Set(R,TEXT("hidden"),bool(C->bHiddenInGame));S47J::Set(R,TEXT("ownerHidden"),Web->IsHidden());
   S47J::Set(R,TEXT("castShadow"),bool(C->CastShadow));S47J::Set(R,TEXT("mobility"),int32(C->GetMobility()));
   bOk&=C->IsVisible()==bInside&&Web->OutOfArea(C)!=bInside&&!C->bHiddenInGame&&!Web->IsHidden()&&N->bVis;
   S47J::Set(R,TEXT("collision"),int32(C->GetCollisionEnabled()));S47J::Set(R,TEXT("objectType"),int32(C->GetCollisionObjectType()));
   S47J::Set(R,TEXT("profile"),C->GetCollisionProfileName().ToString());TArray<double> Responses;
   for(int32 J=0;J<=int32(ECC_GameTraceChannel50);++J)
   {
    const auto V=C->GetCollisionResponseToChannel(ECollisionChannel(J));Responses.Add(int32(V));
    bOk&=V==(J==ECC_Visibility?ECR_Block:ECR_Ignore);
   }
   S47J::Set(R,TEXT("responses"),Responses);bOk&=Responses.Num()==64&&C->GetCollisionEnabled()==ECollisionEnabled::QueryOnly;
   if(Mesh->GetPathName()!=TEXT("/Game/TownBuildings/")+Name+TEXT(".")+Name||Mesh->GetRenderData()->LODResources.Num()!=3)return false;
   TArray<double> Tris;for(int32 L=0;L<3;++L){Tris.Add(Mesh->GetNumTriangles(L));bOk&=Tris.Last()==E.Tris[L];}
   S47J::Set(R,TEXT("lodTriangles"),Tris);TArray<TSharedPtr<FJsonValue>> Materials;
   if(Mesh->GetStaticMaterials().Num()!=E.Slots||C->GetNumMaterials()!=E.Slots)return false;
   for(int32 K=0;K<E.Slots;++K)
   {
    const auto& Slot=Mesh->GetStaticMaterials()[K];auto* Mat=C->GetMaterial(K);if(!Mat||!Slot.MaterialInterface)return false;
    auto Entry=S47J::New();S47J::Set(Entry,TEXT("slot"),Slot.MaterialSlotName.ToString());
    S47J::Set(Entry,TEXT("original"),Slot.MaterialInterface->GetPathName());S47J::Set(Entry,TEXT("effective"),Mat->GetPathName());
    if(auto* Mid=Cast<UMaterialInstanceDynamic>(Mat))
    {
     if(!Mid->Parent)return false;
     S47J::Set(Entry,TEXT("midParent"),Mid->Parent->GetPathName());
    }
    FLinearColor Em;
    if(Mat->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("EmissiveFactor")),Em))
     S47J::Set(Entry,TEXT("emissiveFactor"),TArray<double>{Em.R,Em.G,Em.B,Em.A});
    Materials.Add(MakeShared<FJsonValueObject>(Entry));
   }
   R->SetArrayField(TEXT("materials"),Materials);
  }
  S47J::Set(O,TEXT("parts"),Parts);S47J::Set(O,TEXT("valid"),bOk);
  const FString Path=S.Root/FString::Printf(TEXT("room6-%s.json"),Phase);
  const bool Saved=FFileHelper::SaveStringToFile(S47J::Write(O,true),*Path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_NoReplaceExisting);
  UE_LOG(LogTemp,Display,TEXT("S47 Room6Capture %s parts=4 valid=%d saved=%d %s"),Phase,int32(bOk),int32(Saved),*Path);
  return Saved&&bOk;
 }
#endif
 FString Where(const AS47Walker* P){return FString::Printf(TEXT("(x %.2f, z %.2f, gulv %.3f)"),P->Pos.X,P->Pos.Z,P->FloorY);}
 // What stands against the walker: every enabled box of SARO's ground within its radius and 10 cm, by SARO's x and z.
 FString HitWhat(US47Main* M)
 {
  const AS47Walker* P=M->Player.Get();const double R=P->Radius+.10;FString Out;int32 Count=0;
  for(const FS47Rect& C:M->Web->Colliders())
  {
   if(!C.bEnabled||Count>=8||P->FloorY<C.MinY||P->FloorY>C.MaxY)continue;
   if(P->Pos.X+R>C.MinX&&P->Pos.X-R<C.MaxX&&P->Pos.Z+R>C.MinZ&&P->Pos.Z-R<C.MaxZ)
   {Out+=FString::Printf(TEXT(" [%s x %.2f..%.2f z %.2f..%.2f]"),C.Id.IsEmpty()?TEXT("uten id"):*C.Id,C.MinX,C.MaxX,C.MinZ,C.MaxZ);++Count;}
  }
  return Out.IsEmpty()?FString(TEXT(" ingen kollisjonsboks (gangsonen slutter her)")):Out;
 }
 void Photo(const FString& Name)
 {
  FString Clean;for(const TCHAR C:Name)Clean.AppendChar(FChar::IsAlnum(C)?C:TEXT('-'));
  if(S.Pending.IsEmpty())S.ShotAt=FPlatformTime::Seconds();
  S.Pending.Add(FString::Printf(TEXT("%02d-%s"),++S.Shots,*Clean));
 }
 void Aim(US47Main* M,const FVector& Target)
 {
  const FVector D=Target-S47Three::ToThree(M->Player->EyeUE());M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
 }
 void Note(const FString& Route,const FString& What,bool bGood,const FString& Line)
 {
  auto O=S47J::New();S47J::Set(O,TEXT("route"),Route);S47J::Set(O,TEXT("what"),What);S47J::Set(O,TEXT("pass"),bGood);S47J::Set(O,TEXT("line"),Line);
  S.Evidence.Add(MakeShared<FJsonValueObject>(O));
 }
 void Finish(US47Main* M,const FString& Why)
 {
  if(S.Done)return;S.Done=true;
#if WITH_EDITOR
  if(Backdrop())ClearBackdrop();
#endif
  if(M&&M->Player){M->Player->TestMove.Reset();M->Player->bTestRun=false;}
  const bool bAll=S.Total>0&&S.Passed==S.Total&&Why.IsEmpty();
  auto O=S47J::New();S47J::Set(O,TEXT("status"),bAll?TEXT("PASS"):TEXT("FAIL"));S47J::Set(O,TEXT("passed"),S.Passed);S47J::Set(O,TEXT("total"),S.Total);
  if(!S.Only.IsEmpty())S47J::Set(O,TEXT("quickOnly"),S.Only);
  S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("seconds"),FPlatformTime::Seconds()-S.Began);S47J::Set(O,TEXT("walkedMetres"),S.Walked);S47J::Set(O,TEXT("looks"),S.Looks);
  S47J::Set(O,TEXT("floorRays"),S.FloorRays);S47J::Set(O,TEXT("results"),S.Results);S47J::Set(O,TEXT("shots"),S.Shot);O->SetArrayField(TEXT("evidence"),S.Evidence);
  if(!S.Only.IsEmpty()&&S.Only!=TEXT("room6"))
  {
   S47J::Set(O,TEXT("method"),TEXT("One selected Walker leg with its own floor, collision and waypoint checks."));
   S47J::Set(O,TEXT("limits"),TEXT("No room transition or other legs. Pictures require visual review."));
  }
  else
  {
   S47J::Set(O,TEXT("method"),TEXT("Freeform, developer case 0. Walker TestMove through AS47Walker's own collision and floor lookup; placed only at a route's start. Court stops use FS47MotelV2::FloorAt and nine rays to find the rendered surface. Looks use US47Inter::ExamineAt and the bell uses US47Inter::Pick. Room 6 via GoRoom6 and LeaveRoom6."));
   S47J::Set(O,TEXT("limits"),MotelKeyRoute()
    ?TEXT("Developer fixture grants the key without shop acquisition. Pick and UseId operate both doors. Walker crosses the threshold inside. Exit uses the normal transition. Pictures require visual review.")
    :TEXT("Direct transition bypasses the key and door interactions. Pictures require visual review."));
  }
#if WITH_EDITOR
  if(BedContinue())S47J::Set(O,TEXT("bedDiskRestored"),S.bBedLoaded);
#endif
  if(!S.Root.IsEmpty())FFileHelper::SaveStringToFile(S47J::Write(O,true),*(S.Root/TEXT("result.json")));
  if(!Why.IsEmpty())UE_LOG(LogTemp,Display,TEXT("S47 MotelV2 routes: %s"),*Why);
  if(!S.Only.IsEmpty()){UE_LOG(LogTemp,Display,TEXT("S47 MotelV2 quick %s %s %d/%d (%s)"),*S.Only,bAll?TEXT("PASS"):TEXT("FAIL"),S.Passed,S.Total,*S.Root);}
  else UE_LOG(LogTemp,Display,TEXT("S47 MotelV2 routes %s %d/%d (gikk %.1f m, %d blikk, bevis %s)"),bAll?TEXT("PASS"):TEXT("FAIL"),S.Passed,S.Total,S.Walked,S.Looks,*S.Root);
  FPlatformMisc::RequestExitWithStatus(false,bAll?0:1);
 }
 // The bell's plate on the office's front wall: FS47Places::MotelDesk on the walk's floor, its middle 1.15 m up (S47Places.cpp, kind
 // "motel"). The place's own node stands at the world's origin (its shapes are placed in the world), so the aim is this point.
 FVector BellAt(const AS47Walker* P){const FVector2D D=FS47Places::MotelDesk();return FVector(D.X,P->FloorY+1.15,D.Y);}
 // The point itself, or for the bell the spot a metre out on the walk.
 FVector2D Spot(const FWp& Wp){if(Wp.Kind!=EKind::Bell)return FVector2D(Wp.X,Wp.Z);const FVector2D D=FS47Places::MotelDesk();return FVector2D(D.X+1.,D.Y);}

#if WITH_EDITOR
 // Stages 40..49 run between the existing inside-floor check and the exit-door Pick.
 void BedWalk(US47Main* M,AS47Web* W,double Now)
 {
  AS47Walker* P=M->Player.Get();
  const double Step=FVector2D(P->Pos.X-S.Last.X,P->Pos.Z-S.Last.Z).Size();
  if(!BedAudit()||M->World->Area!=TEXT("room6")||M->World->bBusy||M->Mode!=US47Main::EMode::Play||P->bCameraHeld
     ||!P->IsActive()||!M->World->Indoors(P->Pos)||P->Pos.ContainsNaN()||!FMath::IsFinite(P->FloorY)||FMath::Abs(P->FloorY)>.015
     ||FMath::Abs(P->Radius-.27)>.0001||Step>.25||Now-S.At>12.)
  {Finish(M,FString::Printf(TEXT("Room6Bed walk stage %d at %s"),S.Stage,*Where(P)));return;}
  S.Last=P->Pos;S.Walked+=Step;S.RouteWalked+=Step;
  auto Next=[&](){P->TestMove.Reset();++S.Stage;S.At=Now;S.Phase=0;};
  if(S.Stage==42)
  {
   // Press east for several ticks after contact. Original west edge would stop at -.12, not -.16.
   P->Yaw=-UE_DOUBLE_HALF_PI;P->TestMove=FVector2D(0,-1);
   if(P->Pos.X>-.158||FMath::Abs(P->Pos.Z+8001.60)>.06){Finish(M,TEXT("Room6Bed crossed west edge"));return;}
   if(FMath::Abs(P->Pos.X+.16)>.002){S.Phase=0;return;}
   if(!S.Phase)S.PhaseAt=Now;
   if(++S.Phase<6||Now-S.PhaseAt<.25)return;
   if(!BedModel(W,false)){Finish(M,TEXT("Room6Bed model or block"));return;}
   UE_LOG(LogTemp,Display,TEXT("S47 Room6Bed contact x=%.5f z=%.5f radius=%.3f frames=%d"),P->Pos.X,P->Pos.Z,P->Radius,S.Phase);
   Next();return;
  }
  if(S.Stage>=43&&S.Stage<=46)
  {
   struct FPoint{const TCHAR* Name;const TCHAR* Use;double X,Height;};
   const FPoint Points[]={{TEXT("bed"),TEXT("r6ff:bed"),108,43},{TEXT("fieldCard"),TEXT("r6ff:wall0"),64,158},
    {TEXT("letter"),TEXT("r6ff:wall1"),106,166},{TEXT("correction"),TEXT("r6ff:tally"),150,152}};
   const auto& Pt=Points[S.Stage-43];
   const int32 Id=W->Handle(FString(TEXT("world.room6.proxies."))+Pt.Name);
   const auto* Use=M->Inter->Get(Pt.Use);
   if(!Use||Id<0||!(Use->Object==W->ObjAt(Id))||!Use->Use||FMath::Abs(P->Pos.X+.16)>.002)
   {Finish(M,TEXT("Room6Bed use registration or stance"));return;}
   const FVector At=W->WorldUE(Id);
   Aim(M,W->WorldThree(Id));
   if(++S.Phase<3||Now-S.At<.35)return;
   const FVector Eye=P->EyeUE(),Dir=P->ForwardUE();
   const FString Hit=M->Inter->Pick(Eye,Dir);
   UE_LOG(LogTemp,Display,TEXT("S47 Room6Bed %s xyz=%.3f,%.3f,%.3f pick=%s eye=%s"),Pt.Name,At.X,At.Y,At.Z,*Hit,*Eye.ToString());
   if(At.ContainsNaN()||Eye.ContainsNaN()||Dir.ContainsNaN()||Hit!=Pt.Use||FVector::DotProduct((At-Eye).GetSafeNormal(),Dir)<.999
      ||FMath::Abs(At.X-Pt.X)>.1||FMath::Abs(At.Z-Pt.Height)>.1)
   {Finish(M,TEXT("Room6Bed camera Pick or misplaced proxy"));return;}
   if(S.Stage!=43)
   {
    const FS47Obj Card=W->Obj(FString(TEXT("world.room6.objs."))+Pt.Name);
    if(!Card||!Card.Shown()||!At.Equals(W->WorldUE(Card.I),.01)||FMath::Abs(At.Y+800300)>5.)
    {Finish(M,TEXT("Room6Bed card offset"));return;}
    FCollisionQueryParams Q(SCENE_QUERY_STAT(Room6BedWall),true,P);
    if(auto* Proxy=Cast<UPrimitiveComponent>(W->Node(Id)->Comp.Get()))Q.AddIgnoredComponent(Proxy);
    Card.Traverse([&](FS47Obj O){if(auto* C=Cast<UPrimitiveComponent>(W->Node(O.I)->Comp.Get()))Q.AddIgnoredComponent(C);});
    FHitResult H;
    if(!W->GetWorld()->LineTraceSingleByChannel(H,At+FVector(0,5,0),At-FVector(0,3,0),ECC_Visibility,Q)
       ||H.bStartPenetrating||H.ImpactNormal.Y<.99||FMath::Abs(At.Y-H.ImpactPoint.Y-.4)>.1)
    {Finish(M,TEXT("Room6Bed no supporting wall at card"));return;}
    const auto* Wall=Cast<UStaticMeshComponent>(H.GetComponent());
    const FString Name=Wall&&Wall->GetStaticMesh()?Wall->GetStaticMesh()->GetName():FString();
    if((Name!=TEXT("SM_Town_Motel_Room6Shell")&&Name!=TEXT("SM_Sierra_Room6Lining"))||!Wall->IsVisible()||Wall->bHiddenInGame)
    {Finish(M,TEXT("Room6Bed unexpected wall mesh: ")+Name);return;}
    UE_LOG(LogTemp,Display,TEXT("S47 Room6Bed wall %s mesh=%s gapCm=%.4f"),Pt.Name,*Name,At.Y-H.ImpactPoint.Y);
   }
   ++S.Looks;Next();return;
  }
  const double X=S.Stage==49?-1.4:-.65,Z=(S.Stage==41||S.Stage==47)?-8001.6:-7997.7;
  const FVector2D D(X-P->Pos.X,Z-P->Pos.Z);
  if(D.Size()>.04)
  {
   P->Yaw=FMath::Atan2(-D.X,-D.Y);P->Pitch=-.08;P->TestMove=FVector2D(0,-FMath::Min(1.,D.Size()/.4));return;
  }
  if(S.Stage==40&&BedContinue()&&!S.bBedLoaded)
  {
   // The saved point is two metres from the arrival anchor. Walk away before rereading it.
   P->TestMove.Reset();
   FString Text;
   if(!FFileHelper::LoadFileToString(Text,*(S.Root/TEXT("room6-disk.json")))){Finish(M,TEXT("Room6Continue disk read"));return;}
   const auto State=S47J::Read(Text);
   const auto Free=S47J::Obj(State,TEXT("freeform")),Pose=S47J::Obj(State,TEXT("pose"));
   const auto Seen=S47J::Strs(S47J::Obj(Free,TEXT("predecessor")),TEXT("seen"));
   if(!State||!Free||!Pose||S47J::Str(State,TEXT("sessionMode"))!=TEXT("freeform")||S47J::Str(State,TEXT("area"))!=TEXT("room6")
      ||S47J::Int(Free,TEXT("v"))!=1||!Seen.Contains(TEXT("r6_key"))||!Seen.Contains(TEXT("r6_open"))
      ||!FVector2D(S47J::Num(Pose,TEXT("x")),S47J::Num(Pose,TEXT("z"))).Equals(S.BedSaved,.0001)
      ||!Pose->HasField(TEXT("y"))||FMath::Abs(S47J::Num(Pose,TEXT("y")))>.015||FMath::Abs(P->Pos.X-S.BedSaved.X)<.6)
   {Finish(M,TEXT("Room6Continue disk identity"));return;}
   UE_LOG(LogTemp,Display,TEXT("S47 Room6Continue read departedX=%.6f"),P->Pos.X);
   US47Flow::FStart Start;Start.bDev=true;Start.State=State;S.Stage=39;S.At=Now;
   M->Flow->StartGame(Start);return;
  }
  if(S.Stage!=49){Next();return;}
  if(S.RouteWalked<9.7){Finish(M,TEXT("Room6Bed short return"));return;}
  UE_LOG(LogTemp,Display,TEXT("S47 Room6Bed return %s walked=%.3f picks=4 walls=3"),*Where(P),S.RouteWalked);
  Next();S.Stage=7;
 }
#endif

 void BeginRoute(US47Main* M)
 {
  const FRoute& R=Routes()[S.Route];AS47Walker* P=M->Player.Get();
  const FVector2D A=Spot(R.Wps[0]);
  // A route starts where the one before it ended, or the walker is put at its first point (said in the log).
  if(FVector2D::Distance(FVector2D(P->Pos.X,P->Pos.Z),A)>.3)
  {
   const FVector2D B=Spot(R.Wps[FMath::Min(1,R.Wps.Num()-1)]);P->Place(A.X,A.Y,FMath::Atan2(-(B.X-A.X),-(B.Y-A.Y)));P->SettleOnFloor();
   UE_LOG(LogTemp,Display,TEXT("S47 MotelV2 route %s: satt ved rutens start %s"),*R.Name,*Where(P));
  }
  P->TestMove.Reset();P->bTestRun=false;P->SetCrouch(false);
  S.Wp=0;S.Phase=0;S.RouteBad=false;S.HaveLast=false;S.Best=1e9;S.BestAt=FPlatformTime::Seconds();S.RouteWalked=0;S.FloorLo=S.FloorHi=P->FloorY;
  UE_LOG(LogTemp,Display,TEXT("S47 MotelV2 route %s START ved %s"),*R.Name,*Where(P));
 }
 void EndRoute(US47Main* M,bool bGood,const FString& Why)
 {
  const FRoute& R=Routes()[S.Route];AS47Walker* P=M->Player.Get();P->TestMove.Reset();
  const FString Line=bGood?FString::Printf(TEXT("S47 MotelV2 route %s PASS stopp %s, gikk %.1f m, gulv %.3f..%.3f"),*R.Name,*Where(P),S.RouteWalked,S.FloorLo,S.FloorHi)
   :FString::Printf(TEXT("S47 MotelV2 route %s FAIL stoppet ved %s, mot%s: %s"),*R.Name,*Where(P),*HitWhat(M),*Why);
  UE_LOG(LogTemp,Display,TEXT("%s"),*Line);S.Results.Add(Line);Note(R.Name,TEXT("route"),bGood,Line);
  ++S.Ran;if(bGood)++S.Passed;
  Photo(FString::Printf(TEXT("%s%s"),bGood?TEXT(""):TEXT("FAIL-"),*R.Name));
  S.bAdvance=true;
 }
 void Fail(US47Main* M,const FString& Why){S.RouteBad=true;EndRoute(M,false,Why);}

 // Every frame while the walker walks: no jump in position or in the floor it stands on.
 bool Watch(US47Main* M)
 {
  AS47Walker* P=M->Player.Get();
  if(S.HaveLast)
  {
   const double Step=FVector2D(P->Pos.X-S.Last.X,P->Pos.Z-S.Last.Z).Size();
   if(Step>.65){Fail(M,FString::Printf(TEXT("posisjonen hoppet %.2f m på ett bilde"),Step));return false;}
   if(FMath::Abs(P->FloorY-S.Last.Y)>.30){Fail(M,FString::Printf(TEXT("gulvet under walkeren hoppet %.2f m"),P->FloorY-S.Last.Y));return false;}
   S.Walked+=Step;S.RouteWalked+=Step;
  }
  S.Last=FVector(P->Pos.X,P->FloorY,P->Pos.Z);S.HaveLast=true;S.FloorLo=FMath::Min(S.FloorLo,P->FloorY);S.FloorHi=FMath::Max(S.FloorHi,P->FloorY);
  return true;
 }
 bool WalkTo(US47Main* M,const FVector2D& T,double Now)
 {
  AS47Walker* P=M->Player.Get();const double Dx=T.X-P->Pos.X,Dz=T.Y-P->Pos.Z,D=FMath::Sqrt(Dx*Dx+Dz*Dz);
  if(D<.08){P->TestMove.Reset();return true;}
  if(D<S.Best-.05){S.Best=D;S.BestAt=Now;}
  if(Now-S.BestAt>4){Fail(M,FString::Printf(TEXT("kom ikke videre mot (x %.2f, z %.2f), %.2f m igjen"),T.X,T.Y,D));return false;}
  P->Yaw=FMath::Atan2(-Dx,-Dz);P->Pitch=-.08;P->TestMove=FVector2D(0,-FMath::Min(1.,D/.4));P->bTestRun=false;return false;
 }
 // The floor under the feet at a stop: the motel's own height there, and the rendered surface at it (six of nine rays, as a 2 cm slab
 // joint can take the three in a line).
 bool FloorHere(US47Main* M,FString& Why)
 {
  const AS47Walker* P=M->Player.Get();const double Floor=FS47MotelV2::FloorAt(P->Pos.X,P->Pos.Z);
  if(!FMath::IsFinite(Floor)){Why=TEXT("ingen motellflate under føttene (FS47MotelV2::FloorAt)");return false;}
  if(FMath::Abs(P->FloorY-Floor)>.015){Why=FString::Printf(TEXT("walkerens gulv %.3f er ikke flatens %.3f"),P->FloorY,Floor);return false;}
  int32 Hits=0;
  for(const FVector2D& Off:{FVector2D(0,0),FVector2D(.035,0),FVector2D(-.035,0),FVector2D(0,.035),FVector2D(0,-.035),FVector2D(.035,.035),FVector2D(.035,-.035),FVector2D(-.035,.035),FVector2D(-.035,-.035)})
  {
   FHitResult H;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47MotelV2RouteFloor),true,P);
   if(M->Web->GetWorld()->LineTraceSingleByChannel(H,S47Three::ToUE(P->Pos.X+Off.X,Floor+.025,P->Pos.Z+Off.Y),S47Three::ToUE(P->Pos.X+Off.X,Floor-.2,P->Pos.Z+Off.Y),ECC_Visibility,Q)
    &&FMath::Abs(S47Three::ToThree(H.ImpactPoint).Y-Floor)<.015)++Hits;
  }
  S.FloorRays+=9;
  if(Hits<6){Why=FString::Printf(TEXT("den synlige flaten mangler under føttene: %d av 9 stråler traff på %.3f"),Hits,Floor);return false;}
  return true;
 }
 // The proxy's node: the one of that name, or of a group (the other doors) the child at the walker's z.
 int32 ProxyNode(US47Main* M,const TCHAR* Proxy)
 {
  AS47Web* Web=M->Web.Get();int32 Node=Web->Handle(FString(TEXT("world.motel.proxies."))+Proxy);
  if(const FS47WebNode* Group=Web->Node(Node))for(const int32 Child:Group->Children)if(FMath::Abs(Web->WorldThree(Child).Z-M->Player->Pos.Z)<.5){Node=Child;break;}
  if(!Web->Node(Node))if(const FS47WebItem* It=Web->Item(FString(TEXT("look:motel."))+Proxy))Node=It->Node;
  return Node;
 }

 void Step(US47Main* M,double Now)
 {
  const FRoute& R=Routes()[S.Route];AS47Walker* P=M->Player.Get();
  if(S.Wp>=R.Wps.Num()){EndRoute(M,!S.RouteBad,FString());return;}
  const FWp& Wp=R.Wps[S.Wp];
  if(S.Phase==0)
  {
   if(!Watch(M))return;
   if(!WalkTo(M,Spot(Wp),Now))return;
   S.Phase=1;S.PhaseAt=Now;return;
  }
  const double Since=Now-S.PhaseAt;
  if(S.Phase==1)
  {
   if(Since<.35)return; // the floor eases onto where the feet are
   FString Why;if(!FloorHere(M,Why)){Fail(M,Why);return;}
   if(Wp.Kind==EKind::Walk){++S.Wp;S.Phase=0;S.Best=1e9;S.BestAt=Now;return;}
   if(Wp.Kind==EKind::Bell)
   {
    if(!M->Inter->Get(FS47Places::UseId(TEXT("motel")))){Fail(M,TEXT("kontorets nattklokke (ff:place:motel) finnes ikke"));return;}
    Aim(M,BellAt(P));
   }
   else
   {
    const int32 Node=ProxyNode(M,Wp.Proxy);
    if(!M->Web->Node(Node)){Fail(M,FString::Printf(TEXT("motellets %s finnes ikke (world.motel.proxies / look:motel)"),Wp.Proxy));return;}
    Aim(M,M->Web->WorldThree(Node));
   }
   S.Phase=2;S.PhaseAt=Now;return;
  }
  if(Since<.4)return;
  const FVector Eye=P->EyeUE();
  FString Got,Text;bool bGood=false;
  if(Wp.Kind==EKind::Bell)
  {
   FS47Interactable* It=M->Inter->Get(FS47Places::UseId(TEXT("motel")));
   Got=M->Inter->Pick(Eye,S47Three::ToUE(BellAt(P))-Eye);bGood=Got==FS47Places::UseId(TEXT("motel"));Text=It&&It->Label?It->Label():FString();bGood&=!Text.IsEmpty();
  }
  else
  {
   const int32 Node=ProxyNode(M,Wp.Proxy);
   M->Inter->ExamineAt(Eye,M->Web->WorldUE(Node)-Eye,Got,Text);
   const FString Name(Wp.Proxy);
   bGood=!Text.IsEmpty()&&(Got==TEXT("look:motel.")+Name||Got==TEXT("court:")+Name||Got==Name);
  }
  ++S.Looks;
  const FString Line=FString::Printf(TEXT("S47 MotelV2 route %s %s %s ved %s: '%s' sier «%s»"),*R.Name,Wp.Kind==EKind::Bell?TEXT("klokka (E)"):*FString::Printf(TEXT("blikk %s"),Wp.Proxy),
   bGood?TEXT("PASS"):TEXT("FAIL"),*Where(P),*Got,*Text.Left(60));
  UE_LOG(LogTemp,Display,TEXT("%s"),*Line);Note(R.Name,Wp.Kind==EKind::Bell?TEXT("bell"):Wp.Proxy,bGood,Line);
  P->Pitch=-.08;
  if(!bGood){Fail(M,FString::Printf(TEXT("%s svarte ikke på øyestrålen"),Wp.Kind==EKind::Bell?TEXT("nattklokka"):Wp.Proxy));return;}
  ++S.Wp;S.Phase=0;S.Best=1e9;S.BestAt=Now;S.HaveLast=false;
 }
}

namespace S47MotelV2RouteTest
{
 void Update(AS47Web* Web)
 {
#if WITH_EDITOR
  static const bool bFallback=FParse::Param(FCommandLine::Get(),TEXT("S47Room6BedFallback"));
  if(bFallback){if(!S.Done&&Web)BedFallback(US47Main::Get(Web),Web);return;}
#endif
  if(!FParse::Param(FCommandLine::Get(),TEXT("S47MotelV2RouteTest"))||S.Done)return;
  US47Main* M=Web?US47Main::Get(Web):nullptr;if(!M)return;
  const double Now=FPlatformTime::Seconds();
  if(S.Started&&Now-S.Began>900){Finish(M,TEXT("tidsgrense 900 s"));return;}
  if(!M->Flow||!M->World||!M->Player||!M->Inter||!M->Web||!M->Story||M->Flow->bStarting||S47Startup::Blocking())return;
  if(!S.Started)
  {
   if(M->World->bBusy||M->Mode!=US47Main::EMode::Play)return;
   FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
   S.Started=true;S.Began=Now;S.Root=FPaths::ProjectSavedDir()/TEXT("MotelV2RouteTest")/FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"));IFileManager::Get().MakeDirectory(*S.Root,true);
   S.Total=Routes().Num()+2; // and room 6 in and out, and the walk away from its door
   if(!User.StartsWith(TEXT("/tmp/"))||!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),FPaths::ConvertRelativePathToFull(User))||!M->IsFreeform()||!M->Freeform||!M->Freeform->Active()||!M->Flow->bDevRun||M->Flow->CaseId!=0)
   {Finish(M,TEXT("krever -S47Freeform, utviklerkjøring case 0 og en UserDir under /tmp"));return;}
   for(const TCHAR* Flag:{TEXT("S47FarmV2RouteTest"),TEXT("S47FarmWorldTest"),TEXT("S47FreeformTest"),TEXT("S47MotelTv")})if(FParse::Param(FCommandLine::Get(),Flag)){Finish(M,TEXT("ikke sammen med en annen prøve som styrer spilleren"));return;}
   // Isolate a numbered leg, or approach room 6 from the lot and exercise both doors and the walk back.
   if(FParse::Param(FCommandLine::Get(),TEXT("S47MotelV2Only"))||FParse::Value(FCommandLine::Get(),TEXT("S47MotelV2Only="),S.Only,false))
   {
    const bool bRoom=S.Only==TEXT("room6");
    const FString Prefix=bRoom?TEXT("3 "):S.Only+TEXT(" ");
    S.Route=Routes().IndexOfByPredicate([&](const FRoute& R){return R.Name.StartsWith(Prefix);});
    if(S.Route==INDEX_NONE||S.Only.IsEmpty()||S.Only.Contains(TEXT(" "))||(bRoom&&!MotelKeyRoute())){Finish(M,TEXT("ukjent delrute eller mangler -S47MotelV2ReyesKey"));return;}
    S.Total=bRoom?3:1;
   }
#if WITH_EDITOR
   if(BedContinue()&&(!BedAudit()||Room6Sight()||Room6CaptureRequested()||!User.StartsWith(TEXT("/tmp/s47-ed153-"))))
   {Finish(M,TEXT("Room6Continue requires isolated bed walk"));return;}
   if(BedAudit()&&(S.Only!=TEXT("room6")||!MotelKeyRoute())){Finish(M,TEXT("Room6Bed audit requires room6 with Reyes key"));return;}
   if(Backdrop()&&!Room6Sight()){Finish(M,TEXT("Room6Backdrop requires Room6Sight"));return;}
   if(Room6Sight()&&!Room6CaptureRequested()){Finish(M,TEXT("Room6Sight requires Room6Capture"));return;}
   if(Room6CaptureRequested()&&(S.Only!=TEXT("room6")||!MotelKeyRoute())){Finish(M,TEXT("Room6Capture requires -S47MotelV2Only=room6 -S47MotelV2ReyesKey"));return;}
#endif
   // (V2's floors are there only when its kit loaded, FS47MotelV2::Build; the installation's own audit line is in the log)
   if(!FMath::IsFinite(FS47MotelV2::FloorAt(Aisle,Room6Z))||!FMath::IsFinite(FS47MotelV2::FloorAt(Lot,697.5))){Finish(M,TEXT("motell V2 er ikke inne (ingen V2-flater ved rom 6 og på plassen)"));return;}
   if(M->UI)M->UI->Close(true);if(M->Freeform->Director)M->Freeform->Director->Stop();
   if(M->World->bDriving){Finish(M,TEXT("spilleren sitter i bilen ved start"));return;}
   if(M->World->Area!=Saro)M->World->Enter(Saro);
   S.Stage=1;S.At=Now;
   if(S.Only.IsEmpty()){UE_LOG(LogTemp,Display,TEXT("S47 MotelV2 routes START %d ruter og rom 6, bevis %s"),Routes().Num(),*S.Root);}
   else {UE_LOG(LogTemp,Display,TEXT("S47 MotelV2 quick START %s"),*S.Only);}
   return;
  }
  if(!S.Pending.IsEmpty())
  {
   if(M->Player)M->Player->TestMove.Reset();
   if(Now-S.ShotAt<.5)return;
   FScreenshotRequest::RequestScreenshot(S.Root/(S.Pending[0]+TEXT(".png")),true,false);S.Shot.Add(S.Pending[0]);S.Pending.RemoveAt(0);S.ShotAt=Now;S.Hold=Now+.3;return;
  }
  if(Now<S.Hold)return;
  AS47Walker* P=M->Player.Get();
  if(S.Stage==1)
  {
   if(M->World->bBusy||M->Mode!=US47Main::EMode::Play||Now-S.At<1)return;
   if(M->World->Area!=Saro){Finish(M,TEXT("kom ikke til SARO-området der motellet står"));return;}
#if WITH_EDITOR
   if(Room6CaptureRequested()&&!CaptureRoom6(Web,TEXT("before"),false)){Finish(M,TEXT("Room6Capture failed: before"));return;}
#endif
   S.Stage=2;BeginRoute(M);return;
  }
  if(S.Stage==2)
  {
   if(M->Mode!=US47Main::EMode::Play)return;
   if(M->UI&&M->UI->Modal())M->UI->Close(true);
   if(S.bAdvance)
   {
    S.bAdvance=false;
    if(!S.Only.IsEmpty()&&S.Only!=TEXT("room6")){Finish(M,FString());return;}
    if(S.Only.IsEmpty()&&++S.Route<Routes().Num()){BeginRoute(M);return;}
    // Room 6: the walker stands in its door's recess (end of 7b or quick approach 3), then in by the world's own way.
    if(FVector2D(P->Pos.X-Recess,P->Pos.Z-Room6Z).Size()>1.){S.Results.Add(TEXT("S47 MotelV2 room 6 FAIL: spilleren står ikke ved døra til rom 6"));Finish(M,TEXT("siste rute endte ikke ved rom 6"));return;}
    if(MotelKeyRoute())
    {
     auto* Pred=M->Freeform->Predecessor.Get();
     const int32 Door=ProxyNode(M,TEXT("room6Door"));
     if(!Pred||!FS47Predecessor::Room6On()||!M->Web->Node(Door)){Finish(M,TEXT("mangler Reyes eller romdøra"));return;}
     Pred->TestRoom6Key();
     const FVector Eye=P->EyeUE();
     const FString Picked=M->Inter->Pick(Eye,M->Web->WorldUE(Door)-Eye);
     UE_LOG(LogTemp,Display,TEXT("S47 MotelV2 room 6: Reyes key, Pick '%s' at %s"),*Picked,*Where(P));
     if(Picked!=TEXT("room6Door")){Finish(M,TEXT("blikket med nøkkel treffer ikke døra til rom 6"));return;}
#if WITH_EDITOR
     if(Backdrop()&&!ProjectBackdrop(Web)){Finish(M,TEXT("Room6Backdrop failed preparation"));return;}
#endif
     M->Inter->UseId(Picked);
    }
    else M->World->GoRoom6();
    S.Stage=3;S.At=Now;return;
   }
   Step(M,Now);return;
  }
  if(S.Stage==3)
  {
   if(Now-S.At<3.)return; // (past GoRoom6's half second and its fade, so the picture is of the room)
   if(M->World->bBusy||M->World->Area!=TEXT("room6")){if(Now-S.At>12){S.Results.Add(TEXT("S47 MotelV2 room 6 FAIL: GoRoom6 kom ikke inn i rom 6"));++S.Ran;Finish(M,TEXT("rom 6 kunne ikke gås inn i"));}return;}
   if(MotelKeyRoute()&&(!M->Freeform->Predecessor||!M->Freeform->Predecessor->Room6Opened())){Finish(M,TEXT("rom 6 ikke registrert åpnet med nøkkel"));return;}
   const bool bIn=FMath::IsFinite(P->FloorY)&&FMath::IsFinite(P->Pos.X)&&FMath::IsFinite(P->Pos.Z);
   // Reyes uses the same transition. Require an actual surface at the authored floor.
   FHitResult Under;FCollisionQueryParams UnderQ(SCENE_QUERY_STAT(S47MotelV2RouteRoom6),true,P);
   const bool bUnder=M->Web->GetWorld()->LineTraceSingleByChannel(Under,S47Three::ToUE(P->Pos.X,P->FloorY+.5,P->Pos.Z),S47Three::ToUE(P->Pos.X,P->FloorY-.5,P->Pos.Z),ECC_Visibility,UnderQ);
   UE_LOG(LogTemp,Display,TEXT("S47 MotelV2 room 6: inne ved %s, gulvflate under føttene: %s"),*Where(P),
    bUnder?*FString::Printf(TEXT("%s på %.3f"),*GetNameSafe(Under.GetComponent()),S47Three::ToThree(Under.ImpactPoint).Y):TEXT("ingen treff"));
   if(!bIn){S.Results.Add(TEXT("S47 MotelV2 room 6 FAIL: spilleren har ingen gyldig plass i rom 6"));++S.Ran;Finish(M,TEXT("rom 6 ga ingen gyldig plass"));return;}
   if(!bUnder||FMath::Abs(P->FloorY)>.015||FMath::Abs(S47Three::ToThree(Under.ImpactPoint).Y-P->FloorY)>.015)
   {
    Photo(TEXT("rom6-gulv-FAIL"));S.Results.Add(TEXT("S47 MotelV2 room 6 FAIL: ingen gulvflate ved rommets nullnivå innen 1,5 cm"));++S.Ran;
    Finish(M,TEXT("feil ganghøyde eller gulvtreff i rom 6"));return;
   }
#if WITH_EDITOR
   if(Backdrop()&&!BackdropLive(Web)){Finish(M,TEXT("Room6Backdrop missing on arrival"));return;}
#endif
#if WITH_EDITOR
   if(BedContinue()&&(!P->Walkable(P->Pos.X,P->Pos.Z)||FVector2D(P->Pos.X+1.4,P->Pos.Z+7995.7).Size()>.02))
   {Finish(M,TEXT("Room6Continue arrival"));return;}
#endif
   Photo(TEXT("rom6-ankomst"));
#if WITH_EDITOR
   if(Room6Sight()){S.Stage=31;S.At=Now;return;}
#endif
   if(MotelKeyRoute()){S.Stage=6;S.At=Now;return;}
   M->World->LeaveRoom6();S.Stage=4;S.At=Now;return;
  }
#if WITH_EDITOR
  // After the original arrival screenshot, look about from the same walk without moving the player.
  if(S.Stage>=31&&S.Stage<=34)
  {
   const auto Anchor=Web->Pose(TEXT("world.room6.anchors.arrive"));
   if(!Room6Sight()||M->World->Area!=TEXT("room6")||M->World->bBusy||M->Mode!=US47Main::EMode::Play
      ||!Anchor.bValid||!FMath::IsFinite(Anchor.Yaw)||!FMath::IsFinite(P->FloorY)||FMath::Abs(P->FloorY)>.015
      ||P->Pos.ContainsNaN()||FVector2D(P->Pos.X-Anchor.X,P->Pos.Z-Anchor.Z).Size()>.015||M->World->Indoors(P->Pos))
   {Finish(M,TEXT("Room6Sight: not at arrival"));return;}
   if(S.Stage==34){S.Stage=6;S.At=Now;return;}
   const int32 Index=S.Stage-31;
   const TCHAR* Views[]={TEXT("walk-left"),TEXT("walk-out"),TEXT("walk-right")};
   const double Offset[]={UE_DOUBLE_HALF_PI,UE_DOUBLE_PI,-UE_DOUBLE_HALF_PI};
   P->TestMove.Reset();P->Yaw=Anchor.Yaw+Offset[Index];P->Pitch=-.06;
   if(Backdrop()&&!BackdropLive(Web)){Finish(M,TEXT("Room6Backdrop missing at sight"));return;}
   UE_LOG(LogTemp,Display,TEXT("S47 Room6Sight %s %s yaw=%.6f"),Views[Index],*Where(P),double(P->Yaw));
   Photo(Views[Index]);++S.Stage;return;
  }
#endif
#if WITH_EDITOR
  if(S.Stage==39)
  {
   if(Now-S.At>12.){Finish(M,TEXT("Room6Continue timeout"));return;}
   if(M->World->bBusy||M->Mode!=US47Main::EMode::Play||Now-S.At<1.)return;
   if(!BedContinue()||S.bBedLoaded||!M->Flow->bDevRun||M->Flow->CaseId!=0||!M->IsFreeform()||!M->Freeform||!M->Freeform->Active()
      ||!M->Freeform->Predecessor||!M->Freeform->Predecessor->HasRoom6Key()||!M->Freeform->Predecessor->Room6Opened()
      ||M->World->Area!=TEXT("room6")||!P->IsActive()||!P->Walkable(P->Pos.X,P->Pos.Z)||!BedModel(Web,false)
      ||!FVector2D(P->Pos.X,P->Pos.Z).Equals(S.BedSaved,.001))
   {Finish(M,TEXT("Room6Continue actual restore"));return;}
   S.bBedLoaded=true;S.Stage=6;S.At=Now;
   UE_LOG(LogTemp,Display,TEXT("S47 Room6Continue restored x=%.6f z=%.6f key=1 opened=1"),P->Pos.X,P->Pos.Z);
   // Recheck the actual floor ray at the restored position. No new Place or key grant.
  }
  if(S.Stage>=40&&S.Stage<=49){BedWalk(M,Web,Now);return;}
#endif
  if(S.Stage==6)
  {
   if(Now-S.At>8){P->TestMove.Reset();Finish(M,TEXT("kom ikke over terskelen i rom 6"));return;}
   const FVector2D D(-1.4-P->Pos.X,-7997.7-P->Pos.Z);
   if(D.Size()>.08)
   {
    P->Yaw=FMath::Atan2(-D.X,-D.Y);P->Pitch=-.08;
    P->TestMove=FVector2D(0,-FMath::Min(1.,D.Size()/.4));return;
   }
   P->TestMove.Reset();
   if(!M->World->Indoors(P->Pos)||FMath::Abs(P->FloorY)>.015){Finish(M,TEXT("rom 6 mangler riktig innside eller ganghøyde"));return;}
   FHitResult FloorHit;
   const FCollisionQueryParams FloorQuery(SCENE_QUERY_STAT(S47MotelV2Inside),true,P);
   if(!M->Web->GetWorld()->LineTraceSingleByChannel(FloorHit,S47Three::ToUE(P->Pos.X,.5,P->Pos.Z),S47Three::ToUE(P->Pos.X,-.5,P->Pos.Z),ECC_Visibility,FloorQuery)
    ||FMath::Abs(S47Three::ToThree(FloorHit.ImpactPoint).Y-P->FloorY)>.015)
   {Photo(TEXT("rom6-innside-FAIL"));Finish(M,TEXT("mangler gulvtreff innen 1,5 cm inne i rom 6"));return;}
#if WITH_EDITOR
   if(Room6CaptureRequested()&&!CaptureRoom6(Web,TEXT("inside"),true)){Finish(M,TEXT("Room6Capture failed: inside"));return;}
#endif
#if WITH_EDITOR
   if(BedAudit())
   {
    if(BedContinue()&&!S.bBedLoaded)
    {
     const FString File=S.Root/TEXT("room6-disk.json");
     S.BedSaved=FVector2D(P->Pos.X,P->Pos.Z);
     if(!P->Walkable(P->Pos.X,P->Pos.Z)||!BedModel(Web,false)||FPaths::FileExists(File)
        ||!FFileHelper::SaveStringToFile(S47J::Write(M->Flow->GameState()),*File))
     {Finish(M,TEXT("Room6Continue save"));return;}
     UE_LOG(LogTemp,Display,TEXT("S47 Room6Continue saved x=%.6f z=%.6f"),P->Pos.X,P->Pos.Z);
     S.Stage=40;S.At=Now;S.Last=P->Pos;S.RouteWalked=0;S.Phase=0;return;
    }
    Photo(TEXT("rom6-inne"));S.Stage=40;S.At=Now;S.Last=P->Pos;S.RouteWalked=0;S.Phase=0;return;
   }
#endif
   Photo(TEXT("rom6-inne"));S.Stage=7;S.At=Now;return;
  }
  if(S.Stage==7)
  {
   if(Now-S.At<.5)return;
   const int32 Door=M->Web->Handle(TEXT("world.room6.proxies.door"));
   if(!M->Web->Node(Door)){Finish(M,TEXT("mangler utgang i rom 6"));return;}
   const FVector Eye=P->EyeUE();
   const FString Picked=M->Inter->Pick(Eye,M->Web->WorldUE(Door)-Eye);
   UE_LOG(LogTemp,Display,TEXT("S47 MotelV2 room 6: exit Pick '%s' at %s"),*Picked,*Where(P));
   if(Picked!=TEXT("r6ff:door")){Finish(M,TEXT("utgangsdøra i rom 6 svarer ikke"));return;}
#if WITH_EDITOR
   if(Backdrop()){ClearBackdrop();UE_LOG(LogTemp,Display,TEXT("S47 Room6Backdrop cleared before return"));}
#endif
   M->Inter->UseId(Picked);S.Stage=4;S.At=Now;return;
  }
  if(S.Stage==4)
  {
   if(Now-S.At<1.4)return;
   if(M->World->bBusy||M->World->Area!=Saro){if(Now-S.At>12){S.Results.Add(TEXT("S47 MotelV2 room 6 FAIL: LeaveRoom6 kom ikke ut igjen"));++S.Ran;Finish(M,TEXT("kom ikke ut av rom 6"));}return;}
   if(Now-S.At<2.2)return;
   FString Why;const double Off=FVector2D(P->Pos.X-Recess,P->Pos.Z-Room6Z).Size();
   const bool bFloor=FloorHere(M,Why);const bool bGood=bFloor&&Off<2.5;
   const FString Line=FString::Printf(TEXT("S47 MotelV2 room 6 %s: inn og ut, satt tilbake ved %s, %.2f m fra døra%s%s"),bGood?TEXT("PASS"):TEXT("FAIL"),*Where(P),Off,bFloor?TEXT(""):TEXT(": "),*Why);
   UE_LOG(LogTemp,Display,TEXT("%s"),*Line);S.Results.Add(Line);Note(TEXT("rom 6"),TEXT("in-out"),bGood,Line);++S.Ran;if(bGood)++S.Passed;
#if WITH_EDITOR
   if(Room6CaptureRequested()&&!CaptureRoom6(Web,TEXT("return"),false)){Finish(M,TEXT("Room6Capture failed: return"));return;}
#endif
   Photo(TEXT("rom6-ute"));
   // and away from the door on foot, to the lot
   S.Stage=5;S.Phase=0;S.Wp=0;S.HaveLast=false;S.Best=1e9;S.BestAt=Now;S.RouteWalked=0;S.FloorLo=S.FloorHi=P->FloorY;return;
  }
  if(S.Stage==5)
  {
   if(M->Mode!=US47Main::EMode::Play)return;
   if(M->UI&&M->UI->Modal())M->UI->Close(true);
   static const FVector2D Out[]={FVector2D(Aisle,Room6Z),FVector2D(Aisle,697.5),FVector2D(Lot,697.5)};
   const auto End=[&](bool bGood,const FString& Why)
   {
    P->TestMove.Reset();
    const FString Line=bGood?FString::Printf(TEXT("S47 MotelV2 route 8 ut av rom 6-plass midt PASS stopp %s, gikk %.1f m"),*Where(P),S.RouteWalked)
     :FString::Printf(TEXT("S47 MotelV2 route 8 ut av rom 6-plass midt FAIL stoppet ved %s, mot%s: %s"),*Where(P),*HitWhat(M),*Why);
    UE_LOG(LogTemp,Display,TEXT("%s"),*Line);S.Results.Add(Line);Note(TEXT("8"),TEXT("route"),bGood,Line);++S.Ran;if(bGood)++S.Passed;
    Finish(M,FString());
   };
   if(S.Wp>=int32(UE_ARRAY_COUNT(Out))){End(true,FString());return;}
   const double Dx=Out[S.Wp].X-P->Pos.X,Dz=Out[S.Wp].Y-P->Pos.Z,D=FMath::Sqrt(Dx*Dx+Dz*Dz);
   if(S.HaveLast){const double Moved=FVector2D(P->Pos.X-S.Last.X,P->Pos.Z-S.Last.Z).Size();if(Moved>.65){End(false,TEXT("posisjonen hoppet"));return;}S.Walked+=Moved;S.RouteWalked+=Moved;}
   S.Last=FVector(P->Pos.X,P->FloorY,P->Pos.Z);S.HaveLast=true;
   if(D<.08){P->TestMove.Reset();++S.Wp;S.Best=1e9;S.BestAt=Now;return;}
   if(D<S.Best-.05){S.Best=D;S.BestAt=Now;}
   if(Now-S.BestAt>4){End(false,FString::Printf(TEXT("kom ikke videre mot (x %.2f, z %.2f), %.2f m igjen"),Out[S.Wp].X,Out[S.Wp].Y,D));return;}
   P->Yaw=FMath::Atan2(-Dx,-Dz);P->Pitch=-.08;P->TestMove=FVector2D(0,-FMath::Min(1.,D/.4));P->bTestRun=false;
  }
 }
}
