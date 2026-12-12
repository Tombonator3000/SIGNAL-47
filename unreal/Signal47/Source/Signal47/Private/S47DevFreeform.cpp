#include "S47EyeAdapt.h"
#include "S47DevFreeform.h"
#include "S47NightPage.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "S47Aftermath.h"
#include "S47FieldSamples.h"
#include "S47Nosebleed.h"
#include "S47AlienAgenda.h"
#include "S47UfoTropes.h"
#include "S47Dossier.h"
#include "S47Geo.h"
#include "S47CalicheAccess.h"
#include "S47CaseFieldTests.h"
#include "S47DevEvents.h"
#include "S47Album.h"
#include "S47FieldCamera.h"
#include "S47Night.h"
#include "S47DevWaves.h"
#include "S47DoorVisit.h"
#include "S47CowTracks.h"
#include "S47EventPlaces.h"
#include "S47OpenLand.h"
#include "S47TownAnchors.h"
#include "S47AnchorActs.h"
#include "S47Atmos.h"
#include "S47RoadAnchors.h"
#include "S47TownDay.h"
#include "S47Omen.h"
#include "S47Soundscape.h"
#include "S47FarmHouse.h"
#include "S47FarmSite.h"
#include "S47FieldRadio.h"
#include "S47Keys.h"
#include "S47Flashlight.h"
#include "S47FloodProbe.h"
#include "S47Flow.h"
#include "S47Fatigue.h"
#include "S47Freeform.h"
#include "S47Tape.h"
#include "S47Story.h"
#include "S47FreeformAudioDesk.h"
#include "S47FreeformCases.h"
#include "S47FreeformDirector.h"
#include "S47FreeformWorld.h"
#include "S47Glimpses.h"
#include "S47Happenings.h"
#include "S47Hive.h"
#include "S47WeekCase.h"
#include "S47HighwayUfo.h"
#include "S47IndoorDread.h"
#include "S47DreadArray.h"
#include "S47SaroDisturbed.h"
#include "S47SaroMoved.h"
#include "S47Inter.h"
#include "S47Props.h"
#include "S47Main.h"
#include "S47Rhythm.h"
#include "S47Night.h"
#include "S47Openings.h"
#include "S47Places.h"
#include "S47DreadPrinter.h"
#include "S47Attention.h"
#include "S47Predecessor.h"
#include "S47PredecessorText.h"
#include "S47RadioTips.h"
#include "S47RoadTerrain.h"
#include "S47RoomLights.h"
#include "S47SkyVisitors.h"
#include "S47SmallHints.h"
#include "S47Taken.h"
#include "S47TakenWake.h"
#include "S47Theme.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47WeatherLive.h"
#include "S47Web.h"
#include "S47UfoPresentation.h"
#include "S47Three.h"
#include "S47World.h"
#include "S47Legs.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Text/STextBlock.h"
#include "S47TownMapDev.h"
#include "S47Town.h"
#include "S47TownLayer.h"
#include "S47FxLift.h"
#include "S47TextFix.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47DevFreeform,Log,All);

namespace
{
 // Hours as the night reckons them: 19 to 30 is seven in the evening to six in the morning.
 const TCHAR* const NoDevRun=TEXT("this needs a developer run, where nothing is saved. F10, Run the night, Go to a test run.");
 // The small hours: past the latest any night's bodies start (FS47NightRhythm::LatestHour), before six.
 constexpr double SmallFrom=3.2,SmallTo=5.5;
 constexpr double EveningFrom=21,EveningTo=24;
 FVector2D ControlRoom(){return FVector2D(0,-1.2);}
 FVector2D Yard(){return FVector2D(7,19);}
 const TCHAR* const PlaceIds[]={TEXT("cinema"),TEXT("feed"),TEXT("church"),TEXT("gas")};
 const TCHAR* const PlaceNames[]={TEXT("the Plaza cinema"),TEXT("the feed store"),TEXT("the church"),TEXT("the gas station")};
 const TCHAR* const TakerNames[3]={TEXT("small Roswell"),TEXT("crab"),TEXT("tall one")};
 // D45-20261110: where something is from where the player faces (Yaw as S47Walker turns: plus is to the left).
 const TCHAR* WhichWay(double Turn)
 {
  const double A=FMath::UnwindRadians(Turn);
  return FMath::Abs(A)<PI/4?TEXT("ahead of you"):FMath::Abs(A)>PI*.75?TEXT("behind you"):A>0?TEXT("off to your left"):TEXT("off to your right");
 }
 const TCHAR* const SpeedLabels[]={TEXT("x1"),TEXT("x5"),TEXT("x15"),TEXT("x30"),TEXT("x60")};
 const double SpeedValues[]={1,5,15,30,60};
 // PROOF-W4-20261125 (proof30 of 0.9.208: the tour stood in the farm yard at 00:30-02:00 and out on the open land at 03:18-04:36 every
 // night, Ward's letters or not; the third stretch came on night 22 in the farm yard and the next operator on day 23). A player who has
 // read her second letter ("If there is another, I will give the post to somebody else ... Stay in the building after dark if you can")
 // keeps the small hours in the building: with the next stretch the last, those two legs of the tour are the control room. Only F10's
 // natural run (stand=tour); its other legs (the street, the wheel) as before.
 TAutoConsoleVariable<int32> CVarS47NaturalHeedsWard(TEXT("s47.dev.NaturalHeedsWard"),1,TEXT("PROOF-W4-20261125: F10's natural tour, once the next stretch of lost time would be the last, spends the farm yard's and the open land's legs in the control room, as a player who read Dr. Ward's letter would. 0 = the tour as before, whatever she wrote."),ECVF_Default);
 int32 HeedLeg(bool bOn,int32 Leg,int32 Taken,int32 TooOften,bool bAssessOpen){return bOn&&bAssessOpen&&TooOften>0&&Taken+1>=TooOften&&(Leg==3||Leg==4)?0:Leg;}
 FString ClockText(double Clock)
 {
  const int32 S=int32(FMath::Fmod(FMath::Max(0.,Clock),86400.));
  return FString::Printf(TEXT("%02d:%02d"),S/3600,(S/60)%60);
 }
 // What the screen shows while time runs: small, top right, and in the way of nothing.
 class SS47DevPanel:public SCompoundWidget
 {
 public:
  SLATE_BEGIN_ARGS(SS47DevPanel){}
   SLATE_ARGUMENT(FS47DevFreeform*,Owner)
  SLATE_END_ARGS()
  void Construct(const FArguments& InArgs)
  {
   S47_USING_THEME
   Owner=InArgs._Owner;
   SetVisibility(EVisibility::HitTestInvisible);
   ChildSlot.HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(Pad(0,16,16,0))
   [
    SNew(SBorder).BorderImage(Box(Night(.72f))).Padding(Pad(14,10,14,10))
    [
     SNew(STextBlock).Font(Term(20)).ColorAndOpacity(Amber(.95f))
     .Text_Lambda([this]
     {
      const double Now=FPlatformTime::Seconds();
      // Not every frame: it reads a good part of the game.
      if(Owner&&Now-LastRead>.5){LastRead=Now;Cached=FText::FromString(Owner->PanelText());}
      return Cached;
     })
    ]
   ];
  }
 private:
  FS47DevFreeform* Owner=nullptr;
  mutable double LastRead=0;
  mutable FText Cached;
 };
}

FS47DevFreeform::~FS47DevFreeform()
{
 if(Panel&&!IsEngineExitRequested()&&GEngine&&GEngine->GameViewport)GEngine->GameViewport->RemoveViewportWidgetContent(Panel.ToSharedRef());
 Panel.Reset();
}

FS47FreeformSession* FS47DevFreeform::Session() const{return M&&M->IsFreeform()&&M->Freeform&&M->Freeform->Active()?M->Freeform.Get():nullptr;}
bool FS47DevFreeform::DevRun() const{return M&&M->Flow&&M->Flow->bDevRun;}
bool FS47DevFreeform::DevGateRefuses(bool bFix,bool bDevRun,bool bNeedsDev){return bFix&&bNeedsDev&&!bDevRun;}
void FS47DevFreeform::AddDev(FS47DevEvents& E,const FString& Group,const FString& Label,const FString& Note,TFunction<void()> Fn){E.AddFreeform(Group,Label,Note,MoveTemp(Fn));E.NeedsDevRun(Label);}

void FS47DevFreeform::Tell(bool bStarted,const FString& Text,float Seconds)
{
 bLastOk=bStarted;LastText=Text;
 // TOM-1127-20: the same refusal twice within a second (a line run twice) shows once
 if(S47TextFixOn()&&!bStarted){static double LastRefusal=-10;static FString LastWords;const double Now=FPlatformTime::Seconds();const bool bSame=LastWords==Text&&Now-LastRefusal<1.5;LastRefusal=Now;LastWords=Text;if(bSame){UE_LOG(LogS47DevFreeform,Display,TEXT("S47: F10 refused (again): %s"),*Text);return;}}
 // PLAY-1127-B (6): measurement lines (daylight, counts drawn) are for the log unless this is a developer run
 const bool bMeasure=S47TextFixOn()&&!DevRun()&&Text.Contains(TEXT("daylight "));
 if(M&&M->UI&&!bMeasure)M->UI->Toast((bStarted?FString():FString(TEXT("Not started: ")))+Text,Seconds);
 UE_LOG(LogS47DevFreeform,Display,TEXT("S47: F10 %s: %s"),bStarted?TEXT("started"):TEXT("refused"),*Text);
}

void FS47DevFreeform::After(double Seconds,TFunction<void()> Fn){FWait W;W.Left=Seconds;W.Fn=MoveTemp(Fn);Waiting.Add(MoveTemp(W));}
void FS47DevFreeform::WaitFor(TFunction<bool()> Cond,double Timeout,TFunction<void()> Then,TFunction<void()> Else)
{FWait W;W.Left=Timeout;W.Cond=MoveTemp(Cond);W.Fn=MoveTemp(Then);W.Else=MoveTemp(Else);Waiting.Add(MoveTemp(W));}

void FS47DevFreeform::ToHour(double From,double To)
{
 auto* F=Session();if(!F||From<0)return;
 const double Hour=FMath::Fmod(F->Clock(),86400.)/3600.;
 const bool bInside=To<From?(Hour>=From||Hour<To):(Hour>=From&&Hour<To);
 if(bInside)return;
 F->TestAdvance(FMath::Fmod(From*3600.-FMath::Fmod(F->Clock(),86400.)+86400.,86400.));
}

void FS47DevFreeform::AimAt(const FVector& At)
{
 if(!M||!M->Player)return;
 const FVector D=At-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
 M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
}

void FS47DevFreeform::ClearRunning()
{
 auto* F=Session();if(!F)return;
 Waiting.Reset();
 if(Waves)Waves->Stop(TEXT("another F10 line started")); // DEV TOY: the wave shooter ends, the player back where they stood
 if(M->World){M->World->TestInput=nullptr;M->World->Autopilot.Reset();}
 if(M->Player)M->Player->TestMove.Reset(); // (a line's walk, FARM-GATE's, stops with it)
 if(F->Director&&DevRun()&&F->Director->Busy())F->Director->CancelForTest();
 if(F->IndoorDread)F->IndoorDread->DevCancel();
 if(F->Taken&&F->Taken->Busy()){F->Taken->Stop();if(M->UI)M->UI->Fade(false);} // Reached by a crab goes dark at once: Stop leaves that to whoever asked.
 if(F->FarmSite&&F->FarmSite->VisitWantsGround())
 {
  // Over for this site, as a Continue would find it: the marks as they stand.
  const auto Saved=F->FarmSite->Save();F->FarmSite->Stop();F->FarmSite->Begin(Saved);
 }
 // Its quiet time after it counts as busy for everything else: a cancelled one is gone altogether in a test run.
 if(M->HighwayUfo&&M->HighwayUfo->Busy()){M->HighwayUfo->CancelForTest();if(DevRun())M->HighwayUfo->Begin(nullptr);}
 if(M->SkyVisitors)M->SkyVisitors->DevFormationStop();
 if(M->Night&&M->Night->Glimpses)M->Night->Glimpses->DevClear();
 if(EyeGlintClear)EyeGlintClear();
 if(TripoNewClear)TripoNewClear();
 if(Tripo5Clear)Tripo5Clear();
 if(WorldFixesClear)WorldFixesClear();
 if(WeatherAllClear)WeatherAllClear();
 if(M->TownLayer&&M->TownLayer->Town)M->TownLayer->Town->SetDevCar(false); // FX-LOOSE-20261125: the sheriff line's parked car
 S47FloodProbe::StopLive(M);
 if(F->Happenings)F->Happenings->DevClear(false);
 // WEEKLY-CASE-20261109: the week's case on the ground is over, cleaned up, as it was before F10.
 if(F->WeekCase&&F->WeekCase->HoldsGround())F->WeekCase->DevStop();
 // M2's made-up presences and silences (S47OmenDev.cpp)
 if(M->Omen)M->Omen->DevClear();
 if(M->Soundscape)M->Soundscape->DevHush(0);
 // M5's weather set here (S47WeatherDev.cpp): the day's own again
 if(F->Weather)F->Weather->Dev(FS47WeatherLive::EDev::None,0);
}

void FS47DevFreeform::Go(const FStage& Stage,TFunction<void()> Then)
{
 auto* F=Session();
 if(!F||!M->World||!M->Web||!M->Player){Tell(false,TEXT("Freeform only"));return;}
 if(DevGateRefuses(S47TextFixOn(),DevRun(),Stage.bNeedsDev)){Tell(false,NoDevRun);return;} // TOM-1127-20: asked before anything moves or the clock changes
 ClearRunning();
 if(M->World->bDriving)M->World->StopDriving();
 if(Stage.Day>0&&F->Day()<Stage.Day)F->TestAdvance((Stage.Day-F->Day())*86400.);
 ToHour(Stage.From,Stage.To);
 const auto Stand=[this,Stage,Then]
 {
  // A moment for the scene and the floor under the new place. The next line of the menu's own work sees it standing there.
  // (STATION 01 has no floor of its own for the walker: on its pad and in its hut the ray goes down from the last floor, which may be
  // another area's 2 m lower. SURVEY-01: from over the station's land instead.)
  if(Stage.Where&&M->Player){const FVector2D At=Stage.Where();if(Stage.Area==TEXT("station01"))M->Player->FloorY=S47Legs::StationGroundAt(At.X,At.Y)+.5;M->Player->Place(At.X,At.Y,Stage.Yaw);M->Player->Pitch=Stage.Pitch;}
  After(.35,Then);
 };
 if(!Stage.Area.IsEmpty()&&M->Web->Area()!=Stage.Area)
 {
  if(Stage.Area==TEXT("diner"))M->World->PlaceTruck(TEXT("diner"));
  M->World->Enter(Stage.Area);
  After(.7,Stand);
 }
 else Stand();
}

FString FS47DevFreeform::WhyRefused(const FString& Id) const
{
 auto* F=Session();
 if(!F||!F->Director)return TEXT("Freeform only");
 if(!DevRun())return NoDevRun;
 auto& D=*F->Director;
 if(D.Busy())return FString::Printf(TEXT("%s is on"),*D.ActiveEvent());
 if(F->Held())return TEXT("the game is held: a panel, a menu, or a trip being set up");
 if(M->HighwayUfo&&M->HighwayUfo->Busy())return TEXT("the highway encounter or its rest is on; Stop everything clears it");
 if(F->Taken&&F->Taken->Busy())return TEXT("being taken");
 const bool bBody=Id==TEXT("observer")||Id==TEXT("service_presence")||Id==TEXT("feeder_presence")||Id==TEXT("array_presence");
 const auto G=M->Night?M->Night->Glimpses:TSharedPtr<FS47Glimpses>();
 if(bBody&&(!G||!G->HasNativeBody()))return TEXT("the Roswell body is not in this build");
 if(bBody&&!G->Individuals().IsEmpty())return TEXT("other bodies are out");
 if((Id==TEXT("array_presence")||Id==TEXT("s03_failure"))&&F->Field&&F->Field->HasArrayFault())return TEXT("the array already has a fault: repair it first");
 if((Id==TEXT("s03_failure")||Id==TEXT("feeder_fault"))&&F->PowerFault())return TEXT("the power is already out: repair the feeder first");
 if(Id==TEXT("empty_car"))return TEXT("the car is in view, or missing from this scene");
 if(Id==TEXT("landing_trace"))return TEXT("the marked ground is in view, or there is no open ground within reach on this ground");
 if(Id==TEXT("roof_steps"))return TEXT("a roof test has the window, or that case is closed");
 if(Id==TEXT("roomlight_return"))return TEXT("the switch has to be off, you gone 60 s, over 25 m away and the room out of sight");
 return FString::Printf(TEXT("the Director refused in %s"),*M->Web->Area());
}

void FS47DevFreeform::StartDirector(const FString& Id,const FStage& Stage,bool bAim,const FString& Say,TFunction<void()> Before)
{
 if(!Session()){Tell(false,TEXT("Freeform only"));return;}
 FStage Gated=Stage;Gated.bNeedsDev=true; // the Director only forces events in a developer run: asked before the move
 Go(Gated,[this,Id,bAim,Say,Before]
 {
  auto* F=Session();if(!F||!F->Director){Tell(false,TEXT("Freeform only"));return;}
  if(Before)Before();
  if(!F->Director->Force(Id)){Tell(false,WhyRefused(Id));return;}
  if(bAim)AimAt(F->Director->EventAnchor());
  Tell(true,Say);
 });
}

// ---- Directors's catalogue ----
void FS47DevFreeform::AddDirector(FS47DevEvents& E)
{
 struct FLine{const TCHAR* Group;const TCHAR* Id;const TCHAR* Label;const TCHAR* Note;const TCHAR* Say;double From,To;int32 Spot;bool bAim;};
 enum{SControl,SYard,SQuiet};
 static const TCHAR* const Tools=TEXT("Director: instruments");
 static const TCHAR* const Faults=TEXT("Director: faults and marks");
 static const TCHAR* const Small=TEXT("Director: small things");
 static const TCHAR* const Far=TEXT("Director: far off");
 static const TCHAR* const Figures=TEXT("Director: figures");
 static const FLine Lines[]={
  {Tools,TEXT("extra_pulse"),TEXT("Extra pulse"),TEXT("11:00, control room; shows on the next reading"),TEXT("Extra pulse armed. Take a reading at OPS: it carries extra ticks. Compare it at the receiver."),11,18,SControl,false},
  {Tools,TEXT("wrong_source"),TEXT("Wrong source"),TEXT("11:00, control room; shows on the next reading"),TEXT("Wrong source armed. The next reading's extra component does not follow the sky source."),11,18,SControl,false},
  {Tools,TEXT("time_disagreement"),TEXT("Time disagreement"),TEXT("11:00, control room; shows on the next reading"),TEXT("Time disagreement armed. Two records of the next reading will not agree."),11,18,SControl,false},
  {Tools,TEXT("duplicate_print"),TEXT("Duplicate print"),TEXT("11:00, control room; shows on the next reading"),TEXT("Duplicate print armed. The printer gives one more than you asked for on the next reading."),11,18,SControl,false},
  {Tools,TEXT("unsigned_telex"),TEXT("Unsigned telex"),TEXT("11:00, control room; the printer runs"),TEXT("The printer runs: an unsigned telex at the machine."),11,18,SControl,false},
  {Faults,TEXT("s03_failure"),TEXT("Antenna S-03 fails"),TEXT("11:00, control room; repair it to end it"),TEXT("S-03 is down. It is on ARRAY (left PC); repairing it ends this."),11,18,SControl,false},
  {Faults,TEXT("feeder_fault"),TEXT("Feeder fault"),TEXT("11:00, control room; the power goes"),TEXT("The feeder is down and the power with it. Repair it at the road cabinet to end this."),11,18,SControl,false},
  {Faults,TEXT("landing_trace"),TEXT("Marked ground and fragment"),TEXT("11:00, control room; the place is out in the east yard"),TEXT("Marked ground and a fragment near the east yard, about x 12, z -12: out the door and to your right."),11,18,SControl,false},
  {Small,TEXT("roof_steps"),TEXT("Steps on the roof"),TEXT("22:00, control room"),TEXT("Steps overhead for 45 seconds. Go out to the service yard and they count as checked."),EveningFrom,EveningTo,SControl,false},
  {Small,TEXT("empty_car"),TEXT("Empty car"),TEXT("22:00, control room; it stands in the staff bay"),TEXT("An empty car in the staff bay for three minutes, east of the door."),EveningFrom,EveningTo,SControl,false},
  {Small,TEXT("flyover"),TEXT("Flyover"),TEXT("22:00, yard, looking at it"),TEXT("A light crosses overhead, with a low thud after it."),EveningFrom,EveningTo,SYard,true},
  {Far,TEXT("response_lights"),TEXT("Distant lights"),TEXT("22:00, yard, looking at them"),TEXT("Lights far out for 100 seconds. A controlled test at the receiver is what makes them a finding."),EveningFrom,EveningTo,SYard,true},
  {Far,TEXT("quiet_zone"),TEXT("Quiet zone"),TEXT("22:00, yard; walk north a few metres"),TEXT("A patch where the room tone stops, at x 12, z -17. Walk in and out of it for 150 seconds."),EveningFrom,EveningTo,SQuiet,false},
  {Figures,TEXT("observer"),TEXT("Figure at the antennas"),TEXT("03:12, yard"),TEXT("Something shifts along the fence: a figure comes to the antennas in about six seconds."),SmallFrom,SmallTo,SYard,true},
  {Figures,TEXT("service_presence"),TEXT("Service yard: scrape, then it hunts"),TEXT("03:12, yard; catches you if it can"),TEXT("A scrape at the service door. In six seconds it hunts you: get indoors and shut the door. Contact ends the encounter."),SmallFrom,SmallTo,SYard,true},
  {Figures,TEXT("close_pass"),TEXT("Close pass: a low craft"),TEXT("03:12, yard, looking at where it comes from"),TEXT("A low craft comes past within a minute. Keep looking this way."),SmallFrom,SmallTo,SYard,true},
 };
 const auto Spot=[](int32 S){return S==SControl?ControlRoom():S==SQuiet?FVector2D(12,-10):Yard();};
 for(const FLine& L:Lines)
 {
  FStage Stage;Stage.From=L.From;Stage.To=L.To;Stage.Area=TEXT("saro");const int32 S=L.Spot;Stage.Where=[Spot,S]{return Spot(S);};Stage.Yaw=UE_DOUBLE_PI;
  const FString Id=L.Id,Say=L.Say;const bool bAim=L.bAim;
  AddDev(E,L.Group,L.Label,L.Note,[this,Id,Stage,bAim,Say]{StartDirector(Id,Stage,bAim,Say);});
 }
 {
  // FIX-20261110: as in play, where a passage over SARO takes the mains first (the fixtures above keep their immediate life).
  FStage Stage;Stage.From=EveningFrom;Stage.To=EveningTo;Stage.Area=TEXT("saro");Stage.Where=[]{return ControlRoom();};Stage.Yaw=UE_DOUBLE_PI;
  AddDev(E,Small,TEXT("Flyover that takes the mains"),TEXT("22:00, control room; 45 s of dips, then dark"),[this,Stage]
  {
   StartDirector(TEXT("flyover"),Stage,false,TEXT("The lamps dip for 45 seconds, then the mains go and a light crosses overhead. The generator is outside behind the control room; the mains come back by themselves."),[this]{if(auto* F=Session())if(F->Director)F->Director->SkyCutNext();});
  });
 }
 // Where the Director's own rule puts them: at the cabinet they belong to.
 for(const bool bFeeder:{true,false})
 {
  const FString Id=bFeeder?TEXT("feeder_presence"):TEXT("array_presence"),Point=bFeeder?TEXT("ff:feeder"):TEXT("ff:service");
  AddDev(E,Figures,bFeeder?TEXT("Figure at the road feeder"):TEXT("Figure at the service cabinet"),bFeeder?TEXT("03:12, at the feeder on the road"):TEXT("03:12, at the cabinet; it can cause a fault there"),[this,Id,Point,bFeeder]
  {
   FStage Stage;Stage.From=SmallFrom;Stage.To=SmallTo;Stage.Area=bFeeder?TEXT("road"):TEXT("saro");
   Stage.Where=[this,Point]{auto* F=Session();const FVector P=F&&F->Field?F->Field->InteractionPoint(Point):FVector::ZeroVector;return FVector2D(P.X,P.Z+4.);};
   StartDirector(Id,Stage,true,bFeeder?TEXT("A figure comes to the feeder in six seconds. Stay within 12 m or it does not."):TEXT("A figure comes to the cabinet in six seconds. Stay within 12 m or it does not."));
  });
 }
 // FX-LIFT-SKY-20261125: the close pass's before and after (the same switch as the highway's)
 E.AddFreeform(Figures,TEXT("FX lift: the craft on / off (s47.fx.UfoLift)"),TEXT("anywhere; start the close pass above, flip while it goes over (1 the lift, 0 as before)"),[this]
 {
  const int32 Now=S47FxLift::Flip(TEXT("s47.fx.UfoLift"));
  Tell(Now>=0,Now>0?FString(TEXT("Craft lift ON.")):FString(TEXT("Craft lift OFF: as before.")));
 });
 // The small things: where each can be noticed, at 22:00, and with the screen saying so, since some are easy to miss.
 for(const FString& Id:S47SmallHints::Ids())
 {
  AddDev(E,Small,S47SmallHints::TitleOf(Id),S47SmallHints::NoteOf(Id),[this,Id]
  {
   FStage Stage;Stage.From=EveningFrom;Stage.To=EveningTo;Stage.Area=TEXT("saro");Stage.Yaw=UE_DOUBLE_PI;
   const bool bOut=Id==TEXT("antenna_creak")||Id==TEXT("fence_tap")||Id==TEXT("night_hush");
   const bool bFar=Id==TEXT("service_door_open");
   Stage.Where=[bOut,bFar]{return bFar?FVector2D(7,48):bOut?Yard():ControlRoom();};
   StartDirector(Id,Stage,false,S47SmallHints::NoteOf(Id));
  });
 }
 // The car with the light over it.
 AddDev(E,Small,TEXT("Empty car: light over it, can take you"),TEXT("03:12, yard, the car behind you within 32 m"),[this]
 {
  FStage Stage;Stage.From=SmallFrom;Stage.To=SmallTo;Stage.Area=TEXT("saro");Stage.Where=[]{return FVector2D(27,24);};Stage.Yaw=UE_DOUBLE_PI;
  StartDirector(TEXT("empty_car"),Stage,false,TEXT("Turn round: a light stands over the empty car, and it can come for you. Distance or a wall gets you out of it."),[this]{if(auto* F=Session())F->Director->TestCarDice(0.f);});
  After(4.,[this]{if(auto* F=Session())F->Director->TestCarDice(bNatural?FMath::FRand():-1.f);});
 });
 // The room light has no shortcut: its own rule asks for a real switch, a real departure and a real minute.
 AddDev(E,Small,TEXT("Room light comes back on"),TEXT("switches it off, takes you out, 60 seconds, then it is on"),[this]{StartRoomLight();});
 // ---- lights over a place ----
 static const TCHAR* const Lights=TEXT("Lights over a place");
 AddDev(E,Lights,TEXT("Over the Alderete place, from the yard"),TEXT("22:00, yard, looking south; leaves marks when it ends"),[this]
 {
  FStage Stage;Stage.From=EveningFrom;Stage.To=EveningTo;Stage.Area=TEXT("saro");Stage.Where=[]{return Yard();};Stage.Yaw=UE_DOUBLE_PI;
  StartDirector(TEXT("farm_lights"),Stage,true,TEXT("A caller reports lights over the Alderete place. They go when you come within 130 m, and leave marks."));
 });
 for(int32 I=0;I<4;++I)
 {
  const FString Place=PlaceIds[I],Name=PlaceNames[I];
  AddDev(E,Lights,FString::Printf(TEXT("Over %s, from the street"),*Name),TEXT("22:00, Caliche, looking at them; leaves marks when it ends"),[this,Place,Name]
  {
   FStage Stage;Stage.From=EveningFrom;Stage.To=EveningTo;Stage.Area=TEXT("diner");Stage.bNeedsDev=true;Stage.Where=[]{return FVector2D(7995,2250);};
   Go(Stage,[this,Place,Name]
   {
    auto* F=Session();if(!F||!F->Director)return;
    if(!F->Director->ForceLights(Place)){Tell(false,F->Director->LightPlacePoint(Place).IsZero()?FString::Printf(TEXT("%s is not in this scene"),*Name):WhyRefused(TEXT("town_lights")));return;}
    AimAt(F->Director->EventAnchor());
    Tell(true,FString::Printf(TEXT("Somebody reports lights low over %s. They go when you come within 70 m, and leave marks."),*Name));
   });
  });
  AddDev(E,Lights,FString::Printf(TEXT("Over %s, as heard at SARO"),*Name),TEXT("22:00, yard; a radio tip, a drive away"),[this,Place,Name]
  {
   FStage Stage;Stage.From=EveningFrom;Stage.To=EveningTo;Stage.Area=TEXT("saro");Stage.bNeedsDev=true;Stage.Where=[]{return Yard();};Stage.Yaw=UE_DOUBLE_PI;
   Go(Stage,[this,Place,Name]
   {
    auto* F=Session();if(!F||!F->Director)return;
    if(!F->Director->ForceLights(Place)){Tell(false,WhyRefused(TEXT("town_lights")));return;}
    Tell(true,FString::Printf(TEXT("The tip for %s goes out now. They hold for the drive there, about three minutes more than the usual."),*Name));
   });
  });
 }
 // ---- the low lights ----
 static const TCHAR* const Orbs=TEXT("Low lights (orbs)");
 const auto Orb=[this](double From,double To,const TCHAR* Say)
 {
  FStage Stage;Stage.From=From;Stage.To=To;Stage.Area=TEXT("saro");Stage.Where=[]{return FVector2D(FS47DuskOrb::HomeX,FS47DuskOrb::HomeZ+18);};Stage.Yaw=0;
  StartDirector(TEXT("dusk_orb"),Stage,true,Say);
 };
 AddDev(E,Orbs,TEXT("At dusk among the antennas"),TEXT("18:40, 18 m from S-02 and S-03, looking at them"),[Orb]{Orb(18.66,19.25,TEXT("One to three low lights among the antennas for up to five minutes. They flee at 7 m. The camera keeps a record."));});
 AddDev(E,Orbs,TEXT("Dusk, out on the grounds, back to the lights"),TEXT("19:00, in the open 30 m from the antennas, turned away; s47.anchor.DuskYard: the first light waits for your gaze (log: anchor saro:grounds)"),[this]
 {
  FStage Stage;Stage.From=18.66;Stage.To=19.25;Stage.Area=TEXT("saro");Stage.Where=[]{return FVector2D(FS47DuskOrb::HomeX,FS47DuskOrb::HomeZ+30);};Stage.Yaw=180;
  StartDirector(TEXT("dusk_orb"),Stage,false,TEXT("The low lights wait for your gaze from anywhere out of doors on the grounds (up to 20 s). Turn round."));
 });
 // STOOD-THERE-20261205 (N-66, s47.photo.StoodThere): the figure on the player's own old footprint, on the next free frame.
 AddDev(E,Orbs,TEXT("Photo: someone stands where you stood"),TEXT("the next free frame has the small figure 15 m ahead of the lens, facing it, on the film only (as if you had stood there on an earlier night); s47.photo.StoodThere must be 1 (log: S47: album: on the film where the player stood)"),[this]
 {
  FS47Album* Al=M&&M->Night?M->Night->Album.Get():nullptr;
  if(!Al||!M->FieldCamera){Tell(false,TEXT("Freeform only: no camera"));return;}
  if(!FS47Album::StoodOn()){Tell(false,TEXT("s47.photo.StoodThere is 0: the film keeps no one"));return;}
  if(Al->Left()<=0){Tell(false,TEXT("no film left"));return;}
  M->FieldCamera->bHave=true;M->FieldCamera->Sync();
  Al->DevStoodAhead(15.);
  Tell(true,TEXT("Raise the camera over open ground and take a photograph: someone small stands 15 m ahead. Develop it at SARO."),8);
 });
 // STOOD-FINALE-20261205 (N-80, s47.photo.StoodFinale): the last print of the month
 AddDev(E,Orbs,TEXT("Photo: the last print, someone where you stood"),TEXT("the next free frame is the departure's print: the small figure 40 m ahead of the lens, facing it, whatever the night, hour and week's quota; the one print a night is kept; log: S47: album: the last print"),[this]
 {
  FS47Album* Al=M&&M->Night?M->Night->Album.Get():nullptr;
  if(!Al||!M->FieldCamera){Tell(false,TEXT("Freeform only: no camera"));return;}
  if(Al->Left()<=0){Tell(false,TEXT("no film left"));return;}
  M->FieldCamera->bHave=true;M->FieldCamera->Sync();
  Al->DevStoodAhead(40.);Al->bDevFinale=true;
  Tell(true,TEXT("Raise the camera over open ground and take a photograph: someone small stands 40 m ahead. Develop it at SARO."),8);
 });
 // N-90 FILM-FOG-20261205 (s47.body.FilmFog): the film under the body's dose
 AddDev(E,Orbs,TEXT("Photo: the film fogged by the body"),TEXT("the next free frame is taken as if you had come to hours ago: veiled over the whole frame, its grade one step lower (never below FAINT); s47.body.FilmFog must be 1 (log: S47: photo: veiled by the body (grade Clear -> Fair)); develop it, the back says FOGGED and the wall line says Veiled over the whole frame"),[this]
 {
  FS47Album* Al=M&&M->Night?M->Night->Album.Get():nullptr;
  if(!Al||!M->FieldCamera){Tell(false,TEXT("Freeform only: no camera"));return;}
  if(!FS47Album::FogOn()){Tell(false,TEXT("s47.body.FilmFog is 0: the film is as before"));return;}
  if(Al->Left()<=0){Tell(false,TEXT("no film left"));return;}
  M->FieldCamera->bHave=true;M->FieldCamera->Sync();
  Al->bDevVeil=true;
  Tell(true,TEXT("Take a photograph and develop it at SARO: it is FOGGED, a step lower."),8);
 });
 AddDev(E,Orbs,TEXT("In the dark among the antennas"),TEXT("21:00, the same event at night"),[Orb]{Orb(21,23.2,TEXT("The low lights in the dark. They flee at 7 m."));});
 // AGENDA2-EYES-AWAY-20261124: one of them away from the station, out on the land, now, where you are (FS47SkyVisitors::DevEyesAway)
 E.AddFreeform(Orbs,TEXT("Somewhere on the land, searching"),TEXT("now, where you are: one low light sweeping over the nearest place in sight, 120 to 1400 m off"),[this]
 {
  const bool bOn=M&&M->SkyVisitors&&M->SkyVisitors->DevEyesAway();
  Tell(bOn,bOn?FString(TEXT("A low light sweeps over the land nearby for two and a half minutes, slow at each turn. It flees at 7 m. Nothing is kept.")):FString(TEXT("Only out of doors or at the wheel in Freeform.")));
 });
 // ORB-FLASH-20261124: the climb out, its whoosh, the boom and the flash, at once, for pictures (FS47SkyVisitors::DevEyesAwayLeave)
 E.AddFreeform(Orbs,TEXT("Going up now, with its bang and flash"),TEXT("now, where you are: one low light at the nearest place in sight climbs straight up in 3 s, then the whoosh, the boom and the flash in the sky"),[this]
 {
  const bool bOn=M&&M->SkyVisitors&&M->SkyVisitors->DevEyesAwayLeave();
  Tell(bOn,bOn?FString(TEXT("A low light over the land nearby goes straight up in three seconds; the boom and the flash come a second or two after it is gone. Nothing is kept.")):FString(TEXT("Only out of doors or at the wheel in Freeform.")));
 });
}

