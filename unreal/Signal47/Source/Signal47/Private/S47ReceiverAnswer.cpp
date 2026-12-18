// SOUND-CONTENT-20261202 (FELT-0212 sound audit, item 11): the receiver answers you (see the header).
#include "S47ReceiverAnswer.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47Crosstalk.h"
#include "S47Dread30.h"
#include "S47DreadEcho.h"
#include "S47EventPlaces.h"
#include "S47FarmSite.h"
#include "S47FreeformDirector.h"
#include "S47Places.h"
#include "S47StrikeField.h"
#include "S47UfoTropes.h"
#include "SS47FieldMap.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Noise.h"
#include "S47Omen.h"
#include "S47Rumble.h"
#include "S47Taken.h"
#include "S47UI.h"
#include "S47WebAudio.h"
#include "HAL/IConsoleManager.h"
#include "UObject/Package.h"

namespace S47ReceiverAnswerLocal
{
	TAutoConsoleVariable<int32> CvRx(TEXT("s47.audio.RxAnswer"), 1,
		TEXT("SOUND-CONTENT-20261202: 1 (default) a recorder keeps the player's own last 60 s of sound; rarely (week 2+, one night a week, 22:00-04:30, a night the dread ledger has spent nothing on) SARO's receiver plays back what the player did 47 s ago, through the radio bus. 0: no recorder, no answer (as before)."));
	const FName Beat(TEXT("RxAnswer"));

	struct FState
	{
		TArray<S47ReceiverAnswer::FHeard> Ring;
		TWeakPtr<uint8> Live;        // our recorder is still in US47Audio::Tap (it holds the only strong ref)
		bool bAlone = false;         // installed alone (the walkie's recorder is switched off)
		bool bReplaying = false;
		bool bListening = false;     // in Freeform with the switch on (a wrapper left in the chain keeps nothing otherwise)
		TSet<int32> AnsweredWeeks;   // this session's (the save keeps "rxanswer:w<week>" in FS47Attention's said keys)
		const void* Session = nullptr; int32 SessionSeed = 0;
		double Look = 0, Busy = 0, Offer = 0;
		TSharedPtr<FS47AudioBuffer> Hiss;
		// UFO-TROPES-20261203 (s47.ufo.AnswerBearing): the player's own sounds from the last place out on the land tonight (road-local),
		// kept apart from the 47-second ring; the answer may play these and point at where they were.
		TArray<S47ReceiverAnswer::FHeard> Field;
		FVector2D FieldAt = FVector2D::ZeroVector, HereAt = FVector2D::ZeroVector;
		double FieldClock = 0; int32 FieldNight = 0, HereNight = 0; bool bAway = false; double HereClock = 0;
		TMap<const FS47AudioBuffer*, float> OwnPeaks; // HIVE-MARK2-20261203: PlayOwn's peaks, a buffer each (dropped with the session)
	};
	FState& S() { static FState St; return St; }

	uint32 Mix(uint32 V) { V ^= V >> 16; V *= 0x7feb352du; V ^= V >> 15; V *= 0x846ca68bu; return V ^ (V >> 16); }

	void Record(US47Audio* A, const FString& Name, const FS47Sound& O)
	{
		FState& St = S();
		if (St.bReplaying || !A || !A->Ctx.IsValid() || !S47ReceiverAnswer::On() || !St.bListening) return;
		const double D = O.At ? FVector::Distance(*O.At, A->EarAt()) : -1;
		if (!S47DreadEcho::Keeps(Name, O.Dest, O.bLoop, O.DestNode.IsValid(), O.At.IsSet(), D)) return;
		S47ReceiverAnswer::FHeard H; H.Name = Name; H.O = O; H.T = A->Ctx->CurrentTime() + O.When;
		H.O.When = 0; H.O.At.Reset(); H.O.DestNode.Reset(); H.O.Dest = FString();
		if (O.At) H.O.Gain *= float(1. / (1. + D / 3.));
		S47ReceiverAnswer::Keep(St.Ring, H, A->Ctx->CurrentTime());
		// UFO-TROPES-20261203: out on the land, the same sound kept for the answer that points (a new place starts a new take)
		if (St.bAway && S47UfoTropes::On(S47UfoTropes::EKind::AnswerBearing))
		{
			if (St.Field.Num() == 0 || St.FieldNight != St.HereNight || FVector2D::Distance(St.FieldAt, St.HereAt) > S47ReceiverAnswer::FieldApartM)
			{ St.Field.Reset(); St.FieldAt = St.HereAt; St.FieldNight = St.HereNight; St.FieldClock = St.HereClock; }
			St.Field.Add(H);
			if (St.Field.Num() > S47ReceiverAnswer::FieldKept) St.Field.RemoveAt(0, St.Field.Num() - S47ReceiverAnswer::FieldKept);
		}
	}

