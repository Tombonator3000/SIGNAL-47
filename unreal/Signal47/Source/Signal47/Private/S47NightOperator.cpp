#include "S47NightOperator.h"
#include "S47Ambience.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47Dread30.h"
#include "S47FieldRadio.h"
#include "S47Figures.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47Gaze.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47HighwayUfo.h"
#include "S47Image.h"
#include "S47IndoorDread.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightLog.h"
#include "S47OutsideLight.h"
#include "S47WeekCase.h"
#include "S47Obj.h"
#include "S47Raster.h"
#include "S47RoomLights.h"
#include "S47Rumble.h"
#include "S47SaroMoved.h"
#include "S47SaroNight.h"
#include "S47SaroPower.h"
#include "S47ScriptPlayer.h"
#include "S47Seen.h"
#include "S47Sky.h"
#include "S47Story.h"
#include "S47Taken.h"
#include "S47Thoughts.h"
#include "S47Hive.h"
#include "S47Places.h"
#include "S47UfoTropes.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WebAudio.h"
#include "S47WindowWarn.h"
#include "S47World.h"
#include "S47WorldLife.h"
#include "CoreGlobals.h"
#include "Engine/Texture2D.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/GarbageCollection.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47NightOp,Log,All);

// FELT-0212 slice A (S47NightOperator.h): SARO isn't yours.
static TAutoConsoleVariable<int32> CVarDreadNightOperator(TEXT("s47.dread.NightOperator"),1,TEXT("FELT-0212 (horror slice A, beat 5): someone works SARO's console while you are provably away. Week 2: an OPERATOR LOGON line on the OPS console log at a minute you were out (read at the next screen: the teleprinter, a slip, a notebook line). Week 3: the reel deck holds a take at your own dials made while you were away, and plays it as you come in: the room, the chair's creak, a breath. Week 4: from the yard at 40 m or more, someone seated in the lit control-room window; inside, that chair turned. Once each, never dangerous. 1 on, 0 as before."),ECVF_Default);
static TAutoConsoleVariable<int32> CVarDreadLightsFail(TEXT("s47.dread.LightsFail"),1,TEXT("FELT-0212 (horror slice A, beat 6): once a game, from night 22, after a visit at SARO that held: sitting at a SARO screen, the lights go out room by room toward you, all but the tube over the chair; ten seconds of nothing; then everything back, and bare prints in the dust under the desk where you sat. No taking. 1 on, 0 as before."),ECVF_Default);
static TAutoConsoleVariable<int32> CVarDreadFalseRelief(TEXT("s47.dread.FalseRelief"),1,TEXT("FELT-0212 (horror slice A, beat 10): once in week 3 and once in week 4, when the night eases after a danger the crickets come back as the same few seconds of sound three times over, then stop again. No new danger. 1 on, 0 as before."),ECVF_Default);