void FS47DevFreeform::StartRoomLight()
{
 auto* F=Session();
 if(!F||!M->RoomLights||!M->Player||!M->Inter){Tell(false,TEXT("Freeform only"));return;}
 // A light needs its supply: a fault left by an earlier line would make it a minute's wait for nothing.
 if(F->PowerFault()){Tell(false,TEXT("the power is out. Time and place, Mend the power, then try again"));return;}
 FStage Stage;Stage.From=EveningFrom;Stage.To=EveningTo;Stage.Area=TEXT("saro");Stage.bNeedsDev=true;
 Stage.Where=[this]{const FVector P=M->RoomLights->ApproachPoint(TEXT("control"));return FVector2D(P.X,P.Z);};
 Go(Stage,[this]
 {
  if(!M->RoomLights)return;
  AimAt(M->RoomLights->InteractionPoint(TEXT("control")));
  // Its next frame sees the camera on the switch.
  After(.25,[this]
  {
   auto& L=*M->RoomLights;
   if(!L.ManualEnabled(TEXT("control"))||L.Use(TEXT("roomlight:control")))
   {
    // Down the yard, with the room behind you: this is the rule's own requirement.
    M->Player->Place(7,48,UE_DOUBLE_PI);M->Player->Pitch=0;
    Tell(true,TEXT("Control room switch off, and you are out of there. In 60 seconds the light is on again: then walk back and look."),8);
    After(61.,[this]
    {
     auto* S=Session();if(!S||!S->Director)return;
     if(!S->Director->Force(TEXT("roomlight_return"))){Tell(false,WhyRefused(TEXT("roomlight_return")));return;}
     Tell(true,TEXT("The control room light is on, with its switch still off. Go and look at the switch."));
    });
   }
   else Tell(false,TEXT("the switch could not be reached from its own spot"));
  });
 });
}

// ---- indoors ----
void FS47DevFreeform::PlaceRoom(const FString& Place,TFunction<void()> Then)
{
 FStage Stage;Stage.From=SmallFrom;Stage.To=SmallTo;
 if(Place==TEXT("house"))
 {
  const FVector Room=S47FarmHouse::Point(6,4.4)+FVector(-24,0,300);
  Stage.Area=TEXT("saro");Stage.Where=[Room]{return FVector2D(Room.X,Room.Z);};
 }
 else if(Place==TEXT("saro")){Stage.Area=TEXT("saro");Stage.Where=[]{return ControlRoom();};}
 else
 {
  FVector Room;if(!S47CalicheAccess::RoomMiddle(Place,Room)){Tell(false,FString::Printf(TEXT("no room %s in this scene"),*Place));return;}
  if(S47CalicheAccess::IsOpen(Place))S47CalicheAccess::UseDoor(Place);
  Stage.Area=TEXT("diner");Stage.Where=[Room]{return FVector2D(Room.X,Room.Z);};
  // Facing its own street door: the glass and the frame the room has are that way.
  FVector Door,Normal;
  if(S47CalicheAccess::DoorAt(Place,Door,Normal))Stage.Yaw=FMath::Atan2(-(Door.X-Room.X),-(Door.Z-Room.Z));
 }
 Go(Stage,MoveTemp(Then));
}

void FS47DevFreeform::StartDoor(const FString& Place,bool bLight)
{
 PlaceRoom(Place,[this,bLight]
 {
  auto* F=Session();if(!F||!F->IndoorDread||!M->Player||!M->Web)return;
  // The light comes through a door only on a night that has already lit a room (FS47DoorVisit::BeginOpening).
  if(bLight)F->IndoorDread->SurvivedFlood(FVector(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z),M->Web->Area(),0,TEXT("this room"));
  const FString Why=F->IndoorDread->Door().DevStart();
  if(!Why.IsEmpty()){Tell(false,Why);return;}
  AimAt(F->IndoorDread->Door().DoorMiddle()+FVector(0,1.1,0));
  Tell(true,bLight?TEXT("The handle moves. Leave it and the door opens on the light, with the way out it always has."):TEXT("The handle moves. E on the door holds it. While it waits, E opens it. Do nothing and it comes open by itself."),8);
 });
}

void FS47DevFreeform::StartPeek(const FString& Place)
{
 PlaceRoom(Place,[this]
 {
  auto* F=Session();if(!F||!F->IndoorDread)return;
  auto& Dread=*F->IndoorDread;
  if(!Dread.DevPeek()){Tell(false,TEXT("not in a place it looks into, or something else is on"));return;}
  Tell(true,TEXT("Looking for a window or door edge you can see from here."),4);
  WaitFor([&Dread]{return Dread.PeekActive();},14,[this]{Tell(true,TEXT("Something is at the window. It ducks when you look."));},[this]{Tell(false,TEXT("no window or door edge in sight from here"));});
 });
}

void FS47DevFreeform::AddIndoors(FS47DevEvents& E)
{
 static const TCHAR* const G=TEXT("Indoors: door, window, lit room");
 struct FRoom{const TCHAR* Id;const TCHAR* Name;};
 static const FRoom Rooms[]={{TEXT("house"),TEXT("the old house")},{TEXT("cinema"),TEXT("the Plaza cinema")},{TEXT("feed"),TEXT("the feed store")},{TEXT("church"),TEXT("the church")}};
 for(const FRoom& R:Rooms)
 {
  const FString Id=R.Id;
  E.AddFreeform(G,FString::Printf(TEXT("Door: something tries it, %s"),R.Name),TEXT("03:12, in the room"),[this,Id]{StartDoor(Id,false);});
 }
 E.AddFreeform(G,TEXT("Door: it opens on the light, the old house"),TEXT("03:12; the way a door visit can end in being taken"),[this]{StartDoor(TEXT("house"),true);});
 E.AddFreeform(G,TEXT("Door: try it where you stand"),TEXT("as you are, past the hour and the dice"),[this]
 {
  auto* F=Session();if(!F||!F->IndoorDread){Tell(false,TEXT("Freeform only"));return;}
  const FString Why=F->IndoorDread->Door().DevStart();
  if(!Why.IsEmpty())Tell(false,Why);else Tell(true,TEXT("The handle moves."));
 });
 // SNEAK-20261108: low, dark and still while it waits, and it gives up on the room. Forced here; in play half the time.
 E.AddFreeform(G,TEXT("Door: keep low and still, the old house"),TEXT("03:12, crouched with the lamp off; stay still while it waits and it goes away, the door shut"),[this]
 {
  PlaceRoom(TEXT("house"),[this]
  {
   auto* F=Session();if(!F||!F->IndoorDread||!M->Player)return;
   if(M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn)M->Night->Flashlight->Toggle();
   M->Player->SetCrouch(true);
   F->IndoorDread->Door().TestHide(0.f);
   const FString Why=F->IndoorDread->Door().DevStart();
   if(!Why.IsEmpty()){F->IndoorDread->Door().TestHide(-1.f);Tell(false,Why);return;}
   AimAt(F->IndoorDread->Door().DoorMiddle()+FVector(0,1.1,0));
   Tell(true,TEXT("The handle moves. Stay low with the lamp off and do not move: when it has waited, steps go away along the wall."),8);
  });
 });
 static const FRoom Peeks[]={{TEXT("saro"),TEXT("SARO control room")},{TEXT("house"),TEXT("the old house")},{TEXT("cinema"),TEXT("the Plaza cinema")}};
 for(const FRoom& R:Peeks)
 {
  const FString Id=R.Id;
  E.AddFreeform(G,FString::Printf(TEXT("Window: a head rises, %s"),R.Name),TEXT("03:12, in the room"),[this,Id]{StartPeek(Id);});
 }
 // ROSWELL-TOWNPEEK-20261124 (S47TownPeek.h): the small one's peek at the feed store, the church, the gas station and the motel, one line a
 // place from outside (a corner: the player in the street, the forecourt, by the pumps, in the court) and one from inside (a window), at
 // 03:12, past the night, the hour, the draw and once a night (FS47IndoorDread::DevTownPeek). In the Roswell group with the small ones' others.
 {
  // PEEK-SPOTS-20261124: the stands where the F10 sweep of 24 November found nothing are moved to where the buildings' own data say a
  // spot can bear out (S47TownPeek.h, s47.roswell.TownPeekFit): the feed store's corner from its back yard (the night's way in is the
  // back door E3; its street front stands on a veranda 0.5 to 1 m over the street, which hides a small body at its corners); the gas
  // station's corner from north of the shop, past the pumps (the north front corner's point is the payphone's); the motel's from the lot
  // between two parked cars (motelCar3 stood in the line to the corner); the feed store's window from the shop's south end, in front of
  // the pier between the south window and the door; the church's and the shop's windows looking at their open front doors (opened for
  // the line: the church's windows are high and their glass stops a sight line, the shop's sill is far over the forecourt); the motel's
  // from the reception's south end. The church's corner is as it was (it bore out).
  struct FTownStand{const TCHAR* Place;const TCHAR* Area;bool bWindow;double X,Z,AimX,AimZ;const TCHAR* Door;};
  static const FTownStand Stands[]={
   {TEXT("feed"),TEXT("diner"),false,7958.,2209.,7966.,2210.,nullptr},
   {TEXT("church"),TEXT("diner"),false,8014.,2098.5,8020.5,2094.,nullptr},
   {TEXT("gas"),TEXT("diner"),false,7981.,2055.,7976.,2066.,nullptr},
   {TEXT("motel"),TEXT("saro"),false,-39.6,708.4,-45.5,716.,nullptr},
   {TEXT("feed"),TEXT("diner"),true,7982.,2211.,7986.,2210.,nullptr},
   {TEXT("church"),TEXT("diner"),true,8026.,2095.5,8021.,2093.5,TEXT("church")},
   {TEXT("gas"),TEXT("diner"),true,7979.94,2067.41,7984.,2069.,TEXT("gasDoor")},
   {TEXT("motel"),TEXT("saro"),true,-46.,676.2,-42.9,676.6,nullptr},
  };
  for(const FTownStand& T:Stands)
  {
   S47TownPeek::EPlace P=S47TownPeek::EPlace::Num;S47TownPeek::PlaceFromId(T.Place,P);
   const FString Label=FString::Printf(TEXT("Town peek: %s, %s"),T.bWindow?TEXT("window"):TEXT("corner"),S47TownPeek::PlaceTitle(P));
   const TCHAR* Note=T.bWindow?TEXT("03:12, inside: a small head rises over a sill; it ducks when you look at it"):TEXT("03:12, outside: a small head leans out round a corner; it pulls back when you look at it");
   const FTownStand Stand=T;
   E.AddFreeform(TEXT("Roswell aliens"),Label,Note,[this,Stand]
   {
    FStage Stage;Stage.From=SmallFrom;Stage.To=SmallTo;Stage.Area=Stand.Area;
    const FVector2D At(Stand.X,Stand.Z);Stage.Where=[At]{return At;};
    Go(Stage,[this,Stand]
    {
     auto* F=Session();if(!F||!F->IndoorDread||!M->Player){Tell(false,TEXT("Freeform only"));return;}
     AimAt(FVector(Stand.AimX,M->Player->FloorY+1.,Stand.AimZ));
     // (the door it is seen in, open: the church's front through CalicheAccess, the gas station's shop door through its prop)
     if(Stand.Door)
     {
      const FString Door=Stand.Door;
      if(Door==TEXT("gasDoor")){if(!AS47Props::IsDoorOpen(Door))AS47Props::UseDoor(Door);}
      else if(!S47CalicheAccess::IsOpen(Door))S47CalicheAccess::UseDoor(Door);
     }
     FString Why;
     if(!F->IndoorDread->DevTownPeek(Stand.Place,Why)){Tell(false,Why);return;}
     Tell(true,TEXT("Looking for a window or a corner of it you can see from here."),4);
     FS47IndoorDread* Dread=F->IndoorDread.Get();
     WaitFor([Dread]{return Dread->TownPeekActive();},15,
      [this,Dread]{Tell(true,FString::Printf(TEXT("Something small at %s. It goes when you look."),*Dread->TownPeekSpot()));},
      [this,Dread]{Tell(false,Dread->TownPeekWhy());});
    });
   });
  }
 }
 // HORROR-IDEAS-20261106-11 (S47SaroDisturbed): as after a visit at SARO, past the rarity; nobody sees it done.
 E.AddFreeform(G,TEXT("Disturbed SARO now"),TEXT("at SARO: a chair turned, the hall's drawer open or prints to the console, in a room you are out of and not looking at"),[this]
 {
  const FString Said=S47SaroDisturbed::DevNow(M);
  Tell(Said.StartsWith(TEXT("Laid"))||Said.StartsWith(TEXT("Owed")),Said,8);
 });
 // N-82 (s47.body.WakeAtMinute): when a rest from now through the next 24 hours would be broken for the take's echo
 E.AddFreeform(G,TEXT("Echo wake: when"),TEXT("reads out the minute a taking will wake you at, if one is owed (rest at the station or on the cot; s47.body.WakeAtMinute)"),[this]
 {
  auto* F=Session();
  if(!F||!F->Aftermath){Tell(false,TEXT("Freeform only"));return;}
  const double At=F->Aftermath->EchoDue();
  const double W=S47SaroDisturbed::EchoWakeAt(At,F->Clock(),F->Clock()+86400.,true);
  if(W<0){Tell(false,At>0?FString(TEXT("An echo is owed but no rest in the next day reaches it, or the switch is off")):FString(TEXT("No taking owes an echo")),6);return;}
  const int32 Secs=int32(FMath::Fmod(W,86400.));
  Tell(true,FString::Printf(TEXT("A rest would break at %02d:%02d:%02d, 150 game-seconds before the minute"),Secs/3600,((Secs/60)%60)==47?48:(Secs/60)%60,((Secs%60))),8);
 });
 // N-86 (s47.body.SleepWalk): the next rest at the station through 02:30 to 04:00 ends at the hall door, whatever the taking and the week
 E.AddFreeform(G,TEXT("Body: sleepwalk tonight"),TEXT("the next rest at SARO through 02:30-04:00 (rest from 23:00) wakes you standing at the hall door, your own prints behind you (s47.body.SleepWalk)"),[this]
 {
  auto* F=Session();
  if(!F){Tell(false,TEXT("Freeform only"));return;}
  if(!S47SaroDisturbed::SleepWalkOn()){Tell(false,TEXT("s47.body.SleepWalk is 0"),6);return;}
  F->DevSleepWalk();
  Tell(true,TEXT("Armed: rest at the station from 23:00 to the morning. No echo wake may be owed in that rest, and no other thing of the room may stand tonight."),8);
 });
 // TOM-1127-10 (S47SaroVisited): the next return to SARO lays two, whatever the night and the dice, after five seconds out of the building
 E.AddFreeform(G,TEXT("Someone was here: next return"),TEXT("leave the building a few seconds and come back: a light or a door not as you left it (s47.saro.SomeoneWasHere)"),[this]
 {
  auto* F=Session();
  FS47SaroMoved* Mv=F&&F->IndoorDread?F->IndoorDread->Moved():nullptr;
  const FString Said=Mv?Mv->DevHere():FString(TEXT("Freeform in play only"));
  Tell(Said.StartsWith(TEXT("Owed")),Said,8);
 });
 for(int32 Who=0;Who<3;++Who)
  E.AddFreeform(G,FString::Printf(TEXT("Lit room comes back: %s, the old house"),TakerNames[Who]),TEXT("03:12; a room once escaped from lights up again"),[this,Who]
  {
   PlaceRoom(TEXT("house"),[this,Who]
   {
    auto* F=Session();if(!F||!F->IndoorDread||!F->Taken||!M->Web)return;
    F->IndoorDread->SurvivedFlood(FVector(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z),M->Web->Area(),Who,TEXT("the old house"));
    if(!F->Taken->Begin(ES47Taker(Who),TEXT("the old house"),false,true)){Tell(false,TEXT("being taken already, or no way to begin here"));return;}
    Tell(true,TEXT("Steps overhead, then the light at the window. Get out of it: a wall, or distance."));
   });
  });
}

