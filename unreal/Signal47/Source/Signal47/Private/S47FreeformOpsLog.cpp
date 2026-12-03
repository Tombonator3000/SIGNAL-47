// OPS-FREEFORM-20261203: the console log on Freeform's OPS PC (S47FreeformOpsLog.h).
#include "S47FreeformOpsLog.h"
#include "HAL/IConsoleManager.h"
#include "S47HiveAuthor.h"
#include "S47HiveMark.h"
#include "HAL/PlatformTime.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Layout/SBox.h"
#include <limits>

namespace S47FreeformOpsLogLocal
{
 TAutoConsoleVariable<int32> OflCvOn(TEXT("s47.hive.OpsFreeform"),1,TEXT("OPS-FREEFORM-20261203 (the owner asked for an unknown line in the OPS log; Freeform never opens Story's west-desk SHOW LOG): 1 Freeform's OPS / DAILY WORK lists the night's console log under the work queue (the printer, the logon, the Hive's foreign lines), in the page's own small text; the page on screen with the mark's dots counts as the OPS line noticed. 0: the page as before."));
 TAutoConsoleVariable<int32> OflCvInQueue(TEXT("s47.hive.OpsLogInQueue"),1,TEXT("HORROR-CRIT3-20261203 (TuneShots pictures 3 Dec: the panel was below the fold): 1 OPS / DAILY WORK's console log stands in the work queue's column under SHOW EARLIER WORK, on screen without scrolling. 0: under the page, as before."));
 TAutoConsoleVariable<int32> OflCvType(TEXT("s47.hive.OpsType"),1,TEXT("HORROR-CRIT4-20261203 (horror critique 4, change 2: the foreign OPS rows of weeks 2-4 looked alike and stood ready as the page opened): 1 in weeks 3 and 4 the foreign row in OPS / DAILY WORK's console log is not there as the page opens; 1.5 s after it types itself in, a character at a time over about 5 s in the mark's rhythm (three even, the fourth early), and once whole it stays for the session; the Hive counts it noticed only from then. Weeks 1-2 and 28-30 as before. 0: as before."));
 constexpr double OflDay=86400.,OflMorning=8*3600.;
 double OflWrap(double V){return FMath::Fmod(FMath::Fmod(V,OflDay)+OflDay,OflDay);}
 double OflOrder(double Clock){return OflWrap(Clock-OflMorning);} // the night's order: 08:00 first, 07:59 last
 FString OflClock(double V){const int32 S=FMath::Clamp(int32(FMath::FloorToDouble(OflWrap(V))),0,86399);return FString::Printf(TEXT("%02d:%02d:%02d"),S/3600,S/60%60,S%60);}
}

bool S47FreeformOpsLog::On(){return S47FreeformOpsLogLocal::OflCvOn.GetValueOnAnyThread()!=0;}
bool S47FreeformOpsLog::InQueueOn(){return S47FreeformOpsLogLocal::OflCvInQueue.GetValueOnAnyThread()!=0;}

void S47FreeformOpsLog::Add(TArray<FLine>& Log,int32 Night,double Clock,TOptional<double> Shown,const FString& Text)
{
 using namespace S47FreeformOpsLogLocal;
 FLine L;L.Night=FMath::Max(1,Night);L.Clock=OflWrap(FMath::FloorToDouble(Clock+.5));L.Shown=Shown;L.Text=Text;
 const double Ord=OflOrder(L.Clock);
 const int32 At=Log.IndexOfByPredicate([&L,Ord](const FLine& O){return O.Night>L.Night||(O.Night==L.Night&&OflOrder(O.Clock)>Ord);});
 Log.Insert(MoveTemp(L),At<0?Log.Num():At);
 if(Log.Num()>Kept)Log.RemoveAt(0,Log.Num()-Kept);
}

FString S47FreeformOpsLog::Row(const FLine& L)
{
 using namespace S47FreeformOpsLogLocal;
 FString Stamp;
 if(L.Shown.IsSet())Stamp=L.Shown.GetValue()<0?FString():OflClock(L.Shown.GetValue()); // (not the station's: no day)
 else Stamp=FString::Printf(TEXT("DAY %02d %s"),L.Night+(OflWrap(L.Clock)<OflMorning?1:0),*OflClock(L.Clock));
 return Stamp.RightPad(17)+L.Text;
}

bool S47FreeformOpsLog::Foreign(const FLine& L)
{
 return L.Shown.IsSet()||S47HiveMark::OpsCarries(L.Text)||L.Text.StartsWith(TEXT("RX UNSCHED"));
}

namespace S47FreeformOpsLogLocal
{
 // the lines of Night and the night before, the last Keep of them, the latest foreign one kept in (Rows, PanelRows)
 TArray<int32> OflPick(const TArray<S47FreeformOpsLog::FLine>& Log,int32 Night,int32 Keep)
 {
  TArray<int32> Pick;
  for(int32 I=0;I<Log.Num();++I)if(Log[I].Night==Night||Log[I].Night==Night-1)Pick.Add(I);
  int32 LastForeign=INDEX_NONE;
  for(const int32 I:Pick)if(S47FreeformOpsLog::Foreign(Log[I]))LastForeign=I;
  if(Pick.Num()>Keep)
  {
   TArray<int32> Tail(Pick.GetData()+Pick.Num()-Keep,Keep);
   if(LastForeign!=INDEX_NONE&&!Tail.Contains(LastForeign)){Tail.RemoveAt(0);Tail.Insert(LastForeign,0);} // (it is older than the rest)
   Pick=MoveTemp(Tail);
  }
  return Pick;
 }
 int32 OflCvInQueueValue(){return OflCvInQueue.GetValueOnAnyThread();}
 void OflCvInQueueSet(int32 V){OflCvInQueue->Set(V,ECVF_SetByCode);} // (the self test's hold; put back as it was)
 uint32 OflHash(uint32 Seed,int32 Night,int32 K)
 {
  uint32 H=Seed*2654435761u^(uint32(Night)*40503u+0x9e3779b9u)^(uint32(K)*2246822519u);
  H^=H>>15;H*=2246822519u;H^=H>>13;H*=3266489917u;H^=H>>16;
  return H;
 }
}