namespace S47NightOperator
{
bool OperatorOn(){return CVarDreadNightOperator.GetValueOnAnyThread()!=0;}
bool LightsOn(){return CVarDreadLightsFail.GetValueOnAnyThread()!=0;}
bool FalseOn(){return CVarDreadFalseRelief.GetValueOnAnyThread()!=0;}

namespace
{
 uint32 Mix(uint32 H){H^=H>>16;H*=0x7feb352dU;H^=H>>15;H*=0x846ca68bU;H^=H>>16;return H;}
 FString Dials(double Freq,double Gain,double Band){return FString::Printf(TEXT("%.2f MHz  GAIN %d  BW %d"),Freq,FMath::RoundToInt32(Gain),FMath::RoundToInt32(Band));}
}

double Roll(int32 Seed,int32 N,uint32 Salt)
{
 const uint32 H=Mix(uint32(Seed)*0x9E3779B1U^Mix(uint32(N)*0x85EBCA77U+Salt*0xC2B2AE3DU+0x0A47U));
 return double(H)/4294967296.;
}
double NightHour(double Clock){const double H=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;return H<12.?H+24.:H;}
FString ClockText(double Clock){const int32 S=int32(FMath::Fmod(FMath::Max(0.,Clock),86400.));return FString::Printf(TEXT("%02d:%02d"),S/3600,(S/60)%60);}

bool AwayMay(bool bOn,int32 Kind,int32 Seed,int32 N,int32 Done,double Minutes,double Miles,double LeftHour)
{
 if(!bOn||Done>0||Kind<0||Kind>1)return false;
 const int32 W=WeekOf(N);
 if(W!=(Kind==0?2:3))return false;
 if(Minutes<AwayMinutes||Miles<AwayMiles||LeftHour<19.||LeftHour>=29.5)return false;
 // the last two nights of its week always (it comes once a game); before that, the night's own dice
 const int32 Last=Kind==0?14:21;
 return N>=Last-1||Roll(Seed,N,Kind==0?0x10609u:0x7A4Bu)<.5;
}

TOptional<double> LogonAt(int32 Seed,int32 N,double LeftAt,double BackAt)
{
 const double Span=BackAt-LeftAt;
 if(!FMath::IsFinite(Span)||Span<AwayMinutes*60.)return {};
 const double Edge=FMath::Max(Span/3.,300.);
 const double Lo=LeftAt+Edge,Hi=BackAt-Edge;
 if(Hi<Lo)return {};
 const double T=Lo+Roll(Seed,N,0x1060u)*(Hi-Lo);
 double At=FMath::FloorToDouble(T/60.)*60.;
 if(At<Lo)At+=60.;
 if(At>Hi)return {};
 return At;
}

FString LogonLine(){return TEXT("OPERATOR LOGON  CONSOLE 1");}
FString LogonSlip(double At){return FString::Printf(TEXT("OPS LOG  %s  OPERATOR LOGON  CONSOLE 1"),*ClockText(At));}
FString LogonNote(double At,double Miles)
{
 return FString::Printf(TEXT("Operator logon on the console log at %s. I was out then; the truck's odometer ran up %.1f miles while I was gone. Nobody else works this console."),*ClockText(At),Miles);
}
FString TakeSlip(double Freq,double Gain,double Band,double From,double To)
{
 return FString::Printf(TEXT("REEL DECK  TAKE %s-%s  %s"),*ClockText(From),*ClockText(To),*Dials(Freq,Gain,Band));
}
FString TakeNote(double Freq,double Gain,double Band,double From,double To,double Miles)
{
 return FString::Printf(TEXT("A take on the reel deck I never made, %s to %s, at my own dials (%s). I was %.1f miles out on the road then. On it: this room, a chair creaking, someone breathing close to the microphone."),*ClockText(From),*ClockText(To),*Dials(Freq,Gain,Band),Miles);
}
TArray<FCue> TakeCues()
{
 return {{0.,0},{.35,1},{2.8,2},{5.6,3},{7.3,2},{9.6,4}};
}
bool FigureMay(bool bOn,int32 Seed,int32 N,int32 Done,double Hour,double Dist,bool bNorth,bool bLit,bool bOutside)
{
 if(!bOn||Done>0||WeekOf(N)<4||Hour<21.||Hour>=29.5)return false;
 if(Dist<FigureMinM||Dist>FigureMaxM||!bNorth||!bLit||!bOutside)return false;
 return N>=26||Roll(Seed,N,0xF16u)<.45;
}
FString FigureNote(double At)
{
 return FString::Printf(TEXT("Someone seated at the console, in the lit control-room window, %s. I saw it from the yard. Inside, nobody, and one of the console chairs turned to the room."),*ClockText(At));
}
bool LightsMay(bool bOn,int32 N,int32 VisitNight,int32 Done,double SitFor)
{
 return bOn&&Done<=0&&N>=LightsFirstNight&&VisitNight>0&&(N==VisitNight||N==VisitNight+1)&&SitFor>=LightsSitFor;
}
TArray<int32> LightsOrder(const TArray<double>& Dist,int32 Keep)
{
 TArray<int32> Out;
 for(int32 I=0;I<Dist.Num();++I)if(I!=Keep)Out.Add(I);
 Out.StableSort([&Dist](int32 A,int32 B){return Dist[A]>Dist[B];});
 return Out;
}
FString LightsNote(double At)
{
 return FString::Printf(TEXT("At %s the lights went out room by room toward the console, all but the tube over my chair. Ten seconds of nothing. Then the power came back, and there were bare prints in the dust under the desk where I sat."),*ClockText(At));
}
int32 FalseBit(int32 N){const int32 W=WeekOf(N);return W==3?1:W>=4?2:0;}
bool FalseMay(bool bOn,int32 Seed,int32 N,int32 Mask)
{
 const int32 Bit=FalseBit(N);
 return bOn&&Bit!=0&&(Mask&Bit)==0&&Roll(Seed,N,0xFA15Eu)<.7;
}
FString FalseNote(double At)
{
 return FString::Printf(TEXT("%s. The crickets came back after it was over, the same few seconds of chirping three times over, exactly the same, and then they stopped again."),*ClockText(At));
}
// DREAD-QUIET-20261202 (s47.dread.Quiet): the notebook's lines in the station's dry voice: what the record says, nothing of what it means
FString LogonNoteDry(double At,double Miles){return FString::Printf(TEXT("OPS console log, %s: OPERATOR LOGON, CONSOLE 1. I was on the road. Odometer since I left: %.1f miles."),*ClockText(At),Miles);}
FString TakeNoteDry(double Freq,double Gain,double Band,double From,double To,double Miles){return FString::Printf(TEXT("Reel deck: a take %s to %s at %s. I did not start it. Odometer for the same time: %.1f miles."),*ClockText(From),*ClockText(To),*Dials(Freq,Gain,Band),Miles);}
FString FigureNoteDry(double At){return FString::Printf(TEXT("%s, from the yard: the control-room window lit. Inside afterwards, one console chair turned to the room."),*ClockText(At));}
FString LightsNoteDry(double At){return FString::Printf(TEXT("%s. The lights out at SARO, about ten seconds. Bare prints in the dust under the console desk."),*ClockText(At));}
FString FalseNoteDry(double At){return FString::Printf(TEXT("%s. Crickets after it was over. Then none."),*ClockText(At));}
FString LogLineDry(int32 Kind,double At)
{
 switch(Kind)
 {
 case 0:return FString::Printf(TEXT("%s  OPS  OPERATOR LOGON  CONSOLE 1"),*ClockText(At));
 case 1:return FString::Printf(TEXT("%s  REEL DECK  PLAYBACK"),*ClockText(At));
 case 3:return FString::Printf(TEXT("%s  POWER  INTERRUPTED  10 S"),*ClockText(At));
 default:return FString();
 }
}

TArray<FString> AllWords()
{
 const double A=26*3600.+12*60.,B=A+300.;
 return {LogonLine(),LogonSlip(A),LogonNote(A,12.4),TakeSlip(1419.62,27,82,A,B),TakeNote(1419.62,27,82,A,B,9.1),FigureNote(A),LightsNote(A),FalseNote(A),
  TEXT("01:37. I was out on the road then."),TEXT("My dials. That's this room. That's my chair."),TEXT("Someone's sitting in my chair."),
  TEXT("Everything off but the one over me. Ten seconds."),TEXT("The same three seconds. Three times. Then nothing."),
  LogonNoteDry(A,12.4),TakeNoteDry(1419.62,27,82,A,B,9.1),FigureNoteDry(A),LightsNoteDry(A),FalseNoteDry(A),LogLineDry(0,A),LogLineDry(1,A),LogLineDry(3,A)};
}

bool SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s night operator: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 // switches at 0: nothing, whatever the night
 {
  bool bNone=true;
  for(int32 N=1;N<=35;++N)
  {
   bNone&=!AwayMay(false,0,7,N,0,90,20,22)&&!AwayMay(false,1,7,N,0,90,20,22)&&!FigureMay(false,7,N,0,24,60,true,true,true);
   bNone&=!LightsMay(false,N,N,0,60)&&!FalseMay(false,7,N,0);
  }
  Check(bNone,TEXT("with s47.dread.NightOperator, LightsFail and FalseRelief at 0 nothing comes on any night (the old behaviour)"));
 }
 // each away beat once, in its own week, whatever the seed, with a long time away every night
 {
  bool bWeek=true,bOnce=true,bAlways=true;
  for(int32 Seed=1;Seed<=400;++Seed)for(int32 Kind=0;Kind<2;++Kind)
  {
   int32 Done=0,Count=0;
   for(int32 N=1;N<=30;++N)if(AwayMay(true,Kind,Seed*7919+3,N,Done,60,12,22.5)){Done=N;++Count;bWeek&=WeekOf(N)==(Kind==0?2:3);}
   bOnce&=Count<=1;bAlways&=Count==1;
  }
  Check(bWeek&&bOnce&&bAlways,TEXT("the logon line only in week 2 and the take only in week 3, once each a game, sure to come with time away"));
  Check(!AwayMay(true,0,1,13,0,19,12,22)&&!AwayMay(true,0,1,13,0,60,.5,22)&&!AwayMay(true,0,1,13,0,60,12,14)&&AwayMay(true,0,1,13,0,60,12,22)&&!AwayMay(true,0,1,13,9,60,12,22),
   TEXT("only after 20 minutes away and a mile on the odometer, left at night, and never twice"));
 }
 // the minute in the middle of the time away
 {
  bool bIn=true,bMinute=true;
  for(int32 S=0;S<200;++S)
  {
   const double L=22*3600.+S*37.,Bk=L+1800.+S*29.;
   const TOptional<double> At=LogonAt(S,9,L,Bk);
   if(!At.IsSet()){bIn=false;continue;}
   bIn&=*At>=L+300.&&*At<=Bk-300.;bMinute&=FMath::IsNearlyEqual(FMath::Fmod(*At,60.),0.);
  }
  Check(bIn&&bMinute&&!LogonAt(1,9,0,1100).IsSet(),TEXT("the logon minute is a whole minute in the middle of the time away, five minutes or more from either end; none for a short absence"));
  Check(LogonSlip(25*3600.+37*60.).Contains(TEXT("OPERATOR LOGON"))&&LogonSlip(25*3600.+37*60.).Contains(TEXT("01:37")),TEXT("the slip names the line and its minute"));
 }
 // the take's cues
 {
  const TArray<FCue> C=TakeCues();
  bool bOrder=C.Num()>0&&C[0].Kind==0&&C.Last().Kind==4;int32 Chair=0,Breath=0,Tone=0;
  for(int32 I=0;I<C.Num();++I){if(I>0)bOrder&=C[I].At>C[I-1].At;Chair+=C[I].Kind==2;Breath+=C[I].Kind==3;Tone+=C[I].Kind==1;}
  Check(bOrder&&Chair>=1&&Breath==1&&Tone==1&&C.Last().At<12.,TEXT("the take: the key, the room's tone, the chair, a breath, the stop, in that order, under twelve seconds"));
  Check(TakeSlip(1419.62,27,82,0,300).Contains(TEXT("1419.62 MHz  GAIN 27  BW 82")),TEXT("the take's slip shows the player's own dials"));
 }
 // the window: from 40 m, never nearer; week 4; the night's hours
 {
  Check(!FigureMay(true,1,26,0,24,39.9,true,true,true)&&FigureMay(true,1,26,0,24,40,true,true,true)&&!FigureMay(true,1,26,0,24,161,true,true,true)
   &&!FigureMay(true,1,21,0,24,60,true,true,true)&&!FigureMay(true,1,26,0,20.5,60,true,true,true)&&!FigureMay(true,1,26,0,24,60,false,true,true)
   &&!FigureMay(true,1,26,0,24,60,true,false,true)&&!FigureMay(true,1,26,0,24,60,true,true,false)&&!FigureMay(true,1,26,25,24,60,true,true,true),
   TEXT("the seated one shows only in week 4, at night, in a lit window, seen from the yard in front of it at 40 to 160 m, once"));
  bool bSure=true;for(int32 S=0;S<200;++S)bSure&=FigureMay(true,S,26,0,24,60,true,true,true);
  Check(bSure&&FigureGoneM<FigureMinM,TEXT("from night 26 it always may; it is gone nearer than it ever shows"));
 }
 // the lights
 {
  Check(!LightsMay(true,21,21,0,60)&&LightsMay(true,22,22,0,60)&&LightsMay(true,23,22,0,60)&&!LightsMay(true,24,22,0,60)&&!LightsMay(true,23,0,0,60)
   &&!LightsMay(true,23,22,0,LightsSitFor-1)&&!LightsMay(true,23,22,22,60),TEXT("the lights fail once a game, from night 22, the night of a held visit or the next, after sitting at the screen"));
  const TArray<int32> O=LightsOrder({1.,9.,4.,.5,6.},3);
  Check(O==TArray<int32>({1,4,2,0}),TEXT("farthest first, the one over the chair held out of it"));
  Check(LightsDark>=9.5&&LightsDark<=10.5,TEXT("ten seconds of nothing"));
 }
 // false relief
 {
  bool bEarly=false,bTwice=false;int32 Seen=0;
  for(int32 S=0;S<300;++S)
  {
   int32 Mask=0,Count[3]={0,0,0};
   for(int32 N=1;N<=35;++N)if(FalseMay(true,S,N,Mask)){bEarly|=WeekOf(N)<3;Mask|=FalseBit(N);++Count[FalseBit(N)];}
   bTwice|=Count[1]>1||Count[2]>1;Seen+=Count[1]+Count[2];
  }
  Check(!bEarly&&!bTwice&&Seen>300,TEXT("false relief at most once in week 3 and once in week 4, never before"));
  Check(FalseRepeats==3&&FalseLen>1.&&FalseLen<4.,TEXT("three times the same stretch of the recording"));
 }
 // the words
 {
  static const TCHAR* const Banned[]={TEXT("dale"),TEXT("grey"),TEXT("jeep"),TEXT("ford"),TEXT("colour"),TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("abduct"),TEXT("silhouette"),TEXT("cable"),TEXT("thermos"),TEXT("the event")};
  FString Bad;
  for(const FString& W:AllWords()){const FString L=W.ToLower();for(const TCHAR* B:Banned)if(L.Contains(B))Bad+=FString::Printf(TEXT(" [%s in \"%s\"]"),B,*W);}
  Check(Bad.IsEmpty(),FString::Printf(TEXT("no banned word in what it writes%s"),*Bad));
 }
 // DREAD-QUIET-20261202: the dry lines say what the record says, never what it means (no one, no someone, no breathing, no chair of mine)
 {
  const double A=26*3600.+12*60.,B=A+300.;
  bool bDry=true;
  for(const FString& W:{LogonNoteDry(A,12.4),TakeNoteDry(1419.62,27,82,A,B,9.1),FigureNoteDry(A),LightsNoteDry(A),FalseNoteDry(A)})
  {
   const FString L=W.ToLower();
   bDry&=L.Contains(TEXT("02:12"))&&L.Len()<=140;
   for(const TCHAR* Word:{TEXT("someone"),TEXT("somebody"),TEXT("nobody"),TEXT("breath"),TEXT("three times"),TEXT("my chair"),TEXT("toward")})bDry&=!L.Contains(Word);
  }
  Check(bDry&&LogLineDry(0,A).Contains(TEXT("OPERATOR LOGON"))&&LogLineDry(2,A).IsEmpty()&&QuietTakeFrom==22.,TEXT("DREAD-QUIET: the notebook's lines are dry (the minute, the record, no meaning); the take plays from 22:00 only; the window leaves no sheet line"));
 }
 return OK;
}
}

