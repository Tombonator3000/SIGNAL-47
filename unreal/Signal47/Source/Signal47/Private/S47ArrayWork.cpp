#include "S47ArrayWork.h"
#include "S47ArrayWear.h"
#include "S47Places.h"
#include "S47Audio.h"
#include "HAL/IConsoleManager.h"
#include "S47SoundExport.h"
#include "S47ArrayMini.h"
#include "S47DreadArray.h"

// ARRAY-WORK-20261120: see the header.
namespace S47ArrayWorkLocal
{
 TAutoConsoleVariable<int32> CvArwSectors(TEXT("s47.array.Sectors"),1,TEXT("Array sectors: 1 a burst, the lights over the dishes and a bearing are only registered from a sky sector with a working antenna (core: 026 give or take 15, always), and the printout names the dish that heard it; 0 as before."));
 TAutoConsoleVariable<int32> CvArwFaults(TEXT("s47.array.Faults"),1,TEXT("Array faults: 1 faults of three kinds (NO DRIVE, NO POWER, SKEWED) that read at the dish, and the array PC lists the antennas out without naming the part; 0 as before (relays only, parts on the PC)."));
 TAutoConsoleVariable<int32> CvArwSteps(TEXT("s47.array.Steps"),1,TEXT("Branch repair: 1 in steps at the junction cabinet (open, swap each part, close, the dishes slew up; about 30 to 60 s, the movement test on mains or the generator); 0 the three-second test as before."));
 TAutoConsoleVariable<int32> CvArwSabotage(TEXT("s47.array.Sabotage"),1,TEXT("Array sabotage: 1 sparks, an arc's crackle, the pilot flickering and a trace at the cabinet that can be photographed; 0 a plain relay fault as before."));
 TAutoConsoleVariable<int32> CvArwAlarm(TEXT("s47.array.Alarm"),1,TEXT("Array alarm: 1 the array PC sounds and blinks when an antenna stops working (heard in the control building, a line on the HUD elsewhere at SARO) until acknowledged there; 0 none."));
 TAutoConsoleVariable<int32> CvArwQuick(TEXT("s47.loop.QuickRepair"),1,TEXT("QUICK-REPAIR-20261124: 1 an array fault is one line with its part and where; E at the cabinet with the part in the pouch starts the repair at once (time at the box, no panels, no peaking), the test runs by itself and the dish reports itself back in service; 0 the panels, steps, jobs by hand and the sign-off at the array PC as before."));
 TAutoConsoleVariable<int32> CvArwRepairSteps(TEXT("s47.loop.RepairSteps"),4,TEXT("QUICK-REPAIR-20261124: the presses of E at the box in a repair by hand (s47.loop.QuickRepair 1), each a step of the work (loosen, swap, tighten, reconnect); 1 to 12, 0 or 1 one press and the rest by itself."));
 TAutoConsoleVariable<int32> CvArwSoundDishes(TEXT("s47.array.SoundDishes"),6,TEXT("ARRAY-SOUND2-20261124: how many of the nearest turning dishes are heard where they stand (0 to 12; 6)."));
 TAutoConsoleVariable<float> CvArwSoundIndoor(TEXT("s47.array.SoundIndoorGain"),1.2f,TEXT("ARRAY-SOUND2-20261124: the turning dishes heard from inside a building, low-passed to 550 Hz, at this times their level outdoors at the same distance (1.2; 0 silent indoors)."));
 TAutoConsoleVariable<float> CvArwSoundLevel(TEXT("s47.array.SoundLevel"),1.f,TEXT("ARRAY-SOUND4-20261124: the turning dishes, their whine and the brake's thunk as they settle, at this times their made level (1; 0 to 4)."));
 TAutoConsoleVariable<int32> CvArwSlewTime(TEXT("s47.array.SlewTime"),1,TEXT("TURN-ENVELOPE-20261124: 1 POINT ARRAY's moves take a believable time (the angle at 2 deg/s, never quicker than the old drives, at most 8 s); 0 the old drives (9 deg/s az, 5.4 el)."));
TAutoConsoleVariable<int32> CvArwSound(TEXT("s47.array.Sound"),1,TEXT("ARRAY-SOUND-20261124: 1 the array is heard: a low hum at each working pedestal, a dead one silent, a burnt relay stuttering, the turning dishes where they stand with their contactors, the hand tools at a box during a repair; 0 as before."));
 uint32 ArwMix(uint32 H){H^=H>>16;H*=0x7feb352du;H^=H>>15;H*=0x846ca68bu;H^=H>>16;return H;}
 double ArwRoll(uint32 Seed,int32 Day,int32 Serial,uint32 Salt){return double(ArwMix(Seed*2654435761u^uint32(Day)*40503u^uint32(Serial)*2246822519u^Salt)&0xffffff)/double(0x1000000);}
 double ArwWrap(double Az){const double A=FMath::Fmod(Az,360.);return A<0?A+360:A;}
 void ArwNormalise(TArray<float>& S,float To)
 {
  float Peak=0;for(const float V:S)Peak=FMath::Max(Peak,FMath::Abs(V));
  if(Peak>1e-6f)for(float& V:S)V*=To/Peak;
 }
}
using namespace S47ArrayWorkLocal;
bool S47ArrayWork::Sectors(){return CvArwSectors.GetValueOnGameThread()!=0;}
bool S47ArrayWork::Faults(){return CvArwFaults.GetValueOnGameThread()!=0;}
bool S47ArrayWork::Steps(){return CvArwSteps.GetValueOnGameThread()!=0;}
bool S47ArrayWork::Sabotage(){return CvArwSabotage.GetValueOnGameThread()!=0;}
bool S47ArrayWork::Alarm(){return CvArwAlarm.GetValueOnGameThread()!=0;}
bool S47ArrayWork::QuickRepair(){return CvArwQuick.GetValueOnGameThread()!=0;}
bool S47ArrayWork::Sound(){return CvArwSound.GetValueOnGameThread()!=0;}