// ---- marks and visits ----
void FS47DevFreeform::AddSites(FS47DevEvents& E)
{
 static const TCHAR* const G=TEXT("Marks and visits");
 // In their hours: at the marks, 12 seconds until the night's own rule would send one.
 const auto ToMarks=[this](const FString& Place,TFunction<void()> Then)
 {
  auto* F=Session();if(!F||!F->FarmSite){Tell(false,TEXT("Freeform only"));return;}
  FStage Stage;Stage.From=SmallFrom;Stage.To=SmallTo;
  Stage.Area=Place==TEXT("farm")?TEXT("saro"):TEXT("diner");
  if(Place==TEXT("farm"))Stage.Where=[]{return FVector2D(84+6,492+6);};else Stage.Where=[]{return FVector2D(7995,2250);};
  Go(Stage,[this,Place,Then]
  {
   auto* S=Session();if(!S||!S->FarmSite||!S->Director)return;
   if(Place==TEXT("farm"))S->FarmSite->ArmFarm(S->Clock());
   else
   {
    const FVector Point=S->Director->LightPlacePoint(Place);
    if(Point.IsZero()){Tell(false,FString::Printf(TEXT("%s is not in this scene"),*Place));return;}
    S->FarmSite->Arm(S->Clock(),Place,S->Director->LightPlaceTitle(Place),M->Web->Area(),Point);
   }
   const FVector C=S->FarmSite->Centre();
   M->Player->Place(C.X+6,C.Z+6,0);M->Player->Pitch=0;AimAt(C);
   After(.2,Then);
  });
 };
 TArray<TPair<FString,FString>> Places;
 Places.Add({TEXT("farm"),TEXT("the Alderete place")});
 for(int32 I=0;I<4;++I)Places.Add({PlaceIds[I],PlaceNames[I]});
 for(const auto& P:Places)
 {
  const FString Id=P.Key,Name=P.Value;
  E.AddFreeform(G,FString::Printf(TEXT("Marks at %s"),*Name),TEXT("03:12, takes you to them; nothing comes"),[this,ToMarks,Id,Name]
  {
   ToMarks(Id,[this,Name]{auto* F=Session();if(F&&F->FarmSite)F->FarmSite->TestRollWho(-1.f);Tell(true,FString::Printf(TEXT("Nine marks, a low haze and an occasional sound at %s. Until noon. E on them keeps a record."),*Name));});
  });
  for(int32 Who=0;Who<3;++Who)
   E.AddFreeform(G,FString::Printf(TEXT("Visit at %s: %s"),*Name,TakerNames[Who]),
    Who==2?TEXT("03:12, at the marks, it comes now and can take you; it stands this time. Stay in the open: under a roof the light comes for you once it is near")
     :TEXT("03:12, at the marks, it comes now and can take you"),[this,ToMarks,Id,Name,Who]
   {
    ToMarks(Id,[this,Name,Who]
    {
     auto* F=Session();if(!F||!F->FarmSite)return;
     // D45-20261110 (Tom, d45: "the tall one did not show up"): it sat 58 m behind him in the dark. Here it stands, and once it is
     // out the line says where to look. The game's own visits keep the dice.
     if(Who==2)F->FarmSite->TestSitRoll(1.f);
     F->FarmSite->TestVisit(Who);
     Tell(true,FString::Printf(TEXT("The warning, then the %s comes at %s. The truck will not start. Lamp and noise change what it does."),TakerNames[Who],*Name),8);
     if(Who==2)WaitFor([this]{auto* S=Session();return S&&S->FarmSite&&S->FarmSite->VisitBodyEye().IsSet();},30,[this]
     {
      auto* S=Session();if(!S||!S->FarmSite||!M->Player)return;
      const TOptional<FVector> Eye=S->FarmSite->VisitBodyEye();if(!Eye)return;
      const FVector D=*Eye-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
      Tell(true,FString::Printf(TEXT("The tall one stands about %.0f m off, %s. Stay in the open: under a roof the light comes for you once it is near."),
       FVector2D(D.X,D.Z).Size(),WhichWay(FMath::Atan2(-D.X,-D.Z)-M->Player->Yaw)),9);
     },[this]{Tell(false,TEXT("no ground in sight for the tall one here"));});
    });
   });
  E.AddFreeform(G,FString::Printf(TEXT("Visit at %s by the night's own dice"),*Name),TEXT("03:12, at the marks; 12 seconds, it picks who comes"),[this,ToMarks,Id,Name]
  {
   ToMarks(Id,[this,Name]
   {
    auto* F=Session();if(!F||!F->FarmSite)return;
    F->FarmSite->TestReadyVisit();
    Tell(true,FString::Printf(TEXT("Stay at %s for 12 seconds, on foot, in the dark. Who comes is the rule's own draw."),*Name),8);
   });
  });
  // ALIEN-OWNER-20261123 (S47PaleOne.h): the Pale One as in play, not told the player is noticed (the Visit entries above count them
  // noticed): it knows only what it sees and hears, goes to where they stood as the visit began, and listens where it finds nobody.
  E.AddFreeform(G,FString::Printf(TEXT("Visit at %s: the Pale One, as in play (it listens)"),*Name),TEXT("03:12, at the marks; 12 seconds, then the low one, knowing only what it sees and hears"),[this,ToMarks,Id,Name]
  {
   ToMarks(Id,[this,Name]
   {
    auto* F=Session();if(!F||!F->FarmSite)return;
    F->FarmSite->TestRollWho(0.f);F->FarmSite->TestReadyVisit(); // (a roll of 0 is the low one at every place, FS47FarmSite::PickWho)
    Tell(true,FString::Printf(TEXT("Stay at %s for 12 seconds, on foot, in the dark; then, in the warning, walk off 15 m and crouch, lamp off. It goes to where you stood, stops and listens."),*Name),10);
   });
  });
 }
 E.AddFreeform(G,TEXT("Second call: the radio about the marks"),TEXT("marks at the farm stand; the radio says so"),[this,ToMarks]
 {
  ToMarks(TEXT("farm"),[this]
  {
   auto* F=Session();if(!F||!F->FarmSite)return;
   F->FarmSite->TestReadyVisit();
   if(M->FieldRadio)M->FieldRadio->TestOwn();
   Tell(F->FarmSite->WakeCall(),TEXT("The second call, on the set, about the marks at the Alderete place."));
  });
 });
 E.AddFreeform(G,TEXT("Field visit: alone out in the open"),TEXT("03:12, past the fence, on foot; 60 seconds, then it comes"),[this]
 {
  auto* F=Session();if(!F||!F->FarmSite){Tell(false,TEXT("Freeform only"));return;}
  // The live rules are what it asks for, and a night that is neither its first nor calm.
  F->TestLiveRules();
  int32 Night=FMath::Max(2,F->Day());
  while(F->QuietNight(Night)&&Night<F->Day()+5)++Night;
  FStage Stage;Stage.From=SmallFrom;Stage.To=SmallTo;Stage.Day=Night;Stage.Area=TEXT("saro");Stage.Where=[]{return FVector2D(150,240);};
  Go(Stage,[this]
  {
   auto* S=Session();if(!S||!S->FarmSite)return;
   S->FarmSite->TestFieldRoll(0.f,true); // NEAR-CONTACT-20261117: F10 forces it, any night and hour
   Tell(true,TEXT("Stay out here on foot for 60 seconds. The night's own draw is set to yes: then it comes, without any marks."),8);
  });
 });
 // A preview, like those that were here: the night's own sky has its own schedule.
 E.AddFreeform(TEXT("Sky"),TEXT("High lone track"),TEXT("the night's 22 percent, now; outdoors; about 4 minutes"),[this]
 {
  const bool bOn=M&&M->SkyVisitors&&M->SkyVisitors->DevHighTrack();
  if(!bOn){Tell(false,TEXT("Freeform only"));return;}
  Tell(true,TEXT("One point of light, very high, for four minutes. Look up. From outdoors only."));
 });
 // AGENDA-LEAVE-20261125 (s47.alien.AgendaLeaveShow, FS47SkyVisitors::StartAgendaShow): the crew's leaving and coming back over the array,
 // on its night and hour, from SARO's yard looking out along the bearing; for pictures (-S47DevSweep). Nothing kept: the night's own still comes.
 for(const int32 Show:{1,2})
 {
  const bool bLeave=Show==1;
  E.AddFreeform(TEXT("Sky"),bLeave?TEXT("Crew leaves (night 30)"):TEXT("Crew returns (night 36)"),
   bLeave?TEXT("night 30, 01:30, the yard: the lights gather over the array and go off in a fast line west-north-west; about 40 s"):TEXT("night 36, 00:30, the yard: a slow V comes in from the west-north-west and hangs over the array; about 2 minutes"),[this,Show,bLeave]
  {
   FStage Stage;Stage.Day=bLeave?S47AlienAgenda::LastNight:S47AlienAgenda::ReturnNight;Stage.From=bLeave?1.5:.5;Stage.To=bLeave?5.5:2.75;Stage.Area=TEXT("saro");
   Stage.Where=[]{return Yard();};
   Go(Stage,[this,Show,bLeave]
   {
    FVector Aim;
    if(!M->SkyVisitors||!M->SkyVisitors->StartAgendaShow(Show,true,&Aim)){Tell(false,TEXT("Only at SARO or on the road in Freeform."));return;}
    AimAt(Aim);
    Tell(true,bLeave?TEXT("The lights gather over the array, flare, and go off in a line, out one by one far off. Listen for the receiver."):TEXT("A V winks in far off and comes in slowly over the array, hangs, spreads and fades. Listen for the receiver."),8);
   });
  });
 }
 // N-79 (s47.tension.LeaveYours): the leaving over the place they followed most. Four made-up follows at one place on 254 stand in for the log for this
 // one show (the real log is set back after, nothing frozen); the log line says "bearing 254". 0 on the cvar: 305.
 E.AddFreeform(TEXT("Sky"),TEXT("Crew leaves over your place (N-79)"),TEXT("night 30, 01:30, the yard: as the leaving above, but out over the place they followed you most (here a made-up one on 254); s47.tension.LeaveYours"),[this]
 {
  FStage Stage;Stage.Day=S47AlienAgenda::LastNight;Stage.From=1.5;Stage.To=5.5;Stage.Area=TEXT("saro");
  Stage.Where=[]{return Yard();};
  Go(Stage,[this]
  {
   TArray<S47Dossier::FStudy>& Log=S47UfoTropes::Routes().Study;
   const TArray<S47Dossier::FStudy> Was=Log;
   Log.Reset();
   {const double R=FMath::DegreesToRadians(254.);
    for(int32 I=0;I<4;++I){S47Dossier::FStudy F;F.Night=16+I;F.Clock=(16+I)*86400.+80000.;F.Kind=S47Dossier::EStudy::Lamp;F.bAt=true;F.RoadX=S47Geo::SARO_IN_ROAD.X+FMath::Sin(R)*3200.;F.RoadZ=S47Geo::SARO_IN_ROAD.Z-FMath::Cos(R)*3200.;F.Place=TEXT("the place");Log.Add(F);}}
   FVector Aim;const bool bOk=M->SkyVisitors&&M->SkyVisitors->StartAgendaShow(1,true,&Aim);
   const int32 UsedDeg=bOk?S47AlienAgenda::NoFortySevenDeg(M->SkyVisitors->LeaveBearingNow(false)):0; // what the show used (a frozen one wins), read before the log is set back
   Log=Was;
   if(!bOk){Tell(false,TEXT("Only at SARO or on the road in Freeform."));return;}
   AimAt(Aim);
   Tell(true,FString::Printf(TEXT("The lights gather and go out over %03d%s. Look along the line."),UsedDeg,S47Tension::LeaveYoursOn()?TEXT(", by the place they followed most"):TEXT(" (s47.tension.LeaveYours is 0, as before)")),8);
  });
 });
 // FX-LIFT-SKY-20261125: the before and after for pictures; run one of the above, then flip this while it is up (nothing kept)
 E.AddFreeform(TEXT("Sky"),TEXT("FX lift: sky glow on / off (s47.fx.SkyGlow)"),TEXT("anywhere; flips the Niagara glow on every sky and formation light (1 the lift, 0 the sprites alone, as before)"),[this]
 {
  const int32 Now=S47FxLift::Flip(TEXT("s47.fx.SkyGlow"));
  Tell(Now>=0,Now>0?FString(TEXT("Sky glow ON: each light has the drone lights' glow and slow rays; near ones light the air round them.")):FString(TEXT("Sky glow OFF: the sprites alone, as before.")));
 });
 // SKY-FLICKER-20261125 (S47SkyFlicker.h): before (s47.fx.SkyFlicker 0, the round-2 look) and after on the lights Tom saw from SARO's yard
 // (the Director's distant lights: red, white, red) and on the crew's V; each "after" also takes a burst of frames 0.1 s apart beside the
 // sweep's pictures (skyflicker-<what>-NN.png) so the strobe, the beacons and the twinkle can be judged. Ends with every switch at 1.
 const auto SetCv=[](const TCHAR* Name,int32 V){if(IConsoleVariable* C=IConsoleManager::Get().FindConsoleVariable(Name))C->Set(V,ECVF_SetByConsole);};
 const auto Burst=[this](const FString& What,double Delay,int32 Count,double Gap)
 {
  if(SweepDir.IsEmpty())return;
  const FString Dir=SweepDir;
  After(Delay,[this,Dir,What,Count,Gap]
  {
   const TSharedPtr<double> T=MakeShared<double>(0);const TSharedPtr<int32> K=MakeShared<int32>(0);
   WaitFor([Dir,What,Count,Gap,T,K]
   {
    if(*T>=*K*Gap){FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("skyflicker-%s-%02d.png"),*What,*K),false,false);++*K;}
    *T+=FMath::Clamp(double(FApp::GetDeltaTime()),0.,.1);
    return *K>=Count;
   },Count*Gap+10.,[]{},[]{});
  });
 };
 for(const int32 On:{0,1})
  AddDev(E,TEXT("Sky"),FString::Printf(TEXT("Sky flicker: distant lights, %s"),On?TEXT("after"):TEXT("before")),
   FString::Printf(TEXT("22:00, the yard, looking at the Director's distant lights; s47.fx.SkyFlicker %d%s"),On,On?TEXT(", and a burst of frames"):TEXT("")),[this,On,SetCv,Burst]
  {
   SetCv(TEXT("s47.fx.SkyGlow"),1);SetCv(TEXT("s47.fx.SkyFlicker"),On);SetCv(TEXT("s47.fx.SkyFlare"),1);SetCv(TEXT("s47.fx.FilmNoDepth"),On);
   FStage Stage;Stage.From=EveningFrom;Stage.To=EveningTo;Stage.Area=TEXT("saro");Stage.Where=[]{return Yard();};Stage.Yaw=UE_DOUBLE_PI;
   StartDirector(TEXT("response_lights"),Stage,true,On?FString(TEXT("Sky flicker ON: the white light double-flashes, the red ones swell as beacons, the air twinkles; no dark speck.")):FString(TEXT("Sky flicker OFF: the round-2 look.")));
   if(On)Burst(TEXT("lights"),3.,12,.1);
  });
 E.AddFreeform(TEXT("Sky"),TEXT("Sky flicker: crew returns, after"),TEXT("night 36, 00:30, the yard: the slow V over the array with s47.fx.SkyFlicker 1, and a burst of frames"),[this,SetCv,Burst]
 {
  SetCv(TEXT("s47.fx.SkyGlow"),1);SetCv(TEXT("s47.fx.SkyFlicker"),1);SetCv(TEXT("s47.fx.SkyFlare"),1);SetCv(TEXT("s47.fx.FilmNoDepth"),1);
  FStage Stage;Stage.Day=S47AlienAgenda::ReturnNight;Stage.From=.5;Stage.To=2.75;Stage.Area=TEXT("saro");Stage.Where=[]{return Yard();};
  Go(Stage,[this,Burst]
  {
   FVector Aim;
   if(!M->SkyVisitors||!M->SkyVisitors->StartAgendaShow(2,true,&Aim)){Tell(false,TEXT("Only at SARO or on the road in Freeform."));return;}
   AimAt(Aim);
   Tell(true,TEXT("Sky flicker ON on the crew's V: strobes, a beacon or two, the air's twinkle, sparkles and the flare on each flash."),8);
   Burst(TEXT("crew"),2.5,12,.1);
  });
 });
}

// ---- the highway ----
void FS47DevFreeform::StartHighway(bool bNorth,bool bFollow,bool bQuiet)
{
 auto* F=Session();
 if(!F||!M->HighwayUfo||!M->World){Tell(false,TEXT("Freeform only"));return;}
 ClearRunning();
 // StartTrip does nothing while a truck is driven: south after north kept the north-bound trip, and its encounter went north
 // (sweep of 9 November). Out of the cab first, as Go does.
 if(M->World->bDriving)M->World->StopDriving();
 ToHour(SmallFrom,SmallTo);
 // Clears its rest, which the encounter asks for: the save it holds is only this test run's.
 M->HighwayUfo->Begin(nullptr);
 // Its own lane either way, ahead of the open stretch.
 const double StartX=bNorth?1.8:-1.8,StartZ=bNorth?1700.:620.;
 FS47TripOpts O;O.AtPos=FVector(8000+StartX,S47RoadTerrain::SurfaceY(StartX,StartZ),StartZ);O.AtHeading=bNorth?0.:UE_DOUBLE_PI;O.Leg=TEXT("road");
 M->World->StartTrip(TEXT("road"),TEXT("diner"),O);
 M->World->TestInput=[this]{FS47DriveIn I;auto* D=M&&M->World?M->World->CabDrive():nullptr;if(D)I.Throttle=D->Speed<14?1:0;return I;};
 WaitFor([this]{auto* D=M->World?M->World->CabDrive():nullptr;return D&&M->World->bDriving&&!M->World->bBusy&&D->Speed>1;},12,[this,bFollow,bNorth,bQuiet]
 {
  if(M->World)M->World->TestInput=nullptr;
  if(!M->HighwayUfo||!M->HighwayUfo->Force(bFollow)){Tell(false,TEXT("the road is not clear for it: another encounter, or no room ahead"));return;}
  if(!bQuiet)Tell(true,FString::Printf(TEXT("%s, 03:12. %s You are driving: steering and brakes are yours."),bNorth?TEXT("North"):TEXT("South"),bFollow?TEXT("The light follows you."):TEXT("A sheriff's car comes after the light.")),8);
 },[this]{if(M->World)M->World->TestInput=nullptr;Tell(false,TEXT("the truck did not get going on the road"));});
}