// ---------------------------------------------------------------- the game
// The failing lights under way (one at a time), for FS47SaroPower::Cut.
static FS47NightOperator* GS47NightOpLightsNow=nullptr;
static bool GS47NightOpLightsDev=false; // DREAD-WIRE-20261202: the failing now was the F10 line's (not the ledger's)
void S47NightOperator::BeforePowerCut(){if(GS47NightOpLightsNow)GS47NightOpLightsNow->Break();}

// (names of S47NightOperator are written out in full: no using-directive, so a unity build sees no ambiguity)

namespace
{
 // the painted outline (FS47WindowWarn's picture): 1.36 m high, 0.68 wide, the feet 7.4 per cent up, the head's middle 1.1 m over them
 constexpr double NoCardH=1.36,NoCardW=.68,NoCardFeet=.074*NoCardH,NoCardHead=1.1;
 constexpr double NoSeatedHead=1.22,NoScale=1.38;
 const TCHAR* const NoRooms[3]={TEXT("records"),TEXT("office"),TEXT("corridor")};
}

FS47NightOperator::FS47NightOperator(US47Main* Main):M(Main){}
FS47NightOperator::~FS47NightOperator(){if(GS47NightOpLightsNow==this)GS47NightOpLightsNow=nullptr;}

void FS47NightOperator::Begin(const S47J::FObj& Saved)
{
 Stop();
 LogonDone=TakeDone=FigureDone=LightsDone=FalseDone=LightsDoneWas=0;LogonPend=-1;LogonMiles=0;
 TakeFrom=TakeTo=-1;TakeMiles=TakeFreq=TakeGain=TakeBand=0;HeldVisitNight=0;SeenVisits=-1;DevWant=0;
 bAway=false;LeftAt=OdoLeft=LeftFreq=LeftGain=LeftBand=0;ScreenFor=LookT=0;TakeCue=-1;TakeT=0;
 bFigureUp=bFigureSeen=false;FigureChair=-1;FigureAttemptNight=0;FigureSeenFor=FigureUpFor=0;FalseLeft=-1;FalseT=0;
 if(!Saved.IsValid())return;
 LogonDone=FMath::Max(0,S47J::Int(Saved,TEXT("logon")));TakeDone=FMath::Max(0,S47J::Int(Saved,TEXT("take")));
 FigureAttemptNight=FMath::Max(0,S47J::Int(Saved,TEXT("figureAttempt")));
 FigureDone=FMath::Max(0,S47J::Int(Saved,TEXT("figure")));LightsDone=FMath::Max(0,S47J::Int(Saved,TEXT("lights")));
 FalseDone=FMath::Clamp(S47J::Int(Saved,TEXT("falseMask")),0,3);
 HeldVisitNight=FMath::Max(0,S47J::Int(Saved,TEXT("heldVisit")));
 SeenVisits=S47J::Has(Saved,TEXT("visits"))?FMath::Max(0,S47J::Int(Saved,TEXT("visits"))):-1;
 if(S47J::Has(Saved,TEXT("logonPend"))){LogonPend=S47J::Num(Saved,TEXT("logonPend"),-1);LogonMiles=S47J::Num(Saved,TEXT("logonMiles"));}
 if(!FMath::IsFinite(LogonPend))LogonPend=-1;
 if(S47J::Has(Saved,TEXT("takeFrom")))
 {
  TakeFrom=S47J::Num(Saved,TEXT("takeFrom"),-1);TakeTo=S47J::Num(Saved,TEXT("takeTo"),-1);TakeMiles=S47J::Num(Saved,TEXT("takeMiles"));
  TakeFreq=S47J::Num(Saved,TEXT("takeFreq"));TakeGain=S47J::Num(Saved,TEXT("takeGain"));TakeBand=S47J::Num(Saved,TEXT("takeBand"));
  if(!FMath::IsFinite(TakeFrom)||!FMath::IsFinite(TakeTo)||TakeTo<TakeFrom)TakeFrom=TakeTo=-1;
 }
}

