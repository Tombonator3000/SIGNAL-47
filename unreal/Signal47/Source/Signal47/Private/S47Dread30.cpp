// DREAD-LEDGER-20261202: see the header.
#include "S47Dread30.h"
#include "S47Aftermath.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47HiveAuthor.h"
#include "S47LoudSlots.h"
#include "S47NightLights.h"
#include "S47NightTally.h"
#include "S47WeekCase.h"
#include "S47WeekCaseChurch.h"
#include "S47WeekCaseField.h"
#include "S47WeekCasePost.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Crc.h"

namespace S47Dread30Local
{
	TAutoConsoleVariable<int32> CvLedgerCache(TEXT("s47.perf.LedgerCache"), 1, TEXT("N-39: the ledger and the dead air stop building strings every frame: the dread cvars are looked up once per beat (the pointer is kept, the value read each time, so a change in F10 counts at once), the dead air asks the ledger only once its hour is near, the close pass checks its cheap gates before the findings. 0: the old way each frame. Same verdicts, same log."));
	TMap<FName, IConsoleVariable*> BeatVars; // the pointers only (never the values)
	TAutoConsoleVariable<int32> CvLedger(TEXT("s47.dread.Ledger"), 1, TEXT("DREAD-LEDGER-20261202 (FELT-0212 D, beat 12): the night's signature scares are drawn through one memory: at most one a night before night 22, two after, never two nights running in weeks 1-2; variants without replacement, saved; never before night 5 or 22:00, on the night of or after a taking, or on nights 25 and 27; a learned cue used once as a lie the week after. 0: no ledger: Want is always false (the wrong call and the walkie echo never come) and the beats wired with their own gates (night operator, lights, false relief, empty chair, note ahead, quiet gap, gap tape) come by those alone, as before the ledger. Read each time."));
	// DREAD-QUIET-20261202 (S47Dread30.h)
	TAutoConsoleVariable<int32> CvQuiet(TEXT("s47.dread.Quiet"), 1, TEXT("DREAD-QUIET-20261202 (horror critique 2, 1-2): the dread beats do not explain themselves: no toast, no thought, no find sound, no heartbeat on the pad at the moment; the trace lands quietly in the notebook and the night sheet in plain words. None of them pays (the measured gap, the note ahead, the truck pulse). Their signs are not counted as real danger. The dishes: no camera pull, one at a time, at most three times a game. 0: as before (each beat explained, the measured gap and the note ahead paid)."));
	TAutoConsoleVariable<int32> CvRhythm(TEXT("s47.dread.Rhythm"), 1, TEXT("DREAD-QUIET-20261202 (horror critique 2, 3): no metronome: week 2 a seed-drawn silence of one to three nights after each signature night (never a one-night gap twice running), week 3 at most four nights with a planned dead-quiet night, never three running; week 3 written for three beats only. 0: as before (never two nights running in weeks 1-2, week 3 pressed every night)."));
	TAutoConsoleVariable<int32> CvBig(TEXT("s47.dread.BigNights"), 1, TEXT("DREAD-QUIET-20261202 (horror critique 2, 4): the dread ledger plans nothing on a week case's night, a big night's round or the finale's nights 28-30 (and the lights and the dishes' live turn keep off 28-30 by their own gates too). 0: as before."));
	// Beat, first night, variants, at most this many a week, the weeks it is written for (bit w-1), has a lie, a consequence of a taking.
	// A beat only plays when its own switch s47.dread.<Beat> exists and is on. The pacing (horror-master): week 1 silence (night 3 the
	// empty ring); week 2 your things turn (walkie echo, logon, wrong call, truck pulse; the first quiet gap); week 3 the evidence turns
	// (gap tape, the take while away, dishes toward SARO, the empty chair, false relief; the 47-minute gap); week 4 the room turns (the
	// window, the lights, the note ahead, dishes toward the truck, false relief again).
	constexpr uint8 W1 = 1, W2 = 2, W3 = 4, W4 = 8;
	const S47Dread30::FDef Table[] = {
		{ TEXT("WrongCall"), 8, 4, 1, W2 },                        // 1: slowed, from mid-word, last night's call again, the same take twice
		{ TEXT("GapTape"), 1, 2, 1, 0, false, true },              // 2: at the taking: 0 the hole written, 1 erased (week 4)
		{ TEXT("ArrayFaces"), 8, 5, 1, W3 | W4 },                  // 3: one dish, toward SARO, toward the truck, the live follow (DREAD-ARRAY: from night 8; the variant salts which dishes and how many)
		{ TEXT("QuietGap"), 1, 2, 1, 0, false, true },             // 4: at the taking: 0 the quiet waking, 1 the 47-minute gap (week 3)
		{ TEXT("NightOperator"), 8, 3, 1, W2 | W3 | W4, false },  // 5: the logon (w2), the take while away (w3), the seated one (w4)
		{ TEXT("LightsFail"), 22, 1, 1, W4, false },               // 6: once, after a visit that held
		{ TEXT("EmptyChair"), 15, 2, 1, W3, false },               // 7: at most two a game
		{ TEXT("WalkieEcho"), 8, 12, 3, W2 },                      // 8: twelve delays, never the same twice
		{ TEXT("TruckPulse"), 8, 4, 2, W3 },                       // 9: from week 2, written to have come by week 3 (DREAD-ARRAY: the variant sets how many pulses, 7 to 13)
		{ TEXT("FalseRelief"), 15, 2, 1, W3 | W4, false },         // 10: once in week 3, once in week 4
		{ TEXT("AheadNote"), 8, 3, 1, W4, false },                 // 11: once a week from week 2 (after a taking); written for week 4
		{ TEXT("NearGap"), 15, 2, 1, 0, false },                   // 12 DREAD-QUIET: a hunt got away from leaves minutes missing (S47Aftermath); twice a game at most
		{ TEXT("LampsDie"), 12, 2, 1, 0, false },                  // 13 LIGHT-ROOMS-20261203: the yard's lamps die toward the player (S47NightLights; its switch is s47.lamps.ApproachDie); twice a game at most
		{ TEXT("Blink"), 15, 2, 1, 0, false },                     // 14 BLACK-MOMENT-20261204: the black moment at a near moment (S47DreadBlink); twice a game at most, a candidate only with In.bBlink
		{ TEXT("MarkMoved"), 1, 2, 1, 0, false, true },            // 15 N-34: at the second taking and after, the player's own pencil mark nearest the place is carried to where they were taken (S47Taken, s47.dread.MarkMoved); a consequence, as the gap tape
		{ TEXT("SleepTape"), 15, 2, 1, 0, false },                 // 16 SLEEP-TAPE-20261205 (N-35): the hall recorder ran while the player slept (FS47Tape::AfterSleep, asked on the sleep's night and hour); its own gate: once a game, twice with the rhythm
		{ TEXT("PlaceGap"), 8, 2, 1, 0, false, true },             // 17 N-83: the place of a taking keeps minutes (S47Aftermath, s47.dread.PlaceGap); a consequence: Record on its night, never in a plan
		// 18-24 N-91 BODY-BUDGET-20261205 (s47.body.Budget, S47Body.h): the body beats told on T+1 to T+3; consequences, Record only
		{ TEXT("BodyWake"), 8, 3, 1, 0, false, true },
		{ TEXT("BodyWalk"), 8, 3, 1, 0, false, true },
		{ TEXT("BodyHair"), 8, 3, 1, 0, false, true },
		{ TEXT("BodyNose"), 8, 3, 1, 0, false, true },
		{ TEXT("BodyWatch"), 8, 3, 1, 0, false, true },
		{ TEXT("BodySleep"), 8, 3, 1, 0, false, true },
		{ TEXT("BodyGlimpse"), 8, 3, 1, 0, false, true },
	};
	uint32 Mix(uint32 H)
	{
		H ^= H >> 16; H *= 0x85ebca6bu; H ^= H >> 13; H *= 0xc2b2ae35u; H ^= H >> 16;
		return H;
	}
	uint32 Hash(int32 Seed, int32 Night, const TCHAR* Beat, uint32 Salt)
	{
		uint32 H = Mix(uint32(Seed) * 2654435761u ^ 0x5d1e47u);
		H = Mix(H ^ (uint32(Night) * 40503u));
		if (Beat) H = Mix(H ^ FCrc::StrCrc32(*FString(Beat).ToLower()));
		return Mix(H ^ Salt);
	}
	double Chance(int32 Night)
	{
		switch (S47Dread30::Week(Night)) { case 1: return .45; case 2: return .5; default: return .8; } // DREAD-WIRE-20261202: silence matters
	}
	S47Dread30::FLedger GLive;
}