void FS47DevFreeform::AddHighway(FS47DevEvents& E)
{
 static const TCHAR* const G=TEXT("Highway");
 // N-53 (s47.anchor.InspectorCar): night 25 on the highway abreast of wagon 23 (the anchor's Seat); the light searching round the wagon shows
 // by the act's own rules (once a night, its loud book), and with it the inspector's car, door open, radio on. Drive or walk the 300 m out
 // to the flat for the car and his notebook by the door. The second line: night 26, as if the light had shown on 25 in this game.
 for(const bool bAfter:{false,true})
 E.AddFreeform(G,bAfter?TEXT("Inspector's car at wagon 23, the night after (26)"):TEXT("Inspector's car at wagon 23 (night 25)"),
  bAfter?TEXT("night 26, 23:10, on foot 25 m from the car: shut, dark and silent; marks this game's light at the wagon as seen on 25"):TEXT("night 25, 23:10, on the highway abreast of wagon 23; the light at the wagon, then the car by it"),[this,bAfter]
 {
  FStage Stage;Stage.Day=bAfter?S47AnchorActs::InspectorNight+1:S47AnchorActs::InspectorNight;Stage.From=23.15;Stage.To=23.4;Stage.Area=TEXT("road");
  Stage.Where=[bAfter]
  {
   const S47RoadAnchors::FAnchor& A=S47RoadAnchors::Get(S47RoadAnchors::EAnchor::Wagon23);
   double X=A.SeatX,Z=A.SeatZ;
   if(bAfter){S47AnchorActs::InspectorCarRoad(X,Z);X+=X<0?25.:-25.;}
   const FVector P=S47OpenLand::FromRoad(TEXT("road"),X,Z);return FVector2D(P.X,P.Z);
  };
  Go(Stage,[this,bAfter]
  {
   auto* F=Session();if(!F||!M->Player)return;
   const S47RoadAnchors::FAnchor& A=S47RoadAnchors::Get(S47RoadAnchors::EAnchor::Wagon23);
   double X=0,Z=0;S47AnchorActs::InspectorCarRoad(X,Z);
   const FVector Car=S47OpenLand::FromRoad(TEXT("road"),bAfter?X:A.StageX,bAfter?Z:A.StageZ);
   AimAt(FVector(Car.X,M->Player->FloorY+(bAfter?.6:8.),Car.Z));
   const int32 Night=FS47FreeformSession::NightOf(F->Clock());
   if(!S47AnchorActs::InspectorCarOn()||!S47RoadAnchors::On()){Tell(false,TEXT("s47.anchor.InspectorCar or s47.anchor.Road is 0: no car (the light alone, or nothing)"));return;}
   if(bAfter)
   {
    if(Night>S47AnchorActs::InspectorLastNight){Tell(false,TEXT("This game is past night 28: the car is gone"));return;}
    S47AnchorActs::MarkAct25Shown(F->Seed());
    Tell(true,TEXT("Night 26 by the flat: the inspector's car still stands by wagon 23, door shut, dark, silent. His notebook lies open by the driver's door."),9);
    return;
   }
   if(Night!=S47AnchorActs::InspectorNight){Tell(false,TEXT("This game is past night 25: the car comes only with the light on night 25"));return;}
   if(S47AnchorActs::Act25Shown(F->Seed())){Tell(true,TEXT("The light at the wagon has already come tonight: the car stands by it now, door open, radio on. Go out to the flat."),9);return;}
   Tell(true,TEXT("Night 25 abreast of wagon 23. Wait here: the light comes round the wagon, and the inspector's car stands by it. Then go out to the flat."),9);
  });
 });
 // N-60 (s47.anchor.CairnSouth): night 28, 03:30, on foot 2 m north of the cairn (road:cairn_rise's Stage), facing north; marks this game's
 // act on the rise as shown and over, and forgets that the pale one has stood (once a game). It comes south of the cairn out of view: turn round.
 E.AddFreeform(G,TEXT("Pale one south of the cairn (night 28)"),TEXT("night 28, 03:30, at the cairn facing north; the act on the rise marked over; turn round slowly"),[this]
 {
  FStage Stage;Stage.Day=S47AnchorActs::SouthNight;Stage.From=3.5;Stage.To=3.7;Stage.Area=TEXT("road");
  Stage.Where=[]
  {
   const S47RoadAnchors::FAnchor& A=S47RoadAnchors::Get(S47RoadAnchors::EAnchor::CairnRise);
   const FVector P=S47OpenLand::FromRoad(TEXT("road"),A.StageX,A.StageZ-2.);return FVector2D(P.X,P.Z);
  };
  Go(Stage,[this]
  {
   auto* F=Session();if(!F||!M->Player)return;
   const S47RoadAnchors::FAnchor& A=S47RoadAnchors::Get(S47RoadAnchors::EAnchor::CairnRise);
   const FVector North=S47OpenLand::FromRoad(TEXT("road"),A.StageX,A.StageZ-30.);
   AimAt(FVector(North.X,M->Player->FloorY+1.5,North.Z));
   if(!S47AnchorActs::CairnSouthOn()||!S47RoadAnchors::On()){Tell(false,TEXT("s47.anchor.CairnSouth or s47.anchor.Road is 0: nothing comes"));return;}
   if(FS47FreeformSession::NightOf(F->Clock())!=S47AnchorActs::SouthNight){Tell(false,TEXT("This game is past night 28: it comes only on night 28"));return;}
   S47AnchorActs::MarkRiseShown(F->Seed(),true);
   Tell(true,TEXT("Night 28 at the cairn, where he stood. Turn round slowly and look south down the slope."),9);
  });
 });
 for(const bool bNorth:{true,false})for(const bool bFollow:{false,true})
  E.AddFreeform(G,FString::Printf(TEXT("%s: %s"),bNorth?TEXT("North"):TEXT("South"),bFollow?TEXT("the light follows you"):TEXT("sheriff follows the light")),TEXT("03:12, in the truck at speed on the open road"),[this,bNorth,bFollow]{StartHighway(bNorth,bFollow);});
 E.AddFreeform(G,TEXT("On the road, the night's own rule"),TEXT("03:12, north-bound; it comes on the open stretch unless it has had its three nights"),[this]
 {
  auto* F=Session();if(!F||!M->World){Tell(false,TEXT("Freeform only"));return;}
  ClearRunning();if(M->World->bDriving)M->World->StopDriving();ToHour(SmallFrom,SmallTo);M->HighwayUfo->Begin(nullptr);
  const double StartX=1.8,StartZ=1700.;
  FS47TripOpts O;O.AtPos=FVector(8000+StartX,S47RoadTerrain::SurfaceY(StartX,StartZ),StartZ);O.AtHeading=0.;O.Leg=TEXT("road");
  M->World->StartTrip(TEXT("road"),TEXT("diner"),O);
  Tell(true,TEXT("You have the truck. Drive north: the open stretch is about 50 m ahead."),6);
 });
 // N-93: the northbound lane outside Caliche, just beyond the diner's turnoff as in the d278 report.
 // Sweep both views at the same hour with the game's current fog settings.
 for (const bool bMoving : { true, false })
 {
  AddDev(E, TEXT("Highway (windscreen)"),
   bMoving ? TEXT("Windscreen near Caliche: driving") : TEXT("Windscreen near Caliche: stopped"),
   bMoving ? TEXT("19:18, northbound near the diner, headlamps on. Steer and brake once under way.")
           : TEXT("19:18, stopped near the diner, looking north through the windscreen with the headlamps on."),
   [this, bMoving]
  {
   if (!DevRun() || !Session() || !M->World) { Tell(false, TEXT("Use a Freeform test run.")); return; }
   ClearRunning();
   if (M->World->bDriving) M->World->StopDriving();
   ToHour(19.30, 19.35);
   constexpr double LaneX = 1.8;
   constexpr double RoadZ = 1900.0;
   FS47TripOpts Trip;
   Trip.AtPos = S47Legs::ORIGINS(TEXT("road")) + FVector(LaneX, S47RoadTerrain::SurfaceY(LaneX, RoadZ), RoadZ);
   Trip.AtHeading = 0.0;
   Trip.Leg = TEXT("road");
   Trip.bFree = true;
   M->World->StartTrip(TEXT("road"), FString(), Trip);
   if (bMoving)
   {
    M->World->TestInput = [this]
    {
     FS47DriveIn Input;
     if (const FS47DriveController* Drive = M->World->CabDrive()) Input.Throttle = Drive->Speed < 13.0 ? 1.0 : 0.0;
     return Input;
    };
   }
   WaitFor([this, bMoving]
   {
    if (!M->World || !M->World->bDriving || M->World->bBusy) return false;
    const FS47DriveController* Drive = M->World->CabDrive();
    const FS47Truck* Truck = M->World->CabTruck();
    return Drive && Truck && Truck->Beam() > .5 && (bMoving ? Drive->Speed > 9.0 : FMath::Abs(Drive->Speed) < .4);
   }, 14.0, [this, bMoving]
   {
    // Keep the truck moving until the sweep has captured this view. In the F10 menu, hand it to the player.
    if (SweepDir.IsEmpty()) M->World->TestInput = nullptr;
    const FS47DriveController* Drive = M->World->CabDrive();
    int32 Volumes = 0;
    const float GroundFog = S47Atmos::GroundNightNow(&Volumes);
    Tell(true, FString::Printf(TEXT("Windscreen %s at %s, headlamps on, %.1f m/s, ground mist %.2f (%d volumes), beam scatter %.2f."),
     bMoving ? TEXT("driving") : TEXT("stopped"), *M->Story->ClockText(), Drive->Speed, GroundFog, Volumes, S47Atmos::HeadlightScatter()), 6.0);
   }, [this]
   {
    if (M->World) M->World->TestInput = nullptr;
    Tell(false, TEXT("Could not get the truck into position with its headlamps on."));
   });
  });
 }
 // FX-LIFT-R2-20261125: the craft in frame for pictures, before (s47.fx.UfoLift 0) and after (1). Round 1's highway pictures were taken the
 // moment the encounter began, the craft a speck 460 m up the road; a held pass from the truck never came close. So the presentation
 // every craft shares (FS47UfoPresentation) hangs still over SARO's yard at 03:12, 26 m ahead and 15 m up, beam down, for 4 s,
 // the view on it. Dev only: the craft stays until the next of these lines (or the world goes). Ends with 1.
 for(const int32 On:{0,1})
  E.AddFreeform(TEXT("Highway (lift)"),FString::Printf(TEXT("FX lift: the craft close, %s"),On?TEXT("after"):TEXT("before")),FString::Printf(TEXT("03:12, the yard: the shared craft hangs 26 m ahead, beam down; s47.fx.UfoLift %d"),On),[this,On]
  {
   if(IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.fx.UfoLift")))V->Set(On,ECVF_SetByConsole);
   FStage Stage;Stage.From=SmallFrom;Stage.To=SmallTo;Stage.Area=TEXT("saro");Stage.Where=[]{return Yard();};Stage.Yaw=UE_DOUBLE_PI;
   Go(Stage,[this,On]
   {
    static TSharedPtr<FS47UfoPresentation> Craft;
    if(Craft)Craft->Hide();
    if(!M->Web||!M->Player){Tell(false,TEXT("no world"));return;}
    Craft=MakeShared<FS47UfoPresentation>(M->Web);
    if(!Craft->Prepare()){Tell(false,TEXT("the craft could not be made"));return;}
    const double Yaw=M->Player->Yaw;
    const FVector Fwd(-FMath::Sin(Yaw),0,-FMath::Cos(Yaw));
    const FVector Ground=FVector(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z)+Fwd*26.;
    const FVector At=Ground+FVector(0,15,0);
    const TSharedPtr<double> T=MakeShared<double>(0);
    const TWeakPtr<FS47UfoPresentation> W=Craft;
    WaitFor([this,W,T,At,Ground,Fwd]
    {
     const TSharedPtr<FS47UfoPresentation> C=W.Pin();if(!C)return true;
     *T+=FMath::Clamp(double(FApp::GetDeltaTime()),0.,.1);
     FS47UfoPresentation::FFrame F;F.Position=At;F.GroundTarget=Ground;F.Forward=Fwd;F.Seconds=*T;F.Width=9;F.Opacity=1;F.Beam=1;F.NearWhite=.3;
     C->Show(F);
     AimAt(At+FVector(0,-4,0));
     return *T>4.;
    },20,[this,On]{Tell(true,FString::Printf(TEXT("The craft over the yard, 15 m up, beam down: s47.fx.UfoLift %d (%s)."),On,On?TEXT("the lift"):TEXT("as before")),8);},[this]{Tell(false,TEXT("the craft did not hold"));});
   });
  });
 // FX-LIFT-SKY-20261125: before and after on the craft (start one above, flip while it is over the road)
 E.AddFreeform(G,TEXT("FX lift: the craft on / off (s47.fx.UfoLift)"),TEXT("anywhere; flips the craft's Niagara, its cone in the fog, its dust and the Lumen bounce (1 the lift, 0 as before); every craft: highway, close pass, abduction, cow lift"),[this]
 {
  const int32 Now=S47FxLift::Flip(TEXT("s47.fx.UfoLift"));
  Tell(Now>=0,Now>0?FString(TEXT("Craft lift ON: rim lights and beam in Niagara, the cone stands in the fog, dust rises, the ground light bounces.")):FString(TEXT("Craft lift OFF: the meshes and planes as before.")));
 });
}

// ---- taken ----
void FS47DevFreeform::AddTaken(FS47DevEvents& E)
{
 static const TCHAR* const G=TEXT("Taken: every way");
 // N-17 (s47.town.Witness17): night 17, 22:30, on the diner's lot looking across at the pumps: the attendant walks out under the light
 // and, looked at 2 s, is taken (back on day 19). N-49: F10 forces it (S47TownAnchors::DevWitness); the night's own act stays once a night.
 E.AddFreeform(G,TEXT("Witness: the attendant under the light (night 17)"),TEXT("night 17, 22:30, the diner's lot; look at the pumps 2 s"),[this]
 {
  FStage Stage;Stage.Day=S47TownAnchors::WitnessNight;Stage.From=22.5;Stage.To=23;Stage.Area=TEXT("diner");
  Stage.Where=[]{const S47TownAnchors::FAnchor& A=S47TownAnchors::Get(S47TownAnchors::EAnchor::GasForecourt);const FVector P=S47OpenLand::FromRoad(TEXT("diner"),A.SeatX,A.SeatZ);return FVector2D(P.X,P.Z);};
  Go(Stage,[this]
  {
   if(!M->Player)return;
   if(const S47TownDay::FSpot* Pumps=S47TownDay::Spot(TEXT("gas.pumps")))AimAt(FVector(Pumps->X,M->Player->FloorY+3.,Pumps->Z));
   // N-49 (d269 picture 05: refused as "already come tonight" by the night's own act the move had started, the picture after the moment):
   // F10 forces it (a second press the same night too; the night's own act stays once a night), looks up between the light and the man,
   // and waits for the moment itself: the picture is taken with the light sunk over him and its beam full, before he is gone
   FString Why;
   if(!S47TownAnchors::DevWitness(M,Why)){Tell(false,Why);return;}
   WaitFor([this]{FVector L,Feet;double T=-1;if(!S47TownAnchors::WitnessView(L,Feet,T))return false;AimAt(FMath::Lerp(Feet,L,.6));return T>=0;},60.,
    [this]
    {
     WaitFor([]{FVector L,Feet;double T=-1;return S47TownAnchors::WitnessView(L,Feet,T)&&T>=S47TownAnchors::WitnessPictureS;},4., // (the beam near full, .45 s before he is gone)
      [this]{Tell(true,TEXT("Night 17 from the diner's lot: the attendant walked out to the pumps under the light; looked at, it sinks over him and its beam comes down."),9);},
      [this]{Tell(false,TEXT("the light began to sink but the moment did not come"),9);});
    },
    [this]
    {
     FVector L,Feet;double T=-1;
     Tell(false,S47TownAnchors::WitnessView(L,Feet,T)?FString(TEXT("the light is over the pumps, but in 60 s he never stood under it while it was looked at")):FString(TEXT("the light over the pumps never came (see the log's 'town anchor' lines)")),9);
    });
  });
 });
 // N-52 (s47.town.Refuge29): night 29, 23:30, in the cinema's lobby facing its doors: the marquee's light is up, nobody is taken
 // inside, and the three lights hold outside the glass; the player 3.5 m from the doors, they stop before them, low and bright
 E.AddFreeform(G,TEXT("Refuge: the cinema on night 29"),TEXT("night 29, 23:30, in the Plaza cinema's lobby facing the doors; the lights wait outside the glass"),[this]
 {
  FStage Stage;Stage.Day=S47TownAnchors::RefugeNight;Stage.From=23.5;Stage.To=24;Stage.Area=TEXT("road");Stage.Yaw=-UE_DOUBLE_HALF_PI; // (facing east, out through the doors)
  Stage.Where=[]{const S47TownAnchors::FDef& D=S47TownAnchors::Def(S47TownAnchors::EAnchor::PlazaMarquee);const FVector P=S47OpenLand::FromRoad(TEXT("road"),D.StageX-3.5,D.StageZ);return FVector2D(P.X,P.Z);};
  Go(Stage,[this]
  {
   FString Why;
   if(!S47TownAnchors::DevRefuge(M,Why)){Tell(false,Why);return;}
   WaitFor([this]{FVector L;double Lean=0;if(!S47TownAnchors::RefugeView(L,Lean))return false;AimAt(L);return Lean>=.8;},30.,
    [this]{Tell(true,TEXT("Night 29 in the cinema's lobby: the lights stopped outside the doors, low and bright, looking in. Nobody is taken in here; step out and they close in."),9);},
    [this]
    {
     FVector L;double Lean=0;
     Tell(false,S47TownAnchors::RefugeView(L,Lean)?FString::Printf(TEXT("the lights hold outside, but never came to the doors (attention %.2f)"),Lean):FString(TEXT("no hold: not inside the cinema, or the marquee's light is not up (see the log's 'refuge29' lines)")),9);
    });
  });
 });
 for(int32 Who=0;Who<3;++Who)
 {
  const FString Name=TakerNames[Who];
  E.AddFreeform(G,FString::Printf(TEXT("%s: a light over you, on foot"),*Name),TEXT("03:12, yard; 8 seconds to read it and go"),[this,Who,Name]
  {
   FStage Stage;Stage.From=SmallFrom;Stage.To=SmallTo;Stage.Area=TEXT("saro");Stage.Where=[]{return Yard();};Stage.Yaw=UE_DOUBLE_PI;
   Go(Stage,[this,Who,Name]
   {
    auto* F=Session();if(!F||!F->Taken||!M->Player)return;
    const FVector Over(M->Player->Pos.X-FMath::Sin(M->Player->Yaw)*22,M->Player->FloorY,M->Player->Pos.Z-FMath::Cos(M->Player->Yaw)*22);
    if(!F->Taken->BeginOver(ES47Taker(Who),TEXT("the yard"),Over,true)){Tell(false,TEXT("already taken, or under a roof"));return;}
    Tell(true,TEXT("A light stands ahead of you, and in 8 seconds it starts to walk. Distance, a wall or waiting it out gets you clear."));
   });
  });
  E.AddFreeform(G,FString::Printf(TEXT("%s: through the roof, indoors"),*Name),TEXT("03:12, control room; steps, then the light"),[this,Who,Name]
  {
   FStage Stage;Stage.From=SmallFrom;Stage.To=SmallTo;Stage.Area=TEXT("saro");Stage.Where=[]{return ControlRoom();};Stage.Yaw=UE_DOUBLE_PI;
   Go(Stage,[this,Who,Name]
   {
    auto* F=Session();if(!F||!F->Taken)return;
    if(!F->Taken->Begin(ES47Taker(Who),TEXT("the control room"),false,true)){Tell(false,TEXT("being taken already"));return;}
    Tell(true,TEXT("Steps over the roof, then the light through the window. A wall away from it gets you clear."));
   });
  });
  E.AddFreeform(G,FString::Printf(TEXT("%s: reached by a body"),*Name),TEXT("03:12, yard; past any warning, straight to losing the time"),[this,Who,Name]
  {
   FStage Stage;Stage.From=SmallFrom;Stage.To=SmallTo;Stage.Area=TEXT("saro");Stage.Where=[]{return Yard();};Stage.Yaw=UE_DOUBLE_PI;
   Go(Stage,[this,Who,Name]
   {
    auto* F=Session();if(!F||!F->Taken)return;
    const auto& Terms=FS47Taken::Terms(ES47Taker(Who));
    // FF-FARM-MISSING-TIME-01: the span Apply will write, by the week (s47.taken.WeekLength), not the kind's bare one.
    const double Scale=S47TakenWake::LengthScale(ES47Taker(Who),FS47FreeformSession::NightOf(F->Clock()));
    if(!F->Taken->TakeNow(ES47Taker(Who),TEXT("the yard"),true)){Tell(false,TEXT("being taken already"));return;}
    Tell(true,FString::Printf(TEXT("Taken now by the %s: %.0f to %.0f minutes gone."),*Name,Terms.MinMinutes*Scale,Terms.MaxMinutes*Scale));
   });
  });
 }
 // FF-FARM-MISSING-TIME-01 (S47TakenWake.h, its shot list): taken on the street in front of the Plaza at 03:12, forced past the gate, the
 // night counted as the line says; the picture a moment after the screen comes back, while they are still on the ground.
 {
  static const TCHAR* const GW=TEXT("Taken: waking in town");
  struct FWakeLine{const TCHAR* Label;const TCHAR* Hint;int32 Who;int32 Place;int32 Night;};
  static const FWakeLine WakeLines[]={
   {TEXT("Caliche, week 2: the floor of the nearest"),TEXT("03:12, in front of the Plaza, night 10, the small ones"),0,int32(S47TakenWake::EPlace::Floor),10},
   {TEXT("Caliche, week 3: a back room"),TEXT("03:12, in front of the Plaza, night 17, the small ones"),0,int32(S47TakenWake::EPlace::Back),17},
   {TEXT("Caliche, week 4: the cemetery"),TEXT("03:12, in front of the Plaza, night 24, the small ones"),0,int32(S47TakenWake::EPlace::Cemetery),24},
   {TEXT("Caliche, week 4: room 6 at the Sierra"),TEXT("03:12, in front of the Plaza, night 24; room 6 bound for the line as the Reyes lines bind it (the graves only with s47.motel.Room6 0 or no back road at the court)"),0,int32(S47TakenWake::EPlace::Motel),24},
   {TEXT("Caliche, the crab: the cemetery"),TEXT("03:12, in front of the Plaza, night 12, the crab, the week's own draw"),1,-1,12},
  };
  // N-64 (s47.geiger.BodyKeeps): the counter reads you. Came to 20 h ago; walk to the OPS chair or the cot (the morning after) and hold it still to the sleeve.
  E.AddFreeform(GW,TEXT("Counter: came to 20 h ago (sleeve, OPS chair, cot)"),TEXT("SARO yard, counter in hand; hold it still to the sleeve, then to the OPS chair and the cot; log: S47: geiger: the sleeve / the chair at OPS reads over the station"),[this]
  {
   FStage Stage;Stage.From=SmallFrom;Stage.To=SmallTo;Stage.Area=TEXT("saro");Stage.Where=[]{return Yard();};Stage.Yaw=UE_DOUBLE_PI;
   Go(Stage,[this]
   {
    auto* F=Session();if(!F||!F->Happenings){Tell(false,TEXT("Freeform only"));return;}
    Tell(F->Happenings->DevBodyKeeps(20.),S47Geiger::BodyKeeps()?TEXT("Came to 20 h ago: the sleeve reads over background held still, the chair and the cot over the station."):TEXT("s47.geiger.BodyKeeps is 0: the sleeve reads for the first hour only."));
   });
  });
  // N-70 (s47.hive.SurveyCopy): your own counter survey, laid out in stones. A 14-reading survey is kept at the first land place (night 9); night 10, 22:30, beside it.
  E.AddFreeform(GW,TEXT("Counter: your survey copied in stones (night 10)"),TEXT("night 10, 22:30, on the land beside the first place; walk in with the lamp on: one small stone on each of 14 measured points, the counter ticks a little over a stone; log: S47: hive: the player's survey at <id> laid out in stones (14 readings)"),[this]
  {
   auto* F=Session();if(!F||!F->Happenings){Tell(false,TEXT("Freeform only"));return;}
   if(!S47Hive::SurveyCopyOn()){Tell(false,TEXT("s47.hive.SurveyCopy is 0 (or s47.hive.MemoryGrow / PlaceMemory): no survey is kept and no stones are laid"));return;}
   FString Id;FVector2D At;
   if(!F->Happenings->DevSurveyCopy(Id,At)){Tell(false,TEXT("no place on the land"));return;}
   FStage Stage;Stage.Day=10;Stage.From=22.5;Stage.To=23.;Stage.Area=TEXT("road");Stage.Where=[At]{return At;};Stage.Yaw=UE_DOUBLE_PI;
   Go(Stage,[this,Id]{Tell(true,FString::Printf(TEXT("A survey of 14 readings was kept at %s on night 9. Walk toward the place with the lamp on and the counter up."),*Id));});
  });
  // N-81 (s47.hive.SaroSurvey): your survey laid out in stones on SARO's gravel, by the control room's door. Night 23, 22:30, at the yard.
  E.AddFreeform(GW,TEXT("Counter: your survey on SARO's gravel (night 23)"),TEXT("night 23, 22:30, SARO yard: a 14-reading survey is kept and laid in small stones by the control room's door; walk out with the lamp; log: S47: hive: the player's survey laid out on SARO's gravel (14 readings, night 23)"),[this]
  {
   auto* F=Session();if(!F||!F->Happenings||!F->Places){Tell(false,TEXT("Freeform only"));return;}
   if(!S47Hive::SaroSurveyOn()){Tell(false,TEXT("s47.hive.SaroSurvey is 0 (or SurveyCopy / MemoryGrow / PlaceMemory): no stones are laid"));return;}
   FString Id;FVector2D At;
   if(!F->Happenings->DevSurveyCopy(Id,At)){Tell(false,TEXT("no place on the land"));return;}
   FStage Stage;Stage.Day=23;Stage.From=22.5;Stage.To=23.;Stage.Area=TEXT("saro");Stage.Where=[]{return Yard();};Stage.Yaw=UE_DOUBLE_PI;
   Go(Stage,[this]
   {
    auto* G=Session();
    Tell(G&&G->Places&&G->Places->LaySaroSurvey(G->Clock(),FS47FreeformSession::NightOf(G->Clock())),TEXT("The survey lies in stones on the gravel by the control room's door. Walk out with the lamp on."));
   });
  });
  for(const FWakeLine& L:WakeLines)
  {
   const FWakeLine Line=L;
   E.AddFreeform(GW,Line.Label,Line.Hint,[this,Line]
   {
    // WAKE-ROOM6-F10 (d184: this line woke among the graves, "no room 6 to come to here"): room 6 is bound by FS47Predecessor::Step,
    // which runs only while the rules are live, and an F10 run is a dev run (FS47FreeformSession::LiveFlow), so room 6 was never bound
    // and Room6Wakes was false. In play it is bound from the first frame after the first shift. The line switches the predecessor on as
    // the "Reyes: the trail" lines do (TestOn: no key given, nothing saved), so its Step binds room 6 while the stage is set.
    const bool bRoom6=Line.Place==int32(S47TakenWake::EPlace::Motel);
    if(bRoom6)if(auto* F=Session())if(F->Predecessor&&FS47Predecessor::Room6On())F->Predecessor->TestOn();
    FStage Stage;Stage.From=SmallFrom;Stage.To=SmallTo;Stage.Area=TEXT("diner");
    // On the street in front of the Plaza (the place list's own front for it), facing its doors.
    const auto Front=[this](bool bDoor)->FVector
    {
     auto* F=Session();FVector At=S47OpenLand::FromRoad(TEXT("road"),bDoor?-15.:-9.,bDoor?2164.6:2164.);
     if(F&&F->EventPlaces){FVector P=FVector::ZeroVector;if(bDoor)F->EventPlaces->EntryNow(TEXT("cinema"),P);else F->EventPlaces->AtNow(TEXT("cinema"),P);if(!P.IsZero()&&!P.ContainsNaN())At=P;}
     return At;
    };
    Stage.Where=[Front]{const FVector At=Front(false);return FVector2D(At.X,At.Z);};
    {const FVector At=Front(false),Door=Front(true);Stage.Yaw=FMath::Atan2(-(Door.X-At.X),-(Door.Z-At.Z));}
    Go(Stage,[this,Line,bRoom6]
    {
     auto* F=Session();if(!F||!F->Taken){Tell(false,TEXT("Freeform only"));return;}
     FS47Taken& Tk=*F->Taken;
     const FString Was=Tk.LastNote();
     Tk.DevNight=Line.Night;
     if(Line.Place>=0)Tk.DevWake=uint8(Line.Place);else Tk.DevWake.Reset();
     if(!Tk.TakeNow(ES47Taker(Line.Who),TEXT("The street in front of the Plaza"),true)){Tk.DevWake.Reset();Tk.DevNight=0;Tell(false,TEXT("being taken already"));return;}
     WaitFor([this,Was]{auto* G=Session();return G&&G->Taken&&!G->Taken->Busy()&&G->Taken->LastNote()!=Was;},40,[this,bRoom6]
     {
      After(1.4,[this,bRoom6]
      {
       auto* G=Session();const FString W=G&&G->Taken?G->Taken->WokeIn():FString();
       // (room 6's line fails when it ends anywhere else, and says why room 6 could not be had)
       if(bRoom6&&!W.Contains(TEXT("room 6")))
       {
        const FString Why=!FS47Predecessor::Room6On()?FString(TEXT("s47.motel.Room6 is 0")):!G||!G->Predecessor?FString(TEXT("no predecessor in this session"))
         :!G->Predecessor->Room6Wakes(true)?FString(TEXT("room 6 not bound, or no back road at the court (the log's \"S47: predecessor: room 6 bound\" line says which)")):FString(TEXT("room 6 was there, the waking did not take it"));
        Tell(false,FString::Printf(TEXT("came to %s, not room 6: %s"),W.IsEmpty()?TEXT("where they stood"):*W,*Why));
        return;
       }
       Tell(!W.IsEmpty(),W.IsEmpty()?FString(TEXT("came to where they stood: none of the four, the graves or room 6 to be had here")):TEXT("came to ")+W);
      });
     },[this]{Tell(false,TEXT("the taking did not end within 40 s"));});
    });
   });
  }
 }
}

// ---- afterwards ----
void FS47DevFreeform::StartFieldTest(int32 Test)
{
 auto* F=Session();
 if(!F||!F->CaseField||!DevRun()){Tell(false,DevRun()?TEXT("Freeform only"):NoDevRun);return;}
 ClearRunning();
 const auto* Visitors=F->CaseFile().Get(2);
 // The case has to be open for a test to be planned: this test run's board gets one.
 if(!Visitors||!Visitors->bOpen)
 {
  int32 Seed=1;FS47FreeformCases Cases;for(;Seed<1000;++Seed){Cases.Reset(Seed);if(Cases.Get(2)->Truth==1)break;}
  if(Seed>=1000||!Cases.Open(2,1,F->Clock())){Tell(false,TEXT("the case could not be opened here"));return;}
  auto State=S47J::Read(S47J::Write(F->Save()));S47J::Set(State,TEXT("jobSeed"),Seed);S47J::Set(State,TEXT("tutorial"),0);S47J::Set(State,TEXT("cases"),Cases.Save());
  F->Begin(State,false);
 }
 FStage Stage;Stage.From=20;Stage.To=23;Stage.Area=TEXT("saro");
 // T16-11: a step out from the roof ladder (S47CaseFieldTests: x 5.85, its rungs at z -4.98), facing it and the wall; no longer in it
 Stage.Where=[Test]{return Test==0?FVector2D(5.85,-6.1):FVector2D(-1.,-20.);};
 if(Test==0){Stage.Yaw=PI;Stage.Pitch=.25;}
 Go(Stage,[this,Test]
 {
  auto* S=Session();if(!S||!S->CaseField)return;
  if(!S->PlanCaseTest(2,Test)&&S->PlannedFieldTest(2)!=Test){Tell(false,TEXT("that case will not plan this test now"));return;}
  if(!S->CaseField->Prepared()&&!S->CaseField->Prepare(Test)){Tell(false,TEXT("not close enough to prepare it, or it is already spoiled"));return;}
  double From=0,To=0;
  if(!S->CaseField->Window(From,To)){Tell(false,TEXT("prepared, but no window came of it"));return;}
  S->TestAdvance(FMath::Max(0.,From+60-S->Clock()));
  Tell(true,FString::Printf(TEXT("%s, prepared. The window is on now, until %s. It is measured from where you stand."),Test==0?TEXT("Roof listening"):TEXT("The gate"),*ClockText(To)),8);
 });
}

void FS47DevFreeform::AddAfter(FS47DevEvents& E)
{
 static const TCHAR* const G=TEXT("Afterwards and leads");
 // N-91 BODY-BUDGET-20261205 (s47.body.Budget): tonight's body budget after a taking
 E.AddFreeform(G,TEXT("Body budget tonight (N-91)"),TEXT("the nights T+1 to T+3 after a taking: how many body beats were told tonight of the cap (2, 2, 1), which, whether a slot is kept for the echo, and which felt channels are on; log \"S47: body budget:\""),[this]
 {
  auto* F=Session();if(!F||!F->Aftermath){Tell(false,TEXT("Freeform only"));return;}
  Tell(true,TEXT("Body budget: ")+F->Aftermath->BudgetReadout(),10);
 });
 E.AddFreeform(G,TEXT("The ringing comes back (N-63)"),TEXT("Taken last night, dead air now: within 3 s the high ringing again, 4 s, softer; log \"S47: body: the ringing again\""),[this]
 {
  auto* F=Session();if(!F||!F->Aftermath){Tell(false,TEXT("Freeform only"));return;}
  if(!S47TakenWake::RingBackOn()){Tell(false,TEXT("s47.body.RingBack is 0"));return;}
  F->Aftermath->DevRingBack();
  Tell(true,TEXT("Dead air for 8 s: the ringing comes back in the quiet, softer, about four seconds."),6);
 });
 for(int32 Who=0;Who<3;++Who)
  E.AddFreeform(G,FString::Printf(TEXT("After being taken by the %s"),TakerNames[Who]),TEXT("OPS clock stuck for a day; a line in your notes you did not write (none for Roswell)"),[this,Who]
  {
   auto* F=Session();if(!F||!F->Aftermath){Tell(false,TEXT("Freeform only"));return;}
   F->Aftermath->TestDice(0.f,1.f);
   F->Aftermath->AfterTaken(Who,F->Clock()-2*3600.);
   F->Aftermath->TestDice(-1.f,-1.f);
   Tell(true,F->Aftermath->LastLine().IsEmpty()?FString(TEXT("OPS stands at the last time you are sure of, until you have been on it a few seconds. No new line.")):TEXT("OPS stands at the last time you are sure of. And in your notes: ")+F->Aftermath->LastLine(),8);
  });
 // N-73 (s47.body.Nosebleed): the nose bleeds again, once a night, for three nights after a taking when something comes near
 E.AddFreeform(G,TEXT("Nosebleed again"),TEXT("as if taken last night and a figure seen 12 m off: the blood line, a sample for an hour, drops in the notebook"),[this]
 {
  auto* F=Session();if(!F||!F->Aftermath){Tell(false,TEXT("Freeform only"));return;}
  const bool bBled=F->Aftermath->DevNose();
  Tell(bBled,bBled?FString::Printf(TEXT("Dried blood under your nose again (%s). Take a sample within the hour, open the notebook."),*F->Aftermath->NoseReadout()):FString::Printf(TEXT("Nothing: %s"),*F->Aftermath->NoseReadout()),8);
 });
 // N-62 HANDS-REMEMBER-20261205 (s47.body.Aftershake): the hands that remember a meeting. Raise the camera, light the lamp, open the notebook.
 E.AddFreeform(G,TEXT("Hands: shaking after a taking"),TEXT("taken an hour ago tonight: the beam wavers, the finder drifts, STEADY is slow, the hand in the notebook is unsteady"),[this]
 {
  auto* F=Session();if(!F||!F->Aftermath){Tell(false,TEXT("Freeform only"));return;}
  F->Aftermath->TestDice(1.f,1.f);F->Aftermath->AfterTaken(0,F->Clock()-3600.);F->Aftermath->TestDice(-1.f,-1.f);
  F->Aftermath->BodyDevSet(-1,0,0);
  Tell(true,TEXT("Body: ")+F->Aftermath->BodyReadout(),8);
 });
 E.AddFreeform(G,TEXT("Hands: shaking after a figure seen near"),TEXT("as if a figure stood 9 m off a minute ago: until the next sleep"),[this]
 {
  auto* F=Session();if(!F||!F->Aftermath){Tell(false,TEXT("Freeform only"));return;}
  F->Aftermath->BodyDevSet(-1,0,0);F->Aftermath->NoteNearMeeting(F->Clock()-60.,TEXT("f10:figure"),9.);
  Tell(true,TEXT("Body: ")+F->Aftermath->BodyReadout(),8);
 });
 E.AddFreeform(G,TEXT("Hands: how steady now"),TEXT("the floor, what it comes from, sleep and coffee"),[this]
 {
  auto* F=Session();if(!F||!F->Aftermath){Tell(false,TEXT("Freeform only"));return;}
  Tell(true,TEXT("Body: ")+F->Aftermath->BodyReadout(),8);
 });
 // N-84 THIN-SLEEP-20261205 (s47.body.ThinSleep)
 E.AddFreeform(G,TEXT("Sleep: how thin at SARO now (s47.body.ThinSleep)"),TEXT("the scar tonight and what a six-hour sleep leaves in the chair, on the cot and at the motel. Use Taken: waking in town, rest to the evening, open the rest at SARO: the bed says \"thin sleep\"; the motel as before; 0 as before"),[this]
 {
  auto* F=Session();if(!F||!F->Fatigue){Tell(false,TEXT("Freeform only"));return;}
  Tell(true,TEXT("Sleep: ")+F->Fatigue->ThinReadout(),8);
 });
 // N-85 s47.body.LightEyes: the dark after the light. Taken an hour ago tonight, then step from the lit control room into the yard.
 E.AddFreeform(G,TEXT("Eyes: the dark after"),TEXT("taken an hour ago: the eyes take 18 s instead of 6 to open in the dark. Step out of the lit control room and wait"),[this]
 {
  auto* F=Session();if(!F||!F->Aftermath){Tell(false,TEXT("Freeform only"));return;}
  F->Aftermath->TestDice(1.f,1.f);F->Aftermath->AfterTaken(0,F->Clock()-3600.);F->Aftermath->TestDice(-1.f,-1.f);
  Tell(true,FString::Printf(TEXT("Eyes: scar %.1f (s47.body.LightEyes). Out of the lit room the dark stays black for about 18 s."),S47EyeAdapt::ScarOf(F->Aftermath->TakenOn(),FS47FreeformSession::NightOf(F->Clock()),F->Aftermath->BodyFloor())),8);
 });
 E.AddFreeform(G,TEXT("A cow gone from the pasture"),TEXT("the next morning at 08:30, at the pasture"),[this]
 {
  auto* F=Session();if(!F||!F->Aftermath||!F->FarmSite){Tell(false,TEXT("Freeform only"));return;}
  F->Aftermath->TestDice(1.f,0.f);F->Aftermath->AfterFarmVisit(F->Clock());F->Aftermath->TestDice(-1.f,-1.f);
  if(!F->Aftermath->CowPlanned()){Tell(false,TEXT("two have gone already, or one is out"));return;}
  FStage Stage;Stage.From=8.5;Stage.To=11;Stage.Area=TEXT("saro");Stage.Where=[]{return FVector2D(60,240);};
  Go(Stage,[this]{Tell(true,TEXT("One of the herd is gone for some days. Count them; a line goes on the task list when you notice."));});
 });
 E.AddFreeform(G,TEXT("Marks by daylight"),TEXT("marks left in the night, seen at 09:00"),[this]
 {
  auto* F=Session();if(!F||!F->FarmSite){Tell(false,TEXT("Freeform only"));return;}
  FStage Night;Night.From=SmallFrom;Night.To=SmallTo;Night.Area=TEXT("saro");
  Go(Night,[this]
  {
   auto* S=Session();if(!S||!S->FarmSite)return;
   S->FarmSite->ArmFarm(S->Clock());
   const FVector C=S->FarmSite->Centre();
   ToHour(9,11.9);M->Player->Place(C.X+6,C.Z+6,0);M->Player->Pitch=0;AimAt(C);
   Tell(true,TEXT("The same marks by day, until noon. E on them: what they are in daylight, fixed for this place and day."));
  });
 });
 E.AddFreeform(G,TEXT("The night's mystery: a trace of it"),TEXT("02:40, night two or later, control room; a dial kicks, the rack hums"),[this]
 {
  auto* F=Session();if(!F||!F->Director){Tell(false,TEXT("Freeform only"));return;}
  const auto* Case=F->CaseFile().Get(FS47FreeformCases::MysteryLine);
  if(!Case||Case->bOpen){Tell(false,TEXT("that case is already open in this run; the mystery only comes until then"));return;}
  FStage Stage;Stage.From=2.67;Stage.To=5;Stage.Day=2;Stage.Area=TEXT("saro");Stage.Where=[]{return ControlRoom();};
  Go(Stage,[this]
  {
   auto* S=Session();if(!S||!S->Director)return;
   auto& D=*S->Director;
   D.TestMysteryDice(1.f);D.TestSchedule(0.f,-1,40.);ScheduleHeld=20;
   WaitFor([&D]{return D.MysteryNoticeClue()>=0||D.MysteryTrailOpen();},45,[this]
   {
    auto* T=Session();if(T&&T->Director){T->Director->TestMysteryDice(bNatural?.3f:-1.f);T->Director->TestSchedule(-1.f,-1,1.);}
    ScheduleHeld=0;
    Tell(true,TEXT("The rack hums and a dial kicks. It is on the case board; the other place stays worth a look until noon."));
   },[this]
   {
    auto* T=Session();if(T&&T->Director){T->Director->TestMysteryDice(bNatural?.3f:-1.f);T->Director->TestSchedule(-1.f,-1,1.);}
    ScheduleHeld=0;
    Tell(false,TEXT("nothing showed in 45 seconds: another event or its rest had the moment. Stop everything, then try again"));
   });
  });
 });
 E.AddFreeform(G,TEXT("Woken from sleep"),TEXT("22:00, night two, marks standing; goes to rest, and something wakes you"),[this]
 {
  auto* F=Session();if(!F||!F->FarmSite){Tell(false,TEXT("Freeform only"));return;}
  FStage Stage;Stage.From=22;Stage.To=23;Stage.Day=2;Stage.Area=TEXT("saro");Stage.Where=[]{return ControlRoom();};
  Go(Stage,[this]
  {
   auto* S=Session();if(!S||!S->FarmSite)return;
   S->TestAllowWake();S->FarmSite->ArmFarm(S->Clock());S->FarmSite->TestReadyVisit();
   if(!S->Rest()){Tell(false,TEXT("rest was refused: a recording is running, or something is close by"));return;}
   // PLAY-1127-B (4): Rest() has said "Something woke you" itself; the entry only logs it
   if(S47TextFixOn()){bLastOk=true;LastText=FString::Printf(TEXT("You lay down at 22:00. Something woke you at %s."),*ClockText(S->Clock()));UE_LOG(LogS47DevFreeform,Display,TEXT("S47: F10 started: %s"),*LastText);}
   else Tell(true,FString::Printf(TEXT("You lay down at 22:00. Something woke you at %s."),*ClockText(S->Clock())),8);
  });
 });
 AddDev(E,G,TEXT("Field test: roof listening"),TEXT("20:00, at the ladder; replaces this test run's case board if the case is not open"),[this]{StartFieldTest(0);});
 AddDev(E,G,TEXT("Field test: the sealed gate"),TEXT("20:00, at the gate; replaces this test run's case board if the case is not open"),[this]{StartFieldTest(1);});
 E.AddFreeform(G,TEXT("Give me the field radio"),TEXT("what breaks up when something is near, and carries the tips"),[this]
 {
  if(M&&M->FieldRadio)M->FieldRadio->TestOwn();
  Tell(true,TEXT("You have the field radio. It breaks up when something comes near."));
 });
 // N-61: before and after on the running tape
 E.AddFreeform(G,TEXT("Tape: save while running on / off (s47.save.TapeLive)"),TEXT("1 a recording running at the save comes back as a tape as long as it was, 0 it is lost as before; start recording, leave the building, Continue"),[this]
 {
  const int32 Now=S47FxLift::Flip(TEXT("s47.save.TapeLive"));
  Tell(Now>=0,Now>0?FString(TEXT("Tape save ON: a recording running at the save is kept as a tape.")):FString(TEXT("Tape save OFF: only finished tapes are saved.")));
 });
 // N-71: before and after on the gear the nights after a taking
 E.AddFreeform(G,TEXT("Body: the gear reads the player on / off (s47.body.SelfSource)"),TEXT("1 the two nights after a taking the lamp blinks on a sharp turn, the walkie hisses as it is raised, the AM set crackles on getting in, the watch hops, the control-room monitors roll within 2 m, the first tape has the player on it; 0 as before. Use Taken: waking in town, rest to the next evening"),[this]
 {
  const int32 Now=S47FxLift::Flip(TEXT("s47.body.SelfSource"));
  Tell(Now>=0,Now>0?FString(TEXT("Self source ON: the two nights after a taking the gear reads the player.")):FString(TEXT("Self source OFF: the gear reads only what is out there.")));
 });
 // N-72: the dark after, on the yard at night
 E.AddFreeform(G,TEXT("Body: the dark after on / off (s47.body.DarkAfter)"),TEXT("1 the three nights after a taking the dark outside without a lamp brings heavy breath, the dark edge and a narrower view, and the breath is heard a few metres off; the lamp or SARO calms it; 0 as before. Use Taken: waking in town, rest to the next evening, step out on the yard and switch the lamp off"),[this]
 {
  const int32 Now=S47FxLift::Flip(TEXT("s47.body.DarkAfter"));
  Tell(Now>=0,Now>0?FString(TEXT("Dark after ON: the nights after a taking the dark outside is hard to bear.")):FString(TEXT("Dark after OFF: the dark outside is a small unease only.")));
 });
 // N-83 (s47.dread.PlaceGap): the place they were taken from keeps taking minutes
 E.AddFreeform(G,TEXT("The place keeps minutes (N-83)"),TEXT("taken here last night if no taking's place is live: the clock jumps 3-6 min now, the OPS clock stands at the minute before; log on to OPS to measure it. Real run: Taken: waking in town, rest to the next evening, go back to the place after 22:00"),[this]
 {
  auto* F=Session();if(!F||!F->Aftermath){Tell(false,TEXT("Freeform only"));return;}
  const bool bJump=F->Aftermath->DevPlaceGap();
  Tell(bJump,FString::Printf(TEXT("%s (%s)"),bJump?TEXT("Minutes gone here. Log on to OPS to see the clock it stopped at."):TEXT("Nothing"),*F->Aftermath->PlaceReadout()),8);
 });
 // N-87 (s47.body.WatchSlow): the watch on the screen loses minutes after a taking
 E.AddFreeform(G,TEXT("Body: the watch slow (s47.body.WatchSlow)"),TEXT("1 the two nights after a taking, from 18:00, the watch on the screen loses 3 minutes an hour (12 at most; the truck dash stays right) and six seconds at OPS sets it; 0 shows the real clock. Pressing this makes it slow now if no taking is live. Real run: Taken: waking in town, rest to 22:00 next evening, read the watch against the OPS clock, sit at OPS"),[this]
 {
  auto* F=Session();if(!F||!F->Aftermath){Tell(false,TEXT("Freeform only"));return;}
  const bool bSlow=F->Aftermath->DevWatchSlow();
  Tell(bSlow,FString::Printf(TEXT("%s (%s)"),bSlow?TEXT("Body: the watch is slow now. Sit at OPS for six seconds to set it."):TEXT("Nothing"),*F->Aftermath->WatchReadout()),8);
 });
 // N-89 (s47.ufo.CompassBack): the needle leans to the place they were taken from
 E.AddFreeform(G,TEXT("The needle leans to the place (N-89)"),TEXT("as if taken 1.5 km south-west of here last night, for ten minutes: with no real pull near, the dash compass and the magnetometer's needle lean slowly (25 s, up to 54 degrees) toward it, with a steady sway. Real run: Taken: waking in town, rest to the next evening, stand at SARO with the magnetometer or sit in the truck. Log: S47: ufo: the needle leans to where they took the player"),[this]
 {
  const bool bOk=S47UfoTropes::PlaceLeanNow(M);
  Tell(bOk,bOk?TEXT("The place is 1.5 km south-west for ten minutes. Hold the magnetometer, or drive: the needle leans there within 25 s."):TEXT("Nothing: the switch is 0, or no road place here"),8);
 });
 // N-88 (s47.body.HairOut): hair where the head lay; a jar of it; cut or shed at the bench; Dr. Ward's question
 E.AddFreeform(G,TEXT("Body: hair where the head lay (N-88)"),TEXT("as if taken last night: the wake-up line now, a hair jar in the kit for 60 h, the bench reads it cut (night free for a study, N-74) or shed, and Dr. Ward asks who cut it. Use Taken: waking in town, then take a sample, put the jar on the TEST LAB bench"),[this]
 {
  auto* F=Session();if(!F||!F->Aftermath||!F->IndoorDread){Tell(false,TEXT("Freeform only"));return;}
  if(!S47Samples::HairOn()){Tell(false,TEXT("s47.body.HairOut is 0"));return;}
  const double Clock=F->Clock();
  if(F->Aftermath->TakenOn()<=0)F->Aftermath->AfterTaken(0,Clock-86400.);
  const FString Key=FString::Printf(TEXT("taken-%d-%d"),F->Day(),int32(Clock-86400.)); // as if taken a day ago: its hair is still on the pillow and in the kit
  if(!F->HasFinding(Key))F->RecordEvidence(Key,S47Nosebleed::Line());
  F->IndoorDread->DevHairWake();
  S47Body::WakeBegin(F->Clock()); // N-91: a waking of its own (the night's count still holds: see "Body budget tonight")
  F->IndoorDread->Slept(6*3600.);
  Tell(true,FString::Printf(TEXT("Taken %d nights ago. The sample kit now takes hair as well as blood (60 h). Bench: %s."),FMath::Max(0,FS47FreeformSession::NightOf(Clock)-F->Aftermath->TakenOn()),S47UfoTropes::StudyTaken(FS47FreeformSession::NightOf(Clock))?TEXT("shed (tonight is had)"):TEXT("cut (takes the night)")),8);
 });
 // What has no line of its own, and why: said here rather than left out.
 static const TCHAR* const Not=TEXT("No line of their own, and why");
 const auto Say=[this](const TCHAR* Text){Tell(true,Text,8);};
 E.AddFreeform(Not,TEXT("Day cards"),TEXT("three a day, from the clock: use Time, Next day"),[Say]{Say(TEXT("Day cards come with the day. Time, Next day gives three more."));});
 E.AddFreeform(Not,TEXT("The worn array"),TEXT("a new station's state, not an event; repairing it is play"),[Say]{Say(TEXT("15 of 27 down from the start of a new station. Repairing them is the work itself."));});
 E.AddFreeform(Not,TEXT("Radio near danger"),TEXT("follows the danger: Give me the field radio, then any figure"),[Say]{Say(TEXT("Give yourself the field radio, then start a figure or a visit."));});
 E.AddFreeform(Not,TEXT("Door marks"),TEXT("left by a door visit's ending"),[Say]{Say(TEXT("Start a door visit; each ending leaves its own marks by the door until noon."));});
 E.AddFreeform(Not,TEXT("First pulse's ticks"),TEXT("the first pulsar anyone records; set by Natural rhythm in a new run"),[Say]{Say(TEXT("It comes on the first pulsar card recorded, with Natural rhythm on."));});
}

// ---- running the night ----
void FS47DevFreeform::SetNatural(bool bOn)
{
 auto* F=Session();if(!F||!F->Director)return;
 auto& D=*F->Director;
 bNatural=bOn;
 if(M->Rhythm)M->Rhythm->SetWatching(bOn||bPanelWanted);
 if(bOn)
 {
  // What a developer run switches off (HENDELSER.md), through the same switches the scenario tests use. A run cannot be put
  // back to fixed rules once the live ones are on: those live in the session, and a new test run starts clean.
  F->TestLiveRules();F->TestEveningGate();F->TestFirstPulse();F->TestAllowWake();
  D.TestOrbNight(true);D.TestMysteryDice(.3f);D.TestSchedule(-1.f,-1,Speed);
  ShowPanel(true);
  if(Menu)Menu->Relabel(TEXT("Panel: off"),TEXT("Panel: short"));
 }
 else
 {
  D.TestOrbNight(false);D.TestMysteryDice(-1.f);D.TestCarDice(-1.f);D.TestSchedule(-1.f,-1,1.);D.TestEventPace(1.);
  if(F->Aftermath)F->Aftermath->TestDice(-1.f,-1.f);
  Speed=1;SpeedUsed=1;Holding.Empty();
 }
 UE_LOG(LogS47DevFreeform,Display,TEXT("S47: F10 natural rhythm %s, speed x%.0f, day %d %s"),bOn?TEXT("on"):TEXT("off"),Speed,F->Day(),*ClockText(F->Clock()));
}

FString FS47DevFreeform::HoldFor() const
{
 auto* F=Session();if(!F)return FString();
 if(F->Taken&&F->Taken->Busy())return TEXT("taken");
 if(F->FarmSite&&F->FarmSite->VisitWantsGround())return TEXT("site visit");
 if(F->IndoorDread&&F->IndoorDread->DoorActive())return TEXT("door");
 if(F->IndoorDread&&F->IndoorDread->PeekActive())return TEXT("window");
 if(M->HighwayUfo&&M->HighwayUfo->StageName()!=TEXT("idle")&&M->HighwayUfo->StageName()!=TEXT("done"))return TEXT("highway");
 if(F->Director&&F->Director->Busy())
 {
  // What has nothing to see runs on: an instrument waits for the next reading, a fault for its repair.
  const FString& Id=F->Director->ActiveEvent();
  static const TCHAR* const Quiet[]={TEXT("extra_pulse"),TEXT("wrong_source"),TEXT("time_disagreement"),TEXT("duplicate_print"),TEXT("unsigned_telex"),TEXT("s03_failure"),TEXT("feeder_fault"),TEXT("landing_trace"),TEXT("empty_car"),TEXT("roomlight_return"),TEXT("service_door_open")};
  for(const TCHAR* Q:Quiet)if(Id==Q)return FString();
  return Id;
 }
 return FString();
}

void FS47DevFreeform::StepStand()
{
 auto* F=Session();
 if(StandPlace.IsEmpty()||StandPlace==TEXT("tour")||StandPlace==TEXT("town")||StandPlace==TEXT("road")||StandPlace==TEXT("saro")||!F||!M->Player||!M->Web||!M->World||M->World->bDriving||M->World->bBusy||M->Web->Area()!=TEXT("saro")||!HoldFor().IsEmpty())return;
 const double Hour=FMath::Fmod(F->Clock(),86400.)/3600.;
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 // NIGHT-20261110: out there already tonight, they look at what is on the ground while it lasts, as someone standing out would.
 if(StandNight==Night){FVector Live;if(F->Happenings&&F->Happenings->LiveAt(Live))AimAt(Live);return;}
 if(Hour<21)return;
 StandNight=Night;
 const FVector House=S47FarmHouse::Point(6,4.4)+FVector(-24,0,300);
 if(StandPlace==TEXT("house")){M->Player->Place(House.X,House.Z,0);M->Player->Pitch=0;}
 else
 {
  // Out on the open ground past the farm, on foot: somewhere the land lets them stand.
  bool bPut=false;
  for(int32 I=0;I<24&&!bPut;++I)
  {
   const double A=I*UE_DOUBLE_PI/12,R=45+(I%3)*15;const double X=House.X+FMath::Cos(A)*R,Z=House.Z+FMath::Sin(A)*R;
   if(!M->Player->Walkable(X,Z)||(M->Player->OpenLand&&!M->Player->OpenLand(X,Z))||M->World->Indoors(FVector(X,M->Player->FloorY+1,Z)))continue;
   M->Player->Place(X,Z,A+UE_DOUBLE_PI);M->Player->Pitch=0;bPut=true;
  }
  if(!bPut)M->Player->Place(House.X+50,House.Z+20,0);
 }
 UE_LOG(LogS47DevFreeform,Display,TEXT("S47: F10 natural night %d: standing at %s, %.0f %.0f, %s"),Night,*StandPlace,M->Player->Pos.X,M->Player->Pos.Z,*ClockText(F->Clock()));
}

void FS47DevFreeform::StepCards()
{
 // GAMEPLAY-LOOP-01: the evening as a player works it. The day's reference card and pulsar card, and the case board: what each open
 // receiver case asks for (a test to plan, its condition met by hand, the case test recorded and registered, its result sheet
 // collected, the conclusion registered). Nothing is forced or armed: only what a player can press, at x1. Logs what each step said.
 auto* F=Session();
 if(!bCards||!F||!M->Player||!M->Web||!M->World||!M->Story||M->World->bBusy||M->World->bDriving||M->Web->Area()!=TEXT("saro"))return;
 if(F->Taken&&F->Taken->Busy())return;
 using J=FS47FreeformSession::EJobStage;
 using ES=FS47FreeformSession::ECaseStep;
 using EC=FS47FreeformCases::ECondition;
 const double H0=FMath::Fmod(F->Clock(),86400.)/3600.,H=H0<12?H0+24:H0;
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 const auto Say=[&](const FString& What){UE_LOG(LogS47DevFreeform,Display,TEXT("S47: F10 cards night %d %s: %s [%s]"),Night,*ClockText(F->Clock()),*What,*F->FeedbackText().Left(220));};
 const auto CaseText=[&](int32 Line)
 {
  const auto* C=F->CaseFile().Get(Line);if(!C||!C->bOpen)return FString(TEXT("closed"));
  FString R;for(int32 T=0;T<FS47FreeformCases::TestCount;++T)if(C->Results[T].bDone)R+=FString::Printf(TEXT(" t%d=%s"),T,C->Results[T].bPresent?TEXT("present"):TEXT("absent"));
  return FString::Printf(TEXT("open day %d, left %d, planned %d (%s), concluded %d (cause %d),%s"),C->OpenDay,F->CaseFile().Remaining(Line),C->Planned,*C->PlannedJob,C->bConcluded?1:0,C->Conclusion,R.IsEmpty()?TEXT(" no results"):*R);
 };
 if(CardsNight!=Night)
 {
  if(H<19.5||H>=23.)return;
  CardsNight=Night;CardsStage=0;CardsJob=-1;CardsId.Empty();CardsRefused.Reset();CardsDone.Reset();
  const FString Stock=FString::Printf(TEXT("stock fuel %d relay %d fuse %d, generator %.1f h, cash $%d"),F->InventoryCount(TEXT("fuel")),F->InventoryCount(TEXT("relay")),F->InventoryCount(TEXT("fuse")),F->Field?F->Field->GeneratorHours():0.,F->Budget());
  UE_LOG(LogS47DevFreeform,Display,TEXT("S47: F10 cards night %d %s: evening: tutorial %d, %s; case 1 %s; case 2 %s; access.fieldlogger %d"),Night,*ClockText(F->Clock()),F->InTutorial()?1:0,*Stock,*CaseText(0),*CaseText(1),F->CaseFile().HasAccess(TEXT("access.fieldlogger"))?1:0);
 }
 if(CardsStage<0)return;
 const auto& Jobs=F->Jobs();
 const auto Give=[&](const TCHAR* Why){Say(FString(TEXT("GAVE UP: "))+Why);if(!CardsId.IsEmpty())CardsDone.Add(CardsId);CardsStage=0;CardsJob=-1;CardsId.Empty();};
 // LOOP-NIGHT-WATCH-20261113: the night watch is up from 01:15 to 01:45 and waits from 04:00, so the night's work runs to 04:30
 if(H>=28.5&&CardsStage!=0){Give(TEXT("the work was not through by 04:30"));return;}
 if(CardsStage==0)
 {
  if(H>=28.5)
  {
   UE_LOG(LogS47DevFreeform,Display,TEXT("S47: F10 cards night %d %s: night done: case 1 %s; case 2 %s; plan [%s]"),Night,*ClockText(F->Clock()),*CaseText(0),*CaseText(1),*F->TonightPlan().Replace(TEXT("\n"),TEXT(" | ")).Left(300));
   CardsStage=-1;return;
  }
  if(M->ModalOpen())return;
  if(F->TelexReady())
  {
   if(F->Use(TEXT("telex")))
   {
    Say(FString::Printf(TEXT("telex collected; case replies in tray: %d / %d"),
     F->InTelexTray(TEXT("freeform-case1-records"))?1:0,F->InTelexTray(TEXT("freeform-case2-records"))?1:0));
    if(M->UI)M->UI->Close(true);
   }
   return;
  }
  // The case board first: what each of the two receiver cases asks for now.
  for(int32 Line=0;Line<2;++Line)
  {
   const auto* C=F->CaseFile().Get(Line);if(!C||!C->bOpen||C->bConcluded)continue;
   const auto Step=F->CaseStep(Line);
   if(Step.Step==ES::Conclude)
   {
    int32 Cause=-1;for(int32 I=0;I<FS47FreeformCases::CauseCount;++I)if(!F->CaseFile().Excluded(Line,I))Cause=I;
    const int32 Truth=C->Truth;
    const bool bOk=Cause>=0&&F->ConcludeCase(Line,Cause);
    if(M->UI)M->UI->Close(true);
    const FString DocId=FString::Printf(TEXT("freeform-case%d-records"),Line+1);
    const bool bTelex=F->OnTelex(DocId)||F->InTelexTray(DocId)||M->Story->Docs().ContainsByPredicate([&](const FS47Doc& D){return D.Id==DocId;});
    Say(FString::Printf(TEXT("case %d CONCLUDE cause %d (hidden %d): %d; access.fieldlogger %d, county trust %d, relay %d, fuse %d, records telex %d"),Line+1,Cause,Truth,bOk?1:0,F->CaseFile().HasAccess(TEXT("access.fieldlogger"))?1:0,F->SheriffTrust(),F->InventoryCount(TEXT("relay")),F->InventoryCount(TEXT("fuse")),bTelex?1:0));
    return;
   }
   if(Step.Step==ES::ChooseTest)
   {
    // As a player reads the predictions: a test the station can meet tonight with what it has, the one needing least first.
    static const int32 Order[2][3]={{1,2,0},{2,0,1}};
    for(int32 K=0;K<3;++K)
    {
     const int32 T=Order[Line][K];
     if(C->Results[T].bDone||CardsRefused.Contains(Line*10+T)||!FS47FreeformCases::Offered(Line,T))continue; // (the repeat: withdrawn, Tom 13 November)
     const EC Cond=FS47FreeformCases::Def(Line).Tests[T].Condition;
     if(Cond==EC::Generator&&F->InventoryCount(TEXT("fuel"))<=0&&(!F->Field||F->Field->GeneratorHours()<=0))continue;
     if(Cond==EC::RelaySwap&&F->InventoryCount(TEXT("relay"))<=0)continue;
     const bool bOk=F->PlanCaseTest(Line,T);
     if(M->UI)M->UI->Close(true);
     Say(FString::Printf(TEXT("case %d PLAN test %d '%s': %d; prediction %s; plan [%s]"),Line+1,T,FS47FreeformCases::Def(Line).Tests[T].Name,bOk?1:0,*FS47FreeformCases::Prediction(Line,T),*F->TonightPlan().Replace(TEXT("\n"),TEXT(" | ")).Left(260)));
     if(!bOk)CardsRefused.Add(Line*10+T);
     return;
    }
    if(!CardsRefused.Contains(Line*10+9)){CardsRefused.Add(Line*10+9);Say(FString::Printf(TEXT("case %d: no test the station can meet tonight (%s)"),Line+1,*Step.Next));}
    continue;
   }
   if(Step.Step==ES::RunPlan)
   {
    const int32 Index=Jobs.IndexOfByPredicate([&](const FS47FreeformSession::FJob& X){return X.Id==C->PlannedJob&&X.CaseLine==Line&&!X.bCaseRecorded;});
    if(Index<0||CardsDone.Contains(C->PlannedJob))continue;
    const auto& Test=Jobs[Index];
    if(F->EveningGated(Test))
    {
     if(!CardsRefused.Contains(Line*10+8)){CardsRefused.Add(Line*10+8);Say(FString::Printf(TEXT("case %d: test job %s waits: gated %d, %s"),Line+1,*Test.Id,F->EveningGated(Test)?1:0,*Step.Next));}
     continue;
    }
    // The condition, met by hand as the plan says.
    const EC Cond=FS47FreeformCases::Def(Line).Tests[C->Planned].Condition;
    if(Cond==EC::Generator&&F->Field&&!F->Field->GeneratorRunning())
    {
     const FVector P=F->Field->InteractionPoint(TEXT("ff:generator"));M->Player->Place(P.X+1.,P.Z,0);
     F->Field->Use(TEXT("ff:generator"));
     Say(FString::Printf(TEXT("case %d: at the generator: running %d, tank %.1f h, fuel cans %d"),Line+1,F->Field->GeneratorRunning()?1:0,F->Field->GeneratorHours(),F->InventoryCount(TEXT("fuel"))));
     if(!F->Field->GeneratorRunning()){CardsRefused.Add(Line*10+C->Planned);const bool bCancel=F->CancelCaseJob(Line);Say(FString::Printf(TEXT("case %d: the generator would not run; plan cancelled %d"),Line+1,bCancel?1:0));return;}
    }
    if(Cond==EC::RelaySwap&&F->InventoryCount(TEXT("relay"))<=0){CardsRefused.Add(Line*10+C->Planned);const bool bCancel=F->CancelCaseJob(Line);Say(FString::Printf(TEXT("case %d: no relay for the swap; plan cancelled %d"),Line+1,bCancel?1:0));return;}
    CardsJob=Index;CardsId=Jobs[Index].Id;CardsKind=2;CardsStage=1;CardsFrom=F->Clock();
    Say(FString::Printf(TEXT("case %d RUN test %d job %s (condition %d)"),Line+1,C->Planned,*Test.Id,int32(Cond)));
    return;
   }
  }
  // Then the day's paid cards: the reference (slot 0), then the pulsar (slot 1), and after midnight the night watch (slot 2, kind 3:
  // kind 2 is a case test). LOOP-NIGHT-WATCH-20261113: the bot takes all three, each as its window comes up.
  for(int32 Slot=0;Slot<3;++Slot)
  {
   const int32 Index=Jobs.IndexOfByPredicate([&](const FS47FreeformSession::FJob& X){return X.Day==F->Day()&&X.Slot==Slot&&X.CaseTest<0&&X.Stage==J::New&&!CardsDone.Contains(X.Id);});
   if(Index<0||F->EveningGated(Jobs[Index]))continue;
   CardsJob=Index;CardsId=Jobs[Index].Id;CardsKind=Slot<2?Slot:3;CardsStage=1;CardsFrom=F->Clock();
   const bool bOut=F->OutThereTonight();
   FString Event,Title;double X=0,Z=0;bool bAhead=false;const bool bAny=F->Happenings&&F->Happenings->OutTonight(Night,Event,Title,X,Z,bAhead);
   Say(FString::Printf(TEXT("card %s (slot %d): out there tonight %d (lead %s at %s%s), director anomaly %d"),*Jobs[Index].Id,Slot,bOut?1:0,bAny?*Event:TEXT("none"),bAny?*Title:TEXT("-"),bAhead?TEXT(", still to come"):TEXT(""),F->Anomaly()?1:0));
   return;
  }
  return;
 }
 // The job is followed by its id: the list can shrink or grow under it (a cancelled plan, a test planned again, old cards lapsing).
 CardsJob=Jobs.IndexOfByPredicate([&](const FS47FreeformSession::FJob& X){return X.Id==CardsId;});
 if(!Jobs.IsValidIndex(CardsJob)){Say(FString::Printf(TEXT("job %s is gone from the work list"),*CardsId));CardsStage=0;return;}
 const auto& Card=Jobs[CardsJob];
 const bool bCase=CardsKind==2;
 if(F->Clock()-CardsFrom>=3*3600.){Give(TEXT("three hours on one job"));return;}
 if(CardsStage==1)
 {
  if(F->PowerFault()){F->SetPowerFault(false);Say(TEXT("the feeder was out; restored here as a player would have done at the substation"));}
  if(M->UI)M->UI->Close(true);
  if(!F->SelectJob(CardsJob)){Give(TEXT("could not select the job"));return;}
  const auto* P=F->ConsoleProfile();if(!P){Give(TEXT("no receiver profile"));return;}
  auto& Rx=M->Story->Rx;Rx.Frequency=P->F;Rx.Azimuth=(P->Az[0]+P->Az[1])/2;Rx.Gain=(P->Gain[0]+P->Gain[1])/2;Rx.Bandwidth=(P->Bw[0]+P->Bw[1])/2;
  if(!F->PointSelected()){const auto* CJ=F->CurrentJob();Say(FString::Printf(TEXT("pointing refused: job %s stage %d, power %d"),CJ?*CJ->Id:TEXT("-"),CJ?int32(CJ->Stage):-1,F->HasPowerForReactiveLight()?1:0));Give(TEXT("the array would not take the pointing command"));return;}
  F->OpenTracking();CardsStage=2;CardsWait=F->Clock();return;
 }
 if(CardsStage==2)
 {
  if(M->UI)M->UI->Close(true);
  // A sealed-station test: both outside doors shut and the player in the control room, through the whole take.
  if(bCase&&FS47FreeformCases::Def(Card.CaseLine).Tests[Card.CaseTest].Condition==EC::DoorsSealed)
  {M->Web->SetDoorOpen(TEXT("doorSouth"),false);M->Web->SetDoorOpen(TEXT("doorEast"),false);M->Player->Place(0,-1.2,UE_DOUBLE_PI);}
  F->AcquireSky(); // RX-ACQUIRE-SKY-20261113: the sky fix, once the array has settled (nothing where it is not asked for)
  if(!F->StartAcquisition())
  {
   if(F->Clock()-CardsWait>=600){Say(FString::Printf(TEXT("recording would not start: %s"),*F->NextAction().Left(200)));Give(TEXT("the recording would not start"));}
   return;
  }
  // RX-STUCK-20261124: while the big night has the array, START RECORDING keeps the night's take (FS47Happenings::BigTakeNow) and the
  // card is not recording. A player presses it again for the card once the take is in; so does this (0.9.197 proof: the card sat at
  // stage 1 until GAVE UP).
  if(Card.Stage<=J::Pointed){Say(FString::Printf(TEXT("START RECORDING kept the big night's take, not %s; pressing again for the card"),*Card.Id));CardsWait=F->Clock();return;}
  Say(FString::Printf(TEXT("recording %s, discrepancy %d, phenomenon '%s'%s"),*Card.Id,Card.bAnomaly?1:0,*Card.Phenomenon,bCase?*FString::Printf(TEXT(", case %d test %d"),Card.CaseLine+1,Card.CaseTest):TEXT("")));
  CardsStage=3;CardsWait=F->Clock();CardsSaid=F->Clock();CardsOlder=0;return;
 }
 if(CardsStage==3)
 {
  static const bool bCheckRetake=FParse::Param(FCommandLine::Get(),TEXT("S47NaturalCaseRetake"));
  static bool bOpenedDuringControl=false;
  if(bCheckRetake&&!bOpenedDuringControl&&bCase&&Card.CaseLine==1&&Card.Stage==J::Integrating
     &&FS47FreeformCases::Def(Card.CaseLine).Tests[Card.CaseTest].Condition==EC::DoorsSealed)
  {
   bOpenedDuringControl=true;
   M->Web->SetDoorOpen(TEXT("doorEast"),true);
   Say(TEXT("sealed-station retake probe: opened the east door while it recorded"));
   return;
  }
  // Use the Tracking terminal's normal auto-scan while a live five-point cross waits for input.
  if(F->CrossWaiting())
  {
   F->AutoCross();
   Say(TEXT("selected AUTO SCAN for the five-point calibration"));
  }
  F->HoldGainLikePlayer(); // a careful player keeps TAKE LEVEL centred with GAIN (LOOP-DESK)
  if(bCase&&!Card.bCaseValid&&Card.Stage<=J::Pointed){Say(FString::Printf(TEXT("case test SPOILED: %s"),*F->NextAction().Left(200)));CardsStage=1;return;}
  // GAMEPLAY-LOOP-01 (Tom, 12 November): the extra-tick take is kept as it ends, with no chart: straight to the reel deck
  if(Card.Stage==J::Recorded&&FS47FreeformSession::PlainAnomaly(Card))
  {
   // RX-ANOMALY-FLOW-20261113: retained on the receiver's RECORD tab with its 8-second reference first, then the reel deck
   if(M->UI)M->UI->Close(true);F->SelectJob(CardsJob);
   // LOOP-SIMPLE-20261124 (s47.loop.DeckDecides): the station has retained it by itself as it ended; RETAIN TAKE only if it still waits
   const bool bByItself=!FS47FreeformSession::RetainWaits(Card)&&Card.bPrinted;
   const bool bKept=FS47FreeformSession::RetainWaits(Card)?F->RetainTake():Card.bPrinted;
   Say(FString::Printf(TEXT("anomaly on tape: retained %s %d, reference %d, next %s"),bByItself&&FS47FreeformSession::DeckDecides()?TEXT("by the station itself"):TEXT("at the receiver"),bKept?1:0,Card.bControl?1:0,*F->NextAction().Left(160)));
   if(!bKept){Give(*(FString(TEXT("RETAIN TAKE on the receiver's RECORD tab refused: "))+F->FeedbackText()));return;}
   CardsStage=26;CardsWait=F->Clock();return;
  }
  // RX-STUCK-20261124: a finished bearing slip (the big night's take, LOOP-WEEK1) holds the platen ahead of the card's chart
  // (FS47FreeformSession::SheetIndex); a player takes it off at the printer as the task line says, and so does this. Before, the card's
  // chart waited at 0.00 behind it every night after (0.9.197 proof: "next PRINTER: Collect the bearing slip", GAVE UP each card).
  if(const auto& Sheets=F->ResultSheets();!Sheets.IsEmpty()&&FS47FreeformSession::IsBearingSlip(Sheets[0])&&F->SheetProgress()>=1)
  {
   const bool bOk=F->CollectChart();if(M->UI)M->UI->Close(true);
   Say(FString::Printf(TEXT("bearing slip on the printer collected %d, next %s"),bOk?1:0,*F->NextAction().Left(160)));
   if(!bOk){Give(TEXT("could not collect the bearing slip"));return;}
   F->SelectJob(CardsJob);return;
  }
  // LOOP-SIMPLE-20261124 (s47.loop.AutoFile): a routine take keeps its original by itself as it ends; no chart, OPS next
  if(Card.Stage==J::Recorded&&!Card.bAnomaly&&Card.CaseTest<0&&Card.bPrinted)
  {
   if(M->UI)M->UI->Close(true);F->SelectJob(CardsJob);
   Say(FString::Printf(TEXT("routine take kept by itself, no chart to collect, next %s"),*F->NextAction().Left(160)));
   CardsStage=9;return;
  }
  if(Card.Stage!=J::Chart||F->PrinterProgress()<1)
  {
   if(F->Clock()-CardsSaid>=1800){CardsSaid=F->Clock();Say(FString::Printf(TEXT("still no chart: stage %d, printer %.2f, power %d, next %s"),int32(Card.Stage),F->PrinterProgress(),F->HasPowerForReactiveLight()?1:0,*F->NextAction().Left(160)));}
   if(F->Clock()-CardsWait>=5400)Give(TEXT("the recording never reached the printer"));
   return;
  }
  if(!F->CollectChart()){Give(TEXT("could not collect the chart"));return;}
  if(M->UI)M->UI->Close(true);
  // The printer hands over the oldest waiting sheet first: a player takes the next one, so this does too.
  if(Card.Stage==J::Chart&&++CardsOlder<6){Say(TEXT("the printer gave an older sheet first; taking the next"));F->SelectJob(CardsJob);return;}
  if(!Card.bAnomaly){CardsStage=9;return;}
  F->SelectJob(CardsJob);
  const bool bInstrument=!FS47FreeformSession::PlainAnomaly(Card);
  CardsStage=bInstrument?40:26;CardsWait=F->Clock();return;
 }
 if(CardsStage==26)
 {
  // The reel deck: the take, played once from the start; then RETAIN (the marks are filled in when none are set).
  if(FS47FreeformSession::RetainWaits(Card)&&!F->RetainTake()){Give(*(FString(TEXT("RETAIN TAKE refused: "))+F->FeedbackText()));return;}
  if(F->AudioDesk){const FVector P=F->AudioDesk->InteractionPoint(TEXT("ff:audio:original"));M->Player->Place(P.X,P.Z-1.2,0);}
  F->OpenAudio();F->AudioAction(TEXT("original"));F->AudioAction(TEXT("play"));CardsStage=27;CardsOlder=0;return;
 }
 if(CardsStage==27)
 {
  // The take heard through: a tape still loading, or stopped short, is pressed again (at most three times).
  if(F->AudioPlaying()||F->AudioPreparing())return;
  if(!Card.bAudioReviewed&&!FS47FreeformSession::TapeHeard(Card)&&++CardsOlder<4){F->OpenAudio();F->AudioAction(TEXT("original"));F->AudioAction(TEXT("play"));return;}
  if(!Card.bAudioReviewed&&!FS47FreeformSession::TapeHeard(Card))Say(FString::Printf(TEXT("the take stopped at %.1f of 18 s: %s"),Card.OriginalCovered,*F->AudioStopReason()));
  CardsOlder=0;
  if(!Card.bAudioReviewed&&FS47FreeformSession::TapeHeard(Card))F->AudioAction(TEXT("confirm")); // RX-ANOMALY-FLOW-20261113: RETAIN
  const bool bOk=Card.bAudioReviewed;
  Say(FString::Printf(TEXT("take heard once (%.0f s), anomaly confirmed %d, marks %.1f-%.1f, next %s"),Card.OriginalCovered,bOk?1:0,Card.MarkStart,Card.MarkEnd,*F->NextAction().Left(120)));
  if(M->UI)M->UI->Close(true);
  if(!bOk){Give(*(FString(TEXT("RETAIN at the reel deck did not confirm the anomaly: "))+F->FeedbackText()));return;}
  CardsStage=9;return;
 }
 if(CardsStage==40)
 {
  // An instrument discrepancy: its own control (clock readback, master register, beam samples), then the measured comparison at OPS.
  if(!Card.bControl&&!F->StartControl())
  {
   if(F->Clock()-CardsWait>=600){Say(FString::Printf(TEXT("instrument control never started: stage %d, next %s"),int32(Card.Stage),*F->NextAction().Left(200)));Give(TEXT("the instrument control would not start"));}
   return;
  }
  if(Card.ControlAt<8)return;
  if(Card.Phenomenon==TEXT("duplicate_print")&&!Card.bDuplicateCollected)
  {
   if(F->PrinterProgress()>=1)F->CollectChart();
   if(M->UI)M->UI->Close(true);
   F->SelectJob(CardsJob);
   if(!Card.bDuplicateCollected){if(F->Clock()-CardsWait>=1800)Give(TEXT("the duplicate never came off the printer"));return;}
  }
  const bool bCompared=F->CompareInstrument();
  Say(FString::Printf(TEXT("instrument comparison %s: compared %d"),*Card.Phenomenon,bCompared?1:0));
  if(M->UI)M->UI->Close(true);
  if(!bCompared){Give(TEXT("the instrument comparison was refused"));return;}
  CardsConclusion=Card.Phenomenon==TEXT("time_disagreement")?TEXT("timing_path"):Card.Phenomenon==TEXT("duplicate_print")?TEXT("duplicate_mismatch"):TEXT("off_source");
  CardsStage=9;return;
 }
 if(CardsStage==9)
 {
  const int32 Before=F->Places?F->Places->Bearings().Num():0;
  const FString Conclusion=!Card.bAnomaly?FString(TEXT("normal")):CardsConclusion.IsEmpty()?FString(TEXT("unresolved")):CardsConclusion;
  CardsConclusion.Empty();
  const bool bWasAnomaly=Card.bAnomaly;
  // (Card is not read after this: registering a spoiled case test plans it again, which adds to the work list)
  // REEL-DIRECT-20261114: a plain anomaly is registered by RETAIN at the deck already; registering again would be refused
  const auto* Was=F->Jobs().FindByPredicate([&](const FS47FreeformSession::FJob& X){return X.Id==CardsId;});
  const bool bOk=(Was&&Was->Stage>=J::Registered)||F->RegisterComparison(Conclusion);
  const auto* Now=F->Jobs().FindByPredicate([&](const FS47FreeformSession::FJob& X){return X.Id==CardsId;});
  const auto* B=F->Places&&F->Places->Bearings().Num()>Before?&F->Places->Bearings().Last():nullptr;
  // LOOP-SLIP-IN-PACKET-20261113: a discrepancy's bearing waits for its packet (on the map once the packet is collected)
  const bool bHeld=!B&&F->Places&&F->Places->HeldFor(CardsId);
  Say(FString::Printf(TEXT("registered %d as %s, discrepancy %d, stage %d, bearing slip %s%s"),bOk?1:0,*Conclusion,bWasAnomaly?1:0,Now?int32(Now->Stage):-1,B?TEXT("toward "):bHeld?TEXT("IN THE PACKET"):TEXT("NONE"),B?*B->Target:TEXT("")));
  if(M->UI)M->UI->Close(true);
  if(!bOk){Give(TEXT("registration refused"));return;}
  CardsWait=F->Clock();
  CardsStage=Now&&(Now->Stage==J::Registered||Now->Stage==J::Packet)?10:bCase?11:50;return;
 }
 if(CardsStage==10)
 {
  // The registered discrepancy's packet: collected at the printer and filed in the records-room binder.
  if(Card.Stage==J::Registered)
  {
   if(F->PrinterProgress()<1){if(F->Clock()-CardsWait>=3600)Give(TEXT("the packet never printed"));return;}
   F->SelectJob(CardsJob);F->CollectChart();if(M->UI)M->UI->Close(true);return;
  }
  if(Card.Stage==J::Packet)
  {
   // Walk to the binder, then file on a later frame (the player's floor and position settle a frame after Place).
   if(!F->NearBinder()&&CardsTries<6)
   {
    const FVector At=S47Three::ToThree(M->Web->PropLocation(TEXT("binder")));
    const double Off[6][2]={{0,.8},{.8,0},{-.8,0},{0,-.8},{.6,.6},{-.6,.6}};
    M->Player->Place(At.X+Off[CardsTries][0],At.Z+Off[CardsTries][1],UE_DOUBLE_PI);++CardsTries;return;
   }
   const bool bOk=F->FilePacket();
   Say(FString::Printf(TEXT("packet filed %d after %d tries"),bOk?1:0,CardsTries));CardsTries=0;
   if(M->UI)M->UI->Close(true);
   if(!bOk){Give(TEXT("the packet could not be filed"));return;}
  }
  CardsStage=bCase?11:50;return;
 }
 if(CardsStage==11)
 {
  // A case test's result sheet comes off the printer: collected, as a player takes it for the case file.
  const int32 Sheets=F->ResultSheets().Num();
  if(Sheets>0&&F->SheetProgress()<1&&F->Clock()-CardsWait<1200)return;
  const bool bOk=Sheets>0&&F->CollectChart();
  if(M->UI)M->UI->Close(true);
  Say(FString::Printf(TEXT("case %d result sheet collected %d (sheets %d -> %d); case %s; next %s"),Card.CaseLine+1,bOk?1:0,Sheets,F->ResultSheets().Num(),*CaseText(Card.CaseLine),*F->CaseStep(Card.CaseLine).Next.Left(160)));
  CardsStage=50;return;
 }
 if(CardsStage==50){CardsDone.Add(CardsId);CardsStage=0;CardsJob=-1;CardsId.Empty();return;}
}

void FS47DevFreeform::StepTour()
{
 auto* F=Session();
 if(StandPlace!=TEXT("tour")||!F||!M->Player||!M->Web||!M->World||M->World->bBusy||M->ModalOpen()||!HoldFor().IsEmpty())return;
 if(F->Taken&&F->Taken->Busy())return;
 // LOOP-NIGHT-WATCH-20261113: a card under way (the night watch from 01:15, back in the control room at 02:00) keeps the tour at SARO
 // until it is through, as a player working it would stay.
 if(bCards&&CardsStage>=1&&CardsStage<90&&M->Web->Area()==TEXT("saro"))return;
 const double H0=FMath::Fmod(F->Clock(),86400.)/3600.,H=H0<12?H0+24:H0;
 if(H<19.9||H>=29.9)return;
 // 0 the control room, 1 Caliche's street, 2 at the wheel on the highway, 3 the farm yard, 4 the open land past the farm.
 static const double Hours[]={20.,21.5,23.,24.5,26.,27.3,28.6,29.4};
 static const int32 Legs[]={0,1,2,3,0,4,2,1};
 int32 Leg=-1;for(int32 I=0;I<8;++I)if(H>=Hours[I])Leg=I;
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 if(Leg<0||(TourNight==Night&&TourLeg==Leg))return;
 TourNight=Night;TourLeg=Leg;
 // PROOF-W4-20261125 (s47.dev.NaturalHeedsWard): after Ward's last warning the small hours in the building
 const bool bAssessOpen=!F->Predecessor.IsValid()||F->Predecessor->Result()==FS47Predecessor::EOutcome::None;
 const int32 To=HeedLeg(CVarS47NaturalHeedsWard.GetValueOnGameThread()!=0,Legs[Leg],F->TimesTaken(),FS47Predecessor::TakenTooOften,bAssessOpen);
 if(To!=Legs[Leg])UE_LOG(LogS47DevFreeform,Display,TEXT("S47: F10 natural tour night %d: Ward's last warning read (taken %d), the building instead of the open (s47.dev.NaturalHeedsWard)"),Night,F->TimesTaken());
 static const TCHAR* const Names[]={TEXT("the control room"),TEXT("Caliche's street"),TEXT("the wheel on the highway"),TEXT("the farm yard"),TEXT("the open land past the farm")};
 UE_LOG(LogS47DevFreeform,Display,TEXT("S47: F10 natural tour night %d: to %s, %s"),Night,Names[To],*ClockText(F->Clock()));
 GoLeg(To);
}

// One leg of a natural run, shared by the tour and the fixed stands: 0 the control room, 1 Caliche's street, 2 at the wheel on the
// highway (a slow roll), 3 the farm yard, 4 the open land past the farm, 5 inside Caliche's shop (door opened as a player would),
// 6 the truck parked on the highway with the engine idling, 7 the truck on the highway rolling a short way (20 game minutes), then still,
// 8 SARO's own yard outside the control room (WEEK-CURVE-20261122, C4: the stand=saro's second place).
void FS47DevFreeform::GoLeg(int32 To)
{
 auto* F=Session();if(!F||!M->Player||!M->Web||!M->World)return;
 static const TCHAR* const Labels[]={TEXT("control room"),TEXT("street"),TEXT("truck-drive"),TEXT("farm yard"),TEXT("open land"),TEXT("shop"),TEXT("truck-idle"),TEXT("truck-short-drive"),TEXT("saro yard")};
 StandLabel=Labels[FMath::Clamp(To,0,8)];
 if(M->World->bDriving){M->World->TestInput=nullptr;M->World->StopDriving();}
 if(To==2||To==6||To==7)
 {
  const double StartX=1.8,StartZ=1500.;
  FS47TripOpts O;O.AtPos=FVector(8000+StartX,S47RoadTerrain::SurfaceY(StartX,StartZ),StartZ);O.AtHeading=0.;O.Leg=TEXT("road");
  M->World->StartTrip(TEXT("road"),TEXT("diner"),O);
  const double T0=F->Clock();
  if(To==6)M->World->TestInput=[]{return FS47DriveIn();};
  else if(To==7)M->World->TestInput=[this,T0]{FS47DriveIn Pedal;auto* D=M&&M->World?M->World->CabDrive():nullptr;auto* S=Session();if(D&&S&&S->Clock()-T0<1200.)Pedal.Throttle=D->Speed<10?1:0;return Pedal;};
  else M->World->TestInput=[this]{FS47DriveIn Pedal;auto* D=M&&M->World?M->World->CabDrive():nullptr;if(D)Pedal.Throttle=D->Speed<10?1:0;return Pedal;};
  return;
 }
 const FVector House=S47FarmHouse::Point(6,4.4)+FVector(-24,0,300);
 const FString Area=(To==1||To==5)?TEXT("diner"):TEXT("saro");
 const auto Stand=[this,To,House]
 {
  if(!M||!M->Player)return;
  if(To==0)M->Player->Place(0,-1.2,UE_DOUBLE_PI);
  else if(To==1)M->Player->Place(7995,2110,0);
  else if(To==5)
  {
   // The gas station's shop (S47RescueJourneyTest): the door is opened by the same use a player makes, then the player is inside.
   M->Player->Place(7983.75,2067.2005,0);
   if(!AS47Props::IsDoorOpen(TEXT("gasDoor"))&&M->Inter)M->Inter->UseId(TEXT("town:gasDoor"));
   M->Player->Place(7981.8,2068.8,0);
  }
  else if(To==3)M->Player->Place(House.X+8,House.Z+10,0);
  else if(To==8)M->Player->Place(Yard().X,Yard().Y,UE_DOUBLE_PI); // (the yard the F10 small things use, with the control room behind)
  else
  {
   // Out on the open ground past the farm, on foot: somewhere the land lets them stand (as StepStand has it).
   bool bPut=false;
   for(int32 I=0;I<24&&!bPut;++I)
   {
    const double A=I*UE_DOUBLE_PI/12,R=60+(I%3)*20;const double X=House.X+FMath::Cos(A)*R,Z=House.Z+FMath::Sin(A)*R;
    if(!M->Player->Walkable(X,Z)||(M->Player->OpenLand&&!M->Player->OpenLand(X,Z))||M->World->Indoors(FVector(X,M->Player->FloorY+1,Z)))continue;
    M->Player->Place(X,Z,A+UE_DOUBLE_PI);bPut=true;
   }
   if(!bPut)M->Player->Place(House.X+60,House.Z+25,0);
  }
  M->Player->Pitch=0;
 };
 if(M->Web->Area()!=Area){if(Area==TEXT("diner"))M->World->PlaceTruck(TEXT("diner"));M->World->Enter(Area);After(.7,Stand);}
 else Stand();
}

// -S47NaturalStand=town|road|saro: the player keeps to one kind of place through each night, in turns every 90 game minutes from 20:00
// to 05:30: town = Caliche's street, then inside the shop; road = the truck parked and idling on the highway, then rolling a short way;
// saro (WEEK-CURVE-20261122, C4) = the control room, then SARO's yard outside it, so that a run of nights shows what SARO itself has.
// Reuses the tour's legs (GoLeg). Nothing is started or cleared.
void FS47DevFreeform::StepFixed()
{
 auto* F=Session();
 if((StandPlace!=TEXT("town")&&StandPlace!=TEXT("road")&&StandPlace!=TEXT("saro"))||!F||!M->Player||!M->Web||!M->World||M->World->bBusy||M->ModalOpen()||!HoldFor().IsEmpty())return;
 if(F->Taken&&F->Taken->Busy())return;
 if(bCards&&CardsStage>=1&&CardsStage<90&&M->Web->Area()==TEXT("saro"))return;
 const double H0=FMath::Fmod(F->Clock(),86400.)/3600.,H=H0<12?H0+24:H0;
 if(H<19.9||H>=29.9)return;
 const int32 Slot=FMath::FloorToInt((H-20.)/1.5);
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 if(Slot<0||(TourNight==Night&&TourLeg==Slot))return;
 TourNight=Night;TourLeg=Slot;
 const bool bTown=StandPlace==TEXT("town");
 const int32 To=StandPlace==TEXT("saro")?((Slot&1)?8:0):bTown?((Slot&1)?5:1):((Slot&1)?7:6);
 UE_LOG(LogS47DevFreeform,Display,TEXT("S47: F10 natural stand=%s night %d: leg %d, %s"),*StandPlace,Night,Slot,*ClockText(F->Clock()));
 GoLeg(To);
}

// Every 15 game minutes of a natural run: where the player is, so that a log can be tallied per place (Tools/director/tally.py).
void FS47DevFreeform::StepAreaLog()
{
 auto* F=Session();
 if(!F||!M->Web||!M->Player)return;
 const int64 Key=(int64)FMath::FloorToDouble(F->Clock()/900.);
 if(Key==AreaLogKey)return;
 AreaLogKey=Key;
 const double H0=FMath::Fmod(F->Clock(),86400.)/3600.;
 if(H0>=8.&&H0<18.)return; // day: nothing to count
 const FString Label=StandLabel.IsEmpty()?(StandPlace.IsEmpty()?FString(TEXT("control room")):StandPlace):StandLabel;
 const bool bIn=M->World&&M->World->Indoors(FVector(M->Player->Pos.X,M->Player->FloorY+1,M->Player->Pos.Z));
 UE_LOG(LogS47DevFreeform,Display,TEXT("S47: F10 natural area night %d %s: area %s, place %s, indoors %d, driving %d"),FS47FreeformSession::NightOf(F->Clock()),*ClockText(F->Clock()),*M->Web->Area(),*Label,bIn?1:0,(M->World&&M->World->bDriving)?1:0);
}

void FS47DevFreeform::StepNatural(double Dt)
{
 auto* F=Session();if(!F||!F->Director)return;
 auto& D=*F->Director;
 // The two the session cannot be told once for all: a real draw each time one is asked.
 D.TestCarDice(FMath::FRand());
 if(F->Aftermath)F->Aftermath->TestDice(FMath::FRand(),FMath::FRand());
 const FString Why=bHold?HoldFor():FString();
 if(Why!=Holding)
 {
  if(!Why.IsEmpty()&&Speed>1&&M->UI)M->UI->Toast(FString::Printf(TEXT("Natural night: x1 for %s."),*Why),3);
  Holding=Why;
 }
 double Use=Why.IsEmpty()?Speed:1;
  if(bCards&&CardsStage>=1&&CardsStage<90)Use=1; // the card is worked at the pace a player works it
 // A formation is worth seeing, but it should not cost a night.
 if(M->SkyVisitors&&M->SkyVisitors->FormationData().bActive&&Use>5)Use=5;
 SpeedUsed=Use;
 if(ScheduleHeld>0)ScheduleHeld-=Dt;else D.TestSchedule(-1.f,-1,Use);
 // What runs on at speed ages at speed: its minutes are the night's minutes, as they are at the wheel. What is held at x1 is.
 D.TestEventPace(Why.IsEmpty()?Use:1.);
 if(Use>1&&Dt>0&&Dt<.5&&!F->Held())
 {
  const double Now=F->Clock();
  F->TestAdvance(FMath::Max(0.,FS47FreeformSession::AdvanceClock(Now,Dt*(Use-1))-Now));
 }
}

// FLERNATT-LENGRE-20261120: the night's line at 08:00, when the night count moves on (FS47FreeformSession::NightOf). The happenings'
// own "summary" line (what came and was noticed) is written at the same turn; this one adds what the night left the player with.
static TAutoConsoleVariable<int32> CVarDevSummaryAfterReview(TEXT("s47.dev.SummaryAfterReview"),1,TEXT("LOOP-CASH-20261123: 1 (default): a natural run's night line waits for the session's 08:00 step, so a weekly sheet is in the week it bills. 0: written at the turn at once, as before."));
void FS47DevFreeform::StepNightSummary()
{
 auto* F=Session();if(!F)return;
 const int32 Now=FS47FreeformSession::NightOf(F->Clock());
 if(SummaryNight==0){SummaryNight=Now;SummaryCash=F->Budget();SummaryTaken=F->TimesTaken();return;}
 if(F->Dead()&&!bSummaryDead)
 {
  bSummaryDead=true;
  UE_LOG(LogS47DevFreeform,Display,TEXT("S47: natural night %d: DEAD at day %d %s (contact; a test run has nothing saved to load)"),Now,F->Day(),*ClockText(F->Clock()));
  if(bUnattended){FPlatformMisc::RequestExitWithStatus(false,2);return;}
 }
 if(ExitAt>0){if(FPlatformTime::Seconds()>=ExitAt){ExitAt=0;FPlatformMisc::RequestExitWithStatus(false,0);}return;}
 if(Now==SummaryNight)return;
 {
  const double WaitNow=FPlatformTime::Seconds();if(SummaryWaitFrom<0)SummaryWaitFrom=WaitNow;
  if(SummaryWaits(CVarDevSummaryAfterReview.GetValueOnGameThread()!=0,F->RulesLive(),F->Day(),F->NextReviewDay(),WaitNow-SummaryWaitFrom))return;
  SummaryWaitFrom=-1;
 }
 const int32 Cash=F->Budget(),Taken=F->TimesTaken();
 const double Att=F->Attention?F->Attention->Score():-1.;
 const int32 Tier=F->Attention?F->Attention->Tier():-1;
 FString Review=F->Predecessor?F->Predecessor->StatusLine():FString();
 UE_LOG(LogS47DevFreeform,Display,TEXT("S47: natural night %d summary: cash $%d (%+d), loan $%d, attention %.1f (tier %d), taken %d (%+d), dead %s, review '%s'"),
  SummaryNight,Cash,Cash-SummaryCash,F->Debt(),Att,Tier,Taken,Taken-SummaryTaken,F->Dead()?TEXT("yes"):TEXT("no"),*Review);
 const int32 Was=SummaryNight;
 SummaryNight=Now;SummaryCash=Cash;SummaryTaken=Taken;
 if(UntilNight>0&&Was>=UntilNight&&bUnattended)
 {
  // A few seconds more, so that the happenings' own line for the night (written when the morning's draw is made) is in the log too.
  UE_LOG(LogS47DevFreeform,Display,TEXT("S47: natural run COMPLETE: night %d reached (-S47NaturalUntil=%d)"),Was,UntilNight);
  ExitAt=FPlatformTime::Seconds()+5.;
 }
}

void FS47DevFreeform::ShowPanel(bool bShow)
{
 bPanelWanted=bShow;
 if(!GEngine||!GEngine->GameViewport)return;
 if(bShow&&!Panel)
 {
  Panel=SNew(SS47DevPanel).Owner(this);
  GEngine->GameViewport->AddViewportWidgetContent(Panel.ToSharedRef(),26);
 }
 else if(!bShow&&Panel)
 {
  GEngine->GameViewport->RemoveViewportWidgetContent(Panel.ToSharedRef());
  Panel.Reset();
 }
}

FString FS47DevFreeform::PanelText() const
{
 auto* F=Session();
 if(!F)return TEXT("DIRECTOR  ikke i Freeform");
 FString T=!M->Rhythm?FString():bPanelTonight?M->Rhythm->TonightText():M->Rhythm->PanelText(bPanelFull); // TONIGHT-20261201
 if(bNatural)T+=FString::Printf(TEXT("\nNATURLIG  x%.0f%s"),SpeedUsed,Holding.IsEmpty()?TEXT(""):*FString::Printf(TEXT("  (x1 for %s)"),*Holding));
 return T;
}

FString FS47DevFreeform::MenuNote() const
{
 auto* F=Session();
 FString T=TEXT("Each line sets the clock and the place, and says what it does. Nothing is saved.");
 if(!F)return T;
 T=FString::Printf(TEXT("Day %d, %s, %s. %s"),F->Day(),*ClockText(F->Clock()),M->Web?*M->Web->Area():TEXT(""),*T);
 if(!DevRun())T+=TEXT(" THIS IS YOUR OWN CASE: most lines need a test run. Run the night, Go to a test run.");
 if(bNatural)T+=FString::Printf(TEXT(" Natural rhythm is on at x%.0f."),Speed);
 return T;
}

void FS47DevFreeform::AddRunNight(FS47DevEvents& E)
{
 static const TCHAR* const G=TEXT("Run the night");
 E.AddFreeform(G,TEXT("Natural rhythm: off"),TEXT("the rules of a real game, here, with nothing saved: what a developer run otherwise switches off"),[this]
 {
  const bool bOn=!bNatural;
  if(!Session())return;
  SetNatural(bOn);
  if(Menu)Menu->Relabel(bOn?TEXT("Natural rhythm: off"):TEXT("Natural rhythm: ON"),bOn?TEXT("Natural rhythm: ON"):TEXT("Natural rhythm: off"));
  if(Menu)Menu->Open();
 });
 E.AddFreeform(G,TEXT("Speed: x1"),TEXT("the clock and the Director's schedule, cycles x1, x5, x15, x30, x60. A night is 45 minutes at x1, 3 at x15"),[this]
 {
  int32 I=0;for(int32 N=0;N<UE_ARRAY_COUNT(SpeedValues);++N)if(SpeedValues[N]==Speed)I=N;
  const FString Was=FString::Printf(TEXT("Speed: %s"),SpeedLabels[I]);
  I=(I+1)%UE_ARRAY_COUNT(SpeedValues);Speed=SpeedValues[I];
  if(Speed>1&&!bNatural)
  {
   SetNatural(true);
   if(Menu)Menu->Relabel(TEXT("Natural rhythm: off"),TEXT("Natural rhythm: ON"));
  }
  if(Menu){Menu->Relabel(Was,FString::Printf(TEXT("Speed: %s"),SpeedLabels[I]));Menu->Open();}
 });
 E.AddFreeform(G,TEXT("Back to x1 for events: on"),TEXT("the speed drops while there is something to see"),[this]
 {
  const FString Was=bHold?TEXT("Back to x1 for events: on"):TEXT("Back to x1 for events: off");
  bHold=!bHold;
  if(Menu){Menu->Relabel(Was,bHold?TEXT("Back to x1 for events: on"):TEXT("Back to x1 for events: off"));Menu->Open();}
 });
 E.AddFreeform(G,TEXT("Panel: off"),TEXT("what can happen now, what is next, and why not; cycles off, short, full, tonight (I kveld: the tension meter, its row and curve)"),[this]
 {
  // TONIGHT-20261201 (slice 8): a fourth step, «I kveld», after full
  const auto Label=[this]{return !bPanelWanted?TEXT("Panel: off"):bPanelTonight?TEXT("Panel: tonight"):bPanelFull?TEXT("Panel: full"):TEXT("Panel: short");};
  const FString Was=Label();
  if(!bPanelWanted){bPanelFull=false;bPanelTonight=false;ShowPanel(true);}
  else if(!bPanelFull)bPanelFull=true;
  else if(!bPanelTonight)bPanelTonight=true;
  else{bPanelFull=false;bPanelTonight=false;ShowPanel(false);}
  if(M->Rhythm)M->Rhythm->SetWatching(bPanelWanted||bNatural);
  if(Menu){Menu->Relabel(Was,Label());Menu->Open();}
 });
 // TONIGHT-20261201 (slice 8, FORSLAG 4.3 «Hopp til natt N»): the clock on to 20:00 of that night and the natural rhythm on, nothing
 // forced, so the night runs by its own seed and rules. Only forward.
 for(const int32 N:{5,12,15,22,26,30})
 {
  E.AddFreeform(G,FString::Printf(TEXT("Jump to night %d"),N),TEXT("the clock on to 20:00 that evening, natural rhythm on, nothing forced; only forward"),[this,N]
  {
   auto* F=Session();
   if(!F)return;
   const double At=S47Tension::JumpClock(N,F->Clock());
   if(At<0){Tell(false,FString::Printf(TEXT("Night %d is not ahead of the clock."),N),3);return;}
   F->TestAdvance(At-F->Clock());
   if(!bNatural)
   {
    SetNatural(true);
    if(Menu)Menu->Relabel(TEXT("Natural rhythm: off"),TEXT("Natural rhythm: ON"));
   }
   UE_LOG(LogS47DevFreeform,Display,TEXT("S47: tension night %d: jumped to %s by F10 (natural rhythm, nothing forced)"),N,*ClockText(F->Clock()));
   Tell(true,FString::Printf(TEXT("Night %d, day %d, %s: natural rhythm."),N,F->Day(),*ClockText(F->Clock())),4);
  });
 }
 // N-10 (s47.tension.FinaleReads): night 30 with the month's count set (what the finale reads), for a picture from the yard: the clock on to
 // 20:00 of night 30 as above (only forward; from a later clock the count is set all the same), the dishes are put when the player is out of their sight
 for(const int32 K:{0,2,3})
 {
  E.AddFreeform(G,FString::Printf(TEXT("Night 30, month seen %d"),K),TEXT("sets the number of array beats the player noticed, jumps to 20:00 of night 30 (only forward); the dishes are put toward the window out of your sight, at the latest as the finale show starts; log: S47: finale"),[this,K]
  {
   auto* F=Session();
   if(!F)return;
   S47DreadArray::SetNoticedForTest(K);
   const double At=S47Tension::JumpClock(30,F->Clock());
   if(At>=0)
   {
    F->TestAdvance(At-F->Clock());
    if(!bNatural){SetNatural(true);if(Menu)Menu->Relabel(TEXT("Natural rhythm: off"),TEXT("Natural rhythm: ON"));}
   }
   UE_LOG(LogS47DevFreeform,Display,TEXT("S47: tension night 30: F10 set the month's count to %d, clock %s"),K,*ClockText(F->Clock()));
   Tell(true,FString::Printf(TEXT("Month seen %d. Night 30, %s: look away from the array; the log says S47: finale."),K,*ClockText(F->Clock())),5);
  });
 }
 E.AddFreeform(G,TEXT("Copy the panel to the log"),TEXT("every line, why and all; S47: rhythm panel"),[this]{if(M->Rhythm){M->Rhythm->LogPanel();Tell(true,TEXT("The panel is in the log."),3);}});
 E.AddFreeform(G,TEXT("Load the rhythm file again"),TEXT("Content/Director/director.json; a file that does not parse gives the standard values"),[this]{if(M->Rhythm){M->Rhythm->Load();Tell(true,FString::Printf(TEXT("Rhythm from: %s."),*M->Rhythm->Source()),4);}});
 E.AddFreeform(G,TEXT("Use the override file"),TEXT("Saved/Director/director.override.json, by hand, in a test run; your own game needs -S47DirectorOverride"),[this]
 {
  if(!M->Rhythm)return;
  if(!DevRun()){Tell(false,TEXT("only in a test run. Your own game needs the start flag -S47DirectorOverride."));return;}
  FString Why;
  if(M->Rhythm->LoadOverride(Why))Tell(true,TEXT("OVERRIDE ACTIVE. Load the rhythm file again to leave it."),5);else Tell(false,Why);
 });
 E.AddFreeform(G,TEXT("Spine: play tonight's lead now"),TEXT("starts tonight's authored spine lead or beat now without waiting for its window"),[this]
 {
  auto* F=Session();
  if(!F||!F->Happenings){Tell(false,TEXT("Freeform only"));return;}
  FString Why;
  const bool bOk=F->Happenings->DevSpinePlayLead(Why);
  Tell(bOk,Why,5);
 });
 E.AddFreeform(G,TEXT("Spine: trigger miss now"),TEXT("triggers the active spine row or beat miss for tonight immediately"),[this]
 {
  auto* F=Session();
  if(!F||!F->Happenings){Tell(false,TEXT("Freeform only"));return;}
  FString Why;
  const bool bOk=F->Happenings->DevSpineTriggerMiss(Why);
  Tell(bOk,Why,5);
 });
 E.AddFreeform(G,TEXT("Stop everything"),TEXT("whatever is running is over; the night goes on"),[this]{ClearRunning();Tell(true,TEXT("Everything running has been stopped."),3);});
 E.AddFreeform(G,TEXT("Go to a test run"),TEXT("a new Freeform developer run in this process; your case stays as it was last saved"),[this]
 {
  if(DevRun()){Tell(true,TEXT("This already is a test run."),3);return;}
  if(!M->Flow)return;
  US47Flow::FStart S;S.bDev=true;S.bFreeform=true;S.CaseId=0;
  M->Flow->StartGame(S);
 });
}

void FS47DevFreeform::AddTimePlace(FS47DevEvents& E)
{
 static const TCHAR* const G=TEXT("Time and place");
 struct FHour{const TCHAR* Label;double Hour;};
 static const FHour Hours[]={{TEXT("Clock: 08:00"),8},{TEXT("Clock: 18:40, dusk"),18.66},{TEXT("Clock: 19:00, the shift"),19},{TEXT("Clock: 21:30"),21.5},{TEXT("Clock: 00:30"),.5},{TEXT("Clock: 01:00"),1},{TEXT("Clock: 02:00"),2},{TEXT("Clock: 03:12"),SmallFrom},{TEXT("Clock: 05:50"),5.83}};
 for(const FHour& H:Hours)
 {
  const double Hour=H.Hour;const FString Label=H.Label;
  E.AddFreeform(G,H.Label,TEXT("forward to the next one"),[this,Hour,Label]
  {
   auto* F=Session();if(!F){Tell(false,TEXT("Freeform only"));return;}
   ToHour(Hour,Hour+.01);Tell(true,FString::Printf(TEXT("Day %d, %s."),F->Day(),*ClockText(F->Clock())),3);
  });
 }
 E.AddFreeform(G,TEXT("Mend the power"),TEXT("a feeder fault left by an earlier line, as if repaired; the array's own fault wants its repair"),[this]
 {
  auto* F=Session();if(!F){Tell(false,TEXT("Freeform only"));return;}
  F->SetPowerFault(false);Tell(true,TEXT("The power is back."),3);
 });
 E.AddFreeform(G,TEXT("Clock: +1 hour"),TEXT("forward"),[this]{auto* F=Session();if(!F)return;F->TestAdvance(3600);Tell(true,FString::Printf(TEXT("Day %d, %s."),F->Day(),*ClockText(F->Clock())),3);});
 E.AddFreeform(G,TEXT("Next day, same hour"),TEXT("new day cards, new draws"),[this]{auto* F=Session();if(!F)return;F->TestAdvance(86400);Tell(true,FString::Printf(TEXT("Day %d, %s."),F->Day(),*ClockText(F->Clock())),3);});
 struct FPlace{const TCHAR* Label;const TCHAR* Area;double X,Z,Yaw;};
 static const FPlace Places[]={{TEXT("Go: control room"),TEXT("saro"),0,-1.2,UE_DOUBLE_PI},{TEXT("Go: SARO yard"),TEXT("saro"),7,19,UE_DOUBLE_PI},{TEXT("Go: among the antennas"),TEXT("saro"),-3.25,-29,0},{TEXT("Go: Alderete yard"),TEXT("saro"),84,510,0},{TEXT("Go: the pasture"),TEXT("saro"),60,240,0},{TEXT("Go: past the fence"),TEXT("saro"),150,240,0},{TEXT("Go: Caliche street"),TEXT("diner"),7995,2250,0}};
 for(const FPlace& P:Places)
 {
  FStage Stage;Stage.Area=P.Area;const double X=P.X,Z=P.Z;Stage.Where=[X,Z]{return FVector2D(X,Z);};Stage.Yaw=P.Yaw;
  const FString Label=P.Label;
  E.AddFreeform(G,P.Label,TEXT("on foot; whatever is running stops"),[this,Stage,Label]{Go(Stage,[this,Label]{Tell(true,Label,3);});});
 }
 // SAVE-SARO-20261108: out of the control room into the yard, as one leaving the station: the departure's autosave and LOG FILED.
 // In a real case it writes the autosave (an autosave slot, never a manual one); a developer run shows the mark and saves nothing.
 E.AddFreeform(G,TEXT("Leave SARO: the departure autosave"),TEXT("control room, then out into the yard; LOG FILED, and the autosave in a real case"),[this]
 {
  FStage In;In.Area=TEXT("saro");In.Where=[]{return FVector2D(0,-1.2);};In.Yaw=UE_DOUBLE_PI;
  Go(In,[this]
  {
   if(!M||!M->Flow){Tell(false,TEXT("Freeform only"));return;}
   M->Flow->DevDeparture();
   FStage Out;Out.Area=TEXT("saro");Out.Where=[]{return FVector2D(7,19);};Out.Yaw=UE_DOUBLE_PI;
   Go(Out,[this]{Tell(true,TEXT("Left SARO: ")+(M&&M->Flow?M->Flow->DepartureNote():FString()),6);});
  });
 });
}

// ---- out on the land, what the shops have, and the radio ----
void FS47DevFreeform::ToLandPlace(const FString& Id,double Off,double From,double To,TFunction<void(double,double)> Then,bool bNeedsDev)
{
 auto* F=Session();
 double X=0,Z=0;
 if(!F||!F->Places||!F->Places->Spot(Id,X,Z)){Tell(false,TEXT("that place is not in this scene"));return;}
 const FVector Road=S47Legs::ORIGINS(TEXT("road"));
 const double WorldX=Road.X+X,WorldZ=Road.Z+Z;
 FStage Stage;Stage.From=From;Stage.To=To;Stage.Area=TEXT("road");Stage.Where=[WorldX,WorldZ,Off]{return FVector2D(WorldX,WorldZ+Off);};Stage.Yaw=0;Stage.bNeedsDev=bNeedsDev;
 Go(Stage,[Then,WorldX,WorldZ]{Then(WorldX,WorldZ);});
}

void FS47DevFreeform::AddLand(FS47DevEvents& E)
{
 static const TCHAR* const G=TEXT("Places out on the land");
 for(const FS47Places::FDef& D:FS47Places::Defs())
 {
  const FString Id=D.Id,Title=D.Title;
  if(Id==TEXT("motel"))continue;
  E.AddFreeform(G,FString::Printf(TEXT("Go: %s"),*Title),TEXT("on foot, in front of it, the clock as it is; E on it finds it"),[this,Id,Title]
  {
   ToLandPlace(Id,5,-1,-1,[this,Title](double X,double Z){AimAt(FVector(X,M->Player->FloorY+1,Z));Tell(true,FString::Printf(TEXT("At %s. E on it finds it, and marks the map."),*Title),5);});
  });
  AddDev(E,G,FString::Printf(TEXT("Lights over %s"),*Title),TEXT("22:00, 110 m off, looking at them; they leave marks"),[this,Id,Title]
  {
   ToLandPlace(Id,110,EveningFrom,EveningTo,[this,Id,Title](double,double)
   {
    auto* F=Session();if(!F||!F->Director)return;
    if(!F->Director->ForceLights(Id)){Tell(false,F->Director->LightPlacePoint(Id).IsZero()?FString::Printf(TEXT("lights do not come to %s: it is not among the Director's places for them"),*Title):WhyRefused(TEXT("town_lights")));return;}
    AimAt(F->Director->EventAnchor());
    Tell(true,FString::Printf(TEXT("Lights low over %s. They go when you come within 70 m, and leave marks."),*Title));
   },true);
  });
  E.AddFreeform(G,FString::Printf(TEXT("Marks at %s, and what comes"),*Title),TEXT("03:12, at the marks; 12 seconds on foot, then the night's own draw of who"),[this,Id,Title]
  {
   ToLandPlace(Id,8,SmallFrom,SmallTo,[this,Id,Title](double,double)
   {
    auto* F=Session();if(!F||!F->FarmSite||!F->Director)return;
    const FVector Point=F->Director->LightPlacePoint(Id);
    if(Point.IsZero()){Tell(false,FString::Printf(TEXT("no marks at %s: it is not among the Director's places for lights"),*Title));return;}
    F->FarmSite->Arm(F->Clock(),Id,Title,M->Web->Area(),Point);F->FarmSite->TestReadyVisit();
    const FVector C=F->FarmSite->Centre();M->Player->Place(C.X+6,C.Z+6,0);M->Player->Pitch=0;AimAt(C);
    Tell(true,FString::Printf(TEXT("Marks at %s. Stay 12 seconds on foot, in the dark, and something comes."),*Title),7);
   });
  });
 }
 // PT-SAUCER-ROCK-20261109: Saucer Rock by day and after midnight, from 14 m off, looking at it. E on it says what the hour shows.
 for(const bool bNight:{false,true})
  E.AddFreeform(G,bNight?TEXT("Saucer Rock by night (01:00)"):TEXT("Saucer Rock by day (11:00)"),bNight?TEXT("on foot, 14 m off, after midnight: E on it, then look past it to the west"):TEXT("on foot, 14 m off, late morning: E on it finds it and marks the map"),[this,bNight]
  {
   ToLandPlace(TEXT("saucer_rock"),14,bNight?1.:11.,bNight?1.75:12.,[this,bNight](double X,double Z)
   {
    AimAt(FVector(X,M->Player->FloorY+2.2,Z));
    auto* F=Session();double Rx=0,Rz=0;const bool bSpot=F&&F->Places&&F->Places->Spot(TEXT("saucer_rock"),Rx,Rz);
    Tell(bSpot,FString::Printf(TEXT("At Saucer Rock (road %.0f, %.0f), %s. E on it: %s"),Rx,Rz,bNight?TEXT("01:00"):TEXT("11:00"),bNight?TEXT("the light past it, kept as a record."):TEXT("the find, and the map marked.")),7);
   });
  });
  // N-59 DUSK-TRAIL-20261205: night 13 at 20:30 by the rock, the claw prints round where the player stood there before (noted now 10 m
 // south-east of it, on foot, as night 9, when this game never was there); they go before the big night's hour, the wind taking them
 E.AddFreeform(G,TEXT("Saucer Rock at dusk, night 13 (20:30)"),TEXT("on foot, 14 m off: claw prints round where you stood there before; cast one before the wind takes them at the big night's hour"),[this]
 {
  auto* F=Session();double Rx=0,Rz=0;
  if(!F||!F->Places||!F->Places->Spot(S47CowTracks::RockId,Rx,Rz)){Tell(false,TEXT("that place is not in this scene"));return;}
  if(!S47CowTracks::DuskTrailOn()){Tell(false,TEXT("s47.cast.DuskTrail or s47.cast.CowTracks is 0"));return;}
  const bool bNoted=F->Casts.WalkedNight>0;
  if(!bNoted){F->Casts.WalkedAt=FVector2D(Rx+7,Rz+7);F->Casts.WalkedNight=9;F->Casts.bWalkedTruck=false;}
  const FVector Road=S47Legs::ORIGINS(TEXT("road"));
  const FVector2D Spot=F->Casts.WalkedAt;
  FStage Stage;Stage.Day=S47CowTracks::DuskNight;Stage.From=20.5;Stage.To=21;Stage.Area=TEXT("road");
  Stage.Where=[Road,Rx,Rz]{return FVector2D(Road.X+Rx,Road.Z+Rz+14);};Stage.Yaw=0;
  Go(Stage,[this,Road,Spot,bNoted]
  {
   auto* Fs=Session();
   const int32 Night=Fs?FS47FreeformSession::NightOf(Fs->Clock()):0;
   AimAt(FVector(Road.X+Spot.X,M->Player->FloorY,Road.Z+Spot.Y));
   Tell(Night==S47CowTracks::DuskNight,FString::Printf(TEXT("Night %d, by the rock. The prints go round road %.0f, %.0f (%s). Look down; the plaster goes in the nearest."),Night,Spot.X,Spot.Y,
    bNoted?TEXT("where you stood before"):TEXT("noted for this run as night 9, on foot")),8);
  });
 });
 static const TCHAR* const K=TEXT("What the shops have, and the radio");
 E.AddFreeform(K,TEXT("Give me everything on offer"),TEXT("spotlight, cot, magnetometer, second logger, film, alarm; this test run only"),[this]
 {
  auto* F=Session();if(!F){Tell(false,TEXT("Freeform only"));return;}
  for(const auto& O:FS47Openings::Defs())F->TestGiveKit(O.Id);
  Tell(true,TEXT("All of it is yours. The spotlight is F in the cab; the cot is at a place on the land; the alarm is in the yard."),6);
 });
 for(const bool bOut:{false,true})
  E.AddFreeform(K,bOut?TEXT("Yard alarm trips, and is put out"):TEXT("Yard alarm trips"),bOut?TEXT("22:00, yard; then it wants a fuse at its box"):TEXT("22:00, yard; lights and klaxon"),[this,bOut]
  {
   FStage Stage;Stage.From=EveningFrom;Stage.To=EveningTo;Stage.Area=TEXT("saro");Stage.Where=[]{return Yard();};Stage.Yaw=UE_DOUBLE_PI;
   Go(Stage,[this,bOut]
   {
    auto* F=Session();if(!F||!F->YardAlarm){Tell(false,TEXT("Freeform only"));return;}
    F->TestGiveKit(TEXT("alarm"));
    F->YardAlarm->TestTrip(bOut?0.f:1.f);
    Tell(true,bOut?TEXT("The klaxon, and then it is out. A fuse at its box puts it right."):TEXT("Lights and klaxon: as if something had come within 48 m."));
   });
  });
 E.AddFreeform(K,TEXT("CB: the next line"),TEXT("the next that fits; each once in a game, and most mean nothing"),[this]
 {
  auto* F=Session();const bool bSaid=F&&F->Tips&&F->Tips->DevCb();
  if(!bSaid)Tell(false,TEXT("no CB here (only sitting in the truck), the CB is busy with another call, or no line is left that fits this game"));else{bLastOk=true;LastText=TEXT("a CB line");}
 });
 // WALKIE-USE-20261108, CB-WALKIE-20261108 and SNEAK-20261108: the walkie in your own hand, the CB apart from it, keeping low.
 E.AddFreeform(K,TEXT("Walkie: Dale calls you"),TEXT("gives you the set on channel 1; T answers within 18 s, or he gives up and it goes on the slip by the phone"),[this]
 {
  auto* F=Session();if(!F||!F->Predecessor){Tell(false,TEXT("Freeform only"));return;}
  if(!F->Predecessor->TestHail())Tell(false,TEXT("the set cannot take it now: a call of his is already out"));
  else Tell(true,FString::Printf(TEXT("Dale is calling on channel 1. %s answers."),*S47Keys::Label(TEXT("walkie"))),6);
 });
 E.AddFreeform(K,TEXT("Walkie: call Dale, as T does"),TEXT("his answer follows the hour and what you are doing; asleep 03:30 to 07:30 and on his way home 17 to 18"),[this]
 {
  if(!M||!M->FieldRadio.IsValid()){Tell(false,TEXT("no set"));return;}
  if(!M->FieldRadio->Owned())M->FieldRadio->TestOwn();
  Tell(true,TEXT("Keyed on the walkie. What comes back depends on the hour, where you are, and the channel."),5);
  After(.4,[this]{if(M&&M->FieldRadio.IsValid())M->FieldRadio->PressTalk();});
 });
 E.AddFreeform(K,TEXT("Walkie: next channel, as Y does"),TEXT("1 Dale's, 2 the district's service band (wagon 23's carrier, out by the old grade), 3 nobody's"),[this]
 {
  if(!M||!M->FieldRadio.IsValid()){Tell(false,TEXT("no set"));return;}
  if(!M->FieldRadio->Owned())M->FieldRadio->TestOwn();
  M->FieldRadio->NextChannel();
  Tell(true,FString::Printf(TEXT("The walkie is on channel %d."),M->FieldRadio->Channel()),4);
 });
 E.AddFreeform(K,TEXT("A stranger's report: CB or walkie"),TEXT("in the truck it comes over the CB; elsewhere Dale passes it on over the walkie"),[this]
 {
  if(!M){return;}
  const bool bCb=FS47FieldRadio::CbAtHand(M);
  FS47FieldRadio::Report(M,TEXT("A rancher on the county road reports lights low over the Baca lease. He says he will not go and look."));
  Tell(true,bCb?TEXT("Over the CB: amber, channel 19."):TEXT("Dale passes it on over the walkie if you carry it on channel 1 (green, WALKIE 1); otherwise it waits for the truck."),6);
 });
 E.AddFreeform(K,TEXT("Keep low, as Ctrl does"),TEXT("crouched or up again: half pace, softer steps, the eye 60 cm lower; seen and heard a little less"),[this]
 {
  if(!M||!M->Player){Tell(false,TEXT("no player"));return;}
  M->Player->SetCrouch(!M->Player->bCrouch);
  Tell(true,M->Player->bCrouch?TEXT("Keeping low."):TEXT("Standing."),3);
 });
 E.AddFreeform(K,TEXT("1420: the next caller"),TEXT("the next that fits; each once in a game"),[this]
 {
  auto* F=Session();const bool bSaid=F&&F->Tips&&F->Tips->DevAm();
  if(!bSaid)Tell(false,TEXT("it needs the truck's radio on 1420 (R in the cab), and a caller left that fits this game"));else{bLastOk=true;LastText=TEXT("a caller on 1420");}
 });
 const auto SleepUntilMorning=[this](FS47FreeformSession::ERest Where,const TCHAR* Say)
 {
  auto* F=Session();if(!F){Tell(false,TEXT("Freeform only"));return;}
  const double Next=(FMath::FloorToDouble((F->Clock()-8*3600.)/86400.)+1)*86400.+8*3600.;
  if(!F->RestAt(Next,Where)){Tell(false,TEXT("rest was refused: something is close by, or a recording is running"));return;}
  Tell(true,FString::Printf(TEXT("%s It is now day %d, %s."),Say,F->Day(),*ClockText(F->Clock())),6);
 };
 E.AddFreeform(K,TEXT("Sleep at the motel"),TEXT("until morning; nothing wakes you there"),[SleepUntilMorning]{SleepUntilMorning(FS47FreeformSession::ERest::Motel,TEXT("A night at the motel."));});
 // SLEEP-TAPE-20261205 (N-35, s47.dread.SleepTape): rest at the station until morning; the hall recorder takes something while you sleep
 E.AddFreeform(K,TEXT("rest now (sleep tape)"),TEXT("at the station until morning, the recorder left on the dresser; then play the cassette there"),[this]
 {
  auto* F=Session();if(!F||!F->Tape){Tell(false,TEXT("Freeform only"));return;}
  if(F->Tape->Carried()){Tell(false,TEXT("put the field recorder back on the dresser first"));return;}
  const int32 Had=F->Tape->Takes().Num();
  const double Next=(FMath::FloorToDouble((F->Clock()-8*3600.)/86400.)+1)*86400.+8*3600.;
  F->Tape->DevSleepTape(true);
  const bool bSlept=F->RestAt(Next,FS47FreeformSession::ERest::Station);
  F->Tape->DevSleepTape(false);
  if(!bSlept){Tell(false,TEXT("rest was refused: something is close by, or a recording is running"));return;}
  const bool bTook=F->Tape->Takes().Num()>Had&&F->Tape->Takes().Last().bUnbidden;
  Tell(bTook,bTook?FString::Printf(TEXT("Slept. Tape %d is on the cassette; nobody pressed RECORD."),F->Tape->Takes().Last().N):FString(TEXT("Slept, but nothing went on the tape (woken too soon, the cassette full, or s47.dread.SleepTape 0)")),6);
 });
 // N-65 (s47.dread.PrinterNotes): the control room printer types back your last field record now (a sampled one if none); then go and tear it off
 E.AddFreeform(K,TEXT("printer types back your notes"),TEXT("now: your last field record on the control room printer, as from night 15 (week 4 adds your last pencil mark)"),[this]
 {
  const FString Why=S47DreadPrinter::DevNotesPrint(M);
  Tell(Why.IsEmpty(),Why.IsEmpty()?FString(TEXT("The printer ran by itself. Go to the printer by RX bank 3 and tear off the sheet.")):Why,6);
 });
 // N-77 (s47.dread.PrinterSubject): the month's sheet now, with the study log's rows (run a Study line above first); then tear it off at the printer
 E.AddFreeform(K,TEXT("printer: the month, with you as the subject"),TEXT("now, any night or hour: the control room printer holds the month's sheet with one row per study-log entry (CLASS SUBJECT, OPERATOR LAMP/ROUTE/MARK ...); tear it off by RX bank 3; log 'S47: dread printer: F10, the month's sheet'"),[this]
 {
  const FString Why=S47DreadPrinter::DevMonthPrint(M);
  Tell(Why.IsEmpty(),Why.IsEmpty()?FString(TEXT("The sheet waits in the printer. Go to RX bank 3 and tear it off.")):Why,6);
 });
 E.AddFreeform(K,TEXT("Sleep on a cot, where you are"),TEXT("until morning; whatever comes by wakes you"),[SleepUntilMorning]{SleepUntilMorning(FS47FreeformSession::ERest::Field,TEXT("A night on the cot."));});
}

// ---- anywhere: every event at a place from the list ----
FString FS47DevFreeform::ChoosePlace(const FS47PlaceNeed& Need) const
{
 auto* F=Session();const FS47EventPlaces* Places=F?F->EventPlaces.Get():nullptr;if(!Places)return FString();
 if(!ChosenPlace.IsEmpty())
 {
  const FS47EventPlace* P=Places->Find(ChosenPlace);
  if(!P)return FString();
  const bool bFits=(Need.All==ES47PlaceTrait::None||P->Has(Need.All))&&(Need.Any==ES47PlaceTrait::None||P->HasAny(Need.Any));
  return bFits?ChosenPlace:FString();
 }
 return Places->Pick(Need,uint32(FPlatformTime::Cycles())).Id;
}

void FS47DevFreeform::ToPlace(const FString& Id,double Off,double From,double To,TFunction<void()> Then,bool bNeedsDev)
{
 auto* F=Session();const FS47EventPlaces* Places=F?F->EventPlaces.Get():nullptr;const FS47EventPlace* P=Places?Places->Find(Id):nullptr;
 if(!P){Tell(false,FString::Printf(TEXT("%s is not on the list of places"),*Id));return;}
 FString Area=FS47EventPlaces::AreaOf(*P);
 // On foot in Caliche is the diner's area.
 if(Area==TEXT("road")&&(P->Region==TEXT("caliche")||P->Region==TEXT("diner")))Area=TEXT("diner");
 const FVector At=S47OpenLand::FromRoad(Area,P->X,P->Z+Off);
 FStage Stage;Stage.From=From;Stage.To=To;Stage.Area=Area;Stage.Where=[At]{return FVector2D(At.X,At.Z);};Stage.Yaw=0;Stage.bNeedsDev=bNeedsDev;
 Go(Stage,MoveTemp(Then));
}

void FS47DevFreeform::AddAnywhere(FS47DevEvents& E)
{
 static const TCHAR* const G=TEXT("Anywhere: events at a place from the list");
 // Which place: random (the draw from where you stand), or each on the list in turn.
 E.AddFreeform(G,TEXT("Place: random"),TEXT("cycles through the list; random is the game's own draw from where you stand"),[this]
 {
  const TArray<FString> Ids=FS47EventPlaces::Ids();
  const int32 At=ChosenPlace.IsEmpty()?-1:Ids.IndexOfByKey(ChosenPlace);
  const FString Was=ChosenPlace.IsEmpty()?FString(TEXT("Place: random")):TEXT("Place: ")+ChosenPlace;
  ChosenPlace=At+1<Ids.Num()?Ids[At+1]:FString();
  const FString Now=ChosenPlace.IsEmpty()?FString(TEXT("Place: random")):TEXT("Place: ")+ChosenPlace;
  if(Menu){Menu->Relabel(Was,Now);Menu->Open();}
 });
 const auto Name=[this](const FString& Id){auto* F=Session();return F&&F->EventPlaces?F->EventPlaces->TitleOf(Id):Id;};
 AddDev(E,G,TEXT("Lights over it, from 110 m"),TEXT("22:00, on its ground, looking at them; they go when you come close, and leave marks"),[this,Name]
 {
  FS47PlaceNeed Need;Need.Kind=TEXT("town_lights");Need.Any=ES47PlaceTrait::Open|ES47PlaceTrait::Town|ES47PlaceTrait::Farm|ES47PlaceTrait::Array|ES47PlaceTrait::Lot;Need.FarShare=.35f;
  const FString Id=ChoosePlace(Need);if(Id.IsEmpty()){Tell(false,TEXT("lights do not come to that place"));return;}
  ToPlace(Id,110,EveningFrom,EveningTo,[this,Id,Name]
  {
   auto* F=Session();if(!F||!F->Director)return;
   if(!F->Director->ForceAt(TEXT("town_lights"),Id)){Tell(false,WhyRefused(TEXT("town_lights")));return;}
   AimAt(F->Director->EventAnchor());
   Tell(true,FString::Printf(TEXT("Lights low over %s. They leave marks when they go."),*Name(Id)));
  },true);
 });
 AddDev(E,G,TEXT("Lights over it, heard of at SARO"),TEXT("22:00, yard; a radio tip, a drive away if it is far"),[this,Name]
 {
  FS47PlaceNeed Need;Need.Kind=TEXT("town_lights");Need.Any=ES47PlaceTrait::Open|ES47PlaceTrait::Town|ES47PlaceTrait::Farm|ES47PlaceTrait::Array|ES47PlaceTrait::Lot;Need.MinM=150;Need.FarShare=.35f;
  FStage Stage;Stage.From=EveningFrom;Stage.To=EveningTo;Stage.Area=TEXT("saro");Stage.bNeedsDev=true;Stage.Where=[]{return Yard();};Stage.Yaw=UE_DOUBLE_PI;
  Go(Stage,[this,Need,Name]
  {
   auto* F=Session();if(!F||!F->Director)return;
   const FString Id=ChoosePlace(Need);
   if(!F->Director->ForceAt(TEXT("town_lights"),Id)){Tell(false,WhyRefused(TEXT("town_lights")));return;}
   Tell(true,FString::Printf(TEXT("The tip goes out: lights over %s."),*Name(F->Director->EventPlace())));
  });
 });
 AddDev(E,G,TEXT("Lights seen from where you stand"),TEXT("22:00, here; the draw picks a place a few hundred metres off on this ground"),[this,Name]
 {
  FStage Stage;Stage.From=EveningFrom;Stage.To=EveningTo;Stage.bStay=true;Stage.bNeedsDev=true;
  Go(Stage,[this,Name]
  {
   auto* F=Session();if(!F||!F->Director)return;
   if(!F->Director->ForceAt(TEXT("farm_lights"),FString())){Tell(false,WhyRefused(TEXT("farm_lights")));return;}
   AimAt(F->Director->EventAnchor());
   Tell(true,FString::Printf(TEXT("Lights low over %s, seen from here."),*Name(F->Director->EventPlace())));
  });
 });
 E.AddFreeform(G,TEXT("Marks at it, and what comes"),TEXT("03:12, at the marks; 12 seconds on foot, then the night's own draw of who"),[this,Name]
 {
  FS47PlaceNeed Need;Need.Kind=TEXT("marks");Need.Any=ES47PlaceTrait::Open|ES47PlaceTrait::Town|ES47PlaceTrait::Farm|ES47PlaceTrait::Array|ES47PlaceTrait::Lot;Need.FarShare=.35f;
  const FString Id=ChoosePlace(Need);if(Id.IsEmpty()){Tell(false,TEXT("no marks at that place"));return;}
  ToPlace(Id,14,SmallFrom,SmallTo,[this,Id,Name]
  {
   auto* F=Session();if(!F||!F->FarmSite||!F->Director||!F->EventPlaces||!M->Web)return;
   const FS47EventPlace* P=F->EventPlaces->Find(Id);if(!P)return;
   F->FarmSite->Arm(F->Clock(),Id,P->Title,FS47EventPlaces::AreaOf(*P),F->Director->LightPlacePoint(Id));F->FarmSite->TestReadyVisit();
   const FVector C=F->FarmSite->Centre();M->Player->Place(C.X+6,C.Z+6,0);M->Player->Pitch=0;AimAt(C);
   Tell(true,FString::Printf(TEXT("Marks at %s. Stay 12 seconds on foot, in the dark, and something comes."),*Name(Id)),7);
  });
 });
 AddDev(E,G,TEXT("Marked ground and fragment at it"),TEXT("11:00, on its ground; photograph it, then pick it up"),[this,Name]
 {
  FS47PlaceNeed Need;Need.Kind=TEXT("landing_trace");Need.All=ES47PlaceTrait::Open;Need.FarShare=.35f;
  const FString Id=ChoosePlace(Need);if(Id.IsEmpty()){Tell(false,TEXT("marked ground needs open ground: choose another place"));return;}
  ToPlace(Id,30,11,18,[this,Id,Name]
  {
   auto* F=Session();if(!F||!F->Director)return;
   if(!F->Director->ForceAt(TEXT("landing_trace"),Id)){Tell(false,WhyRefused(TEXT("landing_trace")));return;}
   AimAt(F->Director->EventAnchor());
   Tell(true,FString::Printf(TEXT("Marked ground and a fragment at %s, ahead of you."),*Name(Id)));
  },true);
 });
 const auto RoomOf=[](const FS47EventPlace& P){return P.DoorKey==TEXT("house")?FString(TEXT("house")):P.Id==TEXT("saro")?FString(TEXT("saro")):P.DoorKey;};
 E.AddFreeform(G,TEXT("Door visit there"),TEXT("03:12, in the room; something tries the door"),[this,RoomOf]
 {
  FS47PlaceNeed Need;Need.Kind=TEXT("door_visit");Need.All=ES47PlaceTrait::Door;Need.FarShare=.35f;
  const FString Id=ChoosePlace(Need);auto* F=Session();const FS47EventPlace* P=F&&F->EventPlaces?F->EventPlaces->Find(Id):nullptr;
  if(!P||RoomOf(*P).IsEmpty()){Tell(false,TEXT("that place has no door it comes to: choose one with a door (the old house, a room in town)"));return;}
  StartDoor(RoomOf(*P),false);
 });
 E.AddFreeform(G,TEXT("Window there"),TEXT("03:12, in the room; a head rises at a window or door you can see"),[this,RoomOf]
 {
  FS47PlaceNeed Need;Need.Kind=TEXT("peek");Need.All=ES47PlaceTrait::Window;Need.FarShare=.35f;
  const FString Id=ChoosePlace(Need);auto* F=Session();const FS47EventPlace* P=F&&F->EventPlaces?F->EventPlaces->Find(Id):nullptr;
  if(!P||RoomOf(*P).IsEmpty()){Tell(false,TEXT("no room to stand in there yet: SARO, the old house or a room in town"));return;}
  StartPeek(RoomOf(*P));
 });
 AddDev(E,G,TEXT("Low lights somewhere on the array"),TEXT("21:00, 18 m from them; where they come after the first time"),[this]
 {
  FStage Stage;Stage.From=21;Stage.To=23.2;Stage.Area=TEXT("saro");Stage.bNeedsDev=true;Stage.Where=[]{return FVector2D(FS47DuskOrb::HomeX,FS47DuskOrb::HomeZ+18);};
  Go(Stage,[this]
  {
   auto* F=Session();if(!F||!F->Director)return;
   if(!F->Director->ForceAt(TEXT("dusk_orb"),FString())){Tell(false,WhyRefused(TEXT("dusk_orb")));return;}
   const FVector A=F->Director->EventAnchor();M->Player->Place(A.X,A.Z+18,0);M->Player->Pitch=0;
   After(.3,[this]{auto* S=Session();if(S&&S->Director)AimAt(S->Director->EventAnchor());});
   Tell(true,TEXT("Low lights over another part of the array. They flee at 7 m."));
  });
 });
 E.AddFreeform(G,TEXT("Where the draw puts things now"),TEXT("from where you stand: nothing starts; the log has the list"),[this,Name]
 {
  auto* F=Session();if(!F||!F->Director||!F->EventPlaces){Tell(false,TEXT("Freeform only"));return;}
  const FString Seen=F->Director->PreviewPlace(TEXT("farm_lights")),Heard=F->Director->PreviewPlace(TEXT("town_lights")),Trace=F->Director->PreviewPlace(TEXT("landing_trace"));
  for(const FS47EventPlace& P:F->EventPlaces->All()){UE_LOG(LogS47DevFreeform,Display,TEXT("S47: F10 place %s: %s, %s, %.0f m, last night %d, used %d"),*P.Id,*P.Title,*FS47EventPlaces::AreaOf(P),F->EventPlaces->DistanceFromPlayer(P),F->EventPlaces->LastNight(P.Id),F->EventPlaces->TimesUsed(P.Id));}
  Tell(true,FString::Printf(TEXT("Lights seen from here: %s. Heard of: %s. Marked ground: %s. %d places on the list."),Seen.IsEmpty()?TEXT("none"):*Name(Seen),Heard.IsEmpty()?TEXT("none"):*Name(Heard),Trace.IsEmpty()?TEXT("none"):*Name(Trace),F->EventPlaces->All().Num()),9);
 });
}

// ---- Reyes, Ward's review, and the keys ----
void FS47DevFreeform::GoReyes(const FString& Id,const FString& Say)
{
 auto* F=Session();if(!F||!F->Predecessor){Tell(false,TEXT("Freeform only"));return;}
 F->Predecessor->TestOn();
 FString Area;double X=0,Z=0;
 if(!F->Predecessor->WorldSpot(Id,Area,X,Z)){Tell(false,FString::Printf(TEXT("%s is not in this scene yet"),*Id));return;}
 FStage Stage;Stage.Area=Area;
 const bool bStation=Area==TEXT("saro");
 const double OffZ=bStation?0:3.5;
 Stage.Where=[X,Z,OffZ]{return FVector2D(X,Z+OffZ);};Stage.Yaw=bStation?UE_DOUBLE_HALF_PI:0;
 Go(Stage,[this,Say]{Tell(true,Say,6);});
}
void FS47DevFreeform::AddReyes(FS47DevEvents& E)
{
 static const TCHAR* const G=TEXT("Reyes: the trail");
 static const TCHAR* const W=TEXT("Ward: the review and how it ends");
 const auto Pred=[this]()->FS47Predecessor*{auto* F=Session();if(!F||!F->Predecessor){Tell(false,TEXT("Freeform only"));return nullptr;}F->Predecessor->TestOn();return F->Predecessor.Get();};
 E.AddFreeform(G,TEXT("Go: Reyes's locker"),TEXT("the east wing's storage room; E opens it"),[this]{GoReyes(TEXT("locker"),TEXT("Reyes's locker, in front of you. E opens it."));});
 E.AddFreeform(G,TEXT("Go: wagon 23"),TEXT("on the flat, on foot, as it stands; E on it, the radio is on"),[this]{GoReyes(TEXT("wagon"),TEXT("Wagon 23. E on it. Its radio is on, and comes back on the next day if you switch it off."));});
 // ROOM6-FREEFORM-20261122 (A9, s47.motel.Room6): in play the shop man on Main has the key from the morning after night 21
 E.AddFreeform(G,TEXT("Go: room 6 at the Sierra, with Reyes's key"),TEXT("the shop man's key now, whatever the day; on the walk before room 6's door, E unlocks it"),[this,Pred]
 {
  if(!FS47Predecessor::Room6On()){Tell(false,TEXT("s47.motel.Room6 is 0: room 6 stays shut"));return;}
  if(auto* P=Pred()){P->TestRoom6Key();GoReyes(TEXT("room6"),TEXT("Room 6's door on the covered walk. E unlocks it with Reyes's key."));}
 });
 // N-55 (s47.motel.Room6Wall): night 22 at 23:30 on the walk before room 6, with the key
 E.AddFreeform(G,TEXT("Room 6: night 22, 23:30, the cards on the wall"),TEXT("unlock, read the cards on the wall and shut the paper: a shadow over the wall; stay 60 s and the handle is tried"),[this,Pred]
 {
  if(!FS47Predecessor::Room6On()||!FS47Predecessor::Room6WallOn()){Tell(false,TEXT("s47.motel.Room6 or s47.motel.Room6Wall is 0"));return;}
  auto* P=Pred();if(!P)return;
  P->TestRoom6Key();
  FString Area;double X=0,Z=0;if(!P->WorldSpot(TEXT("room6"),Area,X,Z)){Tell(false,TEXT("room 6 is not in this scene yet"));return;}
  FStage Stage;Stage.Area=Area;Stage.Day=FS47Predecessor::WallNight;Stage.From=23.5;Stage.To=23.9;Stage.Yaw=UE_DOUBLE_HALF_PI;
  Stage.Where=[X,Z]{return FVector2D(X,Z);};
  Go(Stage,[this]{Tell(true,TEXT("Room 6's door, night 22, 23:30. E unlocks it; read the cards over the bed, then shut the paper."),7);});
 });
 for(const S47PredecessorText::FTagDef& D:S47PredecessorText::Tags())
 {
  const FString Doc=D.Doc,Place=D.Place;
  E.AddFreeform(G,FString::Printf(TEXT("Go: Reyes's tag at the %s"),*Place),TEXT("on foot, in front of it; E reads it, and it points on"),[this,Doc,Place]{GoReyes(Doc,FString::Printf(TEXT("Reyes's survey tag at the %s. E reads it."),*Place));});
 }
 E.AddFreeform(G,TEXT("Read: April's binder, and its gap"),TEXT("the page opens here; records room's binder or OPS archive in play"),[Pred]{if(auto* P=Pred())P->TestFound(TEXT("gap"));});
 for(const S47PredecessorText::FCaseNote& N:S47PredecessorText::CaseNotes())
 {
  const FString Doc=N.Doc,Case=N.CaseTitle;
  E.AddFreeform(G,FString::Printf(TEXT("Read: Reyes's note in %s"),*Case),TEXT("turns up in the tray in play, when that case opens"),[Pred,Doc]{if(auto* P=Pred())P->TestFound(Doc);});
 }
 for(const TCHAR* Who:{TEXT("dale"),TEXT("attendant"),TEXT("deputy"),TEXT("host"),TEXT("radio_woman"),TEXT("souvenir_man"),TEXT("ward")})
 {
  const FString Id=Who;
  E.AddFreeform(G,FString::Printf(TEXT("Talk: %s"),S47PredecessorText::Person(Id)->Title),TEXT("the words they have for the new operator"),[Pred,Id]{if(auto* P=Pred())P->Talk(Id);});
 }
 E.AddFreeform(G,TEXT("Dale on the walkie: the next line that is due"),TEXT("each once, at most one a day in play; gives you the set"),[Pred,this]{if(auto* P=Pred()){if(!P->TestBark())Tell(false,TEXT("Nothing is due from Dale yet: read the letter, open the locker, read a tag or file a job."));}});
 E.AddFreeform(G,TEXT("Phone: who to call"),TEXT("the same panel as the control room phone; Dale or Ward (her office hours), and the walkie slip if the walkie was not with you"),[Pred]{if(auto* P=Pred())P->UsePhone();});
 E.AddFreeform(G,TEXT("The phone rings: Nora"),TEXT("once, in play, after five finds; pick up the control room phone"),[Pred,this]{if(auto* P=Pred()){P->TestRing();Tell(true,TEXT("It rings for 45 seconds. The control room phone answers it."),5);}});
 E.AddFreeform(W,TEXT("Ward's first letter"),TEXT("in play it lies in the OPS tray on the first day; the date of a new game is day 1 = Monday April 28"),[Pred]{if(auto* P=Pred())P->TestLetter();});
 E.AddFreeform(W,TEXT("Ward's Monday note"),TEXT("as it would be this week, by what you have filed"),[Pred]{if(auto* P=Pred())P->TestWeek();});
 E.AddFreeform(W,TEXT("Run to the assessment"),TEXT("the clock jumps to the assessment day; the outcome is what this game's numbers give"),[Pred,this]{if(auto* P=Pred()){P->TestAssessNow();Tell(true,TEXT("Assessed by what is really there. The letter is in the OPS tray."),6);}});
 struct FResult{const TCHAR* Label;const TCHAR* Note;FS47Predecessor::EOutcome Outcome;};
 static const FResult Results[]={
  {TEXT("Outcome: SARO stays open"),TEXT("you play on; nothing removed"),FS47Predecessor::EOutcome::Stays},
  {TEXT("Outcome: closes, and you know what can be known"),TEXT("knowing, not solving; you can stay out the notice"),FS47Predecessor::EOutcome::KnowsEnough},
  {TEXT("Outcome: closes, and you have your originals"),TEXT("nothing removed; you can stay out the notice"),FS47Predecessor::EOutcome::ClosedOriginals},
  {TEXT("Outcome: closes, with nothing to show"),TEXT("you can stay out the notice"),FS47Predecessor::EOutcome::ClosedNothing},
  {TEXT("Outcome: you are gone, and someone else starts"),TEXT("the letter to the next operator; go back, or start as them"),FS47Predecessor::EOutcome::Gone},
 };
 for(const FResult& R:Results)
 {
  const FS47Predecessor::EOutcome Outcome=R.Outcome;
  E.AddFreeform(W,R.Label,R.Note,[Pred,Outcome]{if(auto* P=Pred())P->TestOutcome(Outcome);});
 }
 E.AddFreeform(W,TEXT("Go: the key board"),TEXT("by the lockers; E hangs up your keys, and asks first"),[this]{GoReyes(TEXT("keys"),TEXT("The key board beside the lockers. E, and it asks you first."));});
 E.AddFreeform(W,TEXT("Keys: the question"),TEXT("the same panel as at OPS and at the board"),[Pred]{if(auto* P=Pred())P->OpenKeys();});
 E.AddFreeform(W,TEXT("Keys: leave, as things stand"),TEXT("the ending, from this game's real state; take them back, or go to the title"),[Pred]{if(auto* P=Pred())P->TestLeave();});
}

void FS47DevFreeform::AddEntries(FS47DevEvents& E)
{
 Menu=&E;
 AddRunNight(E);
 AddTimePlace(E);
 AddGrade(E); // SCEN-GRADE-20261122
 AddDirector(E);
 AddArrayWork(E); // ARRAY-WORK-20261120
 AddFirstHour(E); // FIRSTHOUR-20261122
 AddIndoors(E);
 AddIndoorQuiet(E); // INDOOR-QUIET-20261120
 AddSites(E);
 AddHighway(E);
 AddTaken(E);
 AddAfter(E);
 AddLand(E);
 AddAnywhere(E);
 AddReyes(E);
 AddMail(E);
 AddLateCases(E);
 AddHappenings(E);
 AddOmens(E);
 AddMapLog(E);
 AddTown(E);
 S47TownMapDev::Add(E, M); // PCG-CALICHE-20261123: F10 "Town map (M4)"
 S47TownMapDev::SetStager([this](const FVector2D& Eye,const FVector2D& Look,TFunction<void()> Then)
 {
  // The road's land is walked in the diner's area: stand at the shot's road-local eye, facing its look point.
  const FVector Origin=S47Legs::ORIGINS(TEXT("diner"));
  FStage Stage;Stage.Area=TEXT("diner");
  Stage.Where=[Eye,Origin]{return FVector2D(Origin.X+Eye.X,Origin.Z+Eye.Y);};
  const FVector2D D=(Look-Eye).GetSafeNormal();Stage.Yaw=FMath::Atan2(-D.X,-D.Y);Stage.Pitch=-.04;
  Go(Stage,MoveTemp(Then));
 });
 AddWeather(E);
 AddWeatherAll(E); // WEATHER-ALL-20261125
 AddPhysics(E);
 AddLooks(E);
 AddPhotoTex2(E);
 AddEconomy(E);
 AddEyeGlint(E);
 AddTripoNew(E);
 AddTripo5(E);
 AddRedHill(E); // SCEN-REDHILL-20261122
 AddHaulroad(E); // SCEN-HAULROAD-20261122
 AddReach(E);
 AddWorldFixes(E);
 AddSaroFixes(E);
 AddFarmLights(E);
 S47NightPage::Add(E,M); // NIGHT-PAGE-20261203: F10 "Tonight (N)"
 AddFarmGate(E);
 AddDread(E);
 AddSideband(E);
 AddTv(E);
 AddTownDay(E);
 AddWorldLife(E); // WORLD-LIFE-20261114, TOWN-HUMOUR-20261122
 AddWeekCase(E);
 AddDossier(E);
 AddSiege(E); // SCEN-SIEGE-20261122
 AddPump(E); // SCEN-PUMP-20261122
 // DEV TOY (Tom, 13 November): "Wave shooter (dev toy)", start and stop (S47DevWaves.h).
 Waves=MakeShared<FS47DevWaves>(M);
 Waves->AddEntries(E);
}

bool FS47DevFreeform::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&](bool bGood,const TCHAR* What){Lines.Add(FString::Printf(TEXT("%s devFreeform: %s"),bGood?TEXT("ok"):TEXT("FAIL"),What));bOk&=bGood;};
 Check(!PutsDownUnread(true,false,true),TEXT("Natural rhythm turned on from F10: an open F10 menu or sheet stays open (Tom 12 Nov)"));
 Check(PutsDownUnread(true,true,true)&&!PutsDownUnread(true,true,false),TEXT("a run nobody plays (-S47NaturalNight) still puts an open sheet down"));
 Check(!PutsDownUnread(false,true,true)&&!PutsDownUnread(false,false,true),TEXT("without Natural rhythm nothing is put down"));
 Check(SummaryWaits(true,true,8,8,0)&&!SummaryWaits(true,true,8,15,0)&&!SummaryWaits(false,true,8,8,0)&&!SummaryWaits(true,false,8,8,0)&&!SummaryWaits(true,true,8,8,SummaryWaitMax),
  TEXT("LOOP-CASH: the night line waits for the weekly sheet the 08:00 turn owes (day 8, sheet due day 8), not once it is paid, not with s47.dev.SummaryAfterReview 0 or no rules, and never past its limit"));
 {
  const int32 TooMany=FS47Predecessor::TakenTooOften;
  Check(HeedLeg(true,3,TooMany-1,TooMany,true)==0&&HeedLeg(true,4,TooMany-1,TooMany,true)==0&&HeedLeg(true,1,TooMany-1,TooMany,true)==1&&HeedLeg(true,2,TooMany-1,TooMany,true)==2
   &&HeedLeg(true,3,TooMany-2,TooMany,true)==3&&HeedLeg(true,3,TooMany-1,TooMany,false)==3&&HeedLeg(false,3,TooMany-1,TooMany,true)==3,
   TEXT("PROOF-W4: with the next stretch the last, the natural tour keeps the farm yard's and the open land's legs in the control room; the street and the wheel as before; not before, not once the assessment is decided, not with s47.dev.NaturalHeedsWard 0"));
 }
 Check(DevGateRefuses(true,false,true)&&!DevGateRefuses(true,true,true)&&!DevGateRefuses(true,false,false)&&!DevGateRefuses(false,false,true),
  TEXT("TOM-1127-20: a line that needs a developer run is refused before the move in a normal run, and never in a developer run or by a line that needs none"));
 bOk&=FS47DevWaves::SelfTest(Lines); // DEV TOY: the wave shooter's rules ("devWaves:")
 return bOk;
}

