// Explicit isolated camera fixtures. These do not claim walking, controller or driving proof.
#include "S47Web.h"
#include "S47WorldLayer.h"
#if WITH_EDITOR
#include "S47TownLevel.h"
#include "S47FreeformTerrain.h"
#include "S47RoadTerrain.h"
#include "S47FarmWorld.h"
#include "Engine/World.h"
#include "Engine/Level.h"
#endif
#include "S47SaroSite.h"
#include "S47Fleet.h"
#include "S47TownBuildings.h"
#include "S47MotelV2.h"
#include "S47Office.h"
#include "S47SaroInterior.h"
#include "S47SaroDoorDetail.h"
#include "S47OfficeOwned.h"
#include "S47PhotoLabTrayFix.h"
#include "S47HighwayPower.h"
#include "S47CountyMap.h"
#include "S47SaroV2.h"
#include "S47SaroNight.h"
#include "S47SaroPower.h"
#include "S47DishArray.h"
#include "S47Three.h"
#include "S47Main.h"
#include "S47World.h"
#include "S47Walker.h"
#include "S47Flow.h"
#include "S47Story.h"
#include "S47Startup.h"
#include "S47Warmup.h"
#include "S47Freeform.h"
#include "S47Sky.h"
#include "S47WorldLife.h"
#include "S47UI.h"
#include "Components/LocalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInterface.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"
DEFINE_LOG_CATEGORY_STATIC(LogS47ProductionViews,Log,All);
namespace
{
 // A screenshot request is asynchronous. File existence alone can observe a partial PNG;
 // require its signature and complete terminal IEND before changing the review scene.
 bool ProductionPngWritten(const FString& Path)
 {
  TUniquePtr<IFileHandle> File(FPlatformFileManager::Get().GetPlatformFile().OpenRead(*Path,true));
  if(!File || File->Size()<20)return false;
  static const uint8 Signature[]={137,80,78,71,13,10,26,10};
  static const uint8 End[]={0,0,0,0,73,69,78,68,174,66,96,130};
  uint8 Header[8],Tail[12];
  return File->Read(Header,sizeof(Header)) && File->Seek(File->Size()-sizeof(Tail)) && File->Read(Tail,sizeof(Tail))
   && FMemory::Memcmp(Header,Signature,sizeof(Header))==0 && FMemory::Memcmp(Tail,End,sizeof(Tail))==0;
 }
 bool ProductionLabFootClear(AS47Web* W,const FVector& Foot,double Radius,double& Clearance)
 {
  if(!W||W->Area()!=TEXT("saro"))return false;
  const FS47Area Lab=W->Rect(TEXT("yard.zone.lab"));
  if(!Lab.bValid||!Lab.Contains(Foot.X,Foot.Z,-Radius))return false;
  int32 Zones=0;
  for(const FS47Rect& R:W->Zones())if(R.Id==TEXT("lab")&&R.bEnabled&&
   FMath::IsNearlyEqual(R.MinX,Lab.MinX)&&FMath::IsNearlyEqual(R.MaxX,Lab.MaxX)&&
   FMath::IsNearlyEqual(R.MinZ,Lab.MinZ)&&FMath::IsNearlyEqual(R.MaxZ,Lab.MaxZ))++Zones;
  if(Zones!=1)return false;
  Clearance=TNumericLimits<double>::Max();
  for(const FS47Rect& C:W->Colliders())if(C.bEnabled)
  {
   const double X=FMath::Max3(C.MinX-Foot.X,0.,Foot.X-C.MaxX);
   const double Z=FMath::Max3(C.MinZ-Foot.Z,0.,Foot.Z-C.MaxZ);
   Clearance=FMath::Min(Clearance,FMath::Sqrt(X*X+Z*Z));
  }
  return Clearance>=Radius;
 }
 bool ProductionLabDetailReady(AS47Web* W,TArray<FString>& Lines)
 {
  // A bounded installation check, not PhotoLabDetail's strict post-bake asset
  // contract, visual acceptance, exposure timing or a player interaction test.
  static const TCHAR* Names[]={TEXT("SM_PhotoLab_WetCabinetDetail"),TEXT("SM_PhotoLab_RinseSink"),
   TEXT("SM_PhotoLab_EnlargerDetail"),TEXT("SM_PhotoLab_ProcessDetails"),TEXT("SM_PhotoLab_StorageDetail"),
   TEXT("SM_PhotoLab_ArchiveDetail"),TEXT("SM_PhotoLab_RecordsDetail"),TEXT("SM_PhotoLab_SafelightHousing"),
   TEXT("SM_PhotoLab_Ventilation"),TEXT("SM_PhotoLab_UtilityDetail")};
  const int32 Parent=W->Handle(TEXT("yard.occluders[2]"));
  const FS47WebNode* Lab=W->Node(Parent);
  bool Ok=Lab&&Lab->Comp.IsValid()&&Lab->Parent==W->Handle(TEXT("yard.group"))&&
   W->NodeWorldThree(Parent).Equals(FTransform::Identity,.0001)&&W->ObjAt(Parent).Shown();
  TSet<FString> Seen;int32 Count=0;
  for(int32 I=0;I<W->PartCount();++I)
  {
   const FS47WebNode* N=W->Node(I);
   if(!N||!N->Name.StartsWith(TEXT("photoLabDetail:")))continue;
   ++Count;const FString Name=N->Name.RightChop(15);
   bool Known=false;for(const TCHAR* Expected:Names)Known|=Name==Expected;
   const bool Unique=!Seen.Contains(Name);Seen.Add(Name);
   const UStaticMeshComponent* C=Cast<UStaticMeshComponent>(N->Comp.Get());
   const AActor* Owner=C?C->GetOwner():nullptr;
   const bool Authored=IsValid(Owner)&&W->SaroLayer&&Owner->GetLevel()==W->SaroLayer->Get()
    &&Owner->GetRootComponent()==C&&!C->GetAttachParent()&&!Owner->IsHidden()&&Owner->Tags.Num()==1
    &&Owner->ActorHasTag(FName(*(FString(TEXT("S47SaroPart.photolab."))+Name)));
   const bool Attached=Owner==W&&Lab&&C&&C->GetAttachParent()==Lab->Comp.Get();
   bool Part=Known&&Unique&&C&&C->GetStaticMesh()&&Lab&&N->Parent==Parent&&W->NodeOf(C)==I&&
    (Authored||Attached)&&N->bVis&&W->ObjAt(I).Shown()&&C->IsVisible()&&!C->bHiddenInGame&&
    C->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&!C->GetGenerateOverlapEvents()&&
    C->GetComponentTransform().Equals(FTransform::Identity,.001);
   if(C&&C->GetStaticMesh())
   {
    const FString Path=TEXT("/Game/Signal47/Art/PhotoLab/")+Name+TEXT(".")+Name;
    Part&=C->GetStaticMesh()->GetPathName()==Path&&C->GetNumMaterials()>0;
    for(int32 Slot=0;Slot<C->GetNumMaterials();++Slot)
    {
     UMaterialInterface* Material=C->GetMaterial(Slot);FLinearColor Glow;
     Part&=Material&&Material->GetPathName().StartsWith(TEXT("/Game/Signal47/Art/PhotoLab/Materials/M_PhotoLab_"))&&
      Material->GetVectorParameterValue(FMaterialParameterInfo(TEXT("EmissiveFactor")),Glow)&&
      FMath::Max3(FMath::Abs(Glow.R),FMath::Abs(Glow.G),FMath::Abs(Glow.B))<.0001f;
    }
   }
   Ok&=Part;
   Lines.Add(FString::Printf(TEXT("photolab fixture part %s %s: typed native mesh, fixed parent, visible, NoCollision, nonemissive material bindings"),*Name,Part?TEXT("PASS"):TEXT("FAIL")));
  }
  Ok&=Count==UE_ARRAY_COUNT(Names)&&Seen.Num()==UE_ARRAY_COUNT(Names);
  Lines.Add(FString::Printf(TEXT("photolab fixture installation %s: %d exact adopted parts; strict baked topology/UV/LOD contract and visual review separate"),Ok?TEXT("PASS"):TEXT("FAIL"),Count));
  return Ok;
 }
}
void AS47Web::BeginProductionViews()
{
#if !WITH_EDITOR
 if(FParse::Param(FCommandLine::Get(),TEXT("S47NorthContact")))
 {
  UE_LOG(LogS47ProductionViews,Error,TEXT("S47: production views FAIL -S47NorthContact requires an editor build"));
  FPlatformMisc::RequestExitWithStatus(false,1);
  return;
 }
#endif
 if(FParse::Param(FCommandLine::Get(),TEXT("S47ProductionCab")))
 {
  struct FCab {bool Done=false;double Since=0;FVector Start=FVector::ZeroVector;};const auto P=MakeShared<FCab>();const TWeakObjectPtr<AS47Web> Self=this;FTimerHandle Timer;
  GetWorldTimerManager().SetTimer(Timer,[Self,P]{
   if(P->Done)return;auto* M=Self.IsValid()?US47Main::Get(Self.Get()):nullptr;
   if(!M||!M->World||!M->Flow||!M->Player||M->Flow->bStarting||M->World->bBusy||!M->World->bDriving||M->Mode!=US47Main::EMode::Play)return;
   auto* T=M->World->CabTruck();auto* D=M->World->CabDrive();if(!T||!D)return;
   FString UserDir;if(!M->Flow->bDevRun||M->Flow->CaseId!=0||!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),UserDir)||!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(M->Flow->Saves.Dir),FPaths::ConvertRelativePathToFull(UserDir)))return;
   D->SetLook(-.08,-.32);const double Now=FPlatformTime::Seconds();if(!P->Since){P->Since=Now;P->Start=T->Position;return;}if(Now-P->Since<4)return;
   TArray<FString> Lines;bool Ok=T->AuditProductionArt(Lines)&&FVector::Dist(T->Position,P->Start)>.5;
   for(const auto& Line:Lines)UE_LOG(LogS47ProductionViews,Display,TEXT("S47: cab %s"),*Line);
   UE_LOG(LogS47ProductionViews,Display,TEXT("S47: production cab %s distance=%.3fm speed=%.3fm/s; normal drive controller and fitted cockpit"),Ok?TEXT("PASS"):TEXT("FAIL"),FVector::Dist(T->Position,P->Start),M->World->DrivingSpeed());P->Done=true;
  },.1f,true);
 }
 if(!FParse::Param(FCommandLine::Get(),TEXT("S47ProductionViews")))return;
 struct FView {const TCHAR* Name;const TCHAR* Area;FVector Foot,Target;double CustomClock=0.;bool bUseClock=false;};
 static const FView Views[]={
  {TEXT("saro-east-wing"),TEXT("saro"),{18,0,24},{29.6,1.5,5.55}},
  {TEXT("saro-staff-cars"),TEXT("saro"),{21,0,18},{29,.5,9.8}},
  {TEXT("saro-utilities"),TEXT("saro"),{-15,0,27},{2,4,17}},
  {TEXT("saro-service"),TEXT("saro"),{4,0,13.5},{8.9,.9,8}},
  {TEXT("sheriff"),TEXT("diner"),{7989,0,2110},{7981,8.8,2107.3}},
  {TEXT("laundry"),TEXT("diner"),{7989,0,2130},{7981,9.5,2132}},
  {TEXT("cinema"),TEXT("diner"),{7991,0,2157},{7983,11.0,2162}},
  {TEXT("feed"),TEXT("diner"),{7992,0,2195},{7981,12.1,2202}},
  {TEXT("church"),TEXT("diner"),{8014,0,2089},{8024,9,2095.5}},
  {TEXT("motel-court"),TEXT("saro"),{-37.5,0,694},{-43,0,698}},
  {TEXT("motel-office"),TEXT("saro"),{-42,0,673},{-46.5,-.7,674.7}},
  {TEXT("room6"),TEXT("room6"),{-1.4,0,-7997.7},{1,1,-8001.4}},
  {TEXT("room6-bath"),TEXT("room6"),{-1.05,0,-8003.55},{-.3,1,-8004.95}},
  {TEXT("field-hut"),TEXT("station01"),{-7,0,8008},{-11,1.35,8003.3}},
  {TEXT("field-interior"),TEXT("station01"),{-10.6,0,8003.7},{-11.5,1.1,8001.9}},
  {TEXT("field-transit"),TEXT("station01"),{5,0,7998},{3,1.1,7996}},
  {TEXT("field-phone"),TEXT("station01"),{-11.5,0,8003.4},{-12.85,1.6,8002.7}},
  {TEXT("archive-shelves"),TEXT("saro"),{-3.2,0,7.3},{-5.4,1.1,8.9}},
  {TEXT("archive-recorder"),TEXT("saro"),{-1.9,0,9.3},{-1.1,1.5,10.22}},
  {TEXT("motel-pool-gate"),TEXT("saro"),{-53.2,0,680.6},{-59,-2.1,674}},
  {TEXT("motel-pool-north"),TEXT("saro"),{-57.8,0,666.4},{-59,-2.1,674.5}},
  {TEXT("motel-reception-tv"),TEXT("saro"),{-45.2,0,675.8},{-47.77,-.37,676.85}},
  {TEXT("motel-arrival"),TEXT("saro"),{-30.8,0,669.7},{-45.1,-.4,683}},
  // ENV-03: the crossing's flasher, a long-lens look up from the shoulder and the whole span.
  {TEXT("signal-close"),TEXT("diner"),{8004.2,0,2006},{8000.5,10.85,2000}},
  {TEXT("signal-span"),TEXT("diner"),{8012,0,1995},{8000.5,10.6,2002}},
  {TEXT("signal-close-later"),TEXT("diner"),{8004.2,0,2006},{8000.5,10.85,2000}},
  {TEXT("motel-phone-wall"),TEXT("saro"),{-44.6,0,668.7},{-44.6,-1.2,671.25}},
  {TEXT("motel-pool-exterior"),TEXT("saro"),{-49,0,668.8},{-53.55,-1.95,665.55}},
  {TEXT("homes-h01"),TEXT("diner"),{8011,0,2133},{8024,8.8142,2133}},
  {TEXT("homes-h02"),TEXT("diner"),{8011,0,2156.5},{8024.5,9.5031,2156.5}},
  {TEXT("homes-h03"),TEXT("diner"),{8012,0,2185},{8025,10.31875,2185}},
  {TEXT("homes-h04"),TEXT("diner"),{7994,0,2241},{7981,12.76855,2241}},
  {TEXT("homes-sign-south"),TEXT("diner"),{8001.8,0,2335},{8008.6,14.7472,2315}},
  {TEXT("homes-sign-north"),TEXT("diner"),{8001.8,0,1865},{7991.4,4.3622,1895}},
  // ART-01: Dale's desk papers in Operations, from the chair side of the desk.
  {TEXT("office-desk"),TEXT("saro"),{.30,0,8.70},{.25,.80,9.50}},
  {TEXT("office-desk-left"),TEXT("saro"),{-.12,0,9.0},{-.12,.81,9.55}},
  {TEXT("office-desk-right"),TEXT("saro"),{.75,0,9.0},{.75,.81,9.60}},
  {TEXT("office-contact-close"),TEXT("saro"),{.76,0,8.98},{.76,.81,9.42}},
  // ART01: legal exterior cameras keep the complete 2:3 print inside the glass.
  {TEXT("cinema-poster-left"),TEXT("diner"),{7988.7,0,2169},{7985.163,10.497393,2169}},
  {TEXT("cinema-poster-right"),TEXT("diner"),{7988.7,0,2155},{7985.163,10.497393,2155}},
  // SARO interiors: explicit fixed cameras, separate from the unchanged desk views.
  // Research board faces -X at x1.65, z8.13..10.19; camera clears the west cabinet.
  {TEXT("office-room-overview"),TEXT("saro"),{.40,0,7.75},{.50,1.35,9.25}},
  {TEXT("office-research-wall"),TEXT("saro"),{0,0,8.65},{1.65,1.76,9.16}},
  {TEXT("office-corridor-west-east"),TEXT("saro"),{-5.35,0,5.70},{.90,1.10,5.80}},
  {TEXT("office-passing-bay"),TEXT("saro"),{.35,0,5.45},{.40,1.35,7.15}},
  // Photolab fixtures append after every existing index. All stand inside the
  // original lab walk rectangle with a clear 0.27m body radius.
  {TEXT("photolab-overview"),TEXT("saro"),{15.7,0,-.85},{15.9,1.25,-3.85}},
  {TEXT("photolab-wetbench-enlarger"),TEXT("saro"),{16.2,0,-4.1},{16.6,1.28,-5.43}},
  {TEXT("photolab-records-storage"),TEXT("saro"),{14.35,0,-2.5},{17.75,1.02,-1.4}},
  {TEXT("office-owned-props"),TEXT("saro"),{.4,0,8.3},{-.60,.23,8.70}},
  // Temporary Tripo bodies, from the same fixed cameras with and without the new visuals.
  {TEXT("tripo-dale"),TEXT("saro"),{-.10,0,7.65},{1.07,1.15,7.88}},
  {TEXT("tripo-radio-woman"),TEXT("diner"),{7988.30,0,2135.00},{7985.57,8.47,2132.75}},
  {TEXT("tripo-diner-patron"),TEXT("diner"),{7978.40,0,2003.70},{7976.55,5.38,2001.55}},
  // SARO interior revision: ordinary eye-height views with the live room layout.
  {TEXT("interior-corridor-east-west"),TEXT("saro"),{1.20,0,5.25},{-4.8,1.35,5.7}},
  {TEXT("interior-control-wide"),TEXT("saro"),{-.3,0,2.8},{.5,1.35,-3.7}},
  {TEXT("interior-control-rack"),TEXT("saro"),{3.65,0,.2},{5.5,1.2,-1.75}},
  {TEXT("interior-control-console"),TEXT("saro"),{.35,0,-1.4},{.15,1.1,-4.0}},
  {TEXT("interior-phone-detail"),TEXT("saro"),{1.85,0,3.15},{3.02,.85,2.36}},
  {TEXT("interior-jacket-detail"),TEXT("saro"),{4.5,0,3.3},{5.88,1.43,2.42}},
  {TEXT("interior-rx3-detail"),TEXT("saro"),{4.0,0,-2.40},{5.34,1.00,-2.44}},
  {TEXT("interior-fixture-detail"),TEXT("saro"),{-.70,0,5.70},{.20,2.75,5.70}},
  {TEXT("array-foundation"),TEXT("saro"),{17,-.62,-34},{9.5,.15,-42}},
  {TEXT("saro-overlay-ceiling"),TEXT("saro"),{0,0,1.5},{2.6,2.9,4.3}},
  {TEXT("saro-overlay-floor"),TEXT("saro"),{0,0,1.5},{2,.01,3.8}},
  {TEXT("saro-overlay-pipe"),TEXT("saro"),{30.5,-.576,7.3},{31.85,.4,5.6}},
  // Independent lower-wall diagnosis: ordinary eye height, close and oblique
  // views of measured coplanar g220/ControlRoomFinishes surfaces. Static poses.
  {TEXT("saro-wall-base-south-front"),TEXT("saro"),{.2,0,2.5},{.2,.16,4.477}},
  {TEXT("saro-wall-base-south-oblique"),TEXT("saro"),{.9,0,3.2},{-1.,.16,4.477}},
  {TEXT("saro-wall-base-east"),TEXT("saro"),{4.1,0,2.6},{5.977,.16,3.2}},
  {TEXT("saro-wall-base-west"),TEXT("saro"),{-3.4,0,1.2},{-5.977,.16,.95}},
  // Etappe 7: SARO Operator Room (Plan Serie 01 16/16) + Caliche Pilot (C1-C5 & legacy aliases).
  {TEXT("e7-a01-door-wide"),TEXT("saro"),{-2.40,0,4.05},{.80,1.30,-3.50}},
  {TEXT("e7-a02-operator-seat"),TEXT("saro"),{.05,1.22,-2.85},{.15,1.15,-4.15}},
  {TEXT("e7-a03-console-angle"),TEXT("saro"),{-3.35,0,-2.55},{1.8,1.05,-3.95}},
  {TEXT("e7-a04-window-back"),TEXT("saro"),{-.6,0,-2.75},{-1.4,1.35,4.4}},
  {TEXT("e7-d05-crt-desk"),TEXT("saro"),{-.38,.90,-3.48},{.0,.88,-3.92}},
  {TEXT("e7-d06-cable-rear"),TEXT("saro"),{.60,.95,-3.72},{.43,.81,-4.10}},
  {TEXT("e7-d07-receiver"),TEXT("saro"),{4.35,0,-2.38},{5.34,1.05,-2.44}},
  {TEXT("e7-d08-recorder"),TEXT("saro"),{-4.45,1.40,-3.10},{-5.40,1.44,-4.02}},
  {TEXT("e7-d09-log-lamp"),TEXT("saro"),{.38,1.15,-3.40},{.56,.80,-3.82}},
  {TEXT("e7-d10-lamp-glass"),TEXT("saro"),{1.35,1.24,-3.55},{.45,1.02,-4.35}},
  {TEXT("e7-d11-chair-floor"),TEXT("saro"),{-1.25,.46,-2.35},{.05,.26,-3.10}},
  {TEXT("e7-d12-rx-rack"),TEXT("saro"),{3.65,0,.20},{5.50,1.20,-1.75}},
  {TEXT("e7-l13-night-base"),TEXT("saro"),{.05,1.22,-2.85},{.15,1.15,-4.15}},
  {TEXT("e7-l14-lamp-off"),TEXT("saro"),{.05,1.22,-2.85},{.15,1.15,-4.15}},
  {TEXT("e7-l15-parked"),TEXT("saro"),{.05,1.22,-2.85},{.15,1.15,-4.15}},
  {TEXT("e7-l16-blackout"),TEXT("saro"),{.05,1.22,-2.85},{.15,1.15,-4.15}},
  // Caliche Pilot C1-C5 (CalichePilot/README.md exact clocks).
  {TEXT("e7-c1-0800-door"),TEXT("diner"),{7983.6,0,2067.2},{7993.0,6.1,2059.0},-16.*3600.,true},
  {TEXT("e7-c2-1300-pumps"),TEXT("diner"),{7994.8,0,2051.5},{7988.0,6.2,2058.5},-11.*3600.,true},
  {TEXT("e7-c3-1940-approach"),TEXT("diner"),{8004.0,0,2092.0},{7986.5,6.5,2058.0},-(5.+26./60.)*3600.,true},
  {TEXT("e7-c4-2300-canopy"),TEXT("diner"),{7993.8,0,2054.8},{7984.5,6.9,2064.5},-1.*3600.,true},
  {TEXT("e7-c5-0300-plains"),TEXT("diner"),{7992.5,0,2048.0},{8045.0,14.5,2034.0},+3.*3600.,true},
  // Kept Caliche overview aliases for continuous D->E comparison.
  {TEXT("e7-caliche-shop"),TEXT("diner"),{7989.5,0,2073.5},{7981.5,6.7,2071.5}},
  {TEXT("e7-caliche-pumps"),TEXT("diner"),{7994.8,0,2051.5},{7988.0,6.2,2058.5}},
  {TEXT("e7-caliche-canopy"),TEXT("diner"),{7986.8,0,2062.0},{7979.5,6.8,2070.5}},
  {TEXT("e7-caliche-approach"),TEXT("diner"),{7998.5,0,2076.0},{7989.0,6.5,2055.0}},
  {TEXT("e7-caliche-desert"),TEXT("diner"),{7996.5,0,2042.5},{7986.5,6.2,2058.5}},
  {TEXT("b7-caliche-roadside-east"),TEXT("diner"),{8026.5,0,2008.0},{8039.0,5.7,2036.0},-16.*3600.,true},
  {TEXT("b7-caliche-roadside-west"),TEXT("diner"),{8027.0,0,2124.0},{8014.5,5.7,2152.0},-16.*3600.,true},
 };
 struct FState {
  bool bHeld=false,bWasMenuPaused=false,bWasStoryPaused=false,bLampOverride=false,bPowerCut=false,bFieldLightsOverride=false,bLastCustomClock=false;
  uint64 PlacedFrame=0;
  int32 Written=0;
  bool bFiltered=false,bInvalidSelector=false;
  int32 MotionFrame=0;double MotionElapsed=0,MotionAt=0;bool bWallMotion=false;int32 Index=0,LastLight=INDEX_NONE,OnlyLight=INDEX_NONE;bool Placed=false,Done=false,bFloorOverride=false,bExit=false,bHadCinematic=false,bPreviousCinematic=false;double Since=0,Hold=2.5,RequestedAt=0;float PrevFov=-1,PrevEye=-1;FString Dir,Suite,OnlyView,PendingFile;TFunction<double(double,double)> PreviousFloor;FTimerHandle Timer;};
 const auto State=MakeShared<FState>();State->bWallMotion=FParse::Param(FCommandLine::Get(),TEXT("S47WallBaseMotion"));FParse::Value(FCommandLine::Get(),TEXT("S47ProductionShots="),State->Dir);
 // BILDEPROVER-AVSLUTT-20261115: the tour ends the game itself after the last complete PNG (it waits for the file); -S47ProductionNoExit keeps it open.
 State->bExit=!FParse::Param(FCommandLine::Get(),TEXT("S47ProductionNoExit"));
 // Fast art iteration: request one existing camera/time without rerunning a suite.
 // Treat a missing selector as the default, but never turn invalid input into a wider run.
 const TCHAR* Args=FCommandLine::Get();
 FString Token;
 int32 LightCount=0,ViewCount=0,SuiteCount=0;
 while(FParse::Token(Args,Token,false))
 {
  if(!Token.RemoveFromStart(TEXT("--"))&&!Token.RemoveFromStart(TEXT("-"))&&!Token.RemoveFromStart(TEXT("/")))continue;
  FString Key,Value;
  if(!Token.Split(TEXT("="),&Key,&Value))Key=Token;
  if(Key==TEXT("S47ProductionLight"))
  {
   ++LightCount;
   if(Value.Len()==1&&Value[0]>='0'&&Value[0]<='2')State->OnlyLight=Value[0]-'0';
   else State->bInvalidSelector=true;
  }
  else if(Key==TEXT("S47ProductionView"))
  {
   ++ViewCount;
   if(Value.IsEmpty())State->bInvalidSelector=true;
   State->OnlyView=Value;
  }
  else if(Key==TEXT("S47ProductionSuite"))
  {
   ++SuiteCount;
   static const TCHAR* Suites[]={TEXT("saro"),TEXT("town"),TEXT("motel"),TEXT("signal"),TEXT("homes"),TEXT("documents"),TEXT("cinema-posters"),
    TEXT("room6"),TEXT("field"),TEXT("archive"),TEXT("photolab"),TEXT("saro-overlays"),TEXT("saro-wall-base"),TEXT("triponpcs"),TEXT("interiors"),TEXT("etappe7"),TEXT("caliche-pilot"),TEXT("caliche-fence"),TEXT("all")};
   bool Known=false;
   for(const TCHAR* Suite:Suites)Known|=Value==Suite;
   if(!Known)State->bInvalidSelector=true;
   State->Suite=Value;
  }
 }
 State->bFiltered=LightCount>0||ViewCount>0;
 State->bInvalidSelector|=LightCount>1||ViewCount>1||SuiteCount>1;

 const TWeakObjectPtr<AS47Web> Self=this;
 GetWorldTimerManager().SetTimer(State->Timer,[Self,State]{
  if(State->Done)return;AS47Web* W=Self.Get();auto* M=W?US47Main::Get(W):nullptr;
  if(!M||!M->Flow||!M->Story||!M->World||!M->Player)return;
  auto RestoreFixtureFloor=[State,M]{if(State->bFloorOverride){M->Player->Floor=MoveTemp(State->PreviousFloor);State->bFloorOverride=false;}if(State->PrevFov>0){M->Player->Fov=State->PrevFov;State->PrevFov=-1;}if(State->PrevEye>0){M->Player->Eye=State->PrevEye;State->PrevEye=-1;}if(State->bLampOverride){S47SaroV2::SetDeskLampShotOverride(TOptional<bool>());State->bLampOverride=false;}if(State->bFieldLightsOverride){if(M->SaroNight&&M->SaroNight->Dishes)M->SaroNight->Dishes->FieldLights(TOptional<double>(),false);State->bFieldLightsOverride=false;}if(State->bPowerCut){if(M->SaroNight&&M->SaroNight->Power&&M->SaroNight->Power->Out())M->SaroNight->Power->Restore();State->bPowerCut=false;}};
  auto Finish=[State,W,M,RestoreFixtureFloor](bool Pass,const TCHAR* Why)
  {
   RestoreFixtureFloor();if(State->bHadCinematic)M->Story->SetCinematic(State->bPreviousCinematic);
   if(State->bHeld){M->bPausedByMenu=State->bWasMenuPaused;M->Story->SetPaused(State->bWasStoryPaused);}
   State->Done=true;W->GetWorldTimerManager().ClearTimer(State->Timer);
   if(Pass&&State->bFiltered)
   {
    UE_LOG(LogS47ProductionViews,Display,TEXT("S47: production views PARTIAL PASS, %d PNGs, view=%s light=%d"),State->Written,*State->OnlyView,State->OnlyLight);
   }
   else if(Pass){UE_LOG(LogS47ProductionViews,Display,TEXT("S47: production views PASS; camera fixtures only, input and interactions separate"));}
   else {UE_LOG(LogS47ProductionViews,Error,TEXT("S47: production views FAIL %s"),Why);}
   if(State->bExit){if(Pass)FPlatformMisc::RequestExit(false);else FPlatformMisc::RequestExitWithStatus(false,1);}
  };
  auto Fail=[Finish](const TCHAR* Why){Finish(false,Why);};
  if(!State->PendingFile.IsEmpty())
  {
   if(ProductionPngWritten(State->PendingFile))
   {
    UE_LOG(LogS47ProductionViews,Display,TEXT("S47: production screenshot written %s"),*State->PendingFile);
    ++State->Written;
    State->PendingFile.Empty();
    if(State->bWallMotion&&FString(Views[State->Index%UE_ARRAY_COUNT(Views)].Name)==TEXT("saro-overlay-floor")&&State->MotionFrame<4)
    {++State->MotionFrame;State->MotionAt=FPlatformTime::Seconds();return;} // Hold the pose while its PNG is written.
    ++State->Index;State->Placed=false;State->MotionFrame=0;State->MotionElapsed=0;State->MotionAt=0;
   }
   else if(FPlatformTime::Seconds()-State->RequestedAt>15.)Fail(TEXT("requested PNG was not completely written within 15 seconds"));
   return;
  }
  if(S47Startup::Blocking()||M->Flow->bStarting||M->World->bBusy||M->Mode!=US47Main::EMode::Play)return;
  FString UserDir;if(!M->Flow->bDevRun||M->Flow->CaseId!=0||!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),UserDir)||!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(M->Flow->Saves.Dir),FPaths::ConvertRelativePathToFull(UserDir))||State->Dir.IsEmpty()){Fail(TEXT("requires isolated unsaved profile"));return;}
  if(State->bInvalidSelector){Fail(TEXT("invalid suite, camera or light selector"));return;}
  while(State->Index<UE_ARRAY_COUNT(Views)*3)
  {
   const int32 I=State->Index%UE_ARRAY_COUNT(Views),Light=State->Index/UE_ARRAY_COUNT(Views);const bool Saro=I<4;
   const FString Name(Views[I].Name);const bool Motel=Name.StartsWith(TEXT("motel-")),Signal=Name.StartsWith(TEXT("signal-")),Homes=Name.StartsWith(TEXT("homes-")),Office=Name.StartsWith(TEXT("office-")),Cinema=Name==TEXT("cinema")||Name.StartsWith(TEXT("cinema-poster-")),PhotoLab=Name.StartsWith(TEXT("photolab-"));
   const bool Interiors=Name.StartsWith(TEXT("interior-"))||Name==TEXT("office-corridor-west-east")||Name==TEXT("office-passing-bay");
   const bool Etappe7=Name.StartsWith(TEXT("e7-"))||Name==TEXT("interior-control-wide")||Name==TEXT("interior-control-console")||Name==TEXT("interior-control-rack");
   const bool CalichePilot=Name.StartsWith(TEXT("e7-c"));
   if((!State->OnlyView.IsEmpty()&&Name!=State->OnlyView)||(State->OnlyLight!=INDEX_NONE&&Light!=State->OnlyLight)
    ||(Views[I].bUseClock&&State->OnlyLight==INDEX_NONE&&Light!=2)
    ||(State->Suite==TEXT("saro")&&!Saro)||(State->Suite==TEXT("town")&&(I<4||I>8))
    ||(State->Suite==TEXT("motel")&&!Motel)||(State->Suite==TEXT("signal")&&!Signal)||(State->Suite==TEXT("homes")&&!Homes)||(State->Suite==TEXT("documents")&&!Office)||(State->Suite==TEXT("cinema-posters")&&!Cinema)||(State->Suite==TEXT("room6")&&(I<11||I>12))
    ||(State->Suite==TEXT("field")&&(I<13||I>16))||(State->Suite==TEXT("archive")&&(I<17||I>18))||(State->Suite==TEXT("photolab")&&!PhotoLab)
    ||(State->Suite==TEXT("saro-overlays")&&!Name.StartsWith(TEXT("saro-overlay-")))
    ||(State->Suite==TEXT("saro-wall-base")&&!Name.StartsWith(TEXT("saro-wall-base-")))
    ||(State->Suite==TEXT("triponpcs")&&!Name.StartsWith(TEXT("tripo-")))||(State->Suite==TEXT("interiors")&&!Interiors)
    ||(State->Suite==TEXT("etappe7")&&!Etappe7)||(State->Suite==TEXT("caliche-pilot")&&!CalichePilot)||(State->Suite==TEXT("caliche-fence")&&!Name.StartsWith(TEXT("b7-")))
    ||(State->Suite.IsEmpty()&&I>12)){++State->Index;continue;}break;
  }
  // This branch is reached only after the final PendingFile has a complete PNG terminator.
  if(State->Index>=UE_ARRAY_COUNT(Views)*3)
  {
   if(!State->Written){Fail(TEXT("no matching camera and light"));return;}
   Finish(true,TEXT("complete"));return;
  }
  const int32 I=State->Index%UE_ARRAY_COUNT(Views),Light=State->Index/UE_ARRAY_COUNT(Views);const auto& V=Views[I];const double Now=FPlatformTime::Seconds();
  const bool bMotelView=FString(V.Name).StartsWith(TEXT("motel-")),bSignalView=FString(V.Name).StartsWith(TEXT("signal-"));
  const bool bFree=M->IsFreeform();
  if(State->bHeld&&!bFree){Fail(TEXT("session changed during Freeform fixture"));return;}
  if(bFree&&(S47Warmup::Blocking()||!M->UI||M->UI->Faded()))
  {
   State->Since=Now;
   State->PlacedFrame=GFrameCounter;
   return;
  }
  static const double Clock[]={-12.*3600,-5.5*3600,-2.*3600};
  const double ViewClock=V.bUseClock?V.CustomClock:Clock[Light];
  const double TargetTime=FMath::Fmod(86400.+FMath::Fmod(ViewClock,86400.),86400.);
  if(!State->Placed)
  {
   if(M->World->bDriving){Fail(TEXT("fixture starts outside vehicle"));return;}
   RestoreFixtureFloor();
   const FString ViewName(V.Name);
   const bool bCountyCaliche=(ViewName.StartsWith(TEXT("e7-caliche-"))||ViewName.StartsWith(TEXT("e7-c"))||ViewName.StartsWith(TEXT("b7-")))&&S47CountyMap::IsCountyE(W->GetWorld());
   if(bCountyCaliche&&!bFree){Fail(TEXT("County E Caliche views require -S47Freeform (otherwise CountyActive() is false and camera falls back +91m)"));return;}
   const FString TargetArea=bCountyCaliche?TEXT("saro"):FString(V.Area);
   const bool AreaChanged=M->World->Area!=TargetArea,LightChanged=State->LastLight!=Light||V.bUseClock||State->bLastCustomClock;
   if(!State->bHadCinematic){State->bPreviousCinematic=M->Story->IsCinematic();State->bHadCinematic=true;}
   M->Story->SetCinematic(true);if(AreaChanged)M->World->Enter(TargetArea);
   if(TargetArea==TEXT("room6"))
   {
    // A review jump skips the normal door's arrival placement. Enter clears Player.floor;
    // a trace from the previous motel floor (-2.099m) starts below Room6's authored floor0.
    // Scope that known floor to this static fixture; do not invoke chapter arrival callbacks.
    State->PreviousFloor=MoveTemp(M->Player->Floor);State->bFloorOverride=true;
    M->Player->Floor=[](double,double){return 0.;};
   }
   if(LightChanged)
   {
    if(bFree)
    {
     // Freeform owns the clock. A cinematic alone cannot hold it between placement and capture.
     if(!State->bHeld)
     {
      State->bWasMenuPaused=M->bPausedByMenu;
      State->bWasStoryPaused=M->Story->IsPaused();
      State->bHeld=true;
     }
     M->bPausedByMenu=true;
     M->Story->SetPaused(true);
     if(!M->Freeform){Fail(TEXT("missing Freeform session"));return;}
     double Advance=TargetTime-FMath::Fmod(M->Freeform->Clock(),86400.);
     if(Advance<0)Advance+=86400.;
     if(!M->Freeform->TestAdvance(Advance)){Fail(TEXT("cannot advance Freeform fixture"));return;}
    }
    else M->Story->SetClock(ViewClock);
    State->LastLight=Light;
    State->bLastCustomClock=V.bUseClock;
   }
   FVector Foot=V.Foot,Target=V.Target;
   if(bCountyCaliche)
   {
    FTransform FuelFrame;
    if(S47CountyMap::FindLayerTransform(W->GetWorld(),S47CountyMap::Fuel,FuelFrame))
    {
     Foot=S47Three::ToThree(FuelFrame.TransformPosition(S47Three::ToUE(Foot)));
     Target=S47Three::ToThree(FuelFrame.TransformPosition(S47Three::ToUE(Target)));
    }
   }
   if(ViewName.StartsWith(TEXT("signal-"))){State->PrevFov=M->Player->Fov;M->Player->Fov=ViewName==TEXT("signal-span")?55.f:22.f;}
   else if(ViewName.StartsWith(TEXT("cinema-poster-"))){State->PrevFov=M->Player->Fov;M->Player->Fov=50.f;}
   else if(ViewName.StartsWith(TEXT("office-desk-"))||ViewName==TEXT("office-contact-close")){State->PrevFov=M->Player->Fov;M->Player->Fov=ViewName==TEXT("office-contact-close")?28.f:50.f;}
   else if(ViewName==TEXT("office-room-overview")||ViewName==TEXT("office-research-wall")||ViewName==TEXT("office-corridor-west-east")||ViewName==TEXT("office-passing-bay"))
   {State->PrevFov=M->Player->Fov;M->Player->Fov=ViewName==TEXT("office-research-wall")?74.f:ViewName==TEXT("office-passing-bay")?80.f:78.f;}
   else if(ViewName.StartsWith(TEXT("photolab-"))){State->PrevFov=M->Player->Fov;M->Player->Fov=ViewName==TEXT("photolab-overview")?82.f:ViewName==TEXT("photolab-records-storage")?78.f:72.f;}
   else if(ViewName.StartsWith(TEXT("interior-"))){State->PrevFov=M->Player->Fov;M->Player->Fov=ViewName==TEXT("interior-control-rack")?60.f:ViewName.EndsWith(TEXT("-detail"))?50.f:ViewName==TEXT("interior-control-console")?68.f:78.f;}
   else if(ViewName.StartsWith(TEXT("saro-wall-base-"))){State->PrevFov=M->Player->Fov;M->Player->Fov=60.f;}
   else if(ViewName==TEXT("tripo-dale")){State->PrevFov=M->Player->Fov;M->Player->Fov=100.f;}
   else if(ViewName.StartsWith(TEXT("homes-"))){State->PrevFov=M->Player->Fov;M->Player->Fov=ViewName.StartsWith(TEXT("homes-sign-"))?40.f:55.f;}
   else if(ViewName.StartsWith(TEXT("e7-")))
   {
    State->PrevFov=M->Player->Fov;
    State->PrevEye=M->Player->Eye;
    if(ViewName==TEXT("e7-a01-door-wide")) M->Player->Fov=74.f;
    else if(ViewName==TEXT("e7-a02-operator-seat")||ViewName.StartsWith(TEXT("e7-l1"))) M->Player->Fov=72.f;
    else if(ViewName==TEXT("e7-a03-console-angle")||ViewName==TEXT("e7-d12-rx-rack")) M->Player->Fov=60.f;
    else if(ViewName==TEXT("e7-a04-window-back")||ViewName==TEXT("e7-caliche-desert")||ViewName==TEXT("e7-c1-0800-door")||ViewName==TEXT("e7-c5-0300-plains")) M->Player->Fov=72.f;
    else if(ViewName==TEXT("e7-d05-crt-desk")) M->Player->Fov=46.f;
    else if(ViewName==TEXT("e7-d06-cable-rear")||ViewName==TEXT("e7-d07-receiver")||ViewName==TEXT("e7-d08-recorder")||ViewName==TEXT("e7-d09-log-lamp")) M->Player->Fov=48.f;
    else if(ViewName==TEXT("e7-d10-lamp-glass")) M->Player->Fov=50.f;
    else if(ViewName==TEXT("e7-d11-chair-floor")) M->Player->Fov=52.f;
    else if(ViewName==TEXT("e7-caliche-pumps")||ViewName==TEXT("e7-c2-1300-pumps")) M->Player->Fov=65.f;
    else if(ViewName==TEXT("e7-caliche-canopy")||ViewName==TEXT("e7-c4-2300-canopy")) M->Player->Fov=64.f;
    else if(ViewName==TEXT("e7-caliche-approach")||ViewName==TEXT("e7-c3-1940-approach")) M->Player->Fov=66.f;
    else M->Player->Fov=70.f;
    if(Foot.Y>.01) M->Player->Eye=float(Foot.Y);
    if(ViewName==TEXT("e7-l14-lamp-off"))
    {
     S47SaroV2::SetDeskLampShotOverride(false);
     State->bLampOverride=true;
    }
    else if(ViewName==TEXT("e7-l15-parked"))
    {
     if(M->SaroNight&&M->SaroNight->Dishes){M->SaroNight->Dishes->FieldLights(0.,false);State->bFieldLightsOverride=true;}
    }
    else if(ViewName==TEXT("e7-l16-blackout"))
    {
     S47SaroV2::SetDeskLampShotOverride(false);
     State->bLampOverride=true;
     if(M->SaroNight&&M->SaroNight->Power&&!M->SaroNight->Power->Out()){M->SaroNight->Power->Cut();State->bPowerCut=true;}
    }
   }
   if(ViewName.StartsWith(TEXT("photolab-")))
   {
    double Clearance;
    if(!FMath::IsNearlyEqual(M->Player->Radius,.27,.0001)||!ProductionLabFootClear(W,Foot,.27,Clearance))
    {Fail(TEXT("photolab fixture is outside the enabled lab walk or overlaps a body-radius collider"));return;}
   }
   M->Player->Place(Foot.X,Foot.Z,0);
   if(TargetArea==TEXT("saro")&&ViewName.StartsWith(TEXT("e7-"))&&Foot.Y>.01)
   {
    M->Player->Pos=FVector(Foot.X,0.,Foot.Z);
    M->Player->FloorY=0.;
    M->Player->MoveFrom=M->Player->Pos;
   }
   if(TargetArea==TEXT("room6")&&FMath::Abs(M->Player->FloorY)>.0001){Fail(TEXT("Room6 fixture must stand on authored floor0"));return;}
   const FVector Eye(Foot.X,M->Player->FloorY+M->Player->Eye,Foot.Z),D=Target-Eye;
   M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FMath::Sqrt(D.X*D.X+D.Z*D.Z));
   if(APlayerController* PC=W->GetWorld()?W->GetWorld()->GetFirstPlayerController():nullptr)
    if(PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
   State->Hold=AreaChanged||LightChanged?5.:(State->bLampOverride||State->bFieldLightsOverride||State->bPowerCut?3.5:2.5);State->Since=Now;State->PlacedFrame=GFrameCounter;State->Placed=true;return;
  }
  if(Now-State->Since<State->Hold||(bFree&&GFrameCounter-State->PlacedFrame<30))return;
  const bool WallMotion=State->bWallMotion&&FString(V.Name)==TEXT("saro-overlay-floor");
  if(WallMotion)
  {
   // Explicit 0.8m camera slide over three active seconds; five serial raster
   // frames. This is a pose fixture, not walking input or a collision-route test.
   const bool First=State->MotionAt==0;
   if(!First&&Now<State->MotionAt)return;
   if(State->MotionFrame>0)State->MotionElapsed=FMath::Min(3.,State->MotionElapsed+FMath::Clamp(Now-State->MotionAt,0.,.15));
   State->MotionAt=Now;
   const double X=.2+.8*State->MotionElapsed/3.;
   if(!M->Player->Walkable(X,2.5)){Fail(TEXT("wall slide pose outside control-room walk area"));return;}
   M->Player->Place(X,2.5,0);
   if(FMath::Abs(M->Player->FloorY)>.001){Fail(TEXT("wall slide fixture requires control-room floor zero"));return;}
   const FVector D=FVector(X,.16,4.477)-FVector(X,M->Player->FloorY+M->Player->Eye,2.5);
   M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
   if(First){State->MotionAt=Now+.5;return;} // Render the new start pose before frame zero.
   if(State->MotionElapsed+1.e-5<State->MotionFrame*.75)return;
   UE_LOG(LogS47ProductionViews,Display,TEXT("S47 wall camera slide frame=%d active-seconds=%.3f x=%.3f; explicit camera interpolation, no walking-input claim"),State->MotionFrame,State->MotionElapsed,X);
  }
  if(FString(V.Area)==TEXT("room6")&&FMath::Abs(M->Player->FloorY)>.0001){Fail(TEXT("Room6 fixture floor drift"));return;}
  TArray<FString> Lines;bool Ok=true;
  if(FString(V.Name).StartsWith(TEXT("office-"))){Ok=M->Office&&M->Office->AuditDocumentArt(Lines);Ok&=S47SaroInterior::Audit(W,Lines);Ok&=S47SaroDoorDetail::Audit(W,Lines);Ok&=S47OfficeOwned::Audit(W,Lines);}
  else if(FString(V.Name).StartsWith(TEXT("photolab-")))
  {
   Ok=ProductionLabDetailReady(W,Lines);Ok&=S47PhotoLabTrayFix::Audit(W,Lines);double Clearance=0;
   const bool Placement=ProductionLabFootClear(W,M->Player->Pos,.27,Clearance)&&
    FMath::IsNearlyEqual(M->Player->Radius,.27,.0001)&&FMath::Abs(M->Player->FloorY)<.001&&
    FMath::IsNearlyEqual(M->Player->Pos.X,V.Foot.X,.001)&&FMath::IsNearlyEqual(M->Player->Pos.Z,V.Foot.Z,.001);
   Ok&=Placement;
   Lines.Add(FString::Printf(TEXT("photolab fixture placement %s: floor=%.4fm body-radius=.27m collider clearance=%.3fm; fixed camera only"),Placement?TEXT("PASS"):TEXT("FAIL"),M->Player->FloorY,Clearance));
   const FS47Light Normal=W->Light(TEXT("lab.normal")),Safe=W->Light(TEXT("lab.safelight")),Enlarger=W->Light(TEXT("lab.enlarger"));
   bool Baseline=Cast<UPointLightComponent>(Normal.Component())&&Cast<UPointLightComponent>(Safe.Component())&&Cast<UPointLightComponent>(Enlarger.Component())&&
    Normal.Visible()&&Safe.Visible()&&Enlarger.Visible()&&FMath::IsNearlyEqual(Normal.Intensity(),1.f,.001f)&&
    FMath::Abs(Safe.Intensity())<.001f&&FMath::Abs(Enlarger.Intensity())<.001f;
   // Roles and five fitted sources are defined by S47LabLighting.cpp. This reads
   // their normal working-light baseline; it never switches exposure or power.
   TSet<int32> Roles;Baseline&=W->LabLights.Num()==5;
   for(const auto& Fixture:W->LabLights)
   {
    const ULocalLightComponent* C=Fixture.Light.Get();const bool Working=Fixture.Role==1||Fixture.Role==2;
    const bool Typed=C&&(Fixture.Role==3?C->IsA<USpotLightComponent>():C->IsA<URectLightComponent>());
    const FS47WebNode* N=W->Node(Fixture.Node);
    Baseline&=Typed&&!Roles.Contains(Fixture.Role)&&Fixture.Role>=0&&Fixture.Role<=4&&N&&
     (Working?(W->ObjAt(Fixture.Node).Shown()&&C->IsVisible()&&C->Intensity>0):FMath::Abs(C->Intensity)<.001f);
    Roles.Add(Fixture.Role);
   }
   Ok&=Baseline;
   Lines.Add(FString::Printf(TEXT("photolab fixture light baseline %s: normal=%.3f safe=%.3f enlarger=%.3f; five original typed sources, no driver/power writes"),Baseline?TEXT("PASS"):TEXT("FAIL"),Normal.Intensity(),Safe.Intensity(),Enlarger.Intensity()));
  }
  else if(State->Suite==TEXT("cinema-posters")){Ok=W->TownBuildings&&W->TownBuildings->Audit(Lines);} // (REFACTOR-C-20261119: the old poster module is gone; S47TownRemodel hangs the prints)
  else if(FString(V.Name).StartsWith(TEXT("saro-overlay-"))){Ok=W->Area()==TEXT("saro");}
  else if(FString(V.Name).StartsWith(TEXT("e7-"))||State->Suite==TEXT("etappe7")||State->Suite==TEXT("caliche-fence")){Ok=W!=nullptr;}
  else if(FString(V.Name).StartsWith(TEXT("saro-wall-base-")))
  {
   Ok=W->Area()==TEXT("saro")&&M->Player->Walkable(V.Foot.X,V.Foot.Z)&&FMath::Abs(M->Player->FloorY)<.001;
   Lines.Add(TEXT("lower-wall fixed camera: authored eye height and 60-degree FOV; close/oblique raster comparison only, no keyboard walking or temporal-flicker PASS"));
  }
  else if(I<4){Ok=W->SaroSite&&W->SaroSite->Audit(Lines)&&W->FleetParked&&W->FleetParked->Audit(Lines);const auto P=S47HighwayPower::Status(W);Ok&=P.bReady&&P.SaroTotalWithin100m==3;
   if(I==3)Ok&=M->World->SaroTruck()&&M->World->SaroTruck()->AuditProductionArt(Lines); }
  else if(I<13||I>=19) Ok=W->TownBuildings&&W->TownBuildings->Audit(Lines);
  else { Ok=W->FieldModelComponents.Num()==29 && W->FieldModelBindings.Num()==2 && W->FieldModelRetired.Num()>0;
   for(const auto& C:W->FieldModelComponents)Ok&=C.IsValid();
   for(const auto& C:W->FieldModelRetired)Ok&=C.IsValid()&&C->bHiddenInGame;
   Lines.Add(FString::Printf(TEXT("field kit %s: %d parts, %d live bindings, %d old leaves hidden"),Ok?TEXT("PASS"):TEXT("FAIL"),W->FieldModelComponents.Num(),W->FieldModelBindings.Num(),W->FieldModelRetired.Num())); }
  if(FString(V.Name).StartsWith(TEXT("motel-"))||I==11||I==12) Ok&=W->MotelV2&&W->MotelV2->Audit(Lines);
  if(FString(V.Name).StartsWith(TEXT("homes-")))Ok&=W->AuditCalicheHomes(Lines);
