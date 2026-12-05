#pragma once
#include "CoreMinimal.h"
#include "S47Hive.h"
#include "S47Json.h"
#include "S47HiveMark.h"
#include "S47SignalBasis.h"

struct FS47Profile;
struct FS47EventPlace;
class FS47FreeformSession;
class US47Main;
class FS47Attention;
class FS47FarmSite;
class FS47Places;

// CROSSTALK-20261125 (Tom's name, 25 November night; Docs/Active/DECISIONS.md «the Hive og CROSSTALK», Docs/Design/World/HIVE.md
// "Signaler"): the receiver's side of the hive's emissions. "The Hive plans, CROSSTALK leaks." No new mechanic: an emission on the air
// (S47Hive::EmissionsAt) is an unscheduled carrier at its own frequency in the TUNE zoom, past the card's window on the side away from
// the neighbour station (S47SignalInstrument), keyed on the monitor in a pattern by what its act is for. It is heard as the neighbour
// is, when the band reaches it, and Tom's search layer (S47RxSearch) swells as the dial closes on it. Holding the FREQUENCY dial on it
// for a few seconds on the TUNE page is the catch, as a carrier lock is: on the monitor reel, a field record ("CROSSTALK, 23:41 MST"),
// the hive told (NoteEmission Caught). From week two the catch gives a bearing: a pencilled circle from SARO on the map (FS47Places::
// NoteCircle, NoteCrosstalk) toward where its act really is (S47Hive::SetActPlace), else the trail's or the seed's way. Driving out into
// it while the window is open and being there when the act comes: Followed. On the air with the player in the station and let pass:
// Ignored.
//
//   week 1   faint (about 0.2), "CROSSTALK, NO BEARING"; the longest hold to catch it
//   week 2   a bearing, a wide circle (give or take 25)
//   week 3   it answers the listening (S47Hive::NotePlayerSignal): tuned onto it a moment, a cautious mind slides it off a few kHz (tune
//            again), another keys it twice as fast and louder; the circle narrower (15)
//   week 4   strong (about 0.9) and direct: the monitor speaker keys it in the control room even off the receiver page; circle 8
//
// The value: a caught CROSSTALK is evidence at a reduced value: one standing mark with Dr. Ward (FS47FreeformSession::NoteStanding, a
// FAINT frame's), at most CapMarks a week from CROSSTALK; never pay. Dale has four short lines of his own (once each a game).
//
// s47.signal.Crosstalk (1): only does anything with s47.alien.Hive 1 (1 by default since 26 Nov). 0: nothing at all, as before. Nothing new is saved:
// what was heard is the hive's (its plan's "heard"), what was caught a field record; an older save loads as it is.
namespace S47Crosstalk
{
	SIGNAL47_API bool On(); // s47.signal.Crosstalk and S47Hive::On()

	inline constexpr int32 CapMarks = 2;             // standing marks a week from CROSSTALK (a FAINT frame is 1, a jar 2; the week counts 10)
	inline constexpr double CatchKHz = 2.5;          // the dial this near its carrier counts toward the catch
	inline constexpr double NearKHz = 6.;            // the search layer's closeness falls off over this
	inline constexpr double FollowM = 260.;          // road metres from where it pointed: there
	inline constexpr double FollowAfterS = 2. * 3600.; // a caught one may be followed until this long after its act was due
	inline constexpr double ListenS = 2.;            // tuned onto it this long: the hive hears the player listen (week 3 reacts)
	inline constexpr double ShyKHz = 5.;             // a cautious mind's slide in week three

