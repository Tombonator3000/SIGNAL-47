// HIVE-MARK-20261203: see the header.
#include "S47HiveMark.h"
#include "HAL/IConsoleManager.h"
#include "S47HiveAuthor.h"

namespace S47HiveMarkLocal
{
 using S47HiveMark::EStage;
 using S47HiveMark::EChannel;
 TAutoConsoleVariable<int32> MkCvOn(TEXT("s47.hive.Mark"),1,TEXT("HIVE-MARK-20261203 (Tom 2 Dec 23:13: the Hive's lure on TUNE needs a graphic identity that does not belong; TOTAL-PAKKE.md 2): 1 the Hive's one mark (three equal beats and a fourth too early, off the line) is drawn and keyed in its channels by the week: the TUNE zoom's sidebands, the waterfall, the TUNED figure, the OPS log's foreign line, the craft's lamps. Never explained, never paid, never 47, within a budget a night. 0: no channel draws it, everything as before."));
 TAutoConsoleVariable<int32> MkCvOnly(TEXT("s47.hive.MarkOnly"),-1,TEXT("HIVE-MARK-20261203 (dev, pictures for Tom): a channel number (0 the TUNE zoom, 1 the waterfall, 2 the TUNED figure, 3 the OPS line, 7 the lamps) is drawn every night on the Hive's acts past the budget, the others not at all. -1: off."));
 uint32 MkMix(uint32 V){V^=V>>16;V*=0x7feb352du;V^=V>>15;V*=0x846ca68bu;return V^(V>>16);}
 double MkRoll(int32 Seed,int32 Night,uint32 Salt){return double(MkMix(uint32(Seed)*2654435761u^MkMix(uint32(Night)*40503u+0x4d41524bu)^Salt)%100000u)/100000.;}
 constexpr int32 ReceiverGroup=0;
 int32 MkBits(uint32 V){int32 N=0;for(;V;V&=V-1)++N;return N;}
 void WeekSpan(int32 Week,int32& First,int32& Last){First=Week<=1?1:Week==2?8:Week==3?15:22;Last=Week<=1?7:Week==2?14:Week==3?21:27;}
 // the player noticing, once a channel a night (the session's)
 int32 NoticedNight=0;uint32 NoticedTonight=0;
 int32 SaidNight=0;uint32 SaidTonight=0;
 uint32 SessionN=1;
}

