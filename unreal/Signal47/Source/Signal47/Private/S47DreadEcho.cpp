// DREAD-VOICES-20261202: the wrong call and the walkie's echo (see the header).
#include "S47DreadEcho.h"
#include "S47Aftermath.h"
#include "S47Audio.h"
#include "S47DaleVoice.h"
#include "S47Dossier.h"
#include "S47Dread30.h"
#include "S47FieldRadio.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47HiveMark.h"
#include "S47ReceiverAnswer.h"
#include "S47Main.h"
#include "S47NightLog.h"
#include "S47Noise.h"
#include "S47Obj.h"
#include "S47Omen.h"
#include "S47Predecessor.h"
#include "S47PredecessorText.h"
#include "S47Rumble.h"
#include "S47Tape.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47WalkieNoise.h"
#include "S47Web.h"
#include "S47World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Crc.h"

namespace S47DreadEchoLocal
{
	TAutoConsoleVariable<int32> CvCall(TEXT("s47.dread.WrongCall"), 1, TEXT("DREAD-VOICES-20261202 (FELT-0212 D, beat 1): the operations phone rings 01:00-04:30 from week 2, at most once a week (never night 27 or its eve; the first in week 2 at 03:10): picked up, a real recorded take of the service line played wrong (slowed, from mid-word, last night's call again, twice 0.4 s apart); the night's sheet says INCOMING - 00:00. Night 3: an empty ring. Drawn through s47.dread.Ledger. 0: the phone as before."));
	TAutoConsoleVariable<int32> CvEcho(TEXT("s47.dread.WalkieEcho"), 1, TEXT("DREAD-VOICES-20261202 (FELT-0212 D, beat 8): from week 2, out of doors, at most once a night: the walkie in hand keys open and plays back the player's own last 4-8 s of sound after a delay never the same twice; a real omen source and a noise while it plays; week 4 the truck radio carries it when no walkie is in hand. Drawn through s47.dread.Ledger. 0: as before (no recorder, no echo)."));
	const FName CallBeat(TEXT("WrongCall")), EchoBeat(TEXT("WalkieEcho"));
	const TCHAR* const RingKey = TEXT("dread-wrong-ring");
	const double Delays[S47DreadEcho::EchoVariants] = { 4.6, 5.3, 5.9, 6.4, 7.1, 7.7, 8.2, 8.8, 9.3, 9.9, 10.6, 11.4 };

	struct FHeard { FString Name; FS47Sound O; double T = 0; };
	struct FState
	{
		TWeakObjectPtr<US47Main> Owner;
		TSharedPtr<uint8> Guard;
		// the recorder
		TArray<FHeard> Heard;
		bool bReplaying = false, bTapMine = false;
		double EchoLook = 0, EchoBusy = 0;
		// the call
		int32 CallNight = 0, CallVariant = -1;
		bool bRinging = false, bRingToasted = false;
		double RingLeft = 0, CallLook = 0;
		FVector PhoneAt = FVector::ZeroVector;
		// HIVE-MARK2-20261203 (s47.hive.MarkWorld): the ring in the Hive's cadence (rung ring by ring, not looped), its clock and its mark
		bool bMarkRing = false; double RingT = 0; S47HiveMark::FMark RingMk;
		TSharedPtr<FS47DaleVoice> Voice;
		// the wrong voice now playing: its sources and its output, stopped when the player walks off (no tail)
		TArray<TSharedPtr<FS47ScheduledSourceNode>> CallSrcs;
		TSharedPtr<FS47GainNode> CallOut;
		double CallEnd = 0;
		bool bCradle = false;
		FVector CallAt = FVector::ZeroVector;
		// the service line's plans as they were heard, by night
		uint32 SeenCount = 0;
		int32 CurNight = 0;
		TArray<FS47RadioClip> Cur, Prev;
	};
	FState& S() { static FState St; return St; }