#if WITH_EDITOR
  if(FParse::Param(FCommandLine::Get(),TEXT("S47NorthContact")))
  {
   const FName Key(TEXT("S47TownPart.homes.SM_Homes_SignNorth"));
   const auto* Sign=W->TownLevel?W->TownLevel->PeekPart(Key):nullptr;
   auto* Soil=Cast<UStaticMeshComponent>(W->BakedTerrainGroundForArea(TEXT("road")));
   const auto Visible=[](const UStaticMeshComponent* C)
   {
    return IsValid(C)&&C->IsRegistered()&&C->IsVisible()&&!C->bHiddenInGame&&IsValid(C->GetOwner())
      &&!C->GetOwner()->IsHidden()&&IsValid(C->GetStaticMesh())&&C->GetCollisionResponseToChannel(ECC_Visibility)==ECR_Block;
   };
   if(!bFree||!State->bHeld||State->OnlyView!=TEXT("homes-sign-north")||State->OnlyLight!=0
      ||W->AreaName()!=TEXT("diner")||M->World->Area!=TEXT("diner")||!S47FreeformTerrain::IsOn(W)
      ||!S47RoadTerrain::LivingRoadsEnabled()||!W->HasBakedTerrainRoads()||!W->IsDetachedBakedTerrainNode(1242)
      ||!Visible(Soil)||!Soil->GetOwner()->ActorHasTag(TEXT("S47Scope.RoadOnly"))
      ||Soil->GetStaticMesh()->GetPathName()!=S47FreeformTerrain::RoadMeshPath()
      ||!IsValid(Soil->GetStaticMesh()->ComplexCollisionMesh.Get())
      ||Soil->GetStaticMesh()->ComplexCollisionMesh->GetPathName()!=TEXT("/Game/FreeformTerrain/SM_FF_Ground_Road_Col.SM_FF_Ground_Road_Col")
      ||!Visible(Sign)||!Sign->GetOwner()->ActorHasTag(Key)||Sign->GetOwner()->GetRootComponent()!=Sign
      ||Sign->GetStaticMesh()->GetPathName()!=TEXT("/Game/CalicheHomes/SM_Homes_SignNorth.SM_Homes_SignNorth")
      ||!Sign->GetComponentQuat().Equals(FQuat::Identity,1.e-5)||!Sign->GetComponentScale().Equals(FVector::OneVector,.001))
   {Fail(TEXT("north contact requires live Freeform diner, road and bound sign"));return;}
   // The sign stands on the graded shoulder. Verify the visible surface
   // independently from the lower terrain, and accept no intervening hit.
   UStaticMeshComponent* Shoulder=nullptr;
   for(AActor* Actor:Soil->GetOwner()->GetLevel()->Actors)
   {
    if(!IsValid(Actor)||!Actor->ActorHasTag(TEXT("S47Scope.RoadOnly")))continue;
    auto* Part=Cast<UStaticMeshComponent>(Actor->GetRootComponent());
    if(!Visible(Part)||Part->GetStaticMesh()->GetPathName()!=TEXT("/Game/Signal47/Baked/Caliche_TerrainRoads/SM_Baked_Caliche_TerrainRoads_e6a89e30.SM_Baked_Caliche_TerrainRoads_e6a89e30"))continue;
    if(Shoulder){Fail(TEXT("duplicate north shoulder"));return;}
    Shoulder=Part;
   }
   if(!Shoulder||!Shoulder->IsQueryCollisionEnabled()||!Shoulder->GetOwner()->GetActorEnableCollision()
      ||!Shoulder->GetComponentTransform().Equals(FTransform(FVector(800000.,0.,0.)),.001)
      ||!Sign->GetComponentLocation().Equals(FVector(799140.,189500.,299.219484),.001))
   {Fail(TEXT("north contact missing graded shoulder or edited sign"));return;}
   // Two foot heights relative to the rigid mesh origin (assembly.json ground_samples).
   // Probe the post underside from below independently of the soil, even when buried.
   auto* NorthPost=CastChecked<UStaticMeshComponent>(Sign->GetOwner()->GetRootComponent());
   bool bNorthBoth=true;
   for(int32 Side:{-1,1})
   {
    const FVector Base=Sign->GetComponentTransform().TransformPosition(FVector(Side*140.,0.,Side<0?.813784:-.831528));
    const double X=Base.X*.01-8000.,Z=Base.Y*.01;
    FCollisionQueryParams LandQ(SCENE_QUERY_STAT(S47NorthSoil),true,Sign->GetOwner());
    FCollisionQueryParams PostQ(SCENE_QUERY_STAT(S47NorthPost),true,Shoulder->GetOwner());
    FHitResult LandHit,PostHit;
    const FVector H(0,0,180),J(0,0,12);
    const bool bLandWorld=W->GetWorld()->LineTraceSingleByChannel(LandHit,Base+H,Base-H,ECC_Visibility,LandQ);
    const bool bPostWorld=W->GetWorld()->LineTraceSingleByChannel(PostHit,Base-J,Base+J,ECC_Visibility,PostQ);
    // Direct traces distinguish missing collision from intervening objects. Only world hits count.
    FHitResult NorthLandOnly,NorthPostOnly,Lower;
    const bool bLower=Soil->LineTraceComponent(Lower,Base+H,Base-H,LandQ);
    UE_LOG(LogS47ProductionViews,Display,TEXT("S47 graded shoulder side=%d upper=%s lower=%s lowZ=%.4f"),Side,*GetPathNameSafe(Shoulder->GetStaticMesh()),*GetPathNameSafe(Soil->GetStaticMesh()),Lower.ImpactPoint.Z);
    const bool bLandOnly=Shoulder->LineTraceComponent(NorthLandOnly,Base+H,Base-H,LandQ);
    const bool bPostOnly=NorthPost->LineTraceComponent(NorthPostOnly,Base-J,Base+J,PostQ);
    UE_LOG(LogS47ProductionViews,Display,TEXT("S47 NorthInput side=%d base=%.4f,%.4f,%.4f floor=%.4f delta=%.4f soilQuery=%d soilOwnerCollision=%d postQuery=%d postOwnerCollision=%d"),
     Side,Base.X,Base.Y,Base.Z,S47FarmWorld::FloorRoad(X,Z)*100.,S47RoadTerrain::RoadProfileDeltaY(X,Z)*100.,
     int32(Soil->IsQueryCollisionEnabled()),int32(Soil->GetOwner()->GetActorEnableCollision()),
     int32(Sign->IsQueryCollisionEnabled()),int32(Sign->GetOwner()->GetActorEnableCollision()));
    const auto LogNorthRay=[&](const TCHAR* NorthKind,bool bNorthHit,const FHitResult& NorthHit,const UPrimitiveComponent* NorthExpected)
    {
     const UPrimitiveComponent* NorthComp=NorthHit.GetComponent();
     const auto* NorthOwner=IsValid(NorthComp)?NorthComp->GetOwner():nullptr;
     UE_LOG(LogS47ProductionViews,Display,TEXT("S47 NorthRay side=%d kind=%s hit=%d expected=%d startPenetrating=%d impact=%.4f,%.4f,%.4f normalZ=%.5f dist=%.5f node=%d visible=%d hiddenInGame=%d ownerHidden=%d component=%s target=%s"),
      Side,NorthKind,int32(bNorthHit),int32(NorthComp==NorthExpected),int32(NorthHit.bStartPenetrating),
      NorthHit.ImpactPoint.X,NorthHit.ImpactPoint.Y,NorthHit.ImpactPoint.Z,NorthHit.ImpactNormal.Z,bNorthHit?FVector::Dist(NorthHit.ImpactPoint,Base):-1.,
      IsValid(NorthComp)?W->NodeOf(NorthComp):-1,IsValid(NorthComp)?int32(NorthComp->IsVisible()):-1,
      IsValid(NorthComp)?int32(NorthComp->bHiddenInGame):-1,IsValid(NorthOwner)?int32(NorthOwner->IsHidden()):-1,
      *GetPathNameSafe(NorthComp),*GetPathNameSafe(NorthExpected));
    };
    LogNorthRay(TEXT("landWorld"),bLandWorld,LandHit,Shoulder);
    LogNorthRay(TEXT("postWorld"),bPostWorld,PostHit,Sign);
    LogNorthRay(TEXT("landOnly"),bLandOnly,NorthLandOnly,Shoulder);
    LogNorthRay(TEXT("postOnly"),bPostOnly,NorthPostOnly,Sign);
    if(!bLower||Lower.bStartPenetrating||Lower.GetComponent()!=Soil||!(Lower.ImpactNormal.Z>=.8)
       ||!(FMath::Abs(Lower.ImpactPoint.Z-(Side<0?237.7544:236.1014))<.1)
       ||!bLandOnly||NorthLandOnly.GetComponent()!=Shoulder||NorthLandOnly.bStartPenetrating
       ||!bPostOnly||NorthPostOnly.GetComponent()!=Sign||NorthPostOnly.bStartPenetrating
       ||!NorthLandOnly.ImpactPoint.Equals(LandHit.ImpactPoint,.1)||!NorthPostOnly.ImpactPoint.Equals(PostHit.ImpactPoint,.1)
       ||!bLandWorld||LandHit.bStartPenetrating||LandHit.GetComponent()!=Shoulder||!(LandHit.ImpactNormal.Z>=.8)
       ||!bPostWorld||PostHit.bStartPenetrating||PostHit.GetComponent()!=Sign||!(FVector::Dist(PostHit.ImpactPoint,Base)<=.2))
    {bNorthBoth=false;continue;}
    const double Foot=PostHit.ImpactPoint.Z,Ground=LandHit.ImpactPoint.Z;
    if(!(Foot-Ground>=-2.5&&Foot<=Ground&&FMath::Abs(Ground-S47FarmWorld::FloorRoad(X,Z)*100.)<3.))
     bNorthBoth=false;
    UE_LOG(LogS47ProductionViews,Display,TEXT("S47 NorthContact diner Freeform side=%d x=%.4f y=%.4f foot=%.4f ground=%.4f gap=%.4f floor=%.4f delta=%.4f cm"),
     Side,Base.X,Base.Y,Foot,Ground,Foot-Ground,S47FarmWorld::FloorRoad(X,Z)*100.,S47RoadTerrain::RoadProfileDeltaY(X,Z)*100.);
   }
   if(!bNorthBoth){Fail(TEXT("north contact missing expected road or sign underside"));return;}
  }
