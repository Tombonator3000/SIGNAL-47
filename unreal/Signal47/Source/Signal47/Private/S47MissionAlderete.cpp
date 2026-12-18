// MISSION-ALDERETE-20261115: «Signalet ved Alderete» (S47MissionAlderete.h).
#include "S47MissionAlderete.h"
#include "S47DevWaves.h"
#include "S47MessageQueue.h"
#include "S47PhotoOwn.h"
#include "S47Arroyo.h"
#include "S47Main.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47FreeformObservation.h"
#include "S47CountyMap.h"
#include "S47FarmBuildings.h"
#include "S47FarmHouse.h"
#include "S47FarmHouseV2.h"
#include "S47Places.h"
#include "S47OpenLand.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47Walker.h"
#include "S47UI.h"
#include "S47Audio.h"
#include "S47WebAudio.h"
#include "S47CB.h"
#include "S47Inter.h"
#include "S47FieldCamera.h"
#include "S47Album.h"
#include "S47Night.h"
#include "S47Flashlight.h"
#include "S47StrangeLight.h"
#include "S47Dossier.h"
#include "S47FarmScares.h"
#include "S47MissionMine.h"
#include "S47MissionTank.h"
#include "S47MissionFeed.h"
#include "S47MissionRock.h"
#include "S47FieldRadio.h"
#include "S47Predecessor.h"
#include "S47FirstOut.h"
#include "S47Happenings.h"
#include "S47EncounterSound.h"
#include "S47Drive.h"
#include "S47WebAudio.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "S47TextFix.h"
#include "Engine/Level.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Mission,Log,All);

namespace S47MAld
{
 inline bool QuietAld(const US47Main* M) { return S47UiQuiet::Enabled() && M && M->IsFreeform() && !M->Midnight && !FS47DevWaves::On(M); }
 const FString Saro(TEXT("saro"));
 // Road-local anchors (S47EventPlaces: the SARO building, the Alderete place and its house).
 const FVector2D SaroRoad(31,-281),HouseRoad(98,220.5),YardRoad(98,212);
 // The barn's series: a glimmer first, then the light in threes, again up to twice while no usable photograph is made.
 constexpr double Forewarn=2.5,SeriesLen=12,BlinkOn=1.3,BlinkGap=2.5;
 constexpr int32 SeriesMax=3;
 constexpr double HouseSeconds=14,ShortHouse=4;
 double NightHour(double Clock){const double H=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;return H<12?H+24:H;}
 constexpr double OpensFrom=19.75,DaleAfter=9; // LOOP-R3A-20261116: the mission opens no earlier than 19:45; Dale 9 s after the log's 8 s toast
 bool IsNight(double Clock){const double H=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;return H>=19||H<6;}
 FVector Barn(double X,double Y,double H){return S47FarmBuildings::BarnPoint(X,Y)+FVector(0,H,0);}
 FVector ToArea(const FVector& Road){return S47OpenLand::FromRoad(Saro,Road.X,Road.Z)+FVector(0,Road.Y,0);}
 FVector RoadFromArea(const FVector& AreaPt){double Rx=0,Rz=0;if(S47OpenLand::RoadOf(Saro,AreaPt.X,AreaPt.Z,Rx,Rz))return FVector(Rx,AreaPt.Y,Rz);return AreaPt;}

 struct FCountyFarm
 {
  TWeakObjectPtr<ULevel> Level;
  int32 Count=0;
  FIntVector Origin=FIntVector(0,0,0);
  TWeakObjectPtr<AActor> Barn,House;
  FVector BarnCenter=FVector::ZeroVector,HouseCenter=FVector::ZeroVector;
  double BarnFloorY=0,HouseFloorY=0,BarnYardHalf=5.5,BarnSideHalf=8.,HouseYardHalf=4.5;
  FVector2D YardDir=FVector2D(-1,1),SideDir=FVector2D(-1,-1);
  bool bReady=false;

  bool Bind(const US47Main* Main)
  {
   UWorld* World=Main&&Main->Web?Main->Web->GetWorld():nullptr;
   ULevel* Live=World&&S47CountyMap::IsCountyE(World)?World->PersistentLevel:nullptr;
   if(!Live){*this=FCountyFarm{};return false;}
   if(Level.Get()==Live&&Count==Live->Actors.Num()&&Origin==World->OriginLocation&&(!bReady||(Barn.IsValid()&&House.IsValid())))return bReady;
   *this=FCountyFarm{};
   Level=Live;Count=Live->Actors.Num();Origin=World->OriginLocation;
   for(AActor* A:Live->Actors)
   {
    if(!IsValid(A))continue;
    if(A->ActorHasTag(TEXT("S47County.Farm.Barn"))&&(!Barn.IsValid()||A->IsA<AStaticMeshActor>()))Barn=A;
    if(A->ActorHasTag(TEXT("S47County.Farm.House"))&&(!House.IsValid()||A->IsA<AStaticMeshActor>()))House=A;
   }
   AActor* B=Barn.Get();AActor* H=House.Get();
   if(!B||!H||B->IsHidden()||H->IsHidden())return false;
   const FBox BBox=B->GetComponentsBoundingBox(true),HBox=H->GetComponentsBoundingBox(true);
   if(!BBox.IsValid||!HBox.IsValid)return false;
   BarnCenter=S47Three::ToThree(BBox.GetCenter());HouseCenter=S47Three::ToThree(HBox.GetCenter());
   BarnFloorY=BBox.Min.Z/100.;HouseFloorY=HBox.Min.Z/100.;
   const FVector BExt=S47Three::ToThree(BBox.GetExtent()),HExt=S47Three::ToThree(HBox.GetExtent());
   FVector2D Dir(HouseCenter.X-BarnCenter.X,HouseCenter.Z-BarnCenter.Z);
   if(Dir.SizeSquared()<1.)Dir=FVector2D(-1,1);
   Dir.Normalize();
   YardDir=Dir;SideDir=FVector2D(-Dir.Y,Dir.X);
   BarnYardHalf=FMath::Abs(YardDir.X)*BExt.X+FMath::Abs(YardDir.Y)*BExt.Z;
   BarnSideHalf=FMath::Abs(SideDir.X)*BExt.X+FMath::Abs(SideDir.Y)*BExt.Z;
   HouseYardHalf=FMath::Abs(YardDir.X)*HExt.X+FMath::Abs(YardDir.Y)*HExt.Z;
   bReady=true;
   return true;
  }

  static const FCountyFarm* Of(const US47Main* Main)
  {
   static FCountyFarm Cached;
   return Cached.Bind(Main)?&Cached:nullptr;
  }
 };
 // MISSION-LIGHT-20261116 (Tom: «låven lyser hvitt som flomlys; fra sideåpningen er hele bildet utbrent»). The low rig's own tune is
 // for lights high over a town (2600 cd each, 75 m reach, a 2.6 m core, a 1.5 m wander): three of them a few metres off lit the barn
 // and the ground round it like day, and from the side opening the wander carried them out through the wall, unshadowed, onto the
 // planks in front of the lens. Here: a cold light in the barn, about a barn bulb's strength (36 cd; the bulb is 300 lm, ~24 cd),
 // reaching 7 m, every one shadowed so the wall keeps it inside, a small core and faint air so the bodycam's bleed stays small.
 const S47StrangeLook::FTune& BarnTune()
 {
  static const S47StrangeLook::FTune T=[]
  {
   S47StrangeLook::FTune X=S47StrangeLook::Tune(ES47StrangeKind::Low);
   X.CoreCm=110;X.Candela=36;X.RadiusM=7;X.Scatter=.5;X.SeeM=1500;X.LightM=300;X.MaxLights=4;X.ShadowBudget=4;X.ShadowM=120;
   X.CoreGlow=.5;X.HazeGlow=.02;X.DriftM=.2;
   X.Rays=1;X.Motes=14;X.Glint=.8; // NIAGARA-PASS-20261116: dust hanging in the cold light, a hard glint now and then; hardly a ray this close
   return X;
  }();
  return T;
 }
 const FLinearColor Cold(.64f,.79f,1.f); // cold blue, the strange lights' 1.6 at most between channels
 // «You leave the barn behind» only when the player has gone: this far from the barn, or in the truck.
 constexpr double LeftM=40;
 // FARM-HORROR-20261116: close by on any side, with a clear line to one of the barn's lights, for this long; the thought after HintAfter.
 constexpr double NearBarnM=38,NearBarnDwell=3,HintAfter=30,FarmHintAfter=60;
 // FIRSTHOUR-20261122: the truck's radio wakes within RadioM of the yard; the barn answers AnswerAfter seconds after; the hay door's figure
 // only while the player is farther than FigureM from the barn (the pasture fence is about 70 m off it)
 constexpr double RadioM=120,AnswerAfter=4,FigureM=45;
 // where it stands, in the barn's own metres (FS47Missions::FirstHourFigure: in the hay door's opening as the fence sees it)
 constexpr double FigureX=2.1,FigureY=-5.35,FigureH=4.1;
 // (review) the farm's wake does not set the radio off again within RadioQuiet seconds of the burst on it; the burst holds the opening
 // until BurstHoldUntil (a night hour), then the mission opens the old way; the var the burst's opening leaves (one string, asked each
 // frame by the radio's check on the first night)
 constexpr double RadioQuiet=20,BurstHoldUntil=22.5;
 const FString FromBurstVar(TEXT("fromBurst"));
 const TCHAR* VantageName(int32 W){return W==0?TEXT("the pasture fence"):W==1?TEXT("the side opening of the barn"):TEXT("close by the barn");}
 const TCHAR* WhereName(const FString& Where){return VantageName(Where==TEXT("side")?1:Where==TEXT("near")?2:0);}

 // The words, in one place: the self-test reads them all (S47Dossier::LintWords).
 namespace Say
 {
  const TCHAR* RowSignal=TEXT("Baca windmill: stand by it and listen for the pulses, or SARO logs them at 02:00 (no field credit)"); // LOOP-R3A-20261116: what to do there (45 m, 5 s; followup_mill) and when the log does it (LogFirstNight)
  const TCHAR* RowFarm=TEXT("Alderete place: the fix points at the farm. The house or the barn");
  const TCHAR* RowBarn=TEXT("Alderete barn: go up to it, or watch from the pasture fence or the side opening");
  // FARM-HORROR-20261116 (Tom, d76): a thought when the player stands at the barn and nothing comes, and one in the yard.
  const TCHAR* BarnHint=TEXT("From the pasture fence the barn would be in view. Or closer, at the side opening in its east wall.");
  const TCHAR* FarmHint=TEXT("The house first, maybe. Someone kept notes in that kitchen.");
  const TCHAR* RowBarnUp=TEXT("Alderete barn: the light is up. Photograph it with the barn in the frame");
  const TCHAR* RowReport=TEXT("SARO: hand in the Alderete field report");
  const TCHAR* RowRetry=TEXT("Alderete barn: SARO listens again tomorrow night");
  const TCHAR* MarkRetry=TEXT("barn: the next night's measurement"); // LOOP-R3C-20261116
  // MISSION-CIRCLE-20261116 (Tom, d76: «er det mer man skal gjøre ved vindmølla?»): it says the signal points on, where, and that the
  // windmill is done.
  const TCHAR* Mill=TEXT("Three short pulses at the windmill, then the same three again. The fix points on to the Alderete place, circled on your map. Nothing more to do at the windmill.");
  FString Log(const FString& At){return FString::Printf(TEXT("SARO LOG / %s: three short pulses, then the same three again. The fix points on to the Alderete place, circled on your map. Nothing more to do at the windmill."),*At);}
  FString Again(const FString& At){return FString::Printf(TEXT("SARO LOG / %s: the same three pulses again, toward the Alderete barn. Another chance at a photograph."),*At);}
  const TCHAR* Yard=TEXT("A faint blink at the barn, and a low voice under it. It comes from inside.");
  const TCHAR* Window=TEXT("A cold light slides across the window and is gone toward the barn.");
  const TCHAR* Steps=TEXT("Two heavy steps cross the roof over the kitchen.");
  const TCHAR* OneStep=TEXT("One heavy step on the roof. Then nothing.");
  const TCHAR* VoiceLine=TEXT("A low voice, out toward the barn. No words you can make out.");
  const TCHAR* BarnUp=TEXT("A glimmer at the barn. Then the light comes in threes. Keep the barn in the frame.");
  const TCHAR* BarnAgain=TEXT("The light comes again in threes.");
  const TCHAR* BarnDone=TEXT("The light in the barn is gone. Nothing follows you. You can go.");
  const TCHAR* Still=TEXT("Something in the barn goes still. The light is gone.");
  const TCHAR* Left=TEXT("You leave the barn behind. Whatever was there stays there.");
  const TCHAR* Dawn=TEXT("First light. Whatever was at the barn has gone with the dark.");
  const TCHAR* GoodFrame=TEXT("The barn's frame and the light are both on it.");
  const TCHAR* NoteLabel=TEXT("A note on the kitchen bench / read");
  const TCHAR* Note=TEXT("A strip of feed-store paper by the bread box, in pencil: Lights out 9:52. Back at 10:31 by themselves. Meter never moved. Times, and nothing else.");
  const TCHAR* PrintLabel=TEXT("A print in the dust by the barn wall / look closer");
  const TCHAR* Print=TEXT("A fresh print in the dust by the barn wall, pressed deep, no tread. The dust round it is undisturbed.");
  const TCHAR* MissWall=TEXT("a wall stands between the lens and the light");
  const TCHAR* MissFar=TEXT("too far off to make out");
  const TCHAR* MissFrame=TEXT("the barn is not in the frame");
  const TCHAR* MissDark=TEXT("the light was out at that moment");
  const TCHAR* MissSmall=TEXT("the barn is too small in the frame");
  // R9A-20261117 (paper-play critic 4: the dead cow's brand led nowhere): with the dead cow by the fence found (place_cow), one line ties
  // her to the place, as the Saucer Rock report's flagging ties the stake
  const TCHAR* CowLine=TEXT("Cattle: a dead cow with this place's brand lies by a fence out on the open land, a long way from the herd. Not reported missing.\n");
  FString Report(bool bFull,int32 Night,const FString& Follow,const FString& NoteText,const FString& PrintText,const FString& BarnText,const FString& Photo,const FString& Missed,bool bCow=false)
  {
   FString T=FString::Printf(TEXT("FIELD REPORT / ALDERETE PLACE / NIGHT %d\n%s\n"),Night,bFull?TEXT("STATUS: COMPLETE"):TEXT("STATUS: PROVISIONAL"));
   T+=FString::Printf(TEXT("Signal: three short pulses on the log, traced to the Baca windmill. %s\n"),*Follow);
   if(!NoteText.IsEmpty())T+=FString::Printf(TEXT("House: %s A witness trace of the power going out, not a cause.\n"),*NoteText);
   if(!PrintText.IsEmpty())T+=FString::Printf(TEXT("Barn wall: %s\n"),*PrintText);
   if(!BarnText.IsEmpty())T+=FString::Printf(TEXT("Barn: %s\n"),*BarnText);
   if(!Photo.IsEmpty())T+=FString::Printf(TEXT("Photograph: %s It shows where the light was seen, not what it was.\n"),*Photo);
   if(!Missed.IsEmpty())T+=FString::Printf(TEXT("Not on film: %s.\n"),*Missed);
   if(bCow)T+=CowLine;
   T+=bFull?TEXT("Filed with the original. The same case takes a later photograph without a second credit."):TEXT("Filed without a usable photograph. A new nightly measurement may give another chance at the barn.");
   return T;
  }
  const TCHAR* FiledFull=TEXT("Field report filed: Alderete place, complete, with the original photograph. Register the barn photograph at OPS to be paid.");
  const TCHAR* FiledFullOps=TEXT("Field report filed: Alderete place, complete, with the original photograph. File the barn photograph for pay at the OPS PC."); // PAY-AT-OPS-20261127
  const TCHAR* FiledFullBench=TEXT("Field report filed: Alderete place, complete, with the original photograph. The barn photograph is paid at the wet bench."); // PLAY-1126-11
  // LOOP-R1-20261116 (Tom: «gameplay loop er viktigst»): the mission opens with words, the log's follow-up says what the field pays.
  const TCHAR* Opens=TEXT("SARO LOG / Three short pulses off the main beam, toward the Baca windmill. A fix there would say where they point. Marked on your map.");
  const TCHAR* DaleOpens=TEXT("Something on the log out toward the Baca windmill. Three short ones. Go have a listen out there if you want it, there's pay in it.");
  constexpr int32 MillPay=15; // LOOP-R2A-20261116: 10 to 15
  FString NoCredit(){return FString::Printf(TEXT("No field credit. The windmill pays $%d."),MillPay);}
  FString ReportPaid(int32 Paid){return FString::Printf(TEXT("Dr. Ward's office pays $%d for the full field report, outside the field allowance."),Paid);}
  // The log's follow-up: on the night it opened not before 02:00 (so that staying home does not beat the drive), later nights from 21:00.
  constexpr double LogFirstNight=26,LogLater=21;
  double LogFrom(int32 Night,int32 OpenNight){return Night<=FMath::Max(1,OpenNight)?LogFirstNight:LogLater;}
  const TCHAR* FiledPart=TEXT("Field report filed as provisional. SARO listens again tomorrow night for another chance at the barn.");
  // LOOP-R6B-20261116 (sekvenstest 6, 7, 2): the camera's place when the player has none, the light seen from inside, and the close.
  const TCHAR* RowBarnNoCam=TEXT("Alderete barn: no camera on you. It is in the PHOTO LAB / ARCHIVE BENCH at SARO");
  const TCHAR* RowBarnUpNoCam=TEXT("Alderete barn: the light is up, and no camera. It is in the PHOTO LAB / ARCHIVE BENCH");
  const TCHAR* NoCam=TEXT("No camera on me. It's on the archive bench in the photo lab.");
  const TCHAR* Inside=TEXT("Seen from inside. The report wants a photograph from outside: the pasture fence or the side opening.");
  const TCHAR* Closed=TEXT("DR. WARD: File the Alderete place as it stands, provisional. Two nights of listening and nothing on film. It stays on the shelf.");
  // FIRSTHOUR-20261122: NOW's row while the burst's fix waits to be looked at (no place named: the circle is the place), and the log's
  // record of it (the mission's fix, Kind "log", as followup_log's)
  const TCHAR* RowFix=TEXT("Tonight's fix: the red circle on the field map");
  FString BurstFix(const FString& At){return FString::Printf(TEXT("SARO LOG / %s: three short pulses off the main beam, then the same three again. The fix is circled on your field map."),*At);}
  FString ClosedRecord(int32 Night){return FString::Printf(TEXT("FIELD REPORT / ALDERETE PLACE / NIGHT %d\nSTATUS: FILED PROVISIONAL\nTwo further nights of measurement gave no usable photograph of the barn. Closed on Dr. Ward's word as it stands."),Night);}
 }
}