bool S47HiveMark::On(){return S47HiveMarkLocal::MkCvOn.GetValueOnAnyThread()!=0;}
int32 S47HiveMark::OnlyChannel(){const int32 V=S47HiveMarkLocal::MkCvOnly.GetValueOnAnyThread();return V>=0&&V<int32(EChannel::Count)?V:-1;}
S47HiveMark::EStage S47HiveMark::StageFor(int32 Night)
{
 if(Night>=30)return EStage::Complete;
 if(Night>=28)return EStage::Missing;
 if(Night>=22)return EStage::FourthIsYou;
 if(Night>=15)return EStage::FourthFirst;
 if(Night>=8)return EStage::Fourth;
 return EStage::Three;
}
const TCHAR* S47HiveMark::StageName(EStage S)
{
 static const TCHAR* const N[]={TEXT("three"),TEXT("the fourth"),TEXT("the fourth first"),TEXT("the fourth is you"),TEXT("the fourth missing"),TEXT("complete")};
 return N[FMath::Clamp(int32(S),0,5)];
}
const TCHAR* S47HiveMark::ChannelName(EChannel C)
{
 static const TCHAR* const N[]={TEXT("tune"),TEXT("waterfall"),TEXT("readout"),TEXT("ops"),TEXT("printer"),TEXT("notebook"),TEXT("ground"),TEXT("lights"),TEXT("dogs"),TEXT("sound"),TEXT("photo"),TEXT("phone"),TEXT("dash"),TEXT("dishes")};
 static_assert(UE_ARRAY_COUNT(N)==int32(EChannel::Count),"a name for every channel");
 return int32(C)<int32(EChannel::Count)?N[int32(C)]:TEXT("none");
}
int32 S47HiveMark::Group(EChannel C)
{
 switch(C)
 {
 case EChannel::TuneZoom:case EChannel::Waterfall:case EChannel::Sound:return S47HiveMarkLocal::ReceiverGroup;
 case EChannel::Lights:case EChannel::Dash:return 1; // the craft's lamps and the dash's pulse are the one light
 default:return 2+int32(C);
 }
}
bool S47HiveMark::TextChannel(EChannel C){return C==EChannel::OpsLine||C==EChannel::Printer;}
int32 S47HiveMark::WeekOneNight(int32 Seed){return S47HiveMarkLocal::MkRoll(Seed,0,0x57314e54u)<.5?6:7;}
bool S47HiveMark::QuietNight(int32 Seed,int32 Night)
{
 using namespace S47HiveMarkLocal;
 if(Night<8||Night>27)return false;
 const int32 Week=Night>=22?4:Night>=15?3:2;
 int32 First=0,Last=0;WeekSpan(Week,First,Last);
 const int32 N=Last-First+1;
 const int32 A=First+FMath::Min(N-1,int32(MkRoll(Seed,Week,0x51544131u)*N));
 const int32 B=First+(A-First+1+FMath::Min(N-2,int32(MkRoll(Seed,Week,0x51544132u)*(N-1))))%N;
 return Night==A||Night==B;
}
int32 S47HiveMark::Cap(EStage S)
{
 switch(S){case EStage::Three:return 1;case EStage::Fourth:return 2;case EStage::FourthFirst:return 3;case EStage::FourthIsYou:case EStage::Missing:return 4;default:return 16;}
}
bool S47HiveMark::Budget(EChannel C,int32 Night,int32 Seed,uint32 ShownTonight)
{
 using namespace S47HiveMarkLocal;
 if(Night<1||Night>30||int32(C)>=int32(EChannel::Count))return false;
 const uint32 Bit=1u<<int32(C);
 if(ShownTonight&Bit)return true;
 const EStage S=StageFor(Night);
 if(S==EStage::Three&&Night!=WeekOneNight(Seed)&&Group(C)!=ReceiverGroup)return false;
 // never both text channels before night 29
 if(TextChannel(C)&&Night<29)for(int32 I=0;I<int32(EChannel::Count);++I)if(I!=int32(C)&&TextChannel(EChannel(I))&&(ShownTonight&(1u<<I)))return false;
 uint32 Groups=0;
 for(int32 I=0;I<int32(EChannel::Count);++I)if(ShownTonight&(1u<<I))Groups|=1u<<Group(EChannel(I));
 if(S==EStage::Three){if(Group(C)==ReceiverGroup)return true;Groups&=~(1u<<ReceiverGroup);} // (the week-one three is the background, not the mark)
 if(Groups&(1u<<Group(C)))return true;
 return MkBits(Groups)<Cap(S);
}
S47HiveMark::FMark S47HiveMark::ForWith(bool bOn,int32 Only,EChannel C,int32 Night,int32 Seed,bool bHiveAct,bool bLure,uint32 ShownTonight,int32 NoticedN)
{
 using namespace S47HiveMarkLocal;
 FMark Mk;
 Mk.Stage=StageFor(Night);
 static constexpr float Strength[]={.15f,.5f,.7f,.9f,.6f,1.f};
 Mk.Strength=Strength[FMath::Clamp(int32(Mk.Stage),0,5)];
 Mk.bMirror=Mk.Stage==EStage::FourthFirst;
 Mk.bOnPlayer=Mk.Stage==EStage::FourthIsYou;
 if(!bOn||!bHiveAct||Night<1||Night>30||int32(C)>=int32(EChannel::Count))return Mk;
 if(Only>=0){Mk.bShow=int32(C)==Only;return Mk;}
 switch(Mk.Stage)
 {
 case EStage::Three:
  if(Group(C)!=ReceiverGroup&&!(Night==WeekOneNight(Seed)&&(C==EChannel::OpsLine||C==EChannel::Photo)))return Mk;
  break;
 case EStage::Fourth:if(!bLure)return Mk;break;        // an honest sign: sent to be found
 case EStage::FourthFirst:if(bLure)return Mk;break;    // the rule turned: the lures lose it, the acts carry it first
 default:break;
 }
 if(QuietNight(Seed,Night))
 {
  // the Hive leans where the player looked (at most .3 of its quiet nights)
  const bool bLean=NoticedN>=2&&MkRoll(Seed,Night,0x4c45414eu+uint32(C))<.3;
  if(!bLean)return Mk;
 }
 Mk.bShow=Budget(C,Night,Seed,ShownTonight);
 return Mk;
}
S47HiveMark::FMark S47HiveMark::For(EChannel C,int32 Night,int32 Seed,bool bHiveAct,bool bLure)
{
 return ForWith(On(),OnlyChannel(),C,Night,Seed,bHiveAct,bLure,ShownTonight(Night),Noticed(C));
}

