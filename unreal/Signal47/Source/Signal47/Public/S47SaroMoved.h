#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Obj.h"

class US47Main;
class AS47Web;
class UStaticMeshComponent;
class UTexture2D;
class FS47CameraMoment;

// HORROR-IDEAS-20261106-11 (Tom 22 November 20:50, DECISIONS: «Skrekkideer: nr. 11 først»): the safe place made unsafe with what is
// already in it. Freeform only, at SARO, on some nights (rising week by week, never dangerous): when the player comes back to a room
// of the station they left, something in it is not as they left it.
//
//   chair    the control room: one of the three console chairs (the brown vinyl ones, S47SaroPeriodProps, on the same scene nodes)
//            turned round on its own spot to face the room. Its floor rectangle is unchanged (the turn is about its centre).
//   drawer   the hall: the service drawer in the cabinet by the bench (FS47Office) standing open. Never shut or locked by this; the
//            spare stays the player's to take and Use shuts it as before. KEY-DRESSER-20261125 (s47.saro.KeyInDresser 1): no cabinet,
//            so no drawer: the hall gets the prints instead (FS47Office::OpenDrawerUnseen is false, the drawer is never found).
//   prints   the control room, the hall or the records room: small bare prints in the dust, faint, along the way the player last
//            walked through that room (the same print as the grey ones leave in the yard, S47GreyErrand::BarePrintTexel), so they are
//            always on walkable floor and go the way the player went out.
//
// Rules: never while the player looks (the camera's facing and a line of sight to it, as the Director's own sight test), never with
// the player in that room or within 3 m of it, only after the player has been out of it a while (AwayFor). It is noticed when the
// player sees it in a lit room or by the lamp: a toast saying what is there, the player's own thought, the soft encounter hit (FS47FieldRadio::Scare)
// and a short snap of the view toward it (FS47CameraMoment, under the player's "Camera moments" setting). That counts as a small
// thing noticed tonight (the M1 tally: FS47Happenings::TellOther "moved", and the floor's NoticedNight). The first time ever the
// notebook gets one line (finding "saro_moved_first"). Put back in the morning where nobody sees (the chair and the prints; an open
// drawer stays open until shut).
//
// How often (the week curve, S47WeekCurve on its own branch, is not read: this goes by the night number): from night 3, at most once
// in week 1, two in week 2, three in week 3, four a week from week 4; at most one a night, never on a calm night, from 23:00 in week 1,
// 22:00 in week 2 and 21:00 from week 3, until 05:30. Each night's draw is the game's seed's, so a Continue keeps it.
//
// s47.horror.Moved: 1 (default) as above; 0 off (one shown is put back); 2 every night, after five seconds out of the room, any hour
// of the dark (for a look). Saved under the indoor dread's "moved" (optional: an older save has none).
//
// HORROR-IDEAS-20261106-11, second half (S47SaroDisturbed.h, s47.horror.Disturbed): the same things, owed by a visit at SARO and laid
// when the player comes back or wakes; a creak when seen, a notebook line every time, a little attention; never before night 4 and
// never two nights running.
//
// TOM-1127-10, the third kind (S47SaroVisited below, s47.saro.SomeoneWasHere): «noen har vært på SARO». The room lights and the doors as
// the player left the building; back after a while away, sometimes one or two of them are the other way round.
class FS47SaroMoved
{
public:
 explicit FS47SaroMoved(US47Main* Main):M(Main){}
 ~FS47SaroMoved();
 void Begin(const S47J::FObj& Saved);
 void Stop();
 // QuietNow: the indoor dread's own quiet (Freeform playing, dark, nothing else of the night under way), asked only when something
 // may be moved; bBusy: something of the indoor dread's is under way (a peek, the door, the tall one at the screen): nothing is moved
 // then, but what was moved can still be seen.
 void Step(double Dt,TFunctionRef<bool()> QuietNow,bool bBusy);
 S47J::FObj Save() const;
 // S47SaroDisturbed: a rest of the player's at SARO is over (FS47IndoorDread::Slept): what a visit owed may be laid while they slept.
 void Slept();
 // Etappe 4C: når spilleren følger en felt-manifestasjon/lokker ut i feltet, legges et merke på SARO ved neste retur.
 void NoteExternalOwed(int32 InNight);
 // S47SaroDisturbed's F10 line: one owed tonight past the rarity, laid now if it can be. What is said back.
 FString DevDisturb();

