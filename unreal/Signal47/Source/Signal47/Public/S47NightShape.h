#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47LoudSlots.h"

class US47Main;

// NIGHT-SHAPE-20261203 (NattForNatt/PLAN.md item 10 «Nattas faste form: rolig start, tegn, reise, høydepunkt ved ankeret, hjem, ettervar»;
// LAERDOM_ANDRE_SPILL.md, Shift at Midnight: random content on a fixed intensity curve; ANKERPUNKTER.md, Left 4 Dead's Build Up, Peak, Fade,
// Relax). Until now the night's acts came whenever their own module's hour and the loud budget let them. Here every night has one shape,
// and the loud budget (S47LoudSlots, S47NightBudget) asks it before it grants a live act:
//
//   Quiet      from the night's start (08:00) until dusk, SignsFrom (19:00, dark): nothing loud.
//   Signs      from dark. With one act a night (the count cap 1: weeks 1-2) that one act is the Peak: it may come from dark, at SARO or out
//              (Tom: scary outside SARO from dark), and the moment it comes the Peak begins; only a second act is refused, by the book.
//              With room for two or more: only signs (an act that costs 1 point, S47NightBudget::CostOf: far lights, devices, the radio,
//              SARO's phone, walkie, tape and notes), and only while the night keeps room for the Peak's act after it (PeakRoom).
//   Journey    the player is drawn out (Dale's task given from 17:00, or the player leaves SARO's ground): as Signs.
//   Peak       the anchor's act: everything the budget allows. Begins when the player reaches tonight's place (Arrived: the lure's or
//              CROSSTALK's circle, Dale's task reached, a farm, road or SARO anchor's Seat while it is free and open, the SARO ones only
//              with a planned act near its hour, the field site's marks with their act tonight; from PeakEarliest 20:00, an earlier
//              arrival counts then if the player is still within LeaveM of the place), when an exempt act comes or is in progress from dark,
//              when the night's one act comes (cap 1), or by the clock: 22:00 out, 23:00 at SARO.
//   Home       the way back: nothing loud, unless the Peak's act was a chase (Chase: the pacer, an act called chase, follow or pace), whose
//              kind may go on. From the Peak when the player has left the place (another area, or LeaveM from the place, not from the
//              truck) after its act came, PeakMinS on, with nothing in progress, nothing the Hive's plan still holds and no act left in the
//              night's count; or an hour after the last loud act with nothing in progress and nothing planned before 03:00; or at 03:00
//              (nothing in progress), at the latest 03:30.
//   Afterglow  the aftermath: traces only; one small sign, at SARO only (a 1-point dread beat: the phone, the walkie, the tape). From Home
//              when the player is back on SARO's ground, or at 04:00; straight from the Peak when it ends with the player at SARO.
// Phases only move forward within a night. Exempt acts (must beats, week cases, big nights, the story's nights, the craft's make-up, the
// Arc's cryptid scenes, the spine) are never refused here and define the Peak. A plan's ask (no hour) is never refused here. Nothing here
// opens anything: Tom's 22:00 and night-5 rule for near contact (S47NightBudget::TooEarly), SARO safer not safe, the cinema's night 29,
// the budget and count caps, one Dale task at a time stay as they were. No new Dale line, no new text in the world.
// Logged "S47: night shape N: <phase> at hh:mm (why)" on each change and "... <sys> <what> refused in <phase>" once; F10 "Tonight (N)"
// shows the phase. Saved in the loud book ("shape"); an older save rebuilds it from the clock and what the book already granted.
// s47.night.Shape 1 (default; needs S47LoudSlots::On); 0: the game exactly as before.
namespace S47NightShape
{
 enum class EPhase : uint8 { Quiet, Signs, Journey, Peak, Home, Afterglow, Count };
 SIGNAL47_API const TCHAR* PhaseName(EPhase P);

 inline constexpr double SignsFrom=19.,PeakEarliest=20.,PeakByOut=22.,PeakByHome=23.; // night hours (24 and over past midnight)
 inline constexpr double PeakUntil=27.,PeakHardUntil=27.5,HomeUntil=28.,DrawnFrom=17.;
 inline constexpr double PeakMinS=20*60.,PeakLingerS=60*60.; // game seconds
 inline constexpr double LeaveM=300.;                       // metres from tonight's place: left it
 inline constexpr double SaroM=220.;                        // SARO's ground: this far from the station (FS47FarmSite::OutOnFoot)

 // ---- pure ----
 SIGNAL47_API double HourOf(double Clock); // the night hour of a world clock (as FS47Happenings::NightHour)
 SIGNAL47_API bool Sign(S47LoudSlots::ESys S,const FString& What);  // costs 1 point
 SIGNAL47_API bool Chase(S47LoudSlots::ESys S,const FString& What);
 SIGNAL47_API bool AfterSign(S47LoudSlots::ESys S,const FString& What); // the one small sign the Afterglow allows (at SARO)
 // The night's count cap (the slots, or S47NightBudget::CountCap with the points) and whether a sign now leaves the Peak its act.
 SIGNAL47_API int32 CapOf(const S47LoudSlots::FNight& B);
 SIGNAL47_API bool PeakRoom(const S47LoudSlots::FNight& B);
 struct FCtx
 {
  bool bChase=false;     // the Peak's act was a chase
  bool bAfterUsed=false; // the Afterglow's one small sign came
  bool bAtSaro=true;     // the player on SARO's ground
  bool bSingle=false;    // one act a night (count cap 1): the first act may come from dark and is the Peak
  bool bRoom=true;       // a sign now leaves the Peak its act (PeakRoom)
 };
 // (review 2) the room for a sign: the Peak's act still to come (Used + 1 under Cap); on a night whose own act is already counted (a week
 // case, a big night, the story's, the spine's: "own" in the book) that act is the Peak's and reserved, so a sign needs only Used < Cap,
 // what the book itself would admit. Cap 0: no book, room.
 SIGNAL47_API bool RoomFor(int32 Cap,int32 Used,bool bOwnCounted);
 // Whether a live ask is let through in phase P (bOn false or bExempt: always).
 SIGNAL47_API bool Permits(bool bOn,EPhase P,S47LoudSlots::ESys S,const FString& What,bool bExempt,const FCtx& C);

