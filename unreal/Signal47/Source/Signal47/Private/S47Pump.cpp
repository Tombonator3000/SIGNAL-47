#include "S47Pump.h"
#include "S47AlienAgenda.h"
#include "S47NightRhythm.h"
#include "S47Sneak.h"
#include "HAL/IConsoleManager.h"
#include <limits>

// SCEN-PUMP-20261122: the pure part of scenario K (S47Pump.h). The world's part is S47PumpPlay.cpp.
namespace S47PumpLocal
{
 TAutoConsoleVariable<int32> CvPump(TEXT("s47.scen.Pump"),1,TEXT("Scenario K, the pump at the water (ALIEN_SCENARIOS_20261121): 1 from night 31 the bucket in the old house's kitchen and the wet hand on the trough's rim, from night 33 the tally book's two lines, and on some nights from 33 to 42 (with s47.scen.EarlyJN also the signs from night 13 and two or three of week three), 22:00 to 03:00, at the salt lick's trough (or the tank on the old grade) on foot: the sliding hum, the water rippling with no wind, the dogs cut off, and the short broad one across the water that wants the truck's can of radiator water. The lamp on it raises their attention and can bring it on; running for the truck lifts the player for a moment; caught, the shared gate decides. 0: none of it, as before."));
 constexpr uint32 SaltPlace=0x50554d31u,SaltNight=0x50554d32u,SaltFirst=0x50554d33u,SaltBucket=0x50554d34u,SaltTally=0x50554d35u,SaltAttention=0x50554d36u;
 // The words a record may not have (the brief's list, as S47Cairn's), and the incident's own words.
 bool Plain(const FString& Text)
 {
  const FString L=Text.ToLower();
  for(const TCHAR* W:{TEXT("taken"),TEXT("47"),TEXT("alien"),TEXT("creature"),TEXT("ufo"),TEXT("visitor"),TEXT("abduct"),TEXT("pascagoula"),TEXT("mississippi"),TEXT("fisherm"),TEXT("jetty"),TEXT("pier")})if(L.Contains(W))return false;
  return true;
 }
 const TCHAR* const BoxKeys[]={TEXT("shape"),TEXT("ground"),TEXT("tape"),TEXT("animals")};
 double SegDistance(const FVector2D& P,const FVector2D& A,const FVector2D& B)
 {
  const FVector2D AB=B-A;const double L2=AB.SizeSquared();
  if(L2<1e-6)return FVector2D::Distance(P,A);
  const double T=FMath::Clamp(FVector2D::DotProduct(P-A,AB)/L2,0.,1.);
  return FVector2D::Distance(P,A+AB*T);
 }
}

const TCHAR* const FS47Pump::Places[2]={TEXT("trough"),TEXT("tank")};
const TCHAR* const FS47Pump::Home=TEXT("gas");
const TCHAR* const FS47Pump::Thing=TEXT("water");

bool FS47Pump::Enabled(){return S47PumpLocal::CvPump.GetValueOnGameThread()!=0;}

FString FS47Pump::PlaceFor(int32 Seed)
{
 // The doc's place first: the trough in three games of four, the tank on the old grade in the rest (scenario J keeps to the tank too).
 return Places[FS47NightRhythm::Roll(Seed,1,S47PumpLocal::SaltPlace)<.75f?0:1];
}
bool FS47Pump::HisNight(int32 Seed,int32 Night,bool bEarly)
{
 // SCEN-JN-EARLY-20261122: in week three the seed's few nights (S47EarlyJN), with s47.scen.EarlyJN; after the month as before.
 if(S47EarlyJN::InWeek(ES47Jn::Pump,Night))return bEarly&&S47EarlyJN::EarlyNight(ES47Jn::Pump,Seed,Night);
 if(Night<FirstNight||Night>LastNight)return false;
 const int32 First=FirstNight+FMath::Min(2,int32(FS47NightRhythm::Roll(Seed,1,S47PumpLocal::SaltFirst)*3.f));
 return Night==First||FS47NightRhythm::Roll(Seed,Night,S47PumpLocal::SaltNight)<S47AlienAgenda::CryptidShare(NightShare,Night); // (AGENDA2-20261124: raised in the gap 31-35, S47AlienAgenda::CryptidShare; as before with s47.alien.Agenda 0)
}
FVector2D FS47Pump::StandAt(const FVector2D& Water,const FVector2D& Player,int32 Kind)
{
 // Across the trough from the player (it is low: nothing hides it); beside the tank, a little past its middle, so that the steel does not.
 const FVector2D To=Water-Player;const double D=To.Size();
 const FVector2D Dir=D>.1?To/D:FVector2D(1,0),Side(-Dir.Y,Dir.X);
 return Kind==1?Water+Side*FarSideM(Kind)+Dir*1.:Water+Dir*FarSideM(Kind);
}
FVector2D FS47Pump::TruckSide(const FVector2D& Truck,const FVector2D& Player)
{
 const FVector2D To=Truck-Player;const double D=To.Size();
 const FVector2D Dir=D>.1?To/D:FVector2D(1,0),Side(-Dir.Y,Dir.X);
 return Truck+Dir*1.3+Side*1.7;
}
bool FS47Pump::InTheWay(const FVector2D& Player,const FVector2D& From,const FVector2D& Truck)
{
 return FVector2D::Distance(Player,Truck)<=BlockM||S47PumpLocal::SegDistance(Player,From,Truck)<=LineM;
}
bool FS47Pump::InTheWayFor(const FVector2D& Player,const FVector2D& From,const FVector2D& Truck,double SeenK)
{
 if(!FMath::IsFinite(SeenK)||SeenK>=1.)return InTheWay(Player,From,Truck);
 return FVector2D::Distance(Player,Truck)<=S47Sneak::ScenNearM(BlockM,SeenK)||S47PumpLocal::SegDistance(Player,From,Truck)<=S47Sneak::ScenNearM(LineM,SeenK);
}
// (the review of 2 Dec: never under a step's nearest, MinM, so a crouched player it steps up to is still caught)
double FS47Pump::CaughtFor(double SeenK){return FMath::Max(MinM+.05,S47Sneak::ScenNearM(CaughtM,SeenK));}
FVector2D FS47Pump::StepToward(const FVector2D& From,const FVector2D& Player)
{
 const FVector2D To=Player-From;const double D=To.Size();
 if(D<=MinM)return From;
 return From+To/D*FMath::Min(StepM,D-MinM);
}
int32 FS47Pump::BucketSpot(int32 Seed,int32 Night)
{
 // From the first night of the signs, each night another of the three (the seed's way round), never the same two nights running.
 // (SCEN-JN-EARLY-20261122: the signs before week three count from their own first night; those after the month as before.)
 const int32 From=Night<SignsFrom?S47EarlyJN::WeekFrom(ES47Jn::Pump)-SignsLead:SignsFrom;
 int32 S=FMath::Min(2,int32(FS47NightRhythm::Roll(Seed,From,S47PumpLocal::SaltBucket)*3.f));
 for(int32 N=From+1;N<=FMath::Min(Night,LastNight+40);++N)S=(S+1+(FS47NightRhythm::Roll(Seed,N,S47PumpLocal::SaltBucket)<.5f?0:1))%3;
 return S;
}
int32 FS47Pump::TallyMinutes(int32 Seed){return 70+10*FMath::Min(16,int32(FS47NightRhythm::Roll(Seed,1,S47PumpLocal::SaltTally)*17.f));}
double FS47Pump::AttentionFor(int32 Seed,int32 Night){return AttentionMin+(AttentionMax-AttentionMin)*double(FS47NightRhythm::Roll(Seed,Night,S47PumpLocal::SaltAttention));}
FString FS47Pump::ClockOf(int32 MinutesAfterTen)
{
 const int32 M0=FMath::Max(0,MinutesAfterTen);
 return FString::Printf(TEXT("%02d:%02d"),(22+M0/60)%24,M0%60);
}

