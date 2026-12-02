#include "S47ArcadeWakes.h"

#include "Components/PointLightComponent.h"
#include "Engine/Texture2D.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "S47Audio.h"
#include "S47DinerArcade.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47IndoorAudio.h"
#include "S47InvasionArenas.h"
#include "S47InvasionHud.h"
#include "S47Main.h"
#include "S47NightRhythm.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47Rhythm.h"
#include "S47Script.h"
#include "S47SoundExport.h"
#include "S47UI.h"
#include "S47UfoTropes.h"
#include "S47Web.h"
#include "S47WebAudio.h"
#include "TextureResource.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47ArcadeWakes,Log,All);

// ARCADE-WAKES-20261122: see the header. Tom's rules for it: theatrical (a thunk, a picture and a tune, no answer text), a consequence other
// systems read (the note, the night log, the voice that repeats you, the needle, Dale, the morning sheet), no names or anybody's film or
// game in it, no new files (the tune and the jingle are made here; Tom hears them as WAVs from -S47ExportSounds first), no outdoor sound
// indoors (the outdoor bus), nothing made while it runs (its pictures and its tune are made once as it wakes), never a danger.
namespace S47Hap
{
 bool Clean(const FString& Text);
 bool Concluding(const FString& Text);
 double HourOf(double Clock);
 FString ClockText(double Clock);
}

namespace
{
 TAutoConsoleVariable<int32> CVarArcadeWakes(TEXT("s47.town.ArcadeWakes"),1,
  TEXT("ARCADE-WAKES-20261122: 1 the Mesa Diner's arcade cabinet is switched off at the wall from 01:00 to 06:00, and on the seed's one night a week from night 3 it wakes by itself (a scope echoing the bearing and the take's ticks, a soft tune, the high-score table with the player's letters), leaving a field note, the morning sheet's call from the diner and Dale's word; 0 as before (the attract loop all night, no happening). Read when the diner is bound and at each look."),
  ECVF_Default);

 const FName ColorName(TEXT("Color")),MapName(TEXT("Map"));
 const TCHAR* const TuneKey=TEXT("hapArcade");

