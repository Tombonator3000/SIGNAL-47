#include "S47Exposed.h"
#include "S47NightRhythm.h"
#include "S47Sneak.h"
#include "HAL/IConsoleManager.h"

// SCEN-CE5-20261121: the pure parts of scenario H and of the exposed night (S47Exposed.h). The world's part is S47ExposedPlay.cpp.
namespace S47ExposedLocal
{
 TAutoConsoleVariable<int32> CvCe5(TEXT("s47.scen.CE5"),1,TEXT("Scenario H, the lights that count (ALIEN_SCENARIOS_20261121): 1 on some nights from 15 to 30, from ten at night, the one who shines stands in its own light at the playa east of the Baca lease (or Saucer Rock, or the array), its pips in groups on the radio; the flashlight flashed 2 to 6 times at it is flashed back the same count and it comes a step nearer; the first answer is the night's CE-5 and makes the night exposed (s47.scen.Exposed); never takes anyone. 0 as before."));
 TAutoConsoleVariable<int32> CvExposed(TEXT("s47.scen.Exposed"),1,TEXT("The exposed night (Tom, 21 November): 1 an answer to their lights makes the rest of the night exposed until 06:00: attention held at 50 or more, the figures drawn more often and sooner, the dread ladder seen step by step (the control room's light, the truck's headlights and the cattle, the figure at the beam's edge, the prints round the player, the figure on the roof, the tall one at the peak, the morning's prints and ring); the night's one danger and the taking gate unchanged. 0 as before."));
 constexpr uint32 SaltPlace=0x43453550u,SaltNight=0x4345354eu,SaltFirst=0x43453546u;
 bool Plain(const FString& Text)
 {
  const FString L=Text.ToLower();
  for(const TCHAR* W:{TEXT("taken"),TEXT("47"),TEXT("alien"),TEXT("cosmic"),TEXT("creature"),TEXT("ufo"),TEXT("visitor"),TEXT("abduct"),TEXT("tall one")})if(L.Contains(W))return false;
  return true;
 }
}

