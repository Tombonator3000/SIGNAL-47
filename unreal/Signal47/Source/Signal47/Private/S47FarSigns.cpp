#include "S47FarSigns.h"
#include "S47AlienAgenda.h"
#include "S47Arroyo.h"
#include "S47Cairn.h"
#include "S47MissionFeed.h"
#include "S47MissionTank.h"
#include "S47NightRhythm.h"
#include "S47NightTiers.h"
#include "HAL/IConsoleManager.h"

// M1-FARSIGNS-20261121: the pure part of the far signs (S47FarSigns.h). The world's part is S47FarSignsPlay.cpp.
namespace S47FarSignsLocal
{
 TAutoConsoleVariable<int32> CvFarSigns(TEXT("s47.m1.FarSigns"),1,TEXT("M1 gap 9: the far signs of scenarios C, E, F and G (S47FarSigns.h): on their own nights a player at SARO outdoors hears the coyotes cut off and the knocking up the arroyo (C), sees a pale point on the rise toward the cairn (E), hears a windmill's vane screech and sees a tall dark shape on the sky line (F), hears the town's dogs stop together (G); on the road the feed store's lights flicker. Each writes a finding and pencils the map. 0 turns them all off."));
 constexpr uint32 SaltStart=0x46415253u;
 struct FDef{const TCHAR* Id;double From,To;};
 // Night hours. C before its visit hour (23:00); E and F from the glimpse hour; G from 21:00 (its log), before its wait (01:00, or 00:00 from night 22).
 const FDef Defs[FS47FarSigns::Count]={{TEXT("arroyo"),20.5,22.0},{TEXT("cairn"),24.2,26.2},{TEXT("tank"),24.2,26.0},{TEXT("feed"),21.0,22.9}};
 const TCHAR* Words8[]={TEXT("north"),TEXT("north-east"),TEXT("east"),TEXT("south-east"),TEXT("south"),TEXT("south-west"),TEXT("west"),TEXT("north-west")};
}

bool FS47FarSigns::Enabled(){return S47FarSignsLocal::CvFarSigns.GetValueOnGameThread()!=0;}
const TCHAR* FS47FarSigns::Id(EKind K){return S47FarSignsLocal::Defs[FMath::Clamp(int32(K),0,Count-1)].Id;}

