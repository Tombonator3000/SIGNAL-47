#include "S47Crosstalk.h"
#include "S47UfoTropes.h" // STUDY-20261205 (N-74a)
#include "S47Cryptid.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "S47AlienAgenda.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47DreadHaunt.h"
#include "S47EventPlaces.h"
#include "S47EventsWait.h"
#include "S47FarmSite.h"
#include "S47FreeformDirector.h"
#include "S47Rumble.h"
#include "S47Script.h"
#include "S47Seen.h"
#include "S47Walker.h"
#include "S47FieldRadio.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47HiveCore.h"
#include "S47HiveAuthor.h"
#include "S47HiveLures.h"
#include "S47NightLog.h"
#include "S47NightShape.h"
#include "S47ReceiverAnswer.h"
#include "S47Main.h"
#include "S47LightAct.h"
#include "S47Observing.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47Predecessor.h"
#include "S47Rhythm.h"
#include "S47Rx.h"
#include "S47SpineBeats.h"
#include "S47SignalInstrument.h"
#include "S47Story.h"
#include "S47Tape.h"
#include "S47StrikeField.h"
#include "S47Tension.h"
#include "S47Truck.h"
#include "S47Taken.h"
#include "S47UI.h"
#include "S47WeekCase.h"
#include "S47WeekCasePost.h"
#include "S47WeekCaseChurch.h"
#include "S47WeekCaseField.h"
#include "S47WebAudio.h"
#include "S47World.h"
#include "S47Drive.h"
#include "S47DevEvents.h"
#include "S47Radio.h"
#include "S47ScriptPlayer.h"
#include "S47Web.h"

// CROSSTALK-20261125: see S47Crosstalk.h. The pure rules first, then the session's part (FS47FreeformSession::StepCrosstalk and its
// two frame hooks), then the self-test.

namespace S47CrosstalkLocal
{
	TAutoConsoleVariable<int32> CvOn(TEXT("s47.signal.Crosstalk"), 1,
		TEXT("CROSSTALK-20261125 (Tom's name; HIVE.md \"Signaler\"): 1 with s47.alien.Hive 1 the hive's emissions are unscheduled carriers on the receiver: keyed on the monitor by what their act is for, caught by holding the FREQUENCY dial on them on TUNE (a field record on the monitor reel, one standing mark with Dr. Ward, at most 2 a week, no pay), a pencilled circle from week two, followed by driving out to it. Does nothing while s47.alien.Hive is 0. 0: nothing, as before."));
	int32 ForceOn = -1; // the self-test's hold
	// N-29 (S47Crosstalk.h ForgetEar)
	TAutoConsoleVariable<int32> CvFreshEar(TEXT("s47.save.FreshEar"), 1,
		TEXT("N-29 (RANKING-3): 1 a load in the same game session (Continue, a slot load) forgets the CROSSTALK ear, as a cold Continue does: tonight's lure is drawn again from what is saved, and reaching its circle is an arrival again. 0: as before (the ear kept while session, seed and night are the same)."));
	// HIVE-PLACES-20261201 (S47Crosstalk.h): the acts' real places, and the night's job signal as a leak
	TAutoConsoleVariable<int32> CvRealPlaces(TEXT("s47.hive.RealPlaces"), 1,
		TEXT("HIVE-PLACES-20261201 (Tom, 1 Dec): 1 every act of the hive's plan points at where it really happens: a happening with its own place there, a night happening out on the land at one real place of the land (and started there once caught), anything with no one place gives no bearing and says so. The eight scenarios keep their own. 0: as before (the seed's or the trail's way for all but the scenarios)."));
	TAutoConsoleVariable<int32> CvJobLeak(TEXT("s47.hive.JobLeak"), 1,
		TEXT("HIVE-PLACES-20261201 (Tom, 1 Dec): 1 from week two, about a third of the nights (never on 13, 16, 25 or a week case's night), the night's extra pulse on the pulsar card is one of the hive's acts leaking: its source at the act's place, its bearing marks the place as a caught CROSSTALK does (same record, same weekly cap) and the act waits there for the player. 0: as before."));
	int32 ForceRealPlaces = -1, ForceJobLeak = -1; // the self-test's holds
	TAutoConsoleVariable<int32> CvReadsMap(TEXT("s47.hive.ReadsMap"), 1,
		TEXT("N-67 (Ranking 7): 1 with s47.alien.Hive from night 15 the hive's first land act of a night goes to the fitting place nearest the player's newest pencil mark on the map (made tonight or last night, a place within 450 m of it): weeks 3 and 4 every night; its bearing runs through the mark. No text. 0: the land act's place as before."));
	int32 ForceReadsMap = -1; // the self-test's hold
	TAutoConsoleVariable<int32> CvMapDot(TEXT("s47.hive.MapDot"), 1,
		TEXT("N-78 (Ranking 8): 1 a pencil mark the signal read (N-67) gets a small filled dot by its ring from 06:00 the next morning, and the map says one of them has a dot the player did not make. Two read marks left unvisited (the player never within 300 m that night) and it stops reading the map: the first land act goes to the player's most used spot, with a new dot there and no mark under it. Needs s47.hive.ReadsMap. 0: no dots, the plan as N-67."));
	int32 ForceMapDot = -1; // the self-test's hold
	FString PencilLogged; // the last read line logged (a night's act once), and what the F10 line reports
	// STUDY-20261205 (N-74a, review): the pencil read is the night's study only once its act's own clock has come (not when it is chosen,
	// from 08:00), and only while nothing else has had the night; then logged and the night taken. Asked again every look till then.
	void StudyMarkDue(int32 Night, FName Act, double Now, double X, double Z)
	{
		if (!S47UfoTropes::OneGateOn() || S47UfoTropes::Studied(Night, S47Dossier::EStudy::Mark) || S47UfoTropes::StudyTaken(Night)) return;
		for (const FS47HiveEmission& E : S47Hive::TonightEmissions())
		{
			if (E.ActId != Act || E.Night != Night) continue;
			if (E.ActClock > 0. && Now >= E.ActClock) { const FVector2D At(X, Z); S47UfoTropes::NoteStudy(Night, S47Dossier::EStudy::Mark, Now, &At, 0, FString(), true); }
			return;
		}
	}
	TAutoConsoleVariable<int32> CvArrivalFelt(TEXT("s47.signal.ArrivalFelt"), 1,
		TEXT("FELT-0212 (Tom 2 Dec; audit 6): 1 reaching the circle a caught CROSSTALK carrier pointed at is always an arrival (the carrier keyed in the ears, a low roll on the pad, the toast \"This is where the carrier pointed.\"), and if its act has not come 20 game minutes later the place's marks are left where it pointed (or a field record of the wait), so the trip is never empty. 0: as before (the toast only when the act came)."));

	// FELT-0212 (six-map E): crossing CROSSTALK bearings (S47Crosstalk.h, FS47Places::CrosstalkWedge)
	TAutoConsoleVariable<int32> CvCross(TEXT("s47.signal.CrosstalkCross"), 1,
		TEXT("FELT-0212 (Tom 2 Dec; six-map E): 1 from week two, once a CROSSTALK circle has been pencilled, a caught CROSSTALK gives a wedge from SARO (on the map two nights), not a ready circle; its act is held 1.5 h longer (never past dawn). A second line crosses it: the truck's direction finder nulling on the carrier while it is held, or EXT-05's telex the same night, 20 to 40 game minutes after the catch (a line from the edge of the sheet once torn off). Where they cross: a narrower circle \"crossed, day N / day M\", felt at the map (paper, pencil, a tick on the pad, \"Two bearings cross. Pencilled.\"). The catch at the receiver is felt too (the needle pinned, the carrier keyed, a tick). 0: the old circle at every catch."));
	int32 ForceCross = -1;
	// HORROR-MEMORY-20261202 (S47Crosstalk.h)
	TAutoConsoleVariable<int32> CvArrivalQuiet(TEXT("s47.signal.ArrivalQuiet"), 1,
		TEXT("HORROR-MEMORY-20261202 (horror critique 15): 1 the CROSSTALK arrival does not answer too soon: reaching the circle the carrier keys and the pad rolls, nothing said; an act that never came leaves its marks to be found with the lamp (no toast, no \"look closer\"); a tape that took something not heard stops with \"The meter jumped. Nothing I heard.\" and the needle's kick ticks on the pad. 0: as before (\"This is where the carrier pointed.\", the trace toast, \"Something on the tape.\")."));
	int32 ForceArrivalQuiet = -1;
	TAutoConsoleVariable<int32> CvHookWaits(TEXT("s47.hive.HookWaits"), 1,
		TEXT("HOOK-WAITS-20261203 (SPILLERREISE.md 4.1, DECISIONS 26 Nov «events wait for the player»): 1 one night, one place, and the lure's hook waits: a lure with a hook act has come only when its hook act was shown (it is held for the player and started at the arrival; never come, the Hive's mark is left at its place); an uncaught lure of week two on still gives tonight's place as a wide circle from its OPS line; the lights over a place as the hook come over the lure's place and wait there as for Dale's task, their marks the Hive's; OUT ON THE LAND points at the lure's place first; the night's spine row yields to a caught lure; the corner note shows the place while the player is out. 0: exactly as before."));
	int32 ForceHookWaits = -1;
	// CROSSTALK-NODALE-20261203 (S47Crosstalk.h)
	TAutoConsoleVariable<int32> CvNoDaleLines(TEXT("s47.crosstalk.NoDaleLines"), 1,
		TEXT("CROSSTALK-NODALE-20261203 (TOTAL-PAKKE.md 5, cut 1): 1 Dale's four CROSSTALK lines (first catch, first bearing, the lure, followed) are never said: they have no recorded take. The lure's line (s47.signal.LureMask) with them. 0: as before (said as walkie text)."));
	// HORROR-CRIT3-20261203 (S47Crosstalk.h, change 3)
	TAutoConsoleVariable<int32> CvQuietToasts(TEXT("s47.hive.QuietToasts"), 1,
		TEXT("HORROR-CRIT3-20261203 (horror critique 3, change 3: the lure must not be a quest marker): 1 CROSSTALK's on-air toast (\"Bring a card up on TUNE\"), its catch toast (\"circled on your map\"), the tape's \"Something on the tape. Play it at SARO.\" and the first dish's thought are said at most once in a save, then silent (the key in the speaker, the pencil circle, the meter, the dish itself); the circle's NOW rows lose \"Drive out and look.\". 0: as before."));
	// OUT-AIRS-20261204 (N-07, S47Crosstalk.h)
	TAutoConsoleVariable<int32> CvOutAirs(TEXT("s47.signal.OutAirs"), 1,
		TEXT("OUT-AIRS-20261204 (N-07): 1 from week two a CROSSTALK burst on the air while the player is out is caught for 2 to 4 s: in the truck by its radio (it wakes by itself; louder and longer the more the nose points at the source; the direction finder pencils a line toward it on the map), on foot by the carried walkie (held up). Only the Hive's motif under an open carrier, no voice; never over a programme line, Dale, a hail, a week case's hold or a director's script; two a night at most. The OPS log prints BURST HEARD OFF SITE. BEARING TAKEN FROM THE TRUCK. (with the truck's line) or BEARING NOT TAKEN. 0: none of it, as before."));
	int32 ForceOutAirs = -1;
	const FS47DevEvents* OutDevFor = nullptr; // the F10 line added to this one
	constexpr double OutToneWait = .05;
	// The burst's tones (S47Crosstalk::OutAir): the carrier whine and the motif (or the pattern's key with the mark off). Tries: in the
	// cab, how many more times to wait OutToneWait for the cab's speaker (RadioIn) before playing on the effects bus.
	void OutTones(US47Audio* A, int32 Night, double Secs, double Gain, bool bCab, bool bMark, ES47HivePattern Pattern, int32 Tries)
	{
		if (!A || !A->Ctx.IsValid()) return;
		TSharedPtr<FS47AudioNode> Dest = bCab ? A->RadioIn() : nullptr;
		if (bCab && !Dest.IsValid() && Tries > 0)
		{
			const TWeakObjectPtr<US47Audio> W(A);
			A->Ctx->SetTimeout(OutToneWait, [W, Night, Secs, Gain, bCab, bMark, Pattern, Tries] { if (W.IsValid()) OutTones(W.Get(), Night, Secs, Gain, bCab, bMark, Pattern, Tries - 1); });
			return;
		}
		A->Beep(1020.f, float(Secs - .1), float((bCab ? .018 : .010) * Gain), .05f, TEXT("sine"), Dest);
		const float G = float((bCab ? .09 : .07) * Gain);
		if (bMark)
			S47Crosstalk::OutBeats(Night, Secs, [A, G, Dest](double At, float Cents, double Len, bool bFourth) { A->Beep(700.f * S47HiveMark::RateOf(Cents), float(Len), bFourth ? G * .8f : G, float(At), TEXT("square"), Dest); });
		else
			S47Crosstalk::Marks(Pattern, S47Crosstalk::BasePeriod(Pattern), 1.f, 1e-3, Secs - .4, [A, G, Dest](const S47SignalBasis::FSound& X) { A->Beep(X.Hz, X.Len, G, float(X.At), X.Wave, Dest); });
		if (bCab) UE_LOG(LogTemp, Display, TEXT("S47: crosstalk out: the motif %s"), Dest.IsValid() ? TEXT("through the cab's speaker") : TEXT("on the effects bus (no cab speaker)"));
	}
	double MarkDrawnAt = -1e9; // HORROR-CRIT3-20261203 (change 4): when the TUNE zoom last drew the mark (real seconds)
	double EchoQuietFor = 0; // HORROR-MEMORY-20261202 (s47.hive.EchoQuiet): game seconds at the receiver with nothing on the air
	double SwingUntil = 0, SwingMhz = 0; // the receiver's needle pinned after a catch (real seconds)
	// TUNE-SHOTS-20261203 (S47Crosstalk::ForceAirForTest): the picture test's carrier, in place of tonight's
	bool bAirForced = false;
	TArray<FS47HiveEmission> AirForced;

	uint32 Mix(uint32 X) { X ^= X >> 16; X *= 0x7feb352du; X ^= X >> 15; X *= 0x846ca68bu; X ^= X >> 16; return X; }
	double Unit(uint32 X) { return double(Mix(X) & 0xffffffu) / double(0x1000000u); }

	// One group of a pattern's key: offset from the group's start, length, pitch.
	void Notes(ES47HivePattern P, double Period, TFunctionRef<void(double, double, float)> Out)
	{
		switch (P)
		{
		case ES47HivePattern::Sample: Out(0., .07, 880.f); Out(.16, .07, 880.f); break;
		case ES47HivePattern::Listen: Out(0., 1.1, 540.f); break;
		case ES47HivePattern::Retrieve: for (int32 I = 0; I < 5; ++I) Out(.14 * I, .08, 960.f - 80.f * I); break;
		case ES47HivePattern::Lure: Out(0., FMath::Min(.12, Period * .3), 740.f); break;
		default: Out(0., .32, 620.f); Out(.55, .32, 700.f); Out(1.1, .32, 790.f); break; // survey
		}
	}

	S47Crosstalk::FLive LiveRec;

	// The session's ear: what has been said and held tonight (not saved: a Continue only says the on-air line again).
	constexpr int32 Slots = S47HiveCore::MaxEmit;
	struct FEar
	{
		const FS47FreeformSession* Session = nullptr;
		int32 Seed = 0, Night = 0;
		double Hold[Slots] = {}, Listened[Slots] = {};
		uint32 Told = 0, Seen = 0, Reacted = 0, Ended = 0, Arrived = 0, ListenSaid = 0;
		// TENSION-20261127 slice 2: circled as a promise; started at the player's arrival; its end said (kept or gone); the next try
		uint32 Promised = 0, PromisePlayed = 0, PromiseSaid = 0;
		// FELT-0212: the arrival said, the trace left; when the arrival was (the game's clock)
		uint32 ArrivalSaid = 0, Traced = 0;
		bool bLightLogged = false; // N-58
		bool bRebuild = true; // HOOK-WAITS-20261203: a fresh ear (a new night or a Continue) rebuilds tonight's lure from what is saved
		uint32 Wide = 0; // HOOK-WAITS-20261203 (s47.hive.HookWaits): an uncaught lure circled wide from its OPS line, its hook held as a caught one's
		uint32 OpsLogged = 0, Hooked2 = 0; int32 OpsCount = 0; // HIVE-AUTHOR-20261203 (s47.hive.LureOps, s47.signal.LureHook2)
		double DialAt[Slots] = {}; // HIVE-MARK-20261203 (week 4): the carrier put where the player's dial was when TUNE opened
		bool bTuneWas = false;
		double MarkSeen = 0; // HORROR-CRIT3-20261203 (s47.hive.HonestNotice): seconds the zoom has drawn the mark without a break
		S47HiveMark::FMark Mark;    // the mark of the one at the receiver (its key on the monitor: CrosstalkEar)
		uint32 Wedged = 0; // FELT-0212 (s47.signal.CrosstalkCross): caught as a wedge to cross (its promise held longer: WedgeHoldS)
		uint32 OutHeard = 0; int32 OutCount = 0; // OUT-AIRS-20261204 (s47.signal.OutAirs): caught out there on the truck's radio or the walkie
		TArray<FString> CapActs; TArray<double> CapStarts; bool bCapBits = false; // N-48 (s47.save.NightCaps): the OutHeard slots a Continue brought back, put on their slots after Rekey
		double ArriveAt[Slots] = {};
		double PromiseTry[Slots] = {};
		FString PromiseWhy[Slots];
		bool bFollowSaid = false;
		double NextPlaces = 0, RoomAudioWas = -1;
		// the one at the receiver this frame (Slot -1: none)
		int32 Slot = -1;
		double Mhz = 0, Close = 0;
		bool bLocked = false;
		S47Crosstalk::FShape Shape;
		ES47HivePattern Pattern = ES47HivePattern::Survey;
		// REVIEW5-20261125: which emission each slot's state is for (its act and its start): a replan can put another act in a slot
		bool bKey[Slots] = {};
		FName KeyAct[Slots];
		double KeyStart[Slots] = {};
	};
	FEar Ear;
	// N-48 (s47.save.NightCaps): tonight's out-there allowance as the save had it, until the ear of its night takes it
	struct FCaps { bool bPending = false; int32 Seed = 0, Night = 0, Count = 0; TArray<FString> Acts; TArray<double> Starts; };
	FCaps Caps;
	TAutoConsoleVariable<int32> CvNightCaps(TEXT("s47.save.NightCaps"), 1, TEXT("N-48: 1 the night's allowances survive Continue (CROSSTALK's out-there bursts heard so far tonight, the gate light's nights given); 0 as before: a Continue gives them again."));
	uint32 Bit(int32 Slot) { return Slot >= 0 && Slot < Slots ? 1u << uint32(Slot) : 0u; }

	// TENSION-20261127 slice 2: a night happening the hive's catalog has out on the land or the road (S47HiveCore::FAct::Where), one
	// FS47Happenings can start where the player has come (PlayPromised): what a circle may promise besides a scenario's real place.
	bool LandHappening(FName Act)
	{
		if (Act.IsNone()) return false;
		const int32 I = S47Hive::Find(Act);
		const TArray<S47HiveCore::FAct>& A = S47Hive::Catalog();
		if (!A.IsValidIndex(I)) return false;
		return A[I].Source == S47HiveCore::SNight && (A[I].Where & (S47HiveCore::WLand | S47HiveCore::WRoad)) != 0 && FS47Happenings::Ids().Contains(Act.ToString());
	}
	// The promise's window: the act's time and FollowAfterS, never past the dawn of its night.
	// FELT-0212 (s47.signal.CrosstalkCross): a wedge has to be crossed before the drive out, so its promise holds WedgeHoldS longer (never
	// past the dawn: PromiseUntil caps it).
	double PromiseEnd(const FS47HiveEmission& E)
	{
		const bool bWedge = Ear.Session && (Ear.Wedged & Bit(E.Slot)) != 0 && E.Night == Ear.Night;
		return S47Tension::PromiseUntil(E.ActClock, S47Crosstalk::FollowAfterS + (bWedge ? S47Crosstalk::WedgeHoldS : 0.), S47EventsWait::DawnOf(E.StartClock));
	}

	// REVIEW5-20261125: the ear's state follows the emission, not the slot. When tonight's emissions are not the ones the slots were
	// for (a replan), each one's hold, listening and said bits move with it to its new slot, and a slot with another emission in it starts
	// afresh (no instant catch on an old hold, no Ended bit hiding a new one).
	void Rekey(FEar& E, const TArray<FS47HiveEmission>& Tonight)
	{
		bool bSame = true;
		for (const FS47HiveEmission& X : Tonight)
		{
			const int32 S = X.Slot;
			if (S < 0 || S >= Slots) continue;
			bSame &= E.bKey[S] && E.KeyAct[S] == X.ActId && E.KeyStart[S] == X.StartClock;
		}
		if (bSame) return;
		const FEar Was = E;
		uint32 FEar::* const Masks[] = { &FEar::Told, &FEar::Seen, &FEar::Reacted, &FEar::Ended, &FEar::Arrived, &FEar::ListenSaid, &FEar::Promised, &FEar::PromisePlayed, &FEar::PromiseSaid, &FEar::ArrivalSaid, &FEar::Traced, &FEar::Wedged, &FEar::OpsLogged, &FEar::Hooked2, &FEar::Wide, &FEar::OutHeard };
		for (const auto Mk : Masks) E.*Mk = 0;
		for (int32 S = 0; S < Slots; ++S) { E.Hold[S] = E.Listened[S] = E.PromiseTry[S] = E.ArriveAt[S] = E.DialAt[S] = 0; E.PromiseWhy[S].Empty(); E.bKey[S] = false; E.KeyAct[S] = NAME_None; E.KeyStart[S] = 0; }
		for (const FS47HiveEmission& X : Tonight)
		{
			const int32 S = X.Slot;
			if (S < 0 || S >= Slots) continue;
			E.bKey[S] = true; E.KeyAct[S] = X.ActId; E.KeyStart[S] = X.StartClock;
			for (int32 J = 0; J < Slots; ++J) if (Was.bKey[J] && Was.KeyAct[J] == X.ActId && Was.KeyStart[J] == X.StartClock)
			{
				E.Hold[S] = Was.Hold[J]; E.Listened[S] = Was.Listened[J]; E.PromiseTry[S] = Was.PromiseTry[J]; E.PromiseWhy[S] = Was.PromiseWhy[J]; E.ArriveAt[S] = Was.ArriveAt[J]; E.DialAt[S] = Was.DialAt[J];
				for (const auto Mk : Masks) if (Was.*Mk & Bit(J)) E.*Mk |= Bit(S);
				break;
			}
		}
	}
}

// ---------------------------------------------------------------- the pure rules

bool S47Crosstalk::On()
{
	using namespace S47CrosstalkLocal;
	return (ForceOn >= 0 ? ForceOn != 0 : CvOn.GetValueOnGameThread() != 0) && S47Hive::On();
}

// N-48 (s47.save.NightCaps): see S47Crosstalk.h
bool S47Crosstalk::NightCapsOn() { return S47CrosstalkLocal::CvNightCaps.GetValueOnAnyThread() != 0; }
int32 S47Crosstalk::NightCapsKept(bool bOn, int32 SavedSeed, int32 SavedNight, int32 SavedCount, int32 Seed, int32 Night)
{
	return bOn && SavedSeed == Seed && SavedNight == Night ? FMath::Clamp(SavedCount, 0, OutPerNight) : 0;
}
S47J::FObj S47Crosstalk::NightCapsSave()
{
	using namespace S47CrosstalkLocal;
	if (!NightCapsOn()) return S47J::FObj();
	int32 Seed = 0, Night = 0, Count = 0; TArray<FString> Acts; TArray<double> Starts;
	if (Ear.Session && Ear.Night > 0)
	{
		Seed = Ear.Seed; Night = Ear.Night; Count = Ear.OutCount;
		for (int32 S = 0; S < Slots; ++S) if ((Ear.OutHeard & Bit(S)) && Ear.bKey[S]) { Acts.Add(Ear.KeyAct[S].ToString()); Starts.Add(Ear.KeyStart[S]); }
		if (Ear.bCapBits) { Acts.Append(Ear.CapActs); Starts.Append(Ear.CapStarts); }
	}
	else if (Caps.bPending) { Seed = Caps.Seed; Night = Caps.Night; Count = Caps.Count; Acts = Caps.Acts; Starts = Caps.Starts; }
	if (Count <= 0 && Acts.IsEmpty()) return S47J::FObj();
	S47J::FObj O = S47J::New();
	S47J::Set(O, TEXT("seed"), Seed); S47J::Set(O, TEXT("night"), Night); S47J::Set(O, TEXT("outCount"), Count);
	S47J::Set(O, TEXT("acts"), Acts);
	TArray<TSharedPtr<FJsonValue>> St; for (const double D : Starts) St.Add(MakeShared<FJsonValueNumber>(D));
	O->SetArrayField(TEXT("starts"), St);
	return O;
}
void S47Crosstalk::NightCapsLoad(const S47J::FObj& O)
{
	using namespace S47CrosstalkLocal;
	Caps = FCaps();
	if (!NightCapsOn() || !O.IsValid() || !S47J::Has(O, TEXT("night"))) return; // (an older save has none: as before)
	Caps.bPending = true; Caps.Seed = S47J::Int(O, TEXT("seed")); Caps.Night = S47J::Int(O, TEXT("night")); Caps.Count = FMath::Clamp(S47J::Int(O, TEXT("outCount")), 0, OutPerNight);
	Caps.Acts = S47J::Strs(O, TEXT("acts")); Caps.Starts = S47J::Nums(O, TEXT("starts"));
	const int32 N = FMath::Min(Caps.Acts.Num(), Caps.Starts.Num()); Caps.Acts.SetNum(N); Caps.Starts.SetNum(N);
	Ear = FEar(); // (the ear of the loaded game is built afresh, from this)
}

// N-29 (s47.save.FreshEar): see S47Crosstalk.h
bool S47Crosstalk::FreshEarOn() { return S47CrosstalkLocal::CvFreshEar.GetValueOnGameThread() != 0; }
void S47Crosstalk::ForgetEar()
{
	S47CrosstalkLocal::Ear = S47CrosstalkLocal::FEar(); // no session: the next Step takes it afresh (bRebuild: the lure from the save)
}
// FELT-0212 (s47.signal.ArrivalFelt): see S47Crosstalk.h
bool S47Crosstalk::ArrivalFeltOn() { return S47CrosstalkLocal::CvArrivalFelt.GetValueOnGameThread() != 0; }
S47Crosstalk::EArrival S47Crosstalk::ArrivalDo(bool bOn, bool bIn, bool bWas, bool bCame, bool bPlayed, double SinceArrive, bool bTraced)
{
	if (!bOn) return EArrival::None;
	if (bIn && !bWas) return EArrival::Arrive;
	if (bWas && !bCame && !bPlayed && !bTraced && FMath::IsFinite(SinceArrive) && SinceArrive >= TraceAfterS) return EArrival::Trace;
	return EArrival::None;
}
FString S47Crosstalk::ArrivalToast() { return TEXT("CROSSTALK / This is where the carrier pointed."); }
FString S47Crosstalk::TraceToast() { return TEXT("CROSSTALK / Nothing came. The ground here is pressed flat: look closer."); }
bool S47Crosstalk::NoDaleLinesOn() { return S47CrosstalkLocal::CvNoDaleLines.GetValueOnGameThread() != 0; }
int32 S47Crosstalk::DaleCatchLine(bool bNoDale, int32 CaughtBefore, bool bCircled, int32 BearingsBefore, bool bKeysAsLure, int32 LuresBefore)
{
	if (bNoDale) return -1;
	return CaughtBefore == 0 ? 0 : bCircled && BearingsBefore == 0 ? 1 : bKeysAsLure && LuresBefore == 0 ? 2 : -1;
}
int32 S47Crosstalk::DaleFollowLine(bool bNoDale, bool bSaidBefore) { return bNoDale || bSaidBefore ? -1 : 3; }
bool S47Crosstalk::ArrivalQuietOn() { using namespace S47CrosstalkLocal; return ForceArrivalQuiet >= 0 ? ForceArrivalQuiet != 0 : CvArrivalQuiet.GetValueOnGameThread() != 0; }
FString S47Crosstalk::TraceRecord(const FString& Clock, bool bMarks, bool bQuiet)
{
	if (bQuiet) return bMarks ? FString() : FString::Printf(TEXT("%s. Out where the carrier pointed. Nothing came while I was there."), *Clock);
	return FString::Printf(TEXT("%s. Out where the carrier pointed. Nothing came while I was there%s"), *Clock, bMarks ? TEXT(", but something had been: the ground pressed flat, a haze low over it.") : TEXT(". It knew I had come."));
}