TArrayView<const S47Dread30::FDef> S47Dread30::Defs() { return MakeArrayView(S47Dread30Local::Table); }
const S47Dread30::FDef* S47Dread30::DefOf(FName Beat)
{
	for (const FDef& D : Defs()) if (FName(D.Beat) == Beat) return &D;
	return nullptr;
}
bool S47Dread30::IsBodyRow(FName Beat)
{
	static const FName Rows[] = { FName(TEXT("BodyWake")), FName(TEXT("BodyWalk")), FName(TEXT("BodyHair")), FName(TEXT("BodyNose")),
		FName(TEXT("BodyWatch")), FName(TEXT("BodySleep")), FName(TEXT("BodyGlimpse")) };
	for (const FName& R : Rows) if (R == Beat) return true;
	return false;
}
int32 S47Dread30::Week(int32 Night) { return FMath::Clamp((FMath::Max(1, Night) - 1) / 7 + 1, 1, 4); }
int32 S47Dread30::Cap(int32 Night) { return Night >= 22 ? 2 : 1; }
bool S47Dread30::Quiet() { return S47Dread30Local::CvQuiet.GetValueOnAnyThread() != 0; }
bool S47Dread30::Rhythm() { return S47Dread30Local::CvRhythm.GetValueOnAnyThread() != 0; }
bool S47Dread30::BigNights() { return S47Dread30Local::CvBig.GetValueOnAnyThread() != 0; }
uint8 S47Dread30::MustMask(const FDef& D, bool bRhythm)
{
	// DREAD-QUIET-20261202: week 3 is written for three (the dishes, the take, the false relief); the truck pulse and the chair are free
	const FName B(D.Beat);
	if (bRhythm && (B == FName(TEXT("TruckPulse")) || B == FName(TEXT("EmptyChair")))) return uint8(D.MustWeeks & ~S47Dread30Local::W3);
	// REVIEW-QUIET-20261202 (1): week 4 has only nights 22-24 left (25-30 barred) and one a night: the dishes, the seated one and the lights
	if (bRhythm && (B == FName(TEXT("AheadNote")) || B == FName(TEXT("FalseRelief")))) return uint8(D.MustWeeks & ~S47Dread30Local::W4);
	return D.MustWeeks;
}
int32 S47Dread30::CapFor(const FIn& In, int32 Night) { return In.bRhythm ? 1 : Cap(Night); }
bool S47Dread30::InPlay(const FIn& In, FName Beat)
{
	// BLACK-MOMENT-20261204: the black moment only when the game says its switch is on (In.bBlink): every month drawn without it is as before
	if (Beat == FName(TEXT("Blink"))) return In.bBlink;
	if (Beat == FName(TEXT("SleepTape"))) return In.bSleep; // SLEEP-TAPE-20261205: only when the rest asks (FS47Tape::AfterSleep)
	// REVIEW-QUIET-20261202 (2): the near gap is this change's own beat: with all three switches at 0 the ledger is exactly as before
	return Beat != FName(TEXT("NearGap")) || In.bQuiet || In.bRhythm || In.bBig;
}
int32 S47Dread30::GameCap(FName Beat, bool bQuiet) { return bQuiet && Beat == FName(TEXT("ArrayFaces")) ? 3 : 0; }
int32 S47Dread30::DeadNight(int32 Seed) { return 16 + int32(S47Dread30Local::Hash(Seed, 3, nullptr, 0xdeadu) % 5u); }
bool S47Dread30::GapOk(int32 InWeek, int32 Gap, int32 PrevGap, int32 Least)
{
	if (Gap < FMath::Max(Least, InWeek <= 2 ? 1 : 0)) return false;
	if (Gap == 0 && PrevGap == 0) return false; // never three running
	if (Gap == 1 && PrevGap == 1) return false; // never every other night (8, 10, 12)
	return true;
}
bool S47Dread30::QuietTrace(const FString& Id)
{
	return Quiet() && (Id.StartsWith(TEXT("dread_")) || Id.StartsWith(TEXT("gap-")) || Id.StartsWith(TEXT("gaptape-")) || Id.StartsWith(TEXT("ahead-")));
}
namespace S47Dread30Local
{
	int32 WeekEnd(int32 Night) { const int32 W = S47Dread30::Week(Night); return W >= 4 ? 30 : W * 7; }
}

// ---------- the ledger ----------

bool S47Dread30::FLedger::NightBarred(int32 Night, int32 TakenOn, FName Beat)
{
	if (Night == AuthoredA || Night == AuthoredB) return true;
	if (TakenOn > 0 && (Night == TakenOn || Night == TakenOn + 1)) return true;
	if (Beat == FName(TEXT("WrongCall")) && Night == AuthoredB - 1) return true; // night 27's eve
	return false;
}
bool S47Dread30::FLedger::Barred(const FIn& In, int32 Night, FName Beat)
{
	if (NightBarred(Night, In.TakenOn, Beat)) return true;
	// DREAD-QUIET-20261202: the rest of the game's big nights and the finale are its own; week 3's planned dead-quiet night
	if (In.bBig && (Night >= FinaleFrom || (In.BigNight && In.BigNight(Night)))) return true;
	if (In.bRhythm && Night == DeadNight(In.Seed)) return true;
	return false;
}
int32 S47Dread30::FLedger::CountOf(FName Beat) const
{
	int32 N = 0;
	for (const FDone& D : Done) N += D.Beat == Beat && D.Variant != Opening ? 1 : 0;
	return N;
}
TArray<int32> S47Dread30::FLedger::SignatureNights(int32 Before) const
{
	TArray<int32> Out;
	for (const FDone& D : Done)
	{
		const FDef* Def = DefOf(D.Beat);
		if (Def && !Def->bConsequence && D.Night < Before) Out.AddUnique(D.Night);
	}
	Out.Sort();
	return Out;
}
int32 S47Dread30::FLedger::OpenUnderRhythm(const FIn& In) const
{
	using namespace S47Dread30Local;
	const TArray<int32> Ns = SignatureNights(In.Night);
	int32 L1 = Ns.Num() > 0 ? Ns.Last() : 0, L2 = Ns.Num() > 1 ? Ns[Ns.Num() - 2] : 0;
	const int32 Wk = Week(In.Night);
	int32 InWeek = 0;
	for (const int32 N : Ns) InWeek += Week(N) == Wk ? 1 : 0;
	int32 Open = 0;
	for (int32 N = In.Night; N <= WeekEnd(In.Night); ++N)
	{
		if (Barred(In, N, NAME_None)) continue;
		if (Week(N) <= 3)
		{
			if (InWeek >= QuietWeekNights) break;
			if (L1 > 0 && !GapOk(Week(N), N - L1 - 1, L2 > 0 ? L1 - L2 - 1 : -1, 0)) continue;
			++InWeek;
		}
		Open += CapFor(In, N); L2 = L1; L1 = N;
	}
	return Open;
}
int32 S47Dread30::FLedger::DoneOn(int32 Night) const
{
	int32 N = 0;
	for (const FDone& D : Done) N += D.Night == Night ? 1 : 0;
	return N;
}
int32 S47Dread30::FLedger::SignatureOn(int32 Night) const
{
	int32 N = 0;
	for (const FDone& D : Done) { const FDef* Def = DefOf(D.Beat); N += D.Night == Night && Def && !Def->bConsequence ? 1 : 0; }
	return N;
}
int32 S47Dread30::FLedger::BodyRowsOn(int32 Night) const
{
	int32 N = 0;
	for (const FDone& D : Done) N += D.Night == Night && IsBodyRow(D.Beat) ? 1 : 0;
	return N;
}
int32 S47Dread30::FLedger::BodyOn(int32 Night) const
{
	const FName Pg(TEXT("PlaceGap"));
	int32 N = 0;
	for (const FDone& D : Done) N += D.Night == Night && (D.Beat == Pg || IsBodyRow(D.Beat)) ? 1 : 0;
	return N;
}
bool S47Dread30::FLedger::HadOn(int32 Night, FName Beat) const
{
	for (const FDone& D : Done) if (D.Night == Night && D.Beat == Beat) return true;
	return false;
}
bool S47Dread30::FLedger::Due(const FDef& D, int32 Night, bool bRhythm) const
{
	const FName B(D.Beat);
	if (D.bConsequence || !(MustMask(D, bRhythm) & (1 << (Week(Night) - 1))) || DoneInWeek(B, Week(Night)) > 0) return false;
	if (D.bLies && LieDue(B, Night)) return true;
	for (int32 V = 0; V < D.Variants; ++V) if (!Used(B, V)) return true;
	return false;
}
int32 S47Dread30::FLedger::DoneInWeek(FName Beat, int32 InWeek) const
{
	int32 N = 0;
	for (const FDone& D : Done) N += D.Beat == Beat && D.Variant != Opening && Week(D.Night) == InWeek ? 1 : 0;
	return N;
}
bool S47Dread30::FLedger::Used(FName Beat, int32 Variant) const
{
	for (const FDone& D : Done) if (D.Beat == Beat && D.Variant == Variant) return true;
	return false;
}
bool S47Dread30::FLedger::LieDue(FName Beat, int32 Night) const
{
	const FDef* Def = DefOf(Beat);
	if (Used(Beat, Lie) || (Def && (!Def->bLies || Def->bConsequence))) return false;
	for (const FDone& D : Done) if (D.Beat == Beat && !D.bLie && D.Variant != Opening && Week(D.Night) < Week(Night)) return true;
	return false;
}