// ---------------------------------------------------------------- scenario H
const TCHAR* const FS47Ce5Lights::Places[3]={TEXT("land:playa"),TEXT("saucer_rock"),TEXT("array")};
bool FS47Ce5Lights::Enabled(){return S47ExposedLocal::CvCe5.GetValueOnGameThread()!=0;}
FString FS47Ce5Lights::PlaceFor(int32 Seed)
{
 const float R=FS47NightRhythm::Roll(Seed,1,S47ExposedLocal::SaltPlace);
 return Places[R<.6f?0:R<.8f?1:2];
}
bool FS47Ce5Lights::ItsNight(int32 Seed,int32 Night)
{
 if(!NightOpen(Night))return false;
 const int32 First=FirstNight+FMath::Min(2,int32(FS47NightRhythm::Roll(Seed,1,S47ExposedLocal::SaltFirst)*3.f));
 return Night==First||FS47NightRhythm::Roll(Seed,Night,S47ExposedLocal::SaltNight)<NightShare;
}
double FS47Ce5Lights::NearFor(double SeenK){return S47Sneak::ScenNearM(NearM,SeenK);}
double FS47Ce5Lights::StandoffFor(int32 Answers){return FMath::Max(MinM,FirstStandM-StepM*FMath::Max(0,Answers));}
const TCHAR* FS47Ce5Lights::PhaseName(EPhase InP)
{
 switch(InP){case EPhase::Off:return TEXT("off");case EPhase::Waiting:return TEXT("waiting");case EPhase::Shining:return TEXT("shining");case EPhase::Gone:return TEXT("gone");case EPhase::Done:return TEXT("done");}
 return TEXT("off");
}
const TCHAR* FS47Ce5Lights::GoneName(EGone G)
{
 switch(G){case EGone::None:return TEXT("none");case EGone::Stared:return TEXT("stared at, not answered");case EGone::Approached:return TEXT("come at");case EGone::Left:return TEXT("left");
  case EGone::Unseen:return TEXT("never seen");case EGone::Ground:return TEXT("the ground taken by something else");}
 return TEXT("none");
}
void FS47Ce5Lights::Down(FOut& O,EGone Why)
{
 if(!bUp)return;
 bUp=false;O.Gone=Why;UpFor=SeenFor=UnseenFor=TapeFor=0;Cool=ComeBackSeconds;
 // Stared at or come at, or left: tonight is over for it. Unseen: it may stand again.
 P=Why==EGone::Unseen||Why==EGone::Ground?EPhase::Waiting:EPhase::Done;
}
FS47Ce5Lights::FOut FS47Ce5Lights::Step(double Dt,const FIn& In)
{
 FOut O;
 if(!FMath::IsFinite(Dt)||Dt<0)Dt=0;
 if(In.Night!=StepNight){StepNight=In.Night;AnswersTonight=0;bSeenTonight=false;Cool=0;if(bUp){bUp=false;}P=EPhase::Off;}
 const bool bOpen=Enabled()&&In.bLive&&(In.bForced||(ItsNight(In.Seed,In.Night)&&HourOpen(In.Hour)));
 if(!bOpen){if(bUp)Down(O,EGone::Ground);P=EPhase::Off;return O;}
 if(P==EPhase::Done)return O;
 if(P==EPhase::Off)P=EPhase::Waiting;
 if(!bUp)
 {
  Cool=FMath::Max(0.,Cool-Dt);
  if(Cool<=0&&In.bOutside&&In.bGroundFree&&In.PlaceM<=AppearM){bUp=true;P=EPhase::Shining;O.bAppear=true;UpFor=SeenFor=UnseenFor=0;PipT=0;}
  return O;
 }
 UpFor+=Dt;
 if(!In.bGroundFree){Down(O,EGone::Ground);return O;}
 // The pips in groups while it stands, every PipEvery seconds.
 PipT-=Dt;if(PipT<=0){PipT=PipEvery;O.bPip=true;}
 if(In.bSeen)
 {
  if(!bSeenTonight){bSeenTonight=true;++SeenCount;O.bSeenNow=true;}
  SeenFor+=Dt;UnseenFor=0;
 }
 else UnseenFor+=Dt;
 if(In.Flashes>=2&&In.FigureM<=SeenM&&(In.bSeen||SeenFor>0))
 {
  O.Answer=FMath::Clamp(In.Flashes,2,6);O.bFirstAnswer=AnswersTonight==0;
  ++AnswersTonight;if(AnswerNight!=In.Night)AnswerNight=In.Night;
  SeenFor=0; // answered: it does not blink out on the stare's clock
 }
 if(In.bRecording){TapeFor+=Dt;if(TapeFor>=TapeSeconds&&TapedNight!=In.Night){TapedNight=In.Night;O.bTape=true;}}
 if(In.FigureM<NearFor(In.SeenK)){Down(O,EGone::Approached);return O;} // SCEN-SNEAK-20261201: nearer for a body low and dark
 if(In.PlaceM>LeaveM){Down(O,EGone::Left);return O;}
 if(AnswersTonight==0&&SeenFor>=StareSeconds){Down(O,EGone::Stared);return O;}
 if(!bSeenTonight&&UnseenFor>=UnseenSeconds){Down(O,EGone::Unseen);return O;}
 return O;
}
S47J::FObj FS47Ce5Lights::Save() const
{
 auto O=S47J::New();
 if(SeenCount>0)S47J::Set(O,TEXT("seen"),SeenCount);
 if(AnswerNight>0)S47J::Set(O,TEXT("answered"),AnswerNight);
 if(TapedNight>0)S47J::Set(O,TEXT("taped"),TapedNight);
 return O;
}
void FS47Ce5Lights::Load(const S47J::FObj& O)
{
 Reset();
 if(!O.IsValid())return;
 SeenCount=FMath::Clamp(S47J::Int(O,TEXT("seen")),0,1000);AnswerNight=FMath::Clamp(S47J::Int(O,TEXT("answered")),0,1000);TapedNight=FMath::Clamp(S47J::Int(O,TEXT("taped")),0,1000);
}
FString FS47Ce5Lights::PlaceWords(const FString& PlaceId)
{
 if(PlaceId==TEXT("saucer_rock"))return TEXT("the flat-top rock west of town");
 if(PlaceId==TEXT("array"))return TEXT("the array");
 return TEXT("the playa east of the Baca lease");
}
FString FS47Ce5Lights::SeenRecord(const FString& PlaceId,const FString& Clock,double Metres)
{
 return FString::Printf(TEXT("At %s, out by %s, something stood in a light of its own about %.0f yards off, tall and thin, pale blue-green, the ground round it lit and no shadow under it. Three small lights hung over it. The walkie picked up pips in groups, two, three, five, and a gap."),*Clock,*PlaceWords(PlaceId),Metres*1.0936);
}
FString FS47Ce5Lights::TapeRecord(const FString& Clock){return FString::Printf(TEXT("At %s the field recorder was running while it stood there. The tape has the pips in groups, the same as the receiver takes."),*Clock);}
FString FS47Ce5Lights::OutRecord(const FString& Clock,EGone Why)
{
 if(Why==EGone::Stared)return FString::Printf(TEXT("At %s, while I held the camera on it, it was not there any more. The light went out last."),*Clock);
 if(Why==EGone::Approached)return FString::Printf(TEXT("At %s I walked out to it. Ten yards off there was only the dust, and it was cold."),*Clock);
 return FString::Printf(TEXT("At %s, walking away, the light behind me went out. I did not see it go."),*Clock);
}