 static bool On();
 static bool EveryNight();

 enum class EKind:uint8{None,Chair,Drawer,Prints,Mug};
 enum class ERoom:uint8{Control,Corridor,Records,Num};

 // ---- the pure rules (tested) ----
 static constexpr int32 FirstNight=3,MaxPrints=12;
 static constexpr double UntilHour=29.5,MinInside=6.,NearM=3.,SeeM=7.5;
 static int32 WeekOf(int32 N){return (FMath::Max(1,N)-1)/7+1;}
 static int32 WeekBudget(int32 Week){return Week<=1?1:Week==2?2:Week==3?3:4;}
 static double FromHour(int32 N){const int32 W=WeekOf(N);return W<=1?23.:W==2?22.:21.;}
 static bool HourFits(int32 N,double NightHour){return NightHour>=FromHour(N)&&NightHour<UntilHour;}
 // 0 to 1, the same every time for a seed, a night and a salt.
 static double Roll(int32 Seed,int32 N,uint32 Salt);
 // Whether tonight is one of its nights: what is left of the week's budget spread over the week's nights still to come.
 static bool Tonight(int32 Seed,int32 N,int32 DoneThisWeek,bool bCalm);
 static int32 DoneInWeek(const TArray<int32>& Nights,int32 N);
 // Seconds out of the room before it may be done (35 to 80).
 static double AwayFor(int32 Seed,int32 N);
 static const TCHAR* KindId(EKind K);
 static const TCHAR* RoomWords(ERoom R);
 static const TCHAR* ChairWords(int32 C);
 // bOwn (N-86, s47.body.SleepWalk): the player's own prints from a sleepwalk, told as theirs (no visitor's words)
 static FString SeenText(EKind K,int32 C,ERoom R,bool bOwn);
 static FString NoteText(EKind K,int32 C,ERoom R,const FString& Clock,bool bOwn);
 static const TCHAR* ThoughtOf(EKind K,bool bOwn);
 // N-36 (s47.dread.MugPoured, FS47Handling::MugUnseen): after a visit, out of sight, the player's own mug stands full and hot on the
 // console desk (the desk it lives on). No text at all (found, not told); only laid after a visit (S47SaroDisturbed's way); never put
 // back (it is the player's; it stays where it stands). Whether it may be laid now: the cvar on, the mug not in the hand, not already
 // full on the desk, the player away from it and not looking at where it is or where it goes.
 static bool MugMayMove(bool bOn,bool bHeld,double MovedM,bool bCoffee,bool bNear,bool bLooked);
 // S47SaroDisturbed: the notebook's line for one owed by a visit.
 static FString AfterNoteText(EKind K,int32 C,ERoom R,const FString& Clock,bool bOwn);
 static bool SelfTest(TArray<FString>& Lines);

 // TOM-1127-10 (S47SaroVisited): read (tests, the log)
 int32 HerePending() const{return bHerePend?HereCount:0;}
 int32 HereLaid() const{return HereFlips.Num();}
 const TArray<int32>& HereDone() const{return HereNights;}
 bool HereLeft() const{return bHereLeft;}
 // F10: the next return lays two, whatever the hour, the night and the dice, after five seconds out of the building
 FString DevHere();