const TCHAR* FS47Pump::PhaseName(EPhase InP)
{
 switch(InP){case EPhase::Off:return TEXT("off");case EPhase::Waiting:return TEXT("waiting");case EPhase::Hum:return TEXT("hum");case EPhase::Stare:return TEXT("stare");
  case EPhase::Wants:return TEXT("wants");case EPhase::Lit:return TEXT("lit");case EPhase::Coming:return TEXT("coming");case EPhase::Done:return TEXT("done");}
 return TEXT("off");
}
const TCHAR* FS47Pump::GoneName(EGone G)
{
 switch(G){case EGone::None:return TEXT("none");case EGone::TookIt:return TEXT("gone with the can");case EGone::Nothing:return TEXT("nothing to take, it turned away");
  case EGone::Backed:return TEXT("held in the lamp, it went back into the dark");case EGone::Blocked:return TEXT("kept from the truck, it left");case EGone::Roof:return TEXT("the player under a roof");
  case EGone::Left:return TEXT("the player walked away");case EGone::Caught:return TEXT("caught up");case EGone::LetGo:return TEXT("caught up, the gate said no: it shoved past");
  case EGone::GaveUp:return TEXT("it gave up coming");case EGone::Ground:return TEXT("the ground or the hour ended it");case EGone::Hint:return TEXT("only the hum, before its tier");}
 return TEXT("none");
}
const TCHAR* FS47Pump::BoxName(EBox B)
{
 switch(B){case EBox::Shape:return TEXT("SHAPE");case EBox::Ground:return TEXT("GROUND");case EBox::Tape:return TEXT("TAPE");case EBox::Animals:return TEXT("ANIMALS");default:break;}
 return TEXT("");
}

bool FS47Pump::Box(EBox B,int32 Night)
{
 const int32 I=int32(B);
 if(I<0||I>=int32(EBox::Count)||BoxN[I]>0)return false;
 BoxN[I]=FMath::Max(1,Night);return true;
}
int32 FS47Pump::Kinds() const{int32 K=0;for(int32 I=0;I<int32(EBox::Count);++I)K+=BoxN[I]>0;return K;}
int32 FS47Pump::Stage() const
{
 // MARKS: three kinds, from at least two nights (the dossier's own rule); it stops there, as the far two's files do.
 TArray<int32,TInlineAllocator<4>> Nights;
 for(int32 I=0;I<int32(EBox::Count);++I)if(BoxN[I]>0)Nights.AddUnique(BoxN[I]);
 const int32 K=Kinds();
 return K>=3&&Nights.Num()>=2?2:K>=1?1:0;
}

void FS47Pump::Down(FOut& O,EGone Why,int32 Night)
{
 const bool bWas=bUp||P==EPhase::Hum;
 bUp=false;bWantsTruck=bAtTruck=false;LiftFor=0;RunFor=0;
 if(!bWas)return;
 O.Gone=Why;
 if(Why==EGone::Hint){P=EPhase::Waiting;return;}
 DoneN=Night;P=EPhase::Done;
}

FS47Pump::FOut FS47Pump::Step(double Dt,const FIn& In)
{
 FOut O;
 if(In.Night!=StepNight)
 {
  // A new night: what was once a night may come again (the sightings, the finds and the file carry on).
  StepNight=In.Night;HumCount=0;LiftCount=0;
  HumFor=StareFor=WantFor=LitFor=DarkFor=HoldFor=ComeFor=StepFor=BlockFor=RunFor=LiftFor=TapeFor=0;SinceLift=1e9;
  bUp=bWantsTruck=bAtTruck=bClawed=bRan=bSeenMeet=bWasWants=bUnsureMeet=false;PlayerWas=FVector2D(1e9,1e9);
  if(P!=EPhase::Off)P=EPhase::Waiting;
 }
 const double Dtc=FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.5):0.;
 // SNEAK-STAGED-20261202: how plainly it makes the player out (1, or anything not finite: as before, to the bit)
 const double Share=FMath::IsFinite(In.SeenK)?FMath::Clamp(In.SeenK,0.,1.):1.;
 const bool bHis=Enabled()&&In.bLive&&(In.bForced?NightOpen(In.Night):HisNight(In.Seed,In.Night));
 if(!bHis||!HourOpen(In.Hour)||DoneN==In.Night)
 {
  Down(O,EGone::Ground,In.Night);
  P=!Enabled()||!In.bLive||!NightOpen(In.Night)?EPhase::Off:DoneN==In.Night?EPhase::Done:EPhase::Waiting;
  return O;
 }
 const double ToWater=FVector2D::Distance(In.Player,In.Water);
 const double Near=AtWaterM(In.Kind);
 // How fast the player is going away from it (the run): measured on its own, from where the player was a step ago.
 double AwayMps=0;
 if(bUp&&Dtc>0&&PlayerWas.X<1e8)AwayMps=(FVector2D::Distance(In.Player,At)-FVector2D::Distance(PlayerWas,At))/Dtc;
 PlayerWas=In.Player;
 if(LiftFor>0){LiftFor+=Dtc;if(LiftFor>=LiftSeconds)LiftFor=0;}
 SinceLift+=Dtc;
 // ---- waiting: on foot at the water in its hours, the hum begins (twice a night at the most; once only before the glimpse tier) ----
 if(P==EPhase::Off||P==EPhase::Waiting)
 {
  P=EPhase::Waiting;
  const bool bMay=HumCount<2&&(HintN!=In.Night||In.bGlimpse);
  if(!bMay||!In.bGroundFree||!In.bOnFoot||In.bRoof||ToWater>Near)return O;
  P=EPhase::Hum;HumFor=0;++HumCount;
  if(HumN!=In.Night){HumN=In.Night;O.bHumStart=true;}
 }
 // The field recorder running through the hum or the meeting keeps it, once a night.
 if((P==EPhase::Hum||bUp)&&In.bRecording&&TapeN!=In.Night){TapeFor+=Dtc;if(TapeFor>=TapeSeconds){TapeN=In.Night;O.bTape=true;}}
 // ---- the hum ----
 if(P==EPhase::Hum)
 {
  HumFor+=Dtc;PitchT+=Dtc;
  O.bHumOn=true;O.Hum=FMath::Clamp(.25+.4*HumFor/HumSeconds,.25,.65);O.Pitch=.5+.5*FMath::Sin(PitchT*.9);
  if(HumFor>=DogsAt&&DogsN!=In.Night){DogsN=In.Night;O.bDogs=true;}
  if(In.bRoof||!In.bGroundFree||!In.bOnFoot||ToWater>Near+20){P=EPhase::Waiting;O.bHumOn=false;return O;}
  if(In.bGlimpse&&HumFor>=HumSeconds)
  {
   bUp=true;At=StandAt(In.Water,In.Player,In.Kind);StoodAt=At;MetN=In.Night;
   StareFor=WantFor=LitFor=DarkFor=HoldFor=ComeFor=StepFor=BlockFor=RunFor=0;bWantsTruck=bAtTruck=bClawed=bRan=bSeenMeet=bUnsureMeet=false;
   P=EPhase::Stare;O.bAppear=true;
  }
  else if(!In.bGlimpse&&HumFor>=HintSeconds){HintN=In.Night;Down(O,EGone::Hint,In.Night);O.bHumOn=false;}
  return O;
 }
 if(!bUp)return O;
 // ---- the meeting ----
 PitchT+=Dtc;
 O.bHumOn=true;O.Hum=P==EPhase::Coming?(LiftOn()?1.:.85):P==EPhase::Lit?.75:.55;O.Pitch=P==EPhase::Coming?.85+.15*FMath::Sin(PitchT*2.3):.5+.5*FMath::Sin(PitchT*.9);
 if(In.bRoof){Down(O,EGone::Roof,In.Night);return O;}
 if(!In.bGroundFree){Down(O,EGone::Ground,In.Night);return O;}
 if(In.bSeen&&!bSeenMeet){bSeenMeet=true;++SeenCount;O.bSeenNow=true;}
 if(In.bLit){LitFor+=Dtc;DarkFor=0;}else{DarkFor+=Dtc;LitFor=0;}
 const double ToIt=FVector2D::Distance(In.Player,At);
 if(P!=EPhase::Coming&&ToWater>LeaveM&&ToIt>LeaveM*.7){Down(O,EGone::Left,In.Night);return O;}
 const auto Come=[this,&O,&In]
 {
  P=EPhase::Coming;ComeFor=0;StepFor=StepEvery*.6;bWantsTruck=false;
  if(CameN!=In.Night){CameN=In.Night;O.bCome=true;}
 };
 const auto Lit=[this,&O](bool bFromWants)
 {
  bWasWants=bFromWants;P=EPhase::Lit;HoldFor=0;
  if(!bClawed){bClawed=true;O.bClaws=true;}
 };
 // Running for the truck (or anywhere away from it), near it: with the tier's and the night's room it comes, and lifts the player.
 const bool bRunning=(P==EPhase::Stare||P==EPhase::Wants||P==EPhase::Coming||P==EPhase::Lit)&&In.bOnFoot&&AwayMps>RunMps&&ToIt<RunM;
 RunFor=bRunning?RunFor+Dtc:0;
 if(RunFor>=RunSeconds)
 {
  if(P!=EPhase::Coming&&In.bFull&&In.bDangerOk){bRan=true;Come();}
  else if(P==EPhase::Coming)bRan=true;
  if(P==EPhase::Coming&&!LiftOn()&&LiftCount<MostLifts&&SinceLift>=LiftGap){LiftFor=1e-4;++LiftCount;SinceLift=0;LiftedN=In.Night;O.bLift=true;}
 }
 switch(P)
 {
 case EPhase::Stare:
  StareFor+=Dtc;
  if(LitFor>=LampSeconds)Lit(false);
  else if(StareFor>=StareSeconds&&In.bTruck&&In.bThing){P=EPhase::Wants;bWantsTruck=true;WantFor=BlockFor=0;O.bTurn=true;}
  else if(StareFor>=NothingSeconds)Down(O,EGone::Nothing,In.Night);
  break;
 case EPhase::Wants:
  if(LitFor>=LampSeconds){Lit(true);break;}
  if(!In.bTruck||!In.bThing){Down(O,EGone::Nothing,In.Night);break;}
  if(InTheWayFor(In.Player,bAtTruck?At:StoodAt,In.Truck,Share))
  {
   if(In.bFull&&In.bDangerOk)Come();
   else{BlockFor+=Dtc;if(BlockFor>=BlockMax)Down(O,EGone::Blocked,In.Night);}
   break;
  }
  WantFor+=Dtc;
  if(!bAtTruck&&WantFor>=AtTruckAfter){bAtTruck=true;At=TruckSide(In.Truck,In.Player);O.bAtTruck=true;}
  if(WantFor>=TakeSeconds){TookN=In.Night;O.bTake=true;Down(O,EGone::TookIt,In.Night);}
  break;
 case EPhase::Lit:
  HoldFor+=Dtc;
  if(!In.bLit&&DarkFor>=LampOffSeconds)
  {
   // The lamp off it: it turns back to what it wanted (or, with nothing to take, stares on).
   if(In.bTruck&&In.bThing){P=EPhase::Wants;bWantsTruck=true;WantFor=bAtTruck?AtTruckAfter:0;BlockFor=0;O.bTurn=true;}
   else{P=EPhase::Stare;StareFor=StareSeconds;}
  }
  else if(In.bLit&&HoldFor>=ClawSeconds)
  {
   if(In.bFull&&In.bDangerOk)Come();
   else Down(O,EGone::Backed,In.Night);
  }
  break;
 case EPhase::Coming:
  // (while it holds the player up it does not step: the lift is the scare, standing still is the danger)
  // SNEAK-STAGED-20261202: a player it cannot make out plainly (Share under 1): slower steps, caught only nearer, given up on sooner
  if(Share<1.&&!bUnsureMeet){bUnsureMeet=true;O.bUnsure=true;}
  ComeFor+=Share<1.?Dtc/FMath::Max(S47Sneak::ScenHeardMin,Share):Dtc;if(!LiftOn())StepFor+=S47Sneak::ScenNoticeDt(Dtc,Share);
  if(ToIt<=CaughtFor(Share))
  {
   // (SCEN-JN-EARLY-20261122: never a taking before night 22, whatever the gate said: in week three it shoves past)
   if(In.bTakeOk&&S47EarlyJN::MayTake(In.Night)){O.bTaken=true;Down(O,EGone::Caught,In.Night);}
   else
   {
    if(In.bTruck&&In.bThing){TookN=In.Night;O.bTake=true;}
    Down(O,EGone::LetGo,In.Night);
   }
  }
  else if(!LiftOn()&&StepFor>=StepEvery){StepFor=0;At=StepToward(At,In.Player);O.bStep=true;}
  else if(ComeFor>=ComeMax){O.bLostLow=Share<1.;Down(O,EGone::GaveUp,In.Night);}
  else if(ToWater>LeaveM&&ToIt>LeaveM*.6)Down(O,EGone::Left,In.Night);
  break;
 default:break;
 }
 return O;
}