	// FELT-0212 (s47.signal.ArrivalFelt; audit 6: «CROSSTALK-ankomst kan gi ingenting»). Reaching the circle a caught carrier pointed at
	// is always an arrival: the carrier keyed in the player's ears a moment, a low roll on the pad, and «This is where the carrier
	// pointed.» (said once; the act's own coming no longer says it again). If its act has not come TraceAfterS of the game's clock after
	// the arrival (refused by the night's rules, or never), the trip still finds something: the place's marks (FS47FarmSite::Arm, the
	// lights' trace: pressed ground, haze, a sound, a record to look closer at) where it pointed, once; marks standing elsewhere already,
	// or the player gone off, a field record of the wait instead. 0: as before (the toast only when the act came; a refusal only logged).
	inline constexpr double TraceAfterS = 20. * 60.;
	enum class EArrival : uint8 { None, Arrive, Trace };
	SIGNAL47_API bool ArrivalFeltOn();
	// bIn: in the circle now; bWas: arrived before this frame; bCame: its act came; bPlayed: its promise was started; SinceArrive: game
	// seconds since the arrival; bTraced: its trace left already. Pure.
	SIGNAL47_API EArrival ArrivalDo(bool bOn, bool bIn, bool bWas, bool bCame, bool bPlayed, double SinceArrive, bool bTraced);
	SIGNAL47_API FString ArrivalToast();
	SIGNAL47_API FString TraceToast();
	// HORROR-MEMORY-20261202 (s47.signal.ArrivalQuiet; horror critique 15): the arrival and the tape's stop do not answer too soon.
	// Reaching the circle: the carrier keys in the ears and the low roll, nothing said. Its act never come: the marks are left where it
	// pointed, to be found with the lamp (no toast, no "look closer"; the marks' own record when they are found; a wait with no marks:
	// only "Nothing came while I was there."). The tape stopping on something not heard: "The meter jumped. Nothing I heard." and a tick
	// on the pad as the needle kicks (FS47Tape). 0: as before.
	SIGNAL47_API bool ArrivalQuietOn();
	SIGNAL47_API FString TraceRecord(const FString& Clock, bool bMarks, bool bQuiet); // the field record of the wait; empty: none

	// ---- HOOK-WAITS-20261203 (Docs/Design/World/Spillerreise_SARO/SPILLERREISE.md 4.1 «Én natt, ett sted, og kroken venter»; DECISIONS
	// 26 Nov «events wait for the player») ----
	// s47.hive.HookWaits (1): one night, one place, and the lure's hook waits for the player.
	//  - A lure with a hook act has come only when its hook act has really been shown tonight (S47HiveAuthor::ShownTonight, the plan's
	//    shown), not because it drew the player out: its promise holds the act until the player arrives (PlayPromised as for any circled
	//    act), and an act that never comes leaves the trace, the Hive's mark laid at the hook's place (MarkNext, then Arm). A lure with no
	//    hook act is as before (the drawing out is the act itself). Followed is noted when its act came (as before), so its promise keeps
	//    trying until its window ends; its act counts as come when shown tonight, or (after a Continue) when it came tonight as a
	//    happening (LastDays) or as the night's light act. A Hive mark is never laid where tonight's marks already stand (MarksStand).
	//  - A lure that goes by uncaught (week two on, a bearing, its dry line on the OPS log) still gives tonight's place: a wide circle on
	//    the map from the OPS line's bearing (WideSpread), and its hook waits there as a caught one's does.
	//  - The lights over a place (farm_lights / town_lights) as tonight's hook come over the lure's place and wait there for the player
	//    as for Dale's task (S47EventsWait::LightsWait), and their marks are laid as the Hive's mark.
	//  - OUT ON THE LAND (S47PointOut) points at tonight's lure place first and holds it; a night spine row (S47SpineWeek1) yields to a
	//    caught lure; the corner note shows the lure's place while the player is out (NoteOut).
	// After a Continue the lure is rebuilt from what is saved: a circle pencilled today toward its place as wide as WideSpread draws
	// (WideOnMap) is the wide one, any other the caught one's; its OPS line counted as logged once it has been on the air. Saved besides:
	// the director's "lureLights" (its lights came over the lure's place), a yielded spine row as the spine's own lapse.
	// 0: exactly as before.
	SIGNAL47_API bool HookWaitsOn();
	SIGNAL47_API void SetHookWaitsForTest(int32 On); // -1 gives it back to the switch
	// The came-rule. Off: a lure has come by drawing the player out (as before), another act when shown. On: a lure with a hook act only
	// when its hook was shown (bShown), a lure with none as before. Pure.
	SIGNAL47_API bool LureCame(bool bHookWaits, bool bLure, bool bHasHook, bool bShown);
	// An uncaught lure gives its wide circle: on, the lure from week two with a bearing out on the land, gone by uncaught (None or Ignored),
	// its OPS line logged. Pure.
	SIGNAL47_API bool WideCircle(bool bHookWaits, bool bLure, int32 Week, bool bBearing, bool bAtSaro, ES47HiveHeard Heard, bool bOpsLogged);
	inline constexpr double WideMinDeg = 30.;
	SIGNAL47_API double WideSpread(double CaughtSpread); // wider than a catch's: at least WideMinDeg, the map's 40 at most
	// A CROSSTALK circle pencilled on Day toward Target as wide as WideSpread draws it (no catch's circle is): the uncaught lure's. Null: none.
	SIGNAL47_API bool WideOnMap(const FS47Places* P, int32 Day, const FString& Target);
	// Tonight's marks already stand at Place (armed on Night there, raked or not): no second Hive mark is laid there. Pure.
	SIGNAL47_API bool MarksStand(bool bArmed, int32 SiteNight, const FString& SitePlace, int32 Night, const FString& Place);
	// The lights over a place wait for the lure: on, the lure caught or circled wide tonight (bLureLive), the lights are its hook, over its
	// place. Pure.
	SIGNAL47_API bool LureHoldsLights(bool bHookWaits, bool bLureLive, FName Hook, const FString& Event, const FString& LurePlace, const FString& LightPlace);
	// The corner note out on the land while the lure's place waits: "<TITLE>, TONIGHT // Where the carrier pointed."
	SIGNAL47_API FString NoteOut(const FString& Title);
	// The Hive's mark under the next Arm of the site (s47.hive.MarkWorld), as the carrier's trace lays it.
	SIGNAL47_API void GroundMark(US47Main* M, FS47FarmSite* Site, int32 Night, int32 Seed);

