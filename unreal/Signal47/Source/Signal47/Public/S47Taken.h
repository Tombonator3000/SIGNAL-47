#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Walker.h"

class US47Main;
class SS47AwayOverlay;
class USpotLightComponent;
class UPointLightComponent;
class FS47OutsideLight;
#include "S47UfoPresentation.h"

// Who takes the player decides how: how long is gone, and where they come to. Different bodies are different in kind,
// not stronger versions of one thing.
enum class ES47Taker : uint8 { Roswell, Crab, Tall, Shade, Grade, Ridge };
// (Shade: SCEN-SHADOWMAN-20261121, the one in the dark of a hall. Never in the farm's or the door's dice, which draw 0 to 2: only FS47Happenings'
// shadow man takes with it, by TakeNow after the gate. Dark at once, no light, an hour or so, and they come to where they stood.)
// (Grade: SCEN-GRADE-20261122, the short one on the old grade (S47Grade.h): only after its held legs, by TakeNow after the gate. Lifted in its
// warm light, an hour or two, and they come to on the grade where they stood.)
// (Ridge: SCEN-REDHILL-20261122, the one in the red mist on the high ground. Never in the dice either: only FS47Happenings' red light takes
// with it, by TakeNow after the gate. Lifted in a red light, an hour and a half to two and a half, and they come to where they stood.)

struct FS47TakenTerms
{
 double MinMinutes=0,MaxMinutes=0;
 bool bLift=true;       // lifted in the light; else dark comes at once
 double WakeMin=0,WakeMax=0; // metres from where they stood; 0: the same place
 bool bHome=false;      // comes to at SARO with the truck on its pad
 FLinearColor Light=FLinearColor::White;
 int32 Leaves=0;        // how much of what they carry stays behind on the ground: the set, then the camera
};