S47J::FObj FS47NightOperator::Save() const
{
 const auto O=S47J::New();
 if(LogonDone>0)S47J::Set(O,TEXT("logon"),LogonDone);
 if(TakeDone>0)S47J::Set(O,TEXT("take"),TakeDone);
 if(FigureDone>0)S47J::Set(O,TEXT("figure"),FigureDone);
 if(FigureAttemptNight>0)S47J::Set(O,TEXT("figureAttempt"),FigureAttemptNight);
 // while the lights are out a save keeps the beat to come (the room switches are never touched: FS47RoomLights::SetDark)
 if(const int32 L=LightsStage!=ELights::None?LightsDoneWas:LightsDone;L>0)S47J::Set(O,TEXT("lights"),L);
 if(FalseDone>0)S47J::Set(O,TEXT("falseMask"),FalseDone);
 if(HeldVisitNight>0)S47J::Set(O,TEXT("heldVisit"),HeldVisitNight);
 if(SeenVisits>0)S47J::Set(O,TEXT("visits"),SeenVisits);
 if(LogonPend>=0){S47J::Set(O,TEXT("logonPend"),LogonPend);S47J::Set(O,TEXT("logonMiles"),LogonMiles);}
 if(TakeFrom>=0)
 {
  S47J::Set(O,TEXT("takeFrom"),TakeFrom);S47J::Set(O,TEXT("takeTo"),TakeTo);S47J::Set(O,TEXT("takeMiles"),TakeMiles);
  S47J::Set(O,TEXT("takeFreq"),TakeFreq);S47J::Set(O,TEXT("takeGain"),TakeGain);S47J::Set(O,TEXT("takeBand"),TakeBand);
 }
 return O;
}

void FS47NightOperator::Stop()
{
 const bool bLive=!IsEngineExitRequested()&&!IsGarbageCollecting()&&IsValid(M)&&!M->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed);
 if(bLive&&LightsStage!=ELights::None)EndLights(false);else LightsStage=ELights::None;
 if(bLive)HideFigure();else{bFigureUp=false;S47Gaze::ClosePrefix(TEXT("saro:operator_window"),true);}
 if(FalseLeft>=0)S47Dread30::End(FName(TEXT("FalseRelief")),TEXT("stopped"));
 TakeCue=-1;FalseLeft=-1;
 GS47NightOpLightsDev=false; // DREAD-WIRE-20261202: no F10 failing carried into another game
}

bool FS47NightOperator::Live() const
{
 if(!M||!M->IsFreeform()||!M->Freeform||!M->Freeform->Active()||M->Freeform->Dead()||M->Freeform->InTutorial())return false;
 return M->Freeform->RulesLive()&&M->Mode==US47Main::EMode::Play&&M->Web&&M->Player&&M->World;
}
bool FS47NightOperator::AtSaro() const{return M->World->Area==TEXT("saro")&&M->Web->Area()==TEXT("saro");}
bool FS47NightOperator::InBuilding() const{return FS47FieldRadio::InSaroBuilding(M);}
bool FS47NightOperator::InControlRoom() const
{
 return AtSaro()&&!M->Player->OnRoof()&&M->Web->Rect(TEXT("room.bounds")).Contains(M->Player->Pos);
}
bool FS47NightOperator::ControlLit() const
{
 if(!M->Freeform->HasPowerForReactiveLight())return false;
 if(M->SaroNight&&M->SaroNight->Power&&M->SaroNight->Power->Out()&&M->SaroNight->Power->Inner<.5)return false;
 return !M->RoomLights||M->RoomLights->RoomEnabled(TEXT("control"));
}
bool FS47NightOperator::Calm() const
{
 const FS47FreeformSession& F=*M->Freeform;
 if(M->World->bDriving||M->ModalOpen())return false;
 if(F.Taken&&F.Taken->Busy())return false;
 if(F.Attention&&F.Attention->Visiting())return false;
 if(F.Director&&!F.Director->ActiveEvent().IsEmpty())return false;
 if(FS47ScriptPlayer::Busy(M)||FS47WeekCase::Holds(M))return false;
 if(F.Happenings&&F.Happenings->EventOn())return false;
 // a power cut coming or under way (the sag before a visit's cut, the sky's cut, a light over the station)
 if(F.PowerSagging()||F.SkyCutLive()||FS47OutsideLight::AnyShown())return false;
 return !(M->HighwayUfo&&M->HighwayUfo->Busy());
}

FVector FS47NightOperator::DeckAt() const
{
 const FS47Obj Deck=M->Web->Obj(TEXT("room.group")).Find(TEXT("prop:reelDeck"));
 const FBox B=Deck?Deck.WorldBox():FBox(ForceInit);
 return B.IsValid?B.GetCenter():FVector::ZeroVector;
}

void FS47NightOperator::Noticed(const TCHAR* Key,const FString& Note,const FString& Thought,const FString& DryNote,const FString& SheetLine)
{
 FS47FreeformSession* F=M->Freeform.Get();
 // DREAD-QUIET-20261202 (s47.dread.Quiet): nothing said now: the notebook gets the dry line (no find sound: S47Dread30::QuietTrace),
 // the night sheet only the machine's own line (none for what only the eye saw), no thought
 const bool bQuiet=S47Dread30::Quiet();
 if(!F->HasFinding(Key))F->RecordEvidence(Key,bQuiet&&!DryNote.IsEmpty()?DryNote:Note);
 if(F->NightLog){if(!bQuiet)F->NightLog->Note(Note);else if(!SheetLine.IsEmpty())F->NightLog->Note(SheetLine);}
 FS47Happenings::TellOther(M,TEXT("moved"),FString(Key));
 if(!Thought.IsEmpty()&&!bQuiet)S47Thoughts::ThinkLine(M,Thought,TEXT("dread"));
 M->RequestAutosave();
}

FString FS47NightOperator::DevNext(int32 Beat)
{
 DevWant=Beat;
 switch(Beat)
 {
 case 5:return TEXT("Next return to SARO from a drive writes the logon line; sit at a SARO screen to read it.");
 case 51:return TEXT("Next return to SARO from a drive leaves a take on the deck; walk into the lit control room.");
 case 52:return TEXT("Next time in the yard north of the lit control room at 40 m or more, the seated one is in the window.");
 case 6:return TEXT("Sit at a SARO screen a few seconds in the lit control room: the lights fail toward you.");
 case 10:return TEXT("The next relief after a danger brings the crickets back wrong.");
 default:DevWant=0;return TEXT("Beats: 5 logon, 51 take, 52 window, 6 lights, 10 false relief.");
 }
}

void FS47NightOperator::Step(double Dt,bool bAtScreen,bool bBusy)
{
 if(!FMath::IsFinite(Dt)||Dt<=0)return;
 if(!Live())
 {
  if(LightsStage!=ELights::None)EndLights(false);
  if(bFigureUp)HideFigure();
  return;
 }
 ScreenFor=bAtScreen?ScreenFor+Dt:0.;
 StepVisits();
 if(LightsStage!=ELights::None||S47NightOperator::LightsOn())StepLights(Dt,bAtScreen,bBusy);
 if(LightsStage!=ELights::None)return; // nothing else while the lights are out
 if(FalseLeft>=0)StepFalse(Dt);
 if(!S47NightOperator::OperatorOn()&&DevWant==0)
 {
  // the switch at 0: what stands is let go, nothing new
  if(bFigureUp)HideFigure();
  TakeCue=-1;
  return;
 }
 StepAway(Dt,bAtScreen,bBusy);
 StepLogonRead(Dt,bAtScreen);
 StepTake(Dt,bBusy);
 StepFigure(Dt,bBusy);
}

