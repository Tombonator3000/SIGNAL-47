#include "S47SchoolYard.h"
#include "S47AlienKinds.h"
#include "S47Arroyo.h"
#include "S47NightRhythm.h"
#include "S47Sneak.h"
#include "HAL/IConsoleManager.h"

// SCEN-SCHOOLYARD-20261121: the pure part of scenario D (S47SchoolYard.h). The world's part is S47SchoolYardPlay.cpp.
namespace S47SchoolYardLocal
{
 TAutoConsoleVariable<int32> CvSchoolYard(TEXT("s47.scen.SchoolYard"),1,TEXT("Scenario D, the schoolyard (ALIEN_SCENARIOS_20261121): 1 on the small ones' nights of week two (nights 8 to 14), the prints in the sand by day, the chalk drawings and the swing that moves by itself, the bell's clapper, the yard lamp and a planned site visit of two to four small ones at the school (or the cemetery, or the trailer); 0 as before (the plain school_swing happening and the plain site visits)."));
 // Salts of the seed's draws.
 constexpr uint32 SaltPlace=0x53595031u,SaltGroup=0x53594752u;
 const double TapTimes[FS47SchoolYard::BellTaps]={0.,1.25,2.05};
}

const TCHAR* const FS47SchoolYard::Places[3]={TEXT("school"),TEXT("cemetery"),TEXT("h08")};

bool FS47SchoolYard::Enabled(){return S47SchoolYardLocal::CvSchoolYard.GetValueOnGameThread()!=0;}

FString FS47SchoolYard::PlaceFor(int32 Seed)
{
 // The doc's place first: the school in three games of five, the cemetery or the trailer in one each.
 const float R=FS47NightRhythm::Roll(Seed,FirstNight,S47SchoolYardLocal::SaltPlace);
 return Places[R<.6f?0:R<.8f?1:2];
}
bool FS47SchoolYard::SmallNight(int32 Seed,int32 Night,int32 ForcedNight)
{
 if(ForcedNight>0)return Night==ForcedNight;
 if(Night<FirstNight||Night>LastNight)return false;
 ES47AlienKind K;return S47AlienKinds::WeekKind(Seed,Night,K)&&K==ES47AlienKind::Roswell;
}
int32 FS47SchoolYard::GroupFor(int32 Seed,int32 Night)
{
 const float R=FS47NightRhythm::Roll(Seed,Night,S47SchoolYardLocal::SaltGroup);
 return FMath::Clamp(2+int32(FMath::Clamp(R,0.f,.999f)*3.f),2,4);
}
double FS47SchoolYard::SwingEnvelope(double Age,double Run)
{
 if(!FMath::IsFinite(Age)||!FMath::IsFinite(Run)||Age<0||Age>=Run)return 0.;
 const double In=FMath::Clamp(Age/SwingRampIn,0.,1.),Out=FMath::Clamp((Run-Age)/SwingRampOut,0.,1.);
 return FMath::SmoothStep(0.,1.,FMath::Min(In,Out));
}
double FS47SchoolYard::SwingAngle(double Age,double Envelope)
{
 if(!FMath::IsFinite(Age)||!FMath::IsFinite(Envelope))return 0.;
 return FMath::Clamp(Envelope,0.,1.)*SwingMaxRad*FMath::Sin(2.*UE_DOUBLE_PI*FMath::Max(0.,Age)/SwingPeriod);
}
double FS47SchoolYard::TapAt(int32 Tap){return S47SchoolYardLocal::TapTimes[FMath::Clamp(Tap,0,BellTaps-1)];}
FVector2D FS47SchoolYard::PrintAt(int32 Index,double* OutYaw)
{
 // A ring of them round the bars, close in, each turned along the ring, going in and none coming out.
 const int32 I=FMath::Clamp(Index,0,PrintCount-1);
 const double Ang=I*2.*UE_DOUBLE_PI/PrintCount+((I*37)%7)*.03,R=1.25+((I*13)%5)*.09;
 if(OutYaw)*OutYaw=Ang+UE_DOUBLE_PI/2.+.35;
 return FVector2D(FMath::Cos(Ang)*R,FMath::Sin(Ang)*R);
}
const TCHAR* FS47SchoolYard::PhaseName(EPhase InP)
{
 switch(InP){case EPhase::Off:return TEXT("off");case EPhase::Waiting:return TEXT("waiting");case EPhase::Signs:return TEXT("signs");case EPhase::Omen:return TEXT("omen");
  case EPhase::Marks:return TEXT("marks");case EPhase::Visit:return TEXT("visit");case EPhase::After:return TEXT("after");case EPhase::Done:return TEXT("done");}
 return TEXT("off");
}

