// MISSION-ALDERETE-20261115: «Signalet ved Alderete» played through from the ordinary Freeform start (S47MissionAldereteTest.h).
#include "S47MissionAldereteTest.h"
#include "S47Mission.h"
#include "S47CaseFieldTest.h"
#include "S47MissionAlderete.h"
#include "S47MissionMine.h"
#include "S47FarmScares.h"
#include "S47FarmHouse.h"
#include "S47Flashlight.h"
#include "S47Taken.h"
#include "S47EyeGlint.h"
#include "S47FarmWorld.h"
#include "S47CountyMap.h"
#include "S47FarmHouseV2.h"
#include "S47RoadTerrain.h"
#include "S47Main.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47Walker.h"
#include "S47Inter.h"
#include "S47Startup.h"
#include "S47Story.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Json.h"
#include "S47Night.h"
#include "S47Album.h"
#include "S47FieldCamera.h"
#include "S47FieldRadio.h"
#include "S47Happenings.h"
#include "S47NightLog.h"
#include "S47Places.h"
#include "S47FarmBuildings.h"
#include "S47OpenLand.h"
#include "SS47FieldMap.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace S47MissionAldTest
{
 const FString Saro(TEXT("saro"));
 struct FStep { FString Name; TFunction<bool(US47Main*,double)> Run; double Limit=20; };
 struct FRun
 {
  TWeakObjectPtr<US47Main> Cur;
  bool bStarted=false,bDone=false;int32 Stage=0,Index=0,Passed=0,Total=0,Shots=0;
  double Began=0,At=0,StepAt=0,ShotAt=0,Hold=0;FString Root;
  TArray<FString> Pending,Shot,Results;TArray<FStep> Steps;
  // carried between steps
  FString PhotoId,SavedMission;int32 EvidenceBefore=0;
  bool bScares=false; // FARM-HORROR-20261116: the place's own scenes held still until section E
 } S;

 FS47Missions* Mis(US47Main* M){return M&&M->Freeform&&M->Freeform->Director?M->Freeform->Director->Mission():nullptr;}
 void Photo(const FString& Name)
 {
  FString Clean;for(const TCHAR C:Name)Clean.AppendChar(FChar::IsAlnum(C)?C:TEXT('-'));
  if(S.Pending.IsEmpty())S.ShotAt=FPlatformTime::Seconds();
  S.Pending.Add(FString::Printf(TEXT("%02d-%s"),++S.Shots,*Clean));
 }
 bool Check(US47Main* M,bool bGood,const FString& What)
 {
  ++S.Total;if(bGood)++S.Passed;
  const FS47Missions* X=Mis(M);
  const FString Line=FString::Printf(TEXT("S47 Mission Alderete %s: %s%s"),bGood?TEXT("PASS"):TEXT("FAIL"),*What,bGood?TEXT(""):*(TEXT(" [")+(X?X->Status():FString(TEXT("no mission")))+TEXT("]")));
  UE_LOG(LogTemp,Display,TEXT("%s"),*Line);S.Results.Add(Line);return bGood;
 }
 void PutAt(US47Main* M,const FVector& Road,double Yaw=0)
 {
  // In the area the player is in now: a point off its ground hands over to the next one by the world's own rules.
  AS47Walker* P=M->Player.Get();const FVector A=S47OpenLand::FromRoad(M->Web->Area(),Road.X,Road.Z);
  P->TestMove.Reset();P->FloorY=Road.Y;P->Place(A.X,A.Z,Yaw);
 }
 FVector Ground(double X,double Z)
 {
  if(US47Main* M=S.Cur.Get();M&&M->Web&&S47CountyMap::IsCountyE(M->Web->GetWorld()))
  {
   if(UWorld* W=M->Web->GetWorld())
   {
    const FVector A=S47OpenLand::FromRoad(Saro,X,Z);
    FHitResult Hit;
    if(W->LineTraceSingleByChannel(Hit,S47Three::ToUE(FVector(A.X,500.,A.Z)),S47Three::ToUE(FVector(A.X,-500.,A.Z)),ECC_WorldStatic))
     return FVector(X,Hit.ImpactPoint.Z/100.,Z);
   }
  }
  return FVector(X,S47RoadTerrain::SurfaceY(X,Z),Z);
 }
 FVector2D FarmAt(US47Main* M,const TCHAR* Anchor,double DefX,double DefZ)
 {
  FVector2D P(DefX,DefZ);
  if(FS47Missions* X=Mis(M))X->AnchorRoad(Anchor,P);
  return P;
 }
 void Aim(US47Main* M,const FVector& Road)
 {
  // From where the player stands now (Pos, FloorY), not EyeUE: the camera component only follows a Place on the next tick, so
  // right after PutAt it still sits at the last spot and the aim went off by up to 90 degrees (side opening: along the wall).
  const FVector Flat=S47OpenLand::FromRoad(M->Web->Area(),Road.X,Road.Z);const FVector T(Flat.X,Road.Y,Flat.Z);
  const AS47Walker* P=M->Player.Get();
  const FVector D=T-FVector(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z);M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
 }
 void InRoom(US47Main* M)
 {
  const FS47Area R=M->Web->Rect(TEXT("room.bounds"));
  M->Player->TestMove.Reset();M->Player->Place((R.MinX+R.MaxX)*.5,(R.MinZ+R.MaxZ)*.5,0);
 }
 FString Shoot(US47Main* M)
 {
  M->FieldCamera->Raise(true);M->FieldCamera->Sync();const FS47AlbumShot Shot=M->Night->Album->Expose();M->FieldCamera->Raise(false);if(M->UI)M->UI->Viewfinder(false);
  UE_LOG(LogTemp,Display,TEXT("S47 Mission Alderete: exposed %s (%s)"),*Shot.Id,Shot.bUnavailable?TEXT("unavailable"):TEXT("on the roll"));
  return Shot.Id;
 }
 const FS47MissionEvidence* Ev(US47Main* M,const TCHAR* Id){const FS47Missions* X=Mis(M);return X?X->State().Find(Id):nullptr;}
 bool Phase(US47Main* M,const TCHAR* P){const FS47Missions* X=Mis(M);return X&&X->State().Phase==P;}
 bool Active(US47Main* M,const TCHAR* A){const FS47Missions* X=Mis(M);return X&&X->State().Active==A;}
 // FARM-HORROR-20261116
 FS47FarmScares* Far(US47Main* M){FS47Missions* X=Mis(M);return X?X->Farm():nullptr;}
 bool FarOn(US47Main* M,const TCHAR* A){const FS47FarmScares* F=Far(M);return F&&F->State().Active==A;}
 bool FarSeen(US47Main* M,const TCHAR* A){const FS47FarmScares* F=Far(M);return F&&F->State().Seen.FindRef(A)==F->Visit()&&F->State().Seen.Contains(A);}
 bool Safe(US47Main* M){return !(M->Freeform->Taken&&M->Freeform->Taken->Busy())&&!(M->World&&M->World->bDriving);}
 FVector BarnIn(double X,double Y){return S47FarmBuildings::BarnPoint(X,Y);}
 int32 ClaimCount(US47Main* M){int32 N=0;for(const auto& C:M->Freeform->Director->PhotoClaims())N+=C.Id==FS47Missions::ClaimId()?1:0;return N;}
 bool HasObs(US47Main* M,const FString& Id){for(const auto& O:M->Freeform->Director->Observations())if(O.Id==Id)return true;return false;}
 double ClockAt(int32 Night,double Hour){return (Night-1)*86400.+(Hour<12?Hour+24:Hour)*3600.;}
 void AdvanceTo(US47Main* M,double Clock){const double Now=M->Freeform->Clock();if(Clock>Now)M->Freeform->TestAdvance(Clock-Now);}
 bool MillAt(US47Main* M,FVector2D& Out)
 {
  double X=0,Z=0;
  if(M&&M->Freeform&&M->Freeform->Places&&M->Freeform->Places->Spot(TEXT("windmill"),X,Z)){Out=FVector2D(X,Z);return true;}
  if(const FS47Places::FDef* D=FS47Places::Def(TEXT("windmill"))){Out=FVector2D(D->X,D->Z);return true;}
  return false;
 }
 // MISSION-CIRCLE-20261116 (Tom, d76): after the second fix the map's circles: none open at the windmill (its own ticked, «followed up»,
 // no wedge), one open red circle round the Alderete place, the newest on the sheet; NOW's deadline says the farm. bFarmTicked: the
 // player has been there (the farm's circle then ticked).
 FString MapCircles(US47Main* M,bool bFarmTicked)
 {
  FVector2D Mill;if(!MillAt(M,Mill)||!M->Freeform->Places)return TEXT("no windmill");
  const FS47MapView V=M->Flow->MapView();
  const TArray<S47FieldMap::FSlipCircle> Rings=S47FieldMap::SlipCircles(V);
  TArray<FString> Bad;int32 MillOpen=0,MillDone=0,Farm=0;const S47FieldMap::FSlipCircle* FarmRing=nullptr;
  for(const S47FieldMap::FSlipCircle& R:Rings)
  {
   const bool bAtMill=FVector2D::Distance(FVector2D(R.X,R.Z),Mill)<R.R;
   FVector2D FarmMid(98,216);if(const FS47Missions* X=Mis(M))X->AnchorRoad(TEXT("farm"),FarmMid);
   const bool bAtFarm=FVector2D::Distance(FVector2D(R.X,R.Z),FarmMid)<R.R&&R.Label.StartsWith(TEXT("Fix"));
   if(bAtMill&&!R.bChecked)++MillOpen;
   if(bAtMill&&R.bChecked&&R.Label.EndsWith(TEXT("followed up")))++MillDone;
   if(bAtFarm){++Farm;FarmRing=&R;}
  }
  if(MillOpen)Bad.Add(FString::Printf(TEXT("%d open circle(s) at the windmill"),MillOpen));
  if(MillDone<1)Bad.Add(FString::Printf(TEXT("%d followed-up circle(s) at the windmill"),MillDone));
  if(Farm!=1||!FarmRing)Bad.Add(FString::Printf(TEXT("%d farm circle(s)"),Farm));
  else
  {
   if(FarmRing->bChecked!=bFarmTicked)Bad.Add(bFarmTicked?TEXT("the farm's circle not ticked"):TEXT("the farm's circle ticked too soon"));
   // TOM-BURST-20261117: the array burst's own circle («Night N array, HH:MM», FS47Happenings::FillMap) is not a slip's; newest of the rest
   const S47FieldMap::FSlipCircle* Newest=nullptr;
   for(const S47FieldMap::FSlipCircle& R:Rings)if(!S47FieldMap::IsBurstCircle(R))Newest=&R;
   if(!bFarmTicked&&Newest!=FarmRing)Bad.Add(TEXT("the farm's circle is not the newest"));
  }
  for(const FS47MapSector& Sec:V.Sectors)if(!Sec.bFrom&&Sec.Label.StartsWith(TEXT("Day 1 slip, 15:")))Bad.Add(TEXT("the followed slip's wedge still drawn"));
  const FString Now=M->Freeform->DeadlineLine();
  if(!bFarmTicked&&!Now.StartsWith(TEXT("Alderete place")))Bad.Add(TEXT("NOW says: ")+Now);
  return FString::Join(Bad,TEXT("; "));
 }

 void Finish(US47Main* M,const FString& Why)
 {
  if(S.bDone)return;S.bDone=true;
  if(M&&M->Player)M->Player->TestMove.Reset();
  if(!Why.IsEmpty()){++S.Total;S.Results.Add(TEXT("S47 Mission Alderete FAIL: ")+Why);UE_LOG(LogTemp,Display,TEXT("S47 Mission Alderete FAIL: %s"),*Why);}
  const bool bAll=S.Total>0&&S.Passed==S.Total;
  auto O=S47J::New();S47J::Set(O,TEXT("status"),bAll?TEXT("PASS"):TEXT("FAIL"));S47J::Set(O,TEXT("passed"),S.Passed);S47J::Set(O,TEXT("total"),S.Total);S47J::Set(O,TEXT("reason"),Why);
  S47J::Set(O,TEXT("seconds"),FPlatformTime::Seconds()-S.Began);S47J::Set(O,TEXT("results"),S.Results);S47J::Set(O,TEXT("shots"),S.Shot);
  S47J::Set(O,TEXT("farm"),S47FarmHouseV2::Has()?TEXT("V2"):TEXT("v1 ground floor"));
  S47J::Set(O,TEXT("limits"),TEXT("API-driven: teleports between stops, the note and the print used by id, photographs by the field camera's own exposure; the walked routes are FarmV2RouteTest's. Not a human playtest; screenshots need a look."));
  if(!S.Root.IsEmpty())FFileHelper::SaveStringToFile(S47J::Write(O,true),*(S.Root/TEXT("result.json")));
  UE_LOG(LogTemp,Display,TEXT("S47 Mission Alderete %s %d/%d (bevis %s)"),bAll?TEXT("PASS"):TEXT("FAIL"),S.Passed,S.Total,*S.Root);
  FPlatformMisc::RequestExitWithStatus(false,bAll?0:1);
 }

 // A step that waits for Cond (true: done), then checks What with the same condition.
 void Wait(const TCHAR* Name,TFunction<bool(US47Main*)> Cond,double Limit=10){S.Steps.Add({Name,[Cond](US47Main* M,double){return Cond(M);},Limit});}
 void Do(const TCHAR* Name,TFunction<void(US47Main*)> Act){S.Steps.Add({Name,[Act](US47Main* M,double){Act(M);return true;},5});}
 void Pause(const TCHAR* Name,double Seconds){S.Steps.Add({Name,[Seconds](US47Main*,double Since){return Since>=Seconds;},Seconds+5});}
 // Wait for the barn's light at its brightest, then a photograph.
 void ShootBlink(const TCHAR* Name)
 {
  S.Steps.Add({Name,[](US47Main* M,double)
  {
   const FS47Missions* X=Mis(M);if(!X||!Active(M,TEXT("barn"))||X->Series()<1||X->LightShow()<.9)return false;
   S.PhotoId=Shoot(M);return true;
  },30});
 }

 void Plan()
 {
  // ---- the frame and the mission's own checks
  Do(TEXT("self-tests"),[](US47Main* M)
  {
   TArray<FString> Lines;const bool bA=S47Mission::SelfTest(Lines);const bool bB=FS47Missions::SelfTest(Lines);
   for(const FString& L:Lines)UE_LOG(LogTemp,Display,TEXT("%s"),*L);
   Check(M,bA,TEXT("selvtest for rammeverket (faser, venting, avbrudd, lagring, én kreditt per foto)"));
   Check(M,bB,TEXT("selvtest for Alderete-oppdraget (data, en hel natt på dataene, ordene består LintWords)"));
  });
  // ---- the first night opens at SARO
  Wait(TEXT("signal"),[](US47Main* M){return Phase(M,TEXT("signal"));},8);
  Do(TEXT("signal checks"),[](US47Main* M)
  {
   double X=0,Z=0;FString T;
   const TArray<TPair<FString,bool>> Rows=M->Freeform->Director->MissionRows();
   Check(M,Phase(M,TEXT("signal"))&&Rows.Num()==1&&Rows[0].Key.Contains(TEXT("Baca windmill"))&&M->Freeform->Director->MissionMark(X,Z,T),TEXT("første natt åpner oppdraget på SARO: NOW-linje mot Baca-vindmølla og kartmerke"));
   Photo(TEXT("signal-saro"));
  });
  // ---- route A: the windmill's second fix, the yard, the kitchen, the house, the barn from the fence
  Do(TEXT("A windmill"),[](US47Main* M)
  {
   double X=0,Z=0;if(!M->Freeform->Places||!M->Freeform->Places->Spot(TEXT("windmill"),X,Z)){if(const FS47Places::FDef* D=FS47Places::Def(TEXT("windmill"))){X=D->X;Z=D->Z;}}
   PutAt(M,Ground(X+12,Z+6));Aim(M,Ground(X,Z)+FVector(0,6,0));
  });
  Wait(TEXT("A followup"),[](US47Main* M){return Phase(M,TEXT("farm"));},14);
  Do(TEXT("A followup checks"),[](US47Main* M)
  {
   const FS47MissionEvidence* F=Ev(M,TEXT("followup"));double X=0,Z=0;FString T;
   Check(M,Phase(M,TEXT("farm"))&&F&&F->Kind==TEXT("field")&&M->Freeform->Director->MissionMark(X,Z,T)&&M->Freeform->HasFinding(TEXT("alderete-followup")),TEXT("rute A: oppfølgingsmåling ved mølla (feltkreditt) leder til Alderete, med melding, NOW og kartmerke"));
   Photo(TEXT("A-windmill-followup"));
   const FString Map=MapCircles(M,false);
   Check(M,Map.IsEmpty()&&Ev(M,TEXT("followup")),TEXT("rute A: kartet etter oppfølgingen: mølla-sirkelen hakt av som fulgt opp uten kile, ny rød sirkel ved gården, NOW sier gården")+(Map.IsEmpty()?FString():TEXT(" (")+Map+TEXT(")")));
  });
  // MISSION-CIRCLE-20261116: the same after a save and load (the followed-up slip is the mission's saved evidence).
  S.Steps.Add({TEXT("A circle save and load"),[](US47Main* M,double)
  {
   const FString File=S.Root/TEXT("after-followup.json");FString Text;
   if(!FFileHelper::SaveStringToFile(S47J::Write(M->Flow->GameState(),true),*File)||!FFileHelper::LoadFileToString(Text,*File)){Check(M,false,TEXT("lagringen etter oppfølgingen kunne skrives og leses"));return true;}
   US47Flow::FStart Start;Start.bDev=true;Start.State=S47J::Read(Text);M->Flow->StartGame(Start);return true;
  },5});
  Pause(TEXT("A circle loading"),3);
  Do(TEXT("A circle load checks"),[](US47Main* M)
  {
   if(M->UI)M->UI->Close(true);M->Freeform->Director->TestHush(true);
   const FString Map=MapCircles(M,false);
   Check(M,Phase(M,TEXT("farm"))&&Map.IsEmpty(),TEXT("lasting etter oppfølgingen beholder riktig sirkel (mølla fulgt opp, gården åpen)")+(Map.IsEmpty()?FString():TEXT(" (")+Map+TEXT(")")));
   Photo(TEXT("A-kart-etter-lasting"));
  });
  Do(TEXT("A back"),[](US47Main* M){const FVector2D H=FarmAt(M,TEXT("house"),98,209);PutAt(M,Ground(H.X,H.Y));});
  Wait(TEXT("A back on SARO's ground"),[](US47Main* M){return M->Web->Area()==Saro&&!M->World->bBusy;},10);
  Do(TEXT("A yard"),[](US47Main* M){const FVector2D H=FarmAt(M,TEXT("house"),98,209);PutAt(M,Ground(H.X,H.Y));Aim(M,Mis(M)->BarnRoadPos(1.8,-5.5,3));});
  Pause(TEXT("A yard wait"),1.5);
  Do(TEXT("A yard checks"),[](US47Main* M){Check(M,Mis(M)->State().Active.IsEmpty()&&!Mis(M)->State().Has(TEXT("yard")),TEXT("rute A: tunet foran huset gir ikke låveblinket (for langt fra låven)"));Photo(TEXT("A-tun"));});
  Do(TEXT("A kitchen"),[](US47Main* M){PutAt(M,Mis(M)->KitchenRoad());Aim(M,Mis(M)->NoteRoad());});
  Pause(TEXT("A kitchen settle"),.8);
  Do(TEXT("A note"),[](US47Main* M){M->Inter->UseId(TEXT("ff:mission:alderete:note"));});
  Wait(TEXT("A house starts"),[](US47Main* M){return Active(M,TEXT("house"));},4);
  Do(TEXT("A note checks"),[](US47Main* M){Check(M,Ev(M,TEXT("kitchen-note"))&&Active(M,TEXT("house"))&&M->Freeform->HasFinding(TEXT("alderete-note")),TEXT("rute A: tidsnotatet ved kjøkkenbenken starter hussekvensen"));});
  Wait(TEXT("A window"),[](US47Main* M){return Mis(M)->State().ActiveAge>=2.;},6);
  Do(TEXT("A window checks"),[](US47Main* M){Check(M,Mis(M)->SweepShow()>.5&&(Mis(M)->HouseBeats()&1),TEXT("rute A: vinduslyset sveiper forbi kjøkkenvinduet"));Photo(TEXT("A-vinduslys"));});
  Wait(TEXT("A steps"),[](US47Main* M){return Mis(M)->State().ActiveAge>=7.4;},8);
  Do(TEXT("A steps checks"),[](US47Main* M){Check(M,(Mis(M)->HouseBeats()&6)==6,TEXT("rute A: to tunge takskritt over kjøkkenet"));Photo(TEXT("A-takskritt"));});
  Wait(TEXT("A voice"),[](US47Main* M){return Mis(M)->State().ActiveAge>=10.4;},6);
  Do(TEXT("A voice checks"),[](US47Main* M){Check(M,(Mis(M)->HouseBeats()&8)!=0,TEXT("rute A: lav stemme fra låvens retning (CB-mumling)"));Photo(TEXT("A-stemme"));});
  Wait(TEXT("A house ends"),[](US47Main* M){return Mis(M)->State().Active.IsEmpty();},8);
  Do(TEXT("A house end checks"),[](US47Main* M)
  {
   Check(M,Phase(M,TEXT("barn"))&&Mis(M)->State().Has(TEXT("house"))&&HasObs(M,FString::Printf(TEXT("alderete.house.n%d"),FS47FreeformSession::NightOf(M->Freeform->Clock()))),TEXT("rute A: hussekvensen leder til låven og legger en observasjon i saken"));
   const FString Map=MapCircles(M,true);
   Check(M,Map.IsEmpty(),TEXT("rute A: gårdens sirkel hakes av når spilleren har vært der")+(Map.IsEmpty()?FString():TEXT(" (")+Map+TEXT(")")));
  });
  Do(TEXT("A fence"),[](US47Main* M){PutAt(M,Mis(M)->VantageRoad(0));Aim(M,Mis(M)->LightRoad(0,1));});
  Wait(TEXT("A barn starts"),[](US47Main* M){return Active(M,TEXT("barn"));},8);
  Do(TEXT("A barn checks"),[](US47Main* M){Check(M,Active(M,TEXT("barn"))&&Mis(M)->VantageNow()==0&&Mis(M)->HoldsSlot(),TEXT("rute A: låvens lysserie starter fra gjerdet og holder hendelsesplassen"));Photo(TEXT("A-gjerdet-glimt"));});
  ShootBlink(TEXT("A photo"));
  Do(TEXT("A photo checks"),[](US47Main* M)
  {
   const FS47MissionEvidence* P=Ev(M,TEXT("photo"));
   Check(M,P&&P->PhotoId==S.PhotoId&&P->Where==TEXT("fence")&&P->Quality>=.025&&ClaimCount(M)==1,FString::Printf(TEXT("rute A: lesbart foto fra gjerdet med låvekarmen (%s, størrelse %.3f)"),*S.PhotoId,P?P->Quality:0.));
   Photo(TEXT("A-foto-gjerdet"));
  });
  Wait(TEXT("A barn ends"),[](US47Main* M){return Mis(M)->State().Active.IsEmpty();},16);
  Do(TEXT("A barn end checks"),[](US47Main* M){Check(M,Phase(M,TEXT("report"))&&!Mis(M)->HoldsSlot(),TEXT("rute A: lyset går ut etter serien med foto; fri retrett, ingen fangst"));Photo(TEXT("A-lavelyset-borte"));});
  Do(TEXT("A saro"),[](US47Main* M){InRoom(M);});
  Wait(TEXT("A report"),[](US47Main* M){return Mis(M)->State().ReportLevel==2;},6);
  Do(TEXT("A report checks"),[](US47Main* M)
  {
   Check(M,Phase(M,TEXT("done"))&&M->Freeform->HasFinding(TEXT("alderete-report"))&&Mis(M)->State().Credited.Contains(FS47Missions::ClaimId()),TEXT("rute A: full rapport på SARO fra originalen"));
   Photo(TEXT("A-rapport-SARO"));
   // The same photograph again, and once more from the Director's side: one claim, one credit, the first original kept.
   Mis(M)->Photographed(FS47Missions::ClaimId(),S.PhotoId,.5);Mis(M)->Photographed(FS47Missions::ClaimId(),TEXT("another-frame"),.9);
  });
  Pause(TEXT("A again"),1);
  Do(TEXT("A credit once"),[](US47Main* M)
  {
   const FS47MissionEvidence* P=Ev(M,TEXT("photo"));
   Check(M,P&&P->PhotoId==S.PhotoId&&Mis(M)->State().Credited.Num()==1&&Mis(M)->State().ReportLevel==2&&ClaimCount(M)==1,TEXT("samme foto krediteres én gang (ett krav, én kreditt, første original beholdes)"));
  });
  // ---- route B: the yard straight to the barn, a dramatic event first, leaving in the middle, save and load, the side opening
  Do(TEXT("B reset"),[](US47Main* M){Mis(M)->ResetForTest(TEXT("farm"));const FVector2D F=FarmAt(M,TEXT("farm"),128,196);PutAt(M,Ground(F.X,F.Y));Aim(M,Mis(M)->BarnRoadPos(1.8,-5.5,3));});
  Wait(TEXT("B yard"),[](US47Main* M){return Mis(M)->State().Has(TEXT("yard"))&&Mis(M)->State().Active.IsEmpty();},10);
  Do(TEXT("B yard checks"),[](US47Main* M){Check(M,Phase(M,TEXT("barn"))&&!Mis(M)->State().Has(TEXT("house")),TEXT("rute B: blink og stemme på tunet leder rett til låven uten huset"));Photo(TEXT("B-tun-blink"));});
  Do(TEXT("B other event"),[](US47Main* M)
  {
   FS47FreeformDirector& D=*M->Freeform->Director;
   // MISSION-WAIT-PLACE-20261117: one at the farm itself (an event over SARO no longer holds the barn)
   const bool bGo=D.ForceAt(TEXT("farm_lights"),TEXT("farm"))||D.Force(TEXT("close_pass"));
   UE_LOG(LogTemp,Display,TEXT("S47 Mission Alderete: another event %s (%s)"),bGo?TEXT("started"):TEXT("refused"),*D.ActiveEvent());
   PutAt(M,Mis(M)->VantageRoad(1));Aim(M,Mis(M)->LightRoad(1,1));
  });
  Pause(TEXT("B waits"),2.5);
  Do(TEXT("B wait checks"),[](US47Main* M)
  {
   Check(M,M->Freeform->Director->OtherDramaticHere()&&Mis(M)->State().Active.IsEmpty()&&Mis(M)->State().Pending==TEXT("barn")&&!Mis(M)->HoldsSlot(),FString::Printf(TEXT("planlagt scene venter mens en annen dramatisk hendelse er aktiv (%s)"),*M->Freeform->Director->ActiveEvent()));
   Photo(TEXT("B-sideapning-venter"));M->Freeform->Director->CancelForTest();
  });
  Wait(TEXT("B barn starts"),[](US47Main* M){return Active(M,TEXT("barn"));},6);
  Do(TEXT("B barn checks"),[](US47Main* M){Check(M,Mis(M)->VantageNow()==1&&Mis(M)->HoldsSlot(),TEXT("og starter når plassen er ledig, fra sideåpningen"));});
  Wait(TEXT("B series"),[](US47Main* M){return Mis(M)->Series()>=1&&Mis(M)->LightShow()>.9;},12);
  Do(TEXT("B leave"),[](US47Main* M){Photo(TEXT("B-sideapning-serie"));PutAt(M,Ground(31,-266));});
  Pause(TEXT("B left"),1.2);
  Do(TEXT("B leave checks"),[](US47Main* M)
  {
   Check(M,Mis(M)->State().Active.IsEmpty()&&!Mis(M)->HoldsSlot()&&Phase(M,TEXT("barn"))&&!Mis(M)->State().Seen.Contains(TEXT("barn")),TEXT("avreise midt i serien: scenen slutter, plassen frigjøres, oppdraget står"));
   S.SavedMission=S47J::Write(Mis(M)->Save());S.EvidenceBefore=Mis(M)->State().Evidence.Num();
  });
  S.Steps.Add({TEXT("B save and load"),[](US47Main* M,double)
  {
   const auto State=M->Flow->GameState();const FString File=S.Root/TEXT("mid-mission.json");FString Text;
   if(!FFileHelper::SaveStringToFile(S47J::Write(State,true),*File)||!FFileHelper::LoadFileToString(Text,*File)){Check(M,false,TEXT("lagringen kunne skrives og leses"));return true;}
   US47Flow::FStart Start;Start.bDev=true;Start.State=S47J::Read(Text);M->Flow->StartGame(Start);return true;
  },5});
  Pause(TEXT("B loading"),3);
  Do(TEXT("B load checks"),[](US47Main* M)
  {
   if(M->UI)M->UI->Close(true);M->Freeform->Director->TestHush(true);
   const FS47Missions* X=Mis(M);
   Check(M,X&&S47J::Write(X->Save())==S.SavedMission&&X->State().Active.IsEmpty()&&X->State().Evidence.Num()==S.EvidenceBefore&&Phase(M,TEXT("barn")),TEXT("lasting bevarer oppdraget (fase, sett, bevis, kreditt) og starter ingen scene av seg selv"));
   Photo(TEXT("B-etter-lasting"));
   PutAt(M,Mis(M)->VantageRoad(1));Aim(M,Mis(M)->LightRoad(1,1));
  });
  Wait(TEXT("B barn again"),[](US47Main* M){return Active(M,TEXT("barn"));},8);
  ShootBlink(TEXT("B photo"));
  Do(TEXT("B photo checks"),[](US47Main* M)
  {
   const FS47MissionEvidence* P=Ev(M,TEXT("photo"));
   Check(M,P&&P->PhotoId==S.PhotoId&&P->Where==TEXT("side")&&P->Quality>=.025,FString::Printf(TEXT("rute B: ny lysserie fra sideåpningen etter lasting, foto tettere (%s, størrelse %.3f)"),*S.PhotoId,P?P->Quality:0.));
   Photo(TEXT("B-foto-sideapning"));
  });
  Wait(TEXT("B barn ends"),[](US47Main* M){return Mis(M)->State().Active.IsEmpty();},16);
  Do(TEXT("B saro"),[](US47Main* M){InRoom(M);});
  Wait(TEXT("B report"),[](US47Main* M){return Mis(M)->State().ReportLevel==2;},6);
  Do(TEXT("B report checks"),[](US47Main* M){Check(M,Phase(M,TEXT("done"))&&Mis(M)->State().Credited.Num()==1,TEXT("rute B: full rapport på SARO"));Photo(TEXT("B-rapport"));});
  // ---- the missed photograph: provisional, the next night, a new series without the house, full
  Do(TEXT("C reset"),[](US47Main* M){Mis(M)->ResetForTest(TEXT("farm"));PutAt(M,Mis(M)->KitchenRoad());Aim(M,Mis(M)->NoteRoad());});
  Pause(TEXT("C settle"),.6);
  Do(TEXT("C note"),[](US47Main* M){M->Inter->UseId(TEXT("ff:mission:alderete:note"));});
  Wait(TEXT("C house ends"),[](US47Main* M){return Mis(M)->State().Has(TEXT("house"))&&Mis(M)->State().Active.IsEmpty();},20);
  Do(TEXT("C fence"),[](US47Main* M){PutAt(M,Mis(M)->VantageRoad(0));Aim(M,Mis(M)->LightRoad(0,1));});
  Wait(TEXT("C barn starts"),[](US47Main* M){return Active(M,TEXT("barn"));},8);
  Wait(TEXT("C series runs out"),[](US47Main* M){return Mis(M)->State().Active.IsEmpty();},50);
  Do(TEXT("C missed checks"),[](US47Main* M){Check(M,Phase(M,TEXT("report"))&&!Ev(M,TEXT("photo"))&&Mis(M)->State().Has(TEXT("barn")),TEXT("mistet foto: serien gjentas og går ut, ingen fangst"));Photo(TEXT("C-mistet-foto"));
   const FVector P=Mis(M)->PrintRoad();PutAt(M,Ground(P.X+.9,P.Z));Aim(M,P);});
  Pause(TEXT("C print settle"),.6);
  Do(TEXT("C print"),[](US47Main* M){M->Inter->UseId(TEXT("ff:mission:alderete:print"));Check(M,Ev(M,TEXT("print"))!=nullptr,TEXT("avtrykket i støvet ved låven kan undersøkes etter serien"));Photo(TEXT("C-avtrykk"));InRoom(M);});
  Wait(TEXT("C provisional"),[](US47Main* M){return Mis(M)->State().ReportLevel==1;},6);
  Do(TEXT("C provisional checks"),[](US47Main* M)
  {
   Check(M,Phase(M,TEXT("retry"))&&M->Freeform->HasFinding(TEXT("alderete-report-provisional")),TEXT("mistet foto gir foreløpig rapport på SARO"));Photo(TEXT("C-forelopig-rapport"));
   AdvanceTo(M,ClockAt(FS47FreeformSession::NightOf(M->Freeform->Clock())+1,21.6));
  });
  Wait(TEXT("C remeasure"),[](US47Main* M){return Phase(M,TEXT("barn"));},8);
  Do(TEXT("C remeasure checks"),[](US47Main* M)
  {
   double X=0,Z=0;FString T;
   Check(M,M->Freeform->Director->MissionRows().Num()==1&&M->Freeform->Director->MissionMark(X,Z,T),TEXT("neste natt: ny nattlig måling med melding, NOW og kartmerke mot låven"));Photo(TEXT("C-ny-maling"));
   PutAt(M,Mis(M)->KitchenRoad());Aim(M,Mis(M)->NoteRoad());
  });
  Pause(TEXT("C kitchen settle"),.6);
  Do(TEXT("C note again"),[](US47Main* M){M->Inter->UseId(TEXT("ff:mission:alderete:note"));});
  Pause(TEXT("C no house"),2.5);
  Do(TEXT("C no house checks"),[](US47Main* M){Check(M,!Active(M,TEXT("house")),TEXT("hussekvensen gjentas ikke ved nytt besøk"));PutAt(M,Mis(M)->VantageRoad(0));Aim(M,Mis(M)->LightRoad(0,1));});
  Wait(TEXT("C barn again"),[](US47Main* M){return Active(M,TEXT("barn"));},8);
  Do(TEXT("C barn again checks"),[](US47Main* M){Check(M,true,TEXT("ny lysserie neste natt fra gjerdet"));Photo(TEXT("C-ny-lysserie"));});
  ShootBlink(TEXT("C photo"));
  Wait(TEXT("C barn ends"),[](US47Main* M){return Mis(M)->State().Active.IsEmpty();},16);
  Do(TEXT("C saro"),[](US47Main* M){InRoom(M);});
  Wait(TEXT("C full"),[](US47Main* M){return Mis(M)->State().ReportLevel==2;},6);
  Do(TEXT("C full checks"),[](US47Main* M){Check(M,Phase(M,TEXT("done"))&&Ev(M,TEXT("photo"))&&Ev(M,TEXT("photo"))->PhotoId==S.PhotoId&&Mis(M)->State().Credited.Num()==1,TEXT("full rapport etter ny sjanse, samme sak, én kreditt"));Photo(TEXT("C-full-rapport"));});
  // ---- dawn ends a series, the NOW row and the notes stay
  Do(TEXT("D reset"),[](US47Main* M)
  {
   Mis(M)->ResetForTest(TEXT("barn"));
   AdvanceTo(M,ClockAt(FS47FreeformSession::NightOf(M->Freeform->Clock()),5.+58.5/60.));
   PutAt(M,Mis(M)->KitchenRoad());Aim(M,Mis(M)->NoteRoad());
  });
  Pause(TEXT("D settle"),.6);
  Do(TEXT("D note"),[](US47Main* M){M->Inter->UseId(TEXT("ff:mission:alderete:note"));PutAt(M,Mis(M)->VantageRoad(0));Aim(M,Mis(M)->LightRoad(0,1));});
  Wait(TEXT("D barn starts"),[](US47Main* M){return Active(M,TEXT("barn"));},8);
  Do(TEXT("D dawn"),[](US47Main* M){Photo(TEXT("D-for-daggry"));AdvanceTo(M,M->Freeform->Clock()+120);});
  Pause(TEXT("D after"),1.2);
  Do(TEXT("D dawn checks"),[](US47Main* M)
  {
   Check(M,Mis(M)->State().Active.IsEmpty()&&!Mis(M)->HoldsSlot()&&Phase(M,TEXT("barn"))&&M->Freeform->Director->MissionRows().Num()==1&&Ev(M,TEXT("kitchen-note"))!=nullptr,TEXT("daggry avslutter aktiv sekvens, men varsel (NOW) og notater beholdes"));
   Photo(TEXT("D-daggry"));
  });
  // ---- E: the place at night (FARM-HORROR-20261116, Tom d76): each scene starts, behaves, goes, comes once a visit, the way out open
  Do(TEXT("E reset"),[](US47Main* M)
  {
   S.bScares=true;Mis(M)->ResetForTest(TEXT("barn"));Far(M)->ResetForTest();
   AdvanceTo(M,ClockAt(FS47FreeformSession::NightOf(M->Freeform->Clock())+1,21.5));
   // Straight into the barn (Tom: «gått inn og ut av låven flere ganger, men ingenting skjedde»).
   PutAt(M,BarnIn(1.8,-1.));Aim(M,S47FarmBuildings::BarnPoint(3.2,6.3)+FVector(0,1.4,0));
  });
  Wait(TEXT("E barn inside starts"),[](US47Main* M){return FarOn(M,TEXT("barn_in"));},6);
  Do(TEXT("E barn inside checks"),[](US47Main* M)
  {
   Check(M,FarOn(M,TEXT("barn_in"))&&Far(M)->Warned()>0&&!Active(M,TEXT("barn"))&&Far(M)->HoldsSlot(),TEXT("låven: rett inn i låven starter innvendig scene (varsel: walkie og lykt først), ikke lysserien utenfra"));
   Photo(TEXT("E-lave-inne-start"));
  });
  Wait(TEXT("E barn light"),[](US47Main* M){return Far(M)->State().ActiveAge>=9.;},12);
  Do(TEXT("E barn light checks"),[](US47Main* M)
  {
   Check(M,Far(M)->BarnGlow()>.05&&Phase(M,TEXT("report")),FString::Printf(TEXT("låven: lyset pulserer bak plankene (%.2f), summingen vokser; oppdraget teller låvelyset som sett (fase report)"),Far(M)->BarnGlow()));
   Photo(TEXT("E-lys-bak-plankene"));
  });
  Wait(TEXT("E barn slam"),[](US47Main* M){return Far(M)->DoorSlammed();},16);
  Do(TEXT("E barn slam checks"),[](US47Main* M)
  {
   Check(M,Far(M)->DoorShut()&&Safe(M),TEXT("låven: døra smeller igjen etter ~20 s; ingen fangst"));
   Photo(TEXT("E-dora-smalt"));
   PutAt(M,BarnIn(1.3,-4.7));Aim(M,FS47FarmScares::BarnDoor()+FVector(0,1.2,0));
  });
  Wait(TEXT("E barn push"),[](US47Main* M){return !Far(M)->DoorShut();},5);
  Do(TEXT("E barn push checks"),[](US47Main* M)
  {
   Check(M,!Far(M)->DoorShut(),TEXT("låven: døra er ikke låst, den glir opp ved et dytt (vei ut)"));
   Photo(TEXT("E-dora-apen"));
   const FVector D=S47FarmBuildings::BarnPoint(1.3,-20);PutAt(M,Ground(D.X,D.Z));Aim(M,FS47FarmScares::BarnDoor()+FVector(0,1.5,0));
  });
  Wait(TEXT("E barn left"),[](US47Main* M){return !FarOn(M,TEXT("barn_in"));},4);
  Do(TEXT("E barn left checks"),[](US47Main* M){Check(M,FarSeen(M,TEXT("barn_in"))&&Far(M)->BarnGlow()==0&&!Far(M)->HoldsSlot()&&Safe(M),TEXT("låven: ut av låven slukner lyset, plassen frigis"));Photo(TEXT("E-ut-av-laven"));PutAt(M,BarnIn(1.8,-1.));});
  Pause(TEXT("E barn again"),3.5);
  Do(TEXT("E barn once"),[](US47Main* M)
  {
   Check(M,!FarOn(M,TEXT("barn_in")),TEXT("låven: ikke igjen samme besøk"));
   // To the house: V2 the upper window toward the barn, v1 the front doorway, opened.
   S47FarmWindows::FWindow W;
   if(S47FarmWindows::Find(M,TEXT("WindowUpBarn"),W)){const FVector In=W.Road-W.Out*.7;PutAt(M,FVector(In.X,S47FarmHouse::PadY()+2.8,In.Z));}
   else
   {
    if(M->Freeform->HouseDoors){const int32 I=M->Freeform->HouseDoors->IndexOf(TEXT("south0"));if(I>=0)M->Freeform->HouseDoors->SetOpenQuietly(I,true);}
    PutAt(M,FVector(98,S47FarmHouse::PadY(),216.6));
   }
   Aim(M,FS47FarmScares::BarnDoor()+FVector(0,1.2,0));
  });
  Wait(TEXT("E pale starts"),[](US47Main* M){return FarOn(M,TEXT("barn_door"));},6);
  Do(TEXT("E pale checks"),[](US47Main* M){Check(M,Far(M)->PalesShown()>=2&&!Far(M)->PalesFled(),FString::Printf(TEXT("låvedøra: %d Pale Ones lusker i døråpningen sett fra huset"),Far(M)->PalesShown()));Photo(TEXT("E-bleke-i-doraapningen"));});
  Wait(TEXT("E pale flee"),[](US47Main* M){return Far(M)->PalesFled();},6);
  Do(TEXT("E pale flee shot"),[](US47Main* M){Photo(TEXT("E-bleke-skynder-seg"));});
  Wait(TEXT("E pale gone"),[](US47Main* M){return !FarOn(M,TEXT("barn_door"));},8);
  Do(TEXT("E pale gone checks"),[](US47Main* M){Check(M,FarSeen(M,TEXT("barn_door"))&&Far(M)->PalesShown()==0&&Safe(M),TEXT("låvedøra: sett i ~1 s skynder de seg bort rundt hjørnet og inn i mørket"));Photo(TEXT("E-bleke-borte"));});
  // Still in the house: the steps on the other floor (or the far end), then the radio.
  // (ALDERETE-V2-20261119: the five steps while the scene still runs; waiting for it to be seen let the radio's start reset the count
  // before the check, FAIL 51/52 on 16 and 19 Nov)
  Wait(TEXT("E steps"),[](US47Main* M){return FarOn(M,TEXT("house_steps"))&&Far(M)->StepsHeard()==5;},14);
  Do(TEXT("E steps checks"),[](US47Main* M){Check(M,Far(M)->StepsHeard()==5&&!FarOn(M,TEXT("barn_door")),TEXT("huset: skritt i etasjen over/under (v1: andre enden av huset), og pale ones kommer ikke igjen"));Photo(TEXT("E-skritt"));});
  Wait(TEXT("E radio"),[](US47Main* M){return Far(M)->RadioOn();},10);
  Do(TEXT("E radio checks"),[](US47Main* M){Check(M,FarOn(M,TEXT("radio")),TEXT("huset: en radio slår seg på i kjøkkenet"));Photo(TEXT("E-radio"));PutAt(M,FS47Missions::KitchenPoint());Aim(M,FS47Missions::NotePoint());});
  Wait(TEXT("E radio off"),[](US47Main* M){return !Far(M)->RadioOn()&&!FarOn(M,TEXT("radio"));},5);
  Do(TEXT("E radio off checks"),[](US47Main* M)
  {
   Check(M,FarSeen(M,TEXT("radio")),TEXT("huset: radioen klikker av når spilleren kommer inn i kjøkkenet"));
   S47FarmWindows::FWindow W;
   if(S47FarmWindows::Find(M,TEXT("WindowUpYard"),W)){const FVector In=W.Road-W.Out*.6;PutAt(M,FVector(In.X,S47FarmHouse::PadY()+2.8,In.Z));Aim(M,W.Road+W.Out*12-FVector(0,2.5,0));}
  });
  Pause(TEXT("E window settle"),2.5);
  Do(TEXT("E window checks"),[](US47Main* M)
  {
   if(!S47FarmHouseV2::Has()){Check(M,!Far(M)->State().Seen.Contains(TEXT("window_up")),TEXT("vinduet oppe: v1 har ingen 2. etasje, scenen er av (bare med -S47FarmV2)"));return;}
   Check(M,FarOn(M,TEXT("window_up"))||FarSeen(M,TEXT("window_up")),FString::Printf(TEXT("vinduet oppe: blikket ut av vinduet i 2. etasje utløser lyset (sveip %.2f)"),Far(M)->SweepShow()));
   Photo(TEXT("E-vindu-oppe-sveip"));
  });
  Wait(TEXT("E window ends"),[](US47Main* M){return !FarOn(M,TEXT("window_up"));},9);
  Pause(TEXT("E window again"),2);
  Do(TEXT("E window once"),[](US47Main* M)
  {
   Check(M,!FarOn(M,TEXT("window_up"))&&Far(M)->SweepShow()==0,TEXT("vinduet oppe: lyset er borte og kommer ikke igjen samme besøk"));
   // Out on the yard, the house behind: the tall one.
   PutAt(M,Ground(98,196));Aim(M,Ground(98,160)+FVector(0,1.6,0));
  });
  Wait(TEXT("E tall"),[](US47Main* M){return Far(M)->TallShown()&&FarOn(M,TEXT("tall"));},8);
  Do(TEXT("E tall aim"),[](US47Main* M){Aim(M,Far(M)->TallAt()+FVector(0,2.3,0));});
  Pause(TEXT("E tall look"),1.2);
  Do(TEXT("E tall checks"),[](US47Main* M)
  {
   const double D=Far(M)->TallDistance();
   const int32 Night=M->Freeform?FS47FreeformSession::NightOf(M->Freeform->Clock()):1;
   const double Hour=M->Freeform?FMath::Fmod(M->Freeform->Clock(),86400.)/3600.:22.;
   const bool bKeptFar=FS47FarmScares::TallKeptFarOn(Night,Hour);
   Check(M,D>=19&&D<=48.6&&(D<=(bKeptFar?48.6:42.5)||!FS47FarmScares::ScareReadableOn())&&!Far(M)->TallLeaving(),FString::Printf(TEXT("Tall One: står %.0f m ute i mørket (%s) og ser på spilleren; øyeglimt vist: %d"),D,*Far(M)->TallWhere(),S47EyeGlint::Shown()));
   Photo(TEXT("E-hoy-i-morket"));
   const FVector T=Far(M)->TallAt();FVector2D P;double X=0,Z=0;S47OpenLand::RoadOf(Saro,M->Player->Pos.X,M->Player->Pos.Z,X,Z);P=FVector2D(X,Z);
   const FVector2D To=(FVector2D(T.X,T.Z)-P).GetSafeNormal()*6.5+P;PutAt(M,Ground(To.X,To.Y));Aim(M,T+FVector(0,2.3,0));
  });
  Wait(TEXT("E tall goes"),[](US47Main* M){return !FarOn(M,TEXT("tall"));},6);
  Do(TEXT("E tall gone checks"),[](US47Main* M){Check(M,FarSeen(M,TEXT("tall"))&&!Far(M)->TallShown()&&Safe(M),TEXT("Tall One: går spilleren mot den, er den borte ut av lyset"));Photo(TEXT("E-hoy-borte"));});
  Wait(TEXT("E tall again"),[](US47Main* M){return Far(M)->TallShown()&&FarOn(M,TEXT("tall_again"));},10);
  Do(TEXT("E tall again aim"),[](US47Main* M)
  {
   Check(M,Far(M)->TallDistance()>0&&Far(M)->TallDistance()<=48.6,FString::Printf(TEXT("Tall One igjen samme besøk: %s, %.0f m"),*Far(M)->TallWhere(),Far(M)->TallDistance()));
   Aim(M,Far(M)->TallAt()+FVector(0,2.2,0));if(M->Night&&M->Night->Flashlight){M->Night->Flashlight->bHave=true;M->Night->Flashlight->bOn=true;}
   Photo(TEXT("E-hoy-igjen-lykt"));
  });
  Wait(TEXT("E tall lamp"),[](US47Main* M){return !FarOn(M,TEXT("tall_again"));},6);
  Do(TEXT("E tall lamp checks"),[](US47Main* M)
  {
   Check(M,FarSeen(M,TEXT("tall_again"))&&Safe(M),TEXT("Tall One: lykta på den, og den er borte"));
   if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->bOn=false;
   PutAt(M,Ground(98,192));Aim(M,Ground(98,150)+FVector(0,1.6,0));
  });
  Wait(TEXT("E doors"),[](US47Main* M){return FarSeen(M,TEXT("doors"));},10);
  Do(TEXT("E doors checks"),[](US47Main* M)
  {
   const FS47FarmHouseDoors* D=M->Freeform->HouseDoors.Get();const int32 I=D?D->IndexOf(Far(M)->DoorFlipped()):-1;
   Check(M,I>=0&&D->IsOpen(I),FString::Printf(TEXT("huset: en dør står annerledes (%s åpnet mens spilleren var borte; ingen stengt eller låst)"),*Far(M)->DoorFlipped()));
   Photo(TEXT("E-dor-annerledes"));InRoom(M);
  });
  Pause(TEXT("E away"),1.5);
  Do(TEXT("E back"),[](US47Main* M){PutAt(M,BarnIn(1.8,-1.));Aim(M,S47FarmBuildings::BarnPoint(3.2,6.3)+FVector(0,1.4,0));});
  Wait(TEXT("E next visit"),[](US47Main* M){return FarOn(M,TEXT("barn_in"));},6);
  Do(TEXT("E next visit checks"),[](US47Main* M){Check(M,Far(M)->Visit()==2,TEXT("neste besøk: scenene kan komme igjen (låven på nytt)"));Photo(TEXT("E-neste-besok"));PutAt(M,Ground(98,200));});
  Wait(TEXT("E end"),[](US47Main* M){return Far(M)->State().Active.IsEmpty();},4);
 }

 // Follow the routine card's production pointing, integration, five-point scan and OPS filing.
 // Instrument settings and placement are controlled inputs. No recorded sample or original is injected.
 bool BeginNight3Recording(US47Main* M,int32 Index)
 {
  auto& F=*M->Freeform;
  if(!F.SelectJob(Index))return false;
  const auto* Profile=F.ConsoleProfile();
  if(!Profile)return false;
  auto& Rx=M->Story->Rx;
  Rx.Frequency=Profile->F;
  Rx.Azimuth=(Profile->Az[0]+Profile->Az[1])*.5;
  Rx.Gain=(Profile->Gain[0]+Profile->Gain[1])*.5;
  Rx.Bandwidth=(Profile->Bw[0]+Profile->Bw[1])*.5;
  if(!F.PointSelected())return false;
  F.OpenTracking();
  return true;
 }
 bool FileNight3Recording(US47Main* M)
 {
  using Stage=FS47FreeformSession::EJobStage;
  auto& F=*M->Freeform;
  M->UI->Close(true);
  const auto* J=F.CurrentJob();
  if(!J)return false;
  if(J->Stage==Stage::Pointed)
  {
   F.AcquireSky();
   F.StartAcquisition();
  }
  else if(J->Stage==Stage::Integrating)
  {
   if(F.CrossWaiting())F.AutoCross();
   F.HoldGainLikePlayer();
  }
  else if(J->Stage==Stage::Chart&&F.PrinterProgress()>=1.)F.CollectChart();
  else if(J->Stage==Stage::Recorded)return F.RegisterComparison(TEXT("normal"));
  return false;
 }
 void Night3Reproduction(US47Main* M,double Now)
 {
  S.Cur=M;
  static double Started=-1,At=0;
  static int32 Step=0,ReferenceBudget=0;
  static FString MainLead,DayId,NightId;
  static const bool WithReference=FParse::Param(FCommandLine::Get(),TEXT("S47Day3Reference"));
  static const bool DirectDusk=FParse::Param(FCommandLine::Get(),TEXT("S47Day3Dusk"));
  const bool DayTest=WithReference||DirectDusk;
  if(Step<0)return;
  const auto FinishNight3=[](bool bPass,const TCHAR* What)
  {
   Step=-1;
   UE_LOG(LogTemp,Display,TEXT("S47 Night3 %s: %s"),bPass?TEXT("PASS"):TEXT("FAIL"),What);
   FPlatformMisc::RequestExitWithStatus(false,bPass?0:1);
  };
  if(Started<0)Started=Now;
  if(Now-Started>(WithReference?540.:230.)){FinishNight3(false,*FString::Printf(TEXT("Timeout at stage %d: %s"),Step,M->Freeform?*M->Freeform->NextAction():TEXT("no session")));return;}
  if(!M->IsFreeform()||!M->Freeform||!M->Freeform->Active()||M->Mode!=US47Main::EMode::Play)return;
  auto& F=*M->Freeform;
  const auto* Wash=FS47Places::Def(TEXT("windmill"));
  if(!Wash){FinishNight3(false,TEXT("Baca windmill has no field anchor"));return;}
  const FVector Ring=Ground(Wash->X+20.,Wash->Z+10.);
  const FString Bearing=TEXT("L2");
  const FString Finding=TEXT("lights_trace_landing_d2");
  if(Step==0)
  {
   FString Profile;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Profile);
   if(!Profile.StartsWith(TEXT("/tmp/"))||M->Flow->bDevRun||M->Flow->CaseId!=1||M->Web->Area()!=Saro)
   {FinishNight3(false,TEXT("Requires -S47Freeform -S47PlayCase=1 and an isolated SARO profile"));return;}
   auto Save=M->Flow->GameState();
   auto Session=S47J::Obj(Save,TEXT("freeform"));
   auto Director=S47J::Obj(Session,TEXT("director"));
   if(!Session||!Director){FinishNight3(false,TEXT("Missing Freeform save state"));return;}
   S47J::Set(Session,TEXT("tutorial"),0);
   S47J::Set(Session,TEXT("clock"),DayTest?ClockAt(3,13.):ClockAt(3,20.)-6.);
   S47J::Set(Session,TEXT("jobSeed"),4701987);
   FS47MissionState Alderete;Alderete.Phase=TEXT("done");Alderete.ReportLevel=1;Alderete.ReportNight=2;
   S47J::Set(Director,TEXT("missions"),Alderete.Save());
   auto Events=S47J::New(),Site=S47J::New();
   S47J::Set(Events,TEXT("serial"),701);
   S47J::Set(Site,TEXT("kind"),TEXT("landing"));S47J::Set(Site,TEXT("place"),TEXT("windmill"));
   S47J::Set(Site,TEXT("title"),Wash->Title);S47J::Set(Site,TEXT("serial"),701);
   S47J::Set(Site,TEXT("night"),2);S47J::Set(Site,TEXT("x"),Ring.X);S47J::Set(Site,TEXT("z"),Ring.Z);
   S47J::Set(Site,TEXT("az"),FS47Places::AzimuthOf(31.,-281.,Ring.X,Ring.Z));S47J::Set(Site,TEXT("spread"),28.);
   S47J::Set(Site,TEXT("until"),ClockAt(4,20.));S47J::Set(Site,TEXT("known"),false);
   Events->SetArrayField(TEXT("sites"),{MakeShared<FJsonValueObject>(Site)});
   S47J::Set(Session,TEXT("happenings"),Events);
   auto Radio=S47J::New();
   S47J::Set(Radio,TEXT("v"),1);S47J::Set(Radio,TEXT("owned"),true);S47J::Set(Radio,TEXT("ch"),2);
   S47J::Set(Save,TEXT("fieldRadio"),Radio);
   US47Flow::FStart Start;Start.State=Save;Start.CaseId=1;
   Step=1;M->Flow->StartGame(Start);return;
  }
  if(Step==1)
  {
   M->UI->Close(true);InRoom(M);
   if(M->FieldRadio->Channel()!=2){FinishNight3(false,TEXT("The fixture walkie did not restore channel 2"));return;}
   if(!DayTest){Step=2;At=Now;return;}
   if(F.Day()!=3||F.DayThreeReference()||F.CanStartDayThreeReference())
   {FinishNight3(false,TEXT("Expected day 3 before the first paid result"));return;}
   if(DirectDusk){Step=15;return;}
   const int32 Survey=F.Jobs().IndexOfByPredicate([&F](const FS47FreeformSession::FJob& J)
   {return J.Day==3&&F.DaySurveyCard(J)&&J.Source!=1&&!F.EveningGated(J)&&J.Stage==FS47FreeformSession::EJobStage::New;});
   if(Survey<0||!BeginNight3Recording(M,Survey))
   {FinishNight3(false,TEXT("No available routine daytime survey to work"));return;}
   Step=11;return;
  }
  if(Step==11)
  {
   if(!FileNight3Recording(M))return;
   M->UI->Close(true);F.OpenOperationsAt(0);At=Now;Step=19;return;
  }
  if(Step==19)
  {
   if(Now-At<.5)return;
   const double Opens=F.DayThreeReferenceOpens();
   if(Opens>F.Clock())
   {
    const FString Label=FString::Printf(TEXT("Optional 3C 286 daylight baseline / wait to %s and review consequences"),*FS47FreeformCases::Clock(Opens));
    if(!FS47CaseFieldTest::ClickVisibleButton(M,Label)){FinishNight3(false,*Label);return;}
    UE_LOG(LogTemp,Display,TEXT("S47 Night3 visible choice after first survey: %s (%.1f real s from test start)"),*Label,Now-Started);
    At=Now;Step=20;return;
   }
   Step=21;
  }
  if(Step==20)
  {
   if(Now-At<.5)return;
   if(!FS47CaseFieldTest::ClickVisibleButton(M,TEXT("Wait until the stated time"))){FinishNight3(false,TEXT("Missing confirmed survey window"));return;}
   M->UI->Close(true);F.OpenOperationsAt(0);At=Now;Step=21;return;
  }
  if(Step==21)
  {
   if(Now-At<.5)return;
   const FString Label=TEXT("Record a daylight baseline on 3C 286 for tonight / unpaid");
   ReferenceBudget=F.Budget();
   if(!F.CanStartDayThreeReference()||!FS47CaseFieldTest::ClickVisibleButton(M,Label)||!F.CurrentJob())
   {FinishNight3(false,TEXT("No usable OPS choice for the daylight original"));return;}
   UE_LOG(LogTemp,Display,TEXT("S47 Night3 visible choice: %s"),*Label);
   M->UI->Close(true);
   DayId=F.CurrentJob()->Id;
   if(!BeginNight3Recording(M,F.SelectedJob()))
   {FinishNight3(false,TEXT("Could not point the array for the optional daytime reference"));return;}
   Step=12;return;
  }
  if(Step==12)
  {
   if(!FileNight3Recording(M))return;
   const auto* Original=F.DayThreeReference();
   if(!Original||Original->Id!=DayId||Original->PaidAmount>0||F.Budget()!=ReferenceBudget)
   {FinishNight3(false,*FString::Printf(TEXT("Daylight filing: expected %s, got %s, pay %d, cash $%d -> $%d"),*DayId,Original?*Original->Id:TEXT("no original"),Original?Original->PaidAmount:-1,ReferenceBudget,F.Budget()));return;}
   FString Error;const auto Slot=M->Flow->WriteSave(TEXT("manual"),1,Error);
   if(!Slot){FinishNight3(false,*Error);return;}
   Step=14;M->Flow->OpenSave(*Slot);return;
  }
  if(Step==14)
  {
   if(!F.DayThreeReference()||F.DayThreeReference()->Id!=DayId||F.CanStartDayThreeReference())
   {FinishNight3(false,TEXT("Daytime Continue lost or reoffered the original"));return;}
   UE_LOG(LogTemp,Display,TEXT("S47 Night3 PASS day route: worked a paid survey and retained %s on Continue"),*DayId);
   M->UI->Close(true);InRoom(M);Step=15;return;
  }
  if(Step==15)
  {
   M->UI->Close(true);F.OpenOperationsAt(0);Step=17;At=Now;return;
  }
  if(Step==17)
  {
   if(Now-At<.3)return;
   if(!FS47CaseFieldTest::ClickVisibleButton(M,TEXT("Wait until dusk / review time and equipment first")))
   {FinishNight3(false,TEXT("OPS has no usable wait-until-dusk button"));return;}
   UE_LOG(LogTemp,Display,TEXT("S47 Night3 visible choice: Wait until dusk / review time and equipment first (%.1f s since fixture start)"),Now-Started);
   Step=18;At=Now;return;
  }
  if(Step==18)
  {
   if(Now-At<.3)return;
   const double Dusk=F.DuskWaitAt(F.Clock(),F.Day());
   if(!FS47CaseFieldTest::ClickVisibleButton(M,TEXT("Wait until the stated time"))||F.Clock()<Dusk-1.)
   {FinishNight3(false,*FString::Printf(TEXT("OPS dusk wait failed: %s"),*F.FeedbackText()));return;}
   if(DirectDusk&&(F.DayThreeReference()||F.CanStartDayThreeReference()))
   {FinishNight3(false,TEXT("Skipping daylight awarded a reference or evening repeat"));return;}
   UE_LOG(LogTemp,Display,TEXT("S47 Night3 PASS dusk: %s"),WithReference?TEXT("daylight original carried"):TEXT("directly from day work, no original"));
   AdvanceTo(M,ClockAt(3,20.)-6.);
   Step=2;At=Now;return;
  }
  FS47MapView Map;
  F.Happenings->FillMap(Map);S47FieldMap::GatherJobs(M,Map);
  const auto LandingSector=[&Bearing](const FS47MapSector& Sector){return Sector.Label.StartsWith(Bearing);};
  const auto* Mine=Mis(M)?Mis(M)->Mine():nullptr;
  if(Step==2)
  {
   if(!Mine||Mine->State().Phase!=TEXT("signal")||Now-At<6.)return;
   if(!F.Happenings->LandingRumorDue(F.Clock())||Map.Sectors.ContainsByPredicate(LandingSector)||!F.Happenings->LandingRumorLead(F.Clock()).IsEmpty())
   {FinishNight3(false,TEXT("An undelivered rumor left a bearing or lost its retry"));return;}
   UE_LOG(LogTemp,Display,TEXT("S47 Night3 PASS wrong channel: line shack opened without marking the landing"));
   M->FieldRadio->NextChannel();M->FieldRadio->NextChannel();Step=3;return;
  }
  if(Step==3||Step==4)
  {
   const auto Lead=F.MainFieldLead();
   if(Step==3&&Lead.Kind!=TEXT("landing"))return;
   const auto* Sector=Map.Sectors.FindByPredicate(LandingSector);
   const auto Rows=F.Tasks();
   const bool bShackSide=Rows.ContainsByPredicate([](const FS47Task& Task){return Task.Text.StartsWith(TEXT("SIDE LEAD / Line shack"));});
   if(Lead.Kind!=TEXT("landing")||!Sector||!Sector->Label.Contains(FString(TEXT("main lead: "))+Lead.Place)
     ||F.TonightRow()!=Lead.Full||F.DeadlineLine()!=Lead.Full||!bShackSide)
   {FinishNight3(false,TEXT("Map, OPS and notebook disagree on the lead or the line shack"));return;}
   if(Step==3)
   {
    MainLead=Lead.Full;
    FString Error;const auto Slot=M->Flow->WriteSave(TEXT("manual"),1,Error);
    if(!Slot){FinishNight3(false,*FString::Printf(TEXT("Manual save failed: %s"),*Error));return;}
    Step=4;M->Flow->OpenSave(*Slot);return;
   }
   if(Lead.Full!=MainLead){FinishNight3(false,TEXT("Continue changed the main lead"));return;}
   UE_LOG(LogTemp,Display,TEXT("S47 Night3 PASS Continue: same map bearing and main lead; line shack remains a side lead"));
   if(WithReference)
   {
    ReferenceBudget=F.Budget();
    M->UI->Close(true);F.OpenOperationsAt(0);At=Now;Step=22;return;
   }
   M->World->Enter(TEXT("road"));Step=5;return;
  }
  if(Step==22)
  {
    if(Now-At<.5)return;
    const FString Label=TEXT("Repeat the daylight 3C 286 reading for the night log / unpaid");
    if(!F.CanStartDayThreeReference()||!FS47CaseFieldTest::ClickVisibleButton(M,Label)||!F.CurrentJob())
    {FinishNight3(false,TEXT("Evening repeat unavailable despite registered daytime reference"));return;}
    UE_LOG(LogTemp,Display,TEXT("S47 Night3 visible choice: %s"),*Label);
    M->UI->Close(true);
    NightId=F.CurrentJob()->Id;
    if(!BeginNight3Recording(M,F.SelectedJob()))
    {FinishNight3(false,TEXT("Could not point array for the evening repeat"));return;}
    Step=16;return;
  }
  if(Step==16)
  {
   if(!FileNight3Recording(M))return;
   if(!F.DayThreeReference(true)||F.DayThreeReference(true)->Id!=NightId||NightId==DayId||F.Budget()!=ReferenceBudget)
   {FinishNight3(false,TEXT("No separate measured evening original"));return;}
   UE_LOG(LogTemp,Display,TEXT("S47 Night3 PASS evening repeat: %s alongside %s"),*NightId,*DayId);
   M->World->Enter(TEXT("road"));Step=5;return;
  }
  if(Step==5)
  {
   if(M->Web->Area()!=TEXT("road"))return;
   PutAt(M,Ground(Ring.X-1.8,Ring.Z));Aim(M,Ring);Step=6;At=Now;return;
  }
  if(Step==6)
  {
   if(Now-At<1.)return;
   M->Inter->UseId(TEXT("ff:hap:ring"));
   if(!F.FindingText(Finding).Contains(TEXT("four marks")))
   {FinishNight3(false,TEXT("Actual scorched-ground interaction did not yield a field record"));return;}
   M->UI->Close(true);
   double ShackX=0,ShackZ=0;
   if(!F.Places||!F.Places->Spot(TEXT("shack"),ShackX,ShackZ))
   {FinishNight3(false,TEXT("No line-shack field anchor"));return;}
   PutAt(M,Ground(ShackX-6.,ShackZ));Aim(M,Ground(ShackX,ShackZ));Step=10;return;
  }
  if(Step==10)
  {
   const FS47MissionEvidence* Fix=Mine?Mine->State().Find(TEXT("followup")):nullptr;
   if(!Fix)return;
   if(Fix->Kind!=TEXT("field")||Fix->Where!=TEXT("shack")||!F.HasFinding(TEXT("esperanza-followup")))
   {FinishNight3(false,TEXT("The optional field fix was not available at the line shack"));return;}
   UE_LOG(LogTemp,Display,TEXT("S47 Night3 PASS side lead: line-shack ticks were retained as a field fix"));
   M->World->Enter(Saro);Step=7;return;
  }
  if(Step==7)
  {
   if(M->Web->Area()!=Saro)return;
   InRoom(M);AdvanceTo(M,ClockAt(3,6.)+180.);Step=8;return;
  }
  if(Step==8)
  {
   const auto* Sheet=F.NightLog->Sheets().FindByPredicate([](const FS47NightLog::FSheet& Log){return Log.Night==3;});
   if(!Sheet)return;
   if(DayTest&&(!Sheet->Page.Contains(TEXT("LANDING FIELD RECORD"))||Sheet->Page.Contains(TEXT("3C 286 RECEIVER CHECK"))!=WithReference
      ||(WithReference&&(!Sheet->Page.Contains(DayId)||!Sheet->Page.Contains(NightId)||!Sheet->Page.Contains(TEXT("Pointing response"))))))
   {FinishNight3(false,*FString::Printf(TEXT("Night report does not match the chosen daylight route: %s"),*Sheet->Page));return;}
   if(WithReference)
   {
    const bool bCompared=Sheet->Page.Contains(TEXT("reproduced its daylight response"))||Sheet->Page.Contains(TEXT("percentage points"));
    if(!bCompared){FinishNight3(false,*FString::Printf(TEXT("The paired original readings failed to compare: %s"),*Sheet->Page));return;}
    UE_LOG(LogTemp,Display,TEXT("S47 Night3 report comparison: %s"),*F.NightLog->DayThreeReceiverCheck());
   }
   if(!F.HasFinding(Finding)||!Sheet->Facts.ContainsByPredicate([](const FS47NightLog::FLine& Line){return Line.Text.Contains(TEXT("scorched ring"));})||!F.NightLog->Send(3))
   {FinishNight3(false,TEXT("The retuned bearing did not reach the field record and SARO report"));return;}
   AdvanceTo(M,ClockAt(3,8.)+240.);Step=9;return;
  }
  const auto* Read=F.NightLog->Sheets().FindByPredicate([](const FS47NightLog::FSheet& Log){return Log.Night==3&&Log.Read>=0.;});
  if(!Read)return;
  if(DayTest)
  {
   if(!Read->Remark.Contains(WithReference?TEXT("both 3C 286 originals"):TEXT("the four ground marks")))
   {FinishNight3(false,*FString::Printf(TEXT("Ward receipt disagrees with route: %s"),*Read->Remark));return;}
   UE_LOG(LogTemp,Display,TEXT("S47 Night3 PASS Ward read the %s report: %s"),WithReference?TEXT("two-original"):TEXT("field-only"),*Read->Remark);
  }
  FinishNight3(true,WithReference?TEXT("daylight reference, evening comparison, original IDs and Ward receipt"):DirectDusk?TEXT("direct dusk, field-only report and Ward receipt"):TEXT("Radio retry, same lead on Continue, field inspection, and Ward receipt on return"));
 }
}