// ---------------------------------------------------------------- 5: time away, the logon, the take
void FS47NightOperator::StepAway(double Dt,bool,bool)
{
 FS47FreeformSession* F=M->Freeform.Get();
 const double Clock=F->Clock();
 const bool bHere=AtSaro();
 if(!bAway&&!bHere)
 {
  bAway=true;LeftAt=Clock;OdoLeft=M->World->Odometer();
  if(M->Story){LeftFreq=M->Story->Rx.Frequency;LeftGain=M->Story->Rx.Gain;LeftBand=M->Story->Rx.Bandwidth;}
  return;
 }
 if(!bAway||!bHere)return;
 bAway=false;
 const double Minutes=(Clock-LeftAt)/60.,Miles=FMath::Max(0.,M->World->Odometer()-OdoLeft);
 const int32 N=FS47FreeformSession::NightOf(Clock),Seed=F->Seed();
 const double LeftHour=S47NightOperator::NightHour(LeftAt);
 const bool bDev=DevWant==5||DevWant==51;
 UE_LOG(LogS47NightOp,Display,TEXT("S47: night operator: back at SARO after %.0f min away, %.1f miles, night %d"),Minutes,Miles,N);
 // N-81 (s47.hive.SaroSurvey): back from a long drive in week 4, after 22:00, on a night nothing else measured or followed them: their newest
 // survey lies in stones on the gravel by the control room's door. Decided here (they were away), laid as they come back; the theme's one a night.
 if(S47Hive::SaroSurveyOn()&&F->Places)
 {
  const bool bTaken=S47UfoTropes::Watched(N)||!S47Hive::SaroSurveyFree(N);
  if(S47Hive::SaroSurveyDue(N,S47Hive::SaroSurveyNow().Week,bTaken,Minutes,Miles,S47NightOperator::NightHour(Clock))&&F->Places->LaySaroSurvey(Clock,N))
   S47UfoTropes::NoteWatched(N,TEXT("saro survey"));
 }
 // DREAD-WIRE-20261202 (s47.dread.Ledger): each form of the night operator by its own gates AND the night's ledger (S47Dread30::Allow);
 // the ledger's variant is the week's form here (0 the logon, 1 the take, 2 the window). The F10 lines (DevWant) pass by the ledger.
 const FName OpBeat(TEXT("NightOperator"));
 const bool bLedger=S47Dread30::On();
 int32 DreadV=-1;
 // judged by the hour the player LEFT SARO, not the return: not near contact, so not held to 22:00 (AwayMay keeps its 19:00)
 const auto Ask=[&]{return S47Dread30::WantAt(*F,OpBeat,DreadV,LeftHour,19.);};
 if((DevWant==5&&Minutes>=1.)||(DevWant!=51&&S47Dread30::Allow(S47NightOperator::AwayMay(S47NightOperator::OperatorOn(),0,Seed,N,LogonDone,Minutes,Miles,LeftHour),bLedger,Ask)))
 {
  const bool bDevLogon=DevWant==5;
  TOptional<double> At=S47NightOperator::LogonAt(Seed,N,LeftAt,Clock);
  if(!At.IsSet()&&bDev)At=FMath::FloorToDouble((LeftAt+Clock)/120.)*60.;
  if(At.IsSet()&&M->Story)
  {
   M->Story->ConsoleLog(S47NightOperator::LogonLine(),FMath::Fmod(*At,86400.));
   LogonDone=N;LogonPend=*At;LogonMiles=Miles;DevWant=0;
   if(bLedger&&!bDevLogon){S47Dread30::Did(OpBeat,0);S47Dread30::End(OpBeat,TEXT("logon written"));}
   UE_LOG(LogS47NightOp,Display,TEXT("S47: night operator: OPERATOR LOGON written at %s (the player %.1f miles out)"),*S47NightOperator::ClockText(*At),Miles);
   M->RequestAutosave();
  }
  return;
 }
 if((DevWant==51&&Minutes>=1.)||S47Dread30::Allow(S47NightOperator::AwayMay(S47NightOperator::OperatorOn(),1,Seed,N,TakeDone,Minutes,Miles,LeftHour),bLedger,Ask))
 {
  const bool bDevTake=DevWant==51;
  TOptional<double> At=S47NightOperator::LogonAt(Seed,N^0x5A,LeftAt,Clock);
  if(!At.IsSet()&&bDev)At=FMath::FloorToDouble((LeftAt+Clock)/120.)*60.;
  if(!At.IsSet())return;
  TakeFrom=*At;TakeTo=FMath::Min(*At+(4.+2.*S47NightOperator::Roll(Seed,N,0x7A6Eu))*60.,Clock-60.);
  if(TakeTo<TakeFrom)TakeTo=TakeFrom+60.;
  TakeMiles=Miles;TakeFreq=LeftFreq;TakeGain=LeftGain;TakeBand=LeftBand;TakeDone=N;DevWant=0;
  if(bLedger&&!bDevTake){S47Dread30::Did(OpBeat,1);S47Dread30::End(OpBeat,TEXT("take recorded"));} // the take is the night's beat when it is made; it plays as the player comes in
  UE_LOG(LogS47NightOp,Display,TEXT("S47: night operator: a take on the deck, %s to %s, at the player's dials"),*S47NightOperator::ClockText(TakeFrom),*S47NightOperator::ClockText(TakeTo));
  M->RequestAutosave();
 }
}

void FS47NightOperator::StepLogonRead(double Dt,bool bAtScreen)
{
 if(LogonPend<0||!AtSaro()||!bAtScreen||ScreenFor<2.||!Calm())return;
 // the teleprinter chatters at the console as the screen comes up, and the line is read
 if(M->Audio)
 {
  const FVector Telex=M->Story?M->Story->TelexAt():FVector::ZeroVector;
  M->Audio->Play(TEXT("printer"),.5f,Telex.IsNearlyZero()?FVector::ZeroVector:S47Three::ToUE(Telex),1.f);
 }
 // DREAD-QUIET-20261202: the teleprinter's chatter is the one cue; the line is on the console log for whoever reads it
 if(!S47Dread30::Quiet())
 {
  if(M->UI)M->UI->Toast(S47NightOperator::LogonSlip(LogonPend),7.f);
  S47Rumble::Pulse(M,.25f,.25f,S47Rumble::Tick);
 }
 Noticed(TEXT("dread_logon"),S47NightOperator::LogonNote(LogonPend,LogonMiles),FString::Printf(TEXT("%s. I was out on the road then."),*S47NightOperator::ClockText(LogonPend)),
  S47NightOperator::LogonNoteDry(LogonPend,LogonMiles),S47NightOperator::LogLineDry(0,LogonPend));
 UE_LOG(LogS47NightOp,Display,TEXT("S47: night operator: the logon line of %s read at the screen"),*S47NightOperator::ClockText(LogonPend));
 LogonPend=-1;
}

void FS47NightOperator::StepTake(double Dt,bool bBusy)
{
 if(TakeFrom<0)return;
 const FVector Deck=DeckAt();
 if(Deck.IsNearlyZero())return;
 if(TakeCue<0)
 {
  // the lit control room, the deck in reach of the ear, nothing else going on: it starts as the player comes in
  if(bBusy||!InControlRoom()||!Calm())return;
  const bool bLamp=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn;
  if(!ControlLit()&&!bLamp)return;
  if(FVector2D::Distance(FVector2D(M->Player->Pos.X,M->Player->Pos.Z),FVector2D(Deck.X,Deck.Z))>6.)return;
  // DREAD-QUIET-20261202 (the critique's risk: the take broke the 22:00 gate): made while away from 19:00, it plays only from 22:00
  if(S47Dread30::Quiet()){const double H=S47NightOperator::NightHour(M->Freeform->Clock());if(H<S47NightOperator::QuietTakeFrom||H>=30.)return;}
  // DREAD-WIRE-20261202: not asked again here: the take was the ledger's beat on the night it was made (StepAway)
  TakeCue=0;TakeT=0;
  UE_LOG(LogS47NightOp,Display,TEXT("S47: night operator: the deck plays the take of %s by itself"),*S47NightOperator::ClockText(TakeFrom));
 }
 // a danger or the room left breaks it off: the take stays on the deck for the next time
 if(!Calm()||!AtSaro()){TakeCue=-1;return;}
 TakeT+=Dt;
 const TArray<S47NightOperator::FCue> Cues=S47NightOperator::TakeCues();
 US47Audio* A=M->Audio.Get();
 while(TakeCue<Cues.Num()&&TakeT>=Cues[TakeCue].At)
 {
  const S47NightOperator::FCue& C=Cues[TakeCue++];
  FS47Sound O;O.At=Deck+FVector(0,.1,0);
  switch(C.Kind)
  {
  case 0:if(A)A->Play(TEXT("click"),.55f,S47Three::ToUE(Deck),.8f);break;
  case 1:
   if(A){const FString Hum=A->Recorded(TEXT("hum"));if(!Hum.IsEmpty()){O.Gain=.3f;O.Lp=2400;O.Dur=float(Cues.Last().At-C.At);A->Sfx(Hum,O);}}
   if(M->UI&&!S47Dread30::Quiet())M->UI->Toast(S47NightOperator::TakeSlip(TakeFreq,TakeGain,TakeBand,TakeFrom,TakeTo),7.f); // DREAD-QUIET: the deck is heard, not captioned
   break;
  case 2:
   if(A){O.Gain=TakeCue<=3?.55f:.32f;O.Rate=.5f;O.Lp=3000;A->Sfx(TEXT("doorCreak0"),O);}
   if(TakeCue<=3)S47Rumble::Pulse(M,.2f,.3f,S47Rumble::Tick);
   break;
  case 3:
   if(A){const FString Br=A->Recorded(TEXT("shedbreath"));if(!Br.IsEmpty()){O.Gain=.55f;O.Rate=.92f;O.Lp=3200;A->Sfx(Br,O);}}
   if(!S47Dread30::Quiet())S47Rumble::Pulse(M,.3f,.9f,S47Rumble::Heartbeat); // DREAD-QUIET: no heartbeat without a threat
   break;
  default:
   if(A)A->Play(TEXT("click"),.6f,S47Three::ToUE(Deck),.65f);
   Noticed(TEXT("dread_take"),S47NightOperator::TakeNote(TakeFreq,TakeGain,TakeBand,TakeFrom,TakeTo,TakeMiles),TEXT("My dials. That's this room. That's my chair."),
    S47NightOperator::TakeNoteDry(TakeFreq,TakeGain,TakeBand,TakeFrom,TakeTo,TakeMiles),S47NightOperator::LogLineDry(1,M->Freeform->Clock()));
   TakeFrom=TakeTo=-1;TakeCue=-1;
   return;
  }
 }
}