// HOOK-WAITS-20261203 (s47.hive.HookWaits): see S47Crosstalk.h
bool S47Crosstalk::HookWaitsOn() { using namespace S47CrosstalkLocal; return ForceHookWaits >= 0 ? ForceHookWaits != 0 : CvHookWaits.GetValueOnGameThread() != 0; }
void S47Crosstalk::SetHookWaitsForTest(int32 On) { S47CrosstalkLocal::ForceHookWaits = On < 0 ? -1 : (On != 0 ? 1 : 0); }
bool S47Crosstalk::LureCame(bool bHookWaits, bool bLure, bool bHasHook, bool bShown)
{
	if (!bLure) return bShown;
	return bHookWaits && bHasHook ? bShown : true; // (off, or no hook act: the drawing out is the act itself, as before)
}
bool S47Crosstalk::WideOnMap(const FS47Places* P, int32 Day, const FString& Target)
{
	if (!P || Target.IsEmpty()) return false;
	for (const FS47Places::FBearing& B : P->Bearings()) if (B.Why == FS47Places::NoteCrosstalk && B.Day == Day && B.Target == Target && B.Spread >= WideMinDeg - .5) return true;
	return false;
}
bool S47Crosstalk::MarksStand(bool bArmed, int32 SiteNight, const FString& SitePlace, int32 Night, const FString& Place)
{
	return bArmed && Night > 0 && SiteNight == Night && !Place.IsEmpty() && SitePlace == Place;
}
bool S47Crosstalk::WideCircle(bool bHookWaits, bool bLure, int32 Week, bool bBearing, bool bAtSaro, ES47HiveHeard Heard, bool bOpsLogged)
{
	return bHookWaits && bLure && Week >= 2 && bBearing && !bAtSaro && bOpsLogged && (Heard == ES47HiveHeard::None || Heard == ES47HiveHeard::Ignored);
}
double S47Crosstalk::WideSpread(double CaughtSpread)
{
	const double S = FMath::IsFinite(CaughtSpread) ? CaughtSpread : 0.;
	return FMath::Clamp(FMath::Max(S * 1.6, S + 10.), WideMinDeg, 40.);
}
bool S47Crosstalk::LureHoldsLights(bool bHookWaits, bool bLureLive, FName Hook, const FString& Event, const FString& LurePlace, const FString& LightPlace)
{
	return bHookWaits && bLureLive && !Hook.IsNone() && !Event.IsEmpty() && Hook.ToString() == Event && (Event == TEXT("farm_lights") || Event == TEXT("town_lights"))
		&& !LurePlace.IsEmpty() && LurePlace == LightPlace;
}
FString S47Crosstalk::NoteOut(const FString& Title)
{
	const FString T = Title.TrimStartAndEnd().IsEmpty() ? FString(TEXT("Out on the land")) : Title.TrimStartAndEnd();
	return T.ToUpper() + TEXT(", TONIGHT // Where the carrier pointed.");
}

bool S47Crosstalk::ReadsMapOn()
{
	using namespace S47CrosstalkLocal;
	return (ForceReadsMap >= 0 ? ForceReadsMap != 0 : CvReadsMap.GetValueOnGameThread() != 0) && On();
}

bool S47Crosstalk::MapDotOn()
{
	using namespace S47CrosstalkLocal;
	return (ForceMapDot >= 0 ? ForceMapDot != 0 : CvMapDot.GetValueOnGameThread() != 0) && ReadsMapOn();
}

bool S47Crosstalk::DecoysSpent(int32 Unvisited) { return MapDotOn() && Unvisited >= FS47Places::DecoyLimit; }

int32 S47Crosstalk::FirstLandEmission(const TArray<FS47HiveEmission>& E, int32 Night, TFunctionRef<bool(FName)> Land)
{
	int32 First = INDEX_NONE;
	for (int32 I = 0; I < E.Num(); ++I)
	{
		const FS47HiveEmission& X = E[I];
		if (X.Night != Night || X.bLure || X.bAtSaro || X.ActId.IsNone() || !Land(X.ActId)) continue;
		if (First == INDEX_NONE || X.ActClock < E[First].ActClock || (X.ActClock == E[First].ActClock && X.Slot < E[First].Slot)) First = I;
	}
	return First;
}

FString S47Crosstalk::PencilPlace(const TArray<const FS47EventPlace*>& Fit, const FVector2D& Mark, int32 MarkNight, int32 Night, int32 Seed, double* OutM)
{
	using namespace S47CrosstalkLocal;
	if (Night < PencilFromNight || MarkNight < PencilFromNight || MarkNight > Night || Night - MarkNight > 1) return FString();
	const int32 Week = WeekOf(Night);
	if (Week < 3) return FString();
	const FS47EventPlace* Best = nullptr; double BestD = PencilM;
	for (const FS47EventPlace* P : Fit)
	{
		if (!P) continue;
		const double D = FVector2D::Distance(FVector2D(P->X, P->Z), Mark);
		if (D <= BestD && (!Best || D < BestD || P->Id < Best->Id)) { Best = P; BestD = D; }
	}
	if (!Best) return FString();
	if (OutM) *OutM = BestD;
	return Best->Id;
}

bool S47Crosstalk::RealPlacesOn()
{
	using namespace S47CrosstalkLocal;
	return (ForceRealPlaces >= 0 ? ForceRealPlaces != 0 : CvRealPlaces.GetValueOnGameThread() != 0) && On();
}
bool S47Crosstalk::JobLeakOn()
{
	using namespace S47CrosstalkLocal;
	return (ForceJobLeak >= 0 ? ForceJobLeak != 0 : CvJobLeak.GetValueOnGameThread() != 0) && On();
}

bool S47Crosstalk::JobLeakNight(bool bOn, int32 Seed, int32 Night, int32 CaseA, int32 CaseB)
{
	using namespace S47CrosstalkLocal;
	if (!bOn || Night <= 0 || WeekOf(Night) < 2) return false;
	if (Night == 13 || Night == 16 || Night == 25) return false; // the fixed big nights are their own
	if ((CaseA > 0 && Night == CaseA) || (CaseB > 0 && Night == CaseB)) return false;
	return Unit(uint32(Seed) * 0x2545F491u ^ Mix(uint32(Night) * 0x9E3779B9u + 0x4c45414bu)) < double(JobLeakChance);
}

bool S47Crosstalk::LeakAct(int32 Night, int32 Tier, FName Id, double ActHour)
{
	if (Id.IsNone() || Tier > 2) return false;
	if (!FS47Rhythm::IsNearContact(Id)) return true;
	const double H = FMath::IsFinite(ActHour) ? FMath::Fmod(FMath::Fmod(ActHour, 24.) + 24., 24.) : 12.;
	return Night >= 5 && (H >= 22. || H < 6.);
}

bool S47Crosstalk::LeakMayPick(ES47HiveHeard Heard, double Now, double ActClock)
{
	return Heard != ES47HiveHeard::Ignored && FMath::IsFinite(Now) && FMath::IsFinite(ActClock) && Now < ActClock + FollowAfterS;
}

bool S47Crosstalk::LeakCircles(bool bEmission, double Now, double PromiseUntil)
{
	return bEmission && FMath::IsFinite(Now) && FMath::IsFinite(PromiseUntil) && Now <= PromiseUntil;
}

bool S47Crosstalk::LeakFits(double X, double Z)
{
	if (!FMath::IsFinite(X) || !FMath::IsFinite(Z) || !S47OpenLand::InRim(X, Z)) return false;
	const double D = FVector2D::Distance(FVector2D(X, Z), FVector2D(S47StrikeField::SaroX, S47StrikeField::SaroZ));
	return D >= LeakMinM && D <= LeakMaxM;
}

FString S47Crosstalk::LeakSignature(FName Act, int32 Slot) { return FString::Printf(TEXT("hive:%s:%d"), *Act.ToString(), Slot); }

bool S47Crosstalk::LeakOf(const FString& Signature, FName& OutAct, int32& OutSlot)
{
	OutAct = NAME_None; OutSlot = -1;
	if (!Signature.StartsWith(TEXT("hive:"))) return false;
	const FString Rest = Signature.Mid(5);
	int32 Cut = INDEX_NONE;
	if (!Rest.FindLastChar(TEXT(':'), Cut) || Cut <= 0) return false;
	const FString Num = Rest.Mid(Cut + 1);
	if (Num.IsEmpty() || !Num.IsNumeric()) return false;
	OutAct = FName(*Rest.Left(Cut)); OutSlot = FCString::Atoi(*Num);
	return OutSlot >= 0 && OutSlot <= S47HiveCore::MaxPlan;
}

FString S47Crosstalk::LeakPacketLine(ES47HivePattern P)
{
	return FString::Printf(TEXT("THE EXTRA TICKS ARE KEYED IN %s, ON NO CARD AND NO SCHEDULE."), *FString(PatternWords(P)).ToUpper());
}

FString S47Crosstalk::LeakRecordText(ES47HivePattern P, const FString& Title, bool bCircled)
{
	return FString::Printf(TEXT("CROSSTALK on the pulsar card. The extra pulse was keyed in %s, on no card and no schedule, and its bearing came off the main beam toward %s.%s"),
		PatternWords(P), *Title, bCircled ? TEXT(" Circled on my map.") : TEXT(""));
}

S47Crosstalk::EPlaceClass S47Crosstalk::PlaceClass(bool bRealPlaces, uint8 Source, uint8 Where, bool bFixedPlace, bool bLandHappening)
{
	using namespace S47HiveCore;
	if (!bRealPlaces || Source == SScenario || Source == SAttention || Source == SAgenda) return EPlaceClass::Old;
	if ((Where & WSaro) && !(Where & (WLand | WRoad | WTown))) return EPlaceClass::Old; // at the station itself: overhead, as before
	if (bFixedPlace) return EPlaceClass::Fixed;
	if (bLandHappening) return EPlaceClass::Land;
	return EPlaceClass::None;
}

FString S47Crosstalk::LandPlaceFor(const TArray<FS47EventPlace>& All, uint8 Where, int32 Seed, int32 Night, FName Act, const TArray<FString>& Held, uint32 NeedAll, uint32 NeedAny, uint32 NeedNot, int32 (*NightsOf)(const FString&, int32), const FPencil* Pencil)
{
	using namespace S47CrosstalkLocal;
	const bool bLand = (Where & S47HiveCore::WLand) != 0, bRoad = (Where & S47HiveCore::WRoad) != 0;
	if ((!bLand && !bRoad) || Act.IsNone()) return FString();
	ES47PlaceTrait Want = ES47PlaceTrait::None;
	if (bLand) Want |= ES47PlaceTrait::Open | ES47PlaceTrait::Far | ES47PlaceTrait::Wash | ES47PlaceTrait::Farm;
	if (bRoad) Want |= ES47PlaceTrait::Road | ES47PlaceTrait::Lot;
	const ES47PlaceTrait Never = ES47PlaceTrait::Town | ES47PlaceTrait::Saro | ES47PlaceTrait::Indoors | ES47PlaceTrait::People | ES47PlaceTrait::Array;
	TArray<const FS47EventPlace*> Fit;
	for (const FS47EventPlace& P : All)
	{
		if (!P.HasAny(Want) || P.HasAny(Never) || Held.Contains(P.Id) || !S47OpenLand::InRim(P.X, P.Z)) continue;
		const uint32 T = uint32(P.Traits);
		if ((T & NeedAll) != NeedAll || (NeedAny != 0 && (T & NeedAny) == 0) || (T & NeedNot) != 0) continue; // (the act's own Begin could not use it)
		const double D = FVector2D::Distance(FVector2D(P.X, P.Z), FVector2D(S47StrikeField::SaroX, S47StrikeField::SaroZ));
		if (D < LandMinM || D > LandMaxM) continue;
		Fit.Add(&P);
	}
	if (Fit.IsEmpty()) return FString();
	const uint32 K = Mix(uint32(Seed) * 0x9E3779B1u ^ Mix(uint32(Night) + 0x48495645u) ^ FCrc::StrCrc32(*Act.ToString()));
	// N-67 (s47.hive.ReadsMap): the player's own pencil first; the place memory and the plain draw below are as before when it says nothing
	if (Pencil && ReadsMapOn())
	{
		double M = 0.;
		const FString Pe = PencilPlace(Fit, Pencil->At, Pencil->MarkNight, Night, int32(K ^ 0x50454e43u), &M);
		if (!Pe.IsEmpty()) { Pencil->HitM = M; return Pe; }
	}
	// FELT-0212 (s47.hive.PlaceMemory): where the player has been on earlier nights, the hive lies in wait (half the draws, the seed's)
	if (NightsOf)
	{
		TArray<const FS47EventPlace*> Known;
		for (const FS47EventPlace* P : Fit) if (NightsOf(P->Id, Night) >= S47HiveCore::PlaceFromNights) Known.Add(P);
		if (!Known.IsEmpty() && Unit(K ^ 0x504c4d45u) < double(PreferRemembered)) return Known[int32(Mix(K ^ 0x4b4e4f57u) % uint32(Known.Num()))]->Id;
	}
	return Fit[int32(K % uint32(Fit.Num()))]->Id;
}

int32 S47Crosstalk::WeekOf(int32 Night)
{
	if (Night <= 0) return 0;
	const ES47AgendaPhase P = S47AlienAgenda::Phase(Night);
	return P >= ES47AgendaPhase::Gone ? 0 : int32(P) + 1;
}

double S47Crosstalk::BasePeriod(ES47HivePattern P)
{
	switch (P)
	{
	case ES47HivePattern::Sample: return 3.2;
	case ES47HivePattern::Listen: return 7.5;
	case ES47HivePattern::Retrieve: return 4.8;
	case ES47HivePattern::Lure: return 1.;
	default: return 6.;
	}
}

S47Crosstalk::FShape S47Crosstalk::Shape(const FS47HiveEmission& E, int32 Week, bool bQuick)
{
	static constexpr double HoldS[4] = { 5., 4., 3.5, 2.5 }, Spread[4] = { 0., 25., 15., 8. };
	FShape S;
	S.Week = FMath::Clamp(Week, 1, 4);
	S.bBearing = S.Week >= 2 && E.bBearing && !E.bAtSaro;
	S.bReacts = S.Week == 3;
	S.bStrong = S.Week >= 4;
	S.Level = FMath::IsFinite(E.Strength) ? FMath::Clamp(E.Strength, .05f, 1.f) : .05f;
	S.HoldS = HoldS[S.Week - 1];
	S.SpreadDeg = S.bBearing ? Spread[S.Week - 1] : 0.;
	S.Period = BasePeriod(E.Pattern) * (bQuick ? .5 : 1.);
	if (bQuick) S.Level = FMath::Min(1.f, S.Level * 1.3f);
	return S;
}

double S47Crosstalk::CarrierMhz(const FS47Profile& Card, int32 Night, int32 Slot, double ShiftKHz)
{
	using namespace S47CrosstalkLocal;
	const double F = FMath::IsFinite(Card.F) ? Card.F : 1420.405;
	const double Neighbour = S47SignalInstrument::NeighbourMhz(Card);
	const double H = Unit(uint32(Night) * 977u + uint32(Slot) * 131u + uint32(FMath::RoundToInt(F * 1000.)));
	const double Off = FMath::Max(Card.Bw[0], Card.Bw[1]) / 2000. + FMath::Max(0., Card.FTol) + .009 + .010 * H + FMath::Max(0., ShiftKHz) / 1000.;
	double Side = Neighbour >= F ? -1. : 1.;
	if (F + Side * Off < S47Signal::FMin + .005 || F + Side * Off > S47Signal::FMax - .005) Side = -Side;
	double At = FMath::Clamp(F + Side * Off, S47Signal::FMin + .005, S47Signal::FMax - .005);
	// never on the neighbour's own key
	if (FMath::Abs(At - Neighbour) < .006) At = FMath::Clamp(At + (At >= F ? .008 : -.008), S47Signal::FMin + .005, S47Signal::FMax - .005);
	return At;
}

void S47Crosstalk::Marks(ES47HivePattern P, double Period, float Level, double From, double To, TFunctionRef<void(const S47SignalBasis::FSound&)> Out)
{
	if (!FMath::IsFinite(From) || !FMath::IsFinite(To) || !FMath::IsFinite(Period) || Period < .2 || !(To > From) || To < 0. || To - From > 3600.) return;
	const float Gain = .022f * FMath::Clamp(FMath::IsFinite(Level) ? Level : 0.f, 0.f, 1.f);
	const int64 First = int64(FMath::FloorToDouble(FMath::Max(0., From) / Period)), Last = int64(FMath::FloorToDouble(To / Period));
	for (int64 G = First; G <= Last; ++G)
		S47CrosstalkLocal::Notes(P, Period, [&](double Off, double Len, float Hz)
		{
			const double At = double(G) * Period + Off;
			if (At > From && At <= To) Out(S47SignalBasis::FSound{ At, Hz, float(Len), Gain, TEXT("sine") });
		});
}

bool S47Crosstalk::Keyed(ES47HivePattern P, double Period, double T)
{
	if (!FMath::IsFinite(T) || !FMath::IsFinite(Period) || Period < .2 || T < 0.) return false;
	bool bDown = false;
	const int64 G0 = int64(FMath::FloorToDouble(T / Period));
	for (int64 G = FMath::Max<int64>(0, G0 - 1); G <= G0 && !bDown; ++G)
		S47CrosstalkLocal::Notes(P, Period, [&](double Off, double Len, float) { const double At = double(G) * Period + Off; bDown |= At <= T && T < At + Len; });
	return bDown;
}

double S47Crosstalk::Closeness(double DialMhz, double CarrierAt)
{
	if (!FMath::IsFinite(DialMhz) || !FMath::IsFinite(CarrierAt)) return 0.;
	return FMath::Exp(-FMath::Square((DialMhz - CarrierAt) * 1000. / NearKHz));
}
bool S47Crosstalk::OnIt(double DialMhz, double CarrierAt)
{
	return FMath::IsFinite(DialMhz) && FMath::IsFinite(CarrierAt) && FMath::Abs(DialMhz - CarrierAt) * 1000. <= CatchKHz;
}

const TCHAR* S47Crosstalk::PatternWords(ES47HivePattern P)
{
	switch (P)
	{
	case ES47HivePattern::Sample: return TEXT("short pairs");
	case ES47HivePattern::Listen: return TEXT("one long tone and then nothing, as if it were listening");
	case ES47HivePattern::Retrieve: return TEXT("quick falling runs of five");
	case ES47HivePattern::Lure: return TEXT("a clean beat once a second");
	default: return TEXT("slow rising tones, three at a time");
	}
}

FString S47Crosstalk::ClockWords(double Clock)
{
	const int32 S = FMath::IsFinite(Clock) ? int32(FMath::Fmod(FMath::Max(0., Clock), 86400.)) : 0;
	return FString::Printf(TEXT("%02d:%02d"), S / 3600, (S / 60) % 60);
}

namespace S47CrosstalkLocal
{
	// a bearing as the station writes it (never a 47, as the slips' own words step past it)
	int32 Whole(double Deg) { int32 W = FMath::RoundToInt(FMath::Fmod(FMath::Fmod(Deg, 360.) + 360., 360.)) % 360; if (W % 100 == 47) W = (W + 1) % 360; return W; }
	const TCHAR* LevelWords(float L) { return L < .3f ? TEXT("faint, barely over the noise") : L < .55f ? TEXT("fair") : L < .8f ? TEXT("strong") : TEXT("very strong, well over the noise"); }
}

FString S47Crosstalk::OnAirToast(const FShape& S, double CarrierAt)
{
	// (no card on the receiver: its carrier stands past a card's window, so there is nothing to read it against yet)
	if (!(CarrierAt > 0.)) return S.Week >= 2 ? TEXT("RECEIVER / A carrier that is on no card is on the air. CROSSTALK. Bring a card up on TUNE and look past its window.")
		: TEXT("RECEIVER / A faint carrier that is on no card is on the air. CROSSTALK, no bearing. Bring a card up on TUNE and look past its window.");
	if (S.bStrong) return FString::Printf(TEXT("RECEIVER / A strong carrier on no card, near %.3f MHz, keying the monitor by itself. CROSSTALK. Tune onto it to log it and take its bearing."), CarrierAt);
	if (S.Week >= 2) return FString::Printf(TEXT("RECEIVER / A carrier that is on no card, near %.3f MHz. CROSSTALK. Tune onto it to log it and take its bearing."), CarrierAt);
	return FString::Printf(TEXT("RECEIVER / A faint carrier that is on no card, near %.3f MHz. CROSSTALK, no bearing. Tune onto it to log it."), CarrierAt);
}

FString S47Crosstalk::RecordText(const FS47HiveEmission& E, const FShape& S, double CaughtAt, double CarrierAt)
{
	using namespace S47CrosstalkLocal;
	const FString Bearing = S.bBearing ? FString::Printf(TEXT("Bearing %03d from SARO, give or take %.0f."), Whole(E.BearingDeg), S.SpreadDeg)
		: E.bAtSaro && S.Week >= 2 ? FString(TEXT("No bearing: it comes from straight overhead."))
		: E.bNoPlace && S.Week >= 2 ? FString(TEXT("No bearing: it swings all round the dial as I listen, as if it came from no one place.")) // HIVE-PLACES-20261201
		: FString(TEXT("No bearing: too faint to take one."));
	FString Returned; // LURE-DEBT-20261204 (s47.hive.LureDebt): the debt's lure says it came back, nearer (or overhead)
	S47HiveAuthor::DebtToldFor(E, nullptr, &Returned); // (the emission's own stamp: the same whenever the record is written)
	return FString::Printf(TEXT("CROSSTALK, %s MST. An unscheduled carrier at %.3f MHz, on no card and no schedule, keyed in %s. Level %s. %s%s%s On the monitor reel."),
		*ClockWords(CaughtAt), CarrierAt, PatternWords(E.Pattern), LevelWords(S.Level), *Bearing, S47HiveAuthor::KeysAsLure(E) ? TEXT(" Too regular for anything natural.") : TEXT(""), *Returned); // (HIVE-AUTHOR: a masked lure no longer says so)
}

FString S47Crosstalk::CaughtToast(const FShape& S, double BearingDeg, bool bCircled)
{
	using namespace S47CrosstalkLocal;
	if (!S.bBearing) return TEXT("CROSSTALK / On the monitor reel. No bearing.");
	return bCircled ? FString::Printf(TEXT("CROSSTALK / On the monitor reel. Bearing %03d, circled on your map."), Whole(BearingDeg))
		: FString::Printf(TEXT("CROSSTALK / On the monitor reel. Bearing %03d, in your notebook."), Whole(BearingDeg));
}

FString S47Crosstalk::NowRow(const FString& Where) { return NowRowWith(Where, QuietToastsOn()); }
FString S47Crosstalk::NowRowWith(const FString& Where, bool bQuiet)
{
	if (bQuiet) return FString::Printf(TEXT("CROSSTALK / An unscheduled carrier gave a bearing. Circled on your map, %s."), *Where); // HORROR-CRIT3-20261203
	return FString::Printf(TEXT("CROSSTALK / An unscheduled carrier gave a bearing. Circled on your map, %s. Drive out and look."), *Where);
}
bool S47Crosstalk::QuietToastsOn() { return S47CrosstalkLocal::CvQuietToasts.GetValueOnAnyThread() != 0; }
bool S47Crosstalk::SayOnce(FS47Attention* A, const TCHAR* Key)
{
	if (!QuietToastsOn()) return true;
	return A && Key && A->FeltSayOnce(FString(TEXT("quiet:")) + Key);
}
void S47Crosstalk::NoteMarkDrawn() { S47CrosstalkLocal::MarkDrawnAt = FPlatformTime::Seconds(); }
bool S47Crosstalk::MarkDrawnNow() { return FPlatformTime::Seconds() - S47CrosstalkLocal::MarkDrawnAt <= MarkDrawnSlack; }

// ---------------------------------------------------------------- FELT-0212: crossing bearings (s47.signal.CrosstalkCross)

bool S47Crosstalk::CrossOn()
{
	using namespace S47CrosstalkLocal;
	return (ForceCross >= 0 ? ForceCross != 0 : CvCross.GetValueOnGameThread() != 0) && On();
}

bool S47Crosstalk::WedgeNow(bool bOn, int32 Week, int32 BearingsBefore) { return bOn && Week >= 2 && BearingsBefore >= 1; }

FString S47Crosstalk::WedgeToast(double BearingDeg, double Spread)
{
	using namespace S47CrosstalkLocal;
	return FString::Printf(TEXT("CROSSTALK / On the monitor reel. Bearing %03d from SARO, give or take %.0f: a line on your map, no circle yet. One more bearing from somewhere else crosses it: the truck's direction finder while it still keys, or EXT-05's telex within the hour."), Whole(BearingDeg), Spread);
}

FString S47Crosstalk::WedgeRow(bool bCrossed)
{
	return bCrossed ? FString(TEXT("CROSSTALK / The carrier's line is crossed. The circle is where they meet."))
		: FString(TEXT("CROSSTALK / A carrier's line from SARO on your map, no circle. Cross it: drive out with the direction finder while it keys, or tear off EXT-05's telex when it comes."));
}

FString S47Crosstalk::CrossRow(const FString& Where) { return CrossRowWith(Where, QuietToastsOn()); }
FString S47Crosstalk::CrossRowWith(const FString& Where, bool bQuiet)
{
	if (bQuiet) return FString::Printf(TEXT("CROSSTALK / Two bearings cross. Circled on your map, %s."), *Where); // HORROR-CRIT3-20261203
	return FString::Printf(TEXT("CROSSTALK / Two bearings cross. Circled on your map, %s. Drive out and look."), *Where);
}

FString S47Crosstalk::CrossToast(bool bTruck)
{
	return bTruck ? FString(TEXT("Two bearings cross. Pencilled. The truck's line meets the carrier's from SARO: a small circle where they meet."))
		: FString(TEXT("Two bearings cross. Pencilled. EXT-05's line comes in off the edge of the sheet and meets the carrier's from SARO: a small circle where they meet."));
}

FString S47Crosstalk::TruckToast(double Metres, const TCHAR* Way, bool bCrossed)
{
	const TCHAR* How = Metres < 800 ? TEXT("loud, close") : Metres < 2000 ? TEXT("clear") : TEXT("faint, a long way off");
	return FString::Printf(TEXT("The direction finder nulls on the carrier you caught at SARO, %s: it points %s.%s"), How, Way ? Way : TEXT("?"),
		bCrossed ? TEXT(" Pencilled in from here, and it crosses the line from SARO.") : TEXT(" Pencilled in from here."));
}

FString S47Crosstalk::SafeClock(double Clock)
{
	FString W = ClockWords(Clock);
	for (int32 Step = 0; Step < 3 && W.Contains(TEXT("47")); ++Step) { Clock += 60.; W = ClockWords(Clock); }
	return W;
}

FString S47Crosstalk::Ext05Page(double CaughtClock, double Az, const FString& FromSide)
{
	using namespace S47CrosstalkLocal;
	return FString::Printf(TEXT("EXT-05 TO SARO. THE UNSCHEDULED CARRIER YOU LOGGED AT ABOUT %s WAS ON OUR MONITOR TOO. OUR BEARING ON IT %03d, TAKEN FROM WELL OFF YOUR SHEET TO THE %s. IT IS PENCILLED IN FROM THE EDGE OF YOUR MAP. WHERE IT CROSSES YOUR OWN LINE IS WHERE TO LOOK. ENDS."),
		*SafeClock(CaughtClock), Whole(Az), *FromSide.ToUpper());
}

bool S47Crosstalk::TruckCarrier(const FS47FreeformSession& F, double Hx, double Hz, FString& OutTarget, double& OutAz, double& OutMetres, ES47HivePattern& OutPattern)
{
	OutTarget.Empty(); OutAz = OutMetres = 0; OutPattern = ES47HivePattern::Survey;
	if (!CrossOn() || !F.Places || !FMath::IsFinite(Hx) || !FMath::IsFinite(Hz)) return false;
	if (S47Cryptid::Quiet()) return false; // CRYPTID-QUIET-20261203: near a cryptid the band is clean and empty: no carrier for the truck's finder
	const double Now = F.Clock();
	double Best = TruckReachM;
	for (const FS47HiveEmission& E : S47Hive::TonightEmissions())
	{
		if ((E.Heard != ES47HiveHeard::Caught && E.Heard != ES47HiveHeard::Followed) || !E.bBearing || E.bAtSaro) continue;
		// once caught, its carrier keys on faintly from when it came on the air until its promise lets go (its act due, a wedge's hold)
		if (Now < E.StartClock || Now > FMath::Max(FMath::Max(E.EndClock, E.ActClock), S47CrosstalkLocal::PromiseEnd(E))) continue;
		FVector2D To; FString Target;
		if (!F.CrosstalkTarget(E, To, Target)) continue;
		const FS47Places::FBearing* W = F.Places->LiveWedge(Target, Now);
		if (!W || (W->XState & FS47Places::XCrossed)) continue;
		const double D = FVector2D::Distance(FVector2D(Hx, Hz), To);
		if (D >= Best || D < 30.) continue;
		Best = D; OutTarget = Target; OutAz = FS47Places::AzimuthOf(Hx, Hz, To.X, To.Y); OutMetres = D; OutPattern = E.Pattern;
	}
	return !OutTarget.IsEmpty();
}

