#include "S47ShadowMan.h"
#include "S47Cryptid.h"
#include "S47NightRhythm.h"
#include "S47Sneak.h"
#include "HAL/IConsoleManager.h"
#include <limits>

// SCEN-SHADOWMAN-20261121: the pure part of scenario I (S47ShadowMan.h). The world's part is S47ShadowManPlay.cpp.
namespace S47ShadowManLocal
{
 TAutoConsoleVariable<int32> CvShadowMan(TEXT("s47.scen.ShadowMan"),1,TEXT("Scenario I, the Shadow Man in the Plaza (ALIEN_SCENARIOS_20261121): 1 on some nights from 22 to 30 (and after the month with s47.alien.Agenda 1, oftener on 31 to 35), from 01:00, the projector running by itself in the empty cinema and a black figure in the front row that moves only when it is not looked at; 0 off (nothing starts, an open one stops)."),ECVF_Default);
 TAutoConsoleVariable<int32> CvSneakPlaza(TEXT("s47.scen.SneakPlaza"),1,TEXT("Sneaking in the Plaza (SNEAK-PLAZA-20261201): 1 with s47.scen.Sneak 1, a player crouched with the lamp off at a creep is noticed later by the Shadow Man: the first step of a look away comes only after about 1.2 s (0.7), he holds his breath once when that holds him and his head does not turn after the player; in the chase a player stood still low and dark is closed on slower (1.6 m/s at least) and caught only nearer, a creeping one as before. 0 as before."),ECVF_Default);
 constexpr uint32 SaltSide=0x53484431u,SaltNight=0x5348444eu,SaltFirst=0x53484446u;
 // The words a record may not have (the brief's list, as S47Cairn's): no kind of being, nothing explained.
 bool Plain(const FString& Text)
 {
  const FString L=Text.ToLower();
  for(const TCHAR* W:{TEXT("taken"),TEXT("47"),TEXT("alien"),TEXT("shadow man"),TEXT("creature"),TEXT("ufo"),TEXT("visitor"),TEXT("abduct"),TEXT("monster"),TEXT("ghost")})if(L.Contains(W))return false;
  return true;
 }
}

bool FS47ShadowMan::Enabled(){return S47ShadowManLocal::CvShadowMan.GetValueOnGameThread()!=0;}
bool FS47ShadowMan::SneakOn(){return S47ShadowManLocal::CvSneakPlaza.GetValueOnGameThread()!=0;}
double FS47ShadowMan::CaughtFor(double Share){return S47Sneak::ScenNearM(CaughtM,Share);}

FString FS47ShadowMan::PlaceFor(int32 Seed){(void)Seed;return TEXT("cinema");}
bool FS47ShadowMan::HisNight(int32 Seed,int32 Night)
{
 if(!NightOpen(Night))return false;
 // CRYPTID-QUIET-20261203 (s47.cryptid.Arc): nights 22 to 27 by his draw, 29 always (standing only), not 28 nor 30
 if(bool bArcHis=false;S47Cryptid::ShadowArcNight(Night,bArcHis))return bArcHis;
 const int32 First=FirstNight+FMath::Min(2,int32(FS47NightRhythm::Roll(Seed,1,S47ShadowManLocal::SaltFirst)*3.f));
 return Night==First||FS47NightRhythm::Roll(Seed,Night,S47ShadowManLocal::SaltNight)<S47AlienAgenda::CryptidShare(NightShare,Night); // (AGENDA2-20261124: raised in the gap)
}
FVector2D FS47ShadowMan::StepAt(int32 Seed,int32 Step)
{
 const int32 K=FMath::Clamp(Step,0,MostSteps);
 const double Side=FS47NightRhythm::Roll(Seed,1,S47ShadowManLocal::SaltSide)<.5f?-1.:1.;
 // The lane in front of the front row, 2 m off the screen, then a row nearer each step (the rows are .9 apart), drawn in to the aisle.
 return FVector2D(-18.6+.9*K,Side*1.3*(1.-double(K)/double(MostSteps)));
}
FVector2D FS47ShadowMan::CreakAt(int32 Index)
{
 // Row F, the front row (x -17.65), along its length: a seat each, from the south block across the aisle to the north.
 const int32 I=FMath::Clamp(Index,0,CreakSeats-1);
 return FVector2D(-17.75,-4.4+1.76*I);
}

const TCHAR* FS47ShadowMan::PhaseName(EPhase InP)
{
 switch(InP){case EPhase::Off:return TEXT("off");case EPhase::Waiting:return TEXT("waiting");case EPhase::Omen:return TEXT("omen");case EPhase::Standing:return TEXT("standing");
  case EPhase::Watched:return TEXT("watched");case EPhase::Chase:return TEXT("chase");case EPhase::Back:return TEXT("back");case EPhase::Done:return TEXT("done");}
 return TEXT("off");
}
const TCHAR* FS47ShadowMan::GoneName(EGone G)
{
 switch(G){case EGone::None:return TEXT("none");case EGone::Light:return TEXT("the lamp");case EGone::Escaped:return TEXT("out of the door");case EGone::Caught:return TEXT("caught up");
  case EGone::Lost:return TEXT("time lost");case EGone::BackedOut:return TEXT("backed out");case EGone::Held:return TEXT("held, nobody taken");case EGone::Ground:return TEXT("the ground taken by something else");
  case EGone::Left:return TEXT("left alone");case EGone::Hidden:return TEXT("lost the player hidden in the rows");}
 return TEXT("none");
}

void FS47ShadowMan::Down(FOut& O,EGone Why)
{
 if(!bUp)return;
 bUp=false;O.Gone=Why;UpFor=UnseenFor=WatchFor=RunFor=LitFor=ChaseFor=BackLeft=AwayFor=BackFor=0;bEntered=false;
 // The visit is over for the night, bar when the ground was taken from it or the player went off and left it.
 if(Why!=EGone::Ground&&Why!=EGone::Left)DoneN=StepNight;
 P=DoneN==StepNight&&StepNight>0?EPhase::Done:EPhase::Omen;
}