	// The microphone: share it (see the header). Whoever holds US47Audio::Tap keeps it: the field recorder (it always wins: it
	// overwrites, and this one wraps it the next frame) or the walkie's echo; this recorder only wraps them. With nobody on it, it
	// listens alone, and while the walkie's echo is switched on it lets go for a frame every OfferS seconds: if the echo's recorder
	// takes the microphone in that frame it is wrapped, else this one takes it back at once (a frame of sound unkept, no more).
	constexpr double OfferS = 4.;
	void Listen(US47Audio* A, double Dt)
	{
		FState& St = S();
		if (St.Live.IsValid())
		{
			if (St.bAlone && S47DreadEcho::WalkieEchoOn() && (St.Offer -= Dt) <= 0) { A->Tap = nullptr; St.Live.Reset(); St.bAlone = false; St.Offer = OfferS; }
			return;
		}
		if (!A->Tap) St.Offer = OfferS;
		TSharedPtr<uint8> Token = MakeShared<uint8>(0);
		St.Live = Token;
		St.bAlone = !A->Tap;
		TFunction<void(const FString&, const FS47Sound&)> Prev = MoveTemp(A->Tap);
		const TWeakObjectPtr<US47Audio> WA = A;
		A->Tap = [Prev, Token, WA](const FString& Name, const FS47Sound& O)
		{
			if (WA.IsValid()) Record(WA.Get(), Name, O);
			if (Prev) Prev(Name, O);
		};
	}

	void Unlisten(US47Audio* A)
	{
		FState& St = S();
		// (alone: ours to drop; wrapped round another recorder, it stays in the chain, keeping nothing, until that one is let go)
		if (St.Live.IsValid() && St.bAlone && A) { A->Tap = nullptr; St.Live.Reset(); St.bAlone = false; }
		St.Ring.Reset();
	}

	TSharedPtr<FS47AudioBuffer> HissBuffer(FS47AudioContext& C)
	{
		FState& St = S();
		if (St.Hiss.IsValid()) return St.Hiss;
		const int32 Len = int32(C.SampleRate * 2);
		TSharedRef<FS47AudioBuffer> B = C.CreateBuffer(1, Len, C.SampleRate);
		FRandomStream R(4747);
		float* D = B->GetChannelData(0);
		for (int32 I = 0; I < Len; ++I) D[I] = R.FRandRange(-.5f, .5f);
		St.Hiss = B;
		return St.Hiss;
	}

