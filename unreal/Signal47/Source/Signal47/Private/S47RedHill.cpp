#include "S47RedHill.h"
#include "S47AlienAgenda.h"
#include "S47NightRhythm.h"
#include "S47Sneak.h"
#include "HAL/IConsoleManager.h"
#include "Math/RandomStream.h"
#include <limits>

// SCEN-REDHILL-20261122: the pure part of scenario M (S47RedHill.h). The world's part is S47RedHillPlay.cpp.
namespace S47RedHillLocal
{
 TAutoConsoleVariable<int32> CvRedHill(TEXT("s47.scen.RedHill"),1,TEXT("Scenario M, the red light on the ridge (ALIEN_SCENARIOS_20261121): 1 on some nights from 35 to 45 (and with s47.scen.EarlyJN two or three of week two), 22:00 to 03:00, a red point pulsing like a heartbeat on the high ground east of the Baca lease (or Saucer Rock, or the cairn), a stripe of dead grass up the slope, and at the top a tall hovering figure with a red face going round in a sweet sickening mist: the mist brings a sickness that puts the player down after 40 s (lost time), its middle may take them (the shared gate); 0 the scenario never runs, exactly as before."),ECVF_Default);
 TAutoConsoleVariable<int32> CvNausea(TEXT("s47.scen.RedHillNausea"),1,TEXT("Scenario M's sickness on the player while they are in the red mist: 1 on (short, and it passes when they walk out of it), 0 none: no sick tint on the picture, no breath or dark edges (the warnings too: they keep the held light and the low tone), no heavy legs. The colour going out of the picture while it looks at the player is its look, not the sickness, and stays; the rule and its time still run."),ECVF_Default);
 constexpr uint32 SaltPlace=0x52483150u,SaltNight=0x5248314eu,SaltFirst=0x52483146u,SaltDir=0x52483144u,SaltAngle=0x52483141u,SaltStripe=0x52483153u;
 const FVector2D SaroRoad(31,-281); // SARO's middle, road-local (the way the player comes from)
 double Smooth(double X){const double C=FMath::Clamp(X,0.,1.);return C*C*(3.-2.*C);}
 double AbsHours(int32 Night,double Hour){return Night*24.+Hour;}
}

const TCHAR* const FS47RedHill::Places[3]={TEXT("land:far_east"),TEXT("saucer_rock"),TEXT("cairn")};

bool FS47RedHill::Enabled(){return S47RedHillLocal::CvRedHill.GetValueOnGameThread()!=0;}
bool FS47RedHill::Nausea(){return S47RedHillLocal::CvNausea.GetValueOnGameThread()!=0;}

FString FS47RedHill::PlaceFor(int32 Seed)
{
 // The doc's place first: the bench under the east rim in three games of five, Saucer Rock or the cairn in one each.
 const float R=FS47NightRhythm::Roll(Seed,1,S47RedHillLocal::SaltPlace);
 return Places[R<.6f?0:R<.8f?1:2];
}
double FS47RedHill::OrbitFor(const FString& PlaceId)
{
 // Clear of Saucer Rock's cap and its ring of stones, clear of the cairn's stones; on the open bench a little wider than its height.
 return PlaceId==TEXT("saucer_rock")?9.:PlaceId==TEXT("cairn")?6.:7.;
}
bool FS47RedHill::ItsNight(int32 Seed,int32 Night,bool bEarly)
{
 // SCEN-JN-EARLY-20261122: in week two the seed's few nights (S47EarlyJN), with s47.scen.EarlyJN; after the month as before.
 if(S47EarlyJN::InWeek(ES47Jn::RedHill,Night))return bEarly&&S47EarlyJN::EarlyNight(ES47Jn::RedHill,Seed,Night);
 if(Night<FirstNight||Night>LastNight)return false;
 const int32 First=FirstNight+FMath::Min(2,int32(FS47NightRhythm::Roll(Seed,1,S47RedHillLocal::SaltFirst)*3.f));
 return Night==First||FS47NightRhythm::Roll(Seed,Night,S47RedHillLocal::SaltNight)<S47AlienAgenda::CryptidShare(NightShare,Night); // (AGENDA2-20261124: raised in the gap 31-35, S47AlienAgenda::CryptidShare; as before with s47.alien.Agenda 0)
}
double FS47RedHill::PulseK(double Phase)
{
 if(!FMath::IsFinite(Phase))return .12;
 const double Ph=FMath::Fmod(FMath::Fmod(Phase,1.)+1.,1.);
 const auto Peak=[](double X,double C,double W){return FMath::Max(0.,1.-FMath::Abs(X-C)/W);};
 return .12+.88*FMath::Max(Peak(Ph,.07,.11),.55*Peak(Ph,.30,.10));
}
FVector2D FS47RedHill::FarApparent(const FVector2D& Player,const FVector2D& Top,double& OutFrac)
{
 const FVector2D To=Top-Player;const double D=To.Size();
 if(D<=FarMaxM||D<1){OutFrac=1;return Top;}
 OutFrac=FarMaxM/D;
 return Player+To*OutFrac;
}
FVector2D FS47RedHill::StripeDir(int32 Seed,const FVector2D& Top)
{
 FVector2D D=S47RedHillLocal::SaroRoad-Top;
 D=D.Size()>1?D/D.Size():FVector2D(0,-1);
 const double A=(double(FS47NightRhythm::Roll(Seed,1,S47RedHillLocal::SaltStripe))-.5)*.8; // the seed's, within 23 degrees of SARO's way
 const double C=FMath::Cos(A),S=FMath::Sin(A);
 return FVector2D(D.X*C-D.Y*S,D.X*S+D.Y*C);
}
FVector2D FS47RedHill::StripeSegAt(int32 Seed,const FVector2D& Top,int32 Seg)
{
 const int32 K=FMath::Clamp(Seg,0,StripeSegs-1);
 return Top+StripeDir(Seed,Top)*(StripeFromM+(K+.5)*StripeSegM);
}
bool FS47RedHill::StripeShown(int32 StripeNight,int32 Night,double Hour)
{
 using namespace S47RedHillLocal;
 if(StripeNight<=0)return false;
 const double Now=AbsHours(Night,Hour);
 // From ten on its night until the end of the second night after (the morning after, and the next, by daylight).
 return Now>=AbsHours(StripeNight,FromHour)&&Now<AbsHours(StripeNight,32.)+StripeDays*24.;
}
FQuat FS47RedHill::SlopeTilt(const FVector& From,const FVector& To)
{
 const FVector Flat(To.X-From.X,0,To.Z-From.Z);const double Run=Flat.Size();
 if(Run<.01)return FQuat::Identity;
 const FVector F=Flat/Run;
 const double Rise=FMath::Atan2(To.Y-From.Y,Run);
 // About the level way's right hand (F x up): a positive angle lifts F toward up.
 return FQuat(FVector(-F.Z,0,F.X),Rise);
}
float FS47RedHill::SourceK(bool bUpNow,double InUpFor,int32 InMetNight,int32 Night,double Hour)
{
 if(bUpNow)return float(.05+.55*FMath::Clamp(InUpFor/90.,0.,1.));
 if(InMetNight<=0)return 0.f;
 const double Since=(Night-InMetNight)*24.+Hour-UntilHour; // hours since three in the morning of the night it was there
 if(Since>36.||Night<InMetNight)return 0.f;
 const double K=.22*FMath::Pow(.5,FMath::Max(0.,Since)/12.);
 return K<.01?0.f:float(K);
}
TArray<FS47RedHill::FPatch> FS47RedHill::StripeParts(int32 Seg)
{
 // SCEN-JN-LOOK-20261122 (d173, M's 04-stripe-in-the-lamp: «big flat yellow cards on the ground»): it was six boards a pace wide and 3 cm
 // thick, pale tan, lit flat by the lamp, each standing off the hollows (a segment lies on its slope as a whole). Now the ground itself is
 // marked: scorched blots end to end, ellipsoids so flat that their rims go into the ground with no edge to catch the lamp, darker than the
 // land so the stripe reads burnt by night and by day; on them the dead grass laid down along the line, short straw-coloured stalks
 // leaning either way; and the dead insects, more near the top (segment 0).
 TArray<FPatch> Out;
 FRandomStream R(int32(7919u*uint32(FMath::Clamp(Seg,0,99)+3)+11u));
 constexpr int32 Blots=6,Stalks=12;
 for(int32 I=0;I<Blots;++I)
 {
  FPatch Pa;Pa.bBall=true;const double Z=-StripeSegM*.5+(I+.5)*StripeSegM/Blots;
  Pa.At=FVector(R.FRandRange(-.14f,.14f),.002,Z+R.FRandRange(-.25f,.25f));
  Pa.Size=FVector(R.FRandRange(.55f,.8f),.026,StripeSegM/Blots*R.FRandRange(1.05f,1.3f));
  Pa.Yaw=R.FRandRange(-.12f,.12f);Pa.Colour=I%2?0x2c241au:0x40362au;
  Out.Add(Pa);
 }
 for(int32 I=0;I<Stalks;++I)
 {
  FPatch St;const double Z=-StripeSegM*.5+(I+R.FRandRange(.1f,.9f))*StripeSegM/Stalks;
  St.At=FVector(R.FRandRange(-.3f,.3f),.016,Z);
  St.Size=FVector(R.FRandRange(.03f,.055f),.01,R.FRandRange(.28f,.55f));
  St.Yaw=(R.FRand()<.5f?-1.:1.)*R.FRandRange(.12f,.6f);St.Colour=I%3?0x6a5c3eu:0x857451u;
  Out.Add(St);
 }
 // The dead insects, more of them near the top (segment 0).
 const int32 Bugs=FMath::Max(2,7-Seg);
 for(int32 I=0;I<Bugs;++I)
 {
  FPatch B;B.bBall=true;B.Colour=0x17130eu;
  B.At=FVector(R.FRandRange(-.35f,.35f),.03,R.FRandRange(-4.6f,4.6f));
  B.Size=FVector(R.FRandRange(.025f,.04f),.018,R.FRandRange(.035f,.055f));
  Out.Add(B);
 }
 return Out;
}