// ---------------------------------------------------------------- the mission as data
const FS47MissionDef& FS47Missions::Def()
{
 static const FS47MissionDef D=[]
 {
  FS47MissionDef Out;Out.Id=TEXT("alderete");Out.Title=TEXT("The signal at the Alderete place");Out.FirstPhase=TEXT("signal");
  Out.Phases={
   {TEXT("signal"),S47MAld::Say::RowSignal,TEXT("mill"),TEXT("listen for a fix")},
   {TEXT("farm"),S47MAld::Say::RowFarm,TEXT("farm"),TEXT("the fix points here")},
   {TEXT("barn"),S47MAld::Say::RowBarn,TEXT("barn"),TEXT("barn: go close, or watch from the fence")},
   {TEXT("report"),S47MAld::Say::RowReport,TEXT("saro"),TEXT("hand in the report")},
   {TEXT("retry"),S47MAld::Say::RowRetry,TEXT("barn"),S47MAld::Say::MarkRetry}, // LOOP-R3C-20261116: the barn stays marked while it waits
   {TEXT("done"),FString(),FString(),FString()}};
  const auto Add=[&Out](const TCHAR* Id,TArray<FString> Phases,const TCHAR* Anchor,double Radius,double Leave,double Seconds,bool bDramatic,const TCHAR* Then)->FS47MissionScene&
  {FS47MissionScene S;S.Id=Id;S.Phases=MoveTemp(Phases);S.Anchor=Anchor;S.Radius=Radius;S.Leave=Leave;S.Seconds=Seconds;S.bDramatic=bDramatic;S.Then=Then;return Out.Scenes.Add_GetRef(MoveTemp(S));};
  // The second fix: at the windmill (field), or in SARO's log (none).
  Add(TEXT("followup_mill"),{TEXT("signal")},TEXT("mill"),45,140,5,false,TEXT("farm")).bOnce=true;
  Add(TEXT("followup_log"),{TEXT("signal")},TEXT("saro"),60,160,1,false,TEXT("farm")).bOnce=true;
  // The house: the note starts it (the gate); once in the mission, counted as soon as the window light has come.
  {FS47MissionScene& S=Add(TEXT("house"),{TEXT("farm"),TEXT("barn"),TEXT("report"),TEXT("retry"),TEXT("done")},TEXT("house"),9,30,S47MAld::HouseSeconds,true,TEXT("barn"));S.bOnce=true;S.bSeenOnStart=true;S.ThenFrom={TEXT("farm")};}
  // The yard: straight to the barn without the house.
  {FS47MissionScene& S=Add(TEXT("yard"),{TEXT("farm")},TEXT("barn"),38,90,6,false,TEXT("barn"));S.bOnce=true;S.NotWith={TEXT("house")};}
  // The barn's series, from a vantage with a clear line (the gate). Once a night; a load or leaving before its end gives it again.
  Add(TEXT("barn"),{TEXT("farm"),TEXT("barn")},TEXT("barn"),90,115,S47MAld::Forewarn+S47MAld::SeriesMax*S47MAld::SeriesLen,true,TEXT("report"));
  // After a provisional report: the next night's measurement, anywhere.
  Add(TEXT("remeasure"),{TEXT("retry")},TEXT(""),0,0,1,false,TEXT("barn"));
  // MISSION-PLACES-20261116 (Tom, d76): the windmill (the first bearing, followed up by the second fix) and the Alderete place are the
  // mission's: no random event is drawn there while it is open, nor the night it was followed up there (FS47EventPlaces, array_burst).
  Out.LastPhase=TEXT("done");
  Out.Places={{TEXT("windmill"),{TEXT("followup")}},
   {TEXT("farm"),{TEXT("house"),TEXT("yard"),TEXT("barn")}},{TEXT("oldhouse"),{TEXT("house"),TEXT("yard"),TEXT("barn")}},{TEXT("barn"),{TEXT("house"),TEXT("yard"),TEXT("barn")}}};
  return Out;
 }();
 return D;
}

// ---------------------------------------------------------------- the farm
bool FS47Missions::FarmReady(){return S47FarmBuildings::Available()&&S47FarmBuildings::Sites().Num()>0;}
bool FS47Missions::IsFarmReady() const
{
 if(M&&M->Web&&S47CountyMap::IsCountyE(M->Web->GetWorld()))return S47MAld::FCountyFarm::Of(M)!=nullptr;
 return FarmReady();
}
FVector FS47Missions::VantageRoad(int32 W) const
{
 if(const auto* CF=S47MAld::FCountyFarm::Of(M))
 {
  const FVector2D B(CF->BarnCenter.X,CF->BarnCenter.Z);
  const FVector2D P=W==1?B+CF->SideDir*(CF->BarnSideHalf+7.5):B+CF->YardDir*(CF->BarnYardHalf+34.);
  return S47MAld::RoadFromArea(FVector(P.X,CF->BarnFloorY,P.Y));
 }
 return Vantage(W);
}
FVector FS47Missions::LightRoad(int32 W,int32 I) const
{
 if(const auto* CF=S47MAld::FCountyFarm::Of(M))
 {
  const FVector2D B(CF->BarnCenter.X,CF->BarnCenter.Z);
  const double Step=(I-1)*.7;
  if(W==1){const FVector2D P=B+CF->SideDir*(CF->BarnSideHalf+.35)+CF->YardDir*Step;return S47MAld::RoadFromArea(FVector(P.X,CF->BarnFloorY+2.1,P.Y));}
  const FVector2D P=B+CF->YardDir*(CF->BarnYardHalf+.35)+CF->SideDir*Step;
  return S47MAld::RoadFromArea(FVector(P.X,CF->BarnFloorY+4.3,P.Y));
 }
 return Light(W,I);
}
FVector FS47Missions::KitchenRoad() const
{
 if(const auto* CF=S47MAld::FCountyFarm::Of(M))
 {
  const FVector2D H(CF->HouseCenter.X,CF->HouseCenter.Z);
  const FVector2D P=H-CF->YardDir*(CF->HouseYardHalf+1.5);
  return S47MAld::RoadFromArea(FVector(P.X,CF->HouseFloorY,P.Y));
 }
 return KitchenPoint();
}
FVector FS47Missions::NoteRoad() const
{
 if(const auto* CF=S47MAld::FCountyFarm::Of(M))
 {
  const FVector2D H(CF->HouseCenter.X,CF->HouseCenter.Z);
  const FVector2D P=H-CF->YardDir*(CF->HouseYardHalf+.7);
  return S47MAld::RoadFromArea(FVector(P.X,CF->HouseFloorY+.9,P.Y));
 }
 return NotePoint();
}
FVector FS47Missions::PrintRoad() const
{
 if(const auto* CF=S47MAld::FCountyFarm::Of(M))
 {
  const FVector2D B(CF->BarnCenter.X,CF->BarnCenter.Z);
  const FVector2D P=B+CF->SideDir*(CF->BarnSideHalf+.8);
  return S47MAld::RoadFromArea(FVector(P.X,CF->BarnFloorY+.012,P.Y));
 }
 return PrintPoint();
}
FVector FS47Missions::BarnRoadPos(double LocalX,double LocalY,double H) const
{
 if(const auto* CF=S47MAld::FCountyFarm::Of(M))
 {
  const FVector2D B(CF->BarnCenter.X,CF->BarnCenter.Z);
  const FVector2D P=B+CF->SideDir*LocalX+CF->YardDir*(-LocalY);
  return S47MAld::RoadFromArea(FVector(P.X,CF->BarnFloorY+H,P.Y));
 }
 return S47MAld::Barn(LocalX,LocalY,H);
}
FVector FS47Missions::Vantage(int32 W)
{
 if(W==0){const double X=81.2,Z=213.8;return FVector(X,S47RoadTerrain::SurfaceY(X,Z),Z);}
 const FVector2D P=S47FarmBuildings::LocalToRoad(S47FarmBuildings::Sites()[0],10.3,-.4);
 return FVector(P.X,S47RoadTerrain::SurfaceY(P.X,P.Y),P.Y);
}
FVector FS47Missions::Light(int32 W,int32 I)
{
 I=FMath::Clamp(I,0,2);
 // From the fence: low at the open hay door over the main door, with the gable's frame round it. From the side: inside, by the vent.
 static const double Fence[3][3]={{1.1,-6.3,4.4},{1.8,-6.7,4.9},{2.5,-6.3,4.5}};
 static const double Side[3][3]={{6.4,-.6,1.7},{6.9,-.2,2.0},{6.6,0.,1.5}};
 // FARM-HORROR-20261116: from the north, low at the rear hay door (barn.py hay2, x 1.25 to 2.35, 4.0 to 4.95 m up).
 static const double Rear[3][3]={{1.4,6.1,4.2},{1.8,6.5,4.6},{2.2,6.1,4.3}};
 const double (&P)[3]=W==1?Side[I]:W==2?Rear[I]:Fence[I];
 return S47MAld::Barn(P[0],P[1],P[2]);
}
FVector FS47Missions::KitchenPoint()
{
 if(S47FarmHouseV2::Has())return S47FarmHouseV2::Point(9.2,6.6,0);
 const FS47Places::FDef* K=FS47Places::Def(TEXT("kitchen"));
 return K?FVector(K->X-.6,S47FarmHouse::PadY(),K->Z+.8):FVector(S47MAld::HouseRoad.X,S47FarmHouse::PadY(),S47MAld::HouseRoad.Y);
}
FVector FS47Missions::NotePoint()
{
 // V2: on the bench along the kitchen's back wall (plan x 6.80 to 12, y 4.20 to 9), clear of D03. v1: beside the tally book's table.
 if(S47FarmHouseV2::Has())return S47FarmHouseV2::Point(9.6,8.45,.92);
 const FS47Places::FDef* K=FS47Places::Def(TEXT("kitchen"));
 return K?FVector(K->X+.38,S47FarmHouse::PadY()+.80,K->Z):FVector(S47MAld::HouseRoad.X,S47FarmHouse::PadY()+.8,S47MAld::HouseRoad.Y);
}
FVector FS47Missions::PrintPoint()
{
 const FVector2D P=S47FarmBuildings::LocalToRoad(S47FarmBuildings::Sites()[0],8.7,-3.2);
 return FVector(P.X,S47RoadTerrain::SurfaceY(P.X,P.Y)+.012,P.Y);
}

// ---------------------------------------------------------------- what is drawn
struct FS47Missions::FLook
{
 TWeakObjectPtr<AS47Web> Web;
 TWeakObjectPtr<UStaticMeshComponent> Note,Print;
 TWeakObjectPtr<UStaticMeshComponent> Film[4];
 FS47StrangeLights Rig;bool bRig=false;
 FS47StrangeSound Sound{ES47StrangeKind::Low};
 bool bFilm=false;
 double Time=0;
 TSharedPtr<uint8> Life=MakeShared<uint8>(0);
};

FS47Missions::FS47Missions(US47Main* Main):Look(MakeUnique<FLook>()),M(Main){Scares=MakeUnique<FS47FarmScares>(Main,this);Esperanza=MakeUnique<FS47MissionMine>(Main);Saucer=MakeUnique<FS47MissionRock>(Main);WaterTank=MakeUnique<FS47MissionTank>(Main);FeedStore=MakeUnique<FS47MissionFeed>(Main);Arroyo=MakeUnique<FS47MissionArroyo>(Main);Before=MakeUnique<FS47FirstOut>(Main);}
FS47Missions::~FS47Missions(){}

void FS47Missions::Begin(const S47J::FObj& Saved)
{
 St.Load(Saved,Def());bOn=true;bReportArmed=false;Miss.Empty();SeriesNo=0;Vantaged=-1;LastWait=-1;bReacted=bPhotoThisScene=bVoiced=bSwept=bToldWindow=false;bStepped[0]=bStepped[1]=false;
 for(double& S:Show)S=0;
 NearBarnFor=BarnHintFor=FarmHintFor=0;
 RadioNight=int32(St.Var(TEXT("radioNight")));AnswerT=-1;RadioAgo=1e9;bAnswerLit=bFigureOn=bFigureWant=bFigureTried=false; // FIRSTHOUR-20261122
 if(Scares)Scares->Begin(S47J::Obj(Saved,TEXT("farm")));
 if(Esperanza)Esperanza->Begin(S47J::Obj(Saved,TEXT("mine"))); // MISSION-ESPERANZA-20261116 (optional, absent: not opened)
 if(Saucer)Saucer->Begin(S47J::Obj(Saved,TEXT("rock"))); // MISSION-SAUCER-20261116 (optional, absent: not opened)
 if(WaterTank)WaterTank->Begin(S47J::Obj(Saved,TEXT("tank"))); // SCEN-WATERTANK-20261121 (optional, absent: not opened)
 if(FeedStore)FeedStore->Begin(S47J::Obj(Saved,TEXT("feed"))); // SCEN-FEEDSTORE-20261121 (optional, absent: not opened)
 if(Arroyo)Arroyo->Begin(S47J::Obj(Saved,TEXT("arroyo"))); // SCEN-ARROYO-20261121 (optional, absent: not opened)
 if(Before)Before->Begin(S47J::Obj(Saved,TEXT("firstOut"))); // LOOP-R6B-20261116 (optional, absent: nothing said yet)
}
void FS47Missions::Stop()
{
 bOn=false;St.Active.Empty();St.Pending.Empty();for(double& S:Show)S=0;
 if(Scares)Scares->Stop();
 if(Esperanza)Esperanza->Stop();
 if(Saucer)Saucer->Stop();
 if(WaterTank)WaterTank->Stop(); // SCEN-WATERTANK-20261121
 if(FeedStore)FeedStore->Stop(); // SCEN-FEEDSTORE-20261121
 if(Arroyo)Arroyo->Stop(); // SCEN-ARROYO-20261121
 if(!Look)return;
 if(IsEngineExitRequested()||!IsValid(M))return;
 if(Look->bRig)Look->Rig.Hide();Look->Sound.Stop();
 for(auto& F:Look->Film)if(F.IsValid())F->SetVisibility(false);
}
S47J::FObj FS47Missions::Save() const{auto O=St.Save();if(Scares)S47J::Set(O,TEXT("farm"),Scares->Save());if(Esperanza&&!Esperanza->State().Phase.IsEmpty())S47J::Set(O,TEXT("mine"),Esperanza->Save());if(Saucer&&(!Saucer->State().Phase.IsEmpty()||Saucer->State().Vars.Num()>0))S47J::Set(O,TEXT("rock"),Saucer->Save()); // LOOP-R6B: also the tool's word before it opens
 if(Before)if(const S47J::FObj F=Before->Save())S47J::Set(O,TEXT("firstOut"),F);
 if(WaterTank&&!WaterTank->State().Phase.IsEmpty())S47J::Set(O,TEXT("tank"),WaterTank->Save()); // SCEN-WATERTANK-20261121
 if(FeedStore&&!FeedStore->State().Phase.IsEmpty())S47J::Set(O,TEXT("feed"),FeedStore->Save()); // SCEN-FEEDSTORE-20261121
 if(Arroyo&&!Arroyo->State().Phase.IsEmpty())S47J::Set(O,TEXT("arroyo"),Arroyo->Save()); // SCEN-ARROYO-20261121
 return O;}

