// DREAD-LEDGER-20261202: see the header.
#include "S47Dread30.h"
#include "S47Aftermath.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Crc.h"

namespace S47Dread30Local
{
	TAutoConsoleVariable<int32> CvLedger(TEXT("s47.dread.Ledger"), 1, TEXT("DREAD-LEDGER-20261202 (FELT-0212 D, beat 12): the night's signature scares are drawn through one memory: at most one a night before night 22, two after, never two nights running in weeks 1-2; variants without replacement, saved; never before night 5 or 22:00, on the night of or after a taking, or on nights 25 and 27; a learned cue used once as a lie the week after. 0: no ledger: Want is always false (the wrong call and the walkie echo never come) and the beats wired with their own gates (night operator, lights, false relief, empty chair, note ahead, quiet gap, gap tape) come by those alone, as before the ledger. Read each time."));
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
int32 S47Dread30::Week(int32 Night) { return FMath::Clamp((FMath::Max(1, Night) - 1) / 7 + 1, 1, 4); }
int32 S47Dread30::Cap(int32 Night) { return Night >= 22 ? 2 : 1; }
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
bool S47Dread30::FLedger::Due(const FDef& D, int32 Night) const
{
	const FName B(D.Beat);
	if (D.bConsequence || !(D.MustWeeks & (1 << (Week(Night) - 1))) || DoneInWeek(B, Week(Night)) > 0) return false;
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
	if (PlanNight == In.Night) return Plan;
	static const TArray<FName> None;
	if (!In.bOn) return None;
	PlanNight = In.Night;
	Plan.Reset();
	auto Has = [&](FName B) { return !In.Available || In.Available(B); };
	if (NightBarred(In.Night, In.TakenOn, NAME_None)) return Plan;
	if (In.Night < FirstNight)
	{
		const FName Call(TEXT("WrongCall"));
		if (In.Night == 3 && Has(Call) && !Used(Call, Opening)) Plan.Add(Call);
		return Plan;
	}
	// DREAD-WIRE-20261202: the first two weeks keep their silences: never two nights running (the taking's consequences not counted)
	if (Week(In.Night) <= 2 && SignatureOn(In.Night - 1) > 0) return Plan;
	struct FCand { FName Beat; bool bDue; uint32 Order; };
	TArray<FCand> Cands;
	int32 NDue = 0;
	for (const FDef& D : Defs())
	{
		const FName B(D.Beat);
		if (D.bConsequence || !Has(B) || In.Night < D.MinNight || NightBarred(In.Night, In.TakenOn, B) || DoneInWeek(B, Week(In.Night)) >= D.PerWeek) continue;
		bool bLeft = LieDue(B, In.Night);
		for (int32 V = 0; V < D.Variants && !bLeft; ++V) bLeft = !Used(B, V);
		if (!bLeft) continue;
		const bool bDue = Due(D, In.Night);
		NDue += bDue ? 1 : 0;
		Cands.Add({ B, bDue, Hash(In.Seed, In.Night, D.Beat, 0x0d4u) });
	}
	// DREAD-WIRE-20261202: the week presses when the beats still due in it fill what is left of it (open nights by their caps)
	// (in the first two weeks every other night at most)
	int32 Open = 0, Last = In.Night - 10;
	for (int32 N = In.Night; N <= WeekEnd(In.Night); ++N)
	{
		if (NightBarred(N, In.TakenOn, NAME_None) || (Week(In.Night) <= 2 && N == Last + 1)) continue;
		Open += Cap(N); Last = N;
	}
	const bool bPress = NDue > 0 && NDue >= Open - PressSlack;
	if (!bPress)
	{
		const double P = Chance(In.Night);
		if (double(Hash(In.Seed, In.Night, nullptr, 0x70u) % 10000u) / 10000. >= P) return Plan;
	}
	// what the week is written for first, then the night's own order
	Cands.Sort([](const FCand& A, const FCand& B) { return A.bDue != B.bDue ? A.bDue : A.Order < B.Order; });
	for (int32 I = 0; I < Cands.Num() && I < Cap(In.Night) + Spares; ++I) Plan.Add(Cands[I].Beat);
	return Plan;
}

bool S47Dread30::FLedger::Want(const FIn& In, FName Beat, int32& OutVariant, bool* bOutLie)
{
	using namespace S47Dread30Local;
	OutVariant = -1;
	if (bOutLie) *bOutLie = false;
	AskedNight = In.Night;
	const FDef* D = DefOf(Beat);
	if (!In.bOn || !D || (In.Available && !In.Available(Beat))) return false;
	if (In.Hour < In.MinHour || In.Hour >= 30) return false;
	if (NightBarred(In.Night, In.TakenOn, Beat)) return false;
	if (D->bConsequence) return false; // happens at the taking by its own gates (Record), never asked
	const int32 Rank = Tonight(In).IndexOfByKey(Beat);
	if (Rank == INDEX_NONE) return false;
	if (Rank >= Cap(In.Night) && In.Hour < SpareHour) return false; // a spare waits for the first choices until 01:00
	// consequences on the night count (nothing after a taking's), and so does a slot another beat holds while it plays out
	if (DoneOn(In.Night) + HeldOn(In.Night, Beat) >= Cap(In.Night)) return false;
	for (const FDone& X : Done) if (X.Night == In.Night && X.Beat == Beat) return false;
	if (In.Night < FirstNight)
	{
		if (In.Night != 3 || Beat != FName(TEXT("WrongCall")) || Used(Beat, Opening)) return false;
		OutVariant = Opening;
		return true;
	}
	if (DoneInWeek(Beat, Week(In.Night)) >= D->PerWeek) return false;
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
	const IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(*(FString(TEXT("s47.dread.")) + Beat.ToString()));
	return V && V->GetInt() > 0;
}
S47Dread30::FLedger& S47Dread30::Live() { return S47Dread30Local::GLive; }
S47Dread30::FIn S47Dread30::InFor(const FS47FreeformSession& F)
{
	FIn In;
	In.bOn = On() && F.Active() && !F.InTutorial();
	In.Seed = F.Seed();
	In.Night = FS47FreeformSession::NightOf(F.Clock());
	In.Hour = FS47Happenings::NightHour(F.Clock());
	In.TakenOn = F.Aftermath ? F.Aftermath->TakenOn() : 0;
	In.Available = [](FName B) { return BeatOn(B); };
	return In;
}
bool S47Dread30::Want(const FS47FreeformSession& F, FName Beat, int32& OutVariant, bool* bOutLie)
{
	return Live().Want(InFor(F), Beat, OutVariant, bOutLie);
}
bool S47Dread30::WantAt(const FS47FreeformSession& F, FName Beat, int32& OutVariant, double Hour, double MinHour)
{
	FIn In = InFor(F);
	if (Hour >= 0) In.Hour = Hour;
	In.MinHour = MinHour;
	return Live().Want(In, Beat, OutVariant);
}
void S47Dread30::Reserve(FName Beat) { if (On()) Live().Reserve(Live().AskedNight, Beat); }
void S47Dread30::Release(FName Beat) { Live().Release(Beat); }
void S47Dread30::Did(FName Beat, int32 Variant, bool bLie)
{
	FLedger& L = Live();
	L.Did(L.AskedNight, Beat, Variant, bLie);
	UE_LOG(LogTemp, Display, TEXT("S47: dread: %s variant %d on night %d%s"), *Beat.ToString(), Variant, L.AskedNight, bLie ? TEXT(" (the lie)") : TEXT(""));
}
void S47Dread30::Record(int32 Night, FName Beat, int32 Variant, bool bLie)
{
	if (!On() || Night <= 0) return;
	Live().Did(Night, Beat, Variant, bLie);
	UE_LOG(LogTemp, Display, TEXT("S47: dread: %s variant %d on night %d recorded%s"), *Beat.ToString(), Variant, Night, bLie ? TEXT(" (the lie)") : TEXT(""));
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
	auto Run = [](int32 Seed, int32 TakenNight, bool bOn, TFunction<bool(FName)> Avail)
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
					int32 V = -1; bool bLie = false;
					if (L.Want(In, FName(D.Beat), V, &bLie)) L.Did(Night, FName(D.Beat), V, bLie);
				}
			}
		return L;
	};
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
	return bOk;
}