// ---------------------------------------------------------------- 5, week 4: the seated one in the window
bool FS47NightOperator::BuildCard()
{
 AS47Web* W=M?M->Web.Get():nullptr;
 if(!IsValid(W))return false;
 if(BuiltFor.Get()!=W){G.Reset();Card=nullptr;Mat=nullptr;bBuildFailed=false;}
 if(G)return true;
 if(bBuildFailed)return false;
 bBuildFailed=true;BuiltFor=W;
 if(!Tex.IsValid())
 {
  // the painted outline the game ships (S47Figures' card, FS47WindowWarn's picture), as it is: a shape against the room's light
  FS47Pix Im;
  if(!S47Raster::Art(TEXT("silhouetteStand"),Im)||Im.W<2||Im.H<2||Im.P.Num()<Im.W*Im.H){UE_LOG(LogS47NightOp,Display,TEXT("S47: night operator: no outline picture in this build"));return false;}
  TArray<FColor> Px;Px.SetNumZeroed(Im.W*Im.H);
  for(int32 I=0;I<Im.W*Im.H;++I)Px[I]=FColor(255,255,255,uint8(FMath::RoundToInt(FMath::Clamp(Im.P[I].W,0.f,1.f)*255.f)));
  Tex.Reset(S47Image::FromPixels(Px,Im.W,Im.H));
  if(!Tex.IsValid())return false;
 }
 TUniquePtr<FS47Group> New=MakeUnique<FS47Group>(W,TEXT("nightOperator"));
 Mat=New->Basic(FLinearColor(.025f,.022f,.02f),TEXT("M_Web_Unlit_Trans_2S"));
 if(!Mat)return false;
 S47Figures::SetMap(Mat,Tex.Get());S47Figures::SetOpacity(Mat,0);
 Card=New->Group(&New->Root());
 New->Plane(Card,NoCardW,NoCardH,Mat,FVector(0,NoCardH/2-NoCardFeet,0));
 New->RenderOrder(2);New->SetVisible(false);New->AddToScene();
 G=MoveTemp(New);bBuildFailed=false;
 return true;
}

void FS47NightOperator::HideFigure()
{
 if(bFigureUp){S47Dread30::Release(FName(TEXT("NightOperator")));S47Dread30::End(FName(TEXT("NightOperator")),TEXT("window clear"));} // DREAD-WIRE-20261202: gone unseen frees the slot (seen, Record has spent it)
 if(bFigureUp)UE_LOG(LogS47NightOp,Display,TEXT("S47: night operator: the window is empty again"));
 S47Gaze::Close(TEXT("saro:operator_window")); // GAZE-MORE-20261204: its one gaze line (nothing when it was never up)
 bFigureUp=false;FigureUpFor=0;
 if(G&&BuiltFor.IsValid()){if(Mat)S47Figures::SetOpacity(Mat,0);G->SetVisible(false);}
}

void FS47NightOperator::StepFigure(double Dt,bool bBusy)
{
 if(FigureDone>0&&!bFigureUp)return;
 FS47FreeformSession* F=M->Freeform.Get();
 FS47SaroMoved* Moved=F->IndoorDread?F->IndoorDread->Moved():nullptr;
 if(!Moved)return;
 const double Clock=F->Clock();
 const int32 N=FS47FreeformSession::NightOf(Clock);
 if(bFigureUp&&FigureAttemptNight>0&&FigureAttemptNight!=N){HideFigure();return;}
 LookT-=Dt;
 if(!bFigureUp&&LookT>0)return;
 if(!bFigureUp)LookT=.25;
 const FS47Cam Cam=FS47Cam::Of(M->Player.Get());
 // the chair in a pane of the north glass (the left or the right one; the middle one stands behind a mullion)
 if(FigureChair<0)
 {
  const int32 First=S47NightOperator::Roll(F->Seed(),N,0xC4A1u)<.5?0:2;
  for(const int32 C:{First,2-First})
  {
   FVector Floor;
   if(!Moved->ConsoleChairFloor(C,Floor))return;
   if(FS47WindowWarn::PaneAt(FVector(Floor.X,1.5,FS47WindowWarn::GlassZ))!=INDEX_NONE){FigureChair=C;break;}
  }
  if(FigureChair<0)return;
 }
 FVector Floor;
 if(!Moved->ConsoleChairFloor(FigureChair,Floor)){if(bFigureUp)HideFigure();return;}
 const FVector Head=FVector(Floor.X,Floor.Y+NoSeatedHead,Floor.Z-.12);
 const double Dist=FVector2D::Distance(FVector2D(Cam.Pos.X,Cam.Pos.Z),FVector2D(Head.X,Head.Z));
 const bool bNorth=Cam.Pos.Z<FS47WindowWarn::GlassZ-8.;
 const bool bDark=M->Life&&M->Life->Sky.IsValid()&&M->Life->Sky->DaylightGame<.1;
 const bool bOutside=AtSaro()&&!InBuilding()&&!M->World->bDriving&&!M->Player->OnRoof();
 const bool bLit=ControlLit()&&bDark;
 const bool bFacing=S47Facing(Cam,Head,S47NightOperator::FigureMaxM+20.,16.);
 if(!bFigureUp)
 {
  // DREAD-WIRE-20261202: its own gates AND the night's ledger (asked only once the yard and the window allow it); spent when seen
  int32 DreadV=-1;
  const bool bMay=(DevWant==52&&Dist>=S47NightOperator::FigureMinM&&bNorth&&bLit&&bOutside)||(FigureAttemptNight!=N&&S47Dread30::Allow(S47NightOperator::FigureMay(S47NightOperator::OperatorOn(),F->Seed(),N,FigureDone,S47NightOperator::NightHour(Clock),Dist,bNorth,bLit,bOutside),S47Dread30::On(),[&]{return S47Dread30::Want(*F,FName(TEXT("NightOperator")),DreadV);}));
  // already there when the player turns to it: never put up while the window is anywhere on screen (the whole view, not the middle)
  const FVector Np=Cam.Project(Head);
  const bool bOnScreen=Np.Z<1.&&FMath::Abs(Np.X)<=1.15&&FMath::Abs(Np.Y)<=1.15;
  if(!bMay||bOnScreen||bFacing||bBusy||!Calm()||!BuildCard())return;
  G->Root().Position=FVector(Head.X,Head.Y-NoCardHead*NoScale,Head.Z);G->Root().Scale=FVector(NoScale);G->Root().Apply();
  Card->Rotation=FVector(0,FMath::Atan2(Cam.Pos.X-Head.X,Cam.Pos.Z-Head.Z),0);Card->Apply();
  S47Figures::SetOpacity(Mat,.9);G->SetVisible(true);
  bFigureUp=true;bFigureSeen=false;FigureSeenFor=FigureUpFor=0;
  if(DevWant!=52)
  {
   FigureAttemptNight=N;
   S47Dread30::Reserve(FName(TEXT("NightOperator")),true);
  }
  UE_LOG(LogS47NightOp,Display,TEXT("S47: night operator: someone seated in the control-room window (chair %d), the player %.0f m out in the yard"),FigureChair,Dist);
  return;
 }
 FigureUpFor+=Dt;
 Card->Rotation=FVector(0,FMath::Atan2(Cam.Pos.X-Head.X,Cam.Pos.Z-Head.Z),0);Card->Apply();
 const bool bWatchGaze=S47Gaze::MoreOn();
 const FVector SightPoints[]={Head,Head-FVector(0,.45,0),FVector(Floor.X,Floor.Y+.55,Floor.Z-.12)};
 S47Gaze::FSight Sight;
 if(bLit&&(bFacing||bWatchGaze))
  Sight=S47Gaze::SeesScene(M->Web,Cam.Pos,Cam.Forward,SightPoints,S47Gaze::GlanceDeg,S47NightOperator::FigureMaxM+20.,60.);
 if(bWatchGaze)S47Gaze::Watch(TEXT("saro:operator_window"),TEXT("figure"),TEXT("saro"),N).Tick(Dt,Sight);
 const bool bLooking=bFacing&&Sight.bClear;
 if(bLooking)FigureSeenFor+=Dt;
 if(!bFigureSeen&&FigureSeenFor>=.6)
 {
  const bool bFigureDev=DevWant==52;
  bFigureSeen=true;FigureDone=N;DevWant=0;
  if(S47Dread30::On()&&!bFigureDev)S47Dread30::Record(N,FName(TEXT("NightOperator")),2);
  // DREAD-QUIET-20261202: one small tick on the pad, never a heartbeat; nothing said, no sheet line (only the eye saw it)
  if(S47Dread30::Quiet())S47Rumble::Pulse(M,.18f,.12f,S47Rumble::Tick);else S47Rumble::Pulse(M,.45f,1.f,S47Rumble::Heartbeat);
  Noticed(TEXT("dread_figure"),S47NightOperator::FigureNote(Clock),TEXT("Someone's sitting in my chair."),S47NightOperator::FigureNoteDry(Clock),FString());
  UE_LOG(LogS47NightOp,Display,TEXT("S47: night operator: the seated one seen from %.0f m"),Dist);
 }
 // gone only while looked away from, or as the player comes close (or the light or the yard is left)
 const bool bGo=Dist<S47NightOperator::FigureGoneM||!bLit||!bOutside||(!bLooking&&(bFigureSeen||Dist<S47NightOperator::FigureMinM-6.||FigureUpFor>300.));
 if(!bGo)return;
 HideFigure();
 if(!bFigureSeen&&FigureAttemptNight==N)M->RequestAutosave();
 // inside, that chair is turned to the room
 if(bFigureSeen&&!Moved->TurnChairUnseen(FigureChair))UE_LOG(LogS47NightOp,Display,TEXT("S47: night operator: the chair was not turned (something else of the room stands tonight)"));
}