S47J::FObj FS47Pump::Save() const
{
 auto O=S47J::New();
 if(SeenCount>0)S47J::Set(O,TEXT("seen"),SeenCount);
 if(MetN>0){S47J::Set(O,TEXT("met"),MetN);S47J::Set(O,TEXT("sx"),StoodAt.X);S47J::Set(O,TEXT("sz"),StoodAt.Y);}
 if(DoneN>0)S47J::Set(O,TEXT("done"),DoneN);
 if(TookN>0)S47J::Set(O,TEXT("took"),TookN);
 if(CanN>0)S47J::Set(O,TEXT("can"),CanN);
 if(MudN>0)S47J::Set(O,TEXT("mud"),MudN);
 if(ReportN>0)S47J::Set(O,TEXT("report"),ReportN);
 if(BucketN>0)S47J::Set(O,TEXT("bucket"),BucketN);
 if(HintN>0)S47J::Set(O,TEXT("hint"),HintN);
 if(HumN>0)S47J::Set(O,TEXT("hum"),HumN);
 if(CameN>0)S47J::Set(O,TEXT("came"),CameN);
 if(LiftedN>0)S47J::Set(O,TEXT("lifted"),LiftedN);
 if(bHand)S47J::Set(O,TEXT("hand"),true);
 if(bTally)S47J::Set(O,TEXT("tally"),true);
 for(int32 I=0;I<int32(EBox::Count);++I)if(BoxN[I]>0)S47J::Set(O,S47PumpLocal::BoxKeys[I],BoxN[I]);
 return O;
}
void FS47Pump::Load(const S47J::FObj& O)
{
 Reset();
 if(!O.IsValid())return;
 const auto N=[&O](const TCHAR* K){return FMath::Clamp(S47J::Int(O,K),0,10000);};
 SeenCount=N(TEXT("seen"));MetN=N(TEXT("met"));DoneN=N(TEXT("done"));TookN=N(TEXT("took"));CanN=N(TEXT("can"));MudN=N(TEXT("mud"));ReportN=N(TEXT("report"));
 BucketN=N(TEXT("bucket"));HintN=N(TEXT("hint"));HumN=N(TEXT("hum"));CameN=N(TEXT("came"));LiftedN=N(TEXT("lifted"));
 StoodAt=FVector2D(S47J::Num(O,TEXT("sx")),S47J::Num(O,TEXT("sz")));
 if(!FMath::IsFinite(StoodAt.X)||!FMath::IsFinite(StoodAt.Y))StoodAt=FVector2D::ZeroVector;
 bHand=S47J::Bool(O,TEXT("hand"));bTally=S47J::Bool(O,TEXT("tally"));
 for(int32 I=0;I<int32(EBox::Count);++I)BoxN[I]=N(S47PumpLocal::BoxKeys[I]);
}