	// The week, 1 to 4, as the hive's phase has it (S47AlienAgenda::Phase); 0 once the crew is gone.
	SIGNAL47_API int32 WeekOf(int32 Night);

	// What the receiver makes of one emission in its week. Pure.
	struct FShape
	{
		int32 Week = 1;
		bool bBearing = false;     // a bearing comes with the catch (week two on, and the emission has one)
		bool bReacts = false;      // week three: it answers the listening
		bool bStrong = false;      // week four: heard off the receiver page too
		float Level = 0.f;         // how loud it keys, 0 to 1
		double HoldS = 5.;         // seconds on it to catch it
		double SpreadDeg = 0.;     // the circle's give or take
		double Period = 6.;        // seconds from one group of its key to the next
	};
	SIGNAL47_API FShape Shape(const FS47HiveEmission& E, int32 Week, bool bQuick = false);

	// Its carrier for the card on the dials: past the card's widest band and tolerance, on the side away from the neighbour station,
	// inside the receiver's range. ShiftKHz: the week-three slide (away from the card). MHz.
	SIGNAL47_API double CarrierMhz(const FS47Profile& Card, int32 Night, int32 Slot, double ShiftKHz = 0.);

	// Its key, by pattern: the marks whose onset is in (From, To] on the monitor's clock, and whether it is down at T. Period from Shape.
	//   survey    three slow tones rising          sample  short pairs          listen  one long tone, then nothing
	//   retrieve  quick falling runs of five       lure    a clean beat, one a second, too regular
	SIGNAL47_API void Marks(ES47HivePattern P, double Period, float Level, double From, double To, TFunctionRef<void(const S47SignalBasis::FSound&)> Out);
	SIGNAL47_API bool Keyed(ES47HivePattern P, double Period, double T);
	SIGNAL47_API double BasePeriod(ES47HivePattern P);

	// The dial against its carrier: the search layer's closeness 0 to 1, and whether it is on it (within CatchKHz).
	SIGNAL47_API double Closeness(double DialMhz, double CarrierAt);
	SIGNAL47_API bool OnIt(double DialMhz, double CarrierAt);