const TCHAR* FS47RedHill::PhaseName(EPhase InP)
{
 switch(InP){case EPhase::Off:return TEXT("off");case EPhase::Waiting:return TEXT("waiting");case EPhase::Far:return TEXT("far");case EPhase::Up:return TEXT("up");case EPhase::Done:return TEXT("done");}
 return TEXT("off");
}
const TCHAR* FS47RedHill::EndName(EEnd E)
{
 switch(E){case EEnd::None:return TEXT("none");case EEnd::Hour:return TEXT("the hour");case EEnd::Faint:return TEXT("went down in the mist");case EEnd::Taken:return TEXT("taken from the middle");
  case EEnd::Spared:return TEXT("let go, nothing counted");case EEnd::Ground:return TEXT("the ground taken by something else");case EEnd::Left:return TEXT("walked away");case EEnd::Indoors:return TEXT("under a roof");}
 return TEXT("none");
}

void FS47RedHill::NewNight(int32 Seed,int32 Night)
{
 StepNight=Night;bUp=false;P=EPhase::Waiting;Warn=0;bPassedTurn=false;
 UpT=SickT=CoreT=WarnLeft=Face=Colour=FarSeenT=ShapeFootT=ShapeCloseT=LampT=GeigerT=0;
 bSeenTonight=bFootTonight=bCloseTonight=bFogTonight=bLampTonight=bGeigerTonight=bLetBeTonight=false;
 OrbitDir=FS47NightRhythm::Roll(Seed,Night,S47RedHillLocal::SaltDir)<.5f?-1.:1.;
 Orbit=double(FS47NightRhythm::Roll(Seed,Night,S47RedHillLocal::SaltAngle))*2.*UE_DOUBLE_PI;
 SweepT=SweepEvery-FirstSweep;
}
void FS47RedHill::Down(FOut& O,EEnd Why)
{
 if(bUp)O.End=Why;
 bUp=false;Warn=0;WarnLeft=0;CoreT=0;Face=0;
 if(Why==EEnd::Faint||Why==EEnd::Taken||Why==EEnd::Spared)DoneN=StepNight;
}

double FS47RedHill::ColourFor(double SeenK){return S47Sneak::ScenNearM(ColourM,SeenK);}