// ---------------------------------------------------------------- the shape
void S47HiveMark::Points(EStage S,FVector2D (&Out)[4],int32& OutN)
{
 Out[0]=FVector2D(0,0);Out[1]=FVector2D(1,0);Out[2]=FVector2D(2,0);Out[3]=FVector2D(2.62,-.5);OutN=4;
 if(S==EStage::Three||S==EStage::Missing){OutN=3;return;} // (Missing: Out[3] is where the fourth would stand, the gap)
 if(S==EStage::FourthFirst){Out[0]=FVector2D(-.62,-.5);Out[1]=FVector2D(0,0);Out[2]=FVector2D(1,0);Out[3]=FVector2D(2,0);}
}
void S47HiveMark::Beats(EStage S,double Period,double (&OutT)[4],float (&OutCents)[4],float (&OutLen)[4],int32& OutN)
{
 const double P=FMath::IsFinite(Period)&&Period>0?Period:1.;
 for(int32 I=0;I<4;++I){OutT[I]=P*I;OutCents[I]=0.f;OutLen[I]=1.f;}
 OutT[3]=2.62*P;OutCents[3]=-50.f;OutLen[3]=.6f;OutN=4;
 if(S==EStage::Three||S==EStage::Missing){OutN=3;return;}
 if(S==EStage::FourthFirst)
 {
  OutT[0]=0;OutCents[0]=-50.f;OutLen[0]=.6f;
  for(int32 I=1;I<4;++I){OutT[I]=(.62+double(I-1))*P;OutCents[I]=0.f;OutLen[I]=1.f;}
 }
}
int32 S47HiveMark::FourthOf(EStage S){return S==EStage::Three||S==EStage::Missing?-1:S==EStage::FourthFirst?0:3;}
double S47HiveMark::FourthKHz(){return -.5;}
FString S47HiveMark::Text(EStage S)
{
 switch(S)
 {
 case EStage::Three:case EStage::Missing:return TEXT(".  .  .");
 case EStage::FourthFirst:return TEXT(". .  .  .");
 default:return TEXT(".  .  . .");
 }
}
uint8 S47HiveMark::FalseDigit(){return 0x0f;}
FString S47HiveMark::FilmFrame(int32 Before){int32 N=FMath::Clamp(Before,1,36);if(N==47)N=46;return FString::Printf(TEXT("%dA"),N);}
int32 S47HiveMark::RangeLy(int32 Night)
{
 if(Night<=8)return -31;
 if(Night>=30)return 0;
 const int32 V=FMath::RoundToInt(31.*double(30-Night)/22.);
 return -(V==47?46:V);
}
FString S47HiveMark::RangeText(int32 Night){return FString::Printf(TEXT("-%d LY"),-RangeLy(Night));}

// ---------------------------------------------------------------- the motif on a clock
int32 S47HiveMark::BeatAt(const FMark& Mk,double T)
{
 if(!Mk.bShow||Mk.Stage==EStage::Three||!FMath::IsFinite(T)||T<0)return -1;
 double At[4];float Cents[4],Len[4];int32 N=0;
 Beats(Mk.Stage,BeatS,At,Cents,Len,N);
 const double U=FMath::Fmod(T,CycleS);
 for(int32 I=0;I<N;++I)if(U>=At[I]&&U<At[I]+.5*BeatS*double(Len[I]))return I;
 return -1;
}
void S47HiveMark::BeatsIn(const FMark& Mk,double From,double To,TFunctionRef<void(double,float,double,bool)> Out)
{
 if(!Mk.bShow||Mk.Stage==EStage::Three||!FMath::IsFinite(From)||!FMath::IsFinite(To)||!(To>From)||To<0||To-From>3600.)return;
 double At[4];float Cents[4],Len[4];int32 N=0;
 Beats(Mk.Stage,BeatS,At,Cents,Len,N);
 const int32 Fourth=FourthOf(Mk.Stage);
 const int64 C0=int64(FMath::FloorToDouble(FMath::Max(0.,From)/CycleS)),C1=int64(FMath::FloorToDouble(To/CycleS));
 for(int64 C=C0;C<=C1;++C)for(int32 I=0;I<N;++I)
 {
  const double T=double(C)*CycleS+At[I];
  if(T>From&&T<=To)Out(T,Cents[I],.5*BeatS*double(Len[I]),I==Fourth);
 }
}
double S47HiveMark::LampPulse(const FMark& Mk,double T,double Period,double Fallback)
{
 if(!Mk.bShow||Mk.Stage==EStage::Three||!FMath::IsFinite(T)||!(Period>.05))return Fallback;
 double At[4];float Cents[4],Len[4];int32 N=0;
 Beats(Mk.Stage,Period,At,Cents,Len,N);
 const double U=FMath::Fmod(FMath::Abs(T),4.4*Period);
 double K=0;
 for(int32 I=0;I<N;++I){const double D=U-At[I];if(D>=0)K=FMath::Max(K,FMath::Exp(-D/(.35*Period*double(Len[I]))));}
 return .15+.85*K;
}