TArray<FString> S47FreeformOpsLog::Rows(const TArray<FLine>& Log,int32 Night,bool& bOutCarries)
{
 bOutCarries=false;
 const TArray<int32> Pick=S47FreeformOpsLogLocal::OflPick(Log,Night,Most);
 TArray<FString> Out;
 for(const int32 I:Pick){Out.Add(Row(Log[I]));bOutCarries|=S47HiveMark::OpsCarries(Log[I].Text);}
 return Out;
}

TArray<S47FreeformOpsLog::FLine> S47FreeformOpsLog::Station(int32 Night,double NowClock,uint32 Seed,const FString& JobSource,double JobMhz)
{
 using namespace S47FreeformOpsLogLocal;
 // the station's day and night on its console (the words SHOW LOG uses): base hour, the seconds it may wander after it
 struct FOflSlot{double Hour;int32 Wander;int32 Kind;};
 static const FOflSlot OflSlots[]={
  {8.15,1200,0},{12.5,3600,1},{17.6,900,2},{20.8,1800,3},{21.65,900,4},{22.1,1200,5},{23.15,1800,6},{.6,3600,3},{2.5,3600,7},{5.,3600,0}};
 const bool bJob=FMath::IsFinite(JobMhz)&&JobMhz>0.;
 const FString Src=JobSource.TrimStartAndEnd().Left(12);
 const double NowOrd=OflOrder(NowClock);
 TArray<FLine> Out;
 for(int32 K=0;K<int32(UE_ARRAY_COUNT(OflSlots));++K)
 {
  const FOflSlot& S=OflSlots[K];
  const uint32 H=OflHash(Seed,Night,K);
  double C=FMath::FloorToDouble(S.Hour*3600.)+double(H%uint32(FMath::Max(1,S.Wander)));
  if(int32(C)%60==44||int32(C)%60==47)C+=1.; // (the seconds the Hive's lines keep are not the station's)
  C=OflWrap(C);
  if(OflOrder(C)>NowOrd)continue;
  FString Text;
  switch(S.Kind)
  {
   case 0:Text=TEXT("TELEX RECEIVED  NET STATUS");break;
   case 1:Text=TEXT("PRINTER  OUT 1 PAGE");break;
   case 2:Text=TEXT("OPERATOR LOGON  CONSOLE 1");break;
   case 3:Text=TEXT("TELEX RECEIVED  WX");break;
   case 4:if(bJob)Text=FString::Printf(TEXT("RX SET  %.3f MHz"),JobMhz);break;
   case 5:if(bJob)Text=Src.IsEmpty()?FString(TEXT("INTEG START")):FString::Printf(TEXT("INTEG START  %s"),*Src);break;
   case 6:Text=FString::Printf(TEXT("LINE POWER  DIP 0.%d S"),2+int32((H>>8)%5u));break;
   default:Text=TEXT("PRINTER  FORM FEED");break;
  }
  if(Text.IsEmpty())continue;
  FLine L;L.Night=FMath::Max(1,Night);L.Clock=C;L.Text=MoveTemp(Text);L.bStation=true;
  Out.Add(MoveTemp(L));
 }
 Out.StableSort([](const FLine& A,const FLine& B){return OflOrder(A.Clock)<OflOrder(B.Clock);});
 return Out;
}

double S47FreeformOpsLog::OrderKey(const FLine& L)
{
 return double(L.Night)*S47FreeformOpsLogLocal::OflDay+S47FreeformOpsLogLocal::OflOrder(L.Clock);
}

TArray<S47FreeformOpsLog::FLine> S47FreeformOpsLog::PanelLines(const TArray<FLine>& Log,int32 Night,double NowClock,uint32 Seed,const FString& JobSource,double JobMhz)
{
 using namespace S47FreeformOpsLogLocal;
 const TArray<int32> Pick=OflPick(Log,Night,PanelMost);
 TArray<FLine> Shown;
 for(const int32 I:Pick)Shown.Add(Log[I]);
 if(Shown.Num()<PanelMost)
 {
  // the station's own lines of the night fill up, the latest before now first, none the console already has tonight
  TArray<FLine> Fill=Station(Night,NowClock,Seed,JobSource,JobMhz);
  Fill.RemoveAll([&Log,Night](const FLine& F){return Log.ContainsByPredicate([&F,Night](const FLine& R){return R.Night==Night&&R.Text==F.Text;});});
  const int32 Need=FMath::Min(PanelMost-Shown.Num(),Fill.Num());
  for(int32 I=Fill.Num()-Need;I<Fill.Num();++I)Shown.Add(Fill[I]);
  // each in its place: the night's order (the night before first), a real line before a filled one of the same moment
  Shown.StableSort([](const FLine& A,const FLine& B){return OrderKey(A)<OrderKey(B);});
 }
 return Shown;
}