FS47RedHill::FOut FS47RedHill::Step(double Dt,const FIn& In)
{
 using namespace S47RedHillLocal;
 FOut O;
 if(In.Night!=StepNight)NewNight(In.Seed,In.Night);
 const double Dtc=FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.5):0.;
 AgeT+=Dtc;
 // Away from the meeting the sickness passes and the colour comes back.
 const auto Relax=[&]{SickT=FMath::Max(0.,SickT-RecoverRate*Dtc);Colour=FMath::Max(0.,Colour-.6*Dtc);O.Sick=FMath::Clamp(SickT/FaintSeconds,0.,1.);O.Desat=Colour;};
 const bool bOpen=Enabled()&&In.bLive&&(In.bForced||(NightOpen(In.Night)&&ItsNight(In.Seed,In.Night)));
 if(!bOpen)
 {
  Down(O,EEnd::Hour);
  P=!Enabled()||!In.bLive||!(In.bForced||NightOpen(In.Night))?EPhase::Off:EPhase::Waiting;
  Relax();return O;
 }
 if(!HourOpen(In.Hour)){Down(O,EEnd::Hour);P=DoneN==In.Night?EPhase::Done:EPhase::Waiting;Relax();return O;}
 // The stripe is laid at ten on its night, whoever is out there.
 if(StripeN!=In.Night){StripeN=In.Night;O.bStripeLaid=true;}
 if(DoneN==In.Night){Down(O,EEnd::Hour);P=EPhase::Done;Relax();return O;}
 // The light's beat: quicker the sicker the player is; held steady through a warning.
 Beat+=Dtc/Period(SickT/FaintSeconds);
 if(Beat>=1.){Beat-=FMath::FloorToDouble(Beat);if(bUp&&Warn==0)O.bThump=true;}
 O.Pulse=PulseK(Beat);
 if(!In.bOutside){Down(O,EEnd::Indoors);P=EPhase::Waiting;Relax();return O;}
 if(!bUp)
 {
  if(In.TopM<=AppearM&&In.bGroundFree&&In.bTierOk)
  {
   bUp=true;P=EPhase::Up;O.bAppear=true;MetN=In.Night;Face=0;CoreT=0;Warn=0;FarSeenT=0;
  }
  else
  {
   P=EPhase::Far;Relax();
   if(In.TopM>AppearM)
   {
    O.bFar=true;O.bFarLit=O.Pulse>.45;
    FarSeenT=In.bFarSeen?FarSeenT+Dtc:0.;
    if(FarSeenT>=FarSeenSeconds&&FarN!=In.Night){FarN=In.Night;O.bFarSeenNow=true;}
   }
   return O;
  }
 }
 // ---- it is there ----
 if(!In.bGroundFree){Down(O,EEnd::Ground);P=EPhase::Far;Relax();return O;}
 if(In.TopM>LeaveM){Down(O,EEnd::Left);P=EPhase::Far;Relax();return O;}
 UpT+=Dtc;MetN=In.Night;
 // Round the top, and every SweepEvery seconds it stops and turns its collar and its light to the player (in a warning: at once).
 const double Cycle=SweepEvery+2.*SweepTurn+SweepHold;
 SweepT+=Dtc;if(SweepT>=Cycle)SweepT-=Cycle;
 double Want=0;
 if(SweepT>=SweepEvery){const double S=SweepT-SweepEvery;Want=S<SweepTurn?S/SweepTurn:S<SweepTurn+SweepHold?1.:FMath::Max(0.,1.-(S-SweepTurn-SweepHold)/SweepTurn);}
 if(Warn!=0)Want=1;
 Face=Smooth(Want);
 Orbit=FMath::Fmod(Orbit+OrbitDir*2.*UE_DOUBLE_PI/OrbitSeconds*Dtc*(1.-Face)+2.*UE_DOUBLE_PI,2.*UE_DOUBLE_PI);
 // While it looks at them, the colour goes out of the picture.
 // SNEAK-STAGED-20261202: low and dark it makes the player out from less far (ColourFor); turned to them and not making them out, its light
 // passes over them (told once a turn)
 const double Share=FMath::IsFinite(In.SeenK)?FMath::Clamp(In.SeenK,0.,1.):1.;
 const bool bLooks=Face>.85&&In.bSeen&&In.FigureM<=ColourFor(Share);
 if(Face<.5)bPassedTurn=false;
 else if(Face>.85&&!bPassedTurn&&In.bSeen&&Share<1.&&In.FigureM<=ColourM&&!bLooks){bPassedTurn=true;O.bPassedOver=true;}
 Colour=bLooks?FMath::Min(1.,Colour+1.6*Dtc):FMath::Max(0.,Colour-.6*Dtc);
 // Seen, and through the finder: from the foot the outline, close the collar.
 if(In.bSeen&&!bSeenTonight){bSeenTonight=true;++SeenCount;O.bSeenNow=true;}
 ShapeFootT=In.bFinder&&In.bSeen&&In.FigureM>=FootM?ShapeFootT+Dtc:0.;
 if(ShapeFootT>=ShapeSeconds&&!bFootTonight){bFootTonight=true;O.bShapeFoot=true;}
 ShapeCloseT=In.bFinder&&In.bSeen&&In.FigureM<=CloseM?ShapeCloseT+Dtc:0.;
 if(ShapeCloseT>=ShapeSeconds&&!bCloseTonight){bCloseTonight=true;O.bShapeClose=true;}
 // The mist: breathed on foot within FogM of the top. Out of it the sickness passes (it does not follow).
 const double D=In.TopM;
 const bool bInFog=In.bOnFoot&&D<=FogM;
 if(bInFog){SickT+=Dtc;if(!bFogTonight){bFogTonight=true;O.bFogIn=true;}}
 else SickT=FMath::Max(0.,SickT-RecoverRate*Dtc);
 LampT=In.bLamp&&bInFog?LampT+Dtc:0.;
 if(LampT>=LampSeconds&&!bLampTonight){bLampTonight=true;O.bLampNow=true;}
 GeigerT=In.bGeiger&&In.bOnFoot&&D<=GeigerNearM&&In.GeigerDose>=GeigerReads?GeigerT+Dtc:0.;
 if(GeigerT>=GeigerSeconds&&!bGeigerTonight){bGeigerTonight=true;O.bGeigerNow=true;}
 // The two warnings, each 1.5 s in light and sound before what it warns of: the middle (taken) and the sickness (down).
 const bool bCore=In.bOnFoot&&D<=CoreM;
 if(Warn==0)
 {
  CoreT=bCore?CoreT+S47Sneak::ScenNoticeDt(Dtc,Share):0.; // (SNEAK-STAGED-20261202: at the pace it makes the player out)
  if(CoreT>=CoreSeconds&&!bLetBeTonight){Warn=2;WarnLeft=WarnSeconds;O.bWarn=true;O.WarnKind=2;Face=1;}
  else if(SickT>=FaintSeconds-WarnSeconds){Warn=1;WarnLeft=WarnSeconds;O.bWarn=true;O.WarnKind=1;}
 }
 else
 {
  WarnLeft-=Dtc;
  const bool bStill=Warn==1?bInFog:(In.bOnFoot&&D<=CoreM*1.6);
  if(!bStill){Warn=0;CoreT=0;O.bWarnOff=true;}
  else if(WarnLeft<=0)
  {
   if(Warn==2)
   {
    // (SCEN-JN-EARLY-20261122: never a taking before night 22, whatever the gate said: in week two it goes on round)
    if(In.bDangerOk&&In.bTakeOk&&S47EarlyJN::MayTake(In.Night)){O.bTake=true;TakenN=In.Night;Down(O,EEnd::Taken);P=EPhase::Done;}
    else{Warn=0;CoreT=0;bLetBeTonight=true;O.bLetBe=true;}
   }
   else if(In.bDangerOk){O.bFaint=true;FaintN=In.Night;SickT=0;Down(O,EEnd::Faint);P=EPhase::Done;}
   else{SparedN=In.Night;Down(O,EEnd::Spared);P=EPhase::Done;}
  }
 }
 O.Pulse=Warn!=0?1.:PulseK(Beat);
 O.Fog=bUp?.25+.75*Smooth((FogM*2.-D)/(FogM*2.-CoreM)):0.;
 O.Sick=FMath::Clamp(SickT/FaintSeconds,0.,1.);
 O.Desat=Colour;
 return O;
}