bool FS47Missions::RoadPos(FVector2D& Out) const
{
 if(!M||!M->Player||!M->Web)return false;double X=0,Z=0;
 if(!S47OpenLand::RoadOf(M->Web->Area(),M->Player->Pos.X,M->Player->Pos.Z,X,Z))return false;
 Out=FVector2D(X,Z);return true;
}
bool FS47Missions::AnchorAt(const FString& A,FVector2D& Out) const
{
 if(A==TEXT("saro")){Out=S47MAld::SaroRoad;return true;}
 if(const auto* CF=S47MAld::FCountyFarm::Of(M))
 {
  if(A==TEXT("house")){const FVector R=S47MAld::RoadFromArea(CF->HouseCenter);Out=FVector2D(R.X,R.Z);return true;}
  if(A==TEXT("farm")){const FVector R=S47MAld::RoadFromArea((CF->HouseCenter+CF->BarnCenter)*.5);Out=FVector2D(R.X,R.Z);return true;}
  if(A==TEXT("barn")){const FVector R=S47MAld::RoadFromArea(CF->BarnCenter);Out=FVector2D(R.X,R.Z);return true;}
 }
 if(A==TEXT("house")){Out=S47MAld::HouseRoad;return true;}
 if(A==TEXT("farm")){Out=S47MAld::YardRoad;return true;}
 if(A==TEXT("barn")){if(!FarmReady())return false;const FVector P=S47MAld::Barn(1.8,-5.5,0);Out=FVector2D(P.X,P.Z);return true;}
 if(A==TEXT("mill"))
 {
  double X=0,Z=0;
  if(M&&M->Freeform&&M->Freeform->Places&&M->Freeform->Places->Spot(TEXT("windmill"),X,Z)){Out=FVector2D(X,Z);return true;}
  if(const FS47Places::FDef* D=FS47Places::Def(TEXT("windmill"))){Out=FVector2D(D->X,D->Z);return true;}
 }
 return false;
}
bool FS47Missions::Near(const FString& A,double R) const
{
 FVector2D P,At;if(!RoadPos(P)||!AnchorAt(A,At))return false;
 // The farm's own anchors are on SARO's ground: from any other area they are not near.
 if((A==TEXT("house")||A==TEXT("barn")||A==TEXT("saro"))&&M->Web->Area()!=S47MAld::Saro)return false;
 return FVector2D::Distance(P,At)<=R;
}
bool FS47Missions::GoneFromBarn() const
{
 // A position that cannot be read is not gone: the line is for a player who walked off (or drove), never for one at the barn.
 FVector2D P,At;if(!M||!M->Web||!RoadPos(P)||!AnchorAt(TEXT("barn"),At))return false;
 return M->Web->Area()!=S47MAld::Saro||FVector2D::Distance(P,At)>S47MAld::LeftM;
}
bool FS47Missions::AtVantage(int32& OutWhich) const
{
 OutWhich=-1;FVector2D P;if(!IsFarmReady()||!RoadPos(P)||!M->Web||M->Web->Area()!=S47MAld::Saro)return false;
 for(int32 W=0;W<2;++W)
 {
  const FVector V=VantageRoad(W);if(FVector2D::Distance(P,FVector2D(V.X,V.Z))>2.6)continue;
  // A clear line from the eye to the middle light of that vantage's series.
  const FVector Eye=M->Player->EyeUE(),To=S47Three::ToUE(S47MAld::ToArea(LightRoad(W,1)));
  FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47MissionSight),true,M->Player.Get());
  const bool bHit=M->Web->GetWorld()&&M->Web->GetWorld()->LineTraceSingleByChannel(Hit,Eye,To,ECC_Visibility,Q);
  if(bHit&&Hit.Distance<FVector::Dist(Eye,To)-30)continue;
  OutWhich=W;return true;
 }
 return false;
}
bool FS47Missions::InSaroRoom() const
{
 return M&&M->Web&&M->Player&&M->Web->Area()==S47MAld::Saro&&M->Web->Rect(TEXT("room.bounds")).Contains(M->Player->Pos)&&!M->Player->OnRoof(); // (LADDERS-20261126: not on its roof)
}
FS47MissionFacts FS47Missions::Facts(bool bWithGate)
{
 FS47MissionFacts F;
 const double Clock=M->Freeform->Clock();F.Clock=Clock;F.Night=FS47FreeformSession::NightOf(Clock);F.bNight=S47MAld::IsNight(Clock);
 F.bDriving=M->World&&M->World->bDriving;
 // LOOP-R3A-20261116: not at 19:00 with the first shift's close and the YARD note, but from 19:45: one thing said at a time
 F.bOpen=IsFarmReady()&&!M->Freeform->InTutorial()&&F.bNight&&S47MAld::NightHour(Clock)>=S47MAld::OpensFrom;
 // FIRSTHOUR-20261122: on the first night it opens from the burst (OpenFromBurst), not at 19:45; if the burst never came (01:30), as before
 if(F.bOpen&&St.Phase.IsEmpty())F.bOpen=!HoldForBurst(F.Night);
 F.bBusy=(M->Freeform->Director&&M->Freeform->Director->OtherDramaticHere())||(Scares&&Scares->Busy()); // MISSION-WAIT-PLACE-20261117: not for an event elsewhere
 F.Near=[this](const FString& A,double R){return Near(A,R);};
 if(bWithGate)F.Gate=[this,Clock,Night=F.Night](const FS47MissionScene& Sc)->bool
 {
  if(Sc.Id==TEXT("followup_log"))return S47MAld::NightHour(Clock)>=S47MAld::Say::LogFrom(Night,int32(St.Var(TEXT("openNight"),Night)));
  if(Sc.Id==TEXT("house"))return St.Var(TEXT("noteUsed"))>0;
  if(Sc.Id==TEXT("yard")){FVector2D P,HouseAt=S47MAld::HouseRoad;AnchorAt(TEXT("house"),HouseAt);return RoadPos(P)&&FVector2D::Distance(P,HouseAt)>8;}
  if(Sc.Id==TEXT("barn")){int32 W=-1;return AtVantage(W)||NearBarnFor>=S47MAld::NearBarnDwell;}
  if(Sc.Id==TEXT("remeasure"))return Night>St.ReportNight&&S47MAld::NightHour(Clock)>=21;
  return true;
 };
 return F;
}
bool FS47Missions::HoldsSlot() const
{
 if(Scares&&Scares->HoldsSlot())return true;
 if(Esperanza&&Esperanza->HoldsSlot())return true; // MISSION-ESPERANZA-20261116
 if(Saucer&&Saucer->HoldsSlot())return true; // MISSION-SAUCER-20261116
 if(WaterTank&&WaterTank->HoldsSlot())return true; // SCEN-WATERTANK-20261121
 if(FeedStore&&FeedStore->HoldsSlot())return true; // SCEN-FEEDSTORE-20261121
 if(Arroyo&&Arroyo->HoldsSlot())return true; // SCEN-ARROYO-20261121
 if(!bOn||!M||!M->Freeform||St.Active.IsEmpty())return false;
 FS47MissionFacts F;F.bDriving=M->World&&M->World->bDriving;F.Near=[this](const FString& A,double R){return Near(A,R);};
 return S47Mission::HoldsSlot(Def(),St,F);
}
void FS47Missions::EndForRest()
{
 if(Scares)Scares->EndForRest();
 if(Esperanza)Esperanza->EndForRest();
 if(Saucer)Saucer->EndForRest();
 if(WaterTank)WaterTank->EndForRest(); // SCEN-WATERTANK-20261121
 if(FeedStore)FeedStore->EndForRest(); // SCEN-FEEDSTORE-20261121
 if(Arroyo)Arroyo->EndForRest(); // SCEN-ARROYO-20261121
 if(St.Active.IsEmpty()||!M||!M->Freeform)return;
 const FString Was=St.Active;S47Mission::End(Def(),St,false,FS47FreeformSession::NightOf(M->Freeform->Clock()));Ended(Was,false);
}