void S47Crosstalk::CrossFelt(US47Main* M, const FString& Where, int32 WedgeDay, int32 Day, bool bTruck)
{
	if (!M) return;
	if (M->Audio)
	{
		// the map's paper, and two strokes of the pencil
		FS47Sound Paper; Paper.Gain = .6f; M->Audio->Sfx(TEXT("paper1"), Paper);
		FS47Sound A; A.Gain = .4f; A.Rate = 1.25f; A.When = .22f; M->Audio->Sfx(TEXT("click"), A);
		FS47Sound B; B.Gain = .35f; B.Rate = 1.4f; B.When = .42f; M->Audio->Sfx(TEXT("click"), B);
	}
	S47Rumble::Pulse(M, .45f, .18f, S47Rumble::Tick);
	S47Felt::Shake(M, .12);
	if (M->UI) M->UI->Toast(CrossToast(bTruck), 7);
	if (M->Freeform)
	{
		const FString Key = FString::Printf(TEXT("crosstalk-crossed-d%d-d%d"), WedgeDay, Day);
		if (!M->Freeform->HasFinding(Key))
			M->Freeform->RecordEvidence(Key, FString::Printf(TEXT("%s. Two bearings on the carrier cross: the line from SARO of day %d and %s. Circled on the map, %s."),
				*S47Script::PlayerClock(M->Freeform->Clock()), WedgeDay, bTruck ? TEXT("the truck's null") : TEXT("EXT-05's by telex"), *Where));
	}
	UE_LOG(LogTemp, Display, TEXT("S47: crosstalk felt: two bearings cross (%s), circled %s"), bTruck ? TEXT("the truck") : TEXT("EXT-05"), *Where);
}

void S47Crosstalk::StepExt05(FS47FreeformSession& F)
{
	if (!CrossOn() || !F.Places) return;
	const double Now = F.Clock();
	for (const FS47Places::FBearing& W : F.Places->WedgesForTelex(Now, F.Seed()))
	{
		double Fx = 0, Fz = 0, Az = 0;
		if (!FS47Places::Ext05Line(F.Seed(), W, Fx, Fz, Az)) { F.Places->MarkTelexed(W.Target, W.Day); continue; }
		const FString DocId = FString::Printf(TEXT("telex-ext05-d%d-%s"), W.Day, *W.Target);
		// the side of the sheet it comes in from, as the station says it
		const FString Side = FS47Places::CompassWord(FS47Places::AzimuthOf(W.ToX, W.ToZ, Fx, Fz));
		if (F.QueueTelex(DocId, TEXT("EXT-05 / bearing"), FString::Printf(TEXT("EXT-05, DAY %d"), F.Day()), Ext05Page(W.Clock, Az, Side)) || F.OnTelex(DocId) || F.InTelexTray(DocId))
		{
			F.Places->MarkTelexed(W.Target, W.Day);
			UE_LOG(LogTemp, Display, TEXT("S47: crosstalk: EXT-05's telex for the day %d wedge toward %s is on the machine"), W.Day, *W.Target);
		}
		return; // (one a step)
	}
}

bool S47Crosstalk::Ext05Torn(FS47FreeformSession& F, US47Main* M, const FString& DocId)
{
	if (!DocId.StartsWith(TEXT("telex-ext05-d")) || !F.Places) return false;
	const FString Rest = DocId.Mid(13);
	int32 Cut = INDEX_NONE;
	if (!Rest.FindChar(TEXT('-'), Cut) || Cut <= 0) return false;
	const int32 Day = FCString::Atoi(*Rest.Left(Cut));
	const FString Target = Rest.Mid(Cut + 1);
	const double Now = F.Clock();
	const FS47Places::FBearing* Found = nullptr;
	for (const FS47Places::FBearing& B : F.Places->Bearings()) if (B.Why == FS47Places::NoteXWedge && B.Day == Day && B.Target == Target) Found = &B;
	if (!Found) return false;
	const FS47Places::FBearing W = *Found;
	double Fx = 0, Fz = 0, Az = 0;
	if (!FS47Places::Ext05Line(F.Seed(), W, Fx, Fz, Az)) return false;
	FVector2D At; int32 WDay = 0;
	const FS47Places::EXLine R = F.Places->CrosstalkLine(Target, Fx, Fz, Az, Now, F.Day(), false, &At, &WDay);
	if (R == FS47Places::EXLine::Crossed)
	{
		const FS47Places::FBearing* C = nullptr;
		for (const FS47Places::FBearing& B : F.Places->Bearings()) if (B.Why == FS47Places::NoteXCross && B.Target == Target) C = &B;
		CrossFelt(M, C ? FS47Places::SlipWhere(*C) : FString(TEXT("where the lines meet")), WDay, F.Day(), false);
	}
	else if (R == FS47Places::EXLine::Line && M && M->UI) M->UI->Toast(TEXT("EXT-05's bearing is pencilled in from the edge of your map. The line from SARO has gone cold: it crosses nothing now."), 6);
	return R != FS47Places::EXLine::None;
}

// ---------------------------------------------------------------- FELT-0212: the echo of what the hive learned (s47.hive.LearnEcho)

FString S47Crosstalk::EchoText(const FString& Word)
{
	if (Word == TEXT("photographed")) return TEXT("CROSSTALK / Under the hiss on the monitor: a dry click, then a thin whine rising, again and again. The sound your camera's flash makes charging.");
	if (Word == TEXT("answered")) return TEXT("CROSSTALK / The carrier keys long, short, short, long. The pattern you flashed at the lights out there, back to you.");
	if (Word == TEXT("came_closer") || Word == TEXT("went_in")) return TEXT("CROSSTALK / A slow knock on the monitor, a pause, a knock. The pace you walked up to it at, and stopped.");
	if (Word == TEXT("watched")) return TEXT("CROSSTALK / The carrier holds steady a long while, then drops all at once. About as long as you stood and looked.");
	if (Word == TEXT("called_dale")) return TEXT("CROSSTALK / Two clicks of squelch on the monitor, the way you key the walkie before you talk.");
	return TEXT("CROSSTALK / The carrier dips each time the control room lights flicker, as if it were keeping time with the switch.");
}

bool S47Crosstalk::EchoNow(bool bQuiet, bool bInStation, bool bAtReceiver, bool bCarrierOnAir, double QuietFor)
{
	if (!bQuiet) return bInStation;
	return bAtReceiver && !bCarrierOnAir && FMath::IsFinite(QuietFor) && QuietFor >= S47Hive::EchoQuietS;
}
FString S47Crosstalk::EchoRecord(const FString& Word, const FString& Clock, bool bQuiet)
{
	if (bQuiet) return FString::Printf(TEXT("%s. On the monitor, a carrier on no card."), *Clock);
	return FString::Printf(TEXT("%s. %s"), *Clock, *EchoText(Word).Replace(TEXT("CROSSTALK / "), TEXT("On the monitor, a carrier on no card. ")));
}

void S47Crosstalk::EchoSound(US47Main* M, const FString& Word)
{
	if (!M || !M->Audio) return;
	if (Word == TEXT("photographed"))
	{
		for (int32 I = 0; I < 3; ++I)
		{
			FS47Sound Click; Click.Gain = .3f; Click.Rate = .8f; Click.When = 1.4f * float(I); M->Audio->Sfx(TEXT("click"), Click);
			for (int32 K = 0; K < 6; ++K) M->Audio->Beep(1800.f + 450.f * float(K), .12f, .025f, 1.4f * float(I) + .15f + .13f * float(K));
		}
	}
	else if (Word == TEXT("answered")) { const float L[] = { .5f, .16f, .16f, .5f }; float T = 0; for (const float Len : L) { M->Audio->Beep(740.f, Len, .07f, T); T += Len + .18f; } }
	else if (Word == TEXT("came_closer") || Word == TEXT("went_in")) { for (int32 I = 0; I < 4; ++I) M->Audio->Beep(90.f, .09f, .12f, (I < 2 ? .9f : 1.6f) * float(I)); }
	else if (Word == TEXT("watched")) M->Audio->Beep(620.f, 2.6f, .05f, 0.f);
	else if (Word == TEXT("called_dale")) { FS47Sound Sq; Sq.Gain = .35f; M->Audio->Sfx(M->Audio->Or(TEXT("radio_crackle_short"), TEXT("click")), Sq); FS47Sound Sq2 = Sq; Sq2.When = .35f; M->Audio->Sfx(M->Audio->Or(TEXT("radio_crackle_short"), TEXT("click")), Sq2); }
	else { for (int32 I = 0; I < 3; ++I) M->Audio->Beep(540.f, .25f, .05f, .7f * float(I)); }
}

FString S47Crosstalk::RecordId(int32 Night, int32 Slot) { return FString::Printf(TEXT("crosstalk_d%d_s%d"), Night, Slot); }

int32 S47Crosstalk::NightOfRecord(const FString& Id)
{
	if (!Id.StartsWith(TEXT("crosstalk_d"))) return 0;
	const FString Rest = Id.Mid(11);
	int32 Cut = INDEX_NONE;
	if (!Rest.FindChar(TEXT('_'), Cut) || Cut <= 0) return 0;
	const int32 N = FCString::Atoi(*Rest.Left(Cut));
	return N > 0 ? N : 0;
}

int32 S47Crosstalk::MarksFor(int32 Before) { return Before >= 0 && Before < CapMarks ? 1 : 0; }

FVector2D S47Crosstalk::PointAt(double BearingDeg, double DistanceM)
{
	const double B = FMath::DegreesToRadians(FMath::IsFinite(BearingDeg) ? BearingDeg : 0.);
	const double D = FMath::Clamp(FMath::IsFinite(DistanceM) ? DistanceM : 0., 150., 6000.);
	const double X = S47StrikeField::SaroX + FMath::Sin(B) * D, Z = S47StrikeField::SaroZ - FMath::Cos(B) * D;
	return FVector2D(FMath::Clamp(X, S47OpenLand::RimX0 + 80., S47OpenLand::RimX1 - 80.), FMath::Clamp(Z, S47OpenLand::RimZ0 + 80., S47OpenLand::RimZ1 - 80.));
}

void S47Crosstalk::SetLive(const FLive& L) { S47CrosstalkLocal::LiveRec = L; S47CrosstalkLocal::LiveRec.Frame = GFrameCounter; }
bool S47Crosstalk::ForceAirForTest(const FS47HiveEmission& E)
{
	FString TuneShotsDir;
	if (!FParse::Value(FCommandLine::Get(), TEXT("S47TuneShots="), TuneShotsDir) || E.Night <= 0 || E.Slot < 0 || E.Slot >= S47CrosstalkLocal::Slots || !(E.EndClock > E.StartClock)) return false;
	S47CrosstalkLocal::AirForced.Reset();
	S47CrosstalkLocal::AirForced.Add(E);
	S47CrosstalkLocal::bAirForced = true;
	return true;
}
void S47Crosstalk::ClearAirForTest() { S47CrosstalkLocal::bAirForced = false; S47CrosstalkLocal::AirForced.Reset(); }
bool S47Crosstalk::AirForcedForTest() { return S47CrosstalkLocal::bAirForced; }
bool S47Crosstalk::LiveNow(FLive& Out)
{
	const FLive& L = S47CrosstalkLocal::LiveRec;
	if (!L.bSet || L.Frame + 2 < GFrameCounter) return false;
	Out = L;
	return true;
}

const TCHAR* S47Crosstalk::DaleLine(int32 Which)
{
	// VOICE LATER (CROSSTALK-20261125): four new lines, text until the dale bank has their takes (build_manifest.py, session.py)
	switch (Which)
	{
	case 0: return TEXT("DALE: A carrier on no card, and you logged it. Good. Write the time down. The time is the whole point.");
	case 1: return TEXT("DALE: Now it has a bearing. It is on your map. Drive out or do not, but do not tell me you did not see it.");
	case 2: return TEXT("DALE: That one is too clean. Like somebody keying a set on purpose. If you go, take the lamp.");
	default: return TEXT("DALE: So the carrier pointed at something. Tell me what you saw. Not what you think it was.");
	}
}

// ---------------------------------------------------------------- OUT-AIRS-20261204 (N-07, S47Crosstalk.h)

bool S47Crosstalk::OutAirsOn()
{
	using namespace S47CrosstalkLocal;
	return (ForceOutAirs >= 0 ? ForceOutAirs != 0 : CvOutAirs.GetValueOnGameThread() != 0) && On();
}
void S47Crosstalk::SetOutAirsForTest(int32 InOn) { S47CrosstalkLocal::ForceOutAirs = InOn < 0 ? -1 : InOn != 0 ? 1 : 0; }

S47Crosstalk::EOutVia S47Crosstalk::OutVia(bool bOn, int32 Week, bool bAir, bool bOut, bool bDriving, bool bWalkie, bool bHeld, bool bDone, int32 HeardTonight)
{
	if (!bOn || Week < 2 || !bAir || !bOut || bDone || HeardTonight >= OutPerNight || (!bDriving && !bWalkie)) return EOutVia::None;
	if (bHeld) return EOutVia::Wait;
	return bDriving ? EOutVia::Truck : EOutVia::Walkie;
}

double S47Crosstalk::NoseGain(double NoseAz, double SourceAz)
{
	if (!FMath::IsFinite(NoseAz) || !FMath::IsFinite(SourceAz)) return .5;
	const double K = .5 * (1. + FMath::Cos(FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(NoseAz, SourceAz))));
	return .3 + .7 * K * K;
}
double S47Crosstalk::OutSecs(double Gain)
{
	const double K = FMath::IsFinite(Gain) ? FMath::Clamp((Gain - .3) / .7, 0., 1.) : 0.;
	return FMath::Lerp(OutMinS, OutMaxS, K);
}
FString S47Crosstalk::OutOpsLine(bool bTruckLine) { return bTruckLine ? TEXT("BURST HEARD OFF SITE. BEARING TAKEN FROM THE TRUCK.") : TEXT("BURST HEARD OFF SITE. BEARING NOT TAKEN."); }

void S47Crosstalk::OutBeats(int32 Night, double Secs, TFunctionRef<void(double, float, double, bool)> Out)
{
	// the night's stage of the mark (week one, forced: the three), a beat every BeatS, the motif again every 1.7 s, after a short lead
	constexpr double Lead = .3, Cycle = 1.7;
	S47HiveMark::FMark Mk; Mk.Stage = S47HiveMark::StageFor(FMath::Max(1, Night)); Mk.bShow = true; Mk.Strength = 1.f;
	const double To = FMath::Clamp(Secs, OutMinS, OutMaxS) - Lead - .35;
	S47HiveMark::BeatsInP(Mk, S47HiveMark::BeatS, Cycle, -1e-3, To, true, [&Out](double At, float Cents, double Len, bool bFourth) { Out(At + Lead, Cents, Len, bFourth); });
}

bool S47Crosstalk::OutAir(US47Main* M, FS47FreeformSession& F, const FS47HiveEmission& E, bool bForced, FString& OutWhy)
{
	OutWhy.Empty();
	if (!M || !M->Audio) { OutWhy = TEXT("no audio"); return false; }
	const double Now = F.Clock();
	const int32 Night = FS47FreeformSession::NightOf(Now);
	FS47DriveController* D = M->World && M->World->bDriving ? M->World->CabDrive() : nullptr;
	const bool bDriving = D != nullptr;
	const bool bWalkie = M->FieldRadio.IsValid() && M->FieldRadio->Owned() && !M->FieldRadio->LeftOut();
	if (!bDriving && !bWalkie) { OutWhy = TEXT("not in the truck and no walkie carried"); return false; }
	// where it is from the player (road-local), and where the truck's nose points
	FVector2D Player = FVector2D::ZeroVector, To = FVector2D::ZeroVector; FString Target;
	const bool bPlayer = F.EventPlaces && F.EventPlaces->PlayerRoad(Player);
	const bool bTo = F.CrosstalkTarget(E, To, Target) && bPlayer && FVector2D::Distance(Player, To) > 30.;
	const double SrcAz = bTo ? FS47Places::AzimuthOf(Player.X, Player.Y, To.X, To.Y) : -1.;
	double NoseAz = -1., Gain = bDriving ? .5 : .6;
	if (bDriving && bTo && M->Web)
	{
		const FVector Ahead(-FMath::Sin(D->Heading), 0., -FMath::Cos(D->Heading)); // (0 faces north, -Z)
		double Ax = 0, Az = 0, Bx = 0, Bz = 0;
		const FString Area = M->Web->Area();
		if (S47OpenLand::RoadOf(Area, D->Pos.X, D->Pos.Z, Ax, Az) && S47OpenLand::RoadOf(Area, D->Pos.X + Ahead.X * 20., D->Pos.Z + Ahead.Z * 20., Bx, Bz))
		{
			NoseAz = FS47Places::AzimuthOf(Ax, Az, Bx, Bz);
			Gain = NoseGain(NoseAz, SrcAz);
		}
	}
	const double Secs = bDriving ? OutSecs(Gain) : .5 * (OutMinS + OutMaxS);
	// the set: the truck's radio wakes by itself and takes a carrier; the walkie's squelch breaks open and it comes up into view
	if (bDriving)
	{
		S47M1::WakeCarRadio(M, Secs + 1.5);
		if (M->CarRadio.IsValid()) M->CarRadio->Carrier(Secs);
		S47Rumble::Pulse(M, float(.15 + .2 * Gain), .15f, S47Rumble::Tick);
	}
	else M->FieldRadio->OpenBurst(Secs);
	// the motif under an open carrier, no voice. In the truck through the cab's speaker: a radio just woken builds it on its next step,
	// so the tones wait for it a few tries (OutToneWait apart), then go to the effects bus rather than not at all
	int32 Beats = 0;
	if (S47HiveMark::On()) OutBeats(Night, Secs, [&Beats](double, float, double, bool) { ++Beats; });
	else Marks(E.Pattern, BasePeriod(E.Pattern), 1.f, 1e-3, Secs - .4, [&Beats](const S47SignalBasis::FSound&) { ++Beats; });
	S47CrosstalkLocal::OutTones(M->Audio.Get(), Night, Secs, Gain, bDriving, S47HiveMark::On(), E.Pattern, bDriving ? 6 : 0);
	// the truck's direction finder: a line toward it from here on the map (a loop's null is a few degrees wide; without the bought
	// finder the set's own ferrite is cruder)
	bool bLine = false; double LineAz = SrcAz;
	if (bDriving && bTo && F.Places)
	{
		const double Noise = F.HasKit(TEXT("rdf")) ? 3. : 8.;
		LineAz = FMath::Fmod(SrcAz + FMath::FRandRange(-Noise, Noise) + 360., 360.);
		F.Places->AddCarFix(Player.X, Player.Y, LineAz, Target, Now, F.Day());
		for (const FS47Places::FBearing& Bg : F.Places->Bearings()) bLine |= Bg.bCar && Bg.Target == Target.Left(64) && Bg.Clock == FMath::Max(0., Now);
	}
	// SARO's log: it went by while nobody was at the receiver (its bearing the truck's, when the truck pencilled one)
	if (M->Story) M->Story->ConsoleLog(OutOpsLine(bLine), FMath::Fmod(FMath::Max(0., Now), 86400.));
	// said once in a save, then the sound and the pencil line alone (HORROR-CRIT3-20261203: no quest voice)
	if (M->UI && SayOnce(F.Attention.Get(), TEXT("crosstalk_out")))
		M->UI->Toast(bDriving ? FString(TEXT("Something keys across the radio between stations, and is gone.")) + (bLine ? TEXT(" Its line is pencilled in from here on your map.") : TEXT(""))
			: FString(TEXT("Something keys across the walkie, on no channel, and is gone.")), 6);
	UE_LOG(LogTemp, Display, TEXT("S47: crosstalk out: %s, bearing %s %s (nose %s, gain %.2f, %.1f s, %d beats, night %d slot %d%s)"),
		bDriving ? TEXT("truck radio") : TEXT("walkie"), bTo ? *FString::Printf(TEXT("%03.0f"), bLine ? LineAz : SrcAz) : TEXT("none"), bLine ? TEXT("wedge") : TEXT("no wedge"),
		NoseAz >= 0 ? *FString::Printf(TEXT("%03.0f"), NoseAz) : TEXT("-"), Gain, Secs, Beats, Night, E.Slot, bForced ? TEXT(", forced") : TEXT(""));
	return true;
}

FString S47Crosstalk::ForceOutAir(US47Main* M)
{
	using namespace S47CrosstalkLocal;
	if (!M || !M->Freeform) return TEXT("refused: not in Freeform");
	if (ForceOutAirs >= 0 ? ForceOutAirs == 0 : CvOutAirs.GetValueOnGameThread() == 0) return TEXT("refused: s47.signal.OutAirs is 0");
	FS47FreeformSession& F = *M->Freeform;
	FS47HiveEmission E; bool bFound = false;
	for (const FS47HiveEmission& X : S47Hive::TonightEmissions()) if (X.bBearing && !X.bAtSaro) { E = X; bFound = true; break; }
	if (!bFound)
	{
		// a made one, toward a seeded bearing 1.8 km from SARO (the hive is off, or nothing with a bearing tonight)
		const int32 Night = FS47FreeformSession::NightOf(F.Clock());
		E.Night = Night; E.Slot = 0; E.Pattern = ES47HivePattern::Lure; E.bLure = true; E.Strength = .6f;
		E.bBearing = true; E.BearingDeg = FMath::Fmod(30. + 300. * Unit(uint32(F.Seed()) ^ uint32(Night) * 2654435761u ^ 0x4f555441u), 360.); E.DistanceM = 1800.;
		E.StartClock = F.Clock(); E.EndClock = F.Clock() + 60.;
	}
	FString Why;
	return OutAir(M, F, E, true, Why) ? FString::Printf(TEXT("a burst out, %s (night %d slot %d)"), bFound ? TEXT("tonight's emission") : TEXT("a made one"), E.Night, E.Slot) : TEXT("refused: ") + Why;
}

void S47Crosstalk::AddOutDevLine(US47Main* M)
{
	using namespace S47CrosstalkLocal;
	if (!M || !M->DevEvents.IsValid()) return;
	OutDevFor = M->DevEvents.Get();
	static const TCHAR* const Group = TEXT("Hive journal (HIVE-20261125)");
	static const TCHAR* const Label = TEXT("CROSSTALK: a burst out now (truck radio / walkie)");
	const FString Name(Label);
	if (M->DevEvents->Events().ContainsByPredicate([&Name](const FS47DevEvents::FEvent& X) { return X.Group == Group && X.Label == Name; })) return;
	const TWeakObjectPtr<US47Main> Weak(M);
	M->DevEvents->AddFreeform(Group, TEXT("CROSSTALK: what the signal read from the map tonight"), TEXT("s47.hive.ReadsMap: the last line logged for the first land act and the player's pencil mark (none yet: no mark read)"), []
	{
		UE_LOG(LogTemp, Display, TEXT("S47: crosstalk pencil: F10: %s"), S47CrosstalkLocal::PencilLogged.IsEmpty() ? TEXT("nothing read from the map yet (night 15 on, a mark made tonight or last night, first land act)") : *S47CrosstalkLocal::PencilLogged);
	});
	M->DevEvents->AddFreeform(Group, TEXT("CROSSTALK: the dots on the map (N-78)"), TEXT("s47.hive.MapDot: how many marks were read, how many stood unvisited, and whether the map is still read"), [Weak]
	{
		US47Main* Live = Weak.Get();
		if (!Live || !Live->Freeform || !Live->Freeform->Places) return;
		const FS47Places& Pl = *Live->Freeform->Places; const int32 Night = FS47FreeformSession::NightOf(Live->Freeform->Clock());
		int32 Marks = 0, Own = 0; for (const FS47Places::FRead& R : Pl.PencilReads()) (R.bOwn ? Own : Marks)++;
		const int32 Unv = Pl.UnvisitedReads(Night + 1); // (tonight's counts once the night is over)
		UE_LOG(LogTemp, Display, TEXT("S47: crosstalk dot: F10: %d marks read, %d dots of their own, %d unvisited of %d, the map is %s"), Marks, Own, Unv, FS47Places::DecoyLimit, S47Crosstalk::DecoysSpent(Unv) ? TEXT("no longer read") : TEXT("still read"));
	});
	M->DevEvents->AddFreeform(Group, Label, TEXT("s47.signal.OutAirs: in the truck its radio (stronger with the nose toward it, a line on the map), on foot the walkie; the OPS log's line"), [Weak]
	{
		if (US47Main* Live = Weak.Get()) UE_LOG(LogTemp, Display, TEXT("S47: crosstalk out: F10: %s"), *S47Crosstalk::ForceOutAir(Live));
	});
}

// ---------------------------------------------------------------- the session's part

bool FS47FreeformSession::CrosstalkTarget(const FS47HiveEmission& E, FVector2D& Out, FString& OutTarget) const
{
	if (!E.bBearing || E.bAtSaro) return false;
	if (E.PlaceId.StartsWith(TEXT("place:")) && EventPlaces)
	{
		const FString Id = E.PlaceId.Mid(6);
		if (const FS47EventPlace* P = EventPlaces->Find(Id); P && S47OpenLand::InRim(P->X, P->Z)) { Out = FVector2D(P->X, P->Z); OutTarget = Id; return true; }
	}
	Out = S47Crosstalk::PointAt(E.BearingDeg, E.DistanceM);
	OutTarget = TEXT("crosstalk");
	return true;
}