	FState* For(US47Main* M)
	{
		if (!M) return nullptr;
		FState& St = S();
		if (St.Owner.Get() != M) { St = FState(); St.Owner = M; St.Guard = MakeShared<uint8>(0); }
		if (!St.Guard) St.Guard = MakeShared<uint8>(0);
		return &St;
	}
	FVector Ear(US47Main* M) { return M && M->Player ? FVector(M->Player->Pos.X, M->Player->FloorY + M->Player->Eye, M->Player->Pos.Z) : FVector::ZeroVector; }
	uint32 Mix(uint32 H) { H ^= H >> 16; H *= 0x7feb352du; H ^= H >> 15; H *= 0x846ca68bu; H ^= H >> 16; return H; }
	bool PhoneAt(US47Main* M, FVector& At)
	{
		At = FVector::ZeroVector;
		if (!M || !IsValid(M->Web.Get())) return false;
		const FS47Obj Phone = M->Web->Obj(TEXT("room.objs.phone"));
		if (!Phone) return false;
		At = Phone.WorldPosition();
		return true;
	}
	double Earshot()
	{
		static IConsoleVariable* const V = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.phone.RingEarshot"));
		return V ? V->GetFloat() : 40.;
	}
	// A take of the service line's for this night (the same night draws the same), or none.
	TOptional<FS47RadioClip> TakeFor(FS47DaleVoice& V, int32 Seed, int32 Night)
	{
		namespace X = S47PredecessorText;
		const TArray<X::FBark>& B = X::Barks();
		if (B.IsEmpty()) return {};
		const int32 Start = int32(Mix(uint32(Seed) * 31u + uint32(Night) * 977u) % uint32(B.Num()));
		for (int32 I = 0; I < B.Num(); ++I) if (TOptional<FS47RadioClip> C = V.FindAnyText(B[(Start + I) % B.Num()].Line)) return C;
		for (const X::FWalkieLine& W : X::WalkieLines()) if (TOptional<FS47RadioClip> C = V.FindAnyText(W.Line)) return C;
		return {};
	}
	// Noise on the operations line (or wherever Into is) for this long, from At.
	void Hiss(US47Audio* A, const TSharedPtr<FS47AudioNode>& Into, double At, double Seconds, double Level, TArray<TSharedPtr<FS47ScheduledSourceNode>>* Made = nullptr)
	{
		if (!A || !A->Ctx.IsValid() || !Into.IsValid() || !A->NoiseBuffer().IsValid()) return;
		FS47AudioContext::FBatch B(*A->Ctx);
		auto N = A->Ctx->CreateBufferSource(); N->Buffer = A->NoiseBuffer(); N->bLoop = true;
		auto Bp = A->Ctx->CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Frequency.SetValue(1900); Bp->Q.SetValue(.6);
		auto G = A->Ctx->CreateGain();
		G->Gain.SetValueAtTime(0, At); G->Gain.LinearRampToValueAtTime(Level, At + .04);
		G->Gain.SetValueAtTime(Level, At + FMath::Max(.05, Seconds - .1)); G->Gain.LinearRampToValueAtTime(0, At + Seconds);
		N->Connect(Bp); Bp->Connect(G); G->Connect(Into);
		N->Start(At, FMath::FRand()); N->Stop(At + Seconds + .05);
		if (Made) Made->Add(N);
	}
}

bool S47DreadEcho::WrongCallOn() { return S47DreadEchoLocal::CvCall.GetValueOnGameThread() != 0; }
bool S47DreadEcho::WalkieEchoOn() { return S47DreadEchoLocal::CvEcho.GetValueOnGameThread() != 0; }

// ---------- the pure rules ----------

double S47DreadEcho::EchoDelay(int32 Variant) { return S47DreadEchoLocal::Delays[FMath::Clamp(Variant, 0, EchoVariants - 1)]; }
void S47DreadEcho::EchoSplit(double Delay, double& OutWindow, double& OutLead)
{
	OutWindow = FMath::Clamp(Delay - EchoLead, EchoMin, EchoMax);
	OutLead = FMath::Max(EchoLead, Delay - OutWindow);
}
bool S47DreadEcho::Keeps(const FString& Name, const FString& Dest, bool bLoop, bool bInGraph, bool bPlaced, double DistM)
{
	if (bLoop || bInGraph || Name.IsEmpty() || Name == TEXT("click") || Name.StartsWith(TEXT("phone"))) return false;
	if (Dest == TEXT("music") || Dest == TEXT("radio") || Dest == TEXT("radioBus") || Dest == TEXT("amb") || Dest == TEXT("master")) return false;
	if (bPlaced) return FMath::IsFinite(DistM) && DistM >= 0 && DistM <= NearM;
	return Dest.IsEmpty() || Dest == TEXT("sfx");
}
double S47DreadEcho::RingHour(int32 Seed, int32 Night, bool bPlant, bool bQuiet)
{
	if (bPlant) return bQuiet ? PlantHourQuiet : PlantHour;
	// a whole minute from 01:00 to 04:29, never 03:10 itself (that one is the plant's)
	int32 Minute = int32(S47DreadEchoLocal::Mix(uint32(Seed) ^ (uint32(Night) * 2246822519u)) % 210u);
	if (Minute == 130) Minute = 131;
	return CallFrom + Minute / 60.;
}
S47DreadEcho::FWrong S47DreadEcho::WrongPlay(int32 Variant, double Duration, double SpeechStart, double SpeechEnd)
{
	FWrong W;
	const bool bMeasured = SpeechEnd > SpeechStart && SpeechStart >= 0 && SpeechEnd <= Duration + 1e-3;
	const double A = bMeasured ? SpeechStart : 0, B = bMeasured ? SpeechEnd : Duration;
	switch (Variant)
	{
	case Slow: W.Rate = SlowRate; break;
	case MidWord: W.From = FMath::Clamp(A + (B - A) * .37, 0., FMath::Max(0., Duration - .5)); break;
	case Twice: W.Second = TwiceGap; break;
	default: break; // Yesterday: as it was
	}
	return W;
}
FString S47DreadEcho::LogLine() { return TEXT("INCOMING — 00:00 (OPERATIONS LINE)"); }

// ---------- the walkie's echo ----------

