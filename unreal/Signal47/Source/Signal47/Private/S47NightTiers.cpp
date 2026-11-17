#include "S47NightTiers.h"
#include "S47Freeform.h"
#include "S47NightRhythm.h"
#include "S47Geo.h"

namespace S47NightTiers
{
bool AtMotelCourt(double X,double Z)
{
 const S47Geo::FRect& R=S47Geo::MOTEL_RECT();
 return X>=R.MinX&&X<=R.MaxX+1&&Z>=R.MinZ-4&&Z<=R.MaxZ+4;
}
bool AwayOutdoors(const FString& Area,double X,double Z,bool bDriving,TFunctionRef<bool()> RoofAsk)
{
 if(Area.IsEmpty())return false;
 // The world keeps the motel's lot in SARO's area (US47World's AreaOf): told by where, not by the name.
 const bool bSaroGround=(Area==TEXT("saro")||Area==TEXT("motel"))&&(FVector2D(X,Z).Size()<SaroGroundM||AtMotelCourt(X,Z));
 if(bSaroGround)return false;
 return bDriving||!RoofAsk();
}
bool NearEarlyNight(int32 Seed,int32 Night){return FS47NightRhythm::Roll(Seed,Night,0x4e454152u)<NearEarlyShare;}
bool NearContactMay(double HourOfDay,int32 Night,float WeekDanger,int32 Seed)
{
 if(!(WeekDanger>0.f))return false;
 return NightHour(HourOfDay)>=NearFreeHour||NearEarlyNight(Seed,Night);
}
const TCHAR* Name(ES47Allowed Tier){return Tier==ES47Allowed::Full?TEXT("full"):Tier==ES47Allowed::Glimpse?TEXT("glimpse"):TEXT("hint");}
bool FromName(const FString& Text,ES47Allowed& Out)
{
 if(Text==TEXT("hint")){Out=ES47Allowed::Hint;return true;}
 if(Text==TEXT("glimpse")){Out=ES47Allowed::Glimpse;return true;}
 if(Text==TEXT("full")){Out=ES47Allowed::Full;return true;}
 return false;
}

bool SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s night tiers: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 const auto Is=[](double Hour,int32 Night,ES47Allowed T){return At(Hour,Night)==T;};
 // Week one (night 3), and the same on the second and third weeks.
 Check(Is(23.5,3,ES47Allowed::Hint)&&Is(19,3,ES47Allowed::Hint)&&Is(14,3,ES47Allowed::Hint),TEXT("23:30 in the first week holds hints only, as does the evening and the day"));
 Check(Is(.5,3,ES47Allowed::Glimpse)&&Is(0,3,ES47Allowed::Glimpse)&&Is(1.99,3,ES47Allowed::Glimpse),TEXT("00:30 is a glimpse, from midnight until two"));
 Check(Is(2+10/60.,3,ES47Allowed::Full)&&Is(2,3,ES47Allowed::Full)&&Is(4.5,20,ES47Allowed::Full),TEXT("02:10 is full, from two"));
 Check(Is(23+10/60.,21,ES47Allowed::Hint)&&Is(1+10/60.,21,ES47Allowed::Glimpse),TEXT("the last night of the third week has no creep yet"));
 // Week four.
 Check(Is(23+10/60.,22,ES47Allowed::Glimpse)&&Is(22.9,22,ES47Allowed::Hint)&&Is(1+10/60.,22,ES47Allowed::Full)&&Is(.9,28,ES47Allowed::Glimpse),TEXT("in the fourth week 23:10 is a glimpse and 01:10 full"));
 // The order: what holds more holds less too; an authored early start only when it is set.
 Check(Allows(ES47Allowed::Hint,2.5,3)&&Allows(ES47Allowed::Glimpse,2.5,3)&&Allows(ES47Allowed::Glimpse,.5,3)&&!Allows(ES47Allowed::Full,.5,3),TEXT("a full hour allows a glimpse and a hint, a glimpse hour not a full meeting"));
 Check(!Allows(ES47Allowed::Full,23.5,2)&&Allows(ES47Allowed::Full,23.5,2,true)&&!Allows(ES47Allowed::Glimpse,22,2,false),TEXT("an authored exception starts early only when it is set"));
 Check(FMath::IsNearlyEqual(FromClockHour(ES47Allowed::Full,3),2.)&&FMath::IsNearlyEqual(FromClockHour(ES47Allowed::Full,22),1.)&&FMath::IsNearlyEqual(FromClockHour(ES47Allowed::Glimpse,3),0.)&&FMath::IsNearlyEqual(FromClockHour(ES47Allowed::Glimpse,22),23.),TEXT("the edges as clock hours: 02:00 and 00:00, 01:00 and 23:00 in the fourth week"));
 {ES47Allowed T=ES47Allowed::Hint;Check(FromName(TEXT("glimpse"),T)&&T==ES47Allowed::Glimpse&&FromName(Name(ES47Allowed::Full),T)&&T==ES47Allowed::Full&&!FromName(TEXT("near"),T),TEXT("the names read back"));}
 // DARK-OUT-20261117 (Tom, 17 November): out in the county the dark opens the tiers, earlier each week; SARO keeps the hours above.
 {
  const auto Out=[](double Hour,int32 Night,ES47Allowed T){return AtPlace(Hour,Night,true)==T;};
  Check(Out(19+10/60.,2,ES47Allowed::Glimpse)&&Out(18.5,2,ES47Allowed::Hint)&&Out(23.9,3,ES47Allowed::Glimpse)&&Out(0,3,ES47Allowed::Full)&&Out(1,7,ES47Allowed::Full),
   TEXT("away outdoors in the first week: a glimpse from dark (19:10 on night 2, not 18:30), a full meeting from midnight"));
  // The first night is authored: SARO's tiers out there too.
  Check(Out(19+10/60.,1,ES47Allowed::Hint)&&Out(23.5,1,ES47Allowed::Hint)&&Out(.5,1,ES47Allowed::Glimpse)&&Out(2.2,1,ES47Allowed::Full)&&FMath::IsNearlyEqual(FromClockHourAt(ES47Allowed::Full,1,true),2.)
   &&FMath::IsNearlyEqual(AwayStartHour(2.5,1),26.5),TEXT("night 1 keeps SARO's tiers and hours out in the county (the county opens from night 2)"));
  Check(Out(22.9,8,ES47Allowed::Glimpse)&&Out(23,8,ES47Allowed::Full)&&Out(21.9,15,ES47Allowed::Glimpse)&&Out(22,15,ES47Allowed::Full)&&Out(22,21,ES47Allowed::Full),
   TEXT("away outdoors full from 23:00 in the second week and 22:00 in the third"));
  Check(Out(19,22,ES47Allowed::Full)&&Out(19.5,28,ES47Allowed::Full)&&Out(18.9,22,ES47Allowed::Hint)&&Out(14,22,ES47Allowed::Hint),TEXT("away outdoors in the fourth week a full meeting at dark, never by day"));
  // At SARO (and indoors) nothing moved: the same answers as At, in every week.
  bool bSame=true;
  for(int32 Night=1;Night<=30;++Night)for(double H=0;H<24;H+=.25)bSame&=AtPlace(H,Night,false)==At(H,Night)&&uint8(AtPlace(H,Night,true))>=uint8(At(H,Night));
  Check(bSame&&Is(23.5,3,ES47Allowed::Hint)&&Is(1.5,10,ES47Allowed::Glimpse)&&Is(.5,22,ES47Allowed::Glimpse),TEXT("at SARO the tiers stand (glimpse 24, full 02; 23 and 01 in the fourth week), and away is never less"));
  Check(AllowsAt(ES47Allowed::Full,.5,3,true)&&!AllowsAt(ES47Allowed::Full,.5,3,false)&&!AllowsAt(ES47Allowed::Glimpse,20,3,false)&&AllowsAt(ES47Allowed::Glimpse,20,3,true)&&AllowsAt(ES47Allowed::Full,20,3,false,true),
   TEXT("00:30 in the first week: a full meeting out there, not at SARO; an authored early start as before"));
  Check(FMath::IsNearlyEqual(FromClockHourAt(ES47Allowed::Full,3,true),0.)&&FMath::IsNearlyEqual(FromClockHourAt(ES47Allowed::Full,10,true),23.)&&FMath::IsNearlyEqual(FromClockHourAt(ES47Allowed::Full,16,true),22.)
   &&FMath::IsNearlyEqual(FromClockHourAt(ES47Allowed::Full,22,true),19.)&&FMath::IsNearlyEqual(FromClockHourAt(ES47Allowed::Glimpse,2,true),19.)&&FMath::IsNearlyEqual(FromClockHourAt(ES47Allowed::Full,3,false),2.),
   TEXT("the county's edges as clock hours: 00:00, 23:00, 22:00, 19:00; glimpses from 19:00; SARO's 02:00"));
  // The place: the county on foot or in the truck; SARO's ground, the motel's court and any roof are not away.
  // (the motel's court: SARO's area at about -39, 684, some 685 m from the station; the roof asked only when the place leaves it open)
  {
   int32 Asked=0;const auto Roof=[&Asked]{++Asked;return true;};const auto Open=[]{return false;};
   const bool bAway=AwayOutdoors(TEXT("road"),900,0,false,Open)&&AwayOutdoors(TEXT("diner"),50,0,true,Roof)&&AwayOutdoors(TEXT("saro"),SaroGroundM+5,0,false,Open)&&AwayOutdoors(TEXT("road"),900,0,true,Roof)&&AwayOutdoors(TEXT("saro"),300,300,false,Open);
   const bool bNot=!AwayOutdoors(TEXT("saro"),40,0,false,Open)&&!AwayOutdoors(TEXT("saro"),40,0,true,Open)&&!AwayOutdoors(TEXT("diner"),50,0,false,Roof)&&!AwayOutdoors(TEXT("saro"),-39,684,false,Open)&&!AwayOutdoors(TEXT("saro"),-39,684,true,Open)&&!AwayOutdoors(FString(),900,0,false,Open);
   const int32 RoofBefore=Asked;
   const bool bNoAsk=!AwayOutdoors(TEXT("saro"),10,0,false,Roof)&&!AwayOutdoors(TEXT("saro"),-39,684,false,Roof)&&Asked==RoofBefore;
   Check(bAway&&bNot&&bNoAsk&&AtMotelCourt(-39,684)&&!AtMotelCourt(-39,400),
    TEXT("away outdoors: the road, Caliche and the land past SARO's ground, on foot or driving; not SARO's ground, the motel's court (\"saro\" at -39, 684) or under a roof, and the roof is not asked on SARO's ground"));
  }
  // A visit begun out there at 00:15 in the first week: running inside before two ends it; after two, or in the truck, it does not.
 Check(RoofEndsVisit(.25,3,true,false)&&RoofEndsVisit(1.9,10,true,false)&&!RoofEndsVisit(2.1,3,true,false)&&!RoofEndsVisit(.25,3,false,false)&&!RoofEndsVisit(.25,3,true,true)&&!RoofEndsVisit(1.1,22,true,false)&&RoofEndsVisit(23.5,22,true,false),
  TEXT("a county visit does not follow the player under a roof before SARO's full tier (02:00, 01:00 in the fourth week)"));
 // Their hours away: the night's own dice moved with the full tier, never before it, never later than SARO's.
  bool bAwayStart=true;
  for(int32 Seed:{0,1,47,123456})for(int32 Night=1;Night<=40;++Night)
  {
   const double S=FS47NightRhythm::StartHour(Seed,Night),A=AwayStartHour(S,Night);
   bAwayStart&=Night<CountyFrom?FMath::IsNearlyEqual(A,S+24.):A>=AwayFullHour(Night)-1e-9&&A<=S+24.+1e-9&&FMath::IsNearlyEqual(S+24.-A,FullHour(Night)-AwayFullHour(Night));
  }
  Check(bAwayStart,TEXT("their hours out there start as much earlier as the full tier does, from midnight (dark in the fourth week)"));
 }
 // NEAR-CONTACT-20261117 (Tom, 17 November): near contact never while the week's danger is 0, before 22:00 only on a few nights.
 {
  bool bFirstDays=true;
  for(int32 Seed:{0,1,47,123456})for(int32 Night=2;Night<=4;++Night)for(double H=0;H<24;H+=.25)bFirstDays&=!NearContactMay(H,Night,0.f,Seed);
  Check(bFirstDays,TEXT("near contact: no field or site visit while the week's danger is 0 (nights 2 to 4), at any hour"));
  int32 Early=0,Nights=0;bool bSame=true,bLate=true;
  for(int32 Seed=1;Seed<=500;++Seed)for(int32 Night=22;Night<=28;++Night)
  {
   ++Nights;const bool bAt20=NearContactMay(20.,Night,.85f,Seed);Early+=bAt20?1:0;
   bSame&=bAt20==NearContactMay(20.,Night,.85f,Seed)&&bAt20==NearEarlyNight(Seed,Night)&&NearContactMay(19.5,Night,.85f,Seed)==NearContactMay(21.9,Night,.85f,Seed);
   for(double H:{22.,22.5,23.9,0.,1.5,4.,5.9})bLate&=NearContactMay(H,Night,.85f,Seed)&&NearContactMay(H,Night-14,.7f,Seed);
  }
  // Not one answer for every game: two seeds part somewhere over two hundred nights.
  bool bSeedsPart=false;
  for(int32 Night=5;Night<205&&!bSeedsPart;++Night)bSeedsPart|=NearEarlyNight(1,Night)!=NearEarlyNight(2,Night);
  bSame&=bSeedsPart;
  const double Share=double(Early)/FMath::Max(1,Nights);
  Check(Share>=.08&&Share<=.25&&bSame,*FString::Printf(TEXT("near contact before 22:00 on about %.0f %% of nights (%.1f %% over %d), the same seed the same answer"),NearEarlyShare*100.f,Share*100.,Nights));
  Check(bLate&&NearContactMay(23.,5,.5f,0)&&NearContactMay(2.,8,.6f,0),TEXT("near contact from 22:00 as the tiers have it, from night 5"));
  // Only the county opens a full meeting before 22:00, and only in the fourth week: SARO's and indoors' full tier is never before it.
  bool bOnlyFourth=true;
  for(int32 Night=1;Night<=40;++Night)bOnlyFourth&=FullHour(Night)>=NearFreeHour&&(AwayFullHour(Night)<NearFreeHour)==(WeekOf(Night)>=4);
  Check(bOnlyFourth,TEXT("before 22:00 near contact is open only out in the county in the fourth week; SARO's and indoors' tiers unchanged"));
 }
 // From the session's clock: the small hours belong to the evening before (FS47FreeformSession::NightOf).
 {
  const double Night4Mid=4*86400.;
  Check(AtClock(Night4Mid+.5*3600.,FS47FreeformSession::NightOf(Night4Mid+.5*3600.))==ES47Allowed::Glimpse&&AtClock(Night4Mid+2.2*3600.,FS47FreeformSession::NightOf(Night4Mid+2.2*3600.))==ES47Allowed::Full,TEXT("from the session's clock, on the night it belongs to"));
 }
 // Their hours (FS47NightRhythm::StartHour) never start before the tier's full hour, whatever the dice and however often taken.
 {
  bool bFloor=true;
  for(int32 Seed:{0,1,47,123456})for(int32 Night=1;Night<=40;++Night)for(int32 Taken:{0,4})
   bFloor&=FS47NightRhythm::StartHour(Seed,Night,Taken)>=FullClockHour(Night)-1e-9;
  Check(bFloor,TEXT("bodies start no sooner than the full hour: two, one in the fourth week"));
 }
 return OK;
}
}
