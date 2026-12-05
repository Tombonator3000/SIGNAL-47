#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47ArrayWork.h"

class US47Main;
struct FS47Dish;

// DREAD-ARRAY-20261202 (FELT-0212 slice C, the horror master plan's "the array listens back"): the listener's own instruments start to
// listen to the listener. Two signature beats, both drawn through the dread ledger (S47Dread30: at most one signature scare a night before
// night 22, variants without replacement, a learned cue used once as a lie the week after).
//
// 3 THE ARRAY FACES YOU (s47.dread.ArrayFaces). From night 8, on a ledger night, when the player comes back to SARO (off the site for a
//   while, or a while inside the building out of the control room), a dish stands aimed at the control room's north window, low, nose
//   down, with no command in any log. Week 3: three to five of them. Week 4: while the player is away from the parked truck, the dishes
//   nearest it are aimed at the truck. Never seen moving: a dish is put there in one frame (AS47Web::SnapDish, as FS47DishArray::Snap)
//   only while it is out of the player's view (InView) and held there the same way. ONCE (night 24 on, the plan's "about night 26") a dish
//   turns live while the player watches it out in the field, onto the player (FS47DishesFollow's own aim, AimAtPoint; the Story rig itself
//   is US47SaroNight's and never runs in Freeform, so its aim is reused and the turn is AS47Web's slow local pointing, heard by the array's
//   own drive sounds). The first one noticed takes the view (FS47Glance, kind DishFaces, one take ever, kept in the save); after that the
//   cue only. Consequence: an aimed dish reads SKEWED on the array PC (S47ArrayWork), is off remote, and its sector is not heard
//   (S47ArrayWork::Covered) until the player walks out to that dish in the dark and resets its drive relay by hand at its cabinet (E).
//   The array alarm does not ring for it: it went off the array without a fault anyone reported. Skipped: a dish in a worn branch, the
//   service order's dish, a stalled drive juddering, and the dishes the week-four field case and the array lights use (S-02, S-03, S-04,
//   S-05, S-08). The lie (a week after it really happened): the view's cue pulls at a dish that is pointed where it should be.
// 9 THE TRUCK PULSE (s47.dread.TruckPulse). From week 2, when a turn of the key fails to start a stalled truck (FS47TruckTrouble: the
//   starter turns and it does not catch) with a real omen source near (FS47Omen::LevelReal) or one of tonight's Hive acts due within two
//   hours at the station or with no place (S47Hive emissions): the dash and the headlights pulse at the period of the last unusual card
//   the player recorded (S47SignalBasis's period for its source), a relay ticks with each and the pad beats in the same rhythm (S47Rumble).
//   The key does nothing while it pulses. Sat through to the end (counted), it is a field record ("lights_trace_truckpulse_d<night>", a
//   CE2 like the other lights traces) and the engine wants one more turn: the cost is the time sat in the dark cab. Leaving the cab breaks
//   it off (no record). The lie: two pulses, then it starts on the next turn.
//
// Saved with the array's work ("dreadArray": the aimed dishes, whether the first was taught, the live turn done); an older save has none.
// s47.dread.ArrayFaces 0 / s47.dread.TruckPulse 0: as before (nothing aimed, every aimed dish given back to remote; no pulse).
namespace S47DreadArray
{
	SIGNAL47_API bool FacesOn(); // s47.dread.ArrayFaces
	SIGNAL47_API bool PulseOn(); // s47.dread.TruckPulse
	SIGNAL47_API FName FacesBeat();
	SIGNAL47_API FName PulseBeat();