FS47ShadowMan::FOut FS47ShadowMan::Step(double Dt,const FIn& InGiven)
{
 // CRYPTID-QUIET-20261203 (s47.cryptid.Arc): night 29 he only stands, from 03:00: no chase, no lost time (the Plaza is the one place
 // the crew will not come that night, and he is in it). The forced test night as before.
 FIn InArc=InGiven;
 if(!InArc.bForced&&S47Cryptid::ShadowStandOnly(InArc.Night)){InArc.bDangerOk=false;InArc.bTakeOk=false;if(InArc.Hour<S47Cryptid::StandFromHour)InArc.Hour=0;}
 const FIn& In=InArc;
 FOut O;
 if(In.Night!=StepNight)
 {
  // A new night: what was once a night may come again (the file of what was seen carries on).
  StepNight=In.Night;bUp=false;P=EPhase::Waiting;StepIdx=0;CreakNext=0;MovesTonight=0;OmenFor=UpFor=UnseenFor=WatchFor=RunFor=LitFor=ChaseFor=BackLeft=AwayFor=BackFor=0;
  NextMarquee=MarqueeFrom;bEntered=bSeenVisit=false;StepAfter=LookAwaySeconds;
  SeenK=1;LagFor=0;SinceStep=1e9;bHushed=false;bCreep=bPacedStep=true;bFaceSet=false;HideFor=0;LastMade=FVector2D(1e9,1e9);bHidAway=false;
 }
 const double Dtc=FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.5):0.;
 const bool bHis=Enabled()&&In.bLive&&(In.bForced?NightOpen(In.Night):HisNight(In.Seed,In.Night));
 if(!bHis||!HourOpen(In.Hour))
 {
  Down(O,EGone::Ground);
  P=!Enabled()||!In.bLive||!NightOpen(In.Night)?EPhase::Off:EPhase::Waiting;OmenFor=0;
  return O;
 }
 if(DoneN==In.Night){Down(O,EGone::Ground);P=EPhase::Done;return O;}
 if(!In.bPlace){Down(O,EGone::Left);P=EPhase::Waiting;OmenFor=0;return O;}
 if(P==EPhase::Off||P==EPhase::Waiting||P==EPhase::Done)
 {
  P=EPhase::Waiting;
  if(In.PlaceM<OmenM&&In.bGroundFree){P=EPhase::Omen;OmenFor=0;CreakNext=0;NextMarquee=MarqueeFrom;}
  else return O;
 }
 // The forewarning runs while the player is near the Plaza (a little further off is the same: no flicker at the edge).
 if(!bUp&&In.PlaceM>OmenM*1.5){P=EPhase::Waiting;OmenFor=0;return O;}
 if(Dtc<=0){O.bProjector=true;return O;}
 O.bProjector=true;
 OmenFor+=Dtc;
 if(CreakNext<CreakSeats&&OmenFor>=CreakFrom+CreakEvery*CreakNext)O.Creak=CreakNext++;
 if(!bUp&&OmenFor>=NextMarquee){O.bMarquee=true;NextMarquee=OmenFor+MarqueeEvery;}
 if(!bUp)
 {
  // He is put up unseen: with the player in the hall or at its back door, and the beam flickering out and back over it.
  if(OmenFor>=OmenSeconds&&In.bNearHall&&In.bGroundFree)
  {
   bUp=true;P=EPhase::Standing;At=StepAt(In.Seed,StepIdx);UpFor=UnseenFor=WatchFor=RunFor=LitFor=ChaseFor=AwayFor=0;StepAfter=LookAwaySeconds;
   bObservedWas=false;bRagged=bBreathed=bSeenVisit=bEntered=false;PlayerWas=In.Player;Speed=AwayMps=0;
   SeenK=1;LagFor=0;SinceStep=1e9;bHushed=false;bCreep=bPacedStep=true;bFaceSet=false;HideFor=0;LastMade=FVector2D(1e9,1e9);bHidAway=false;
   O.bAppear=O.bCut=true;
  }
  return O;
 }
 // ---- he stands ----
 UpFor+=Dtc;
 if(!In.bGroundFree){Down(O,EGone::Ground);return O;}
 if(In.bInHall)bEntered=true;
 const double Dist=(At-In.Player).Size();
 // The player's own walk: how fast, and how fast away from him (the radial part: his own steps do not count as the player's).
 if(PlayerWas.X<1e8&&In.Player.X<1e8)
 {
  const FVector2D Mv=In.Player-PlayerWas,Out=(In.Player-At).GetSafeNormal();const double K=FMath::Min(1.,Dtc*4.);
  Speed+=(Mv.Size()/Dtc-Speed)*K;AwayMps+=(FVector2D::DotProduct(Mv,Out)/Dtc-AwayMps)*K;
 }
 PlayerWas=In.Player;
 // SNEAK-PLAZA-20261201 (s47.scen.SneakPlaza, the shared S47Sneak::ScenSeen): how plainly he makes the player out, by his own measure of
 // their walk. Plainly (1): his face is on the player, as before; low and dark, it comes round slowly from where he last placed them.
 // The creep with hysteresis, so that a walk at the edge does not flip it every frame.
 if(bCreep&&Speed>CreepOutMps)bCreep=false;else if(!bCreep&&Speed<CreepInMps)bCreep=true;
 SeenK=S47Sneak::ScenSeen(In.Lowness,In.bLampOn,bCreep?0.:S47Sneak::ScenCreepMps*2.,In.bSneakRule);
 SinceStep+=Dtc;
 if(In.Player.X<1e8&&(In.Player-At).SizeSquared()>1e-6)
 {
  const FVector2D ToP=In.Player-At;const double Want=FMath::Atan2(ToP.Y,ToP.X);
  if(!bFaceSet){FaceRad=Want;bFaceSet=true;}
  else if(SeenK>=1.||P==EPhase::Chase)
  {
   const double Turn=FMath::FindDeltaAngleRadians(FaceRad,Want),Most=FaceTurnRad*Dtc;
   FaceRad=FMath::UnwindRadians(FaceRad+FMath::Clamp(Turn,-Most,Most));
  }
 }
 const bool bOut=bEntered&&!In.bInHall&&In.Player.X>HallBackX+OutM;
 const bool bObs=In.bObserved;
 if(bObs&&!bSeenVisit){bSeenVisit=true;++SeenCount;O.bSeenNow=true;}
 // The player went off from the hall and left him alone for a good while: he goes (not counted: he is there again when they come back).
 if(!In.bNearHall&&!In.bInHall){AwayFor+=Dtc;if(AwayFor>45){Down(O,EGone::Left);return O;}}
 else AwayFor=0;

 if(P==EPhase::Chase)
 {
  ChaseFor+=Dtc;
  if(bOut){Down(O,EGone::Escaped);return O;}
  if(In.bLit)LitFor+=Dtc;else LitFor=FMath::Max(0.,LitFor-Dtc);
  if(LitFor>=LightSeconds){P=EPhase::Back;BackLeft=BackM;O.bBack=true;LightN=In.Night;return O;}
  // SNEAK-STAGED-20261202: low and dark among the rows the player is hidden: he goes on to where he last made them out; hidden long
  // enough with him not on top of them, he has lost them (looked at or not: he does not move while looked at either way)
  const bool bHidden=In.bHideRule&&SeenK<1.&&In.bInHall;
  if(bHidden)HideFor+=Dtc;else{HideFor=0;LastMade=In.Player;}
  if(bHidden&&HideFor>=HideSeconds&&(At-In.Player).Size()>=HideKeepM)
  {
   O.bLostTrack=true;bHidAway=true;P=EPhase::Back;BackLeft=BackM;bObservedWas=bObs;return O;
  }
  if(!bObs)
  {
   const FVector2D Goal=bHidden&&LastMade.X<1e8?LastMade:In.Player;
   const FVector2D Dir=(Goal-At).Size()>.3?(Goal-At).GetSafeNormal():FVector2D::ZeroVector;
   // SNEAK-PLAZA-20261201: slower only on a body stood still, low and dark (never under ChaseLowMps); moving: as before
   const bool bStillLow=(Speed<StillMps||bHidden)&&SeenK<1.; // (SNEAK-STAGED-20261202: and a hidden one, still or creeping: unsure, he slows)
   At+=Dir*(bStillLow?FMath::Max(ChaseLowMps,ChaseMps*S47Sneak::ScenNoticeDt(1.,SeenK)):ChaseMps)*Dtc;
   // He does not go through a door: the hall's back wall is his end of it.
   At.X=FMath::Min(At.X,HallBackX-.45);At.Y=FMath::Clamp(At.Y,-HallY+.3,HallY-.3);
  }
  bObservedWas=bObs;
  if((At-In.Player).Size()<CaughtFor(Speed<StillMps||bHidden?SeenK:1.)){O.bCaught=true;Down(O,EGone::Caught);return O;}
  if(ChaseFor>ChaseMax){Down(O,EGone::Held);return O;}
  return O;
 }
 if(P==EPhase::Back)
 {
  // Away from the lamp, back toward the screen and then along its wall, out of its white and into the dark at the hall's side.
  BackFor+=Dtc;
  FVector2D Dir=(At-In.Player).GetSafeNormal();
  if(At.X<=ScreenX+.95)Dir=FVector2D(0,At.Y>=0?1:-1);
  const FVector2D Was=At;
  At+=Dir*BackMps*Dtc;At.X=FMath::Max(At.X,ScreenX+.9);At.Y=FMath::Clamp(At.Y,-HallY+.5,HallY-.5);
  BackLeft-=(At-Was).Size();
  if(BackLeft<=0||BackFor>BackMax)Down(O,bHidAway?EGone::Hidden:EGone::Light);
  return O;
 }
 // Standing or Watched.
 if(bOut){Down(O,EGone::BackedOut);return O;}
 if(bObs)
 {
  if(!bObservedWas){StepAfter=LookAwaySeconds;bHushed=false;bPacedStep=true;} // a new look: the next look away may bring him a row nearer
  LagFor=0;
  if(P==EPhase::Standing)P=EPhase::Watched;
  UnseenFor=0;RunFor=0;
  if(In.bLit)LitFor+=Dtc;else LitFor=FMath::Max(0.,LitFor-Dtc);
  if(LitFor>=LightSeconds){P=EPhase::Back;BackLeft=BackM;O.bBack=true;LightN=In.Night;bObservedWas=bObs;return O;}
  // Stood still with the eyes on him: the time goes. Backing out (moving, away from him) keeps nothing running.
  if(Speed<StillMps)WatchFor+=Dtc;else WatchFor=FMath::Max(0.,WatchFor-Dtc*2.);
  if(WatchFor>=WatchSeconds*.45&&!bRagged){bRagged=true;O.bRagged=true;}
  if(WatchFor>=WatchSeconds-2.&&!bBreathed){bBreathed=true;O.bBreath=true;}
  if(WatchFor>=WatchSeconds)
  {
   if(In.bDangerOk&&In.bTakeOk){O.bTake=true;LostN=In.Night;Down(O,EGone::Lost);}
   else Down(O,EGone::Held); // not tonight: the beam comes back and the front row is empty
   return O;
  }
 }
 else
 {
  if(P==EPhase::Watched)P=EPhase::Standing;
  // SNEAK-PLAZA-20261201: unseen time counts at the share he makes the player out (low and dark: later); LagFor is what it held back
  const double Counted=bPacedStep?S47Sneak::ScenNoticeDt(Dtc,SeenK):Dtc; // (only the first step of a look away: the later 6 s are real)
  UnseenFor+=Counted;LagFor+=Dtc-Counted;WatchFor=FMath::Max(0.,WatchFor-Dtc*2.);LitFor=0;
  // Away from him faster than a walk, with the back to him: the chase.
  if(AwayMps>RunMps&&Dist<18.&&Speed>RunMps)RunFor+=Dtc;else RunFor=FMath::Max(0.,RunFor-Dtc);
  if(RunFor>=RunSeconds&&In.bDangerOk)
  {
   P=EPhase::Chase;ChaseFor=0;RunFor=0;LitFor=0;O.bChase=true;ChaseN=In.Night;bObservedWas=bObs;
   return O;
  }
  // SNEAK-PLAZA-20261201: a standing player's clock would have brought him by now, and the low, dark one's has not: he holds, once.
  // (never within HushGap of a step: the last one, or the paced one still to come at this pace)
  const double Pace=Dtc>0.?Counted/Dtc:1.,StepIn=Pace>0.?(StepAfter-UnseenFor)/Pace:1e9;
  if(!bHushed&&bPacedStep&&LagFor>0.&&UnseenFor<StepAfter&&UnseenFor+LagFor>=StepAfter&&SinceStep>=HushGap&&StepIn>=HushGap
   &&StepIdx<MostSteps&&(StepAt(In.Seed,StepIdx+1)-In.Player).Size()>=MinM)
  {bHushed=true;O.bHush=true;}
  // A look away is a step: one row nearer (never nearer than MinM), then again after a longer while unseen.
  if(UnseenFor>=StepAfter)
  {
   StepAfter=UnseenFor+6.;bPacedStep=false;LagFor=0; // (SNEAK-PLAZA: the later steps in real time; a step blocked by MinM leaves no lag either)
   if(StepIdx<MostSteps)
   {
    const FVector2D Next=StepAt(In.Seed,StepIdx+1);
    if((Next-In.Player).Size()>=MinM){++StepIdx;At=Next;++MovesTonight;O.bStep=true;NearN=In.Night;SinceStep=0;if(In.Player.X<1e8){const FVector2D ToP=In.Player-At;FaceRad=FMath::Atan2(ToP.Y,ToP.X);bFaceSet=true;}} // (a step, unseen: he has placed them again)
   }
  }
 }
 bObservedWas=bObs;
 return O;
}