// ---------------------------------------------------------------- the book
void S47HiveMark::NoteShown(EChannel C,int32 Night)
{
 using namespace S47HiveMarkLocal;
 if(Night<1||Night>=S47HiveAuthor::MarkNights||int32(C)>=int32(EChannel::Count))return;
 S47HiveAuthor::FBook& B=S47HiveAuthor::Live();
 const uint16 Bit=uint16(1u<<int32(C));
 if(B.MarkShown[Night]&Bit)return;
 B.MarkShown[Night]|=Bit;
 if(SaidNight!=Night){SaidNight=Night;SaidTonight=0;}
 if(!(SaidTonight&Bit)){SaidTonight|=Bit;UE_LOG(LogTemp,Display,TEXT("S47: hive mark: night %d (%s) shown on the %s"),Night,StageName(StageFor(Night)),ChannelName(C));}
}
uint32 S47HiveMark::ShownTonight(int32 Night)
{
 if(Night<1||Night>=S47HiveAuthor::MarkNights)return 0;
 return S47HiveAuthor::Live().MarkShown[Night];
}
bool S47HiveMark::Shown(EChannel C,int32 Night){return int32(C)<int32(EChannel::Count)&&(ShownTonight(Night)&(1u<<int32(C)))!=0;}
void S47HiveMark::NoteNoticed(EChannel C,int32 Night)
{
 using namespace S47HiveMarkLocal;
 if(int32(C)>=int32(EChannel::Count)||int32(C)>=S47HiveAuthor::MarkChannels)return;
 if(NoticedNight!=Night){NoticedNight=Night;NoticedTonight=0;}
 if(NoticedTonight&(1u<<int32(C)))return;
 NoticedTonight|=1u<<int32(C);
 uint8& N=S47HiveAuthor::Live().MarkNoticed[int32(C)];
 if(N<250)++N;
 UE_LOG(LogTemp,Display,TEXT("S47: hive mark: night %d the operator looked at it on the %s (%d times)"),Night,ChannelName(C),int32(N));
}
void S47HiveMark::ResetSession(){using namespace S47HiveMarkLocal;NoticedNight=SaidNight=0;NoticedTonight=SaidTonight=0;++SessionN;}
uint32 S47HiveMark::Session(){return S47HiveMarkLocal::SessionN;}
int32 S47HiveMark::Noticed(EChannel C)
{
 return int32(C)<S47HiveAuthor::MarkChannels?int32(S47HiveAuthor::Live().MarkNoticed[int32(C)]):0;
}

