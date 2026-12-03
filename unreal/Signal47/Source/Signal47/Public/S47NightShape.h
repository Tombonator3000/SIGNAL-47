#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47LoudSlots.h"

class US47Main;

// NIGHT-SHAPE-20261203 (NattForNatt/PLAN.md item 10 «Nattas faste form: rolig start, tegn, reise, høydepunkt ved ankeret, hjem, ettervar»;
// LAERDOM_ANDRE_SPILL.md, Shift at Midnight: random content on a fixed intensity curve; ANKERPUNKTER.md, Left 4 Dead's Build Up, Peak, Fade,
// Relax). Until now the night's acts came whenever their own module's hour and the loud budget let them: a pacer at 20:30, the light act at
// 21:00, the ledger's lamps at 22:00, a craft at 01:30 after the player was home again. Here every night has one shape, and the loud
// budget (S47LoudSlots, S47NightBudget) asks it before it grants a live act:
//
//   Quiet      from the night's start (08:00) until SignsFrom (20:00, the first hour of dark): nothing loud.
//   Signs      small things only (a sign: an act that costs 1 point, S47NightBudget::CostOf: far lights, devices, the radio, SARO's phone,
//              walkie, tape and notes), and only while the night keeps room for the Peak's act after it (PeakRoom).
//   Journey    the player is drawn out (Dale's task given, or the player leaves SARO): signs only, as above.
//   Peak       the anchor's act: everything the budget allows. Begins when the player reaches tonight's place (Arrived: the lure's or
//              CROSSTALK's circle, Dale's task reached; never before PeakEarliest 21:30, an earlier arrival counts at 21:30 if the player
//              is still there), or when an exempt act (the night's own, a must beat, the Arc's cryptid scene, the spine) comes or is in
//              progress from 20:00, or by the clock: 23:00 with the player at SARO, 00:30 out (the night comes to the player where they are).
//   Home       the way back: nothing loud, unless the Peak's act was a chase (Chase: the pacer, an act called chase, follow or pace), whose
//              kind may go on. From the Peak when the player has left its place (another area, or LeaveM) after its act came and
//              PeakMinS, or an hour after the last loud act with nothing in progress and nothing the Hive's plan still holds before
//              03:00, or at 03:00 (nothing in progress), at the latest 03:30.
//   Afterglow  the aftermath: traces only; one small sign at SARO (a 1-point dread beat: the phone, the walkie, the tape). From Home when
//              the player is back at SARO, or at 04:00; straight from the Peak when it ends with the player at SARO.
// Phases only move forward within a night. Exempt acts (must beats, week cases, big nights, the story's nights, the craft's make-up, the
// Arc's cryptid scenes, the spine) are never refused here and define the Peak. A plan's ask (no hour) is never refused here. Nothing here
// opens anything: Tom's 22:00 and night-5 rule for near contact, SARO safer not safe, the cinema's night 29, the budget and count caps,
// one Dale task at a time stay as they were. No new Dale line, no new text in the world.
// Logged "S47: night shape N: <phase> at hh:mm (why)" on each change and "... <sys> <what> refused in <phase>" once; F10 "Tonight (N)"
// shows the phase. Saved in the loud book ("shape"): a Continue keeps the phase.
// s47.night.Shape 1 (default; needs S47LoudSlots::On); 0: the game exactly as before.
namespace S47NightShape
{
 enum class EPhase : uint8 { Quiet, Signs, Journey, Peak, Home, Afterglow, Count };
 SIGNAL47_API const TCHAR* PhaseName(EPhase P);

 inline constexpr double SignsFrom=20.,PeakEarliest=21.5,PeakByHome=23.,PeakByOut=24.5; // night hours (24 and over past midnight)
 inline constexpr double PeakUntil=27.,PeakHardUntil=27.5,HomeUntil=28.;
 inline constexpr double PeakMinS=20*60.,PeakLingerS=60*60.; // game seconds
 inline constexpr double LeaveM=300.;                       // metres from where the Peak began: left its place

