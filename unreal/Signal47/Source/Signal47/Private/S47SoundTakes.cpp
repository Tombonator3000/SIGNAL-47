// SOUND-CONTENT-20261202 (FELT-0212 sound audit, slice B): the bought takes for the player's and the small ones' steps, the steps behind
// that copy the player's, the dread pool's order and the vacuum's rate limit (see the header).
#include "S47SoundTakes.h"
#include "S47Audio.h"
#include "S47Walker.h"
#include "S47WebAudio.h"
#include "HAL/IConsoleManager.h"

namespace S47SoundTakesLocal
{
	TAutoConsoleVariable<int32> CvCrouch(TEXT("s47.audio.CrouchTakes"), 1,
		TEXT("SOUND-CONTENT-20261202: 1 (default) the player's steps from the bought Cosmos takes: walking lic:step_*, kept low lic:stepc_* (a crouched walk), landing lic:land_*; each step remembered for the steps behind. Without the files, or 0: US47Audio::Step as before."));
	TAutoConsoleVariable<int32> CvEcho(TEXT("s47.audio.EchoSteps"), 1,
		TEXT("SOUND-CONTENT-20261202: 1 (default) the steps behind the player (night event 'steps') copy theirs: the same take at the same rate, at their own pace, each interval a few hundredths of a second off. 0: the old steps (a random take of the ground, slower, heavier)."));
	TAutoConsoleVariable<int32> CvAlien(TEXT("s47.audio.AlienStepsReal"), 1,
		TEXT("SOUND-CONTENT-20261202: 1 (default) the small ones' feet from the bought crouched-walk takes on the listener's ground, pitched 1.15-1.3, irregular (a late foot, sometimes a dragged scuff). Without the files, on the metal roof, or 0: the made Foley as before."));
	TAutoConsoleVariable<int32> CvPool(TEXT("s47.audio.DreadPool"), 1,
		TEXT("SOUND-CONTENT-20261202: 1 (default) the scare hits and the dread beds from four or five bought takes per kind (Horror Screamers, Orchestral Braams, Horror Ambience), in an order drawn per night, never the same take twice running. 0: the nine takes of 10 Nov in their old turns."));

	struct FLocal
	{
		TArray<S47SoundTakes::FHeardStep> Steps;
		bool bPushOff = false;
		FString LastTake;
		TWeakObjectPtr<US47Audio> VacA;
		double VacAt = -1;
		bool bHold = false;
	};
	FLocal& L() { static FLocal S; return S; }

	uint32 Mix(uint32 V) { V ^= V >> 16; V *= 0x7feb352du; V ^= V >> 15; V *= 0x846ca68bu; return V ^ (V >> 16); }

	void Remember(const S47SoundTakes::FHeardStep& H)
	{
		TArray<S47SoundTakes::FHeardStep>& S = L().Steps;
		S.RemoveAll([&H](const S47SoundTakes::FHeardStep& O) { return H.T - O.T > 20. || O.T > H.T; });
		S.Add(H);
		if (S.Num() > 12) S.RemoveAt(0, S.Num() - 12);
	}
}

bool S47SoundTakes::CrouchTakesOn() { return S47SoundTakesLocal::CvCrouch.GetValueOnGameThread() != 0; }
bool S47SoundTakes::EchoStepsOn() { return S47SoundTakesLocal::CvEcho.GetValueOnGameThread() != 0; }
bool S47SoundTakes::AlienStepsRealOn() { return S47SoundTakesLocal::CvAlien.GetValueOnGameThread() != 0; }
bool S47SoundTakes::DreadPoolOn() { return S47SoundTakesLocal::CvPool.GetValueOnGameThread() != 0; }

// ---------- pure ----------

FString S47SoundTakes::TakeKind(const FString& Surface)
{
	if (Surface == TEXT("dirt") || Surface == TEXT("wood") || Surface == TEXT("carpet")) return Surface;
	return TEXT("concrete"); // concrete, tile, vinyl, and what STEPS does not know (it plays concrete too)
}