	// Words (plain, 1986 technician's; upper case on the receiver, sentence case in the notebook).
	SIGNAL47_API const TCHAR* PatternWords(ES47HivePattern P);
	SIGNAL47_API FString ClockWords(double Clock); // "23:41"
	SIGNAL47_API FString OnAirToast(const FShape& S, double CarrierAt);
	SIGNAL47_API FString RecordText(const FS47HiveEmission& E, const FShape& S, double CaughtAt, double CarrierAt);
	SIGNAL47_API FString CaughtToast(const FShape& S, double BearingDeg, bool bCircled);
	SIGNAL47_API FString NowRow(const FString& Where); // the map circle's NOW row
	// HORROR-CRIT3-20261203 (horror critique 3, change 3; s47.hive.QuietToasts, default 1): no quest voice. The on-air toast ("Bring a card
	// up on TUNE"), the catch's toast ("circled on your map"), the tape's "Something on the tape. Play it at SARO." and the dish's thought
	// are said at most once in a save (FS47Attention::FeltSayOnce, saved), then the key in the speaker, the pencil circle, the meter and the
	// dish say it alone; the circle's NOW rows drop "Drive out and look.". 0: as before.
	SIGNAL47_API bool QuietToastsOn();
	// Whether a teaching toast under Key is said now: always with the switch off; else the first time in the save (none without A).
	SIGNAL47_API bool SayOnce(FS47Attention* A, const TCHAR* Key);
	SIGNAL47_API FString NowRowWith(const FString& Where, bool bQuiet);
	SIGNAL47_API FString CrossRowWith(const FString& Where, bool bQuiet);
	// HORROR-CRIT3-20261203 (change 4, s47.hive.HonestNotice): the TUNE zoom drew the Hive's mark in its window this frame (real seconds);
	// MarkDrawnNow: within the last MarkDrawnSlack seconds.
	SIGNAL47_API void NoteMarkDrawn();
	SIGNAL47_API bool MarkDrawnNow();
	inline constexpr double MarkDrawnSlack = .3;
	SIGNAL47_API FString RecordId(int32 Night, int32 Slot);
	// A record id's night (0: not CROSSTALK's).
	SIGNAL47_API int32 NightOfRecord(const FString& Id);
	// Standing marks for one more caught this week, with Before already caught this week: 1 under the cap, else 0.
	SIGNAL47_API int32 MarksFor(int32 Before);

	// Where it points, road-local (X east, Z south) from SARO: along the bearing, at least 150 m out, kept on the land.
	SIGNAL47_API FVector2D PointAt(double BearingDeg, double DistanceM);