const TArray<FName>& S47Dread30::FLedger::Tonight(const FIn& In)
{
	using namespace S47Dread30Local;
	// HIVE-AUTHOR-20261203: drawn again under a new hive list while nothing of tonight has come or is under way (key 0: as before)
	if (PlanNight == In.Night && (PlanKey == In.HiveKey || DoneOn(In.Night) > 0 || HeldOn(In.Night, NAME_None) > 0)) return Plan;
	static const TArray<FName> None;
	if (!In.bOn) return None;
	PlanNight = In.Night;
	PlanKey = In.HiveKey;
	Plan.Reset();
	auto Has = [&](FName B) { return !In.Available || In.Available(B); };
	if (Barred(In, In.Night, NAME_None)) return Plan;
	if (In.Night < FirstNight)
	{
		const FName Call(TEXT("WrongCall"));
		if (In.Night == 3 && Has(Call) && !Used(Call, Opening)) Plan.Add(Call);
		return Plan;
	}
	// DREAD-WIRE-20261202: the first two weeks keep their silences: never two nights running (the taking's consequences not counted)
	// DREAD-QUIET-20261202: with the rhythm, the silences are the seed's instead (below), and weeks 2 and 3 have at most four nights
	const bool bRhythmWeek = In.bRhythm && Week(In.Night) <= 3;
	if (!In.bRhythm && Week(In.Night) <= 2 && SignatureOn(In.Night - 1) > 0) return Plan;
	const TArray<int32> Before = bRhythmWeek ? SignatureNights(In.Night) : TArray<int32>();
	if (bRhythmWeek)
	{
		int32 InWeek = 0;
		for (const int32 N : Before) InWeek += Week(N) == Week(In.Night) ? 1 : 0;
		if (InWeek >= QuietWeekNights) return Plan;
	}
	struct FCand { FName Beat; bool bDue; uint32 Order; float Rank; };
	TArray<FCand> Cands;
	int32 NDue = 0;
	for (const FDef& D : Defs())
	{
		const FName B(D.Beat);
		if (D.bConsequence || !Has(B) || !InPlay(In, B) || In.Night < D.MinNight || Barred(In, In.Night, B) || DoneInWeek(B, Week(In.Night)) >= D.PerWeek) continue;
		if (const int32 GC = GameCap(B, In.bQuiet); GC > 0 && CountOf(B) >= GC) continue; // DREAD-QUIET-20261202
		bool bLeft = LieDue(B, In.Night);
		for (int32 V = 0; V < D.Variants && !bLeft; ++V) bLeft = !Used(B, V);
		if (!bLeft) continue;
		const bool bDue = Due(D, In.Night, In.bRhythm);
		// HIVE-AUTHOR-20261203: only what the hive's plan lists tonight; a beat its week is written for always passes (the hive ranks it)
		if (In.HiveLists && !bDue && !In.HiveLists(B)) continue;
		NDue += bDue ? 1 : 0;
		Cands.Add({ B, bDue, Hash(In.Seed, In.Night, D.Beat, 0x0d4u), In.HiveRank ? In.HiveRank(B) : 0.f });
	}
	// DREAD-WIRE-20261202: the week presses when the beats still due in it fill what is left of it (open nights by their caps)
	// (in the first two weeks every other night at most)
	bool bPress = false;
	if (bRhythmWeek)
	{
		// DREAD-QUIET-20261202: the week presses only when what is due needs (nearly) every night the rhythm can still give it; the
		// silence after the last signature night is the seed's (pressed: the least the rhythm allows)
		bPress = NDue > 0 && NDue >= OpenUnderRhythm(In) - 1;
		if (Before.Num() > 0)
		{
			const int32 L1 = Before.Last(), L2 = Before.Num() > 1 ? Before[Before.Num() - 2] : 0;
			const int32 Least = bPress ? 0 : (Week(In.Night) <= 2 ? 1 : 0) + int32(Hash(In.Seed, L1, nullptr, 0x9a9u) % 3u);
			if (!GapOk(Week(In.Night), In.Night - L1 - 1, L2 > 0 ? L1 - L2 - 1 : -1, Least)) return Plan;
		}
	}
	else
	{
		int32 Open = 0, Last = In.Night - 10;
		for (int32 N = In.Night; N <= WeekEnd(In.Night); ++N)
		{
			if (Barred(In, N, NAME_None) || (!In.bRhythm && Week(In.Night) <= 2 && N == Last + 1)) continue;
			Open += CapFor(In, N); Last = N;
		}
		bPress = NDue > 0 && NDue >= Open - PressSlack;
		// REVIEW-QUIET-20261202 (1): week 4 keeps one of its open nights quiet, unless what is due needs it
		if (In.bRhythm && Week(In.Night) >= 4 && !bPress)
		{
			bool bQuietHad = false;
			int32 OpenLeft = 0;
			for (int32 N = 22; N <= WeekEnd(In.Night); ++N)
			{
				if (Barred(In, N, NAME_None)) continue;
				if (N < In.Night) bQuietHad |= SignatureOn(N) == 0;
				else ++OpenLeft;
			}
			if (!bQuietHad && OpenLeft <= 1) return Plan;
		}
	}
	if (!bPress)
	{
		const double P = bRhythmWeek && Week(In.Night) == 3 ? .65 : Chance(In.Night);
		if (double(Hash(In.Seed, In.Night, nullptr, 0x70u) % 10000u) / 10000. >= P) return Plan;
	}
	// what the week is written for first, then the night's own order
	Cands.Sort([](const FCand& A, const FCand& B) { return A.bDue != B.bDue ? A.bDue : A.Rank != B.Rank ? A.Rank > B.Rank : A.Order < B.Order; }); // (HIVE-AUTHOR: the hive's rank; all 0 without it)
	for (int32 I = 0; I < Cands.Num() && I < CapFor(In, In.Night) + Spares; ++I) Plan.Add(Cands[I].Beat);
	return Plan;
}

bool S47Dread30::FLedger::Want(const FIn& In, FName Beat, int32& OutVariant, bool* bOutLie)
{
	using namespace S47Dread30Local;
	OutVariant = -1;
	if (bOutLie) *bOutLie = false;
	AskedNight = In.Night;
	const FDef* D = DefOf(Beat);
	if (!In.bOn || !D || (In.Available && !In.Available(Beat)) || !InPlay(In, Beat)) return false;
	if (In.Hour < In.MinHour || In.Hour >= 30) return false;
	if (Barred(In, In.Night, Beat)) return false;
	if (D->bConsequence) return false; // happens at the taking by its own gates (Record), never asked
	const int32 Rank = Tonight(In).IndexOfByKey(Beat);
	if (Rank == INDEX_NONE) return false;
	if (Rank >= CapFor(In, In.Night) && In.Hour < SpareHour) return false; // a spare waits for the first choices until 01:00
	// consequences on the night count (nothing after a taking's), and so does a slot another beat holds while it plays out
	// N-91 (s47.body.Budget): a told body beat fills the night for the free beats, never for one the week is written for (no rows: as before)
	int32 Filled = DoneOn(In.Night);
	if (Filled > 0)
		if (const int32 Body = BodyRowsOn(In.Night); Body > 0 && Due(*D, In.Night, In.bRhythm)) Filled -= Body;
	if (Filled + HeldOn(In.Night, Beat) >= CapFor(In, In.Night)) return false;
	for (const FDone& X : Done) if (X.Night == In.Night && X.Beat == Beat) return false;
	// LIGHT-ROOMS-20261203: the lamps dying toward the player and the lights failing toward the player never share a night (had or under way)
	{
		const FName Lamps(TEXT("LampsDie")), Lights(TEXT("LightsFail"));
		const FName Other = Beat == Lamps ? Lights : Beat == Lights ? Lamps : NAME_None;
		if (!Other.IsNone())
		{
			for (const FDone& X : Done) if (X.Night == In.Night && X.Beat == Other) return false;
			for (const FDone& H : Holds) if (H.Night == In.Night && H.Beat == Other) return false;
		}
	}
	if (In.Night < FirstNight)
	{
		if (In.Night != 3 || Beat != FName(TEXT("WrongCall")) || Used(Beat, Opening)) return false;
		OutVariant = Opening;
		return true;
	}
	if (DoneInWeek(Beat, Week(In.Night)) >= D->PerWeek) return false;
	if (const int32 GC = GameCap(Beat, In.bQuiet); GC > 0 && CountOf(Beat) >= GC) return false; // DREAD-QUIET-20261202
	if (LieDue(Beat, In.Night))
	{
		OutVariant = Lie;
		if (bOutLie) *bOutLie = true;
		return true;
	}
	TArray<int32> Left;
	for (int32 V = 0; V < D->Variants; ++V) if (!Used(Beat, V)) Left.Add(V);
	if (Left.IsEmpty()) return false;
	OutVariant = Left[Hash(In.Seed, In.Night, D->Beat, 0x7a1u) % uint32(Left.Num())];
	return true;
}

void S47Dread30::FLedger::Did(int32 Night, FName Beat, int32 Variant, bool bLie)
{
	if (Beat.IsNone() || Night <= 0) return;
	FDone X; X.Night = Night; X.Beat = Beat; X.Variant = bLie ? Lie : Variant; X.bLie = bLie || Variant == Lie;
	Done.Add(X);
	Release(Beat);
}

void S47Dread30::FLedger::Reserve(int32 Night, FName Beat)
{
	if (Beat.IsNone() || Night <= 0) return;
	Release(Beat);
	FDone H; H.Night = Night; H.Beat = Beat;
	Holds.Add(H);
}
void S47Dread30::FLedger::Release(FName Beat) { Holds.RemoveAll([Beat](const FDone& H) { return H.Beat == Beat; }); }
int32 S47Dread30::FLedger::HeldOn(int32 Night, FName Except) const
{
	int32 N = 0;
	for (const FDone& H : Holds) N += H.Night == Night && H.Beat != Except ? 1 : 0;
	return N;
}

S47J::FObj S47Dread30::FLedger::Save() const
{
	S47J::FObj O = S47J::New();
	TArray<FString> L;
	for (const FDone& D : Done) L.Add(FString::Printf(TEXT("%d:%s:%d:%d"), D.Night, *D.Beat.ToString(), D.Variant, D.bLie ? 1 : 0));
	S47J::Set(O, TEXT("done"), L);
	if (PlanNight > 0)
	{
		S47J::Set(O, TEXT("planNight"), PlanNight);
		TArray<FString> P;
		for (const FName& B : Plan) P.Add(B.ToString());
		S47J::Set(O, TEXT("plan"), P);
	}
	return O;
}