namespace S47DreadEchoLocal
{
	void Record(US47Main* M, FState& St)
	{
		US47Audio* A = M ? M->Audio.Get() : nullptr;
		if (!IsValid(A) || !A->Ctx.IsValid()) return;
		const double Now = A->Ctx->CurrentTime();
		St.Heard.RemoveAll([Now](const FHeard& H) { return Now - H.T > 12.; });
		if (St.Heard.Num() > 48) St.Heard.RemoveAt(0, St.Heard.Num() - 48);
		// the microphone on the game's sound, while nobody else holds it (the field recorder takes it while it records)
		if (A->Tap) return;
		const TWeakPtr<uint8> G = St.Guard;
		const TWeakObjectPtr<US47Main> WM = M;
		A->Tap = [G, WM](const FString& Name, const FS47Sound& O)
		{
			if (!G.IsValid() || !WM.IsValid()) return;
			FState& Me = S();
			US47Main* Main = WM.Get();
			if (Me.bReplaying || !Main->Audio || !Main->Audio->Ctx.IsValid()) return;
			const double D = O.At ? FVector::Distance(*O.At, Ear(Main)) : -1;
			if (!S47DreadEcho::Keeps(Name, O.Dest, O.bLoop, O.DestNode.IsValid(), O.At.IsSet(), D)) return;
			FHeard H; H.Name = Name; H.O = O; H.T = Main->Audio->Ctx->CurrentTime() + O.When;
			if (O.At) H.O.Gain *= float(1. / (1. + D / 3.));
			Me.Heard.Add(H);
		};
		St.bTapMine = true;
	}

	bool PlayEcho(US47Main* M, FState& St, int32 Variant, bool bLie, bool bTruck)
	{
		US47Audio* A = M->Audio.Get();
		if (!IsValid(A) || !A->Ctx.IsValid() || !A->SfxBus.IsValid()) return false;
		const TSharedRef<FS47AudioContext> Ctx = A->Ctx.ToSharedRef();
		const double Now = Ctx->CurrentTime();
		double Window = 0, Lead = 0;
		S47DreadEcho::EchoSplit(S47DreadEcho::EchoDelay(Variant), Window, Lead);
		TArray<FHeard> Take;
		for (const FHeard& H : St.Heard) if (Now - H.T <= Window && H.T <= Now) Take.Add(H);
		if (!bLie && Take.Num() < 3) return false;
		if (bLie && Take.IsEmpty()) return false;
		double Length = Lead + Window + .6;
		TSharedPtr<FS47AudioNode> Speaker;
		TSharedPtr<FS47GainNode> Out;
		{
			FS47AudioContext::FBatch B(*Ctx);
			if (!bTruck)
			{
				// the set's own small speaker (as FS47WalkieSound's): high and low cut, a little loud
				auto Hp = Ctx->CreateBiquadFilter(); Hp->SetType(TEXT("highpass")); Hp->Frequency.SetValue(420);
				auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(2900);
				auto G = Ctx->CreateGain(); G->Gain.SetValue(.95);
				Hp->Connect(Lp); Lp->Connect(G); G->Connect(A->SfxBus);
				Speaker = Hp; Out = G;
			}
		}
		const double T0 = Now + .05;
		St.bReplaying = true;
		A->Sfx(TEXT("click"), FS47Sound{ .Gain = .3f });
		if (bLie)
		{
			// the set opens on nothing; a moment after it shuts, a step of yours from behind
			Length = 2.6;
			if (Speaker) Hiss(A, Speaker, T0, Length, .2);
			const FHeard& Last = Take.Last();
			const double Yaw = M->Player ? M->Player->Yaw : 0;
			const FVector Behind = Ear(M) - FVector(-FMath::Sin(Yaw), 0, -FMath::Cos(Yaw)) * 3.5 - FVector(0, 1.4, 0);
			FS47Sound O = Last.O; O.At = Behind; O.DestNode.Reset(); O.Dest = FString(); O.When = float(Length + 2.2); O.Gain = FMath::Clamp(O.Gain * 1.3f, .15f, 1.f);
			A->Sfx(Last.Name, O);
		}
		else
		{
			if (Speaker) Hiss(A, Speaker, T0, Length, .16);
			for (const FHeard& H : Take)
			{
				FS47Sound O = H.O;
				O.At.Reset(); O.When = float(FMath::Max(0., Lead + Window - (Now - H.T)));
				O.Gain = FMath::Clamp(O.Gain * 1.5f, .05f, 1.2f);
				if (Speaker) { O.DestNode = Speaker; O.Dest = FString(); }
				else { O.DestNode.Reset(); O.Dest = TEXT("radio"); O.Lp = O.Lp > 0 ? FMath::Min(O.Lp, 2600.f) : 2600.f; }
				A->Sfx(H.Name, O);
			}
			if (Speaker) Hiss(A, Speaker, T0 + Length - .05, .35, .3); // the tail
		}
		St.bReplaying = false;
		if (Out) { const TSharedPtr<FS47GainNode> Gone = Out; Ctx->SetTimeout(Length + 4.5, [Gone] { Gone->Disconnect(); }); }
		// what it costs: a real sign at the player while it plays (stress and the gear read it), and a noise that carries
		const FVector At = Ear(M);
		// DREAD-QUIET-20261202 (s47.dread.Quiet): a sign the player feels, not a real danger ("script:": the stress, the heartbeat and the
		// truck pulse's gate leave it out), and the notebook's felt line says only what was heard; the noise that carries stays real
		const bool bQuiet = S47Dread30::Quiet();
		if (M->Omen)
		{
			FS47OmenSource Src; Src.Id = bQuiet ? TEXT("script:dread_echo") : TEXT("dread:echo"); Src.At = At; Src.Severity = .45; Src.Reach = 30;
			M->Omen->Post(Src, Length + 3);
			M->Omen->Felt(ES47OmenChannel::Radio, bLie ? TEXT("the set opened on nothing") : bQuiet ? TEXT("the set keyed open by itself") : TEXT("the set played your own steps back"), !bQuiet, At, false);
		}
		if (S47WalkieNoise::On()) S47Noise::Make(At, S47WalkieNoise::ReplyLoud, TEXT("the walkie playing back"), true);
		if (!bQuiet) S47Rumble::Pulse(M, .3f, .25f, S47Rumble::Tick);
		St.EchoBusy = Length + 2;
		UE_LOG(LogTemp, Display, TEXT("S47: dread: walkie echo, variant %d (delay %.1f s: %.1f s of %d sounds after %.1f s open)%s%s"), Variant, Lead + Window, Window, Take.Num(), Lead, bTruck ? TEXT(" on the truck radio") : TEXT(""), bLie ? TEXT(", the lie: nothing on the set, a step behind") : TEXT(""));
		return true;
	}