 struct SIGNAL47_API FIn
 {
  double Clock=0;
  bool bPlayer=false,bAtSaro=true;
  FString Area;FVector2D Pos=FVector2D::ZeroVector; // road-local where the area has a road frame (as CROSSTALK and Dale's tasks)
  bool bExemptOn=false;  // an exempt act in progress (S47NightTally's events)
  bool bLoudOn=false;    // any loud act in progress
  bool bPlanAhead=false; // the Hive's plan still holds an act before PeakUntil (S47LoudSlots' expected)
  int32 Cap=0,Used=0;    // the night's count cap and acts used (0, 0: no book)
  bool bOwnCounted=false; // the night's own act is counted in the book already (its Peak act is reserved)
 };
 struct SIGNAL47_API FShape
 {
  int32 Night=0;
  EPhase Phase=EPhase::Quiet;
  double Since=-1;FString Why;
  bool bDrawn=false;FString DrawnWhy;
  bool bArrived=false;double ArrivedClock=-1;FString ArrivedWhere,ArriveArea;FVector2D ArrivePos=FVector2D::ZeroVector;
  FString PlaceArea;FVector2D PlacePos=FVector2D::ZeroVector;bool bPeakAtSaro=false; // the Peak's place (the arrival's, else the player's)
  bool bPeakSpent=false,bChase=false,bAfterUsed=false;double LastLoud=-1;
   void Begin(int32 InNight,double Clock);
  // One step at In.Clock (a new night begins Quiet): each change is added to OutChanges as "Phase at hh:mm (why)". True: changed.
  bool Step(const FIn& In,TArray<FString>* OutChanges=nullptr);
  void Drawn(const FString& InWhy){if(!bDrawn){bDrawn=true;DrawnWhy=InWhy;}}
  void Arrived(double Clock,const FString& Where,const FString& InArea,const FVector2D& InPos);
  // A loud act came (S47LoudSlots::Took). In Signs or Journey an exempt one, or the night's one act (cap 1), begins the Peak; in the
  // Peak: spent, the chase; in the Afterglow the small sign at SARO.
  bool NoteTook(S47LoudSlots::ESys S,const FString& What,bool bExempt,const FIn& In,TArray<FString>* OutChanges=nullptr);
  FCtx Ctx(const FIn& In) const;
  bool Allows(S47LoudSlots::ESys S,const FString& What,bool bExempt,const FIn& In) const{return Permits(true,Phase,S,What,bExempt,Ctx(In));}
  S47J::FObj Save() const;
  void Load(const S47J::FObj& O);
 private:
  void Move(EPhase To,double Clock,const FString& InWhy,const FIn& In,TArray<FString>* OutChanges);
 };

 // ---- the game ----
 SIGNAL47_API bool On(); // s47.night.Shape and S47LoudSlots::On()
 SIGNAL47_API void SetForTest(int32 InOn); // -1 gives the switch back
 SIGNAL47_API void Frame(US47Main* M);    // each frame of Freeform play (S47Cryptid::Frame, after S47NightTally::Tick)
 // The player reached tonight's place (CROSSTALK, Dale's task, the field site; the anchors are read in Frame). PlacePos: the place's
 // road-local point (nullptr: where the player stands).
 SIGNAL47_API void Arrived(int32 Night,double Clock,const FString& Where,const FVector2D* PlacePos=nullptr);
 SIGNAL47_API void Drawn(double Clock,const FString& Why); // the player was sent out (Dale's task)
 // From S47LoudSlots::May (a live ask, NightHour >= 0): true when tonight's phase refuses it (logged once per act and phase).
 SIGNAL47_API bool Refuses(S47LoudSlots::ESys S,int32 Night,double NightHour,bool bExempt,const FString& What);
 // Quiet: the shape is the only reason a live ask is refused now (the book itself would grant it): a hook keeps its hold for the Peak
 // (S47HiveAuthor::HookMay) and says it waits for the night's peak.
 SIGNAL47_API bool Holds(S47LoudSlots::ESys S,int32 Night,double NightHour,bool bExempt,const FString& What);
 SIGNAL47_API void NoteTook(S47LoudSlots::ESys S,int32 Night,const FString& What,bool bExempt);
 SIGNAL47_API EPhase Now();
 SIGNAL47_API const FShape& Live(); // PEAK-COMES-20261204 (S47PeakComes.h): the live shape, read only
 SIGNAL47_API FString Line(); // "night shape: Peak since 23:10 (the player reached crosstalk)"
 SIGNAL47_API S47J::FObj Save(); // null: nothing to keep
 SIGNAL47_API void Load(const S47J::FObj& O); // null (an older save): rebuilt at the first step from the clock and the book
 SIGNAL47_API void Reset();
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