// ---- QUICK-REPAIR-20261124 / ARRAY-SOUND-20261124 (see the header) ----
double S47ArrayWork::QuickSeconds(const FString& Part,bool bTwist){return QuickHatchSeconds+(bTwist?QuickTwistSeconds:0.)+SwapSeconds(Part);}
FString S47ArrayWork::QuickFaultLine(const FString& Dish,EFault K,bool bSabotage,const FString& PartTitle,int32 Have,const FString& HaveWords,const FString& Source)
{
 if(Dish.IsEmpty())return FString();
 const FString What=K==EFault::None?FString(TEXT("OFF REMOTE, its command relay failed")):StatusWord(K,bSabotage)+TEXT(", ")+Reading(K);
 // PARTS-AT-HAND-20261124: what is at hand and where, or the nearest real source
 const FString Part=!HaveWords.IsEmpty()?(Have>0?FString::Printf(TEXT("It takes a %s; %s. Next: E at its cabinet at the foot of %s."),*PartTitle,*HaveWords,*Dish)
   :FString::Printf(TEXT("It takes a %s and you have none. %s"),*PartTitle,*Source))
  :Have>0?FString::Printf(TEXT("It takes a %s; one is in your pouch. Next: E at its cabinet at the foot of %s."),*PartTitle,*Dish)
  :FString::Printf(TEXT("It takes a %s and your pouch has none. Next: buy one at Caliche and unpack it at GARAGE RECEIVING."),*PartTitle);
 return FString::Printf(TEXT("%s / %s. %s"),*Dish,*What,*Part);
}
FString S47ArrayWork::QuickWorkLine(const FString& Dish,const FString& What,double Done)
{
 FString W=What;if(!W.IsEmpty())W[0]=FChar::ToUpper(W[0]);
 return FString::Printf(TEXT("%s / %s, %d%%. Stay at its cabinet; it reports back by itself."),*Dish,*W,FMath::Clamp(FMath::FloorToInt32(100*Done),0,99));
}
int32 S47ArrayWork::RepairSteps(){return FMath::Clamp(CvArwRepairSteps.GetValueOnGameThread(),1,12);}
double S47ArrayWork::HandGate(double Total,int32 Steps,int32 Pressed)
{
 const int32 N=FMath::Max(1,Steps);
 return FMath::Max(0.,Total)*double(FMath::Clamp(Pressed,0,N))/double(N);
}
namespace S47ArrayWorkLocal
{
 // the four real steps of each part's job, and the tool heard at each (S47ArrayMini's sounds); fewer presses take the first and the
 // last and what lies between, more presses go through each step in parts
 int32 ArwHandIndex(int32 Index,int32 Steps){const int32 N=FMath::Max(1,Steps);return N==1?3:FMath::Clamp(FMath::RoundToInt32(double(FMath::Clamp(Index,0,N-1))*3./double(N-1)),0,3);}
 int32 ArwHandKind(const FString& Part){return Part==TEXT("drive_motor")?0:Part==TEXT("fuse")?1:Part==TEXT("splice_kit")||Part.IsEmpty()?3:2;}
 const TCHAR* const ArwHandWords[4][4]={
  {TEXT("undo the four mounting bolts"),TEXT("lift the seized motor out"),TEXT("seat the new motor on its shaft key"),TEXT("bolt it down and reconnect the drive")},
  {TEXT("test the holders and mark the dead ones"),TEXT("pull the blown fuses"),TEXT("push the new fuses home"),TEXT("test the new row and close up")},
  {TEXT("throw the breaker off"),TEXT("unclip and pull the burnt relay"),TEXT("seat the new relay on its key"),TEXT("breaker back on and hear it clack")},
  {TEXT("strip the cut feed ends"),TEXT("twist each pair by colour"),TEXT("crimp and tape the joints"),TEXT("power the feed back on")}};
 const TCHAR* const ArwHandSounds[4][4]={
  {TEXT("ratchet"),TEXT("heave"),TEXT("crank"),TEXT("ratchet")},
  {TEXT("tester"),TEXT("pull"),TEXT("push"),TEXT("breaker")},
  {TEXT("breaker"),TEXT("pull"),TEXT("push"),TEXT("clack")},
  {TEXT("twist"),TEXT("twist"),TEXT("crimp"),TEXT("breaker")}};
}
int32 S47ArrayWork::HandIndex(int32 Index,int32 Steps){return ArwHandIndex(Index,Steps);}
double S47ArrayWork::HandGateRuns(const TArray<double>& Times,int32 StepsEach,int32 Pressed)
{
 const int32 N=FMath::Max(1,StepsEach);const int32 P=FMath::Max(0,Pressed);double Sum=0;
 for(int32 G=0;G<Times.Num();++G){const double T=FMath::Max(0.,Times[G]);if(P>=(G+1)*N)Sum+=T;else{Sum+=T*double(P-G*N)/double(N);break;}}
 return Sum;
}
FString S47ArrayWork::HandStep(const FString& Part,int32 Index,int32 Steps){return ArwHandWords[ArwHandKind(Part)][ArwHandIndex(Index,Steps)];}
const TCHAR* S47ArrayWork::PressSound(const FString& Part,int32 Index,int32 Steps){return ArwHandSounds[ArwHandKind(Part)][ArwHandIndex(Index,Steps)];}
double S47ArrayWork::PedestalHum(EFault K,double Dist,double T,uint32 Salt)
{
 if(!FMath::IsFinite(Dist)||Dist<0||Dist>=HumGone||!FMath::IsFinite(T))return 0;
 const double Near=Dist<=HumFull?1.:1.-(Dist-HumFull)/(HumGone-HumFull);
 const uint32 H=ArwMix(Salt^0x48554d31u);
 switch(K)
 {
 case EFault::NoPower:return 0; // the pilot dead, the pedestal dead quiet: the one that is silent among its neighbours
 case EFault::NoDrive:return Near*.4; // weak, under the stalled drive's grind
 case EFault::Skewed:
 {
  // a burnt relay chattering: the hum cut in and out in fifths of a second, about half of them on
  const uint32 Slot=uint32(FMath::Max(0.,T*5.));
  return Near*((ArwMix(Slot*2654435761u^H)%100u)<45u?.9:.04);
 }
 default:return Near*(.9+.1*FMath::Sin(T*.6+double(H%628u)/100.)); // a slow waver, each its own
 }
}
int32 S47ArrayWork::SoundDishes(){return FMath::Clamp(CvArwSoundDishes.GetValueOnGameThread(),0,12);}
double S47ArrayWork::SoundLevel(){const float G=CvArwSoundLevel.GetValueOnGameThread();return FMath::IsFinite(G)?FMath::Clamp(double(G),0.,4.):1.;}
double S47ArrayWork::SoundIndoorGain(){const float G=CvArwSoundIndoor.GetValueOnGameThread();return FMath::IsFinite(G)?FMath::Clamp(double(G),0.,4.):1.2;}
double S47ArrayWork::SlewWeight(int32 Rank,int32 Count)
{
 const auto Raw=[](int32 K){return K<=0?1.:K==1?.8:.39*FMath::Pow(.75,double(K-2));};
 const int32 N=FMath::Clamp(Count,0,12);if(Rank<0||Rank>=N)return 0;
 double Sum=0;for(int32 K=0;K<N;++K)Sum+=Raw(K);
 const double Most=SlewSumMost*(Raw(0)+Raw(1));
 return Raw(Rank)*(Sum>Most?Most/Sum:1.);
}
double S47ArrayWork::WallGain(double Interior){const double I=FMath::IsFinite(Interior)?FMath::Clamp(Interior,0.,1.):0.;return FMath::Lerp(1.,SoundIndoorGain(),I);}
double S47ArrayWork::WallCut(double Interior){const double I=FMath::IsFinite(Interior)?FMath::Clamp(Interior,0.,1.):0.;return OpenLp*FMath::Pow(IndoorLp/OpenLp,I);}
double S47ArrayWork::StartDelay(double FromBuilding){return FMath::IsFinite(FromBuilding)?FMath::Clamp(FromBuilding*.004,0.,.6):0.;}
double S47ArrayWork::MeshWindLevel(double Strength,double Dist)
{
 // S47Wind: an ordinary night's breath is 0.03 to 0.08 (a tip's sway in metres), a windy afternoon up to about 0.27
 if(!FMath::IsFinite(Strength)||!FMath::IsFinite(Dist)||Dist<0||Dist>=MeshReach)return 0;
 const double K=FMath::Clamp((Strength-.045)/.16,0.,1.),Near=Dist<=6?1.:1.-(Dist-6)/(MeshReach-6);
 return K*Near;
}
// TURN-ENVELOPE-20261124 (S47ArrayWork.h): every turn heard for at least the spin-up and the hold, then its tail
double S47ArrayWork::EnvelopeSeconds(double Turn){const double T=FMath::IsFinite(Turn)?FMath::Max(0.,Turn):0.;return FMath::Max(T,EnvSpinUp+EnvHoldLeast)+EnvTail;}
int32 S47ArrayWork::FTurnEnvelope::Step(bool bMoving,double Dt,double Delay)
{
 const double D=FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.5):0.;
 int32 Ev=0;
 if(bMoving)
 {
  // a new turn, or the next step within EnvMerge of the last: the same envelope carries on (its voices are not started again)
  if(!bLive||Idle>EnvMerge){bLive=true;Age=-(FMath::IsFinite(Delay)?FMath::Clamp(Delay,0.,2.):0.);Span=0;StepAt=0;Ev=1;}
  else if(Idle>0)StepAt=FMath::Max(0.,Age); // the next step, merged
  bTail=false;Idle=0;Age+=D;Span=FMath::Max(Span,FMath::Max(0.,Age));
  return Ev;
 }
 if(!bLive)return 0;
 Age+=D;Idle+=D;
 if(!bTail){if(Age>=TailAt()){bTail=true;return 2;}return 0;}
 if(Age>=TailAt()+EnvTail){*this=FTurnEnvelope();return 3;}
 return 0;
}
double S47ArrayWork::FTurnEnvelope::TailAt() const{return FMath::Max(Span,StepAt+EnvSpinUp+EnvHoldLeast);} // (a long turn's tail starts as it stops; a short step's after the hold)
double S47ArrayWork::FTurnEnvelope::Gain() const
{
 if(!bLive||Age<=0)return 0;
 double G=FMath::Min(1.,Age/EnvSpinUp);
 if(bTail)G=FMath::Min(G,FMath::Clamp(1.-(Age-TailAt())/EnvTail,0.,1.));
 return G;
}
S47ArrayWork::EEndSound S47ArrayWork::EndSoundFor(double Turn,double Level)
{
 if(!(Level>0)||!FMath::IsFinite(Turn)||Turn<=0)return EEndSound::None;
 return Turn>=EnvLongTurn?EEndSound::Thunk:EEndSound::Clack;
}
bool S47ArrayWork::SlewTime(){return CvArwSlewTime.GetValueOnGameThread()!=0;}
double S47ArrayWork::SlewSeconds(double DAz,double DEl,double Slew)
{
 if(!(Slew>0)||!FMath::IsFinite(Slew)||!FMath::IsFinite(DAz)||!FMath::IsFinite(DEl))return 0;
 return FMath::Max(FMath::Abs(DAz)/Slew,FMath::Abs(DEl)/(Slew*SlewElShare)); // (AS47Web::Tick: elevation at 0.6 of the step)
}
double S47ArrayWork::BelievableSlew(double DAz,double DEl,double Base)
{
 const double Old=SlewSeconds(DAz,DEl,Base);
 if(Old<=0)return Base;
 // REVIEW2-20261124: never quicker than the old speed: the real rate's time, capped at SlewCapSeconds, only ever lengthens a move
 // (a 90 degree swing that took 10 s still takes 10 s; a 5 degree step takes 2.5 s)
 const double Want=FMath::Max(Old,FMath::Min(SlewCapSeconds,SlewSeconds(DAz,DEl,SlewRealRate)));
 return Want>0?Base*Old/Want:Base;
}
TArray<int32> S47ArrayWork::SlewPick(const TArray<double>& Dist,int32 Count,double Reach)
{
 TArray<int32> Out;for(int32 I=0;I<Dist.Num();++I)if(Dist[I]>=0&&Dist[I]<Reach)Out.Add(I);
 Out.Sort([&Dist](int32 A,int32 B){return Dist[A]<Dist[B]||(Dist[A]==Dist[B]&&A<B);});
 if(Out.Num()>FMath::Max(0,Count))Out.SetNum(FMath::Max(0,Count));
 return Out;
}
const TCHAR* S47ArrayWork::ToolSound(const FString& Part,int32 Beat)
{
 static const TCHAR* const Fuse[]={TEXT("tester"),TEXT("pull"),TEXT("tester"),TEXT("push")};
 static const TCHAR* const Relay[]={TEXT("breaker"),TEXT("clip"),TEXT("pull"),TEXT("push"),TEXT("clack"),TEXT("breaker")};
 static const TCHAR* const Motor[]={TEXT("ratchet"),TEXT("ratchet"),TEXT("heave"),TEXT("crank"),TEXT("crank"),TEXT("ratchet"),TEXT("ratchet")};
 static const TCHAR* const Splice[]={TEXT("twist"),TEXT("crimp"),TEXT("twist"),TEXT("crimp")};
 const int32 B=FMath::Max(0,Beat);
 if(Part==TEXT("fuse"))return Fuse[B%UE_ARRAY_COUNT(Fuse)];
 if(Part==TEXT("drive_motor"))return Motor[B%UE_ARRAY_COUNT(Motor)];
 if(Part==TEXT("splice_kit")||Part.IsEmpty())return Splice[B%UE_ARRAY_COUNT(Splice)];
 return Relay[B%UE_ARRAY_COUNT(Relay)];
}