 // FELT-0212 slice A (S47NightOperator.h, s47.dread.*): what the night operator and the failing lights leave, laid as one owed by a visit
 // (put back by the next evening, S47SaroDisturbed::RestoreAt) and noticed by the same rules. False when something else of this stands
 // tonight, s47.horror.Moved is 0 or the scene is not as expected.
 // Console chair C (0 to 2) turned to the room, the player out of the building (nobody to see it done).
 bool TurnChairUnseen(int32 C);
 // The floor under console chair C (three-space metres): false when the chairs were not found.
 bool ConsoleChairFloor(int32 C,FVector& Out);
 // A short track of bare prints in the dust from under the desk (Toward, level) to Seat, where the player sat, in the dark.
 // N-86 (s47.body.SleepWalk): LongM, Most and InRoom lay a longer track elsewhere, and bOwn marks it the player's own (from the bed toward
 // the hall door: their own words, no attention, not the first-ever moved line, not in the week's moved budget); the defaults are the
 // night operator's track exactly.
 bool LayPrintsAt(const FVector& Seat,const FVector& Toward,double LongM=.9,int32 Most=7,ERoom AtRoom=ERoom::Control,bool bOwnPrints=false);

 // Read (tests, the log).
 EKind PlacedKind() const{return Kind;}
 int32 PlacedNight() const{return Night;}
 bool PlacedSeen() const{return bSeen;}
 int32 PrintCount() const{return Kind==EKind::Prints?Prints.Num():0;} // N-86 (the log)
 bool PlacedOwn() const{return bOwn;}
 const TArray<int32>& DoneNights() const{return Done;}
 bool PlacedAfter() const{return bAfter;}
 double PlacedUntil() const{return Until;}
 int32 OwedNight() const{return Owed;}

private:
 struct FPrint{FVector At=FVector::ZeroVector;double Heading=0,Fade=.4,Long=1;};
 struct FCrumb{FVector Feet=FVector::ZeroVector;int32 Room=-1;};
 static constexpr int32 CrumbCap=32;

 US47Main* M=nullptr;
 // what was done, and what stands now
 TArray<int32> Done;
 EKind Kind=EKind::None;
 ERoom Room=ERoom::Control;
 int32 Night=0,Chair=-1;
 bool bSeen=false;
 bool bOwn=false; // N-86: the prints standing are the player's own (saved "own"; an older save: false)
 FQuat ChairBase=FQuat::Identity;
 double Turn=0;
 TArray<FPrint> Prints;
 // tonight's draw
 int32 DrawNight=0;
 bool bDrawTonight=false;
 // where the player has been
 double Away[3]={0,0,0},Inside[3]={0,0,0};
 bool bBeen[3]={false,false,false};
 int32 InRoom=-1;
 FCrumb Crumbs[CrumbCap];
 int32 CrumbHead=0,CrumbCount=0;
 // the scene as it was measured
 TWeakObjectPtr<AS47Web> Scene;
 FS47Area Rooms[3];
 bool bRooms=false,bChairsOk=false;
 FVector DrawerAt=FVector::ZeroVector,MugTarget=FVector::ZeroVector;
 double MugYaw=0;
 bool bDrawerAt=false,bOwedPlace=false;
 TArray<TWeakObjectPtr<UStaticMeshComponent>> Cards;
 TWeakObjectPtr<UTexture2D> PrintTex;
 bool bCardsShown=false;
 double TryT=0,LookT=0,SeenFor=0,EnsureT=0;
 TSharedPtr<FS47CameraMoment> Snap;
 // S47SaroDisturbed: what a visit at SARO owes (its night; 0 none), the visits counted so far (-1: not yet read), the one standing laid
 // after a visit and when it is put back, how long the player has been at SARO out of its rooms.
 int32 Owed=0,SeenVisits=-1;
 bool bAfter=false,bOwedDev=false;
 double Until=0,OutFor=0,OwedT=0;
 void StepOwed(double Dt,bool bBusy);
 bool TryOwed(bool bAsleep);