// A flood of light into the place, and being taken in it (GAME_BIBLE, Freeform-bortføring og tapt tid): a warning that
// can be read, a way out of the light, the clock moved once, everything secured kept, and calm afterwards.
class FS47Taken
{
public:
 explicit FS47Taken(US47Main* Main):M(Main){}
 ~FS47Taken();
 void Stop();
 void Step(double Dt);
 enum class EStage : uint8 { None, Dread, Flood, Lift, Away };
 EStage Stage() const{return Now;}
 // N1110 (N1110-7): who is looking and at what place, for the door loop's chase to hand back to (TakeNow).
 ES47Taker Who() const{return Taker;}
 const FString& PlaceNow() const{return Place;}
 // The last clock the player is sure of (the note's «Last time I am sure of»): the gap runs from here to the waking.
 double SafeAt() const{return SafeClock;}
 bool Busy() const{return Now!=EStage::None;}
 // From the first sign. Under a roof it begins overhead; in the open the light comes straight away.
 bool Begin(ES47Taker Who,const FString& Title,bool bOnlyDread=false,bool bForced=false);
 // In the open, for someone on foot: the light stands over that place, faint, long enough to read and to leave, and only
 // then starts walking toward them. The same way out as ever: distance, a wall, or waiting it out.
 // bForced: an F10 or test start (FS47Happenings' forced event), which the gate below lets through.
 bool BeginOver(ES47Taker Who,const FString& Title,const FVector& Over,bool bForced=false);
 // CLOSE-ENCOUNTERS-20261118: the one gate every taking asks first (Begin, BeginOver, TakeNow from nothing): S47CloseEncounter::TakingMay
 // on the game's night and hour, where the night's own rules run. Refused, the caller's meeting ends as a scare, nobody taken.
 // WEEK-CURVE-20261122 (S47WeekCurve.h, s47.loop.WeekCurveGates, 1 by default since 22 Nov 20:50): out in the county from night 8, under a roof or at
 // SARO from night 15; such a refusal owes the night its relief (FS47Calm::OweRelief).
 // PROOF-1 / TOM-1127-23 (s47.loop.TakenRest, 2 by default; 4 = the old rest): after a taking on night T the gate refuses T and T+1.
 // GateSession: a test's session in place of the game's; GateAsked and GateRefused count the questions (the self-test's proof).
 // WEEKCASE-E-20261127 (s47.loop.WeekCaseEarlyTake, 1 by default; Tom 27 Nov): while the week's case holds the ground (FS47WeekCase::HoldsGround,
 // phases one to three) a taking is let by the night-8 and roof gates above, so that outcome E (the case's «taken», night 5 at the shed) can
 // happen; the nights before LateNight, the hours, rest, last stretch and every other taking keep their gates. 0 = as before.
 // Only with the player (or the truck) within the case's site (FS47WeekCase::WithinSite); elsewhere the gate holds.
 // GateCaseOverride: a test's answer («on the ground and at the shed») in place of the case.
 static bool WeekCaseEarlyOn();
 bool CaseTakeHere(const class FS47FreeformSession* F) const;
 TOptional<bool> GateCaseOverride;
 bool Gate(bool bForced=false);
 bool CrewAwayRefuses(ES47Taker Who,bool bForced); // ALIEN-AGENDA-20261124: the crew (not a cryptid) after night 30's leaving (S47AlienAgenda::CrewAway)
 // N-52 (s47.town.Refuge29, S47TownAnchors.h): night 29, the marquee's light up and the player inside the Plaza cinema: nobody is taken
 // (Gate and CrewAwayRefuses refuse, whoever the taker; a forced taking, F10 or a test, still goes). Pure: the switch, the night, the
 // light, the player inside. RefugeHere: the game's own answer (GateRefugeOverride: a test's in place of it; never with a GateSession).
 static bool RefugeRefuses(bool bOn,int32 Night,bool bMarqueeUp,bool bInCinema);
 bool RefugeHere() const;
 TOptional<bool> GateRefugeOverride;
 int32 GateRefugeNight=-1; // the night whose refuge refusal is already logged
 const class FS47FreeformSession* GateSession=nullptr;
 int32 GateAsked=0,GateRefused=0;
 int32 GateOpenNight=-1; // the night whose open gate is already logged (Gate is asked every tick by some callers); reset when a taking begins
 int32 GateRestNight=-1; // PROOF-1: the night whose rest refusal is already logged
 int32 GateLastNight=-1; // PROOF-W4-20261125 (s47.loop.LastStretchOut): the night whose refusal is already logged and its relief owed
 // SCEN-PUMP-20261122: a caller's own terms for the taking it is about to begin (TakeNow), used once when the time goes (Apply) and then
 // let go; unset, the taker's own (Terms). The caller lets go of what it set when its taking was refused or is over.
 TOptional<FS47TakenTerms> NextTerms;
 static constexpr double OverWarnSeconds=8;
 // Reached by a body: past the warning.
 bool TakeNow(ES47Taker Who,const FString& Title,bool bForced=false);
 void GiveUp();
 bool Indoors() const;
 double LightOn() const{return InLight;}
 // Where a radio breaks up on it while it is coming: over the roof, then where the light is.
 TOptional<FVector> RadioAt() const{return Now==EStage::Dread?TOptional<FVector>(StepAt):Now==EStage::Flood?TOptional<FVector>(Aim):TOptional<FVector>();}
 FVector LightFrom() const{return From;}
 const FString& LastNote() const{return Note;}
 static const FS47TakenTerms& Terms(ES47Taker Who);
 // FF-FARM-MISSING-TIME-01 (S47TakenWake.h: s47.taken.TownWake, WeekLength, WakeSound): an F10 line's own waking place in town (an
 // S47TakenWake::EPlace) and the night it counts for the week (0: the game's), used at the next waking and let go.
 TOptional<uint8> DevWake;
 int32 DevNight=0;
 // Where in town the last waking was, in the note's words; empty: where it always was (not in town, or as before).
 const FString& WokeIn() const{return Woke;}
 // Getting up off the ground after coming to in town (the view only).
 bool Rising() const{return bRising;}
 static bool SelfTest(TArray<FString>& Lines);
 // DREAD-HOLE-20261202 (s47.dread.GapTape, S47Aftermath.h): what a recorder running through the time away has on it, in order: the
 // wind, the night stopping, a call, a held tone, slow breathing as in sleep, and footsteps walking where the player stood still.
 // Seconds from the taking on the cassette (always inside one side); bAtFeet: placed where the player stood (heard close).
 struct FTapeCue{float When=0;const TCHAR* Name=TEXT("");float Gain=1,Rate=1,Lp=0;bool bAtFeet=false;};
 static void GapTapeCues(bool bIndoors,TArray<FTapeCue>& Out);
 // SLEEP-TAPE-20261205 (N-35, s47.dread.SleepTape; FS47Tape::AfterSleep): what the recorder on the hall dresser took while the player
 // slept, from the hole's own sounds (no new one): slow breathing close to the microphone, then footsteps on concrete coming nearer and
 // stopping at it. Variant 1 (the second, with s47.dread.Rhythm): the steps first, from far off to the microphone, then the breathing
 // there. Seconds from the take's start, in order, all at the microphone (bAtFeet); SleepTapeSpan: the take's length.
 static void SleepTapeCues(int32 Variant,TArray<FTapeCue>& Out);
 static float SleepTapeSpan(const TArray<FTapeCue>& Cues);
 // The waking's words with s47.dread.QuietGap from the second taking on: only where they come to (no clock, no word of the records).
 static FString QuietToast(const FString& Where,const FString& Bill);
private:
 FString Woke;
 FString QuietWhere; // DREAD-HOLE-20261202: set by Apply for a quiet waking (empty: the waking says the clock, as before)
 int32 BillFee=0; // T16-POWER-20261124: what the last waking put on the sheet (S47TakenBill), for the waking toast
 // FF-FARM-MISSING-TIME-01: coming to on the ground in town, as Apply found it (0 none, 1 on the side on a floor, 2 on the back among the
 // graves), and the eye getting up from it after Finish: the walker's camera held for a few seconds, given back as it was.
 uint8 RiseKind=0;
 bool bRising=false,bRiseOnBack=false;
 double RiseAge=0;
 TFunction<bool(double,const FVector2D&,const FVector2D&,FS47View&)> RiseBefore;
 TWeakObjectPtr<AS47Walker> RiseHooked;
 void BeginRise();
 void EndRise();
 void StepPiece(double Dt); // PROOF-W4-20261125: one piece of Step at the night's pace (s47.taken.AgeAtPace)
 US47Main* M=nullptr;
 EStage Now=EStage::None;
 ES47Taker Taker=ES47Taker::Roswell;
 FString Place,Note;
 double Age=0,StepIn=0,TalkIn=0,InLight=0,Seconds=0;
 double SafeClock=0;
 FVector From=FVector::ZeroVector,Aim=FVector::ZeroVector,StartEye=FVector::ZeroVector;
 FVector StepAt=FVector::ZeroVector;
 // Where and in what area the light first found them, for the room that remembers it.
 FVector FloodFeet=FVector::ZeroVector;
 FString FloodArea;
 double HushIn=0;
 bool bOutdoors=false,bHooked=false,bOverlay=false,bSpill=false,bDoorDone=false,bOverPlace=false;
 double StartYaw=0,StartPitch=0;
 TSharedPtr<SS47AwayOverlay> Overlay;
 TWeakObjectPtr<USpotLightComponent> Spot;
 TWeakObjectPtr<UPointLightComponent> Fill;
 // Under a roof the light is the massive one from outside (S47OutsideLight.h). The air is its own too, here and in the open.
 TSharedPtr<FS47OutsideLight> Rig;
 void StepMist(double Dt);
 double MistK=0;
 FLinearColor LightColor(double Time) const;
 double Pulse(double Time) const;
 TUniquePtr<FS47UfoPresentation> Ufo;
 TFunction<bool(double,const FVector2D&,const FVector2D&,FS47View&)> BeforeCamera;
 TWeakObjectPtr<AS47Walker> Hooked;
 TSharedPtr<bool> Alive=MakeShared<bool>(true);
 bool StartFlood();
 bool ChooseLight();
 void Lift();
 void Unhook();
 void Finish();
 void Apply();
 void ShowLight(double K);
 void HideLight();
 void White(TOptional<double> K);
 bool LightReaches(const FVector& Chest) const;
 FVector Feet() const;
};