void S47Dread30::FLedger::Load(const S47J::FObj& O)
{
	Reset();
	if (!O.IsValid()) return;
	for (const FString& S : S47J::Strs(O, TEXT("done")))
	{
		TArray<FString> P;
		S.ParseIntoArray(P, TEXT(":"));
		if (P.Num() < 3) continue;
		FDone D; D.Night = FMath::Clamp(FCString::Atoi(*P[0]), 0, 36500); D.Beat = FName(*P[1]); D.Variant = FCString::Atoi(*P[2]);
		D.bLie = P.Num() > 3 && P[3] == TEXT("1");
		if (D.Night > 0 && DefOf(D.Beat)) Done.Add(D);
	}
	PlanNight = FMath::Max(0, S47J::Int(O, TEXT("planNight")));
	for (const FString& B : S47J::Strs(O, TEXT("plan"))) if (DefOf(FName(*B))) Plan.Add(FName(*B));
}

// ---------- the game's ledger ----------

bool S47Dread30::On() { return S47Dread30Local::CvLedger.GetValueOnGameThread() != 0; }
bool S47Dread30::BeatOn(FName Beat)
{
	// LIGHT-ROOMS-20261203: the lamps' beat has its switch with the lamps (s47.lamps.ApproachDie, S47NightLights)
	if (Beat == FName(TEXT("LampsDie"))) return S47NightLights::LampsDieOn();
	// N-39 (s47.perf.LedgerCache): the pointer is kept per beat, the value is read each call
	if (LedgerCache())
	{
		IConsoleVariable** Hit = S47Dread30Local::BeatVars.Find(Beat);
		if (!Hit)
		{
			IConsoleVariable* Found = IConsoleManager::Get().FindConsoleVariable(*(FString(TEXT("s47.dread.")) + Beat.ToString()));
			if (!Found) return false; // (not kept: a cvar made later is found later)
			Hit = &S47Dread30Local::BeatVars.Add(Beat, Found);
		}
		return (*Hit)->GetInt() > 0;
	}
	return BeatOnSlow(Beat);
}
bool S47Dread30::BeatOnSlow(FName Beat)
{
	if (Beat == FName(TEXT("LampsDie"))) return S47NightLights::LampsDieOn();
	const IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(*(FString(TEXT("s47.dread.")) + Beat.ToString()));
	return V && V->GetInt() > 0;
}
bool S47Dread30::LedgerCache() { return S47Dread30Local::CvLedgerCache.GetValueOnAnyThread() != 0; }
S47Dread30::FLedger& S47Dread30::Live() { return S47Dread30Local::GLive; }
S47Dread30::FIn S47Dread30::InFor(const FS47FreeformSession& F, double AtClock)
{
	FIn In;
	In.bOn = On() && F.Active() && !F.InTutorial();
	In.Seed = F.Seed();
	const double Clock = AtClock >= 0 ? AtClock : F.Clock(); // SLEEP-TAPE-20261205
	In.Night = FS47FreeformSession::NightOf(Clock);
	In.Hour = FS47Happenings::NightHour(Clock);
	In.TakenOn = F.Aftermath ? F.Aftermath->TakenOn() : 0;
	In.Available = [](FName B) { return BeatOn(B); };
	In.bBlink = BeatOn(FName(TEXT("Blink"))); // BLACK-MOMENT-20261204 (s47.dread.Blink)
	// DREAD-QUIET-20261202: the switches, and the game's own big nights: the week cases' nights and the big night's rounds after the
	// first (the first, night 2 or 3, is before the ledger's beats but for the empty ring, which keeps its night)
	In.bQuiet = Quiet(); In.bRhythm = Rhythm(); In.bBig = BigNights();
	if (In.bBig)
	{
		const TArray<int32> Big = BigNightsOf(F);
		In.BigNight = [Big](int32 N) { return Big.Contains(N); };
	}
	// HIVE-AUTHOR-20261203 (s47.hive.Author): only the beats tonight's plan lists, in its order; a beat not in the hive's table as before
	if (In.bOn)
	{
		uint16 Mask = 0; TArray<float> Rank;
		if (S47HiveAuthor::DreadTonight(In.Night, Mask, Rank))
		{
			// HIVE-MARK-20261203 (W8, s47.hive.Wired): a beat outside the table the Hive still owns (the yard's lamps) by its tactic
			In.HiveLists = [Mask, Night = In.Night](FName B) { const int32 R = S47HiveAuthor::DreadRowOf(B); return R < 0 ? S47HiveAuthor::ListsOther(B, Night) : ((Mask >> R) & 1) != 0; };
			In.HiveRank = [Rank](FName B) { const int32 R = S47HiveAuthor::DreadRowOf(B); return Rank.IsValidIndex(R) ? Rank[R] : 0.f; };
			In.HiveKey = 0x48000000u | uint32(Mask);
		}
	}
	return In;
}
TArray<int32> S47Dread30::BigNightsOf(const FS47FreeformSession& F)
{
	TArray<int32> Big;
	if (F.WeekCase) Big.Add(F.WeekCase->CaseNight());
	if (F.WeekPost) Big.Add(F.WeekPost->PostNow().Night);
	if (F.WeekChurch) Big.Add(F.WeekChurch->PlannedNight());
	if (F.WeekField) Big.Add(F.WeekField->PlannedNight());
	if (F.Happenings)
	{
		Big.Add(F.Happenings->BigLatest());
		if (F.Happenings->BigAhead() >= 1) Big.Add(F.Happenings->BigPlan().Night);
		if (FS47Happenings::BigFixedOn()) for (int32 R = 1; R < FS47Happenings::BigRounds; ++R) Big.Add(FS47Happenings::BigFixedNight(R));
	}
	Big.RemoveAll([](int32 N) { return N < FirstNight; });
	return Big;
}
bool S47Dread30::CalmEve(int32 Night)
{
	if (!On() || !Rhythm()) return true;
	return Live().SignatureOn(Night - 1) == 0;
}
// LOUD-SLOTS-20261203 (s47.hive.LoudSlots): a beat the ledger gives must still have room in the night's loud budget (May: nothing spent;
// the slot is spent when the beat begins, Reserve, or happens, Did). A beat the week is written for and still owes (Due), and the week-1
// opening ring (the story's), count but are never refused. A refused beat keeps its week.
static bool S47DreadMust(int32 Night, FName Beat)
{
	if (Night < S47Dread30::FirstNight) return true; // (the night-3 empty ring: the only beat before night 5)
	const S47Dread30::FDef* D = S47Dread30::DefOf(Beat);
	return D && S47Dread30::Live().Due(*D, Night, S47Dread30::Rhythm());
}
static bool S47DreadLoud(const S47Dread30::FIn& In, FName Beat)
{
	return S47LoudSlots::May(S47LoudSlots::ESys::Dread, In.Night, In.Hour, S47DreadMust(In.Night, Beat), Beat.ToString());
}
bool S47Dread30::Want(const FS47FreeformSession& F, FName Beat, int32& OutVariant, bool* bOutLie)
{
	const FIn In = InFor(F);
	return Live().Want(In, Beat, OutVariant, bOutLie) && S47DreadLoud(In, Beat);
}
bool S47Dread30::WantAt(const FS47FreeformSession& F, FName Beat, int32& OutVariant, double Hour, double MinHour)
{
	FIn In = InFor(F);
	const double NowHour = In.Hour;
	if (Hour >= 0) In.Hour = Hour;
	In.MinHour = MinHour;
	if (!Live().Want(In, Beat, OutVariant)) return false;
	In.Hour = NowHour; // (the slot by the hour it is now, not the hour it is judged at)
	return S47DreadLoud(In, Beat);
}
void S47Dread30::Reserve(FName Beat, bool bAwaitSight)
{
	if (!On()) return;
	const int32 Night = Live().AskedNight;
	S47LoudSlots::Took(S47LoudSlots::ESys::Dread, Night, S47DreadMust(Night, Beat), Beat.ToString(), bAwaitSight); // (LOUD-SLOTS: it has begun)
	Live().Reserve(Night, Beat);
}
void S47Dread30::Release(FName Beat)
{
	FLedger& L = Live();
	// Another beat may have changed AskedNight while this one was playing.
	if (const FDone* Held = L.Holds.FindByPredicate([Beat](const FDone& X) { return X.Beat == Beat; }))
		S47LoudSlots::Untake(S47LoudSlots::ESys::Dread, Held->Night, Beat.ToString());
	L.Release(Beat);
}
void S47Dread30::Did(FName Beat, int32 Variant, bool bLie)
{
	FLedger& L = Live();
	S47LoudSlots::Took(S47LoudSlots::ESys::Dread, L.AskedNight, S47DreadMust(L.AskedNight, Beat), Beat.ToString()); // (LOUD-SLOTS: it happened)
	L.Did(L.AskedNight, Beat, Variant, bLie);
	S47HiveAuthor::NoteDreadBeat(Beat, L.AskedNight); // HIVE-AUTHOR-20261203: what the player does after it is learned
	UE_LOG(LogTemp, Display, TEXT("S47: dread: %s variant %d on night %d%s"), *Beat.ToString(), Variant, L.AskedNight, bLie ? TEXT(" (the lie)") : TEXT(""));
}
void S47Dread30::Record(int32 Night, FName Beat, int32 Variant, bool bLie)
{
	if (!On() || Night <= 0) return;
	S47LoudSlots::ConfirmSight(S47LoudSlots::ESys::Dread, Night, Beat.ToString());
	Live().Did(Night, Beat, Variant, bLie);
	S47HiveAuthor::NoteDreadBeat(Beat, Night); // HIVE-AUTHOR-20261203
	UE_LOG(LogTemp, Display, TEXT("S47: dread: %s variant %d on night %d recorded%s"), *Beat.ToString(), Variant, Night, bLie ? TEXT(" (the lie)") : TEXT(""));
}
void S47Dread30::End(FName Beat, const TCHAR* Why)
{
	if (!On()) return;
	S47NightTally::End(S47LoudSlots::ESys::Dread, Beat.ToString(), Why);
}
S47J::FObj S47Dread30::Save() { return Live().Save(); }
void S47Dread30::Load(const S47J::FObj& O) { Live().Load(O); }