#endif
  for(const auto& Line:Lines)UE_LOG(LogS47ProductionViews,Display,TEXT("S47: production %s"),*Line);
  if(!Ok){Fail(TEXT("native installation audit"));return;}
  static const TCHAR* Lights[]={TEXT("day"),TEXT("dusk"),TEXT("night")};const FString Name=FString(Lights[Light])+TEXT("-")+V.Name+(WallMotion?FString::Printf(TEXT("-camera-slide-%02d"),State->MotionFrame):FString()),File=State->Dir/(Name+TEXT(".png"));
  IFileManager::Get().MakeDirectory(*State->Dir,true);if(IFileManager::Get().FileExists(*File)){Fail(TEXT("refusing evidence overwrite"));return;}
  if(bFree)
  {
   if(!State->bHeld||!M->bPausedByMenu||!M->Story->IsPaused()||!M->Freeform||!M->Life||!M->Life->Sky)
   {Fail(TEXT("missing paused session or sky"));return;}
   const double SessionTime=FMath::Fmod(M->Freeform->Clock(),86400.);
   const double StoryTime=M->Story->Clock(),SkyTime=M->Life->Sky->ClockOfDay;
   const double Daylight=M->Life->Sky->Daylight();
   const bool Lit=V.bUseClock ? (Daylight>=0.&&Daylight<=1.) : (Light==0 ? Daylight>.99 : Light==1 ? Daylight>0.&&Daylight<1. : Daylight>=0.&&Daylight<.01);
   UE_LOG(LogS47ProductionViews,Display,TEXT("S47: fixture clock %s session=%.2f story=%.2f sky=%.2f daylight=%.5f frames=%llu"),
    *Name,SessionTime,StoryTime,SkyTime,Daylight,GFrameCounter-State->PlacedFrame);
   if(!Lit||!FMath::IsNearlyEqual(SessionTime,TargetTime,1.)||!FMath::IsNearlyEqual(StoryTime,TargetTime,1.)||!FMath::IsNearlyEqual(SkyTime,TargetTime,1.))
   {Fail(TEXT("Freeform capture clock or daylight mismatch"));return;}
  }
  if(M->UI)M->UI->ClearToasts();FScreenshotRequest::RequestScreenshot(File,true,false);
  UE_LOG(LogS47ProductionViews,Display,TEXT("S47: production view %s foot=%.3f,%.3f,%.3f eye=%.3f"),*Name,M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z,M->Player->FloorY+M->Player->Eye);
  State->PendingFile=File;State->RequestedAt=FPlatformTime::Seconds();
 },.1f,true);
}