// ---------------------------------------------------------------- the exposed night
bool FS47Exposed::Enabled(){return S47ExposedLocal::CvExposed.GetValueOnGameThread()!=0;}
const TCHAR* FS47Exposed::StepName(int32 S)
{
 static const TCHAR* const N[]={TEXT("none"),TEXT("echo"),TEXT("lights"),TEXT("beam"),TEXT("prints"),TEXT("roof"),TEXT("peak"),TEXT("morning")};
 return S>=0&&S<=Steps?N[S]:TEXT("none");
}
double FS47Exposed::FromHour(int32 S)
{
 static const double F[]={0,0,22.,23.,24.,25.,26.,30.};
 return S>=1&&S<=Steps?F[S]:1e9;
}
double FS47Exposed::UntilHour(int32 S)
{
 static const double U[]={0,0,24.5,25.5,26.,27.,29.,36.};
 return S>=1&&S<=Steps?U[S]:0;
}
void FS47Exposed::Window(int32 S,double& From,double& Until) const
{
 if(S==1){From=StartHour;Until=StartHour+.5;return;}
 From=FMath::Max(FromHour(S),LastAt+GapMinutes/60.);
 Until=FMath::Max(UntilHour(S),From+.75);
 if(S<Steps)Until=FMath::Min(Until,EndHour);
}
void FS47Exposed::Start(int32 Night,double Hour,int32 Pattern,int32 Kind)
{
 Reset();
 ExNight=Night;StartHour=Hour;LastAt=Hour;Pat=FMath::Clamp(Pattern,2,6);KindI=Kind;
}
int32 FS47Exposed::Due(int32 Night,double Hour)
{
 if(!Tonight(Night))return 0;
 for(int32 S=1;S<=Steps;++S)
 {
  if(IsDone(S)||IsSkipped(S))continue;
  double From=0,Until=0;Window(S,From,Until);
  if(Hour>=Until){Skip(S);continue;}
  return Hour>=From?S:0; // in order: the next one waits for this one
 }
 return 0;
}
void FS47Exposed::Done(int32 S,double Hour){if(S>=1&&S<=Steps){DoneMask|=1u<<S;LastAt=FMath::Max(LastAt,Hour);}}
void FS47Exposed::Skip(int32 S){if(S>=1&&S<=Steps)SkipMask|=1u<<S;}
int32 FS47Exposed::DoneCount() const{int32 N=0;for(int32 S=1;S<=Steps;++S)N+=IsDone(S);return N;}
S47J::FObj FS47Exposed::Save() const
{
 auto O=S47J::New();
 if(ExNight<=0)return O;
 S47J::Set(O,TEXT("night"),ExNight);S47J::Set(O,TEXT("from"),StartHour);S47J::Set(O,TEXT("last"),LastAt);S47J::Set(O,TEXT("pattern"),Pat);S47J::Set(O,TEXT("kind"),KindI);
 S47J::Set(O,TEXT("done"),int32(DoneMask));S47J::Set(O,TEXT("skip"),int32(SkipMask));
 if(bStood){S47J::Set(O,TEXT("sx"),StoodX);S47J::Set(O,TEXT("sz"),StoodZ);}
 if(PeakEnd)S47J::Set(O,TEXT("peak"),PeakEnd);
 if(bMorningSeen)S47J::Set(O,TEXT("morning"),true);
 return O;
}
void FS47Exposed::Load(const S47J::FObj& O)
{
 Reset();
 if(!O.IsValid())return;
 ExNight=FMath::Clamp(S47J::Int(O,TEXT("night")),0,100000);StartHour=S47J::Num(O,TEXT("from"));LastAt=S47J::Num(O,TEXT("last"),StartHour);
 Pat=FMath::Clamp(S47J::Int(O,TEXT("pattern"),3),2,6);KindI=FMath::Clamp(S47J::Int(O,TEXT("kind"),4),0,4);
 DoneMask=uint32(S47J::Int(O,TEXT("done")))&0xffu;SkipMask=uint32(S47J::Int(O,TEXT("skip")))&0xffu;
 if(O->HasField(TEXT("sx"))){bStood=true;StoodX=S47J::Num(O,TEXT("sx"));StoodZ=S47J::Num(O,TEXT("sz"));}
 PeakEnd=FMath::Clamp(S47J::Int(O,TEXT("peak")),0,4);bMorningSeen=S47J::Bool(O,TEXT("morning"));
}
FString FS47Exposed::PageText(const FString& Clock,const FString& Place,int32 Pattern)
{
 return FString::Printf(TEXT("At %s, out by %s, I flashed the lamp at its lights %d times. They flashed back %d. Dale says to get inside and stay there. The night does not feel like mine any more."),*Clock,*Place,Pattern,Pattern);
}
FString FS47Exposed::StepLine(int32 S,const FString& Clock,int32 Variant)
{
 switch(S)
 {
 case 1:return Variant==1?FString::Printf(TEXT("%s: the cab lamp in the truck went on and off, the same count. Nobody in it."),*Clock)
  :Variant==2?FString::Printf(TEXT("%s: the walkie beeped the same count by itself."),*Clock)
  :FString::Printf(TEXT("%s: a light in the control room went on and off, the same count. The room was dark and empty."),*Clock);
 case 2:return FString::Printf(TEXT("%s: the truck's headlights came on by themselves and blinked the count. The cattle stood round me in a ring, every head my way."),*Clock);
 case 3:return Variant==2?FString::Printf(TEXT("%s: eyes at the window, close to the glass, and then not."),*Clock)
  :FString::Printf(TEXT("%s: something tall stood at the edge of the light. When I put the lamp on it there was nothing. The next time it was nearer."),*Clock);
 case 4:return Variant==2?FString::Printf(TEXT("%s: knocking on the door, the same count. Nobody when I looked."),*Clock)
  :FString::Printf(TEXT("%s: prints came in the dust round me while I stood there, going round. I did not hear anything walk."),*Clock);
 case 5:return Variant==1?FString::Printf(TEXT("%s: somebody stood on the truck's cab against the stars, not moving. In the lamp, nobody."),*Clock)
  :Variant==2?FString::Printf(TEXT("%s: steps across the roof, slow, and stopping over me."),*Clock)
  :FString::Printf(TEXT("%s: somebody stood on the control room roof against the stars, not moving. In the lamp, nobody."),*Clock);
 case 7:return FString::Printf(TEXT("%s: prints all round the truck, and a ring pressed in the dust where I had stood."),*Clock);
 default:return FString();
 }
}
FString FS47Exposed::PeakLine(int32 End,const FString& Clock)
{
 if(End==2)return FString::Printf(TEXT("%s: it was tall, twenty yards off in the lamp, and it turned its head to me. Then I lost time."),*Clock);
 if(End==3)return FString::Printf(TEXT("%s: it was tall, twenty yards off in the lamp, and it turned its head to me. It came no nearer, and then it was gone."),*Clock);
 if(End==4)return FString();
 return FString::Printf(TEXT("%s: it was tall, twenty yards off in the lamp, and it turned its head to me. I got away from it."),*Clock);
}