	// ---- HIVE-PLACES-20261201 (Tom, 1 December: «gi alle hendelser et ekte sted for peilingen, og la nattens jobbsignal kunne være en av
	// Hivens lekkasjer!») ----
	// s47.hive.RealPlaces (1): every act of tonight's plan points at where it really happens. A happening with a place of its own (the night
	// places, the cinema, room 6, tonight's lead) points there (FS47Happenings::HivePlace); a night happening out on the land or the road
	// that comes to wherever the player is points at one real place of the land (LandPlaceFor), and once caught it is started there
	// (FS47Happenings::Where, the promise's arrival); anything else (indoors, the director's, the sky) has no one place and gives no
	// bearing (S47Hive::SetActNoPlace), said plainly. The eight scenarios keep their own. 0: as before, exactly.
	// s47.hive.JobLeak (1): from week two, on about a third of the nights (JobLeakNight), the night's extra pulse on the pulsar card is one
	// of tonight's acts leaking (FS47FreeformSession::CrosstalkLeakFor): its source stands at the act's place, its packet says how it was
	// keyed, and the bearing it gives marks the act's place on the map as a caught CROSSTALK does (CrosstalkLeakTracked: the same record,
	// the same weekly cap, the act held there for the player). 0: as before, exactly.
	SIGNAL47_API bool RealPlacesOn(); // s47.hive.RealPlaces and On()
	SIGNAL47_API bool JobLeakOn();    // s47.hive.JobLeak and On()
	inline constexpr float JobLeakChance = .35f;
	inline constexpr double LeakMinM = 300., LeakMaxM = 6000.; // road metres from SARO a leak's place may be (SARO kept safer; PointAt's reach)
	inline constexpr double LandMinM = 400., LandMaxM = 4000.; // a land act's place from SARO (LandPlaceFor)
	// Whether Night's extra pulse may be a leak (bOn: the switch): week two on, never on the fixed big nights (13, 16, 25) nor a week
	// case's night (CaseA, CaseB; 0 none), JobLeakChance of the rest, from the seed and the night alone. Pure.
	SIGNAL47_API bool JobLeakNight(bool bOn, int32 Seed, int32 Night, int32 CaseA = 0, int32 CaseB = 0);
	// Whether an act may be the leak the job sends the player to: tier one or two only; a near contact never before night 5, and never
	// due before 22:00 (ActHour: its hour of the day, 0 to 24; the rhythm keeps near contact rare before 22, a leak never sends to one).
	SIGNAL47_API bool LeakAct(int32 Night, int32 Tier, FName Id, double ActHour);
	// Review 1 Dec: an emission may be the leak only when it was not let pass and its act's follow window is still to come (Now before
	// ActClock + FollowAfterS); a tracked leak draws its circle only with its emission found and its promise's window open. Pure.
	SIGNAL47_API bool LeakMayPick(ES47HiveHeard Heard, double Now, double ActClock);
	SIGNAL47_API bool LeakCircles(bool bEmission, double Now, double PromiseUntil);
	// A leak's place, road-local: on the land, LeakMinM to LeakMaxM from SARO.
	SIGNAL47_API bool LeakFits(double X, double Z);
	// The leak's mark on its source (FS47FieldSources::FSource::Signature): "hive:<act>:<slot>".
	SIGNAL47_API FString LeakSignature(FName Act, int32 Slot);
	SIGNAL47_API bool LeakOf(const FString& Signature, FName& OutAct, int32& OutSlot);
	// The packet's line for a leak (no word of what it is), and the record when its bearing marks the place.
	SIGNAL47_API FString LeakPacketLine(ES47HivePattern P);
	SIGNAL47_API FString LeakRecordText(ES47HivePattern P, const FString& Title, bool bCircled);
	// How the game's side places an act (PlaceClass): Old as before (the switch off, a scenario, the station's own), Fixed its own place,
	// Land one real place of the land, None no one place (no bearing). Pure.
	enum class EPlaceClass : uint8 { Old, Fixed, Land, None };
	SIGNAL47_API EPlaceClass PlaceClass(bool bRealPlaces, uint8 Source, uint8 Where, bool bFixedPlace, bool bLandHappening);
	// A land act's one real place: from the catalogue's places on the open land or by the road (never town, SARO, indoors or where
	// people live; never a place a planned mission holds), LandMinM to LandMaxM from SARO, from the seed, the night and the act alone (the
	// same in any Continue). Empty: none fits.
	// NeedAll, NeedAny, NeedNot: what the act's own Begin asks of its place (FS47Happenings::HiveNeed, trait masks; 0 nothing more).
	// FELT-0212 (s47.hive.PlaceMemory; S47Hive::PlaceNightsBefore): NightsOf, when given, says on how many earlier nights the player has
	// been at a place; of the places that fit, those at S47HiveCore::PlaceFromNights or more are preferred (PreferRemembered of the draws,
	// the seed's): the hive lies in wait where the player keeps coming. Null: as before, exactly.
	inline constexpr float PreferRemembered = .5f;
	// N-67 (s47.hive.ReadsMap): the hive reads the player's pencil on the map. A land act's place is the fitting place nearest the
	// player's newest pencil mark, within PencilM (450 m) of it, when the mark was made tonight or last night and not before night PencilFromNight;
	// in weeks 3 and 4 every night. The caller gives it to the first land act of the night that is not the night's lead only (at most one
	// "you are read" thing a night). HitM is set to the distance when it chose.
	inline constexpr double PencilM = 450.;
	inline constexpr int32 PencilFromNight = 15;
	struct FPencil { FVector2D At = FVector2D::ZeroVector; int32 MarkNight = 0; mutable double HitM = -1.; bool bHabit = false; }; // N-78: bHabit, At is the player's most used spot (no mark)
	// The night's first land act among the emissions (by its time, then its slot): Land says which acts are land acts. Land leaves out the night's lead act
	// (its place is the lead's, fixed from 08:00), so the choice is stable. Index, or INDEX_NONE.
	SIGNAL47_API int32 FirstLandEmission(const TArray<FS47HiveEmission>& E, int32 Night, TFunctionRef<bool(FName)> Land);
	SIGNAL47_API bool ReadsMapOn(); // s47.hive.ReadsMap and On()
	// N-78 (s47.hive.MapDot): a mark the signal read gets their dot from 06:00 next morning; after two read marks stood unvisited it stops reading the map and reads
	// the player's habit (DreadHaunt Habit) instead, with a new dot there and no mark under it. Needs ReadsMapOn.
	SIGNAL47_API bool MapDotOn();
	SIGNAL47_API bool DecoysSpent(int32 Unvisited); // MapDotOn and at least FS47Places::DecoyLimit unvisited
	SIGNAL47_API FString PencilPlace(const TArray<const FS47EventPlace*>& Fit, const FVector2D& Mark, int32 MarkNight, int32 Night, int32 Seed, double* OutM = nullptr);
	SIGNAL47_API FString LandPlaceFor(const TArray<FS47EventPlace>& All, uint8 Where, int32 Seed, int32 Night, FName Act, const TArray<FString>& Held, uint32 NeedAll = 0, uint32 NeedAny = 0, uint32 NeedNot = 0, int32 (*NightsOf)(const FString&, int32) = nullptr, const FPencil* Pencil = nullptr);