 // ---- the pictures: chunky pixels as the attract loop's, scanlines through them ----
 using namespace S47ArcadeWakes;
 constexpr int32 Cx=64,Cy=56,Ring=30;
 const FColor Back(2,3,12,255),RingC(30,95,85,255),Tick(60,150,130,255),Needle(120,255,200,255),Trail(40,90,70,255),Blip(255,250,140,255),
  Block(255,190,60,255),BlockOff(36,34,52,255),Ship(90,230,255,255),Title(255,190,60,255),Row(200,140,50,255);
 void Put(TArray<FColor>& Px,int32 X,int32 Y,FColor C){if(X>=0&&X<W&&Y>=0&&Y<H)Px[Y*W+X]=C;}
 void Dot(TArray<FColor>& Px,int32 X,int32 Y,FColor C){Put(Px,X,Y,C);Put(Px,X+1,Y,C);Put(Px,X,Y+1,C);Put(Px,X+1,Y+1,C);}
 // A point R pixels out from the middle at a compass bearing (north up, east right).
 void Out(double Az,double R,int32& X,int32& Y)
 {
  const double A=FMath::DegreesToRadians(Az);
  X=Cx+FMath::RoundToInt32(R*FMath::Sin(A));Y=Cy-FMath::RoundToInt32(R*FMath::Cos(A));
 }
 void Ray(TArray<FColor>& Px,double Az,double From,double To,FColor C){for(double R=From;R<=To;R+=.5){int32 X=0,Y=0;Out(Az,R,X,Y);Put(Px,X,Y,C);}}
 void Scanlines(TArray<FColor>& Px)
 {
  for(int32 Y=1;Y<H;Y+=2)for(int32 X=0;X<W;++X){FColor& C=Px[Y*W+X];C.R=uint8(C.R*7/10);C.G=uint8(C.G*7/10);C.B=uint8(C.B*7/10);}
 }
 // A line of the field camera's 5x7 dots (S47InvasionHud::Glyph), one pixel a dot, from X0 at its top row Y0.
 void Text(TArray<FColor>& Px,int32 X0,int32 Y0,const FString& S,FColor C)
 {
  for(int32 I=0;I<S.Len();++I)if(const uint8* Rows=S47InvasionHud::Glyph(S[I]))
   for(int32 Y=0;Y<7;++Y)for(int32 X=0;X<5;++X)if(Rows[Y]&(0x10>>X))Put(Px,X0+I*6+X,Y0+Y,C);
 }
 int32 TextWide(const FString& S){return S.IsEmpty()?0:6*S.Len()-1;}
 // The scope: its ring with four marks, the small ship in the middle (the attract loop's own), the take's ticks as blocks along the top
 // (a wider space where the take's own pause is), the needle at Az, Trail the one before it, and Lit of the dots out along it.
 TArray<FColor> Scope(const FEcho& E,double Az,double TrailAz,int32 Lit,bool bHold)
 {
  TArray<FColor> Px;Px.Init(Back,W*H);
  for(int32 D=0;D<360;D+=3){int32 X=0,Y=0;Out(D,Ring,X,Y);Put(Px,X,Y,bHold?Tick:RingC);}
  for(int32 D=0;D<360;D+=90)Ray(Px,D,Ring+1,Ring+3,Tick);
  if(TrailAz>-1000)Ray(Px,TrailAz,5,Ring-1,Trail);
  Ray(Px,Az,5,Ring-1,Needle);
  {int32 X=0,Y=0;Out(Az,Ring,X,Y);Dot(Px,X,Y,Needle);}
  static const TCHAR* const Delta[]={TEXT("...#..."),TEXT("..###.."),TEXT(".#####."),TEXT("##.#.##"),TEXT("#..#..#")};
  for(int32 Y=0;Y<5;++Y)for(int32 X=0;Delta[Y][X];++X)if(Delta[Y][X]==TEXT('#'))Put(Px,Cx-3+X,Cy-2+Y,Ship);
  const int32 N=E.Ticks.Num();
  if(N>0)
  {
   double Least=1e9;for(int32 I=1;I<N;++I)Least=FMath::Min(Least,E.Ticks[I]-E.Ticks[I-1]);
   TArray<int32,TInlineAllocator<MostTicks>> At;int32 X=0;
   for(int32 I=0;I<N;++I){if(I>0)X+=E.Ticks[I]-E.Ticks[I-1]>2.2*FMath::Max(Least,.01)?10:6;At.Add(X);}
   const int32 X0=(W-(X+4))/2;
   for(int32 I=0;I<N;++I)for(int32 Y=7;Y<10;++Y)for(int32 Dx=0;Dx<4;++Dx)Put(Px,X0+At[I]+Dx,Y,I<Lit?Block:BlockOff);
   for(int32 I=0;I<FMath::Min(Lit,N);++I){int32 Bx=0,By=0;Out(Az,8.+(Ring-10.)*(I+1)/N,Bx,By);Dot(Px,Bx,By,Blip);}
  }
  Scanlines(Px);
  return Px;
 }
 TArray<FColor> Warm()
 {
  TArray<FColor> Px;Px.Init(Back,W*H);
  for(int32 X=0;X<W;++X){Put(Px,X,47,FColor(210,230,255,255));Put(Px,X,48,FColor(210,230,255,255));Put(Px,X,46,FColor(70,90,130,255));Put(Px,X,49,FColor(70,90,130,255));}
  return Px;
 }
 TArray<FColor> Collapse()
 {
  TArray<FColor> Px;Px.Init(FColor(0,0,0,255),W*H);
  for(int32 Y=45;Y<=50;++Y)for(int32 X=61;X<=66;++X)Put(Px,X,Y,FColor(60,70,90,255));
  Dot(Px,63,47,FColor(230,240,255,255));
  return Px;
 }
 // The table: the player's letters at the top, over the score that stood since last summer and the cabinet's own old ones.
 TArray<FColor> Table(const FString& Letters)
 {
  TArray<FColor> Px;Px.Init(Back,W*H);
  const FString Head=TEXT("HIGH SCORES");
  Text(Px,(W-TextWide(Head))/2,8,Head,Title);
  static const TCHAR* const Old[][2]={{TEXT("RKW"),TEXT("087650")},{TEXT("JMT"),TEXT("061200")},{TEXT("EBS"),TEXT("052850")},{TEXT("LCV"),TEXT("039400")}};
  for(int32 I=0;I<5;++I)
  {
   const FString Line=I==0?FString::Printf(TEXT("1 %s  087660"),*Letters):FString::Printf(TEXT("%d %s  %s"),I+1,Old[I-1][0],Old[I-1][1]);
   Text(Px,(W-TextWide(Line))/2,26+I*12,Line,I==0?Ship:Row);
  }
  Scanlines(Px);
  return Px;
 }
 // A texture of its own (S47Image::FromPixels keeps every picture for the session; these go with the night they were made for).
 UTexture2D* Texture(const TArray<FColor>& Px)
 {
  if(Px.Num()<W*H)return nullptr;
  UTexture2D* T=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8);
  if(!T)return nullptr;
  T->SRGB=true;
  void* Data=T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
  FMemory::Memcpy(Data,Px.GetData(),W*H*sizeof(FColor));
  T->GetPlatformData()->Mips[0].BulkData.Unlock();
  T->UpdateResource();
  return T;
 }

 // ---- the sounds, made here ----
 double HzOf(double Note){return 440.*FMath::Pow(2.,(Note-69.)/12.);}
 // One note into S: Kind 0 a soft one (a sine with a little of its third), 1 a square's odd overtones (the receiver's tick, the jingle).
 void Note(TArray<float>& S,float Hz,double F,double T0,double Dur,double Amp,int32 Kind,double Decay)
 {
  const int32 I0=FMath::Max(0,int32(T0*Hz)),I1=FMath::Min(S.Num(),int32((T0+Dur)*Hz));
  const double Tau=2.*UE_DOUBLE_PI*F;
  for(int32 I=I0;I<I1;++I)
  {
   const double T=(I-T0*Hz)/Hz;
   const double Env=FMath::Min(1.,T/.006)*FMath::Exp(-T*Decay)*FMath::Min(1.,(Dur-T)/.02);
   const double Ph=Tau*T;
   const double V=Kind==0?FMath::Sin(Ph)+.12*FMath::Sin(3*Ph):FMath::Sin(Ph)+FMath::Sin(3*Ph)/3.+FMath::Sin(5*Ph)/5.+FMath::Sin(7*Ph)/7.;
   S[I]+=float(Amp*FMath::Max(0.,Env)*V);
  }
 }
 void Normalise(TArray<float>& S,float Peak)
 {
  float Most=0;for(const float V:S)Most=FMath::Max(Most,FMath::Abs(V));
  if(Most>1e-6f)for(float& V:S)V*=Peak/Most;
 }

 // Dale's word is said once (not saved: a Continue may let him say it once more, as M1-FOLLOW's ring).
 int32 DaleSaidNight=-1;
 FString Key(int32 Night){return FString::Printf(TEXT("%s%d"),KeyPrefix,Night);}
 using FHas=TFunctionRef<bool(const FString&)>;
 FString SheetOf(FHas Has,int32 Night)
 {
  if(!Has(Key(Night)))return FString();
  return TEXT("MESA DINER / The owner phoned at 07:20: the arcade machine out front ran all night. She pulls its plug at one, every night, and wants to know who has been playing it.");
 }
 FString LeadOf(FHas Has,int32 Night,int32 SaidNight,int32& OutNight)
 {
  OutNight=-1;
  for(int32 N=Night-1;N>=FMath::Max(1,Night-2);--N)if(N>SaidNight&&Has(Key(N)))
  {
   OutNight=N;
   // the owner phones the morning after its night: this morning for last night's, yesterday morning for the one before (no call heard)
   return N==Night-1?FString(TEXT("The diner rang me this morning, me, about that game machine of theirs: ran half the night with the plug out, she says. I fix antennas. "))
    :FString(TEXT("The diner rang me yesterday morning, me, about that game machine of theirs: ran half the night with the plug out, she says. I fix antennas. "));
  }
  return FString();
 }
}