bool FS47Exposed::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s exposed: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 using namespace S47ExposedLocal;
 // ---- scenario H ----
 {
  int32 Pl=0,Ro=0,Ar=0;bool bSame=true;
  for(int32 Seed=1;Seed<=400;++Seed){const FString P0=FS47Ce5Lights::PlaceFor(Seed);Pl+=P0==FS47Ce5Lights::Places[0];Ro+=P0==FS47Ce5Lights::Places[1];Ar+=P0==FS47Ce5Lights::Places[2];bSame&=P0==FS47Ce5Lights::PlaceFor(Seed);}
  Check(Pl>Ro&&Pl>Ar&&Ro>40&&Ar>40&&bSame,FString::Printf(TEXT("CE-5 lights: the place is the seed's: the playa %d, Saucer Rock %d, the array %d of 400"),Pl,Ro,Ar));
 }
 {
  bool bWindow=true,bEarly=true;int32 Its=0,Open=0;
  for(int32 Seed=1;Seed<=200;++Seed)
  {
   bool bOne=false;
   for(int32 N=1;N<=40;++N){const bool I=FS47Ce5Lights::ItsNight(Seed,N);bWindow&=!I||(N>=15&&N<=30);if(N>=15&&N<=30){++Open;Its+=I;}if(N>=15&&N<=17)bOne|=I;}
   bEarly&=bOne;
  }
  bool bHours=true;for(double H=17;H<32;H+=.05)bHours&=FS47Ce5Lights::HourOpen(H)==(H>=22&&H<29.5);
  const float Share=float(Its)/Open;
  Check(bWindow&&bEarly&&bHours&&Share>.3f&&Share<.6f,FString::Printf(TEXT("CE-5 lights: its nights only from 15 to 30 (%.0f%%), one of 15 to 17 always; only from 22:00 to 05:30"),Share*100));
 }
 const auto Base=[](int32 Night,double Hour){FS47Ce5Lights::FIn In;In.Seed=5;In.Night=Night;In.Hour=Hour;In.bLive=true;In.bForced=true;In.PlaceM=200;In.FigureM=FS47Ce5Lights::FirstStandM;In.bOutside=true;return In;};
 {
  FS47Ce5Lights C;FS47Ce5Lights::FIn In=Base(16,23);int32 Appear=0,Pips=0;
  for(int32 I=0;I<4;++I){const auto O=C.Step(.05,In);Appear+=O.bAppear;Pips+=O.bPip;}
  In.bSeen=true;const auto S=C.Step(.05,In);
  In.Flashes=3;const auto A=C.Step(.05,In);In.Flashes=0;
  const double Near1=FS47Ce5Lights::StandoffFor(C.Answers());
  In.Flashes=4;const auto B=C.Step(.05,In);In.Flashes=0;
  bool bMin=true;for(int32 K=0;K<20;++K)bMin&=FS47Ce5Lights::StandoffFor(K)>=FS47Ce5Lights::MinM&&FS47Ce5Lights::StandoffFor(K+1)<=FS47Ce5Lights::StandoffFor(K);
  int32 Stared=0;for(int32 I=0;I<800;++I)Stared+=C.Step(.05,In).Gone==FS47Ce5Lights::EGone::Stared;
  Check(Appear==1&&Pips>=1&&S.bSeenNow&&A.Answer==3&&A.bFirstAnswer&&B.Answer==4&&!B.bFirstAnswer&&Near1<FS47Ce5Lights::FirstStandM&&bMin&&Stared==0&&C.Up(),
   TEXT("CE-5 lights: it stands, pips, is seen; a pattern of 3 is answered 3 (the night's first), a 4 answered 4; one step nearer each, never within 16 m; answered, it does not blink out on the stare"));
 }
 {
  FS47Ce5Lights C;FS47Ce5Lights::FIn In=Base(16,23);C.Step(.05,In);In.bSeen=true;int32 Gone=0;
  for(int32 I=0;I<int32(FS47Ce5Lights::StareSeconds/.05)+40;++I)Gone+=C.Step(.05,In).Gone==FS47Ce5Lights::EGone::Stared;
  FS47Ce5Lights N;FS47Ce5Lights::FIn In2=Base(16,23);N.Step(.05,In2);In2.FigureM=5;const bool bNear=N.Step(.05,In2).Gone==FS47Ce5Lights::EGone::Approached;
  FS47Ce5Lights G;FS47Ce5Lights::FIn In3=Base(16,23);In3.bGroundFree=false;const bool bHeld=!G.Step(.05,In3).bAppear;
  FS47Ce5Lights L;FS47Ce5Lights::FIn In4=Base(16,23);In4.bLive=false;const bool bDead=!L.Step(.05,In4).bAppear;
  FS47Ce5Lights E;FS47Ce5Lights::FIn In5=Base(16,23);In5.bForced=false;In5.Hour=21;In5.Seed=1;bool bEarlyNone=true;for(int32 I=0;I<10;++I)bEarlyNone&=!E.Step(.05,In5).bAppear;
  FS47Ce5Lights In1;FS47Ce5Lights::FIn In6=Base(16,23);In6.bOutside=false;const bool bInside=!In1.Step(.05,In6).bAppear;
  FS47Ce5Lights One;FS47Ce5Lights::FIn In7=Base(16,23);One.Step(.05,In7);In7.bSeen=true;In7.Flashes=1;const bool bOneFlash=One.Step(.05,In7).Answer==0;
  // SCEN-SNEAK-20261201 (s47.scen.Sneak): come at to 6 m it is gone standing (and with the rule off), not crouched with the lamp off
  const auto GoneAt6=[&Base](double SeenK){FS47Ce5Lights X;FS47Ce5Lights::FIn Ix=Base(16,23);X.Step(.05,Ix);Ix.FigureM=6;Ix.SeenK=SeenK;return X.Step(.05,Ix).Gone==FS47Ce5Lights::EGone::Approached;};
  const double LowK=S47Sneak::ScenSeen(1,false,.95,true),OffK=S47Sneak::ScenSeen(1,false,.95,false);
  Check(FS47Ce5Lights::NearFor(1.)==FS47Ce5Lights::NearM&&FS47Ce5Lights::NearFor(OffK)==FS47Ce5Lights::NearM&&FS47Ce5Lights::NearFor(LowK)<6&&GoneAt6(1.)&&GoneAt6(OffK)&&!GoneAt6(LowK),
   FString::Printf(TEXT("SCEN-SNEAK: CE-5 lights: come at, it is gone within %.0f m standing, within %.1f m crouched with the lamp off (s47.scen.Sneak 0: %.0f m)"),FS47Ce5Lights::NearM,FS47Ce5Lights::NearFor(LowK),FS47Ce5Lights::NearFor(OffK)));
  Check(Gone==1&&bNear&&bHeld&&bDead&&bEarlyNone&&bInside&&bOneFlash,TEXT("CE-5 lights: stared at and not answered it blinks out once; come at it is gone; never while the ground is held, outside a live night, before 22:00 or indoors; one flash is a lamp switched on, not an answer"));
 }
 {
  FS47Ce5Lights C;FS47Ce5Lights::FIn In=Base(18,23);C.Step(.05,In);In.bSeen=true;C.Step(.05,In);In.Flashes=2;C.Step(.05,In);
  FS47Ce5Lights L;L.Load(S47J::Read(S47J::Write(C.Save())));
  Check(L.AnsweredNight()==18&&L.Seen()==1,TEXT("CE-5 lights: what it keeps survives a Continue"));
  Check(Plain(FS47Ce5Lights::SeenRecord(TEXT("land:playa"),TEXT("23:10"),60))&&Plain(FS47Ce5Lights::TapeRecord(TEXT("23:10")))&&Plain(FS47Ce5Lights::OutRecord(TEXT("23:10"),FS47Ce5Lights::EGone::Stared))&&Plain(FS47Ce5Lights::OutRecord(TEXT("23:10"),FS47Ce5Lights::EGone::Left)),
   TEXT("CE-5 lights: its records name nothing and explain nothing"));
 }
 // ---- the exposed night ----
 {
  FS47Exposed X;X.Start(16,22.3,4,2);
  Check(X.On(16,22.3)&&X.On(16,29.9)&&!X.On(16,30.)&&!X.On(17,22)&&!X.On(15,23)&&X.Pattern()==4&&X.Kind()==2,TEXT("exposed: from the answer until 06:00 of that night, the pattern and the kind kept"));
  FS47Exposed Y;Y.Start(16,23,9,0);FS47Exposed Z;Z.Start(16,23,1,0);
  Check(Y.Pattern()==6&&Z.Pattern()==2,TEXT("exposed: the pattern is 2 to 6"));
  Check(FMath::IsNearlyEqual(FS47Exposed::Boosted(.4),.6)&&FS47Exposed::Boosted(.9)==1.&&FS47Exposed::AttentionFloor==50&&FS47Exposed::WaitScale==.5&&FS47Exposed::RestScale==.5,
   TEXT("exposed: their draw x1.5 (never over 1), their wait and the rest after a meeting halved, the attention held at 50"));
 }
 // The ladder, walked through the night a minute at a time, every step done when due: in order, each once, a gap between.
 {
  FS47Exposed X;X.Start(16,22.1,3,1);TArray<int32> Order;TArray<double> At;bool bOnce=true;
  for(double H=22.1;H<36.5;H+=1./60.)
  {
   const int32 S=X.Due(16,H);
   if(S>0){bOnce&=!Order.Contains(S);Order.Add(S);At.Add(H);X.Done(S,H);}
  }
  bool bOrder=Order.Num()==FS47Exposed::Steps,bGap=true,bWin=true;
  for(int32 I=0;I<Order.Num();++I){bOrder&=Order[I]==I+1;if(I>0&&I<6)bGap&=At[I]-At[I-1]>=FS47Exposed::GapMinutes/60.-1e-6;if(I>0)bWin&=At[I]>=FS47Exposed::FromHour(Order[I])-1e-6;}
  const bool bPeak=Order.Num()>=6&&At[5]>=26.&&At[5]<29.;const bool bDawn=Order.Num()==7&&At[6]>=30.;
  Check(bOrder&&bOnce&&bGap&&bWin&&bPeak&&bDawn,FString::Printf(TEXT("exposed: the ladder in order, each once, %0.f minutes apart at least, each from its hour: %s"),FS47Exposed::GapMinutes,
   *FString::JoinBy(At,TEXT(" "),[](double H){return FString::Printf(TEXT("%02d:%02d"),int32(FMath::Fmod(H,24.)),int32(FMath::Fmod(H*60.,60.)));})));
 }
 // A late answer (01:40) still gets its steps, pressed after it; a step that waits for the player past its window is skipped, the
 // next comes; asleep from 22:30 to 07:00 nothing comes but the morning.
 {
  FS47Exposed X;X.Start(16,25.67,3,1);int32 Came=0;double Last=0;
  for(double H=25.67;H<30.;H+=1./60.){const int32 S=X.Due(16,H);if(S>0){++Came;X.Done(S,H);Last=H;}}
  Check(Came==6&&Last<30.,FString::Printf(TEXT("exposed: answered at 01:40, all six night steps still come before 06:00 (%d)"),Came));
  FS47Exposed W;W.Start(16,22.,3,1);W.Done(1,22.);int32 First=0;
  for(double H=22.;H<30.;H+=1./60.){const int32 S=W.Due(16,H);if(S==3){First=3;break;}}
  Check(W.IsSkipped(2)&&First==3,TEXT("exposed: a step that never finds the player in its window is skipped and the next one comes"));
  FS47Exposed S;S.Start(16,22.2,3,1);S.Done(1,22.2);const int32 Wake=S.Due(16,31.);
  Check(Wake==7&&S.IsSkipped(2)&&S.IsSkipped(6)&&S.DoneCount()==1,TEXT("exposed: asleep through the night, nothing of the ladder but the morning's traces"));
  const int32 None=S.Due(17,23.);
  Check(None==0,TEXT("exposed: nothing on another night"));
 }
 // The rules that do not change: the peak only from night 5 and only while the night's dangerous meeting is still to be had.
 {
  Check(FS47Exposed::PeakMay(16,0,1)&&!FS47Exposed::PeakMay(16,1,1)&&FS47Exposed::PeakMay(23,1,2)&&!FS47Exposed::PeakMay(23,2,2)&&!FS47Exposed::PeakMay(4,0,1)&&!FS47Exposed::PeakMay(1,0,-1),
   TEXT("exposed: the peak is the night's one dangerous meeting (two from night 22), never before night 5"));
 }
 {
  FS47Exposed X;X.Start(19,23.4,5,3);X.Done(1,23.4);X.Done(2,23.7);X.Skip(3);X.bStood=true;X.StoodX=12.5;X.StoodZ=-40;X.PeakEnd=1;
  FS47Exposed L;L.Load(S47J::Read(S47J::Write(X.Save())));
  Check(L.Night()==19&&L.Pattern()==5&&L.Kind()==3&&L.IsDone(1)&&L.IsDone(2)&&L.IsSkipped(3)&&!L.IsDone(4)&&L.bStood&&FMath::IsNearlyEqual(L.StoodX,12.5)&&L.PeakEnd==1,TEXT("exposed: kept across a Continue"));
  FS47Exposed E;E.Load(S47J::Read(S47J::Write(FS47Exposed().Save())));
  Check(E.Night()==0&&!E.On(1,23),TEXT("exposed: an older save has none"));
 }
 {
  bool bPlain=Plain(FS47Exposed::PageText(TEXT("23:10"),TEXT("the playa"),3))&&Plain(FS47Exposed::NowRow())&&Plain(FS47Exposed::DaleLine());
  for(int32 S=1;S<=FS47Exposed::Steps;++S)for(int32 V=0;V<3;++V)bPlain&=Plain(FS47Exposed::StepLine(S,TEXT("01:10"),V));
  for(int32 E=1;E<=3;++E)bPlain&=Plain(FS47Exposed::PeakLine(E,TEXT("02:40")));
  Check(bPlain,TEXT("exposed: its words name nothing and explain nothing"));
 }
 return OK;
}