FS47SchoolYard::FOut FS47SchoolYard::Step(double Dt,const FIn& In)
{
 FOut O;
 const double Dtc=FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.5):0.;
 if(In.Night!=StepNight)
 {
  // A new night: what is done once a night may come again (not the caller, not the visit that was had).
  StepNight=In.Night;SwingAge=-1;SwingGap=0;RunsTonight=0;BellsTonight=0;BellBurst=-1;BellClock=0;BurstTap=BellTaps;TapeFor=0;ArmCool=0;ArmAfter=0;bArmAsked=false;bBellWaiting=true;
 }
 const bool bOn=Enabled()&&In.bLive;
 // What the visit left: the prints at the sand by the next evening, the night it came and the day after (even if that is not one of their nights).
 const bool bLeft=bOn&&VisitNight>0&&(VisitNight==In.Night||(VisitNight==In.Night-1&&PrintsHour(In.Hour)));
 const bool bOpen=bOn&&In.Night>=FirstNight&&In.Night<=LastNight&&(In.bForced||SmallNight(In.Seed,In.Night));
 O.bPrints=bLeft;
 if(!bOpen){P=bLeft?EPhase::After:EPhase::Off;return O;}
 // 1 and 2: by day the prints; from dusk the lamp; the drawings from 21:00.
 O.bPrints|=PrintsHour(In.Hour);
 O.bChalk=EveningHour(In.Hour,ChalkFrom);
 O.bLamp=In.bYard&&In.Hour>=PrintsUntil&&In.Hour<NightEnd;
 const bool bNear=In.PlaceM<=OmenM&&In.bOutside&&!In.bVisitOn;
 bool bSound=false;
 // The swing in the middle of the three: no wind, slow and even; it stops dead for the lamp or a step too near, once, for the night.
 if(In.bYard&&EveningHour(In.Hour,SwingFrom)&&CutNight!=In.Night&&bNear&&In.bStill)
 {
  if(SwingAge<0)
  {
   SwingGap-=Dtc;
   if(SwingGap<=0&&RunsTonight<SwingRuns&&In.SwingM>SwingStopAt(In.SeenK)&&!In.bLampOnSwing){SwingAge=0;++RunsTonight;O.bSwingStart=true;}
  }
  else
  {
   SwingAge+=Dtc;
   // SNEAK-REST-20261204: a step nearer for a body low and dark (SwingStopAt; a share of 1: SwingStopM)
   if(In.SwingM<=SwingStopAt(In.SeenK)||In.bLampOnSwing){O.bSwingCut=true;CutNight=In.Night;SwingAge=-1;SwingGap=SwingGapSeconds;}
   else if(SwingAge>=SwingRunSeconds){SwingAge=-1;SwingGap=SwingGapSeconds;}
   else
   {
    O.Swing=SwingEnvelope(SwingAge,SwingRunSeconds);bSound=true;
    if(In.SwingM<=SwingStopM&&LateNight!=In.Night){LateNight=In.Night;O.bSeenLate=true;}
   }
  }
 }
 else if(SwingAge>=0){SwingAge=-1;SwingGap=SwingGapSeconds;} // the wind came, the player went, or the visit began: it hangs still
 // The bell: three taps of the clapper, a pause, and again.
 if(In.bYard&&EveningHour(In.Hour,BellFrom)&&bNear&&BellsTonight<BellTaps*3)
 {
  if(BellBurst<0)
  {
   BellClock+=Dtc;
   if(BellClock>=(BellsTonight==0?BellFirstSeconds:BellGapSeconds)){BellBurst=0;BurstTap=0;BellClock=0;}
  }
  else
  {
   BellBurst+=Dtc;bSound=true;
   if(BurstTap<BellTaps&&BellBurst>=TapAt(BurstTap)){O.bBell=true;++BurstTap;++BellsTonight;}
   if(BurstTap>=BellTaps&&BellBurst>=TapAt(BellTaps-1)+1.2)BellBurst=-1;
  }
 }
 else if(BellBurst>=0&&BurstTap>=BellTaps)BellBurst=-1;
 // The recorder running while it creaks or taps: it is on the tape, once a night.
 if(bSound&&In.bRecording&&TapedNight!=In.Night){TapeFor+=Dtc;if(TapeFor>=TapeSeconds){TapedNight=In.Night;O.bTape=true;}}
 else if(!bSound)TapeFor=0;
 // 3: the marks and the planned visit, from 22:00, on foot out of doors near the place, once a night (a visit that never showed may be laid again).
 if(In.Hour>=VisitFrom&&In.Hour<NightEnd&&In.bOutside&&In.bOnFoot&&In.PlaceM<=ArmM&&In.bGroundFree&&VisitNight!=In.Night&&ArmedNight!=In.Night&&In.Hour>=ArmAfter&&!bArmAsked)
 {
  ArmCool=FMath::Max(0.,ArmCool-Dtc);
  if(ArmCool<=0){bArmAsked=true;O.bArm=true;}
 }
 if(VisitNight==In.Night)P=EPhase::After;
 else if(In.bVisitOn)P=EPhase::Visit;
 else if(ArmedNight==In.Night)P=EPhase::Marks;
 else if(bSound)P=EPhase::Omen;
 else P=O.bPrints||O.bChalk?EPhase::Signs:EPhase::Waiting;
 return O;
}

