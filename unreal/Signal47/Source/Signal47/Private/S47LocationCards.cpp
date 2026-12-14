#include "S47LocationCards.h"
#include "S47EventPlaces.h"
#include "S47FarmWorld.h"
#include "S47Dossier.h"
#include "S47Flow.h"
#include "S47Ledger.h"
#include "S47Weather.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Places.h"
#include "S47TownSites.h"
#include "S47UI.h"
#include "S47Web.h"
#include "S47World.h"
#include "SS47FieldMap.h"

// UI-20261112 (Tom)
namespace
{
 // The place catalogue with no game behind it: the table's own numbers, for the self-test and before a session has its own.
 const FS47EventPlaces& PureCatalogue(){static const FS47EventPlaces C(nullptr);return C;}
 // Caliche as one comes into it by the road: the street from the crossing to the south end, the walks and the fronts each side.
 bool InCaliche(double X,double Z){return FMath::Abs(X)<=30&&Z>=2016&&Z<=2262;}
 // What is remembered while a session runs: the day each card was last shown, real seconds since the last card, the next look.
 struct FState{const void* Session=nullptr;TMap<FString,int32> Shown;double Since=1e9,LookIn=0;int32 DayShown=0;};
 FState State;
}

namespace S47LocationCards
{
 const TArray<FCard>& Cards()
 {
  // A place of its own before an area. The names are the game's own: the signs, the survey sheet, the place names.
  static const TArray<FCard> Table={
   // the station and what stands by it
   {TEXT("saro"),TEXT("saro"),TEXT("SARO RADIO OBSERVATORY"),County,95,true,false},
   {TEXT("motel"),TEXT("motel"),TEXT("SIERRA MOTOR COURT"),County,22,false,false},
   {TEXT("farm"),TEXT(""),TEXT("ALDERETE FARM"),County,0,true,false},
   {TEXT("substation"),TEXT(""),TEXT("CALICHE JUNCTION SUBSTATION"),County,0,false,false},
   {TEXT("station01"),TEXT(""),TEXT("STATION 01"),County,0,true,false},
   // Caliche: the town as one drives in, then each front as one comes to its door
   {TEXT("caliche"),TEXT(""),TEXT("CALICHE"),County,0,true,false},
   {TEXT("diner"),TEXT("diner"),TEXT("MESA DINER"),Town,20,false,false},
   {TEXT("gas"),TEXT("gas"),TEXT("CALICHE GAS STATION"),Town,12,false,true},
   {TEXT("sheriff"),TEXT("sheriff"),TEXT("SHERIFF'S SUBSTATION"),Town,7,false,true},
   {TEXT("laundry"),TEXT("laundry"),TEXT("CALICHE COIN LAUNDRY"),Town,7,false,true},
   {TEXT("cinema"),TEXT("cinema"),TEXT("PLAZA CINEMA"),Town,7,false,true},
   {TEXT("feed"),TEXT("feed"),TEXT("CALICHE FEED & SEED"),Town,8,false,true},
   {TEXT("church"),TEXT("church"),TEXT("THE CHURCH"),Town,8,false,true},
   {TEXT("souvenir"),TEXT("souvenir"),TEXT("SOUVENIR SHOP"),Town,7,false,true},
   {TEXT("radio"),TEXT("radio"),TEXT("1420 AM STUDIO"),Town,7,false,true},
   {TEXT("school"),TEXT("school"),TEXT("CALICHE SCHOOL"),Town,30,false,false},
   {TEXT("grange"),TEXT("grange"),TEXT("GRANGE HALL"),Town,22,false,false},
   {TEXT("trailers"),TEXT("trailers"),TEXT("TRAILER PARK"),Town,36,false,false},
   {TEXT("breather"),TEXT("breather"),TEXT("THE BREATHER"),Town,16,false,false},
   // out on the land
   {TEXT("baca"),TEXT("baca"),TEXT("THE BACA PLACE"),County,36,false,false},
   {TEXT("windmill"),TEXT("windmill"),TEXT("WINDMILL, BACA LEASE"),County,28,false,false},
   {TEXT("tank"),TEXT("tank"),TEXT("STOCK TANK, THE OLD GRADE"),County,28,false,false},
   {TEXT("mine"),TEXT("mine"),TEXT("ESPERANZA MINE"),County,32,false,false},
   {TEXT("shack"),TEXT("shack"),TEXT("LINE SHACK"),County,24,false,false},
   {TEXT("cairn"),TEXT("cairn"),TEXT("SURVEY CAIRN"),County,20,false,false},
   {TEXT("trough"),TEXT("trough"),TEXT("SALT LICK AND TROUGH"),County,22,false,false},
   // Critic 12 Nov: "saucer" is a banned word in the thoughts and the cards, but SAUCER ROCK is the place's own local name (FS47Places:
   // "Saucer Rock", a hoodoo shaped like a cup and saucer, initials in it back to 1951), used on the map and in its record: kept, and
   // the one name the banned list lets through (LocalNames in SelfTest).
   {TEXT("saucer_rock"),TEXT("saucer_rock"),TEXT("SAUCER ROCK"),County,30,false,false},
  };
  return Table;
 }
 const FCard* Find(const FString& Id){return Cards().FindByPredicate([&](const FCard& C){return Id==C.Id;});}
 // Only landmarks may stand outside the catalogue. A rejected building must
 // not regain its original position through the static site definitions.
 bool LandmarkSpot(const TCHAR* Id,FVector2D& Out)
 {
  const auto* Site=S47TownSites::Find(Id);
  if(!Site||!Site->bLandmark)return false;
  Out=FVector2D(Site->X,Site->Z);
  return true;
 }
 bool Spot(const FCard& C,const FS47EventPlaces& Catalogue,FVector2D& Out)
 {
  if(!C.Place||!*C.Place)return false;
  if(const FS47EventPlace* P=Catalogue.Find(C.Place)){Out=C.bDoor?FVector2D(P->EntryX,P->EntryZ):FVector2D(P->X,P->Z);return true;}
  return LandmarkSpot(C.Place,Out);
 }
 FString At(const FS47EventPlaces& Catalogue,const FString& Area,const FString& PlaceName,bool bRoad,double X,double Z)
 {
  if(Area==TEXT("station01"))return TEXT("station01");
  if(Area==TEXT("room6"))return TEXT("motel");
  if(PlaceName==SubstationName)return TEXT("substation");
  if(!bRoad||!FMath::IsFinite(X)||!FMath::IsFinite(Z))return FString();
  const FVector2D Me(X,Z);
  const FCard* Best=nullptr;double BestM=0;
  for(const FCard& C:Cards())
  {
   FVector2D S;
   if(C.bArea||!Spot(C,Catalogue,S))continue;
   const double Away=FVector2D::Distance(Me,S);
   if(Away<=C.Radius&&(!Best||Away<BestM)){Best=&C;BestM=Away;}
  }
  if(Best)return Best->Id;
  if(S47FarmWorld::InRoadAccess(X,Z))return TEXT("farm");
  if(InCaliche(X,Z))return TEXT("caliche");
  for(const FCard& C:Cards())
  {
   FVector2D S;
   if(C.bArea&&Spot(C,Catalogue,S)&&FVector2D::Distance(Me,S)<=C.Radius)return C.Id;
  }
  return FString();
 }
 bool May(bool bShownToday,bool bArea,bool bDriving,double Speed,double SinceLast)
 {
  if(bShownToday||SinceLast<MinGap)return false;
  return !bDriving||bArea||FMath::Abs(Speed)<=FastMps;
 }
 FString Clock(double GameClock){return FS47Places::SlipClock(GameClock);}
 TArray<FString> Lines(const FCard& C,double GameClock){return {FString(C.Line1),FString(C.Line2),Clock(GameClock)};}
 double LineStart(const TArray<FString>& L,int32 Line)
 {
  double T=0;
  for(int32 I=0;I<Line&&I<L.Num();++I)T+=L[I].Len()/CharsPerSec+LinePause;
  return T;
 }
 int32 Typed(const TArray<FString>& L,int32 Line,double T)
 {
  if(!L.IsValidIndex(Line)||!FMath::IsFinite(T))return 0;
  return FMath::Clamp(int32(FMath::FloorToDouble((T-LineStart(L,Line))*CharsPerSec+1e-6)),0,L[Line].Len());
 }
 double TypeSecs(const TArray<FString>& L){return L.Num()?LineStart(L,L.Num()-1)+L.Last().Len()/CharsPerSec:0.;}
 double Life(const TArray<FString>& L){return TypeSecs(L)+Hold+FadeSecs;}
 double Alpha(const TArray<FString>& L,double T)
 {
  if(!FMath::IsFinite(T)||T<0)return 0;
  const double Out=FMath::Clamp((T-TypeSecs(L)-Hold)/FadeSecs,0.,1.);
  return 1.-Out*Out*(3.-2.*Out);
 }
 const TCHAR* Milestone(int32 Day)
 {
  switch(Day)
  {
   case 7:return TEXT("ONE WEEK AT SARO");
   case 14:return TEXT("TWO WEEKS AT SARO");
   case 22:return TEXT("THE NIGHTS GET WORSE FROM HERE");
   case 30:return TEXT("A MONTH AT SARO");
   default:return nullptr;
  }
 }
 FString DayWord(int32 Day)
 {
  Day=FMath::Max(1,Day);
  if(!FString::FromInt(Day).Contains(TEXT("47")))return FString::Printf(TEXT("DAY %d"),Day);
  // the number itself is never printed: Roman numerals
  static const int32 V[]={1000,900,500,400,100,90,50,40,10,9,5,4,1};
  static const TCHAR* const R[]={TEXT("M"),TEXT("CM"),TEXT("D"),TEXT("CD"),TEXT("C"),TEXT("XC"),TEXT("L"),TEXT("XL"),TEXT("X"),TEXT("IX"),TEXT("V"),TEXT("IV"),TEXT("I")};
  FString Out;int32 N=Day;
  for(int32 I=0;I<13;++I)while(N>=V[I]){Out+=R[I];N-=V[I];}
  return TEXT("DAY ")+Out;
 }
 TArray<FString> DayLines(int32 Day,const FDateTime& Date,double GameClock,int32 Seed)
 {
  const FString Dot=TEXT(" · ");
  FString Third=Clock(GameClock);
  if(const TCHAR* Mile=Milestone(Day))Third+=Dot+Mile;
  else
  {
   // the day's weather by the hour (S47Weather::Day, the one the paper prints) and the moon of the date; what is not known is left out
   const S47Weather::FDay Wx=S47Weather::Day(Seed,Day);
   const double H=FMath::Fmod(FMath::Max(0.,GameClock),86400.)/3600.;
   const float Cover=H<12?Wx.CloudAm:H<19?Wx.CloudPm:Wx.CloudNight;
   const bool bSand=Wx.bDust&&H>=Wx.DustFrom&&H<Wx.DustTo;
   const TCHAR* Sky=bSand?TEXT("BLOWING SAND"):(Wx.bShower&&FMath::Abs(H-Wx.ShowerAt)<2.)?TEXT("SHOWERS"):Cover<.25f?TEXT("CLEAR"):Cover<.62f?TEXT("PARTLY CLOUDY"):TEXT("CLOUDY");
   Third+=Dot+Sky;
   // the moon is in the sky of the night; by day it is left out
   const FString Phase=S47Weather::MoonPhase(Date).ToUpper();
   if((H>=19||H<5.5)&&!Phase.IsEmpty())Third+=Dot+Phase;
  }
  return {DayWord(Day),S47Ledger::DateLine(Date),Third};
 }
 bool DayDue(int32 Day,int32 ShownDay,bool bPlaceCardUp,bool bInvasion){return Day>=2&&Day>ShownDay&&!bPlaceCardUp&&!bInvasion;}
 void Step(US47Main* M,double Dt)
 {
  if(!IsValid(M)||!FMath::IsFinite(Dt)||Dt<=0)return;
  if(!M->IsFreeform()||!M->Freeform||!M->UI||!M->Flow){if(State.Session)State=FState();return;}
  if(State.Session!=M->Freeform.Get()){State=FState();State.Session=M->Freeform.Get();}
  State.Since+=Dt;
  if((State.LookIn-=Dt)>0)return;
  State.LookIn=Look;
  if(!M->Flow->bLocationCards||M->Mode!=US47Main::EMode::Play||M->ModalOpen()||M->UI->Faded()||M->Freeform->Held())return;
  double X=0,Z=0,Facing=0;FString Area;bool bWheel=false;
  {
   // DAY-CARD-20261116: the new day's card first, once. The HUD says false while a place's card is up, and it waits; a
   // conversation or an event (OneAtATime) holds it too; INVASION is Held() above
   const int32 Today=M->Freeform->Day();
   if(DayDue(Today,State.DayShown,false,false)&&!M->OneAtATime())
   {
    const TArray<FString> D=DayLines(Today,M->Freeform->Date(),M->Freeform->Clock(),M->Freeform->Seed());
    if(M->UI->LocationCard(D[0],D[1],D[2])){State.DayShown=Today;State.Since=0;UE_LOG(LogTemp,Display,TEXT("S47: day card: %s / %s / %s"),*D[0],*D[1],*D[2]);}
    return;
   }
  }
  const bool bRoad=S47FieldMap::Me(M,X,Z,Facing,Area,bWheel);
  if(Area.IsEmpty()&&M->Web)Area=M->Web->Area();
  const FS47EventPlaces& Catalogue=M->Freeform->EventPlaces?*M->Freeform->EventPlaces:PureCatalogue();
  const FString Id=At(Catalogue,Area,M->Flow->PlaceName(),bRoad,X,Z);
  const FCard* C=Id.IsEmpty()?nullptr:Find(Id);
  if(!C)return;
  const int32 Day=M->Freeform->Day();
  const int32* Was=State.Shown.Find(Id);
  const double Speed=bWheel&&M->World?M->World->DrivingSpeed():0.;
  if(!May(Was&&*Was==Day,C->bArea,bWheel,Speed,State.Since))return;
  const TArray<FString> L=Lines(*C,M->Freeform->Clock());
  if(!M->UI->LocationCard(L[0],L[1],L[2]))return;
  State.Shown.Add(Id,Day);State.Since=0;
  UE_LOG(LogTemp,Display,TEXT("S47: location card (%s): %s / %s / %s"),*Id,*L[0],*L[1],*L[2]);
 }
 void Save(const void* Session,int32 Today,const S47J::FObj& O)
 {
  if(!O.IsValid()||!Session||State.Session!=Session)return;
  S47J::FObj Kept=S47J::New();bool bAny=false;
  for(const TPair<FString,int32>& Was:State.Shown)if(Was.Value==Today&&Find(Was.Key)){S47J::Set(Kept,*Was.Key,Was.Value);bAny=true;}
  if(bAny)S47J::Set(O,TEXT("locationCards"),Kept);
  if(State.DayShown>0)S47J::Set(O,TEXT("dayCard"),State.DayShown); // DAY-CARD-20261116: the day whose card has been shown
 }
 void Load(const void* Session,const S47J::FObj& Saved)
 {
  State=FState();State.Session=Session;
  State.DayShown=FMath::Clamp(S47J::Int(Saved,TEXT("dayCard")),0,100000);
  const S47J::FObj Kept=S47J::Obj(Saved,TEXT("locationCards"));
  if(!Kept.IsValid())return;
  for(const auto& Was:Kept->Values)
  {
   const FString Key(Was.Key.ToView());
   double Day=0;
   if(Find(Key)&&Was.Value.IsValid()&&Was.Value->TryGetNumber(Day)&&FMath::IsFinite(Day)&&Day>=1&&Day<=100000)State.Shown.Add(Key,int32(Day));
  }
 }
 bool SelfTest(TArray<FString>& Out)
 {
  bool bOk=true;
  auto Check=[&](bool Cond,const FString& What){Out.Add(FString(Cond?TEXT("PASS "):TEXT("FAIL "))+What);bOk&=Cond;};
  const FS47EventPlaces& Cat=PureCatalogue();
  FVector2D Landmark;
  Check(LandmarkSpot(TEXT("breather"),Landmark)&&!LandmarkSpot(TEXT("school"),Landmark)
   &&!LandmarkSpot(TEXT("grange"),Landmark),TEXT("only landmarks have a location card without a catalogue entry"));
  // the words: capitals, short, the game's own county and town, no spoiler word
  static const TCHAR* const Banned[]={TEXT("47"),TEXT("1947"),TEXT("cable"),TEXT("tomas"),TEXT("taken"),TEXT("silhouette"),TEXT("8.15"),TEXT("alien"),TEXT("ufo"),TEXT("martian"),TEXT("third"),TEXT("saucer")};
  // the places' own local names that hold a banned word (the cup-and-saucer rock west of town, FS47Places' "Saucer Rock")
  static const TCHAR* const LocalNames[]={TEXT("SAUCER ROCK")};
  FString Bad;TSet<FString> Ids,Firsts;int32 Placed=0;bool bStand=true;
  for(const FCard& C:Cards())
  {
   const FString A=C.Line1,B=C.Line2;
   if(Ids.Contains(C.Id)||Firsts.Contains(A)||A.Len()<4||A.Len()>30||A!=A.ToUpper()||A.TrimStartAndEnd()!=A||(B!=County&&B!=Town))Bad=C.Id;
   Ids.Add(C.Id);Firsts.Add(A);
   for(const FString& W:{A,B})
   {
    FString Lo=W.ToLower();
    for(const TCHAR* Local:LocalNames)if(W==Local)Lo.Empty();
    for(const TCHAR* X:Banned)if(Lo.Contains(X))Bad=C.Id;
    for(const TCHAR Ch:W)if(Ch<32||Ch>126)Bad=C.Id;
    for(int32 I=0;I<W.Len();++I)if(W[I]=='C'&&(I==0||!FChar::IsAlpha(W[I-1]))&&(I+1>=W.Len()||!FChar::IsAlpha(W[I+1])))Bad=C.Id;
   }
   // a card with a place stands where the catalogue (or the site table) puts it, and standing there gives that card
   FVector2D S;
   if(!C.Place||!*C.Place)continue;
   ++Placed;
   if(!Spot(C,Cat,S)||C.Radius<=0||At(Cat,TEXT("road"),FString(),true,S.X,S.Y)!=C.Id){bStand=false;Out.Add(FString(TEXT("  (no ground for the card of "))+C.Id+TEXT(")"));}
  }
  Check(Bad.IsEmpty()&&Cards().Num()>=24,FString::Printf(TEXT("UI-1112: %d location cards, each a place and a town or county line in capitals, no spoiler word: %s"),Cards().Num(),*Bad));
  Check(bStand&&Placed>=20,FString::Printf(TEXT("UI-1112: %d cards stand on the place catalogue's own ground, and standing there gives that card"),Placed));
  // each known area has its card
  Check(At(Cat,TEXT("station01"),TEXT("STATION 01"),false,0,0)==TEXT("station01")&&At(Cat,TEXT("room6"),TEXT("Sierra Motor Court"),false,0,0)==TEXT("motel")
   &&At(Cat,TEXT("road"),SubstationName,true,-110,532)==TEXT("substation")&&At(Cat,TEXT("saro"),FString(),true,100,200)==TEXT("farm")
   &&At(Cat,TEXT("diner"),FString(),true,0,2140)==TEXT("caliche")&&At(Cat,TEXT("saro"),FString(),true,40,-270)==TEXT("saro"),
   TEXT("UI-1112: STATION 01, the motel room, the substation, the farm, Caliche's street and SARO's ground each give their card"));
  Check(At(Cat,TEXT("road"),FString(),true,0,1000).IsEmpty()&&At(Cat,TEXT("road"),FString(),true,600,600).IsEmpty()&&At(Cat,TEXT("roswell"),FString(),false,0,0).IsEmpty()&&At(Cat,TEXT("road"),FString(),false,0,2140).IsEmpty(),
   TEXT("UI-1112: the open highway, the open land and ground off the land's frame give no card"));
  {
   // a front on the street is its door: on the walk at the door yes, in the roadway driving past no
   FVector2D Door;const FCard* Feed=Find(TEXT("feed"));
   const bool bDoor=Feed&&Spot(*Feed,Cat,Door);
   Check(bDoor&&At(Cat,TEXT("diner"),FString(),true,Door.X+2,Door.Y+1)==TEXT("feed")&&At(Cat,TEXT("diner"),FString(),true,0,Door.Y)==TEXT("caliche"),
    TEXT("UI-1112: a front on the street gives its card at its door, the roadway past it gives the town's"));
  }
  {
   // Critic 12 Nov: today's cards go into the save and come back from it; another day's, an unknown id and a bad day do not.
   const FState Keep=State;static const int32 Owner=0;
   S47J::FObj Saved=S47J::New(),Cards0=S47J::New();
   S47J::Set(Cards0,TEXT("diner"),3);S47J::Set(Cards0,TEXT("gas"),2);S47J::Set(Cards0,TEXT("no_such_card"),3);S47J::Set(Cards0,TEXT("feed"),-4);S47J::Set(Saved,TEXT("locationCards"),Cards0);
   Load(&Owner,Saved);
   S47J::FObj Again=S47J::New();Save(&Owner,3,Again);
   const S47J::FObj Back=S47J::Obj(Again,TEXT("locationCards"));
   const bool bBack=Back.IsValid()&&Back->Values.Num()==1&&S47J::Int(Back,TEXT("diner"))==3;
   S47J::FObj Other=S47J::New();Save(&Keep,3,Other);
   State=Keep;
   Check(bBack&&!Other->HasField(TEXT("locationCards")),TEXT("UI-1112: today's cards are saved and read back (Continue does not type them again); another day's and unknown ones are not"));
  }
  // when: once a day, a gap between two, and from a truck at speed only an area's
  Check(May(false,false,false,0,1e9)&&!May(true,false,false,0,1e9)&&!May(false,false,false,0,MinGap-1)&&May(false,false,false,0,MinGap),
   TEXT("UI-1112: a card comes once a day for its place and never within 20 seconds of another"));
  Check(!May(false,false,true,FastMps+1,1e9)&&!May(false,false,true,-FastMps-1,1e9)&&May(false,false,true,FastMps-1,1e9)&&May(false,true,true,30,1e9)&&May(false,false,false,30,1e9),
   TEXT("UI-1112: from a truck at speed only an area's card; a place's own waits until it slows"));
  // the clock: 24 hours, never Story's numbers
  Check(Clock(23*3600.+42*60.)==TEXT("23:42")&&Clock(9*3600.+5*60.+86400.*3)==TEXT("09:05")&&!Clock(47*60.).Contains(TEXT("47"))&&Clock(8*3600.+15*60.)!=TEXT("08:15"),
   TEXT("UI-1112: the time is on the 24-hour clock and never one of Story's numbers"));
  // the typing: a letter at a time at 25 to 35 a second, line after line, then three seconds and gone
  bool bType=true;double Longest=0;
  for(const FCard& C:Cards())
  {
   const TArray<FString> L=Lines(C,23*3600.+42*60.);
   bType&=L.Num()==3&&L[2].Len()==5&&Typed(L,0,0)==0&&Typed(L,0,1./CharsPerSec)==1&&Typed(L,1,LineStart(L,1))==0&&Typed(L,2,TypeSecs(L))==L[2].Len();
   int32 Before=0;
   for(double T=0;T<=Life(L);T+=.01)
   {
    const int32 Now=Typed(L,0,T)+Typed(L,1,T)+Typed(L,2,T);
    // never two letters in a hundredth, never a letter of a line before the line above is whole
    bType&=Now>=Before&&Now-Before<=1&&(Typed(L,1,T)==0||Typed(L,0,T)==L[0].Len())&&(Typed(L,2,T)==0||Typed(L,1,T)==L[1].Len());
    Before=Now;
   }
   bType&=Before==L[0].Len()+L[1].Len()+L[2].Len();
   bType&=Alpha(L,0)==1&&Alpha(L,TypeSecs(L)+Hold-.01)==1&&Alpha(L,TypeSecs(L)+Hold+FadeSecs*.5)<1&&Alpha(L,Life(L)+.01)==0&&Alpha(L,-1)==0;
   Longest=FMath::Max(Longest,TypeSecs(L));
  }
  Check(bType&&CharsPerSec>=25&&CharsPerSec<=35&&Hold>=2.5&&Hold<=3.5&&Longest<3.,FString::Printf(TEXT("UI-1112: a card is typed a letter at a time at %.0f a second, line after line (the longest in %.1f s), stands %.0f s and fades"),CharsPerSec,Longest,Hold));
  Check(TickGain>0&&TickGain<=.25f&&ReturnGain<TickGain&&Find(TEXT("no_such"))==nullptr,TEXT("UI-1112: the tick is the teleprinter's type bar at a low level; an unknown card is none"));
  {
   // DAY-CARD-20261116: DAY 2, 7 and 22 as typed; once a day; waits for a place's card; none in INVASION; lint
   const FDateTime D2(1986,4,29),D7(1986,5,4),D22(1986,5,19);
   const TArray<FString> A=DayLines(2,D2,6*3600.,470047),B=DayLines(7,D7,8*3600.,470047),C=DayLines(22,D22,8*3600.,470047);
   Check(A.Num()==3&&A[0]==TEXT("DAY 2")&&A[1]==TEXT("TUESDAY, APRIL 29, 1986")&&A[2].StartsWith(TEXT("06:00 · "))&&!A[2].Contains(TEXT("AT SARO")),
    FString::Printf(TEXT("DAY-CARD: day 2 reads %s / %s / %s"),*A[0],*A[1],*A[2]));
   Check(B[0]==TEXT("DAY 7")&&B[2]==TEXT("08:00 · ONE WEEK AT SARO")&&C[0]==TEXT("DAY 22")&&C[2]==TEXT("08:00 · THE NIGHTS GET WORSE FROM HERE")
    &&DayLines(14,D7,8*3600.,1)[2].EndsWith(TEXT("TWO WEEKS AT SARO"))&&DayLines(30,D7,8*3600.,1)[2].EndsWith(TEXT("A MONTH AT SARO"))&&!Milestone(8)&&!Milestone(2),
    TEXT("DAY-CARD: day 7, 14, 22 and 30 carry their milestone line with the clock; other days none"));
   Check(DayWord(47)==TEXT("DAY XLVII")&&DayWord(147)==TEXT("DAY CXLVII")&&DayWord(46)==TEXT("DAY 46"),
    TEXT("DAY-CARD: a day number with a 47 in it is in Roman numerals"));
   Check(DayDue(2,0,false,false)&&DayDue(5,3,false,false)&&!DayDue(1,0,false,false)&&!DayDue(2,2,false,false)&&!DayDue(4,5,false,false),
    TEXT("DAY-CARD: a new day is due once (not day 1, not again the same day)"));
   Check(!DayDue(3,2,true,false)&&DayDue(3,2,false,false)&&!DayDue(3,2,false,true),TEXT("DAY-CARD: it waits while a place's card is up and never comes in INVASION"));
   {
    const FState Keep2=State;static const int32 Owner2=0;
    S47J::FObj Saved=S47J::New(),Back=S47J::New();
    S47J::Set(Saved,TEXT("dayCard"),5);Load(&Owner2,Saved);Save(&Owner2,5,Back);
    const bool bKept=S47J::Int(Back,TEXT("dayCard"))==5&&!DayDue(5,State.DayShown,false,false)&&DayDue(6,State.DayShown,false,false);
    State=Keep2;
    Check(bKept,TEXT("DAY-CARD: the day shown is saved and read back, so a load the same day does not show it again"));
   }
   TArray<FString> All;bool bLines=true;
   for(int32 Day=2;Day<=130;++Day)for(const double Hr:{8.,13.,20.,3.})
   {
    const TArray<FString> L=DayLines(Day,FDateTime(1986,4,28)+FTimespan::FromDays(Day-1),Hr*3600.+(Day%7)*60.,470047);
    bLines&=L.Num()==3&&L[0].Len()<=14&&L[2].Len()<=48;All.Append(L);
   }
   const FString Lint=S47Dossier::LintWords(All);
   Check(bLines&&Lint.IsEmpty(),FString::Printf(TEXT("DAY-CARD: the lines of days 2 to 130 are short and pass the word lint: %s"),*Lint.Left(200)));
  }
  Step(nullptr,.1);
  return bOk;
 }
}