 // ---- pure ----
 SIGNAL47_API double HourOf(double Clock); // the night hour of a world clock (as FS47Happenings::NightHour)
 SIGNAL47_API bool Sign(S47LoudSlots::ESys S,const FString& What);  // costs 1 point
 SIGNAL47_API bool Chase(S47LoudSlots::ESys S,const FString& What);
 SIGNAL47_API bool AfterSign(S47LoudSlots::ESys S,const FString& What); // the one small sign at SARO the Afterglow allows
 // Whether a live ask is let through in phase P (bOn false or bExempt: always). bChase: the Peak's act was a chase; bAfterUsed: the
 // Afterglow's one small sign came.
 SIGNAL47_API bool Permits(bool bOn,EPhase P,S47LoudSlots::ESys S,const FString& What,bool bExempt,bool bChase,bool bAfterUsed);
 // A sign before the Peak leaves the Peak its room: the book keeps at least one act after it (Used + 1 under the night's count cap). In
 // weeks 1 and 2 (one act a night) no claimed sign comes before the Peak; the quiet things that never claim still do.
 SIGNAL47_API bool PeakRoom(const S47LoudSlots::FNight& B);

 struct SIGNAL47_API FIn
 {
  double Clock=0;
  bool bPlayer=false,bAtSaro=true;
  FString Area;FVector2D Pos=FVector2D::ZeroVector;
  bool bExemptOn=false;  // an exempt act in progress (S47NightTally's events)
  bool bLoudOn=false;    // any loud act in progress
  bool bPlanAhead=false; // the Hive's plan still holds an act before PeakUntil (S47LoudSlots' expected)
 };
 struct SIGNAL47_API FShape
 {
  int32 Night=0;
  EPhase Phase=EPhase::Quiet;
  double Since=-1;FString Why;
  bool bDrawn=false;FString DrawnWhy;
  bool bArrived=false;double ArrivedClock=-1;FString ArrivedWhere,ArriveArea;FVector2D ArrivePos=FVector2D::ZeroVector;
  FString PeakArea;FVector2D PeakPos=FVector2D::ZeroVector;bool bPeakAtSaro=false;
  bool bPeakSpent=false,bChase=false,bAfterUsed=false;double LastLoud=-1;
  void Begin(int32 InNight,double Clock);
  // One step at In.Clock (a new night begins Quiet): each change is added to OutWhy as "phase|why". True: changed.
  bool Step(const FIn& In,TArray<FString>* OutChanges=nullptr);
  void Drawn(const FString& InWhy){if(!bDrawn){bDrawn=true;DrawnWhy=InWhy;}}
  void Arrived(double Clock,const FString& Where,const FString& InArea,const FVector2D& InPos);
  // A loud act came (S47LoudSlots::Took). In the Peak: spent, the chase; an exempt one in Signs or Journey begins the Peak (In: where).
  bool NoteTook(S47LoudSlots::ESys S,const FString& What,bool bExempt,const FIn& In,TArray<FString>* OutChanges=nullptr);
  bool Allows(S47LoudSlots::ESys S,const FString& What,bool bExempt) const{return Permits(true,Phase,S,What,bExempt,bChase,bAfterUsed);}
  S47J::FObj Save() const;
  void Load(const S47J::FObj& O);
 private:
  void Move(EPhase To,double Clock,const FString& InWhy,const FIn& In,TArray<FString>* OutChanges);
 };

 // ---- the game ----
 SIGNAL47_API bool On(); // s47.night.Shape and S47LoudSlots::On()
 SIGNAL47_API void SetForTest(int32 InOn); // -1 gives the switch back
 SIGNAL47_API void Frame(US47Main* M);    // each frame of Freeform play (S47Cryptid::Frame, after S47NightTally::Tick)
 SIGNAL47_API void Arrived(int32 Night,double Clock,const FString& Where); // the player reached tonight's place (CROSSTALK, Dale's task)
 SIGNAL47_API void Drawn(double Clock,const FString& Why);               // the player was sent out (Dale's task)
 // From S47LoudSlots::May (a live ask, NightHour >= 0): true when tonight's phase refuses it (logged once per act and phase).
 SIGNAL47_API bool Refuses(S47LoudSlots::ESys S,int32 Night,double NightHour,bool bExempt,const FString& What);
 // The same, quiet: a refused hook keeps its hold for the Peak (S47HiveAuthor::HookMay).
 SIGNAL47_API bool Holds(S47LoudSlots::ESys S,int32 Night,double NightHour,bool bExempt,const FString& What);
 SIGNAL47_API void NoteTook(S47LoudSlots::ESys S,int32 Night,const FString& What,bool bExempt);
 SIGNAL47_API EPhase Now();
 SIGNAL47_API FString Line(); // "night shape: Peak since 23:10 (reached crosstalk)"
 SIGNAL47_API S47J::FObj Save(); // null: nothing to keep
 SIGNAL47_API void Load(const S47J::FObj& O);
 SIGNAL47_API void Reset();
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