// ---------------------------------------------------------------- the step
void FS47Missions::Step(double Dt)
{
 if(!bOn||!M||!M->Freeform||!M->Freeform->Active()||!FMath::IsFinite(Dt)||Dt<0)return;
 Build();
 if(Before)Before->Step(Dt); // LOOP-R6B-20261116
 // LOOP-R6B-20261116 (sekvenstest 2): the retry nights spent, the barn is filed as it stands
 if(CloseProvisional(St,FS47FreeformSession::NightOf(M->Freeform->Clock())))CloseAsProvisional(FS47FreeformSession::NightOf(M->Freeform->Clock()));
 {int32 W=-1;NearBarnFor=St.Active.IsEmpty()&&NearBarnSight(W)?NearBarnFor+Dt:0;} // (a few seconds there, after any scene)
 const FString PhaseWas=St.Phase;const FS47MissionFacts F=Facts(true);
 FString Sc;const ES47MissionStep R=S47Mission::Step(Def(),St,F,Dt,Sc);
 if(PhaseWas.IsEmpty()&&!St.Phase.IsEmpty())
 {
  St.Vars.Add(TEXT("openNight"),F.Night);UE_LOG(LogS47Mission,Display,TEXT("S47 mission alderete: opens (night %d, %s)"),F.Night,*Clock(F.Clock));
  // LOOP-R1-20261116: it opens with words (the toast, Dale on the walkie when he is heard); NOW's row and the map's mark are the phase's
  Toast(S47MAld::Say::Opens,8);
  DaleOpensIn=S47MAld::DaleAfter; // LOOP-R3A-20261116: Dale after the log's toast, not over it
  // FIRSTHOUR-20261122 (review): on the first night this is the way back for a player out on foot at the burst's hour (HoldForBurst)
  if(F.Night==1)FS47Happenings::TellFirstHour(M,TEXT("mission_opens"),FS47Happenings::EFirstHow::Text);
 }
 if(DaleOpensIn>0&&(DaleOpensIn-=Dt)<=0)
 {
  DaleOpensIn=0;
  // DALEHINT-20261117: said, he has a word for the windmill when called from there (how to listen, never where it goes next)
  FVector2D Mill;
  const bool bSaid=M->FieldRadio&&M->FieldRadio->HearsDale()&&M->FieldRadio->Message(FString(TEXT("DALE: "))+S47MAld::Say::DaleOpens);
  if(bSaid&&AnchorAt(TEXT("mill"),Mill))FS47Predecessor::NoteAsk(M,FS47Predecessor::AskAt(M,TEXT("mill"),TEXT("windmill"),true,Mill.X,Mill.Y,45));
  if(bSaid&&FS47FreeformSession::NightOf(M->Freeform->Clock())==1)FS47Happenings::TellFirstHour(M,TEXT("mission_opens"),FS47Happenings::EFirstHow::Heard); // FIRSTHOUR-20261122 (review)
 }
 switch(R)
 {
 case ES47MissionStep::Started:Begun(Sc);break;
 case ES47MissionStep::Ended:Ended(Sc,true);break;
 case ES47MissionStep::Interrupted:
  if(Sc==TEXT("barn")&&!F.bNight)Toast(S47MAld::Say::Dawn);else if(Sc==TEXT("barn")&&!bPhotoThisScene&&(F.bDriving||GoneFromBarn())&&!S47MAld::QuietAld(M))Toast(S47MAld::Say::Left,5);
  Ended(Sc,false);break;
 case ES47MissionStep::Waiting:
  {const int32 Key=GetTypeHash(Sc);if(LastWait!=Key){LastWait=Key;UE_LOG(LogS47Mission,Display,TEXT("S47 mission alderete: %s waits: another dramatic event has the place (%s)"),*Sc,M->Freeform->Director?(S47TextFixOn()&&M->Freeform->Director->ActiveEvent().IsEmpty()?TEXT("another event"):*M->Freeform->Director->ActiveEvent()):TEXT("?"));}}
  break;
 default:break;
 }
 if(R!=ES47MissionStep::Waiting)LastWait=-1;
 if(!St.Active.IsEmpty())Scene(Dt);
 if(Scares){const FS47MissionScene* A=Def().Scene(St.Active);Scares->Step(Dt,(A&&A->bDramatic)||!St.Pending.IsEmpty()||AnswerT>=0);} // (FIRSTHOUR-20261122: held while the barn answers)
 Hint(Dt,F);
 FirstHourRadio(Dt); // FIRSTHOUR-20261122
 Report();
 if(Esperanza)Esperanza->Step(Dt,St.ReportLevel,St.ReportNight); // MISSION-ESPERANZA-20261116: opened by this report
 // MISSION-SAUCER-20261116: opened by the Esperanza report, never while this one or the mine is still open
 if(Saucer&&Esperanza)Saucer->Step(Dt,Esperanza->State().ReportLevel,Esperanza->State().ReportNight,OtherThanSaucerOpen(bOn?St.Phase:FString(),Esperanza->State().Phase));
 if(WaterTank)WaterTank->Step(Dt); // SCEN-WATERTANK-20261121: week three's, by its own nights
 if(FeedStore)FeedStore->Step(Dt); // SCEN-FEEDSTORE-20261121: weeks three and four's, by its own nights
 if(Arroyo)Arroyo->Step(Dt,Esperanza&&Esperanza->State().ReportLevel>0); // SCEN-ARROYO-20261121: week two's own, on the low one's nights
 if(St.Phase!=PhaseWas)
 {
  UE_LOG(LogS47Mission,Display,TEXT("S47 mission alderete: phase %s -> %s"),*PhaseWas,*St.Phase);M->RequestAutosave();
  if(St.Phase==TEXT("barn")&&St.Active.IsEmpty()&&M->FieldCamera&&!M->FieldCamera->bHave&&!M->Freeform->CameraLeftOut()&&M->UI)M->UI->Thought(S47MAld::Say::NoCam,6); // LOOP-R6B (sekvenstest 6)
 }
 Draw(Dt);
}
void FS47Missions::Begun(const FString& Sc)
{
 UE_LOG(LogS47Mission,Display,TEXT("S47 mission alderete: scene %s starts at %s"),*Sc,*Clock(M->Freeform->Clock()));
 bVoiced=bSwept=bToldWindow=bReacted=bPhotoThisScene=false;bStepped[0]=bStepped[1]=false;SeriesNo=0;Miss.Empty();
 if(Sc==TEXT("barn"))
 {
  int32 W=-1;if(!AtVantage(W))NearBarnSight(W);Vantaged=FMath::Max(0,W);if(!S47MAld::QuietAld(M))Toast(S47MAld::Say::BarnUp,6);
  if(M->FieldCamera&&!M->FieldCamera->bHave&&!M->Freeform->CameraLeftOut()&&M->UI)M->UI->Thought(S47MAld::Say::NoCam,6); // LOOP-R6B (sekvenstest 6)
  // FIRSTHOUR-20261122: on the first night, watched from the pasture fence, something small stands in the hay door (Scene keeps it to
  // a player more than FigureM off; only the enlarger finds it on the film)
  bFigureWant=FS47Happenings::FirstHourOn()&&FS47FreeformSession::NightOf(M->Freeform->Clock())==1&&Vantaged==0;bFigureTried=false;
 }
 if(Sc==TEXT("yard")){Voice(BarnRoadPos(1.8,-5,3.2),3.5);bVoiced=true;if(S47MAld::QuietAld(M)){if(M->UI)M->UI->ToastTagged(TEXT("A low voice from the barn."),5,TEXT("alderete.yard.sound"),FS47MessageQueue::EPurpose::ActionResult);}else Toast(S47MAld::Say::Yard,6);}
 if(Sc==TEXT("followup_mill")||Sc==TEXT("remeasure")||Sc==TEXT("followup_log"))if(M->Audio)
 {
  // The three short pulses, the same rhythm as the first bearing's take.
  Pulses(M->Audio.Get(),.4f); // (FIRSTHOUR-20261122: factored, the same pulses)
 }
 M->RequestAutosave();
}
void FS47Missions::Ended(const FString& Sc,bool bWhole)
{
 const double Now=M->Freeform->Clock();const int32 Night=FS47FreeformSession::NightOf(Now);
 UE_LOG(LogS47Mission,Display,TEXT("S47 mission alderete: scene %s %s at %s (phase %s)"),*Sc,bWhole?TEXT("ends"):TEXT("interrupted"),*Clock(Now),*St.Phase);
 if(Sc==TEXT("followup_mill")&&bWhole)
 {
  FS47MissionEvidence E;E.Id=TEXT("followup");E.Kind=TEXT("field");E.Night=Night;E.Clock=Now;E.Where=TEXT("windmill");St.Note(E);
  FString Pay; // LOOP-R1-20261116: the toast says what the windmill paid, or that the week's allowance is used up
  if(St.Var(TEXT("fieldPaid"))<=0)
  {
   St.Vars.Add(TEXT("fieldPaid"),1);FS47FreeformSession::EFieldPay Why=FS47FreeformSession::EFieldPay::Paid;
   const int32 Paid=M->Freeform->EarnFieldFor(S47MAld::Say::MillPay,TEXT("field follow-up"),TEXT("mission.alderete"),TEXT("followup"),&Why);
   Pay=TEXT(" ")+FS47FreeformSession::FieldPayLine(Paid,Why);
  }
  Toast(S47MAld::Say::Mill+Pay,8);Record(TEXT("alderete-followup"),FString::Printf(TEXT("Fix at the Baca windmill, %s, night %d: three short pulses, twice. They point on to the Alderete place; nothing more to do at the windmill. Measured in the field."),*Clock(Now),Night));
 }
 if(Sc==TEXT("followup_log")&&bWhole)
 {
  FS47MissionEvidence E;E.Id=TEXT("followup");E.Kind=TEXT("log");E.Night=Night;E.Clock=Now;E.Where=TEXT("saro");St.Note(E);
  Toast(S47MAld::Say::Log(Clock(Now))+TEXT(" ")+S47MAld::Say::NoCredit(),9);Record(TEXT("alderete-followup"),S47MAld::Say::Log(Clock(Now))+TEXT(" Logged at SARO; no field credit."));
 }
 if(Sc==TEXT("remeasure")&&bWhole)
 {
  FS47MissionEvidence E;E.Id=FString::Printf(TEXT("remeasure.n%d"),Night);E.Kind=TEXT("log");E.Night=Night;E.Clock=Now;E.Where=TEXT("saro");St.Note(E);
  St.Vars.Add(TEXT("retries"),St.Var(TEXT("retries"))+1);St.Vars.Add(TEXT("remeasureNight"),Night); // LOOP-R6B-20261116: the retry nights, counted
  Toast(S47MAld::Say::Again(Clock(Now)),8);Record(FString::Printf(TEXT("alderete-remeasure.n%d"),Night),S47MAld::Say::Again(Clock(Now)));
 }
 if(Sc==TEXT("house"))Observe(FString::Printf(TEXT("alderete.house.n%d"),Night),TEXT("the house on the Alderete place"),true,FString());
 if(Sc==TEXT("barn"))
 {
  if(bWhole&&!bReacted&&!S47MAld::QuietAld(M))Toast(S47MAld::Say::BarnDone,6);
  const FS47MissionEvidence* P=St.Find(TEXT("photo"));
  if(bWhole||bPhotoThisScene)Observe(FString::Printf(TEXT("alderete.barn.n%d"),Night),TEXT("the Alderete barn"),false,P?P->PhotoId:FString());
  if(!bWhole&&bPhotoThisScene){St.Seen.Add(TEXT("barn"),Night);if(St.Phase==TEXT("farm")||St.Phase==TEXT("barn"))St.Phase=TEXT("report");}
  Vantaged=-1;
 }
 for(double& S:Show)S=0;SeriesNo=0;M->RequestAutosave();
 bFigureWant=false;FirstHourFigure(false);bFigureTried=false; // FIRSTHOUR-20261122
}
void FS47Missions::Scene(double Dt)
{
 const double T=St.ActiveAge;const FString& Sc=St.Active;
 for(double& S:Show)S=0;
 if(Sc==TEXT("house"))
 {
  const bool bShort=St.Find(TEXT("photo"))!=nullptr; // the barn is documented: the note and one step, no window
  if(bShort)
  {
   if(!bStepped[0]&&T>=1.5){bStepped[0]=true;Sound(TEXT("roof"),KitchenRoad()+FVector(0,5.6,0));Toast(S47MAld::Say::OneStep,4);}
   if(T>=S47MAld::ShortHouse){S47Mission::End(Def(),St,true,FS47FreeformSession::NightOf(M->Freeform->Clock()));Ended(TEXT("house"),true);}
   return;
  }
  // The window: the light passes outside the kitchen's wall (.8 to 3.4 s), then goes off toward the barn and dims (to 5.4 s).
  if(T>=.8&&T<5.4){bSwept=true;Show[3]=T<3.4?1.:FMath::Clamp(1.-(T-3.4)/2.,0.,1.);}
  if(!bToldWindow&&T>=1){bToldWindow=true;Toast(S47MAld::Say::Window,5);}
  if(!bStepped[0]&&T>=6){bStepped[0]=true;Sound(TEXT("roof"),KitchenRoad()+FVector(.6,5.6,0));Toast(S47MAld::Say::Steps,5);}
  if(!bStepped[1]&&T>=7.1){bStepped[1]=true;Sound(TEXT("roof"),KitchenRoad()+FVector(-.7,5.6,.4));}
  if(!bVoiced&&T>=10){bVoiced=true;Voice(BarnRoadPos(1.8,-5,3.2),4);Toast(S47MAld::Say::VoiceLine,5);}
  return;
 }
 if(Sc==TEXT("yard"))
 {
  if(T<.6)Show[1]=.6*FMath::Sin(T/.6*UE_DOUBLE_PI);
  return;
 }
 if(Sc!=TEXT("barn"))return;
 // FIRSTHOUR-20261122: the hay door's figure while the player stays over FigureM from the barn; nearer, or once it has gone still, it is not
 // there (the road position from the world's own area: no string made each frame)
 if(bFigureWant)
 {
  double Px=0,Pz=0;const FVector BarnAt=BarnRoadPos(1.8,-5.5,0);
  const bool bFar=M->Player&&M->World&&S47OpenLand::RoadOf(M->World->Area,M->Player->Pos.X,M->Player->Pos.Z,Px,Pz)&&FVector2D::Distance(FVector2D(Px,Pz),FVector2D(BarnAt.X,BarnAt.Z))>S47MAld::FigureM;
  FirstHourFigure(!bReacted&&bFar);
 }
 if(bReacted)return;
 if(T<S47MAld::Forewarn){Show[0]=Show[1]=Show[2]=T<.9?.35*FMath::Sin(T/.9*UE_DOUBLE_PI):0.;return;}
 const int32 K=FMath::Min(S47MAld::SeriesMax-1,int32((T-S47MAld::Forewarn)/S47MAld::SeriesLen));const double U=T-S47MAld::Forewarn-K*S47MAld::SeriesLen;
 if(K+1!=SeriesNo){SeriesNo=K+1;if(K>0&&!S47MAld::QuietAld(M))Toast(S47MAld::Say::BarnAgain,4);UE_LOG(LogS47Mission,Display,TEXT("S47 mission alderete: series %d from %s"),SeriesNo,S47MAld::VantageName(Vantaged));if(K==0)FS47Happenings::WatchFirstHour(M,TEXT("barn_series"),S47Three::ToUE(S47MAld::ToArea(LightRoad(FMath::Max(0,Vantaged),1))),S47MAld::SeriesMax*S47MAld::SeriesLen);} // (review: seen once it is in the picture)
 // A usable photograph in a series: that one runs out and the light is gone.
 if(K>0&&bPhotoThisScene&&U<.05){S47Mission::End(Def(),St,true,FS47FreeformSession::NightOf(M->Freeform->Clock()));Ended(TEXT("barn"),true);return;}
 const double Last=2*S47MAld::BlinkGap+S47MAld::BlinkOn;
 for(int32 B=0;B<3;++B)if(U>=B*S47MAld::BlinkGap&&U<B*S47MAld::BlinkGap+S47MAld::BlinkOn){const double In=(U-B*S47MAld::BlinkGap)/S47MAld::BlinkOn;const double V=FMath::Clamp(FMath::Min(In*6,(1-In)*6),0.,1.);Show[0]=Show[1]=Show[2]=FMath::Max(.12,V);}
 if(U<Last&&Show[1]<.12)Show[0]=Show[1]=Show[2]=.12;
 if(U>=Last&&bPhotoThisScene){S47Mission::End(Def(),St,true,FS47FreeformSession::NightOf(M->Freeform->Clock()));Ended(TEXT("barn"),true);return;}
 // The flashlight close at the side opening: it goes still and dark. Nothing comes out; the way back stays open.
 if(Vantaged==1&&M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn)
 {
  FVector2D P;const FVector V=VantageRoad(1);
  if(RoadPos(P)&&FVector2D::Distance(P,FVector2D(V.X,V.Z))<3.5)
  {
   bReacted=true;for(double& S:Show)S=0;Sound(TEXT("barn"),BarnRoadPos(6.6,-.3,.4));if(!S47MAld::QuietAld(M))Toast(S47MAld::Say::Still,5);
   UE_LOG(LogS47Mission,Display,TEXT("S47 mission alderete: the lamp at the side opening: the barn goes still"));
   S47Mission::End(Def(),St,true,FS47FreeformSession::NightOf(M->Freeform->Clock()));Ended(TEXT("barn"),true);
  }
 }
}
double FS47Missions::LightShow() const{return FMath::Max(FMath::Max(Show[0],Show[1]),Show[2]);}

// ---------------------------------------------------------------- the report
void FS47Missions::Report()
{
 if(!InSaroRoom()){bReportArmed=true;return;} // MISSION-LOAD-20261116: coming back in files it; being loaded in does not
 if(!bReportArmed||!St.Active.IsEmpty())return;
 if(St.Phase!=TEXT("barn")&&St.Phase!=TEXT("report")&&St.Phase!=TEXT("retry"))return;
 const FS47MissionEvidence* P=St.Find(TEXT("photo"));
 const bool bOriginal=P&&PhotoUsable(P->PhotoId);
 const FS47MissionEvidence* Note=St.Find(TEXT("kitchen-note"));const FS47MissionEvidence* Print=St.Find(TEXT("print"));
 const bool bFarm=Note||Print||St.Has(TEXT("barn"))||St.Has(TEXT("house"))||St.Has(TEXT("yard"));
 const int32 Level=bOriginal?2:bFarm?1:0;
 // LOOP-R6B-20261116 (sekvenstest 1): a second provisional from "report" moves on (never stuck there), RetryNights spent closes it
 const int32 As=FileAs(St.Phase,Level,St.ReportLevel,int32(St.Var(TEXT("retries"))));
 if(As==0)return;
 const double Now=M->Freeform->Clock();const int32 Night=FS47FreeformSession::NightOf(Now);
 if(As==3){CloseAsProvisional(Night);return;}
 const FS47MissionEvidence* F=St.Find(TEXT("followup"));
 const FString Follow=!F?FString(TEXT("No fix on file.")):F->Kind==TEXT("field")?FString::Printf(TEXT("Fix measured in the field at the windmill, %s: three short pulses toward the Alderete place."),*Clock(F->Clock))
  :FString::Printf(TEXT("Fix in the SARO log, %s: three short pulses toward the Alderete place. No field credit."),*Clock(F->Clock));
 FString Barn;
 if(St.Has(TEXT("barn"))||P)Barn=FString::Printf(TEXT("light in threes at the barn, seen from %s."),P?S47MAld::WhereName(P->Where):TEXT("the yard"));
 const FString Photo=bOriginal?FString::Printf(TEXT("%s, %s, from %s, with the barn's frame in the picture."),*P->PhotoId,*Clock(P->Clock),S47MAld::WhereName(P->Where)):FString();
 const FString Text=S47MAld::Say::Report(Level==2,Night,Follow,Note?Note->Note:FString(),Print?Print->Note:FString(),Barn,Photo,Level==2?FString():St.Find(TEXT("miss"))?St.Find(TEXT("miss"))->Note:FString(),M->Freeform->HasFinding(TEXT("place_cow")));
 St.ReportLevel=Level;St.ReportNight=Night;
 if(As==2)
 {
  const bool bCredit=St.Credit(ClaimId());
  {const bool bNew=!M->Freeform->HasFinding(TEXT("alderete-report"));Record(TEXT("alderete-report"),Text);if(bNew)M->Freeform->MissionFiled(TEXT("The Alderete report"));} // FEEL-TIERS-20261117
  St.Phase=TEXT("done");Toast(S47PhotoOwn::PayAtOps()?S47MAld::Say::FiledFullOps:S47PhotoOwn::PayAtBench()?S47MAld::Say::FiledFullBench:S47MAld::Say::FiledFull,7);
  // LOOP-R2A-20261116: the full report pays once, outside the field allowance (saved as the mission's var "reportPaid")
  if(St.Var(TEXT("reportPaid"))<=0){St.Vars.Add(TEXT("reportPaid"),1);const int32 Paid=M->Freeform->EarnOutside(FS47FreeformSession::AldereteReportPay,TEXT("Alderete report"));Toast(S47MAld::Say::ReportPaid(Paid),6);}
  UE_LOG(LogS47Mission,Display,TEXT("S47 mission alderete: full report filed (photo %s, credited %s)"),*P->PhotoId,bCredit?TEXT("now"):TEXT("before"));
 }
 else
 {
  Record(TEXT("alderete-report-provisional"),Text);St.Phase=TEXT("retry");Toast(S47MAld::Say::FiledPart,7);
  UE_LOG(LogS47Mission,Display,TEXT("S47 mission alderete: provisional report filed, night %d"),Night);
 }
 FS47Happenings::TellFirstHour(M,TEXT("report"),FS47Happenings::EFirstHow::Seen); // FIRSTHOUR-20261122
 M->RequestAutosave();
}