// ---------------------------------------------------------------- the rules
bool S47ArcadeWakes::On(){return CVarArcadeWakes.GetValueOnAnyThread()!=0;}
bool S47ArcadeWakes::OffAt(double ClockHour)
{
 if(!FMath::IsFinite(ClockHour))return false;
 const double Hr=FMath::Fmod(FMath::Fmod(ClockHour,24.)+24.,24.);
 return Hr>=OffFrom&&Hr<OffTo;
}
int32 S47ArcadeWakes::WeekNight(int32 Seed,int32 Night)
{
 if(Night<1)return 0;
 const int32 Week=(Night-1)/7,First=FMath::Max(FromNight,Week*7+1),Last=Week*7+7;
 if(First>Last)return 0;
 const int32 Span=Last-First+1;
 return First+FMath::Clamp(int32(FS47NightRhythm::Roll(Seed,Week*7+1,Salt^0x5745454bu)*Span),0,Span-1);
}
bool S47ArcadeWakes::WeekSpent(int32 LastDay,int32 Night){return LastDay>0&&Night>=1&&(LastDay-1)/7==(Night-1)/7;}
void S47ArcadeWakes::AddRow(FS47RhythmData& D)
{
 if(!On()||D.Find(FName(Id)))return;
 FS47RhythmEvent E;E.Id=FName(Id);E.System=TEXT("night");E.bGround=true;E.bEnforce=true;
 E.Level=ES47RhythmLevel::Observation;E.Tier=ES47Allowed::Hint;E.Hours=ES47RhythmHours::Window;E.From=OffFrom;E.To=5.;
 E.PerNight=Usual;E.DrawFrom=DrawFrom;E.DrawTo=DrawFrom+DrawSpan;E.FromDay=FromNight;E.Needs.Add(FName(TEXT("on_foot")));
 D.Events.Add(MoveTemp(E));
}
double S47ArcadeWakes::LenOf(int32 Seed,int32 Night){return 75.+45.*FS47NightRhythm::Roll(Seed,Night,Salt+7u);}
TArray<double> S47ArcadeWakes::TicksOf(const TArray<double>& TakeTicks)
{
 TArray<double> T;
 for(const double X:TakeTicks)if(FMath::IsFinite(X))T.Add(X);
 T.Sort();
 if(T.Num()>MostTicks)T.SetNum(MostTicks);
 if(T.IsEmpty())return T;
 const double First=T[0];for(double& X:T)X-=First;
 if(T.Last()>5.){const double K=5./T.Last();for(double& X:T)X*=K;}
 return T;
}
double S47ArcadeWakes::CycleOf(const FEcho& E)
{
 return SweepFrames*SweepStep+GapSecs+(E.Ticks.IsEmpty()?NoTickSecs:E.Ticks.Last()+.25)+TailSecs;
}
int32 S47ArcadeWakes::FrameAt(const FEcho& E,double Phase)
{
 if(!FMath::IsFinite(Phase)||Phase<0)return WarmFrame;
 const double C=CycleOf(E);
 double P=FMath::Fmod(Phase,C);if(P<0)P+=C;
 const double Sweep=SweepFrames*SweepStep;
 if(P<Sweep)return SweepFirst+FMath::Clamp(int32(P/SweepStep),0,SweepFrames-1);
 const double T=P-Sweep-GapSecs;
 const int32 OnIt=SweepFirst+SweepFrames-1;
 if(T<0)return OnIt;
 if(E.Ticks.IsEmpty())return T<NoTickSecs?OnIt:HoldFrame(E);
 int32 Lit=0;for(const double X:E.Ticks)Lit+=T>=X?1:0;
 if(Lit==0)return OnIt;
 return T<E.Ticks.Last()+.25?TickFirst()+Lit-1:HoldFrame(E);
}
TArray<FColor> S47ArcadeWakes::Picture(const FEcho& E,int32 Frame,const FString& Letters)
{
 if(Frame==WarmFrame)return Warm();
 if(Frame==DownFrame)return Collapse();
 if(Frame>=SweepFirst&&Frame<SweepFirst+SweepFrames)
 {
  // swung round clockwise toward the bearing, forty degrees a frame, the last on it
  const int32 K=Frame-SweepFirst;
  const double At=E.Az-40.*(SweepFrames-1-K);
  return Scope(E,At,K>0?At-40.:-2000.,0,false);
 }
 if(Frame>=TickFirst()&&Frame<HoldFrame(E))return Scope(E,E.Az,-2000.,Frame-TickFirst()+1,false);
 if(Frame==HoldFrame(E))return Scope(E,E.Az,-2000.,E.Ticks.Num(),true);
 return Table(Letters);
}
FString S47ArcadeWakes::LettersOf(const S47InvasionArenas::FRecords& R,bool& bOwn)
{
 bOwn=false;
 bool bEntered=false;
 for(const TPair<FString,S47InvasionArenas::FRecord>& P:R.By)bEntered|=P.Value.Top.Num()>0;
 FString L;
 if(bEntered)for(const TCHAR C:R.LastWho)if(L.Len()<3&&((C>='A'&&C<='Z')||(C>='0'&&C<='9')))L.AppendChar(C);
 if(L.Len()==3){bOwn=true;return L;}
 return TEXT("S47");
}
float S47ArcadeWakes::MarqueeK(double T,bool bCalm)
{
 if(T<.2)return 0.f;
 if(bCalm)return 1.f;
 return T<.45?1.f:T<.75?.15f:1.f;
}
TArray<float> S47ArcadeWakes::Tune(const FEcho& E,float Hz)
{
 TArray<float> S;
 if(Hz<8000)return S;
 const double C=CycleOf(E);
 S.SetNumZeroed(int32(C*Hz));
 // the sweep: eight soft notes, one a frame, of its own (no tune of anybody's); under them two low ones
 static const int32 Mel[SweepFrames]={69,76,72,79,81,76,74,71};
 for(int32 K=0;K<SweepFrames;++K)Note(S,Hz,HzOf(Mel[K]),K*SweepStep,.28,.11,0,5.);
 Note(S,Hz,HzOf(45),0,1.1,.07,1,2.5);Note(S,Hz,HzOf(40),1.2,1.1,.06,1,2.5);
 const double From=SweepFrames*SweepStep+GapSecs;
 if(E.Ticks.Num())
 {
  // the receiver's own tick (the tracking terminal's 1480 Hz on the source) at each of the take's ticks, in its own rhythm, over a low A
  Note(S,Hz,HzOf(45),From,1.4,.05,1,1.8);
  for(const double X:E.Ticks)Note(S,Hz,1480.,From+X,.022,.09,1,0.);
 }
 else{Note(S,Hz,HzOf(64),From,.6,.08,0,3.);Note(S,Hz,HzOf(69),From+.9,.9,.08,0,3.);}
 // the tail: two notes falling, done before the loop comes round (silent at both ends: no click at the seam)
 const double Tail=C-TailSecs;
 Note(S,Hz,HzOf(76),Tail,.5,.07,0,3.);Note(S,Hz,HzOf(69),Tail+.45,.65,.07,0,3.);
 Normalise(S,.55f);
 return S;
}
TArray<float> S47ArcadeWakes::Entry(float Hz)
{
 TArray<float> S;
 if(Hz<8000)return S;
 S.SetNumZeroed(int32(.75*Hz));
 const double Up[]={988.,1319.,1760.};
 for(int32 I=0;I<3;++I)Note(S,Hz,Up[I],I*.08,.06,.1,1,0.);
 Note(S,Hz,1976.,.26,.4,.08,0,4.);
 Normalise(S,.5f);
 return S;
}