S47J::FObj FS47RedHill::Save() const
{
 auto O=S47J::New();
 if(SeenCount>0)S47J::Set(O,TEXT("seen"),SeenCount);
 if(StripeN>0)S47J::Set(O,TEXT("stripe"),StripeN);
 if(MetN>0)S47J::Set(O,TEXT("met"),MetN);
 if(DoneN>0)S47J::Set(O,TEXT("done"),DoneN);
 if(FaintN>0)S47J::Set(O,TEXT("faint"),FaintN);
 if(TakenN>0)S47J::Set(O,TEXT("taken"),TakenN);
 if(SparedN>0)S47J::Set(O,TEXT("spared"),SparedN);
 if(FarN>0)S47J::Set(O,TEXT("far"),FarN);
 return O;
}
void FS47RedHill::Load(const S47J::FObj& O)
{
 Reset();
 if(!O.IsValid())return;
 const auto N=[&O](const TCHAR* K){return FMath::Clamp(S47J::Int(O,K),0,100000);};
 SeenCount=N(TEXT("seen"));StripeN=N(TEXT("stripe"));MetN=N(TEXT("met"));DoneN=N(TEXT("done"));
 FaintN=N(TEXT("faint"));TakenN=N(TEXT("taken"));SparedN=N(TEXT("spared"));FarN=N(TEXT("far"));
}

// ---------------------------------------------------------------- the words
FString FS47RedHill::PlaceWords(const FString& PlaceId)
{
 if(PlaceId==TEXT("saucer_rock"))return TEXT("the high ground by the flat-top rock");
 if(PlaceId==TEXT("cairn"))return TEXT("the rise where the cairn is");
 return TEXT("the ridge out east");
}
FString FS47RedHill::DaleLine(const FString& PlaceId)
{
 return FString::Printf(TEXT("Something red on %s. It comes and goes, slow, like a pulse. It hasn't moved since I first saw it. I wouldn't go up there tonight. Over."),*PlaceWords(PlaceId));
}
FString FS47RedHill::FarRecord(const FString& Clock,const FString& PlaceId)
{
 return FString::Printf(TEXT("At %s a red light on %s, coming and going slow and even, two beats about two seconds apart, like a pulse. It did not move while I watched."),*Clock,*PlaceWords(PlaceId));
}
FString FS47RedHill::StripeRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, in the lamp: a line of dead grass a pace wide, straight up the slope to the top, yellow and dry as if something hot had been drawn up it. Moths and beetles lie dead along it, on their backs."),*Clock);
}
FString FS47RedHill::MorningRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, by daylight: the line of dead grass runs straight up the slope, as if laid with a rule. The insects along it are dead. Nothing else on the hill is disturbed, and there are no prints."),*Clock);
}
FString FS47RedHill::SeenRecord(const FString& Clock,const FString& PlaceId)
{
 return FString::Printf(TEXT("At %s on %s: something tall in a mist, with a red light where a face would be, going slowly round the top without touching the ground. Once it stopped and turned toward me."),*Clock,*PlaceWords(PlaceId));
}
FString FS47RedHill::ShapeFootRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, from the foot of the slope, through the finder: only an outline against the red. Tall, narrow at the top, wide at the bottom. No detail at that distance."),*Clock);
}
FString FS47RedHill::CollarRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, close, through the finder: the head stands up out of something like a wide pointed collar, and the face is the colour of rust. Below, it hangs wide and dark green, like heavy cloth, and does not reach the ground."),*Clock);
}
FString FS47RedHill::GeigerRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, the counter in the mist near the top: it climbed slowly and evenly the whole time I stood there, and did not drop when the light turned away."),*Clock);
}
FString FS47RedHill::LampRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, in the mist my lamp went weak and short. The only light up there was the red one, coming and going."),*Clock);
}
FString FS47RedHill::FaintRecord(const FString& Clock,const FString& WokeClock,int32 Minutes)
{
 return FString::Printf(TEXT("At %s the mist smelled sweet, like burnt sugar and something gone off, and my knees went. When I came round I was lying on the slope and it was %s, about %d minutes I do not have. The light was gone."),*Clock,*WokeClock,Minutes);
}
FString FS47RedHill::SparedRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s the sickness in the mist got so bad I had to sit down. When it passed, the red light was out and the top of the hill was empty."),*Clock);
}
FString FS47RedHill::LetBeRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, in the middle of the mist, it stopped in front of me and the light stood still. Then it went on round, as if I had not been there."),*Clock);
}
FString FS47RedHill::NightLogLine(int32 What,const FString& Clock)
{
 switch(What)
 {
  case 0:return FString::Printf(TEXT("%s: a red light on the high ground, pulsing. It did not move."),*Clock);
  case 1:return FString::Printf(TEXT("%s: walked up into the mist under the red light. A sweet smell. Sick."),*Clock);
  case 2:return FString::Printf(TEXT("%s: went down in the mist on the slope. Lost time."),*Clock);
  default:return FString::Printf(TEXT("%s: in the mist it stopped in front of me, and went on round."),*Clock);
 }
}
bool FS47RedHill::Plain(const FString& Text)
{
 // The words a record may not have (the brief's list, as S47Cairn's): no kind of being, no place of the old account, nothing explained.
 const FString L=Text.ToLower();
 for(const TCHAR* W:{TEXT("taken"),TEXT("47"),TEXT("alien"),TEXT("flatwoods"),TEXT("creature"),TEXT("ufo"),TEXT("visitor"),TEXT("abduct"),TEXT("monster"),TEXT("ghost"),TEXT("west virginia"),TEXT("1952")})if(L.Contains(W))return false;
 return true;
}