// ---------------------------------------------------------------- 6: the lights fail toward you
void FS47NightOperator::StepVisits()
{
 FS47FreeformSession* F=M->Freeform.Get();
 if(!F->Attention)return;
 const int32 V=F->Attention->Visits();
 if(SeenVisits<0||V<SeenVisits){SeenVisits=V;return;}
 if(V>SeenVisits&&!F->Attention->Visiting())
 {
  SeenVisits=V;
  if(F->Attention->LastVisitOutcome()==FS47Attention::EOutcome::Held)
  {
   HeldVisitNight=FS47FreeformSession::NightOf(F->Clock());
   UE_LOG(LogS47NightOp,Display,TEXT("S47: night operator: a visit at SARO held, night %d"),HeldVisitNight);
  }
  M->RequestAutosave();
 }
}

void FS47NightOperator::StepLights(double Dt,bool bAtScreen,bool bBusy)
{
 FS47FreeformSession* F=M->Freeform.Get();
 if(LightsStage==ELights::None)
 {
  const int32 N=FS47FreeformSession::NightOf(F->Clock());
  const bool bDev=DevWant==6&&ScreenFor>=3.;
  if(!bDev&&!S47NightOperator::LightsMay(S47NightOperator::LightsOn(),N,HeldVisitNight,LightsDone,ScreenFor))return;
  if(!bDev&&S47Dread30::BigNights()&&N>=S47Dread30::FinaleFrom)return; // DREAD-QUIET-20261202: the finale's nights keep their lights for the finale
  if(bBusy||!InControlRoom()||!ControlLit()||!Calm()||M->Web->TubeCount()<=0)return;
  if(!(M->Life&&M->Life->Sky.IsValid()&&M->Life->Sky->DaylightGame<.1)&&!bDev)return;
  // DREAD-WIRE-20261202: its own gates AND the night's ledger; spent only when the lights have come back whole (EndLights), so a
  // broken-off failing may still come again as before
  int32 DreadV=-1;
  // (any dark hour: not near contact, so not held to 22:00; the slot is held while the lights play out, so the night keeps its cap)
  if(!bDev&&!S47Dread30::Allow(true,S47Dread30::On(),[&]{return S47Dread30::WantAt(*F,FName(TEXT("LightsFail")),DreadV,-1.,0.);}))return;
  GS47NightOpLightsDev=bDev;
  StartLights();
  if(LightsStage!=ELights::None&&!bDev)S47Dread30::Reserve(FName(TEXT("LightsFail")));
  return;
 }
 // broken off: the player out of the room, a danger or a cut coming, the power cut, or the switch at 0
 if(!S47NightOperator::LightsOn()||!InControlRoom()||!Calm()||(M->SaroNight&&M->SaroNight->Power&&M->SaroNight->Power->Out())){EndLights(false);return;}
 LightsT+=Dt;
 if(LightsStage==ELights::Dying)
 {
  while(LightsNext<Order.Num()&&LightsT>=S47NightOperator::LightsStep*(LightsNext+1))
  {
   const FLight& L=Order[LightsNext++];
   if(L.bRoom){if(M->RoomLights)M->RoomLights->SetDark(L.Room,true);}
   else M->Web->SetTube(L.Tube,false);
   if(M->Audio)M->Audio->Play(TEXT("switch"),L.bRoom?.45f:.55f,S47Three::ToUE(L.At),L.bRoom?.7f:.62f);
  }
  if(LightsNext>=Order.Num()&&LightsT>=S47NightOperator::LightsStep*(Order.Num()+1))
  {
   LightsStage=ELights::Dark;LightsT=0;
   if(M->Audio){PrevHum=M->Audio->HumHeld();M->Audio->HumLevel(0.f,.4f);}
   S47Rumble::Pulse(M,.45f,2.5f,S47Rumble::Low);
   UE_LOG(LogS47NightOp,Display,TEXT("S47: night operator: the lights are out toward the player, the tube over the chair holds"));
  }
  return;
 }
 if(LightsStage==ELights::Dark&&LightsT>=S47NightOperator::LightsDark)EndLights(true);
}