// ---------------------------------------------------------------- what it leaves
FString S47ArcadeWakes::Record(const FString& Clock,int32 Outcome,bool bTicks,bool bOwn)
{
 FString T=FString::Printf(TEXT("At %s the arcade cabinet outside the Mesa Diner came on by itself, its screen and the sign over it."),*Clock);
 T+=bTicks?TEXT(" On the screen a line went round and stopped, and dots came up along it one at a time, each with a tick, to a thin little tune.")
  :TEXT(" On the screen a line went round and stopped, the same way every time, to a thin little tune.");
 if(Outcome>=1)T+=TEXT(" It kept going while I stood by it, and when it was done the screen shrank to a dot and the coin door blinked once.");
 else T+=TEXT(" Then it went dark again.");
 if(Outcome>=2)T+=bOwn?TEXT(" At the top of its high-score table: my own three letters."):TEXT(" At the top of its high-score table: three letters I never put there.");
 return T;
}
FString S47ArcadeWakes::DeedOf(int32 Outcome)
{
 return Outcome>=2?FString(TEXT("You read the high scores on the arcade machine outside the diner."))
  :Outcome==1?FString(TEXT("You stood by the arcade machine outside the diner while it played to nobody.")):FString(TEXT("You watched the arcade machine outside the diner play to nobody."));
}
FString S47ArcadeWakes::Thought(bool bOwn,bool bAgain)
{
 if(bAgain)return TEXT("The letters are still at the top.");
 return bOwn?TEXT("Your own three letters, at the top of the table, over the score that stood since last summer. You never put a coin in it.")
  :TEXT("Three letters at the top of the table, over the score that stood since last summer. Nobody plays it at this hour.");
}
FString S47ArcadeWakes::SheetLines(const FS47FreeformSession& F,int32 Night)
{
 if(!On())return FString();
 const FString Line=SheetOf([&F](const FString& K){return F.HasFinding(K);},Night);
 if(!Line.IsEmpty())UE_LOG(LogS47ArcadeWakes,Display,TEXT("S47: arcade_wakes -> morning sheet: the diner's owner on the phone (night %d)"),Night);
 return Line;
}
FString S47ArcadeWakes::SheetToast(int32 Night)
{
 return FString::Printf(TEXT("08:00. The morning sheet for night %d: the Mesa Diner phoned about the arcade machine out front. It is in your notebook."),FMath::Max(1,Night));
}
FString S47ArcadeWakes::DaleLead(const FS47FreeformSession& F,int32 Night)
{
 if(!On())return FString();
 if(DaleSaidNight>=Night)DaleSaidNight=-1; // a new game or a Continue at an earlier night: the static is not saved
 int32 Was=-1;
 return LeadOf([&F](const FString& K){return F.HasFinding(K);},Night,DaleSaidNight,Was);
}
void S47ArcadeWakes::DaleLeadSaid(const FS47FreeformSession& F,int32 Night)
{
 if(!On())return;
 int32 Was=-1;
 if(LeadOf([&F](const FString& K){return F.HasFinding(K);},Night,DaleSaidNight,Was).IsEmpty()||Was<0)return;
 DaleSaidNight=Was;
 UE_LOG(LogS47ArcadeWakes,Display,TEXT("S47: arcade_wakes -> Dale's call: the diner rang him about its machine, night %d"),Was);
}
void S47ArcadeWakes::SheetOwed(FS47FreeformSession& F)
{
 // as a pay does (FS47FreeformSession::Earn): tonight's sheet is armed; one owed from before is printed first
 auto& P=F.NightPay;const int32 N=FS47FreeformSession::NightOf(F.Clock());
 if(P.Night!=N){if(P.Night>0&&P.Night<N)F.StepMorningSheet();P=FS47FreeformSession::FNightPay();P.Night=N;}
}
bool S47ArcadeWakes::Use(US47Main* M)
{
 FS47Happenings* Hp=M&&M->IsFreeform()&&M->Freeform&&M->Freeform->Happenings?M->Freeform->Happenings.Get():nullptr;
 return Hp&&Hp->UseArcade();
}