 bool Live() const;
 void CacheScene();
 int32 RoomAt(const FVector& P) const;
 void TrackRooms(double Dt);
 void Crumb(int32 R,const FVector& Feet);
 bool LayFromCrumbs(int32 R,int32 Seed,int32 N);
 bool Looking(const FVector& At) const;
 bool Clear(const FVector& From,const FVector& To) const;
 bool Lit() const;
 FVector ChairAt(int32 I) const;
 FVector PointOf() const;
 bool TryPlace(int32 R,int32 Seed,int32 N,bool bUnseen=false); // bUnseen: the player asleep (no look to keep out of)
 void Place(EKind K,int32 R,int32 N);
 void StepSeen(double Dt);
 // GAZE-MORE-20261204 (S47Gaze.h, s47.gaze.More): the shared gaze check watches what stands ("saro:moved:<kind>"), from its laying
 // to its putting back, beside StepSeen's own rule (which is unchanged); one line when it is put back.
 void StepGaze(double Dt);
 double GazeT=0;
 void Noticed();
 void Undo();
 void Ensure();
 void ShowCards(bool bOn);
 UStaticMeshComponent* Card(int32 I);
 UTexture2D* PrintMap();
 bool LookingAtPlaced() const;

 // TOM-1127-10 (S47SaroVisited): the lights and doors as the player left the building (the last look inside), whether they are inside
 // now, out since they left (seconds of play), the returns counted (the dice's salt), one or two owed now (HereCount, bHerePend), what
 // was turned and whether it was seen, the nights it was done, the night it was last told.
 struct FHereFlip{bool bDoor=false;FString Id;bool bTo=false;bool bSeen=false;};
 TMap<FString,bool> HereLights,HereDoors;
 bool bHereIn=false,bHereLeft=false,bHerePend=false,bHereDev=false;
 double HereAway=0,HereBackIn=0,HereSnapT=0,HereTryT=0,HereLookT=0,HereSeenFor=0;
 int32 HereReturns=0,HereCount=0,HereTold=0;
 TArray<int32> HereNights;
 TArray<FHereFlip> HereFlips;
 void StepHere(double Dt,bool bBusy);
 void HereSnap();
 bool HereLay(int32 N,int32 Seed);
 void HereSee(double Dt);
 void HereNoticed(int32 I);
 FVector HereAt(bool bDoor,const FString& Id) const;
 bool HereNow(bool bDoor,const FString& Id,bool& bOut) const;
 S47J::FObj HereSave() const;
 void HereBegin(const S47J::FObj& Saved);
};