S47J::FObj FS47ShadowMan::Save() const
{
 auto O=S47J::New();
 if(SeenCount>0)S47J::Set(O,TEXT("seen"),SeenCount);
 if(DoneN>0)S47J::Set(O,TEXT("done"),DoneN);
 if(LostN>0)S47J::Set(O,TEXT("lost"),LostN);
 if(ChaseN>0)S47J::Set(O,TEXT("chase"),ChaseN);
 if(LightN>0)S47J::Set(O,TEXT("light"),LightN);
 if(NearN>0)S47J::Set(O,TEXT("near"),NearN);
 return O;
}
void FS47ShadowMan::Load(const S47J::FObj& O)
{
 Reset();
 if(!O.IsValid())return;
 SeenCount=FMath::Clamp(S47J::Int(O,TEXT("seen")),0,1000);DoneN=FMath::Clamp(S47J::Int(O,TEXT("done")),0,1000);
 LostN=FMath::Clamp(S47J::Int(O,TEXT("lost")),0,1000);ChaseN=FMath::Clamp(S47J::Int(O,TEXT("chase")),0,1000);
 LightN=FMath::Clamp(S47J::Int(O,TEXT("light")),0,1000);NearN=FMath::Clamp(S47J::Int(O,TEXT("near")),0,1000);
}