// ---------------------------------------------------------------- the night happening
double FS47Happenings::ArcadeNow() const
{
 return Arcade.bAudio&&M&&IsValid(M->Audio)&&M->Audio->Ctx.IsValid()?M->Audio->Ctx->CurrentTime():Now.Age;
}
bool FS47Happenings::BeginArcade(bool bForced,FString& Why)
{
 using namespace S47ArcadeWakes;
 const auto No=[&Why](const TCHAR* Text){Why=Text;return false;};
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!M->Player||!M->Web)return No(TEXT("Freeform only"));
 if(!On())return No(TEXT("s47.town.ArcadeWakes is 0"));
 const FString Area=M->Web->Area();
 const FS47ArcadeLive* L=S47DinerArcade::Live();
 // (the refusals about where the player is say so as the framework's do: "no town here" lets the night's draw go to what fits there)
 if(!L||(Area!=TEXT("road")&&Area!=TEXT("diner")))return No(TEXT("no town here: the diner's cabinet is not in this scene"));
 if(S47DinerArcade::Held())return No(TEXT("the cabinet is held already"));
 const double Clock=F->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const FVector Face=L->Screen+L->Out*.35;
 const double Away=AwayFrom(L->At);
 if(!bForced)
 {
  if(Night<FromNight)return No(TEXT("not before night 3"));
  if(!OffAt(S47Hap::HourOf(Clock)))return No(TEXT("the cabinet is not switched off for the night yet"));
  if(HourOfNight(Clock)>=29.)return No(TEXT("too near the morning"));
  if(WeekSpent(LastDays.FindRef(Id),Night))return No(TEXT("it woke once this week already"));
  if(!(SituationNow()&NeedMask(Id)))return No(TEXT("no town here: not in Caliche's street on foot")); // (NeedMask: Caliche's street)
  // in front of the player, or near enough to be heard: a cabinet behind the houses wakes for nobody
  if(!(Seen(Face,StartM,PlaceStartDeg)||(Away>=0&&Away<=HeardM)))return No(TEXT("the cabinet is neither in sight nor in earshot"));
  if(!MayStart(Id))return No(TEXT("the rhythm says not now"));
 }
 // what it plays back: the newest take with extra ticks, and the bearing being chased (the newest live slip from SARO), or the way to SARO
 FEcho E;
 for(int32 I=F->Jobs().Num()-1;I>=0&&E.Ticks.IsEmpty();--I)if(F->Jobs()[I].TraceTicks.Num())E.Ticks=TicksOf(F->Jobs()[I].TraceTicks);
 if(F->Places)
 {
  const FS47Places::FBearing* Best=nullptr;
  for(const FS47Places::FBearing& B:F->Places->Bearings())
  {
   const bool bLive=(B.Until<0||B.Until>Clock)&&!B.bResolved;
   if(!bLive)continue;
   // the array's own slips before a pencilled circle or the truck's finder, then the newest
   const auto Rank=[](const FS47Places::FBearing& X){return (X.bCar||!X.Why.IsEmpty())?0:1;};
   if(!Best||Rank(B)>Rank(*Best)||(Rank(B)==Rank(*Best)&&B.Clock>Best->Clock))Best=&B;
  }
  if(Best){E.Az=Best->Az;E.bSlip=true;}
 }
 double Rx=0,Rz=0;const bool bRoad=RoadOfWorld(L->At,Rx,Rz);
 // UFO-TROPES-20261203 (s47.ufo.DevicesPoint): on a night whose act has a bearing, the needle stops on it, as everything that wakes does
 if(double ActAz=0;bRoad&&S47UfoTropes::DevicesAzFrom(M,Rx,Rz,ActAz)){E.Az=ActAz;E.bSlip=true;}
 if(!E.bSlip)
 {
  double Sx=0,Sz=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,Sx,Sz);
  E.Az=bRoad?FS47Places::AzimuthOf(Rx,Rz,Sx,Sz):0.;
 }
 bool bOwn=false;const FString Letters=LettersOf(S47InvasionArenas::Records(),bOwn);
 // its pictures, made once now and kept with the cabinet's own while it holds it
 TArray<UTexture2D*> Pics;
 for(int32 K=0;K<FrameCount(E);++K){UTexture2D* T=Texture(Picture(E,K,Letters));if(!T)return No(TEXT("its pictures could not be made"));Pics.Add(T);}
 UMaterialInstanceDynamic* Mid=L->ScreenMid.Get();
 if(!Mid)return No(TEXT("no screen"));
 // armed: the ground is its own from here
 Now=FActive();Now.Id=Id;Now.Len=bForced?90.:LenOf(F->Seed(),Night);Now.bForced=bForced;Now.Serial=Serial+1;Now.Clock=Clock;
 Now.Place=TEXT("diner");Now.Title=TEXT("the Mesa Diner");Now.At=L->At;if(bRoad){Now.X=Rx;Now.Z=Rz;}
 Arcade=FArcadeRun();Arcade.Echo=MoveTemp(E);Arcade.bOwn=bOwn;Arcade.Letters=Letters;Arcade.Cab=L;Arcade.bRoad=bRoad;
 S47DinerArcade::Hold(true);
 S47DinerArcade::KeepFrames(Pics);
 Mid->SetTextureParameterValue(MapName,S47DinerArcade::Frame(WarmFrame));Mid->SetVectorParameterValue(ColorName,FLinearColor::Black);
 Arcade.Shown=WarmFrame;
 // the thunk at the wall and the relay, then the loop's first beat once the screen has warmed (its tune made for what it plays back)
 US47Audio* Au=IsValid(M->Audio)?M->Audio.Get():nullptr;
 Arcade.bAudio=Au&&Au->Ctx.IsValid();
 Arcade.Start=ArcadeNow()+WarmSecs;
 if(Arcade.bAudio)
 {
  FS47Sound Thunk;Thunk.At=L->At+FVector(0,.5,0);Thunk.Gain=.32f;Thunk.Rate=.55f;Thunk.Lp=900;Thunk.Dest=TEXT("outdoor");Au->Sfx(TEXT("thudSoft"),Thunk);
  FS47Sound Relay=Thunk;Relay.Gain=.3f;Relay.Rate=.7f;Relay.Lp=0;Relay.When=.12f;Au->Sfx(TEXT("click"),Relay);
  const FString BufKey=FString::Printf(TEXT("arcade:tune:%u"),GetTypeHash(FString::JoinBy(Arcade.Echo.Ticks,TEXT(","),[](double X){return FString::SanitizeFloat(X);})));
  if(!Au->Buf.Contains(BufKey))
  {
   const float Hz=Au->Ctx->SampleRate;const TArray<float> S=Tune(Arcade.Echo,Hz);
   if(S.Num()){TSharedRef<FS47AudioBuffer> B=Au->Ctx->CreateBuffer(1,S.Num(),Hz);FMemory::Memcpy(B->GetChannelData(0),S.GetData(),S.Num()*sizeof(float));Au->Buf.Add(BufKey,B);}
  }
  if(Au->Buf.Contains(BufKey))
  {
   FS47Sound O;O.At=L->Screen;O.Gain=.34f;O.Dest=TEXT("outdoor");O.When=float(WarmSecs);
   Arcade.bLoop=Au->LoopSfx(TuneKey,BufKey,O).IsValid();
   if(Arcade.bLoop)LoopsOn.Add(FString(TuneKey));
  }
 }
 UE_LOG(LogS47ArcadeWakes,Display,TEXT("S47: arcade_wakes armed night %d %s, %.0f m from the player: %d ticks, bearing %.0f (%s), letters %s (%s), %.0f s%s"),
  Night,*S47Hap::ClockText(Clock),Away,Arcade.Echo.Ticks.Num(),Arcade.Echo.Az,Arcade.Echo.bSlip?TEXT("the newest live slip"):TEXT("the way to SARO"),*Letters,bOwn?TEXT("the player's own"):TEXT("none entered"),Now.Len,bForced?TEXT(", F10"):TEXT(""));
 return true;
}
bool FS47Happenings::StepArcade(double Dt)
{
 using namespace S47ArcadeWakes;
 static_cast<void>(Dt);
 auto* F=M?M->Freeform.Get():nullptr;
 const FS47ArcadeLive* L=S47DinerArcade::Live();
 // (the area as Step has just read it, LastArea: no copy of the name every frame)
 if(!F||!L||L!=Arcade.Cab||(LastArea!=TEXT("road")&&LastArea!=TEXT("diner"))){EndArcade(0);return true;}
 UMaterialInstanceDynamic* Mid=L->ScreenMid.Get();
 UMaterialInstanceDynamic* Mq=L->MarqueeMid.Get();
 UMaterialInstanceDynamic* Coin=L->CoinMid.Get();
 UPointLightComponent* Pool=L->Light.Get();
 if(!Mid){EndArcade(0);return true;}
 const bool bCalm=M->Flow&&M->Flow->bCalmFlash;
 const double T=ArcadeNow(),Phase=T-Arcade.Start;
 const double Away=AwayFrom(L->At);
 const auto Show=[&](int32 Frame){if(Frame!=Arcade.Shown)if(UTexture2D* Tex=S47DinerArcade::Frame(Frame)){Mid->SetTextureParameterValue(MapName,Tex);Arcade.Shown=Frame;}};
 // nothing runs on into the morning (05:30, or the day turned after a sleep): it shuts off as it stands
 if(Now.Stage<2&&PlaceOver(Now.Clock,F->Clock()))Now.Len=FMath::Min(Now.Len,Now.Age);
 if(Now.Stage==0)
 {
  // warming: the line on the glass, the marquee catching twice, the pool coming up
  const double Since=Phase+WarmSecs;const float K=float(FMath::Clamp(Since/WarmSecs,0.,1.));
  Show(WarmFrame);
  Mid->SetVectorParameterValue(ColorName,L->ScreenTint*K);
  if(Mq)Mq->SetVectorParameterValue(ColorName,L->MarqueeTint*MarqueeK(Since,bCalm));
  if(Pool)Pool->SetIntensity(L->PoolLumens*K);
  if(Phase>=0){Now.Stage=1;Mid->SetVectorParameterValue(ColorName,L->ScreenTint);if(Mq)Mq->SetVectorParameterValue(ColorName,L->MarqueeTint);if(Pool)Pool->SetIntensity(L->PoolLumens);}
 }
 if(Now.Stage==1)
 {
  Show(T<Arcade.ScoreUntil?ScoreFrame(Arcade.Echo):FrameAt(Arcade.Echo,Phase));
  // seen by its own light (its screen's face, nothing between), or heard: counted once, and the rhythm told
  if(!Now.bSeen)
  {
   // (heard only where the outdoor sounds reach the player: shut in a building the tune is turned down, S47IndoorAudio)
   const TCHAR* How=SeenLit(L->Screen+L->Out*.35,SeenM,PlaceSeenDeg,LitOwn,nullptr)?TEXT("sight"):PlaceHeardAt(Away,HeardM*2.)&&S47IndoorAudio::OutdoorGain()>.3?TEXT("sound"):nullptr;
   if(How){Now.bSeen=true;Noticed(Now.Id,Away,How);if(!Now.bForced&&M->Rhythm)M->Rhythm->Began(FName(*Now.Id));}
  }
  // the player by it: it keeps going, and that is remembered
  if(Away>=0&&Away<KeepM){Now.Len=FMath::Max(Now.Len,FMath::Min(MaxLen,Now.Age+KeepFor));Arcade.Outcome=FMath::Max(Arcade.Outcome,1);}
  if(Now.Age>=Now.Len)
  {
   // shutting off: the tune stops, the screen shrinks to a dot, the marquee and the pool go, the relay clicks
   Now.Stage=2;Arcade.Down=T;
   if(IsValid(M->Audio))
   {
    if(Arcade.bLoop){M->Audio->Stop(TuneKey,.08f);LoopsOn.Remove(FString(TuneKey));Arcade.bLoop=false;}
    FS47Sound Relay;Relay.At=L->At+FVector(0,.5,0);Relay.Gain=.3f;Relay.Rate=.9f;Relay.Dest=TEXT("outdoor");M->Audio->Sfx(TEXT("click"),Relay);
   }
   if(Mq)Mq->SetVectorParameterValue(ColorName,FLinearColor::Black);
   if(Pool)Pool->SetIntensity(0.f);
   Show(DownFrame);
  }
 }
 if(Now.Stage==2)
 {
  const double D=T-Arcade.Down;
  Show(DownFrame);
  Mid->SetVectorParameterValue(ColorName,D<.14?L->ScreenTint:FLinearColor::Black);
  // the coin-door lamp blinks once, a red glow under the coin slots
  if(Coin)Coin->SetVectorParameterValue(ColorName,D>=.35&&D<.75?FLinearColor(1.6f,.18f,.08f):FLinearColor::Black);
  if(D>=DownSecs)EndArcade(Arcade.Outcome);
 }
 return true;
}
bool FS47Happenings::UseArcade()
{
 using namespace S47ArcadeWakes;
 if(Now.Id!=Id||!S47DinerArcade::Held())return false;
 if(Now.Stage!=1)return true; // warming or shutting off: the use is taken, nothing more
 const FS47ArcadeLive* L=S47DinerArcade::Live();
 const double T=ArcadeNow();
 const bool bAgain=Arcade.bScored;
 Arcade.bScored=true;Arcade.Outcome=2;Arcade.ScoreUntil=T+7.;
 Now.Len=FMath::Max(Now.Len,FMath::Min(MaxLen,Now.Age+12.));
 if(!Now.bSeen){Now.bSeen=true;Noticed(Now.Id,L?AwayFrom(L->At):-1.,TEXT("sight"));if(!Now.bForced&&M->Rhythm)M->Rhythm->Began(FName(*Now.Id));}
 // the entry's jingle at the cabinet, once a run, and the player's thought
 if(!bAgain&&L&&IsValid(M->Audio)&&M->Audio->Ctx.IsValid())
 {
  US47Audio* Au=M->Audio.Get();const FString BufKey=TEXT("arcade:entry");
  if(!Au->Buf.Contains(BufKey))
  {
   const float Hz=Au->Ctx->SampleRate;const TArray<float> S=Entry(Hz);
   if(S.Num()){TSharedRef<FS47AudioBuffer> B=Au->Ctx->CreateBuffer(1,S.Num(),Hz);FMemory::Memcpy(B->GetChannelData(0),S.GetData(),S.Num()*sizeof(float));Au->Buf.Add(BufKey,B);}
  }
  if(Au->Buf.Contains(BufKey)){FS47Sound O;O.At=L->Screen;O.Gain=.4f;O.Dest=TEXT("outdoor");Au->Sfx(BufKey,O);}
 }
 if(M->UI)M->UI->Thought(S47ArcadeWakes::Thought(Arcade.bOwn,bAgain),5.f);
 UE_LOG(LogS47ArcadeWakes,Display,TEXT("S47: arcade_wakes: the high-score table, %s at the top%s"),*Arcade.Letters,bAgain?TEXT(" (again)"):TEXT(""));
 return true;
}
void FS47Happenings::KeepArcade(int32 Outcome)
{
 using namespace S47ArcadeWakes;
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!Now.bSeen||Now.bDone)return;
 Now.bDone=true;
 const int32 Night=FS47FreeformSession::NightOf(Now.Clock);
 F->RecordEvidence(Key(Night),S47ArcadeWakes::Record(PlaceClock(Now.Clock),Outcome,Arcade.Echo.Ticks.Num()>0,Arcade.bOwn));
 Deed(S47ArcadeWakes::DeedOf(Outcome));
 // the needle remembers it at the diner for two nights (FS47Places::Use), and the morning sheet has the owner's call
 if(!Now.bForced&&Arcade.bRoad){Past.Add({Now.X,Now.Z,F->Day()});while(Past.Num()>MostPast)Past.RemoveAt(0);}
 S47ArcadeWakes::SheetOwed(*F);
 UE_LOG(LogS47ArcadeWakes,Display,TEXT("S47: arcade_wakes kept as %s (%s)"),*Key(Night),Outcome>=2?TEXT("read its table"):Outcome==1?TEXT("stood by it"):TEXT("from off"));
 M->RequestAutosave();
}
void FS47Happenings::EndArcade(int32 Outcome)
{
 KeepArcade(Outcome);
 // one nobody noticed did not happen for the night: its day is given back (the rhythm was never told it began), as the places' are
 const FString Was=Now.Id;const bool bUnnoticed=!Now.bSeen&&!Now.bForced;
 const int32* Before=LastDays.Find(Was);const int32 Prev=Before?*Before:0;
 EndEvent(Now.bSeen);
 if(bUnnoticed)
 {
  if(Prev>0)LastDays.Add(Was,Prev);else LastDays.Remove(Was);
  UE_LOG(LogS47ArcadeWakes,Display,TEXT("S47: arcade_wakes ended unnoticed: neither its day nor its start is spent"));
 }
}
void FS47Happenings::PutAwayArcade()
{
 if(Arcade.bLoop&&IsValid(M)&&IsValid(M->Audio))M->Audio->Stop(TuneKey,.1f);
 LoopsOn.Remove(FString(TuneKey));
 if(const FS47ArcadeLive* L=S47DinerArcade::Live())
 {
  if(UMaterialInstanceDynamic* Mq=L->MarqueeMid.Get())Mq->SetVectorParameterValue(ColorName,FLinearColor::Black);
  if(UMaterialInstanceDynamic* Mid=L->ScreenMid.Get())Mid->SetVectorParameterValue(ColorName,FLinearColor::Black);
  if(UPointLightComponent* Pool=L->Light.Get())Pool->SetIntensity(0.f);
 }
 S47DinerArcade::Hold(false);
 Arcade=FArcadeRun();
}