// ---------------------------------------------------------------- the words
FString FS47Pump::PlaceWords(int32 Kind){return Kind==1?TEXT("the stock tank on the old grade"):TEXT("the salt lick and trough");}
FString FS47Pump::HumRecord(const FString& Clock,int32 Kind,bool bHint)
{
 return FString::Printf(TEXT("At %s, at %s: a hum out of nothing, like a transformer on a pole, only there is no line out here. It slid up and down while I stood there. %s%s"),*Clock,*PlaceWords(Kind),
  Kind==1?TEXT("Inside the tank the water was knocking against the steel, and there was no wind."):TEXT("The water in the trough was moving in rings, and there was no wind."),
  bHint?TEXT(" Then it faded, and the water lay still."):TEXT(""));
}
FString FS47Pump::DogsRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, out at the water: the dogs at the ranch had been barking on and off, a long way off. They stopped, all of them at once, one in the middle of a bark. Then nothing, not even the insects."),*Clock);
}
FString FS47Pump::SeenRecord(const FString& Clock,int32 Kind,double Metres)
{
 return FString::Printf(TEXT("At %s, across %s from me, %s: something short and very broad standing there, no taller than my chest, the skin of it hanging in deep folds like an old man's neck. Its hands were too big for it. It did not move. It was looking at me."),
  *Clock,Kind==1?TEXT("the tank"):TEXT("the trough"),Metres<8?TEXT("close enough that the water was all there was between us"):TEXT("a few yards off"));
}
FString FS47Pump::TurnLine(){return TEXT(" Then it turned its head from me to the truck, and kept it there.");}
FString FS47Pump::TookRecord(const FString& Clock,bool bShoved)
{
 if(bShoved)return FString::Printf(TEXT("At %s: it came right up to me and then went past me as if I were a fence post, hard enough to turn me round. At the truck the rack rattled once. The can of radiator water was gone out of it, the strap snapped. Nothing else was touched."),*Clock);
 return FString::Printf(TEXT("At %s: I stood off to the side with the lamp down. Then it was at the back of the truck; I did not see it cross. The rack rattled once. When I got there the can of radiator water was gone out of it and the strap that held it was snapped. Nothing else was touched."),*Clock);
}
FString FS47Pump::ClawsRecord(const FString& Clock,double Metres)
{
 return FString::Printf(TEXT("At %s, in the lamp: it stopped dead. Then it rose up on itself and lifted its hands, and they were not hands. Long hooked claws, three to a hand, held up and open toward the light. The folds of its face closed like a fist. I held the lamp on it %s."),*Clock,
  Metres<6?TEXT("from closer than I wanted"):TEXT("from across the water"));
}
FString FS47Pump::CameRecord(const FString& Clock){return FString::Printf(TEXT("At %s: it came for me. Each time the lamp flickered it was nearer, and I never once saw it take a step."),*Clock);}
FString FS47Pump::LiftRecord(const FString& Clock,int32 Lifts)
{
 return FString::Printf(TEXT("At %s, running for the truck: the hum came up under me and my feet were off the ground. Not far, a hand's breadth, and I could not get them down or turn my head. Then I was down and running.%s"),*Clock,Lifts>1?TEXT(" It happened twice."):TEXT(""));
}
FString FS47Pump::TakenRecord(const FString& Clock,int32 Kind)
{
 return FString::Printf(TEXT("At %s I came to at %s, standing in the mud by the water, soaked to the knee, my boots full of it. The water was quite still. I do not remember walking into it."),*Clock,*PlaceWords(Kind));
}
FString FS47Pump::TapeRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, the field recorder running at the water: on the tape a hum that slides up and down like a transformer's under load, and under it water slapping, though nothing out there was moving it."),*Clock);
}
FString FS47Pump::HandRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, on the rim of the trough at the salt lick: the wet print of a hand as broad as a shovel, three fingers and a thumb, the fingers ending in long scratches through the rust. Still wet, and the night is dry."),*Clock);
}
FString FS47Pump::BucketRecord(const FString& Clock,int32 Spot,bool bAgain)
{
 const TCHAR* Where=Spot==0?TEXT("on the kitchen table"):Spot==1?TEXT("on the floor by the corner of the table"):TEXT("on the floor under the window, by the bench");
 if(bAgain)return FString::Printf(TEXT(" At %s the bucket had moved again, %s now."),*Clock,Where);
 return FString::Printf(TEXT("At %s, in the old house's kitchen: a galvanized bucket %s. It was not there before. Its handle is bent down flat against the rim, pressed, the way you would bend a wire with your whole hand, only the dents are as wide as my thumb is long. Nobody lives here."),*Clock,Where);
}
FString FS47Pump::TallyRecord(int32 Kind,int32 Minutes)
{
 const TCHAR* Name=Kind==1?TEXT("TANK"):TEXT("TROUGH");const FString C=ClockOf(Minutes);
 return FString::Printf(TEXT("In the ranch tally book on the kitchen table, under the last of the cattle counts: %s %s, and two lines down, in another hand, %s %s again. Nothing else on either line."),Name,*C,Name,*C);
}
FString FS47Pump::MudRecord(const FString& Clock,int32 Kind,bool bDay)
{
 return FString::Printf(TEXT("At %s, at %s, where it stood%s: two prints in the mud, each the size of a skillet, a broad palm and three thick fingers, pressed deep. Beside them four grooves dragged through the mud side by side, deeper than my fingers go, as if something had raked it. The mud is drying round them."),
  *Clock,*PlaceWords(Kind),bDay?TEXT(""):TEXT(", by the lamp"));
}
FString FS47Pump::CanRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, at the gas station in Caliche, by the service bay's roll-up door: the can of radiator water from my truck, standing upright on the concrete. Its handle is bent flat, the cap is gone, and it is empty and dry inside. A broad smear of dried mud down its side, like a hand. I put it back in the truck."),*Clock);
}
FString FS47Pump::ReportRecord(int32 Night,int32 Kind,const FS47Pump& S)
{
 FString T=FString::Printf(TEXT("FIELD NOTE / %s / NIGHT %d\n"),*PlaceWords(Kind).ToUpper(),Night);
 T+=TEXT("At the water after 22:00: a hum that slides like a transformer's, the water moving with no wind.\n");
 if(S.Sightings()>0)T+=TEXT("A short, very broad figure across the water, its skin in deep folds, the hands too big. It watched, then looked at the truck.\n");
 if(S.TookNight()==Night)T+=TEXT("The truck's can of radiator water was carried off.\n");
 if(S.CameNight()==Night)T+=TEXT("It came on, nearer at each flicker of the lamp.\n");
 if(S.LiftNight()==Night)T+=TEXT("Running, the observer was lifted off the ground for a few seconds.\n");
 FString Kept;
 for(int32 I=0;I<int32(EBox::Count);++I)if(S.Has(EBox(I)))Kept+=(Kept.IsEmpty()?TEXT(""):TEXT(", "))+FString(BoxName(EBox(I)));
 T+=FString::Printf(TEXT("Kept: %s.\nStands at: %s.\nFiled with the field records. No classification."),Kept.IsEmpty()?TEXT("nothing yet"):*Kept,StageName(S.Stage()));
 return T;
}

