#include "S47FreeformJourneyTest.h"
#include "S47OneStation.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47FreeformWorld.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Glimpses.h"
#include "S47Flow.h"
#include "S47Web.h"
#include "S47Inter.h"
#include "S47World.h"
#include "S47Walker.h"
#include "S47UI.h"
#include "S47Three.h"
#include "S47Startup.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
#include "HAL/IConsoleManager.h"

bool FS47FreeformJourneyTest::Check(bool Good,const FString& Text)
{
 ++Checks;auto O=S47J::New();S47J::Set(O,TEXT("check"),Text);S47J::Set(O,TEXT("pass"),Good);S47J::Set(O,TEXT("stage"),Stage);Evidence.Add(MakeShared<FJsonValueObject>(O));
 UE_LOG(LogTemp,Display,TEXT("S47 Journey %s stage%d: %s"),Good?TEXT("PASS"):TEXT("FAIL"),Stage,*Text);
 if(!Good)Finish(false,Text);return Good;
}
void FS47FreeformJourneyTest::Go(int32 Next){Stage=Next;At=Age;}
void FS47FreeformJourneyTest::PlaceAt(const FString& Id,double Offset)
{
 M->UI->Close(true);const FVector P=M->Freeform->Field->InteractionPoint(Id);
 if(Id==TEXT("ff:shop")||(Id==TEXT("ff:parcel")&&M->Freeform->Field->ParcelStage()==1))
 {
  // Explicit workstation approach fixture: customer side of the real indoor counter.
  // (ONE-STATION: the parcel on the counter's long run is 2.9 m from here; 7981.0 is the till's customer spot, within reach of both)
  M->Player->Place(Id==TEXT("ff:parcel")&&S47OneStation::Wants(S47OneStation::EPart::Fixtures)?7981.0:7981.8,2068.8,0);return;
 }
 if(Id==TEXT("ff:bench")||Id==TEXT("ff:sample")){const FVector S=M->Freeform->Field->StandPoint(Id);M->Player->Place(S.X,S.Z,0);return;}
 const bool RoadFront=Id==TEXT("ff:shop")||(Id==TEXT("ff:parcel")&&M->Web->Area()!=TEXT("saro"));
 M->Player->Place(P.X+(RoadFront?Offset:-Offset),P.Z,0);
}
bool FS47FreeformJourneyTest::Restore(const FString& Name,bool bLegacy)
{
 auto State=M->Flow->GameState();
 if(bLegacy)
 {
  auto F=S47J::Obj(State,TEXT("freeform"));
  if(!Check(bool(F),TEXT("legacy fixture retains ordinary Freeform state")))return false;
  for(const TCHAR* K:{TEXT("serviceGuide"),TEXT("guideServiceBaseline"),TEXT("guideSupplyBaseline"),TEXT("guideSupply"),TEXT("guideFocus")})F->RemoveField(K);
 }
 const FString File=Root/(Name+TEXT(".json"));FString Text;
 if(!Check(FFileHelper::SaveStringToFile(S47J::Write(State),*File)&&FFileHelper::LoadFileToString(Text,*File),TEXT("isolated full save written and freshly read: ")+Name))return false;
 State=S47J::Read(Text);if(!Check(bool(State),TEXT("full saved JSON parses: ")+Name))return false;
 US47Flow::FStart S;S.bDev=true;S.State=State;M->Flow->StartGame(S);++Restores;
 return Check(M->IsFreeform()&&M->Freeform->Active()&&M->Flow->CaseId==0,TEXT("normal Flow restores isolated Freeform: ")+Name);
}
void FS47FreeformJourneyTest::Finish(bool Good,const FString& Why)
{
 if(bDone)return;bDone=true;if(M){M->bPausedByMenu=false;if(M->Player)M->Player->TestMove.Reset();}
 auto O=S47J::New();S47J::Set(O,TEXT("status"),Good?TEXT("PASS"):TEXT("FAIL"));S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("checks"),Checks);S47J::Set(O,TEXT("flowRestores"),Restores);O->SetArrayField(TEXT("evidence"),Evidence);
 S47J::Set(O,TEXT("method"),TEXT("Production service/supply/carry callbacks, real Walker movement, physical dropped parcel and actual S-03 encoder test. Explicit world/vehicle/player placement fixtures replace the long-distance drive and workstation approach. No service facts or completion counters are injected."));
 S47J::Set(O,TEXT("limits"),TEXT("Not a natural road journey, human input/route-finding acceptance, visual polish review or full regression. Native doorway-body bounds fixture verifies the guard query, not natural door passage or an actual door-close attempt. Isolated developer case 0 only; timeout 300 seconds."));
 if(!Root.IsEmpty())FFileHelper::SaveStringToFile(S47J::Write(O,true),*(Root/TEXT("result.json")));
 FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
}
void FS47FreeformJourneyTest::Step(double Dt)
{
 if(bDone)return;
 if(!bInit)
 {
  bInit=true;if(!FParse::Param(FCommandLine::Get(),TEXT("S47FreeformJourneyTest"))){bDone=true;return;}
  if(IConsoleVariable* Q=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.loop.QuickRepair")))Q->Set(0,ECVF_SetByCode); // QUICK-REPAIR-20261124: this walks the stepwise cabinet (E opens, E fits, E tests); the one-go repair is tested in S47ServiceArrayTest and the array wear journey
  FS47FreeformSession::JourneyLadder(); // LOOP-SIMPLE-20261124
  if(IConsoleVariable* Pa=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.loop.PartsAtHand")))Pa->Set(0,ECVF_SetByCode); // PARTS-AT-HAND-20261124: this and its parcel checks walk the old supply steps (the parcel collected, carried, loaded, unpacked at GARAGE RECEIVING; parts from the pouch only); the new rule is in FS47FreeformWorld::PartsSelfTest
  if(IConsoleVariable* Sc=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.ui.ShopClear")))Sc->Set(0,ECVF_SetByCode); // SHOP-CLEAR-20261125: these journeys press the old counter's keys by their labels ("drive relay / $25"); the plain list is checked by S47ShopClear::SelfTest
  FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  if(!User.StartsWith(TEXT("/tmp/"))){Finish(false,TEXT("explicit temporary profile required"));return;}
  Root=FPaths::ProjectSavedDir()/TEXT("FreeformJourneyTest");IFileManager::Get().MakeDirectory(*Root,true);
 }
 Age+=FMath::Clamp(Dt,0.,.2);if(Age>300){Finish(false,TEXT("bounded journey timeout"));return;}
 if(!M||!M->Flow||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!M->World||!M->Player||M->Flow->bStarting||S47Startup::Blocking())return;
 auto& F=*M->Freeform;if(!F.Field)return;auto& W=*F.Field;
 if(Stage==0)
 {
  if(Age<3)return;
  if(!Check(M->Flow->bDevRun&&M->Flow->CaseId==0&&M->IsFreeform(),TEXT("temporary developer case 0 required")))return;
  F.Director->Stop();PlaceAt(TEXT("ff:bench"));if(!Check(!F.StartServiceGuide(true),TEXT("service order cannot be accepted remotely")))return;
  const auto* Ops=M->Web->Item(TEXT("opsTerminal"));if(!Check(Ops!=nullptr,TEXT("actual OPS terminal exists")))return;
  const FVector P=S47Three::ToThree(M->Web->PropLocation(TEXT("opsTerminal")));M->Player->Place(P.X,P.Z-.8,0);
  // D45-20261110: work orders are issued on the array PC, not at OPS
  if(!Check(!F.StartServiceGuide(true),TEXT("OPS no longer issues a work order")))return;
  const FVector ArrayPc=S47Three::ToThree(M->Web->PropLocation(TEXT("crtLeft")));M->Player->Place(ArrayPc.X,ArrayPc.Z+1.1,0);
  F.Use(TEXT("crtLeft"));if(!Check(F.StartServiceGuide(true),TEXT("optional supply route issued at the physical array PC")))return;M->UI->Close(true);
  ServiceBefore=W.ServiceCompletions();DeliveryBefore=W.ServiceSupplyDeliveries();
  if(!Check(!F.CompleteServiceGuide()&&W.ServiceStage()==1&&!F.ServiceObjective().IsEmpty(),TEXT("unperformed service cannot be archived; diagnosis is the next action")))return;
  F.OpenServiceGuide();FScreenshotRequest::RequestScreenshot(Root/TEXT("service-guide.png"),true,false);Go(100);return;
 }
 if(Stage==100)
 {
  if(Age-At<.5)return;M->UI->Close(true);
  F.Use(TEXT("crtLeft"));W.DiagnoseService();M->UI->Close(true);
  if(!Check(W.ServiceStage()==2,TEXT("status-terminal diagnosis precedes field work")))return;
  M->World->Enter(TEXT("road"));Go(1);return;
 }
 if(Stage==1)
 {
  if(M->World->bBusy||Age-At<.5)return;
  M->World->PlaceTruck(TEXT("diner"));M->World->Enter(TEXT("diner"));PlaceAt(TEXT("ff:shop"));Go(2);return;
 }
 if(Stage==2)
 {
  if(M->World->bBusy||Age-At<.5)return;
  const FVector Shelf=W.InteractionPoint(TEXT("ff:shelf:donor"));
  M->Player->Place(Shelf.X,Shelf.Z-1,0);W.Use(TEXT("ff:shelf:donor"));PlaceAt(TEXT("ff:shop"));
  if(!Check(W.Purchase(TEXT("donor"))&&W.ParcelStage()==1&&F.Budget()==FS47FreeformSession::StartCash-15,TEXT("real donor purchase charges once and leaves a physical parcel")))return;
  // Use the customer position for the paid parcel, as in the basket route.
  PlaceAt(TEXT("ff:parcel"));
  const FVector P=W.InteractionPoint(TEXT("ff:parcel"));
  const FVector D=P-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
  M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());Go(200);return;
 }
 if(Stage==200)
 {
  if(Age-At<.5)return;
  if(!Check(M->Inter&&M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE())==TEXT("ff:parcel"),TEXT("actual camera ray selects the visible supply parcel from the customer side of the counter")))return;
  if(M->Player->OnUse)M->Player->OnUse(TEXT("ff:parcel"));
  if(!Check(W.ParcelStage()==2,TEXT("production pickup collects the visible parcel before transport")))return;
  // Turn from the till into the entrance aisle, matching the basket walk.
  M->Player->Yaw=0.;M->Player->Pitch=-.08;
  Before=M->Player->Pos;M->Player->TestMove=FVector2D(0,-1);Go(3);return;
 }
 if(Stage==3)
 {
  if(Age-At<.6)return;M->Player->TestMove.Reset();
  if(!Check(FVector2D(M->Player->Pos.X-Before.X,M->Player->Pos.Z-Before.Z).Size()>.15&&M->Player->Pos.Z<Before.Z-.15,TEXT("actual Walker advances into the aisle while carrying parcel")))return;
  if(!Check(W.DropParcel(true)&&W.ParcelStage()==4,TEXT("drop transfers carried parcel to physical world")))return;Go(4);return;
 }
 if(Stage==4)
 {
  if(Age-At<2)return;
  if(!Check(W.ParcelSimulating()&&W.ParcelImpactCount()>0,TEXT("dropped parcel uses native physics and reports a real physical contact")))return;
  Before=W.ParcelPosition();
  const FVector D=Before-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
  M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
  Go(404);return;
 }
 if(Stage==404)
 {
  if(Age-At<.4)return;
  FScreenshotRequest::RequestScreenshot(Root/TEXT("physical-parcel.png"),true,false);Go(405);return;
 }
 if(Stage==405)
 {
  if(Age-At<.4)return;Before=W.ParcelPosition();
  PausedClock=F.Clock();M->bPausedByMenu=true;Go(5);return;
 }
 if(Stage==5)
 {
  if(Age-At<1)return;
  if(!Check(W.ParcelPosition().Equals(Before,.05)&&F.Clock()==PausedClock,TEXT("pause holds dropped parcel and the active day/night clock")))return;
  M->bPausedByMenu=false;if(!Restore(TEXT("dropped-parcel")))return;Go(6);return;
 }
 if(Stage==6)
 {
  if(Age-At<.5)return;F.Director->Stop();
  if(!Check(W.ParcelStage()==4&&W.ParcelPosition().Equals(Before,.15),TEXT("dropped parcel pose survives disk/Flow restore")))return;
  PlaceAt(TEXT("ff:parcel"));W.Use(TEXT("ff:parcel"));if(!Check(W.ParcelStage()==2,TEXT("physical dropped parcel can be retrieved")))return;
  PlaceAt(TEXT("ff:cargo"));
  const auto LoadChoice=M->World->TruckChoice(M->Web->Area());
  if(!Check(LoadChoice.Label==TEXT("Load parcel into vehicle")&&bool(LoadChoice.Use),TEXT("using the parked jeep while carrying offers loading before driving")))return;
  LoadChoice.Use();if(!Check(W.ParcelStage()==3&&!M->World->bDriving,TEXT("vehicle use secures the held parcel and does not start driving")))return;
  if(!Restore(TEXT("loaded-parcel")))return;Go(7);return;
 }
 if(Stage==7)
 {
  if(Age-At<.5)return;F.Director->Stop();if(!Check(W.ParcelStage()==3,TEXT("loaded cargo survives disk/Flow restore")))return;
  M->World->Enter(TEXT("saro"));Go(8);return;
 }
 if(Stage==8)
 {
  if(M->World->bBusy||Age-At<.5)return;M->World->PlaceTruck(TEXT("saro"));PlaceAt(TEXT("ff:cargo"));W.Use(TEXT("ff:cargo"));
  if(!Check(W.ParcelStage()==3&&M->UI->Modal(),TEXT("the loaded rack opens its panel at SARO")))return;
  W.UnloadFromRack();M->UI->Close(true);
  if(!Check(W.ParcelStage()==2,TEXT("cargo unloaded before depot delivery")))return;
  PlaceAt(TEXT("ff:delivery"));W.Use(TEXT("ff:delivery"));
  if(!Check(W.ParcelStage()==0&&W.InventoryCount(TEXT("donor"))==1&&W.ServiceSupplyDeliveries()==DeliveryBefore+1,TEXT("transported donor delivered exactly once to SARO")))return;
  W.Use(TEXT("ff:delivery"));M->UI->Close(true);
  if(!Check(W.ServiceSupplyDeliveries()==DeliveryBefore+1,TEXT("reopening depot does not duplicate supply delivery")))return;
  PlaceAt(TEXT("ff:bench"));
  if(!Check(W.StartDonorTest(),TEXT("physical bench starts donor test from delivered stock")))return;Go(9);return;
 }
 if(Stage==9)
 {
  if(Age-At<3.5||W.BenchBusy())return;
  if(!Check(W.InventoryCount(TEXT("donor"))==0&&W.InventoryCount(TEXT("relay"))==2&&F.HasFinding(TEXT("donor-relay")),TEXT("actual donor bench test produces one compatible relay")))return;
  PlaceAt(TEXT("ff:service"));
  Go(91);return;
 }
 if(Stage==91)
 {
  // Place updates walking data before the native camera catches up on its next tick.
  if(Age-At<.5)return;
  const FVector D=W.InteractionPoint(TEXT("ff:service"))-S47Three::ToThree(M->Player->EyeUE());
  M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
  Go(92);return;
 }
 if(Stage==92)
 {
  if(Age-At<.2)return;
  const FString Picked=M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE());
  if(!Check((Picked==TEXT("ff:service")||Picked==TEXT("field:S-03")),FString(TEXT("eye ray reaches the existing S-03 cable cabinet from standing ground; picked="))+Picked))return;
  FScreenshotRequest::RequestScreenshot(Root/TEXT("service-reachable.png"),true,false);
  // N1110: one use now inspects, isolates and opens the hatch (stage 2 to 4); a second would already seat the relay in stock
  M->Player->OnUse(Picked);
  if(!Check(W.ServiceStage()==4,TEXT("existing cabinet isolates and opens before relay exchange")))return;
  Go(93);return;
 }
 if(Stage==93)
 {
  if(Age-At<.5)return;
  FScreenshotRequest::RequestScreenshot(Root/TEXT("service-open.png"),true,false);
  if(!Restore(TEXT("cabinet-open")))return;Go(94);return;
 }
 if(Stage==94)
 {
  if(Age-At<.5)return;F.Director->Stop();PlaceAt(TEXT("ff:service"));
  if(!Check(W.ServiceStage()==4&&W.InventoryCount(TEXT("relay"))==2,TEXT("Continue keeps cabinet open and spare unconsumed")))return;
  // N1110: seating the relay is one use (stage 4 to 5, one spare used); closing the hatch and asking for the test is the next single action
  W.Use(TEXT("ff:service"));
  if(!Check(W.ServiceStage()==5&&W.InventoryCount(TEXT("relay"))==1,TEXT("local isolation, cover and relay exchange consume one real spare")))return;
  int32 I=0;for(;I<M->Web->DishCount();++I)if(M->Web->DishId(I)==TEXT("S-03"))break;
  if(!Check(I<M->Web->DishCount(),TEXT("S-03 actual encoder found")))return;InitialAz=M->Web->DishAz(I);
  W.Use(TEXT("ff:service"));if(!Check(W.ServiceStage()==7&&!F.CompleteServiceGuide(),TEXT("actual movement starts; unfinished service cannot be archived")))return;Go(10);return;
 }
 if(Stage==10)
 {
  for(int32 I=0;I<M->Web->DishCount();++I)if(M->Web->DishId(I)==TEXT("S-03"))bSawOutward|=FMath::Abs(FMath::FindDeltaAngleDegrees(InitialAz,M->Web->DishAz(I)))>4.;
  if(W.ServiceStage()!=9)return;
  if(!Check(bSawOutward&&W.ServiceCompletions()==ServiceBefore+1&&F.HasFinding(TEXT("service-s03")),TEXT("real S-03 outward and return movement retains service evidence")))return;
  if(!Check(F.ServiceFeedbackCount()==1,TEXT("one local relay response follows the actual completed service test")))return;
  const FVector P=S47Three::ToThree(M->Web->PropLocation(TEXT("crtLeft")));M->Player->Place(P.X,P.Z+1.1,0); // D45-20261110: signed off on the array PC
  if(!Check(F.CompleteServiceGuide()&&F.HasFinding(TEXT("service-work-order")),TEXT("the physical array PC verifies and signs off actual service")))return;
  const int32 Count=F.FindingCount();if(!Check(!F.CompleteServiceGuide()&&F.FindingCount()==Count&&F.Budget()==FS47FreeformSession::StartCash-15,TEXT("repeat archive cannot duplicate record or payment")))return;
  if(!Restore(TEXT("legacy-v1-without-guide"),true))return;Go(11);return;
 }
 if(Stage==11)
 {
  if(Age-At<.5)return;F.Director->Stop();
  if(!Check(F.ServiceObjective().IsEmpty()&&!F.CompleteServiceGuide()&&F.Budget()==FS47FreeformSession::StartCash-15&&F.HasFinding(TEXT("service-work-order")),TEXT("older v1 without guide fields loads safely and retains original archive")))return;
  if(!Check(F.ServiceFeedbackCount()==0&&F.CommandFeedbackCount()==0&&!F.MotorFeedbackActive(),TEXT("Continue rebaselines equipment feedback without replaying completed service")))return;
  M->UI->Close(true);
  if(!Check(F.SelectJob(0)&&F.PointSelected()&&F.CommandFeedbackCount()==1,TEXT("accepted fresh tracking command gives one relay response")))return;Go(110);return;
 }
 if(Stage==110)
 {
  if(Age-At<.5)return;
  if(!Check(F.MotorFeedbackActive(),TEXT("actual remote encoder movement starts motor response")))return;
  M->bPausedByMenu=true;Go(111);return;
 }
 if(Stage==111)
 {
  if(Age-At<.5)return;
  if(!Check(!F.MotorFeedbackActive(),TEXT("pause silences moving-array feedback")))return;
  M->bPausedByMenu=false;Go(112);return;
 }
 if(Stage==112)
 {
  if(Age-At<.5)return;
  if(!Check(F.MotorFeedbackActive(),TEXT("resumed physical encoder motion resumes motor response")))return;
  // Explicit yard pose fixture only, after all ordinary journey assertions.
  // Leave the real encounter spawning/skin and bounds query intact.
  if(!Check(M->Night&&M->Night->Glimpses,TEXT("native encounter group is available for isolated doorway-bounds fixture")))return;
  M->Night->Glimpses->DevClear();M->UI->Close(true);
  M->Player->Place(9.8,17.8,0);M->Player->Pitch=0;Go(12);return;
 }
 if(Stage==12)
 {
  if(Age-At<.5)return;
  if(!Check(M->Web->Area()==TEXT("saro")&&M->Player->Walkable(M->Player->Pos.X,M->Player->Pos.Z),TEXT("explicit native doorway fixture uses a walkable SARO yard pose")))return;
  F.Director->Begin(nullptr);
  if(!Check(F.Director->Force(TEXT("service_presence")),TEXT("explicit native doorway fixture forces service presence without injecting an actor")))return;
  Go(13);return;
 }
 if(Stage==13)
 {
  const auto G=M->Night->Glimpses;
  const auto People=G->Individuals();
  if(Age-At>15){Finish(false,TEXT("native doorway-bounds encounter did not present a real body within 15 seconds"));return;}
  if(Age-At<6.2||People.IsEmpty())return;
  const auto& Person=People[0];
  FBox BodyFixture(ForceInit);BodyFixture+=S47Three::ToUE(Person.Pos);BodyFixture+=S47Three::ToUE(Person.Eye);
  BodyFixture=BodyFixture.ExpandBy(100.);
  // This exercises actual active native mesh AABB/visibility, not a synthetic
  // radius or FView position-only occupancy implementation.
  if(!G->DoorOccupied(BodyFixture))return;
  if(!Check(true,TEXT("actual active native individual occupies a UE bounds fixture around its measured feet and eye")))return;
  const FBox Remote(BodyFixture.Min+FVector(100000,100000,100000),BodyFixture.Max+FVector(100000,100000,100000));
  if(!Check(!G->DoorOccupied(Remote),TEXT("same active native body does not occupy a remote doorway bounds fixture")))return;
  G->DevClear();
  if(!Check(!G->DoorOccupied(BodyFixture)&&G->Individuals().IsEmpty(),TEXT("cleared native bodies stop occupying the original doorway bounds fixture")))return;
  F.Director->Stop();Finish(true);return;
 }
}