bool FS47FreeformSession::CrosstalkActPlace(FName Act, int32 Night, FString& OutPlace, double& OutX, double& OutZ, bool& bOutNoPlace) const
{
	using namespace S47CrosstalkLocal;
	OutPlace.Empty(); OutX = OutZ = 0; bOutNoPlace = false;
	if (Act.IsNone() || !Happenings || !EventPlaces) return false;
	const FS47Happenings& H = *Happenings;
	const FString A = Act.ToString();
	// CROSSTALK-20261125: the eight scenarios at their own places, seeded and known all night (as before, with the switch on or off)
	bool bScen = true, bXZ = false;
	if (A == TEXT("scen_cattleguard")) OutPlace = H.CattleGuardPlace();
	else if (A == TEXT("scen_schoolyard")) OutPlace = H.SchoolYardPlace();
	else if (A == TEXT("siege")) OutPlace = H.SiegePlace();
	else if (A == TEXT("pump")) OutPlace = H.PumpPlace();
	else if (A == TEXT("redhill")) OutPlace = H.RedHillPlace();
	else if (A == TEXT("grade")) OutPlace = H.GradePlace();
	else if (A == TEXT("scen_cairn")) { OutPlace = H.CairnPlace(); bXZ = H.CairnPlaceAt(OutX, OutZ); }
	else if (A == TEXT("scen_ce5")) { OutPlace = H.Ce5Place(); bXZ = H.Ce5PlaceAt(OutX, OutZ); }
	else bScen = false;
	if (bScen)
	{
		if (!bXZ && !OutPlace.IsEmpty()) if (const FS47EventPlace* P = EventPlaces->Find(OutPlace)) { OutX = P->X; OutZ = P->Z; bXZ = true; }
		return bXZ;
	}
	// review 1 Dec: the act the night's extra pulse leaks is where its source was made (frozen with the job), whatever else would say
	if (const FS47FieldSources::FSource* Leak = FieldSources.FindFor(Night, FS47FieldSources::PulseKind))
	{
		FName LeakAct; int32 LeakSlot = -1;
		if (S47Crosstalk::LeakOf(Leak->Signature, LeakAct, LeakSlot) && LeakAct == Act && !Leak->Place.IsEmpty()) { OutPlace = Leak->Place; OutX = Leak->X; OutZ = Leak->Z; return true; }
	}
	// HIVE-PLACES-20261201 (s47.hive.RealPlaces): every other act by where it really happens
	const int32 I = S47Hive::Find(Act);
	const TArray<S47HiveCore::FAct>& Cat = S47Hive::Catalog();
	if (!Cat.IsValidIndex(I)) return false;
	FString Fixed; double Fx = 0, Fz = 0;
	const bool bFixed = H.HivePlace(A, Night, Fixed, Fx, Fz);
	const bool bLand = LandHappening(Act);
	switch (S47Crosstalk::PlaceClass(S47Crosstalk::RealPlacesOn(), Cat[I].Source, Cat[I].Where, bFixed, bLand))
	{
	case S47Crosstalk::EPlaceClass::Fixed:
		OutPlace = Fixed; OutX = Fx; OutZ = Fz;
		return true;
	case S47Crosstalk::EPlaceClass::Land:
	{
		uint32 NeedAll = 0, NeedAny = 0, NeedNot = 0;
		H.HiveNeed(A, NeedAll, NeedAny, NeedNot); // (review 1 Dec: only a place its own Begin could use)
		TArray<FString> Held = EventPlaces->MissionHeld(Night);
		Held.Append(H.SpineHeldPlaces(Night)); // (s47.spine.HoldPlace: never where a spine beat works tonight)
		// N-67 (s47.hive.ReadsMap): the first land act of the night (by its time, then its slot) reads the player's newest hand-placed pencil mark.
		// The first land act is the first that is not tonight's lead (the lead's place is fixed from 08:00, so this stays stable); the others
		// never take the lead's place (Held).
		S47Crosstalk::FPencil Pen; bool bPen = false;
		// N-76 (s47.log.DarkNight): after a dark night the Hive has no pencil mark and no place memory to read: the plain draw, as in the old plan
		const bool bDarkBefore = FS47NightLog::DarkBefore(Night);
		static int32 DarkLogged = 0;
		if (bDarkBefore && DarkLogged != Night) { DarkLogged = Night; UE_LOG(LogTemp, Display, TEXT("S47: dark night before (night %d): the land place for %s is drawn plain, no pencil and no place memory"), Night, *Act.ToString()); }
		if (S47Crosstalk::ReadsMapOn() && Night >= S47Crosstalk::PencilFromNight)
		{
			const FS47Happenings::FLead& Ld = H.Lead();
			if (Ld.IsSet() && Ld.Night == Night && Ld.Kind != A) Held.AddUnique(Ld.Place);
			FString Frozen;
			if (Places && Places->PencilFrozen(Night, A, Frozen) && !Held.Contains(Frozen)) // (once chosen, a later mark never moves it)
				if (const FS47EventPlace* Fp = EventPlaces->Find(Frozen)) { OutPlace = Fp->Id; OutX = Fp->X; OutZ = Fp->Z; S47CrosstalkLocal::StudyMarkDue(Night, Act, Clock(), Fp->X, Fp->Z); return true; } // (STUDY-20261205: at its act's clock)
			// STUDY-20261205 (N-74a, s47.study.OneGate): a night something else has already studied the player reads no new mark, nor a
			// night within two of the last one logged (MarkSpaced); N-76: nor the night after a dark one. N-78's habit dot is a read as well (Mark).
			const bool bReadOk = !bDarkBefore && !S47UfoTropes::StudyTaken(Night) && S47UfoTropes::MarkSpaced(Night);
			// N-78 (s47.hive.MapDot): two read marks left unvisited and it reads the player's habit instead (no habit yet: the plan as without the map)
			const bool bSpent = Places && S47Crosstalk::DecoysSpent(Places->UnvisitedReads(Night));
			const bool bHab = bReadOk && bSpent && S47DreadHaunt::HabitRoadSpot(Pen.At);
			if (bHab) { Pen.bHabit = true; Pen.MarkNight = Night; }
			if (Places && bReadOk && !(bSpent && !bHab) && (bHab || Places->LatestPencil(Pen.At, Pen.MarkNight)))
			{
				const TArray<FS47HiveEmission>& Em = S47Hive::TonightEmissions();
				const int32 Fi = S47Crosstalk::FirstLandEmission(Em, Night, [&H, Night](FName X) { const FS47Happenings::FLead& L2 = H.Lead(); return LandHappening(X) && !(L2.IsSet() && L2.Night == Night && L2.Kind == X.ToString()); });
				bPen = Em.IsValidIndex(Fi) && Em[Fi].ActId == Act;
			}
		}
		const FString Id = S47Crosstalk::LandPlaceFor(EventPlaces->All(), Cat[I].Where, Seed(), Night, Act, Held, NeedAll, NeedAny, NeedNot, S47Hive::PlaceMemoryOn() && !bDarkBefore ? &S47Hive::PlaceNightsBefore : nullptr, bPen ? &Pen : nullptr); // (FELT-0212)
		if (bPen && Pen.HitM >= 0.)
		{
			if (Places) Places->FreezePencil(Night, A, Id);
			S47CrosstalkLocal::StudyMarkDue(Night, Act, Clock(), Pen.At.X, Pen.At.Y); // STUDY-20261205 (N-74a): logged and the night had, once its act's clock has come (N-78: the habit dot too)
			FString Line = FString::Printf(TEXT("S47: crosstalk: the land act goes to the player's pencil mark (night %d, %s, %.0f m from it)"), Night, *Id, Pen.HitM);
			if (Places && S47Crosstalk::MapDotOn())
			{
				const int32 Unv = Places->UnvisitedReads(Night);
				if (Places->NoteRead(Night, Pen.At, Pen.bHabit)) // N-78: the dot (once a night)
					Line = Pen.bHabit ? FString::Printf(TEXT("S47: crosstalk: the map is no longer read (night %d, %s); the land act goes to where the player stands most, a dot with no mark"), Night, *Id)
						: FString::Printf(TEXT("S47: crosstalk: the pencil mark was read (night %d, %s); unvisited %d of %d"), Night, *Id, Unv, FS47Places::DecoyLimit);
			}
			if (Line != S47CrosstalkLocal::PencilLogged) { S47CrosstalkLocal::PencilLogged = Line; UE_LOG(LogTemp, Display, TEXT("%s"), *Line); }
		}
		if (const FS47EventPlace* P = Id.IsEmpty() ? nullptr : EventPlaces->Find(Id)) { OutPlace = P->Id; OutX = P->X; OutZ = P->Z; return true; }
		bOutNoPlace = true; // (nowhere on the land fits: no bearing rather than one that points nowhere)
		return false;
	}
	case S47Crosstalk::EPlaceClass::None:
		bOutNoPlace = true;
		return false;
	default:
		return false;
	}
}

bool FS47FreeformSession::CrosstalkLeakFor(int32 Night, FName& OutAct, int32& OutSlot, FString& OutPlace, double& OutX, double& OutZ) const
{
	using namespace S47CrosstalkLocal;
	OutAct = NAME_None; OutSlot = -1; OutPlace.Empty(); OutX = OutZ = 0;
	if (!S47Crosstalk::JobLeakOn() || !M || !Happenings || !EventPlaces || S47Hive::GameSeed() != Seed()) return false;
	const int32 CaseA = WeekCase ? WeekCase->CaseNight() : 0, CaseB = WeekPost ? WeekPost->PostNow().Night : 0;
	if (!S47Crosstalk::JobLeakNight(true, Seed(), Night, CaseA, CaseB)) return false;
	if (S47ChurchCase::On() && WeekChurch && WeekChurch->PlannedNight() == Night) return false; // (PLAN-CHECK-3: nor on the week-two case's night)
	if (FS47WeekCaseField::CrosstalkHook(WeekField.Get(), Night)) return false; // (WEEK4-CASE-20261202: nor on the week-four case's night)
	if (Happenings->BigOwns(Night)) return false; // (review 1 Dec: the seed's own big night too, not only 13, 16, 25)
	// one task of Dale's at a time: not while he has one out
	if (Predecessor && FS47Predecessor::TaskOpenAt(Predecessor->Ask(), Clock())) return false;
	struct FFit { FName Act; int32 Slot = -1; FString Place; double X = 0, Z = 0; };
	TArray<FFit> Fit;
	const TArray<FS47HiveEmission> Tonight = S47Hive::TonightEmissions();
	const TArray<S47HiveCore::FAct>& Cat = S47Hive::Catalog();
	for (const FS47HiveEmission& E : Tonight)
	{
		if (E.Night != Night || E.bLure || E.ActId.IsNone() || E.bAtSaro || !S47Crosstalk::LeakMayPick(E.Heard, Clock(), E.ActClock)) continue;
		const int32 I = S47Hive::Find(E.ActId);
		if (!Cat.IsValidIndex(I) || !S47Crosstalk::LeakAct(Night, Cat[I].Tier, E.ActId, FMath::Fmod(FMath::Max(0., E.ActClock), 86400.) / 3600.)) continue;
		FFit F; bool bNoPlace = false;
		if (!CrosstalkActPlace(E.ActId, Night, F.Place, F.X, F.Z, bNoPlace) || F.Place.IsEmpty() || !EventPlaces->Find(F.Place) || !S47Crosstalk::LeakFits(F.X, F.Z)) continue;
		F.Act = E.ActId; F.Slot = E.Slot;
		Fit.Add(F);
	}
	if (Fit.IsEmpty()) return false;
	const FFit& Pick = Fit[int32(Mix(uint32(Seed()) ^ Mix(uint32(Night) + 0x4c4b5049u)) % uint32(Fit.Num()))];
	OutAct = Pick.Act; OutSlot = Pick.Slot; OutPlace = Pick.Place; OutX = Pick.X; OutZ = Pick.Z;
	return true;
}

void FS47FreeformSession::CrosstalkLeakTracked(const FString& SourceId)
{
	using namespace S47CrosstalkLocal;
	if (SourceId.IsEmpty() || !M || !S47Crosstalk::JobLeakOn()) return;
	const FS47FieldSources::FSource* Src = FieldSources.Find(SourceId);
	FName Act; int32 Slot = -1;
	if (!Src || !S47Crosstalk::LeakOf(Src->Signature, Act, Slot)) return;
	const int32 Night = Src->Night;
	const FString PlaceId = Src->Place;
	const double PX = Src->X, PZ = Src->Z;
	// its emission tonight, by its act (a replan may have moved its slot); a copy, as NoteEmission refills the hive's cache
	FS47HiveEmission E; bool bE = false;
	for (const FS47HiveEmission& X : S47Hive::TonightEmissions()) if (X.Night == Night && !X.bLure && X.ActId == Act) { E = X; bE = true; break; }
	const int32 K = bE ? E.Slot : Slot;
	const FString Id = S47Crosstalk::RecordId(Night, K);
	if (HasFinding(Id)) return; // once: caught at the receiver already, or marked before
	const double Now = Clock();
	const int32 Week = S47Crosstalk::WeekOf(Night);
	int32 ThisWeek = 0;
	for (const TPair<FString, FString>& F : Findings) { const int32 N = S47Crosstalk::NightOfRecord(F.Key); ThisWeek += N > 0 && S47Crosstalk::WeekOf(N) == Week ? 1 : 0; }
	// (review 1 Dec: a tracked leak is caught even when it went by unheard at the receiver: Ignored becomes Caught, so the act is held)
	if (bE && (E.Heard == ES47HiveHeard::None || E.Heard == ES47HiveHeard::Ignored)) S47Hive::NoteEmission(K, ES47HiveHeard::Caught);
	// the act's place on the map, as a caught CROSSTALK's (its own NOW row), and the act held there for the player (the promise); no
	// circle when its emission is gone (a replan) or its window is past: nothing would come there
	// FELT-0212 (s47.signal.CrosstalkCross): a tracked leak stays a ready circle in every week, on purpose: the job's pulse already put the
	// player on its source at the act's place, so there is no second bearing to take (no wedge here)
	const bool bMayCircle = S47Crosstalk::LeakCircles(bE, Now, bE ? PromiseEnd(E) : -1.);
	const S47Crosstalk::FShape S = bE ? S47Crosstalk::Shape(E, FMath::Max(2, Week)) : S47Crosstalk::FShape();
	const double Spread = S.SpreadDeg > 0 ? S.SpreadDeg : 15.;
	const double Live = bE ? FMath::Max(600., PromiseEnd(E) - Now) : 0.;
	const bool bCircled = bMayCircle && Places && Places->NoteCircle(FS47Places::NoteCrosstalk, PlaceId, PX, PZ, Now, DayNumber, Spread, Live);
	if (bCircled && bE && S47Tension::PromisesOn() && Ear.Session == this && Ear.Night == Night && Bit(K) != 0)
	{
		Ear.Promised |= Bit(K);
		UE_LOG(LogTemp, Display, TEXT("S47: tension promise: night %d slot %d, %s circled at %s by the job's leak, held for the player until %s"), Night, K, *Act.ToString(), *PlaceId, *S47Crosstalk::ClockWords(PromiseEnd(E)));
	}
	const FString Title = EventPlaces ? EventPlaces->TitleOf(PlaceId) : PlaceId;
	RecordEvidence(Id, S47Crosstalk::LeakRecordText(bE ? E.Pattern : ES47HivePattern::Survey, Title, bCircled));
	const int32 Marks = S47Crosstalk::MarksFor(ThisWeek), Counted = Marks > 0 ? NoteStanding(Marks) : 0;
	if (M->UI)
	{
		const FString Said = StandingSaid(Marks, Counted);
		M->UI->Toast(FString(bCircled ? TEXT("CROSSTALK / The pulse on the card was keyed. Its bearing is circled on your map.") : TEXT("CROSSTALK / The pulse on the card was keyed. Its bearing is in your notebook.")) + (Said.IsEmpty() ? FString() : TEXT(" ") + Said), 7);
	}
	UE_LOG(LogTemp, Display, TEXT("S47: crosstalk: job leak tracked, night %d slot %d (%s) at %s%s; standing %d of %d"), Night, K, *Act.ToString(), *PlaceId, bCircled ? TEXT(", circled") : TEXT(""), Counted, Marks);
	M->RequestAutosave();
}

void S47Crosstalk::FakeJobTaken(FS47FreeformSession& F, US47Main* M)
{
	using namespace S47CrosstalkLocal;
	if (!M || !S47HiveAuthor::FakeJobOn() || S47Hive::GameSeed() != F.Seed()) return;
	const double Now = F.Clock();
	const int32 Night = FS47FreeformSession::NightOf(Now);
	FS47HiveEmission E; bool bE = false;
	for (const FS47HiveEmission& X : S47Hive::TonightEmissions()) if (X.Night == Night && X.bLure) { E = X; bE = true; break; }
	if (!bE || !E.bBearing || E.bAtSaro) return;
	const FString Id = FString::Printf(TEXT("fakejob-d%d"), F.Day());
	if (F.HasFinding(Id)) return; // taken already: a second click does nothing
	if (E.Heard == ES47HiveHeard::None || E.Heard == ES47HiveHeard::Ignored) S47Hive::NoteEmission(E.Slot, ES47HiveHeard::Caught);
	FVector2D To; FString Target;
	bool bCircled = false;
	if (F.Places && F.CrosstalkTarget(E, To, Target))
		bCircled = F.Places->NoteCircle(FS47Places::NoteCrosstalk, Target, To.X, To.Y, Now, F.Day(), 15., FMath::Max(600., PromiseEnd(E) - Now));
	if (bCircled && S47Tension::PromisesOn() && Ear.Session == &F && Ear.Night == Night && Bit(E.Slot) != 0) Ear.Promised |= Bit(E.Slot);
	// the card as it reads: issued at a time still to come tonight, signed by nobody
	const double Issued = FMath::Min(E.ActClock + 1800., Now + 3. * 3600.);
	F.RecordEvidence(Id, S47HiveAuthor::FakeJobPage(F.Day(), FS47FreeformJobs::DayCount(F.Seed(), F.Day()), E.BearingDeg, E.DistanceM, S47Crosstalk::SafeClock(FMath::Max(Issued, Now + 1200.))));
	if (M->UI) M->UI->Toast(bCircled ? TEXT("DAILY WORK / Field check taken. Its bearing is circled on your map.") : TEXT("DAILY WORK / Field check taken. Its bearing is in your notebook."), 6);
	UE_LOG(LogTemp, Display, TEXT("S47: hive author: night %d the job card was taken: the lure at %03.0f, %.0f m%s"), Night, E.BearingDeg, E.DistanceM, bCircled ? TEXT(", circled") : TEXT(""));
	M->RequestAutosave();
}

bool FS47FreeformSession::CrosstalkHolds(const FString& Id, double OwnEndH) const
{
	using namespace S47CrosstalkLocal;
	if (!S47Tension::PromisesOn() || Ear.Session != this || Ear.Promised == 0 || Id.IsEmpty() || !S47Crosstalk::On()) return false;
	const double At = Clock();
	if (NightOf(At) != Ear.Night) return false;
	const bool bReleased = S47Tension::HoldReleased(FS47Happenings::NightHour(At), OwnEndH);
	for (const FS47HiveEmission& E : S47Hive::TonightEmissions())
	{
		const uint32 B = Bit(E.Slot);
		if (E.ActId.IsNone() || E.ActId.ToString() != Id) continue;
		const bool bWideHeld = (Ear.Wide & B) != 0 && E.Heard != ES47HiveHeard::Followed; // HOOK-WAITS-20261203: an uncaught lure circled wide
		if (S47Tension::Held(true, (Ear.Promised & B) != 0, E.Heard == ES47HiveHeard::Caught || bWideHeld, (Ear.PromisePlayed & B) != 0, (Ear.Arrived & B) != 0, At, PromiseEnd(E), bReleased)) return true;
	}
	return false;
}

void FS47FreeformSession::CrosstalkEar(double AudioFrom, double AudioTo, float Gain)
{
	using namespace S47CrosstalkLocal;
	if (Ear.Session != this || Ear.Slot < 0 || !M || !IsValid(M->Audio) || !M->Story || !(Gain > 0.f)) return;
	// heard as the neighbour is, as far as the band reaches it; in week four it keys through whatever the band
	float InBand = S47SignalInstrument::NeighbourInBand(M->Story->Rx, Ear.Mhz);
	if (Ear.Shape.bStrong) InBand = FMath::Max(InBand, .35f);
	if (InBand <= 0.f) return;
	const float K = Gain * InBand;
	S47Crosstalk::Marks(Ear.Pattern, Ear.Shape.Period, Ear.Shape.Level, AudioFrom, AudioTo, [this, K](const S47SignalBasis::FSound& X) { M->Audio->Beep(X.Hz, X.Len, X.Gain * K, 0, X.Wave); });
	// HIVE-MARK-20261203 (s47.hive.Mark, TOTAL-PAKKE.md 2.1, J): the mark keyed over its pattern, once a cycle: three equal beats and the
	// fourth too early, a quarter tone low and short (week 3 the fourth first); nothing in week 1 (the survey's three is the three)
	const float MarkGain = .022f * FMath::Clamp(Ear.Shape.Level, 0.f, 1.f) * .8f * K;
	// HIVE-MARK2-20261203 (s47.hive.MarkWorld, 2.4 J): week 4 the fourth beat is the player's own sound (the recorder's last: a step, a
	// door, the lamp's click) through the set's bus; the tone when there is nothing kept
	const bool bOwn = Ear.Mark.bOnPlayer && S47HiveMark::WorldOn() && S47ReceiverAnswer::On();
	S47HiveMark::BeatsIn(Ear.Mark, AudioFrom, AudioTo, [this, MarkGain, bOwn](double, float Cents, double Len, bool bFourth)
	{
		if (bOwn && bFourth)
		{
			FS47Sound Own; Own.Dest = TEXT("radioBus"); Own.Lp = 2400.f;
			if (S47ReceiverAnswer::PlayOwn(M, Own, MarkGain)) return;
		}
		M->Audio->Beep(700.f * FMath::Pow(2.f, Cents / 1200.f), float(Len), MarkGain, 0, TEXT("sine"));
	});
}

bool FS47FreeformSession::CrosstalkTune(double& OutCloseness, bool& bOutLocked) const
{
	using namespace S47CrosstalkLocal;
	OutCloseness = 0; bOutLocked = false;
	if (Ear.Session != this || Ear.Slot < 0 || ReceiverTab != 1) return false;
	OutCloseness = FMath::Clamp(Ear.Close, 0., 1.); bOutLocked = Ear.bLocked;
	return OutCloseness > 0.;
}

int32 FS47FreeformSession::CrosstalkCarriersAt(const FS47Profile& Card, double* Out, int32 Max) const
{
	// NUMBERS-STATION-20261203: every CROSSTALK carrier on the air now for this card (each slot as placed and as slid off a few kHz in
	// week three), the one at the receiver where it really stands (a week-4 dial placement too); for others to keep clear of. Pure reads.
	using namespace S47CrosstalkLocal;
	int32 N = 0;
	auto Add = [&](double F) { if (F > 0 && FMath::IsFinite(F) && N < Max) Out[N++] = F; };
	if (Ear.Session == this && Ear.Slot >= 0) Add(Ear.Mhz);
	if (!S47Crosstalk::On()) return N;
	const double Now = Clock();
	const int32 Night = NightOf(Now);
	for (const FS47HiveEmission& E : S47Hive::TonightEmissions())
	{
		if (Now < E.StartClock || Now >= E.EndClock || E.Slot < 0) continue;
		Add(S47Crosstalk::CarrierMhz(Card, Night, E.Slot));
		Add(S47Crosstalk::CarrierMhz(Card, Night, E.Slot, S47Crosstalk::ShyKHz));
		if (Ear.Session == this && E.Slot < Slots && Ear.DialAt[E.Slot] > 0.) Add(Ear.DialAt[E.Slot]);
	}
	return N;
}

namespace S47CrosstalkMark2
{
	// HIVE-MARK2-20261203 (s47.hive.MarkWorld; TOTAL-PAKKE.md 2.4 G): the marks the carrier leaves lie as the Hive's mark by the week;
	// week 4 the fourth under the truck when it stands near, else where the player stands
	void Ground(US47Main* M, FS47FarmSite* Site, int32 Night, int32 Seed)
	{
		if (!M || !Site || !S47HiveMark::WorldOn()) return;
		const S47HiveMark::FMark Mk = S47HiveMark::ForAct(S47HiveMark::EChannel::Ground, Night, Seed, true);
		if (!Mk.bShow) return;
		const FS47Truck* Tr = M->World ? M->World->TruckHere() : nullptr;
		const FVector Own = Tr ? Tr->Position : (M->Player ? FVector(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z) : FVector::ZeroVector);
		Site->MarkNext(Mk, Own, Tr != nullptr || M->Player != nullptr);
		// (HIVE-MARK3-20261203: counted as shown by the Arm that lays them, FS47FarmSite::Arm)
	}
}
void S47Crosstalk::GroundMark(US47Main* M, FS47FarmSite* Site, int32 Night, int32 Seed) { S47CrosstalkMark2::Ground(M, Site, Night, Seed); }

bool FS47FreeformSession::CrosstalkLureTonight(int32 Night, FName& OutHook, FString& OutPlace, bool& bOutCaught, bool& bOutOpen, bool* bOutEngaged) const
{
	using namespace S47CrosstalkLocal;
	OutHook = NAME_None; OutPlace.Empty(); bOutCaught = bOutOpen = false;
	if (bOutEngaged) *bOutEngaged = false;
	if (!S47Crosstalk::HookWaitsOn() || !S47Crosstalk::On() || Night <= 0 || S47Hive::GameSeed() != Seed()) return false;
	for (const FS47HiveEmission& E : S47Hive::TonightEmissions())
	{
		if (E.Night != Night || !E.bLure) continue;
		const uint32 B = Bit(E.Slot);
		const bool bMine = Ear.Session == this && Ear.Night == Night;
		FVector2D To; FString Target;
		if (!CrosstalkTarget(E, To, Target)) return false;
		// (after a Continue the ear is new: the wide one is known by its circle on the map, as WideSpread drew it)
		const bool bWide = E.Heard != ES47HiveHeard::Caught && ((bMine && (Ear.Wide & B) != 0) || S47Crosstalk::WideOnMap(Places.Get(), Day(), Target));
		const bool bCaught = !bWide && (E.Heard == ES47HiveHeard::Caught || E.Heard == ES47HiveHeard::Followed);
		if (!bCaught && !bWide) return false;
		OutHook = E.ActId; OutPlace = Target == TEXT("crosstalk") ? FString() : Target; bOutCaught = bCaught;
		// still waiting for the player: its window open, not yet followed out
		bOutOpen = E.Heard != ES47HiveHeard::Followed && Clock() <= PromiseEnd(E);
		if (bOutEngaged) *bOutEngaged = E.Heard == ES47HiveHeard::Followed || (bMine && (Ear.Arrived & B) != 0) || CrosstalkHookCame(E.ActId, Night);
		return true;
	}
	return false;
}
bool FS47FreeformSession::CrosstalkHookCame(FName Hook, int32 Night) const
{
	// shown tonight (not saved), or, what a Continue keeps: came tonight as a happening, or as the night's light act
	if (Hook.IsNone() || Night <= 0) return false;
	const FString Id = Hook.ToString();
	return S47HiveAuthor::ShownTonight(Hook, Night) || (Happenings && Happenings->CameDay(Id) == Night) || (S47LightAct::ClaimedNight() == Night && S47LightAct::ClaimedId() == Id);
}

