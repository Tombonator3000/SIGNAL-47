#include "S47FreeformTest.h"
#include "S47DevWaves.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Flow.h"
#include "S47InvasionStage.h"
#include "S47Main.h"
#include "S47RainCover.h"
#include "S47Startup.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"

// RAIN-INDOOR-20261124, -S47RainShots: INVASION's storm wave (FS47InvasionStage, wave 3: rain and lightning, NS_S47_Rain round the
// player) staged at SARO at 23:00 with the control room's service door (east) open, and the rain looked at from four places, with
// s47.weather.RainOcclusion 1 and then 0 (as before): inside the control room looking up at the ceiling, in the service doorway looking
// out and looking in, and outside in the yard looking back at the door. With the switch on each place is checked (inside: the rain's
// alpha 0; the doorway: rain, and no roofed cell in its box; outside: the rain whole) and a wrong one fails the run after the pictures.
// The S47 rain shot lines carry S47RainCover::Describe. Pictures in Saved/FreeformTest (the full path is in the log, "S47 rain shot
// dir"): rain-<on|off>-<inside-ceiling|door-out|door-in|outside>.png. The switch is put back and the game quits after the last.
// D209-TESTFIX: the places in SARO's web (Content/WebData/manifest.json): room.bounds x -5.75..5.75 z -4.22..4.22 (the control room,
// centre 0 0, inside-ceiling stands there), the service door's zone yard.zone.eastDoor x 5..7.1 z 1.12..2.08 (door-out stands in it,
// space yard), door-in just inside the room at x 5.2 z 1.6 (space room) looking out through the door. Every switch-on view must
// have measured the cover (cells seen > 0); the log says whether NS_S47_Rain loaded (absent: the cover is measured, no streaks drawn).
//   -S47Freeform -S47Relaunched -S47RainShots -UserDir=/tmp/<isolated dir> -unattended
namespace S47RainShotsLocal
{
 struct FView { const TCHAR* Name; FVector2D Stand; FVector Target; bool bRoomCentre; };
 // three metres (x, z on the floor; the target x, y, z); the service door's leaf stands on x 6.06, its opening z 1.12 .. 2.08, out east
 const FView Views[] = {
  { TEXT("inside-ceiling"), FVector2D(0, 0), FVector(1.0, 3.6, 0), true },
  { TEXT("door-out"), FVector2D(6.25, 1.6), FVector(14.0, 1.2, 1.6), false },
  { TEXT("door-in"), FVector2D(5.2, 1.6), FVector(12.0, 1.2, 1.6), false }, // inside the room by the door, looking out through it
  { TEXT("outside"), FVector2D(10.5, 1.6), FVector(6.0, 2.2, 1.6), false },
 };
 const TCHAR* const Modes[] = { TEXT("on"), TEXT("off") };
}