// ---------------------------------------------------------------- the sounds as WAVs, for Tom first (-S47ExportSounds)
void S47SoundExport::ArcadeWakesClips(const US47Audio& Live,TArray<FClip>& Out)
{
 using namespace S47ArcadeWakes;
 static const double Ticks[]={9.30,9.48,9.66,9.84,11.40,11.60,11.80,12.00,12.20,12.40,12.60}; // a take's extra ticks (FS47FreeformSession)
 for(const bool bTicks:{true,false})
 {
  FRun R(Live);US47Audio* Au=R.Audio();
  if(!Au||!Au->Ctx.IsValid())continue;
  FEcho E;if(bTicks){TArray<double> Take;for(const double X:Ticks)Take.Add(X);E.Ticks=TicksOf(Take);}
  const float Hz=Au->Ctx->SampleRate;const TArray<float> S=Tune(E,Hz);
  if(S.IsEmpty())continue;
  TSharedRef<FS47AudioBuffer> B=Au->Ctx->CreateBuffer(1,S.Num(),Hz);FMemory::Memcpy(B->GetChannelData(0),S.GetData(),S.Num()*sizeof(float));Au->Buf.Add(TEXT("arcade:tune"),B);
  // four metres in front of the screen, as the game plays it: the thunk and the relay, the warm-up, two rounds of the loop, the relay off
  const FVector At(0,1.4,-4);
  FS47Sound Thunk;Thunk.At=At;Thunk.Gain=.32f;Thunk.Rate=.55f;Thunk.Lp=900;Thunk.Dest=TEXT("outdoor");Au->Sfx(TEXT("thudSoft"),Thunk);
  FS47Sound Relay=Thunk;Relay.Gain=.3f;Relay.Rate=.7f;Relay.Lp=0;Relay.When=.12f;Au->Sfx(TEXT("click"),Relay);
  FS47Sound O;O.At=At;O.Gain=.34f;O.Dest=TEXT("outdoor");O.When=float(WarmSecs);Au->LoopSfx(TuneKey,TEXT("arcade:tune"),O);
  const double Two=WarmSecs+2.*CycleOf(E);
  R.Go(Two);
  Au->Stop(TuneKey,.08f);
  FS47Sound Off=Relay;Off.Rate=.9f;Off.When=0;Au->Sfx(TEXT("click"),Off);
  R.Go(1.2);
  Out.Add({bTicks?TEXT("arcade_wakes_tune"):TEXT("arcade_wakes_tune_noticks"),bTicks
   ?TEXT("ARCADE-WAKES-20261122: the Mesa Diner's arcade cabinet waking in the night, heard 4 m in front of it: the thunk at the wall, two rounds of its loop with a take's extra ticks (four, a pause, seven) as the receiver's 1480 Hz tick, the relay as it shuts off. Made in code (S47ArcadeWakes::Tune), on the outdoor bus.")
   :TEXT("ARCADE-WAKES-20261122: the same with no take's ticks yet (the needle held, two slow notes in their place)."),MoveTemp(R.Pcm)});
 }
 {
  FRun R(Live);US47Audio* Au=R.Audio();
  if(Au&&Au->Ctx.IsValid())
  {
   const float Hz=Au->Ctx->SampleRate;const TArray<float> S=Entry(Hz);
   TSharedRef<FS47AudioBuffer> B=Au->Ctx->CreateBuffer(1,S.Num(),Hz);FMemory::Memcpy(B->GetChannelData(0),S.GetData(),S.Num()*sizeof(float));Au->Buf.Add(TEXT("arcade:entry"),B);
   FS47Sound O;O.At=FVector(0,1.4,-1.2);O.Gain=.4f;O.Dest=TEXT("outdoor");Au->Sfx(TEXT("arcade:entry"),O);
   R.Go(1.);
   Out.Add({TEXT("arcade_wakes_entry"),TEXT("ARCADE-WAKES-20261122: E on the cabinet while it runs, at arm's length: the high-score table's jingle (three square blips up, one soft high note). Made in code (S47ArcadeWakes::Entry)."),MoveTemp(R.Pcm)});
  }
 }
}