// ---------- self test ----------

bool S47Dread30::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s dread ledger: %s"), b ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= b; };
	// Thirty nights, every beat in the build, asked every quarter hour from 20:00 to 06:00; a taking on TakenNight (0: none) at 02:00,
	// its consequences (the quiet gap, the gap tape) recorded at it as the game does (Record: no Want, nothing holds them back).
	// DREAD-QUIET-20261202: bNew: the switches on as the game has them (the rhythm, the big nights, the quiet caps), the game's big nights
	// as the fixed story has them (the week cases on 12, 18 and 26, the big night's rounds on 13 and 16)
	auto BigModel = [](int32 N) { return N == 12 || N == 13 || N == 16 || N == 18 || N == 26; };
	auto RunW = [BigModel](int32 Seed, int32 TakenNight, bool bOn, TFunction<bool(FName)> Avail, bool bNew)
	{
		FLedger L;
		for (int32 Night = 1; Night <= 30; ++Night)
			for (double Hour = 20; Hour < 30; Hour += .25)
			{
				const bool bTakenNow = TakenNight > 0 && (Night > TakenNight || (Night == TakenNight && Hour >= 26));
				if (bOn && Night == TakenNight && Hour == 26)
					for (const FDef& D : Defs())
						if (D.bConsequence && (!Avail || Avail(FName(D.Beat)))) L.Did(Night, FName(D.Beat), Week(Night) == 3 ? 1 : 0);
				for (const FDef& D : Defs())
				{
					FIn In; In.bOn = bOn; In.Seed = Seed; In.Night = Night; In.Hour = Hour; In.Available = Avail;
					In.TakenOn = bTakenNow ? TakenNight : 0;
					if (bNew) { In.bQuiet = In.bRhythm = In.bBig = true; In.BigNight = BigModel; }
					int32 V = -1; bool bLie = false;
					if (L.Want(In, FName(D.Beat), V, &bLie)) L.Did(Night, FName(D.Beat), V, bLie);
				}
			}
		return L;
	};
	auto Run = [&RunW](int32 Seed, int32 TakenNight, bool bOn, TFunction<bool(FName)> Avail) { return RunW(Seed, TakenNight, bOn, MoveTemp(Avail), false); };
	auto IsConsequence = [](FName B) { const FDef* D = DefOf(B); return D && D->bConsequence; };
	bool bNoRepeat = true, bCap = true, bGates = true, bWeekly = true, bLies = true, bHours = true, bMust = true, bAfter = true, bConsequences = true, bApart = true;
	int32 Total = 0, LiesSeen = 0, Openings = 0;
	FString Missed;
	for (int32 Seed = 1; Seed <= 12; ++Seed)
	{
		const int32 Taken = Seed % 3 == 0 ? 12 + Seed % 7 : 0;
		const FLedger L = Run(Seed * 7919, Taken, true, {});
		TSet<FString> Pairs;
		TMap<int32, int32> SeenOn; // signature beats so far on a night, consequences counted (what Want saw)
		bool bConseq = false;
		for (const FDone& D : L.Done)
		{
			if (IsConsequence(D.Beat))
			{
				bConseq |= D.Night == Taken;
				bConsequences &= D.Night == Taken;
				SeenOn.FindOrAdd(D.Night)++;
				continue;
			}
			++Total; LiesSeen += D.bLie ? 1 : 0; Openings += D.Variant == Opening ? 1 : 0;
			const FString Key = FString::Printf(TEXT("%s/%d"), *D.Beat.ToString(), D.Variant);
			bNoRepeat &= !Pairs.Contains(Key); Pairs.Add(Key);
			bCap &= L.SignatureOn(D.Night) <= Cap(D.Night);
			bApart &= Week(D.Night) > 2 || L.SignatureOn(D.Night - 1) == 0;
			bAfter &= SeenOn.FindRef(D.Night) < Cap(D.Night); // nothing over the cap once a consequence has filled the night
			SeenOn.FindOrAdd(D.Night)++;
			bGates &= D.Night != AuthoredA && D.Night != AuthoredB && !(D.Beat == FName(TEXT("WrongCall")) && D.Night == AuthoredB - 1);
			bGates &= D.Night >= FirstNight || (D.Night == 3 && D.Variant == Opening);
			bGates &= !(Taken > 0 && D.Night == Taken + 1);
			if (const FDef* Def = DefOf(D.Beat)) { bGates &= D.Variant == Opening || D.Night >= Def->MinNight; bWeekly &= L.DoneInWeek(D.Beat, Week(D.Night)) <= Def->PerWeek; }
			if (D.bLie)
			{
				bool bEarlier = false;
				for (const FDone& E : L.Done) bEarlier |= E.Beat == D.Beat && !E.bLie && E.Variant != Opening && Week(E.Night) < Week(D.Night);
				int32 N = 0; for (const FDone& E : L.Done) N += E.Beat == D.Beat && E.bLie ? 1 : 0;
				bLies &= bEarlier && N == 1 && DefOf(D.Beat)->bLies;
			}
		}
		bConsequences &= Taken <= 0 || bConseq;
		// each beat lands in every week it is written for
		for (const FDef& Def : Defs())
			for (int32 W = 1; W <= 4; ++W)
				if ((Def.MustWeeks & (1 << (W - 1))) && L.DoneInWeek(FName(Def.Beat), W) == 0)
				{
					bMust = false;
					if (Missed.Len() < 200) Missed += FString::Printf(TEXT(" %s/w%d(seed %d)"), Def.Beat, W, Seed);
				}
	}
	Check(Total > 60, FString::Printf(TEXT("twelve 30-night runs draw %d signature beats (%d lies, %d week-1 empty rings)"), Total, LiesSeen, Openings));
	Check(bNoRepeat, TEXT("no beat comes twice in the same form (beat, variant) in a month"));
	Check(bCap, TEXT("at most one signature beat a night before night 22, two from night 22 (all eleven beats together)"));
	Check(bGates, TEXT("nothing before night 5 (but the empty ring on night 3), on nights 25 and 27, the call not on 26, nothing on a taking's night or the night after, no beat before its first night"));
	Check(bWeekly, TEXT("each beat within its weekly cap (the wrong call once a week)"));
	Check(bLies && LiesSeen > 0, TEXT("a learned cue is used once as a lie, only in a week after it really happened, only by a beat that has a lie"));
	Check(bMust, TEXT("every beat lands in each week it is written for, over twelve seeds with takings (w2 the call, the echo, the logon; w3 the take, the dishes, the chair, the false relief, the truck; w4 the window, the lights, the note ahead, the dishes, the false relief)") + Missed);
	Check(bApart, TEXT("weeks 1-2 keep their silences: never a signature beat two nights running (the week-2 chance is one in two)"));
	Check(bAfter && bConsequences, TEXT("the quiet gap and the gap tape come at the taking past the ledger, and fill the night: no beat after them that night"));
	// hours: before 22:00 nothing, from night 5
	{
		FLedger L; FIn In; In.Seed = 3; In.Night = 12; In.Hour = 21.9;
		int32 V = 0; bool bAny = false;
		for (const FDef& D : Defs()) bAny |= L.Want(In, FName(D.Beat), V);
		bHours &= !bAny;
		In.Night = 3; In.Hour = 26;
		bHours &= L.Want(In, FName(TEXT("WrongCall")), V) && V == Opening && !L.Want(In, FName(TEXT("WalkieEcho")), V);
		Check(bHours, TEXT("before 22:00 no beat asks in vain; night 3 has only the empty ring"));
	}
	// deterministic per seed, different seeds differ
	{
		const FLedger A = Run(4711, 0, true, {}), B = Run(4711, 0, true, {}), C = Run(4712, 0, true, {});
		auto Same = [](const FLedger& X, const FLedger& Y)
		{
			if (X.Done.Num() != Y.Done.Num()) return false;
			for (int32 I = 0; I < X.Done.Num(); ++I) if (X.Done[I].Night != Y.Done[I].Night || X.Done[I].Beat != Y.Done[I].Beat || X.Done[I].Variant != Y.Done[I].Variant) return false;
			return true;
		};
		Check(Same(A, B) && !Same(A, C), TEXT("the same seed draws the same month; another seed another"));
		// a save in the middle of the month, loaded, goes on the same
		FLedger S;
		S.Load(S47J::Read(S47J::Write(A.Save())));
		Check(Same(A, S) && S.PlanNight == A.PlanNight && S.Plan == A.Plan, TEXT("saved and loaded: the same ledger"));
		FLedger Old; Old.Load(S47J::FObj());
		Check(Old.Done.IsEmpty() && Old.PlanNight == 0, TEXT("an older save (no \"dread\") starts with an empty ledger"));
	}
	// switches
	{
		const FLedger Off = Run(99, 0, false, {});
		Check(Off.Done.IsEmpty(), TEXT("s47.dread.Ledger 0: no beat at all"));
		const FLedger Only = Run(99, 0, true, [](FName B) { return B == FName(TEXT("WrongCall")) || B == FName(TEXT("WalkieEcho")); });
		bool bOnly = Only.Done.Num() > 0, bCall = false, bEcho = false;
		for (const FDone& D : Only.Done) { bOnly &= D.Beat == FName(TEXT("WrongCall")) || D.Beat == FName(TEXT("WalkieEcho")); bCall |= D.Beat == FName(TEXT("WrongCall")) && D.Variant != Opening; bEcho |= D.Beat == FName(TEXT("WalkieEcho")); }
		Check(bOnly && bCall && bEcho, FString::Printf(TEXT("only the beats in the build are drawn (this slice: the wrong call and the walkie echo, %d in a month)"), Only.Done.Num()));
	}
	// DREAD-WIRE-20261202: the spares, the consequences, the beats without a lie, the call sites' rule
	{
		bool bFound = false, bSpare = true;
		for (int32 Seed = 1; Seed <= 400 && !bFound; ++Seed)
			for (int32 Night = 8; Night <= 21 && !bFound; ++Night)
			{
				FLedger L; FIn In; In.Seed = Seed; In.Night = Night; In.Hour = 22.5;
				const TArray<FName> Plan = L.Tonight(In);
				if (Plan.Num() < 2) continue;
				bFound = true;
				int32 V = 0;
				bSpare &= !L.Want(In, Plan[1], V);                 // the spare waits at 22:30
				In.Hour = 25.25;
				bSpare &= L.Want(In, Plan[1], V);                  // and may from 01:00 when nothing has come
				L.Did(Night, Plan[1], V);
				bSpare &= !L.Want(In, Plan[0], V);                 // then the night is full
			}
		Check(bFound && bSpare, TEXT("the plan's spares wait for 01:00 and take the night only if the first choice had no moment"));
		FLedger L; FIn In; In.Seed = 5; In.Night = 12; In.Hour = 23;
		int32 V = 0;
		bool bCons = !L.Want(In, FName(TEXT("QuietGap")), V) && !L.Want(In, FName(TEXT("GapTape")), V);
		for (int32 I = 0; I < 6; ++I) L.Did(9, FName(TEXT("QuietGap")), 0);
		bCons &= L.SignatureOn(9) == 0 && L.DoneOn(9) == 6;
		Check(bCons, TEXT("a consequence is never asked of the ledger (Record only), comes as often as its own gates say, and fills its night"));
		FLedger N; N.Did(10, FName(TEXT("NightOperator")), 0); N.Did(10, FName(TEXT("WrongCall")), 1);
		Check(!N.LieDue(FName(TEXT("NightOperator")), 17) && N.LieDue(FName(TEXT("WrongCall")), 17), TEXT("a beat with no lie written is never offered as one (it would block it for good)"));
		int32 Asked = 0;
		auto Ask = [&Asked](bool b) { return [&Asked, b]() { ++Asked; return b; }; };
		const bool bRule = Allow(true, false, Ask(false)) && !Allow(false, false, Ask(true)) && !Allow(false, true, Ask(true)) && !Allow(true, true, Ask(false)) && Allow(true, true, Ask(true));
		// a beat playing out holds its slot: nothing else takes the night over the cap meanwhile; broken off, the slot is free again
		{
			bool bHold = false;
			for (int32 Seed = 1; Seed <= 400 && !bHold; ++Seed)
			{
				FLedger H; FIn Hi; Hi.Seed = Seed; Hi.Night = 23; Hi.Hour = 25.5; // week 4: two a night
				const TArray<FName> Plan = H.Tonight(Hi);
				if (Plan.Num() < 3) continue;
				int32 HV = 0;
				bHold = H.Want(Hi, Plan[0], HV);
				H.Reserve(23, Plan[0]);
				bHold &= H.Want(Hi, Plan[1], HV);
				H.Did(23, Plan[1], HV);
				bHold &= !H.Want(Hi, Plan[2], HV) && H.Want(Hi, Plan[0], HV); // the held one may still come, nobody else
				H.Release(Plan[0]);
				bHold &= H.Want(Hi, Plan[2], HV);
				H.Reserve(23, Plan[2]); H.Did(23, Plan[2], HV);
				bHold &= H.Holds.IsEmpty() && H.SignatureOn(23) == 2;
			}
			Check(bHold, TEXT("a beat that plays out (the window, the lights) holds the night's slot until it is recorded or broken off: the cap is never passed"));
		}
		// the earliest hour: 22:00 for near contact; a beat that is not (the logon by the hour the player left, the lights) may be earlier
		{
			bool bEarly = false;
			for (int32 Seed = 1; Seed <= 400 && !bEarly; ++Seed)
			{
				FLedger E; FIn Ei; Ei.Seed = Seed; Ei.Night = 23; Ei.Hour = 20.5;
				int32 EV = 0;
				const FName Op(TEXT("NightOperator"));
				if (E.Want(Ei, Op, EV)) break; // must not: before 22:00
				Ei.MinHour = 19;
				bEarly = E.Want(Ei, Op, EV);
			}
			Check(bEarly, TEXT("before 22:00 nothing by default; with an earlier first hour (the logon, the take, the lights) the beat may come at 20:30"));
		}
		Check(bRule && Asked == 2, TEXT("s47.dread.Ledger 0: each beat by its own gates alone, as before; on: its own gates AND the ledger, asked only past the own gates"));
	}
	// ---------- DREAD-QUIET-20261202: the rhythm, the big nights, the quiet caps ----------
	{
		Check(!GapOk(2, 0, -1, 0) && GapOk(2, 1, -1, 0) && !GapOk(2, 1, 1, 0) && GapOk(2, 2, 1, 0) && !GapOk(2, 1, -1, 2) && GapOk(2, 3, -1, 3)
			&& GapOk(3, 0, -1, 0) && !GapOk(3, 0, 0, 0) && !GapOk(3, 1, 1, 0) && GapOk(3, 1, 0, 0) && !GapOk(3, 1, -1, 2),
			TEXT("DREAD-QUIET: the gaps: week 2 a night of silence at least, week 3 none needed; never three running, never a one-night gap twice running; the seed's least kept"));
		bool bDeadIn = true;
		TSet<int32> Deads;
		for (int32 Seed = 1; Seed <= 200; ++Seed) { const int32 Dn = DeadNight(Seed * 31); bDeadIn &= Dn >= 16 && Dn <= 20; Deads.Add(Dn); }
		Check(bDeadIn && Deads.Num() >= 4, TEXT("DREAD-QUIET: week 3's dead-quiet night is the seed's, from night 16 to 20"));
		const FDef* Tp = DefOf(FName(TEXT("TruckPulse")));
		const FDef* Ec = DefOf(FName(TEXT("EmptyChair")));
		const FDef* Op = DefOf(FName(TEXT("NightOperator")));
		Check(Tp && Ec && Op && MustMask(*Tp, true) == 0 && MustMask(*Ec, true) == 0 && MustMask(*Tp, false) == Tp->MustWeeks && MustMask(*Op, true) == Op->MustWeeks
			&& GameCap(FName(TEXT("ArrayFaces")), true) == 3 && GameCap(FName(TEXT("ArrayFaces")), false) == 0 && GameCap(FName(TEXT("WrongCall")), true) == 0,
			TEXT("DREAD-QUIET: week 3 written for three beats (the truck pulse and the chair to the free pool); the dishes at most three times a game; 0 as before"));
		FIn Bi; Bi.Seed = 5; Bi.bBig = true; Bi.BigNight = BigModel;
		FIn BiOff = Bi; BiOff.bBig = false;
		Check(FLedger::Barred(Bi, 28, NAME_None) && FLedger::Barred(Bi, 30, NAME_None) && FLedger::Barred(Bi, 12, NAME_None) && FLedger::Barred(Bi, 26, NAME_None) && !FLedger::Barred(Bi, 23, NAME_None)
			&& !FLedger::Barred(BiOff, 28, NAME_None) && !FLedger::Barred(BiOff, 12, NAME_None),
			TEXT("DREAD-QUIET: the week cases' nights, the big nights and the finale's 28-30 are barred; s47.dread.BigNights 0 as before"));
		Check(QuietTrace(TEXT("dread_take")) == Quiet() && QuietTrace(TEXT("gap-measured-16-3600")) == Quiet() && QuietTrace(TEXT("ahead-minute-9")) == Quiet() && !QuietTrace(TEXT("taken-9-3600")) && !QuietTrace(TEXT("place_windmill")),
			TEXT("DREAD-QUIET: the dread beats' traces are kept quietly (no find sound) with s47.dread.Quiet; nothing else is"));
		bool bMetronome = false, bRunning = false, bWeekCap = true, bBigKept = true, bDead = true, bMustQ = true, bCapAF = true, bNoTaking = false, bOneMiss = true, bCap4 = true;
		int32 MissedWithTaking = 0, Seeds = 0, TakingSeeds = 0;
		TSet<FString> Patterns;
		FString Seen;
		for (int32 Seed = 1; Seed <= 40; ++Seed)
		{
			const int32 Taken = Seed % 3 == 0 ? 12 + Seed % 7 : 0;
			const FLedger L = RunW(Seed * 7919, Taken, true, {}, true);
			for (int32 N = 22; N <= 24; ++N) bCap4 &= L.SignatureOn(N) <= 1;
			int32 SeedMissed = 0;
			const TArray<int32> Ns = L.SignatureNights(31);
			FString Pat;
			int32 InWeek[5] = { 0, 0, 0, 0, 0 };
			for (int32 I = 0; I < Ns.Num(); ++I)
			{
				const int32 N = Ns[I];
				++InWeek[Week(N)];
				if (N >= 8 && N <= 21) Pat += FString::Printf(TEXT("%d "), N);
				bBigKept &= !BigModel(N) && N < FinaleFrom;
				bDead &= N != DeadNight(Seed * 7919);
				if (I + 1 < Ns.Num() && Ns[I + 1] <= 14 && Ns[I + 1] - N == 1) bRunning = true;
				if (I + 2 < Ns.Num() && Ns[I + 2] <= 21)
				{
					bRunning |= Ns[I + 2] - N == 2;
					bMetronome |= Ns[I + 1] - N == 2 && Ns[I + 2] - Ns[I + 1] == 2;
				}
			}
			bWeekCap &= InWeek[2] <= QuietWeekNights && InWeek[3] <= QuietWeekNights;
			Patterns.Add(Pat);
			bCapAF &= L.CountOf(FName(TEXT("ArrayFaces"))) <= 3;
			if (Seen.Len() < 160) Seen += FString::Printf(TEXT(" [%d: %s]"), Seed, *Pat.TrimEnd());
			for (const FDef& Def : Defs())
				for (int32 W = 1; W <= 4; ++W)
					if ((MustMask(Def, true) & (1 << (W - 1))) && L.DoneInWeek(FName(Def.Beat), W) == 0)
					{
						if (Taken > 0) { ++MissedWithTaking; ++SeedMissed; }
						else bMustQ = false;
					}
			bOneMiss &= SeedMissed <= 1;
			TakingSeeds += Taken > 0 ? 1 : 0;
			bNoTaking |= Taken == 0;
			++Seeds;
		}
		Check(!bMetronome && !bRunning, TEXT("DREAD-QUIET: no metronome: never every other night three times (8, 10, 12), never two nights running in week 2 or three in week 3, over forty seeds;") + Seen);
		Check(Patterns.Num() >= 3, FString::Printf(TEXT("DREAD-QUIET: the seeds draw different weeks 2-3 (%d patterns over %d seeds)"), Patterns.Num(), Seeds));
		Check(bCap4, TEXT("REVIEW-QUIET: with the rhythm, one signature beat a night on 22-24 too"));
		Check(bWeekCap && bDead, TEXT("DREAD-QUIET: weeks 2 and 3 at most four signature nights each, and week 3's dead-quiet night has none"));
		Check(bBigKept, TEXT("DREAD-QUIET: nothing on the week cases' nights, the big nights or the finale's 28-30"));
		Check(bNoTaking && bMustQ && bOneMiss && MissedWithTaking < TakingSeeds, FString::Printf(TEXT("DREAD-QUIET: the press keeps: every beat lands in each week it is written for; a taking that blocks a week's nights costs at most one, in fewer than all such games (%d missed over %d seeds with a taking)"), MissedWithTaking, TakingSeeds));
		// REVIEW-QUIET-20261202 (1): week 4 with the big nights barred and takings in it: one a night, and a quiet night whenever the week
		// allows it (here: without the lights, two beats written for three open nights)
		{
			bool bOne = true, bQuietNight = true, bMust4 = true;
			const FDef* Ah = DefOf(FName(TEXT("AheadNote"))); const FDef* Fr = DefOf(FName(TEXT("FalseRelief")));
			const bool bMask = Ah && Fr && !(MustMask(*Ah, true) & S47Dread30Local::W4) && !(MustMask(*Fr, true) & S47Dread30Local::W4) && (MustMask(*Ah, false) & S47Dread30Local::W4) && (MustMask(*Fr, false) & S47Dread30Local::W4);
			for (int32 Seed = 1; Seed <= 24; ++Seed)
				for (const int32 Taken : { 0, 22, 23 })
				{
					const FLedger L = RunW(Seed * 104729, Taken, true, [](FName B) { return B != FName(TEXT("LightsFail")); }, true);
					int32 Quiet4 = 0;
					for (int32 N = 22; N <= 24; ++N) { bOne &= L.SignatureOn(N) <= 1; Quiet4 += L.SignatureOn(N) == 0 ? 1 : 0; }
					for (int32 N = 25; N <= 30; ++N) bOne &= L.SignatureOn(N) == 0;
					if (Taken == 0)
					{
						bQuietNight &= Quiet4 >= 1;
						bMust4 &= L.DoneInWeek(FName(TEXT("ArrayFaces")), 4) > 0 && L.DoneInWeek(FName(TEXT("NightOperator")), 4) > 0;
					}
				}
			const FLedger Full = RunW(7, 0, true, {}, true);
			bool bAll3 = true;
			for (const TCHAR* B : { TEXT("ArrayFaces"), TEXT("NightOperator"), TEXT("LightsFail") }) bAll3 &= Full.DoneInWeek(FName(B), 4) > 0;
			Check(bMask && bOne && bQuietNight && bMust4 && bAll3, TEXT("REVIEW-QUIET: week 4 is written for three (the dishes, the seated one, the lights), one a night on 22-24 and nothing after, with takings; a quiet night there whenever the week allows it"));
		}
		// REVIEW-QUIET-20261202 (2): all three switches at 0: the near gap is no candidate (the ledger exactly as before)
		{
			FIn Old; Old.Seed = 3; Old.Night = 17; Old.Hour = 25.5;
			FIn New = Old; New.bQuiet = true;
			Check(!InPlay(Old, FName(TEXT("NearGap"))) && InPlay(Old, FName(TEXT("WrongCall"))) && InPlay(New, FName(TEXT("NearGap"))), TEXT("REVIEW-QUIET: the near gap is in the ledger only with the new switches"));
			bool bNoNear = true;
			for (int32 Seed = 1; Seed <= 12; ++Seed) bNoNear &= Run(Seed * 7919, 0, true, {}).CountOf(FName(TEXT("NearGap"))) == 0;
			Check(bNoNear, TEXT("REVIEW-QUIET: with the switches at 0 no month draws a near gap"));
		}
		Check(bCapAF, TEXT("DREAD-QUIET: the dishes at most three times a game"));
		// BLACK-MOMENT-20261204 (s47.dread.Blink): no month draws it without In.bBlink; with it, never before night 15 or 22:00, never on a
		// taking's night or the next, a big night or the finale, at most once a week and twice a game
		{
			const FName Bk(TEXT("Blink"));
			FIn Old; Old.Seed = 3; Old.Night = 17; Old.Hour = 25.5;
			FIn New = Old; New.bBlink = true;
			bool bNone = true;
			for (int32 Seed = 1; Seed <= 12; ++Seed) bNone &= Run(Seed * 7919, 0, true, {}).CountOf(Bk) == 0 && RunW(Seed * 7919, 0, true, {}, true).CountOf(Bk) == 0;
			Check(!InPlay(Old, Bk) && InPlay(New, Bk) && bNone, TEXT("BLACK-MOMENT: the black moment is in the ledger only with its switch (every month drawn without it is as before)"));
			bool bGatesB = true; int32 Drawn = 0;
			for (int32 Seed = 1; Seed <= 40; ++Seed)
			{
				const int32 Taken = Seed % 3 == 0 ? 15 + Seed % 7 : 0;
				FLedger L;
				for (int32 Night = 1; Night <= 30; ++Night)
					for (double Hour = 20; Hour < 30; Hour += .25)
					{
						const bool bTakenNow = Taken > 0 && (Night > Taken || (Night == Taken && Hour >= 26));
						for (const FDef& D : Defs())
						{
							FIn In; In.Seed = Seed * 104729; In.Night = Night; In.Hour = Hour; In.TakenOn = bTakenNow ? Taken : 0;
							In.bQuiet = In.bRhythm = In.bBig = In.bBlink = true; In.BigNight = BigModel;
							int32 V = -1; bool bLie = false;
							if (L.Want(In, FName(D.Beat), V, &bLie))
							{
								if (FName(D.Beat) == Bk) bGatesB &= Night >= 15 && Hour >= LateHour && !(Taken > 0 && (Night == Taken || Night == Taken + 1)) && !BigModel(Night) && Night < FinaleFrom && !bLie;
								L.Did(Night, FName(D.Beat), V, bLie);
							}
						}
					}
				for (int32 W = 1; W <= 4; ++W) bGatesB &= L.DoneInWeek(Bk, W) <= 1;
				bGatesB &= L.CountOf(Bk) <= 2;
				Drawn += L.CountOf(Bk);
			}
			// alone in the build, on an open week-3 night after 22:00, some seed's ledger gives it (and never before 22:00 or night 15)
			bool bCan = false, bNever = true;
			for (int32 Seed = 1; Seed <= 400 && !bCan; ++Seed)
			{
				FLedger L1; FIn In; In.Seed = Seed; In.Night = 17; In.Hour = 22.5; In.bBlink = true; In.Available = [Bk](FName B) { return B == Bk; };
				int32 V = -1;
				FIn Early = In; Early.Hour = 21.5;
				FIn Before = In; Before.Night = 14;
				FLedger L2, L3;
				bNever &= !L2.Want(Early, Bk, V) && !L3.Want(Before, Bk, V);
				bCan = L1.Want(In, Bk, V) && V >= 0 && V < 2;
			}
			Check(bCan && bNever, TEXT("BLACK-MOMENT: alone in the build the ledger gives the black moment on an open night 17 after 22:00, never at 21:30 or on night 14"));
			Check(bGatesB, FString::Printf(TEXT("BLACK-MOMENT: with its switch the black moment comes from night 15 after 22:00, never on a taking's night or the next, a big night or the finale, once a week and twice a game at most (%d over forty months)"), Drawn));
		}
		// N-83 (s47.dread.PlaceGap): the place's minutes are a consequence of the taking: never in a night's plan, never asked, recorded
		{
			const FName Pg(TEXT("PlaceGap"));
			const FDef* PgDef = DefOf(Pg);
			bool bNeverAsked = true;
			for (int32 Seed = 1; Seed <= 40; ++Seed)
				for (int32 Night = 8; Night <= 24; ++Night)
				{
					FLedger PgL; FIn In; In.Seed = Seed; In.Night = Night; In.Hour = 23; In.TakenOn = Night - 2;
					int32 V = -1;
					bNeverAsked &= !PgL.Tonight(In).Contains(Pg) && !PgL.Want(In, Pg, V);
				}
			FLedger Rec; Rec.Did(18, Pg, Rec.CountOf(Pg)); Rec.Did(19, Pg, Rec.CountOf(Pg));
			const bool bOwnVariants = Rec.Used(Pg, 0) && Rec.Used(Pg, 1) && Rec.CountOf(Pg) == 2 && Rec.SignatureOn(18) == 0 && Rec.DoneOn(18) == 1;
			Check(PgDef && PgDef->bConsequence && bNeverAsked && bOwnVariants, TEXT("N-83: the place's minutes are a consequence: never in a night's plan or asked, recorded each with its own variant, filling its night without making it a signature night"));
		}
		// N-91 (s47.body.Budget): the body's told beats are consequences: counted apart, filling the night for the free beats only
		{
			const FName Hair(TEXT("BodyHair")), Walk(TEXT("BodyWalk")), Pg(TEXT("PlaceGap"));
			FLedger Bl; Bl.Did(19, Hair, 0); Bl.Did(19, Pg, 0); Bl.Did(20, Walk, 0);
			bool bRows = Bl.BodyOn(19) == 2 && Bl.BodyRowsOn(19) == 1 && Bl.BodyOn(20) == 1 && Bl.SignatureOn(19) == 0 && Bl.DoneOn(19) == 2 && Bl.HadOn(19, Hair) && !Bl.HadOn(20, Hair)
				&& IsBodyRow(Hair) && !IsBodyRow(Pg) && !IsBodyRow(FName(TEXT("WrongCall")));
			for (const TCHAR* B : { TEXT("BodyWake"), TEXT("BodyWalk"), TEXT("BodyHair"), TEXT("BodyNose"), TEXT("BodyWatch"), TEXT("BodySleep"), TEXT("BodyGlimpse") })
			{
				const FDef* Bd = DefOf(FName(B));
				bRows &= Bd && Bd->bConsequence && Bd->MustWeeks == 0 && IsBodyRow(FName(B));
			}
			FLedger Saved; Saved.Load(S47J::Read(S47J::Write(Bl.Save())));
			bRows &= Saved.BodyOn(19) == 2 && Saved.BodyOn(20) == 1;
			Check(bRows, TEXT("N-91: the told body beats are consequence rows, counted with the place's minutes (BodyOn), never signature beats, kept through a save"));
			// a beat the week is written for is not held back by them; a free one is
			bool bDueKept = false, bFreeHeld = false;
			for (int32 Seed = 1; Seed <= 400 && !(bDueKept && bFreeHeld); ++Seed)
			{
				FIn In; In.Seed = Seed; In.Night = 19; In.Hour = 22.5;
				if (!bDueKept)
				{
					FLedger A; const TArray<FName> Plan = A.Tonight(In);
					const FDef* P0 = Plan.Num() > 0 ? DefOf(Plan[0]) : nullptr;
					int32 V = -1;
					if (P0 && A.Due(*P0, 19) && A.Want(In, Plan[0], V)) { A.Did(19, Hair, 0); bDueKept = A.Want(In, Plan[0], V); }
				}
				if (!bFreeHeld)
				{
					FLedger A;
					for (const FDef& Def : Defs()) if (MustMask(Def, false) & S47Dread30Local::W3) A.Did(15, FName(Def.Beat), 0);
					const TArray<FName> Plan = A.Tonight(In);
					const FDef* P0 = Plan.Num() > 0 ? DefOf(Plan[0]) : nullptr;
					int32 V = -1;
					if (P0 && !A.Due(*P0, 19) && A.Want(In, Plan[0], V)) { A.Did(19, Hair, 0); bFreeHeld = !A.Want(In, Plan[0], V); }
				}
			}
			Check(bDueKept && bFreeHeld, TEXT("N-91: a told body beat keeps a free signature beat off its night, never one the week is written for"));
			// week 3's press: a taking in week 3 with two told body beats on T+2 and one on T+3: every beat written for week 3 that lands
			// without them lands with them (forty seeds, the game's switches)
			bool bPressKept = true; int32 Pressed = 0; FString Lost;
			for (int32 Seed = 1; Seed <= 40; ++Seed)
			{
				const int32 Taken = 15 + Seed % 4; // 15 to 18
				FLedger Lw[2];
				for (int32 K = 0; K < 2; ++K)
				{
					FLedger& L = Lw[K];
					for (int32 Night = 1; Night <= 30; ++Night)
						for (double Hour = 20; Hour < 30; Hour += .25)
						{
							const bool bTakenNow = Night > Taken || (Night == Taken && Hour >= 26);
							if (Night == Taken && Hour == 26)
								for (const FDef& D : Defs()) if (D.bConsequence && !IsBodyRow(FName(D.Beat)) && FName(D.Beat) != Pg) L.Did(Night, FName(D.Beat), Week(Night) == 3 ? 1 : 0);
							if (K == 1 && Hour == 20 && Night == Taken + 2) { L.Did(Night, Hair, 0); L.Did(Night, FName(TEXT("BodyGlimpse")), 0); }
							if (K == 1 && Hour == 20 && Night == Taken + 3) L.Did(Night, Walk, 0);
							for (const FDef& D : Defs())
							{
								FIn In; In.Seed = Seed * 7919; In.Night = Night; In.Hour = Hour; In.TakenOn = bTakenNow ? Taken : 0;
								In.bQuiet = In.bRhythm = In.bBig = true; In.BigNight = BigModel;
								int32 V = -1; bool bLie = false;
								if (L.Want(In, FName(D.Beat), V, &bLie)) L.Did(Night, FName(D.Beat), V, bLie);
							}
						}
				}
				for (const FDef& Def : Defs())
					if ((MustMask(Def, true) & S47Dread30Local::W3) && Lw[0].DoneInWeek(FName(Def.Beat), 3) > 0)
					{
						++Pressed;
						if (Lw[1].DoneInWeek(FName(Def.Beat), 3) == 0) { bPressKept = false; if (Lost.Len() < 160) Lost += FString::Printf(TEXT(" %s(seed %d, taken %d)"), Def.Beat, Seed, Taken); }
					}
			}
			Check(bPressKept && Pressed > 0, FString::Printf(TEXT("N-91: week 3's pressed beats keep their nights with told body beats on T+2 and T+3 (%d landings over forty takings in week 3)"), Pressed) + Lost);
		}
		// N-39: the kept pointer answers as the lookup does, and follows a change made in the console
		{
			bool bSame = true;
			for (const FDef& D : Defs()) bSame &= BeatOn(D.Beat) == BeatOnSlow(D.Beat);
			bSame &= BeatOn(FName(TEXT("NoSuchBeatN39"))) == BeatOnSlow(FName(TEXT("NoSuchBeatN39")));
			Check(bSame, TEXT("N-39: BeatOn through the kept cvar pointers gives the lookup's answer for every beat (and for one that does not exist)"));
			bool bFollows = true;
			if (IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.dread.Blink")))
			{
				const int32 Was = Cv->GetInt();
				const EConsoleVariableFlags WasBy = EConsoleVariableFlags(Cv->GetFlags() & ECVF_SetByMask); // (SetByConsole wins over any lower priority)
				BeatOn(FName(TEXT("Blink"))); // (kept now)
				Cv->Set(0, ECVF_SetByConsole); bFollows &= !BeatOn(FName(TEXT("Blink"))) && !BeatOnSlow(FName(TEXT("Blink")));
				Cv->Set(1, ECVF_SetByConsole); bFollows &= BeatOn(FName(TEXT("Blink"))) && BeatOnSlow(FName(TEXT("Blink")));
				Cv->Set(Was, ECVF_SetByConsole);
				if (WasBy > ECVF_SetByConsole) Cv->Set(Was, WasBy);
			}
			Check(bFollows, TEXT("N-39: a change to a dread cvar counts at once through the kept pointer (the pointer is kept, not the value)"));
		}
		// s47.dread.Rhythm 0: the old rule (never two nights running in weeks 1-2)
		{
			const FLedger Was = Run(4711, 0, true, {});
			const TArray<int32> Ns = Was.SignatureNights(15);
			bool bOld = true;
			for (int32 I = 0; I + 1 < Ns.Num(); ++I) bOld &= Ns[I] < 5 || Ns[I + 1] - Ns[I] >= 2;
			Check(bOld, TEXT("DREAD-QUIET: s47.dread.Rhythm 0 keeps the old rule (never two nights running in weeks 1-2)"));
		}
	}
	return bOk;
}