const TCHAR* S47ArrayWork::FaultId(EFault K){return K==EFault::NoDrive?TEXT("nodrive"):K==EFault::NoPower?TEXT("nopower"):K==EFault::Skewed?TEXT("skewed"):TEXT("");}
S47ArrayWork::EFault S47ArrayWork::FaultFrom(const FString& Id){return Id==TEXT("nodrive")?EFault::NoDrive:Id==TEXT("nopower")?EFault::NoPower:Id==TEXT("skewed")?EFault::Skewed:EFault::None;}
FString S47ArrayWork::StatusWord(EFault K,bool bSabotage)
{
 if(bSabotage&&K!=EFault::None)return TEXT("SABOTAGE?");
 return K==EFault::NoDrive?TEXT("NO DRIVE"):K==EFault::NoPower?TEXT("NO POWER"):K==EFault::Skewed?TEXT("SKEWED"):TEXT("OK");
}
const TCHAR* S47ArrayWork::PartFor(EFault K){return K==EFault::NoDrive?TEXT("drive_motor"):K==EFault::NoPower?TEXT("fuse"):TEXT("relay");}
S47ArrayWork::EFault S47ArrayWork::BranchFault(const FString& BranchId)
{
 return BranchId==TEXT("east")?EFault::Skewed:BranchId==TEXT("far")?EFault::NoDrive:BranchId==TEXT("west")||BranchId==TEXT("centre")?EFault::NoPower:EFault::None;
}
FString S47ArrayWork::Reading(EFault K)
{
 return K==EFault::NoDrive?TEXT("the drive hums and shudders but does not turn"):K==EFault::NoPower?TEXT("its pilot lamp is dead"):K==EFault::Skewed?TEXT("it hangs skewed, off the array"):FString();
}
FString S47ArrayWork::Inside(EFault K,bool bSabotage)
{
 if(K==EFault::NoDrive)return TEXT("The drive motor is hot to the touch and seized. It needs a reconditioned drive motor.");
 if(K==EFault::NoPower)return bSabotage?TEXT("The feed has been cut through and the ends touched together; the short blew the control fuse black. Twist the cut ends back and fit a control fuse.")
  :TEXT("The control fuse is blown black. It needs a control fuse.");
 if(K==EFault::Skewed)return bSabotage?TEXT("The command relay has been pulled half out of its socket and the contacts are burnt. It needs a drive relay.")
  :TEXT("The command relay's contacts are burnt; the drive stopped half way. It needs a drive relay.");
 return FString();
}
FString S47ArrayWork::TraceWords(int32 Trace)
{
 return Trace==2?TEXT("The hatch has been forced and a cable inside is cut clean through, the ends scorched.")
  :Trace==3?TEXT("The hatch has been forced. In the dust at the foot of the cabinet there are prints that are not boots.")
  :Trace==1?TEXT("The hatch has been prised open; the paint round the latch is scraped bright."):FString();
}
S47ArrayWork::EFault S47ArrayWork::DrawFault(uint32 Seed,int32 Day,int32 Serial)
{
 const double R=ArwRoll(Seed,Day,Serial,0x41524631u);
 return R<.45?EFault::Skewed:R<.8?EFault::NoPower:EFault::NoDrive;
}
S47ArrayWork::EFault S47ArrayWork::DrawSabotage(uint32 Seed,int32 Day,int32 Serial){return ArwRoll(Seed,Day,Serial,0x53414231u)<.5?EFault::Skewed:EFault::NoPower;}
int32 S47ArrayWork::DrawTrace(uint32 Seed,int32 Day,int32 Serial){return 1+FMath::Min(2,int32(ArwRoll(Seed,Day,Serial,0x54524331u)*3.));}