void FS47FreeformSession::StepCrosstalk(double Dt)
{
	using namespace S47CrosstalkLocal;
	Ear.Slot = -1; LiveRec.bSet = false;
	// FELT-0212 (s47.signal.CrosstalkCross): just caught, the TUNE zoom's needle stays pinned on its carrier a moment, keyed
	if (SwingUntil > 0)
	{
		const double Real = FPlatformTime::Seconds();
		if (Real < SwingUntil) { S47Crosstalk::FLive L; L.bSet = true; L.Mhz = SwingMhz; L.Level = 1.f; L.bKeyed = FMath::Fmod(Real * 5., 1.) < .55; S47Crosstalk::SetLive(L); }
		else SwingUntil = 0;
	}
	// HORROR-MEMORY-20261202 (s47.hive.EchoQuiet "taped"): the player's own cassette on the monitor moves the TUNE zoom's needle, its kick
	if (Tape && Tape->Echoing() && M && M->Story)
	{
		S47Crosstalk::FLive L; L.bSet = true; L.Mhz = M->Story->Rx.Frequency; L.Level = Tape->EchoLevel(); L.bKeyed = L.Level > .6f; S47Crosstalk::SetLive(L);
	}
	if (M && M->DevEvents.IsValid() && OutDevFor != M->DevEvents.Get()) S47Crosstalk::AddOutDevLine(M); // OUT-AIRS-20261204: the F10 line
	if (!S47Crosstalk::On() || !M || !(RulesLive() || bAirForced) || InTutorial() || !FMath::IsFinite(Dt) || Dt <= 0) return; // (TUNE-SHOTS-20261203: the picture test's carrier with the developer's rules)
	const S47HiveCore::FMind* Mind = S47Hive::LiveMind();
	if (!Mind || S47Hive::GameSeed() != Seed()) return;
	const double Now = Clock();
	const int32 Night = NightOf(Now), Week = S47Crosstalk::WeekOf(Night);
	// HIVE-MARK-20261203 (s47.hive.Mark, TOTAL-PAKKE.md 2.4 D): the OPS log's foreign line with no carrier at all: once in week 1 (night 6
	// or 7) three dots and nothing else; on nights 28 and 29 the three with room for the fourth. No stamp, no sender, never explained.
	if (M->Story && Attention && S47HiveMark::On())
	{
		const S47HiveMark::EStage St = S47HiveMark::StageFor(Night);
		const double Hour = FS47Happenings::NightHour(Now), DotsAt = 23.2 + 2.5 * double(S47HiveCore::Roll(Seed(), Night, 0x444f5453u));
		if ((St == S47HiveMark::EStage::Three || St == S47HiveMark::EStage::Missing) && Hour >= DotsAt && Hour < DotsAt + 2.)
		{
			const S47HiveMark::FMark Mk = S47HiveMark::For(S47HiveMark::EChannel::OpsLine, Night, Seed(), true, false);
			if (Mk.bShow && Attention->FeltSayOnce(FString::Printf(TEXT("hivemark:ops:%d"), Night)))
			{
				M->Story->ConsoleLog(S47HiveMark::Text(St), FMath::Fmod(FMath::Max(0., Now), 86400.), -1.);
				S47HiveMark::NoteShown(S47HiveMark::EChannel::OpsLine, Night);
			}
		}
	}
	if (Week <= 0) return;
	if (Ear.Session != this || Ear.Seed != Seed() || Ear.Night != Night)
	{
		Ear = FEar(); Ear.Session = this; Ear.Seed = Seed(); Ear.Night = Night;
		if (Caps.bPending) // N-48 (s47.save.NightCaps): a Continue: tonight's allowance as the save had it (the slots follow after Rekey)
		{
			Ear.OutCount = S47Crosstalk::NightCapsKept(S47Crosstalk::NightCapsOn(), Caps.Seed, Caps.Night, Caps.Count, Seed(), Night);
			if (Ear.OutCount > 0 || !Caps.Acts.IsEmpty()) { Ear.CapActs = Caps.Acts; Ear.CapStarts = Caps.Starts; Ear.bCapBits = Caps.Night == Night && Caps.Seed == Seed(); }
			if (Ear.OutCount > 0) UE_LOG(LogTemp, Display, TEXT("S47: crosstalk out: cap kept over Continue (%d of %d)"), Ear.OutCount, S47Crosstalk::OutPerNight);
			Caps = FCaps();
		}
	}
	// FELT-0212 (s47.signal.CrosstalkCross): the morning after an uncrossed wedge, EXT-05's telex with its own bearing on the carrier
	S47Crosstalk::StepExt05(*this);
	// FELT-0212 (s47.hive.LearnEcho; audit 14): what the hive learned of the player comes back on the monitor, in the station, rarely
	// HORROR-MEMORY-20261202 (s47.hive.EchoQuiet; critique 14): heard, not explained: at the receiver in a quiet stretch, no toast, a
	// record that says only "a carrier on no card"; sometimes it is the player's own last cassette on the monitor
	{
		const bool bQuiet = S47Hive::EchoQuietOn();
		bool bAir = false;
		if (bQuiet) for (const FS47HiveEmission& X : S47Hive::TonightEmissions()) bAir |= Now >= X.StartClock && Now < X.EndClock;
		const bool bAtRx = bQuiet && CurrentJob() && HasPower() && M->Story && M->Story->Rx.bPowered && !Held() && TerminalOnGlass() && ActiveTerminal == 1 && M->World && M->World->Area == TEXT("saro");
		EchoQuietFor = bAtRx && !bAir && !(Tape && Tape->Echoing()) ? EchoQuietFor + Dt : 0.;
		FString Word;
		if (S47Hive::LearnEchoOn() && HasPower() && !Held() && S47Crosstalk::EchoNow(bQuiet, FS47FieldRadio::InSaroBuilding(M), bAtRx, bAir, EchoQuietFor) && S47Hive::TakeEcho(Night, Week, Word))
		{
			const bool bTaped = bQuiet && Tape && S47Hive::EchoTaped(!Tape->Takes().IsEmpty(), Seed(), Night) && Tape->PlayEcho();
			if (!bTaped) S47Crosstalk::EchoSound(M, Word);
			if (M->UI && !bQuiet) M->UI->Toast(S47Crosstalk::EchoText(Word), 8);
			const FString Key = FString::Printf(TEXT("crosstalk-echo-%d"), Night);
			if (!HasFinding(Key)) RecordEvidence(Key, S47Crosstalk::EchoRecord(Word, S47Script::PlayerClock(Now), bQuiet));
			EchoQuietFor = 0;
			UE_LOG(LogTemp, Display, TEXT("S47: crosstalk: the hive's echo of what it learned (%s), night %d%s"), *Word, Night, bTaped ? TEXT(", taped: the player's own cassette on the monitor") : bQuiet ? TEXT(", quiet") : TEXT(""));
		}
	}

	// 1. where tonight's acts really are, for the hive's bearings (a scenario's place, seeded and known all night)
	Ear.NextPlaces -= Dt;
	if (Ear.NextPlaces <= 0 && Happenings && EventPlaces)
	{
		Ear.NextPlaces = 2.;
		// (a copy: SetActPlace and SetActNoPlace refill the hive's cache)
		const TArray<FS47HiveEmission> Acts = S47Hive::TonightEmissions();
		for (const FS47HiveEmission& E : Acts)
		{
			if (E.ActId.IsNone() || E.bAtSaro) continue;
			FString PlaceId; double X = 0, Z = 0; bool bNoPlace = false;
			if (CrosstalkActPlace(E.ActId, Night, PlaceId, X, Z, bNoPlace)) S47Hive::SetActPlace(Night, E.ActId, X, Z, PlaceId.IsEmpty() ? E.ActId.ToString() : PlaceId);
			else if (bNoPlace) S47Hive::SetActNoPlace(Night, E.ActId); // HIVE-PLACES-20261201: no one place, no bearing
		}
	}

	// N-58 (s47.hive.LightReports): night 10's light at the mesa seen or glimpsed (before the emissions check: it is the night's, not a carrier's): the station's log says the light logged the player. The first
	// such record not yet reported, whenever found, once a night (a row already in the saved console log counts, so a Continue never repeats it).
	// The place is the OpsYou ring's at the record's minute; none known: BRG ---. FRecord.Night is FS47FreeformSession::NightOf (AnchorActs' Begin).
	if (Night == 10 && M->Story && S47HiveAuthor::LightReportOn() && !Ear.bLightLogged)
	{
		for (const S47FreeformOpsLog::FLine& L : OpsConsoleLines) if (L.Night == Night && L.Text.StartsWith(TEXT("SUBJECT LOGGED"))) Ear.bLightLogged = true;
		if (!Ear.bLightLogged) for (const S47Gaze::FRecord& R : S47Gaze::Records())
		{
			if (R.Night != Night || R.Id != TEXT("road:mesa_notch") || R.EndedAt < 0.) continue;
			// EndedAt is real seconds (FPlatformTime): the time since, turned into the game's minutes at the clock's own rate
			// (AdvanceClock; the night's rate at the mesa), never before the evening of the night itself
			const double Real = FPlatformTime::Seconds();
			const double Ago = R.EndedAt <= Real ? Real - R.EndedAt : 0.;
			const double GameAgo = FMath::Max(0., AdvanceClock(Now, Ago) - Now);
			const double Evening = (Night - 1) * 86400. + 8 * 3600.; // NightOf's own start of the night
			const double Then = FMath::Fmod(FMath::Max(Evening, Now - GameAgo), 86400.);
			double Sx = 0., Sz = 0.;
			const bool bAt = S47HiveAuthor::OpsYouAt(Night, Then, Sx, Sz);
			FString Row;
			if (!S47HiveAuthor::LightReportFor(R.Verdict, Night, Then, bAt, Sx, Sz, Row)) continue;
			Ear.bLightLogged = true;
			M->Story->ConsoleLog(Row, FMath::Fmod(FMath::Max(0., Now), 86400.), -1.);
			UE_LOG(LogTemp, Display, TEXT("S47: ops: the light reported the player (%s)"), *Row);
			{ const FVector2D SAt(Sx, Sz); S47UfoTropes::NoteStudy(Night, S47Dossier::EStudy::Report, Now, bAt ? &SAt : nullptr); } // STUDY-20261205 (N-74a): logged only (no night taken)
			break;
		}
	}

	const TArray<FS47HiveEmission>& Tonight = bAirForced ? AirForced : S47Hive::TonightEmissions(); // (REVIEW5-20261125: the hive's cache, no array a frame; TUNE-SHOTS-20261203: the test's carrier)
	if (Tonight.IsEmpty()) return;
	Rekey(Ear, Tonight);
	if (Ear.bCapBits) // N-48: the slots heard before the save, by act and start (a replan since leaves them unheard; the count still holds)
	{
		Ear.bCapBits = false;
		for (const FS47HiveEmission& X : Tonight)
			for (int32 K = 0; K < Ear.CapActs.Num(); ++K)
				if (X.Slot >= 0 && X.Slot < Slots && X.ActId.ToString() == Ear.CapActs[K] && FMath::IsNearlyEqual(X.StartClock, Ear.CapStarts[K], .5)) Ear.OutHeard |= Bit(X.Slot);
		Ear.CapActs.Empty(); Ear.CapStarts.Empty();
	}
	// HOOK-WAITS-20261203 (s47.hive.HookWaits): a fresh ear (a Continue) rebuilds tonight's lure from what is saved: its OPS line logged once
	// on the air, gone by with its wide circle on the map (the wide one) or its caught circle (the caught one's hold)
	if (Ear.bRebuild)
	{
		Ear.bRebuild = false;
		if (S47Crosstalk::HookWaitsOn()) for (const FS47HiveEmission& E : Tonight)
		{
			const uint32 B = Bit(E.Slot);
			if (!E.bLure || E.Night != Night || B == 0 || Now < E.StartClock) continue;
			if (Week >= 2 && S47HiveAuthor::LureOpsOn() && !(Ear.OpsLogged & B)) { Ear.OpsLogged |= B; ++Ear.OpsCount; }
			FVector2D RTo; FString RTarget;
			if (!Places || !CrosstalkTarget(E, RTo, RTarget)) continue;
			const bool bWideMap = E.Heard != ES47HiveHeard::Caught && S47Crosstalk::WideOnMap(Places.Get(), DayNumber, RTarget);
			if (Now >= E.EndClock && bWideMap) { Ear.Ended |= B; Ear.Wide |= B; }
			bool bCircled = bWideMap;
			for (const FS47Places::FBearing& Was : Places->Bearings()) bCircled |= E.Heard == ES47HiveHeard::Caught && Was.Why == FS47Places::NoteCrosstalk && Was.Day == DayNumber && Was.Target == RTarget;
			if (bCircled && S47Tension::PromisesOn() && Now <= PromiseEnd(E)) Ear.Promised |= B;
			if (bCircled) UE_LOG(LogTemp, Display, TEXT("S47: hook waits: night %d the lure rebuilt from the map (%s toward %s)"), Night, bWideMap ? TEXT("wide, uncaught") : TEXT("caught"), *RTarget);
		}
	}
	const bool bStation = HasPower() && FS47FieldRadio::InSaroBuilding(M);
	const FJob* Job = CurrentJob();
	const bool bReceiver = Job && HasPower() && M->Story && M->Story->Rx.bPowered && !Held() && TerminalOnGlass() && ActiveTerminal == 1 && M->World && M->World->Area == TEXT("saro");
	const bool bTune = bReceiver && ReceiverTab == 1;
	const bool bCautious = Mind->Plan.Mood == S47HiveCore::MCautious;
	const double AudioNow = M->Audio && M->Audio->Ctx.IsValid() ? M->Audio->Ctx->CurrentTime() : 0.;
	FVector2D Player = FVector2D::ZeroVector;
	const bool bPlayer = EventPlaces && EventPlaces->PlayerRoad(Player);
	if (bPlayer && S47HiveAuthor::OpsYouOn()) S47HiveAuthor::OpsYouNote(Night, Now, Player.X, Player.Y); // N-43
	int32 Best = -1;
	const bool bHookWaits = S47Crosstalk::HookWaitsOn(); // HOOK-WAITS-20261203
	for (int32 I = 0; I < Tonight.Num(); ++I)
	{
		const FS47HiveEmission& E = Tonight[I];
		const uint32 B = Bit(E.Slot);
		if (B == 0) continue;
		const bool bAir = Now >= E.StartClock && Now < E.EndClock;
		if (bAir && bStation) Ear.Seen |= B;
		// on the air with the player in the station: the receiver says so, once
		if (bAir && E.Heard == ES47HiveHeard::None && bStation && !(Ear.Told & B) && M->UI)
		{
			Ear.Told |= B;
			const S47Crosstalk::FShape S = S47Crosstalk::Shape(E, Week);
			// HORROR-CRIT3-20261203 (s47.hive.QuietToasts): once in a save, then only the key in the speaker
			if (S47Crosstalk::SayOnce(Attention.Get(), TEXT("crosstalk_onair"))) M->UI->Toast(S47Crosstalk::OnAirToast(S, Job ? S47Crosstalk::CarrierMhz(EffectiveProfile(*Job), Night, E.Slot) : 0.), 7);
			UE_LOG(LogTemp, Display, TEXT("S47: crosstalk: on the air, night %d slot %d (%s, %s, strength %.2f, week %d%s)"), Night, E.Slot, E.ActId.IsNone() ? TEXT("lure") : *E.ActId.ToString(), S47Hive::PatternName(E.Pattern), E.Strength, Week, S.bBearing ? TEXT(", a bearing") : TEXT(", no bearing"));
		}
		// HIVE-AUTHOR-20261203 (s47.hive.LureOps): from week two a carrier on the air leaves a dry line in the OPS console log, caught or
		// not, wherever the player is (the lure always; others of tier two up; three a night at most)
		if (bAir && Week >= 2 && !(Ear.OpsLogged & B) && Ear.OpsCount < 3 && (E.bLure || E.Tier >= 2) && M->Story && S47HiveAuthor::LureOpsOn())
		{
			Ear.OpsLogged |= B; ++Ear.OpsCount;
			FS47Profile NoCard; NoCard.F = 1420.405;
			const double Mhz = S47Crosstalk::CarrierMhz(Job ? EffectiveProfile(*Job) : NoCard, Night, E.Slot);
			// LURES-20261203 (s47.hive.MoreLures; review 2, 7): tonight's lure may be keyed as a relayed field report: only its words change;
			// the mark's stage, stamp, week-four bearing and NoteShown stay as they are
			FString LureReport;
			if (S47HiveMark::On())
			{
				// HIVE-MARK-20261203 (W6): the line that does not belong: no sender, seconds, a distance in light years, the mark when shown;
				// week 3 stamped with its act's due time; week 4 the bearing is the player's own from SARO (at SARO none, and -0)
				const S47HiveMark::FMark OpsMk = S47HiveMark::For(S47HiveMark::EChannel::OpsLine, Night, Seed(), true, E.bLure);
				const bool bW4 = OpsMk.Stage == S47HiveMark::EStage::FourthIsYou;
				bool bBrg = E.bBearing && !E.bAtSaro && Week >= 2; double Deg = E.BearingDeg; int32 Range = S47HiveMark::RangeNow(Seed(), Night); // (HORROR-CRIT3-20261203: s47.hive.RangeWander)
				double Metres = E.DistanceM;
				if (bW4)
				{
					const bool bOut = bPlayer && !FS47FieldRadio::InSaroBuilding(M) && FVector2D::Distance(Player, FVector2D(S47StrikeField::SaroX, S47StrikeField::SaroZ)) > 150.;
					if (bOut) { bBrg = true; Deg = FS47Places::AzimuthOf(S47StrikeField::SaroX, S47StrikeField::SaroZ, Player.X, Player.Y); Metres = FVector2D::Distance(Player, FVector2D(S47StrikeField::SaroX, S47StrikeField::SaroZ)); }
					else { bBrg = false; Range = 0; }
					// N-43 (s47.hive.OpsYou): the bearing is where the player stood on the row's own hour if it has passed, else where the player is now, else ---; at SARO 000
					if (S47HiveAuthor::OpsYouOn())
					{
						double Yx = Player.X, Yz = Player.Y, Dg = 0., Mt = 0.;
						const bool bAt = S47HiveAuthor::OpsYouAt(Night, S47HiveAuthor::OpsStamp(OpsMk, Now, E.ActClock, false), Yx, Yz);
						if ((bAt || bPlayer) && S47HiveAuthor::OpsYouBearing(true, Yx, Yz, Dg, Mt))
						{
							bBrg = true; Deg = Dg; Metres = Mt; Range = S47HiveMark::RangeNow(Seed(), Night);
							{ const FVector2D YAt(Yx, Yz); S47UfoTropes::NoteStudy(Night, S47Dossier::EStudy::Fix, Now, &YAt); } // STUDY-20261205 (N-74a): logged only (no night taken)
							UE_LOG(LogTemp, Display, TEXT("S47: ops: the fourth's bearing is the player's at %02d:%02d (%03d, %.1f km)"), int32(S47HiveAuthor::OpsStamp(OpsMk, Now, E.ActClock, false)) / 3600, int32(S47HiveAuthor::OpsStamp(OpsMk, Now, E.ActClock, false)) / 60 % 60, S47HiveAuthor::OpsYouWhole(Deg), Mt / 1000.);
						}
					}
				}
				const bool bMinute = bW4 && Night >= 22 + int32(S47HiveCore::Roll(Seed(), 0, 0x30323134u) * 3.f) % 3 && Attention && Attention->FeltSayOnce(TEXT("hivemark:minute"));
				const double MarkStamp = S47HiveAuthor::OpsStamp(OpsMk, Now, E.ActClock, bMinute);
				// (alternating: a night the mark is shown in this line keeps the mark's own line, so the mark is never counted shown unseen)
				const bool bReport = !OpsMk.bShow && S47HiveLures::ReportFor(E, Night, bBrg && !E.bNoPlace, Deg, Metres, LureReport);
				// the report is stamped at its act's minute (the mark's own stamp where the mark already stamps it so, or its minute)
				const double Stamp = bReport && !bW4 && OpsMk.Stage != S47HiveMark::EStage::FourthFirst ? S47HiveLures::ReportStamp(E.ActClock, MarkStamp) : MarkStamp;
				M->Story->ConsoleLog(bReport ? LureReport : S47HiveAuthor::OpsMarkLine(OpsMk, Mhz, bBrg, Deg, Range), FMath::Fmod(FMath::Max(0., Now), 86400.), Stamp);
				if (OpsMk.bShow) S47HiveMark::NoteShown(S47HiveMark::EChannel::OpsLine, Night);
			}
			else if (S47HiveLures::ReportFor(E, Night, E.bBearing && !E.bAtSaro && !E.bNoPlace && Week >= 2, E.BearingDeg, E.DistanceM, LureReport))
				M->Story->ConsoleLog(LureReport, FMath::Fmod(FMath::Max(0., Now), 86400.), S47HiveLures::ReportStamp(E.ActClock, Now));
			else M->Story->ConsoleLog(S47HiveAuthor::OpsLine(Mhz, E.bBearing && !E.bAtSaro && Week >= 2, E.BearingDeg), FMath::Fmod(FMath::Max(0., Now), 86400.));
			UE_LOG(LogTemp, Display, TEXT("S47: crosstalk: night %d slot %d logged on the OPS console (%.3f MHz)"), Night, E.Slot, Mhz);
			// LURE-DEBT-20261204 (s47.hive.LureDebt): the debt's lure leaves one more dry line: it came back, and how near
			FString DebtOps;
			if (S47HiveAuthor::DebtToldFor(E, &DebtOps, nullptr))
			{
				M->Story->ConsoleLog(DebtOps, FMath::Fmod(FMath::Max(0., Now), 86400.));
				UE_LOG(LogTemp, Display, TEXT("S47: hive debt: night %d the lure's return on the OPS console: %s"), Night, *DebtOps);
			}
		}
		// OUT-AIRS-20261204 (s47.signal.OutAirs): on the air with the player out: the truck's radio or the carried walkie catches it
		if (bAir && E.Heard == ES47HiveHeard::None && !(Ear.OutHeard & B) && Ear.OutCount < S47Crosstalk::OutPerNight && S47Crosstalk::OutAirsOn()) // (already heard at SARO: not again out there)
		{
			const bool bOut = bPlayer && !FS47FieldRadio::InSaroBuilding(M) && FVector2D::Distance(Player, FVector2D(S47StrikeField::SaroX, S47StrikeField::SaroZ)) > S47Crosstalk::OutMinM;
			const bool bDriving = M->World && M->World->bDriving && M->World->CabDrive();
			const bool bWalkie = M->FieldRadio.IsValid() && M->FieldRadio->Owned() && !M->FieldRadio->LeftOut();
			bool bHeld = FS47WeekCase::Holds(M) || FS47WeekCase::HoldsFarm(M) || FS47ScriptPlayer::Busy(M) || S47Cryptid::Quiet();
			if (bDriving && M->CarRadio.IsValid() && M->CarRadio->bOn && M->Radio.IsValid())
			{
				// never over the truck radio's own programme mid-sentence: a host's or a caller's line being said
				const TSharedPtr<FS47Station>* St = M->Radio->Stations.Find(M->CarRadio->Station);
				if (St && St->IsValid() && (*St)->Queue.Num() > 0 && (*St)->Seg().Kind == TEXT("talk") && ((*St)->HostStatus().bPlaying || (*St)->CallerStatus().bPlaying)) bHeld = true;
			}
			if (bWalkie && (M->FieldRadio->DaleSpeaking() || M->FieldRadio->Hailing() || M->FieldRadio->Transmitting())) bHeld = true;
			const S47Crosstalk::EOutVia Via = S47Crosstalk::OutVia(true, Week, bAir, bOut, bDriving, bWalkie, bHeld, false, Ear.OutCount);
			if (Via == S47Crosstalk::EOutVia::Truck || Via == S47Crosstalk::EOutVia::Walkie)
			{
				FString Why;
				Ear.OutHeard |= B; // (tried once either way; only one really heard spends the night's allowance)
				if (S47Crosstalk::OutAir(M, *this, E, false, Why)) ++Ear.OutCount;
				else UE_LOG(LogTemp, Display, TEXT("S47: crosstalk out: night %d slot %d not heard (%s)"), Night, E.Slot, *Why);
			}
		}
		// gone by, never caught, while the player was in the station to hear it: let pass
		if (Now >= E.EndClock && !(Ear.Ended & B))
		{
			Ear.Ended |= B;
			if (E.Heard == ES47HiveHeard::None && (Ear.Seen & B))
			{
				S47Hive::NoteEmission(E.Slot, ES47HiveHeard::Ignored);
				UE_LOG(LogTemp, Display, TEXT("S47: crosstalk: night %d slot %d went by uncaught (ignored)"), Night, E.Slot);
			}
			// HOOK-WAITS-20261203 (s47.hive.HookWaits): an uncaught lure still gives tonight's place: a wide circle from its OPS line's
			// bearing, and its hook waits there for the player as a caught one's does (after a Continue: its circle already pencilled)
			FVector2D WideTo; FString WideTarget;
			if (S47Crosstalk::WideCircle(bHookWaits, E.bLure, Week, E.bBearing, E.bAtSaro, E.Heard, (Ear.OpsLogged & B) != 0) && Places && Now <= PromiseEnd(E) && CrosstalkTarget(E, WideTo, WideTarget))
			{
				const double Spread = S47Crosstalk::WideSpread(S47Crosstalk::Shape(E, Week).SpreadDeg);
				bool bWide = Places->NoteCircle(FS47Places::NoteCrosstalk, WideTarget, WideTo.X, WideTo.Y, Now, DayNumber, Spread, FMath::Max(3600., PromiseEnd(E) - Now));
				if (!bWide) for (const FS47Places::FBearing& Was : Places->Bearings()) bWide |= Was.Why == FS47Places::NoteCrosstalk && Was.Day == DayNumber && Was.Target == WideTarget;
				if (bWide)
				{
					Ear.Wide |= B;
					if (S47Tension::PromisesOn()) Ear.Promised |= B;
					UE_LOG(LogTemp, Display, TEXT("S47: hook waits: night %d the lure went by uncaught; its OPS line's bearing is circled wide (%.0f degrees) toward %s, %s held for the player until %s"),
						Night, Spread, *WideTarget, E.ActId.IsNone() ? TEXT("nothing") : *E.ActId.ToString(), *S47Crosstalk::ClockWords(PromiseEnd(E)));
				}
			}
		}
		// TENSION-20261127 slice 2: a circled promise past its window with its act never come: let go (said once; the act may come again)
		if ((Ear.Promised & B) && !(Ear.PromiseSaid & B) && Now > PromiseEnd(E))
		{
			Ear.PromiseSaid |= B;
			if (!(Ear.PromisePlayed & B) && E.Heard != ES47HiveHeard::Followed)
				UE_LOG(LogTemp, Display, TEXT("S47: tension promise gone: night %d slot %d, %s, the player %s"), Night, E.Slot, *E.ActId.ToString(), (Ear.Arrived & B) ? TEXT("came but it could not start") : TEXT("never came"));
		}
		if (bAir && E.Heard == ES47HiveHeard::None && bReceiver && (Best < 0 || E.Strength > Tonight[Best].Strength)) Best = I;
		// followed: caught with a bearing, the player out where it pointed while its window is open, and its act there (a lure: arriving)
		// (HOOK-WAITS-20261203: an uncaught lure circled wide is followed as a caught one)
		if ((E.Heard == ES47HiveHeard::Caught || ((Ear.Wide & B) && E.Heard != ES47HiveHeard::Followed)) && Week >= 2 && E.bBearing && !E.bAtSaro && bPlayer && Now <= FMath::Max(E.ActClock + S47Crosstalk::FollowAfterS, PromiseEnd(E)))
		{
			FVector2D To; FString Target;
			if (!CrosstalkTarget(E, To, Target)) continue;
			const bool bWasHere = (Ear.Arrived & B) != 0; // FELT-0212
			const bool bInCircle = FVector2D::Distance(Player, To) <= S47Crosstalk::FollowM;
			if (bInCircle) Ear.Arrived |= B;
			if (bInCircle) S47NightShape::Arrived(Night, Now, Target, &To); // NIGHT-SHAPE-20261203: the player reached tonight's place (the Peak may begin)
			// (a lure: the drawing out is the act itself; HOOK-WAITS-20261203: a lure with a hook act has come only when its hook was shown)
			bool bShown = false;
			const int32 Act = E.ActId.IsNone() ? -1 : S47Hive::Find(E.ActId);
			for (int32 K = 0; K < Mind->Plan.Count && !bShown; ++K) bShown = Act >= 0 && Mind->Plan.Act[K] == Act && Mind->Plan.bShown[K];
			if (E.bLure && !E.ActId.IsNone()) bShown |= bHookWaits ? CrosstalkHookCame(E.ActId, Night) : S47HiveAuthor::ShownTonight(E.ActId, Night);
			const bool bCame = S47Crosstalk::LureCame(bHookWaits, E.bLure, !E.ActId.IsNone(), bShown);
			// TENSION-20261127 slice 2: the promise kept. A circled night happening that has not come is started here, now the player is in
			// its circle (the rhythm's rules as ever, PlayPromised); tried again every few seconds while it says not yet, until its window ends.
			const S47Tension::EPromise PromiseNow = S47Tension::PromiseStep(S47Tension::PromisesOn(), (Ear.Promised & B) != 0, bCame || (Ear.PromisePlayed & B) != 0, (Ear.Arrived & B) != 0, Now, PromiseEnd(E));
			if (PromiseNow == S47Tension::EPromise::Play && Happenings && LandHappening(E.ActId))
			{
				Ear.PromiseTry[E.Slot] -= Dt;
				if (Ear.PromiseTry[E.Slot] <= 0)
				{
					Ear.PromiseTry[E.Slot] = 8.;
					FString WhyNot;
					if (Happenings->PlayPromised(E.ActId.ToString(), WhyNot))
					{
						Ear.PromisePlayed |= B;
						UE_LOG(LogTemp, Display, TEXT("S47: tension promise kept: night %d slot %d, %s started at the player's arrival at %s"), Night, E.Slot, *E.ActId.ToString(), *Target);
					}
					else if (WhyNot != Ear.PromiseWhy[E.Slot])
					{
						Ear.PromiseWhy[E.Slot] = WhyNot;
						UE_LOG(LogTemp, Display, TEXT("S47: tension promise waits: night %d slot %d, %s at %s: %s"), Night, E.Slot, *E.ActId.ToString(), *Target, *WhyNot);
					}
				}
			}
			// FELT-0212 (s47.signal.ArrivalFelt): the arrival is always felt; an act that never comes leaves a trace to find
			const S47Crosstalk::EArrival Felt = S47Crosstalk::ArrivalDo(S47Crosstalk::ArrivalFeltOn(), bInCircle, bWasHere, bCame, (Ear.PromisePlayed & B) != 0, (Ear.ArriveAt[E.Slot] > 0 ? Now - Ear.ArriveAt[E.Slot] : 0.), (Ear.Traced & B) != 0);
			if (Felt == S47Crosstalk::EArrival::Arrive)
			{
				Ear.ArriveAt[E.Slot] = Now; Ear.ArrivalSaid |= B;
				if (M->UI && !S47Crosstalk::ArrivalQuietOn()) M->UI->Toast(S47Crosstalk::ArrivalToast(), 6); // HORROR-MEMORY: quiet, the carrier keys and nothing more
				if (M->Audio)
				{
					// the carrier keyed in the ears a moment, its own pattern, as the receiver had it; and the set's crackle under it
					const S47Crosstalk::FShape Sh = S47Crosstalk::Shape(E, Week);
					S47Crosstalk::Marks(E.Pattern, Sh.Period, 1.f, 1e-3, FMath::Min(3., Sh.Period * 2.2), [this](const S47SignalBasis::FSound& X) { M->Audio->Beep(X.Hz, X.Len, .07f, float(X.At), X.Wave); });
					FS47Sound Crack; Crack.Gain = .3f; Crack.Rate = .85f; M->Audio->Sfx(M->Audio->Or(TEXT("radio_crackle_short"), TEXT("click")), Crack);
				}
				S47Rumble::Pulse(M, .4f, .9f, S47Rumble::Low);
				UE_LOG(LogTemp, Display, TEXT("S47: crosstalk felt: night %d slot %d, the player reached %s (%s)"), Night, E.Slot, *Target, bCame ? TEXT("its act has come") : TEXT("its act not yet"));
			}
			else if (Felt == S47Crosstalk::EArrival::Trace)
			{
				Ear.Traced |= B;
				bool bMarks = false;
				const bool bFree = FarmSite && !(FarmSite->Armed() && !FarmSite->Raked()) && !FarmSite->FieldVisit() && !FarmSite->VisitWantsGround();
				// HIVE-MARK3-20261203 (s47.hive.MarkRest): the Hive's fresh marks already lie here from the catch: they are the marks found
				if (FarmSite && Target != TEXT("crosstalk") && FarmSite->FreshAt(Target)) bMarks = true;
				// HOOK-WAITS-20261203: tonight's marks already stand here (the hook came before a Continue, or laid them): never a second
				else if (bHookWaits && FarmSite && S47Crosstalk::MarksStand(FarmSite->Armed(), FarmSite->SiteNight(), FarmSite->PlaceId(), Night, Target)) bMarks = true;
				else if (bFree && Target != TEXT("crosstalk") && EventPlaces && Director)
				{
					if (const FS47EventPlace* P = EventPlaces->Find(Target))
					{
						const FVector At = Director->LightPlacePoint(Target);
						if (!At.IsZero()) { S47CrosstalkMark2::Ground(M, FarmSite.Get(), Night, Seed()); FarmSite->Arm(Now, P->Id, P->Title, FS47EventPlaces::AreaOf(*P), At); bMarks = true; }
					}
				}
				else if (bFree && bInCircle && M->Player && M->World && !M->World->bDriving)
				{
					// out on the land where it pointed: beside the player, a few metres on, the open ground found by the marks themselves
					const FS47Cam Cam = FS47Cam::Of(M->Player.Get());
					const FVector Ahead = FVector(Cam.Forward.X, 0, Cam.Forward.Z).GetSafeNormal();
					S47CrosstalkMark2::Ground(M, FarmSite.Get(), Night, Seed());
					FarmSite->Arm(Now, TEXT("crosstalk"), TEXT("where the carrier pointed"), M->World->Area, FVector(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z) + Ahead * 9.);
					bMarks = true;
				}
				const FString Key = FString::Printf(TEXT("crosstalk-trace-%d-%d"), Night, E.Slot);
				// HORROR-MEMORY-20261202 (s47.signal.ArrivalQuiet): quiet, the marks are found with the lamp and say themselves
				const bool bQuietArrival = S47Crosstalk::ArrivalQuietOn();
				const FString Wait = S47Crosstalk::TraceRecord(S47Script::PlayerClock(Now), bMarks, bQuietArrival);
				if (!HasFinding(Key) && !Wait.IsEmpty()) RecordEvidence(Key, Wait);
				if (bMarks && bInCircle && M->UI && !bQuietArrival) M->UI->Toast(S47Crosstalk::TraceToast(), 7);
				if (bInCircle && !bQuietArrival) S47Rumble::Pulse(M, .3f, .6f, S47Rumble::Low);
				UE_LOG(LogTemp, Display, TEXT("S47: crosstalk felt: night %d slot %d, its act never came at %s: %s"), Night, E.Slot, *Target, bMarks ? TEXT("the marks left there") : TEXT("a field record of the wait"));
			}
			if ((Ear.Arrived & B) && bCame)
			{
				S47Hive::NoteEmission(E.Slot, ES47HiveHeard::Followed);
				if (M->UI && !(Ear.ArrivalSaid & B) && !S47Crosstalk::ArrivalQuietOn()) M->UI->Toast(S47Crosstalk::ArrivalToast(), 6); // (FELT-0212: said at the arrival already; HORROR-MEMORY: never when quiet)
				// CROSSTALK-NODALE-20261203: never with s47.crosstalk.NoDaleLines (no recorded take)
				if (const int32 FollowLine = S47Crosstalk::DaleFollowLine(S47Crosstalk::NoDaleLinesOn(), Ear.bFollowSaid); FollowLine >= 0 && M->FieldRadio && M->FieldRadio->HearsDaleNow()) { Ear.bFollowSaid = true; M->FieldRadio->Message(S47Crosstalk::DaleLine(FollowLine)); }
				UE_LOG(LogTemp, Display, TEXT("S47: crosstalk: night %d slot %d followed out to %s"), Night, E.Slot, *Target);
			}
		}
		// HIVE-AUTHOR-20261203 (s47.signal.LureHook2): weeks 3-4, at a followed lure's place and its act has not come for 3 to 6 minutes
		// of the clock: a craft passes over, silent, then the whoosh; the marks are left where it was (once a week)
		if (E.bLure && (Ear.Arrived & B) && Ear.ArriveAt[E.Slot] > 0 && !(Ear.Hooked2 & B) && bPlayer && Week >= 3 && S47HiveAuthor::LureHook2On())
		{
			FVector2D To; FString Target;
			const bool bInCircle = CrosstalkTarget(E, To, Target) && FVector2D::Distance(Player, To) <= S47Crosstalk::FollowM;
			const bool bActCame = (Ear.PromisePlayed & B) != 0 || (!E.ActId.IsNone() && S47HiveAuthor::ShownTonight(E.ActId, Night));
			const bool bBusy = (Taken && Taken->Busy()) || (Happenings && Happenings->EventOn()) || (Director && !Director->ActiveEvent().IsEmpty()) || S47HiveAuthor::CraftBusy();
			if (bInCircle && S47HiveAuthor::Hook2Due(true, Week, S47HiveAuthor::Live().Hook2Weeks, Now, Ear.ArriveAt[E.Slot], E.ActClock, S47HiveAuthor::Hook2Wait(Seed(), Night), bActCame, FS47Happenings::NightHour(Now), bBusy))
			{
				Ear.Hooked2 |= B;
				if (S47HiveAuthor::StartPass(M, Night, Week))
				{
					const bool bFree = FarmSite && !(FarmSite->Armed() && !FarmSite->Raked()) && !FarmSite->FieldVisit() && !FarmSite->VisitWantsGround();
					// HOOK-WAITS-20261203: no second mark where its trace already left one, nor over tonight's marks
					const bool bMarkedHere = bHookWaits && ((Ear.Traced & B) || S47Crosstalk::MarksStand(FarmSite && FarmSite->Armed(), FarmSite ? FarmSite->SiteNight() : 0, FarmSite ? FarmSite->PlaceId() : FString(), Night, TEXT("crosstalk")));
					if (bFree && !bMarkedHere && M->Player && M->World && !M->World->bDriving)
					{
						const FS47Cam Cam = FS47Cam::Of(M->Player.Get());
						const FVector Ahead = FVector(Cam.Forward.X, 0, Cam.Forward.Z).GetSafeNormal();
						S47CrosstalkMark2::Ground(M, FarmSite.Get(), Night, Seed());
						FarmSite->Arm(Now, TEXT("crosstalk"), TEXT("where the carrier pointed"), M->World->Area, FVector(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z) + Ahead * 14.);
					}
				}
			}
		}
	}

	// week four: strong and direct, the control room's monitor speaker keys it off the receiver page too
	if (Best < 0 && Week >= 4 && bStation && !bReceiver && M->Audio)
	{
		int32 Loud = -1;
		for (int32 I = 0; I < Tonight.Num(); ++I) if (Now >= Tonight[I].StartClock && Now < Tonight[I].EndClock && Tonight[I].Heard == ES47HiveHeard::None && (Loud < 0 || Tonight[I].Strength > Tonight[Loud].Strength)) Loud = I;
		if (Loud >= 0 && Ear.RoomAudioWas >= 0 && AudioNow > Ear.RoomAudioWas && AudioNow - Ear.RoomAudioWas < .5)
		{
			const S47Crosstalk::FShape S = S47Crosstalk::Shape(Tonight[Loud], Week);
			S47Crosstalk::Marks(Tonight[Loud].Pattern, S.Period, S.Level, Ear.RoomAudioWas, AudioNow, [this](const S47SignalBasis::FSound& X) { M->Audio->Beep(X.Hz, X.Len, X.Gain * .45f, 0, X.Wave); });
		}
		Ear.RoomAudioWas = AudioNow;
	}
	else Ear.RoomAudioWas = -1;
	if (Best < 0) return;

	// at the receiver: the one on the air, its carrier against the dial, the hold that is the catch
	const FS47HiveEmission& E = Tonight[Best];
	const int32 K = E.Slot;const uint32 B = Bit(K);
	const bool bReacted = (Ear.Reacted & B) != 0;
	const S47Crosstalk::FShape S = S47Crosstalk::Shape(E, Week, bReacted && !bCautious);
	double At = S47Crosstalk::CarrierMhz(EffectiveProfile(*Job), Night, K, bReacted && bCautious ? S47Crosstalk::ShyKHz : 0.);
	const FS47Rx& Rx = M->Story->Rx;
	// HIVE-MARK-20261203 (s47.hive.Mark, TOTAL-PAKKE.md 2.4 A): its mark tonight; week 4, once, the carrier stands where the player's dial
	// already is as the TUNE page opens (the fourth is where you stand), never inside the card's own window (the job's skill unchanged)
	const S47HiveMark::FMark Mk = S47HiveMark::For(S47HiveMark::EChannel::TuneZoom, Night, Seed(), true, E.bLure);
	if (bTune && !Ear.bTuneWas && Mk.bShow && Mk.bOnPlayer && Ear.DialAt[K] <= 0. && Attention)
	{
		const FS47Profile Card = EffectiveProfile(*Job);
		const bool bClear = FMath::Abs(Rx.Frequency - Card.F) > FMath::Max(Card.Bw[0], Card.Bw[1]) / 2000. + FMath::Max(0., Card.FTol) + .004 && FMath::Abs(Rx.Frequency - S47SignalInstrument::NeighbourMhz(Card)) > .006;
		if (bClear && Rx.Frequency > S47Signal::FMin && Rx.Frequency < S47Signal::FMax && Attention->FeltSayOnce(TEXT("hivemark:dial")))
		{
			Ear.DialAt[K] = Rx.Frequency;
			UE_LOG(LogTemp, Display, TEXT("S47: hive mark: night %d slot %d the carrier stands on the operator's own dial (%.3f MHz)"), Night, K, Rx.Frequency);
		}
	}
	Ear.bTuneWas = bTune;
	if (Ear.DialAt[K] > 0.) At = Ear.DialAt[K];
	Ear.Mark = Mk;
	if (bTune && Mk.bShow && Mk.Stage != S47HiveMark::EStage::Three) S47HiveMark::NoteShown(S47HiveMark::EChannel::TuneZoom, Night);
	const double Close = bTune ? S47Crosstalk::Closeness(Rx.Frequency, At) : 0.;
	if (bTune && S47Crosstalk::OnIt(Rx.Frequency, At)) Ear.Hold[K] += Dt;
	else Ear.Hold[K] = FMath::Max(0., Ear.Hold[K] - Dt * .5);
	if (bAirForced) Ear.Hold[K] = 0; // TUNE-SHOTS-20261203: the picture test's carrier is never caught
	if (bTune && Close >= .5) Ear.Listened[K] += Dt;
	// the player listening to it: the hive hears it (week three answers)
	if (Ear.Listened[K] >= S47Crosstalk::ListenS && !(Ear.ListenSaid & B))
	{
		Ear.ListenSaid |= B;
		S47Hive::NotePlayerSignal(false, 1. + 2. * double(E.Strength));
		if (S.bReacts && !bReacted)
		{
			Ear.Reacted |= B;
			if (bCautious) Ear.Hold[K] = 0;
			if (M->UI) M->UI->Toast(bCautious ? TEXT("CROSSTALK / It slid off the dial as you came onto it. Find it again.") : TEXT("CROSSTALK / It keys faster now you are on it, and louder."), 6);
			UE_LOG(LogTemp, Display, TEXT("S47: crosstalk: night %d slot %d answers the listening (%s)"), Night, K, bCautious ? TEXT("slid off, a cautious mind") : TEXT("keys faster"));
		}
	}
	Ear.Slot = K; Ear.Mhz = At; Ear.Close = Close; Ear.Shape = S; Ear.Pattern = E.Pattern; Ear.bLocked = Ear.Hold[K] >= S.HoldS;
	{
		S47Crosstalk::FLive L; L.bSet = true; L.Mhz = At; L.Level = S.Level; L.bKeyed = S47Crosstalk::Keyed(E.Pattern, S.Period, AudioNow);
		// HIVE-MARK-20261203: what the TUNE zoom, the waterfall and the TUNED figure draw of the mark
		L.bHive = true; L.Mark = Mk; L.KeyT = AudioNow; L.Night = Night; L.bKeyedSoon = S47Crosstalk::Keyed(E.Pattern, S.Period, AudioNow + .6); L.bOnDial = Ear.DialAt[K] > 0.;
		if (bTune && S47Crosstalk::OnIt(Rx.Frequency, At))
		{
			const S47HiveMark::FMark Fig = S47HiveMark::For(S47HiveMark::EChannel::Readout, Night, Seed(), true, E.bLure);
			L.bFalseDigit = Fig.bShow && Fig.Stage == S47HiveMark::EStage::FourthFirst;
			if (L.bFalseDigit) S47HiveMark::NoteShown(S47HiveMark::EChannel::Readout, Night);
		}
		// the operator looked at it (TUNE open, its carrier near the dial for a few seconds): the Hive leans on this channel
		// HORROR-CRIT3-20261203 (s47.hive.HonestNotice): only the zoom open with the mark drawn on it, 2 s without a break
		if (S47HiveMark::HonestNoticeOn())
		{
			if (S47HiveMark::SeenFor(Ear.MarkSeen, bTune && Mk.bShow && Mk.Stage != S47HiveMark::EStage::Three && S47Crosstalk::MarkDrawnNow(), Dt, S47HiveMark::TuneSeenS))
				S47HiveMark::NoteNoticed(S47HiveMark::EChannel::TuneZoom, Night);
		}
		else if (bTune && Mk.bShow && Mk.Stage != S47HiveMark::EStage::Three && Ear.Listened[K] >= 3.) S47HiveMark::NoteNoticed(S47HiveMark::EChannel::TuneZoom, Night);
		S47Crosstalk::SetLive(L);
	}
	if (!Ear.bLocked) return;

	// caught: the hive told, the record on the monitor reel, the bearing's circle, the mark with Dr. Ward, Dale
	Ear.Hold[K] = 0; // REVIEW5-20261125: the hold is spent on this catch
	S47Hive::NoteEmission(K, ES47HiveHeard::Caught);
	S47Hive::NotePlayerSignal(false, 2.);
	int32 All = 0, ThisWeek = 0, Bearing = 0, Lures = 0;
	for (const TPair<FString, FString>& F : Findings)
	{
		const int32 N = S47Crosstalk::NightOfRecord(F.Key);
		if (N <= 0) continue;
		++All;
		const int32 W = S47Crosstalk::WeekOf(N);
		ThisWeek += W == Week ? 1 : 0; Bearing += W >= 2 ? 1 : 0; Lures += F.Key.EndsWith(FString::Printf(TEXT("_s%d"), S47HiveCore::MaxPlan)) ? 1 : 0;
	}
	bool bCircled = false;
	FVector2D To; FString Target;
	// TENSION-20261127 slice 2: circled only when it can be kept (a lure, a scenario at its real place, a night happening out there);
	// otherwise the bearing stays in the notebook (CaughtToast says so). Off: every bearing circled, as before.
	const bool bTarget = S.bBearing && Places && CrosstalkTarget(E, To, Target);
	const bool bKeep = S47Tension::Keepable(S47Tension::PromisesOn(), E.bLure, bTarget && Target != TEXT("crosstalk"), LandHappening(E.ActId));
	// FELT-0212 (s47.signal.CrosstalkCross): once a bearing has been circled, a wedge from SARO to be crossed, not a ready circle
	// (review: gated on a CROSSTALK circle really pencilled before, FS47Places::CrosstalkCircled; a wedge that cannot be drawn falls back
	// to the circle, so nothing is lost)
	const bool bWedgeMode = Places && S47Crosstalk::WedgeNow(S47Crosstalk::CrossOn(), Week, Places->CrosstalkCircled() ? 1 : 0);
	bool bWedged = false;
	if (bTarget && bKeep && bWedgeMode) bWedged = Places->CrosstalkWedge(Target, To.X, To.Y, S.SpreadDeg, Now, DayNumber);
	if (bTarget && bKeep && !bWedged)
		bCircled = Places->NoteCircle(FS47Places::NoteCrosstalk, Target, To.X, To.Y, Now, DayNumber, S.SpreadDeg, FMath::Max(3600., E.ActClock + S47Crosstalk::FollowAfterS - Now));
	if (bWedged) Ear.Wedged |= B;
	if (bWedged && S47Tension::PromisesOn()) Ear.Promised |= B; // (the act is held for the player out there as for a circle, WedgeHoldS longer)
	if (bCircled && S47Tension::PromisesOn())
	{
		Ear.Promised |= B;
		UE_LOG(LogTemp, Display, TEXT("S47: tension promise: night %d slot %d, %s circled at %s, held for the player until %s"), Night, K, E.ActId.IsNone() ? TEXT("lure") : *E.ActId.ToString(), *Target, *S47Crosstalk::ClockWords(PromiseEnd(E)));
	}
	else if (bTarget && !bKeep) UE_LOG(LogTemp, Display, TEXT("S47: tension promise: night %d slot %d, %s not circled (nothing that can be kept there), the bearing in the notebook"), Night, K, *E.ActId.ToString());
	// HIVE-MARK3-20261203 (s47.hive.MarkRest; TOTAL-PAKKE.md 2.4 G, 8.4): week 3, a lure caught with its place out on the land: the marks
	// lie there fresh from the catch, laid as the mark (the fourth first), before anything has landed; a player who goes early finds them
	if (S47HiveMark::RestOn() && bTarget && FarmSite && EventPlaces && Director && S47HiveMark::FreshBefore(S47HiveMark::StageFor(Night), E.bLure, Target != TEXT("crosstalk")))
	{
		// (never over a site with anything standing: armed, raked, a week case's or a landing's, nor a field visit)
		const bool bHmFree = S47HiveMark::FreshMayArm(FarmSite->Armed(), FarmSite->FieldVisit(), FarmSite->VisitWantsGround());
		const FS47EventPlace* HmPlace = bHmFree ? EventPlaces->Find(Target) : nullptr;
		const FVector HmAt = HmPlace ? Director->LightPlacePoint(Target) : FVector::ZeroVector;
		if (HmPlace && !HmAt.IsZero() && S47HiveMark::ForAct(S47HiveMark::EChannel::Ground, Night, Seed(), true).bShow)
		{
			S47CrosstalkMark2::Ground(M, FarmSite.Get(), Night, Seed());
			if (FarmSite->ArmFresh(Now, HmPlace->Id, HmPlace->Title, FS47EventPlaces::AreaOf(*HmPlace), HmAt))
				UE_LOG(LogTemp, Display, TEXT("S47: hive mark: night %d the marks lie fresh at %s from the catch, before the act"), Night, *Target);
		}
	}
	const FString Id = S47Crosstalk::RecordId(Night, K);
	if (!HasFinding(Id)) RecordEvidence(Id, S47Crosstalk::RecordText(E, S, Now, At));
	const int32 Marks = S47Crosstalk::MarksFor(ThisWeek), Counted = Marks > 0 ? NoteStanding(Marks) : 0;
	if (M->UI)
	{
		const FString Said = StandingSaid(Marks, Counted);
		// HORROR-CRIT3-20261203 (s47.hive.QuietToasts): the catch's own toast once in a save, then the pencil circle says it (the standing
		// mark, when there is one, is still said)
		const bool bCatchSaid = bWedged || S47Crosstalk::SayOnce(Attention.Get(), TEXT("crosstalk_caught"));
		if (bCatchSaid) M->UI->Toast((bWedged ? S47Crosstalk::WedgeToast(E.BearingDeg, S.SpreadDeg) : S47Crosstalk::CaughtToast(S, E.BearingDeg, bCircled)) + (Said.IsEmpty() ? FString() : TEXT(" ") + Said), 7);
		else if (!Said.IsEmpty()) M->UI->Toast(Said, 6);
	}
	// FELT-0212 (s47.signal.CrosstalkCross): the catch felt at the receiver: the carrier keyed loud once, the needle pinned, a tick
	if (S47Crosstalk::CrossOn())
	{
		if (M->Audio) S47Crosstalk::Marks(E.Pattern, S.Period, 1.f, 1e-3, FMath::Min(2.5, S.Period * 1.6), [this](const S47SignalBasis::FSound& X) { M->Audio->Beep(X.Hz, X.Len, .09f, float(X.At), X.Wave); });
		SwingUntil = FPlatformTime::Seconds() + 1.8; SwingMhz = At;
		S47Rumble::Pulse(M, .5f, .2f, S47Rumble::Tick);
	}
	if (M->FieldRadio && M->FieldRadio->HearsDaleNow())
	{
		// CROSSTALK-NODALE-20261203: none with s47.crosstalk.NoDaleLines (line 2 is the lure's, s47.signal.LureMask's keyed-as-lure path)
		const int32 Line = S47Crosstalk::DaleCatchLine(S47Crosstalk::NoDaleLinesOn(), All, bCircled, Bearing, S47HiveAuthor::KeysAsLure(E), Lures);
		if (Line >= 0) M->FieldRadio->Message(S47Crosstalk::DaleLine(Line));
	}
	UE_LOG(LogTemp, Display, TEXT("S47: crosstalk: caught night %d slot %d at %.3f MHz (%s, week %d)%s; standing %d of %d"), Night, K, At, S47Hive::PatternName(E.Pattern), Week,
		bCircled ? *FString::Printf(TEXT(", circled toward %s"), *Target) : S.bBearing ? TEXT(", bearing in the record") : TEXT(", no bearing"), Counted, Marks);
	Ear.Slot = -1; LiveRec.bSet = false;
	M->RequestAutosave();
}