float S47SoundTakes::StepLp(const FString& Surface)
{
	if (Surface == TEXT("tile")) return 6000.f;
	if (Surface == TEXT("dirt")) return 3800.f;
	if (Surface == TEXT("carpet")) return 2200.f;
	if (Surface == TEXT("vinyl")) return 2600.f;
	return 5000.f; // concrete, wood
}

int32 S47SoundTakes::PoolPick(int32 Count, int32 Night, int32 Turn, int32 Last, uint32 Salt)
{
	if (Count <= 0) return -1;
	if (Count == 1) return 0;
	TArray<int32> Order;
	for (int32 I = 0; I < Count; ++I) Order.Add(I);
	FRandomStream R(int32(S47SoundTakesLocal::Mix(uint32(Night) * 2654435761u ^ (Salt * 40503u + 47u))));
	for (int32 I = Count - 1; I > 0; --I) Order.Swap(I, R.RandRange(0, I));
	const auto At = [&](int32 T) { return Order[((T % Count) + Count) % Count]; };
	int32 P = At(Turn);
	if (P == Last) P = At(Turn + 1);
	return P;
}

TArray<double> S47SoundTakes::EchoTimes(const TArray<double>& PlayerStepTimes, int32 N, uint32 Seed)
{
	FRandomStream R(int32(S47SoundTakesLocal::Mix(Seed ^ 0x5e7u)));
	TArray<double> Gaps;
	for (int32 I = 1; I < PlayerStepTimes.Num(); ++I)
	{
		const double G = PlayerStepTimes[I] - PlayerStepTimes[I - 1];
		if (G >= EchoGapMin && G <= EchoGapMax) Gaps.Add(G);
	}
	TArray<double> Out;
	double T = EchoLead;
	for (int32 I = 0; I < N; ++I)
	{
		if (Gaps.Num())
		{
			if (I > 0)
			{
				// the player's own intervals, latest first; each one off by a little, never exactly
				const double Gap = Gaps[Gaps.Num() - 1 - ((I - 1) % Gaps.Num())];
				const double E = R.FRandRange(float(EchoErrMin), float(EchoErrMax)) * (R.FRand() < .5f ? -1. : 1.);
				T += Gap + E;
			}
			Out.Add(T);
		}
		else Out.Add(EchoLead + I * R.FRandRange(.55f, .7f)); // too little known: the old pace
	}
	return Out;
}

S47SoundTakes::FAlienStep S47SoundTakes::AlienStep(uint32 Pick)
{
	FRandomStream R(int32(S47SoundTakesLocal::Mix(Pick ^ 0xa11e5u)));
	FAlienStep S;
	S.Rate = AlienRateMin + R.FRand() * (AlienRateMax - AlienRateMin);
	const float U = R.FRand();
	S.Late = double(U * U) * AlienLateMax; // mostly on time, sometimes a foot comes late
	S.bDrag = R.FRand() < .22f;
	S.DragAfter = .07 + R.FRand() * .07;
	S.DragGain = .25f + R.FRand() * .15f;
	return S;
}

bool S47SoundTakes::VacuumDue(double Now, double LastAt) { return LastAt < 0 || Now - LastAt >= VacuumApart; }

// ---------- the game ----------

TArray<FString> S47SoundTakes::Takes(const US47Audio* A, const TCHAR* Prefix, const FString& Kind, int32 Max)
{
	TArray<FString> Out;
	if (!A) return Out;
	for (int32 I = 0; I < Max; ++I)
	{
		const FString Id = FString::Printf(TEXT("lic:%s_%s_%d"), Prefix, *Kind, I);
		if (!A->Buf.Contains(Id)) break;
		Out.Add(Id);
	}
	return Out;
}

void S47SoundTakes::PlayerStep(US47Audio* A, const FString& Surface, const AS47Walker* W)
{
	PlayerStepWith(A, Surface, W && W->InAir(), W ? W->CrouchK : 0.);
}