	void StepEcho(US47Main* M, FState& St, double Dt)
	{
		if (!S47DreadEcho::WalkieEchoOn())
		{
			// switched off: the microphone given back (unless the field recorder holds it now), nothing kept
			const bool bTapeHolds = M->Freeform->Tape && M->Freeform->Tape->Recording();
			if (St.bTapMine && !bTapeHolds && IsValid(M->Audio)) M->Audio->Tap = nullptr;
			St.bTapMine = false; St.Heard.Reset();
			return;
		}
		auto& F = *M->Freeform;
		Record(M, St);
		const bool bWasEcho = St.EchoBusy > 0;
		St.EchoBusy = FMath::Max(0., St.EchoBusy - Dt);
		if (bWasEcho && St.EchoBusy <= 0) S47Dread30::End(EchoBeat, TEXT("echo finished"));
		if ((St.EchoLook -= Dt) > 0 || St.EchoBusy > 0) return;
		St.EchoLook = 1.5;
		if (F.Held() || M->ModalOpen() || !M->World || !M->Player || (F.Taken && F.Taken->Busy())) return;
		if (M->World->Indoors(Ear(M))) return;
		const int32 Night = FS47FreeformSession::NightOf(F.Clock());
		const TSharedPtr<FS47FieldRadio> R = M->FieldRadio;
		const bool bInHand = R && R->Owned() && !R->LeftOut();
		const bool bWalkie = bInHand && !R->DaleSpeaking() && !R->Hailing() && !R->Transmitting();
		const bool bTruck = !bInHand && S47Dread30::Week(Night) >= 4 && M->World->bDriving;
		if (!bWalkie && !bTruck) return;
		// enough of the player's own sound in the last seconds to know it
		int32 Recent = 0;
		const double Now = M->Audio && M->Audio->Ctx.IsValid() ? M->Audio->Ctx->CurrentTime() : 0;
		for (const FHeard& H : St.Heard) Recent += Now - H.T <= S47DreadEcho::EchoMax ? 1 : 0;
		if (Recent < 3) return;
		int32 V = -1; bool bLie = false;
		if (!S47Dread30::Want(F, EchoBeat, V, &bLie)) return;
		if (PlayEcho(M, St, bLie ? 0 : V, bLie, bTruck))
		{
			S47Dread30::Did(EchoBeat, V, bLie);
			if (M->UI && !bLie && !S47Dread30::Quiet()) M->UI->Thought(TEXT("That was me. A while ago."), 4.5f, true); // DREAD-QUIET: heard, not said
			M->RequestAutosave();
		}
	}
}

// ---------- the wrong call ----------