// ---------------------------------------------------------------- self-test
bool S47ArcadeWakes::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& What){OK&=B;Lines.Add(FString::Printf(TEXT("%s arcade wakes: %s"),B?TEXT("PASS"):TEXT("FAIL"),*What));};
 // switched off at the wall from one until six
 Check(!OffAt(0.99)&&OffAt(1.)&&OffAt(5.99)&&!OffAt(6.)&&!OffAt(23.)&&OffAt(25.5),TEXT("the cabinet is off at the wall from 01:00 until 06:00"));
 // the seed's one night of a week, from night 3; spent for the rest of its week
 {
  bool bOne=true,bInWeek=true,bSame=true;
  for(int32 Seed=1;Seed<=200;++Seed)for(int32 Week=0;Week<5;++Week)
  {
   int32 Got=0;
   for(int32 N=Week*7+1;N<=Week*7+7;++N)if(WeekNight(Seed,N)==N)++Got;
   const int32 Pick=WeekNight(Seed,Week*7+1);
   bOne&=Got==1;bInWeek&=Pick>=FMath::Max(FromNight,Week*7+1)&&Pick<=Week*7+7;bSame&=WeekNight(Seed,Week*7+7)==Pick;
  }
  Check(bOne&&bInWeek&&bSame&&WeekSpent(10,13)&&!WeekSpent(10,15)&&!WeekSpent(0,4)&&WeekSpent(3,7)&&!WeekSpent(7,8),
   TEXT("one night a week by the seed, never before night 3, and once it has woken that week is spent"));
 }
 // its rhythm row, in code: the hint tier's hours from one to five, from night 3, an observation, the night system's; the file's own kept
 {
  FS47RhythmData D;AddRow(D);
  const FS47RhythmEvent* E=D.Find(FName(Id));
  const bool bRow=E&&E->System==TEXT("night")&&E->Level==ES47RhythmLevel::Observation&&E->Tier==ES47Allowed::Hint&&E->FromDay==FromNight&&E->From==1.&&E->To==5.
   &&E->DrawFrom==DrawFrom&&E->DrawTo>E->DrawFrom&&E->DrawTo<=28.&&E->bEnforce;
  FS47RhythmData Two=D;AddRow(Two);
  Check(!On()||(bRow&&Two.Events.Num()==D.Events.Num()),TEXT("its row in code until director.json has one, added once"));
 }
 // its loop: the sweep, the ticks in the take's own rhythm, the needle held; the pictures sized and the needle where the bearing is
 {
  FEcho E;{TArray<double> Take={9.30,9.48,9.66,9.84,11.40,11.60,11.80,12.00,12.20,12.40,12.60};E.Ticks=TicksOf(Take);}E.Az=90.;
  const double C=CycleOf(E),Sweep=SweepFrames*SweepStep;
  bool bOrder=FrameAt(E,-.1)==WarmFrame&&FrameAt(E,0)==SweepFirst&&FrameAt(E,Sweep-.01)==SweepFirst+SweepFrames-1&&FrameAt(E,Sweep+GapSecs+.01)==TickFirst()
   &&FrameAt(E,Sweep+GapSecs+E.Ticks.Last()+.01)==TickFirst()+E.Ticks.Num()-1&&FrameAt(E,C-.05)==HoldFrame(E)&&FrameAt(E,C+.01)==SweepFirst;
  int32 Lit=0;for(double P=0;P<C;P+=.005)Lit=FMath::Max(Lit,FrameAt(E,P)-TickFirst()+1);
  Check(E.Ticks.Num()==11&&E.Ticks[0]==0.&&FMath::IsNearlyEqual(E.Ticks.Last(),3.3,1e-6)&&bOrder&&Lit==HoldFrame(E)-TickFirst()+1&&FrameCount(E)==ScoreFrame(E)+1,
   FString::Printf(TEXT("the loop sweeps, lights the take's eleven ticks one by one in their own time and holds the needle (%.2f s a round)"),C));
  FEcho None;None.Az=0;
  Check(FrameAt(None,SweepFrames*SweepStep+GapSecs+.5)==SweepFirst+SweepFrames-1&&FrameAt(None,CycleOf(None)-.1)==HoldFrame(None)&&TicksOf({20.,1.,9.}).Num()==3&&TicksOf({20.,1.,9.}).Last()<=5.+1e-9,
   TEXT("with no take's ticks the needle holds; a long take is squeezed into five seconds"));
  const TArray<FColor> East=Picture(E,SweepFirst+SweepFrames-1,TEXT("ABC")),North=Picture(None,SweepFirst+SweepFrames-1,TEXT("ABC"));
  const auto Bright=[](const TArray<FColor>& Px,int32 X,int32 Y){const FColor C0=Px[Y*W+X];return C0.G>200;};
  bool bEast=false,bNorth=false;
  for(int32 X=Cx+10;X<Cx+Ring;++X)bEast|=Bright(East,X,Cy)||Bright(East,X,Cy-1)||Bright(East,X,Cy+1);
  for(int32 Y=Cy-Ring+1;Y<Cy-10;++Y)bNorth|=Bright(North,Cx,Y)||Bright(North,Cx-1,Y)||Bright(North,Cx+1,Y);
  bool bSized=true;for(int32 K=0;K<FrameCount(E);++K)bSized&=Picture(E,K,TEXT("S47")).Num()==W*H;
  Check(bSized&&bEast&&bNorth,TEXT("every picture is 128 by 96, the needle points east at 90 and north at 0"));
  // the tune: one round long, silent at the seam, a tick heard at each of the take's ticks
  const float Hz=48000.f;const TArray<float> S=Tune(E,Hz);
  float Most=0;for(const float V:S)Most=FMath::Max(Most,FMath::Abs(V));
  float Ends=FMath::Abs(S[0]);for(int32 I=0;I<int32(.004*Hz);++I)Ends=FMath::Max(Ends,FMath::Abs(S[S.Num()-1-I]));
  bool bTicks=true;
  for(const double X:E.Ticks)
  {
   const int32 At=int32((Sweep+GapSecs+X+.008)*Hz);float Here=0;for(int32 I=At;I<At+int32(.006*Hz)&&I<S.Num();++I)Here=FMath::Max(Here,FMath::Abs(S[I]));
   bTicks&=Here>.05f;
  }
  const TArray<float> J=Entry(Hz);
  Check(S.Num()==int32(C*Hz)&&Most<=.56f&&Most>.3f&&Ends<.01f&&bTicks&&J.Num()>0&&J.Num()<int32(Hz),FString::Printf(TEXT("the tune is one round, under 0.56, silent at its seam (%.4f), with the receiver's tick on every tick; the jingle under a second"),Ends));
 }
 // the marquee catches twice, never more than three swells a second, steady with calm flashes
 {
  int32 Swells=0;float Prev=0;for(double T=0;T<1.;T+=.01){const float K=MarqueeK(T,false);if(K>.5f&&Prev<=.5f)++Swells;Prev=K;}
  Check(Swells==2&&MarqueeK(.1,true)==0.f&&MarqueeK(.5,true)==1.f&&MarqueeK(2.,false)==1.f,TEXT("the marquee catches twice as it wakes (the strobe rule), steady with calm flashes"));
 }
 // the letters: the player's own from INVASION once any were entered, else S47
 {
  S47InvasionArenas::FRecords None;bool bOwn=true;
  const FString A=LettersOf(None,bOwn);const bool bNone=A==TEXT("S47")&&!bOwn;
  S47InvasionArenas::FRecords Mine;S47InvasionArenas::FEntry En;En.Score=1200;En.Wave=3;En.Who=TEXT("KDR");Mine.By.FindOrAdd(TEXT("saro")).Top.Add(En);Mine.LastWho=TEXT("KDR");
  const FString B=LettersOf(Mine,bOwn);
  Check(bNone&&B==TEXT("KDR")&&bOwn,TEXT("the table's top letters are the player's own from INVASION, else S47"));
 }
 // the words: plain, nothing named, nothing concluded; the night's record and the morning's sheet and Dale's word only once it was noticed
 {
  TArray<FString> Said;
  for(int32 Out=0;Out<=2;++Out)for(const bool bT:{false,true})for(const bool bO:{false,true})Said.Add(Record(TEXT("01:40"),Out,bT,bO));
  for(int32 Out=0;Out<=2;++Out)Said.Add(DeedOf(Out));
  TSet<FString> Kept={Key(4)};
  const auto Has0=[](const FString&){return false;};
  const auto Has1=[&Kept](const FString& K){return Kept.Contains(K);};
  int32 Was=-1,Was2=-1,Was0=-1,WasLate=-1;
  const FString Sheet=SheetOf(Has1,4),Lead=LeadOf(Has1,5,-1,Was),Again=LeadOf(Has1,6,Was,Was2),Late=LeadOf(Has1,6,-1,WasLate);
  Said.Add(Sheet);Said.Add(Lead);Said.Add(Late);Said.Add(SheetToast(4));Said.Add(Thought(false,false));Said.Add(Thought(true,false));
  FString Bad;bool bAll=true;
  for(const FString& T:Said)
  {
   const bool bOk=!T.IsEmpty()&&S47Script::LintText(T).IsEmpty()&&S47Hap::Clean(T)&&!S47Hap::Concluding(T)&&!T.Contains(TEXT("light"));
   if(!bOk)Bad+=T.Left(50)+TEXT(" | ");
   bAll&=bOk;
  }
  Check(bAll&&Record(TEXT("01:40"),0,true,false).StartsWith(TEXT("At 01:40 ")),TEXT("every record, deed and line passes the lint, names nothing and starts with its clock ")+Bad);
  Check(SheetOf(Has0,4).IsEmpty()&&LeadOf(Has0,5,-1,Was0).IsEmpty()&&!Sheet.IsEmpty()&&SheetOf(Has1,5).IsEmpty()&&!Lead.IsEmpty()&&Was==4&&Again.IsEmpty(),
   TEXT("the morning sheet has the owner's call for its night, Dale says it once on the next evening's call, nothing when it was not noticed"));
  // ARCADE-WAKES review: a call he could not pass on the next evening is yesterday morning's the evening after, not this morning's
  Check(Lead.Contains(TEXT("this morning"))&&WasLate==4&&Late.Contains(TEXT("yesterday morning"))&&!Late.Contains(TEXT("this morning"))&&SheetToast(4).Contains(TEXT("night 4"))&&!SheetToast(4).Contains(TEXT("$")),
   TEXT("Dale's word says this morning the evening after, yesterday morning the evening after that; a sheet with only the call on it names the call, no pay"));
 }
 return OK;
}