// ---------------------------------------------------------------- self test (pure)
bool S47HiveMark::SelfTest(TArray<FString>& Lines)
{
 using namespace S47HiveMarkLocal;
 bool bOk=true;
 const auto Check=[&](bool b,const FString& What){Lines.Add(FString::Printf(TEXT("%s hive mark: %s"),b?TEXT("ok"):TEXT("FAIL"),*What));bOk&=b;};
 // 1. the stages by night
 Check(StageFor(1)==EStage::Three&&StageFor(7)==EStage::Three&&StageFor(8)==EStage::Fourth&&StageFor(14)==EStage::Fourth&&StageFor(15)==EStage::FourthFirst&&StageFor(21)==EStage::FourthFirst
  &&StageFor(22)==EStage::FourthIsYou&&StageFor(27)==EStage::FourthIsYou&&StageFor(28)==EStage::Missing&&StageFor(29)==EStage::Missing&&StageFor(30)==EStage::Complete,
  TEXT("three (1-7), the fourth (8-14), the fourth first (15-21), the fourth is you (22-27), missing (28-29), complete (30)"));
 // 2. the shape in space and in time
 {
  FVector2D P[4];int32 N=0;bool bShape=true;
  Points(EStage::Fourth,P,N);bShape&=N==4&&P[0]==FVector2D(0,0)&&P[1]==FVector2D(1,0)&&P[2]==FVector2D(2,0)&&FMath::IsNearlyEqual(P[3].X,2.62)&&FMath::IsNearlyEqual(P[3].Y,-.5);
  Points(EStage::FourthFirst,P,N);bShape&=N==4&&P[0].X<0&&P[0].Y<0&&P[1].Y==0&&P[3].X==2;
  Points(EStage::Missing,P,N);bShape&=N==3&&P[3].Y<0;
  Points(EStage::Three,P,N);bShape&=N==3;
  double T[4];float Cents[4],Len[4];
  Beats(EStage::Fourth,1.,T,Cents,Len,N);
  bShape&=N==4&&T[1]-T[0]==1.&&T[2]-T[1]==1.&&FMath::IsNearlyEqual(T[3]-T[2],.62)&&Cents[3]==-50.f&&Len[3]==.6f&&Cents[0]==0.f&&FourthOf(EStage::Fourth)==3;
  Beats(EStage::FourthFirst,1.,T,Cents,Len,N);
  bShape&=N==4&&T[0]==0.&&Cents[0]==-50.f&&FMath::IsNearlyEqual(T[1],.62)&&FMath::IsNearlyEqual(T[2]-T[1],1.)&&FMath::IsNearlyEqual(T[3]-T[2],1.)&&FourthOf(EStage::FourthFirst)==0;
  Beats(EStage::Missing,1.,T,Cents,Len,N);bShape&=N==3&&FourthOf(EStage::Missing)<0;
  Check(bShape&&FourthKHz()<0.&&FalseDigit()==0x0f,TEXT("three equal points and a fourth .62 on and .5 below; in time three equal beats and a fourth .62 after, a quarter tone low and .6 long; mirrored in week 3; three and a gap at the end; the false digit a, b, c, d without g"));
 }
 // 3. whose: week 2 only the lures, week 3 never the lures, never what is not the Hive's, nothing with the switch off
 {
  bool bWhose=true;
  for(int32 Seed=1;Seed<=120;++Seed)for(int32 Night=1;Night<=30;++Night)for(int32 C=0;C<int32(EChannel::Count);++C)
  {
   const EChannel Ch=EChannel(C);
   bWhose&=!ForWith(false,-1,Ch,Night,Seed,true,true,0,0).bShow&&!ForWith(false,-1,Ch,Night,Seed,true,false,0,0).bShow;
   bWhose&=!ForWith(true,-1,Ch,Night,Seed,false,true,0,0).bShow&&!ForWith(true,-1,Ch,Night,Seed,false,false,0,0).bShow;
   if(StageFor(Night)==EStage::Fourth)bWhose&=!ForWith(true,-1,Ch,Night,Seed,true,false,0,0).bShow;
   if(StageFor(Night)==EStage::FourthFirst)bWhose&=!ForWith(true,-1,Ch,Night,Seed,true,true,0,0).bShow;
  }
  int32 Lured=0;for(int32 Seed=1;Seed<=60;++Seed)for(int32 Night=8;Night<=14;++Night)Lured+=ForWith(true,-1,EChannel::TuneZoom,Night,Seed,true,true,0,0).bShow?1:0;
  Check(bWhose&&Lured>200,FString::Printf(TEXT("only the Hive's: week 2 on its lures (%d of 420 lure nights), week 3 never on a lure, never on what is not the Hive's (crypt ids, the world, the cases); 0 on the switch: nothing anywhere"),Lured));
 }
 // 4. the budget: never over the cap, two quiet nights a week, the week-one fourth once, never both text channels before night 29
 {
  bool bCap=true,bQuiet=true,bOne=true,bText=true;
  for(int32 Seed=1;Seed<=150;++Seed)
  {
   int32 WeekOne=0,Bare[5]={};
   for(int32 Night=1;Night<=30;++Night)
   {
    uint32 Shown=0;
    // every channel asks in a seed's order, twice (lure and not)
    for(int32 K=0;K<2*int32(EChannel::Count);++K)
    {
     const int32 C=int32(MkMix(uint32(Seed*131+Night*7+K))%uint32(EChannel::Count));
     const FMark Mk=ForWith(true,-1,EChannel(C),Night,Seed,true,(K&1)!=0,Shown,0);
     if(Mk.bShow)Shown|=1u<<C;
    }
    uint32 Groups=0;for(int32 C=0;C<int32(EChannel::Count);++C)if(Shown&(1u<<C))Groups|=1u<<Group(EChannel(C));
    const EStage S=StageFor(Night);
    if(S==EStage::Three){Groups&=~(1u<<ReceiverGroup);WeekOne+=Groups?1:0;}
    bCap&=MkBits(Groups)<=Cap(S);
    if(Night<29)bText&=!((Shown&(1u<<int32(EChannel::OpsLine)))&&(Shown&(1u<<int32(EChannel::Printer))));
    if(Night>=8&&Night<=27&&Shown==0)++Bare[Night>=22?4:Night>=15?3:2];
   }
   bOne&=WeekOne<=1;
   for(int32 W=2;W<=4;++W)bQuiet&=Bare[W]>=2;
  }
  Check(bCap&&bQuiet&&bOne&&bText,TEXT("a night's channels never past the week's cap (1, 2, 3, 4); weeks 2-4 two nights with no mark at all; week 1 one fourth in the whole week; never the OPS line and the printer on one night before 29"));
  bool bOnce=true;for(int32 Seed=1;Seed<=100;++Seed){const int32 N=WeekOneNight(Seed);bOnce&=N==6||N==7;}
  int32 Leaned=0;for(int32 Seed=1;Seed<=300;++Seed)for(int32 Night=8;Night<=27;++Night)if(QuietNight(Seed,Night))Leaned+=ForWith(true,-1,EChannel::OpsLine,Night,Seed,true,Night>=22||Night<15,0,3).bShow?1:0;
  Check(bOnce&&Leaned>100&&Leaned<700,FString::Printf(TEXT("the week's one fourth on night 6 or 7; where the player looked the Hive leans on its quiet nights, rarely (%d of 1800)"),Leaned));
 }
 // 5. the words: never 47, the range creeping to -0
 {
  bool bWords=true;int32 Was=-99;
  for(int32 Night=1;Night<=30;++Night)
  {
   const int32 R=RangeLy(Night);bWords&=R<=0&&R>=-31&&R!=-47&&R>=Was;Was=R;
   bWords&=!RangeText(Night).Contains(TEXT("47"))&&!Text(StageFor(Night)).Contains(TEXT("47"));
  }
  bWords&=RangeLy(8)==-31&&RangeLy(30)==0&&RangeText(30)==TEXT("-0 LY")&&RangeText(8)==TEXT("-31 LY")&&Text(EStage::Fourth)==TEXT(".  .  . .")&&Text(EStage::FourthFirst)==TEXT(". .  .  .")&&Text(EStage::Missing)==TEXT(".  .  .")&&FilmFrame(12)==TEXT("12A");
  Check(bWords,TEXT("the text forms; the range from -31 LY on night 8 to -0 LY on night 30, never 47"));
 }
 // 6. the clock: the key and its onsets agree; nothing keyed in week 1 or when not shown; the lamps fall back
 {
  FMark Mk;Mk.Stage=EStage::Fourth;Mk.bShow=true;
  bool bClock=true;int32 Onsets=0,Fourths=0;
  BeatsIn(Mk,0.,CycleS*4.,[&](double At,float Cents,double Len,bool bFourth){++Onsets;Fourths+=bFourth?1:0;bClock&=BeatAt(Mk,At+Len*.5)>=0&&(bFourth==(Cents<0.f));});
  FMark Off=Mk;Off.bShow=false;FMark Three=Mk;Three.Stage=EStage::Three;
  bClock&=Onsets==16&&Fourths==4&&BeatAt(Off,.01)<0&&BeatAt(Three,.01)<0&&LampPulse(Off,1.,.5,.42)==.42&&LampPulse(Mk,0.,.5,.42)>.9;
  FMark Gap=Mk;Gap.Stage=EStage::Missing;int32 GapN=0;BeatsIn(Gap,0.,CycleS,[&GapN](double,float,double,bool){++GapN;});
  Check(bClock&&GapN==3,TEXT("on the monitor's clock: three beats and the fourth a cycle, the key and the onsets agree; the end has three and nothing where the fourth was; off or week 1 nothing; the lamps' pulse falls back"));
 }
 return bOk;
}