FVector2D S47ArrayWork::SkewOf(const FString& Dish,double Az,double El)
{
 const uint32 H=ArwMix(GetTypeHash(Dish)^0x534b4557u);
 const double Off=(15.+double(H%6u))*((H>>8)&1u?1.:-1.),Sag=15.+double((H>>12)%6u);
 const double A=ArwWrap(Az)+Off;return FVector2D(A>=360?A-360:A<0?A+360:A,FMath::Max(5.,El-Sag));
}
int32 S47ArrayWork::SectorBranch(double Az)
{
 const double A=ArwWrap(Az);
 return A>=315||A<45?2:A<135?1:A<225?3:0;
}
bool S47ArrayWork::InCore(double Az){return FMath::Abs(FMath::FindDeltaAngleDegrees(ArwWrap(Az),CoreAz))<=CoreHalf;}
FString S47ArrayWork::SkyWord(double Az)
{
 static const TCHAR* const Words[]={TEXT("the west"),TEXT("the east"),TEXT("the north"),TEXT("the south")};
 return Words[SectorBranch(Az)];
}
const TArray<FString>& S47ArrayWork::CoreDishes()
{
 static const TArray<FString> Core=[]
 {
  TArray<FString> Out;
  for(int32 N=1;N<=27;++N)
  {
   const FString Id=FString::Printf(TEXT("S-%02d"),N);bool bBranch=false;
   for(const auto& B:FS47ArrayWear::Branches())for(const TCHAR* D:B.Dishes)bBranch|=Id==D;
   if(!bBranch)Out.Add(Id);
  }
  return Out;
 }();
 return Core;
}
FString S47ArrayWork::HeardBy(double Az,uint32 Salt,TFunctionRef<bool(const FString&)> Working)
{
 TArray<FString> Ears;
 const auto& Branches=FS47ArrayWear::Branches();const int32 B=SectorBranch(Az);
 if(Branches.IsValidIndex(B))for(const TCHAR* D:Branches[B].Dishes)if(Working(D))Ears.Add(D);
 if(Ears.IsEmpty()&&InCore(Az))for(const FString& D:CoreDishes())if(Working(D))Ears.Add(D);
 return Ears.IsEmpty()?FString():Ears[int32(ArwMix(Salt^0x48454152u)%uint32(Ears.Num()))];
}
bool S47ArrayWork::Covered(double Az,TFunctionRef<bool(const FString&)> Working){return !HeardBy(Az,0,Working).IsEmpty();}

double S47ArrayWork::SwapSeconds(const FString& Item)
{
 return Item==TEXT("fuse")?6.:Item==TEXT("relay")?7.:Item==TEXT("splice_kit")?14.:Item==TEXT("drive_motor")?20.:5.;
}
double S47ArrayWork::JobSeconds(const TArray<TPair<FString,int32>>& Needs)
{
 double S=OpenSeconds+CloseSeconds+FS47ArrayWear::RepairTurnSeconds;
 for(const auto& N:Needs)S+=SwapSeconds(N.Key)*FMath::Max(0,N.Value);
 return S;
}

void S47ArrayWork::FAlarm::Baseline(const TArray<FString>& Down)
{
 Known=Down;Ringing.RemoveAll([&Down](const FString& D){return !Down.Contains(D);});
}
bool S47ArrayWork::FAlarm::Update(const TArray<FString>& Down,TArray<FString>& Fresh)
{
 Fresh.Reset();
 for(const FString& D:Down)if(!Known.Contains(D)){Fresh.Add(D);Ringing.AddUnique(D);}
 Ringing.RemoveAll([&Down](const FString& D){return !Down.Contains(D);});
 Known=Down;
 return Fresh.Num()>0;
}
S47J::FObj S47ArrayWork::FAlarm::Save() const{auto O=S47J::New();S47J::Set(O,TEXT("ringing"),Ringing);return O;}
void S47ArrayWork::FAlarm::Load(const S47J::FObj& O)
{
 Known.Reset();Ringing.Reset();if(!O)return;
 for(const FString& D:S47J::Strs(O,TEXT("ringing")))if(D.Len()==4&&D.StartsWith(TEXT("S-"))&&Ringing.Num()<27)Ringing.AddUnique(D);
}

TArray<float> S47ArrayWork::Make(const FString& Name,float Hz)
{
 TArray<float> S;if(!(Hz>1000))return S;
 FRandomStream Rng(0x5347u+GetTypeHash(Name));
 const auto Env=[](double T,double A,double Len,double R){return T<0||T>Len?0.:FMath::Min(1.,T/FMath::Max(1e-4,A))*FMath::Min(1.,(Len-T)/FMath::Max(1e-4,R));};
 if(Name==TEXT("arc"))
 {
  // A short at a field cabinet: the crack of the first flash, then a dry crackle of small arcs with the 120 Hz buzz of the feed under it,
  // fluttering and dying away. 1.1 s.
  const int32 N=int32(Hz*1.1);S.SetNumZeroed(N);
  double Hi=0,Was=0;
  const auto Burst=[&](double At,double Len,double Amp)
  {
   const int32 From=int32(At*Hz),Most=int32((Len+.004)*Hz);
   for(int32 I=0;I<Most&&From+I<N;++I){const double T=I/double(Hz);S[From+I]+=float(Rng.FRandRange(-1.f,1.f)*Amp*FMath::Exp(-T/(Len*.3)));}
  };
  Burst(0,.012,1.);Burst(.004,.03,.55);
  double At=.03;
  while(At<.95){const double Fade=1.-At/1.05;Burst(At,Rng.FRandRange(.002f,.011f),Rng.FRandRange(.15f,.7f)*Fade);At+=-FMath::Loge(FMath::Max(1e-9,double(Rng.FRand())))/45.;}
  for(int32 I=0;I<N;++I){const double X=S[I];Hi=.92*(Hi+X-Was);Was=X;S[I]=float(Hi);} // the snap is bright: only the top of it
  for(int32 I=0;I<N;++I)
  {
   const double T=I/double(Hz),Flutter=.6+.4*FMath::Sin(T*37.)*FMath::Sin(T*11.3);
   const double Buzz=FMath::Clamp(FMath::Sin(2*UE_DOUBLE_PI*120*T)*3.,-1.,1.)*.6+FMath::Sin(2*UE_DOUBLE_PI*240*T)*.25;
   S[I]+=float(Buzz*.16*Flutter*Env(T,.01,1.05,.35));
  }
  ArwNormalise(S,.8f);
 }
 else if(Name==TEXT("hum"))
 {
  // A seized drive motor fed and stalled: the clunk of the contactor, the 60 Hz growl rising with the strain, three shudders as the
  // gearbox takes it and gives, then the thermal cut-out lets go. 1.7 s.
  const int32 N=int32(Hz*1.7);S.SetNumZeroed(N);
  for(int32 I=0;I<N;++I)
  {
   const double T=I/double(Hz);
   const double Strain=.75+.25*FMath::Min(1.,T/1.2)+.18*FMath::Sin(2*UE_DOUBLE_PI*7.*T);
   double V=FMath::Sin(2*UE_DOUBLE_PI*60*T)*.5+FMath::Sin(2*UE_DOUBLE_PI*120*T+.3)*.38+FMath::Sin(2*UE_DOUBLE_PI*180*T+.9)*.16+FMath::Sin(2*UE_DOUBLE_PI*300*T)*.05;
   V*=Strain*Env(T-.05,.12,1.55,.22);
   if(T<.09)V+=FMath::Sin(2*UE_DOUBLE_PI*72*T)*FMath::Exp(-T/.025)*.9; // the contactor's clunk
   S[I]=float(V);
  }
  for(const double At:{.42,.83,1.21})
  {
   // a shudder: a dull knock through the frame
   const int32 From=int32(At*Hz);
   for(int32 I=0;I<int32(Hz*.06)&&From+I<N;++I){const double T=I/double(Hz);S[From+I]+=float((FMath::Sin(2*UE_DOUBLE_PI*140*T)*.5+Rng.FRandRange(-.3f,.3f))*FMath::Exp(-T/.012));}
  }
  ArwNormalise(S,.7f);
 }
 else if(Name==TEXT("alarm"))
 {
  // The array PC's alarm, as a 1986 console has it: a high tone and a low one from the terminal's speaker, then a pause. 1.2 s, looped.
  const int32 N=int32(Hz*1.2);S.SetNumZeroed(N);
  const auto Tone=[&](double At,double Len,double F)
  {
   const int32 From=int32(At*Hz),Most=int32(Len*Hz);
   for(int32 I=0;I<Most&&From+I<N;++I)
   {
    const double T=I/double(Hz);double V=0;
    for(int32 K=1;K<=7;K+=2)V+=FMath::Sin(2*UE_DOUBLE_PI*F*K*T)/K; // a band-limited square, as the small speaker passes it
    S[From+I]+=float(V*Env(T,.004,Len,.012));
   }
  };
  Tone(0,.22,880);Tone(.3,.22,660);
  ArwNormalise(S,.6f);
 }
 return S;
}
FString S47ArrayWork::Synth(US47Audio* A,const TCHAR* Name)
{
 const FString Key=FString(TEXT("arw:"))+Name;
 if(!A||!A->Ctx.IsValid()||A->Buf.Contains(Key))return Key;
 const float Hz=A->Ctx->SampleRate;const TArray<float> S=Make(Name,Hz);
 if(S.IsEmpty())return Key;
 TSharedRef<FS47AudioBuffer> B=A->Ctx->CreateBuffer(1,S.Num(),Hz);
 FMemory::Memcpy(B->GetChannelData(0),S.GetData(),S.Num()*sizeof(float));
 A->Buf.Add(Key,B);
 return Key;
}