	// The one-frame record the TUNE zoom draws (the session writes it each frame it is on the air at the receiver).
	struct FLive
	{
		bool bSet = false; double Mhz = 0; float Level = 0.f; bool bKeyed = false; uint64 Frame = 0;
		// HIVE-MARK-20261203 (s47.hive.Mark, TOTAL-PAKKE.md 2.4 A-C): one of the Hive's carriers (not the swing or the tape), its mark tonight,
		// the monitor's clock it keys on, whether it keys 0.6 s from now (week 3: the needle before the sound), whether it was put on the
		// player's own dial (week 4), and whether the TUNED figure shows its false digit now (week 3, the dial held on it)
		bool bHive = false, bKeyedSoon = false, bOnDial = false, bFalseDigit = false;
		S47HiveMark::FMark Mark;
		double KeyT = 0;
		int32 Night = 0; // HIVE-MARK3-20261203: the night it is on the air (for the waterfall's noticing)
	};
	SIGNAL47_API void SetLive(const FLive& L);
	// TUNE-SHOTS-20261203 (dev, the picture test -S47TuneShots=<dir> only; S47TuneShotsTest.cpp): E put on the air in place of tonight's
	// emissions (the hive's plan is not asked, the Freeform rules need not be live), at the receiver as any carrier is, and never caught
	// (its hold stays 0). Refused (false, nothing set) without -S47TuneShots= on the command line: never reachable in normal play.
	SIGNAL47_API bool ForceAirForTest(const FS47HiveEmission& E);
	SIGNAL47_API void ClearAirForTest();
	SIGNAL47_API bool AirForcedForTest();
	SIGNAL47_API bool LiveNow(FLive& Out); // false: nothing on the air at the receiver in the last frames

	// Dale's four lines (VOICE LATER: no take in the dale bank yet; heard as text until build_manifest.py and session.py make them).
	SIGNAL47_API const TCHAR* DaleLine(int32 Which); // 0 first catch, 1 first bearing, 2 first lure, 3 followed
	// CROSSTALK-NODALE-20261203 (Tom 3 Dec approved TOTAL-PAKKE.md 5, cut 1): the four have no recorded take and would be new Dale lines.
	// s47.crosstalk.NoDaleLines 1: none of them is ever said (on the walkie or as its text), the lure's line 2 (s47.signal.LureMask keyed
	// as a lure) with them; Dale's recorded takes elsewhere stay. 0: as before.
	SIGNAL47_API bool NoDaleLinesOn();
	// Which of them a catch says (-1: none): the first catch 0, the first circled bearing 1, the first lure keyed as one 2. bNoDale: -1.
	SIGNAL47_API int32 DaleCatchLine(bool bNoDale, int32 CaughtBefore, bool bCircled, int32 BearingsBefore, bool bKeysAsLure, int32 LuresBefore);
	// A lure followed out: 3 once (bSaidBefore: already said this night's), else -1. bNoDale: -1.
	SIGNAL47_API int32 DaleFollowLine(bool bNoDale, bool bSaidBefore);