TArray<FString> S47FreeformOpsLog::PanelRows(bool bFill,const TArray<FLine>& Log,int32 Night,double NowClock,uint32 Seed,const FString& JobSource,double JobMhz,bool& bOutCarries)
{
 if(!bFill)return Rows(Log,Night,bOutCarries);
 bOutCarries=false;
 TArray<FString> Out;
 for(const FLine& L:PanelLines(Log,Night,NowClock,Seed,JobSource,JobMhz)){Out.Add(Row(L));bOutCarries|=S47HiveMark::OpsCarries(L.Text);}
 return Out;
}

TArray<FString> S47FreeformOpsLog::PanelRowsNow(const TArray<FLine>& Log,int32 Night,double NowClock,uint32 Seed,const FString& JobSource,double JobMhz,bool& bOutCarries)
{
 return PanelRows(InQueueOn(),Log,Night,NowClock,Seed,JobSource,JobMhz,bOutCarries);
}

int32 S47FreeformOpsLog::WatchedRow(bool bInQueue,const TArray<FString>& Rows)
{
 if(!bInQueue)return INDEX_NONE;
 const FString Fresh=CarryingRow(Rows);
 return Fresh.IsEmpty()?INDEX_NONE:Rows.FindLast(Fresh);
}

FString S47FreeformOpsLog::CarryingRow(const TArray<FString>& Rows)
{
 for(int32 I=Rows.Num()-1;I>=0;--I)if(S47HiveMark::OpsCarries(Rows[I]))return Rows[I];
 return FString();
}

// HORROR-CRIT3-20261203: a box that says how much of it was painted in view
class SS47OpsLogWatch:public SCompoundWidget
{
public:
 SLATE_BEGIN_ARGS(SS47OpsLogWatch){} SLATE_DEFAULT_SLOT(FArguments,Content) SLATE_END_ARGS()
 TFunction<void(double,double)> OnPainted;
 void Construct(const FArguments& InArgs){ChildSlot[InArgs._Content.Widget];ForceVolatile(true);}
 virtual int32 OnPaint(const FPaintArgs& Args,const FGeometry& Geo,const FSlateRect& Cull,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool bParentEnabled)const override
 {
  const FSlateRect Mine=Geo.GetLayoutBoundingRect();
  const bool bAcross=Mine.Right>Cull.Left&&Mine.Left<Cull.Right;
  const double InView=bAcross?S47FreeformOpsLog::ShareInView(Mine.Top,Mine.Bottom,Cull.Top,Cull.Bottom):0.;
  if(OnPainted)OnPainted(InView,FPlatformTime::Seconds());
  return SCompoundWidget::OnPaint(Args,Geo,Cull,Out,Layer,Style,bParentEnabled);
 }
};

TSharedRef<SWidget> S47FreeformOpsLog::Watched(const TSharedRef<SWidget>& Inner,TFunction<void(double InView,double PaintedAt)> OnPainted)
{
 const TSharedRef<SS47OpsLogWatch> W=SNew(SS47OpsLogWatch)[Inner];
 W->OnPainted=MoveTemp(OnPainted);
 return W;
}

double S47FreeformOpsLog::ShareInView(double MineTop,double MineBottom,double CullTop,double CullBottom)
{
 const double Tall=MineBottom-MineTop,Room=CullBottom-CullTop;
 if(!(Tall>0.)||!(Room>0.))return 0.;
 const double Shown=FMath::Min(MineBottom,CullBottom)-FMath::Max(MineTop,CullTop);
 return FMath::Clamp(Shown/FMath::Min(Tall,Room),0.,1.);
}

bool S47FreeformOpsLog::SeenStep(double& Acc,double& Last,FString& Watching,const FString& Row,const FString& Counted,double InView,bool bOpen,double PaintedAt,double Need)
{
 const double Gap=Last<0.||!FMath::IsFinite(Last)?1e3:PaintedAt-Last;
 Last=PaintedAt;
 const bool bAgain=Gap>GapS||Gap<0.||Row!=Watching; // (the first paint after a break counts no time)
 if(bAgain){Acc=0;Watching=Row;}
 const bool bLooked=!Row.IsEmpty()&&Row!=Counted&&bOpen&&InView>=InViewNeed;
 return S47HiveMark::SeenFor(Acc,bLooked,bAgain?0.:Gap,Need);
}