namespace S47MissionAldereteTest
{
 void Update(AS47Web* Web)
 {
  using namespace S47MissionAldTest;
  if(FParse::Param(FCommandLine::Get(),TEXT("S47Night3RefactorTest")))
  {
   US47Main* Main=Web?US47Main::Get(Web):nullptr;
   if(Main&&Main->Flow&&Main->World&&Main->Player&&Main->Inter&&Main->UI&&Main->FieldRadio&&!Main->Flow->bStarting&&!Main->World->bBusy&&!S47Startup::Blocking())
    Night3Reproduction(Main,FPlatformTime::Seconds());
   return;
  }
  if(!FParse::Param(FCommandLine::Get(),TEXT("S47MissionAldereteTest"))||S.bDone)return;
  US47Main* M=Web?US47Main::Get(Web):nullptr;if(!M)return;
  S.Cur=M;
  const double Now=FPlatformTime::Seconds();
  if(S.bStarted&&Now-S.Began>1500){Finish(M,TEXT("tidsgrense 1500 s"));return;}
  if(!M->Flow||!M->World||!M->Player||!M->Inter||!M->Web||M->Flow->bStarting||S47Startup::Blocking()||M->World->bBusy)return;
  if(!S.bStarted)
  {
   FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
   S.bStarted=true;S.Began=Now;S.Root=FPaths::ProjectSavedDir()/TEXT("MissionAldereteTest")/FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"));IFileManager::Get().MakeDirectory(*S.Root,true);
   if(!User.StartsWith(TEXT("/tmp/"))||!M->IsFreeform()||!M->Freeform||!M->Freeform->Active()||!M->Flow->bDevRun||M->Flow->CaseId!=0)
   {Finish(M,TEXT("krever -S47Freeform, utviklerkjøring case 0 og en UserDir under /tmp"));return;}
   if(!(Mis(M)?Mis(M)->IsFarmReady():FS47Missions::FarmReady())){Finish(M,TEXT("gårdens bygg er ikke inne (Caliche_E / S47FarmBuildings): oppdraget ligger av"));return;}
   // FIRSTHOUR-20261122: this test is the windmill's chain (the mission opening at 19:45), not the first hour's burst at the barn
   if(IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.loop.FirstHour")))V->Set(0,ECVF_SetByCode);
   S.Stage=0;S.At=Now;return;
  }
  if(!S.Pending.IsEmpty())
  {
   if(M->Player)M->Player->TestMove.Reset();
   if(Now-S.ShotAt<.4)return;
   FScreenshotRequest::RequestScreenshot(S.Root/(S.Pending[0]+TEXT(".png")),true,false);S.Shot.Add(S.Pending[0]);S.Pending.RemoveAt(0);S.ShotAt=Now;S.Hold=Now+.25;return;
  }
  if(Now<S.Hold)return;
  if(S.Stage==0)
  {
   if(!S47CountyMap::IsCountyE(M->Web->GetWorld())&&!S47FarmWorld::Ready(M)){if(Now-S.At>30)Finish(M,TEXT("gården ble ikke klar"));return;}
   if(M->UI)M->UI->Close(true);
   // The ordinary start, past the first shift: night one at 21:40, at SARO, the mission not yet opened.
   auto Save=M->Flow->GameState();
   if(auto F=S47J::Obj(Save,TEXT("freeform")))
   {
    S47J::Set(F,TEXT("tutorial"),0);S47J::Set(F,TEXT("clock"),ClockAt(1,21.+40./60.));
    if(auto D=S47J::Obj(F,TEXT("director")))D->RemoveField(TEXT("missions"));
    // MISSION-CIRCLE-20261116: the first bearing toward the windmill, its circle round the mill, as Tom's d76 had it (15:59, not yet
    // stood in), so the map's circles can be checked after the second fix.
    FVector2D Mill;
    if(MillAt(M,Mill))
    {
     auto P=S47J::Obj(F,TEXT("places"));if(!P.IsValid()){P=S47J::New();S47J::Set(F,TEXT("places"),P);}
     TArray<TSharedPtr<FJsonValue>> Fixes=S47J::Arr(P,TEXT("fixes"));
     auto Fix=S47J::New();S47J::Set(Fix,TEXT("day"),1);S47J::Set(Fix,TEXT("az"),FS47Places::AzimuthOf(31,-281,Mill.X,Mill.Y));S47J::Set(Fix,TEXT("spread"),20.);
     S47J::Set(Fix,TEXT("target"),TEXT("windmill"));S47J::Set(Fix,TEXT("clock"),ClockAt(1,15.+59./60.));S47J::Set(Fix,TEXT("until"),ClockAt(2,12.));
     S47J::Set(Fix,TEXT("to"),TArray<double>{Mill.X,Mill.Y});S47J::Set(Fix,TEXT("ring"),TArray<double>{Mill.X,Mill.Y,150.});
     Fixes.Add(MakeShared<FJsonValueObject>(Fix));P->SetArrayField(TEXT("fixes"),Fixes);
    }
   }
   S47J::Set(Save,TEXT("area"),Saro);
   FFileHelper::SaveStringToFile(S47J::Write(Save,true),*(S.Root/TEXT("fixture-natt1.json")));
   US47Flow::FStart Start;Start.bDev=true;Start.State=Save;M->Flow->StartGame(Start);S.Stage=1;S.At=Now;return;
  }
  if(S.Stage==1)
  {
   if(M->Mode!=US47Main::EMode::Play||Now-S.At<2)return;
   if(M->UI)M->UI->Close(true);
   if(!M->Freeform||!M->Freeform->Director||!Mis(M)){Finish(M,TEXT("ingen Freeform Director med oppdrag"));return;}
   M->Freeform->Director->TestHush(true);
   if(M->World->Area!=Saro||M->World->bDriving){Finish(M,TEXT("startoppsettet står ikke til fots i SARO"));return;}
   // The field camera, from the lab, as the orb test collects it.
   if(!M->FieldCamera->bHave){M->Player->Place(17.25,-1.9,0);M->Inter->UseId(TEXT("fieldCamera"));}
   if(!M->FieldCamera->bHave){Finish(M,TEXT("feltkameraet kunne ikke hentes i laben"));return;}
   UE_LOG(LogTemp,Display,TEXT("S47 Mission Alderete: start, %s, night %d %.2f h"),S47FarmHouseV2::Has()?TEXT("V2"):TEXT("v1 bakkeplan"),FS47FreeformSession::NightOf(M->Freeform->Clock()),FMath::Fmod(M->Freeform->Clock(),86400.)/3600.);
   InRoom(M);Plan();S.Stage=2;S.Index=0;S.StepAt=Now;return;
  }
  if(M->Mode!=US47Main::EMode::Play)return;
  if(M->UI&&M->UI->Modal())M->UI->Close(true);
  if(FS47FarmScares* F=Far(M)){F->TestHold(!S.bScares);F->TestQuick(S.bScares);} // FARM-HORROR-20261116
  if(S.Index>=S.Steps.Num()){Finish(M,FString());return;}
  const FStep& St=S.Steps[S.Index];const double Since=Now-S.StepAt;
  if(St.Run(M,Since)){UE_LOG(LogTemp,Display,TEXT("S47 Mission Alderete: step %s done (%.1f s)"),*St.Name,Since);++S.Index;S.StepAt=Now;return;}
  if(Since>St.Limit){Check(M,false,FString::Printf(TEXT("trinnet '%s' nådde ikke målet på %.0f s"),*St.Name,St.Limit));++S.Index;S.StepAt=Now;}
 }
}