// ---------------------------------------------------------------- photographs
bool FS47Missions::TagPhoto(const FS47AlbumShot& Shot,FString& OutClaim,FString& OutTitle,double& OutQuality)
{
 OutQuality=0;
 if(!bOn||St.Active!=TEXT("barn")||Vantaged<0||!M||!M->FieldCamera||!M->Web||!M->Web->GetWorld()||M->Web->Area()!=S47MAld::Saro||Shot.bUnavailable)return false;
 auto* Cam=M->FieldCamera.Get();
 const auto Missed=[&](const TCHAR* Why){Miss=Why;FS47MissionEvidence E;E.Id=TEXT("miss");E.Kind=TEXT("miss");E.Night=FS47FreeformSession::NightOf(M->Freeform->Clock());E.Clock=M->Freeform->Clock();E.PhotoId=Shot.Id;E.Note=FString::Printf(TEXT("a frame from %s: %s"),S47MAld::VantageName(Vantaged),Why);
  if(!St.Find(TEXT("miss")))St.Note(E);UE_LOG(LogS47Mission,Display,TEXT("S47 mission alderete: frame %s is no photograph of the barn: %s"),*Shot.Id,Why);
  if(S47MAld::QuietAld(M)&&M->UI){const TCHAR* Fix=Why==S47MAld::Say::MissFrame?TEXT("Include the barn."):Why==S47MAld::Say::MissDark?TEXT("The light was out."):Why==S47MAld::Say::MissSmall?TEXT("Move closer to the barn."):Why==S47MAld::Say::MissFar?TEXT("Too far from the barn."):TEXT("Clear the wall first.");M->UI->ToastTagged(Fix,3.5f,TEXT("alderete.photo.miss"),FS47MessageQueue::EPurpose::ActionResult);}
  return false;};
 if(LightShow()<.1)return Missed(S47MAld::Say::MissDark);
 int32 Seen=0;bool bFar=true;
 for(int32 I=0;I<3;++I)
 {
  if(Show[I]<.1)continue;
  const FVector At=S47MAld::ToArea(LightRoad(Vantaged,I));const auto P=Cam->Project(At);
  if(!P.bFront||P.U<.06||P.U>.94||P.V<.04||P.V>.96)continue;
  const FVector To=S47Three::ToUE(At);if(FVector::Dist(Cam->PhotoLoc,To)<12000)bFar=false;else continue;
  FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47MissionPhoto),true);if(M->Player)Q.AddIgnoredActor(M->Player.Get());
  if(M->Web->GetWorld()->LineTraceSingleByChannel(Hit,Cam->PhotoLoc,To,ECC_Visibility,Q)&&Hit.Distance<FVector::Dist(Cam->PhotoLoc,To)-30)continue;
  ++Seen;
 }
 if(Seen==0)
 {
  bool bAnyIn=false;for(int32 I=0;I<3;++I){const auto P=Cam->Project(S47MAld::ToArea(LightRoad(Vantaged,I)));bAnyIn|=P.bFront&&P.U>=.06&&P.U<=.94&&P.V>=.04&&P.V<=.96;}
  return Missed(!bAnyIn?S47MAld::Say::MissFrame:bFar?S47MAld::Say::MissFar:S47MAld::Say::MissWall);
 }
 // The barn's frame: the gable from the ground to the hay door's head from the fence, the vent from the side.
 FVector Lo,Hi;
 if(const auto* CF=S47MAld::FCountyFarm::Of(M))
 {
  const FVector2D B(CF->BarnCenter.X,CF->BarnCenter.Z);
  const FVector2D Wall=B+(Vantaged==1?CF->SideDir*(CF->BarnSideHalf+.2):CF->YardDir*(CF->BarnYardHalf+.2));
  Lo=S47MAld::RoadFromArea(FVector(Wall.X,CF->BarnFloorY,Wall.Y));
  Hi=S47MAld::RoadFromArea(FVector(Wall.X,CF->BarnFloorY+5.25,Wall.Y));
 }
 else
 {
  Lo=Vantaged==1?S47MAld::Barn(8,-.4,1.2):Vantaged==2?S47MAld::Barn(1.8,5.5,0):S47MAld::Barn(1.8,-5.5,0);
  Hi=Vantaged==1?S47MAld::Barn(8,-.4,2.4):Vantaged==2?S47MAld::Barn(1.8,5.5,5.25):S47MAld::Barn(1.8,-5.5,5.25);
 }
 const auto A=Cam->Project(S47MAld::ToArea(Lo)),B=Cam->Project(S47MAld::ToArea(Hi)),C=Cam->Project(S47MAld::ToArea((Lo+Hi)*.5));
 if(!A.bFront||!B.bFront||!C.bFront||C.U<.06||C.U>.94||C.V<.04||C.V>.96)return Missed(S47MAld::Say::MissFrame);
 const double Size=FMath::Clamp(FMath::Abs(A.V-B.V),0.,1.);
 if(Size<.025)return Missed(S47MAld::Say::MissSmall);
 OutClaim=ClaimId();OutTitle=TEXT("light at the Alderete barn");OutQuality=Size;Miss.Empty();
 UE_LOG(LogS47Mission,Display,TEXT("S47 mission alderete: frame %s shows the light (%d) with the barn, size %.3f, from %s"),*Shot.Id,Seen,Size,S47MAld::VantageName(Vantaged));
 return true;
}
void FS47Missions::Photographed(const FString& Claim,const FString& ShotId,double Quality)
{
 if(Claim!=ClaimId()||!M||!M->Freeform)return;
 const double Now=M->Freeform->Clock();const int32 Night=FS47FreeformSession::NightOf(Now);
 FS47MissionEvidence E;E.Id=TEXT("photo");E.Kind=TEXT("photo");E.Event=FString::Printf(TEXT("alderete.barn.n%d"),Night);E.PhotoId=ShotId;E.Night=Night;E.Clock=Now;E.Quality=FMath::Clamp(Quality,0.,1.);
 E.Where=Vantaged==1?TEXT("side"):Vantaged==2?TEXT("near"):TEXT("fence");
 const FS47MissionEvidence* Had=St.Find(TEXT("photo"));
 const bool bNew=KeepPhoto(St,E,Had&&PhotoUsable(Had->PhotoId)); // LOOP-R6B-20261116: a fogged or lost first photograph gives way
 if(St.Active==TEXT("barn")){bPhotoThisScene=true;}
 if(bNew){if(S47MAld::QuietAld(M)){if(M->UI)M->UI->ToastTagged(TEXT("Barn and light captured."),4.f,TEXT("alderete.photo.ok"),FS47MessageQueue::EPurpose::ActionResult);}else Toast(S47MAld::Say::GoodFrame,4);Observe(FString::Printf(TEXT("alderete.barn.n%d"),Night),TEXT("the Alderete barn"),false,ShotId);}
 if(bNew)FS47Happenings::TellFirstHour(M,TEXT("shutter"),FS47Happenings::EFirstHow::Heard); // FIRSTHOUR-20261122
 UE_LOG(LogS47Mission,Display,TEXT("S47 mission alderete: photograph %s registered %s (%s, size %.3f)"),*ShotId,bNew?TEXT("new"):TEXT("again: the first is kept"),*E.Where,Quality);
 M->RequestAutosave();
}

// ---------------------------------------------------------------- the player's things
bool FS47Missions::UseNote()
{
 if(!bOn||!M||!M->Freeform||St.Phase.IsEmpty()||St.Phase==TEXT("signal"))return false;
 FS47MissionEvidence E;E.Id=TEXT("kitchen-note");E.Kind=TEXT("note");E.Night=FS47FreeformSession::NightOf(M->Freeform->Clock());E.Clock=M->Freeform->Clock();E.Where=TEXT("kitchen");
 E.Note=TEXT("the time note on the kitchen bench (lights out 9:52, back 10:31, the meter never moved).");
 if(St.Note(E))Record(TEXT("alderete-note"),S47MAld::Say::Note);
 Toast(S47MAld::Say::Note,9);St.Vars.Add(TEXT("noteUsed"),1);M->RequestAutosave();
 UE_LOG(LogS47Mission,Display,TEXT("S47 mission alderete: the kitchen note read (house scene %s)"),St.Has(TEXT("house"))?TEXT("already seen"):TEXT("due"));
 return true;
}
bool FS47Missions::UsePrint()
{
 if(!bOn||!M||!M->Freeform||!St.Has(TEXT("barn")))return false;
 FS47MissionEvidence E;E.Id=TEXT("print");E.Kind=TEXT("trace");E.Night=FS47FreeformSession::NightOf(M->Freeform->Clock());E.Clock=M->Freeform->Clock();E.Where=TEXT("barn");
 E.Note=TEXT("a fresh print in the dust outside the east wall, pressed deep, no tread.");
 if(St.Note(E))Record(TEXT("alderete-print"),S47MAld::Say::Print);
 Toast(S47MAld::Say::Print,7);M->RequestAutosave();return true;
}
void FS47Missions::ResetForTest(const FString& Phase)
{
 St.Reset();if(Def().Phase(Phase))St.Phase=Phase;if(M&&M->Freeform)St.Vars.Add(TEXT("openNight"),FS47FreeformSession::NightOf(M->Freeform->Clock()));
 Miss.Empty();SeriesNo=0;Vantaged=-1;for(double& S:Show)S=0;
}

bool FS47Missions::NearBarnSight(int32& OutWhich) const
{
 // FARM-HORROR-20261116: close by on any side, outside the barn (inside is the farm's barn_in), with a clear line from the eye to the
 // middle light of the side, the front or the rear set.
 OutWhich=-1;FVector2D P,At;
 if(!IsFarmReady()||!RoadPos(P)||!M->Web||M->Web->Area()!=S47MAld::Saro||!AnchorAt(TEXT("barn"),At)||!M->Web->GetWorld())return false;
 if(const auto* CF=S47MAld::FCountyFarm::Of(M))
 {
  (void)CF;
  if(FVector2D::Distance(P,At)>S47MAld::NearBarnM)return false;
 }
 else
 {
  const FVector Mid=FS47FarmScares::BarnMid();
  if(FS47FarmScares::InBarn(P,.5)||FVector2D::Distance(P,FVector2D(Mid.X,Mid.Z))>S47MAld::NearBarnM)return false;
 }
 const FVector Eye=M->Player->EyeUE();
 for(const int32 W:{1,0,2})
 {
  const FVector To=S47Three::ToUE(S47MAld::ToArea(LightRoad(W,1)));
  FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47MissionNearBarn),true,M->Player.Get());
  if(M->Web->GetWorld()->LineTraceSingleByChannel(Hit,Eye,To,ECC_Visibility,Q)&&Hit.Distance<FVector::Dist(Eye,To)-30)continue;
  OutWhich=W;return true;
 }
 return false;
}
void FS47Missions::Hint(double Dt,const FS47MissionFacts& F)
{
 // FARM-HORROR-20261116 (Tom, d76): standing at the barn about half a minute with nothing coming (no light tonight yet, nothing under
 // way), a thought toward the two places it is best watched from; once a night. And in the yard a minute without the house: the note.
 FVector2D P,Barn;const bool bHere=RoadPos(P)&&M->Web&&M->Web->Area()==S47MAld::Saro&&AnchorAt(TEXT("barn"),Barn);
 const bool bQuiet=St.Active.IsEmpty()&&(!Scares||Scares->State().Active.IsEmpty())&&F.bNight&&!F.bDriving;
 const int32* SeenAt=St.Seen.Find(TEXT("barn"));
 const bool bBarnDue=(St.Phase==TEXT("barn")||St.Phase==TEXT("farm"))&&(!SeenAt||*SeenAt!=F.Night);
 BarnHintFor=bHere&&bQuiet&&bBarnDue&&FVector2D::Distance(P,Barn)<45?BarnHintFor+Dt:0;
 if(BarnHintFor>=S47MAld::HintAfter&&int32(St.Var(TEXT("hintNight")))!=F.Night)
 {
  St.Vars.Add(TEXT("hintNight"),F.Night);BarnHintFor=0;
  if(M->UI)M->UI->Thought(S47MAld::Say::BarnHint,6);
  UE_LOG(LogS47Mission,Display,TEXT("S47 mission alderete: the thought toward the fence (at the barn, nothing came)"));
 }
 const bool bFarmDue=St.Phase==TEXT("farm")&&!St.Find(TEXT("kitchen-note"))&&!St.Has(TEXT("yard"));
 FVector2D FarmAt=S47MAld::YardRoad;AnchorAt(TEXT("farm"),FarmAt);
 FarmHintFor=bHere&&bQuiet&&bFarmDue&&FVector2D::Distance(P,FarmAt)<30?FarmHintFor+Dt:0;
 if(FarmHintFor>=S47MAld::FarmHintAfter&&int32(St.Var(TEXT("farmHintNight")))!=F.Night)
 {
  St.Vars.Add(TEXT("farmHintNight"),F.Night);FarmHintFor=0;
  if(M->UI)M->UI->Thought(S47MAld::Say::FarmHint,6);
 }
}
void FS47Missions::BarnInside()
{
 if(!bOn||!M||!M->Freeform||(St.Phase!=TEXT("farm")&&St.Phase!=TEXT("barn")))return;
 const double Now=M->Freeform->Clock();const int32 Night=FS47FreeformSession::NightOf(Now);
 if(const int32* SeenAt=St.Seen.Find(TEXT("barn")))if(*SeenAt==Night)return;
 St.Seen.Add(TEXT("barn"),Night);St.Phase=TEXT("report");
 Toast(S47MAld::Say::Inside,7); // LOOP-R6B-20261116 (sekvenstest 7): why the report will be provisional
 Observe(FString::Printf(TEXT("alderete.barn.n%d"),Night),TEXT("inside the Alderete barn"),true,FString());
 UE_LOG(LogS47Mission,Display,TEXT("S47 mission alderete: the barn's light seen from inside at %s: phase report"),*Clock(Now));
 M->RequestAutosave();
}