// ---------------------------------------------------------------- the self-test (pure, bounded)

bool S47Crosstalk::SelfTest(TArray<FString>& Lines)
{
	using namespace S47CrosstalkLocal;
	bool bOk = true;
	const auto Check = [&Lines, &bOk](bool bPass, const TCHAR* What)
	{
		Lines.Add(FString::Printf(TEXT("S47: %s crosstalk: %s"), bPass ? TEXT("PASS") : TEXT("FAIL"), What));
		bOk &= bPass;
	};
	// 1. the week shapes it
	{
		FS47HiveEmission E; E.bBearing = true; E.BearingDeg = 212; E.DistanceM = 1400;
		FShape W[4];
		static constexpr float Str[4] = { .2f, .45f, .65f, .9f };
		for (int32 I = 0; I < 4; ++I) { E.Strength = Str[I]; W[I] = Shape(E, I + 1); }
		FS47HiveEmission Over = E; Over.bAtSaro = true; Over.bBearing = false;
		const FShape Q = Shape(E, 3, true);
		Check(!W[0].bBearing && W[1].bBearing && W[2].bBearing && W[3].bBearing && !Shape(Over, 4).bBearing
			&& W[0].Level < W[3].Level && W[0].Level <= .3f && W[3].Level >= .8f
			&& W[0].HoldS > W[1].HoldS && W[1].HoldS > W[2].HoldS && W[2].HoldS > W[3].HoldS
			&& W[1].SpreadDeg > W[2].SpreadDeg && W[2].SpreadDeg > W[3].SpreadDeg && W[0].SpreadDeg == 0.
			&& !W[0].bReacts && !W[1].bReacts && W[2].bReacts && !W[3].bReacts && W[3].bStrong && !W[2].bStrong
			&& FMath::IsNearlyEqual(Q.Period, W[2].Period * .5) && Q.Level > W[2].Level,
			TEXT("week one faint with no bearing and the longest hold; week two a bearing; week three answers the listening (quicker and louder when bold); week four strong, heard off the page, the narrowest circle; overhead never has a bearing"));
		bool bWeeks = WeekOf(1) == 1 && WeekOf(0) == 0;
		for (int32 N = 1; N <= 30; ++N) bWeeks &= WeekOf(N) >= 1 && WeekOf(N) <= 4 && (N == 1 || WeekOf(N) >= WeekOf(N - 1));
		Check(bWeeks && WeekOf(30) == 4, TEXT("the week is the hive's phase, one to four over the month"));
	}
	// 2. its carrier: past every card's window, away from the neighbour, in the receiver's range, the same every time
	{
		bool bPast = true, bSame = true, bShift = true;
		for (const FS47Observing::FRun& R : FS47Observing::Runs())
		{
			const FS47Profile& P = R.P;
			for (int32 Slot = 0; Slot < Slots; ++Slot)
			{
				const double At = CarrierMhz(P, 12, Slot), N = S47SignalInstrument::NeighbourMhz(P);
				bPast &= FMath::Abs(At - P.F) > FMath::Max(P.Bw[0], P.Bw[1]) / 2000. + P.FTol && At >= S47Signal::FMin && At <= S47Signal::FMax && FMath::Abs(At - N) >= .005;
				bSame &= At == CarrierMhz(P, 12, Slot);
				bShift &= FMath::Abs(CarrierMhz(P, 12, Slot, ShyKHz) - At) * 1000. >= CatchKHz;
			}
		}
		Check(bPast && bSame && bShift, TEXT("its carrier stands past each card's widest band and tolerance (never on a take), off the neighbour's key, in range, the same every call; a cautious slide moves it off the dial"));
		Check(OnIt(1420.430, 1420.4322) && !OnIt(1420.430, 1420.4330) && Closeness(1420.43, 1420.43) == 1. && Closeness(1420.43, 1420.436) < .5 && Closeness(1420.43, 1420.432) > Closeness(1420.43, 1420.434),
			TEXT("the dial catches it within 2.5 kHz; the search layer's closeness grows as the dial nears it"));
	}
	// 3. the key by pattern: each its own, the marks and the key agree, bounded
	{
		int32 Count[5] = {}; bool bAgree = true, bBound = true;
		for (int32 P = 0; P < 5; ++P)
		{
			const ES47HivePattern Pt = ES47HivePattern(P);
			const double Per = BasePeriod(Pt);
			Marks(Pt, Per, 1.f, 0., 30., [&](const S47SignalBasis::FSound& X)
			{
				++Count[P];
				bAgree &= Keyed(Pt, Per, X.At + X.Len * .5) && X.Gain > 0.f && X.Hz > 300.f;
			});
			int32 Odd = 0; Marks(Pt, Per, 1.f, 0., 4000., [&Odd](const S47SignalBasis::FSound&) { ++Odd; });
			bBound &= Odd == 0;
		}
		Check(bAgree && bBound && Count[0] != Count[1] && Count[1] != Count[2] && Count[2] != Count[3] && Count[3] != Count[4] && Count[4] >= 29,
			TEXT("survey, sample, listen, retrieve and lure key their own rhythms; the marks and the key agree; more than an hour at once gives nothing"));
	}
	// 4. the words and the evidence's cap
	{
		FS47HiveEmission E; E.bBearing = true; E.BearingDeg = 47; E.Strength = .2f; E.Pattern = ES47HivePattern::Sample;
		const FString W1 = RecordText(E, Shape(E, 1), 23 * 3600. + 41 * 60., 1420.437), W2 = RecordText(E, Shape(E, 2), 86400. + 60., 1420.437);
		const bool bWords = W1.StartsWith(TEXT("CROSSTALK, 23:41 MST.")) && W1.Contains(TEXT("No bearing")) && W2.Contains(TEXT("Bearing 048")) && W2.Contains(TEXT("00:01"))
			&& !W1.Contains(TEXT("taken")) && !W2.Contains(TEXT("taken")) && OnAirToast(Shape(E, 1), 1420.437).Contains(TEXT("no bearing")) && OnAirToast(Shape(E, 2), 0.).Contains(TEXT("on TUNE")) && CaughtToast(Shape(E, 2), 200, true).Contains(TEXT("circled"));
		bool bDale = true;
		for (int32 I = 0; I < 4; ++I) { const FString L(DaleLine(I)); bDale &= L.StartsWith(TEXT("DALE: ")) && L.Len() < 140 && !L.Contains(TEXT("taken")); }
		int32 Given = 0; for (int32 Before = 0; Before < 6; ++Before) Given += MarksFor(Before);
		// CROSSTALK-NODALE-20261203: with s47.crosstalk.NoDaleLines no line is ever queued, whatever the catch; 0 as before
		bool bNoDale = true, bOldDale = true;
		for (int32 Caught = 0; Caught < 3; ++Caught) for (const bool bCirc : { false, true }) for (int32 Brg = 0; Brg < 2; ++Brg) for (const bool bLureKey : { false, true }) for (int32 Lu = 0; Lu < 2; ++Lu)
		{
			bNoDale &= DaleCatchLine(true, Caught, bCirc, Brg, bLureKey, Lu) == -1;
			bOldDale &= DaleCatchLine(false, Caught, bCirc, Brg, bLureKey, Lu) == (Caught == 0 ? 0 : bCirc && Brg == 0 ? 1 : bLureKey && Lu == 0 ? 2 : -1);
		}
		bNoDale &= DaleFollowLine(true, false) == -1 && DaleFollowLine(true, true) == -1;
		bOldDale &= DaleFollowLine(false, false) == 3 && DaleFollowLine(false, true) == -1;
		Check(bNoDale && bOldDale, TEXT("s47.crosstalk.NoDaleLines: none of Dale's four unrecorded CROSSTALK lines is ever queued (the lure's line 2 too); 0: first catch, bearing, lure, followed as before"));
		Check(bWords && bDale && Given == CapMarks && MarksFor(0) == 1 && MarksFor(CapMarks) == 0 && NightOfRecord(RecordId(17, 3)) == 17 && NightOfRecord(TEXT("crosstalkx")) == 0 && NightOfRecord(TEXT("carrier_saro")) == 0,
			TEXT("the record in the station's words (no bearing in week one, never a 47); Dale's four short lines; one standing mark a catch, at most two a week; the record's id says its night"));
		const FVector2D Far = PointAt(90, 1e9), Near = PointAt(0, 10);
		Check(S47OpenLand::InRim(Far.X, Far.Y) && S47OpenLand::InRim(Near.X, Near.Y) && Near.Y < S47StrikeField::SaroZ - 100 && FMath::IsNearlyEqual(Near.X, S47StrikeField::SaroX, 1.),
			TEXT("a bearing's place: north is up the road-local Z, at least 150 m out, always on the land"));
	}
	// 5. through the hive: caught, followed, ignored noted once each; an act's real place is where it points; the switches
	{
		const S47Hive::FLiveHold LiveAsItWas; // REVIEW5-20261125: the live game's hive (mind, seed, queues, places) back after, its game side untouched
		const S47AlienAgenda::FTestHold AgendaOn(1, 1);
		const S47Hive::FTestHold HiveOn(1, 1);
		const int32 Was = ForceOn;
		ForceOn = 1;
		bool bNotes = false, bPlace = false, bWeekOne = true, bSeen = false;
		S47Hive::Begin(5150, S47J::FObj());
		for (int32 Night = 1; Night <= 27 && !(bNotes && bPlace); ++Night)
		{
			S47Hive::Plan(Night);
			const TArray<FS47HiveEmission> Em = S47Hive::TonightEmissions();
			for (const FS47HiveEmission& E : Em) if (WeekOf(Night) == 1 && !E.bLure) { bSeen = true; bWeekOne &= !Shape(E, 1).bBearing && E.Strength <= .3f; }
			if (!bNotes && Em.Num() > 0)
			{
				const int32 Slot = Em[0].Slot;
				const auto HeardNow = [Slot]() { for (const FS47HiveEmission& X : S47Hive::TonightEmissions()) if (X.Slot == Slot) return X.Heard; return ES47HiveHeard::None; };
				S47Hive::NoteEmission(Slot, ES47HiveHeard::Caught); const bool bC = HeardNow() == ES47HiveHeard::Caught;
				S47Hive::NoteEmission(Slot, ES47HiveHeard::Followed); const bool bF = HeardNow() == ES47HiveHeard::Followed;
				S47Hive::NoteEmission(Slot, ES47HiveHeard::Ignored); const bool bI = HeardNow() == ES47HiveHeard::Ignored;
				bNotes = bC && bF && bI;
			}
			for (const FS47HiveEmission& E : Em)
			{
				if (bPlace || E.bAtSaro || E.ActId.IsNone()) continue;
				S47Hive::SetActPlace(Night, E.ActId, 900., 1200., TEXT("test_place"));
				for (const FS47HiveEmission& X : S47Hive::TonightEmissions()) if (X.Slot == E.Slot)
				{
					const double Want = FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(900. - S47StrikeField::SaroX, -(1200. - S47StrikeField::SaroZ))) + 360., 360.);
					bPlace = X.PlaceId == TEXT("place:test_place") && FMath::Abs(X.BearingDeg - Want) < 1e-6 && FMath::IsNearlyEqual(X.DistanceM, FVector2D(900. - S47StrikeField::SaroX, 1200. - S47StrikeField::SaroZ).Size(), 1e-3);
				}
				S47Hive::SetActPlace(Night + 1, E.ActId, 0., 0., TEXT("next_night")); // (a new night clears tonight's)
				for (const FS47HiveEmission& X : S47Hive::TonightEmissions()) if (X.Slot == E.Slot) bPlace &= X.PlaceId != TEXT("place:test_place");
			}
		}
		Check(bNotes, TEXT("caught at the receiver, followed out to its bearing and let pass are each noted to the hive and read back on its emission"));
		Check(bPlace, TEXT("an act's real place (S47Hive::SetActPlace) is where its emission points, before the trail and the seed; another night's place is not tonight's"));
		Check(bSeen && bWeekOne, TEXT("the hive's week-one emissions are faint and the receiver takes no bearing from them"));
		const bool bOn = On();
		ForceOn = 0; const bool bOff = !On();
		ForceOn = 1;
		bool bHiveOff = false;
		{ const S47Hive::FTestHold HiveOff(0); bHiveOff = !On() && S47Hive::TonightEmissions().IsEmpty(); }
		ForceOn = Was;
		Check(bOn && bOff && bHiveOff, TEXT("s47.signal.Crosstalk 0: nothing; s47.alien.Hive 0: nothing on the air and nothing to catch"));
	}
	// 6. HIVE-PLACES-20261201: every act a real place for its bearing, and the night's job signal as a leak
	{
		using namespace S47HiveCore;
		const auto Same = [](const TCHAR* L, const TCHAR* R) { return L && R && FCString::Strcmp(L, R) == 0; };
		// a happening with a place of its own: the bearing's place is the one its Begin arms it at (BeginPlace: the catalogue's Def->Place;
		// cinema_film's site at the cinema; room6_tv at the motel); one that comes where the player is has none
		const FS47EventPlaces C(nullptr);
		bool bFixed = true; int32 NFixed = 0;
		for (const FS47Happenings::FPlaceDef& D : FS47Happenings::PlaceDefs())
		{
			const TCHAR* At = FS47Happenings::FixedPlaceOf(D.Id);
			if (!D.Place || !*D.Place) { bFixed &= At == nullptr; continue; }
			bFixed &= Same(At, D.Place); ++NFixed;
		}
		bFixed &= Same(FS47Happenings::FixedPlaceOf(TEXT("cinema_film")), TEXT("cinema")) && Same(FS47Happenings::FixedPlaceOf(TEXT("room6_tv")), TEXT("motel")) && C.Find(TEXT("cinema")) && C.Find(TEXT("motel"))
			&& !FS47Happenings::FixedPlaceOf(TEXT("figure_near")) && !FS47Happenings::FixedPlaceOf(TEXT("hood_warm")) && !FS47Happenings::FixedPlaceOf(TEXT("road_flare"));
		Check(bFixed && NFixed == 8, TEXT("hive places: each happening with a place of its own (eight night places, the cinema, room 6) points where its own Begin fires it; road_flare and what comes to the player have none"));
		const bool bOld = PlaceClass(false, SNight, WLand, true, true) == EPlaceClass::Old && PlaceClass(false, SDirector, WAny, false, false) == EPlaceClass::Old && PlaceClass(false, SNight, WRoad, false, true) == EPlaceClass::Old;
		const bool bRules = PlaceClass(true, SScenario, WLand, true, true) == EPlaceClass::Old && PlaceClass(true, SNight, WSaro, true, false) == EPlaceClass::Old
			&& PlaceClass(true, SNight, WLand, true, true) == EPlaceClass::Fixed && PlaceClass(true, SNight, WLand | WSaro, false, true) == EPlaceClass::Land
			&& PlaceClass(true, SDirector, WRoad, false, false) == EPlaceClass::None && PlaceClass(true, SIndoor, WSaro | WTown, false, false) == EPlaceClass::None;
		Check(bOld && bRules, TEXT("hive places: switched off every act goes as before; on, a scenario and the station's own as before, its own place first, a land act one place of the land, the rest no bearing"));
		// a land act's one place: the same for the same seed, night and act, out on the land, never town, SARO, indoors or a held place
		const TArray<FString> NoHeld;
		bool bLand = true; TSet<FString> Seen;
		for (int32 Sd = 1; Sd <= 40; ++Sd) for (int32 N = 2; N <= 30; N += 4)
		{
			const FString Id = LandPlaceFor(C.All(), WLand, Sd, N, FName(TEXT("figure_near")), NoHeld);
			bLand &= !Id.IsEmpty() && Id == LandPlaceFor(C.All(), WLand, Sd, N, FName(TEXT("figure_near")), NoHeld);
			const FS47EventPlace* P = C.Find(Id);
			bLand &= P && !P->HasAny(ES47PlaceTrait::Town | ES47PlaceTrait::Saro | ES47PlaceTrait::Indoors | ES47PlaceTrait::People) && S47OpenLand::InRim(P->X, P->Z);
			if (P) { const double D = FVector2D::Distance(FVector2D(P->X, P->Z), FVector2D(S47StrikeField::SaroX, S47StrikeField::SaroZ)); bLand &= D >= LandMinM && D <= LandMaxM; }
			bLand &= LandPlaceFor(C.All(), WLand, Sd, N, FName(TEXT("figure_near")), TArray<FString>{ Id }) != Id;
			Seen.Add(Id);
		}
		bLand &= LandPlaceFor(C.All(), WSaro | WTown, 1, 3, FName(TEXT("phone_empty")), NoHeld).IsEmpty();
		Check(bLand && Seen.Num() >= 2, TEXT("hive places: a land act's place is one of the land's own, the same every call for its seed, night and act, never a place a mission holds; none for an act not out there"));
		// integration review (1 Dec, s47.spine.HoldPlace): night 21's beat holds the flat-top rock (farm_lights), so the hive's land place is never it
		{
			const TArray<FString> Spine21 = S47SpineBeats::PlacesTonight(true, S47SpineBeats::FState(), 21, true, false);
			const FS47EventPlace* Rock = C.Find(TEXT("saucer_rock"));
			const bool bRockFits = Rock && S47OpenLand::InRim(Rock->X, Rock->Z);
			bool bNever = Spine21.Contains(TEXT("saucer_rock")); bool bBites = false;
			for (int32 Sd = 1; Sd <= 300; ++Sd)
			{
				bBites |= LandPlaceFor(C.All(), WLand, Sd, 21, FName(TEXT("figure_near")), NoHeld) == TEXT("saucer_rock");
				const FString Id = LandPlaceFor(C.All(), WLand, Sd, 21, FName(TEXT("figure_near")), Spine21);
				bNever &= Id != TEXT("saucer_rock") && !Id.IsEmpty();
			}
			// (review: the rock must be in the land acts' reach, and drawn for some seed without the hold, or bNever proves nothing)
			const bool bInReach = Rock && FVector2D::Distance(FVector2D(Rock->X, Rock->Z), FVector2D(S47StrikeField::SaroX, S47StrikeField::SaroZ)) >= LandMinM
				&& FVector2D::Distance(FVector2D(Rock->X, Rock->Z), FVector2D(S47StrikeField::SaroX, S47StrikeField::SaroZ)) <= LandMaxM;
			Check(bRockFits && bInReach && bBites && bNever, TEXT("hive places: on night 21 the hive's land place is never the flat-top rock the spine beat's lights work over (it is drawn there for some seeds without the hold)"));
		}
		// the night's job signal as a leak: never week one, never the big nights or a week case's, from the seed alone, about a third
		int32 Eligible = 0, Leaks = 0; bool bWeek1 = true, bBig = true, bDet = true, bOffLeak = true, bCase = true;
		for (int32 Sd = 1; Sd <= 300; ++Sd) for (int32 N = 1; N <= 30; ++N)
		{
			const bool L = JobLeakNight(true, Sd, N);
			bDet &= L == JobLeakNight(true, Sd, N);
			bOffLeak &= !JobLeakNight(false, Sd, N);
			bCase &= !JobLeakNight(true, Sd, N, N, 0) && !JobLeakNight(true, Sd, N, 0, N);
			if (WeekOf(N) <= 1) bWeek1 &= !L;
			if (N == 13 || N == 16 || N == 25) bBig &= !L;
			else if (WeekOf(N) >= 2) { ++Eligible; Leaks += L ? 1 : 0; }
		}
		const double Rate = Eligible > 0 ? double(Leaks) / double(Eligible) : 0.;
		Check(bWeek1 && bBig && bDet && bCase && Rate > .28 && Rate < .42, *FString::Printf(TEXT("job leak: never in week one, never on nights 13, 16, 25 or a week case's night, the same for the same seed and night, %.2f of the rest"), Rate));
		Check(bOffLeak && !LeakAct(4, 3, FName(TEXT("landing")), 23.) && !LeakAct(12, 3, FName(TEXT("landing")), 23.) && !LeakAct(20, 4, FName(TEXT("siege")), 1.)
			&& !LeakAct(4, 1, FName(TEXT("field_visit")), 23.) && !LeakAct(12, 1, FName(TEXT("field_visit")), 21.5) && LeakAct(12, 1, FName(TEXT("field_visit")), 23.) && LeakAct(12, 2, FName(TEXT("site_visit")), 1.5)
			&& LeakAct(4, 1, FName(TEXT("windmill_knock")), 21.) && LeakAct(12, 2, FName(TEXT("windmill_knock")), 20.) && !LeakAct(9, 1, NAME_None, 23.),
			TEXT("job leak: switched off never; only tier one or two at any night; a near contact never before night 5 nor due before 22:00"));
		const double Act = 10. * 86400. + 1.5 * 3600.;
		Check(LeakMayPick(ES47HiveHeard::None, Act - 3600., Act) && LeakMayPick(ES47HiveHeard::Caught, Act + 600., Act) && !LeakMayPick(ES47HiveHeard::Ignored, Act - 3600., Act) && !LeakMayPick(ES47HiveHeard::None, Act + FollowAfterS + 1., Act)
			&& LeakCircles(true, Act, Act + 600.) && !LeakCircles(false, Act, Act + 600.) && !LeakCircles(true, Act + 601., Act + 600.),
			TEXT("job leak: never an emission let pass or one past its follow window; a tracked leak circles only with its emission and its window open"));
		// a land act's place meets what its own Begin asks (missing_person: far out; carcass: farm or open, never town, SARO or indoors), and
		// a circled place holds a draw only for its needs, its reach and its window
		bool bNeeds = true;
		const uint32 Far = uint32(ES47PlaceTrait::Far), OpenFarm = uint32(ES47PlaceTrait::Open | ES47PlaceTrait::Farm), NotCarcass = uint32(ES47PlaceTrait::Town | ES47PlaceTrait::Saro | ES47PlaceTrait::Indoors);
		for (int32 Sd = 1; Sd <= 40; ++Sd)
		{
			const FS47EventPlace* Mp = C.Find(LandPlaceFor(C.All(), WLand | WRoad, Sd, 9, FName(TEXT("missing_person")), NoHeld, Far, 0, 0));
			const FS47EventPlace* Cp = C.Find(LandPlaceFor(C.All(), WLand, Sd, 9, FName(TEXT("carcass")), NoHeld, 0, OpenFarm, NotCarcass));
			bNeeds &= Mp && Mp->Has(ES47PlaceTrait::Far) && Cp && Cp->HasAny(ES47PlaceTrait::Open | ES47PlaceTrait::Farm) && !Cp->HasAny(ES47PlaceTrait::Town | ES47PlaceTrait::Saro | ES47PlaceTrait::Indoors);
		}
		const uint32 Road = uint32(ES47PlaceTrait::Road | ES47PlaceTrait::Lot | ES47PlaceTrait::Open);
		bNeeds &= FS47Happenings::HiveSpotFits(Road | Far, Far, 0, 0, 300., 0., 100., 200.) && !FS47Happenings::HiveSpotFits(Road, Far, 0, 0, 300., 0., 100., 200.)
			&& !FS47Happenings::HiveSpotFits(Road | Far, 0, OpenFarm & ~uint32(ES47PlaceTrait::Open), 0, 300., 0., 100., 200.) && !FS47Happenings::HiveSpotFits(Road | Far, 0, 0, uint32(ES47PlaceTrait::Road), 300., 0., 100., 200.)
			&& !FS47Happenings::HiveSpotFits(Road | Far, 0, 0, 0, 900., 500., 100., 200.) && FS47Happenings::HiveSpotFits(Road | Far, 0, 0, 0, 400., 500., 100., 200.) && !FS47Happenings::HiveSpotFits(Road | Far, 0, 0, 0, 300., 0., 201., 200.);
		Check(bNeeds, TEXT("hive places: a land act's place is one its own Begin can use; a circled place holds a draw only within its needs, its reach and its window"));
		const FVector2D Mid = PointAt(135, 1500.);
		const double MidD = FVector2D::Distance(Mid, FVector2D(S47StrikeField::SaroX, S47StrikeField::SaroZ));
		bool bRange = !LeakFits(S47StrikeField::SaroX, S47StrikeField::SaroZ) && !LeakFits(1e7, 1e7) && LeakFits(Mid.X, Mid.Y) == (MidD >= LeakMinM && MidD <= LeakMaxM);
		for (const FS47EventPlace& P : C.All()) if (P.HasAny(ES47PlaceTrait::Saro)) bRange &= !LeakFits(P.X, P.Z) || FVector2D::Distance(FVector2D(P.X, P.Z), FVector2D(S47StrikeField::SaroX, S47StrikeField::SaroZ)) >= LeakMinM;
		FName LA; int32 LS = -1; FName LB; int32 LT = -1;
		const bool bSig = LeakOf(LeakSignature(FName(TEXT("windmill_knock")), 3), LA, LS) && LA == FName(TEXT("windmill_knock")) && LS == 3 && !LeakOf(TEXT("hive:x"), LB, LT) && !LeakOf(FString(), LB, LT) && !LeakOf(TEXT("pulse:a:1"), LB, LT);
		Check(bRange && bSig, TEXT("job leak: its place within the job's range (on the land, kept off SARO); its mark on the source reads back"));
		// words: plain, none of the banned
		const auto Clean = [](const FString& W)
		{
			const FString L = W.ToLower();
			for (const TCHAR* B : { TEXT("47"), TEXT("alien"), TEXT("ufo"), TEXT("saucer"), TEXT("abduct"), TEXT("silhouette"), TEXT("cable"), TEXT("thermos"), TEXT("the event") }) if (L.Contains(B)) return false;
			TArray<FString> Words; L.ParseIntoArrayWS(Words, TEXT(".,;:!?()/"));
			for (const FString& One : Words) for (const TCHAR* B : { TEXT("dale"), TEXT("grey"), TEXT("jeep"), TEXT("ford"), TEXT("colour") }) if (One == B) return false;
			return !W.Contains(FString::Chr(TCHAR(0x2014))); // (no long dash)
		};
		bool bWords = true;
		for (int32 Pt = 0; Pt < 5; ++Pt) { bWords &= Clean(LeakPacketLine(ES47HivePattern(Pt))) && Clean(LeakRecordText(ES47HivePattern(Pt), TEXT("the line shack"), Pt % 2 == 0)); }
		FS47HiveEmission NoWhere; NoWhere.bNoPlace = true; NoWhere.Strength = .5f;
		const FString NoText = RecordText(NoWhere, Shape(NoWhere, 2), 22 * 3600., 1420.43);
		bWords &= NoText.Contains(TEXT("no one place")) && !NoText.Contains(TEXT("Bearing 0")) && !Shape(NoWhere, 2).bBearing;
		Check(bWords, TEXT("hive places: the leak's packet line and record, and the no-place record, in plain words, none of the banned"));
	}
	// 7. HIVE-PLACES-20261201 through the hive: an act with no one place has no bearing; a place given replaces it; the switches
	{
		const S47Hive::FLiveHold LiveAsItWas;
		const S47AlienAgenda::FTestHold AgendaOn(1, 1);
		const S47Hive::FTestHold HiveOn(1, 1);
		const int32 Was = ForceOn, WasReal = ForceRealPlaces, WasLeak = ForceJobLeak;
		ForceOn = 1;
		bool bNone = false;
		S47Hive::Begin(5151, S47J::FObj());
		for (int32 Night = 8; Night <= 27 && !bNone; ++Night)
		{
			S47Hive::Plan(Night);
			const TArray<FS47HiveEmission> Em = S47Hive::TonightEmissions();
			for (const FS47HiveEmission& E : Em)
			{
				if (bNone || E.bAtSaro || E.ActId.IsNone() || E.bLure || !E.bBearing) continue;
				S47Hive::SetActNoPlace(Night, E.ActId);
				bool bNoBearing = false;
				for (const FS47HiveEmission& X : S47Hive::TonightEmissions()) if (X.Slot == E.Slot) bNoBearing = X.bNoPlace && !X.bBearing;
				S47Hive::SetActPlace(Night, E.ActId, 900., 1200., TEXT("test_place"));
				bool bBack = false;
				for (const FS47HiveEmission& X : S47Hive::TonightEmissions()) if (X.Slot == E.Slot) bBack = !X.bNoPlace && X.bBearing && X.PlaceId == TEXT("place:test_place");
				bNone = bNoBearing && bBack;
			}
		}
		ForceRealPlaces = 0; ForceJobLeak = 0;
		const bool bOffBoth = !RealPlacesOn() && !JobLeakOn();
		ForceRealPlaces = 1; ForceJobLeak = 1;
		const bool bOnBoth = RealPlacesOn() && JobLeakOn();
		ForceOn = 0;
		const bool bNeedsCrosstalk = !RealPlacesOn() && !JobLeakOn();
		ForceOn = Was; ForceRealPlaces = WasReal; ForceJobLeak = WasLeak;
		Check(bNone, TEXT("hive places: an act the game says has no one place has no bearing (said so in its record); a place given for it points there again"));
		Check(bOffBoth && bOnBoth && bNeedsCrosstalk, TEXT("hive places: s47.hive.RealPlaces and s47.hive.JobLeak 0: off (as before); both need CROSSTALK on"));
	}
	// 8. FELT-0212: crossing bearings (s47.signal.CrosstalkCross), the place remembers you (LandPlaceFor), the echo's words
	{
		// the wedge only from week two and only once a bearing has been circled; the switch off: the old circle every time
		const bool bWhen = !WedgeNow(true, 1, 3) && !WedgeNow(true, 2, 0) && WedgeNow(true, 2, 1) && WedgeNow(true, 4, 7) && !WedgeNow(false, 2, 1) && !WedgeNow(false, 4, 9);
		const int32 Was = ForceCross;
		ForceCross = 0; const bool bOff = !CrossOn();
		ForceCross = Was;
		Check(bWhen && bOff, TEXT("FELT cross: a wedge to cross only from week two, after the first bearing has been circled (the player learns the circle first); s47.signal.CrosstalkCross 0: the old circle at every catch"));
		// the words: plain, none of the banned, no 47 in a clock or a degree
		const auto Clean = [](const FString& W)
		{
			const FString L = W.ToLower();
			for (const TCHAR* B : { TEXT("47"), TEXT("alien"), TEXT("ufo"), TEXT("saucer"), TEXT("abduct"), TEXT("silhouette"), TEXT("cable"), TEXT("thermos"), TEXT("the event") }) if (L.Contains(B)) return false;
			TArray<FString> Words; L.ParseIntoArrayWS(Words, TEXT(".,;:!?()/"));
			for (const FString& One : Words) for (const TCHAR* B : { TEXT("dale"), TEXT("grey"), TEXT("jeep"), TEXT("ford"), TEXT("colour") }) if (One == B) return false;
			return !W.Contains(FString::Chr(TCHAR(0x2014)));
		};
		bool bWords = Clean(WedgeToast(147.2, 25)) && WedgeToast(147.2, 25).Contains(TEXT("148")) && Clean(WedgeRow(false)) && Clean(WedgeRow(true)) && Clean(CrossRow(TEXT("north of the windmill")))
			&& Clean(CrossToast(true)) && Clean(CrossToast(false)) && Clean(TruckToast(500, TEXT("east"), true)) && Clean(TruckToast(2500, TEXT("west"), false))
			&& Clean(Ext05Page(21 * 3600. + 47 * 60., 47.4, TEXT("north-northwest"))) && SafeClock(21 * 3600. + 47 * 60.) == TEXT("21:48") && SafeClock(22 * 3600. + 5 * 60.) == TEXT("22:05");
		for (const TCHAR* W : { TEXT("photographed"), TEXT("answered"), TEXT("came_closer"), TEXT("went_in"), TEXT("watched"), TEXT("called_dale"), TEXT("lights_on"), TEXT("noticed") }) bWords &= Clean(EchoText(W)) && EchoText(W).StartsWith(TEXT("CROSSTALK / "));
		Check(bWords, TEXT("FELT cross and echo: the wedge, the crossing, the truck's null, EXT-05's telex and the hive's echoes in plain words, none of the banned, never a 47"));
		// HORROR-MEMORY-20261202 (s47.hive.EchoQuiet, s47.signal.ArrivalQuiet)
		const bool bEchoWhen = EchoNow(false, true, false, true, 0) && !EchoNow(false, false, true, false, 99) && !EchoNow(true, true, false, false, 99) && !EchoNow(true, true, true, true, 99)
			&& !EchoNow(true, true, true, false, S47Hive::EchoQuietS - .1) && EchoNow(true, false, true, false, S47Hive::EchoQuietS);
		const FString QuietRec = EchoRecord(TEXT("photographed"), TEXT("01:10"), true), OldRec = EchoRecord(TEXT("photographed"), TEXT("01:10"), false);
		const bool bEchoRec = QuietRec == TEXT("01:10. On the monitor, a carrier on no card.") && OldRec.Contains(TEXT("flash")) && OldRec.StartsWith(TEXT("01:10. On the monitor, a carrier on no card. ")) && Clean(QuietRec);
		Check(bEchoWhen && bEchoRec, TEXT("HORROR echo quiet: only at the receiver with nothing on the air for a while, the record only \"a carrier on no card\"; s47.hive.EchoQuiet 0: in the station, explained, as before"));
		const int32 WasQuiet = ForceArrivalQuiet;
		ForceArrivalQuiet = 0; const bool bQuietOff = !ArrivalQuietOn();
		ForceArrivalQuiet = 1; const bool bQuietOnNow = ArrivalQuietOn();
		ForceArrivalQuiet = WasQuiet;
		const bool bTrace = TraceRecord(TEXT("02:00"), true, true).IsEmpty() && TraceRecord(TEXT("02:00"), false, true) == TEXT("02:00. Out where the carrier pointed. Nothing came while I was there.")
			&& TraceRecord(TEXT("02:00"), true, false).Contains(TEXT("pressed flat")) && TraceRecord(TEXT("02:00"), false, false).Contains(TEXT("It knew I had come.")) && Clean(TraceRecord(TEXT("02:00"), false, true));
		Check(bQuietOff && bQuietOnNow && bTrace, TEXT("HORROR arrival quiet: the wait's record says nothing came, the marks say themselves when found; s47.signal.ArrivalQuiet 0: the old record and toasts"));
		// the place remembers you: with no ledger the land act's place is as before; a place known from two earlier nights is preferred
		const FS47EventPlaces C(nullptr);
		const TArray<FString> NoHeld;
		using S47HiveCore::WLand;
		int32 (*const Know)(const FString&, int32) = [](const FString& Id, int32) -> int32 { return Id == TEXT("land:playa") ? 3 : 0; };
		int32 (*const Once)(const FString&, int32) = [](const FString& Id, int32) -> int32 { return Id == TEXT("land:playa") ? 1 : 0; };
		bool bSame = true; int32 Known = 0, Before = 0, Draws = 0;
		for (int32 Sd = 1; Sd <= 30; ++Sd) for (int32 N = 2; N <= 30; N += 2)
		{
			const FString Plain = LandPlaceFor(C.All(), WLand, Sd, N, FName(TEXT("figure_near")), NoHeld);
			bSame &= Plain == LandPlaceFor(C.All(), WLand, Sd, N, FName(TEXT("figure_near")), NoHeld, 0, 0, 0, nullptr) && Plain == LandPlaceFor(C.All(), WLand, Sd, N, FName(TEXT("figure_near")), NoHeld, 0, 0, 0, Once);
			const FString Mem = LandPlaceFor(C.All(), WLand, Sd, N, FName(TEXT("figure_near")), NoHeld, 0, 0, 0, Know);
			bSame &= Mem == LandPlaceFor(C.All(), WLand, Sd, N, FName(TEXT("figure_near")), NoHeld, 0, 0, 0, Know) && (Mem == Plain || Mem == TEXT("land:playa"));
			Known += Mem == TEXT("land:playa") ? 1 : 0; Before += Plain == TEXT("land:playa") ? 1 : 0; ++Draws;
		}
		Check(bSame && Known > Before && Known >= Draws / 3 && Known < Draws, *FString::Printf(TEXT("FELT place memory: a land act prefers a place the player has come back to on two earlier nights (%d of %d draws, %d before), the same for the seed; one earlier night or no ledger: as before"), Known, Draws, Before));
	}
	// N-67 (s47.hive.ReadsMap): the pure choice, in named parts
	{
		FS47EventPlace A, B, Far; A.Id = TEXT("t:near"); A.X = 100.; A.Z = 0.; B.Id = TEXT("t:nearer"); B.X = 40.; B.Z = 30.; Far.Id = TEXT("t:far"); Far.X = 900.; Far.Z = 0.;
		const TArray<const FS47EventPlace*> Fit{ &A, &B, &Far };
		const FVector2D Mark(0., 0.);
		int32 N3 = 0, N4 = 0;
		for (int32 N = PencilFromNight; N <= 40 && (!N3 || !N4); ++N) { if (!N3 && WeekOf(N) == 3) N3 = N; if (!N4 && WeekOf(N) == 4) N4 = N; }
		double M4 = -1.; int32 Draws3 = 0, Hit3 = 0;
		for (int32 Sd = 1; Sd <= 40; ++Sd) { ++Draws3; Hit3 += PencilPlace(Fit, Mark, N3, N3, Sd) == TEXT("t:nearer") ? 1 : 0; }
		bool bAlways4 = N4 > 0;
		for (int32 Sd = 1; Sd <= 40 && N4 > 0; ++Sd) bAlways4 &= PencilPlace(Fit, Mark, N4, N4, Sd) == TEXT("t:nearer");
		const FString Near4 = N4 > 0 ? PencilPlace(Fit, Mark, N4 - 1, N4, 7, &M4) : FString();
		const bool bNearest = Near4 == TEXT("t:nearer") && FMath::Abs(M4 - 50.) < .01 && bAlways4;
		const bool bWindow = N4 > 0 && PencilPlace(Fit, Mark, N4 - 2, N4, 7).IsEmpty() && PencilPlace(Fit, Mark, 0, N4, 7).IsEmpty() && PencilPlace(Fit, Mark, N4 + 1, N4, 7).IsEmpty();
		const bool bBefore = PencilPlace(Fit, Mark, PencilFromNight - 1, PencilFromNight, 7).IsEmpty() && PencilPlace(Fit, Mark, 14, 14, 7).IsEmpty();
		const bool bNone = N4 > 0 && PencilPlace(Fit, FVector2D(5000., 5000.), N4, N4, 7).IsEmpty() && PencilPlace(TArray<const FS47EventPlace*>(), Mark, N4, N4, 7).IsEmpty();
		const bool bWeek3 = N3 > 0 && Hit3 == Draws3;
		Check(bNearest, TEXT("N-67 pencil read: a place within 450 m of the newest mark is chosen, the nearest wins, week 4 always"));
		Check(bWindow && bBefore && bNone, TEXT("N-67 pencil read: a mark older than last night, or before night 15, or with no fitting place within 450 m, gives nothing"));
		Check(bWeek3, *FString::Printf(TEXT("N-67 pencil read: week 3 reads every draw (%d of %d)"), Hit3, Draws3));
		// a needle-fix (auto) mark is night 0 and never read; a hand mark keeps the night
		Check(FS47Places::MarkNightFor(true, 17) == 0 && FS47Places::MarkNightFor(false, 17) == 17, TEXT("N-67 pencil read: a needle-fix mark gets night 0 (ignored), a hand-placed one keeps its night"));
		// the first land act stays the same whether or not one of them holds the night's lead place (the choice looks at times and slots only)
		{
			TArray<FS47HiveEmission> Em; FS47HiveEmission X1, X2, X3;
			X1.Night = N4; X1.ActId = FName(TEXT("lead_act")); X1.ActClock = 9. * 3600.; X1.Slot = 0;
			X2.Night = N4; X2.ActId = FName(TEXT("early_act")); X2.ActClock = 4. * 3600.; X2.Slot = 1;
			X3.Night = N4; X3.ActId = FName(TEXT("late_act")); X3.ActClock = 12. * 3600.; X3.Slot = 2;
			Em.Add(X1); Em.Add(X2); Em.Add(X3);
			const int32 F0 = FirstLandEmission(Em, N4, [](FName) { return true; });
			const int32 FLead = FirstLandEmission(Em, N4, [](FName A2) { return A2 != FName(TEXT("early_act")); }); // (the lead act left out: the next in time)
			const int32 FOnly = FirstLandEmission(Em, N4, [](FName A2) { return A2 != FName(TEXT("early_act")); });
			Check(F0 == 1 && FLead == 0 && FOnly == FLead && FirstLandEmission(Em, N4 + 1, [](FName) { return true; }) == INDEX_NONE, TEXT("N-67 pencil read: the night's first land act is by time then slot and leaves out the lead act"));
		}
		// the switch off: the land act's place is exactly as before for ten seeds and thirty nights
		const FS47EventPlaces C(nullptr);
		const TArray<FString> NoHeld;
		const int32 WasReads = ForceReadsMap; ForceReadsMap = 0;
		FPencil Pen; Pen.At = FVector2D(0., 0.); bool bOffSame = true;
		for (int32 Sd = 1; Sd <= 10; ++Sd) for (int32 N = 1; N <= 30; ++N)
		{
			Pen.MarkNight = N;
			bOffSame &= LandPlaceFor(C.All(), S47HiveCore::WLand, Sd, N, FName(TEXT("figure_near")), NoHeld, 0, 0, 0, nullptr, &Pen) == LandPlaceFor(C.All(), S47HiveCore::WLand, Sd, N, FName(TEXT("figure_near")), NoHeld);
		}
		ForceReadsMap = WasReads;
		Check(bOffSame && Pen.HitM < 0., TEXT("N-67 pencil read: s47.hive.ReadsMap 0 gives the same land place for 10 seeds and 30 nights"));
		// N-78 (s47.hive.MapDot)
		{
			// MapDotOn needs ReadsMap, CROSSTALK, the hive and the agenda; the self-test runner holds s47.alien.Agenda at 0 (HUD AgendaAsBefore),
			// so the agenda and the hive are held on here, or DecoysSpent is false and the count check fails with the logic right
			const S47AlienAgenda::FTestHold DotAgendaOn(1);
			const S47Hive::FTestHold DotHiveOn(1);
			const int32 WasDot = ForceMapDot, WasReads2 = ForceReadsMap, WasOn2 = ForceOn;
			ForceOn = 1; ForceReadsMap = 1; ForceMapDot = 1;
			const bool bShown = !FS47Places::DotShown(16, 16, 29.9) && FS47Places::DotShown(16, 16, 30.) && FS47Places::DotShown(16, 17, 8.) && !FS47Places::DotShown(16, 15, 31.) && !FS47Places::DotShown(0, 20, 10.);
			TArray<FS47Places::FRead> Rd; FS47Places::FRead R1, R2, R3, R4; R1.Night = 16; R2.Night = 18; R2.bVisited = true; R3.Night = 20; R4.Night = 21; R4.bOwn = true;
			Rd.Add(R1); Rd.Add(R2); Rd.Add(R3); Rd.Add(R4);
			const bool bCount = FS47Places::Unvisited(Rd, 17) == 1 && FS47Places::Unvisited(Rd, 20) == 1 && FS47Places::Unvisited(Rd, 21) == 2 && FS47Places::Unvisited(Rd, 40) == 2; // (a visited mark does not take it back; the hive's own dot is no read)
			const bool bSpent = !DecoysSpent(1) && DecoysSpent(2) && DecoysSpent(3);
			ForceMapDot = 0;
			const bool bSwitch = !DecoysSpent(9) && !MapDotOn();
			ForceMapDot = 1; ForceReadsMap = 0;
			const bool bNeeds = !MapDotOn() && !DecoysSpent(9);
			ForceMapDot = 1; ForceReadsMap = 1;
			// the habit's place is the nearest fitting one within 450 m, as for a mark; with the switch 0 the plan is N-67's (no habit is ever taken)
			FPencil Hab; Hab.At = FVector2D(0., 0.); Hab.bHabit = true; Hab.MarkNight = N4; (void)NoHeld;
			const bool bHabitPlace = N4 > 0 && PencilPlace(Fit, Hab.At, Hab.MarkNight, N4, 7) == TEXT("t:nearer");
			TArray<double> En, Exz, Ef; FS47Places::EncodeReads(Rd, En, Exz, Ef); TArray<FS47Places::FRead> Back; FS47Places::DecodeReads(En, Exz, Ef, Back);
			bool bSame = Back.Num() == Rd.Num(); for (int32 I = 0; bSame && I < Rd.Num(); ++I) bSame = Back[I].Night == Rd[I].Night && Back[I].bVisited == Rd[I].bVisited && Back[I].bOwn == Rd[I].bOwn;
			TArray<FS47Places::FRead> Junk; FS47Places::DecodeReads(TArray<double>{ 5., NAN, 0. }, TArray<double>{ 1., 2., NAN, 3., 4., 5. }, TArray<double>(), Junk);
			const FString Said = TEXT("One of them has a dot you did not make.");
			const bool bWords = !Said.Contains(TEXT("47")) && !Said.ToLower().Contains(TEXT("alien")) && !Said.ToLower().Contains(TEXT("ufo")) && !Said.ToLower().Contains(TEXT("grey"));
			ForceMapDot = WasDot; ForceReadsMap = WasReads2; ForceOn = WasOn2;
			Check(bShown, TEXT("N-78 map dot: shown from 06:00 the morning after the night it was read, never before, never without a night"));
			Check(bCount && bSpent && bSwitch && bNeeds, TEXT("N-78 map dot: two unvisited reads end the map reading, a visited mark does not reset the count, the hive's own dot is no read; s47.hive.MapDot 0 or ReadsMap 0 never ends it"));
			Check(bHabitPlace && bSame && Junk.Num() == 1, TEXT("N-78 map dot: the habit spot gives a place as a mark does; the reads survive save and load (and bad numbers are dropped)"));
			// the habit skips home: with the most used spot at SARO, the second is chosen; with none fitting, none
			TArray<S47DreadHaunt::FSpot> Sp; S47DreadHaunt::FSpot Sa, Sb, Sc; Sa.Area = TEXT("a"); Sa.Secs = 900.; Sa.CX = 0; Sb.Area = TEXT("b"); Sb.Secs = 400.; Sb.CX = 1; Sc.Area = TEXT("c"); Sc.Secs = 50.; Sc.CX = 2;
			Sp.Add(Sb); Sp.Add(Sa); Sp.Add(Sc);
			FVector2D Pk = FVector2D::ZeroVector;
			const bool bFirst = S47DreadHaunt::PickHabit(Sp, [](const S47DreadHaunt::FSpot& S, FVector2D& O) { O = FVector2D(S.CX, 0.); return true; }, Pk) && Pk.X == 0.;
			const bool bSecond = S47DreadHaunt::PickHabit(Sp, [](const S47DreadHaunt::FSpot& S, FVector2D& O) { O = FVector2D(S.CX, 0.); return S.Area != TEXT("a"); }, Pk) && Pk.X == 1.; // (the one at SARO skipped: the next best)
			const bool bNoneFit = !S47DreadHaunt::PickHabit(Sp, [](const S47DreadHaunt::FSpot&, FVector2D&) { return false; }, Pk); // (50 s is no habit either)
			Check(bFirst && bSecond && bNoneFit, TEXT("N-78 map dot: the habit is the most used spot that is not SARO's or the station's core and is inside the rim; the second when the first is home"));
			Check(bWords, TEXT("N-78 map dot: the map's line has no banned word and no 47"));
		}
	}
	// HORROR-CRIT3-20261203 (change 3, s47.hive.QuietToasts): no quest voice
	{
		const IConsoleVariable* QtCv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.hive.QuietToasts"));
		const FString QtNow = NowRowWith(TEXT("north of the windmill"), true), QtWas = NowRowWith(TEXT("north of the windmill"), false);
		const FString QtCross = CrossRowWith(TEXT("north of the windmill"), true), QtCrossWas = CrossRowWith(TEXT("north of the windmill"), false);
		const bool bQtRows = !QtNow.Contains(TEXT("Drive out")) && QtNow.Contains(TEXT("Circled on your map, north of the windmill.")) && QtWas.EndsWith(TEXT("Drive out and look."))
			&& !QtCross.Contains(TEXT("Drive out")) && QtCrossWas.EndsWith(TEXT("Drive out and look.")) && NowRow(TEXT("x")) == NowRowWith(TEXT("x"), QuietToastsOn());
		// with the switch on, nothing to remember it in: silent (never more than once)
		const bool bQtOnce = !QuietToastsOn() || !SayOnce(nullptr, TEXT("crosstalk_onair"));
		Check(QtCv && QtCv->GetInt() == 1 && bQtRows && bQtOnce, TEXT("quiet toasts: s47.hive.QuietToasts default 1; the circle's NOW rows say where, not \"Drive out and look.\" (0: as before); a teaching toast at most once in a save"));
		// change 4: the zoom's mark is seen only while it is drawn
		const double QtWasAt = MarkDrawnAt;
		MarkDrawnAt = -1e9; const bool bNotDrawn = !MarkDrawnNow();
		NoteMarkDrawn(); const bool bDrawn = MarkDrawnNow();
		MarkDrawnAt = QtWasAt;
		Check(bNotDrawn && bDrawn, TEXT("honest notice: the TUNE zoom's mark counts as on screen only while the zoom draws it"));
	}
	// HOOK-WAITS-20261203 (s47.hive.HookWaits): one night, one place, and the lure's hook waits
	{
		const IConsoleVariable* HwCv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.hive.HookWaits"));
		// the came-rule: on, a hooked lure has come only when its hook was shown; a lure with no hook, and any other act, as before
		const bool bCameOn = !LureCame(true, true, true, false) && LureCame(true, true, true, true) && LureCame(true, true, false, false)
			&& !LureCame(true, false, true, false) && LureCame(true, false, false, true);
		// 0: exactly as before: a lure has come by drawing the player out, shown or not, hooked or not; another act when shown
		bool bCameOff = true;
		for (const bool bHook : { false, true }) for (const bool bShown : { false, true }) bCameOff &= LureCame(false, true, bHook, bShown) && LureCame(false, false, bHook, bShown) == bShown;
		// with it, the arrival waits: a hooked lure not yet shown is a promise to play at the arrival, and a trace when nothing comes
		const bool bWaits = S47Tension::PromiseStep(true, true, LureCame(true, true, true, false), true, 100., 200.) == S47Tension::EPromise::Play
			&& S47Tension::PromiseStep(true, true, LureCame(false, true, true, false), true, 100., 200.) == S47Tension::EPromise::Kept
			&& ArrivalDo(true, true, true, LureCame(true, true, true, false), false, TraceAfterS, false) == EArrival::Trace
			&& ArrivalDo(true, true, true, LureCame(false, true, true, false), false, TraceAfterS, false) == EArrival::None;
		Check(bCameOn && bCameOff && bWaits, TEXT("hook waits, the came-rule: a lure's hook has come only when it was shown, so its promise plays at the arrival and a hook that never comes leaves the trace; 0: the drawing out is the act, as before"));
		using HwHeard = ES47HiveHeard;
		const bool bWide = WideCircle(true, true, 2, true, false, HwHeard::None, true) && WideCircle(true, true, 4, true, false, HwHeard::Ignored, true)
			&& !WideCircle(true, true, 1, true, false, HwHeard::None, true) && !WideCircle(true, true, 2, false, false, HwHeard::None, true) && !WideCircle(true, true, 2, true, true, HwHeard::None, true)
			&& !WideCircle(true, true, 2, true, false, HwHeard::Caught, true) && !WideCircle(true, true, 2, true, false, HwHeard::Followed, true) && !WideCircle(true, true, 2, true, false, HwHeard::None, false)
			&& !WideCircle(true, false, 2, true, false, HwHeard::None, true) && !WideCircle(false, true, 2, true, false, HwHeard::None, true);
		const bool bSpread = WideSpread(25.) > 25. && WideSpread(25.) <= 40. && WideSpread(8.) >= WideMinDeg && WideSpread(15.) > 15. && WideSpread(TNumericLimits<double>::Max()) == 40. && WideSpread(-1.) == WideMinDeg;
		Check(bWide && bSpread, TEXT("hook waits, uncaught: a lure of week two on with a bearing on the land, its OPS line logged and not caught, is circled wide (wider than any catch, 40 at most); week one, caught, at SARO, no OPS line or 0: no circle"));
		const FName Lights(TEXT("farm_lights"));
		const bool bLights = LureHoldsLights(true, true, Lights, TEXT("farm_lights"), TEXT("farm"), TEXT("farm")) && LureHoldsLights(true, true, FName(TEXT("town_lights")), TEXT("town_lights"), TEXT("motel"), TEXT("motel"))
			&& !LureHoldsLights(true, true, Lights, TEXT("farm_lights"), TEXT("farm"), TEXT("wash")) && !LureHoldsLights(true, true, Lights, TEXT("town_lights"), TEXT("farm"), TEXT("farm"))
			&& !LureHoldsLights(true, false, Lights, TEXT("farm_lights"), TEXT("farm"), TEXT("farm")) && !LureHoldsLights(true, true, NAME_None, TEXT("farm_lights"), TEXT("farm"), TEXT("farm"))
			&& !LureHoldsLights(true, true, Lights, TEXT("farm_lights"), FString(), FString()) && !LureHoldsLights(true, true, FName(TEXT("cattle_ring")), TEXT("cattle_ring"), TEXT("farm"), TEXT("farm"))
			&& !LureHoldsLights(false, true, Lights, TEXT("farm_lights"), TEXT("farm"), TEXT("farm"));
		const FString HwNote = NoteOut(TEXT("the Alderete place")), HwNoteNone = NoteOut(FString());
		const bool bNote = HwNote == TEXT("THE ALDERETE PLACE, TONIGHT // Where the carrier pointed.") && HwNoteNone.StartsWith(TEXT("OUT ON THE LAND, TONIGHT")) && !HwNote.Contains(TEXT("SARO")) && !HwNote.Contains(TEXT("47"));
		Check(bLights && bNote, TEXT("hook waits, the lights: over the lure's place as its hook they wait for the player as for Dale's task, no other act or place; the note out there names the place, not SARO's PC"));
		// after a Continue: the uncaught lure is known again by its circle on the map, as WideSpread drew it; a catch's circle is never
		// taken for it (week 2's 25 degrees, week 3's 15, the job card's 15), nor another day's or another place's
		{
			const FVector2D At = PointAt(212., 1400.);
			FS47Places WideMap(nullptr), CaughtMap(nullptr), Week3Map(nullptr);
			const bool bDrawn = WideMap.NoteCircle(FS47Places::NoteCrosstalk, TEXT("farm"), At.X, At.Y, 9 * 86400. + 22 * 3600., 10, WideSpread(25.), 3 * 3600.)
				&& CaughtMap.NoteCircle(FS47Places::NoteCrosstalk, TEXT("farm"), At.X, At.Y, 9 * 86400. + 22 * 3600., 10, 25., 3 * 3600.)
				&& Week3Map.NoteCircle(FS47Places::NoteCrosstalk, TEXT("farm"), At.X, At.Y, 9 * 86400. + 22 * 3600., 10, WideSpread(15.), 3 * 3600.);
			const bool bKnown = WideOnMap(&WideMap, 10, TEXT("farm")) && WideOnMap(&Week3Map, 10, TEXT("farm")) && !WideOnMap(&CaughtMap, 10, TEXT("farm"))
				&& !WideOnMap(&WideMap, 11, TEXT("farm")) && !WideOnMap(&WideMap, 10, TEXT("tank")) && !WideOnMap(nullptr, 10, TEXT("farm")) && !WideOnMap(&WideMap, 10, FString());
			// never a second mark where tonight's marks stand (the hook came before a Continue, or the trace laid them)
			const bool bOnce = MarksStand(true, 10, TEXT("farm"), 10, TEXT("farm")) && !MarksStand(true, 9, TEXT("farm"), 10, TEXT("farm")) && !MarksStand(true, 10, TEXT("tank"), 10, TEXT("farm"))
				&& !MarksStand(false, 10, TEXT("farm"), 10, TEXT("farm")) && !MarksStand(true, 0, FString(), 0, FString());
			Check(bDrawn && bKnown && bOnce, TEXT("hook waits after a Continue: the wide circle pencilled on the map is the uncaught lure again, a catch's never; no second Hive mark over tonight's marks"));
		}
		// the switch: default 1, the test's hold gives it back
		const int32 WasHw = ForceHookWaits;
		SetHookWaitsForTest(0); const bool bHwOff = !HookWaitsOn();
		SetHookWaitsForTest(1); const bool bHwOnNow = HookWaitsOn();
		SetHookWaitsForTest(-1); const bool bBack = ForceHookWaits == -1;
		ForceHookWaits = WasHw;
		Check(HwCv && HwCv->GetInt() == 1 && bHwOff && bHwOnNow && bBack, TEXT("hook waits: s47.hive.HookWaits default 1; 0 is the switch off for every rule above"));
	}
	// OUT-AIRS-20261204 (N-07, s47.signal.OutAirs): the burst heard out there, in named parts
	{
		using EV = EOutVia;
		// a. who catches it: the truck when driving, else the carried walkie; never week one, at SARO, off the air, or past the night's two
		const bool bWho = OutVia(true, 2, true, true, true, true, false, false, 0) == EV::Truck && OutVia(true, 3, true, true, false, true, false, false, 1) == EV::Walkie
			&& OutVia(true, 1, true, true, true, true, false, false, 0) == EV::None && OutVia(true, 2, true, false, true, true, false, false, 0) == EV::None
			&& OutVia(true, 2, false, true, true, true, false, false, 0) == EV::None && OutVia(true, 2, true, true, false, false, false, false, 0) == EV::None
			&& OutVia(true, 4, true, true, true, false, false, false, OutPerNight) == EV::None && OutVia(true, 2, true, true, true, false, false, true, 0) == EV::None
			&& OutVia(false, 4, true, true, true, true, false, false, 0) == EV::None;
		Check(bWho, TEXT("out airs, a: from week two, out and on the air, the truck's radio when driving, else the carried walkie; nothing at SARO, in week one, with nothing to hear it on, or past two a night; the switch off nothing"));
		// b. held: a week case, a script, a programme line being said, Dale on the walkie: it waits (still on the air), never plays over them
		const bool bHeld = OutVia(true, 2, true, true, true, true, true, false, 0) == EV::Wait && OutVia(true, 3, true, true, false, true, true, false, 0) == EV::Wait
			&& OutVia(true, 2, true, false, true, true, true, false, 0) == EV::None;
		Check(bHeld, TEXT("out airs, b: a week case's hold, a script, the truck radio mid-line or Dale on the set make it wait, never play over them"));
		// c. the nose: straight at it loudest and longest, away the least, either side the same
		const double G0 = NoseGain(212., 212.), G90 = NoseGain(122., 212.), G90b = NoseGain(302., 212.), G180 = NoseGain(32., 212.), GWrap = NoseGain(355., 5.);
		const bool bNose = FMath::IsNearlyEqual(G0, 1., 1e-6) && FMath::IsNearlyEqual(G180, .3, 1e-6) && G90 > G180 && G90 < G0 && FMath::IsNearlyEqual(G90, G90b, 1e-6) && GWrap > .95
			&& FMath::IsNearlyEqual(OutSecs(G0), OutMaxS, 1e-6) && FMath::IsNearlyEqual(OutSecs(G180), OutMinS, 1e-6) && OutSecs(G90) > OutMinS && OutSecs(G90) < OutMaxS
			&& NoseGain(std::numeric_limits<double>::quiet_NaN(), 10.) == .5;
		Check(bNose, TEXT("out airs, c: stronger and longer (2 to 4 s) the more the truck's nose points at the source, the same either side, across north"));
		// d. the motif: inside the fragment, the night's stage (week 2 the fourth late and low, week 3 first), and the OPS line's words
		bool bInside = true; int32 N2 = 0, N3 = 0, Fourth2 = 0; double First3 = 1e9; float Cents3 = 0.f;
		OutBeats(10, OutMaxS, [&](double At, float Cents, double Len, bool bFourth) { ++N2; Fourth2 += bFourth ? 1 : 0; bInside &= At >= 0. && At + Len <= OutMaxS && (bFourth ? Cents < 0.f : Cents == 0.f); });
		OutBeats(17, OutMinS, [&](double At, float Cents, double Len, bool) { ++N3; if (At < First3) { First3 = At; Cents3 = Cents; } bInside &= At >= 0. && At + Len <= OutMinS; });
		const FString Ops = OutOpsLine(false), OpsTruck = OutOpsLine(true);
		const bool bMotif = bInside && N2 >= 6 && Fourth2 >= 2 && N3 >= 3 && Cents3 < 0.f
			&& Ops == TEXT("BURST HEARD OFF SITE. BEARING NOT TAKEN.") && OpsTruck == TEXT("BURST HEARD OFF SITE. BEARING TAKEN FROM THE TRUCK.") && !Ops.Contains(TEXT("47")) && !OpsTruck.Contains(TEXT("47"));
		Check(bMotif, TEXT("out airs, d: the fragment is the Hive's motif of the night's stage inside 2 to 4 s (the fourth late and low in week 2, first in week 3); the OPS line BEARING TAKEN FROM THE TRUCK with the truck's pencil line, else BEARING NOT TAKEN"));
		// e. the switch: default 1, the test's hold gives it back
		IConsoleVariable* OaCv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.signal.OutAirs"));
		const int32 WasOa = ForceOutAirs;
		SetOutAirsForTest(0); const bool bOaOff = !OutAirsOn();
		SetOutAirsForTest(-1); const bool bOaBack = ForceOutAirs == -1;
		ForceOutAirs = WasOa;
		Check(OaCv && OaCv->GetInt() == 1 && bOaOff && bOaBack, TEXT("out airs, e: s47.signal.OutAirs default 1; 0 nothing heard out there, as before"));
		// f. N-48: the night's allowance over Continue (the pure keep rule; the save and load round trip; the switch)
		const bool bKeep = NightCapsKept(true, 7, 12, 2, 7, 12) == 2 && NightCapsKept(true, 7, 12, 2, 7, 13) == 0 && NightCapsKept(true, 7, 12, 2, 8, 12) == 0
			&& NightCapsKept(false, 7, 12, 2, 7, 12) == 0 && NightCapsKept(true, 7, 12, 9, 7, 12) == OutPerNight && NightCapsKept(true, 7, 12, -3, 7, 12) == 0;
		Check(bKeep, TEXT("night caps, a: the out-there count is kept for the same game and night only, never past the night's allowance, 0 with the switch off"));
		const FCaps CapsWas = Caps; const FEar EarWas = Ear;
		Ear = FEar(); Caps = FCaps();
		const S47J::FObj Fresh = NightCapsSave();
		Ear.Session = reinterpret_cast<const FS47FreeformSession*>(&Ear); Ear.Seed = 7; Ear.Night = 12; Ear.OutCount = 2; Ear.bKey[1] = true; Ear.KeyAct[1] = FName(TEXT("n48_test")); Ear.KeyStart[1] = 123.; Ear.OutHeard = 2u;
		const S47J::FObj Saved = NightCapsSave();
		Ear = FEar(); Caps = FCaps();
		NightCapsLoad(Saved);
		const bool bRound = !Fresh.IsValid() && Saved.IsValid() && Caps.bPending && Caps.Seed == 7 && Caps.Night == 12 && Caps.Count == 2 && Caps.Acts.Num() == 1 && Caps.Acts[0] == TEXT("n48_test") && FMath::IsNearlyEqual(Caps.Starts[0], 123.);
		const S47J::FObj Again = NightCapsSave(); // (before the ear is rebuilt, the load is saved as it came)
		NightCapsLoad(S47J::FObj());
		const bool bOld = !Caps.bPending && !NightCapsSave().IsValid();
		Check(bRound && Again.IsValid() && S47J::Int(Again, TEXT("outCount")) == 2 && bOld, TEXT("night caps, b: a night's out-count 2 saves and loads as 2 (and again before the ear is built); a save without the key loads as none"));
		Caps = CapsWas; Ear = EarWas;
		IConsoleVariable* NcCv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.save.NightCaps"));
		Check(NcCv && NcCv->GetInt() == 1, TEXT("night caps, c: s47.save.NightCaps default 1"));
	}
	// N-29 (s47.save.FreshEar): a load in the same session forgets the ear, every mask and per-slot state with it
	{
		const FEar Was = Ear;
		Ear.Seed = 4711; Ear.Night = 12; Ear.bRebuild = false;
		uint32 FEar::* const Masks[] = { &FEar::Told, &FEar::Seen, &FEar::Reacted, &FEar::Ended, &FEar::Arrived, &FEar::ListenSaid, &FEar::Promised, &FEar::PromisePlayed, &FEar::PromiseSaid, &FEar::ArrivalSaid, &FEar::Traced, &FEar::Wedged, &FEar::OpsLogged, &FEar::Hooked2, &FEar::Wide, &FEar::OutHeard };
		for (const auto Mk : Masks) Ear.*Mk = 0x5u;
		for (int32 S = 0; S < Slots; ++S) { Ear.ArriveAt[S] = Ear.Hold[S] = 100. + S; Ear.bKey[S] = true; }
		ForgetEar();
		bool bClear = Ear.Session == nullptr && Ear.Seed == 0 && Ear.Night == 0 && Ear.bRebuild;
		for (const auto Mk : Masks) bClear &= Ear.*Mk == 0;
		for (int32 S = 0; S < Slots; ++S) bClear &= Ear.ArriveAt[S] == 0 && Ear.Hold[S] == 0 && !Ear.bKey[S];
		Ear = Was;
		IConsoleVariable* FeCv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.save.FreshEar"));
		Check(bClear && FeCv && FeCv->GetInt() == 1 && FreshEarOn(), TEXT("N-29: ForgetEar empties every mask (Arrived, PromisePlayed and the rest) and the slots' state, the next Step rebuilds the lure; s47.save.FreshEar default 1"));
	}
	return bOk;
}