// TOM-1127-10 (Tom 27 Nov: «hvis spiller går fra saro med lyset på/åpne dører etc så kan det hende at spiller kommer tilbake til saro hvor
// lyset er slått av og dører lukket og vice versa (akkurat som om noen har vært der..)»; UFOHistorie30 09, tier 1 «Mistanke»: things
// moved at SARO). Freeform only, the third kind of FS47SaroMoved's changes.
//
//   left       while the player is inside the building (S47SaroSave::InStation), the four room lights' switches (FS47RoomLights: control,
//              corridor, records, operations) and SARO's five doors (AS47Web: east, south, lab, exit, records; never the array gate) are
//              looked at; leaving the building, that look is what they left.
//   back       after AwayMin seconds of play out of the building (or a drive to anywhere), at SARO again between 18:00 and 07:00: the
//              night's dice (Draw) may owe one, or two from week 2 (HowMany). It is laid as a quiet beat of the tension director's: never
//              while tonight's meter is at its peak (TensionHolds: it waits for the build, the rest or the backstage after it).
//   laid       one or two of them the other way round from how the player left them (and still are): a light off or on, an inner door
//              (south, records) open or shut, an outer door (east, exit, lab) only shut, never opened. Never a locked door, never one
//              swinging, never while the player looks at it (the camera and a line of sight), never in the room the player is in or
//              within NearM (a door within DoorNearM, and only while the player is out of the building), never one tonight's open work uses
//              (Needed: an open task, the objective or its NOW row naming its room, desk or route; a print developing), never a light without power (it would show nothing). A door shut is never locked
//              by this (S47SaroLocks: closing never locks; the handle and the thumb-turn open it), so nothing the player needs is shut
//              in. Back inside BackInFor seconds without a chance to lay it, it is let go.
//   noticed    a light when the player is in its room or looks at it lit or dark; a door when the player looks at it from SeeM: a toast
//              saying what is not as it was left, the player's thought, the small thing noticed tonight (FS47Happenings::TellOther
//              "moved": the M1 tally and the tension meter's observation), the floor's NoticedNight; the first time ever one notebook
//              line (saro_here_first). Nothing is put back: it stays as it is, like any switch or door, until the player changes it.
//   rarity     from night 2; at most one return a night; never two nights running in weeks 1 and 2; at most once in week 1, two in week 2,
//              three in week 3, four a week after; the chance on a return a quarter in week 1, rising to .6 from week 4.
//   saved      under the indoor dread's "moved", "here": the look as left, inside or out, the time away, the returns, what is owed, what
//              was turned (seen or not), the nights done. Lights and doors are saved as ever (roomLights, doors). An older save: none.
//
// s47.saro.SomeoneWasHere: 1 (default) as above; 0 off (nothing laid; what stands stays, as a switch or a door does).
namespace S47SaroVisited
{
 SIGNAL47_API bool On();
 constexpr int32 FirstNight=2;
 constexpr double AwayMin=150.,FromHour=18.,UntilHour=31.,BackInFor=90.,NearM=3.,DoorNearM=5.,SeeM=7.5;
 SIGNAL47_API int32 WeekBudget(int32 Week);   // 1, 2, 3, then 4
 SIGNAL47_API double ChanceFor(int32 Week);   // .25, .35, .5, then .6
 SIGNAL47_API bool HourFits(double NightHour);
 // Whether a return on night N (the game's Return-th) lays one: the rarity above, with Nights the nights done so far.
 SIGNAL47_API bool Draw(int32 Seed,int32 N,int32 Return,const TArray<int32>& Nights,bool bCalm);
 // How many: one, or two from week 2 now and then.
 SIGNAL47_API int32 HowMany(int32 Seed,int32 N,int32 Return);
 // The tension director's quiet beat: held while tonight's meter is at its peak (bMeterTonight: the meter on and on tonight's night).
 SIGNAL47_API bool TensionHolds(bool bMeterTonight,bool bPeak);
 SIGNAL47_API int32 LightCount();
 SIGNAL47_API const TCHAR* LightId(int32 I);
 SIGNAL47_API int32 DoorCount();
 SIGNAL47_API const TCHAR* DoorId(int32 I);
 SIGNAL47_API bool OuterDoor(const FString& Id);
 // The rules for one thing: bWas as the player left it, bNow as it is.
 SIGNAL47_API bool MayFlipDoor(const FString& Id,bool bWas,bool bNow,bool bLocked,bool bSwinging,bool bNear,bool bSeen);
 SIGNAL47_API bool MayFlipLight(bool bWas,bool bNow,bool bEventLit,bool bPower,bool bPlayerIn,bool bNear,bool bSeen);
 // Review 27 Nov (needed): whether tonight's open work uses the thing: Open, the open tasks, the objective and its NOW row (their words,
 // by the rooms, desks and routes each thing serves: the records room's door, light and the hall to it for a records task, the
 // service door for the array, the lab door for film), and bDeveloping, a print in the darkroom (the lab door and every light kept).
 SIGNAL47_API bool Needed(bool bDoor,const FString& Id,const TArray<FString>& Open,bool bDeveloping);
 SIGNAL47_API FString ThingWords(bool bDoor,const FString& Id);
 SIGNAL47_API FString SeenText(bool bDoor,const FString& Id,bool bTo);
 SIGNAL47_API FString NoteText(bool bDoor,const FString& Id,bool bTo,const FString& Clock);
 SIGNAL47_API const TCHAR* ThoughtOf(bool bDoor,bool bTo);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