void S47SoundTakes::PlayerStepWith(US47Audio* A, const FString& Surface, bool bAirNow, double CrouchK)
{
	using namespace S47SoundTakesLocal;
	if (!A) return;
	FLocal& S = L();
	// (the walker calls OnStep at the push off, in the air, and again as it lands: the first step on the ground after a push off is the landing)
	const bool bLanding = !bAirNow && S.bPushOff;
	S.bPushOff = bAirNow;
	const double Now = A->Ctx.IsValid() ? A->Ctx->CurrentTime() : 0.;
	const FString Kind = TakeKind(Surface);
	// (walking upright is US47Audio::Step's own, untouched: since 10 Nov it plays the bought lic:step_* takes when they are here)
	if (CrouchTakesOn() && (bLanding || CrouchK > .5))
	{
		const TArray<FString> Set = Takes(A, bLanding ? TEXT("land") : TEXT("stepc"), Kind);
		if (Set.Num() >= 2)
		{
			int32 I = FMath::RandHelper(Set.Num());
			if (Set[I] == S.LastTake) I = (I + 1 + FMath::RandHelper(Set.Num() - 1)) % Set.Num();
			S.LastTake = Set[I];
			const US47Audio::FStepPick P = A->StepPick(Surface);
			const float Scale = FMath::Clamp(A->StepScale, 0.f, 1.f);
			FS47Sound O;
			// a crouched take is soft by itself (it is not made softer again); a landing is a little over a step
			O.Gain = P.Gain * (.8f + FMath::FRand() * .3f) * (bLanding ? 1.1f * FMath::Max(Scale, .6f) : 1.f);
			O.Rate = (Surface == TEXT("tile") ? 1.08f : 1.f) * (.95f + FMath::FRand() * .1f);
			O.Lp = StepLp(Surface);
			A->Sfx(Set[I], O);
			Remember({ Set[I], O.Gain, O.Rate, O.Lp, Now, Kind });
			return;
		}
	}
	A->Step(Surface);
	// (Step picks its own take: the steps behind take one of the same set, at this step's level)
	Remember({ FString(), A->StepPick(Surface).Gain * FMath::Clamp(A->StepScale, 0.f, 1.f), 1.f, StepLp(Surface), Now, Kind });
}

const TArray<S47SoundTakes::FHeardStep>& S47SoundTakes::Heard() { return S47SoundTakesLocal::L().Steps; }
void S47SoundTakes::ForgetSteps() { S47SoundTakesLocal::L().Steps.Reset(); S47SoundTakesLocal::L().bPushOff = false; S47SoundTakesLocal::L().LastTake.Reset(); }
void S47SoundTakes::HoldVacuumForTests(bool bHold) { S47SoundTakesLocal::L().bHold = bHold; }

float S47SoundTakes::ScareVacuum(US47Audio* A, float Seconds)
{
	using namespace S47SoundTakesLocal;
	FLocal& S = L();
	if (!A || S.bHold || !US47Audio::PreScareVacuumOn() || !A->Ctx.IsValid() || !A->SfxBus.IsValid()) return 0.f;
	const double Now = A->Ctx->CurrentTime();
	if (S.VacA.Get() != A) { S.VacA = A; S.VacAt = -1; }
	if (!VacuumDue(Now, S.VacAt)) return 0.f;
	const float Lead = A->Vacuum(Seconds, nullptr);
	if (Lead > 0.f) { S.VacAt = Now; UE_LOG(LogTemp, Display, TEXT("S47: sound: the vacuum before a scare, %.1f s"), Lead); }
	return Lead;
}

// ---------- self test ----------