void FS47NightOperator::StartLights()
{
 FS47FreeformSession* F=M->Freeform.Get();
 Seat=FVector(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 Order.Reset();KeepTube=-1;
 TArray<FLight> All;TArray<double> Dist;
 if(M->RoomLights)for(const TCHAR* R:NoRooms)
 {
  if(!M->RoomLights->ManualEnabled(R))continue;
  FLight L;L.bRoom=true;L.Room=R;L.At=M->RoomLights->InteractionPoint(R);
  if(L.At.IsNearlyZero())continue;
  All.Add(L);
 }
 double Near=1e9;int32 Keep=-1;
 for(int32 K=0;K<M->Web->TubeCount();++K)
 {
  if(!M->Web->TubeLit(K))continue;
  FLight L;L.Tube=K;L.At=S47Three::ToThree(M->Web->TubeLocation(K));
  const double D=FVector2D::Distance(FVector2D(L.At.X,L.At.Z),FVector2D(Seat.X,Seat.Z));
  if(D<Near){Near=D;Keep=All.Num();}
  All.Add(L);
 }
 if(Keep<0)return;
 for(const FLight& L:All)Dist.Add(FVector2D::Distance(FVector2D(L.At.X,L.At.Z),FVector2D(Seat.X,Seat.Z))+(L.bRoom?100.:0.)); // the other rooms before any tube here
 KeepTube=All[Keep].Tube;
 for(const int32 I:S47NightOperator::LightsOrder(Dist,Keep))Order.Add(All[I]);
 if(Order.IsEmpty())return;
 LightsDoneWas=LightsDone;LightsDone=FS47FreeformSession::NightOf(F->Clock());DevWant=0;GS47NightOpLightsNow=this;
 LightsStage=ELights::Dying;LightsNext=0;LightsT=0;
 // the night's bed held down from the first light out to a while after the power comes back
 if(M->Audio&&M->Audio->Night)M->Audio->Night->Hush(S47NightOperator::LightsStep*(Order.Num()+1)+S47NightOperator::LightsDark+3.,.04,.6,3.);
 UE_LOG(LogS47NightOp,Display,TEXT("S47: night operator: the lights fail toward the player (%d to go out, tube %d holds), night %d"),Order.Num(),KeepTube,LightsDone);
}

void FS47NightOperator::EndLights(bool bComplete)
{
 if(LightsStage==ELights::None)return;
 const bool bWasDark=LightsStage==ELights::Dark;
 LightsStage=ELights::None;
 if(GS47NightOpLightsNow==this)GS47NightOpLightsNow=nullptr;
 const bool bSaroScene=M->Web&&M->Web->Area()==TEXT("saro");
 const bool bCutNow=M->SaroNight&&M->SaroNight->Power&&M->SaroNight->Power->Out();
 // everything as it was: each tube (in SARO's scene only) and each room this put out, and the hums (unless a cut holds them down now)
 for(int32 I=0;I<LightsNext&&I<Order.Num();++I)
 {
  const FLight& L=Order[I];
  if(L.bRoom){if(M->RoomLights)M->RoomLights->SetDark(L.Room,false);}
  else if(bSaroScene)M->Web->SetTube(L.Tube,true);
 }
 if(M->Audio&&bWasDark&&!bCutNow)M->Audio->HumLevel(float(PrevHum),.5f);
 if(M->Audio&&bSaroScene&&!bCutNow)M->Audio->Play(TEXT("rack_switch"),.6f,S47Three::ToUE(Seat+FVector(0,2.4,0)),.8f);
 Order.Reset();LightsNext=0;
 if(!bComplete)
 {
  // broken off: the beat may come again (it was not had), and the night's bed let go unless something else now holds the night
  LightsDone=LightsDoneWas;
  S47Dread30::Release(FName(TEXT("LightsFail"))); // DREAD-WIRE-20261202: the night's slot is free again
  if(M->Audio&&M->Audio->Night&&Live()&&Calm())M->Audio->Night->Hush(0,1);
  UE_LOG(LogS47NightOp,Display,TEXT("S47: night operator: the lights came back early (broken off)"));
  return;
 }
 // prints in the dust under the desk where the player sat (the same as a visit leaves, noticed by their own rules)
 FS47FreeformSession* F=M->Freeform.Get();
 if(FS47SaroMoved* Moved=F->IndoorDread?F->IndoorDread->Moved():nullptr)
 {
  const FS47Cam Cam=FS47Cam::Of(M->Player.Get());
  const FVector Toward=Seat+FVector(Cam.Forward.X,0,Cam.Forward.Z).GetSafeNormal();
  if(!Moved->LayPrintsAt(Seat,Toward))UE_LOG(LogS47NightOp,Display,TEXT("S47: night operator: no prints laid (something else of the room stands tonight)"));
 }
 if(S47Dread30::On()&&!GS47NightOpLightsDev){S47Dread30::Record(LightsDone,FName(TEXT("LightsFail")),0);S47Dread30::End(FName(TEXT("LightsFail")),TEXT("lights restored"));}
 S47Rumble::Pulse(M,.35f,.4f,S47Rumble::Thump);
 Noticed(TEXT("dread_lights"),S47NightOperator::LightsNote(F->Clock()),TEXT("Everything off but the one over me. Ten seconds."),S47NightOperator::LightsNoteDry(F->Clock()),S47NightOperator::LogLineDry(3,F->Clock()));
}

// ---------------------------------------------------------------- 10: false relief
void FS47NightOperator::ReliefPlayed()
{
 if(!Live())return;
 FS47FreeformSession* F=M->Freeform.Get();
 const int32 N=FS47FreeformSession::NightOf(F->Clock());
 // DREAD-WIRE-20261202: its own gates AND the night's ledger; the ledger's variant is the week's (0 week 3, 1 week 4)
 int32 DreadV=-1;
 if(DevWant!=10&&!S47Dread30::Allow(S47NightOperator::FalseMay(S47NightOperator::FalseOn(),F->Seed(),N,FalseDone),S47Dread30::On(),[&]{return S47Dread30::Want(*F,FName(TEXT("FalseRelief")),DreadV);}))return;
 if(DevWant!=10)
 {
  FalseDone|=S47NightOperator::FalseBit(N);
  if(S47Dread30::On())S47Dread30::Did(FName(TEXT("FalseRelief")),S47NightOperator::FalseBit(N)-1);
 }
 DevWant=0;
 FalseLeft=S47NightOperator::FalseRepeats;FalseT=-S47NightOperator::FalseDelay;bFalseIn=InBuilding();
 double Len=0;
 if(M->Audio)if(const TSharedPtr<FS47AudioBuffer>* B=M->Audio->Buf.Find(TEXT("crickets")))Len=(*B).IsValid()?(*B)->Duration():0.;
 FalseFrom=Len>S47NightOperator::FalseLen+1.?S47NightOperator::Roll(F->Seed(),N,0xC21Cu)*(Len-S47NightOperator::FalseLen-.5):0.;
 UE_LOG(LogS47NightOp,Display,TEXT("S47: night operator: false relief, night %d (the same %.1f s of crickets from %.1f s, three times)"),N,S47NightOperator::FalseLen,FalseFrom);
 M->RequestAutosave();
}

void FS47NightOperator::StepFalse(double Dt)
{
 FalseT+=Dt;
 if(FalseT<0)return;
 US47Audio* A=M->Audio.Get();
 if(FalseLeft>0)
 {
  if(FalseLeft==S47NightOperator::FalseRepeats&&A&&A->Night)A->Night->Hush(S47NightOperator::FalseLen*S47NightOperator::FalseRepeats+45.,.03,.15,6.); // only these: the bed held down under them and after
  // DREAD-QUIET-20261202 (s47.dread.Quiet): the sign is in the sound, not a thought: the last time round it stops dead in the middle
  // of a chirp (FalseCutAt of the stretch), and everything is pulled out with it for a breath (US47Audio::Vacuum)
  const bool bQuiet=S47Dread30::Quiet();
  const double Len=bQuiet&&FalseLeft==1?S47NightOperator::FalseLen*S47NightOperator::FalseCutAt:S47NightOperator::FalseLen;
  if(A){FS47Sound O;O.Gain=bFalseIn?.4f:.65f;O.From=float(FalseFrom);O.Dur=float(Len);if(bFalseIn)O.Lp=1500;A->Sfx(TEXT("crickets"),O);}
  --FalseLeft;FalseT=-Len; // back to back: the seam is heard each time
  if(FalseLeft==0&&!bQuiet)FalseT=-S47NightOperator::FalseLen-1.2;
  return;
 }
 FalseLeft=-1;
 S47Dread30::End(FName(TEXT("FalseRelief")),TEXT("crickets ended"));
 if(S47Dread30::Quiet()&&A)A->Vacuum(3.5f);
 Noticed(*FString::Printf(TEXT("dread_false_w%d"),FMath::Min(S47NightOperator::WeekOf(FS47FreeformSession::NightOf(M->Freeform->Clock())),4)),S47NightOperator::FalseNote(M->Freeform->Clock()),TEXT("The same three seconds. Three times. Then nothing."),
  S47NightOperator::FalseNoteDry(M->Freeform->Clock()),FString());
}