TArray<TPair<FString,bool>> FS47Missions::Rows() const
{
 TArray<TPair<FString,bool>> Out;
 if(Esperanza)Out=Esperanza->Rows(); // MISSION-ESPERANZA-20261116 (only once this one's report is in, so never two at once in practice)
 if(Saucer)Out.Append(Saucer->Rows()); // MISSION-SAUCER-20261116 (opens only when the other two are closed)
 if(WaterTank)Out.Append(WaterTank->Rows()); // SCEN-WATERTANK-20261121 (week three)
 if(FeedStore)Out.Append(FeedStore->Rows()); // SCEN-FEEDSTORE-20261121 (weeks three and four)
 if(Arroyo)Out.Insert(Arroyo->Rows(),0); // SCEN-ARROYO-20261121: its night's row first (week two only)
 if(!bOn||St.Phase.IsEmpty())return Out;
 // LOOP-R6B-20261116 (sekvenstest 6): no camera on the player, the barn's row says where it is
 const bool bNoCam=M&&M->FieldCamera&&!M->FieldCamera->bHave&&M->Freeform&&!M->Freeform->CameraLeftOut();
 if(St.Active==TEXT("barn")){Out.Add({bNoCam?S47MAld::Say::RowBarnUpNoCam:S47MAld::Say::RowBarnUp,false});return Out;}
 if(St.Phase==TEXT("barn")&&bNoCam){Out.Add({S47MAld::Say::RowBarnNoCam,false});return Out;}
 // FIRSTHOUR-20261122: opened tonight from the burst, the place not looked at yet: the red circle is where to go, not a name
 if(St.Phase==TEXT("farm")&&FS47Happenings::FirstHourOn()&&M&&M->Freeform&&int32(St.Var(TEXT("fromBurst")))==FS47FreeformSession::NightOf(M->Freeform->Clock())&&!St.Has(TEXT("yard"))&&!St.Has(TEXT("house"))&&!St.Has(TEXT("barn"))&&!St.Find(TEXT("kitchen-note")))
 {Out.Add({S47MAld::Say::RowFix,false});return Out;}
 if(const FS47MissionPhase* P=Def().Phase(St.Phase))if(!P->Row.IsEmpty())Out.Add({P->Row,false});
 return Out;
}
bool FS47Missions::HandOverRow(const FString& Row,int32 Night,bool bDo,FString& OutTitle)
{
 OutTitle.Empty();
 if(Row.IsEmpty())return false;
 const auto Owns=[&Row](const TArray<TPair<FString,bool>>& Rows){return Rows.ContainsByPredicate([&Row](const TPair<FString,bool>& R){return !R.Value&&R.Key==Row;});};
 bool bDone=false;FString Who;
 if(Arroyo&&Owns(Arroyo->Rows())){bDone=Arroyo->HandOver(Night,bDo);Who=TEXT("arroyo");OutTitle=FS47Arroyo::Def().Title;}
 else if(Esperanza&&Owns(Esperanza->Rows())){bDone=Esperanza->HandOver(Night,bDo);Who=TEXT("mine");OutTitle=FS47MissionMine::Def().Title;}
 else if(Saucer&&Owns(Saucer->Rows())){bDone=Saucer->HandOver(Night,bDo);Who=TEXT("rock");OutTitle=FS47MissionRock::Def().Title;}
 else if(WaterTank&&Owns(WaterTank->Rows())){bDone=WaterTank->HandOver(Night,bDo);Who=TEXT("tank");OutTitle=FS47MissionTank::Def().Title;}
 else if(FeedStore&&Owns(FeedStore->Rows())){bDone=FeedStore->HandOver(Night,bDo);Who=TEXT("feed");OutTitle=FS47MissionFeed::Def().Title;}
 else if(bOn&&!St.Phase.IsEmpty()&&Owns(Rows())){bDone=!HoldsSlot()&&S47Mission::HandOver(St,Def(),Night,bDo);Who=TEXT("alderete");OutTitle=Def().Title;}
 if(Who.IsEmpty()){OutTitle.Empty();return false;}
 if(!bDo)return bDone;
 UE_LOG(LogS47Mission,Display,TEXT("S47 mission %s: %s to Dr. Ward's office on night %d (its row stood unvisited): %s"),*Who,bDone?TEXT("handed over"):TEXT("not handed over while under way"),Night,*Row);
 if(bDone&&M)M->RequestAutosave();
 return bDone;
}
FString FS47Missions::Gives() const
{
 // LOOP-R3A-20261116: the windmill pays MillPay from the week's field allowance (EarnFieldFor, not a first of its kind); the full report
 // pays AldereteReportPay outside it, once. Esperanza's row, when it is the first, says nothing here.
 if(Esperanza&&Esperanza->Rows().Num()>0)return FString();
 if(Saucer&&Saucer->Rows().Num()>0)return FString();
 if(WaterTank&&WaterTank->Rows().Num()>0)return WaterTank->Gives(); // SCEN-WATERTANK-20261121
 if(FeedStore&&FeedStore->Rows().Num()>0)return FeedStore->Gives(); // SCEN-FEEDSTORE-20261121
 if(Arroyo&&Arroyo->Rows().Num()>0)return Arroyo->State().Phase==TEXT("signal")||Arroyo->State().Phase==TEXT("watch")||Arroyo->State().Phase==TEXT("report")?FString::Printf(TEXT("$%d for the full report"),FS47Arroyo::ReportPay):FString(); // SCEN-ARROYO-20261121
 if(!bOn||St.Phase.IsEmpty()||St.Phase==TEXT("done")||St.Phase==TEXT("retry"))return FString();
 if(St.Phase==TEXT("signal"))return St.Var(TEXT("fieldPaid"))<=0?FString::Printf(TEXT("$%d field pay"),S47MAld::Say::MillPay):FString();
 return St.Var(TEXT("reportPaid"))<=0?FString::Printf(TEXT("$%d for the full report"),FS47FreeformSession::AldereteReportPay):FString();
}
bool FS47Missions::Mark(double& X,double& Z,FString& Text) const
{
 if(Arroyo&&(!bOn||EsperanzaMarks(St.Phase))&&Arroyo->Mark(X,Z,Text))return true; // SCEN-ARROYO-20261121: week two's own mark first
 if(Esperanza&&(!bOn||EsperanzaMarks(St.Phase))&&Esperanza->Mark(X,Z,Text))return true; // MISSION-ESPERANZA-20261116; LOOP-R3C: not over Alderete's retry
 if(Saucer&&(!bOn||EsperanzaMarks(St.Phase))&&Saucer->Mark(X,Z,Text))return true; // MISSION-SAUCER-20261116: the same rule (retry wins)
 if(WaterTank&&(!bOn||EsperanzaMarks(St.Phase))&&WaterTank->Mark(X,Z,Text))return true; // SCEN-WATERTANK-20261121: the same rule
 if(FeedStore&&(!bOn||EsperanzaMarks(St.Phase))&&FeedStore->Mark(X,Z,Text))return true; // SCEN-FEEDSTORE-20261121: the same rule
 if(!bOn||St.Phase.IsEmpty())return false;
 const FS47MissionPhase* P=Def().Phase(St.Phase);if(!P||P->Mark.IsEmpty())return false;
 FVector2D At;if(!AnchorAt(P->Mark,At))return false;
 X=At.X;Z=At.Y;Text=P->MarkText;return true;
}
bool FS47Missions::Followed(const FString& Target,double BearingClock) const
{
 if(!bOn||Target!=TEXT("windmill"))return false;
 const FS47MissionEvidence* F=St.Find(TEXT("followup"));
 return F&&(BearingClock<0||F->Clock<0||BearingClock<=F->Clock+1);
}
TArray<FString> FS47Missions::HeldPlaces(int32 Night) const
{
 TArray<FString> Out=bOn?S47Mission::HeldPlaces(Def(),St,Night):TArray<FString>();
 if(Esperanza)for(const FString& P:Esperanza->HeldPlaces(Night))Out.AddUnique(P); // MISSION-ESPERANZA-20261116
 if(Saucer)for(const FString& P:Saucer->HeldPlaces(Night))Out.AddUnique(P); // MISSION-SAUCER-20261116
 if(WaterTank)for(const FString& P:WaterTank->HeldPlaces(Night))Out.AddUnique(P); // SCEN-WATERTANK-20261121
 if(FeedStore)for(const FString& P:FeedStore->HeldPlaces(Night))Out.AddUnique(P); // SCEN-FEEDSTORE-20261121
 if(Arroyo)for(const FString& P:Arroyo->HeldPlaces(Night))Out.AddUnique(P); // SCEN-ARROYO-20261121
 return Out;
}
// ---------------------------------------------------------------- LOOP-R6B-20261116: the photograph, the report, the close
bool FS47Missions::KeepPhoto(FS47MissionState& S,const FS47MissionEvidence& E,bool bHadUsable)
{
 const FS47MissionEvidence* Had=S.Find(E.Id);
 if(Had&&!bHadUsable&&Had->PhotoId!=E.PhotoId)S.Evidence.RemoveAll([&E](const FS47MissionEvidence& X){return X.Id==E.Id;});
 return S.Note(E);
}
bool FS47Missions::PhotoUsable(const FString& ShotId) const
{
 if(ShotId.IsEmpty()||!M||!M->Night||!M->Night->Album||!M->Freeform)return false;
 const FS47AlbumShot* Shot=M->Night->Album->Shots().FindByPredicate([&ShotId](const FS47AlbumShot& X){return X.Id==ShotId;});
 return Shot&&!Shot->bUnavailable&&!Shot->Url.IsEmpty()&&!M->Freeform->PhotoFogged(Shot->Id);
}
int32 FS47Missions::FileAs(const FString& Phase,int32 Level,int32 Had,int32 Retries)
{
 if(Phase!=TEXT("barn")&&Phase!=TEXT("report")&&Phase!=TEXT("retry"))return 0;
 if(Level>=2&&Had<2)return 2;
 const int32 Provisional=Retries>=RetryNights?3:1;
 if(Level==1&&Had<1)return Provisional;
 if(Level==1&&Had==1&&Phase==TEXT("report"))return Provisional;
 return 0;
}
bool FS47Missions::CloseProvisional(const FS47MissionState& S,int32 Night)
{
 return S.ReportLevel==1&&S.Active.IsEmpty()&&(S.Phase==TEXT("retry")||S.Phase==TEXT("barn"))&&S.Var(TEXT("retries"))>=RetryNights&&Night>int32(S.Var(TEXT("remeasureNight")));
}
void FS47Missions::CloseAsProvisional(int32 Night)
{
 St.Phase=TEXT("done");St.ReportLevel=FMath::Max(1,St.ReportLevel);St.ReportNight=Night;St.Vars.Add(TEXT("closedProvisional"),Night);
 Record(TEXT("alderete-report-closed"),S47MAld::Say::ClosedRecord(Night));
 Toast(S47MAld::Say::Closed,8);
 UE_LOG(LogS47Mission,Display,TEXT("S47 mission alderete: closed as filed provisional, night %d (%d retry nights)"),Night,int32(St.Var(TEXT("retries"))));
 if(M)M->RequestAutosave();
}
bool FS47Missions::Circle(double& X,double& Z,double& R,FString& Label,bool& bChecked) const
{
 if(!bOn||(St.Phase!=TEXT("farm")&&St.Phase!=TEXT("barn")))return false;
 FVector2D Barn,House=S47MAld::HouseRoad;if(!AnchorAt(TEXT("barn"),Barn))return false;
 AnchorAt(TEXT("house"),House);
 // Round the house and the barn both, with room to spare: where to look, as a slip's circle is.
 const FVector2D Mid=(House+Barn)*.5;
 X=Mid.X;Z=Mid.Y;R=FMath::Max(70.,FVector2D::Distance(House,Barn)*.5+40.);
 const FS47MissionEvidence* F=St.Find(TEXT("followup"));
 Label=F&&F->Clock>=0?FString::Printf(TEXT("Fix, %s"),*Clock(F->Clock)):FString(TEXT("Fix"));
 bChecked=St.Phase==TEXT("barn")||St.Has(TEXT("house"))||St.Has(TEXT("yard"))||St.Find(TEXT("kitchen-note"))!=nullptr;
 return true;
}
FString FS47Missions::Status() const
{
 TArray<FString> Ev;for(const FS47MissionEvidence& E:St.Evidence)Ev.Add(E.Id+(E.PhotoId.IsEmpty()?FString():TEXT("=")+E.PhotoId));
 TArray<FString> Seen;for(const auto& P:St.Seen)Seen.Add(FString::Printf(TEXT("%s@%d"),*P.Key,P.Value));
 return FString::Printf(TEXT("phase=%s active=%s(%.1f) pending=%s series=%d vantage=%d report=%d seen=[%s] evidence=[%s] credited=%d"),*St.Phase,*St.Active,St.ActiveAge,*St.Pending,SeriesNo,Vantaged,St.ReportLevel,*FString::Join(Seen,TEXT(",")),*FString::Join(Ev,TEXT(",")),St.Credited.Num());
}

// ---------------------------------------------------------------- the world: words, records, sound, light
void FS47Missions::Toast(const FString& Text,double Secs) const{if(M&&M->UI)M->UI->Toast(Text,float(Secs));}
void FS47Missions::Record(const FString& Key,const FString& Text) const{if(M&&M->Freeform&&!M->Freeform->HasFinding(Key))M->Freeform->RecordEvidence(Key,Text);}
void FS47Missions::Observe(const FString& Id,const FString& Where,bool bHeard,const FString& PhotoId)
{
 if(!M||!M->Freeform||!M->Freeform->Director||!M->Player)return;
 FS47FreeformObservation O;O.Id=Id;O.Event=TEXT("alderete_signal");O.Place=Where;O.Day=M->Freeform->Day();O.Clock=M->Freeform->Clock();O.bHeard=bHeard;O.PhotoId=PhotoId;
 O.Bearing=FS47FreeformObservation::Direction(M->Player->Pos,S47MAld::ToArea(BarnRoadPos(1.8,-5.5,2)));
 M->Freeform->Director->RetainObservation(O);
}
FString FS47Missions::Clock(double At)
{
 const int32 S=int32(FMath::Fmod(FMath::Max(0.,At),86400.));int32 H=S/3600,Mi=(S/60)%60;
 if(Mi==47)Mi=48; // (never a clock that prints 47)
 return FString::Printf(TEXT("%02d:%02d"),H,Mi);
}
void FS47Missions::Sound(const FString& Kind,const FVector& Road) const
{
 if(!M||!M->Audio||!M->Web||M->Web->Area()!=S47MAld::Saro)return;
 FS47Sound O;O.At=S47MAld::ToArea(Road);
 if(Kind==TEXT("roof")){O.Gain=.75f;O.Lp=700;M->Audio->Sfx(TEXT("thudSoft"),O);FS47Sound S2=O;S2.Gain=.35f;S2.Lp=1100;S2.Rate=.8f;M->Audio->Sfx(TEXT("stepConcrete0"),S2);}
 else{O.Gain=.6f;O.Lp=500;M->Audio->Sfx(TEXT("thudSoft"),O);}
}
void FS47Missions::Voice(const FVector& Road,double Secs) const
{
 US47Audio* A=M?M->Audio.Get():nullptr;if(!A||!A->Ctx.IsValid()||!M->Web||M->Web->Area()!=S47MAld::Saro)return;
 const TSharedPtr<FS47AudioNode> Spk=A->Spatial(S47MAld::ToArea(Road),2.f);if(!Spk.IsValid())return;
 const TSharedRef<FS47AudioContext> Ctx=A->Ctx.ToSharedRef();
 FS47AudioContext::FBatch Batch(*Ctx);
 auto F=Ctx->CreateBiquadFilter();F->SetType(TEXT("lowpass"));F->Frequency.SetValue(1300.f);F->Connect(Spk);
 S47CB::FOverSound Over=S47CB::Recorded(false);TArray<TSharedPtr<FS47BufferSourceNode>> Sources;
 // The CB's recorded mumble where the build has it, its static voice of a short line where it has not; no words to make out.
 S47CB::Over(Ctx,F,Over,S47CB::StaticBed(A),Over.Voice.IsEmpty()?FString(TEXT("hold still now, hold still")):FString(),Secs,Ctx->CurrentTime()+.05,.55,Sources);
}
void FS47Missions::Build()
{
 if(!M||!IsValid(M->Web.Get())||!M->Web->IsLoaded()||!M->Inter||!IsFarmReady())return;
 if(Look->Web.Get()==M->Web.Get())return;
 AS47Web* W=M->Web.Get();Look->Web=W;Look->bFilm=false;
 const int32 Root=W->Handle(TEXT("ext.group"));if(Root<0)return;
 auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
 auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));auto* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 if(!Base||!Cube||!Sphere)return;
 const auto Make=[&](const TCHAR* Name,UStaticMesh* Mesh,const FVector& Road,const FVector& Size,uint32 Color,double Emit)->UStaticMeshComponent*
 {
  auto* C=NewObject<UStaticMeshComponent>(W,Name);C->SetupAttachment(W->GetRootComponent());C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);C->SetCastShadow(false);
  auto* Mat=UMaterialInstanceDynamic::Create(Base,W);Mat->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Color));Mat->SetScalarParameterValue(TEXT("Roughness"),.9f);Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);
  Mat->SetScalarParameterValue(TEXT("EmissivePower"),float(Emit));if(Emit>0)Mat->SetVectorParameterValue(TEXT("Emissive"),S47Three::Hex(Color));C->SetMaterial(0,Mat);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->RegisterComponent();C->SetWorldLocation(S47Three::ToUE(S47MAld::ToArea(Road)));C->SetWorldScale3D(FVector(Size.X,Size.Z,Size.Y));
  return C;
 };
 const TWeakPtr<uint8> Guard=Look->Life;
 const auto Usable=[&](UStaticMeshComponent* C,const TCHAR* Id,TFunction<FString()> Label,TFunction<void()> Use)
 {
  C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);
  const FS47Obj Obj=W->ObjAt(W->AdoptNode(C,Root,Id));if(!Obj)return;W->MarkUsable(Obj.I,Id);
  FS47Interactable It;It.Id=Id;It.Object=Obj;It.Range=2.4;It.Label=MoveTemp(Label);It.Use=MoveTemp(Use);It.Examine=It.Label;M->Inter->Add(It);
 };
 // Stand-ins: a paper card on the bench, and a dark patch in the dust outside the barn's east wall.
 if(auto* C=Make(TEXT("S47MissionAldereteNote"),Cube,NoteRoad(),FVector(.21,.006,.15),0xe8dfc6,0))
 {Look->Note=C;Usable(C,TEXT("ff:mission:alderete:note"),[this,Guard]{return Guard.IsValid()&&bOn&&!St.Phase.IsEmpty()&&St.Phase!=TEXT("signal")?FString(S47MAld::Say::NoteLabel):FString();},[this,Guard]{if(Guard.IsValid())UseNote();});}
 if(auto* C=Make(TEXT("S47MissionAlderetePrint"),Cube,PrintRoad(),FVector(.32,.01,.5),0x3a332b,0))
 {Look->Print=C;Usable(C,TEXT("ff:mission:alderete:print"),[this,Guard]{return Guard.IsValid()&&bOn&&St.Has(TEXT("barn"))?FString(S47MAld::Say::PrintLabel):FString();},[this,Guard]{if(Guard.IsValid())UsePrint();});}
 // The lights: S47StrangeLight's low rig where it is built (its glow, lit air and real ground light); the plain spheres are what the
 // film sees (Niagara does not reach the field camera's capture), and are what is seen without the rig.
 Look->bRig=Look->Rig.Build(W,4,ES47StrangeKind::Low,TEXT("S47MissionAldereteLight"),&S47MAld::BarnTune());
 for(int32 I=0;I<4;++I)if(auto* C=Make(*FString::Printf(TEXT("S47MissionAldereteFilm%d"),I),Sphere,FVector::ZeroVector,FVector(.28),0xdfe9ff,14)){C->SetVisibility(false);C->SetRenderInMainPass(!Look->bRig);C->SetRenderInDepthPass(false);Look->Film[I]=C;}
 Look->bFilm=true;
 const FVector NoteAt=NoteRoad();
 UE_LOG(LogS47Mission,Display,TEXT("S47 mission alderete: built on %s farm (note at road %.2f %.2f %.2f, lights %s)"),S47MAld::FCountyFarm::Of(M)?TEXT("Caliche_E"):S47FarmHouseV2::Has()?TEXT("the V2"):TEXT("the v1"),NoteAt.X,NoteAt.Y,NoteAt.Z,Look->bRig?TEXT("strange-light rig"):TEXT("plain spheres"));
}
void FS47Missions::Exposure(bool bExposing)
{
 if(!Look)return;
 for(auto& F:Look->Film)if(UStaticMeshComponent* C=F.Get())C->SetRenderInMainPass(bExposing||!Look->bRig);
}
void FS47Missions::Draw(double Dt)
{
 if(!Look||!Look->bFilm||!M->Player)return;
 const bool bHere=M->Web&&M->Web->Area()==S47MAld::Saro;
 if(UStaticMeshComponent* P=Look->Print.Get())P->SetVisibility(bHere&&St.Has(TEXT("barn")));
 if(UStaticMeshComponent* N=Look->Note.Get())N->SetVisibility(bHere);
 Look->Time+=Dt;
 // The window's light: past the kitchen's wall outside, then off toward the barn's hay door, high.
 // FARM-V2-WINDOWS-20261116: V2 has a real kitchen window over the bench with the note (WindowKitchen, back wall); the light goes past
 // it outside, 1.6 m out at the glass's height (seen through it from the bench and on the glass from outside), then up over the roof
 // and on to the barn, not through the house. It went along the east wall before, where V2 has no window.
 const FVector K=KitchenRoad();
 const double T=St.ActiveAge;
 FVector Sweep;
 if(!S47MAld::FCountyFarm::Of(M)&&S47FarmHouseV2::Has())
 {
  const FVector Over=S47FarmHouseV2::KitchenSweepOver();
  Sweep=T<3.4?S47FarmHouseV2::KitchenSweep((T-.8)/2.6):T<4.4?FMath::Lerp(S47FarmHouseV2::KitchenSweep(1),Over,T-3.4):FMath::Lerp(Over,LightRoad(0,1),FMath::Clamp(T-4.4,0.,1.));
 }
 else
 {
  const FVector Out=K+FVector(0,1.7,-3.2),Past=K+FVector(2.4,1.9,-3.2);
  Sweep=T<3.4?FMath::Lerp(Out,Past,FMath::Clamp((T-.8)/2.6,0.,1.)):FMath::Lerp(Past,LightRoad(0,1),FMath::Clamp((T-3.4)/2.,0.,1.));
 }
 const int32 Which=FMath::Max(0,Vantaged);
 TArray<FS47StrangeLights::FSlot> Slots;TArray<FVector> Ats;TArray<double> Shows;
 for(int32 I=0;I<4;++I)
 {
  FS47StrangeLights::FSlot S;S.Seed=7301+I*29;S.Show=bHere?Show[I]:0;S.Size=I==3?.55:.3;S.Color=S47MAld::Cold;
  S.At=S47MAld::ToArea(I==3?Sweep:St.Active==TEXT("yard")?LightRoad(0,1):LightRoad(Which,I));
  Slots.Add(S);if(S.Show>0){Ats.Add(S.At);Shows.Add(S.Show);}
  if(UStaticMeshComponent* C=Look->Film[I].Get())
  {
   C->SetVisibility(S.Show>.05);C->SetWorldLocation(S47Three::ToUE(S.At));C->SetWorldScale3D(FVector(FMath::Max(.05,S.Size*S.Show)));
  }
 }
 const bool bAny=bHere&&Ats.Num()>0;
 if(Look->bRig){if(bAny)Look->Rig.Frame(Slots,M->Player->EyeUE(),M->Player->ForwardUE(),Look->Time,M->Flow&&M->Flow->Graphics.Effects==0,M->Flow&&M->Flow->bCalmFlash);else Look->Rig.Hide();}
 Look->Sound.Frame(M,bAny,Ats,Shows,S47Three::ToThree(M->Player->EyeUE()),Dt,TOptional<FVector>(),4.);
}