FString FS47ShadowMan::SeenRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s the Plaza's projector was running with the house shut and nobody in it. Somebody was standing in the front row, black against the screen. They did not move while I looked."),*Clock);
}
FString FS47ShadowMan::NearRecord(const FString& Clock,int32 Steps)
{
 return FString::Printf(TEXT("At %s I looked away from the front row and back. They were %s nearer. I did not see them move, and I did not look away on purpose again."),*Clock,Steps>2?TEXT("two rows"):TEXT("a row"));
}
FString FS47ShadowMan::LostRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s I stood in the Plaza's hall and kept my eyes on the front row. The picture went black. When it came back, the hall was empty and my watch was wrong."),*Clock);
}
FString FS47ShadowMan::ChaseRecord(const FString& Clock,bool bCaught)
{
 return FString::Printf(TEXT("At %s I ran from the front row in the Plaza's hall. Every time I looked back they were nearer. %s"),*Clock,bCaught?TEXT("The lights went out at the doors. Something breathed at my shoulder, once. When they came back the hall was empty."):TEXT("They stopped at the door. They did not follow me out."));
}
FString FS47ShadowMan::HiddenRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s I ran from the front row in the Plaza's hall and got down between the seats with the lamp off. Whatever it was came on to where I had been, stood there, and went back into the dark by the screen."),*Clock);
}
FString FS47ShadowMan::LightRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s I put the lamp on the front row in the Plaza's hall. They went back into the dark below the screen, a row at a time, without turning round."),*Clock);
}
FString FS47ShadowMan::TipLine()
{
 return TEXT("The man who runs the projector at the Plaza says he found somebody sitting in row F after the last show. House lights up, no ticket sold for it. He says it did not get up when he called. He does not go in there after dark any more.");
}
FString FS47ShadowMan::TipJournal()
{
 return TEXT("The Plaza's projectionist saw somebody in row F after the last show. He will not go back in after dark.");
}

