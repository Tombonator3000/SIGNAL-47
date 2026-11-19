// NEON-20261119: -S47NeonViews, the off/on picture pairs of the town's neon at night and a short frame sequence of the Plaza's blade
// with its worn Z stuttering and its first A dropping out (s47.neon.Demo 1). A copy of S47TownRemodelViews' camera fixtures (a Freeform
// developer run on an isolated profile, case 0, never saved; the clock moved forward with the back turned, then held), with the switch
// s47.neon: the same frame twice, first 0 (the game as before), then 1. The GPU time of the last second before each picture goes in the
// log and in perf.json, so the cost of the neon is the on picture's against the off one's.
//   -S47Freeform -S47Relaunched -S47TownRemodel=all -S47TownRemodelOpen -S47NeonViews -S47NeonDir=<dir> -UserDir=<isolated dir> -unattended
//   (-S47NeonViewsOnly=cinema,motel picks views by name; -S47NeonSeqFrames=N the sequence's length, default 90)
#include "S47Neon.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Startup.h"
#include "S47Story.h"
#include "S47TownRemodel.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "GenericPlatform/GenericPlatformFile.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "RHI.h"
#include "RenderTimer.h"
#include "ShaderCompiler.h"
#include "TimerManager.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47NeonViews, Log, All);