	// The answer: what was heard DelayS ago, through the set's narrow band, under its hiss. Returns how long it plays (0: nothing).
	double Answer(US47Audio* A, const TArray<S47ReceiverAnswer::FHeard>& Take)
	{
		if (!A || !A->Ctx.IsValid() || Take.Num() < S47ReceiverAnswer::MinSounds) return 0;
		const TSharedRef<FS47AudioContext> Ctx = A->Ctx.ToSharedRef();
		const double Now = Ctx->CurrentTime();
		const TSharedPtr<FS47AudioNode> Bus = A->RadioBus.IsValid() ? TSharedPtr<FS47AudioNode>(A->RadioBus) : TSharedPtr<FS47AudioNode>(A->SfxBus);
		if (!Bus.IsValid()) return 0;
		double End = 0;
		for (const S47ReceiverAnswer::FHeard& H : Take) End = FMath::Max(End, H.T + S47ReceiverAnswer::DelayS - Now);
		const double Len = FMath::Clamp(End, 1., S47ReceiverAnswer::WindowS) + 1.2;
		TSharedPtr<FS47GainNode> Out;
		TSharedPtr<FS47AudioNode> In;
		{
			FS47AudioContext::FBatch B(*Ctx);
			auto Hp = Ctx->CreateBiquadFilter(); Hp->SetType(TEXT("highpass")); Hp->Frequency.SetValue(380);
			auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(2400);
			auto G = Ctx->CreateGain(); G->Gain.SetValue(0);
			// the carrier opens a moment before, holds, and closes after
			G->Gain.SetTargetAtTime(1.0, Now, .05);
			G->Gain.SetTargetAtTime(0.0, Now + Len, .25);
			Hp->Connect(Lp); Lp->Connect(G); G->Connect(Bus);
			In = Hp; Out = G;
			auto Hs = Ctx->CreateBufferSource(); Hs->Buffer = HissBuffer(*Ctx); Hs->bLoop = true;
			auto Hg = Ctx->CreateGain(); Hg->Gain.SetValue(.09);
			Hs->Connect(Hg); Hg->Connect(Hp);
			Hs->Start(Now); Hs->Stop(Now + Len + 1.5);
		}
		FState& St = S();
		St.bReplaying = true;
		if (A->Lic(TEXT("radio_static")).IsValid()) { FS47Sound O; O.Gain = .16f; O.DestNode = In; O.Dur = float(Len + 1.); O.From = FMath::FRandRange(0.f, 2.f); A->Sfx(TEXT("lic:radio_static"), O); }
		for (const S47ReceiverAnswer::FHeard& H : Take)
		{
			FS47Sound O = H.O;
			O.When = float(FMath::Max(0., H.T + S47ReceiverAnswer::DelayS - Now));
			O.DestNode = In; O.Dest = FString(); O.At.Reset();
			O.Gain = FMath::Clamp(O.Gain * 1.4f, .05f, 1.1f);
			O.Lp = O.Lp > 0 ? FMath::Min(O.Lp, 2400.f) : 2400.f;
			A->Sfx(H.Name, O);
		}
		St.bReplaying = false;
		const TSharedPtr<FS47GainNode> Gone = Out;
		Ctx->SetTimeout(Len + 3., [Gone] { if (Gone) Gone->Disconnect(); });
		return Len;
	}
}

bool S47ReceiverAnswer::On() { return S47ReceiverAnswerLocal::CvRx.GetValueOnGameThread() != 0; }

float S47ReceiverAnswer::OwnGain(float Level, float KeptGain, float Peak)
{
	const float Cap = FMath::Clamp(FMath::IsFinite(Level) ? Level : 0.f, 0.f, 1.f);
	// normalised to the recording's own peak where it is known (its peak then the beat's level; never more than four times up), else its
	// kept gain; never louder than the beat it stands in for
	if (FMath::IsFinite(Peak) && Peak > .01f) return Cap / FMath::Max(Peak, .25f);
	return FMath::Min(Cap, FMath::Clamp(FMath::IsFinite(KeptGain) ? KeptGain : 0.f, 0.f, 1.f));
}

bool S47ReceiverAnswer::PlayOwn(US47Main* M, const FS47Sound& Where, float Level)
{
	using namespace S47ReceiverAnswerLocal;
	US47Audio* A = M ? M->Audio.Get() : nullptr;
	FState& St = S();
	if (!IsValid(A) || !A->Ctx.IsValid() || !St.bListening || St.Ring.IsEmpty() || !(Level > 0.f)) return false;
	const double Now = A->Ctx->CurrentTime();
	const FHeard* Last = nullptr;
	for (int32 I = St.Ring.Num() - 1; I >= 0; --I) if (Now - St.Ring[I].T >= MinOwnAge) { Last = &St.Ring[I]; break; }
	if (!Last) return false;
	FS47Sound O = Last->O;
	O.Gain = OwnGain(Level, O.Gain, -1.f); O.When = Where.When; O.At = Where.At; O.Dest = Where.Dest; O.DestNode = Where.DestNode;
	if (Where.Lp > 0) O.Lp = O.Lp > 0 ? FMath::Min(O.Lp, Where.Lp) : Where.Lp;
	O.Rate *= Where.Rate; O.bLoop = false;
	const FString Name = Last->Name;
	St.bReplaying = true;
	const FS47Play Played = A->Sfx(Name, O);
	St.bReplaying = false;
	if (!Played.IsValid()) return false;
	// the recording's peak, worked out once a buffer (they are short): the replay as loud as the beat, not as the take was
	if (Played.Gain.IsValid() && Played.Src->Buffer.IsValid())
	{
		const FS47AudioBuffer* Buf = Played.Src->Buffer.Get();
		float* Known = St.OwnPeaks.Find(Buf);
		if (!Known)
		{
			float Peak = 0.f;
			for (int32 C = 0; C < Buf->NumberOfChannels(); ++C) { const float* D = Buf->GetChannelData(C); for (int32 K = 0; K < Buf->Length(); ++K) Peak = FMath::Max(Peak, FMath::Abs(D[K])); }
			if (St.OwnPeaks.Num() > 64) St.OwnPeaks.Reset();
			Known = &St.OwnPeaks.Add(Buf, Peak);
		}
		Played.Gain->Gain.SetValue(OwnGain(Level, O.Gain, *Known));
	}
	return true;
}

