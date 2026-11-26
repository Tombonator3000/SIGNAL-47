#include "S47DevFreeform.h"
#include "S47DevEvents.h"
#include "S47FarmBuildings.h"
#include "S47FarmHouseV2.h"
#include "S47FarmWorld.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47PhotoTex2.h"
#include "S47Props.h"
#include "S47TownSites.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47PhotoTex2Dev, Log, All);

// F10, "Photo textures 2 (M6)" (TEXTURES-PHOTO-20261112, round two, 26 Nov): each surface S47PhotoTex2 dresses, the same view with
// s47.look.PhotoTex2 0 (before: the old material) and then 1 (after: Tom's ChatGPT picture), so that
// -S47DevSweep=/tmp/<dir> "-S47DevSweepGroup=Photo textures 2 (M6)" gives the pairs sweep-000/001, 002/003 ... and ends with the pictures on
// (the default). Each line writes S47PhotoTex2::Report to the log (LogS47PhotoTex2Dev: how many slots wear the old and the picture) and says
// it on screen. The star sky is not touched (by day, and no sky or grade is set). Nothing here is saved.
void FS47DevFreeform::AddPhotoTex2(FS47DevEvents& E)
{
 static const TCHAR* const Group = TEXT("Photo textures 2 (M6)");
 // The switch, then a pass at once (S47PhotoTex2::Kick: parts that came up as the player arrived are looked at too, not in 4 or 30 s).
 const auto Switch = [this](bool bAfter)
 {
  if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.PhotoTex2"))) Var->Set(bAfter ? 1 : 0, ECVF_SetByCode);
  S47PhotoTex2::Kick();
  if (M && M->Web) S47PhotoTex2::Dress(M->Web.Get());
 };
 const auto Say = [this, Switch](const FString& What, bool bAfter)
 {
  Switch(bAfter);
  After(1.0, [this, What, bAfter]
  {
   TArray<FString> Lines;
   S47PhotoTex2::Report(M && M->Web ? M->Web->GetWorld() : nullptr, Lines);
   for (const FString& L : Lines) UE_LOG(LogS47PhotoTex2Dev, Display, TEXT("S47: PhotoTex2 %s: %s"), *What, *L);
   Tell(true, FString::Printf(TEXT("%s, %s (s47.look.PhotoTex2 %d)"), *What, bAfter ? TEXT("after: the picture") : TEXT("before: the old material"), bAfter ? 1 : 0), 8);
  });
 };
 // Stand at Foot (the area's x, z) at an hour, look at Look (the area's terms, Y up), then the switch and the report.
 const auto View = [this, Switch, Say](const FString& Area, double Hour, TFunction<FVector2D()> Foot, TFunction<FVector()> Look, const FString& What, bool bAfter)
 {
  Switch(bAfter);
  FStage S; S.From = Hour; S.To = Hour + 1.5; S.Area = Area; S.Where = Foot;
  Go(S, [this, Look, What, bAfter, Say]
  {
   if (!M || !M->Player) { Tell(false, TEXT("no player")); return; }
   AimAt(Look());
   After(1.0, [What, bAfter, Say] { Say(What, bAfter); });
  });
 };
 // Before, then after, of one view.
 const auto Pair = [&E, View](const FString& Label, const FString& Note, const FString& Area, double Hour, TFunction<FVector2D()> Foot, TFunction<FVector()> Look)
 {
  for (const bool bAfter : { false, true })
   E.AddFreeform(Group, FString::Printf(TEXT("%s: %s"), *Label, bAfter ? TEXT("after") : TEXT("before")),
    FString::Printf(TEXT("%s; s47.look.PhotoTex2 %d"), *Note, bAfter ? 1 : 0), [View, Label, Area, Hour, Foot, Look, bAfter]
   { View(Area, Hour, Foot, Look, Label, bAfter); });
 };

 // ---- the farm (SARO's terms): the barn's boards (M_Farm_Board), from the yard and in the aisle (the barn's own metres, x east, y north) ----
 const auto Barn = [](double X, double Y, double Up)
 {
  const FVector2D P = S47FarmBuildings::LocalToRoad(S47FarmBuildings::Sites()[0], X, Y);
  return S47FarmWorld::RoadToArea(TEXT("saro"), FVector(P.X, S47FarmWorld::FloorRoad(P.X, P.Y) + Up, P.Y));
 };
 Pair(TEXT("Barn boards from the yard"), TEXT("11:00, 14 m out from the big door, looking at the front wall"), TEXT("saro"), 11,
  [Barn] { const FVector P = Barn(1.8, -19, 0); return FVector2D(P.X, P.Z); }, [Barn] { return Barn(1.8, -5.5, 2.4); });
 Pair(TEXT("Barn boards inside"), TEXT("12:00 in the aisle by the door, looking up the aisle at the walls"), TEXT("saro"), 12,
  [Barn] { const FVector P = Barn(1.3, -4.6, 0); return FVector2D(P.X, P.Z); }, [Barn] { return Barn(-1.5, 4, 1.4); });
 // ---- the Alderete house V2's plank floor (M_Alderete_PlankClean), by the kitchen table ----
 Pair(TEXT("Farm house plank floor (V2)"), TEXT("11:00 in the Alderete kitchen, by the table, looking at the floor past it (with s47.FarmV2 0 the one-storey house: this place is not in it)"), TEXT("saro"), 11,
  [] { const FVector T = S47FarmWorld::RoadToArea(TEXT("saro"), S47FarmHouseV2::KitchenTable()); return FVector2D(T.X + 1.6, T.Z + .3); },
  [] { return S47FarmWorld::RoadToArea(TEXT("saro"), S47FarmHouseV2::KitchenTable()) + FVector(-1.2, 0, -.4); });

 // ---- the substation's pad and gravel (M_Substation_Concrete, _Gravel): Looks (M6)'s view from the gate (the road's terms) ----
 Pair(TEXT("Substation pad and gravel"), TEXT("11:00 at the gate, looking in"), TEXT("diner"), 11,
  [] { const FVector P = S47FarmWorld::RoadToArea(TEXT("diner"), FVector(-104, 0, 516)); return FVector2D(P.X, P.Z); },
  [this] { const FVector P = S47FarmWorld::RoadToArea(TEXT("diner"), FVector(-110, 0, 537)); return FVector(P.X, (M && M->Player ? M->Player->FloorY : 0) + .2, P.Z); });

 // ---- the motel's pool deck (M_MotelV2_PoolDeck): the production view motel-pool-gate (SARO's terms) ----
 Pair(TEXT("Motel pool deck"), TEXT("11:00 at the pool's gate, looking over the deck and the pool"), TEXT("saro"), 11,
  [] { return FVector2D(-53.2, 680.6); }, [] { return FVector(-58, -.5, 675.5); });

 // ---- the school V2 (M_Floor, M_Chalk): plan centimetres as "School (M4)" has them (S47TownDev.cpp: X east, Y north, the ground floor at
 // 0), the eye put on the model's own floor once the school is seated ----
 const auto ScRoad = [](double Px, double Py)
 {
  const S47TownSites::FSite* S = S47TownSites::Find(TEXT("school"));
  return S ? S47TownSites::ToRoad(*S, S->ModelX + (Py - 1200) * .01, S->ModelZ + (Px - 1400) * .01) : FVector2D(48 - 8 + (Py - 1200) * .01, 2245 + (Px - 1400) * .01);
 };
 const auto School = [this, &E, ScRoad, Switch, Say](const FString& Label, const FString& Note, FVector2D EyePlan, FVector LookPlan)
 {
  for (const bool bAfter : { false, true })
   E.AddFreeform(Group, FString::Printf(TEXT("%s: %s"), *Label, bAfter ? TEXT("after") : TEXT("before")),
    FString::Printf(TEXT("15:30, %s; s47.look.PhotoTex2 %d"), *Note, bAfter ? 1 : 0), [this, ScRoad, Switch, Say, Label, EyePlan, LookPlan, bAfter]
   {
    Switch(bAfter);
    const FVector2D Eye = ScRoad(EyePlan.X, EyePlan.Y), Look = ScRoad(LookPlan.X, LookPlan.Y);
    const FVector Origin = S47Legs::ORIGINS(TEXT("diner"));
    const FVector2D D = (Look - Eye).GetSafeNormal();
    const double Yaw = FMath::Atan2(-D.X, -D.Y), Pitch = FMath::Atan2((LookPlan.Z - 160) * .01, FVector2D::Distance(Eye, Look));
    FStage S; S.Area = TEXT("diner"); S.From = 15.5; S.To = 16.5; S.Yaw = Yaw; S.Pitch = Pitch;
    S.Where = [Eye, Origin] { return FVector2D(Origin.X + Eye.X, Origin.Z + Eye.Y); };
    Go(S, [this, Say, Label, Eye, Origin, Yaw, Pitch, ScRoad, bAfter]
    {
     After(1.2, [this, Say, Label, Eye, Origin, Yaw, Pitch, ScRoad, bAfter]
     {
      // The ground floor's height: the corridor's floor under the walker's first point, as "School (M4)" finds it; NaN while not seated.
      AS47Walker* P = M ? M->Player.Get() : nullptr;
      const FVector2D H = ScRoad(1400, 600);
      const double Ground = AS47Props::FloorAt(Origin.X + H.X, Origin.Z + H.Y, 1e9);
      if (P && FMath::IsFinite(Ground))
      {
       const double F = AS47Props::FloorAt(Origin.X + Eye.X, Origin.Z + Eye.Y, Ground + .5);
       if (FMath::IsFinite(F)) { P->FloorY = F; P->Place(Origin.X + Eye.X, Origin.Z + Eye.Y, Yaw); P->Pitch = Pitch; }
      }
      else UE_LOG(LogS47PhotoTex2Dev, Display, TEXT("S47: PhotoTex2 %s: the school is not seated here (the picture is from the ground)"), *Label);
      Say(Label, bAfter);
     });
    });
   });
 };
 School(TEXT("School chalkboard, class 1"), TEXT("in class 1, looking at its board on the corridor wall"), FVector2D(800, 1050), FVector(800, 1585, 150));
 School(TEXT("School VCT floor, corridor"), TEXT("in the corridor from the front door, looking down it at the floor"), FVector2D(1400, 80), FVector(1400, 900, 0));

 // ---- the list ----
 E.AddFreeform(Group, TEXT("Photo textures 2: what wears what"), TEXT("each row's old material and picture, and how many slots in this world wear each (the list in LogS47PhotoTex2Dev)"), [this]
 {
  TArray<FString> Lines;
  S47PhotoTex2::Report(M && M->Web ? M->Web->GetWorld() : nullptr, Lines);
  for (const FString& L : Lines) UE_LOG(LogS47PhotoTex2Dev, Display, TEXT("S47: PhotoTex2 %s"), *L);
  Tell(true, FString::Join(Lines, TEXT("\n")), 12);
 });
}