namespace S47DreadEchoLocal
{
	void Remember(FState& St, int32 Night)
	{
		const uint32 N = FS47DaleVoice::PlayedCount();
		if (N == St.SeenCount) return;
		St.SeenCount = N;
		if (Night != St.CurNight) { if (!St.Cur.IsEmpty()) St.Prev = St.Cur; St.CurNight = Night; }
		St.Cur = FS47DaleVoice::LastPlayed();
	}
	// The call's takes: last night's exactly, or one of his for this night.
	TArray<FS47RadioClip> Takes(US47Main* M, FState& St, int32 Variant, int32 Night)
	{
		TArray<FS47RadioClip> Out;
		if (!St.Voice) St.Voice = MakeShared<FS47DaleVoice>(M->Audio, TEXT("phone"));
		if (Variant == S47DreadEcho::Yesterday)
		{
			Out = St.CurNight < Night && !St.Cur.IsEmpty() ? St.Cur : St.Prev;
			if (!Out.IsEmpty()) return Out;
		}
		if (TOptional<FS47RadioClip> C = TakeFor(*St.Voice, M->Freeform ? M->Freeform->Seed() : 0, Night)) Out.Add(*C);
		return Out;
	}
	// The takes, wrong, into Into from At; returns how long, and the caption. 0: no recording.
	double PlayWrong(US47Main* M, FState& St, int32 Variant, int32 Night, const TSharedPtr<FS47AudioNode>& Into, double At, FString& OutCaption)
	{
		US47Audio* A = M->Audio.Get();
		const TArray<FS47RadioClip> Clips = Takes(M, St, Variant, Night);
		double T = At;
		bool bAny = false;
		FS47AudioContext::FBatch B(*A->Ctx);
		for (const FS47RadioClip& C : Clips)
		{
			const TSharedPtr<FS47AudioBuffer> Buf = St.Voice ? St.Voice->TakeSound(C) : nullptr;
			if (!Buf.IsValid()) continue;
			const S47DreadEcho::FWrong W = S47DreadEcho::WrongPlay(Variant, Buf->Duration(), C.SpeechStart, C.SpeechEnd);
			const double Len = FMath::Max(.1, (Buf->Duration() - W.From) / W.Rate);
			for (const double Off : { 0., W.Second })
			{
				if (Off < 0) continue;
				auto Src = A->Ctx->CreateBufferSource(); Src->Buffer = Buf; Src->PlaybackRate.SetValue(W.Rate);
				auto G = A->Ctx->CreateGain(); G->Gain.SetValue(1.0);
				Src->Connect(G); G->Connect(Into);
				Src->Start(T + Off, W.From); Src->Stop(T + Off + Len + .05);
				St.CallSrcs.Add(Src);
			}
			FString Words = FS47DaleVoice::Spoken(C.Text);
			if (Variant == S47DreadEcho::MidWord && Words.Len() > 8) Words = TEXT("...") + Words.Mid(int32(Words.Len() * .37));
			OutCaption += (OutCaption.IsEmpty() ? FString() : FString(TEXT(" "))) + Words;
			T += Len + (W.Second > 0 ? W.Second : 0) + FS47DaleVoice::Gap;
			bAny = true;
		}
		return bAny ? T - At : 0;
	}
	void StartRing(US47Main* M, FState& St, double Seconds, const S47HiveMark::FMark& Mk = S47HiveMark::FMark())
	{
		St.bRinging = true; St.RingLeft = Seconds; St.bRingToasted = false;
		PhoneAt(M, St.PhoneAt);
		// HIVE-MARK2-20261203 (TOTAL-PAKKE.md 2.4 J, W4): three rings and a fourth short and too early, a quarter tone low (week 3 the
		// fourth first; week 4 the fourth is the player's own last sound, from the phone); the rings are stepped in StepCall
		St.bMarkRing = Mk.bShow && Mk.Stage != S47HiveMark::EStage::Three && S47HiveMark::WorldOn(); St.RingT = -.001; St.RingMk = Mk;
		if (St.bMarkRing) return;
		if (M->Audio) { FS47Sound O; O.Gain = .45f; O.bLoop = true; if (!St.PhoneAt.IsZero()) O.At = St.PhoneAt; M->Audio->LoopSfx(RingKey, TEXT("phoneRing"), O); }
	}
	void StopRing(US47Main* M, FState& St, float Fade)
	{
		St.bRinging = false; St.bMarkRing = false;
		if (M && IsValid(M->Audio)) M->Audio->Stop(RingKey, Fade);
	}
	// The wrong voice stopped now: every source it scheduled, and its output faded and let go.
	void StopVoice(US47Main* M, FState& St)
	{
		US47Audio* A = M ? M->Audio.Get() : nullptr;
		if (IsValid(A) && A->Ctx.IsValid() && (St.CallOut.IsValid() || !St.CallSrcs.IsEmpty()))
		{
			FS47AudioContext::FBatch B(*A->Ctx);
			const double Now = A->Ctx->CurrentTime();
			for (const TSharedPtr<FS47ScheduledSourceNode>& Src : St.CallSrcs) if (Src) Src->Stop(Now + .03);
			if (const TSharedPtr<FS47GainNode> Gone = St.CallOut)
			{
				Gone->Gain.SetTargetAtTime(0, Now, .015);
				A->Ctx->SetTimeout(.3, [Gone] { Gone->Disconnect(); });
			}
			UE_LOG(LogTemp, Display, TEXT("S47: dread: the wrong voice stops (the phone left, a real call, or switched off)"));
		}
		St.CallSrcs.Reset(); St.CallOut.Reset(); St.CallEnd = 0;
	}
	void Sign(US47Main* M, const FVector& At, double Seconds)
	{
		if (!M->Omen || Seconds <= 0) return;
		// DREAD-QUIET-20261202: a voice on the phone is not a danger at SARO ("script:": no heartbeat, no stress, no truck pulse from it)
		FS47OmenSource Src; Src.Id = S47Dread30::Quiet() ? TEXT("script:dread_call") : TEXT("dread:call"); Src.At = At.IsZero() ? Ear(M) : At; Src.Severity = .3; Src.Reach = 14;
		M->Omen->Post(Src, Seconds + 2);
	}