void FS47SchoolYard::Visited(int32 Outcome,bool bSeen,int32 InNight,double Hour)
{
 if(Outcome>=1&&Outcome<=3)
 {
  VisitNight=InNight;VisitOutcome=Outcome;bVisitSeen=bSeen;
  return;
 }
 // It never showed (driven off, or under a roof in its warning): nothing met; the marks may be laid again a little later.
 ArmedNight=0;bArmAsked=false;ArmCool=0;ArmAfter=(FMath::IsFinite(Hour)?Hour:NightEnd)+RetryHours;
}

S47J::FObj FS47SchoolYard::Save() const
{
 auto O=S47J::New();
 if(CallerNight>0)S47J::Set(O,TEXT("caller"),CallerNight);
 if(ArmedNight>0)S47J::Set(O,TEXT("armed"),ArmedNight);
 if(VisitNight>0){S47J::Set(O,TEXT("visit"),VisitNight);S47J::Set(O,TEXT("outcome"),VisitOutcome);if(bVisitSeen)S47J::Set(O,TEXT("seen"),true);}
 if(CutNight>0)S47J::Set(O,TEXT("cut"),CutNight);
 if(TapedNight>0)S47J::Set(O,TEXT("taped"),TapedNight);
 return O;
}
void FS47SchoolYard::Load(const S47J::FObj& O)
{
 Reset();
 if(!O.IsValid())return;
 CallerNight=FMath::Clamp(S47J::Int(O,TEXT("caller")),0,1000);ArmedNight=FMath::Clamp(S47J::Int(O,TEXT("armed")),0,1000);
 VisitNight=FMath::Clamp(S47J::Int(O,TEXT("visit")),0,1000);VisitOutcome=VisitNight>0?FMath::Clamp(S47J::Int(O,TEXT("outcome")),1,3):0;bVisitSeen=VisitNight>0&&S47J::Bool(O,TEXT("seen"));
 CutNight=FMath::Clamp(S47J::Int(O,TEXT("cut")),0,1000);TapedNight=FMath::Clamp(S47J::Int(O,TEXT("taped")),0,1000);
 // The night it was cut or taped: not done again after a Continue (the night's counters start from this night).
 StepNight=FMath::Max(CutNight,FMath::Max(TapedNight,FMath::Max(ArmedNight,VisitNight)));
 bArmAsked=ArmedNight>0&&ArmedNight==StepNight;
}