// ---------------------------------------------------------------- the drawn things
TArray<FS47Pump::FPart> FS47Pump::PartsOf(const FString& Kind)
{
 TArray<FPart> Out;
 const auto Add=[&Out](uint8 Shape,const FVector& Where,const FVector& Size,uint32 Colour,double Yaw=0,double Pitch=0,double Roll=0,float Glow=0)
 {FPart Pt;Pt.Shape=Shape;Pt.At=Where;Pt.Size=Size;Pt.Colour=Colour;Pt.Yaw=Yaw;Pt.Pitch=Pitch;Pt.Roll=Roll;Pt.Glow=Glow;Out.Add(Pt);};
 // A broad hand: a palm, three thick fingers ahead and a thumb, flat (Y the thickness), its fingers toward +z; claw scratches past them.
 const auto Hand=[&Add](const FVector& C,double S,uint32 Wet,uint32 Scratch,bool bScratches)
 {
  Add(2,C,FVector(.2*S,.008,.17*S),Wet);
  for(int32 K=0;K<3;++K){const double X=(K-1)*.07*S;Add(2,C+FVector(X,.001,.16*S),FVector(.055*S,.008,.15*S),Wet,(K-1)*.12);}
  Add(2,C+FVector(.13*S,.001,.02*S),FVector(.05*S,.008,.1*S),Wet,-.9);
  if(bScratches)for(int32 K=0;K<3;++K){const double X=(K-1)*.075*S;Add(0,C+FVector(X,.002,.3*S),FVector(.008,.004,.13*S),Scratch,(K-1)*.1);}
 };
 if(Kind==TEXT("pump_bucket"))
 {
  // A galvanized bucket, the foot on what it stands on; the handle pressed down flat over the rim, kinked where the fingers held it.
  const uint32 Galv=0x8a8e8a,Dark=0x262826;
  Add(1,FVector(0,.15,0),FVector(.3,.3,.3),Galv);
  Add(1,FVector(0,.301,0),FVector(.32,.018,.32),Galv);
  Add(1,FVector(0,.296,0),FVector(.27,.01,.27),Dark);
  Add(0,FVector(-.08,.318,0),FVector(.17,.012,.014),Galv,0,0,.08);
  Add(0,FVector(.06,.322,.02),FVector(.1,.012,.014),Galv,.5,0,-.12);
  Add(0,FVector(.13,.31,.05),FVector(.05,.012,.014),Galv,.9,0,-.5);
 }
 else if(Kind==TEXT("pump_hand"))
 {
  // On the trough's rim, two of them: wet, dark on the rust, the scratches pale. The foot is the rim's top; +z the water's side.
  Hand(FVector(-.55,.002,0),.75,0x1c1914,0x8a6a52,true);
  Hand(FVector(.42,.002,.01),.72,0x1c1914,0x8a6a52,true);
 }
 else if(Kind==TEXT("pump_ripple"))
 {
  // Rings on the water's skin, inner first (FS47Happenings::PropPartsUpTo shows them one ring at a time): thin pale segments, a faint glow.
  for(int32 R=0;R<RippleRings;++R)
  {
   const double Rad=.08+.1*R,Len=2.*UE_DOUBLE_PI*Rad/RippleSegs*.72;
   for(int32 K=0;K<RippleSegs;++K)
   {
    const double A=K*2.*UE_DOUBLE_PI/RippleSegs;
    Add(0,FVector(FMath::Cos(A)*Rad,.002,FMath::Sin(A)*Rad),FVector(Len,.003,.012),0xa9b4b6,UE_DOUBLE_PI/2-A,0,0,.35f);
   }
  }
 }
 else if(Kind==TEXT("pump_mud"))
 {
  // Where it stood: a dark wet patch, two broad hand prints pressed deep, and four grooves raked through the mud beside them.
  const uint32 Mud=0x2a241b,Deep=0x15110c;
  Add(1,FVector(0,.003,0),FVector(1.7,.004,1.3),Mud);
  Hand(FVector(-.32,.006,-.1),1.25,Deep,Deep,false);
  Hand(FVector(.3,.006,.05),1.2,Deep,Deep,false);
  for(int32 K=0;K<4;++K)Add(0,FVector(.62+K*.085,.007,.05),FVector(.035,.012,.95),Deep,.08);
 }
 else if(Kind==TEXT("pump_can"))
 {
  // The truck's can of radiator water, upright by the bay door: galvanized, the handle bent flat, the cap gone, a smear of mud like a hand.
  const uint32 Galv=0x7d817c,Mud=0x3a3026;
  Add(0,FVector(0,.22,0),FVector(.34,.44,.16),Galv);
  Add(0,FVector(-.04,.452,0),FVector(.2,.022,.03),Galv,0,0,.15);
  Add(1,FVector(.12,.47,0),FVector(.05,.06,.05),Galv);
  Add(2,FVector(.02,.26,.082),FVector(.13,.15,.006),Mud);
  for(int32 K=0;K<3;++K)Add(2,FVector(-.03+K*.045,.36,.083),FVector(.03,.1,.005),Mud,0,0,(K-1)*.15);
 }
 return Out;
}