	void StepCall(US47Main* M, FState& St, double Dt, bool bPhoneBusy)
	{
		if (!S47DreadEcho::WrongCallOn()) return;
		auto& F = *M->Freeform;
		const int32 Night = FS47FreeformSession::NightOf(F.Clock());
		Remember(St, Night);
		if (St.CallOut.IsValid() || !St.CallSrcs.IsEmpty())
		{
			const double Now = M->Audio && M->Audio->Ctx.IsValid() ? M->Audio->Ctx->CurrentTime() : 1e20;
			if (Now >= St.CallEnd) { St.CallSrcs.Reset(); St.CallOut.Reset(); S47Dread30::End(CallBeat, TEXT("call ended")); }
			else if (!M->Player || FVector::Distance(M->Player->Pos, St.CallAt) > (St.bCradle ? S47DreadEcho::LeaveCradleM : S47DreadEcho::LeaveM))
			{
				StopVoice(M, St);
				S47Dread30::End(CallBeat, TEXT("walked off"));
			}
		}
		if (St.bRinging)
		{
			St.RingLeft -= Dt;
			if (St.bMarkRing && IsValid(M->Audio))
			{
				const double From = St.RingT; St.RingT += FMath::Clamp(Dt, 0., .25);
				const FVector RingAt = St.PhoneAt;
				S47HiveMark::BeatsInP(St.RingMk, S47HiveMark::RingP, S47HiveMark::RingCycle, From, St.RingT, false, [M, RingAt, &St](double At, float Cents, double Len, bool bFourth)
				{
					FS47Sound O; O.Gain = .45f; if (!RingAt.IsZero()) O.At = RingAt; O.When = float(FMath::Max(0., At - St.RingT)); O.Rate = S47HiveMark::RateOf(Cents); O.Dur = float(Len);
					if (bFourth && St.RingMk.bOnPlayer && S47ReceiverAnswer::PlayOwn(M, O, O.Gain)) return;
					M->Audio->Sfx(TEXT("phoneRing"), O);
				});
			}
			const bool bNear = M->Player && !St.PhoneAt.IsZero() && FVector::Distance(M->Player->Pos, St.PhoneAt) <= Earshot();
			// DREAD-QUIET-20261202: the ring is heard; nothing says it
			if (bNear && !St.bRingToasted && M->UI) { St.bRingToasted = true; if (!S47Dread30::Quiet()) M->UI->Toast(TEXT("The control room phone is ringing."), 4); }
			if (St.RingLeft <= 0) { StopRing(M, St, .1f); S47Dread30::End(CallBeat, TEXT("unanswered")); UE_LOG(LogTemp, Display, TEXT("S47: dread: the wrong call rang out unanswered")); }
			return;
		}
		if (St.CallNight == Night || (St.CallLook -= Dt) > 0) return;
		St.CallLook = 1;
		const double Hour = FS47Happenings::NightHour(F.Clock());
		const bool bPlant = S47Dread30::Week(Night) == 2 && S47Dread30::Live().DoneInWeek(CallBeat, 2) == 0;
		if (Hour < S47DreadEcho::RingHour(F.Seed(), Night, bPlant, S47Dread30::Quiet()) || Hour >= S47DreadEcho::CallUntil) return;
		if (bPhoneBusy || M->OneAtATime() || F.Held()) return;
		const bool bAtSaro = M->World && M->World->Area == TEXT("saro") && !M->World->bDriving;
		int32 V = -1; bool bLie = false;
		if (!S47Dread30::Want(F, CallBeat, V, &bLie)) return;
		if (bLie)
		{
			// no ring: standing by the phone, the take comes out of the handset in its cradle; the sheet has nothing
			FVector At;
			if (!bAtSaro || !PhoneAt(M, At) || !M->Player || FVector::Distance(M->Player->Pos, At) > 8 || !IsValid(M->Audio) || !M->Audio->Ctx.IsValid()) return;
			const TSharedPtr<FS47AudioNode> Out = M->Audio->Spatial(At, 1.f);
			if (!Out.IsValid()) return;
			TSharedPtr<FS47AudioNode> Band;
			StopVoice(M, St);
			{
				FS47AudioContext::FBatch B(*M->Audio->Ctx);
				auto Hp = M->Audio->Ctx->CreateBiquadFilter(); Hp->SetType(TEXT("highpass")); Hp->Frequency.SetValue(380);
				auto Lp = M->Audio->Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(1800);
				auto G = M->Audio->Ctx->CreateGain(); G->Gain.SetValue(.4);
				Hp->Connect(Lp); Lp->Connect(G); G->Connect(Out);
				Band = Hp;
				St.CallOut = G;
			}
			FString Caption;
			const double Len = PlayWrong(M, St, S47DreadEcho::Yesterday, Night, Band, M->Audio->Ctx->CurrentTime() + .2, Caption);
			if (Len <= 0) { StopVoice(M, St); return; }
			St.CallEnd = M->Audio->Ctx->CurrentTime() + Len + .5; St.bCradle = true; St.CallAt = At;
			St.CallNight = Night;
			S47Dread30::Did(CallBeat, V, true);
			Sign(M, At, Len);
			if (!S47Dread30::Quiet()) S47Rumble::Pulse(M, .3f, 1.f, S47Rumble::Heartbeat); // DREAD-QUIET: no heartbeat without a threat
			UE_LOG(LogTemp, Display, TEXT("S47: dread: the wrong call's lie: no ring, the handset in its cradle talks (%.1f s)"), Len);
			M->RequestAutosave();
			return;
		}
		if (!bPlant && !bAtSaro) return; // it waits for somebody to be there, but the plant rings at 03:10 for nobody too
		St.CallNight = Night; St.CallVariant = V;
		const S47HiveMark::FMark RingMk = S47HiveMark::For(S47HiveMark::EChannel::Phone, Night, F.Seed(), true, false);
		StartRing(M, St, V == S47Dread30::Opening ? 12 : 16, RingMk);
		if (St.bMarkRing) S47HiveMark::NoteShown(S47HiveMark::EChannel::Phone, Night);
		S47Dread30::Did(CallBeat, V);
		if (F.NightLog) F.NightLog->Note(S47DreadEcho::LogLine());
		UE_LOG(LogTemp, Display, TEXT("S47: dread: the operations phone rings, night %d, variant %d%s%s"), Night, V, bPlant ? TEXT(" (03:10, the plant)") : TEXT(""), bAtSaro ? TEXT("") : TEXT(" (nobody at the station)"));
		M->RequestAutosave();
	}
}

// ---------- the game ----------