// HORROR-CRIT4-20261203 (s47.hive.OpsType)
bool S47FreeformOpsLog::TypeOn(){return S47FreeformOpsLogLocal::OflCvType.GetValueOnAnyThread()!=0;}
bool S47FreeformOpsLog::TypeNight(int32 Night)
{
 const S47HiveMark::EStage S=S47HiveMark::StageFor(Night);
 return S==S47HiveMark::EStage::FourthFirst||S==S47HiveMark::EStage::FourthIsYou;
}
double S47FreeformOpsLog::TypedAt(int32 K,int32 Len)
{
 // steps of 1, 1, 1 and TypeFourthK, again and again: the mark's three even and its fourth early; the last character at TypeLongS
 const auto Steps=[](int32 N){N=FMath::Max(0,N);return double(N/4)*(3.+TypeFourthK)+double(N%4);};
 const double Whole=Steps(Len-1);
 if(!(Whole>0.))return TypeDelayS;
 return TypeDelayS+TypeLongS*Steps(FMath::Clamp(K,0,Len-1))/Whole;
}
int32 S47FreeformOpsLog::TypedChars(bool bOn,int32 Night,double SinceOpen,int32 Len)
{
 if(Len<=0)return 0;
 if(!bOn||!TypeNight(Night))return Len;
 if(!FMath::IsFinite(SinceOpen)||SinceOpen<TypeDelayS)return 0;
 int32 N=0;
 while(N<Len&&TypedAt(N,Len)<=SinceOpen)++N;
 return N;
}
int32 S47FreeformOpsLog::TypeStep(double& OpenAt,uint32& EpochWas,FString& Row,const FString& Fresh,bool bOn,bool bOpen,uint32 Epoch,double PaintedAt,int32 Night)
{
 if(!bOn||!TypeNight(Night))return Fresh.Len();
 if(!bOpen||!FMath::IsFinite(PaintedAt)){OpenAt=-1.;Row=Fresh;return 0;}
 if(Epoch!=EpochWas||Row!=Fresh||OpenAt<0.||!FMath::IsFinite(OpenAt)){OpenAt=PaintedAt;EpochWas=Epoch;Row=Fresh;} // (the page opened now on this row)
 return TypedChars(true,Night,PaintedAt-OpenAt,Fresh.Len());
}

TArray<FString> S47FreeformOpsLog::Save(const TArray<FLine>& Log)
{
 TArray<FString> Out;
 for(const FLine& L:Log)Out.Add(FString::Printf(TEXT("%d\t%.0f\t%s\t%s"),L.Night,L.Clock,L.Shown.IsSet()?*FString::Printf(TEXT("%.0f"),L.Shown.GetValue()):TEXT(""),*L.Text.Replace(TEXT("\t"),TEXT(" "))));
 return Out;
}

TArray<S47FreeformOpsLog::FLine> S47FreeformOpsLog::Load(const TArray<FString>& Saved)
{
 TArray<FLine> Out;
 for(const FString& S:Saved)
 {
  TArray<FString> P;S.ParseIntoArray(P,TEXT("\t"),false);
  if(P.Num()<4||P[3].IsEmpty())continue;
  FLine L;L.Night=FMath::Clamp(FCString::Atoi(*P[0]),1,9999);L.Clock=FMath::Clamp(FCString::Atod(*P[1]),0.,86399.);
  if(!P[2].IsEmpty()){const double V=FCString::Atod(*P[2]);L.Shown=FMath::IsFinite(V)?FMath::Clamp(V,-1.,86399.):-1.;}
  L.Text=P[3].Left(160);Out.Add(MoveTemp(L));
 }
 if(Out.Num()>Kept)Out.RemoveAt(0,Out.Num()-Kept);
 return Out;
}