bool FS47FarSigns::NightOn(EKind K,int32 Seed,int32 Night)
{
 if(!Enabled()||Night<1)return false;
 switch(K)
 {
  case EKind::Arroyo:return FS47Arroyo::Enabled()&&FS47Arroyo::LowNight(Seed,Night);
  // WEEK4-CURVE-20261125 (s47.alien.AgendaFarSigns, S47AlienAgenda.h): the observer's point and the tall shape go on in Retrieve.
  case EKind::Cairn:return FS47Cairn::Enabled()&&(FS47Cairn::HisNight(Seed,Night)||S47AlienAgenda::FarSignsTonight(Night));
  case EKind::Tank:return FS47MissionTank::Enabled()&&((Night>=FS47MissionTank::OpenNight(Seed)&&Night<=FS47MissionTank::LastNight)||S47AlienAgenda::FarSignsTonight(Night));
  case EKind::Feed:return FS47MissionFeed::Enabled()&&Night>=FS47MissionFeed::OpenNight(Seed)&&Night<=FS47MissionFeed::LastNight;
  default:return false;
 }
}
void FS47FarSigns::Window(EKind K,double& From,double& To)
{
 const auto& D=S47FarSignsLocal::Defs[FMath::Clamp(int32(K),0,Count-1)];From=D.From;To=D.To;
}
double FS47FarSigns::StartHour(EKind K,int32 Seed,int32 Night)
{
 double From=0,To=0;Window(K,From,To);
 return From+(To-From)*FS47NightRhythm::Roll(Seed,Night,S47FarSignsLocal::SaltStart+uint32(K));
}
double FS47FarSigns::Seconds(EKind K,bool bFromRoad)
{
 switch(K)
 {
  case EKind::Arroyo:return CutAt+2.5;
  case EKind::Cairn:return StandFor;
  case EKind::Tank:return ShapeAt+ShapeFor;
  case EKind::Feed:return bFromRoad?FlickerFor:BarkCutAt+1.5;
  default:return 0;
 }
}
FVector2D FS47FarSigns::Apparent(const FVector2D& From,const FVector2D& To,double MaxM)
{
 const FVector2D D=To-From;const double L=D.Size();
 if(!FMath::IsFinite(L)||L<=MaxM||L<1e-6)return To;
 return From+D*(MaxM/L);
}
FString FS47FarSigns::Compass(const FVector2D& From,const FVector2D& To)
{
 // x is east, z is south: north is -z.
 const FVector2D D=To-From;
 const double Az=FMath::RadiansToDegrees(FMath::Atan2(D.X,-D.Y)); // 0 north, 90 east
 const int32 I=int32(FMath::FloorToDouble(FMath::Fmod(Az+360.+22.5,360.)/45.))%8;
 return S47FarSignsLocal::Words8[I];
}
FString FS47FarSigns::Key(EKind K,int32 Night,bool bFromRoad){return FString::Printf(TEXT("farsign_%s%s_d%d"),Id(K),bFromRoad?TEXT("_road"):TEXT(""),Night);}
FString FS47FarSigns::Record(EKind K,const FString& Clock,const FString& Way,bool bFromRoad,bool bFull)
{
 switch(K)
 {
  case EKind::Arroyo:return FString::Printf(TEXT("At %s, from SARO, to the %s: coyotes up the wash, a lot of them. Then a knocking carried up it, two and two, steady as a pulse. Then the coyotes stopped, all at once, in the middle of a howl. Pencilled on the field map."),*Clock,*Way);
  case EKind::Cairn:return FString::Printf(TEXT("At %s, from SARO, to the %s on the rise: a pale point, standing. No pole under it, no fire. A few seconds, and then it was not there. Pencilled on the field map."),*Clock,*Way);
  case EKind::Tank:return bFull?FString::Printf(TEXT("At %s, from SARO, far out to the %s: a windmill's vane screeching, and not a breath of wind to turn it. Once, against the sky line out that way, something tall and dark, standing. Pencilled on the field map."),*Clock,*Way)
   :FString::Printf(TEXT("At %s, from SARO, far out to the %s: a windmill's vane screeching, and not a breath of wind to turn it. Pencilled on the field map."),*Clock,*Way);
  case EKind::Feed:return bFromRoad?FString::Printf(TEXT("At %s, from the road, to the %s: the lights in the feed store were flickering in town, slow, like something breathing behind the wall. Nobody's car outside. Pencilled on the field map."),*Clock,*Way)
   :FString::Printf(TEXT("At %s, from SARO, to the %s: every dog in town barked at once, and stopped together, in the middle of a bark. Pencilled on the field map."),*Clock,*Way);
  default:return FString();
 }
}
FString FS47FarSigns::Toast(EKind K,bool bFromRoad)
{
 switch(K)
 {
  case EKind::Arroyo:return TEXT("Coyotes, far up the wash. A knocking, two and two. Then the coyotes stop, all at once.");
  case EKind::Cairn:return TEXT("On the rise, far off: a pale point, standing.");
  case EKind::Tank:return TEXT("Far out, a windmill's vane screeches. There is no wind.");
  case EKind::Feed:return bFromRoad?TEXT("In town, the lights of the feed store are flickering."):TEXT("Every dog in town barks at once. Then none of them does.");
  default:return FString();
 }
}
bool FS47FarSigns::Plain(const FString& Text)
{
 const FString L=Text.ToLower();
 for(const TCHAR* W:{TEXT("taken"),TEXT("47"),TEXT("alien"),TEXT("nordic"),TEXT("creature"),TEXT("ufo"),TEXT("visitor"),TEXT("abduct"),TEXT("pale one"),TEXT("tall one"),TEXT("silver man")})if(L.Contains(W))return false;
 return true;
}