void S47DreadEcho::Step(US47Main* M, double Dt, bool bPhoneBusy)
{
	using namespace S47DreadEchoLocal;
	if (!M || !M->IsFreeform() || !M->Freeform || !M->Freeform->Active() || M->Freeform->InTutorial()) return;
	FState* St = For(M);
	if (!St) return;
	if (!WrongCallOn() || bPhoneBusy)
	{
		// switched off, or a real call on the line: the wrong one stops at once
		const bool bWasCall = St->bRinging || St->CallOut.IsValid() || !St->CallSrcs.IsEmpty();
		if (St->bRinging) StopRing(M, *St, .05f);
		StopVoice(M, *St);
		if (bWasCall) S47Dread30::End(CallBeat, TEXT("yielded"));
	}
	StepCall(M, *St, Dt, bPhoneBusy);
	StepEcho(M, *St, Dt);
}

bool S47DreadEcho::Ringing() { return S47DreadEchoLocal::S().bRinging; }

void S47DreadEcho::Yield(US47Main* M)
{
	using namespace S47DreadEchoLocal;
	FState& St = S();
	if (!M || St.Owner.Get() != M) return;
	const bool bWasCall = St.bRinging || St.CallOut.IsValid() || !St.CallSrcs.IsEmpty();
	if (St.bRinging) { StopRing(M, St, .05f); UE_LOG(LogTemp, Display, TEXT("S47: dread: the wrong call's ring gives way to a real call")); }
	StopVoice(M, St);
	if (bWasCall) S47Dread30::End(CallBeat, TEXT("yielded"));
}

bool S47DreadEcho::AnswerPhone(US47Main* M)
{
	using namespace S47DreadEchoLocal;
	FState* St = For(M);
	if (!St || !St->bRinging || !M->Freeform) return false;
	StopRing(M, *St, .05f);
	StopVoice(M, *St);
	US47Audio* A = M->Audio.Get();
	const int32 Night = FS47FreeformSession::NightOf(M->Freeform->Clock());
	if (!IsValid(A) || !A->Ctx.IsValid() || !A->SfxBus.IsValid())
	{
		if (M->UI) M->UI->Toast(TEXT("An open line. Nobody. Then the click."), 4);
		S47Dread30::End(CallBeat, TEXT("no audio"));
		return true;
	}
	const bool bQuiet = S47Dread30::Quiet();
	const FS47PhoneLine Line = A->PhoneLine();
	// DREAD-QUIET-20261202 (the critique's risk: "sounds like an audio bug"): unmistakably a call: the handset lifted (its click on the
	// line), a long breath of the line's own hiss, and only then the take
	const double Lead = bQuiet ? QuietLead : .35;
	if (bQuiet && Line.Input.IsValid()) A->Sfx(TEXT("click"), FS47Sound{ .Gain = .35f, .When = .02f, .DestNode = Line.Input });
	const double T0 = A->Ctx->CurrentTime() + Lead;
	FString Caption;
	double Len = 0;
	if (St->CallVariant != S47Dread30::Opening) Len = PlayWrong(M, *St, St->CallVariant, Night, Line.Input, T0, Caption);
	const double Open = Len > 0 ? Len + .8 : 2.2;
	Hiss(A, Line.Input, T0 - (Lead - .15), Open + (Lead - .15), Len > 0 ? (bQuiet ? .045 : .03) : .05, &St->CallSrcs);
	A->Sfx(TEXT("click"), FS47Sound{ .Gain = .3f, .When = float(Open + .4), .DestNode = Line.Input });
	if (Line.Gain.IsValid()) { const TSharedPtr<FS47GainNode> Gone = Line.Gain; A->Ctx->SetTimeout(Open + 3, [Gone] { Gone->Disconnect(); }); }
	St->CallOut = Line.Gain; St->CallEnd = A->Ctx->CurrentTime() + Open + 1; St->bCradle = false;
	if (!PhoneAt(M, St->CallAt) && M->Player) St->CallAt = M->Player->Pos;
	if (Len > 0)
	{
		Sign(M, St->PhoneAt, Len);
		// DREAD-QUIET-20261202: heard on the line, never written out under it, and no heartbeat (nothing here is a threat)
		if (!bQuiet) S47Rumble::Pulse(M, .35f, 1.2f, S47Rumble::Heartbeat);
		if (M->UI && !bQuiet) M->UI->Toast(FString::Printf(TEXT("\"%s\""), *Caption), float(FMath::Clamp(Len + 1, 3., 12.)));
	}
	else if (M->UI && !bQuiet) M->UI->Toast(TEXT("An open line. Nobody. Then the click."), 4);
	UE_LOG(LogTemp, Display, TEXT("S47: dread: the wrong call picked up, variant %d, %.1f s of voice on a line the sheet says was 00:00"), St->CallVariant, Len);
	return true;
}

void S47DreadEcho::Stop(US47Main* M)
{
	using namespace S47DreadEchoLocal;
	FState& St = S();
	if (M && St.Owner.Get() == M)
	{
		if (St.bRinging || St.CallOut.IsValid() || !St.CallSrcs.IsEmpty()) S47Dread30::End(CallBeat, TEXT("stopped"));
		if (St.EchoBusy > 0) S47Dread30::End(EchoBeat, TEXT("stopped"));
		StopRing(M, St, .1f);
		StopVoice(M, St);
		// the microphone given back, unless the field recorder holds it now
		const bool bTapeHolds = M->Freeform && M->Freeform->Tape && M->Freeform->Tape->Recording();
		if (St.bTapMine && !bTapeHolds && IsValid(M->Audio)) M->Audio->Tap = nullptr;
	}
	St = FState();
	FS47DaleVoice::ForgetPlayed(); // a new game hears nothing of the last one's calls
}

