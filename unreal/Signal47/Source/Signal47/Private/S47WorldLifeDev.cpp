#include "S47DevFreeform.h"
#include "S47DevEvents.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Town.h"
#include "S47TownCars.h"
#include "S47TownHumour.h"
#include "S47TownLayer.h"
#include "S47WildLife.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47WorldLifeDev, Log, All);

// F10, "World life (L)" (WORLD-LIFE-20261114, TOWN-HUMOUR-20261122): each line puts the player where and when the thing can be seen and
// starts it there, or says why it cannot be; the state lines say what the town's cars and the animals are doing now. Nothing is saved.
void FS47DevFreeform::AddWorldLife(FS47DevEvents& E)
{
 static const TCHAR* const Group = TEXT("World life (L)");
 const auto Say = [this](bool bOk, const FString& What)
 {
  UE_LOG(LogS47WorldLifeDev, Display, TEXT("S47: %s %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *What);
  Tell(bOk, What, 10);
 };
 // At Hour in Area, stand at Stand, look at Look, then do Fn after a moment (the day's people and cars have settled).
 const auto At = [this](double Hour, const TCHAR* Area, FVector2D Stand, FVector Look, double Wait, TFunction<void()> Fn)
 {
  FStage S; S.From = Hour; S.To = Hour + .08; S.Area = Area; S.Where = [Stand] { return Stand; };
  Go(S, [this, Look, Wait, Fn] { AimAt(Look); After(Wait, Fn); });
 };
 // ---- the state ----
 E.AddFreeform(Group, TEXT("What is out now"), TEXT("the town's cars (where and whose), the animals, today's funny things"), [this, Say]
 { Say(true, S47TownCars::DevState() + TEXT(" | ") + S47WildLife::DevState(M) + TEXT(" | ") + S47TownHumour::DevState(M)); });
 // ---- the cars ----
 for (const double Hour : { 2.0, 12.0, 20.3 })
 {
  const FString Label = FString::Printf(TEXT("Caliche's cars at %02d:%02d"), int32(Hour), int32(FMath::Fmod(Hour, 1.) * 60 + .5));
  E.AddFreeform(Group, Label, TEXT("from the street by the Mesa's lot: each car where its owner's day has it (the log has the line)"), [At, Say, Hour, Label]
  { At(Hour, TEXT("diner"), FVector2D(7997.5, 2012), FVector(7986.2, 5.4, 1993.4), 3., [Say, Label] { Say(true, Label + TEXT(": ") + S47TownCars::DevState()); }); });
 }
 // ---- the animals ----
 E.AddFreeform(Group, TEXT("Jackrabbits at dusk"), TEXT("18:40 on the highway north of Caliche: one to three on the shoulder ahead; walk at them"), [this, At, Say]
 { At(18.66, TEXT("road"), FVector2D(8003, 1560), FVector(8003, 1.4, 1620), 1.5, [this, Say] { FString Why; const bool bOk = S47WildLife::DevHares(M, Why); Say(bOk, TEXT("WORLD-LIFE rabbits: ") + Why); }); });
 E.AddFreeform(Group, TEXT("Birds on the wire at dusk"), TEXT("18:20 under the power line north of Caliche: a row on one wire ahead; walk under it"), [this, At, Say]
 { At(18.33, TEXT("road"), FVector2D(8011, 1600), FVector(8015, 10, 1635), 1.5, [this, Say] { FString Why; const bool bOk = S47WildLife::DevBirds(M, Why); Say(bOk, TEXT("WORLD-LIFE birds: ") + Why); }); });
 E.AddFreeform(Group, TEXT("Bats at a street lamp"), TEXT("21:00 under Main Street's lamp by the laundromat: two or three in its light"), [this, At, Say]
 { At(21, TEXT("diner"), FVector2D(7995, 2152), FVector(7993, 7.5, 2150), 2., [this, Say] { FString Why; const bool bOk = S47WildLife::DevBats(M, Why); Say(bOk, TEXT("WORLD-LIFE bats: ") + Why); }); });
 E.AddFreeform(Group, TEXT("Coyotes heard, eyes out there"), TEXT("22:30 on foot west of the highway: coyotes ahead; the lamp that way finds their eyes"), [this, At, Say]
 { At(22.5, TEXT("road"), FVector2D(7985, 1500), FVector(7900, 1.5, 1500), 1.5, [this, Say] { FString Why; const bool bOk = S47WildLife::DevCoyotes(M, Why); Say(bOk, TEXT("WORLD-LIFE coyotes: ") + Why); }); });
 // ---- the town's funny things ----
 using EGag = S47TownHumour::EGag;
 const auto Gag = [this, Say](EGag G, const TCHAR* Name)
 {
  FString Why; const bool bOk = S47TownHumour::DevStart(M, G, Why);
  Say(bOk, FString(TEXT("TOWN-HUMOUR ")) + Name + TEXT(": ") + Why + TEXT(" | ") + S47TownHumour::DevState(M));
 };
 E.AddFreeform(Group, TEXT("Humour: the flamingo"), TEXT("10:00 on Main Street: today's yard (the state line names it)"), [At, Gag]
 { At(10, TEXT("diner"), FVector2D(8008, 2150), FVector(8021.5, 7.5, 2150), 1., [Gag] { Gag(EGag::Flamingo, TEXT("flamingo")); }); });
 E.AddFreeform(Group, TEXT("Humour: the flat"), TEXT("09:30 across from the substation: the patrol car on a flat"), [this, At, Gag]
 {
  At(9.5, TEXT("diner"), FVector2D(7995, 2110), FVector(7987.7, 7.6, 2106.5), 2.5, [this, Gag]
  {
   if (M->TownLayer && M->TownLayer->Town && M->TownLayer->Town->CarObject().Shown()) AimAt(M->TownLayer->Town->CarObject().WorldPosition() + FVector(0, .6, 0));
   Gag(EGag::Flat, TEXT("flat"));
  });
 });
 E.AddFreeform(Group, TEXT("Humour: the kite"), TEXT("16:30 at the Mesa's lot, looking up over the trailer park"), [At, Gag]
 { At(16.5, TEXT("diner"), FVector2D(7995, 1985), FVector(7950, 28, 1915), 1., [Gag] { Gag(EGag::Kite, TEXT("kite")); }); });
 E.AddFreeform(Group, TEXT("Humour: the cook and the jukebox"), TEXT("10:00 inside the Mesa by the counter: it starts in a moment"), [At, Gag]
 { At(10, TEXT("diner"), FVector2D(7979.2, 2001.4), FVector(7973.8, 5.8, 1997.4), 2., [Gag] { Gag(EGag::Jukebox, TEXT("jukebox")); }); });
 E.AddFreeform(Group, TEXT("Humour: the dog and the hat"), TEXT("14:00 on the east side, looking up the street to the souvenir shop"), [At, Gag]
 { At(14, TEXT("diner"), FVector2D(8011, 2110), FVector(8017, 1.5, 2072), 2., [Gag] { Gag(EGag::Hat, TEXT("hat")); }); });
}