void FS47DevFreeform::Stop()
{
 // A new game or the title: the session these were set on has gone.
 if(Waves)Waves->Stop(TEXT("the session ended"));
 Waiting.Reset();bNatural=false;bUnattended=false;Speed=SpeedUsed=1;Holding.Empty();bFlagRead=false;
 if(EyeGlintClear)EyeGlintClear();
 if(TripoNewClear)TripoNewClear();
 if(Tripo5Clear)Tripo5Clear();
 if(WorldFixesClear)WorldFixesClear();
 if(Menu)
 {
  Menu->Relabel(TEXT("Natural rhythm: ON"),TEXT("Natural rhythm: off"));
  for(const TCHAR* L:SpeedLabels)Menu->Relabel(FString::Printf(TEXT("Speed: %s"),L),TEXT("Speed: x1"));
 }
 bPanelFull=false;bPanelTonight=false; // (TONIGHT-20261201)
 if(Menu){Menu->Relabel(TEXT("Panel: short"),TEXT("Panel: off"));Menu->Relabel(TEXT("Panel: full"),TEXT("Panel: off"));Menu->Relabel(TEXT("Panel: tonight"),TEXT("Panel: off"));}
 if(M&&M->Rhythm)M->Rhythm->SetWatching(false);
 ShowPanel(false);
}

