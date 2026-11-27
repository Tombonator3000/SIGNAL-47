#include "S47Crosstalk.h"
#include "HAL/IConsoleManager.h"
#include "S47AlienAgenda.h"
#include "S47Audio.h"
#include "S47EventPlaces.h"
#include "S47EventsWait.h"
#include "S47FieldRadio.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47HiveCore.h"
#include "S47Main.h"
#include "S47Observing.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47Rx.h"
#include "S47SignalInstrument.h"
#include "S47Story.h"
#include "S47StrikeField.h"
#include "S47Tension.h"
#include "S47UI.h"
#include "S47WebAudio.h"
#include "S47World.h"

// CROSSTALK-20261125: see S47Crosstalk.h. The pure rules first, then the session's part (FS47FreeformSession::StepCrosstalk and its
// two frame hooks), then the self-test.

namespace S47CrosstalkLocal
{
	TAutoConsoleVariable<int32> CvOn(TEXT("s47.signal.Crosstalk"), 1,
		TEXT("CROSSTALK-20261125 (Tom's name; HIVE.md \"Signaler\"): 1 with s47.alien.Hive 1 the hive's emissions are unscheduled carriers on the receiver: keyed on the monitor by what their act is for, caught by holding the FREQUENCY dial on them on TUNE (a field record on the monitor reel, one standing mark with Dr. Ward, at most 2 a week, no pay), a pencilled circle from week two, followed by driving out to it. Does nothing while s47.alien.Hive is 0. 0: nothing, as before."));
	int32 ForceOn = -1; // the self-test's hold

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
	double PromiseEnd(const FS47HiveEmission& E) { return S47Tension::PromiseUntil(E.ActClock, S47Crosstalk::FollowAfterS, S47EventsWait::DawnOf(E.StartClock)); }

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
		uint32 FEar::* const Masks[] = { &FEar::Told, &FEar::Seen, &FEar::Reacted, &FEar::Ended, &FEar::Arrived, &FEar::ListenSaid, &FEar::Promised, &FEar::PromisePlayed, &FEar::PromiseSaid };
		for (const auto Mk : Masks) E.*Mk = 0;
		for (int32 S = 0; S < Slots; ++S) { E.Hold[S] = E.Listened[S] = E.PromiseTry[S] = 0; E.PromiseWhy[S].Empty(); E.bKey[S] = false; E.KeyAct[S] = NAME_None; E.KeyStart[S] = 0; }
		for (const FS47HiveEmission& X : Tonight)
		{
			const int32 S = X.Slot;
			if (S < 0 || S >= Slots) continue;
			E.bKey[S] = true; E.KeyAct[S] = X.ActId; E.KeyStart[S] = X.StartClock;
			for (int32 J = 0; J < Slots; ++J) if (Was.bKey[J] && Was.KeyAct[J] == X.ActId && Was.KeyStart[J] == X.StartClock)
			{
				E.Hold[S] = Was.Hold[J]; E.Listened[S] = Was.Listened[J]; E.PromiseTry[S] = Was.PromiseTry[J]; E.PromiseWhy[S] = Was.PromiseWhy[J];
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
		: E.bAtSaro && S.Week >= 2 ? FString(TEXT("No bearing: it comes from straight overhead.")) : FString(TEXT("No bearing: too faint to take one."));
	return FString::Printf(TEXT("CROSSTALK, %s MST. An unscheduled carrier at %.3f MHz, on no card and no schedule, keyed in %s. Level %s. %s%s On the monitor reel."),
		*ClockWords(CaughtAt), CarrierAt, PatternWords(E.Pattern), LevelWords(S.Level), *Bearing, E.bLure ? TEXT(" Too regular for anything natural.") : TEXT(""));
}

FString S47Crosstalk::CaughtToast(const FShape& S, double BearingDeg, bool bCircled)
{
	using namespace S47CrosstalkLocal;
	if (!S.bBearing) return TEXT("CROSSTALK / On the monitor reel. No bearing.");
	return bCircled ? FString::Printf(TEXT("CROSSTALK / On the monitor reel. Bearing %03d, circled on your map."), Whole(BearingDeg))
		: FString::Printf(TEXT("CROSSTALK / On the monitor reel. Bearing %03d, in your notebook."), Whole(BearingDeg));
}

FString S47Crosstalk::NowRow(const FString& Where)
{
	return FString::Printf(TEXT("CROSSTALK / An unscheduled carrier gave a bearing. Circled on your map, %s. Drive out and look."), *Where);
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
		if (S47Tension::Held(true, (Ear.Promised & B) != 0, E.Heard == ES47HiveHeard::Caught, (Ear.PromisePlayed & B) != 0, (Ear.Arrived & B) != 0, At, PromiseEnd(E), bReleased)) return true;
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
}

bool FS47FreeformSession::CrosstalkTune(double& OutCloseness, bool& bOutLocked) const
{
	using namespace S47CrosstalkLocal;
	OutCloseness = 0; bOutLocked = false;
	if (Ear.Session != this || Ear.Slot < 0 || ReceiverTab != 1) return false;
	OutCloseness = FMath::Clamp(Ear.Close, 0., 1.); bOutLocked = Ear.bLocked;
	return OutCloseness > 0.;
}

void FS47FreeformSession::StepCrosstalk(double Dt)
{
	using namespace S47CrosstalkLocal;
	Ear.Slot = -1; LiveRec.bSet = false;
	if (!S47Crosstalk::On() || !M || !RulesLive() || InTutorial() || !FMath::IsFinite(Dt) || Dt <= 0) return;
	const S47HiveCore::FMind* Mind = S47Hive::LiveMind();
	if (!Mind || S47Hive::GameSeed() != Seed()) return;
	const double Now = Clock();
	const int32 Night = NightOf(Now), Week = S47Crosstalk::WeekOf(Night);
	if (Week <= 0) return;
	if (Ear.Session != this || Ear.Seed != Seed() || Ear.Night != Night) { Ear = FEar(); Ear.Session = this; Ear.Seed = Seed(); Ear.Night = Night; }

	// 1. where tonight's acts really are, for the hive's bearings (a scenario's place, seeded and known all night)
	Ear.NextPlaces -= Dt;
	if (Ear.NextPlaces <= 0 && Happenings && EventPlaces)
	{
		Ear.NextPlaces = 2.;
		const FS47Happenings& H = *Happenings;
		for (const FS47HiveEmission& E : S47Hive::TonightEmissions())
		{
			if (E.ActId.IsNone() || E.bAtSaro) continue;
			const FString A = E.ActId.ToString();
			FString PlaceId; double X = 0, Z = 0; bool bXZ = false;
			if (A == TEXT("scen_cattleguard")) PlaceId = H.CattleGuardPlace();
			else if (A == TEXT("scen_schoolyard")) PlaceId = H.SchoolYardPlace();
			else if (A == TEXT("siege")) PlaceId = H.SiegePlace();
			else if (A == TEXT("pump")) PlaceId = H.PumpPlace();
			else if (A == TEXT("redhill")) PlaceId = H.RedHillPlace();
			else if (A == TEXT("grade")) PlaceId = H.GradePlace();
			else if (A == TEXT("scen_cairn")) { PlaceId = H.CairnPlace(); bXZ = H.CairnPlaceAt(X, Z); }
			else if (A == TEXT("scen_ce5")) { PlaceId = H.Ce5Place(); bXZ = H.Ce5PlaceAt(X, Z); }
			else continue;
			if (!bXZ && !PlaceId.IsEmpty()) if (const FS47EventPlace* P = EventPlaces->Find(PlaceId)) { X = P->X; Z = P->Z; bXZ = true; }
			if (bXZ) S47Hive::SetActPlace(Night, E.ActId, X, Z, PlaceId.IsEmpty() ? A : PlaceId);
		}
	}

	const TArray<FS47HiveEmission>& Tonight = S47Hive::TonightEmissions(); // (REVIEW5-20261125: the hive's cache, no array a frame)
	if (Tonight.IsEmpty()) return;
	Rekey(Ear, Tonight);
	const bool bStation = HasPower() && FS47FieldRadio::InSaroBuilding(M);
	const FJob* Job = CurrentJob();
	const bool bReceiver = Job && HasPower() && M->Story && M->Story->Rx.bPowered && !Held() && TerminalOnGlass() && ActiveTerminal == 1 && M->World && M->World->Area == TEXT("saro");
	const bool bTune = bReceiver && ReceiverTab == 1;
	const bool bCautious = Mind->Plan.Mood == S47HiveCore::MCautious;
	const double AudioNow = M->Audio && M->Audio->Ctx.IsValid() ? M->Audio->Ctx->CurrentTime() : 0.;
	FVector2D Player = FVector2D::ZeroVector;
	const bool bPlayer = EventPlaces && EventPlaces->PlayerRoad(Player);

	int32 Best = -1;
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
			M->UI->Toast(S47Crosstalk::OnAirToast(S, Job ? S47Crosstalk::CarrierMhz(EffectiveProfile(*Job), Night, E.Slot) : 0.), 7);
			UE_LOG(LogTemp, Display, TEXT("S47: crosstalk: on the air, night %d slot %d (%s, %s, strength %.2f, week %d%s)"), Night, E.Slot, E.ActId.IsNone() ? TEXT("lure") : *E.ActId.ToString(), S47Hive::PatternName(E.Pattern), E.Strength, Week, S.bBearing ? TEXT(", a bearing") : TEXT(", no bearing"));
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
		if (E.Heard == ES47HiveHeard::Caught && Week >= 2 && E.bBearing && !E.bAtSaro && bPlayer && Now <= E.ActClock + S47Crosstalk::FollowAfterS)
		{
			FVector2D To; FString Target;
			if (!CrosstalkTarget(E, To, Target)) continue;
			if (FVector2D::Distance(Player, To) <= S47Crosstalk::FollowM) Ear.Arrived |= B;
			// (a lure: the drawing out is the act itself)
			bool bCame = E.bLure;
			const int32 Act = E.ActId.IsNone() ? -1 : S47Hive::Find(E.ActId);
			for (int32 K = 0; K < Mind->Plan.Count && !bCame; ++K) bCame = Act >= 0 && Mind->Plan.Act[K] == Act && Mind->Plan.bShown[K];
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
			if ((Ear.Arrived & B) && bCame)
			{
				S47Hive::NoteEmission(E.Slot, ES47HiveHeard::Followed);
				if (M->UI) M->UI->Toast(TEXT("CROSSTALK / This is where the carrier pointed."), 6);
				if (!Ear.bFollowSaid && M->FieldRadio && M->FieldRadio->HearsDaleNow()) { Ear.bFollowSaid = true; M->FieldRadio->Message(S47Crosstalk::DaleLine(3)); }
				UE_LOG(LogTemp, Display, TEXT("S47: crosstalk: night %d slot %d followed out to %s"), Night, E.Slot, *Target);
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
	const double At = S47Crosstalk::CarrierMhz(EffectiveProfile(*Job), Night, K, bReacted && bCautious ? S47Crosstalk::ShyKHz : 0.);
	const FS47Rx& Rx = M->Story->Rx;
	const double Close = bTune ? S47Crosstalk::Closeness(Rx.Frequency, At) : 0.;
	if (bTune && S47Crosstalk::OnIt(Rx.Frequency, At)) Ear.Hold[K] += Dt;
	else Ear.Hold[K] = FMath::Max(0., Ear.Hold[K] - Dt * .5);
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
	if (bTarget && bKeep)
		bCircled = Places->NoteCircle(FS47Places::NoteCrosstalk, Target, To.X, To.Y, Now, DayNumber, S.SpreadDeg, FMath::Max(3600., E.ActClock + S47Crosstalk::FollowAfterS - Now));
	if (bCircled && S47Tension::PromisesOn())
	{
		Ear.Promised |= B;
		UE_LOG(LogTemp, Display, TEXT("S47: tension promise: night %d slot %d, %s circled at %s, held for the player until %s"), Night, K, E.ActId.IsNone() ? TEXT("lure") : *E.ActId.ToString(), *Target, *S47Crosstalk::ClockWords(PromiseEnd(E)));
	}
	else if (bTarget && !bKeep) UE_LOG(LogTemp, Display, TEXT("S47: tension promise: night %d slot %d, %s not circled (nothing that can be kept there), the bearing in the notebook"), Night, K, *E.ActId.ToString());
	const FString Id = S47Crosstalk::RecordId(Night, K);
	if (!HasFinding(Id)) RecordEvidence(Id, S47Crosstalk::RecordText(E, S, Now, At));
	const int32 Marks = S47Crosstalk::MarksFor(ThisWeek), Counted = Marks > 0 ? NoteStanding(Marks) : 0;
	if (M->UI)
	{
		const FString Said = StandingSaid(Marks, Counted);
		M->UI->Toast(S47Crosstalk::CaughtToast(S, E.BearingDeg, bCircled) + (Said.IsEmpty() ? FString() : TEXT(" ") + Said), 7);
	}
	if (M->FieldRadio && M->FieldRadio->HearsDaleNow())
	{
		const int32 Line = All == 0 ? 0 : bCircled && Bearing == 0 ? 1 : E.bLure && Lures == 0 ? 2 : -1;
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
	return bOk;
}