namespace S47NeonViewsLocal
{
 bool PngWritten(const FString& Path)
 {
  TUniquePtr<IFileHandle> File(FPlatformFileManager::Get().GetPlatformFile().OpenRead(*Path, true));
  if (!File || File->Size() < 20) return false;
  static const uint8 Signature[] = { 137, 80, 78, 71, 13, 10, 26, 10 };
  static const uint8 End[] = { 0, 0, 0, 0, 73, 69, 78, 68, 174, 66, 96, 130 };
  uint8 Header[8], Tail[12];
  return File->Read(Header, sizeof(Header)) && File->Seek(File->Size() - int64(sizeof(Tail))) && File->Read(Tail, sizeof(Tail))
   && FMemory::Memcmp(Header, Signature, sizeof(Header)) == 0 && FMemory::Memcmp(Tail, End, sizeof(Tail)) == 0;
 }
 // Where the eye stands (three-space x, z, in the area) and what it looks at (x, height over the eye, z). Seq: the frame sequence.
 struct FView { const TCHAR* Name; const TCHAR* Area; double X, Z, TX, TY, TZ; bool bSeq; const TCHAR* OnCmd = nullptr; };
 const FView Views[] = {
  // the Plaza from across the street (root 7985, 2162; the front looks east), the blade and the marquee
  { TEXT("cinema-street"), TEXT("diner"), 8002, 2162, 7986, 2.6, 2162, false },
  // closer, from the north-east corner of the lot, up at the blade (PLAZA, 4.5 to 9.7 m over the lot)
  { TEXT("cinema-blade"), TEXT("diner"), 7995.5, 2154, 7986.5, 5.4, 2162, false },
  // 1420 AM from the street (root 8020, 2036.4; the front looks west): ON AIR in the studio window
  { TEXT("radio-onair"), TEXT("diner"), 8009, 2044, 8020.4, .4, 2041.3, false },
  // the gas station's canopy (S47AtmosViews "town-gas-night"): no neon there; the pair shows it unchanged
  { TEXT("gas"), TEXT("diner"), 8000, 2052, 7989.75, 1.4, 2054.99, false },
  // the Mesa diner's sign from the lot (S47Look86Views "diner-exterior" turned to the sign: group 7979.95, 1999.95 + 2.65, 6.8)
  { TEXT("diner"), TEXT("diner"), 7994, 2013, 7982.6, 2.6, 2006.75, false },
  // tuning: the blade with the tubes' gain and the halo stepped (the on picture only differs)
  { TEXT("cinema-blade-g15"), TEXT("diner"), 7995.5, 2154, 7986.5, 5.4, 2162, false, TEXT("s47.neon.Gain 0.15") },
  { TEXT("cinema-blade-g70"), TEXT("diner"), 7995.5, 2154, 7986.5, 5.4, 2162, false, TEXT("s47.neon.Gain 0.7") },
  { TEXT("cinema-blade-h04"), TEXT("diner"), 7995.5, 2154, 7986.5, 5.4, 2162, false, TEXT("s47.neon.HaloShare 0.04") },
  { TEXT("diner-g15"), TEXT("diner"), 7994, 2013, 7982.6, 2.6, 2006.75, false, TEXT("s47.neon.Gain 0.15") },
  // the blade's sequence: the worn Z stutters and the first A goes out and strikes again (s47.neon.Demo 1, every eight seconds)
  { TEXT("cinema-blade-seq"), TEXT("diner"), 7995.5, 2154, 7986.5, 5.4, 2162, true },
  // the motel's SIERRA MOTOR COURT (S47GraphicsReview "motel-neon-front": yaw 2.471, pitch .10, as a target 10 m out)
  { TEXT("motel"), TEXT("saro"), -30, 655, -36.2, 1.0, 662.85, false },
 };
 constexpr int32 ViewCount = int32(UE_ARRAY_COUNT(Views));
 constexpr double Hour = 22.0, PerfWindow = 1.0;
 enum class EPhase : uint8 { Turn, Away, Place, Settle, Off, On, Seq };
 struct FState
 {
  int32 Index = 0, Restarts = 0, SeqShot = 0, SeqFrames = 90;
  EPhase Phase = EPhase::Turn;
  FString Dir, Pending, Only;
  double Since = 0, RequestedAt = 0, HeldClock = 0, Hold = 2, ShaderWait = 0, GpuSum = 0, FrameSum = 0;
  uint64 SinceFrame = 0, LastFrame = 0; int32 Samples = 0;
  bool bDone = false, bExit = true, bTurned = false, bHadCinematic = false, bPrevCinematic = false, bAfterShot = false;
  TArray<FString> Rows;
  FTimerHandle Timer;
 };
 // the tuning CVars' defaults, put back before each view (an OnCmd sets them for its on picture only)
 const TCHAR* const Tuned[] = { TEXT("s47.neon.Gain"), TEXT("s47.neon.Sat"), TEXT("s47.neon.Core"), TEXT("s47.neon.Halo"), TEXT("s47.neon.HaloShare"), TEXT("s47.neon.Spill") };
 TMap<FString, FString> Defaults;
 void Reset() { for (const auto& P : Defaults) if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(*P.Key)) C->Set(*P.Value, ECVF_SetByConsole); }
 void Apply(const TCHAR* Cmd)
 {
  if (!Cmd) return;
  TArray<FString> Cmds; FString(Cmd).ParseIntoArray(Cmds, TEXT(";"));
  for (FString& C : Cmds) { C.TrimStartAndEndInline(); FString Name, Value; if (C.Split(TEXT(" "), &Name, &Value)) if (IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(*Name)) Cv->Set(*Value.TrimStartAndEnd(), ECVF_SetByConsole); }
 }
 void SetCv(const TCHAR* Name, int32 V) { if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(Name)) C->Set(V, ECVF_SetByConsole); }
 void Hold(US47Main* M, bool bOn) { M->bPausedByMenu = bOn; M->Story->SetPaused(bOn); }
 void AdvanceTo(FS47FreeformSession& F, double H)
 {
  double D = H * 3600 - FMath::Fmod(F.Clock(), 86400.);
  if (D < -30 * 60.) D += 86400;
  if (D > 0) F.TestAdvance(D);
 }
 bool Wanted(const FState& S, int32 I)
 {
  if (S.Only.IsEmpty()) return true;
  TArray<FString> Keys; S.Only.ParseIntoArray(Keys, TEXT(","));
  return Keys.ContainsByPredicate([I](const FString& K) { return FString(Views[I].Name).Contains(K); });
 }
}
namespace SNV = S47NeonViewsLocal;