bool S47SoundTakes::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s sound takes: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bCond; };
	Check(TakeKind(TEXT("tile")) == TEXT("concrete") && TakeKind(TEXT("vinyl")) == TEXT("concrete") && TakeKind(TEXT("dirt")) == TEXT("dirt")
		&& TakeKind(TEXT("carpet")) == TEXT("carpet") && TakeKind(TEXT("wood")) == TEXT("wood") && TakeKind(TEXT("snow")) == TEXT("concrete")
		&& StepLp(TEXT("dirt")) == 3800.f && StepLp(TEXT("carpet")) == 2200.f, TEXT("the surface words find their take sets and US47Audio::Step's filters"));
	{
		// the pool: thirty nights, eight hits a night, the last carried over the night's turn: never the same take twice running
		bool bNoRepeat = true, bAll = true; TSet<int32> FirstPicks; int32 Last = -1;
		for (int32 Count : { 2, 4, 5 })
		{
			Last = -1;
			for (int32 Night = 1; Night <= 30; ++Night)
				for (int32 Turn = 0; Turn < 8; ++Turn)
				{
					const int32 P = PoolPick(Count, Night, Turn, Last);
					bNoRepeat &= P != Last; bAll &= P >= 0 && P < Count;
					if (Count == 5 && Turn == 0) FirstPicks.Add(P);
					Last = P;
				}
		}
		Check(bNoRepeat && bAll && PoolPick(1, 3, 0, 0) == 0 && PoolPick(0, 3, 0, -1) == -1, TEXT("dread pool: never the same take twice running, over thirty nights"));
		Check(FirstPicks.Num() >= 3 && PoolPick(5, 9, 2, -1) == PoolPick(5, 9, 2, -1), TEXT("dread pool: the order is drawn per night (a Continue draws the same)"));
	}
	{
		// the steps behind: the player's pace, every interval off by EchoErrMin..EchoErrMax, never exactly in time
		const TArray<double> Mine = { 10.0, 10.62, 11.21, 11.84 };
		bool bBounded = true;
		for (uint32 Seed = 1; Seed < 200; ++Seed)
		{
			const TArray<double> T = EchoTimes(Mine, 3, Seed);
			bBounded &= T.Num() == 3 && FMath::IsNearlyEqual(T[0], EchoLead);
			const double Want[2] = { 11.84 - 11.21, 11.21 - 10.62 };
			for (int32 I = 1; I < T.Num(); ++I)
			{
				const double Err = FMath::Abs((T[I] - T[I - 1]) - Want[I - 1]);
				bBounded &= Err >= EchoErrMin - 1e-9 && Err <= EchoErrMax + 1e-9;
			}
		}
		Check(bBounded, TEXT("steps behind: the player's own intervals, latest first, each off by 12 to 45 ms"));
		const TArray<double> Few = EchoTimes({ 3.0 }, 3, 7);
		Check(Few.Num() == 3 && Few[1] >= EchoLead + .55 - 1e-6 && Few[1] <= EchoLead + .7 + 1e-6 && Few[2] >= EchoLead + 1.1 - 1e-6, TEXT("steps behind: one step known is too little, the old pace"));
	}
	{
		bool bRange = true; int32 Drags = 0; double Sum = 0, Sum2 = 0;
		for (uint32 P = 0; P < 1000; ++P)
		{
			const FAlienStep S = AlienStep(P * 2654435761u);
			bRange &= S.Rate >= AlienRateMin && S.Rate <= AlienRateMax && S.Late >= 0 && S.Late <= AlienLateMax && S.DragAfter >= .07 && S.DragAfter <= .14;
			Drags += S.bDrag ? 1 : 0; Sum += S.Late; Sum2 += S.Late * S.Late;
		}
		const double Sd = FMath::Sqrt(FMath::Max(0., Sum2 / 1000 - FMath::Square(Sum / 1000)));
		Check(bRange && Drags > 120 && Drags < 330 && Sd > .008, FString::Printf(TEXT("small ones' steps: pitched 1.15-1.3, irregular (late feet sd %.3f s, %d dragged in 1000)"), Sd, Drags));
	}
	Check(VacuumDue(5, -1) && !VacuumDue(25, 10) && VacuumDue(30, 10) && !VacuumDue(10.5, 10), TEXT("vacuum: never twice within 20 s"));
	{
		// offline: missing files fall back, present ones are played and remembered; the vacuum's rate limit on a real clock
		constexpr int32 Rate = 48000;
		auto* A = NewObject<US47Audio>(GetTransientPackage()); A->AddToRoot();
		A->Ctx = FS47AudioContext::Make(Rate); A->bReady = true;
		A->Master = A->Ctx->CreateGain(); A->Master->Connect(A->Ctx->Destination);
		A->SfxBus = A->Ctx->CreateGain(); A->SfxBus->Connect(A->Master);
		// (slice A's vacuum since 7f28ccd30 pulls the effects, the ambience and the music together and does nothing without all three buses)
		A->Amb = A->Ctx->CreateGain(); A->Amb->Connect(A->Master);
		A->Music = A->Ctx->CreateGain(); A->Music->Gain.SetValue(A->MusicLevel); A->Music->Connect(A->Master);
		const TArray<S47SoundTakes::FHeardStep> Kept = Heard();
		ForgetSteps();
		PlayerStepWith(A, TEXT("dirt"), false, 1.);
		Check(Takes(A, TEXT("stepc"), TEXT("dirt")).Num() == 0 && Heard().Num() == 1 && Heard()[0].Name.IsEmpty(), TEXT("no bought takes in this build: US47Audio::Step as before (nothing is missing)"));
		auto Stand = [&] { auto B = MakeShared<FS47AudioBuffer>(1, Rate / 10, float(Rate)); for (int32 I = 0; I < B->Length(); ++I) B->GetChannelData(0)[I] = .2f * FMath::Sin(I * .3f) * FMath::Exp(-I / 900.f); return B; };
		for (const TCHAR* Id : { TEXT("lic:stepc_dirt_0"), TEXT("lic:stepc_dirt_1"), TEXT("lic:step_dirt_0"), TEXT("lic:step_dirt_1"), TEXT("lic:land_dirt_0"), TEXT("lic:land_dirt_1") }) A->Buf.Add(Id, Stand());
		PlayerStepWith(A, TEXT("dirt"), false, 1.);
		const bool bLow = Heard().Last().Name.StartsWith(TEXT("lic:stepc_dirt_"));
		PlayerStepWith(A, TEXT("dirt"), true, 0.); PlayerStepWith(A, TEXT("dirt"), false, 0.);
		const bool bLand = Heard().Last().Name.StartsWith(TEXT("lic:land_dirt_"));
		PlayerStepWith(A, TEXT("dirt"), false, 0.);
		const bool bWalk = Heard().Last().Name.IsEmpty() && Heard().Last().Kind == TEXT("dirt") && Heard().Last().Lp == 3800.f;
		if (CrouchTakesOn()) Check(bLow && bLand && bWalk, TEXT("kept low a crouched take, landing a landing, walking US47Audio::Step's own (10 Nov), each remembered"));
		else Check(!bLow && !bLand && bWalk, TEXT("s47.audio.CrouchTakes 0: US47Audio::Step as before"));
		ForgetSteps();
		for (const S47SoundTakes::FHeardStep& H : Kept) S47SoundTakesLocal::Remember(H);
		const bool bWasHeld = S47SoundTakesLocal::L().bHold; HoldVacuumForTests(false);
		const float First = ScareVacuum(A, 1.6f);
		const float Second = ScareVacuum(A, 1.6f);
		TArray<float> Chunk; Chunk.SetNumZeroed(Rate / 4 * 2);
		for (int32 I = 0; I < 84; ++I) { A->Ctx->Render(Chunk.GetData(), Rate / 4, 2); A->Ctx->Tick(.25); }
		const float Third = ScareVacuum(A, 9.f);
		if (US47Audio::PreScareVacuumOn()) Check(FMath::IsNearlyEqual(First, 1.6f) && Second == 0.f && FMath::IsNearlyEqual(Third, 2.5f), TEXT("vacuum: a scare's vacuum, none a second time at once, again after 21 s (held to 2.5 s)"));
		else Check(First == 0.f && Second == 0.f && Third == 0.f, TEXT("s47.audio.PreScareVacuum 0: no vacuum, the hit at once"));
		HoldVacuumForTests(bWasHeld);
		S47SoundTakesLocal::L().VacA.Reset(); S47SoundTakesLocal::L().VacAt = -1;
		A->Ctx->Close(); A->RemoveFromRoot();
	}
	return bOk;
}