FString FS47SchoolYard::PlaceWords(const FString& PlaceId)
{
 if(PlaceId==TEXT("cemetery"))return TEXT("the cemetery behind the church");
 if(PlaceId==TEXT("h08"))return TEXT("the trailer past the last house");
 return TEXT("the school yard");
}
FString FS47SchoolYard::CallerLine(const FString& PlaceId)
{
 const FString Where=PlaceId==TEXT("cemetery")?TEXT("the fence round the cemetery behind the church"):PlaceId==TEXT("h08")?TEXT("the trailer past the last house"):TEXT("the school fence");
 return FString::Printf(TEXT("Earl, the kids on our street say they saw small faces at %s after supper. Small, and pale, with eyes too big. Three or four of them, just standing there looking in. The kids weren't scared, that's what bothers me. They were curious."),*Where);
}
FString FS47SchoolYard::PrintsRecord(const FString& PlaceId,bool bAfter)
{
 const FString Where=PlaceId==TEXT("cemetery")?TEXT("in the soft dirt by the cemetery gate"):PlaceId==TEXT("h08")?TEXT("in the dust by the trailer's step"):TEXT("in the sand under the monkey bars at the school");
 if(bAfter)return FString::Printf(TEXT("%s: small bare footprints from the fence line across the yard to where I had stood, one set going in and none going out. They had stopped a few steps short of me."),*(PlaceWords(PlaceId).Left(1).ToUpper()+PlaceWords(PlaceId).Mid(1)));
 return FString::Printf(TEXT("%s, by day: bare footprints, a child's size and not a child's. Too narrow, the toes too long and set wide. A ring of them round the bars, going in and none coming out. Nobody about."),*(FString(TEXT("Found "))+Where));
}
FString FS47SchoolYard::ChalkRecord(const FString& PlaceId,const FString& Clock)
{
 const FString Where=PlaceId==TEXT("cemetery")?TEXT("on the paving inside the cemetery gate"):PlaceId==TEXT("h08")?TEXT("on the road by the trailer"):TEXT("on the asphalt of the school yard");
 return FString::Printf(TEXT("At %s, %s: chalk drawings that were not there at dusk. A row of figures holding hands, the heads too big, two dark ovals for eyes, and beside them a swing drawn with nobody in it. The chalk was clean and not smudged, and nobody had been out."),*Clock,*Where);
}
FString FS47SchoolYard::SwingRecord(const FString& Clock,bool bWent)
{
 return FString::Printf(TEXT("At %s the swing in the middle of the three at the school was going, slow and even, creaking at each end of it, with nobody on it and no wind.%s"),*Clock,
  bWent?TEXT(" It hung dead still the moment I came within a few steps, and the chains were still turning."):TEXT(""));
}
FString FS47SchoolYard::BellRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s at the school's front steps the bell on its post tapped three times, only the clapper, no hand on it and no rope. Then nothing, and again a minute later."),*Clock);
}
FString FS47SchoolYard::TapeRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, the field recorder running at the school: under the creak of the swing and the clapper a short tone that climbed in steps and stopped on a rise, like a question, and a long pause as if for an answer."),*Clock);
}
FString FS47SchoolYard::VisitRecord(const FString& PlaceId,const FString& Clock,int32 Count,int32 Outcome)
{
 if(Count==1)
  return FString::Printf(TEXT("At %s at %s: one small figure came out of the dark between the swing and the fence.%s"),
   *Clock,*PlaceWords(PlaceId),Outcome==2?TEXT(" After that I remember nothing until it was light, and hours had gone."):TEXT(" When I did not move it went the way it had come."));
 const FString Many=Count>=4?TEXT("four"):Count==3?TEXT("three"):Count==2?TEXT("two"):TEXT("one");
 return FString::Printf(TEXT("At %s at %s: %s small figures came out of the dark into the yard, between the swing and the fence. They stopped, turned their heads together, and looked round the corner of the building. They went to what was new, the lamp and what I had put down, and stood close to it.%s"),
  *Clock,*PlaceWords(PlaceId),*Many,
  Outcome==2?TEXT(" After that I remember nothing until it was light, and hours had gone."):TEXT(" When I did not move they went the way they had come."));
}
bool FS47SchoolYard::Plain(const FString& Text)
{
 const FString L=Text.ToLower();
 for(const TCHAR* W:{TEXT("taken"),TEXT("47"),TEXT("alien"),TEXT("creature"),TEXT("ufo"),TEXT("visitor"),TEXT("abduct"),TEXT("roswell"),TEXT("grey"),TEXT("gray")})if(L.Contains(W))return false;
 return true;
}

double FS47SchoolYard::SwingStopAt(double SeenK){return S47Sneak::ScenNearM(SwingStopM,SeenK);}