bool FS47ShadowMan::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s shadow man: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 using namespace S47ShadowManLocal;
 // Gating: his nights only within 22 to 30, about NightShare of them, always one of 22 to 24; from 01:00 to 05:30; never before night 22.
 // (AGENDA2-20261124: as before with s47.alien.Agenda 0; the gap after the month is the next check's)
 {
  const S47AlienAgenda::FTestHold Off(0);
  bool bWindow=true,bEarly=true;int32 His=0,Open=0;
  for(int32 Seed=1;Seed<=200;++Seed)
  {
   bool bOneEarly=false;
   for(int32 N=1;N<=34;++N){const bool H=HisNight(Seed,N);bWindow&=!H||(N>=22&&N<=30);if(N>=22&&N<=30){++Open;His+=H;}if(N>=22&&N<=24)bOneEarly|=H;}
   bEarly&=bOneEarly;
  }
  const float Share=float(His)/Open;
  bool bHours=true;for(double H=17;H<32;H+=.05)bHours&=HourOpen(H)==(H>=25.&&H<29.5);
  Check(bWindow&&bEarly&&bHours&&Share>.4f&&Share<.7f,FString::Printf(TEXT("his nights only from 22 to 30 (%.0f%% of them), one of 22 to 24 always; from 01:00 to 05:30; none in nights 1 to 21"),Share*100));
 }
 // AGENDA2-20261124: after the month the Plaza is open again, every night; his nights oftener while the others are away (31-35), at
 // his own share from 36; never with s47.alien.Agenda 0.
 {
  int32 Gap=0,GapOpen=0,Late=0,LateOpen=0;bool bAfter=true,bOff=true;
  {const S47AlienAgenda::FTestHold On(1,1);
   for(int32 Seed=1;Seed<=200;++Seed)for(int32 N=31;N<=50;++N){const bool H=HisNight(Seed,N);bAfter&=NightOpen(N);if(N<=35){++GapOpen;Gap+=H;}else{++LateOpen;Late+=H;}}}
  {const S47AlienAgenda::FTestHold Off(0);for(int32 Seed=1;Seed<=50;++Seed)for(int32 N=31;N<=40;++N)bOff&=!HisNight(Seed,N)&&!NightOpen(N);}
  const float GapShare=float(Gap)/float(FMath::Max(1,GapOpen)),LateShare=float(Late)/float(FMath::Max(1,LateOpen));
  Check(bAfter&&bOff&&GapShare>LateShare+.05f&&GapShare<.9f&&LateShare>.35f&&LateShare<.65f,FString::Printf(TEXT("after the month: the Plaza open again, %.0f%% of nights 31 to 35 his while the others are away, %.0f%% from 36; none after 30 with s47.alien.Agenda 0"),GapShare*100,LateShare*100));
 }
 // Where he stands: nearer each step, inside the hall, 8 to 10 m from the hall's back door the first time, never behind the screen.
 {
  bool bNear=true,bIn=true,bSides=false,bSame=true;
  for(int32 Seed=1;Seed<=60;++Seed)
  {
   double Last=1e9;
   for(int32 K=0;K<=MostSteps;++K){const FVector2D A=StepAt(Seed,K);const double D=(A-FVector2D(-10.,0.)).Size();bNear&=D<Last;Last=D;bIn&=InHall(A)&&A.X>ScreenX+1.;bSame&=A==StepAt(Seed,K);}
   bSides|=StepAt(Seed,0).Y<0;
  }
  const double First=(StepAt(7,0)-FVector2D(-10.,0.)).Size();
  Check(bNear&&bIn&&bSides&&bSame&&First>8.&&First<10.,FString::Printf(TEXT("each step is nearer, all in the hall, a side by the seed: %.1f m from the back door the first time"),First));
  Check(InHall(FVector2D(-15,0))&&!InHall(FVector2D(-9,0))&&!InHall(FVector2D(-15,8)),TEXT("the hall is the contract's rect (x -20.9 to -10.1, y within 7.4)"));
 }
 const auto Base=[](int32 Night)
 {
  FIn I;I.Seed=7;I.Night=Night;I.Hour=25.5;I.bLive=true;I.bForced=true;I.bPlace=true;I.PlaceM=40;I.Player=FVector2D(-10.4,0);I.bInHall=true;I.bNearHall=true;I.bGroundFree=true;I.bDangerOk=true;I.bTakeOk=true;
  return I;
 };
 // The forewarning: the projector from the first second near the Plaza, a row of seats creaking in order, the marquee stuttering early;
 // he is not up before OmenSeconds and then appears once with the cut.
 {
  FS47ShadowMan S;FIn I=Base(23);int32 Prev=-1;bool bOrder=true,bProj=true,bMarq=false,bEarlyUp=false,bAppear=false,bCut=false;double T=0;int32 Creaks=0;
  while(T<14)
  {
   const FOut O=S.Step(.1,I);T+=.1;bProj&=O.bProjector;
   if(O.Creak>=0){bOrder&=O.Creak==Prev+1;Prev=O.Creak;++Creaks;}
   if(O.bMarquee&&T<4)bMarq=true;
   if(S.Up()&&T<OmenSeconds-.2)bEarlyUp=true;
   if(O.bAppear){bAppear=true;bCut=O.bCut;}
  }
  Check(bProj&&Creaks==CreakSeats&&bOrder&&bMarq&&!bEarlyUp&&bAppear&&bCut&&S.Up()&&S.Phase()==EPhase::Standing,TEXT("the forewarning: the projector on by itself, six seats creak in a row, the marquee stutters, and after nine seconds he is up with the beam cut"));
  FS47ShadowMan Far;FIn Fr=Base(23);Fr.PlaceM=900;const FOut Q=Far.Step(.1,Fr);
  Check(!Q.bProjector&&Far.Phase()==EPhase::Waiting&&!Far.Up(),TEXT("far from the Plaza nothing runs"));
  FS47ShadowMan Early;FIn E=Base(21);E.bForced=false;const FOut Z=Early.Step(.1,E);
  Check(!Z.bProjector&&Early.Phase()==EPhase::Off,TEXT("before night 22 it is off, whatever else holds"));
  FS47ShadowMan Day;FIn Dd=Base(23);Dd.Hour=22.;const FOut Z2=Day.Step(.1,Dd);
  Check(!Z2.bProjector&&Day.Phase()==EPhase::Waiting,TEXT("before 01:00 it waits"));
 }
 // Observed he is still; a look away is a step; never nearer than MinM; the first look is recorded once.
 {
  FS47ShadowMan S;FIn I=Base(23);double T=0;
  while(T<10&&!S.Up()){S.Step(.1,I);T+=.1;}
  const FVector2D Start=S.Pos();int32 SeenNow=0;bool bFrozen=true;
  I.bObserved=true;
  for(int32 K=0;K<60;++K){const FOut O=S.Step(.1,I);SeenNow+=O.bSeenNow;bFrozen&=!O.bStep&&S.Pos()==Start;}
  Check(bFrozen&&SeenNow==1&&S.Phase()==EPhase::Watched&&S.Seen()==1,TEXT("looked at he does not move (the view's edge, the finder and zoom are the one view), and is seen once"));
  // (a short look keeps him from being "watched" long enough for time to go; the player moves a little)
  I.bObserved=false;int32 Steps=0;
  for(int32 K=0;K<5;++K){const FOut O=S.Step(.1,I);Steps+=O.bStep;}
  Check(Steps==0,TEXT("a glance away shorter than 0.7 s brings nothing"));
  for(int32 K=0;K<4;++K){const FOut O=S.Step(.1,I);Steps+=O.bStep;}
  Check(Steps==1&&S.StepNow()==1&&(S.Pos()-FVector2D(-10.4,0)).Size()<(Start-FVector2D(-10.4,0)).Size(),TEXT("looked away from for 0.7 s he is one step nearer, once"));
  // Look, look away, again and again: nearer each time, and never within MinM of the player at the back door.
  double MinSeen=1e9;bool bEach=true;
  for(int32 Round=0;Round<14;++Round)
  {
   I.bObserved=true;for(int32 K=0;K<5;++K)S.Step(.1,I);
   I.bObserved=false;const int32 Before=S.StepNow();for(int32 K=0;K<9;++K)S.Step(.1,I);
   bEach&=S.StepNow()>=Before;MinSeen=FMath::Min(MinSeen,(S.Pos()-I.Player).Size());
  }
  Check(bEach&&MinSeen>=MinM-.01&&S.StepNow()>=4,FString::Printf(TEXT("each look away brings him nearer and the nearest is %.1f m: never within %.1f m, never a touch"),MinSeen,MinM));
 }
 // SNEAK-PLAZA-20261201 (s47.scen.SneakPlaza, the shared S47Sneak::ScenSeen): crouched with the lamp off and still, a look away brings
 // him a row nearer later (about 1.2 s, not 0.7), and he holds his breath once where a standing player's step would have come; lit,
 // standing, or the rule off: the same frame, the same place, no breath.
 {
  struct FLook{int32 First=-1,Hushes=0,HushAt=-1;FVector2D Pos=FVector2D::ZeroVector;};
  const auto LookAway=[&Base](double Low,bool bLamp,bool bRule)
  {
   FLook R;FS47ShadowMan S;FIn I=Base(23);I.Lowness=Low;I.bLampOn=bLamp;I.bSneakRule=bRule;double T=0;
   while(T<10&&!S.Up()){S.Step(.1,I);T+=.1;}
   I.bObserved=true;for(int32 K=0;K<5;++K)S.Step(.1,I);
   I.bObserved=false;
   for(int32 K=0;K<40;++K){const FOut O=S.Step(.1,I);if(O.bStep&&R.First<0)R.First=K;if(O.bHush){++R.Hushes;R.HushAt=K;}}
   R.Pos=S.Pos();return R;
  };
  const FLook Tall=LookAway(0,false,true),Low=LookAway(1,false,true),Off=LookAway(1,false,false),Lamp=LookAway(1,true,true);
  Check(Tall.First>=6&&Tall.First<=8&&Low.First>=Tall.First+3&&Low.First<=14&&Low.Hushes==1&&Low.HushAt>=Tall.First-1&&Low.HushAt<Low.First
   &&Tall.Hushes==0&&Off.Hushes==0&&Lamp.Hushes==0&&Off.First==Tall.First&&Lamp.First==Tall.First&&Off.Pos==Tall.Pos&&Lamp.Pos==Tall.Pos,
   FString::Printf(TEXT("SNEAK-PLAZA: looked away from, he is a row nearer after %.1f s standing and %.1f s crouched with the lamp off (one held breath at %.1f s first); lit or s47.scen.SneakPlaza 0: %.1f s, as before"),
    (Tall.First+1)*.1,(Low.First+1)*.1,(Low.HushAt+1)*.1,(Off.First+1)*.1));
 }
 // ... and his head: low and dark at a creep, it does not turn after the player (a still head that misses them; he is still up, unmoved);
 // standing or the rule off it stays on them. Stood up again, it comes round at FaceTurnRad, not at once.
 {
  struct FMiss{double Off=0,Back=0;bool bUpStill=false;};
  const auto Miss=[&Base](double Low,bool bRule)
  {
   FMiss R;FS47ShadowMan S;FIn I=Base(23);I.Lowness=Low;I.bSneakRule=bRule;double T=0;
   while(T<10&&!S.Up()){S.Step(.1,I);T+=.1;}
   I.bObserved=true;const FVector2D P0=S.Pos();
   const auto OffBy=[&S,&I]{const FVector2D ToP=(I.Player-S.Pos()).GetSafeNormal();return FMath::Acos(FMath::Clamp(FVector2D::DotProduct(ToP,S.Facing()),-1.,1.));};
   for(int32 K=0;K<40;++K){I.Player.Y+=.08;S.Step(.1,I);} // a creep across, 0.8 m/s, 3.2 m, his eyes on them
   R.Off=OffBy();R.bUpStill=S.Up()&&S.Pos()==P0&&S.Phase()==EPhase::Watched;
   I.Lowness=0;S.Step(.05,I);R.Back=OffBy();                // stood up: one short frame later, part of the way round
   return R;
  };
  const FMiss Tall=Miss(0,true),Low=Miss(1,true),Off=Miss(1,false);
  Check(Tall.Off<.02&&Off.Off<.02&&Low.Off>.25&&Low.bUpStill&&Tall.bUpStill&&Off.bUpStill&&Low.Back<Low.Off&&Low.Back>Low.Off-FaceTurnRad*.05-.01&&Low.Back>.01,
   FString::Printf(TEXT("SNEAK-PLAZA: a creep across the hall low and dark, his head stays %.2f rad off the player and he stays up and still; stood up it comes round at %.0f rad/s (%.2f after 0.05 s); standing or s47.scen.SneakPlaza 0 it follows them"),Low.Off,FaceTurnRad,Low.Back));
 }
 // ... the creep's edge has hysteresis: a walk wavering about 1.2 m/s does not flip how plainly he makes the player out.
 {
  FS47ShadowMan S;FIn I=Base(23);I.Lowness=1;I.bSneakRule=true;double T=0;
  while(T<10&&!S.Up()){S.Step(.1,I);T+=.1;}
  I.bObserved=true;
  for(int32 K=0;K<30;++K){I.Player.Y+=.15;S.Step(.1,I);}  // 1.5 m/s: not a creep
  const bool bFast=S.SeenShare()==1.;
  int32 Flips=0;double Was=S.SeenShare();
  for(int32 K=0;K<40;++K){I.Player.Y+=(K%2?.13:.11)*(K<20?1.:-1.);S.Step(.1,I);Flips+=S.SeenShare()!=Was;Was=S.SeenShare();} // 1.1 to 1.3 m/s
  Check(bFast&&Flips==0,TEXT("SNEAK-PLAZA: a walk wavering between 1.1 and 1.3 m/s keeps the share it had (hysteresis 1.05 to 1.35 m/s)"));
 }
 // ... only the first step of a look away is paced: the next comes 6 s after it in real time, low and dark or not.
 {
  const auto Second=[&Base](double Low)
  {
   FS47ShadowMan S;FIn I=Base(23);I.Lowness=Low;I.bSneakRule=true;double T=0;
   while(T<10&&!S.Up()){S.Step(.1,I);T+=.1;}
   I.bObserved=true;for(int32 K=0;K<5;++K)S.Step(.1,I);
   I.bObserved=false;int32 First=-1,Next=-1,Hushes=0;
   for(int32 K=0;K<120&&Next<0;++K){const FOut O=S.Step(.1,I);Hushes+=O.bHush;if(O.bStep){if(First<0)First=K;else Next=K;}}
   return FIntVector(First,Next-First,Hushes);
  };
  const FIntVector Tall=Second(0),Low=Second(1);
  Check(Low.X>Tall.X&&Low.Y>=59&&Low.Y<=61&&Tall.Y>=59&&Tall.Y<=61&&Low.Z==1&&Tall.Z==0,
   FString::Printf(TEXT("SNEAK-PLAZA: crouched in the dark the first step comes later (%.1f s against %.1f), the next 6 s after it as standing (%.1f s), one held breath for the look away"),(Low.X+1)*.1,(Tall.X+1)*.1,Low.Y*.1));
 }
 // ... and the chase: crouched still after the run, he closes slower and catches only nearer, but he does catch (never invisible).
 {
  Check(CaughtFor(1.)==CaughtM&&CaughtFor(std::numeric_limits<double>::quiet_NaN())==CaughtM&&CaughtFor(S47Sneak::ScenSeen(1,false,0,true))<CaughtM,TEXT("SNEAK-PLAZA: caught within 2.2 m standing, nearer low and dark"));
  const auto Caught=[&Base](double Low,bool bRule)
  {
   FS47ShadowMan S;FIn I=Base(23);I.Player=FVector2D(-15.4,0);I.bSneakRule=bRule;double T=0;
   while(T<10&&!S.Up()){S.Step(.1,I);T+=.1;}
   I.bObserved=false;int32 HitAt=-1;bool bChased=false;
   for(int32 K=0;K<400&&HitAt<0;++K)
   {
    if(K<15)I.Player.X+=.3;else I.Lowness=Low; // 3 m/s away, then down and still
    I.bInHall=true;const FOut O=S.Step(.1,I);bChased|=O.bChase;if(O.bCaught)HitAt=K;
   }
   return bChased?HitAt:-1;
  };
  const int32 Tall=Caught(0,true),Low=Caught(1,true),Off=Caught(1,false);
  Check(Tall>0&&Low>Tall+3&&Off==Tall,FString::Printf(TEXT("SNEAK-PLAZA: in the chase he catches a player standing still after %.1f s, crouched in the dark after %.1f s; s47.scen.SneakPlaza 0 as before"),Tall*.1,Low*.1));
 }
 // ... and a creep does not slip a chase: sprinted from, he chases; crouched and creeping toward the back door after it, he is as fast as
 // ever and catches before the door.
 {
  const auto CreepOut=[&Base](bool bRule)
  {
   FS47ShadowMan S;FIn I=Base(23);I.Player=FVector2D(-15.4,0);I.bSneakRule=bRule;double T=0;
   while(T<10&&!S.Up()){S.Step(.1,I);T+=.1;}
   I.bObserved=false;bool bChased=false;EGone G=EGone::None;int32 HitAt=-1;
   for(int32 K=0;K<300&&G==EGone::None;++K)
   {
    if(!bChased)I.Player.X+=.3;else{I.Lowness=1;I.Player.X+=.095;} // 3 m/s until the chase, then a crouched creep (0.95 m/s) for the door
    I.bInHall=FS47ShadowMan::InHall(I.Player);I.bNearHall=I.Player.X<-6.;
    const FOut O=S.Step(.1,I);bChased|=O.bChase;G=O.Gone;if(O.bCaught)HitAt=K;
   }
   return bChased&&G==EGone::Caught?HitAt:-1;
  };
  const int32 On=CreepOut(true),Off=CreepOut(false);
  Check(On>0&&On==Off,FString::Printf(TEXT("SNEAK-PLAZA: chased, a crouched creep for the back door is caught before it (%.1f s; s47.scen.SneakPlaza 0: %.1f s)"),On*.1,Off*.1));
 }
 // SNEAK-STAGED-20261202: chased, down low and dark among the rows and creeping along them: he goes on to where he last made the player
 // out, and hidden 3 s with him not on top of them he has lost them: back into the dark, gone (EGone::Hidden). s47.scen.SneakStaged 0
 // (bHideRule false): the same creep is caught, as before.
 {
  const auto Hide=[&Base](bool bHide,bool& bLostTrack,int32& LostAt)
  {
   FS47ShadowMan S;FIn I=Base(23);I.Player=FVector2D(-15.4,0);I.bSneakRule=true;I.bHideRule=bHide;double T=0;
   while(T<10&&!S.Up()){S.Step(.1,I);T+=.1;}
   I.bObserved=false;bool bChased=false;EGone G=EGone::None;bLostTrack=false;LostAt=-1;
   for(int32 K=0;K<300&&G==EGone::None;++K)
   {
    if(!bChased)I.Player.X+=.3;else{I.Lowness=1;if(I.Player.Y<5.5)I.Player.Y+=.095;} // 3 m/s until the chase, then down and along the row
    I.bInHall=FS47ShadowMan::InHall(I.Player);I.bNearHall=I.Player.X<-6.;
    const FOut O=S.Step(.1,I);bChased|=O.bChase;bLostTrack|=O.bLostTrack;if(O.bLostTrack)LostAt=K;G=O.Gone;
   }
   return G;
  };
  bool bLostOn=false,bLostOff=false;int32 AtOn=-1,AtOff=-1;
  const EGone On=Hide(true,bLostOn,AtOn),Off=Hide(false,bLostOff,AtOff);
  Check(On==EGone::Hidden&&bLostOn&&Off==EGone::Caught&&!bLostOff,FString::Printf(TEXT("SNEAK-STAGED: chased, down low and dark along a row he loses the player (%.1f s into it) and goes back into the dark (%s); without the rule the same creep is %s"),AtOn*.1,GoneName(On),GoneName(Off)));
 }
 // Watch: kept in view and stood still for WatchSeconds, with the room and the gate: the time goes; without them, not.
 {
  for(int32 Variant=0;Variant<3;++Variant)
  {
   FS47ShadowMan S;FIn I=Base(23);double T=0;
   while(T<10&&!S.Up()){S.Step(.1,I);T+=.1;}
   I.bObserved=true;I.bDangerOk=Variant!=1;I.bTakeOk=Variant!=2;
   bool bTake=false,bRagged=false,bBreath=false;EGone G=EGone::None;double Took=0;
   for(int32 K=0;K<200&&G==EGone::None;++K){const FOut O=S.Step(.1,I);bTake|=O.bTake;bRagged|=O.bRagged;bBreath|=O.bBreath;G=O.Gone;Took=K*.1;}
   if(Variant==0)Check(bTake&&G==EGone::Lost&&bRagged&&bBreath&&Took>WatchSeconds-1.&&Took<WatchSeconds+1.&&S.LostNight()==23&&S.DoneNight()==23,FString::Printf(TEXT("watch: eyes on him and still for %.0f s, the beam goes ragged, a breath, then the time goes (the taking asked once, gate and danger count open)"),Took));
   else Check(!bTake&&G==EGone::Held&&S.DoneNight()==23&&S.LostNight()==0,Variant==1?TEXT("watch with no danger left tonight: nobody is taken, he is simply gone"):TEXT("watch with the gate closed: nobody is taken, he is simply gone"));
  }
  // Backing out with the eyes on him gets out whole and counts for nothing.
  FS47ShadowMan S;FIn I=Base(23);double T=0;
  while(T<10&&!S.Up()){S.Step(.1,I);T+=.1;}
  I.bObserved=true;bool bTake=false;EGone G=EGone::None;
  for(int32 K=0;K<80&&G==EGone::None;++K){I.Player.X+=.06;I.bInHall=I.Player.X<=FS47ShadowMan::HallBackX;I.bNearHall=I.Player.X<-6.;const FOut O=S.Step(.1,I);bTake|=O.bTake;G=O.Gone;}
  Check(!bTake&&G==EGone::BackedOut&&S.LostNight()==0&&S.ChaseNight()==0,TEXT("backing out toward the door with the eyes on him: out whole, nothing counted"));
 }
 // Run: away from him with the back to him, fast: the chase (only where the danger count has room); he closes only unseen, stops when looked at,
 // does not go through the door; caught is the lights going.
 {
  const auto Run=[&](bool bDanger,bool bLook,bool bExit,bool bLamp,bool& bChase,EGone& G,bool& bCaught)
  {
   FS47ShadowMan S;FIn I=Base(23);I.Player=FVector2D(-15.4,0);double T=0;
   while(T<10&&!S.Up()){S.Step(.1,I);T+=.1;}
   I.bDangerOk=bDanger;I.bObserved=false;bChase=bCaught=false;G=EGone::None;
   for(int32 K=0;K<400&&G==EGone::None;++K)
   {
    // 3 m/s away from him for 1.5 s, then standing (or on toward the door)
    if(K<15)I.Player.X+=.3;
    if(bExit&&K>=15&&K<80)I.Player.X+=.2;
    I.bInHall=I.Player.X<=FS47ShadowMan::HallBackX&&I.Player.X>=FS47ShadowMan::HallFrontX;I.bNearHall=I.Player.X<-6.;
    I.bObserved=bLook&&K>25&&K<45;I.bLit=bLamp&&K>25;
    const FOut O=S.Step(.1,I);bChase|=O.bChase;bCaught|=O.bCaught;G=O.Gone;
   }
   return S;
  };
  bool bChase=false,bCaught=false;EGone G=EGone::None;
  Run(true,false,false,false,bChase,G,bCaught);
  Check(bChase&&bCaught&&G==EGone::Caught,TEXT("run: away from him, faster than a walk, unseen: he follows and catches up (the lights go)"));
  Run(false,false,false,false,bChase,G,bCaught);
  Check(!bChase&&!bCaught,TEXT("run with no danger left tonight: no chase"));
  FS47ShadowMan Ch=Run(true,false,true,false,bChase,G,bCaught);
  Check(bChase&&G==EGone::Escaped&&!bCaught&&Ch.ChaseNight()==23,TEXT("the door out ends the chase: he does not go through it"));
  // Looked at, he stops where he is.
  {
   FS47ShadowMan S;FIn I=Base(23);I.Player=FVector2D(-15.4,0);double T=0;
   while(T<10&&!S.Up()){S.Step(.1,I);T+=.1;}
   bool bGo=false;for(int32 K=0;K<15&&!bGo;++K){I.Player.X+=.3;I.bInHall=true;const FOut O=S.Step(.1,I);bGo=O.bChase;}
   const FVector2D P0=S.Pos();I.bObserved=true;for(int32 K=0;K<20;++K)S.Step(.1,I);
   Check(bGo&&S.Phase()==EPhase::Chase&&S.Pos()==P0,TEXT("turned to look, he stops where he is in the middle of a chase"));
  }
 }
 // Light: the lamp held on him and he steps back into the dark, row by row, and is gone; once a night.
 {
  FS47ShadowMan S;FIn I=Base(23);double T=0;
  while(T<10&&!S.Up()){S.Step(.1,I);T+=.1;}
  I.bObserved=true;I.bLit=true;bool bBack=false;EGone G=EGone::None;int32 Frames=0;const double X0=S.Pos().X;
  for(int32 K=0;K<200&&G==EGone::None;++K){const FOut O=S.Step(.1,I);bBack|=O.bBack;G=O.Gone;++Frames;}
  Check(bBack&&G==EGone::Light&&S.LightNight()==23&&FMath::Abs(S.Pos().Y)>4.&&S.Pos().X<X0+.5&&Frames<90,TEXT("light: the lamp on him and he steps back toward the screen and along its wall into the dark at the side, then he is gone"));
  bool bAgain=false;for(int32 K=0;K<400;++K){const FOut O=S.Step(.1,I);bAgain|=O.bAppear||S.Up();}
  Check(!bAgain&&S.Phase()==EPhase::Done&&S.DoneNight()==23,TEXT("one visit a night: nothing more tonight"));
  FIn Next=Base(24);S.Step(.1,Next);
  Check(S.Phase()==EPhase::Omen,TEXT("the next night he may come again"));
 }
 // The ground taken or the player gone: he goes, uncounted, and may come back.
 {
  FS47ShadowMan S;FIn I=Base(23);double T=0;
  while(T<10&&!S.Up()){S.Step(.1,I);T+=.1;}
  I.bGroundFree=false;const FOut O=S.Step(.1,I);
  Check(O.Gone==EGone::Ground&&!S.Up()&&S.DoneNight()==0,TEXT("something else takes the ground: he goes and the night is not spent"));
  I.bGroundFree=true;I.bPlace=true;T=0;bool bBack=false;for(int32 K=0;K<200&&!bBack;++K){const FOut Q=S.Step(.1,I);bBack=Q.bAppear;}
  Check(bBack,TEXT("and he is there again when the ground is free"));
 }
 // Off: the cvar.
 {
  IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.scen.ShadowMan"));
  const int32 Was=Cv?Cv->GetInt():1;
  if(Cv){Cv->Set(0,ECVF_SetByCode);FS47ShadowMan S;FIn I=Base(23);const FOut O=S.Step(.1,I);Check(!O.bProjector&&S.Phase()==EPhase::Off&&!Enabled(),TEXT("s47.scen.ShadowMan 0: nothing starts"));Cv->Set(Was,ECVF_SetByCode);}
  else Check(true,TEXT("(the cvar is not registered in this run)"));
 }
 // The save: what the player has had, and nothing of a visit under way.
 {
  FS47ShadowMan S;FIn I=Base(23);double T=0;
  while(T<10&&!S.Up()){S.Step(.1,I);T+=.1;}
  I.bObserved=true;I.bLit=true;for(int32 K=0;K<100;++K)S.Step(.1,I);
  const S47J::FObj Saved=S.Save();FS47ShadowMan L;L.Load(Saved);
  Check(L.Seen()==S.Seen()&&L.DoneNight()==23&&L.LightNight()==23&&!L.Up()&&L.Phase()==EPhase::Off,TEXT("the save keeps the nights and the sightings, not a visit under way"));
 }
 // The records: plain, no kind named, the clock in them.
 {
  bool bPlain=true;for(const FString& R:{SeenRecord(TEXT("01:20")),NearRecord(TEXT("01:22"),1),NearRecord(TEXT("01:22"),3),LostRecord(TEXT("01:40")),ChaseRecord(TEXT("01:50"),true),ChaseRecord(TEXT("01:50"),false),LightRecord(TEXT("02:10")),TipLine(),TipJournal()})bPlain&=Plain(R)&&R.Len()>30;
  Check(bPlain&&SeenRecord(TEXT("01:20")).Contains(TEXT("01:20")),TEXT("the records are plain: no kind of being named, nothing explained"));
 }
 return OK;
}
