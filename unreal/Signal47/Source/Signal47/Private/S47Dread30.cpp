// DREAD-LEDGER-20261202: see the header.
#include "S47Dread30.h"
#include "S47Aftermath.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Crc.h"

namespace S47Dread30Local
{
	TAutoConsoleVariable<int32> CvLedger(TEXT("s47.dread.Ledger"), 1, TEXT("DREAD-LEDGER-20261202 (FELT-0212 D, beat 12): the night's signature scares are drawn through one memory: at most one a night before night 22, two after; variants without replacement, saved; never before night 5 or 22:00, on the night of or after a taking, or on nights 25 and 27; a learned cue used once as a lie the week after. 0: no signature beat at all (as before). Read each time."));
	// Beat, first night, variants, at most this many a week. A beat only plays when its own switch s47.dread.<Beat> exists and is on.
	const S47Dread30::FDef Table[] = {
		{ TEXT("WrongCall"), 8, 4, 1 },      // 1: slowed, from mid-word, last night's call again, the same take twice
		{ TEXT("GapTape"), 8, 3, 1 },        // 2
		{ TEXT("ArrayFaces"), 8, 5, 2 },     // 3 (DREAD-ARRAY-20261202: from night 8; the variant salts which dishes and how many)
		{ TEXT("QuietGap"), 8, 3, 1 },       // 4
		{ TEXT("NightOperator"), 8, 3, 1 },  // 5
		{ TEXT("LightsFail"), 22, 1, 1 },    // 6
		{ TEXT("EmptyChair"), 15, 2, 1 },    // 7
		{ TEXT("WalkieEcho"), 8, 12, 3 },    // 8: twelve delays, never the same twice
		{ TEXT("TruckPulse"), 8, 4, 2 },     // 9 (DREAD-ARRAY-20261202: the variant sets how many pulses, 7 to 13)
		{ TEXT("FalseRelief"), 15, 2, 1 },   // 10
		{ TEXT("AheadNote"), 8, 3, 1 },      // 11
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
		switch (S47Dread30::Week(Night)) { case 1: return .45; case 2: return .7; case 3: return .8; default: return 1.; }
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
	if (Used(Beat, Lie)) return false;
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
	double P = Chance(In.Night);
	// the first weeks keep their silences: after a night with a beat, less likely
	if (Week(In.Night) <= 2 && DoneOn(In.Night - 1) > 0) P *= .5;
	if (double(Hash(In.Seed, In.Night, nullptr, 0x70u) % 10000u) / 10000. >= P) return Plan;
	struct FCand { FName Beat; uint32 Order; };
	TArray<FCand> Cands;
	for (const FDef& D : Defs())
	{
		const FName B(D.Beat);
		if (!Has(B) || In.Night < D.MinNight || NightBarred(In.Night, In.TakenOn, B) || DoneInWeek(B, Week(In.Night)) >= D.PerWeek) continue;
		bool bLeft = LieDue(B, In.Night);
		for (int32 V = 0; V < D.Variants && !bLeft; ++V) bLeft = !Used(B, V);
		if (bLeft) Cands.Add({ B, Hash(In.Seed, In.Night, D.Beat, 0x0d4u) });
	}
	Cands.Sort([](const FCand& A, const FCand& B) { return A.Order < B.Order; });
	for (int32 I = 0; I < Cands.Num() && I < Cap(In.Night); ++I) Plan.Add(Cands[I].Beat);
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
	if (In.Hour < LateHour || In.Hour >= 30) return false;
	if (NightBarred(In.Night, In.TakenOn, Beat)) return false;
	if (!Tonight(In).Contains(Beat)) return false;
	if (DoneOn(In.Night) >= Cap(In.Night)) return false;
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
void S47Dread30::Did(FName Beat, int32 Variant, bool bLie)
{
	FLedger& L = Live();
	L.Did(L.AskedNight, Beat, Variant, bLie);
	UE_LOG(LogTemp, Display, TEXT("S47: dread: %s variant %d on night %d%s"), *Beat.ToString(), Variant, L.AskedNight, bLie ? TEXT(" (the lie)") : TEXT(""));
}
S47J::FObj S47Dread30::Save() { return Live().Save(); }
void S47Dread30::Load(const S47J::FObj& O) { Live().Load(O); }

// ---------- self test ----------

bool S47Dread30::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s dread ledger: %s"), b ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= b; };
	// Thirty nights, every beat in the build, asked every quarter hour from 20:00 to 06:00; a taking on TakenNight (0: none).
	auto Run = [](int32 Seed, int32 TakenNight, bool bOn, TFunction<bool(FName)> Avail)
	{
		FLedger L;
		for (int32 Night = 1; Night <= 30; ++Night)
			for (double Hour = 20; Hour < 30; Hour += .25)
				for (const FDef& D : Defs())
				{
					FIn In; In.bOn = bOn; In.Seed = Seed; In.Night = Night; In.Hour = Hour; In.Available = Avail;
					In.TakenOn = TakenNight > 0 && Night >= TakenNight ? TakenNight : 0;
					int32 V = -1; bool bLie = false;
					if (L.Want(In, FName(D.Beat), V, &bLie)) L.Did(Night, FName(D.Beat), V, bLie);
				}
		return L;
	};
	bool bNoRepeat = true, bCap = true, bGates = true, bWeekly = true, bLies = true, bHours = true;
	int32 Total = 0, LiesSeen = 0, Openings = 0;
	for (int32 Seed = 1; Seed <= 12; ++Seed)
	{
		const int32 Taken = Seed % 3 == 0 ? 12 + Seed % 7 : 0;
		const FLedger L = Run(Seed * 7919, Taken, true, {});
		TSet<FString> Pairs;
		for (const FDone& D : L.Done)
		{
			++Total; LiesSeen += D.bLie ? 1 : 0; Openings += D.Variant == Opening ? 1 : 0;
			const FString Key = FString::Printf(TEXT("%s/%d"), *D.Beat.ToString(), D.Variant);
			bNoRepeat &= !Pairs.Contains(Key); Pairs.Add(Key);
			bCap &= L.DoneOn(D.Night) <= Cap(D.Night);
			bGates &= D.Night != AuthoredA && D.Night != AuthoredB && !(D.Beat == FName(TEXT("WrongCall")) && D.Night == AuthoredB - 1);
			bGates &= D.Night >= FirstNight || (D.Night == 3 && D.Variant == Opening);
			bGates &= !(Taken > 0 && (D.Night == Taken || D.Night == Taken + 1));
			if (const FDef* Def = DefOf(D.Beat)) { bGates &= D.Variant == Opening || D.Night >= Def->MinNight; bWeekly &= L.DoneInWeek(D.Beat, Week(D.Night)) <= Def->PerWeek; }
			if (D.bLie)
			{
				bool bEarlier = false;
				for (const FDone& E : L.Done) bEarlier |= E.Beat == D.Beat && !E.bLie && E.Variant != Opening && Week(E.Night) < Week(D.Night);
				int32 N = 0; for (const FDone& E : L.Done) N += E.Beat == D.Beat && E.bLie ? 1 : 0;
				bLies &= bEarlier && N == 1;
			}
		}
	}
	Check(Total > 60, FString::Printf(TEXT("twelve 30-night runs draw %d signature beats (%d lies, %d week-1 empty rings)"), Total, LiesSeen, Openings));
	Check(bNoRepeat, TEXT("no beat comes twice in the same form (beat, variant) in a month"));
	Check(bCap, TEXT("at most one beat a night before night 22, two from night 22"));
	Check(bGates, TEXT("nothing before night 5 (but the empty ring on night 3), on nights 25 and 27, the call not on 26, nothing on a taking's night or the night after, no beat before its first night"));
	Check(bWeekly, TEXT("each beat within its weekly cap (the wrong call once a week)"));
	Check(bLies && LiesSeen > 0, TEXT("a learned cue is used once as a lie, only in a week after it really happened"));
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
	return bOk;
}