bool FS47SchoolYard::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s school yard: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 // The place: one of the three from the doc, the school the most, all three over the seeds; the seed's.
 {
  int32 School=0,Cem=0,Trailer=0;bool bSame=true;
  for(int32 Seed=1;Seed<=400;++Seed){const FString P0=PlaceFor(Seed);School+=P0==Places[0];Cem+=P0==Places[1];Trailer+=P0==Places[2];bSame&=P0==PlaceFor(Seed);}
  Check(School>Cem&&School>Trailer&&Cem>40&&Trailer>40&&School+Cem+Trailer==400&&bSame,FString::Printf(TEXT("the place is the seed's: the school %d, the cemetery %d, the trailer %d of 400"),School,Cem,Trailer));
 }
 // The small ones' nights: three or four of week two, never the low one's, every night of the week is one or the other, none outside it.
 {
  bool bCount=true,bApart=true,bAll=true,bOutside=true;int32 Three=0,Four=0;
  for(int32 Seed=1;Seed<=300;++Seed)
  {
   int32 N=0;
   for(int32 Night=1;Night<=30;++Night)
   {
    const bool bSmall=SmallNight(Seed,Night),bLow=FS47Arroyo::LowNight(Seed,Night);
    if(Night<FirstNight||Night>LastNight)bOutside&=!bSmall;
    else{N+=bSmall;bApart&=!(bSmall&&bLow);bAll&=bSmall||bLow;}
   }
   bCount&=N==3||N==4;Three+=N==3;Four+=N==4;
  }
  Check(bCount&&bApart&&bAll&&bOutside&&Three>20&&Four>20&&FirstNight==8&&LastNight==14,FString::Printf(TEXT("the small ones have three or four of nights 8 to 14 (%d and %d seeds of 300), never the low one's, and none outside week two"),Three,Four));
  Check(SmallNight(1,9,9)&&!SmallNight(1,10,9)&&SmallNight(5,3,3),TEXT("a test's forced night is theirs"));
 }
 // The group: two to four, all three over the seeds and nights.
 {
  bool bRange=true;int32 Count[5]={0,0,0,0,0};
  for(int32 Seed=1;Seed<=100;++Seed)for(int32 Night=8;Night<=14;++Night){const int32 G=GroupFor(Seed,Night);bRange&=G>=2&&G<=4&&G==GroupFor(Seed,Night);++Count[FMath::Clamp(G,0,4)];}
  Check(bRange&&Count[2]>50&&Count[3]>50&&Count[4]>50,FString::Printf(TEXT("two to four of them come: %d twos, %d threes, %d fours"),Count[2],Count[3],Count[4]));
 }
 // The order of the day: prints by day, the caller and the dusk, the chalk, the swing, the bell and the visit from 22; never before 22 near.
 Check(PrintsUntil<=CallerFrom&&CallerFrom<ChalkFrom&&ChalkFrom<SwingFrom&&SwingFrom<BellFrom&&BellFrom<=VisitFrom&&VisitFrom>=22.&&NightEnd<=29.5+1e-9&&ArmM<OmenM,
  TEXT("the order of it: prints by day, the caller, the chalk at 21:00, the swing at 21:30, the bell and the visit from 22:00"));
 // Nothing outside a live game, outside week two, on the other nights, or with the switch off.
 const auto Near=[&](int32 Seed,int32 Night,double Hour){FIn In;In.Seed=Seed;In.Night=Night;In.Hour=Hour;In.bLive=true;In.bYard=true;In.PlaceM=40;In.SwingM=30;In.bOutside=In.bOnFoot=true;return In;};
 {
  int32 SmallN=0,OtherN=0;
  for(int32 Night=1;Night<=30;++Night)if(SmallNight(7,Night)){SmallN=Night;break;}
  for(int32 Night=1;Night<=30;++Night)if(!SmallNight(7,Night)&&Night>=8&&Night<=14){OtherN=Night;break;}
  FS47SchoolYard G;bool bNone=true;
  for(const double H:{12.,20.,21.2,22.4,25.})
  {
   FIn In=Near(7,SmallN,H);In.bLive=false;FOut O=G.Step(.1,In);bNone&=!O.bPrints&&!O.bChalk&&!O.bArm&&O.Swing==0&&G.Phase()==EPhase::Off;
   In=Near(7,OtherN,H);O=G.Step(.1,In);bNone&=!O.bPrints&&!O.bChalk&&!O.bArm&&!O.bLamp&&G.Phase()==EPhase::Off;
   In=Near(7,3,H);O=G.Step(.1,In);bNone&=!O.bChalk&&!O.bArm;
   In=Near(7,20,H);O=G.Step(.1,In);bNone&=!O.bChalk&&!O.bArm;
  }
  Check(SmallN>=8&&OtherN>=8&&bNone,TEXT("nothing outside a live game, on the low one's nights, before week two or after it"));
  // The day: prints, no chalk, no swing; the dusk: chalk and lamp; the lamp and the drawings only from their hours.
  FS47SchoolYard D;FIn In=Near(7,SmallN,12.);FOut O=D.Step(.1,In);
  const bool bDay=O.bPrints&&!O.bChalk&&!O.bLamp&&O.Swing==0&&D.Phase()==EPhase::Signs;
  In.Hour=20.4;O=D.Step(.1,In);const bool bEarly=!O.bPrints&&!O.bChalk&&O.bLamp;
  In.Hour=21.3;O=D.Step(.1,In);const bool bDusk=O.bChalk&&O.bLamp&&O.Swing==0&&!O.bSwingStart;
  Check(bDay&&bEarly&&bDusk,TEXT("by day the prints; the lamp lit from dusk; the drawings from 21:00 and the swing not yet"));
  // The swing: a run of SwingRunSeconds on a still night, its envelope up and down, creaking at both ends, then a pause and another;
  // at most SwingRuns; none in wind, none with the player far or in a building.
  FS47SchoolYard S;In=Near(7,SmallN,22.);int32 Starts=0;double MaxEnv=0,LastEnv=0;bool bSmooth=true,bBound=true;double Age=0;
  for(int32 I=0;I<8000;++I)
  {
   O=S.Step(.1,In);Starts+=O.bSwingStart;MaxEnv=FMath::Max(MaxEnv,O.Swing);bSmooth&=FMath::Abs(O.Swing-LastEnv)<.2;LastEnv=O.Swing;Age+=.1;
   bBound&=FMath::Abs(SwingAngle(Age,O.Swing))<=SwingMaxRad+1e-9;
  }
  Check(Starts==SwingRuns&&MaxEnv>.99&&bSmooth&&bBound&&S.Runs()==SwingRuns,FString::Printf(TEXT("the swing runs %d times a night on a still night, up and down smoothly, never past %.0f degrees"),Starts,FMath::RadiansToDegrees(SwingMaxRad)));
  FS47SchoolYard W;In=Near(7,SmallN,22.);In.bStill=false;double WSum=0;for(int32 I=0;I<600;++I)WSum+=W.Step(.1,In).Swing;
  FS47SchoolYard Fa;In=Near(7,SmallN,22.);In.PlaceM=OmenM+30;double FSum=0;for(int32 I=0;I<600;++I)FSum+=Fa.Step(.1,In).Swing;
  FS47SchoolYard Bd;In=Near(7,SmallN,22.);In.bOutside=false;double BSum=0;for(int32 I=0;I<600;++I)BSum+=Bd.Step(.1,In).Swing;
  FS47SchoolYard Ot;In=Near(7,SmallN,22.);In.bYard=false;double OSum=0;int32 OBell=0;for(int32 I=0;I<1200;++I){const FOut Q=Ot.Step(.1,In);OSum+=Q.Swing;OBell+=Q.bBell;}
  Check(WSum==0&&FSum==0&&BSum==0&&OSum==0&&OBell==0,TEXT("no swing and no bell in wind, with the player far off or under a roof, or at the other places (they are the school's)"));
  // Cut: the lamp on it, or a step too near, stops it dead, once, and it stays still for the night.
  FS47SchoolYard C;In=Near(7,SmallN,22.);int32 Cuts=0;bool bStill=true;
  for(int32 I=0;I<400;++I)
  {
   if(I==150)In.bLampOnSwing=true;
   O=C.Step(.1,In);Cuts+=O.bSwingCut;if(I>=150)bStill&=O.Swing==0;
  }
  FS47SchoolYard C2;In=Near(7,SmallN,22.);In.SwingM=SwingStopM-1;int32 Cut2=0;for(int32 I=0;I<400;++I)Cut2+=C2.Step(.1,In).bSwingCut;
  Check(Cuts==1&&bStill&&C.Cut()&&Cut2<=1,TEXT("the lamp on the swing, or a step too near, stops it dead once for the night"));
  // SNEAK-REST-20261204 (s47.scen.SneakRest): crouched with the lamp off at a creep (FIn::SeenK) the swing goes on at 6 m, where it stops
  // for a player standing, and stops only a step nearer; a share of 1 (standing, lit, or the rule off) as before to the bit.
  {
   const double Low=S47Sneak::ScenSeen(1,false,.95,true),Off=S47Sneak::ScenSeen(1,false,.95,false);
   // the swing running, then the player at AtM for 3 s: whether it stopped, and whether its late line came
   const auto CutAt=[&](double SeenK,double AtM,bool* OutLate)->bool
   {
    FS47SchoolYard Y;FIn Q=Near(7,SmallN,22.);Q.SeenK=SeenK;bool bRun=false;
    for(int32 I=0;I<2000&&!bRun;++I)bRun=Y.Step(.1,Q).Swing>0;
    if(!bRun)return false;
    Q.SwingM=AtM;bool bCut=false,bLate=false;
    for(int32 I=0;I<30;++I){const FOut Z=Y.Step(.1,Q);bCut|=Z.bSwingCut;bLate|=Z.bSeenLate;}
    if(OutLate)*OutLate=bLate;
    return bCut;
   };
   bool bLateUp=true,bLateLow=false,bLateNear=false;
   const bool bCutUp=CutAt(1.,6.,&bLateUp),bCutLow=CutAt(Low,6.,&bLateLow),bCutNear=CutAt(Low,4.,&bLateNear);
   Check(SwingStopAt(1.)==SwingStopM&&SwingStopAt(Off)==SwingStopM&&SwingStopAt(Low)<SwingStopM-2.&&bCutUp&&!bLateUp&&!bCutLow&&bLateLow&&bCutNear,
    FString::Printf(TEXT("SNEAK-REST: scen D seen late (low, dark): the swing stops for a step within %.1f m standing, %.1f m crouched with the lamp off (s47.scen.SneakRest 0: as standing)"),SwingStopAt(1.),SwingStopAt(Low)));
  }
  // The bell: three taps at their times, a burst, a pause, again; none before 22:00; at most three bursts.
  FS47SchoolYard B;In=Near(7,SmallN,21.8);int32 Early=0;for(int32 I=0;I<1500;++I)Early+=B.Step(.1,In).bBell;
  In.Hour=22.5;int32 Taps=0;double FirstAt=-1,SecondAt=-1,Clock2=0;
  for(int32 I=0;I<6000;++I){Clock2+=.1;if(B.Step(.1,In).bBell){++Taps;if(FirstAt<0)FirstAt=Clock2;else if(SecondAt<0)SecondAt=Clock2;}}
  Check(Early==0&&Taps==BellTaps*3&&SecondAt-FirstAt>.9&&SecondAt-FirstAt<1.6&&B.Bells()==BellTaps*3&&TapAt(0)==0.&&TapAt(2)>TapAt(1),
   FString::Printf(TEXT("the bell's clapper taps three at a time from 22:00 (%d taps in all, none before)"),Taps));
  // The recorder running while it creaks or taps: on the tape once.
  FS47SchoolYard T;In=Near(7,SmallN,22.5);In.bRecording=true;int32 Tapes=0;for(int32 I=0;I<1500;++I)Tapes+=T.Step(.1,In).bTape;
  Check(Tapes==1&&T.Taped(),TEXT("the field recorder running while the swing creaks is on the tape, once a night"));
  // The visit: armed once, from 22:00, on foot near the place with the ground free; not in the truck, not far, not under a roof, not before.
  {
   const auto Arms=[&](FIn A,int32 Steps)->int32{FS47SchoolYard Q;int32 N=0;for(int32 I=0;I<Steps;++I)N+=Q.Step(.1,A).bArm;return N;};
   In=Near(7,SmallN,22.4);
   const int32 Good=Arms(In,200);
   FIn Early2=In;Early2.Hour=21.9;FIn Truck=In;Truck.bOnFoot=false;FIn Far=In;Far.PlaceM=ArmM+20;FIn Roof=In;Roof.bOutside=false;FIn Busy=In;Busy.bGroundFree=false;FIn Late=In;Late.Hour=29.6;
   Check(Good==1&&Arms(Early2,200)==0&&Arms(Truck,200)==0&&Arms(Far,200)==0&&Arms(Roof,200)==0&&Arms(Busy,200)==0&&Arms(Late,200)==0,TEXT("the visit is armed once, from 22:00, on foot out of doors near the place with the ground free"));
   // Refused: asked again after the cool; armed: not again tonight.
   FS47SchoolYard R;int32 First=0,Again=0;
   for(int32 I=0;I<20;++I){if(R.Step(.1,In).bArm){++First;R.ArmRefused();break;}}
   for(int32 I=0;I<200;++I)Again+=R.Step(.1,In).bArm;
   FS47SchoolYard A;for(int32 I=0;I<5;++I)if(A.Step(.1,In).bArm)A.Armed(SmallN);
   int32 More=0;for(int32 I=0;I<400;++I)More+=A.Step(.1,In).bArm;
   Check(First==1&&Again==1&&More==0&&A.ArmedOn()==SmallN,TEXT("a refused arming is asked again after a few seconds; armed, not again that night"));
   // The visit ended: it showed (the night's one, prints in the sand till next evening, not armed again), or never showed (again after 0.4 h).
   FS47SchoolYard E;for(int32 I=0;I<5;++I)if(E.Step(.1,In).bArm)E.Armed(SmallN);
   In.bVisitOn=true;E.Step(.1,In);const bool bVis=E.Phase()==EPhase::Visit;In.bVisitOn=false;
   E.Visited(1,true,SmallN,23.5);
   FIn After=In;After.Hour=24.;FOut Q=E.Step(.1,After);
   FIn Next=Near(7,SmallN+1,12.);FOut Q2=E.Step(.1,Next);FIn Evening=Near(7,SmallN+1,19.7);FOut Q3=E.Step(.1,Evening);
   int32 Rearm=0;for(int32 I=0;I<300;++I)Rearm+=E.Step(.1,After).bArm;
   Check(bVis&&E.VisitOn()==SmallN&&E.Outcome()==1&&E.Seen()&&Q.bPrints&&Q2.bPrints&&!Q3.bPrints&&Rearm==0&&E.Phase()==EPhase::After,TEXT("a visit that showed is the night's one: its prints stand in the sand until the next evening, and it is not armed again"));
   FS47SchoolYard Shy;for(int32 I=0;I<5;++I)if(Shy.Step(.1,Near(7,SmallN,22.4)).bArm)Shy.Armed(SmallN);
   Shy.Visited(4,false,SmallN,22.5);
   int32 TooSoon=0,Later=0;for(int32 I=0;I<300;++I)TooSoon+=Shy.Step(.1,Near(7,SmallN,22.6)).bArm;
   for(int32 I=0;I<300;++I)Later+=Shy.Step(.1,Near(7,SmallN,23.)).bArm;
   Check(TooSoon==0&&Later==1&&Shy.VisitOn()==0,TEXT("a visit that never showed lets the marks be laid again after a little while, once"));
  }
  // The caller: once a game, the evenings of their nights.
  FS47SchoolYard Cl;
  Check(Cl.CallerDue(7,SmallN,21.,0)&&!Cl.CallerDue(7,OtherN,21.,0)&&!Cl.CallerDue(7,SmallN,24.5,0)&&!Cl.CallerDue(7,SmallN,12.,0),TEXT("1420's caller is due in the evenings of their nights only"));
  Cl.CallerHeard(SmallN);
  Check(!Cl.CallerDue(7,SmallN,21.,0),TEXT("heard, the caller is not due again"));
  // The save keeps what must be kept.
  FS47SchoolYard V;V.CallerHeard(9);V.Armed(10);V.Visited(2,true,10,24.);
  FS47SchoolYard L;L.Load(S47J::Read(S47J::Write(V.Save())));
  Check(L.Caller()==9&&L.ArmedOn()==10&&L.VisitOn()==10&&L.Outcome()==2&&L.Seen(),TEXT("it keeps across a Continue: the caller, the marks, the visit and its outcome"));
 }
 // The ground: the swing, the chalk, the lamp and the bell are in the school's yard; the prints ring is close and ten of them.
 {
  const bool bYard=SwingLocalX>=-28&&SwingLocalX<=-6&&SwingLocalZ>=15&&SwingLocalZ<=30;
  const bool bLampOK=FVector2D::Distance(FVector2D(LampLocalX,LampLocalZ),FVector2D(ChalkLocalX,ChalkLocalZ))<8.&&FVector2D::Distance(FVector2D(LampLocalX,LampLocalZ),FVector2D(SwingLocalX,SwingLocalZ))<14.;
  double Far=0;bool bDistinct=true;
  for(int32 I=0;I<PrintCount;++I){const FVector2D A=PrintAt(I);Far=FMath::Max(Far,A.Size());for(int32 J=I+1;J<PrintCount;++J)bDistinct&=FVector2D::Distance(A,PrintAt(J))>.3;}
  Check(bYard&&bLampOK&&Far<2.&&bDistinct&&SwingPivotUp>2.3&&BellUp>1.8,TEXT("the swing is in the playground, the lamp lights the drawings and the swing, and the prints make a close ring of ten"));
 }
 // The words: what was seen and heard, the clock, the place; never what it is.
 {
  const FString All=CallerLine(Places[0])+CallerLine(Places[1])+CallerLine(Places[2])+PrintsRecord(Places[0],false)+PrintsRecord(Places[1],true)+ChalkRecord(Places[2],TEXT("21:40"))+SwingRecord(TEXT("21:50"),true)+SwingRecord(TEXT("21:50"),false)
   +BellRecord(TEXT("22:10"))+TapeRecord(TEXT("22:12"))+VisitRecord(Places[0],TEXT("23:40"),3,1)+VisitRecord(Places[2],TEXT("00:40"),4,2);
  Check(VisitRecord(Places[0],TEXT("23:40"),1,1).Contains(TEXT("one small figure came")),TEXT("a lone visitor is recorded in the singular"));
  Check(Plain(All)&&ChalkRecord(Places[1],TEXT("21:40")).Contains(TEXT("cemetery"))&&VisitRecord(Places[0],TEXT("23:40"),3,1).Contains(TEXT("23:40"))&&VisitRecord(Places[0],TEXT("23:40"),3,1).Contains(TEXT("three"))
   &&CallerLine(Places[0]).Contains(TEXT("small faces")),TEXT("the records say when, where and what was there to see, and name nothing"));
 }
 return OK;
}