// ---------- self test ----------

bool S47DreadEcho::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s dread voices: %s"), b ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= b; };
	// the echo's delays: twelve, all different, each a window of 4 to 8 s after at least half a second of open set
	{
		TSet<int32> Seen; bool bSplit = true;
		for (int32 V = 0; V < EchoVariants; ++V)
		{
			const double D = EchoDelay(V); Seen.Add(int32(D * 100));
			double W = 0, L = 0; EchoSplit(D, W, L);
			bSplit &= W >= EchoMin - 1e-9 && W <= EchoMax + 1e-9 && L >= EchoLead - 1e-9 && FMath::IsNearlyEqual(W + L, D, 1e-6);
		}
		Check(Seen.Num() == EchoVariants && EchoVariants == S47Dread30::DefOf(FName(TEXT("WalkieEcho")))->Variants && bSplit, TEXT("twelve echo delays, never the same twice, each 4-8 s of sound after the set opens (the ledger has twelve)"));
	}
	Check(Keeps(TEXT("stepGravel2"), FString(), false, false, false, -1) && Keeps(TEXT("lic:door_heavy"), TEXT("sfx"), false, false, true, 6)
		&& !Keeps(TEXT("lic:door_heavy"), TEXT("sfx"), false, false, true, 25) && !Keeps(TEXT("engineIdle"), FString(), true, false, false, -1)
		&& !Keeps(TEXT("music1"), TEXT("music"), false, false, false, -1) && !Keeps(TEXT("crackle"), TEXT("radio"), false, false, false, -1)
		&& !Keeps(TEXT("stepGravel2"), FString(), false, true, false, -1) && !Keeps(TEXT("phoneRing"), FString(), false, false, true, 2),
		TEXT("the recorder keeps the player's own sounds (unplaced steps, a door within 10 m), never loops, music, a radio, another graph or the phone"));
	{
		bool bWindow = true, bNever310 = true;
		for (int32 N = 1; N <= 30; ++N) for (int32 Seed = 1; Seed < 40; ++Seed)
		{
			const double H = RingHour(Seed * 101, N, false);
			bWindow &= H >= CallFrom && H < CallUntil;
			bNever310 &= !FMath::IsNearlyEqual(H, PlantHour, 1e-6);
		}
		Check(bWindow && bNever310 && FMath::IsNearlyEqual(RingHour(5, 9, true), 27. + 10. / 60.) && RingHour(5, 9, false) == RingHour(5, 9, false),
			TEXT("the call rings between 01:00 and 04:30 on a minute the seed keeps; the plant at 03:10 and no other"));
		// DREAD-QUIET-20261202: with s47.dread.Quiet the plant rings at 03:10:44, the minute and second of the predecessors' log
		Check(FMath::IsNearlyEqual(RingHour(5, 9, true, true), 27. + 10. / 60. + 44. / 3600., 1e-9) && RingHour(5, 9, false, true) == RingHour(5, 9, false, false) && QuietLead >= .8,
			TEXT("DREAD-QUIET: the plant rings at 03:10:44; picked up, the handset's click and the line's hiss come before the take"));
	}
	{
		const FWrong S = WrongPlay(Slow, 4, .3, 3.6), Mw = WrongPlay(MidWord, 4, .3, 3.6), Tw = WrongPlay(Twice, 4, .3, 3.6), Y = WrongPlay(Yesterday, 4, .3, 3.6);
		Check(FMath::IsNearlyEqual(S.Rate, .82f) && S.From == 0 && Mw.Rate == 1.f && Mw.From > .3 && Mw.From < 3.6 && FMath::IsNearlyEqual(Tw.Second, .4) && Y.Rate == 1.f && Y.From == 0 && Y.Second < 0,
			TEXT("a take played wrong: slowed to .82, from the middle of a word, twice 0.4 s apart, or last night's as it was"));
	}
	{
		const FString Lint = S47Dossier::LintWords({ LogLine(), TEXT("The control room phone is ringing."), TEXT("An open line. Nobody. Then the click."), TEXT("That was me. A while ago.") });
		Check(Lint.IsEmpty() && LogLine().Contains(TEXT("00:00")) && LogLine().StartsWith(TEXT("INCOMING")), Lint.IsEmpty() ? TEXT("the sheet's line (INCOMING - 00:00) and the new words pass LintWords") : TEXT("words: ") + Lint);
	}
	Check(IConsoleManager::Get().FindConsoleVariable(TEXT("s47.dread.WrongCall")) && IConsoleManager::Get().FindConsoleVariable(TEXT("s47.dread.WalkieEcho"))
		&& S47Dread30::BeatOn(FName(TEXT("WrongCall"))) == WrongCallOn() && S47Dread30::BeatOn(FName(TEXT("WalkieEcho"))) == WalkieEchoOn(),
		TEXT("both beats are in the build for the ledger (s47.dread.WrongCall, s47.dread.WalkieEcho; 0 takes each out)"));
	// with the switch at 0 the ledger never offers the beat (as before: no ring, no echo)
	{
		S47Dread30::FLedger L; S47Dread30::FIn In; In.Seed = 7; In.Night = 3; In.Hour = 26;
		In.Available = [](FName B) { return B != FName(TEXT("WrongCall")); };
		int32 V = 0;
		Check(!L.Want(In, FName(TEXT("WrongCall")), V), TEXT("s47.dread.WrongCall 0: the ledger never offers the call"));
	}
	return bOk;
}