// ---------- pure ----------

void S47ReceiverAnswer::Keep(TArray<FHeard>& Ring, const FHeard& H, double Now)
{
	Ring.RemoveAll([Now](const FHeard& O) { return Now - O.T > KeepS; });
	Ring.Add(H);
	if (Ring.Num() > MaxKept) Ring.RemoveAt(0, Ring.Num() - MaxKept);
}

TArray<S47ReceiverAnswer::FHeard> S47ReceiverAnswer::Due(const TArray<FHeard>& Ring, double Now)
{
	TArray<FHeard> Out;
	for (const FHeard& H : Ring) if (H.T >= Now - DelayS - 1e-9 && H.T <= Now - DelayS + WindowS) Out.Add(H);
	return Out;
}

int32 S47ReceiverAnswer::NightFor(int32 Seed, int32 Week)
{
	if (Week < 2 || Week > 4) return 0;
	const int32 First = 7 * (Week - 1) + 1, Len = Week == 4 ? 9 : 7;
	int32 N = First + int32(S47ReceiverAnswerLocal::Mix(uint32(Seed) * 2246822519u ^ uint32(Week) * 3266489917u ^ 0x47u) % uint32(Len));
	// (never the authored nights: the next one)
	while (N == S47Dread30::AuthoredA || N == S47Dread30::AuthoredB) ++N;
	return N;
}

TArray<S47ReceiverAnswer::FHeard> S47ReceiverAnswer::FieldTake(const TArray<FHeard>& Field, double Now)
{
	TArray<FHeard> Out;
	if (Field.Num() == 0) return Out;
	const double First = Field[0].T, Span = Field.Last().T - First;
	const double Scale = Span > WindowS - 1 ? (WindowS - 1) / Span : 1.;
	for (const FHeard& H : Field) { FHeard X = H; X.T = Now - DelayS + (H.T - First) * Scale; Out.Add(X); }
	return Out;
}

bool S47ReceiverAnswer::MayAnswer(bool bOn, const S47Dread30::FIn& In, int32 DoneTonight, int32 AnsweredWeek)
{
	if (!bOn || !In.bOn) return false;
	const int32 Week = S47Dread30::Week(In.Night);
	if (Week < 2 || AnsweredWeek == Week || In.Night != NightFor(In.Seed, Week)) return false;
	if (In.Hour < S47Dread30::LateHour || In.Hour >= 28.5) return false;
	if (S47Dread30::FLedger::NightBarred(In.Night, In.TakenOn, S47ReceiverAnswerLocal::Beat)) return false;
	return DoneTonight == 0;
}

// ---------- the game ----------