void FS47FreeformTest::StepRainShots(double Dt)
{
 using namespace S47RainShotsLocal;
 Age += FMath::Min(Dt, .2);
 if (RainStage.IsValid() && M && M->Player)
  RainStage->Step(FMath::Min(Dt, .1), 3, S47DevWaves::EPhase::Fight, 0, .3, FVector(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z));
 if (Hold > 0) { Hold -= Dt; return; }
 static IConsoleVariable* const Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.weather.RainOcclusion"));
 const auto End = [this]
 {
  if (Cv) Cv->Set(1, ECVF_SetByCode);
  if (RainStage.IsValid()) { RainStage->Stop(); RainStage.Reset(); }
  FPlatformMisc::RequestExit(false);
 };
 if (Age > 200) { Finish(false, FString::Printf(TEXT("rain shots exceeded the time bound at stage %d"), Stage)); End(); return; }
 if (!M || !M->Flow || M->Flow->bStarting || S47Startup::Blocking() || !M->Freeform || !M->Freeform->Active() || !M->Web || !M->Web->IsLoaded() || !M->Player || !M->UI || !M->World) return;
 auto& F = *M->Freeform;
 constexpr int32 ViewCount = int32(UE_ARRAY_COUNT(Views)), ShotCount = ViewCount * int32(UE_ARRAY_COUNT(Modes));
 if (Stage == 0)
 {
  if (Age < 4) return;
  M->UI->Close(true); if (F.Director) F.Director->Stop();
  if (!Check(Cv != nullptr, TEXT("s47.weather.RainOcclusion exists"))) { End(); return; }
  if (M->World->bDriving) M->World->StopDriving();
  if (M->World->Area != TEXT("saro")) M->World->Enter(TEXT("saro"));
  const double Want = 23. * 3600., Now = FMath::Fmod(F.Clock(), 86400.);
  F.TestAdvance(FMath::Fmod(Want - Now + 86400., 86400.));
  M->Web->SetDoorById(TEXT("east"), true, true);
  Cv->Set(1, ECVF_SetByCode);
  RainStage = MakeShared<FS47InvasionStage>(M);
  RainStage->Begin(FVector(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z));
  RainStage->SetTestRainLit(1.); // RAIN-STORM-SHOTS-20261125: at night the streaks are dim (alpha .23); lit as in a flash so the pictures show them
  // the storm is started by Step (wave 3 -> Dev weather Storm -> StepStorm activates NS_S47_Rain); the first frames below run it before any picture
  UE_LOG(LogTemp, Display, TEXT("S47 rain shot dir: %s"), *FPaths::ConvertRelativePathToFull(Root));
  UE_LOG(LogTemp, Display, TEXT("S47 rain shot fx: NS_S47_Rain %s"), RainStage->RainFxOn() ? TEXT("loaded (the streaks drawn)")
   : TEXT("NOT loaded (S47FxPass: absent): the cover is measured and checked, the pictures show no streaks"));
  ServiceTrial = 0;
  Go(10, 8.); return;
 }
 if (Stage >= 10 && Stage < 10 + ShotCount * 2)
 {
  const int32 Index = (Stage - 10) / 2, Mode = Index / ViewCount, View = Index % ViewCount;
  const FView& V = Views[View];
  const FS47Area Room = M->Web->Rect(TEXT("room.bounds"));
  const FVector2D Stand = V.bRoomCentre ? FVector2D((Room.MinX + Room.MaxX) * .5, (Room.MinZ + Room.MaxZ) * .5) : V.Stand;
  const FVector Target = V.bRoomCentre ? FVector(Stand.X + V.Target.X, V.Target.Y, Stand.Y + V.Target.Z) : V.Target;
  const auto Aim = [this, &Stand, &Target]
  {
   M->Player->Place(Stand.X, Stand.Y, 0);
   const double Dx = Target.X - M->Player->Pos.X, Dz = Target.Z - M->Player->Pos.Z;
   M->Player->Yaw = FMath::Atan2(-Dx, -Dz);
   M->Player->Pitch = FMath::Clamp(FMath::Atan2(Target.Y - (M->Player->FloorY + M->Player->Eye), FMath::Sqrt(Dx * Dx + Dz * Dz)), -1.2, 1.2);
  };
  if ((Stage - 10) % 2 == 0)
  {
   M->UI->Close(true);
   Cv->Set(Mode == 0 ? 1 : 0, ECVF_SetByCode);
   M->Web->SetDoorById(TEXT("east"), true, true);
   Aim(); Go(Stage + 1, 3.5); return; // the rain's cover traced and picked, the fade done, the old drops fallen
  }
  Aim(); M->UI->ClearToasts();
  const FString Name = FString::Printf(TEXT("rain-%s-%s"), Modes[Mode], V.Name);
  const S47RainCover::FState& C = RainStage->RainCoverNow();
  bool bGood = true; FString Want = TEXT("(the switch off: as before)");
  if (Mode == 0)
  {
   if (C.Cells.Num() == 0) { bGood = false; Want = TEXT("the cover measured (no cell seen: S47RainCover::Step never ran)"); }
   else if (View == 0) { bGood = C.Alpha <= .01; Want = TEXT("inside: alpha 0"); }
   else if (View == 3) { bGood = C.Alpha >= .9 && C.Rect.Share > .2; Want = TEXT("outside: the rain whole"); }
   else { bGood = C.Rect.Roofed == 0 && (C.Alpha <= .01 || C.Rect.Share > 0); Want = TEXT("in the doorway: no roofed cell in the box"); }
  }
  // RAIN-STORM-SHOTS-20261125: with NS_S47_Rain loaded the switch-off views and the yard view must have the rain running, or the pictures prove nothing
  if (RainStage->RainFxOn() && (Mode == 1 || View == 3) && !RainStage->RainFxActive()) { bGood = false; Want += TEXT(" + the rain component active (it is not: no streaks)"); }
  if (!bGood) ++ServiceTrial;
  UE_LOG(LogTemp, Display, TEXT("S47 rain shot %s %s: %s from (%.2f %.2f) floor %.2f space %s, %s -> %s/%s.png"), bGood ? TEXT("PASS") : TEXT("FAIL"), *Want, *Name,
   Stand.X, Stand.Y, M->Player->FloorY, *M->Space, *S47RainCover::Describe(C), *FPaths::ConvertRelativePathToFull(Root), *Name);
  Shot(Name); Go(Stage + 1, .8); return; // the picture is written on the next frame
 }
 if (Check(ServiceTrial == 0, TEXT("the rain is out inside the control room, outside only at its door, whole in the yard (the S47 rain shot lines)")))
  Finish(true, FString::Printf(TEXT("rain shots: %d pictures."), ShotCount));
 End();
}