bool S47ArrayWork::SelfTest(TArray<FString>& Lines)
{
 bool Good=true;auto C=[&](bool Ok,const FString& Text){Lines.Add(FString(Ok?TEXT("PASS "):TEXT("FAIL "))+TEXT("array work: ")+Text);Good&=Ok;};
 // sectors: a quarter of the sky each, consistent with where the branches stand in the field
 {
  int32 Count[4]={0,0,0,0};for(int32 D=0;D<360;++D)++Count[SectorBranch(D)];
  C(Count[0]==90&&Count[1]==90&&Count[2]==90&&Count[3]==90&&SectorBranch(270)==0&&SectorBranch(90)==1&&SectorBranch(0)==2&&SectorBranch(359.6)==2&&SectorBranch(180)==3&&SectorBranch(-90)==0,
   TEXT("each branch hears a quarter of the sky: west 225-315, east 45-135, centre over the north, far the south"));
  C(FS47ArrayWear::Branches()[SectorBranch(270)].Id==FString(TEXT("west"))&&FS47ArrayWear::Branches()[SectorBranch(90)].Id==FString(TEXT("east"))&&FS47ArrayWear::Branches()[SectorBranch(0)].Id==FString(TEXT("centre"))&&FS47ArrayWear::Branches()[SectorBranch(180)].Id==FString(TEXT("far")),
   TEXT("the sector indices are the branches' own (FS47ArrayWear::Branches)"));
  C(InCore(26)&&InCore(11)&&InCore(41)&&!InCore(42)&&!InCore(10)&&!InCore(206)&&CoreDishes().Num()==12&&CoreDishes()[0]==TEXT("S-01")&&CoreDishes().Last()==TEXT("S-12")&&!CoreDishes().Contains(TEXT("S-13")),
   TEXT("the twelve core antennas (S-01 to S-12) hear a narrow cone, 026 give or take 15"));
 }
 {
  // who hears what, on the worn start (core only), with the west mended, and with one west dish down too
  FS47ArrayWear W;W.Start();FString Down;
  auto Work=[&W,&Down](const FString& D){return !W.BranchOfDish(D)&&D!=Down;};
  const FString Core26=HeardBy(26,7,Work),West=HeardBy(270,7,Work);
  C(CoreDishes().Contains(Core26)&&West.IsEmpty()&&!Covered(180,Work)&&!Covered(90,Work)&&!Covered(0,Work),TEXT("on the worn start only the core's cone is heard; the four branch sectors are deaf"));
  W.Restore(TEXT("west"));const FString West2=HeardBy(270,7,Work);
  C(!West2.IsEmpty()&&FS47ArrayWear::Branch(TEXT("west"))->Dishes.ContainsByPredicate([&](const TCHAR* D){return West2==D;})&&HeardBy(270,7,Work)==West2&&!Covered(90,Work),TEXT("a mended branch hears its sector, and the printout names one of its own dishes, the same for the same event: ")+West2);
  Down=TEXT("S-13");bool bNot13=true;for(uint32 S=0;S<40;++S)bNot13&=HeardBy(270,S,Work)!=TEXT("S-13");
  C(bNot13&&Covered(270,Work),TEXT("a dish that is down never hears; its branch still does through the others"));
  auto None=[](const FString&){return false;};C(!Covered(26,None)&&HeardBy(26,1,None).IsEmpty(),TEXT("with nothing working nothing is heard, not even the core's cone"));
 }
 {
  // Tom 20 Nov: a mended branch still measures faster and narrows the bearing exactly as before; the sector rule is on top
  FS47ArrayWear W;W.Start();
  const double RateBefore=FS47ArrayWear::RateForCount(27-W.DownCount()),SpreadBefore=FS47Places::SpreadFor(W.Restored.Num());
  auto Work=[&W](const FString& D){return !W.BranchOfDish(D);};const bool bWestBefore=Covered(270,Work);
  W.Restore(TEXT("west"));
  const double RateAfter=FS47ArrayWear::RateForCount(27-W.DownCount()),SpreadAfter=FS47Places::SpreadFor(W.Restored.Num());
  C(RateAfter>RateBefore+.05&&SpreadAfter<SpreadBefore&&FMath::IsNearlyEqual(SpreadBefore,40.)&&FMath::IsNearlyEqual(SpreadAfter,20.)&&FMath::IsNearlyEqual(RateBefore,.5)&&!bWestBefore&&Covered(270,Work),
   FString::Printf(TEXT("repairing a branch still raises the rate (%.0f%% to %.0f%%) and narrows the bearing (give or take %.0f to %.0f), and opens its sector on top"),100*RateBefore,100*RateAfter,SpreadBefore,SpreadAfter));
 }
 {
  // the faults read at the dish; the PC words; the parts
  C(StatusWord(EFault::None,false)==TEXT("OK")&&StatusWord(EFault::NoDrive,false)==TEXT("NO DRIVE")&&StatusWord(EFault::NoPower,false)==TEXT("NO POWER")&&StatusWord(EFault::Skewed,false)==TEXT("SKEWED")&&StatusWord(EFault::Skewed,true)==TEXT("SABOTAGE?")&&StatusWord(EFault::None,true)==TEXT("OK"),
   TEXT("the PC's words: OK, NO DRIVE, NO POWER, SKEWED, SABOTAGE?"));
  C(FString(PartFor(EFault::NoDrive))==TEXT("drive_motor")&&FString(PartFor(EFault::NoPower))==TEXT("fuse")&&FString(PartFor(EFault::Skewed))==TEXT("relay")&&BranchFault(TEXT("west"))==EFault::NoPower&&BranchFault(TEXT("centre"))==EFault::NoPower&&BranchFault(TEXT("east"))==EFault::Skewed&&BranchFault(TEXT("far"))==EFault::NoDrive&&BranchFault(TEXT("nowhere"))==EFault::None,
   TEXT("each fault has its part, and each branch its fault (west and centre no power, east skewed, far no drive)"));
  bool bWords=true;for(const EFault K:{EFault::NoDrive,EFault::NoPower,EFault::Skewed}){bWords&=!Reading(K).IsEmpty()&&!Reading(K).Contains(TEXT("fuse"))&&!Reading(K).Contains(TEXT("relay"))&&!Reading(K).Contains(TEXT("motor"))&&!Inside(K,false).IsEmpty()&&FaultFrom(FaultId(K))==K;}
  C(bWords&&Inside(EFault::NoPower,false).Contains(TEXT("fuse"))&&Inside(EFault::Skewed,true).Contains(TEXT("relay"))&&Inside(EFault::NoDrive,false).Contains(TEXT("motor"))&&FaultFrom(TEXT("x"))==EFault::None,
   TEXT("outside, a fault reads by what the dish does (no part named); with the hatch open the part is plain"));
  int32 Seen[4]={0,0,0,0},SabSeen[4]={0,0,0,0},Traces[4]={0,0,0,0};
  for(int32 I=0;I<300;++I){++Seen[int32(DrawFault(4747,I/7,I))];++SabSeen[int32(DrawSabotage(4747,I/7,I))];++Traces[DrawTrace(4747,I/7,I)];}
  C(Seen[1]>20&&Seen[2]>40&&Seen[3]>60&&Seen[0]==0&&SabSeen[1]==0&&SabSeen[2]>80&&SabSeen[3]>80&&Traces[1]>50&&Traces[2]>50&&Traces[3]>50&&Traces[0]==0&&DrawFault(9,3,2)==DrawFault(9,3,2),
   TEXT("ordinary faults come in all three kinds, sabotage is a pulled relay or a cut feed, its trace one of three, the same for the same seed"));
 }
 {
  // a skewed dish hangs its own way, well off where it stood and low
  bool bOff=true;TSet<int32> Seen;
  for(int32 N=1;N<=27;++N){const FString D=FString::Printf(TEXT("S-%02d"),N);const FVector2D S=SkewOf(D,100,48);const double Off=FMath::Abs(FMath::FindDeltaAngleDegrees(100,S.X));bOff&=Off>=14.9&&Off<=20.1&&S.Y>=27.9&&S.Y<=33.1&&S==SkewOf(D,100,48);Seen.Add(FMath::RoundToInt32(S.X));}
  C(bOff&&Seen.Num()>=4&&SkewOf(TEXT("S-16"),0,12).Y==5,TEXT("a skewed dish swings 15 to 20 degrees off and sags 15 to 20, each its own way"));
 }
 {
  // the branch repair takes about 30 to 60 s of real steps
  bool bSpan=true;FString Times;
  for(const auto& B:FS47ArrayWear::Branches()){TArray<TPair<FString,int32>> Needs;for(const auto& N:B.Needs)Needs.Add({N.Item,N.Count});const double S=JobSeconds(Needs);bSpan&=S>=30&&S<=60;Times+=FString::Printf(TEXT(" %s %.0f s"),B.Id,S);}
  C(bSpan,TEXT("a branch repair in steps takes 30 to 60 s:")+Times);
 }
 {
  // the alarm: not for the worn start, at once for a new one, quiet when acknowledged, gone when mended, kept over a save
  FS47ArrayWear W;W.Start();TArray<FString> Down;for(int32 N=1;N<=27;++N){const FString D=FString::Printf(TEXT("S-%02d"),N);if(W.BranchOfDish(D))Down.Add(D);}
  FAlarm A;A.Baseline(Down);TArray<FString> Fresh;
  const bool bQuiet=!A.Update(Down,Fresh)&&!A.Live()&&Down.Num()==15;
  Down.Add(TEXT("S-05"));const bool bRing=A.Update(Down,Fresh)&&Fresh==TArray<FString>{TEXT("S-05")}&&A.Live();
  FAlarm Kept;Kept.Load(S47J::Read(S47J::Write(A.Save())));Kept.Baseline(Down);
  const bool bSaved=Kept.Live()&&Kept.Ringing==TArray<FString>{TEXT("S-05")}&&!Kept.Update(Down,Fresh);
  A.Ack();const bool bAck=!A.Live()&&!A.Update(Down,Fresh);
  Down.Remove(TEXT("S-05"));A.Update(Down,Fresh);Down.Add(TEXT("S-05"));const bool bAgain=A.Update(Down,Fresh)&&A.Live();
  FAlarm Old;Old.Load(nullptr);
  C(bQuiet&&bRing&&bSaved&&bAck&&bAgain&&!Old.Live(),TEXT("the alarm: silent for the fifteen worn at the start, rings for a dish that stops, silenced on acknowledge, rings again if it fails again after mending, kept over Save/Continue"));
 }
 {
  // QUICK-REPAIR-20261124: the switch, the work's time, the one line
  IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.loop.QuickRepair"));
  C(Cv&&(Cv->GetInt()!=0)==QuickRepair(),TEXT("QUICK-REPAIR: s47.loop.QuickRepair exists and is what QuickRepair() reads (1 by default; 0 the panels and steps as before)"));
  C(FMath::IsNearlyEqual(QuickSeconds(TEXT("drive_motor"),false),QuickHatchSeconds+20.)&&FMath::IsNearlyEqual(QuickSeconds(TEXT("fuse"),true),QuickHatchSeconds+QuickTwistSeconds+6.)&&QuickSeconds(TEXT("relay"),false)>=QuickHatchSeconds+7.-1e-9
   &&QuickReach>StepReach,TEXT("QUICK-REPAIR: the work at a dish's cabinet is the part's own swap time (drive motor 20 s, fuse 6, relay 7) and the hatch, plus 8 s for a cut feed"));
  const FString Have=QuickFaultLine(TEXT("S-05"),EFault::NoDrive,false,TEXT("reconditioned drive motor"),1),None=QuickFaultLine(TEXT("S-05"),EFault::NoDrive,false,TEXT("reconditioned drive motor"),0),Old=QuickFaultLine(TEXT("S-07"),EFault::None,false,TEXT("drive relay"),2);
  C(Have.StartsWith(TEXT("S-05 / NO DRIVE"))&&Have.Contains(TEXT("drive motor"))&&Have.Contains(TEXT("Next: E at its cabinet"))&&!Have.Contains(TEXT("Diagnose"))&&None.Contains(TEXT("none"))&&None.Contains(TEXT("Next: buy one at Caliche"))
   &&Old.Contains(TEXT("relay"))&&QuickFaultLine(FString(),EFault::NoPower,false,TEXT("fuse"),1).IsEmpty()&&QuickFaultLine(TEXT("S-09"),EFault::Skewed,true,TEXT("drive relay"),1).Contains(TEXT("SABOTAGE?")),
   TEXT("QUICK-REPAIR: the fault's one line says what, where, the part and whether it is in the pouch, and one next step (no trip to the PC first): ")+Have);
  C(QuickWorkLine(TEXT("S-05"),TEXT("lift the seized motor out"),.4).Contains(TEXT("Lift the seized motor out, 40%"))&&QuickWorkLine(TEXT("S-05"),TEXT("x"),1.).Contains(TEXT("99%")),TEXT("QUICK-REPAIR: the work in hand shows its step and its progress"));
  // the short hand job: the presses, what each is, the time between them
  IConsoleVariable* Sv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.loop.RepairSteps"));
  C(Sv&&RepairSteps()==FMath::Clamp(Sv->GetInt(),1,12)&&RepairSteps()>=1&&RepairSteps()<=12,FString::Printf(TEXT("QUICK-REPAIR: s47.loop.RepairSteps exists (4 by default, 1 to 12, 0 reads 1); now %d"),RepairSteps()));
  C(FMath::IsNearlyEqual(HandGateRuns({22,7},4,0),0.)&&FMath::IsNearlyEqual(HandGateRuns({22,7},4,2),11.)&&FMath::IsNearlyEqual(HandGateRuns({22,7},4,4),22.)&&FMath::IsNearlyEqual(HandGateRuns({22,7},4,5),23.75)&&FMath::IsNearlyEqual(HandGateRuns({22,7},4,8),29.)&&FMath::IsNearlyEqual(HandGateRuns({22,7},4,99),29.),
   TEXT("QUICK-REPAIR: over a branch's parts in turn (motor 22 s, relay 7 s, four steps each) the time runs part by part, so the motor is in as its last step's share ends"));
  C(FMath::IsNearlyEqual(HandGate(22,4,1),5.5)&&FMath::IsNearlyEqual(HandGate(22,4,4),22.)&&FMath::IsNearlyEqual(HandGate(22,4,9),22.)&&HandGate(22,4,0)==0&&FMath::IsNearlyEqual(HandGate(22,1,1),22.)&&HandGate(-3,4,2)==0,
   TEXT("QUICK-REPAIR: each press lets its share of the part's swap time run (a quarter of 22 s for each of four); one press lets all of it run"));
  bool bWords=true;
  for(const TCHAR* Part:{TEXT("drive_motor"),TEXT("fuse"),TEXT("relay"),TEXT("splice_kit")})
  {
   TSet<FString> Four;for(int32 I=0;I<4;++I){Four.Add(HandStep(Part,I,4));const FString Snd=PressSound(Part,I,4);bWords&=S47ArrayMini::SoundNames().ContainsByPredicate([&Snd](const TCHAR* X){return Snd==X;});}
   bWords&=Four.Num()==4&&HandStep(Part,0,1)==HandStep(Part,3,4)&&HandStep(Part,11,12)==HandStep(Part,3,4)&&HandStep(Part,0,12)==HandStep(Part,0,4)&&HandStep(Part,0,2)==HandStep(Part,0,4)&&HandStep(Part,1,2)==HandStep(Part,3,4);
  }
  C(bWords&&HandStep(TEXT("drive_motor"),0,4).Contains(TEXT("bolts"))&&HandStep(TEXT("fuse"),1,4).Contains(TEXT("blown"))&&HandStep(TEXT("relay"),3,4).Contains(TEXT("breaker")),
   TEXT("QUICK-REPAIR: four real steps for each part (motor: bolts off, out, seat, bolt and reconnect; fuses: test, pull, push, breaker; relay: breaker off, pull, seat, on; splice: strip, twist, crimp, power), each with its tool; fewer presses keep the first and the last"));
 }
 {
  // ARRAY-SOUND-20261124: the switch, the pedestals' hum by fault and distance, the tools
  IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.array.Sound"));
  C(Cv&&(Cv->GetInt()!=0)==Sound(),TEXT("ARRAY-SOUND: s47.array.Sound exists and is what Sound() reads (1 by default; 0 as before)"));
  double OkNear=1,OkFar=0,Dead=0,Weak=0,On=0,Off=0;bool bAllIn=true;
  for(int32 I=0;I<200;++I)
  {
   const double T=I*.05;
   OkNear=FMath::Min(OkNear,PedestalHum(EFault::None,3,T,7));OkFar=FMath::Max(OkFar,PedestalHum(EFault::None,HumGone,T,7));
   Dead=FMath::Max(Dead,PedestalHum(EFault::NoPower,1,T,7));Weak=FMath::Max(Weak,PedestalHum(EFault::NoDrive,1,T,7));
   const double S=PedestalHum(EFault::Skewed,1,T,7);On+=S>.5?1:0;Off+=S<.1?1:0;
   bAllIn&=PedestalHum(EFault::None,(I%30),T,I)>=0&&PedestalHum(EFault::None,(I%30),T,I)<=1;
  }
  C(OkNear>=.8&&OkFar==0&&PedestalHum(EFault::None,16,0,7)<PedestalHum(EFault::None,5,0,7)&&Dead==0&&Weak>0&&Weak<OkNear&&On>40&&Off>40&&bAllIn&&PedestalHum(EFault::None,-1,0,1)==0,
   FString::Printf(TEXT("ARRAY-SOUND: a working pedestal hums full within %.0f m and is gone at %.0f m; NO POWER dead quiet; NO DRIVE weak; a burnt relay stutters (%.0f on, %.0f off of 200)"),HumFull,HumGone,On,Off));
  bool bTools=true;for(const TCHAR* Part:{TEXT("fuse"),TEXT("relay"),TEXT("drive_motor"),TEXT("splice_kit"),TEXT("")})for(int32 B=0;B<9;++B){const FString N=ToolSound(Part,B);bTools&=S47ArrayMini::SoundNames().ContainsByPredicate([&N](const TCHAR* X){return N==X;});}
  C(MeshWindLevel(.03,3)==0&&MeshWindLevel(.07,3)<.2&&MeshWindLevel(.27,3)>.95&&MeshWindLevel(.27,MeshReach)==0&&MeshWindLevel(.27,12)<MeshWindLevel(.27,5)&&MeshWindLevel(.27,-1)==0,
   TEXT("ARRAY-SOUND3: the mesh's wind is silent in calm air, faint on an ordinary night's breath, full on a windy afternoon close to, gone at 18 m"));
  // ARRAY-SOUND2-20261124: six nearest, their sum held, the walls, a repaired dish's test turn is picked
  {
   IConsoleVariable* Nv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.array.SoundDishes"));IConsoleVariable* Iv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.array.SoundIndoorGain"));
   C(Nv&&Iv&&SoundDishes()==FMath::Clamp(Nv->GetInt(),0,12)&&SoundIndoorGain()>=0&&SoundIndoorGain()<=4,FString::Printf(TEXT("ARRAY-SOUND2: s47.array.SoundDishes (6 by default, 0 to 12; now %d) and s47.array.SoundIndoorGain (1.2; now %.2f) exist"),SoundDishes(),SoundIndoorGain()));
   const auto Sum=[](int32 N){double S=0;for(int32 K=0;K<N;++K)S+=SlewWeight(K,N);return S;};
   bool bBound=true,bFalls=true;for(int32 N=0;N<=12;++N){bBound&=Sum(N)<=SlewSumMost*Sum(2)+1e-9;for(int32 K=1;K<N;++K)bFalls&=SlewWeight(K,N)<=SlewWeight(K-1,N);}
   C(bBound&&bFalls&&SlewWeight(0,6)==1.&&FMath::IsNearlyEqual(SlewWeight(1,6),.8)&&SlewWeight(6,6)==0&&SlewWeight(0,0)==0&&Sum(6)>Sum(2),
    FString::Printf(TEXT("ARRAY-SOUND2: the turning voices fall with rank and never sum past 1.6 times the two nearest (six: %.2f against %.2f; twelve: %.2f)"),Sum(6),Sum(2),Sum(12)));
   C(FMath::IsNearlyEqual(WallCut(0),OpenLp)&&FMath::IsNearlyEqual(WallCut(1),IndoorLp)&&WallCut(1)>=400&&WallCut(1)<=700&&WallGain(0)==1.&&FMath::IsNearlyEqual(WallGain(1),SoundIndoorGain())&&WallCut(.5)<WallCut(0)&&WallCut(.5)>WallCut(1),
    TEXT("ARRAY-SOUND2: from inside a building the turning dishes are low-passed to 550 Hz, at SoundIndoorGain of their outdoor level, eased between"));
   TArray<double> Turning;Turning.Init(-1.,27);Turning[16]=3.;
   const TArray<int32> One=SlewPick(Turning,6,70.);for(int32 I=0;I<27;++I)Turning[I]=10.+I;const TArray<int32> Six=SlewPick(Turning,6,70.),None=SlewPick(Turning,0,70.);Turning[0]=80;
   C(One==TArray<int32>{16}&&Six==TArray<int32>{0,1,2,3,4,5}&&None.IsEmpty()&&SlewPick(Turning,6,70.)[0]==1&&StartDelay(0)==0&&StartDelay(100)>StartDelay(20)&&StartDelay(1e6)<=.6,
    TEXT("ARRAY-SOUND2: a repaired dish turning on its own in its movement test is heard; of the whole array the six nearest within reach; none at 0; the farther from the building, the later it starts"));
  }
  {
   // TURN-ENVELOPE-20261124: a 0.2 s cross step at 60 frames a second is heard for at least a second; steps 1 s apart are one
   // envelope (started once); the short step ends with the clack, a long turn with the THUNK; a 90 degree POINT ARRAY within the cap
   const auto Run=[](const TArray<TPair<bool,double>>& Plan,int32& Starts,int32& Tails,double& Heard,double& Len)
   {
    FTurnEnvelope E;Starts=Tails=0;Heard=Len=0;
    for(const auto& P:Plan)for(double T=0;T<P.Value-1e-9;T+=1./60){const int32 Ev=E.Step(P.Key,1./60,.3);Starts+=Ev==1?1:0;if(Ev==2){++Tails;Len=E.Length();}if(E.Gain()>.05)Heard+=1./60;}
   };
   int32 S1=0,T1=0,S2=0,T2=0;double H1=0,L1=0,H2=0,L2=0;
   Run({{true,.2},{false,4.}},S1,T1,H1,L1);
   Run({{true,.2},{false,1.},{true,.2},{false,4.}},S2,T2,H2,L2);
   const double Slew90=BelievableSlew(90,0,9),T90=SlewSeconds(90,0,Slew90),T5=SlewSeconds(5,0,BelievableSlew(5,0,9)),T180=SlewSeconds(180,30,BelievableSlew(180,30,9));
   C(EnvelopeSeconds(.2)>=2.&&H1>=1.&&S1==1&&T1==1&&S2==1&&T2==1&&L2>L1&&H2>H1&&EndSoundFor(.2,1)==EEndSound::Clack&&EndSoundFor(.7,1)==EEndSound::Clack&&EndSoundFor(1.2,1)==EEndSound::Thunk&&EndSoundFor(5,0)==EEndSound::None
     &&T90>=SlewSeconds(90,0,9)-1e-6&&T90<=FMath::Max(SlewSeconds(90,0,9),SlewCapSeconds)+1e-6&&T5>SlewSeconds(5,0,9)&&T5<=SlewCapSeconds&&T180>=SlewSeconds(180,30,9)-1e-6&&T180<=FMath::Max(SlewSeconds(180,30,9),SlewCapSeconds)+1e-6&&BelievableSlew(0,0,9)==9
     &&BelievableSlew(90,0,9)<=9+1e-9&&BelievableSlew(180,30,9)<=9+1e-9, // REVIEW2-20261124: never quicker than the old 9 deg/s
     FString::Printf(TEXT("TURN-ENVELOPE: a 0.2 s step is heard %.2f s (envelope %.1f s) and ends with the clack, two steps 1 s apart are one envelope (%.1f s), a turn of 1.2 s or more ends with the THUNK; POINT ARRAY 90 deg in %.1f s (was %.1f), 5 deg in %.1f s (was %.2f), lengthened at most to the %.0f s cap, never quicker than before"),
      H1,EnvelopeSeconds(.2),L2,T90,SlewSeconds(90,0,9),T5,SlewSeconds(5,0,9),SlewCapSeconds));
  }
  C(bTools&&FString(ToolSound(TEXT("drive_motor"),0))==TEXT("ratchet")&&FString(ToolSound(TEXT("fuse"),0))==TEXT("tester")&&FString(MeshWind)==TEXT("array_mesh_wind"),TEXT("ARRAY-SOUND: every knock of the work at a box is one of the hand tools' own sounds; the mesh's wind is a named silent placeholder"));
 }
 {
  // the sounds are made and are not silent
  bool bAll=true;FString Said;
  for(const TCHAR* Name:{TEXT("arc"),TEXT("hum"),TEXT("alarm")})
  {
   const TArray<float> S=Make(Name,48000);double Peak=0,Sum=0;for(const float V:S){Peak=FMath::Max(Peak,double(FMath::Abs(V)));Sum+=double(V)*V;}
   const double Rms=S.Num()?FMath::Sqrt(Sum/S.Num()):0;bAll&=S.Num()>24000&&Peak<=.81&&Rms>.02;Said+=FString::Printf(TEXT(" %s %.2f s rms %.2f"),Name,S.Num()/48000.,Rms);
  }
  C(bAll&&Make(TEXT("nothing"),48000).IsEmpty(),TEXT("the arc's crackle, the stalled drive's hum and the alarm are made:")+Said);
 }
 Good&=S47DreadArray::SelfTest(Lines); // DREAD-ARRAY-20261202: the array faces you, the truck pulse (pure)
 return Good;
}