void S47Neon::BeginViews(AS47Web* W)
{
 if (!W || !FParse::Param(FCommandLine::Get(), TEXT("S47NeonViews"))) return;
 const TSharedRef<SNV::FState> State = MakeShared<SNV::FState>();
 State->bExit = !FParse::Param(FCommandLine::Get(), TEXT("S47NeonViewsNoExit"));
 if (!FParse::Value(FCommandLine::Get(), TEXT("S47NeonDir="), State->Dir) || State->Dir.IsEmpty())
  State->Dir = FPaths::ProjectSavedDir() / TEXT("NeonViews") / FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"));
 FParse::Value(FCommandLine::Get(), TEXT("S47NeonViewsOnly="), State->Only, false);
 FParse::Value(FCommandLine::Get(), TEXT("S47NeonSeqFrames="), State->SeqFrames);
 while (State->Index < SNV::ViewCount && !SNV::Wanted(*State, State->Index)) ++State->Index;
 SNV::Defaults.Reset();
 for (const TCHAR* Name : SNV::Tuned) if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(Name)) SNV::Defaults.Add(Name, C->GetString());
 const TWeakObjectPtr<AS47Web> Self = W;
 W->GetWorldTimerManager().SetTimer(State->Timer, [Self, State]
 {
  if (State->bDone) return;
  AS47Web* Web = Self.Get();
  US47Main* M = Web ? US47Main::Get(Web) : nullptr;
  if (!M || !M->Flow || !M->Story || !M->World || !M->Player) return;
  auto Finish = [State, Web, M](bool bPass, const FString& Why)
  {
   State->bDone = true;
   Web->GetWorldTimerManager().ClearTimer(State->Timer);
   SNV::SetCv(TEXT("s47.neon"), 1); SNV::SetCv(TEXT("s47.neon.Demo"), 0); SNV::Reset();
   SNV::Hold(M, false);
   if (State->bHadCinematic) M->Story->SetCinematic(State->bPrevCinematic);
   if (!State->Rows.IsEmpty()) FFileHelper::SaveStringToFile(TEXT("[\n") + FString::Join(State->Rows, TEXT(",\n")) + TEXT("\n]\n"), *(State->Dir / TEXT("perf.json")));
   if (bPass) { UE_LOG(LogS47NeonViews, Display, TEXT("S47: neon views PASS in %s; camera fixtures only"), *State->Dir); }
   else { UE_LOG(LogS47NeonViews, Error, TEXT("S47: neon views FAIL %s"), *Why); }
   if (State->bExit) { if (bPass) FPlatformMisc::RequestExit(false); else FPlatformMisc::RequestExitWithStatus(false, 1); }
  };
  const double Now = FPlatformTime::Seconds();
  auto Next = [State, &Finish]()
  {
   ++State->Index;
   while (State->Index < SNV::ViewCount && !SNV::Wanted(*State, State->Index)) ++State->Index;
   State->Phase = SNV::EPhase::Place;
   if (State->Index >= SNV::ViewCount) Finish(true, TEXT("complete"));
  };
  if (!State->Pending.IsEmpty())
  {
   if (SNV::PngWritten(State->Pending))
   {
    State->Pending.Empty();
    if (State->Phase == SNV::EPhase::Off)
    {
     // the same frame with the neon on
     SNV::SetCv(TEXT("s47.neon"), 1); SNV::Apply(SNV::Views[State->Index].OnCmd);
     State->Phase = SNV::EPhase::On; State->Since = Now; State->SinceFrame = GFrameCounter; State->Samples = 0; State->GpuSum = State->FrameSum = 0;
    }
    else if (State->Phase == SNV::EPhase::Seq && ++State->SeqShot < State->SeqFrames) {}
    else Next();
   }
   else if (Now - State->RequestedAt > 15) Finish(false, TEXT("a requested PNG was not completely written within 15 seconds"));
   return;
  }
  if (State->bDone) return;
  if (State->Index >= SNV::ViewCount) { Finish(false, TEXT("no view matches -S47NeonViewsOnly=")); return; }
  if (S47Startup::Blocking() || M->Flow->bStarting || M->World->bBusy || M->Mode != US47Main::EMode::Play) return;
  FString UserDir;
  if (!M->Flow->bDevRun || M->Flow->CaseId != 0 || !FParse::Value(FCommandLine::Get(), TEXT("UserDir="), UserDir)
   || !FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(M->Flow->Saves.Dir), FPaths::ConvertRelativePathToFull(UserDir)))
  { Finish(false, TEXT("requires an isolated unsaved developer profile (-UserDir=)")); return; }
  FS47FreeformSession* Ses = M->IsFreeform() ? M->Freeform.Get() : nullptr;
  if (!Ses || !Ses->Active()) { Finish(false, TEXT("requires a Freeform developer session (add -S47Freeform -S47Relaunched)")); return; }
  const SNV::FView& V = SNV::Views[State->Index];
  if (!State->bHadCinematic) { State->bPrevCinematic = M->Story->IsCinematic(); State->bHadCinematic = true; }
  auto Aim = [M, &V]()
  {
   M->Player->Place(V.X, V.Z, 0);
   const double Dx = V.TX - M->Player->Pos.X, Dz = V.TZ - M->Player->Pos.Z;
   M->Player->Yaw = FMath::Atan2(-Dx, -Dz);
   M->Player->Pitch = FMath::Clamp(FMath::Atan2(V.TY, FMath::Sqrt(Dx * Dx + Dz * Dz)), -1.2, 1.2);
  };
  // the hour once, forward, with the back turned (as S47TownRemodelViews: the town's day never swaps a body in sight)
  if (State->Phase == SNV::EPhase::Turn)
  {
   if (M->ModalOpen() && M->UI) M->UI->Close(true);
   if (M->World->bDriving) M->World->StopDriving();
   if (M->World->Area != V.Area) M->World->Enter(V.Area);
   Aim(); M->Player->Yaw += UE_DOUBLE_PI;
   SNV::Hold(M, false);
   SNV::AdvanceTo(*Ses, SNV::Hour);
   State->Since = Now; State->Phase = SNV::EPhase::Away;
   return;
  }
  if (State->Phase == SNV::EPhase::Away) { if (Now - State->Since >= 3.0) State->Phase = SNV::EPhase::Place; return; }
  if (State->Phase == SNV::EPhase::Place)
  {
   if (M->ModalOpen() && M->UI) M->UI->Close(true);
   M->Story->SetCinematic(true);
   if (M->World->bDriving) M->World->StopDriving();
   const bool bAreaChanged = M->World->Area != V.Area;
   if (bAreaChanged) M->World->Enter(V.Area);
   Aim();
   SNV::Reset();
   SNV::SetCv(TEXT("s47.neon"), V.bSeq ? 1 : 0); SNV::SetCv(TEXT("s47.neon.Demo"), V.bSeq ? 1 : 0);
   // (the sequence lets the game's own time run, so the tubes move; the hour is held by the story's pause, not the menu's)
   if (V.bSeq) { M->bPausedByMenu = false; M->Story->SetPaused(true); } else SNV::Hold(M, true);
   SNV::AdvanceTo(*Ses, SNV::Hour);
   S47TownRemodel::Update(M);
   State->HeldClock = Ses->Clock(); State->Restarts = 0; State->SeqShot = 0;
   State->Hold = (State->bAfterShot ? (bAreaChanged ? 8.0 : 3.0) : 16.0) + SNV::PerfWindow;
   State->Since = Now; State->SinceFrame = GFrameCounter; State->Samples = 0; State->GpuSum = State->FrameSum = 0;
   State->Phase = SNV::EPhase::Settle;
   UE_LOG(LogS47NeonViews, Display, TEXT("S47: neon view %02d %s area=%s placed at %.2f %.2f, clock %s"), State->Index + 1, V.Name, V.Area, M->Player->Pos.X, M->Player->Pos.Z, *M->Story->ClockText());
   return;
  }
  if (!V.bSeq && FMath::Abs(Ses->Clock() - State->HeldClock) > 1)
  {
   if (++State->Restarts > 3) { Finish(false, TEXT("something keeps the Freeform clock running")); return; }
   SNV::Hold(M, true); State->HeldClock = Ses->Clock(); State->Since = Now; State->SinceFrame = GFrameCounter;
   return;
  }
  if (State->Phase == SNV::EPhase::Seq)
  {
   const FString File = State->Dir / FString::Printf(TEXT("seq-%s/%03d.png"), V.Name, State->SeqShot);
   IFileManager::Get().MakeDirectory(*FPaths::GetPath(File), true);
   FScreenshotRequest::RequestScreenshot(File, false, false);
   State->Pending = File; State->RequestedAt = Now;
   return;
  }
  // the last second before a picture: the frame and the GPU
  const double Need = State->Phase == SNV::EPhase::Settle ? State->Hold : 2.0 + SNV::PerfWindow;
  if (Now - State->Since >= Need - SNV::PerfWindow && GFrameCounter != State->LastFrame)
  {
   State->LastFrame = GFrameCounter;
   State->FrameSum += FApp::GetDeltaTime() * 1000; State->GpuSum += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()); ++State->Samples;
  }
  if (Now - State->Since < Need || GFrameCounter - State->SinceFrame < 12) return;
  if (GShaderCompilingManager)
  {
   GShaderCompilingManager->ProcessAsyncResults(true, false);
   const int32 Jobs = GShaderCompilingManager->GetNumRemainingJobs();
   if (Jobs > 0 && State->ShaderWait == 0) State->ShaderWait = Now;
   if (Jobs > 0 && Now - State->ShaderWait < 180) { State->Samples = 0; State->GpuSum = State->FrameSum = 0; State->Since = Now - (Need - SNV::PerfWindow) - .001; return; }
   State->ShaderWait = 0;
  }
  if (State->Phase == SNV::EPhase::Settle) State->Phase = V.bSeq ? SNV::EPhase::Seq : SNV::EPhase::Off;
  if (State->Phase == SNV::EPhase::Seq) return; // (the sequence starts on the next tick)
  const bool bOn = State->Phase == SNV::EPhase::On;
  const FString Name = FString::Printf(TEXT("%02d-%s-%s.png"), State->Index + 1, V.Name, bOn ? TEXT("on") : TEXT("off"));
  const FString File = State->Dir / Name;
  IFileManager::Get().MakeDirectory(*State->Dir, true);
  if (IFileManager::Get().FileExists(*File)) { Finish(false, TEXT("refusing to overwrite a picture (give a new -S47NeonDir=)")); return; }
  if (M->UI) M->UI->ClearToasts();
  FScreenshotRequest::RequestScreenshot(File, false, false);
  const double N = FMath::Max(State->Samples, 1);
  State->Rows.Add(FString::Printf(TEXT("{\"view\": \"%s\", \"neon\": %d, \"samples\": %d, \"frame_ms\": %.3f, \"gpu_ms\": %.3f}"), V.Name, bOn ? 1 : 0, State->Samples, State->FrameSum / N, State->GpuSum / N));
  UE_LOG(LogS47NeonViews, Display, TEXT("S47: neon picture %s clock=%s gpu=%.3f ms frame=%.3f ms (%d frames)"), *Name, *M->Story->ClockText(), State->GpuSum / N, State->FrameSum / N, State->Samples);
  State->Pending = File; State->RequestedAt = Now; State->bAfterShot = true;
 }, .1f, true);
}
