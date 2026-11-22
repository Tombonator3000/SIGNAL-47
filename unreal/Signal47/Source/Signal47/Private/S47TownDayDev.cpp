#include "S47DevFreeform.h"
#include "S47CarPaint.h"
#include "S47CalicheNewHomes.h"
#include "S47DevEvents.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Town.h"
#include "S47TownDay.h"
#include "S47TownLayer.h"
#include "S47Townsfolk.h"
#include "S47Web.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47TownDayDev, Log, All);

// F10, "Town day (T)" (NPC-DAY, Tom 9 November about 13:50): the sheriff at 09, 12, 15, 20 and 02 and the diner at 07, 12 and 19, each
// seen from where a player would stand (the street outside the substation's window, the diner's door, the road by his house), with
// where the day has each of them, whether the town's switches agree (his window and door, the car outside) and, for the sheriff, what
// the day says he should be doing at that hour on this weekday. Then the planned spots and paths against the walk's colliders, and the
// cars' paint (SHERIFF-CAR). Each line writes to the log (LogS47TownDayDev). Nothing here is saved.
void FS47DevFreeform::AddTownDay(FS47DevEvents& E)
{
 static const TCHAR* const Group = TEXT("Town day (T)");
 constexpr double Office = 7.192696381179047, Diner = 4.309006389843889;
 const auto Say = [this](bool bOk, const FString& What)
 {
  const FString State = S47TownDay::DevState(M);
  UE_LOG(LogS47TownDayDev, Display, TEXT("S47: %s %s; %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *What, *State);
  Tell(bOk, What + TEXT(". ") + State, 12);
 };
 // At Hour, stand at Stand (the diner area's metres), look at Look, then judge with Check after the walkers have settled.
 const auto View = [this, Say](double Hour, FVector2D Stand, FVector Look, const FString& What, TFunction<bool(FString&)> Check)
 {
  FStage S; S.From = Hour; S.To = Hour + .08; S.Area = TEXT("diner"); S.Where = [Stand] { return Stand; };
  Go(S, [this, Look, What, Check, Say]
  {
   if (!M->Player) { Tell(false, TEXT("no player")); return; }
   AimAt(Look);
   After(2.5, [What, Check, Say] { FString Why; const bool bOk = Check ? Check(Why) : true; Say(bOk, What + (Why.IsEmpty() ? FString() : TEXT(" (") + Why + TEXT(")"))); });
  });
 };
 // The sheriff: where the day has him, and the town agreeing (lit window and answered door only while he is in).
 const auto Sheriff = [this](TArray<FString> Places, FString& Why)
 {
  const FString Spot = S47TownDay::SpotNow(TEXT("deputy")), Place = S47TownDay::PlaceOf(Spot);
  const FS47FreeformSession* F = Session();
  const int32 WeekDay = F ? int32(F->DateOfDay(FMath::FloorToInt(F->Clock() / 86400.) + 1).GetDayOfWeek()) : -1;
  const bool bIn = M->TownLayer && M->TownLayer->Town && M->TownLayer->Town->bDeputyIn;
  const bool bGone = FS47Townsfolk::AwayNow(TEXT("deputy"));
  Why = FString::Printf(TEXT("%s, %s, weekday %d%s"), *Spot, *Place, WeekDay, bGone ? TEXT(", gone (Townsfolk)") : TEXT(""));
  // On a weekend the weekday's places are not expected: the line only checks the town agrees.
  const bool bWeekday = WeekDay >= 0 && WeekDay < 5;
  return S47TownDay::Active() && bIn == (!bGone && Place == TEXT("office")) && (bGone || !bWeekday || Places.Contains(Place));
 };
 E.AddFreeform(Group, TEXT("Sheriff at 09:00"), TEXT("from the street, through the substation's window: at his desk or about the office"), [View, Sheriff]
 { View(9, FVector2D(7993, 2106.5), FVector(7980, Office + 1.1, 2107), TEXT("NPC-DAY: the sheriff at 09:00"), [Sheriff](FString& W) { return Sheriff({ TEXT("office") }, W); }); });
 E.AddFreeform(Group, TEXT("Sheriff at 12:00 (lunch)"), TEXT("at the diner's door: in his booth or standing at the counter, or on his way; his door's card says OUT TO LUNCH"), [View, Sheriff]
 { View(12.15, FVector2D(7984.5, 2001.2), FVector(7980.3, Diner + .9, 1996.6), TEXT("NPC-DAY: the sheriff at lunch"), [Sheriff](FString& W) { return Sheriff({ TEXT("diner"), TEXT("office") }, W); }); });
 E.AddFreeform(Group, TEXT("Sheriff at 15:00"), TEXT("from the street: in the office, or out on patrol with the car (some afternoons)"), [View, Sheriff]
 { View(15, FVector2D(7993, 2104), FVector(7984, Office + 1.0, 2104), TEXT("NPC-DAY: the sheriff at 15:00"), [Sheriff](FString& W) { return Sheriff({ TEXT("office"), TEXT("patrol") }, W); }); });
 E.AddFreeform(Group, TEXT("Sheriff at 20:00"), TEXT("from the road by his house (the second on the east side): home, his lamp lit; the substation dark, no car"), [View, Sheriff]
 { View(20, FVector2D(8013, 2157), FVector(8028.25, 9.3, 2156.5), TEXT("NPC-DAY: the sheriff at 20:00"), [Sheriff](FString& W) { return Sheriff({ TEXT("home") }, W); }); });
 E.AddFreeform(Group, TEXT("Sheriff at 02:00"), TEXT("by his house: asleep, the lamp out; or out on the county's round the night it comes"), [View, Sheriff]
 { View(2, FVector2D(8013, 2157), FVector(8028.25, 9.3, 2156.5), TEXT("NPC-DAY: the sheriff at 02:00"), [Sheriff](FString& W) { return Sheriff({ TEXT("home"), TEXT("patrol") }, W); }); });
 // The diner: the cook in the kitchen through the hatch at 07, 12 and 19 (and the sheriff at lunch).
 const auto Cook = [](FString& Why)
 {
  const FString Spot = S47TownDay::SpotNow(TEXT("cook"));
  Why = TEXT("cook ") + Spot;
  return S47TownDay::Active() && S47TownDay::PlaceOf(Spot) == TEXT("diner");
 };
 for (const double Hour : { 7., 12., 19. })
 {
  const FString Label = FString::Printf(TEXT("Diner at %02d:00"), int32(Hour));
  E.AddFreeform(Group, Label, TEXT("inside the door, looking at the kitchen's hatch: the cook at the range or the hatch"), [View, Cook, Hour, Label]
  { View(Hour, FVector2D(7979.2, 2001.4), FVector(7973.8, Diner + 1.5, 1997.4), TEXT("NPC-DAY: ") + Label, Cook); });
 }
 // CALICHE-HOMES: the four new homes at dusk, from the street by Earl's: each built and clear of the walk's colliders, and its windows
 // lit exactly while the day has its owner home and awake (at 18:36 the waitress, Earl and the regular are; the woman with the radio
 // is out on her bench).
 E.AddFreeform(Group, TEXT("New homes at dusk"), TEXT("18:36 from the street by Earl's: H05 to H08 built and clear, lit while their people are home (the log has each)"), [this]
 {
  FStage S; S.From = 18.6; S.To = 18.68; S.Area = TEXT("diner"); S.Where = [] { return FVector2D(8010, 2196); };
  Go(S, [this]
  {
   AimAt(FVector(8028.5, 10.0, 2204));
   After(2.5, [this]
   {
    TArray<FString> Lines; const int32 Bad = S47CalicheNewHomes::Measure(M, Lines);
    for (const FString& L : Lines) UE_LOG(LogS47TownDayDev, Display, TEXT("S47: %s"), *L);
    Tell(Bad == 0, (Lines.Num() ? Lines[0] : FString(TEXT("nothing measured"))) + TEXT(". ") + S47TownDay::DevState(M), 12);
   });
  });
 });
 // CALICHE-HOMELIFE-20261122 (s47.town.WalkHome, s47.town.HomeLife): the town lived in, where its pictures are taken from. At 19:05 from
 // the west side of the street by the feed store, down toward the radio woman's porch light and the trailer's TV (the cook comes this way
 // home between 19:21 and 20:50); at 14:00 by the radio woman's yard (the clothesline, the dog house; the dog barks at one this close);
 // at 23:00 and 02:00 from the highway's middle, south over the town (the windows dark one by one, the night owl's alone). Each runs the
 // yards' and the homes' checks (S47CalicheNewHomes::MeasureLife and Measure) to the log.
 const auto Life = [this](double Hour, FVector2D Stand, FVector Look, const TCHAR* What)
 {
  FStage S; S.From = Hour; S.To = Hour + .08; S.Area = TEXT("diner"); S.Where = [Stand] { return Stand; };
  Go(S, [this, Look, What]
  {
   AimAt(Look);
   After(2.5, [this, What]
   {
    TArray<FString> Lines, Homes;
    const int32 Bad = S47CalicheNewHomes::MeasureLife(M, Lines) + S47CalicheNewHomes::Measure(M, Homes);
    Lines.Append(Homes);
    for (const FString& L : Lines) UE_LOG(LogS47TownDayDev, Display, TEXT("S47: %s"), *L);
    Tell(Bad == 0, FString(What) + TEXT(": ") + (Lines.Num() ? Lines[0] : FString(TEXT("nothing measured"))) + TEXT(". ") + S47TownDay::DevState(M), 14);
   });
  });
 };
 E.AddFreeform(Group, TEXT("Home life at 19:05"), TEXT("CALICHE-HOMELIFE: from the street by the feed store down the west side: porch lights, the radio woman's house, the trailer's TV (the log has each)"), [Life]
 { Life(19.08, FVector2D(7990.5, 2196), FVector(7978, 12.0, 2228), TEXT("Home life at 19:05")); });
 E.AddFreeform(Group, TEXT("Home life by day (the yard)"), TEXT("CALICHE-HOMELIFE: 14:00 by the radio woman's yard: the clothesline with wash, the dog house, the clapboard shed; the dog barks (the log has each)"), [Life]
 { Life(14.0, FVector2D(7975, 2232.5), FVector(7967.4, 12.5, 2224), TEXT("Home life by day")); });
 E.AddFreeform(Group, TEXT("Home life at 23:00"), TEXT("CALICHE-HOMELIFE: from the highway's middle south over the town: windows going dark one by one, the radio woman's porch light, the regular's TV (the log has each)"), [Life]
 { Life(23.0, FVector2D(8000, 2140), FVector(8000, 10.0, 2230), TEXT("Home life at 23:00")); });
 E.AddFreeform(Group, TEXT("Night owl at 02:00"), TEXT("CALICHE-HOMELIFE: the same view at 02:00: one window lit in all the town's homes (the night owl's), one porch light (the log has each)"), [Life]
 { Life(2.0, FVector2D(8000, 2140), FVector(8000, 10.0, 2230), TEXT("Night owl at 02:00")); });
 E.AddFreeform(Group, TEXT("Spots and paths against the walk"), TEXT("every planned spot and every path between them against the diner's and road's colliders (the log has each)"), [this]
 {
  FStage S; S.From = 11; S.To = 11.1; S.Area = TEXT("diner"); S.Where = [] { return FVector2D(7993, 2104); };
  Go(S, [this]
  {
   After(1.0, [this]
   {
    TArray<FString> Lines; const int32 Bad = S47TownDay::MeasureSpots(M->Web, Lines);
    for (const FString& L : Lines) UE_LOG(LogS47TownDayDev, Display, TEXT("S47: %s"), *L);
    Tell(Bad == 0, Lines.Num() ? Lines[0] : FString(TEXT("nothing measured")), 12);
   });
  });
 });
 E.AddFreeform(Group, TEXT("Cars: paint"), TEXT("SHERIFF-CAR: every car part in the town's own materials, none left grey (the log has each)"), [this]
 {
  FStage S; S.From = 11; S.To = 11.1; S.Area = TEXT("diner"); S.Where = [] { return FVector2D(7993, 2104); };
  Go(S, [this]
  {
   AimAt(FVector(7987.7, Office, 2106.5));
   After(2.5, [this]
   {
    TArray<FString> Lines; const int32 Bad = S47CarPaint::Measure(M->Web, Lines);
    for (const FString& L : Lines) UE_LOG(LogS47TownDayDev, Display, TEXT("S47: %s"), *L);
    Tell(Bad == 0, Lines.Num() ? Lines[0] : FString(TEXT("nothing measured")), 12);
   });
  });
 });
}