	// ---- FELT-0212 (s47.signal.CrosstalkCross; six-map E): crossing bearings (FS47Places::CrosstalkWedge, CrosstalkLine) ----
	// From week two, once a CROSSTALK circle has really been pencilled (BearingsBefore: FS47Places::CrosstalkCircled, 1 or 0), a catch gives a wedge
	// from SARO instead of the ready circle; a second line from elsewhere crosses it: the truck's direction finder nulling on the carrier
	// (TruckCarrier: once caught, its carrier keys on faintly until its promise lets go, and the truck nearer than TruckReachM hears it), or
	// EXT-05's telex the same night, 20 to 40 game minutes after the catch (StepExt05; the line goes on the map when the paper is torn off: Ext05Torn). The crossing is felt
	// (CrossFelt: the map's paper and two pencil strokes, a tick on the pad, «Two bearings cross. Pencilled.», a field record). At the
	// receiver the catch itself is felt (the needle pinned on the TUNE zoom a moment, the carrier keyed loud once, a tick on the pad).
	// 0: the old circle at every catch, nothing of the rest. Week one never gives a bearing (as before).
	SIGNAL47_API bool CrossOn();
	inline constexpr double TruckReachM = 6000., TruckNoiseDeg = 2.5;
	inline constexpr double WedgeHoldS = 1.5 * 3600.; // a wedged catch's promise holds this much longer (crossing, then the drive), never past dawn
	SIGNAL47_API bool WedgeNow(bool bOn, int32 Week, int32 BearingsBefore); // pure
	SIGNAL47_API FString WedgeToast(double BearingDeg, double Spread);
	SIGNAL47_API FString WedgeRow(bool bCrossed);
	SIGNAL47_API FString CrossRow(const FString& Where);
	SIGNAL47_API FString CrossToast(bool bTruck);
	SIGNAL47_API FString TruckToast(double Metres, const TCHAR* Way, bool bCrossed);
	// The truck at (Hx, Hz) road-local: a caught carrier tonight with a live wedge on the map, its act not yet due, within reach: its
	// target, the degrees to it (exact; the caller adds the loop's spread) and how far. False: none.
	SIGNAL47_API bool TruckCarrier(const FS47FreeformSession& F, double Hx, double Hz, FString& OutTarget, double& OutAz, double& OutMetres, ES47HivePattern& OutPattern);
	SIGNAL47_API void CrossFelt(US47Main* M, const FString& Where, int32 WedgeDay, int32 Day, bool bTruck);
	// EXT-05: the same night, Ext05DelayS after the catch (FS47Places::Ext05Delay), a telex for an uncrossed wedge (DocId
	// "telex-ext05-d<day>-<target>") chatters out at SARO; its line goes on the map when it is torn off (Ext05Torn).
	SIGNAL47_API void StepExt05(FS47FreeformSession& F);
	SIGNAL47_API bool Ext05Torn(FS47FreeformSession& F, US47Main* M, const FString& DocId);
	SIGNAL47_API FString Ext05Page(double CaughtClock, double Az, const FString& FromSide);
	SIGNAL47_API FString SafeClock(double Clock); // ClockWords, a minute on where it would read 47
	// ---- FELT-0212 (s47.hive.LearnEcho; audit 14): the echo of what the hive learned, at the station (S47Hive::TakeEcho) ----
	SIGNAL47_API FString EchoText(const FString& Word);
	SIGNAL47_API void EchoSound(US47Main* M, const FString& Word);
	// HORROR-MEMORY-20261202 (s47.hive.EchoQuiet; critique 14): when the echo plays. Off: in the station. On: only at the receiver with no
	// carrier on the air for S47Hive::EchoQuietS. Pure.
	SIGNAL47_API bool EchoNow(bool bQuiet, bool bInStation, bool bAtReceiver, bool bCarrierOnAir, double QuietFor);
	// Its record: quiet, only "a carrier on no card"; off, the words that explain it, as before.
	SIGNAL47_API FString EchoRecord(const FString& Word, const FString& Clock, bool bQuiet);

	// HIVE-AUTHOR-20261203 (s47.hive.FakeJob; S47HiveAuthor::FakeJobRow): the job card on OPS / DAILY WORK taken: tonight's lure caught as
	// a CROSSTALK is, its place circled on the map and held for the player (the promise), the card kept in the records. M: the session's.
	SIGNAL47_API void FakeJobTaken(FS47FreeformSession& F, US47Main* M);