void FS47DevFreeform::Step(double Dt)
{
 if(!M)return;
 if(Waves)Waves->Step(Dt); // DEV TOY: the wave shooter, when it runs (S47DevWaves.h)
 // Ticks only while the night runs: a menu holds them as it holds the night.
 if(M->Mode==US47Main::EMode::Play&&!M->bPausedByMenu&&!M->ModalOpen()&&Dt>0)
 {
  // Run in turn, a finished one may add another.
  TArray<FWait> Now=MoveTemp(Waiting);Waiting.Reset();
  for(FWait& W:Now)
  {
   W.Left-=Dt;
   if(W.Cond)
   {
    if(W.Cond()){if(W.Fn)W.Fn();}
    else if(W.Left<=0){if(W.Else)W.Else();}
    else Waiting.Add(MoveTemp(W));
   }
   else if(W.Left<=0){if(W.Fn)W.Fn();}
   else Waiting.Add(MoveTemp(W));
  }
 }
 // NIGHT-20261110: a sheet the night puts in front of the player (the note on the desk) holds the night until it is read; the card player reads it and puts it down.
 {
  static double ModalHeld=0;
  // F10-CLOSES-20261112 (Tom: "the F10 menu closes by itself after a few seconds"): only a run nobody plays (-S47NaturalNight with
  // -unattended or -S47SmokeTest on the command line) has its sheets put down. With Natural rhythm turned on from F10 the player is there, and this closed F10
  // itself, the truck's menu and every sheet after six seconds.
  if(PutsDownUnread(bNatural,bUnattended,M->Mode==US47Main::EMode::Play&&!M->bPausedByMenu&&M->ModalOpen()&&M->UI)){ModalHeld+=FApp::GetDeltaTime();if(ModalHeld>UnreadSeconds){ModalHeld=0;UE_LOG(LogS47DevFreeform,Display,TEXT("S47: natural night: a sheet lay open 6 s with nobody at it; put down"));M->UI->Close();}}
  else ModalHeld=0;
 }
 if(!Session())return;
 if(!bFlagRead)
 {
  bFlagRead=true;
  // -S47NaturalNight=15: a test run that starts this way, from the title's Developer screen or a script.
  double Flag=0;
  if(FParse::Value(FCommandLine::Get(),TEXT("S47NaturalNight="),Flag)&&DevRun())
  {
   // Critic 12 Nov: the title's Developer screen starts the same flag with a human at the keys; only a run nobody plays (the
   // command line's -unattended or -S47SmokeTest) has its sheets put down.
   Speed=FMath::Clamp(Flag,1.,60.);bUnattended=FParse::Param(FCommandLine::Get(),TEXT("unattended"))||FParse::Param(FCommandLine::Get(),TEXT("S47SmokeTest"));SetNatural(true);
   if(Menu)Menu->Relabel(TEXT("Natural rhythm: off"),TEXT("Natural rhythm: ON"));
   // -S47NaturalDay=2: begin at 17:00 on that day, past the first night's grace, with every rule live. Nothing else is set.
   int32 FromDay=0;
   if(auto* F0=Session();F0&&FParse::Value(FCommandLine::Get(),TEXT("S47NaturalDay="),FromDay)&&FromDay>F0->Day())
   {
    const double To=(FromDay-1)*86400.+17*3600.;
    F0->TestAdvance(FMath::Max(0.,To-F0->Clock()));
    UE_LOG(LogS47DevFreeform,Display,TEXT("S47: F10 natural night from day %d %s"),F0->Day(),*ClockText(F0->Clock()));
   }
   FParse::Value(FCommandLine::Get(),TEXT("S47NaturalStand="),StandPlace);
   FParse::Value(FCommandLine::Get(),TEXT("S47NaturalUntil="),UntilNight);
   {int32 CardsFlag=0;bCards=FParse::Value(FCommandLine::Get(),TEXT("S47NaturalCards="),CardsFlag)&&CardsFlag>0;}
   // -S47NaturalBig=1: the big nights of a real game in this run too (a run begun after night 3 gets the week 2 and 3 rounds).
   {int32 BigFlag=0;if(FParse::Value(FCommandLine::Get(),TEXT("S47NaturalBig="),BigFlag)&&BigFlag>0&&M->Freeform&&M->Freeform->Happenings){M->Freeform->Happenings->DevBigNatural();UE_LOG(LogS47DevFreeform,Display,TEXT("S47: natural night: big nights on for this run"));}}
   // -S47NaturalHold=0: nothing drops the speed to x1, for a run over many nights where what matters is what comes and where.
   int32 HoldFlag=1;
   if(FParse::Value(FCommandLine::Get(),TEXT("S47NaturalHold="),HoldFlag)&&HoldFlag==0)
   {
    bHold=false;
    if(Menu)Menu->Relabel(TEXT("Back to x1 for events: on"),TEXT("Back to x1 for events: off"));
   }
  }
 }
 if(bNatural){StepNatural(Dt);StepStand();StepTour();StepFixed();StepAreaLog();StepCards();StepNightSummary();}
 StepSweep(Dt);
 StepWorld04(Dt);
}

