#pragma once
#include "CoreMinimal.h"

class FS47Rhythm;
class FS47TruckLamp;
struct FS47Truck;

// CLOSE-ENCOUNTERS-20261118 (Tom, 18 November: «Legg til forskjellige typer nærkontakter: 1,2,3,4 grad, les hvordan det kategoriseres»;
// CE5 approved the same day). Docs/Design/Director/NAERKONTAKT-GRADER.md. Hynek's scale (The UFO Experience, 1972; the fourth kind added
// later, the fifth for contact a witness starts) laid over what the night already has. No new happening: each night record that is a
// close encounter in substance is classified by its kind (KindOfRecord), and the kind says what OPS makes of it:
//   the field record   one plain line under the observation: "CE-2. A close encounter of the second kind: ..." (FS47FreeformSession::RecordEvidence)
//   OPS                the receipt names the kind, and a higher kind is worth a little more (PayBonus), still under the week's cap
//   the month          CE-1 from the start, CE-2 from night 2 (CE2From), CE-3, CE-4 and CE-5 only from night 5 and from 22:00 (LateNight,
//                      LateHour): the danger shapes that can show one of them or take the player are planned no earlier
//                      (FS47Happenings::DrawShapes), and nobody is taken outside those hours (FS47Taken). A taking is rarer still: the
//                      light over the player on foot takes only on a taking night (TakingNight) or when the player has provoked them
//                      (Attention at its visit level, or an answer tonight, CE-5).
//   CE-5               the player starts it, once a night at most: a retained unusual take sent back out on the calibration line from
//                      the reel deck (the antenna reply), the flashlight flashed at lights hanging over a place (the light signal), or
//                      the walkie keyed on channel 3, nobody's, in a pattern of clicks while those lights are seen (WALKIE-CE5-20261118,
//                      Tom: «Kanal 3: 5. grad også svarer»). Any of the three uses tonight's one try.
//                      Sometimes nothing; sometimes an answer, kept as its own record (paid once at OPS, under the cap). Either way it
//                      raises their attention (ReplyAttention) and opens tonight to a taking. Dale warns against it once (DaleWarn).
// Calm nights stay calm: nothing here adds a happening to any night.
namespace S47CloseEncounter
{
 enum class EKind : uint8 { None, CE1, CE2, CE3, CE4, CE5 };
 SIGNAL47_API const TCHAR* Label(EKind K);      // "CE-2"; empty for None
 SIGNAL47_API const TCHAR* Definition(EKind K); // Hynek's one line, in plain words
 // The field record's line: "CE-2. A close encounter of the second kind: ..."; empty for None.
 SIGNAL47_API FString RecordLine(EKind K);
 // A night record's kind (FS47Happenings::NightFindingKind's kinds, "taken", "reply", "lights_back"). Kinds that are not close encounters
 // (a sound, a call, a reading, a far light) are None. Decided: the kind has a row (the self-test holds every NightFindingKind decided).
 SIGNAL47_API EKind OfKind(const FString& Kind);
 SIGNAL47_API bool Decided(const FString& Kind);
 // From a record's id: "car_dies_d4" -> CE2, "taken-12-90000" -> CE4, "reply_d6" -> CE5.
 SIGNAL47_API EKind OfRecord(const FString& RecordId);
 // A happening's id (director.json) to the kind it is when met and nobody is taken; CanTake: its light can take the player on foot (CE-4).
 SIGNAL47_API EKind OfEvent(const FString& EventId);
 SIGNAL47_API bool CanTake(const FString& EventId);
 // The month.
 inline constexpr int32 CE2From=2,LateNight=5;
 inline constexpr double LateHour=22.,LateUntil=30.; // night hours (FS47Happenings::NightHour: 8 to 32)
 SIGNAL47_API bool KindMay(EKind K,int32 Night,double NightHour);
 // CE-4: the share of nights the light over the player on foot may take them (none before LateNight), and tonight's, from the seed.
 SIGNAL47_API float TakingShare(int32 Night);
 SIGNAL47_API bool TakingNight(int32 Seed,int32 Night);
 // The one gate every taking asks (FS47Taken::Gate: Begin, BeginOver, TakeNow): never on nights 1 to 4; from 22:00 to 06:00 always;
 // before 22:00 rare (Tom, NEAR-CONTACT-20261117): only on a taking night that is also an early one (EarlyShare of them, by the seed).
 inline constexpr float EarlyShare=.18f;
 SIGNAL47_API bool EarlyTaking(int32 Seed,int32 Night);
 SIGNAL47_API bool TakingMay(int32 Seed,int32 Night,double NightHour,bool bWeekCase=false); // bWeekCase: the week case's own taking passes the week curve's night-8 gate only (WEEKCASE-E-20261127)
 // The light over the player on foot (FS47Happenings::StepWatch), beyond the gate: only on a taking night or provoked.
 SIGNAL47_API bool LightTakes(int32 Seed,int32 Night,double NightHour,bool bProvoked,bool bWeekCase=false);
 // CE-5. Once a night (bTriedTonight: an answer or a silence is on the record tonight), from LateNight and LateHour. Why: the refusal.
 SIGNAL47_API bool ReplyMay(int32 Night,double NightHour,bool bTriedTonight,FString* Why=nullptr);
 SIGNAL47_API float ReplyChance(int32 Night);
 SIGNAL47_API bool AntennaAnswers(int32 Seed,int32 Night);
 SIGNAL47_API bool LightsAnswer(int32 Seed,int32 Night);
 // WALKIE-CE5-20261118: channel 3 keyed at their lights, its own seeded chance (its own salt), the calibration line's share.
 SIGNAL47_API bool WalkieAnswers(int32 Seed,int32 Night);
 // After a SEND BACK the calibration line's answer, when it came, is heard on channel 3 too for this long (game seconds): the
 // player's clicks come back as a carrier, the same CE-5 (no second record, no second pay).
 inline constexpr double SendBackWindow=15*60.;
 inline constexpr double ReplyAttention=20; // FS47Attention points: answering them is the loudest thing the player can do
 inline constexpr int32 SignalMin=2,SignalMax=6; // the flashes the player makes, flashed back the same count
 inline constexpr double SignalGap=1.6;          // seconds after the last flash that end the player's pattern
 // SPOTLIGHT-CE5-20261118 (Tom, 18 November): the truck's hand spotlight (FS47TruckLamp, F in the cab) switched on and off at their
 // lights is the light signal too: the same count, the same gap, the same gates (FS47FreeformSession::AnswerLights), tonight's one try.
 // It counts only while it shines (owned, on the truck being driven, its engine running) and points roughly at the lights: within
 // SpotAimDeg of them across the ground (the flashlight's own cone, FS47Happenings::LitBy), and ahead of the lamp.
 inline constexpr double SpotAimDeg=20;
 SIGNAL47_API bool SpotAims(const FVector& From,const FVector& Ahead,const FVector& At);
 // The lamp the signal counts: the flashlight on, or the spotlight shining and aimed.
 inline bool SignalLamp(bool bFlashlight,bool bSpotShining,bool bSpotAims){return bFlashlight||(bSpotShining&&bSpotAims);}
 // HEADLIGHT-BLINK-20261122 (Tom's question 18, s47.truck.Blink): F in the cab without the spotlight blinks the headlights dark for a
 // moment (FS47Truck::Blink). Each blink is one flash of the pattern while their lights are there and the truck points roughly at them
 // (FS47Truck::AimsAt, the spotlight's cone). Blinks is the driven truck's running count (FS47Truck::Blinks), -1 with nobody driving:
 // a blink is counted once, and the count met on getting in (or after the lights went) is only taken as it is.
 struct FHeadBlink{int32 Blinks=-1;bool bAims=false;};
 SIGNAL47_API FHeadBlink HeadBlinkOf(const FS47Truck* Driven,const FVector& At);
 // The pattern's count (FS47Happenings::StepSignal): each lamp switched on is a flash; SignalGap without one ends the pattern. Step
 // returns the pattern when it ends (SignalMin to SignalMax flashes; fewer is a lamp switched on, 0), else 0.
 struct SIGNAL47_API FSignalCount
 {
  int32 Flashes=0;double Last=-1;bool bWas=false;
  // The spotlight's own edge: only an F (Switches changed) lights a flash; lit again by itself (a stall over, the cab entered again
  // with it left on, the truck swung onto the lights) it is held as already lit, not a flash.
  int32 SpotSwitches=0;bool bSpotWas=false;
  int32 HeadBlinks=-1; // HEADLIGHT-BLINK-20261122: the truck's blinks last seen (-1: none seen yet)
  void Reset(bool bLamp){Flashes=0;bWas=bLamp;}
  void Track(bool bFlashlight,bool bSpotLit,int32 Switches);
  // The aimed blinks since the last step (0 the first time a truck is seen, or with none: the count is only taken).
  int32 Blinked(const FHeadBlink& H);
  int32 Step(bool bLamp,double T);
 };
 // One step of the light signal's lamp (FS47Happenings::StepSignal): the flashlight, the truck spotlight (shining and aimed at At),
 // the headlights' blinks (Heads, HEADLIGHT-BLINK-20261122), their lights there (bLights); the pattern when one ends, else 0.
 SIGNAL47_API int32 SignalStep(FSignalCount& C,bool bFlashlight,const FS47TruckLamp* Spot,const FVector& At,bool bLights,double T,const FHeadBlink& Heads=FHeadBlink());
 SIGNAL47_API FString ReplyKey(int32 Night);       // "reply_d<n>": the answer on the calibration line (a night record)
 SIGNAL47_API FString ReplyNoneKey(int32 Night);   // "reply_none_d<n>": sent, nothing came back (a notebook line, no field record)
 SIGNAL47_API FString LightsKey(int32 Night);      // "lights_back_d<n>": the lights flashed the pattern back (a night record)
 SIGNAL47_API FString LightsNoneKey(int32 Night);  // "lights_none_d<n>"
 SIGNAL47_API FString WalkieKey(int32 Night);      // "walkie_back_d<n>": channel 3 clicked the player's pattern back (a night record)
 SIGNAL47_API FString WalkieNoneKey(int32 Night);  // "walkie_none_d<n>"
 // Dale's word against it, once a game, the first time the player tries. VOICE-LATER: dale_ce5_warn (text only for now).
 SIGNAL47_API const TCHAR* DaleWarn();
 // OPS: what a higher kind adds to the field record's pay (FS47FreeformSession::FieldRecordPay), under the week's cap.
 SIGNAL47_API int32 PayBonus(EKind K);
 // The planner's own draw (FS47Happenings::DrawPlain and DrawShapes, as PlanTonight makes it) for one night, as the kinds it can reach:
 // bKinds[k] true when something drawn tonight can be met as CE-k (CE-4 only on a taking night). EarliestLate: the earliest hour any
 // CE-3/CE-4 shape is planned (-1 none). Without a game (R with UseEmbedded). Pure on its inputs.
 struct FNight{bool bKinds[6]={false,false,false,false,false,false};double EarliestLate=-1;bool bCalm=false;};
 SIGNAL47_API FNight DrawNight(const FS47Rhythm& R,int32 Seed,int32 Night);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