bool FS47FarSigns::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s far signs: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.m1.FarSigns"));
 const int32 Was=Cv?Cv->GetInt():1;
 if(Cv)Cv->Set(1,ECVF_SetByCode);
 // Only on the scenario's own nights: C on the low one's nights of week two, E on his nights of 8 to 21, F from its open night to 21, G from its open night to 24.
 // (WEEK4-CURVE-20261125: with s47.alien.AgendaFarSigns 0, as written; its own check follows.)
 IConsoleVariable* CvRet=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.alien.AgendaFarSigns"));
 const int32 WasRet=CvRet?CvRet->GetInt():1;
 if(CvRet)CvRet->Set(0,ECVF_SetByCode);
 {
  bool bC=true,bE=true,bF=true,bG=true;int32 NC=0,NE=0,NF=0,NG=0;
  for(int32 Seed=1;Seed<=120;++Seed)for(int32 N=1;N<=30;++N)
  {
   const bool C=NightOn(EKind::Arroyo,Seed,N),E=NightOn(EKind::Cairn,Seed,N),F=NightOn(EKind::Tank,Seed,N),G=NightOn(EKind::Feed,Seed,N);
   bC&=C==(FS47Arroyo::Enabled()&&FS47Arroyo::LowNight(Seed,N))&&(!C||(N>=FS47Arroyo::FirstNight&&N<=FS47Arroyo::LastNight));
   bE&=E==(FS47Cairn::Enabled()&&FS47Cairn::HisNight(Seed,N))&&(!E||(N>=8&&N<=21));
   bF&=F==(FS47MissionTank::Enabled()&&N>=FS47MissionTank::OpenNight(Seed)&&N<=21)&&(!F||(N>=15&&N<=21));
   bG&=G==(FS47MissionFeed::Enabled()&&N>=FS47MissionFeed::OpenNight(Seed)&&N<=24)&&(!G||(N>=18&&N<=24));
   NC+=C;NE+=E;NF+=F;NG+=G;
  }
  Check(bC&&bE&&bF&&bG&&NC>0&&NE>0&&NF>0&&NG>0,FString::Printf(TEXT("each sign comes only on its scenario's own nights (arroyo %d, cairn %d, tank %d, feed %d of 3600 seed-nights)"),NC,NE,NF,NG));
 }
 // WEEK4-CURVE-20261125: with s47.alien.AgendaFarSigns 1 (and the agenda on) the cairn's and the tank's signs come on every night of
 // 22 to 29 as well, never on the leaving night (30); nights 1 to 21 and the arroyo's and the feed store's as with it 0.
 if(CvRet)
 {
  bool bSame=true,bFour=true;
  const S47AlienAgenda::FTestHold H(1,1);
  TArray<uint8> Before;
  for(int32 Seed=1;Seed<=120;++Seed)for(int32 N=1;N<=30;++N)for(int32 K=0;K<Count;++K)Before.Add(NightOn(EKind(K),Seed,N)?1:0);
  {
   CvRet->Set(1,ECVF_SetByCode);
   int32 I=0;
   for(int32 Seed=1;Seed<=120;++Seed)for(int32 N=1;N<=30;++N)for(int32 K=0;K<Count;++K)
   {
    const bool bWas=Before[I++]!=0,bNow=NightOn(EKind(K),Seed,N);
    const bool bExtra=(EKind(K)==EKind::Cairn&&FS47Cairn::Enabled())||(EKind(K)==EKind::Tank&&FS47MissionTank::Enabled());
    if(N>=22&&N<=29&&bExtra)bFour&=bNow;else bSame&=bNow==bWas;
   }
   CvRet->Set(0,ECVF_SetByCode);
  }
  Check(bSame&&bFour,TEXT("s47.alien.AgendaFarSigns 1: the cairn's point and the tank's shape every night of 22 to 29 (Retrieve), never on night 30; every other night and kind as with it 0"));
 }
 // Never nights 1 to 4 (the first week has no scenario), and off with the cvar.
 {
  bool bWeekOne=true;
  for(int32 Seed=1;Seed<=120;++Seed)for(int32 N=1;N<=7;++N)for(int32 K=0;K<Count;++K)bWeekOne&=!NightOn(EKind(K),Seed,N);
  bool bOff=true;
  if(Cv)
  {
   Cv->Set(0,ECVF_SetByCode);
   for(int32 Seed=1;Seed<=60;++Seed)for(int32 N=1;N<=30;++N)for(int32 K=0;K<Count;++K)bOff&=!NightOn(EKind(K),Seed,N);
   Cv->Set(1,ECVF_SetByCode);
  }
  Check(bWeekOne&&bOff&&Enabled(),TEXT("none in the first week, and s47.m1.FarSigns 0 turns every one of them off"));
 }
 // Hours: inside each window, one start a night by the seed; a figure only from the glimpse hour; none in the scenario's own visit or wait.
 {
  bool bIn=true,bTier=true,bSame=true,bBefore=true;
  for(int32 Seed=1;Seed<=120;++Seed)for(int32 N=8;N<=24;++N)for(int32 K=0;K<Count;++K)
  {
   double A=0,B=0;Window(EKind(K),A,B);const double S=StartHour(EKind(K),Seed,N);
   bIn&=S>=A&&S<=B&&S==StartHour(EKind(K),Seed,N);
   if(Figure(EKind(K)))bTier&=S>=S47NightTiers::GlimpseHour(N)&&S47NightTiers::Allows(ES47Allowed::Glimpse,FMath::Fmod(S,24.),N);
   bSame&=HourOn(EKind(K),Seed,N,S)&&!HourOn(EKind(K),Seed,N,S+HourOpen+.1)&&!HourOn(EKind(K),Seed,N,S-.1);
  }
  for(int32 Seed=1;Seed<=120;++Seed)for(int32 N=8;N<=24;++N)
  {
   bBefore&=StartHour(EKind::Arroyo,Seed,N)+HourOpen<=FS47Arroyo::VisitHour&&StartHour(EKind::Tank,Seed,N)+HourOpen<=FS47MissionTank::FromHour;
   bBefore&=StartHour(EKind::Feed,Seed,N)+HourOpen<=FS47MissionFeed::FromHour(N);
  }
  Check(bIn&&bTier&&bSame&&bBefore,TEXT("each starts once a night inside its window by the seed; the pale point and the dark shape hold to the glimpse hour; all of them come before their scenario's own visit or wait"));
 }
 // The apparent source keeps the bearing and is never further than MaxM; a nearer place is its own point.
 {
  bool bOk=true;
  for(double D=1;D<3000;D+=37)for(int32 A=0;A<360;A+=23)
  {
   const double R=FMath::DegreesToRadians(double(A));const FVector2D From(100,-50),To=From+FVector2D(FMath::Sin(R),-FMath::Cos(R))*D;
   const FVector2D P=Apparent(From,To);const double Away=FVector2D::Distance(From,P);
   bOk&=Away<=MaxApparentM+.01&&(D>MaxApparentM?FMath::IsNearlyEqual(Away,MaxApparentM,.01):FVector2D::Distance(P,To)<.01)&&Compass(From,P)==Compass(From,To);
  }
  Check(bOk,TEXT("the apparent source lies on the line to the place, within 430 m of the player, or is the place itself when nearer"));
  Check(Compass(FVector2D(0,0),FVector2D(0,-100))==TEXT("north")&&Compass(FVector2D(0,0),FVector2D(100,0))==TEXT("east")&&Compass(FVector2D(0,0),FVector2D(0,100))==TEXT("south")&&Compass(FVector2D(0,0),FVector2D(-70,70))==TEXT("south-west")
   &&Compass(FVector2D(31,-281),FVector2D(-320,430))==TEXT("south-west"),TEXT("the bearing's words follow the map: x east, z south (SARO to the cairn is south-west)"));
 }
 // The words: a finding for each, with the clock and the way, no kind of being named, nothing explained; each its own key per night.
 {
  bool bPlain=true,bClock=true,bKeys=true;
  for(int32 K=0;K<Count;++K)for(const bool bRoad:{false,true})
  {
   const FString R=Record(EKind(K),TEXT("00:41"),TEXT("south-west"),bRoad),T=Toast(EKind(K),bRoad);
   if(K==int32(EKind::Tank)&&!Record(EKind::Tank,TEXT("00:41"),TEXT("south-west"),false,false).Contains(TEXT("screeching")))bPlain=false;
   if(K==int32(EKind::Tank)&&Record(EKind::Tank,TEXT("00:41"),TEXT("south-west"),false,false).Contains(TEXT("tall and dark")))bPlain=false;
   bPlain&=Plain(R)&&Plain(T)&&!R.IsEmpty()&&!T.IsEmpty();bClock&=R.Contains(TEXT("00:41"))&&R.Contains(TEXT("south-west"))&&R.Contains(TEXT("Pencilled on the field map"));
   bKeys&=Key(EKind(K),9,bRoad)==Key(EKind(K),9,bRoad)&&Key(EKind(K),9,bRoad)!=Key(EKind(K),10,bRoad)&&Key(EKind(K),9,false)!=Key(EKind((K+1)%Count),9,false);
  }
  bKeys&=Key(EKind::Feed,9,true)!=Key(EKind::Feed,9,false);
  Check(bPlain&&bClock&&bKeys&&!Plain(TEXT("An alien at the cairn"))&&!Plain(TEXT("the Pale One")),TEXT("the findings and toasts carry the clock and the way and name no kind of being; each sign has its own key a night"));
 }
 // The run: lasts as long as its beats say; the road run is the feed store's only.
 {
  const bool bLen=Seconds(EKind::Arroyo,false)>CutAt&&Seconds(EKind::Cairn,false)==StandFor&&Seconds(EKind::Tank,false)>ShapeAt+ShapeFor-.01&&Seconds(EKind::Feed,true)==FlickerFor&&Seconds(EKind::Feed,false)>BarkCutAt;
  FRun R;R.Start(EKind::Tank,false,FVector2D(1,2),FVector2D(3,4));const bool bStart=R.Active==int32(EKind::Tank)&&R.Where.X==1&&R.Place.Y==4;R.Stop();
  Check(bLen&&bStart&&R.Active==-1,TEXT("a run lasts as long as its beats and stops clean"));
 }
 if(Cv)Cv->Set(Was,ECVF_SetByCode);
 if(CvRet)CvRet->Set(WasRet,ECVF_SetByCode);
 return OK;
}