// ---------------------------------------------------------------- FIRSTHOUR-20261122: the first night on one line (S47FirstDay.cpp)
const TCHAR* FS47Missions::FirstHourRow(){return S47MAld::Say::RowFix;}
void FS47Missions::Pulses(US47Audio* Audio,float After,const TSharedPtr<FS47AudioNode>& Dest)
{
 if(!Audio)return;
 for(int32 I=0;I<3;++I)Audio->Beep(1150.f,.07f,.05f,After+I*.32f,TEXT("square"),Dest);
 for(int32 I=0;I<3;++I)Audio->Beep(1150.f,.07f,.05f,After+1.5f+I*.32f,TEXT("square"),Dest);
}
bool FS47Missions::HoldForBurst(int32 Night) const
{
 // the first night's burst still to come (FS47Happenings::FirstBurstOwed: drawn, not come, before 01:30). (Review:) only until 22:30: the
 // burst waits for a player at the receiver or in the truck, and one out on foot would have had nothing from 22:00 to 01:30; from then
 // the mission opens the old way (its log and Dale's line), and a burst that comes later points at its own place, not at the barn.
 return Night==1&&FS47Happenings::FirstHourOn()&&M&&M->Freeform&&S47MAld::NightHour(M->Freeform->Clock())<S47MAld::BurstHoldUntil
  &&M->Freeform->Happenings&&M->Freeform->Happenings->FirstBurstOwed(1);
}
bool FS47Missions::OpenFromBurst(double At,bool bRadio)
{
 if(!bOn||!M||!M->Freeform||!St.Phase.IsEmpty()||!IsFarmReady()||!FMath::IsFinite(At))return false;
 const int32 Night=FS47FreeformSession::NightOf(At);
 St.Phase=TEXT("farm");St.Vars.Add(TEXT("openNight"),Night);St.Vars.Add(S47MAld::FromBurstVar,Night);
 if(bRadio)RadioAgo=0; // (review) its pulses came on the truck's radio just now
 // the burst is the fix: the farm's red circle «Fix, 22:07» (Circle), the windmill's slip followed up (Followed), the report's line
 FS47MissionEvidence E;E.Id=TEXT("followup");E.Kind=TEXT("log");E.Night=Night;E.Clock=At;E.Where=TEXT("saro");St.Note(E);
 Record(TEXT("alderete-followup"),S47MAld::Say::BurstFix(Clock(At))+TEXT(" Logged at SARO; no field credit."));
 UE_LOG(LogS47Mission,Display,TEXT("S47 mission alderete: opens from the burst at %s (night %d): phase farm"),*Clock(At),Night);
 M->RequestAutosave();
 return true;
}
bool FS47Missions::NearFarm(double Radius) const
{
 if(!M||!M->World)return false;
 const FS47DriveController* D=M->World->bDriving?M->World->CabDrive():nullptr;
 if(!D&&!M->Player)return false;
 const FVector P=D?D->Pos:M->Player->Pos;double X=0,Z=0;
 FVector2D FarmAt=S47MAld::YardRoad;AnchorAt(TEXT("farm"),FarmAt);
 return S47OpenLand::RoadOf(M->World->Area,P.X,P.Z,X,Z)&&FVector2D::Distance(FVector2D(X,Z),FarmAt)<=Radius;
}
void FS47Missions::FirstHourFigure(bool bShow)
{
 if(bShow==bFigureOn)return;
 FS47Happenings* H=M&&M->Freeform?M->Freeform->Happenings.Get():nullptr;
 if(!H){bFigureOn=false;return;}
 if(!bShow){H->FirstHourFigure(false);bFigureOn=false;return;}
 if(bFigureTried)return; // (review) not to be had this scene (no model in the build): not asked again every frame, said once
 // in the hay door over the main door, facing the pasture fence. (d177: at 1.8, half a metre in, the gable hid it: the fence looks in
 // about 63 degrees off square, from the west, so through the 1.5 m opening (barn.py hay, x 1.05 to 2.55, 4.2 to 5.25 m up, the wall's
 // face at -5.5) only x past about 2 is open at that depth; the frame measured it 0. Now on the sill line, 0.15 m in and toward the
 // east jamb, its whole width in the opening from the fence, its feet on the sill's height.)
 const FVector Foot=S47MAld::ToArea(BarnRoadPos(S47MAld::FigureX,S47MAld::FigureY,S47MAld::FigureH)),To=S47MAld::ToArea(VantageRoad(0))-Foot;
 bFigureOn=H->FirstHourFigure(true,Foot,FMath::Atan2(To.X,To.Z));
 bFigureTried=!bFigureOn;
 if(bFigureOn)UE_LOG(LogS47Mission,Display,TEXT("S47 mission alderete: something small in the hay door, watched from the fence"));
}
void FS47Missions::FirstHourRadio(double Dt)
{
 RadioAgo+=FMath::Max(0.,Dt);
 // The barn's answer under way: AnswerAfter seconds after the radio, three blinks in the hay door (the series' own timing), no scene.
 if(AnswerT>=0)
 {
  if(!St.Active.IsEmpty()){AnswerT=-1;return;} // a scene has the barn: it says the rest
  AnswerT+=FMath::Max(0.,Dt);const double U=AnswerT-S47MAld::AnswerAfter;
  for(double& S:Show)S=0;
  if(U<0)return;
  if(!bAnswerLit)
  {
   bAnswerLit=true;
   // the night's one FLARES hit, at the hint tier (FS47Sideband::MomentFor)
   if(M->FieldRadio)M->FieldRadio->Scare(int32(FS47EncounterSound::EScare::Swell),.7);
   // (review) seen with the hay door in the picture; else what reached the player is the hit
   const bool bSeen=FS47Happenings::FirstHourInView(M,S47Three::ToUE(S47MAld::ToArea(LightRoad(0,1))));
   FS47Happenings::TellFirstHour(M,TEXT("barn_answer"),bSeen?FS47Happenings::EFirstHow::Seen:FS47Happenings::EFirstHow::Heard);
   UE_LOG(LogS47Mission,Display,TEXT("S47 mission alderete: the barn answers the radio in threes%s"),bSeen?TEXT(""):TEXT(" (out of the picture: the hit heard)"));
  }
  for(int32 B=0;B<3;++B)if(U>=B*S47MAld::BlinkGap&&U<B*S47MAld::BlinkGap+S47MAld::BlinkOn){const double In=(U-B*S47MAld::BlinkGap)/S47MAld::BlinkOn;const double V=FMath::Clamp(FMath::Min(In*6,(1-In)*6),0.,1.);Show[0]=Show[1]=Show[2]=FMath::Max(.12,V);}
  if(U>=2*S47MAld::BlinkGap+S47MAld::BlinkOn){for(double& S:Show)S=0;AnswerT=-1;}
  return;
 }
 // By the farm the night the burst opened it, once: the set wakes by itself with the same three pulses, twice. (Review:) only that
 // night (night 1, "fromBurst"), in the dark after the burst: the farm phase lasts into the day and later nights, none of this then.
 if(!bOn||!M||!M->World||!M->Freeform||!St.Active.IsEmpty()||St.Phase!=TEXT("farm")||!FS47Happenings::FirstHourOn())return;
 const double Now=M->Freeform->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Now);
 if(Night!=1||RadioNight==Night||!S47MAld::IsNight(Now)||S47MAld::NightHour(Now)<FS47Happenings::FirstBurstFrom)return;
 if(int32(St.Var(S47MAld::FromBurstVar))!=Night||!NearFarm(S47MAld::RadioM))return;
 RadioNight=Night;St.Vars.Add(TEXT("radioNight"),Night);
 const TCHAR* Via=TEXT("by itself (no set at hand)");
 if(RadioAgo<S47MAld::RadioQuiet)
 {
  // (review) the burst's own pulses on the truck's radio a moment ago, by the farm already: the barn answers those, no second set of them
  Via=TEXT("to the burst's pulses on the truck's radio");
 }
 else if(M->World->bDriving)
 {
  S47M1::WakeCarRadio(M,7.);
  if(US47Audio* A=M->Audio.Get();A&&A->Ctx.IsValid())A->Ctx->SetTimeout(.3,[W=TWeakObjectPtr<US47Audio>(A)]
  {
   US47Audio* Au=W.Get();if(!Au)return;
   FS47Sound C;C.Dest=TEXT("radio");C.Gain=.3f;Au->Sfx(Au->Or(TEXT("radio_crackle_short"),TEXT("alienRadio")),C);
   Pulses(Au,.35f,Au->RadioIn());
  });
  FS47Happenings::TellFirstHour(M,TEXT("truck_radio"),FS47Happenings::EFirstHow::Heard);
  FS47Happenings::TellFirstHour(M,TEXT("radio_dial"),FS47Happenings::EFirstHow::Seen);
  Via=TEXT("to the truck's radio");
 }
 else if(M->FieldRadio&&M->FieldRadio->Owned()&&!M->FieldRadio->LeftOut())
 {
  // (review) on foot: the carried walkie opens by itself (channel 1's squelch on nobody, when it is on it) and the pulses come in it
  M->FieldRadio->EmptyHiss();
  Pulses(M->Audio.Get(),.35f);
  FS47Happenings::TellFirstHour(M,TEXT("walkie_pulses"),FS47Happenings::EFirstHow::Heard);
  Via=TEXT("to the walkie in hand");
 }
 AnswerT=0;bAnswerLit=false;
 UE_LOG(LogS47Mission,Display,TEXT("S47 mission alderete: by the farm at %s the barn will answer %s, the same three pulses"),*Clock(Now),Via);
 M->RequestAutosave();
}