	// ---- OUT-AIRS-20261204 (N-07, KRITIKK: «nothing on the road carries the signal before week 3») ----
	// s47.signal.OutAirs (1): from week two, a CROSSTALK burst on the air while the player is out (off SARO's buildings, OutMinM from
	// SARO) is caught for OutMinS to OutMaxS by what the player has: in the truck its radio (woken by itself if off; never over a
	// programme line being said, never in a week case's hold or a director's script), on foot the carried walkie (held up into view,
	// never over Dale or a hail). What it plays is the Hive's motif only (the night's stage of S47HiveMark's beats, or the emission's
	// own key with s47.hive.Mark 0), under an open carrier: no voice. In the truck it is louder and longer the more the truck's nose
	// points at the source, and the truck's direction finder pencils a line toward it on the map (FS47Places::AddCarFix). Either way the
	// OPS log at SARO prints OutOpsLine. At most OutPerNight a night. 0: none of it, as before.
	SIGNAL47_API bool OutAirsOn();
	SIGNAL47_API void SetOutAirsForTest(int32 On); // -1 gives it back to the switch
	inline constexpr double OutMinM = 250., OutMinS = 2., OutMaxS = 4.;
	inline constexpr int32 OutPerNight = 2;
	// N-48 (s47.save.NightCaps, 1): tonight's out-there bursts heard (OutCount and which slots) are saved with the game and given back by a
	// Continue the same night, so it cannot give two more and the same OPS line again. 0: as before (nothing saved, nothing kept).
	SIGNAL47_API bool NightCapsOn();
	SIGNAL47_API int32 NightCapsKept(bool bOn, int32 SavedSeed, int32 SavedNight, int32 SavedCount, int32 Seed, int32 Night); // pure: the count tonight starts with
	SIGNAL47_API S47J::FObj NightCapsSave(); // invalid when there is nothing to keep (or the switch is off)
	SIGNAL47_API void NightCapsLoad(const S47J::FObj& O); // invalid / no key: as before
	enum class EOutVia : uint8 { None, Wait, Truck, Walkie };
	// Whether a burst on the air is caught out there, and by what. bHeld: a week case holds the ground, a director's script runs or the
	// set is busy (a programme line being said, Dale, a hail): Wait (try again next frame while it is on the air). Pure.
	SIGNAL47_API EOutVia OutVia(bool bOn, int32 Week, bool bAir, bool bOut, bool bDriving, bool bWalkie, bool bHeld, bool bDone, int32 HeardTonight);
	// How strongly the truck's set takes it, .3 (the nose away) to 1 (straight at it), from the nose's and the source's degrees. Pure.
	SIGNAL47_API double NoseGain(double NoseAz, double SourceAz);
	SIGNAL47_API double OutSecs(double Gain); // OutMinS to OutMaxS
	SIGNAL47_API FString OutOpsLine(bool bTruckLine); // "BURST HEARD OFF SITE. BEARING TAKEN FROM THE TRUCK." / "... BEARING NOT TAKEN."
	// The fragment's beats, seconds from its start (a lead, then the motif again until Secs): onset, cents, length, whether the fourth.
	SIGNAL47_API void OutBeats(int32 Night, double Secs, TFunctionRef<void(double, float, double, bool)> Out);
	// Plays it now (bForced: F10, any night and hour). False with Why: nothing was played.
	SIGNAL47_API bool OutAir(US47Main* M, FS47FreeformSession& F, const FS47HiveEmission& E, bool bForced, FString& OutWhy);
	// F10: a burst out now, on tonight's first emission with a bearing (or a made one toward a seeded bearing).
	SIGNAL47_API FString ForceOutAir(US47Main* M);
	SIGNAL47_API void AddOutDevLine(US47Main* M);

	// N-29 (s47.save.FreshEar, default 1): the ear (what was told, caught, arrived at, promised tonight) is on purpose not saved, and was
	// forgotten only when the session, seed or night changed, so a load in the same session kept it (a lure circle reached before the
	// load gave nothing after it). FS47FreeformSession::Begin calls ForgetEar when FreshEarOn: the lure is drawn again from the map, as
	// after a cold Continue. 0: as before.
	SIGNAL47_API bool FreshEarOn();
	SIGNAL47_API void ForgetEar();
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