	// ---------- the array faces you (pure) ----------
	enum class EAt : uint8 { Window, Truck, Player };
	SIGNAL47_API const TCHAR* AtName(EAt A); // "window", "truck", "player"
	// The middle of the control room's north glass (S47WindowWarn's plane), three-space metres.
	SIGNAL47_API FVector WindowPoint();
	constexpr double ElLow = -15, ElHigh = 80; // the drive's final limits (S47Follow::EL_MIN)
	// Where a dish must stand to face Target: X az, Y el (clamped to the drive's limits).
	SIGNAL47_API FVector2D AimFor(const FS47Dish& Dish, const FVector& Target);
	// The player's view holds P: within about 75 degrees of where the eyes look and nearer than MaxDist. Generous on purpose: a dish is
	// only ever put in place when this is false.
	constexpr double ViewCos = .25, ViewFar = 600;
	SIGNAL47_API bool InView(const FVector& Eye, const FVector& Fwd, const FVector& P, double MaxDist = ViewFar);
	// How many dishes a beat aims: week 2 one, week 3 three to five, week 4 two or three (at the truck) or one (the window).
	// DREAD-QUIET-20261202 (s47.dread.Quiet): one at a time (two at most in week 3)
	SIGNAL47_API int32 FacesCount(int32 Night, int32 Variant, EAt At, bool bQuiet = false);
	// REVIEW-20261202 (7): which sector group a dish hears for: its outer branch's id, or "core" for the twelve in the middle.
	SIGNAL47_API FString GroupOf(const FString& Dish);
	struct FCand { int32 Index = -1; FString Id; double X = 0, Z = 0; bool bBusy = false, bInView = false, bMoving = false, bTaken = false; FString Group; };
	// The Count dishes nearest Near that are free (not busy, not seen, not turning, not aimed already) and at least MinFrom from it; a
	// little of the seed's choice among the nearest (Salt). Empty when none is free. A group (Group, empty: no rule) always keeps at least
	// one dish that is neither busy nor aimed: no branch goes wholly deaf for this beat.
	SIGNAL47_API TArray<int32> Pick(const TArray<FCand>& C, const FVector2D& Near, int32 Count, uint32 Salt, double MinFrom = 12);

	// SeenNight (DREAD-QUIET-20261202): the night the player first had it in view (0: never, or an older save)
	struct FFaced { FString Id; double Az = 0, El = 0; int32 Night = 0; EAt At = EAt::Window; bool bNoticed = false; int32 SeenNight = 0; };
	// REVIEW-20261202 (7): a seen aimed dish lets go by itself after this many nights (its relay drops back; the sector is heard again).
	constexpr int32 KeepNights = 3;
	// DREAD-QUIET-20261202: with s47.dread.Quiet, QuietKeepNights after the player SAW it (their chance to reset it by hand), never unseen
	constexpr int32 QuietKeepNights = 4;
	SIGNAL47_API bool LetsGo(const FFaced& F, int32 Night, bool bQuiet = false);
	// REVIEW-20261202 (9): the array's reading of a dish with its own fault (Own) and whether it is aimed (bAimed: Faced, so false with the
	// switch off): its own fault first; aimed, SKEWED; else none.
	SIGNAL47_API S47ArrayWork::EFault FaultWith(S47ArrayWork::EFault Own, bool bAimed);
	// The dishes the array alarm hears as down: an aimed one is not (no fault anyone reported).
	SIGNAL47_API TArray<FString> AlarmDown(const TArray<FString>& Down, TFunctionRef<bool(const FString&)> Aimed);
	struct SIGNAL47_API FState
	{
		TArray<FFaced> Faced;
		bool bTaught = false;   // the first noticed took the view (later ones are cued)
		bool bLiveDone = false; // the one live turn
		// N-10 (s47.tension.FinaleReads): the nights of the ArrayFaces beats the player noticed (one number each, kept for the game: the dishes
		// themselves let go after a few nights), and whether night 30's dishes have been put
		TArray<int32> NoticedBeats;
		bool bFinaleRead = false;
		int32 FinalePlaced = 0; // night 30's dishes put so far (a partial pick is topped up)
		void Notice(int32 BeatNight) { if (BeatNight > 0 && NoticedBeats.Num() < 64) NoticedBeats.AddUnique(BeatNight); }
		int32 Noticed() const { return NoticedBeats.Num(); }
		const FFaced* Find(const FString& Id) const;
		FFaced* Find(const FString& Id);
		// It reads SKEWED (and is lost to its sector): aimed, with the switch on.
		bool Skewed(bool bOn, const FString& Id) const { return bOn && Find(Id) != nullptr; }
		bool Release(const FString& Id); // reset by hand (or taken by a fault): no longer aimed
		// The switch off: every aimed dish is handed back (returned, and none kept); on: nothing.
		TArray<FString> HandBack(bool bOn);
		S47J::FObj Save() const;          // nullptr when there is nothing to keep
		void Load(const S47J::FObj& O);   // missing: nothing aimed
	};