// ---------------------------------------------------------------- self-test: the data and its words
bool FS47Missions::SelfTest(TArray<FString>& Lines)
{
 bool bAll=true;
 const auto Check=[&](bool b,const FString& What){bAll&=b;Lines.Add(FString::Printf(TEXT("%s S47MissionAlderete: %s"),b?TEXT("PASS"):TEXT("FAIL"),*What));};
 const FS47MissionDef& D=Def();
 bool bLinks=D.Phase(D.FirstPhase)!=nullptr;
 for(const FS47MissionScene& S:D.Scenes){for(const FString& P:S.Phases)bLinks&=D.Phase(P)!=nullptr;bLinks&=S.Then.IsEmpty()||D.Phase(S.Then)!=nullptr;for(const FString& P:S.ThenFrom)bLinks&=D.Phase(P)!=nullptr;}
 Check(bLinks,TEXT("every scene's phases and next phase are the mission's own"));
 {
  // MISSION-LIGHT-20261116: the barn's light is a light in a barn, not the low rig's floodlight over a town.
  const S47StrangeLook::FTune& T=S47MAld::BarnTune();const S47StrangeLook::FTune& Low=S47StrangeLook::Tune(ES47StrangeKind::Low);
  const double Lux1m=3*T.Candela*1.12; // all three at their breath's top, a plank a metre off
  Check(T.Candela>0&&T.Candela<=Low.Candela/40&&Lux1m<=150&&T.RadiusM<=8&&T.DriftM>=0&&T.DriftM<=.3&&T.ShadowBudget>=4&&T.CoreCm<=Low.CoreCm/2&&T.CoreGlow<=.6
   &&S47MAld::Cold.B>S47MAld::Cold.R*1.4f&&S47MAld::Cold.B<=S47MAld::Cold.R*1.6f,
   FString::Printf(TEXT("the barn's light: %.0f cd (low rig %.0f), %.0f m reach, %.1f m wander, every one shadowed, cold"),T.Candela,Low.Candela,T.RadiusM,T.DriftM));
  Check(S47MAld::LeftM>=35&&S47MAld::LeftM<=60&&D.Scene(TEXT("barn"))&&S47Mission::LeaveOf(*D.Scene(TEXT("barn")))>=S47MAld::LeftM,TEXT("«you leave the barn» only beyond about 40 m, and the series goes on until then"));
 }
 const FS47MissionScene* Barn=D.Scene(TEXT("barn"));const FS47MissionScene* House=D.Scene(TEXT("house"));
 // LOOP-R3C-20261116: a provisional report (retry) keeps the barn marked; the mine's mark only once Alderete has none of its own
 {
  const FS47MissionPhase* Retry=D.Phase(TEXT("retry"));bool bOwn=true;
  for(const FS47MissionPhase& Ph:D.Phases)bOwn&=EsperanzaMarks(Ph.Id)==Ph.Mark.IsEmpty();
  Check(Retry&&Retry->Mark==TEXT("barn")&&!Retry->MarkText.IsEmpty()&&!EsperanzaMarks(TEXT("retry"))&&!EsperanzaMarks(TEXT("report"))&&EsperanzaMarks(TEXT("done"))&&EsperanzaMarks(FString())&&bOwn,
   TEXT("while Alderete waits for its next measurement (retry) its barn mark wins over the mine's; the mine is marked only where Alderete has no mark"));
 }
 Check(Barn&&Barn->bDramatic&&Barn->bOncePerNight&&!Barn->bOnce&&Barn->Then==TEXT("report")&&House&&House->bOnce&&House->bSeenOnStart&&House->bDramatic,TEXT("the barn's series once a night and the house once, both on the Director's place"));
 // A whole night on the data: the log at SARO, the house, the barn without a photograph, the next night's measurement and a new series, never the house twice.
 {
  FS47MissionState S;FS47MissionFacts F;F.bOpen=F.bNight=true;F.Night=1;FString Where=TEXT("saro");bool bVantage=false;
  F.Near=[&Where](const FString& A,double){return A==Where;};
  F.Gate=[&](const FS47MissionScene& Sc){if(Sc.Id==TEXT("house"))return S.Var(TEXT("noteUsed"))>0;if(Sc.Id==TEXT("barn"))return bVantage;if(Sc.Id==TEXT("remeasure"))return F.Night>S.ReportNight;return true;};
  FString Sc;S47Mission::Step(D,S,F,.1,Sc);S47Mission::Step(D,S,F,.1,Sc);S47Mission::Step(D,S,F,2,Sc);
  bool b=S.Phase==TEXT("farm")&&S.Has(TEXT("followup_log"));
  Where=TEXT("house");S.Vars.Add(TEXT("noteUsed"),1);S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("house");S47Mission::Step(D,S,F,15,Sc);b&=S.Phase==TEXT("barn");
  Where=TEXT("barn");bVantage=true;S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("barn");S47Mission::Step(D,S,F,40,Sc);b&=S.Phase==TEXT("report")&&S.Seen.FindRef(TEXT("barn"))==1;
  S.Phase=TEXT("retry");S.ReportLevel=1;S.ReportNight=1;S47Mission::Step(D,S,F,.1,Sc);b&=S.Phase==TEXT("retry")&&S.Active.IsEmpty();
  F.Night=2;Where=TEXT("saro");S47Mission::Step(D,S,F,.1,Sc);S47Mission::Step(D,S,F,2,Sc);b&=S.Phase==TEXT("barn");
  Where=TEXT("house");S47Mission::Step(D,S,F,.1,Sc);b&=S.Active.IsEmpty();
  Where=TEXT("barn");S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("barn");
  Check(b,TEXT("a night on the data: log, house, barn without a photograph, the next night's measurement and a new series, no second house"));
 }
 // The words: none of Freeform's banned ones, no 47 in a clock.
 TArray<FString> Words={S47MAld::Say::RowSignal,S47MAld::Say::RowFarm,S47MAld::Say::RowBarn,S47MAld::Say::RowBarnUp,S47MAld::Say::RowReport,S47MAld::Say::RowRetry,S47MAld::Say::Mill,S47MAld::Say::Log(TEXT("23:05")),S47MAld::Say::Again(TEXT("21:30")),S47MAld::Say::Yard,S47MAld::Say::Window,S47MAld::Say::Steps,S47MAld::Say::OneStep,S47MAld::Say::VoiceLine,
  S47MAld::Say::BarnUp,S47MAld::Say::BarnAgain,S47MAld::Say::BarnDone,S47MAld::Say::Still,S47MAld::Say::Left,S47MAld::Say::Dawn,S47MAld::Say::GoodFrame,S47MAld::Say::NoteLabel,S47MAld::Say::Note,S47MAld::Say::PrintLabel,S47MAld::Say::Print,S47MAld::Say::MissWall,S47MAld::Say::MissFar,S47MAld::Say::MissFrame,S47MAld::Say::MissDark,S47MAld::Say::MissSmall,S47MAld::Say::FiledFull,S47MAld::Say::FiledFullOps,S47MAld::Say::FiledFullBench,S47MAld::Say::FiledPart,S47MAld::Say::Opens,S47MAld::Say::DaleOpens,S47MAld::Say::NoCredit(),
  S47MAld::Say::Report(true,1,TEXT("Fix measured in the field at the windmill, 22:10."),TEXT("the time note on the kitchen bench."),TEXT("a fresh print."),TEXT("light in threes at the barn."),TEXT("shot-3, 22:31, from the pasture fence."),FString()),
  S47MAld::Say::Report(false,2,TEXT("No fix on file."),FString(),FString(),FString(),FString(),TEXT("a frame from the pasture fence: a wall stands between the lens and the light")),D.Title,
  S47MAld::Say::Report(true,3,TEXT("Fix."),FString(),FString(),FString(),FString(),FString(),true)};
 {
  const FString With=S47MAld::Say::Report(true,3,TEXT("Fix."),FString(),FString(),FString(),FString(),FString(),true),Without=S47MAld::Say::Report(true,3,TEXT("Fix."),FString(),FString(),FString(),FString(),FString());
  Check(With.Contains(TEXT("dead cow with this place's brand"))&&!Without.Contains(TEXT("cow"))&&With.Replace(S47MAld::Say::CowLine,TEXT(""))==Without,TEXT("R9A 4: the Alderete report has the dead cow's brand once she is found by the fence, and only then"));
 }
 for(const FS47MissionPhase& P:D.Phases)Words.Add(P.MarkText);
 Words.Add(TEXT("Fix, 19:21"));Words.Add(TEXT("Day 1 slip, 15:59, followed up")); // MISSION-CIRCLE-20261116: the map's circles
 const FString Bad=S47Dossier::LintWords(Words);
 Check(Bad.IsEmpty(),Bad.IsEmpty()?FString(TEXT("every line the mission says passes S47Dossier::LintWords")):TEXT("words: ")+Bad);
 {
  const FString Bad2=S47Dossier::LintWords({S47MAld::Say::BarnHint,S47MAld::Say::FarmHint,S47MAld::VantageName(2)});
  Check(Bad2.IsEmpty(),TEXT("the thoughts at the barn and in the yard pass LintWords")+Bad2);
 }
 bAll&=FS47FarmScares::SelfTest(Lines); // FARM-HORROR-20261116
 // LOOP-R3A-20261116: 19:00 is the first shift's close (its toast) and the YARD note EveningGap after it; the mission from 19:45, Dale
 // after its toast; the windmill's row says what to do there and when the log does it
 {
  const double Close=FS47FreeformSession::FirstShiftEndHour,Yard=Close+FS47FreeformDirector::EveningGap/3600.;
  Check(S47MAld::OpensFrom>=19.75&&S47MAld::NightHour(19*3600.)<S47MAld::OpensFrom&&S47MAld::NightHour(19.75*3600.)>=S47MAld::OpensFrom&&S47MAld::NightHour(2*3600.)>=S47MAld::OpensFrom
   &&FS47FreeformDirector::EveningGap>=4&&Yard<S47MAld::OpensFrom&&S47MAld::DaleAfter>=8+1&&FString(S47MAld::Say::RowSignal).Contains(TEXT("stand by it"))&&FString(S47MAld::Say::RowSignal).Contains(TEXT("02:00"))
   &&FS47FreeformDirector::EveningLightsAt(19*3600.+60,0,21*3600.).Contains(TEXT("Watch before you drive out."))&&!FS47FreeformDirector::EveningLightsAt(19*3600.+60,0,21*3600.).Contains(TEXT("stay well back")),
   TEXT("LOOP-R3A: 19:00 first shift, then YARD seconds later, the mission's toast from 19:45 and Dale after it; never two at once"));
 }
 // LOOP-R1-20261116: staying at SARO the night it opens gives the follow-up at 02:00, not 23:00; later nights at 21:00
 Check(S47MAld::Say::LogFrom(1,1)==26&&S47MAld::Say::LogFrom(2,2)==26&&S47MAld::Say::LogFrom(2,1)==21&&S47MAld::NightHour(25*3600.)<S47MAld::Say::LogFrom(1,1)&&S47MAld::NightHour(26*3600.)>=S47MAld::Say::LogFrom(1,1)
  &&S47MAld::Say::NoCredit().Contains(FString::Printf(TEXT("$%d"),S47MAld::Say::MillPay))&&S47MAld::Say::MillPay==15&&S47MAld::Say::ReportPaid(FS47FreeformSession::AldereteReportPay).Contains(TEXT("$25"))&&S47Dossier::LintWords({S47MAld::Say::ReportPaid(25)}).IsEmpty()&&FString(S47MAld::Say::FiledFull).Contains(TEXT("Register the barn photograph at OPS")),
  TEXT("the SARO log's follow-up comes at 02:00 the night it opens (21:00 after), says the windmill pays and the log does not; the report says OPS pays the photograph"));
 Check(Clock(22*3600.+47*60.)==TEXT("22:48")&&Clock(26*3600.+5*60.)==TEXT("02:05"),TEXT("a clock never prints 47"));
 bAll&=FS47MissionMine::SelfTest(Lines); // MISSION-ESPERANZA-20261116
 bAll&=FS47MissionTank::SelfTest(Lines); // SCEN-WATERTANK-20261121
 bAll&=FS47MissionFeed::SelfTest(Lines); // SCEN-FEEDSTORE-20261121
 bAll&=FS47Arroyo::SelfTest(Lines); // SCEN-ARROYO-20261121
 // MISSION-SAUCER-20261116: one mission open at a time; the third's mark, like the second's, never over Alderete's retry
 Check(OtherThanSaucerOpen(TEXT("barn"),TEXT("done"))&&OtherThanSaucerOpen(TEXT("report"),TEXT("done"))&&OtherThanSaucerOpen(TEXT("done"),TEXT("watch"))&&!OtherThanSaucerOpen(TEXT("done"),TEXT("done"))&&!OtherThanSaucerOpen(FString(),FString())
  &&FS47MissionRock::Def().Phase(TEXT("signal"))&&!FS47MissionRock::Def().Phase(TEXT("signal"))->Mark.IsEmpty(),
  TEXT("MISSION-SAUCER: the third waits while Alderete's barn or report or the mine is open; never two open at once"));
 // LOOP-R6B-20261116 (sekvenstest 1): a fogged first photograph gives way to a new one, and that one files the full report from
 // "report"; a provisional from "report" always moves on; never an endless retry
 {
  FS47MissionState S;S.Phase=TEXT("barn");
  FS47MissionEvidence A;A.Id=TEXT("photo");A.Kind=TEXT("photo");A.PhotoId=TEXT("album3");A.Night=1;A.Clock=80000;A.Quality=.3;
  FS47MissionEvidence B=A;B.PhotoId=TEXT("album9");B.Night=2;B.Clock=170000;B.Quality=.4;
  bool b=KeepPhoto(S,A,false)&&S.Find(TEXT("photo"))->PhotoId==TEXT("album3");
  b&=!KeepPhoto(S,B,true)&&S.Find(TEXT("photo"))->PhotoId==TEXT("album3");          // a good first one is kept
  b&=KeepPhoto(S,B,false)&&S.Find(TEXT("photo"))->PhotoId==TEXT("album9")&&S.Find(TEXT("photo"))->Night==2&&S.Evidence.Num()==1; // a fogged one gives way
  b&=FileAs(TEXT("report"),2,1,1)==2&&FileAs(TEXT("barn"),2,1,0)==2&&FileAs(TEXT("retry"),2,1,0)==2&&FileAs(TEXT("done"),2,1,0)==0&&FileAs(TEXT("report"),2,2,0)==0;
  b&=FileAs(TEXT("report"),1,0,0)==1&&FileAs(TEXT("report"),1,1,0)==1&&FileAs(TEXT("barn"),1,1,1)==0&&FileAs(TEXT("retry"),1,1,1)==0&&FileAs(TEXT("report"),0,0,0)==0;
  Check(b,TEXT("LOOP-R6B 1: a fogged barn photograph gives way to a new one, which files the full report also from report; a second provisional moves on"));
  // the whole run on the data: provisional night 1, two retry nights without film, then closed as filed provisional
  FS47MissionState Q;FS47MissionFacts F;F.bOpen=F.bNight=true;F.Night=1;FString Where=TEXT("saro");
  F.Near=[&Where](const FString& A2,double){return A2==Where;};
  F.Gate=[&](const FS47MissionScene& Sc){if(Sc.Id==TEXT("barn"))return Where==TEXT("barn");if(Sc.Id==TEXT("remeasure"))return F.Night>Q.ReportNight;if(Sc.Id==TEXT("house"))return false;return true;};
  const FS47MissionDef& D2=Def();FString Sc;
  Q.Phase=TEXT("report");Q.Seen.Add(TEXT("barn"),1);
  int32 Closed=0,Filings=0;
  for(int32 Night=1;Night<=6&&Q.Phase!=TEXT("done");++Night)
  {
   F.Night=Night;
   if(CloseProvisional(Q,Night)){Q.Phase=TEXT("done");Closed=Night;break;}
   Where=TEXT("saro");
   if(Q.Phase==TEXT("retry")){S47Mission::Step(D2,Q,F,.1,Sc);if(!Q.Active.IsEmpty()){S47Mission::Step(D2,Q,F,2,Sc);Q.Vars.Add(TEXT("retries"),Q.Var(TEXT("retries"))+1);Q.Vars.Add(TEXT("remeasureNight"),Night);}}
   if(Q.Phase==TEXT("barn")){Where=TEXT("barn");S47Mission::Step(D2,Q,F,.1,Sc);S47Mission::Step(D2,Q,F,60,Sc);}
   const int32 As=FileAs(Q.Phase,1,Q.ReportLevel,int32(Q.Var(TEXT("retries"))));
   if(As==1){Q.ReportLevel=1;Q.ReportNight=Night;Q.Phase=TEXT("retry");++Filings;}
   if(As==3){Q.Phase=TEXT("done");Closed=Night;}
  }
  Check(Q.Phase==TEXT("done")&&Closed==3&&Filings==2&&Q.Var(TEXT("retries"))==RetryNights&&!OtherThanSaucerOpen(TEXT("retry"),FString()),
   FString::Printf(TEXT("LOOP-R6B 2: no endless retry: provisional, two retry nights without film, closed as filed provisional on night %d; retry never holds Saucer Rock back"),Closed));
  FS47MissionState C;C.Phase=TEXT("barn");C.ReportLevel=1;C.Vars.Add(TEXT("retries"),2);C.Vars.Add(TEXT("remeasureNight"),3);
  const bool bLeft=!CloseProvisional(C,3)&&CloseProvisional(C,4);C.Phase=TEXT("report");
  Check(bLeft&&!CloseProvisional(C,4)&&S47Dossier::LintWords({S47MAld::Say::Closed,S47MAld::Say::ClosedRecord(3),S47MAld::Say::Inside,S47MAld::Say::NoCam,S47MAld::Say::RowBarnNoCam,S47MAld::Say::RowBarnUpNoCam}).IsEmpty()
   &&FString(S47MAld::Say::RowBarnNoCam).Contains(TEXT("PHOTO LAB / ARCHIVE BENCH"))&&FString(S47MAld::Say::RowBarnUpNoCam).Contains(TEXT("PHOTO LAB / ARCHIVE BENCH")),
   TEXT("LOOP-R6B 2, 6, 7: a barn left alone after the second retry night closes the next night; the words (Ward's close, inside the barn, no camera) pass LintWords"));
 }
 bAll&=FS47FirstOut::SelfTest(Lines); // LOOP-R6B-20261116 (sekvenstest 9)
 bAll&=FS47MissionRock::SelfTest(Lines); // MISSION-SAUCER-20261116
 return bAll;
}