// ---------------------------------------------------------------- self-test
bool FS47RedHill::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s red hill: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 // Its nights only within 35 to 45, about NightShare of them, one of 35 to 37 always; 22:00 to 03:00; never in the first month (SCEN-JN-EARLY-
 // 20261122: with s47.scen.EarlyJN 1 also its few of week two; both modes are asked).
 {
  bool bWindow=true,bEarly=true,bBoth=true;int32 Its=0,Open=0;
  for(int32 Seed=1;Seed<=200;++Seed)
  {
   bool bOne=false;
   for(int32 N=1;N<=50;++N)
   {
    const bool H=ItsNight(Seed,N,false),He=ItsNight(Seed,N,true),bWeek2=N>=8&&N<=14;
    bWindow&=!H||(N>=35&&N<=45);if(N>=35&&N<=45){++Open;Its+=H;}if(N>=35&&N<=37)bOne|=H;
    bBoth&=He==(bWeek2?S47EarlyJN::EarlyNight(ES47Jn::RedHill,Seed,N):H)&&ItsNight(Seed,N)==ItsNight(Seed,N,S47EarlyJN::Early())
     &&NightOpen(N,false)==(N>=35&&N<=45)&&NightOpen(N,true)==(bWeek2||(N>=35&&N<=45));
   }
   bEarly&=bOne;
  }
  const float Share=float(Its)/float(FMath::Max(1,Open));
  bool bHours=true;for(double H=17;H<32;H+=.05)bHours&=HourOpen(H)==(H>=22.&&H<27.);
  Check(bWindow&&bEarly&&bHours&&Share>.38f&&Share<.62f,FString::Printf(TEXT("its nights after the month only from 35 to 45 (%.0f%% of them), one of 35 to 37 always; 22:00 to 03:00; s47.scen.EarlyJN 0: none in the month"),Share*100));
  Check(bBoth,TEXT("s47.scen.EarlyJN 1: also its few of week two (S47EarlyJN's), the nights after the month the same; 0: from 35 to 45 only, as before"));
 }
 // The places: the bench under the east rim most often, the other two sometimes; the orbit clear of the rock and the cairn.
 {
  int32 N[3]={0,0,0};for(int32 Seed=1;Seed<=400;++Seed){const FString Pl=PlaceFor(Seed);for(int32 K=0;K<3;++K)N[K]+=Pl==Places[K];}
  Check(N[0]>N[1]&&N[0]>N[2]&&N[1]>0&&N[2]>0&&N[0]+N[1]+N[2]==400&&OrbitFor(TEXT("saucer_rock"))>OrbitFor(TEXT("land:far_east"))&&OrbitFor(TEXT("cairn"))>=5.,
   FString::Printf(TEXT("the places: east bench %d, Saucer Rock %d, cairn %d of 400; it goes round clear of the rock and the stones"),N[0],N[1],N[2]));
 }
 // The beat: two peaks a period (lub-dub), never dark, two seconds calm and quicker when sick.
 {
  int32 Rises=0;bool bFloor=true;double Prev=PulseK(0.);
  for(int32 I=1;I<=2000;++I){const double K=PulseK(I/2000.);bFloor&=K>=.119&&K<=1.0001;if(Prev<=.45&&K>.45)++Rises;Prev=K;}
  Check(Rises==2&&bFloor&&FMath::IsNearlyEqual(Period(0),2.)&&Period(1)<1.&&Period(.5)<Period(0)&&PulseK(NAN)==.12,FString::Printf(TEXT("the light beats twice a period (%d lit blinks), never quite dark, every 2 s calm and quicker with the sickness"),Rises));
 }
 // The far point: on the line to the top, never further than FarMaxM; the top itself when nearer.
 {
  double Frac=0;const FVector2D Top(1700,2200),Saro(31,-281);
  const FVector2D A=FarApparent(Saro,Top,Frac);
  const double Off=FMath::Abs(FVector2D::CrossProduct((A-Saro).GetSafeNormal(),(Top-Saro).GetSafeNormal()));
  double F2=0;const FVector2D B=FarApparent(FVector2D(1600,2000),Top,F2);
  Check(FMath::IsNearlyEqual((A-Saro).Size(),FarMaxM,.5)&&Off<1e-6&&Frac<.4&&B==Top&&F2==1.,FString::Printf(TEXT("the far point from SARO stands %.0f m off on the top's bearing (%.2f of the way); nearer, at the top itself"),(A-Saro).Size(),Frac));
 }
 // The stripe: straight, from the top toward the way the player comes, six segments 12 to 72 m out; shown from ten on its night for two days.
 {
  const FVector2D Top(1700,2200);bool bLine=true,bOut=true;
  const FVector2D Dir=StripeDir(5,Top);
  for(int32 S=0;S<StripeSegs;++S)
  {
   const FVector2D At=StripeSegAt(5,Top,S);const double R=(At-Top).Size();
   bLine&=FMath::Abs(FVector2D::CrossProduct((At-Top)/R,Dir))<1e-6;bOut&=R>StripeFromM&&R<StripeFromM+StripeSegs*StripeSegM;
  }
  const bool bToward=FVector2D::DotProduct(Dir,(FVector2D(31,-281)-Top).GetSafeNormal())>.9;
  const bool bShown=!StripeShown(36,36,21.9)&&StripeShown(36,36,22.)&&StripeShown(36,37,9.)&&StripeShown(36,38,31.)&&!StripeShown(36,39,8.)&&!StripeShown(0,36,23.);
  const TArray<FPatch> P0=StripeParts(0),P5=StripeParts(5),Again=StripeParts(0);
  bool bIn=P0.Num()>6&&P5.Num()>6&&P0.Num()>P5.Num()&&Again.Num()==P0.Num();
  for(int32 I=0;I<P0.Num();++I)bIn&=FMath::Abs(P0[I].At.Z)<=StripeSegM*.5+.3&&FMath::Abs(P0[I].At.X)<.5&&P0[I].At==Again[I].At;
  Check(bLine&&bOut&&bToward&&bShown&&bIn,TEXT("the stripe runs straight down from the top toward SARO's side, 12 to 72 m, more dead insects near the top; there from ten on its night until two nights after"));
  // The tilt lays a segment on its slope, up or down.
  const FQuat Up=SlopeTilt(FVector(0,0,0),FVector(10,1,0)),Dn=SlopeTilt(FVector(0,0,0),FVector(0,-2,10));
  const FVector U=Up.RotateVector(FVector(1,0,0)),Dv=Dn.RotateVector(FVector(0,0,1));
  Check(U.Equals(FVector(10,1,0).GetSafeNormal(),1e-4)&&Dv.Equals(FVector(0,-2,10).GetSafeNormal(),1e-4)&&SlopeTilt(FVector(1,0,1),FVector(1,5,1)).Equals(FQuat::Identity),TEXT("a segment is tilted onto its slope, uphill and downhill"));
 }
 // The counter's source: rising slowly while it is there, what it left the next morning, nothing a day and a half on.
 {
  const float A=SourceK(true,0,36,36,23.),B=SourceK(true,45,36,36,23.),C=SourceK(true,200,36,36,23.);
  const float Mo=SourceK(false,0,36,36,31.5),Day=SourceK(false,0,36,37,14.),Gone=SourceK(false,0,36,38,16.),None=SourceK(false,0,0,36,23.);
  Check(A<B&&B<C&&C<=.61f&&Mo>.12f&&Mo<.22f&&Day<Mo&&Day>0&&Gone==0&&None==0,FString::Printf(TEXT("the counter at the top climbs %.2f -> %.2f -> %.2f while it is there, reads %.2f the morning after, %.2f that afternoon, nothing later"),A,B,C,Mo,Day));
 }
 const auto Base=[](int32 Night)
 {
  FIn I;I.Seed=7;I.Night=Night;I.Hour=23.;I.bLive=true;I.bForced=true;I.TopM=2500;I.bOutside=true;I.bOnFoot=true;I.bGroundFree=true;I.bTierOk=true;I.bDangerOk=true;I.bTakeOk=true;
  return I;
 };
 // Far off: the far point, lit on the beats, seen once a night; the stripe laid at ten; nothing up.
 {
  FS47RedHill S;FIn I=Base(36);I.bFarSeen=true;bool bLaid=false,bLit=false,bDark=false,bFar=true;int32 Seen=0;
  for(int32 K=0;K<60;++K){const FOut O=S.Step(.1,I);bLaid|=O.bStripeLaid;bLit|=O.bFarLit;bDark|=O.bFar&&!O.bFarLit;bFar&=O.bFar&&!O.bAppear;Seen+=O.bFarSeenNow;}
  Check(bLaid&&bLit&&bDark&&bFar&&Seen==1&&S.FarNight()==36&&S.StripeNight()==36&&S.Phase()==EPhase::Far&&!S.Up(),TEXT("far off: the red point drawn, lit on its beats, seen once a night; the stripe laid at ten; nothing comes"));
  FS47RedHill In2;FIn J=Base(36);J.bOutside=false;const FOut O=In2.Step(.1,J);
  Check(!O.bFar&&In2.Phase()==EPhase::Waiting,TEXT("under a roof nothing is drawn"));
  FS47RedHill Early;FIn E=Base(34);E.bForced=false;const FOut Z=Early.Step(.1,E);
  Check(!Z.bFar&&!Z.bStripeLaid&&Early.Phase()==EPhase::Off,TEXT("before night 35 (and after week two, with s47.scen.EarlyJN) it is off, whatever else holds"));
  FS47RedHill Day;FIn Dd=Base(36);Dd.Hour=20.;const FOut Z2=Day.Step(.1,Dd);
  Check(!Z2.bFar&&Day.Phase()==EPhase::Waiting,TEXT("before 22:00 it waits"));
 }
 // Near: it is there within AppearM, goes round the top, stops and turns to the player, the colour goes only while it looks and is seen.
 {
  FS47RedHill S;FIn I=Base(36);I.TopM=300;I.FigureM=300;I.bOnFoot=true;
  FOut O=S.Step(.1,I);
  const bool bAppear=O.bAppear&&S.Up()&&S.Phase()==EPhase::Up;
  bool bTurned=false,bMovedThenStopped=false;double MaxDesatUnseen=0;
  double A0=S.Angle();
  for(int32 K=0;K<200;++K){O=S.Step(.1,I);bTurned|=S.FaceK()>.99;MaxDesatUnseen=FMath::Max(MaxDesatUnseen,O.Desat);}
  // (unseen: no colour lost; and it went round)
  const double Went=FMath::Abs(FMath::UnwindRadians(S.Angle()-A0));
  I.bSeen=true;I.FigureM=60;double MaxDesat=0;int32 SeenNow=0;
  for(int32 K=0;K<200;++K){const double Was=S.Angle();O=S.Step(.1,I);if(S.FaceK()>.99&&FMath::IsNearlyEqual(Was,S.Angle(),1e-9))bMovedThenStopped=true;MaxDesat=FMath::Max(MaxDesat,O.Desat);SeenNow+=O.bSeenNow;}
  Check(bAppear&&bTurned&&Went>.1&&bMovedThenStopped&&MaxDesatUnseen==0&&MaxDesat>.9&&SeenNow==1&&S.Seen()==1,FString::Printf(TEXT("within 600 m it is there and goes round the top (%.2f rad in 20 s), stops to turn to the player, and the colour goes (%.2f) only while it looks at them and is seen; seen once"),Went,MaxDesat));
  FIn Far=I;Far.FigureM=200;Far.TopM=300;double D2=0;FS47RedHill S2;S2.Step(.1,Base(36));for(int32 K=0;K<300;++K){const FOut Q=S2.Step(.1,Far);D2=FMath::Max(D2,Q.Desat);}
  Check(D2==0,TEXT("from beyond 90 m its look takes no colour"));
 }
 // SNEAK-STAGED-20261202: crouched with the lamp off it makes the player out from less far: at 60 m its look takes no colour and passes
 // over them (once a turn); the middle counts slower (taken later); SeenK 1: as before (ColourFor(1) is ColourM to the bit).
 {
  const double Low=S47Sneak::ScenSeen(1,false,0,true);
  FS47RedHill S;FIn I=Base(36);I.TopM=300;I.FigureM=60;I.bSeen=true;I.SeenK=Low;double MaxDesat=0;int32 Passed=0;
  for(int32 K=0;K<400;++K){const FOut O=S.Step(.1,I);MaxDesat=FMath::Max(MaxDesat,O.Desat);Passed+=O.bPassedOver;}
  FS47RedHill U;FIn J=Base(36);J.TopM=300;J.FigureM=60;J.bSeen=true;double UpDesat=0;int32 UpPassed=0;
  for(int32 K=0;K<400;++K){const FOut O=U.Step(.1,J);UpDesat=FMath::Max(UpDesat,O.Desat);UpPassed+=O.bPassedOver;}
  Check(MaxDesat==0&&Passed>=2&&Passed<=3&&UpDesat>.9&&UpPassed==0&&ColourFor(1.)==ColourM&&ColourFor(std::numeric_limits<double>::quiet_NaN())==ColourM&&ColourFor(Low)<60,
   FString::Printf(TEXT("SNEAK-STAGED: at 60 m crouched with the lamp off its look takes no colour and passes over the player (%d turns in 40 s); standing it drains the colour (%.2f)"),Passed,UpDesat));
  double TakeLow=-1,TakeUp=-1;
  for(int32 V=0;V<2;++V)
  {
   FS47RedHill Mid;FIn C=Base(36);C.TopM=3;C.FigureM=7;C.SeenK=V==0?Low:1.;
   for(int32 K=0;K<300;++K){const FOut O=Mid.Step(.1,C);if(O.bTake){(V==0?TakeLow:TakeUp)=K*.1;break;}}
  }
  Check(TakeUp>0&&TakeLow>TakeUp+4,FString::Printf(TEXT("SNEAK-STAGED: in the middle crouched in the dark it is taken later (%.1f s, standing %.1f s)"),TakeLow,TakeUp));
 }
 // The finder: the outline from the foot, the collar close; the lamp in the mist; the counter near the top.
 {
  FS47RedHill S;FIn I=Base(36);I.TopM=120;I.FigureM=120;I.bSeen=true;I.bFinder=true;int32 Foot=0,Close=0,Lamp=0,Gm=0;
  for(int32 K=0;K<20;++K){const FOut O=S.Step(.1,I);Foot+=O.bShapeFoot;Close+=O.bShapeClose;}
  I.TopM=14;I.FigureM=12;I.bLamp=true;I.bGeiger=true;I.GeigerDose=.3;
  for(int32 K=0;K<40;++K){const FOut O=S.Step(.1,I);Foot+=O.bShapeFoot;Close+=O.bShapeClose;Lamp+=O.bLampNow;Gm+=O.bGeigerNow;}
  Check(Foot==1&&Close==1&&Lamp==1&&Gm==1,TEXT("through the finder: the outline from the foot and the collar close, once each; the lamp in the mist (LAMP) and the counter near the top (GEIGER), once each"));
 }
 // The mist: the sickness rises in it, passes out of it; walking out within 40 s ends nothing; the warning comes 1.5 s before and is called off.
 {
  FS47RedHill S;FIn I=Base(36);I.TopM=20;I.FigureM=14;
  int32 Fog=S.Step(.1,I).bFogIn?1:0;double Sick=0;
  for(int32 K=0;K<300;++K){const FOut O=S.Step(.1,I);Fog+=O.bFogIn;Sick=O.Sick;}
  const double At30=Sick;
  I.TopM=80;double After=1;bool bEnd=false;for(int32 K=0;K<200;++K){const FOut O=S.Step(.1,I);After=O.Sick;bEnd|=O.bFaint||O.End!=EEnd::None;}
  Check(Fog==1&&At30>.7&&At30<.8&&After==0&&!bEnd&&S.Up(),FString::Printf(TEXT("in the mist the sickness rises (%.2f at 30 s), down out of it it passes (%.2f), nothing ends: the mist does not follow"),At30,After));
  I.TopM=20;bool bWarn=false,bOff=false;
  for(int32 K=0;K<395;++K){const FOut O=S.Step(.1,I);bWarn|=O.bWarn&&O.WarnKind==1;}
  I.TopM=60;for(int32 K=0;K<5;++K){const FOut O=S.Step(.1,I);bOff|=O.bWarnOff;}
  Check(bWarn&&bOff&&!S.Warning()&&S.Up()&&S.FaintNight()==0,TEXT("the warning of the sickness comes 1.5 s before; stepping out of the mist in it calls it off"));
 }
 // Forty seconds in the mist: the warning, then down (the night's danger, once); without the room for it, let go; nothing more tonight.
 {
  for(int32 V=0;V<2;++V)
  {
   FS47RedHill S;FIn I=Base(36);I.TopM=20;I.FigureM=14;I.bDangerOk=V==0;
   double WarnAt=-1,DownAt=-1,Steady=1;bool bFaint=false;EEnd E=EEnd::None;
   for(int32 K=0;K<600&&E==EEnd::None;++K){const FOut O=S.Step(.1,I);if(O.bWarn)WarnAt=K*.1;if(WarnAt>=0&&O.End==EEnd::None)Steady=FMath::Min(Steady,O.Pulse);bFaint|=O.bFaint;E=O.End;if(E!=EEnd::None)DownAt=K*.1;}
   if(V==0)Check(bFaint&&E==EEnd::Faint&&S.FaintNight()==36&&S.DoneNight()==36&&DownAt>39&&DownAt<41.5&&DownAt-WarnAt>1.3&&DownAt-WarnAt<1.7&&Steady==1.,FString::Printf(TEXT("40 s in the mist: the warning at %.1f s, the light held steady through it (%.2f at its lowest), down at %.1f s (lost time, the night's danger)"),WarnAt,Steady,DownAt));
   else Check(!bFaint&&E==EEnd::Spared&&S.SparedNight()==36&&S.FaintNight()==0,TEXT("with no danger left tonight: let go, nobody down, nothing counted"));
   bool bAgain=false;for(int32 K=0;K<300;++K){const FOut O=S.Step(.1,I);bAgain|=O.bAppear||O.bFar||S.Up();}
   if(V==0)Check(!bAgain&&S.Phase()==EPhase::Done,TEXT("nothing more tonight"));
  }
  FS47RedHill S;FIn I=Base(37);I.TopM=20;S.Step(.1,Base(36));S.LayStripe(36);
  for(int32 K=0;K<5;++K)S.Step(.1,I);
  Check(S.Up(),TEXT("the next night it may come again"));
 }
 // The middle: nine seconds in it, the warning, then taken (gate and danger permitting); without them it goes on round, once.
 {
  for(int32 V=0;V<3;++V)
  {
   FS47RedHill S;FIn I=Base(36);I.TopM=3;I.FigureM=7;I.bDangerOk=V!=1;I.bTakeOk=V!=2;
   double WarnAt=-1,TakeAt=-1;bool bLet=false;int32 Warns=0;EEnd E=EEnd::None;
   for(int32 K=0;K<140&&E==EEnd::None;++K){const FOut O=S.Step(.1,I);if(O.bWarn&&O.WarnKind==2){WarnAt=K*.1;++Warns;}if(O.bTake)TakeAt=K*.1;bLet|=O.bLetBe;E=O.End;}
   if(V==0)Check(TakeAt>0&&E==EEnd::Taken&&S.TakenNight()==36&&WarnAt>8.5&&WarnAt<9.5&&TakeAt-WarnAt>1.3&&TakeAt-WarnAt<1.7,FString::Printf(TEXT("in the middle: the warning at %.1f s, taken at %.1f s (the gate and the night's danger asked)"),WarnAt,TakeAt));
   else Check(TakeAt<0&&bLet&&Warns==1&&S.TakenNight()==0&&S.Up(),V==1?TEXT("the middle with no danger left: it goes on round, once"):TEXT("the middle with the gate shut: it goes on round, once"));
  }
  {
   // SCEN-JN-EARLY-20261122: on a night of week two (10), the night's danger free and the gate's yes: never taken before night 22.
   FS47RedHill W2;FIn J=Base(10);J.TopM=3;J.FigureM=7;J.bDangerOk=true;J.bTakeOk=true;
   bool bTook=false,bLet=false;for(int32 K=0;K<140;++K){const FOut O=W2.Step(.1,J);bTook|=O.bTake;bLet|=O.bLetBe;}
   Check(!bTook&&bLet&&W2.TakenNight()==0&&W2.Up(),TEXT("on a night of week two the middle takes nobody, whatever the gate and the night's danger say: it goes on round"));
  }
  FS47RedHill S;FIn I=Base(36);I.TopM=3;bool bDue=false;for(int32 K=0;K<110;++K){bDue|=S.TakeDue(.1);S.Step(.1,I);}
  Check(bDue,TEXT("the gate is asked only when the warning of the middle ends"));
 }
 // The ground taken, or the player away: it goes, uncounted, and is there again.
 {
  FS47RedHill S;FIn I=Base(36);I.TopM=200;S.Step(.1,I);
  I.bGroundFree=false;const FOut O=S.Step(.1,I);
  Check(O.End==EEnd::Ground&&!S.Up()&&S.DoneNight()==0,TEXT("something else takes the ground: it goes and the night is not spent"));
  I.bGroundFree=true;bool bBack=false;for(int32 K=0;K<5&&!bBack;++K)bBack=S.Step(.1,I).bAppear;
  I.TopM=800;const FOut L=S.Step(.1,I);
  Check(bBack&&L.End==EEnd::Left&&L.bFar==false&&S.Phase()==EPhase::Far,TEXT("and it is there again; walked away past 690 m it goes, the far point again from the next step"));
  FS47RedHill T2;FIn J=Base(36);J.TopM=200;J.bTierOk=false;const FOut Q=T2.Step(.1,J);
  Check(!Q.bAppear&&!T2.Up(),TEXT("not before the night's tier allows a full meeting where the player is"));
 }
 // Off: the cvar.
 {
  IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.scen.RedHill"));
  const int32 Was=Cv?Cv->GetInt():1;
  if(Cv){Cv->Set(0,ECVF_SetByCode);FS47RedHill S;FIn I=Base(36);const FOut O=S.Step(.1,I);Check(!O.bFar&&!O.bStripeLaid&&S.Phase()==EPhase::Off&&!Enabled(),TEXT("s47.scen.RedHill 0: nothing runs"));Cv->Set(Was,ECVF_SetByCode);}
  else Check(true,TEXT("(the cvar is not registered in this run)"));
 }
 // The save: the nights and the sightings, not a meeting under way.
 {
  FS47RedHill S;FIn I=Base(36);I.TopM=20;I.FigureM=14;I.bSeen=true;
  for(int32 K=0;K<450;++K)S.Step(.1,I);
  FS47RedHill L;L.Load(S.Save());
  Check(L.Seen()==1&&L.FaintNight()==36&&L.DoneNight()==36&&L.StripeNight()==36&&L.MetNight()==36&&!L.Up()&&L.Phase()==EPhase::Off,TEXT("the save keeps the nights and the sightings, not a meeting under way"));
 }
 // The words: plain, no kind named, no old account's place, the clock in them.
 {
  bool bPlain=true;
  for(const FString& Pl:{FString(TEXT("land:far_east")),FString(TEXT("saucer_rock")),FString(TEXT("cairn"))})bPlain&=Plain(DaleLine(Pl))&&Plain(FarRecord(TEXT("22:40"),Pl))&&Plain(SeenRecord(TEXT("23:10"),Pl));
  for(const FString& R:{StripeRecord(TEXT("22:50")),MorningRecord(TEXT("07:40")),ShapeFootRecord(TEXT("23:00")),CollarRecord(TEXT("23:05")),GeigerRecord(TEXT("23:06")),LampRecord(TEXT("23:07")),
   FaintRecord(TEXT("23:20"),TEXT("23:50"),30),SparedRecord(TEXT("23:20")),LetBeRecord(TEXT("23:12")),NightLogLine(0,TEXT("22:40")),NightLogLine(1,TEXT("23:00")),NightLogLine(2,TEXT("23:20")),NightLogLine(3,TEXT("23:12"))})bPlain&=Plain(R)&&R.Len()>30;
  Check(bPlain&&FarRecord(TEXT("22:40"),TEXT("cairn")).Contains(TEXT("22:40"))&&!Plain(TEXT("a UFO")),TEXT("the records are plain: no kind of being named, no old account's place, nothing explained"));
 }
 return OK;
}