bool S47FreeformOpsLog::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&](bool b,const FString& What){Lines.Add(FString::Printf(TEXT("%s ops freeform log: %s"),b?TEXT("ok"):TEXT("FAIL"),*What));bOk&=b;};
 Check(IConsoleManager::Get().FindConsoleVariable(TEXT("s47.hive.OpsFreeform"))!=nullptr&&S47FreeformOpsLogLocal::OflCvOn.GetValueOnAnyThread()==1,TEXT("s47.hive.OpsFreeform exists, default 1"));
 // the night's order: the evening before midnight first, the morning after it; nights apart
 TArray<FLine> Log;
 Add(Log,12,2*3600.+15*60+40,{},TEXT("PRINTER  OUT 1 PAGE"));
 Add(Log,12,23*3600.,{},TEXT("OPERATOR LOGON  CONSOLE 1"));
 Add(Log,11,22*3600.,{},TEXT("TELEX RECEIVED  HONDO VALLEY"));
 Check(Log.Num()==3&&Log[0].Night==11&&Log[1].Text.StartsWith(TEXT("OPERATOR"))&&Log[2].Text.StartsWith(TEXT("PRINTER")),TEXT("in the night's order, 23:00 before 02:15, night 11 before night 12"));
 // the stamp: the station's with its day (02:15 of night 12 is day 13), a foreign one with no day, or none
 const FString StationRow=Row(Log[2]);
 Check(StationRow==TEXT("DAY 13 02:15:40  PRINTER  OUT 1 PAGE"),TEXT("the station's row: ")+StationRow);
 FLine Own;Own.Night=12;Own.Clock=3600;Own.Shown=2*3600.+47;Own.Text=S47HiveAuthor::OpsLine(1420.371,true,212.);
 FLine None=Own;None.Shown=-1.;None.Text=S47HiveMark::HeldLine();
 Check(Row(Own).StartsWith(TEXT("02:00:47         RX UNSCHED"))&&!Row(Own).Contains(TEXT("DAY"))&&Row(None)==FString::ChrN(17,TEXT(' '))+S47HiveMark::HeldLine(),TEXT("a foreign stamp has no day, or none at all; the text column stays at 17"));
 Check(Foreign(Own)&&Foreign(None)&&!Foreign(Log[2])&&!Foreign(Log[1]),TEXT("foreign: its own stamp, the mark's dots, the unscheduled carrier; the printer and the logon are the station's"));
 // the page: tonight and last night only, the last four, the latest foreign line kept in
 bool bCarries=true;
 TArray<FString> R=Rows(Log,14,bCarries);
 Check(R.IsEmpty()&&!bCarries,TEXT("nothing from two nights ago"));
 R=Rows(Log,12,bCarries);
 Check(R.Num()==3&&R[0].Contains(TEXT("HONDO"))&&!bCarries,TEXT("night 12's page has last night's telex, its logon and its printer"));
 Add(Log,12,23*3600.+40*60,{},S47HiveMark::HeldLine());
 for(int32 I=0;I<5;++I)Add(Log,12,3*3600.+I*60,{},TEXT("PRINTER  FORM FEED"));
 R=Rows(Log,12,bCarries);
 Check(R.Num()==Most&&R[0].EndsWith(S47HiveMark::HeldLine())&&R[Most-1].Contains(TEXT("03:04:00"))&&bCarries,TEXT("five later lines do not push the foreign line off the page; it ends in the mark's dots"));
 // the cap and the save
 for(int32 I=0;I<Kept+5;++I)Add(Log,13,20*3600.+I,{},TEXT("PRINTER  FORM FEED"));
 Check(Log.Num()==Kept&&Log[0].Night==13,TEXT("at most 48 lines kept, the oldest go"));
 TArray<FLine> Mix;Add(Mix,9,1800,-1.,S47HiveMark::HeldLine());Add(Mix,9,20*3600.,7200.,Own.Text);Add(Mix,9,21*3600.,{},TEXT("PRINTER  OUT 1 PAGE"));
 const TArray<FLine> Back=Load(Save(Mix));
 bool bSame=Back.Num()==Mix.Num();
 for(int32 I=0;bSame&&I<Mix.Num();++I)bSame=Back[I].Night==Mix[I].Night&&Back[I].Clock==Mix[I].Clock&&Back[I].Text==Mix[I].Text&&Back[I].Shown.IsSet()==Mix[I].Shown.IsSet()&&(!Mix[I].Shown.IsSet()||Back[I].Shown.GetValue()==Mix[I].Shown.GetValue());
 Check(bSame&&Load({TEXT("x"),TEXT("1\t2\t\t")}).IsEmpty(),TEXT("saved and read back the same, stamps kept; a torn entry is skipped"));
 // the page's own words
 bool bClean=true;
 for(const TCHAR* W:{TEXT("dale"),TEXT("grey"),TEXT("jeep"),TEXT("ford"),TEXT("colour"),TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("abduct"),TEXT("silhouette"),TEXT("cable"),TEXT("thermos")})bClean&=!FString(Title).Contains(W);
 Check(bClean,TEXT("the panel's title says nothing it should not"));
 // HORROR-CRIT3-20261203 (s47.hive.HonestNotice): the newest row with the dots is the one to be seen; none, nothing
 {
  const TArray<FString> NoDots={TEXT("DAY 13 02:15:40  PRINTER  OUT 1 PAGE")};
  TArray<FString> TwoDots=NoDots;TwoDots.Add(FString(TEXT("02:00:44         1420.37  212  -20 LY  "))+S47HiveMark::Text(S47HiveMark::EStage::Fourth));
  TwoDots.Add(FString::ChrN(17,TEXT(' '))+S47HiveMark::HeldLine());TwoDots.Add(TEXT("DAY 13 03:00:00  PRINTER  FORM FEED"));
  Check(CarryingRow(NoDots).IsEmpty()&&CarryingRow(TwoDots)==TwoDots[2],TEXT("the line to be seen is the newest that ends in the mark's dots"));
  // in view against what can show: a panel taller than the screen still reaches 1; half scrolled off is half; off is 0
  Check(FMath::IsNearlyEqual(ShareInView(0.,2000.,100.,900.),1.)&&FMath::IsNearlyEqual(ShareInView(800.,1000.,0.,900.),.5)&&ShareInView(1000.,1200.,0.,900.)==0.&&FMath::IsNearlyEqual(ShareInView(100.,300.,0.,900.),1.),
   TEXT("in view: measured against the panel or the screen, whichever is smaller"));
  // the session's clock (SeenStep), one row at a time: 60 paints a second
  const auto Run=[](double& Acc,double& Last,FString& Watching,const FString& Counted,double InView,double From,int32 Frames)
  {
   int32 N=0;for(int32 I=0;I<Frames;++I)N+=SeenStep(Acc,Last,Watching,TEXT("a"),Counted,InView,true,From+I/60.,3.)?1:0;return N;
  };
  double AcA=0,LaA=-1;FString WaA;const int32 Whole=Run(AcA,LaA,WaA,FString(),1.,10.,200);
  double AcB=0,LaB=-1;FString WaB;const int32 Half=Run(AcB,LaB,WaB,FString(),.5,10.,400);
  double AcC=0,LaC=-1;FString WaC;const int32 Counted=Run(AcC,LaC,WaC,TEXT("a"),1.,10.,400);
  // a gap over half a second (the page shut a second) starts again: 2 s, a gap, 2 s never reaches 3 s
  double AcD=0,LaD=-1;FString WaD;const int32 Gapped=Run(AcD,LaD,WaD,FString(),1.,10.,120)+Run(AcD,LaD,WaD,FString(),1.,13.,120);
  // a rebuild: a new widget, the same session state; 2 s, the page rebuilt (no gap), 1.5 s more: counts once
  double AcE=0,LaE=-1;FString WaE;int32 Rebuilt=Run(AcE,LaE,WaE,FString(),1.,10.,120);
  const double KeptS=AcE;
  {
   int32 PaintsSeen=0;
   const TSharedRef<SWidget> Fresh2=Watched(SNew(SBox),[&PaintsSeen](double,double){++PaintsSeen;});
   (void)Fresh2; // (never painted here: building it touches nothing of the session's)
   Rebuilt+=PaintsSeen;
  }
  Rebuilt+=Run(AcE,LaE,WaE,FString(),1.,10.+120./60.,90);
  Check(Whole==1&&Half==0&&Counted==0&&Gapped==0&&Rebuilt==1&&KeptS>1.9&&AcD<2.1,
   FString::Printf(TEXT("seen for 3 s once (%d); half in view never (%d); a line counted before never again (%d); a gap over 0.5 s starts again (%d); a page rebuilt keeps the seconds (%d)"),Whole,Half,Counted,Gapped,Rebuilt));
 }
 // HORROR-CRIT3-20261203 (s47.hive.OpsLogInQueue): the foreign line among the station's own rows, in its place; 0 the old list exactly
 {
  Check(IConsoleManager::Get().FindConsoleVariable(TEXT("s47.hive.OpsLogInQueue"))!=nullptr&&S47FreeformOpsLogLocal::OflCvInQueue.GetValueOnAnyThread()==1,TEXT("s47.hive.OpsLogInQueue exists, default 1"));
  const FString Mark=FString(TEXT("1419.64  ---  -0 LY  "))+S47HiveMark::Text(S47HiveMark::EStage::FourthIsYou);
  TArray<FLine> Alone;Add(Alone,24,23*3600.+33*60,2*3600.+14*60+44,Mark); // (night 24 at 23:33, stamped 02:14:44: the picture's one row)
  const double Now=23*3600.+33*60+30;
  bool bOldC=false,bNewC=false,bAgainC=false;
  const TArray<FString> OldRows=Rows(Alone,24,bOldC),OffRows=PanelRows(false,Alone,24,Now,7u,TEXT("3C 286"),1419.703,bNewC);
  const TArray<FString> OnRows=PanelRows(true,Alone,24,Now,7u,TEXT("3C 286"),1419.703,bNewC),Again=PanelRows(true,Alone,24,Now,7u,TEXT("3C 286"),1419.703,bAgainC);
  int32 Ordinary=0,ForeignAt=INDEX_NONE;bool bFormat=true;
  for(int32 I=0;I<OnRows.Num();++I)
  {
   if(OnRows[I]==Row(Alone[0])){ForeignAt=I;continue;}
   ++Ordinary;
   bFormat&=OnRows[I].StartsWith(TEXT("DAY 24 "))&&OnRows[I].Mid(16,1)==TEXT(" ")&&OnRows[I][17]!=TEXT(' ')&&!S47HiveMark::OpsCarries(OnRows[I])&&!OnRows[I].Contains(TEXT("UNSCHED"));
  }
  // in its place, by the one key every line is sorted by (OrderKey: its logged clock in the night, never the foreign stamp): strictly
  // rising, a real line before a filled one only at the same moment
  const auto InOrder=[](const TArray<FLine>& Ls)
  {
   bool b=true;
   for(int32 I=1;I<Ls.Num();++I)b&=OrderKey(Ls[I-1])<OrderKey(Ls[I])||(OrderKey(Ls[I-1])==OrderKey(Ls[I])&&!Ls[I-1].bStation&&Ls[I].bStation);
   return b;
  };
  const TArray<FLine> OnLines=PanelLines(Alone,24,Now,7u,TEXT("3C 286"),1419.703);
  bool bPlaced=ForeignAt!=INDEX_NONE&&InOrder(OnLines)&&OnLines.Num()==OnRows.Num();
  for(int32 I=0;bPlaced&&I<OnLines.Num();++I)bPlaced&=Row(OnLines[I])==OnRows[I]&&OnLines[I].bStation==(I!=ForeignAt);
  Check(OffRows==OldRows&&bNewC&&bOldC,TEXT("OpsLogInQueue 0: the old rows exactly"));
  Check(OnRows.Num()==PanelMost&&ForeignAt!=INDEX_NONE&&Ordinary>=3&&bFormat&&bPlaced&&OnRows==Again&&bAgainC&&CarryingRow(OnRows)==Row(Alone[0]),
   FString::Printf(TEXT("OpsLogInQueue 1: the foreign line among %d of the station's rows (%d rows), in its place, the same frame after frame, still the row the noticing measures: %s"),Ordinary,OnRows.Num(),*FString::Join(OnRows,TEXT(" | "))));
  // the fill: only what was before now, the same for the same seed, nothing foreign, the words clean; enough real lines fill nothing
  const TArray<FLine> Early=S47FreeformOpsLog::Station(24,9*3600.,7u,TEXT("3C 286"),1419.703),Late=S47FreeformOpsLog::Station(24,7*3600.,7u,TEXT("3C 286"),1419.703);
  bool bFill=Early.Num()<=1&&Late.Num()>=8&&S47FreeformOpsLog::Station(24,7*3600.,9u,FString(),0.).Num()==Late.Num()-2;
  for(const FLine& L:Late)
  {
   bFill&=!Foreign(L)&&L.Night==24;
   for(const TCHAR* W:{TEXT("dale"),TEXT("grey"),TEXT("jeep"),TEXT("ford"),TEXT("colour"),TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("abduct"),TEXT("silhouette"),TEXT("cable"),TEXT("thermos")})bFill&=!L.Text.Contains(W);
  }
  TArray<FLine> Busy=Alone;for(int32 I=0;I<4;++I)Add(Busy,24,23*3600.+40*60+I*60,{},TEXT("PRINTER  FORM FEED"));
  bool bBusyC=false;const TArray<FString> BusyRows=PanelRows(true,Busy,24,Now+3600.,7u,TEXT("3C 286"),1419.703,bBusyC);
  bool bOnlyReal=BusyRows.Num()==PanelMost&&BusyRows[0]==Row(Busy[0])&&bBusyC;
  for(int32 I=1;I<BusyRows.Num();++I)bOnlyReal&=BusyRows[I].EndsWith(TEXT("PRINTER  FORM FEED"));
  Check(bFill&&bOnlyReal,TEXT("the station's fill: only lines before now, the job's two lines only with a job, never foreign, the words clean; enough real lines need none"));
  // the foreign line earlier than the fill: logged 21:00 (stamped 02:14:44), now 23:50; the station's lines after it stand after it
  {
   TArray<FLine> Early9;Add(Early9,24,21*3600.,2*3600.+14*60+44,Mark);
   const TArray<FLine> Ls=PanelLines(Early9,24,23*3600.+50*60,7u,TEXT("3C 286"),1419.703);
   const int32 At=Ls.IndexOfByPredicate([](const FLine& L){return !L.bStation;});
   int32 After=0;for(int32 I=At+1;At!=INDEX_NONE&&I<Ls.Num();++I)After+=Ls[I].bStation&&OrderKey(Ls[I])>OrderKey(Ls[At])?1:0;
   Check(Ls.Num()==PanelMost&&At!=INDEX_NONE&&After>=1&&InOrder(Ls),FString::Printf(TEXT("the foreign line before the fill: %d station line(s) after it, all in the night's order by the logged clock (foreign at %d of %d)"),After,At,Ls.Num()));
  }
  // the fill over many games and nights: never the Hive's seconds (:44, :47), every line at or before now by the same key
  {
   bool bSecs=true,bBefore=true,bSorted=true;int32 Seen=0;
   for(uint32 Sd=1;Sd<=200;++Sd)for(int32 Nt=1;Nt<=30;++Nt)for(const double NowC:{9.*3600.,18.*3600.,23.5*3600.,2.*3600.,7.99*3600.})
   {
    const TArray<FLine> Ls=S47FreeformOpsLog::Station(Nt,NowC,Sd,TEXT("3C 286"),1419.703);
    FLine NowL;NowL.Night=Nt;NowL.Clock=NowC;
    for(int32 I=0;I<Ls.Num();++I)
    {
     const int32 Sec=int32(Ls[I].Clock)%60;
     bSecs&=Sec!=44&&Sec!=47&&Ls[I].bStation&&Ls[I].Night==Nt;
     bBefore&=OrderKey(Ls[I])<=OrderKey(NowL);
     if(I>0)bSorted&=OrderKey(Ls[I-1])<=OrderKey(Ls[I]);
     ++Seen;
    }
   }
   Check(bSecs&&bBefore&&bSorted&&Seen>10000,FString::Printf(TEXT("the fill over seeds 1-200, nights 1-30: never :44 or :47, each line at or before now and in order (%d lines)"),Seen));
  }
  // the session's path (PanelRowsNow, as FS47FreeformSession::OpsPanelRows calls it) with the switch held at 0 and at 1: a night with
  // several real lines and the foreign one; and the noticing's target (the foreign row alone, or the whole panel)
  {
   TArray<FLine> Real;
   Add(Real,23,22*3600.,{},TEXT("TELEX RECEIVED  HONDO VALLEY"));
   Add(Real,24,20*3600.+5*60,{},TEXT("OPERATOR LOGON  CONSOLE 1"));
   Add(Real,24,22*3600.+12*60,{},TEXT("PRINTER  OUT 1 PAGE"));
   Add(Real,24,23*3600.+33*60,2*3600.+14*60+44,Mark);
   const int32 Was=S47FreeformOpsLogLocal::OflCvInQueueValue();
   struct FOflHold{int32 Back;~FOflHold(){S47FreeformOpsLogLocal::OflCvInQueueSet(Back);}} Hold{Was};
   bool bC0=false,bC1=false,bWasC=false;
   S47FreeformOpsLogLocal::OflCvInQueueSet(0);const bool bHeld0=!InQueueOn();
   const TArray<FString> Now0=PanelRowsNow(Real,24,Now,7u,TEXT("3C 286"),1419.703,bC0),WasRows=Rows(Real,24,bWasC);
   const int32 Target0=WatchedRow(InQueueOn(),Now0);
   S47FreeformOpsLogLocal::OflCvInQueueSet(1);const bool bHeld1=InQueueOn();
   const TArray<FString> Now1=PanelRowsNow(Real,24,Now,7u,TEXT("3C 286"),1419.703,bC1);
   const int32 Target1=WatchedRow(InQueueOn(),Now1);
   const FString Foreign1=Row(Real.Last());
   int32 Others=0;for(const FString& R1:Now1)Others+=R1!=Foreign1?1:0;
   Check(bHeld0&&bHeld1&&Now0==WasRows&&bC0==bWasC&&Target0==INDEX_NONE,TEXT("the session's path, OpsLogInQueue held at 0: the old rows exactly, the whole panel watched"));
   Check(Now1.Contains(Foreign1)&&Others>=3&&Now1.Num()==PanelMost&&bC1&&Target1!=INDEX_NONE&&Now1[Target1]==Foreign1&&WatchedRow(true,{TEXT("DAY 24 22:12:00  PRINTER  OUT 1 PAGE")})==INDEX_NONE,
    FString::Printf(TEXT("the session's path, OpsLogInQueue held at 1: the foreign row among %d others, watched by itself (row %d); no row with the dots: the whole panel"),Others,Target1));
  }
 }
 // HORROR-CRIT4-20261203 (s47.hive.OpsType): the foreign row types itself in on weeks 3 and 4; the switch 0 and weeks 1-2 whole at once
 {
  const FString Mark=FString(TEXT("02:14:44         1419.64  ---  -0 LY  "))+S47HiveMark::Text(S47HiveMark::EStage::FourthIsYou);
  const int32 Len=Mark.Len();
  const int32 At0=TypedChars(true,24,0.,Len),At3=TypedChars(true,24,3.,Len),At8=TypedChars(true,24,8.,Len);
  const bool bOff=TypedChars(false,24,0.,Len)==Len&&TypedChars(false,24,3.,Len)==Len&&TypedChars(false,17,8.,Len)==Len;
  const bool bWeeks=TypedChars(true,10,0.,Len)==Len&&TypedChars(true,3,0.,Len)==Len&&TypedChars(true,28,0.,Len)==Len&&TypedChars(true,17,0.,Len)==0&&TypedChars(true,17,1.49,Len)==0
   &&TypedChars(true,17,TypeDelayS,Len)==1&&TypedChars(true,27,6.6,Len)==Len&&TypedChars(true,24,std::numeric_limits<double>::quiet_NaN(),Len)==0&&TypedChars(true,24,3.,0)==0;
  bool bRising=true;int32 Was=0;for(int32 I=0;I<=100;++I){const int32 N=TypedChars(true,24,I*.1,Len);bRising&=N>=Was;Was=N;}
  // the rhythm: three even steps and the fourth early (.62 of a step), again
  const double S1=TypedAt(1,Len)-TypedAt(0,Len),S2=TypedAt(2,Len)-TypedAt(1,Len),S3=TypedAt(3,Len)-TypedAt(2,Len),S4=TypedAt(4,Len)-TypedAt(3,Len),S5=TypedAt(5,Len)-TypedAt(4,Len);
  const bool bRhythm=S1>0.&&FMath::IsNearlyEqual(S1,S2)&&FMath::IsNearlyEqual(S2,S3)&&FMath::IsNearlyEqual(S4,TypeFourthK*S1)&&FMath::IsNearlyEqual(S5,S1)&&FMath::IsNearlyEqual(TypedAt(Len-1,Len),TypeDelayS+TypeLongS);
  // the session's clock: opened at 10 s (the page's opening 1), 60 paints a second with a 1 s hitch and a 4 s spell culled out of view
  // on the way: at 3 s part, at 8 s whole, from the wall clock; the page opened again (epoch 2) begins again; the page not open: nothing
  double OpenAt=-1;uint32 EpochWas=0;FString TypedRow;
  const auto Paint=[&](double At,bool bOpen,uint32 Epoch){return TypeStep(OpenAt,EpochWas,TypedRow,Mark,true,bOpen,Epoch,At,24);};
  int32 First=Paint(10.,true,1),Mid=0,Whole=0;
  for(int32 I=1;I<=480;++I){if((I>60&&I<120)||(I>200&&I<440))continue;const int32 N=Paint(10.+I/60.,true,1);if(I==180)Mid=N;if(I==480)Whole=N;}
  const int32 MidLo=TypedChars(true,24,3.-1./60.,Len),MidHi=TypedChars(true,24,3.+1./60.,Len);
  const int32 Again=Paint(30.,true,2),Closed=Paint(31.,false,2);
  double OpenB=-1;uint32 EpochB=0;FString RowB;
  const int32 OffStep=TypeStep(OpenB,EpochB,RowB,Mark,false,true,1,5.,24),Week2Step=TypeStep(OpenB,EpochB,RowB,Mark,true,true,1,5.,10);
  Check(IConsoleManager::Get().FindConsoleVariable(TEXT("s47.hive.OpsType"))!=nullptr&&S47FreeformOpsLogLocal::OflCvType.GetValueOnAnyThread()==1
   &&At0==0&&At3>0&&At3<Len&&At8==Len&&bOff&&bWeeks&&bRising&&bRhythm&&First==0&&Mid>=MidLo&&Mid<=MidHi&&Mid>0&&Mid<Len&&Whole==Len&&Again==0&&Closed==0&&OffStep==Len&&Week2Step==Len,
   FString::Printf(TEXT("OpsType: weeks 3-4 the foreign row types itself in: 0 s %d, 3 s %d, 8 s %d of %d characters in the mark's rhythm; a hitch or the row culled goes on from the wall clock, the page opened again begins again; weeks 1-2, 28-30 and s47.hive.OpsType 0 whole at once; default 1"),At0,At3,At8,Len));
 }
 return bOk;
}