// ARRAY-WORK-20261120 (dev, -S47ExportSounds): the three made sounds as the game plays them, unplaced, at their gains in the world.
void S47SoundExport::ArrayWorkClips(const US47Audio& Live,TArray<FClip>& Out)
{
 {
  FRun R(Live);US47Audio* Au=R.Audio();const FString Key=S47ArrayWork::Synth(Au,TEXT("arc"));
  FS47Sound Big;Big.Gain=1.4f;Au->Sfx(Key,Big);FS47Sound Small;Small.Gain=.75f;Small.When=5.f;Small.Rate=1.05f;Au->Sfx(Key,Small);FS47Sound Again;Again.Gain=.75f;Again.When=10.5f;Again.Rate=.94f;Au->Sfx(Key,Again);R.Go(12.);
  Out.Add({TEXT("array_sabotage_short"),TEXT("ARRAY-WORK: a sabotaged dish's drive cabinet: the failure's crack (0 s, gain 1.4, heard across the field: full within 14 m), then two of the spits while it stays broken (5 s and 10.5 s, gain .75; in the game every 4 to 8 s). Placed at the cabinet, with two seconds of sparks, the blue-white flash and the smoke."),MoveTemp(R.Pcm)});
 }
 {
  FRun R(Live);US47Audio* Au=R.Audio();const FString Key=S47ArrayWork::Synth(Au,TEXT("hum"));
  FS47Sound A;A.Gain=1.1f;Au->Sfx(Key,A);FS47Sound B;B.Gain=1.1f;B.When=3.4f;B.Rate=.97f;Au->Sfx(Key,B);R.Go(5.6);
  Out.Add({TEXT("array_drive_stalled_hum"),TEXT("ARRAY-WORK: NO DRIVE, a seized drive motor grinding (gain 1.1, twice): the contactor's clunk, the 60 Hz growl and three shudders, while the dish shudders plainly where it stands. In the game every 5 to 8 s within 45 m, placed at the dish, full within 10 m."),MoveTemp(R.Pcm)});
 }
 {
  FRun R(Live);US47Audio* Au=R.Audio();const FString Key=S47ArrayWork::Synth(Au,TEXT("alarm"));
  for(int32 I=0;I<4;++I){FS47Sound O;O.Gain=.85f;O.When=float(I*1.25);Au->Sfx(Key,O);}R.Go(5.2);
  Out.Add({TEXT("array_pc_alarm"),TEXT("ARRAY-WORK: the array PC's alarm when a dish stops working: high and low tone every 1.25 s (gain .85), from the left PC, heard through the control building (with the red beacon on the PC flashing) until acknowledged on the PC."),MoveTemp(R.Pcm)});
 }
}