void S47ReceiverAnswer::Step(US47Main* M, double Dt, bool bPowered)
{
	using namespace S47ReceiverAnswerLocal;
	US47Audio* A = M ? M->Audio.Get() : nullptr;
	S47UfoTropes::Step(M, Dt); // UFO-TROPES-20261203: the tropes run on the audio desk's step, with this one (each behind its own switch)
	if (!IsValid(A) || !A->Ctx.IsValid()) return;
	FState& St = S();
	St.bListening = On() && M->IsFreeform() && M->Freeform;
	// a new game, a Continue, the title: nothing heard and nothing answered carries over (the save's keys say what was)
	const void* Session = M->Freeform.Get();
	const int32 Seed = M->Freeform ? M->Freeform->Seed() : 0;
	if (!St.bListening || Session != St.Session || Seed != St.SessionSeed) { St.AnsweredWeeks.Reset(); St.Session = Session; St.SessionSeed = Seed; St.Ring.Reset(); St.Field.Reset(); St.FieldNight = 0; St.OwnPeaks.Reset(); }
	if (!St.bListening) { Unlisten(A); return; }
	Listen(A, Dt);
	{
		// UFO-TROPES-20261203: where the player is now, for the field take (out on the land: away from SARO's ground)
		double Px = 0, Pz = 0, H = 0; FString Area; bool bDrive = false;
		St.bAway = S47FieldMap::Me(M, Px, Pz, H, Area, bDrive) && !M->Freeform->AtSaroNow()
			&& FVector2D::Distance(FVector2D(Px, Pz), FVector2D(S47StrikeField::SaroX, S47StrikeField::SaroZ)) > FieldFromSaroM;
		St.HereAt = FVector2D(Px, Pz); St.HereClock = M->Freeform->Clock(); St.HereNight = FS47FreeformSession::NightOf(St.HereClock);
	}
	St.Busy = FMath::Max(0., St.Busy - Dt);
	if ((St.Look -= Dt) > 0 || St.Busy > 0) return;
	St.Look = .5;
	FS47FreeformSession& F = *M->Freeform;
	const S47Dread30::FIn In = S47Dread30::InFor(F);
	const int32 Week = S47Dread30::Week(In.Night);
	// N-91 (s47.body.Budget): the body's told beats never take the week's answer (no rows: as before)
	if (!MayAnswer(true, In, S47Dread30::Live().DoneOn(In.Night) - S47Dread30::Live().BodyRowsOn(In.Night), St.AnsweredWeeks.Contains(Week) ? Week : 0)) return;
	if (!bPowered || F.Held() || M->ModalOpen() || M->OneAtATime() || (F.Taken && F.Taken->Busy())) return;
	if (!US47Audio::InControlRoom(A->EarAt())) return;
	const double Now = A->Ctx->CurrentTime();
	// UFO-TROPES-20261203 (s47.ufo.AnswerBearing): tonight's take from out on the land, when there is one, in place of the last 47 s
	const bool bField = S47UfoTropes::On(S47UfoTropes::EKind::AnswerBearing) && St.FieldNight == In.Night && St.Field.Num() >= MinSounds;
	const TArray<FHeard> Take = bField ? FieldTake(St.Field, Now) : Due(St.Ring, Now);
	if (Take.Num() < MinSounds) return;
	// once a week, kept in the save (FS47Attention's said keys, saved "feltSaid"): a Continue does not hear it again
	St.AnsweredWeeks.Add(Week);
	if (!F.Attention || !F.Attention->FeltSayOnce(FString::Printf(TEXT("rxanswer:w%d"), Week))) return;
	const double Len = Answer(A, Take);
	if (Len <= 0) return;
	St.Busy = Len + 2;
	M->RequestAutosave();
	// what it costs: a sign at the receiver (stress reads it), a noise that carries, a tick on the pad; the thought after
	const FVector At = A->EarAt();
	if (M->Omen)
	{
		FS47OmenSource Src; Src.Id = TEXT("rx:answer"); Src.At = At; Src.Severity = .4; Src.Reach = 16;
		M->Omen->Post(Src, Len + 3);
		M->Omen->Felt(ES47OmenChannel::Radio, TEXT("the receiver played your own sounds back"), true, At, false);
	}
	S47Noise::Make(At, 1.2, TEXT("the receiver playing back"), true);
	S47Rumble::Pulse(M, .25f, .2f, S47Rumble::Tick);
	if (bField)
	{
		// UFO-TROPES-20261203: it points at where they were recorded: a pencil line from SARO, the marks waiting at the nearest place
		// there (the site's own: what waits at them is FS47FarmSite's visit in their hours), the place for the Hive; no thought, a dry note
		FVector2D Was = St.FieldAt; St.Field.Reset();
		// HIVE-MARK-20261203 (W2): an answer the Hive is answering: the line goes where its lure points (where the operator answered from)
		{ double HX = 0, HZ = 0; if (S47UfoTropes::HiveAnswerAt(In.Night, HX, HZ)) Was = FVector2D(HX, HZ); }
		const double Az = FS47Places::AzimuthOf(S47StrikeField::SaroX, S47StrikeField::SaroZ, Was.X, Was.Y);
		if (F.Places) F.Places->AddCarFix(S47StrikeField::SaroX, S47StrikeField::SaroZ, Az, S47UfoTropes::AnswerLine, F.Clock(), F.Day());
		FString PlaceId; FVector2D PlaceAt = Was;
		if (F.EventPlaces)
		{
			double Best = AnswerPlaceM;
			for (const FS47EventPlace& P : F.EventPlaces->All())
			{
				if (P.Region == TEXT("saro")) continue;
				const double D = FVector2D::Distance(FVector2D(P.X, P.Z), Was);
				if (D < Best) { Best = D; PlaceId = P.Id; PlaceAt = FVector2D(P.X, P.Z); }
			}
		}
		if (!PlaceId.IsEmpty() && F.FarmSite && F.Director && !(F.FarmSite->Armed() && !F.FarmSite->Raked()) && !F.FarmSite->FieldVisit() && !F.FarmSite->VisitWantsGround())
			if (const FS47EventPlace* P = F.EventPlaces->Find(PlaceId))
			{
				const FVector Pt = F.Director->LightPlacePoint(PlaceId);
				if (!Pt.IsZero()) F.FarmSite->Arm(F.Clock(), P->Id, P->Title, FS47EventPlaces::AreaOf(*P), Pt);
			}
		S47UfoTropes::NoteAnswerPlace(In.Night, PlaceAt.X, PlaceAt.Y, PlaceId);
		F.RecordEvidence(S47UfoTropes::RecordKey(S47UfoTropes::EKind::AnswerBearing, In.Night), S47UfoTropes::RecordOf(S47UfoTropes::EKind::AnswerBearing, S47Crosstalk::ClockWords(F.Clock()), 0, Az));
		UE_LOG(LogTemp, Display, TEXT("S47: sound: the receiver answered with the take from out on the land (%.0f %.0f, bearing %.0f from SARO); waiting at %s"), Was.X, Was.Y, Az, PlaceId.IsEmpty() ? TEXT("nothing (no place near)") : *PlaceId);
		return;
	}
	TWeakObjectPtr<US47Main> WM = M;
	A->Ctx->SetTimeout(Len + .8, [WM] { if (WM.IsValid() && WM->UI) WM->UI->Thought(TEXT("The receiver. Those were my steps. From when I came in."), 4.5f, true); });
	UE_LOG(LogTemp, Display, TEXT("S47: sound: the receiver answered, night %d: %d of the player's sounds from %.0f s ago, %.1f s"), In.Night, Take.Num(), DelayS, Len);
}