// Every line of the menu's Freeform groups, by its own function, from where the last one left off. Reads what each says about itself; how
// it looks is for the pictures, and a line that started may still be wrong to the eye.
void FS47DevFreeform::StepSweep(double Dt)
{
 if(!bSweepInit)
 {
  bSweepInit=true;FParse::Value(FCommandLine::Get(),TEXT("S47DevSweep="),SweepDir);FParse::Value(FCommandLine::Get(),TEXT("S47DevSweepGroup="),SweepOnly);
  // VISIBLE-GEAR-20261114: -S47GearShots=/tmp/dir is the sweep of the "Visible gear" group alone (S47PhysicsDev.cpp: gear-<what>.png)
  if(SweepDir.IsEmpty()&&FParse::Value(FCommandLine::Get(),TEXT("S47GearShots="),SweepDir))SweepOnly=TEXT("Visible gear");
  // TRIPO5-20261121: -S47Tripo5Lineup=/tmp/dir is the sweep of the "Tripo 5" group alone (S47Tripo5Dev.cpp: tripo5-<id>-<when>.png)
  if(SweepDir.IsEmpty()&&FParse::Value(FCommandLine::Get(),TEXT("S47Tripo5Lineup="),SweepDir))SweepOnly=TEXT("Tripo 5");
  FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  if(!SweepDir.IsEmpty()&&(!SweepDir.StartsWith(TEXT("/tmp/"))||!User.StartsWith(TEXT("/tmp/"))||!DevRun())){UE_LOG(LogS47DevFreeform,Error,TEXT("S47: F10 sweep needs a /tmp directory and profile, in a developer run"));SweepDir.Empty();FPlatformMisc::RequestExitWithStatus(false,1);}
 }
 if(SweepDir.IsEmpty()||!Menu)return;
 TArray<const FS47DevEvents::FEvent*> Lines;
 for(const auto& Ev:Menu->Events())if(Ev.bFreeform&&Ev.Group!=TEXT("Run the night")&&Ev.Group!=TEXT("Time and place")&&!Ev.Group.StartsWith(TEXT("No line"))&&(SweepOnly.IsEmpty()||Ev.Group==SweepOnly))Lines.Add(&Ev);
 // An exact label keeps a focused exercise stable if the group is reordered.
 static FString QuickLabel;
 static const bool bQuick=FParse::Value(FCommandLine::Get(),TEXT("S47DevSweepLabel="),QuickLabel,false)
  ||FParse::Param(FCommandLine::Get(),TEXT("S47DevSweepLabel"));
 if(bQuick)
 {
  Lines.RemoveAll([](const FS47DevEvents::FEvent* Ev){return Ev->Label!=QuickLabel;});
  if(QuickLabel.IsEmpty()||SweepOnly.IsEmpty()||Lines.Num()>1)
  {
   UE_LOG(LogS47DevFreeform,Error,TEXT("S47: F10 quick needs one group and a unique label"));
   SweepDir.Empty();FPlatformMisc::RequestExitWithStatus(false,1);return;
  }
 }
 SweepWait-=Dt;
 // The menu's lines may not be there yet in the first frames of a game: a sweep that found none ended at once with "0 of 0"
 // (9 November, Reach and skies). Wait up to a minute for them before saying so.
 if(Lines.IsEmpty()&&SweepIndex==0&&SweepWait>-60)return;
 if(bSweepPending)
 {
  // The line's own work, then a moment for it to show (allow up to 109 s for BigNight HoldMost+Record sweeps).
  if(!Waiting.IsEmpty()&&SweepWait>-105)return;
  if(SweepWait>0)return;
  if(!Lines.IsValidIndex(SweepIndex))
  {
   UE_LOG(LogS47DevFreeform,Error,TEXT("S47: F10 pending line disappeared"));
   SweepDir.Empty();FPlatformMisc::RequestExitWithStatus(false,1);return;
  }
  if(bQuick&&!Waiting.IsEmpty()){bLastOk=false;LastText=TEXT("timed out waiting for the line");}
  const auto* L=Lines[SweepIndex];
  (bLastOk?SweepGood:SweepBad)+=1;
  UE_LOG(LogS47DevFreeform,Display,TEXT("S47: F10 sweep %d/%d %s: %s / %s: %s"),SweepIndex+1,Lines.Num(),bLastOk?TEXT("PASS"):TEXT("FAIL"),*L->Group,*L->Label,*LastText);
  FScreenshotRequest::RequestScreenshot(SweepDir/FString::Printf(TEXT("sweep-%03d.png"),SweepIndex),false,false);
  bSweepPending=false;++SweepIndex;SweepWait=.5;
  return;
 }
 if(SweepWait>0)return;
 if(SweepIndex>=Lines.Num())
 {
  // Only reached with -S47DevSweep= / -S47GearShots= given (SweepDir is empty otherwise). Wait ~1.5 s so the last picture is written, then exit.
  if(SweepIndex==Lines.Num())
  {
   if(bQuick){UE_LOG(LogS47DevFreeform,Display,TEXT("S47: F10 quick %s: %s / %s"),Lines.Num()==1&&SweepGood==1&&!SweepBad?TEXT("PASS"):TEXT("FAIL"),*SweepOnly,*QuickLabel);}
   else {UE_LOG(LogS47DevFreeform,Display,TEXT("S47: F10 sweep COMPLETE: %d started, %d refused, of %d"),SweepGood,SweepBad,Lines.Num());}
   ++SweepIndex;SweepWait=1.5;return;
  }
  const int32 ExitCode=(SweepBad>0||Lines.IsEmpty())?1:0;
  SweepDir.Empty();FPlatformMisc::RequestExitWithStatus(false,ExitCode);return;
 }
 ClearRunning();
 if(M->UI)M->UI->Close(true);
 bLastOk=!bQuick;LastText=TEXT("no word from the line");
 const auto* L=Lines[SweepIndex];
 UE_LOG(LogS47DevFreeform,Display,TEXT("S47: F10 sweep line %d/%d: %s / %s"),SweepIndex+1,Lines.Num(),*L->Group,*L->Label);
 if(L->Fn)L->Fn();
 bSweepPending=true;SweepWait=4;
}