// ---------------------------------------------------------------- self-test
bool FS47Pump::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s pump at the water: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 using namespace S47PumpLocal;
 // s47.scen.Pump 0: nothing of it runs, so its night is not walked here (as before it was built).
 if(!Enabled()){Lines.Add(TEXT("PASS pump at the water: s47.scen.Pump is 0, nothing of it runs (its rules not walked)"));return true;}
 // The place: the trough the most, the tank in the rest; the seed's.
 {
  int32 Tr=0,Tk=0;bool bSame=true;
  for(int32 Seed=1;Seed<=400;++Seed){const FString P0=PlaceFor(Seed);Tr+=P0==Places[0];Tk+=P0==Places[1];bSame&=P0==PlaceFor(Seed);}
  Check(Tr>Tk&&Tk>40&&Tr+Tk==400&&bSame&&KindOf(Places[1])==1&&KindOf(Places[0])==0,FString::Printf(TEXT("the place is the seed's: the trough %d, the tank %d of 400"),Tr,Tk));
 }
 // Its nights only from 33 to 42 (after the month), about NightShare of them, one of 33 to 35 always; its hours 22:00 to 03:00.
 {
  // (SCEN-JN-EARLY-20261122: both modes of s47.scen.EarlyJN: 0 as before; 1 also S47EarlyJN's few of week three, the signs from 13)
  bool bWindow=true,bEarly=true,bBoth=true;int32 His=0,Open=0;
  for(int32 Seed=1;Seed<=200;++Seed)
  {
   bool bOne=false;
   for(int32 N=1;N<=50;++N)
   {
    const bool H=HisNight(Seed,N,false),He=HisNight(Seed,N,true),bWeek3=N>=15&&N<=21;
    bWindow&=!H||(N>=33&&N<=42);if(N>=33&&N<=42){++Open;His+=H;}if(N>=33&&N<=35)bOne|=H;
    bBoth&=He==(bWeek3?S47EarlyJN::EarlyNight(ES47Jn::Pump,Seed,N):H)&&HisNight(Seed,N)==HisNight(Seed,N,S47EarlyJN::Early())
     &&NightOpen(N,false)==(N>=33&&N<=42)&&NightOpen(N,true)==(bWeek3||(N>=33&&N<=42))
     &&SignsOpen(N,false)==(N>=31&&N<=42)&&SignsOpen(N,true)==((N>=13&&N<=21)||(N>=31&&N<=42));
   }
   bEarly&=bOne;
  }
  const float Share=float(His)/FMath::Max(1,Open);
  bool bHours=true;for(double H=18;H<32;H+=.05)bHours&=HourOpen(H)==(H>=22&&H<27);
  Check(bWindow&&bEarly&&bHours&&Share>.38f&&Share<.65f&&!SignsOpen(30,false)&&SignsOpen(31,false)&&!SignsOpen(43,false),FString::Printf(TEXT("its nights only from 33 to 42 (%.0f%% of them), one of 33 to 35 always; 22:00 to 03:00; the signs from night 31"),Share*100));
  bool bOwn=true;
  for(int32 Seed=1;Seed<=200;++Seed)for(int32 N=10;N<=44;++N)
   bOwn&=SignsFor(Seed,N)==SignsOpen(N,EarlyFor(Seed))&&TallyFor(Seed,N)==TallyOpen(N,EarlyFor(Seed))&&EarlyFor(Seed)==(S47EarlyJN::Early()&&S47EarlyJN::FirstEarly(ES47Jn::Pump,Seed)>0);
  Check(bBoth&&bOwn&&TallyOpen(TallyFrom,false)&&TallyOpen(15,true)&&!TallyOpen(15,false)&&!TallyOpen(14,true),TEXT("s47.scen.EarlyJN 1: also its few of week three (S47EarlyJN's), the bucket and the hand from night 13, the tally book from 15 (only in a game with nights of week three); the nights after the month the same; 0: as before"));
 }
 // Where it stands, the truck's side, in its way, a step.
 {
  const FVector2D W(100,200),Pl(100,195),Tr(100,180);
  const FVector2D S0=StandAt(W,Pl,0),S1=StandAt(W,Pl,1);
  const bool bAcross=FMath::IsNearlyEqual(FVector2D::Distance(S0,W),FarSideM(0),.01)&&S0.Y>W.Y&&FVector2D::Distance(S1,W)>FarSideM(1)-.01&&FMath::Abs(S1.X-W.X)>FarSideM(1)-.01;
  const FVector2D TS=TruckSide(Tr,Pl);
  const bool bSide=FVector2D::Distance(TS,Tr)>1.5&&FVector2D::Distance(TS,Tr)<2.5&&TS.Y<Tr.Y;
  const bool bWay=InTheWay(FVector2D(100,183),S0,Tr)&&InTheWay(FVector2D(100.5,192),S0,Tr)&&!InTheWay(FVector2D(110,192),S0,Tr);
  bool bStep=true;FVector2D A(0,0);const FVector2D Me(10,0);
  for(int32 I=0;I<12;++I){const FVector2D Nx=StepToward(A,Me);bStep&=FVector2D::Distance(Nx,Me)>=MinM-.001&&FVector2D::Distance(Nx,A)<=StepM+.001;A=Nx;}
  Check(bAcross&&bSide&&bWay&&bStep&&FMath::IsNearlyEqual(FVector2D::Distance(A,Me),MinM,.01),TEXT("it stands across the trough from the player (beside the tank, clear of its steel); at the truck, past it; in its way near the truck or its line; a step is 2.4 m, never within 1.6 m"));
 }
 // A night by itself, the can left to it: the hum, the dogs, it stands, it stares, it turns to the truck, it is at the truck, and it is gone with the can.
 const auto Base=[](int32 Night,double Hour)
 {
  FIn In;In.Seed=7;In.Night=Night;In.Hour=Hour;In.bLive=true;In.bForced=true;In.Kind=0;In.bGlimpse=true;In.bFull=false;In.bDangerOk=false;In.bOnFoot=true;
  In.Water=FVector2D(0,0);In.Player=FVector2D(0,-4);In.bTruck=true;In.Truck=FVector2D(-12,-16);In.bThing=true;return In;
 };
 const auto Run=[](FS47Pump& S,FIn& In,double Secs,TArray<EPhase>* Ph=nullptr,TArray<FOut>* Outs=nullptr)
 {
  for(double T=0;T<Secs;T+=.05){const FOut O=S.Step(.05,In);if(Outs)Outs->Add(O);if(Ph&&(Ph->IsEmpty()||Ph->Last()!=S.Phase()))Ph->Add(S.Phase());}
 };
 {
  FS47Pump S;FIn In=Base(34,23.5);TArray<EPhase> Ph;TArray<FOut> Outs;
  Run(S,In,HumSeconds+.2,&Ph,&Outs);
  bool bHumStart=false,bDogs=false,bAppear=false;for(const FOut& O:Outs){bHumStart|=O.bHumStart;bDogs|=O.bDogs;bAppear|=O.bAppear;}
  const bool bStands=S.Up()&&S.Phase()==EPhase::Stare&&FVector2D::Distance(S.Pos(),StandAt(In.Water,In.Player,0))<.01&&S.MetNight()==34;
  In.bSeen=true;Outs.Reset();Run(S,In,StareSeconds+.2,&Ph,&Outs);
  bool bSeen=false,bTurn=false;for(const FOut& O:Outs){bSeen|=O.bSeenNow;bTurn|=O.bTurn;}
  // Stand aside (off the line to the truck), the lamp off.
  In.Player=FVector2D(9,-3);Outs.Reset();Run(S,In,TakeSeconds+.3,&Ph,&Outs);
  bool bAt=false,bTake=false;EGone G=EGone::None;for(const FOut& O:Outs){bAt|=O.bAtTruck;bTake|=O.bTake;if(O.Gone!=EGone::None)G=O.Gone;}
  // Not again tonight.
  FS47Pump Again=S;FIn I2=In;I2.Player=FVector2D(0,-4);TArray<FOut> O2;Run(Again,I2,20,nullptr,&O2);bool bNone=true;for(const FOut& O:O2)bNone&=!O.bAppear&&!O.bHumStart;
  Check(bHumStart&&bDogs&&bAppear&&bStands&&bSeen&&bTurn&&bAt&&bTake&&G==EGone::TookIt&&S.TookNight()==34&&S.Phase()==EPhase::Done&&Ph.Contains(EPhase::Hum)&&Ph.Contains(EPhase::Wants)&&bNone&&S.Sightings()==1,
   TEXT("left alone: the hum, the dogs cut off, it stands across the water staring, turns to the truck, is at its side, and is gone with the can; once a night"));
 }
 // Before the glimpse tier only the hum (the hint), and it fades; with the tier open the hum comes once more and it stands.
 {
  FS47Pump S;FIn In=Base(35,22.2);In.bGlimpse=false;TArray<FOut> Outs;Run(S,In,HintSeconds+1,nullptr,&Outs);
  bool bAppear=false,bHint=false;for(const FOut& O:Outs){bAppear|=O.bAppear;bHint|=O.Gone==EGone::Hint;}
  const bool bQuiet=!S.Up()&&S.HintNight()==35;
  TArray<FOut> O2;Run(S,In,30,nullptr,&O2);bool bNoMore=true;for(const FOut& O:O2)bNoMore&=!O.bHumOn;
  In.bGlimpse=true;TArray<FOut> O3;Run(S,In,HumSeconds+.5,nullptr,&O3);bool bNow=false;for(const FOut& O:O3)bNow|=O.bAppear;
  Check(!bAppear&&bHint&&bQuiet&&bNoMore&&bNow,TEXT("before the county's glimpse tier only the hum, and it fades; it comes again with the tier open, and then it stands"));
 }
 // The lamp, with no room for it to come (the tier not full, or the night's danger spent): it rears with its claws up once; held on it, it
 // goes back into the dark; the lamp off in time, it turns back to the truck and takes the can.
 {
  FS47Pump S;FIn In=Base(36,23.);Run(S,In,HumSeconds+.2);
  In.bLit=true;TArray<FOut> Outs;Run(S,In,ClawSeconds+.6,nullptr,&Outs);
  int32 Claws=0;EGone G=EGone::None;bool bCome=false;for(const FOut& O:Outs){Claws+=O.bClaws;bCome|=O.bCome;if(O.Gone!=EGone::None)G=O.Gone;}
  FS47Pump S2;FIn I2=Base(36,23.);Run(S2,I2,HumSeconds+.2);
  I2.bLit=true;TArray<FOut> O2;Run(S2,I2,1.2,nullptr,&O2);const bool bRear=S2.Rearing();
  I2.bLit=false;I2.Player=FVector2D(9,-3);TArray<FOut> O3;Run(S2,I2,TakeSeconds+1.5,nullptr,&O3);
  bool bTurn=false,bTake=false;for(const FOut& O:O3){bTurn|=O.bTurn;bTake|=O.bTake;}
  Check(Claws==1&&!bCome&&G==EGone::Backed&&bRear&&bTurn&&bTake&&S2.TookNight()==36,TEXT("the lamp on it: claws up once; held with no room to come, it goes back into the dark; lamp off in time, it turns back and takes the can"));
 }
 // The lamp with room (the tier full, the night's danger free): held past ClawSeconds it comes, a step at a time; caught with the gate's
 // yes, the caller takes the player; with its no, it shoves past and is gone with the can.
 {
  for(const bool bGate:{true,false})
  {
   FS47Pump S;FIn In=Base(37,24.5);In.bFull=true;In.bDangerOk=true;In.bTakeOk=bGate;Run(S,In,HumSeconds+.2);
   In.bLit=true;TArray<FOut> Outs;Run(S,In,ClawSeconds+StepEvery*6,nullptr,&Outs);
   int32 Come=0,Steps=0;bool bTaken=false,bTake=false;EGone G=EGone::None;
   for(const FOut& O:Outs){Come+=O.bCome;Steps+=O.bStep;bTaken|=O.bTaken;bTake|=O.bTake;if(O.Gone!=EGone::None)G=O.Gone;}
   if(bGate)Check(Come==1&&Steps>=1&&bTaken&&!bTake&&G==EGone::Caught&&S.Came(),FString::Printf(TEXT("held in the lamp with room, it comes (%d steps) and catches up: the gate says yes, the player is taken through it"),Steps));
   else Check(Come==1&&!bTaken&&bTake&&G==EGone::LetGo&&S.TookNight()==37,TEXT("caught up and the gate says no: nobody taken, it shoves past and is gone with the can"));
  }
  // SCEN-JN-EARLY-20261122: on a night of week three (18) caught up with the gate's yes: nobody taken before night 22, it shoves past with
  // the can (s47.scen.EarlyJN 0: nothing of it that night).
  {
   FS47Pump S;FIn In=Base(18,24.5);In.bFull=true;In.bDangerOk=true;In.bTakeOk=true;Run(S,In,HumSeconds+.2);
   In.bLit=true;TArray<FOut> Outs;Run(S,In,ClawSeconds+StepEvery*6,nullptr,&Outs);
   int32 Come=0;bool bTaken=false,bTake=false;EGone G=EGone::None;
   for(const FOut& O:Outs){Come+=O.bCome;bTaken|=O.bTaken;bTake|=O.bTake;if(O.Gone!=EGone::None)G=O.Gone;}
   Check(!bTaken&&(S47EarlyJN::Early()?Come==1&&bTake&&G==EGone::LetGo&&S.TookNight()==18:Come==0&&!bTake),
    TEXT("in week three (s47.scen.EarlyJN 1) it may come at the player as the week allows, but caught up it never takes anybody before night 22, whatever the gate says: it shoves past with the can"));
  }
 }
 // SNEAK-STAGED-20261202: coming at a player crouched with the lamp off (SeenK at ScenSeen's low share), it steps slower, catches only
 // nearer and gives up sooner: a player who keeps low and backs off is lost (bLostLow); SeenK 1 the same night as before.
 {
  const double Low=S47Sneak::ScenSeen(1,false,0,true);
  const auto Chase=[&](double SeenK,int32& Steps,bool& bUnsure,bool& bLostLow,EGone& G,double& Took)
  {
   FS47Pump S;FIn In=Base(37,24.5);In.bFull=true;In.bDangerOk=true;In.bTakeOk=false;In.bThing=false;Run(S,In,HumSeconds+.2);
   In.bLit=true;for(double T=0;T<8&&S.Phase()!=EPhase::Coming;T+=.05)S.Step(.05,In);
   In.bLit=false;In.SeenK=SeenK;Steps=0;bUnsure=bLostLow=false;G=EGone::None;Took=0;
   // the player backs off at a crouched walk (1.1 m/s, under ScenCreepMps), away from where it stands
   for(double T=0;T<ComeMax+2&&G==EGone::None;T+=.05)
   {
    const FVector2D Away=(In.Player-S.Pos()).GetSafeNormal();In.Player+=Away*1.1*.05;
    const FOut O=S.Step(.05,In);Steps+=O.bStep;bUnsure|=O.bUnsure;bLostLow|=O.bLostLow;if(O.Gone!=EGone::None){G=O.Gone;Took=T;}
   }
  };
  int32 StepsUp=0,StepsLow=0;bool bUnsureUp=false,bUnsureLow=false,bLostUp=false,bLostLow=false;EGone GUp=EGone::None,GLow=EGone::None;double TUp=0,TLow=0;
  Chase(1.,StepsUp,bUnsureUp,bLostUp,GUp,TUp);Chase(Low,StepsLow,bUnsureLow,bLostLow,GLow,TLow);
  Check(Low<1.&&CaughtFor(Low)<CaughtM&&CaughtFor(Low)>MinM&&CaughtFor(1.)==CaughtM&&CaughtFor(std::numeric_limits<double>::quiet_NaN())==CaughtM
   &&GUp==EGone::LetGo&&!bUnsureUp&&!bLostUp&&GLow==EGone::GaveUp&&bUnsureLow&&bLostLow,
   FString::Printf(TEXT("SNEAK-STAGED: it comes at a player backing off at a crouch: standing it catches up (%.1f s, %d steps); crouched with the lamp off (share %.2f) it steps slower and gives up (%.1f s, %d steps): lost"),TUp,StepsUp,Low,TLow,StepsLow));
  // crouched and still in the dark it is still caught, later: it steps up to MinM and that is within its reach
  {
   FS47Pump S;FIn In=Base(37,24.5);In.bFull=true;In.bDangerOk=true;In.bTakeOk=false;In.bThing=false;Run(S,In,HumSeconds+.2);
   In.bLit=true;for(double T=0;T<8&&S.Phase()!=EPhase::Coming;T+=.05)S.Step(.05,In);
   In.bLit=false;In.SeenK=Low;EGone G=EGone::None;
   for(double T=0;T<ComeMax+2&&G==EGone::None;T+=.05)G=S.Step(.05,In).Gone;
   Check(G==EGone::LetGo,TEXT("SNEAK-STAGED: crouched and still in the dark it is still caught (it steps up to 1.6 m, within its reach)"));
  }
  const FVector2D S0(80,190),Tr(100,190);
  Check(InTheWayFor(FVector2D(100,185.5),S0,Tr,1.)&&!InTheWayFor(FVector2D(100,185.5),S0,Tr,Low)&&InTheWayFor(FVector2D(100,188),S0,Tr,Low),
   TEXT("SNEAK-STAGED: crouched in the dark by the truck it takes the player as in its way only nearer (it may take the can past them)"));
 }
 // Running for the truck with room: it comes and the player is lifted (three seconds, twice at the most, apart); at the truck it is over.
 {
  FS47Pump S;FIn In=Base(38,25.);In.bFull=true;In.bDangerOk=true;Run(S,In,HumSeconds+.2);
  int32 LiftN=0,Come=0,StepsHeld=0;double Held=0;
  for(double T=0;T<7.5;T+=.05)
  {
   In.Player.Y-=4*.05; // away from it, toward the truck's side, 4 m/s
   const bool bWasHeld=S.LiftOn();
   const FOut O=S.Step(.05,In);LiftN+=O.bLift;Come+=O.bCome;Held+=S.LiftOn()?.05:0;StepsHeld+=O.bStep&&bWasHeld;
  }
  const bool bStill=S.Phase()==EPhase::Coming;
  In.bRoof=true;const FOut End=S.Step(.05,In);
  Check(Come==1&&LiftN==MostLifts&&Held>=LiftSeconds+1.&&Held<=MostLifts*LiftSeconds+.2&&StepsHeld==0&&S.Ran()&&bStill&&End.Gone==EGone::Roof&&S.Phase()==EPhase::Done,
   FString::Printf(TEXT("running for the truck: it comes, the player lifted %d times for %.1f s (it does not step while it holds them); under the truck's roof it is over"),LiftN,Held));
  FS47Pump N;FIn I2=Base(38,25.);Run(N,I2,HumSeconds+.2);int32 NoLift=0;
  for(double T=0;T<4;T+=.05){I2.Player.Y-=4*.05;const FOut O=N.Step(.05,I2);NoLift+=O.bLift+O.bCome;}
  Check(NoLift==0,TEXT("running with no room for it (the tier, or the night's danger spent): no lift, it does not come"));
 }
 // In its way at the truck: with room it comes; without, it leaves the can after a while.
 {
  FS47Pump S;FIn In=Base(39,23.5);Run(S,In,HumSeconds+StareSeconds+.5);
  In.Player=In.Truck+FVector2D(1,1);TArray<FOut> Outs;Run(S,In,BlockMax+1,nullptr,&Outs);
  EGone G=EGone::None;bool bTake=false;for(const FOut& O:Outs){bTake|=O.bTake;if(O.Gone!=EGone::None)G=O.Gone;}
  FS47Pump S2;FIn I2=Base(39,23.5);I2.bFull=true;I2.bDangerOk=true;Run(S2,I2,HumSeconds+StareSeconds+.5);
  I2.Player=I2.Truck+FVector2D(1,1);TArray<FOut> O2;Run(S2,I2,.5,nullptr,&O2);bool bCome=false;for(const FOut& O:O2)bCome|=O.bCome;
  Check(G==EGone::Blocked&&!bTake&&S.TookNight()==0&&bCome,TEXT("standing in its way at the truck: with no room it leaves the can after a while; with room it comes"));
 }
 // Never outside a live game, its nights or hours, off foot, with the ground held; the roof ends it; nothing to take, it turns away.
 {
  bool bNone=true;
  for(int32 N=28;N<=46;++N)for(const double H:{21.,21.9,22.,24.,26.9,27.,29.})
  {
   FS47Pump S;FIn In=Base(N,H);In.bForced=false;In.Seed=11;TArray<FOut> O;Run(S,In,1,nullptr,&O);bool bHum=false;for(const FOut& X:O)bHum|=X.bHumStart;
   bNone&=bHum==(HisNight(11,N)&&H>=22&&H<27);
  }
  FS47Pump A;FIn Ia=Base(34,23);Ia.bLive=false;TArray<FOut> Oa;Run(A,Ia,8,nullptr,&Oa);
  FS47Pump B;FIn Ib=Base(34,23);Ib.bOnFoot=false;TArray<FOut> Ob;Run(B,Ib,8,nullptr,&Ob);
  FS47Pump C;FIn Ic=Base(34,23);Ic.bGroundFree=false;TArray<FOut> Oc;Run(C,Ic,8,nullptr,&Oc);
  FS47Pump D;FIn Id=Base(34,23);Id.Player=FVector2D(0,-AtWaterM(0)-1);TArray<FOut> Od;Run(D,Id,8,nullptr,&Od);
  bool bQuiet=true;for(const TArray<FOut>* L:{&Oa,&Ob,&Oc,&Od})for(const FOut& X:*L)bQuiet&=!X.bHumOn&&!X.bAppear;
  FS47Pump R;FIn Ir=Base(34,23);Run(R,Ir,HumSeconds+.2);Ir.bRoof=true;const FOut Or=R.Step(.05,Ir);
  FS47Pump E;FIn Ie=Base(34,23);Ie.bThing=false;TArray<FOut> Oe;Run(E,Ie,HumSeconds+NothingSeconds+.5,nullptr,&Oe);EGone Ge=EGone::None;bool bTurnE=false;for(const FOut& X:Oe){bTurnE|=X.bTurn;if(X.Gone!=EGone::None)Ge=X.Gone;}
  Check(bNone&&bQuiet&&A.Phase()==EPhase::Off&&Or.Gone==EGone::Roof&&!R.Up()&&Ge==EGone::Nothing&&!bTurnE,TEXT("only on its nights 22:00 to 03:00, on foot at the water, with the ground free; the roof ends it; with nothing to take it turns away"));
 }
 // The tape, once a night, through the hum.
 {
  FS47Pump S;FIn In=Base(40,23.);In.bRecording=true;TArray<FOut> O;Run(S,In,HumSeconds+5,nullptr,&O);int32 T=0;for(const FOut& X:O)T+=X.bTape;
  Check(T==1,TEXT("the field recorder through the hum keeps it once"));
 }
 // Its own file: OUTLINE with one kind, MARKS only with three kinds from two nights; it stops there. Kept across a Continue.
 {
  FS47Pump S;const bool b1=S.Box(EBox::Shape,34)&&!S.Box(EBox::Shape,35)&&S.Stage()==1;
  S.Box(EBox::Ground,34);S.Box(EBox::Animals,34);const bool bOne=S.Stage()==1;
  S.Box(EBox::Tape,36);const bool bMarks=S.Stage()==2&&S.Kinds()==4;
  S.DevMet(36,true,FVector2D(3,4));S.FoundHand();S.ReadTally();S.SawBucket(33);S.FoundMud(36);S.Report(36);
  FS47Pump L;L.Load(S47J::Read(S47J::Write(S.Save())));
  Check(b1&&bOne&&bMarks&&L.Stage()==2&&L.BoxNight(EBox::Tape)==36&&L.MetNight()==36&&L.TookNight()==36&&L.HandFound()&&L.TallyRead()&&L.BucketSeen()==33&&L.MudFound(36)&&L.Reported(36)&&FVector2D::Distance(L.Stood(),FVector2D(3,4))<.01,
   TEXT("its own file: OUTLINE with one kind, MARKS with three kinds from two nights; everything keeps across a Continue"));
 }
 // The morning: the mud prints from 06:30 after the meeting for three nights; the can at the bay from the morning after until found.
 {
  const bool bMud=!AfterMeet(34,29.,34)&&AfterMeet(34,30.6,34)&&AfterMeet(35,12.,34)&&AfterMeet(37,10.,34)&&!AfterMeet(38,10.,34)&&!AfterMeet(35,12.,0);
  const bool bCan=!CanAtBay(34,26.,34,0)&&CanAtBay(34,30.6,34,0)&&CanAtBay(36,10.,34,0)&&!CanAtBay(36,10.,34,35)&&!CanAtBay(36,10.,0,0);
  FS47Pump F;F.DevMet(34,true,FVector2D::ZeroVector);F.FoundCan(35);
  Check(bMud&&bCan&&F.CanFound()>=34&&!CanAtBay(36,10.,F.TookNight(),F.CanFound()),TEXT("the morning: the prints where it stood from 06:30 for three nights; the can at the bay from the morning after, until it is found"));
 }
 // The bucket moves every night; the tally's clock is in its hours and never :47; the attention 3 to 6.
 {
  bool bMoves=true,bTallyOk=true,bAtt=true;
  for(int32 Seed=1;Seed<=120;++Seed)
  {
   for(int32 N=SignsFrom+1;N<=LastNight;++N)bMoves&=BucketSpot(Seed,N)!=BucketSpot(Seed,N-1)&&BucketSpot(Seed,N)>=0&&BucketSpot(Seed,N)<=2;
   for(int32 N=S47EarlyJN::WeekFrom(ES47Jn::Pump)-SignsLead+1;N<=S47EarlyJN::WeekTo(ES47Jn::Pump);++N)bMoves&=BucketSpot(Seed,N)!=BucketSpot(Seed,N-1)&&BucketSpot(Seed,N)>=0&&BucketSpot(Seed,N)<=2;
   const int32 Mi=TallyMinutes(Seed);bTallyOk&=Mi>=70&&Mi<=230&&Mi%10==0&&!ClockOf(Mi).Contains(TEXT("47"));
   for(int32 N=FirstNight;N<=LastNight;++N){const double A=AttentionFor(Seed,N);bAtt&=A>=AttentionMin&&A<=AttentionMax;}
  }
  Check(bMoves&&bTallyOk&&bAtt&&ClockOf(100)==TEXT("23:40")&&ClockOf(150)==TEXT("00:30"),TEXT("the bucket is somewhere else each night; the tally book's clock 23:10 to 01:50; the lamp raises their attention by 3 to 6"));
 }
 // The drawn things are there; the rings in order.
 {
  bool bParts=true;
  for(const TCHAR* K:{TEXT("pump_bucket"),TEXT("pump_hand"),TEXT("pump_ripple"),TEXT("pump_mud"),TEXT("pump_can")})bParts&=PartsOf(K).Num()>0;
  Check(bParts&&PartsOf(TEXT("pump_ripple")).Num()==RippleRings*RippleSegs&&PartsOf(TEXT("pump_none")).Num()==0,TEXT("the bucket, the hand on the rim, the rings on the water, the mud and the can are drawn of basic shapes"));
 }
 // The words: when, where, what was there; never what it is, never the account's place.
 {
  FS47Pump S;S.DevMet(34,true,FVector2D::ZeroVector);S.Box(EBox::Shape,34);
  const FString All=HumRecord(TEXT("23:20"),0,false)+HumRecord(TEXT("22:20"),1,true)+DogsRecord(TEXT("23:21"))+SeenRecord(TEXT("23:22"),0,6)+SeenRecord(TEXT("23:22"),1,12)+TurnLine()
   +TookRecord(TEXT("23:30"),false)+TookRecord(TEXT("23:30"),true)+ClawsRecord(TEXT("23:24"),9)+ClawsRecord(TEXT("23:24"),4)+CameRecord(TEXT("23:25"))+LiftRecord(TEXT("23:26"),2)
   +TakenRecord(TEXT("01:50"),0)+TapeRecord(TEXT("23:20"))+HandRecord(TEXT("22:10"))+BucketRecord(TEXT("21:00"),0,false)+BucketRecord(TEXT("21:00"),2,true)+TallyRecord(0,100)+TallyRecord(1,150)
   +MudRecord(TEXT("10:00"),0,true)+MudRecord(TEXT("23:50"),1,false)+CanRecord(TEXT("11:00"))+ReportRecord(34,0,S);
  Check(Plain(All)&&TallyRecord(0,100).Contains(TEXT("TROUGH 23:40"))&&ReportRecord(34,0,S).Contains(TEXT("OUTLINE"))&&ReportRecord(34,0,S).Contains(TEXT("carried off")),TEXT("the records say when, where and what was there to see, and name nothing"));
 }
 return OK;
}