// ---------- self test ----------

bool S47ReceiverAnswer::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s receiver answer: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bCond; };
	// the ring: 60 s kept, the 47 s window
	// HIVE-MARK2-20261203: the player's own sound as the fourth beat: never louder than the beat, normalised to its peak
	Check(OwnGain(.45f, 1.f, 1.f) == .45f && FMath::IsNearlyEqual(OwnGain(.32f, 1.f, .5f) * .5f, .32f) && OwnGain(.45f, .2f, -1.f) == .2f && OwnGain(.45f, .9f, -1.f) == .45f
		&& OwnGain(.3f, 1.f, .01f) <= .3f && OwnGain(.3f, 1.f, .05f) * .05f <= .3f && OwnGain(.3f, 1.f, .05f) <= 1.2f + 1e-6f, TEXT("the own sound for a beat: capped at the beat's level, normalised to the recording's peak"));
	TArray<FHeard> Ring;
	for (int32 I = 0; I <= 140; ++I) { FHeard H; H.Name = FString::Printf(TEXT("s%d"), I); H.T = I * .5; Keep(Ring, H, H.T); }
	Check(Ring.Num() == 121 && FMath::IsNearlyEqual(Ring[0].T, 10.) && FMath::IsNearlyEqual(Ring.Last().T, 70.), TEXT("the recorder keeps the last 60 s, no more"));
	const TArray<FHeard> D = Due(Ring, 70.);
	bool bTiming = D.Num() == 17;
	for (const FHeard& H : D) bTiming &= H.T >= 70. - DelayS - 1e-9 && H.T <= 70. - DelayS + WindowS + 1e-9;
	Check(bTiming && FMath::IsNearlyEqual(D[0].T + DelayS, 70.), TEXT("what plays now was heard 47 s ago (8 s of it), each exactly 47 s after"));
	TArray<FHeard> Few; { FHeard H; H.T = 1; Keep(Few, H, 1); }
	Check(Due(Few, 38.9).Num() == 0 && Due(Few, 45.5).Num() == 1 && Due(Few, 48.).Num() == 1 && Due(Few, 48.5).Num() == 0, TEXT("a sound is taken into the answer only while it is still to play 47 s after it was heard"));
	// one night a week, from week 2
	bool bNights = NightFor(7, 1) == 0;
	for (int32 W = 2; W <= 4; ++W) for (int32 Seed = 0; Seed < 300; ++Seed)
	{
		const int32 N = NightFor(Seed, W);
		bNights &= S47Dread30::Week(N) == W && N != S47Dread30::AuthoredA && N != S47Dread30::AuthoredB;
	}
	Check(bNights, TEXT("one night a week from week 2, never the authored nights"));
	S47Dread30::FIn In; In.bOn = true; In.Seed = 11; In.Night = NightFor(11, 2); In.Hour = 25; In.TakenOn = 0;
	Check(MayAnswer(true, In, 0, 0), TEXT("its night, 01:00, nothing spent tonight: it may answer"));
	Check(!MayAnswer(false, In, 0, 0), TEXT("s47.audio.RxAnswer 0: never"));
	Check(!MayAnswer(true, In, 1, 0) && !MayAnswer(true, In, 0, 2), TEXT("not on a night the ledger has spent, not twice in a week"));
	{
		// N-91 (s47.body.Budget): the body's told beats are counted out of what the night has spent (as the game passes it)
		S47Dread30::FLedger L; L.Did(In.Night, FName(TEXT("BodyHair")), 0); L.Did(In.Night, FName(TEXT("BodyGlimpse")), 0);
		S47Dread30::FLedger S = L; S.Did(In.Night, FName(TEXT("WrongCall")), 1);
		Check(MayAnswer(true, In, L.DoneOn(In.Night) - L.BodyRowsOn(In.Night), 0) && !MayAnswer(true, In, S.DoneOn(In.Night) - S.BodyRowsOn(In.Night), 0),
			TEXT("N-91: told body beats never take the week's answer; a signature beat still does"));
	}
	S47Dread30::FIn Early = In; Early.Hour = 21.5;
	S47Dread30::FIn Taken = In; Taken.TakenOn = In.Night - 1;
	S47Dread30::FIn Off = In; Off.bOn = false;
	S47Dread30::FIn Week1 = In; Week1.Night = 4;
	Check(!MayAnswer(true, Early, 0, 0) && !MayAnswer(true, Taken, 0, 0) && !MayAnswer(true, Off, 0, 0) && !MayAnswer(true, Week1, 0, 0),
		TEXT("not before 22:00, not after a taking, not with the ledger off, not in week 1"));
	{
		// UFO-TROPES-20261203 (s47.ufo.AnswerBearing): a field take is played whole, in its own order, inside the answer's window
		TArray<FHeard> Field;
		for (int32 I = 0; I < 30; ++I) { FHeard H; H.T = 1000. + I * .9; Field.Add(H); }
		const TArray<FHeard> T = FieldTake(Field, 5000.);
		bool bIn = T.Num() == 30;
		for (int32 I = 0; I < T.Num(); ++I) { const double At = T[I].T + DelayS - 5000.; bIn &= At >= -1e-9 && At <= WindowS - 1 + 1e-6 && (I == 0 || T[I].T > T[I - 1].T); }
		TArray<FHeard> Short; for (int32 I = 0; I < 4; ++I) { FHeard H; H.T = 10. + I; Short.Add(H); }
		const TArray<FHeard> T2 = FieldTake(Short, 100.);
		Check(bIn && T2.Num() == 4 && FMath::IsNearlyEqual(T2[3].T - T2[0].T, 3.) && FieldTake(TArray<FHeard>(), 1.).Num() == 0,
			TEXT("a take from out on the land plays whole and in order within the window; a short one at its own pace"));
	}
	S47Dread30::FIn Other = In; Other.Night = In.Night + (In.Night < 14 ? 1 : -1);
	Check(!MayAnswer(true, Other, 0, 0), TEXT("not on the week's other nights"));
	return bOk;
}