	// ---------- the truck pulse (pure) ----------
	struct FCard { int32 Source = -1; bool bAnomaly = false; bool bTaken = false; int32 Day = 0; };
	// The period (seconds) of the last unusual card with a take, by its source; -1 when there is none.
	SIGNAL47_API double CardPeriod(const TArray<FCard>& Cards);
	// Week 2 on, and something real near or a Hive act due near.
	SIGNAL47_API bool PulseGate(bool bOn, int32 Night, double OmenReal, bool bHiveNear);
	constexpr double OmenNear = .05;
	// The lights' level (a factor on what the stalled truck shows) at T seconds into the train: low between beats, full on each.
	constexpr double PulseLow = .22;
	SIGNAL47_API double PulseLevel(double T, double Period);
	SIGNAL47_API int32 PulseCount(int32 Variant, bool bLie); // 7, 9, 11, 13; the lie 2
	SIGNAL47_API FString PulseRecord(int32 Count, double Period, const FString& SourceName);

	// ---------- the game ----------
	// What the array's own world says (FS47FreeformWorld fills it every frame, StepArrayWork).
	struct FWorldIn
	{
		TFunction<bool(const FString&)> Busy; // a worn branch, the service order's dish, a juddering drive, the case's dishes
		FVector2D Aim = FVector2D(180, 45);   // where the array points now (a reset dish goes back there)
	};
	SIGNAL47_API void Step(US47Main* M, double Dt, const FWorldIn& In);
	SIGNAL47_API bool Faced(const FString& Dish); // reads SKEWED now (switch on, aimed)
	// N-10: the ArrayFaces beats the player noticed so far (0 when none); F10's test setter (replaces the count, lets night 30's dishes be put again)
	SIGNAL47_API int32 FinaleTopUp(int32 Want, int32 Placed); // pure: the dishes still missing
	// N-48 (s47.tension.FinaleBlind, 1): night 30's dishes are not put by force (the timer) while the player can see the array; only the finale
	// show's own FinaleNow still puts them at once. 0: after FinaleForceAfter seconds they snap anyway. Pure.
	SIGNAL47_API bool FinaleBlindOn();
	SIGNAL47_API bool FinaleForce(double Waited, double After, bool bLooking, bool bBlind);
	// N-10: the finale show is starting: any dishes still missing are put at once (instant snap), seen or not
	SIGNAL47_API void FinaleNow(US47Main* M);
	SIGNAL47_API int32 NoticedBeats();
	SIGNAL47_API void SetNoticedForTest(int32 Count);
	SIGNAL47_API FString Label(const FString& Dish); // the cabinet's line for an aimed dish; empty for any other
	SIGNAL47_API bool Use(US47Main* M, const FString& Dish, const FVector2D& Aim); // E at its cabinet: the relay reset by hand
	SIGNAL47_API void Hide(US47Main* M); // the session ends: every aimed dish back on remote where it stands, the pulse stopped
	SIGNAL47_API bool PulseHolds(); // a pulse holds the key now (the cab's E and the ignition do nothing)
	SIGNAL47_API bool DeadKey(US47Main* M); // while it holds: a dead click, true (consumed); else false
	SIGNAL47_API S47J::FObj Save();
	SIGNAL47_API void Load(const S47J::FObj& O);
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
