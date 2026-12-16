// web/src/core/Audio.ts (AudioSys) by its own names, in the file's order, on the Web Audio of
// S47WebAudio.h: the same graphs, the same numbers. Positions are three.js metres. Each function
// holds the context's lock while it builds its graph, as one JavaScript task would.
#include "S47Audio.h"

#include "Sound/SoundBase.h"
#include "HAL/IConsoleManager.h"

#include "S47Ambience.h"
#include "S47Cryptid.h"
#include "S47DogReal.h"
#include "S47SignalVoice.h"
#include "S47UiSound.h"

namespace
{
	using FBatch = FS47AudioContext::FBatch;
	constexpr double Pi = 3.14159265358979323846;

	// SOUND-SPACE-20261202 (sound audit slice A): space and silence. Each 1 by default; 0 is the old behaviour.
	TAutoConsoleVariable<int32> CvHushIndoors(TEXT("s47.audio.HushIndoors"), 1,
		TEXT("SOUND-SPACE-20261202: 1 (default) a deep hush of the night (something near, a visit, the tape's hole) also stops the room tone, the hums, the fridge and the tubes: indoors the safety bed goes dead. 0: only the desert outside hushes (as before)."));
	TAutoConsoleVariable<int32> CvPreScareVacuum(TEXT("s47.audio.PreScareVacuum"), 1,
		TEXT("SOUND-SPACE-20261202: 1 (default) US47Audio::Vacuum pulls effects, ambience and music to -30 dB for 1.2-2.5 s and fires the scare into the silence. 0: no vacuum, the hit at once (as before)."));
	TAutoConsoleVariable<int32> CvRearShade(TEXT("s47.audio.RearShade"), 1,
		TEXT("SOUND-SPACE-20261202: 1 (default) placed sounds behind the listener are low-passed toward 2.5 kHz, and the air takes the top off far ones. 0: the plain equal-power panner (as before)."));
	TAutoConsoleVariable<int32> CvRoomVerb(TEXT("s47.audio.RoomVerb"), 1,
		TEXT("SOUND-SPACE-20261202: 1 (default) each SARO room (control room, corridor, tiled toilet, records, office, photo lab) and the farm's barn has its own echo. 0: only the east wing has one (as before)."));
	TAutoConsoleVariable<int32> CvCabSpace(TEXT("s47.audio.CabSpace"), 1,
		TEXT("SOUND-SPACE-20261202: 1 (default) the truck's cab is its own muffled space: sounds placed outside it come through the body, dull; a knock on the roof stays clean. 0: the cab is the photo lab's space (as before)."));
	TAutoConsoleVariable<int32> CvLowBeepBody(TEXT("s47.audio.LowBeepBody"), 1,
		TEXT("SOUND-SPACE-20261202: 1 (default) a sine beep under 80 Hz (the heartbeat) gets its 2nd and 3rd harmonics and a short low thump, so TV and laptop speakers carry it. 0: the bare sine (as before)."));

	/** A bought sound's level against the one it stands in for, at the same call: the files are cut
	 *  to match, but a click that would clip at the old level, or a crackle, is raised here. */
	float LicGain(const FString& Name)
	{
		static const TMap<FString, float> LIC_GAIN = { { TEXT("lic:rack_switch"), 1.6f }, { TEXT("lic:small_switch"), 2.2f }, { TEXT("lic:radio_crackle_long"), 4.2f }, { TEXT("lic:radio_crackle_short"), 3.f } };
		const float* G = LIC_GAIN.Find(Name);
		return G ? *G : 1.f;
	}

	// What the player walks on, and how a step on it sounds: which recordings, how loud, the
	// pitch, and a low-pass to take the edge off. Quieter than before and never the same
	// recording twice running; the desert's dirt and gravel are Kenney's snow steps a little
	// deeper, which crunch like gravel.
	struct FSteps { TArray<FString> Names; float Gain, Rate, Lp; };
	TArray<FString> Five(const TCHAR* Kind) { TArray<FString> N; for (int32 I = 0; I < 5; ++I) N.Add(FString::Printf(TEXT("step%s%d"), Kind, I)); return N; }
	const FSteps& STEPS(const FString& Surface)
	{
		static const TMap<FString, FSteps> M = {
			{ TEXT("tile"), { Five(TEXT("Concrete")), 0.15f, 1.08f, 6000.f } },
			{ TEXT("concrete"), { Five(TEXT("Concrete")), 0.18f, 0.96f, 5000.f } },
			{ TEXT("dirt"), { Five(TEXT("Gravel")), 0.16f, 0.88f, 3800.f } },
			{ TEXT("wood"), { Five(TEXT("Wood")), 0.17f, 1.0f, 5000.f } },
			{ TEXT("carpet"), { Five(TEXT("Carpet")), 0.15f, 0.95f, 2200.f } },
			// EASTWING-SOUND-20261120: the test lab's sheet vinyl over the slab: the concrete takes, softer and duller (no click of grit)
			{ TEXT("vinyl"), { Five(TEXT("Concrete")), 0.12f, 1.02f, 2600.f } },
		};
		const FSteps* S = M.Find(Surface);
		return S ? *S : M[TEXT("concrete")];
	}
	TSharedPtr<FS47AudioNode> Node(const TSharedPtr<FS47AudioNode>& A, const TSharedPtr<FS47AudioNode>& Or) { return A.IsValid() ? A : Or; }
	/** FREE-SFX-20261117: a recorded clip (Raw/night) straight into the node the made sound it stands in for went to: like it, not past
	 *  the tape's microphone (US47Audio::Tap). */
	void PlayRec(FS47AudioContext& C, const TSharedPtr<FS47AudioBuffer>& B, const TSharedPtr<FS47AudioNode>& Dest, double Gain, double Rate, double When, double Lp = 0)
	{
		auto Src = C.CreateBufferSource(); Src->Buffer = B; Src->PlaybackRate.SetValue(Rate);
		auto G = C.CreateGain(); G->Gain.SetValue(Gain);
		if (Lp > 0) { auto F = C.CreateBiquadFilter(); F->SetType(TEXT("lowpass")); F->Frequency.SetValue(Lp); Src->Connect(F); F->Connect(G); }
		else Src->Connect(G);
		G->Connect(Dest); Src->Start(C.CurrentTime() + When);
	}
}

bool US47Audio::HushIndoorsOn() { return CvHushIndoors.GetValueOnGameThread() != 0; }
bool US47Audio::PreScareVacuumOn() { return CvPreScareVacuum.GetValueOnGameThread() != 0; }
bool US47Audio::RearShadeOn() { return CvRearShade.GetValueOnGameThread() != 0; }
bool US47Audio::RoomVerbOn() { return CvRoomVerb.GetValueOnGameThread() != 0; }
bool US47Audio::CabSpaceOn() { return CvCabSpace.GetValueOnGameThread() != 0; }
bool US47Audio::LowBeepBodyOn() { return CvLowBeepBody.GetValueOnGameThread() != 0; }

bool US47Audio::BoughtSfx() const
{
	for (const TPair<FString, TSharedPtr<FS47AudioBuffer>>& B : Buf) if (B.Key.StartsWith(TEXT("lic:"))) return true;
	return false;
}

TSharedPtr<FS47AudioBuffer> US47Audio::CharacterBuffer(const FString& Voice, const FString& Text) const
{
	if (!bCharacterVoices) return nullptr;
	const TMap<FString, FString>* ByText = CharacterKeys.Find(Voice);
	const FString* Key = ByText ? ByText->Find(NormalizeReadingText(Text)) : nullptr;
	return Key ? Buf.FindRef(*Key) : nullptr;
}

void US47Audio::SetVolume(float V) { Volume = V; if (Master.IsValid()) Master->Gain.SetValue(V); }
void US47Audio::SetMusic(float V) { MusicLevel = V; if (Music.IsValid() && !InVacuum()) Music->Gain.SetValue(V); } // (in a vacuum: taken at its end)
void US47Audio::SetRadio(float V) { RadioLevel = V; if (RadioBus.IsValid()) RadioBus->Gain.SetValue(V); }

void US47Audio::Listener(const FVector& P, const FVector& F, const FVector& U)
{
	if (!Ctx.IsValid() || !Ctx->Listener.IsValid()) return;
	Ear = P; // SOUND-SPACE-20261202: where the ears are (the cab's own sounds are the ones near them)
	FBatch Batch(*Ctx);
	FS47AudioListener& L = *Ctx->Listener;
	const double T = Ctx->CurrentTime();
	L.PositionX.SetTargetAtTime(P.X, T, 0.02); L.PositionY.SetTargetAtTime(P.Y, T, 0.02); L.PositionZ.SetTargetAtTime(P.Z, T, 0.02);
	L.ForwardX.SetTargetAtTime(F.X, T, 0.02); L.ForwardY.SetTargetAtTime(F.Y, T, 0.02); L.ForwardZ.SetTargetAtTime(F.Z, T, 0.02);
	L.UpX.SetTargetAtTime(U.X, T, 0.02); L.UpY.SetTargetAtTime(U.Y, T, 0.02); L.UpZ.SetTargetAtTime(U.Z, T, 0.02);
}

TSharedRef<FS47PannerNode> US47Audio::Panner(const FVector& Pos, double Ref, TSharedPtr<FS47AudioNode> Dest)
{
	auto P = Ctx->CreatePanner();
	P->PanningModel = TEXT("equalpower"); P->DistanceModel = ES47DistanceModel::Inverse; P->RefDistance = Ref; P->RolloffFactor = 1.2; P->MaxDistance = 60;
	P->SetPosition(Pos.X, Pos.Y, Pos.Z);
	TSharedPtr<FS47AudioNode> To = Node(Dest, SfxBus);
	// SOUND-MOOD-20261203 (s47.audio.Obstruct): a wall between the ears and it; not the outdoor bus (the building already muffles that)
	if ((ObstructTest >= 0 ? ObstructTest != 0 : ObstructOn()) && To.Get() != static_cast<FS47AudioNode*>(OutdoorBus.Get())) AttachObstruct(P, Pos, To);
	P->Connect(To);
	return P;
}

FS47Play US47Audio::Sfx(const FString& Name, const FS47Sound& O)
{
	TSharedPtr<FS47AudioBuffer> B = Buf.FindRef(Name);
	// DOG-REAL-20261123: dog0 and dog1 are real recordings (s47.audio.DogReal 0: the old synthesised pair)
	if (Name.Len() == 4 && Name.StartsWith(TEXT("dog"))) if (TSharedPtr<FS47AudioBuffer> Real = S47DogReal::For(Buf, Name)) B = Real;
	// FREE-SFX-20261117: metalTap, which no index has (it fell silent), is a recorded tap on metal (Raw/night/metaltap<n>, Freesound 364785, CC0)
	if (!B.IsValid() && Name == TEXT("metalTap")) B = FS47Ambience::NightClip(TEXT("metaltap"));
	// and a night:<prefix> name (Recorded) resolves on its own, also from a tape saved before a load (FS47Tape replays the names it heard);
	// without the file, the sound it stood in for
	if (!B.IsValid() && Name.StartsWith(TEXT("night:")))
	{
		const FString Prefix = Name.RightChop(6);
		B = FS47Ambience::NightClip(Prefix);
		static const TMap<FString, FString> Was = { { TEXT("knock"), TEXT("thudSoft") }, { TEXT("generator"), TEXT("engineIdle") } };
		if (!B.IsValid()) if (const FString* Old = Was.Find(Prefix)) B = Buf.FindRef(*Old);
	}
	if (!Ctx.IsValid() || !B.IsValid()) return {};
	if (Tap) Tap(Name, O);
	FBatch Batch(*Ctx);
	auto Src = Ctx->CreateBufferSource(); Src->Buffer = B; Src->PlaybackRate.SetValue(O.Rate); Src->bLoop = O.bLoop;
	auto G = Ctx->CreateGain(); G->Gain.SetValue(O.Gain * LicGain(Name));
	TSharedPtr<FS47BiquadFilterNode> Filter;
	if (O.Lp > 0.f) { Filter = Ctx->CreateBiquadFilter(); Filter->SetType(TEXT("lowpass")); Filter->Frequency.SetValue(O.Lp); Src->Connect(Filter); Filter->Connect(G); }
	else Src->Connect(G);
	const TSharedPtr<FS47AudioNode> Dest = Node(O.DestNode, BusNamed(O.Dest));
	// INDOOR-QUIET-20261120: an outdoor sound with a place keeps its place, through the outdoor bus
	if (O.At && Dest.IsValid() && !O.DestNode.IsValid() && O.Dest == TEXT("outdoor")) G->Connect(Panner(*O.At, 1.2, Dest));
	// SOUND-SPACE-20261202 (s47.audio.CabSpace): in the cab a sound placed outside it is heard through the body (the outdoor bus at
	// the cab's interior); what is on the truck itself, near the ears (a knock on the roof), stays clean
	// (measured from the cab's middle when the truck is known, so the bonnet and the bed are the truck's own; else from the ears)
	else if (OutdoorBus.IsValid() && CabMuffles(Space, CabSpaceOn(), O.At.IsSet(), !Dest.IsValid(), O.At ? FVector::Dist(*O.At, CabCentre.Get(Ear)) : 0.0)) G->Connect(Panner(*O.At, 1.2, OutdoorBus));
	else G->Connect(Dest.IsValid() ? Dest : O.At ? TSharedPtr<FS47AudioNode>(Panner(*O.At)) : TSharedPtr<FS47AudioNode>(SfxBus));
	Src->Start(Ctx->CurrentTime() + O.When, O.From, O.Dur ? *O.Dur : -1.0);
	if (DynMixOn()) DuckForSfx(B, O); // SOUND-MOOD-20261203: a loud effect takes the ambience down under it
	return { Src, G, Filter };
}

FString US47Audio::Or(const FString& Name, const FString& Old) const
{
	const FString Key = TEXT("lic:") + Name;
	return Buf.Contains(Key) ? Key : Old;
}

TSharedPtr<FS47AudioBuffer> US47Audio::Lic(const FString& Name) const { return Buf.FindRef(TEXT("lic:") + Name); }

FString US47Audio::Recorded(const FString& Prefix, const FString& Old)
{
	const TSharedPtr<FS47AudioBuffer> B = FS47Ambience::NightClip(Prefix);
	if (!B.IsValid()) return Old;
	const FString Key = TEXT("night:") + Prefix;
	Buf.Add(Key, B);
	return Key;
}

FS47Play US47Audio::LoopSfx(const FString& Key, const FString& Name, const FS47Sound& O)
{
	Stop(Key);
	FS47Sound L = O;
	L.bLoop = true;
	const FS47Play H = Sfx(Name, L);
	if (H) Loops.Add(Key, H);
	return H;
}

// ---------- Synth ----------

TSharedRef<FS47BufferSourceNode> US47Audio::NoiseSrc(bool bBrown, bool bLoop)
{
	auto S = Ctx->CreateBufferSource(); S->Buffer = bBrown ? Brown : Noise; S->bLoop = bLoop;
	return S;
}

TOptional<FS47StaticSrc> US47Audio::StaticSrc()
{
	// Unreal playtest: continuous receiver hiss, not the licensed crackle recording
	// whose dense transients sounded like frying. Each receiver retains its own
	// band-pass/tuning envelope, so station strength still controls signal/noise.
	if (!Ctx.IsValid() || !Noise.IsValid()) return {};
	FBatch Batch(*Ctx);
	auto Src = Ctx->CreateBufferSource(); Src->Buffer = Noise; Src->bLoop = true;
	Src->Start(0, FMath::FRand() * Noise->Duration());
	return FS47StaticSrc{ Src, Src };
}

FS47Pressure US47Audio::Pressure()
{
	// The deep pressure of the time away (story/abduction.ts) and of THE EVENT (story/Chapter6.ts),
	// the same in both so it is known again: a bought low bed, looping, not placed, at gain 0 for
	// the caller to raise. Unset without the file (then the synth tone is all there is). stop(fade):
	// 0 cuts it at once (before the sound is suspended, so it is not there on waking).
	const TSharedPtr<FS47AudioBuffer> B = Lic(TEXT("pressure"));
	if (!Ctx.IsValid() || !B.IsValid()) return {};
	FBatch Batch(*Ctx);
	auto Src = Ctx->CreateBufferSource(); Src->Buffer = B; Src->bLoop = true;
	auto Gain = Ctx->CreateGain(); Gain->Gain.SetValue(0); Src->Connect(Gain); Gain->Connect(SfxBus); Src->Start();
	FS47Pressure P;
	P.Gain = Gain;
	const TSharedRef<FS47AudioContext> C = Ctx.ToSharedRef();
	TSharedPtr<FS47BufferSourceNode> S = Src;
	TSharedPtr<FS47GainNode> G = Gain;
	P.StopFn = [C, S, G](float Fade)
	{
		FBatch Inner(*C);
		const double T = C->CurrentTime();
		if (Fade <= 0) { S->Stop(); G->Disconnect(); return; }
		G->Gain.CancelScheduledValues(T); G->Gain.SetTargetAtTime(0, T, Fade); S->Stop(T + Fade * 6);
	};
	return P;
}

void US47Audio::StartRoomTone()
{
	if (!Ctx.IsValid() || RoomTone.IsValid()) return;
	FBatch Batch(*Ctx);
	auto G = Ctx->CreateGain(); G->Gain.SetValue(0.0);
	ToneHold = Ctx->CreateGain(); G->Connect(ToneHold); ToneHold->Connect(Node(SafeAmb, Amb)); // (SOUND-SPACE-20261202: the safety bed)
	auto N = NoiseSrc(true); auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(420);
	auto Ng = Ctx->CreateGain(); Ng->Gain.SetValue(0.22); N->Connect(Lp); Lp->Connect(Ng); Ng->Connect(G); N->Start();
	auto HumO = Ctx->CreateOscillator(); HumO->Frequency.SetValue(60); auto Hg = Ctx->CreateGain(); Hg->Gain.SetValue(0.035); HumO->Connect(Hg); Hg->Connect(G); HumO->Start();
	auto Hum2 = Ctx->CreateOscillator(); Hum2->Frequency.SetValue(120); auto Hg2 = Ctx->CreateGain(); Hg2->Gain.SetValue(0.02); Hum2->Connect(Hg2); Hg2->Connect(G); Hum2->Start();
	G->Gain.SetTargetAtTime(0.5, Ctx->CurrentTime(), 1.5);
	RoomTone = G;
}

void US47Audio::HoldRoomTone(float Level, float Tau)
{
	// The room's hum held down (0) or let back (1), over where setSpace() keeps it (story/roofSteps.ts:
	// it drops out while something stands on the records room roof). tau: how fast.
	if (!Ctx.IsValid() || !ToneHold.IsValid()) return;
	FBatch Batch(*Ctx);
	// (from where it is now: a cancelled glide would otherwise jump back to where it began, a click)
	const double T = Ctx->CurrentTime();
	FS47AudioParam& G = ToneHold->Gain;
	G.CancelAndHoldAtTime(T);
	G.SetTargetAtTime(Level, T, Tau);
}

float US47Audio::RoomToneHeld() const { return ToneHold.IsValid() ? float(ToneHold->Gain.Value()) : 1.f; }

// Receiver tone: a sine whose loudness follows lock quality, plus band noise.
void US47Audio::StartCarrier()
{
	if (!Ctx.IsValid() || Carrier.Osc.IsValid()) return;
	FBatch Batch(*Ctx);
	auto Osc = Ctx->CreateOscillator(); Osc->SetType(TEXT("sine")); Osc->Frequency.SetValue(760);
	auto Gain = Ctx->CreateGain(); Gain->Gain.SetValue(0);
	Osc->Connect(Gain); Gain->Connect(SfxBus); Osc->Start();
	auto N = NoiseSrc(false); auto Bp = Ctx->CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Frequency.SetValue(1800); Bp->Q.SetValue(0.6);
	auto Stat = Ctx->CreateGain(); Stat->Gain.SetValue(0); N->Connect(Bp); Bp->Connect(Stat); Stat->Connect(SfxBus); N->Start();
	Carrier = { Osc, Gain, Stat, Bp };
}

/** The anomaly near 1420.405 as the receiver hears it: clarity 0 (static) to 1 (locked). */
void US47Audio::SignalFrame(float Clarity, float Level, double T)
{
	if (!Ctx.IsValid() || !Noise.IsValid()) return;
	FBatch Batch(*Ctx);
	if (!Signal.IsValid())
	{
		if (Clarity <= 0 || Level <= 0) return;
		Signal = MakeShared<FS47SignalVoice>(Ctx.ToSharedRef(), SfxBus, Noise, 1,
			SoundSource(TEXT("contact")), SoundSource(TEXT("space_nebula")));
	}
	Signal->Frame(Clarity, Level, T);
}

void US47Audio::SignalOff()
{
	StopSoundMix(TEXT("array_receiver"));
	if (Signal.IsValid()) Signal->Stop();
	Signal.Reset();
}

/** A point in the world that sounds can be sent to (core/walkie.ts). */
TSharedPtr<FS47AudioNode> US47Audio::Spatial(const FVector& At, float Ref, TSharedPtr<FS47AudioNode> Dest)
{
	if (!Ctx.IsValid()) return nullptr;
	FBatch Batch(*Ctx);
	return Panner(At, Ref, Node(Dest, AirSfx)); // (SOUND-MOOD-20261203: a placed bed, through the dead air's gate)
}

// ---------- the radio on the filing cabinets ----------
// AM at night: a station a long way off that fades in and out of the static (skywave).
// The tune is made here, a slow three-chord waltz on a tinny little speaker; no
// recording, so no licence. amRadioJam() drops it into the hiss while the line is dead.
void US47Audio::AmRadioThree(TOptional<FVector> At)
{
	if (!Ctx.IsValid()) return;
	if (!At)
	{
		if (!Am.Out.IsValid()) return;
		FBatch Batch(*Ctx);
		const FAm R = Am;
		Am = FAm();
		R.Out->Gain.SetTargetAtTime(0, Ctx->CurrentTime(), 0.08);
		Ctx->SetTimeout(0.9, [R] { R.Stop(); });
		return;
	}
	if (Am.Out.IsValid()) return;
	Am.At=At.GetValue();
	// (the tune is written before the lock is taken, so the speaker does not wait for it)
	const float Sr = Ctx->SampleRate;
	const double Secs = 19.2;
	const TSharedRef<FS47AudioBuffer> Tune = Ctx->CreateBuffer(1, int32(FMath::FloorToDouble(Sr * Secs)), Sr);
	float* D = Tune->GetChannelData(0);
	const int32 Len = Tune->Length();
	// G, C, D, G in 3/4 at 100 bpm: bass on one, chord on two and three, a little melody over it
	auto Hz = [](double N) { return 440 * FMath::Pow(2.0, (N - 69) / 12); };
	struct FBar { int32 Bass; int32 Chord[3]; int32 Mel[3]; };
	const FBar Bars[4] = { { 43, { 59, 62, 67 }, { 71, 74, 71 } }, { 48, { 60, 64, 67 }, { 72, 71, 69 } }, { 50, { 62, 66, 69 }, { 69, 66, 62 } }, { 43, { 59, 62, 67 }, { 67, 0, 0 } } };
	const double Beat = 0.6;
	auto Tone = [D, Len, Sr](double F, double T0, double Dur, double Amp, double Harm)
	{
		const int32 I0 = int32(FMath::FloorToDouble(T0 * Sr)), N = int32(FMath::FloorToDouble(Dur * Sr));
		for (int32 I = 0; I < N && I0 + I < Len; ++I)
		{
			const double T = I / double(Sr), Env = FMath::Min(1.0, T / 0.01) * FMath::Exp(-T * 3.2);
			const double Ph = 2 * Pi * F * T;
			D[I0 + I] += float(Amp * Env * (FMath::Sin(Ph) + Harm * FMath::Sin(2 * Ph) + Harm * 0.5 * FMath::Sin(3 * Ph)));
		}
	};
	for (int32 Rep = 0; Rep < 2; ++Rep)
	{
		for (int32 Bi = 0; Bi < 4; ++Bi)
		{
			const FBar& Bar = Bars[Bi];
			const double T0 = (Rep * 4 + Bi) * 3 * Beat;
			Tone(Hz(Bar.Bass), T0, Beat * 1.2, 0.22, 0.4);
			for (const int32 K : { 1, 2 }) for (const int32 N : Bar.Chord) Tone(Hz(N), T0 + K * Beat, Beat * 0.8, 0.06, 0.6);
			for (int32 K = 0; K < 3; ++K) if (Bar.Mel[K]) Tone(Hz(Bar.Mel[K] + (Rep ? 0 : 0)), T0 + K * Beat, Beat * 1.4, 0.1, 0.3);
		}
	}
	FBatch Batch(*Ctx);
	auto Out = Ctx->CreateGain(); Out->Gain.SetValue(0);
	auto Bp = Ctx->CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Frequency.SetValue(1300); Bp->Q.SetValue(0.7);
	Out->Connect(Bp); Bp->Connect(Panner(*At, 0.8, RadioBus));
	auto Src = Ctx->CreateBufferSource(); Src->Buffer = Tune; Src->bLoop = true;
	auto MusicG = Ctx->CreateGain(); MusicG->Gain.SetValue(0.8);
	auto Fade = Ctx->CreateGain(); Fade->Gain.SetValue(0.6);
	auto Lfo = Ctx->CreateOscillator(); Lfo->Frequency.SetValue(0.07);
	auto Lg = Ctx->CreateGain(); Lg->Gain.SetValue(0.4); Lfo->Connect(Lg); Lg->Connect(Fade->Gain);
	Src->Connect(MusicG); MusicG->Connect(Fade); Fade->Connect(Out);
	const FS47StaticSrc N = StaticSrc().Get(FS47StaticSrc()); auto Hiss = Ctx->CreateGain(); Hiss->Gain.SetValue(0.18); N.Out->Connect(Hiss); Hiss->Connect(Out);
	Src->Start(); Lfo->Start();
	Out->Gain.SetTargetAtTime(0.11, Ctx->CurrentTime(), 0.3);
	TSharedPtr<FS47ScheduledSourceNode> S1 = Src, S2 = Lfo, S3 = N.Src;
	TSharedPtr<FS47GainNode> O = Out;
	Am.Out = Out; Am.MusicGain = MusicG; Am.Hiss = Hiss;
	Am.Stop = [S1, S2, S3, O] { for (const TSharedPtr<FS47ScheduledSourceNode>& X : { S1, S2, S3 }) if (X.IsValid()) X->Stop(); O->Disconnect(); };
}

void US47Audio::AmRadioJam(bool bOn)
{
	if (!Ctx.IsValid() || !Am.Out.IsValid()) return;
	FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime();
	Am.MusicGain->Gain.SetTargetAtTime(bOn ? 0 : 0.8, T, bOn ? 0.4 : 1.2);
	Am.Hiss->Gain.SetTargetAtTime(bOn ? 0.5 : 0.18, T, 0.4);
}

void US47Audio::SetCarrier(float Level, float PitchOffset, float StaticLevel)
{
	if (!Carrier.Osc.IsValid() || !Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime();
	Carrier.Gain->Gain.SetTargetAtTime(Level, T, 0.015);
	Carrier.Osc->Frequency.SetTargetAtTime(760 * (1 + PitchOffset), T, 0.05);
	Carrier.Stat->Gain.SetTargetAtTime(StaticLevel, T, 0.08);
}

void US47Audio::Beep(float Freq, float Dur, float Gain, float When, const FString& Type, TSharedPtr<FS47AudioNode> Dest)
{
	if (!Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime() + When;
	auto O = Ctx->CreateOscillator(); O->SetType(Type); O->Frequency.SetValue(Freq);
	auto G = Ctx->CreateGain(); G->Gain.SetValueAtTime(0, T); G->Gain.LinearRampToValueAtTime(Gain, T + 0.005); G->Gain.SetValueAtTime(Gain, T + Dur); G->Gain.LinearRampToValueAtTime(0, T + Dur + 0.02);
	auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(3000);
	O->Connect(Lp); Lp->Connect(G); G->Connect(Node(Dest, SfxBus)); O->Start(T); O->Stop(T + Dur + 0.05); // FIRSTHOUR-20261122: Dest, else the effects bus
	if (!BeepBody(Freq, Type, BeepBodyTest >= 0 ? BeepBodyTest > 0 : LowBeepBodyOn())) return;
	// SOUND-SPACE-20261202 (s47.audio.LowBeepBody): a heartbeat at 46 Hz is below what a TV or a laptop can play. Its 2nd and 3rd
	// harmonics under the same envelope (the ear hears the missing fundamental from them) and a short low-passed thump of noise
	// at its start (the chest's knock), so it is heard on any speaker and still felt on a big one.
	for (const TPair<double, double>& H : { TPair<double, double>(2.0, 0.55), TPair<double, double>(3.0, 0.32) })
	{
		auto Ho = Ctx->CreateOscillator(); Ho->Frequency.SetValue(Freq * H.Key);
		auto Hg = Ctx->CreateGain(); Hg->Gain.SetValue(H.Value);
		Ho->Connect(Hg); Hg->Connect(Lp); Ho->Start(T); Ho->Stop(T + Dur + 0.05);
	}
	auto N = NoiseSrc(true, false); auto Nl = Ctx->CreateBiquadFilter(); Nl->SetType(TEXT("lowpass")); Nl->Frequency.SetValue(320);
	auto Ng = Ctx->CreateGain(); Ng->Gain.SetValueAtTime(0, T); Ng->Gain.LinearRampToValueAtTime(Gain * 1.4, T + 0.004); Ng->Gain.ExponentialRampToValueAtTime(FMath::Max(1e-4f, Gain * 0.002f), T + FMath::Min(0.11, Dur + 0.04));
	N->Connect(Nl); Nl->Connect(Ng); Ng->Connect(Node(Dest, SfxBus)); N->Start(T, FMath::FRand() * 2.0); N->Stop(T + Dur + 0.12);
}

bool US47Audio::BeepBody(float Freq, const FString& Type, bool bOn)
{
	return bOn && FMath::IsFinite(Freq) && Freq > 0.f && Freq < 80.f && (Type.IsEmpty() || Type == TEXT("sine"));
}

void US47Audio::Boom(float Strength, TSharedPtr<FS47AudioNode> Dest, float When)
{
	if (!Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime() + When;
	const TSharedPtr<FS47AudioNode> Out = Node(Dest, SfxBus);
	if (DynMixOn() && !Dest.IsValid()) DuckAmb(DuckDbFor(0.5 * FMath::Clamp(Strength, 0.f, 2.f)), 1.6 + When); // SOUND-MOOD-20261203
	auto O = Ctx->CreateOscillator(); O->SetType(TEXT("sine"));
	O->Frequency.SetValueAtTime(70, T); O->Frequency.ExponentialRampToValueAtTime(24, T + 1.6);
	auto G = Ctx->CreateGain(); G->Gain.SetValueAtTime(0, T); G->Gain.LinearRampToValueAtTime(0.9 * Strength, T + 0.02); G->Gain.ExponentialRampToValueAtTime(0.001, T + 2.6);
	O->Connect(G); G->Connect(Out); O->Start(T); O->Stop(T + 2.8);
	auto N = NoiseSrc(true, false); auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValueAtTime(900, T); Lp->Frequency.ExponentialRampToValueAtTime(80, T + 2.2);
	auto Ng = Ctx->CreateGain(); Ng->Gain.SetValueAtTime(0, T); Ng->Gain.LinearRampToValueAtTime(1.4 * Strength, T + 0.015); Ng->Gain.ExponentialRampToValueAtTime(0.001, T + 2.8);
	N->Connect(Lp); Lp->Connect(Ng); Ng->Connect(Out); N->Start(T); N->Stop(T + 3);
}

// Thunder far away over the mesa: no crack, only rolls that come in slowly, darker and
// later the further off it is, after the far-thunder layers in Tom's Loincloth-Legends
// (thunderSyn with `far`), with a low sine swell under them.
/** Thunder that is rolling now falls silent at once (0) or is let back (1): story/morningHolds.ts. */
void US47Audio::HoldThunder(float Level)
{
	if (!Ctx.IsValid() || !ThunderBus.IsValid()) return;
	FBatch Batch(*Ctx);
	FS47AudioParam& G = ThunderBus->Gain;
	const double T = Ctx->CurrentTime();
	G.CancelScheduledValues(T); G.SetValueAtTime(G.Value(), T); G.SetTargetAtTime(Level, T, Level ? 0.3 : 0.02);
}

void US47Audio::Thunder(float Strength)
{
	if (!Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime();
	if (!ThunderBus.IsValid()) { ThunderBus = Ctx->CreateGain(); ThunderBus->Connect(ThunderIndoor.IsValid() ? ThunderIndoor : Amb); } // INDOOR-QUIET-20261120: faint indoors
	const TSharedPtr<FS47GainNode> Bus = ThunderBus;
	// FREE-SFX-20261117: distant rolling thunder, recorded (Freesound 572443, CC0: Raw/night/thunder<n>), no louder than the made rolls
	ThunderEnds.RemoveAll([T](double End) { return End <= T; });
	if (const TSharedPtr<FS47AudioBuffer> Rec = FS47Ambience::NightClip(TEXT("thunder")))
	{
		 if (ThunderEnds.Num() >= 2) return; // at most two rolls at once: a third while two still sound is let go
		ThunderEnds.Add(T + Rec->Duration() / 0.94); PlayRec(*Ctx, Rec, Bus, 0.44 * Strength, 0.94 + 0.1 * FMath::FRand(), 0); return; }
	auto Roll = [this, T, &Bus](double At, double Dur, double F0, double F1, double V)
	{
		auto N = NoiseSrc(true, false); auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass"));
		Lp->Frequency.SetValueAtTime(F0, T + At); Lp->Frequency.ExponentialRampToValueAtTime(F1, T + At + Dur);
		auto G = Ctx->CreateGain(); G->Gain.SetValueAtTime(0, T + At); G->Gain.LinearRampToValueAtTime(V, T + At + Dur * 0.28); G->Gain.ExponentialRampToValueAtTime(0.001, T + At + Dur);
		N->Connect(Lp); Lp->Connect(G); G->Connect(Bus); N->Start(T + At); N->Stop(T + At + Dur + 0.1);
	};
	const double S = Strength;
	Roll(0, 3.4, 360, 55, 0.5 * S);
	Roll(0.8 + FMath::FRand() * 0.7, 2.6, 280, 45, 0.38 * S);
	if (FMath::FRand() < 0.7) Roll(2.1 + FMath::FRand() * 1.2, 3.2, 220, 38, 0.3 * S);
	auto O = Ctx->CreateOscillator(); O->Frequency.SetValueAtTime(44, T + 0.3); O->Frequency.ExponentialRampToValueAtTime(30, T + 2.8);
	auto Og = Ctx->CreateGain(); Og->Gain.SetValueAtTime(0, T + 0.3); Og->Gain.LinearRampToValueAtTime(0.28 * S, T + 1.0); Og->Gain.ExponentialRampToValueAtTime(0.001, T + 3.0);
	O->Connect(Og); Og->Connect(Bus); O->Start(T + 0.3); O->Stop(T + 3.1);
}

void US47Audio::Gasp(TSharedPtr<FS47AudioNode> Dest, float When)
{
	if (!Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime() + When;
	auto N = NoiseSrc(false, false); auto Bp = Ctx->CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Q.SetValue(1.8);
	Bp->Frequency.SetValueAtTime(900, T); Bp->Frequency.LinearRampToValueAtTime(1600, T + 0.35);
	auto G = Ctx->CreateGain(); G->Gain.SetValueAtTime(0, T); G->Gain.LinearRampToValueAtTime(0.5, T + 0.06); G->Gain.ExponentialRampToValueAtTime(0.001, T + 0.45);
	N->Connect(Bp); Bp->Connect(G); G->Connect(Node(Dest, SfxBus)); N->Start(T); N->Stop(T + 0.5);
}

void US47Audio::PourThree(TOptional<FVector> At)
{
	if (!Ctx.IsValid()) return;
	// a recorded pour, the fill rising, when the bought one is there
	if (Lic(TEXT("pour")).IsValid()) { FS47Sound O; O.Gain = 0.33f; O.At = At; Sfx(TEXT("lic:pour"), O); return; }
	FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime();
	auto N = NoiseSrc(false, false); auto Bp = Ctx->CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Q.SetValue(3);
	Bp->Frequency.SetValueAtTime(500, T); Bp->Frequency.LinearRampToValueAtTime(1300, T + 1.6);
	auto G = Ctx->CreateGain(); G->Gain.SetValueAtTime(0, T); G->Gain.LinearRampToValueAtTime(0.25, T + 0.1); G->Gain.SetValueAtTime(0.25, T + 1.4); G->Gain.LinearRampToValueAtTime(0, T + 1.7);
	N->Connect(Bp); Bp->Connect(G); G->Connect(At ? TSharedPtr<FS47AudioNode>(Panner(*At, 1)) : TSharedPtr<FS47AudioNode>(SfxBus)); N->Start(T); N->Stop(T + 1.8);
}

// A television with no station: hiss from the set's little speaker, where it stands.
void US47Audio::TvHiss(TOptional<FVector> At)
{
	if (!Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	const double Now = Ctx->CurrentTime();
	if (Tv.Src.IsValid()) { const FTv Old = Tv; Tv = FTv(); Old.Gain->Gain.SetTargetAtTime(0, Now, 0.05); Old.Src->Stop(Now + 0.3); }
	if (!At) return;
	auto N = NoiseSrc(false, true);
	// FIX10-7: the bought static bed when it is staged, lifted to the noise's own level through these filters (S47UiSound)
	const TSharedPtr<FS47AudioBuffer> Bed = S47UiSound::TvBed();
	if (Bed) N->Buffer = Bed;
	auto Bp = Ctx->CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Frequency.SetValue(2600); Bp->Q.SetValue(0.5);
	auto Hp = Ctx->CreateBiquadFilter(); Hp->SetType(TEXT("highpass")); Hp->Frequency.SetValue(450);
	auto G = Ctx->CreateGain(); G->Gain.SetValue(0);
	G->Gain.SetTargetAtTime(0.09 * (Bed ? S47UiSound::TvBedLift(S47UiSound::EChain::Office) : 1.0), Now, 0.15);
	N->Connect(Hp); Hp->Connect(Bp); Bp->Connect(G); G->Connect(Panner(*At, 0.9));
	N->Start();
	Tv = { N, G };
}

// The handset sound: band-limited like a 1980s phone line. (The voices go through it too: they
// are decoded into the context, so the line is the same two biquads as the browser's, not an
// audio component's own one-pole filters.)
FS47PhoneLine US47Audio::PhoneLine()
{
	FBatch Batch(*Ctx);
	auto Hp = Ctx->CreateBiquadFilter(); Hp->SetType(TEXT("highpass")); Hp->Frequency.SetValue(320);
	auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(3200);
	auto G = Ctx->CreateGain(); G->Gain.SetValue(1.0);
	Hp->Connect(Lp); Lp->Connect(G); G->Connect(SfxBus);
	FS47PhoneLine L;
	L.Input = Hp; L.Gain = G; L.Nodes = { Hp, Lp, G };
	return L;
}

double US47Audio::FutureCall()
{
	if (!Ctx.IsValid()) return 4.3;
	FBatch Batch(*Ctx);
	const FS47PhoneLine Line = PhoneLine();
	const double T = Ctx->CurrentTime();
	auto N = NoiseSrc(false); auto Sg = Ctx->CreateGain(); Sg->Gain.SetValue(0.05); N->Connect(Sg); Sg->Connect(Line.Input); N->Start(T); N->Stop(T + 4.3);
	auto H = NoiseSrc(true); auto Hg = Ctx->CreateGain(); Hg->Gain.SetValue(0.5); H->Connect(Hg); Hg->Connect(Line.Input); H->Start(T); H->Stop(T + 4.3);
	FS47Sound Printer; Printer.Gain = 0.15f; Printer.When = 0.4f; Printer.DestNode = Line.Input; Sfx(TEXT("printer"), Printer);
	Boom(0.8f, Line.Input, 2.0f);
	Gasp(Line.Input, 2.25f);
	FS47Sound Ceramic; Ceramic.Gain = 0.9f; Ceramic.When = 2.55f; Ceramic.DestNode = Line.Input; Sfx(TEXT("ceramic"), Ceramic);
	FS47Sound Click; Click.Gain = 0.8f; Click.When = 4.3f; Sfx(TEXT("click"), Click);
	return 4.3;
}

// PT-DISHMOTOR-20261117: one made motor, many who want it (Freeform's equipment, the big night, the first day, the work, Story, the
// array's return): each asks its own level, the voice plays the loudest asked, and it stops only when nobody wants it.
double US47Audio::MotorWanted(const TMap<FString, double>& Want)
{
	double L = 0;
	for (const TPair<FString, double>& W : Want) L = FMath::Max(L, W.Value);
	return L;
}

bool US47Audio::MotorStepWorth(double From, double To) { return From < 0 || FMath::Abs(To - From) > MotorStep; }

void US47Audio::StartMotors(const TCHAR* Who, double Level)
{
	if (!Who) return;
	MotorWant.Add(Who, FMath::IsFinite(Level) ? FMath::Clamp(Level, 0.0, 1.0) : 0.0);
	ApplyMotors();
}

void US47Audio::MotorLevel(const TCHAR* Who, double Level)
{
	if (!Who || !MotorWant.Contains(Who) || !FMath::IsFinite(Level)) return;
	MotorWant[Who] = FMath::Clamp(Level, 0.0, 1.0);
	ApplyMotors();
}

void US47Audio::StopMotors(const TCHAR* Who)
{
	if (Who) MotorWant.Remove(Who); else MotorWant.Reset(); // unset: a reset, everyone's
	ApplyMotors();
}

void US47Audio::ApplyMotors()
{
	if (!Ctx.IsValid()) return;
	if (MotorWant.IsEmpty())
	{
		if (!Motor.Osc.IsValid()) return;
		FBatch Batch(*Ctx);
		const double T = Ctx->CurrentTime();
		Motor.Gain->Gain.SetTargetAtTime(0, T, 0.6);
		Motor.Osc->Frequency.SetTargetAtTime(30, T, 0.8);
		Motor.Osc->Stop(T + 4);
		Motor = FMotor(); MotorNow = -1;
		return;
	}
	const double L = MotorWanted(MotorWant);
	FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime();
	if (!Motor.Osc.IsValid())
	{
		auto Osc = Ctx->CreateOscillator(); Osc->SetType(TEXT("sawtooth")); Osc->Frequency.SetValue(46);
		auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(240);
		auto Gain = Ctx->CreateGain(); Gain->Gain.SetValue(0);
		Osc->Connect(Lp); Lp->Connect(Gain); Gain->Connect(Amb); Osc->Start();
		Gain->Gain.SetTargetAtTime(0.16 * L, T, 0.8);
		Osc->Frequency.SetTargetAtTime(58, T, 2);
		Motor = { Gain, Osc }; MotorNow = L;
		return;
	}
	if (!MotorStepWorth(MotorNow, L)) return; // only a change worth hearing is scheduled
	Motor.Gain->Gain.SetTargetAtTime(0.16 * L, T, 0.25);
	MotorNow = L;
}

// An ordinary phone call on the handset: line hiss for `secs`, a click at each end.
void US47Audio::CallLine(float Secs)
{
	if (!Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	const FS47PhoneLine Line = PhoneLine();
	const double T = Ctx->CurrentTime();
	auto N = NoiseSrc(false); auto G = Ctx->CreateGain(); G->Gain.SetValue(0.035);
	N->Connect(G); G->Connect(Line.Input); N->Start(T); N->Stop(T + Secs);
	FS47Sound A; A.Gain = 0.6f; Sfx(TEXT("click"), A);
	FS47Sound B; B.Gain = 0.5f; B.When = Secs; Sfx(TEXT("click"), B);
}

/** One prerecorded handset session. Captions and story events use the returned
 *  game-time timeline; every sound itself uses the pausable AudioContext clock. */
TOptional<FS47CallTimeline> US47Audio::PhoneCall(const TArray<FS47PhoneCue>& Lines, float Lead, float Gap)
{
	StopPhoneCalls();
	if (!bCharacterVoices || !Ctx.IsValid() || Ctx->State() == TEXT("closed") || !Noise.IsValid() || !Lines.Num()
		|| !Lines.ContainsByPredicate([](const FS47PhoneCue& L) { return !L.bAside; })) return {};
	FBatch Batch(*Ctx);
	TArray<TSharedPtr<FS47AudioBuffer>> Buffers;
	for (const FS47PhoneCue& L : Lines) Buffers.Add(LineBuffer(L.By, L.Text));
	// Validate the entire call before making any sound. Missing recordings fall
	// back to the existing caption/line flow, never a half-spoken conversation.
	for (int32 I = 0; I < Lines.Num(); ++I)
		if (!Lines[I].bAside && (!Buffers[I].IsValid() || !FMath::IsFinite(Buffers[I]->Duration()) || Buffers[I]->Duration() <= 0)) return {};
	auto Seconds = [](TOptional<double> Value, double Fallback) { return Value && FMath::IsFinite(*Value) ? FMath::Max(0.0, *Value) : Fallback; };
	const double LeadS = Seconds(double(Lead), 0.3), GapS = Seconds(double(Gap), 0.45);
	double At = LeadS;
	FS47CallTimeline TL;
	for (int32 I = 0; I < Lines.Num(); ++I)
	{
		const FS47PhoneCue& L = Lines[I];
		const double Duration = L.bAside ? Seconds(L.Pause ? TOptional<double>(*L.Pause) : TOptional<double>(), 1.2) : Buffers[I]->Duration();
		FS47CallCue Cue; Cue.At = float(At); Cue.Duration = float(Duration); Cue.Text = L.Text; Cue.By = L.By; Cue.bAside = L.bAside;
		TL.Cues.Add(Cue);
		At += Duration + (I < Lines.Num() - 1 ? GapS : 0);
	}
	const double Duration = At + 0.2, Started = Ctx->CurrentTime();
	if (OnPhoneCall) OnPhoneCall();
	TSharedPtr<FPhoneSession> Session = MakeShared<FPhoneSession>();
	PhoneSession = Session;
	const FS47PhoneLine Line = PhoneLine();
	// phoneLine's input is the high-pass, followed by low-pass and output gain.
	auto Speech = Ctx->CreateGain(); Speech->Gain.SetValue(0.95); Speech->Connect(Line.Input);
	Session->Nodes.Add(Speech); Session->Nodes.Append(Line.Nodes);
	for (int32 I = 0; I < Lines.Num(); ++I)
	{
		if (Lines[I].bAside) continue;
		auto Source = Ctx->CreateBufferSource(); Source->Buffer = Buffers[I];
		Source->Connect(Speech); Session->Sources.Add(Source); Source->Start(Started + TL.Cues[I].At);
	}
	auto Hiss = NoiseSrc(false); auto Level = Ctx->CreateGain(); Level->Gain.SetValue(0.025);
	Hiss->Connect(Level); Level->Connect(Line.Input);
	Session->Sources.Add(Hiss); Session->Nodes.Add(Level);
	TWeakObjectPtr<US47Audio> Self(this);
	TWeakPtr<FPhoneSession> Weak = Session;
	Hiss->OnEnded = [Self, Weak] { if (Self.IsValid() && Self->PhoneSession.IsValid() && Self->PhoneSession == Weak.Pin()) Self->StopPhoneCalls(); };
	Hiss->Start(Started); Hiss->Stop(Started + Duration);
	const double Clicks[2][2] = { { 0, 0.6 }, { At, 0.5 } };
	for (const auto& C : Clicks)
	{
		FS47Sound O; O.Gain = float(C[1]); O.When = float(C[0]); O.DestNode = Line.Input;
		const FS47Play Click = Sfx(TEXT("click"), O);
		if (Click) { Session->Sources.Add(Click.Src); Session->Nodes.Add(Click.Gain); }
	}
	TL.Duration = float(Duration);
	return TL;
}

/** The recording phoneCall() plays: each speaker's own character voice only. (KINSKI-READ-OUT, Tom
 *  9 November 2026: the old fallback to the Kinski telephone bank is gone. VOICE-OUT-3, the same day: so
 *  are N. Vega's and THE LINE's, the bacall and price clones.) An unrecorded call uses its captions. */
TSharedPtr<FS47AudioBuffer> US47Audio::LineBuffer(const FString& By, const FString& Text) const
{
	// Ward has her own unrecorded cast slot (HorrorStory/pack.json): captions until
	// the agreed final voice session. Never substitute Dale's general telephone bank.
	if (By == TEXT("WARD")) return CharacterBuffer(TEXT("ward"), Text);
	return nullptr;
}

/** A hang-up, replacement, new night, save load or title: future sources stop too. */
void US47Audio::StopPhoneCalls()
{
	const TSharedPtr<FPhoneSession> Session = PhoneSession;
	if (!Session.IsValid()) return;
	PhoneSession.Reset();
	if (!Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	for (const TSharedPtr<FS47ScheduledSourceNode>& Source : Session->Sources)
	{
		Source->OnEnded = nullptr;
		Source->Stop(); // (one that never started: nothing)
		Source->Disconnect();
	}
	for (const TSharedPtr<FS47AudioNode>& N : Session->Nodes) N->Disconnect();
}

// Touch-tone dialling. Returns how long it takes.
float US47Audio::Dial(const FString& Number, float Start, TSharedPtr<FS47AudioNode> Dest, TArray<TSharedPtr<FS47ScheduledSourceNode>>* Made)
{
	if (!Ctx.IsValid()) return Start + 1.5f;
	FBatch Batch(*Ctx);
	static const int32 Rows[] = { 697, 770, 852, 941 }, Cols[] = { 1209, 1336, 1477 };
	const FString Keys = TEXT("123456789*0#");
	const TSharedPtr<FS47AudioNode> Out = Node(Dest, SfxBus);
	double When = Start + 0.25;
	for (const TCHAR Ch : Number)
	{
		int32 K = INDEX_NONE;
		if (!Keys.FindChar(Ch, K)) { When += 0.2; continue; }
		const double T = Ctx->CurrentTime() + When;
		for (const int32 F : { Rows[K / 3], Cols[K % 3] })
		{
			auto O = Ctx->CreateOscillator(); O->Frequency.SetValue(F);
			auto G = Ctx->CreateGain();
			G->Gain.SetValueAtTime(0, T); G->Gain.LinearRampToValueAtTime(0.05, T + 0.01); G->Gain.SetValueAtTime(0.05, T + 0.09); G->Gain.LinearRampToValueAtTime(0, T + 0.1);
			O->Connect(G); G->Connect(Out); O->Start(T); O->Stop(T + 0.12);
			if (Made) Made->Add(O);
		}
		When += 0.16;
	}
	return float(When);
}

// North American ringback in the earpiece: 440 and 480 Hz together, on for 1.6 s.
float US47Audio::Ringback(int32 Times, float Start, TSharedPtr<FS47AudioNode> Dest, TArray<TSharedPtr<FS47ScheduledSourceNode>>* Made)
{
	if (!Ctx.IsValid()) return Start + Times * 3.2f;
	FBatch Batch(*Ctx);
	const TSharedPtr<FS47AudioNode> Out = Node(Dest, SfxBus);
	for (int32 I = 0; I < Times; ++I)
	{
		const double T = Ctx->CurrentTime() + Start + I * 3.2;
		for (const int32 F : { 440, 480 })
		{
			auto O = Ctx->CreateOscillator(); O->Frequency.SetValue(F);
			auto G = Ctx->CreateGain();
			G->Gain.SetValueAtTime(0, T); G->Gain.LinearRampToValueAtTime(0.04, T + 0.03); G->Gain.SetValueAtTime(0.04, T + 1.6); G->Gain.LinearRampToValueAtTime(0, T + 1.65);
			O->Connect(G); G->Connect(Out); O->Start(T); O->Stop(T + 1.7);
			if (Made) Made->Add(O);
		}
	}
	return Start + Times * 3.2f;
}

// Positional electrical hum: the equipment recording shares each cabinet's existing level,
// power envelope and panner. Missing banks keep the original mains/harmonic synthesis.
void US47Audio::Hum(const FString& Key, const FVector& At, float Gain, float Base)
{
	if (!Ctx.IsValid() || Hums.Contains(Key)) return;
	FBatch Batch(*Ctx);
	Gain = FMath::IsFinite(Gain) ? FMath::Clamp(Gain, 0.f, 1.f) : 0;
	HumGain.Add(Key, Gain);
	auto Out = Ctx->CreateGain(); Out->Gain.SetValue(0);
	auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(900);
	Out->Connect(Lp); Lp->Connect(Panner(At, 1.0, SafeSfx)); // (SOUND-SPACE-20261202: the safety bed; unset: the effects bus)
	const FString MixKey = TEXT("equipment:hum:") + Key;
	TArray<FString> Errors;
	if (!FS47Ambience::NoYtHum() && PlaySoundMix(MixKey, TEXT("electrical_hum"), ES47SoundUse::Equipment, Errors, Out)) // NOYT-HUM-20261127: not the YouTube-made bank hum
	{
		SoundMixFrame(MixKey, 0, 0, 1, Ctx->CurrentTime());
	}
	else if (const TSharedPtr<FS47AudioBuffer> Rec = FS47Ambience::NightClip(TEXT("hum")))
	{
		// FREE-SFX-20261117: no bank: a transformer's 60 Hz hum, recorded (Freesound 453445, CC0: Raw/night/hum0), at the made hum's level
		auto Src = Ctx->CreateBufferSource(); Src->Buffer = Rec; Src->bLoop = true;
		auto Rg = Ctx->CreateGain(); Rg->Gain.SetValue(2.6); // peak 1.40, under the made hum's 1.45
		Src->Connect(Rg); Rg->Connect(Out); Src->Start(Ctx->CurrentTime(), FMath::FRand() * Rec->Duration());
		HumRecorded.Add(Key, Src);
	}
	else
	{
		Base = FMath::IsFinite(Base) ? FMath::Clamp(Base, 20.f, 1000.f) : 60.f;
		struct FPart { double Mul, G; const TCHAR* Type; };
		for (const FPart& P : { FPart{ 1, 1, TEXT("sine") }, FPart{ 2, 0.5, TEXT("sine") }, FPart{ 3, 0.12, TEXT("square") } })
		{
			auto O = Ctx->CreateOscillator(); O->SetType(P.Type); O->Frequency.SetValue(Base * P.Mul);
			auto Og = Ctx->CreateGain(); Og->Gain.SetValue(P.G); O->Connect(Og); Og->Connect(Out); O->Start();
			HumSources.FindOrAdd(Key).Add(O);
		}
	}
	Out->Gain.SetTargetAtTime(Gain * HumK, Ctx->CurrentTime(), 1.0);
	Hums.Add(Key, Out);
}

void US47Audio::StopHums()
{
	if (!Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	for (const TPair<FString, TSharedPtr<FS47GainNode>>& H : Hums)
	{
		H.Value->Gain.SetTargetAtTime(0, Ctx->CurrentTime(), 0.3);
		StopSoundMix(TEXT("equipment:hum:") + H.Key, 0.3f);
		const auto Out = H.Value;
		const auto Sources = HumSources.FindRef(H.Key);
		const TSharedPtr<FS47BufferSourceNode> Held = HumRecorded.FindRef(H.Key);
		Ctx->SetTimeout(1.8, [Out, Sources, Held] { for (const auto& O : Sources) { O->Stop(); O->Disconnect(); } if (Held.IsValid()) { Held->Stop(); Held->Disconnect(); } Out->Disconnect(); });
	}
	Hums.Empty(); HumGain.Empty(); HumSources.Empty(); HumRecorded.Empty();
}

void US47Audio::HumGainTo(const FString& Key, float Gain, float Tau)
{
	float* Held = HumGain.Find(Key);
	const TSharedPtr<FS47GainNode> Out = Hums.FindRef(Key);
	if (!Held || !Out.IsValid() || !Ctx.IsValid()) return;
	Gain = FMath::IsFinite(Gain) ? FMath::Clamp(Gain, 0.f, 1.f) : 0;
	if (FMath::Abs(Gain - *Held) < 1e-4f) return;
	*Held = Gain;
	FBatch Batch(*Ctx);
	Out->Gain.SetTargetAtTime(Gain * HumK, Ctx->CurrentTime(), FMath::Clamp(Tau, 0.001f, 5.f));
}

void US47Audio::SetEnclosure(float Shut, float Tau) { if (Night.IsValid()) Night->SetEnclosure(Shut, Tau); }

void US47Audio::SetRoomVerb(float Short, float Long, float Tau)
{
	if (!Ctx.IsValid() || !SfxBus.IsValid() || !Master.IsValid()) return;
	VerbWant[0] = FMath::IsFinite(Short) ? FMath::Clamp(Short, 0.f, 0.8f) : 0.f;
	VerbWant[1] = FMath::IsFinite(Long) ? FMath::Clamp(Long, 0.f, 0.8f) : 0.f;
	ApplyVerb(Tau);
}

void US47Audio::BuildVerb()
{
	// Each tank: four echoes at lengths with no common measure, each fed back through a low-pass (the walls take the top first), the
	// left and right ears given different ones. Short: a concrete room a few metres across, gone in a quarter second. Long: the
	// garage, about a second. FS47Ambience::Echo's loop, four times over.
	struct FTank { double Delay[4]; double Feed, Cut; };
	static const FTank Tanks[2] = { { { 0.0113, 0.0171, 0.0229, 0.0293 }, 0.34, 1600 }, { { 0.0311, 0.0431, 0.0557, 0.0673 }, 0.52, 1100 } };
	for (int32 K = 0; K < 2; ++K)
	{
		VerbSend[K] = Ctx->CreateGain(); VerbSend[K]->Gain.SetValue(0); SfxBus->Connect(VerbSend[K]);
		for (int32 I = 0; I < 4; ++I)
		{
			auto D = Ctx->CreateDelay(0.2); D->DelayTime.SetValue(Tanks[K].Delay[I]);
			auto L = Ctx->CreateBiquadFilter(); L->SetType(TEXT("lowpass")); L->Frequency.SetValue(Tanks[K].Cut);
			auto F = Ctx->CreateGain(); F->Gain.SetValue(Tanks[K].Feed);
			auto P = Ctx->CreateStereoPanner(); P->Pan.SetValue(I % 2 ? 0.7 : -0.7);
			auto G = Ctx->CreateGain(); G->Gain.SetValue(0.26);
			VerbSend[K]->Connect(D); D->Connect(L); L->Connect(F); F->Connect(D); L->Connect(G); G->Connect(P); P->Connect(Master);
			VerbDelay[K][I] = D; VerbLp[K][I] = L; VerbFeed[K][I] = F; VerbWet[K][I] = G;
		}
	}
}

namespace
{
	const double VerbDelays[2][4] = { { 0.0113, 0.0171, 0.0229, 0.0293 }, { 0.0311, 0.0431, 0.0557, 0.0673 } }, VerbCuts[2] = { 1600, 1100 }, VerbFeeds[2] = { 0.34, 0.52 };
}

void US47Audio::VerbShapeWanted(double& Size, double& Bright) const
{
	// the room's size and brightness while its sends are the ones heard; else the tanks as they were built
	const bool bRoomHeard = VerbRoom[0] + VerbRoom[1] > VerbWant[0] + VerbWant[1];
	Size = bRoomHeard ? FMath::Clamp(double(VerbShape.Size), 0.5, 2.5) : 1.0;
	Bright = bRoomHeard ? FMath::Clamp(double(VerbShape.Bright), 0.3, 2.5) : 1.0;
}

void US47Audio::ApplyVerb(float Tau)
{
	// SOUND-SPACE-20261202: the louder of the east wing's sends and the room's
	// CRYPTID-QUIET-20261203 (S47Cryptid::Frame sets it again when it moves): near a cryptid the room's echo goes, the sound dies in the mouth
	const float CryDry = float(1.0 - FMath::Clamp(S47Cryptid::Here(), 0.0, 1.0));
	const float Want[2] = { FMath::Max(VerbWant[0], VerbRoom[0]) * CryDry, FMath::Max(VerbWant[1], VerbRoom[1]) * CryDry };
	if (!VerbSend[0].IsValid() && Want[0] <= 0.f && Want[1] <= 0.f) return; // never built in the open air
	FBatch Batch(*Ctx);
	if (!VerbSend[0].IsValid()) BuildVerb();
	if (bVerbSwapping) return; // (the sends come back when the tanks have their new shape)
	const double T = Ctx->CurrentTime(), TauC = FMath::Clamp(FMath::IsFinite(Tau) ? Tau : 0.25f, 0.01f, 5.f);
	double Size = 1, Bright = 1;
	VerbShapeWanted(Size, Bright);
	if (FMath::Abs(Size - VerbSizeNow) > 1e-3 || FMath::Abs(Bright - VerbBrightNow) > 1e-3)
	{
		// A new shape is never glided inside the loops (a sliding delay in feedback warbles): the sends, the feedback and the wet
		// outputs go to nothing, the loops empty, the tanks take their new lengths at once, and everything comes back.
		bVerbSwapping = true;
		for (int32 K = 0; K < 2; ++K)
		{
			VerbSend[K]->Gain.CancelAndHoldAtTime(T); VerbSend[K]->Gain.SetTargetAtTime(0, T, 0.03); VerbApplied[K] = 0.f;
			for (int32 I = 0; I < 4; ++I)
			{
				if (VerbFeed[K][I].IsValid()) { VerbFeed[K][I]->Gain.CancelAndHoldAtTime(T); VerbFeed[K][I]->Gain.SetTargetAtTime(0, T, 0.03); }
				if (VerbWet[K][I].IsValid()) { VerbWet[K][I]->Gain.CancelAndHoldAtTime(T); VerbWet[K][I]->Gain.SetTargetAtTime(0, T, 0.03); }
			}
		}
		TWeakObjectPtr<US47Audio> Self(this);
		Ctx->SetTimeout(VerbSwapSeconds, [Self] { if (Self.IsValid()) Self->FinishVerbSwap(); });
		return;
	}
	for (int32 K = 0; K < 2; ++K) if (Want[K] != VerbApplied[K]) { VerbApplied[K] = Want[K]; VerbSend[K]->Gain.CancelAndHoldAtTime(T); VerbSend[K]->Gain.SetTargetAtTime(Want[K], T, TauC); }
}

void US47Audio::FinishVerbSwap()
{
	bVerbSwapping = false;
	if (!Ctx.IsValid() || !VerbSend[0].IsValid()) return;
	{
		FBatch Batch(*Ctx);
		const double T = Ctx->CurrentTime();
		double Size = 1, Bright = 1;
		VerbShapeWanted(Size, Bright);
		for (int32 K = 0; K < 2; ++K) for (int32 I = 0; I < 4; ++I)
		{
			if (VerbDelay[K][I].IsValid()) { VerbDelay[K][I]->DelayTime.CancelScheduledValues(T); VerbDelay[K][I]->DelayTime.SetValueAtTime(FMath::Min(0.19, VerbDelays[K][I] * Size), T); }
			if (VerbLp[K][I].IsValid()) { VerbLp[K][I]->Frequency.CancelScheduledValues(T); VerbLp[K][I]->Frequency.SetValueAtTime(FMath::Min(16000.0, VerbCuts[K] * Bright), T); }
			if (VerbFeed[K][I].IsValid()) { VerbFeed[K][I]->Gain.CancelAndHoldAtTime(T); VerbFeed[K][I]->Gain.SetTargetAtTime(VerbFeeds[K], T, 0.02); }
			if (VerbWet[K][I].IsValid()) { VerbWet[K][I]->Gain.CancelAndHoldAtTime(T); VerbWet[K][I]->Gain.SetTargetAtTime(0.26, T, 0.02); }
		}
		VerbSizeNow = Size; VerbBrightNow = Bright;
		VerbApplied[0] = VerbApplied[1] = -1.f; // (the sends again, whatever they were)
	}
	ApplyVerb(0.2f);
}

US47Audio::FRoomVerb US47Audio::RoomVerbFor(const FString& Room)
{
	// Short: the hard early echo off near walls; Long: the room's tail; Size: the tanks' delays (1 as built); Bright: the walls' cut-off
	struct FRow { const TCHAR* Room; FRoomVerb V; };
	static const FRow Rows[] = {
		{ TEXT("toilet"),   { 0.26f, 0.05f, 0.70f, 1.70f } }, // tile on every wall: small, bright and distinct from records
		{ TEXT("corridor"), { 0.14f, 0.09f, 1.35f, 1.10f } }, // long hallway: subtle tail
		{ TEXT("control"),  { 0.06f, 0.02f, 1.00f, 0.90f } }, // a big room full of racks: damped, no metallic ring
		{ TEXT("records"),  { 0.04f, 0.00f, 0.85f, 0.55f } }, // paper and cardboard drink it: nearly dead
		{ TEXT("office"),   { 0.06f, 0.01f, 0.80f, 0.80f } },
		{ TEXT("lab"),      { 0.08f, 0.00f, 0.65f, 0.90f } }, // the photo lab: a cupboard
		{ TEXT("motel"),    { 0.05f, 0.01f, 0.80f, 0.75f } },
		{ TEXT("saro"),     { 0.06f, 0.02f, 1.00f, 0.90f } }, // SARO's other rooms
		{ TEXT("barn"),     { 0.08f, 0.24f, 1.60f, 0.65f } }, // the farm's barn: tall, wooden, dark and long
	};
	for (const FRow& R : Rows) if (Room == R.Room) return R.V;
	return FRoomVerb();
}

void US47Audio::SetRoomVerbFor(const FString& Room, float Tau, bool bNow)
{
	if (!Ctx.IsValid() || !SfxBus.IsValid() || !Master.IsValid()) return;
	const FString Want = RoomVerbOn() ? Room : FString();
	if (Want == VerbRoomName) { VerbPendingRoom = VerbRoomName; return; }
	// a room is taken only once the listener has been in it RoomDwell (a doorway walked along does not flip the echo)
	const double Now = Ctx->CurrentTime();
	if (!bNow)
	{
		if (Want != VerbPendingRoom) { VerbPendingRoom = Want; VerbPendingSince = Now; return; }
		if (Now - VerbPendingSince < RoomDwell) return;
	}
	VerbPendingRoom = Want;
	VerbRoomName = Want;
	const FRoomVerb V = RoomVerbFor(Want);
	VerbRoom[0] = V.Short; VerbRoom[1] = V.Long;
	if (V.Short + V.Long > 0.f) VerbShape = V;
	ApplyVerb(Tau);
}

/** Every hum at k of its level (story/saroDark.ts: they die with the power and come back). */
void US47Audio::HumLevel(float K, float Tau)
{
	HumK = FMath::IsFinite(K) ? FMath::Clamp(K, 0.f, 1.f) : 0;
	if (!Ctx.IsValid()) return;
	Tau = FMath::IsFinite(Tau) ? FMath::Clamp(Tau, 0.001f, 5.f) : 0.08f;
	FBatch Batch(*Ctx);
	for (const TPair<FString, TSharedPtr<FS47GainNode>>& H : Hums)
	{
		const float* G = HumGain.Find(H.Key);
		H.Value->Gain.SetTargetAtTime((G ? *G : 0.05f) * HumK, Ctx->CurrentTime(), Tau);
	}
}

// ---------- SARO without power (story/saroDark.ts) ----------
/** Relay K3 tripping on the rack, as the prologue plays it, heard from where the listener is:
 *  through the wall it is duller and carries further than a click in the room would. */
void US47Audio::RelayClack(const FVector& At, bool bThrough)
{
	if (!Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	const TSharedPtr<FS47AudioNode> Dest = Panner(At, bThrough ? 4 : 1.6);
	FS47Sound A; A.Gain = bThrough ? 0.62f : 1.0f; A.Rate = 0.62f; A.DestNode = Dest; A.Lp = bThrough ? 1500.f : 0.f;
	Sfx(Or(TEXT("rack_switch"), TEXT("switch")), A);
	FS47Sound B; B.Gain = bThrough ? 0.38f : 0.45f; B.Rate = 1.4f; B.DestNode = Dest; B.When = 0.03f; B.Lp = bThrough ? 700.f : 0.f;
	Sfx(TEXT("thudSoft"), B);
}

/** The building's main contactor dropping out (or pulling in): a heavy knock through the floor. */
void US47Audio::Contactor(const FVector& At, float Gain)
{
	if (!Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime();
	const TSharedPtr<FS47AudioNode> Dest = Panner(At, 6);
	// FREE-SFX-20261117: a real contactor pulling in or dropping out (Freesound 807384, CC0: Raw/night/contactor<n>), through the floor's
	// low-pass, no louder than the made knock; else the made one
	if (const TSharedPtr<FS47AudioBuffer> Rec = FS47Ambience::NightClip(TEXT("contactor"))) { PlayRec(*Ctx, Rec, Dest, 0.9 * Gain, 0.9 + 0.12 * FMath::FRand(), 0, 900); return; }
	FS47Sound A; A.Gain = 0.9f * Gain; A.Rate = 0.42f; A.DestNode = Dest; A.Lp = 900.f;
	Sfx(TEXT("thudSoft"), A);
	auto O = Ctx->CreateOscillator(); O->Frequency.SetValueAtTime(58, T); O->Frequency.ExponentialRampToValueAtTime(31, T + 0.5);
	auto G = Ctx->CreateGain(); G->Gain.SetValueAtTime(0, T); G->Gain.LinearRampToValueAtTime(0.32 * Gain, T + 0.012); G->Gain.ExponentialRampToValueAtTime(0.001, T + 0.7);
	O->Connect(G); G->Connect(Dest); O->Start(T); O->Stop(T + 0.75);
}

/** Everything electric running down at once: the transformers' hum sinking away, the fans after. */
void US47Audio::PowerDown(const FVector& At)
{
	if (!Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime();
	const TSharedPtr<FS47AudioNode> Dest = Panner(At, 8);
	auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValueAtTime(700, T); Lp->Frequency.ExponentialRampToValueAtTime(90, T + 2.6);
	auto G = Ctx->CreateGain(); G->Gain.SetValueAtTime(0.09, T); G->Gain.ExponentialRampToValueAtTime(0.001, T + 2.8);
	Lp->Connect(G); G->Connect(Dest);
	struct FPart { double F; const TCHAR* Type; double V; };
	for (const FPart& P : { FPart{ 120, TEXT("sawtooth"), 0.5 }, FPart{ 180, TEXT("sine"), 0.3 }, FPart{ 60, TEXT("sine"), 0.6 } })
	{
		auto O = Ctx->CreateOscillator(); O->SetType(P.Type); O->Frequency.SetValueAtTime(P.F, T); O->Frequency.ExponentialRampToValueAtTime(P.F * 0.28, T + 2.6);
		auto Og = Ctx->CreateGain(); Og->Gain.SetValue(P.V); O->Connect(Og); Og->Connect(Lp); O->Start(T); O->Stop(T + 2.9);
	}
}

/** And back: the hum rising out of nothing, and the ballasts' buzz as the tubes strike. */
void US47Audio::PowerUp(const FVector& At)
{
	if (!Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime();
	const TSharedPtr<FS47AudioNode> Dest = Panner(At, 8);
	auto G = Ctx->CreateGain(); G->Gain.SetValueAtTime(0, T); G->Gain.LinearRampToValueAtTime(0.06, T + 0.5); G->Gain.ExponentialRampToValueAtTime(0.001, T + 1.6);
	G->Connect(Dest);
	struct FPart { double F; const TCHAR* Type; double V; };
	for (const FPart& P : { FPart{ 120, TEXT("sawtooth"), 0.35 }, FPart{ 60, TEXT("sine"), 0.6 } })
	{
		auto O = Ctx->CreateOscillator(); O->SetType(P.Type); O->Frequency.SetValueAtTime(P.F * 0.4, T); O->Frequency.ExponentialRampToValueAtTime(P.F, T + 0.6);
		auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(500);
		auto Og = Ctx->CreateGain(); Og->Gain.SetValue(P.V); O->Connect(Lp); Lp->Connect(Og); Og->Connect(G); O->Start(T); O->Stop(T + 1.7);
	}
}

/** The teleprinter's motor running while it prints (unset: it stops). */
void US47Audio::TelexMotor(TOptional<FVector> At)
{
	if (!Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	if (!At)
	{
		const FTelex M = TelexRun;
		TelexRun = FTelex();
		if (M.G.IsValid()) { M.G->Gain.SetTargetAtTime(0, Ctx->CurrentTime(), 0.15); Ctx->SetTimeout(0.9, [M] { M.Stop(); }); }
		return;
	}
	if (TelexRun.G.IsValid()) return;
	const TSharedPtr<FS47AudioNode> Dest = Panner(*At, 2.4);
	auto G = Ctx->CreateGain(); G->Gain.SetValue(0); G->Connect(Dest);
	// FREE-SFX-20261117: a teletype running (Freesound 675940, CC0: Raw/night/telex0, a loop on its own 0.137 s cycle), at the made motor's
	// level; the strikes TypeBar makes go on over it, in step with the text
	if (const TSharedPtr<FS47AudioBuffer> Rec = FS47Ambience::NightClip(TEXT("telex")))
	{
		auto Src = Ctx->CreateBufferSource(); Src->Buffer = Rec; Src->bLoop = true;
		auto Rg = Ctx->CreateGain(); Rg->Gain.SetValue(0.07 / 0.06); // peak 0.039, as the made motor's
		Src->Connect(Rg); Rg->Connect(G); Src->Start(Ctx->CurrentTime(), FMath::FRand() * Rec->Duration());
		G->Gain.SetTargetAtTime(0.06, Ctx->CurrentTime(), 0.12);
		TSharedPtr<FS47BufferSourceNode> Rs = Src;
		TSharedPtr<FS47GainNode> Gr = G;
		TelexRun.G = G;
		TelexRun.Stop = [Rs, Gr, Dest] { Rs->Stop(); Gr->Disconnect(); Dest->Disconnect(); };
		return;
	}
	auto O = Ctx->CreateOscillator(); O->SetType(TEXT("sawtooth")); O->Frequency.SetValue(50);
	auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(260);
	auto Og = Ctx->CreateGain(); Og->Gain.SetValue(0.5); O->Connect(Lp); Lp->Connect(Og); Og->Connect(G);
	auto N = NoiseSrc(false); auto Bp = Ctx->CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Frequency.SetValue(1300); Bp->Q.SetValue(0.8);
	auto Ng = Ctx->CreateGain(); Ng->Gain.SetValue(0.05); N->Connect(Bp); Bp->Connect(Ng); Ng->Connect(G);
	O->Start(); N->Start();
	G->Gain.SetTargetAtTime(0.06, Ctx->CurrentTime(), 0.12);
	TSharedPtr<FS47OscillatorNode> Os = O;
	TSharedPtr<FS47BufferSourceNode> Ns = N;
	TSharedPtr<FS47GainNode> Gs = G;
	TelexRun.G = G;
	TelexRun.Stop = [Os, Ns, Gs, Dest] { Os->Stop(); Ns->Stop(); Gs->Disconnect(); Dest->Disconnect(); };
}

/** One character struck on the teleprinter's platen (KAPITLER.md: made here, rhythmic strikes and
 *  a motor); `cr` the carriage going back at the end of a line. */
void US47Audio::TypeBar(const FVector& At, bool bCr, float Flat)
{
	if (!Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime();
	// UI-20261112 (Tom, the location cards): Flat over 0 is the same strike with no place, straight to the effects bus at that level
	TSharedPtr<FS47AudioNode> Dest;
	if (Flat > 0.f) { auto Level = Ctx->CreateGain(); Level->Gain.SetValue(Flat); Level->Connect(Node(nullptr, SfxBus)); Dest = Level; }
	else Dest = Panner(At, 2.4);
	auto N = NoiseSrc(false, false); auto Bp = Ctx->CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Frequency.SetValue(bCr ? 900 : 2300 + FMath::FRand() * 500); Bp->Q.SetValue(bCr ? 1.2 : 2.2);
	auto G = Ctx->CreateGain();
	const double Len = bCr ? 0.16 : 0.018;
	G->Gain.SetValueAtTime(0, T); G->Gain.LinearRampToValueAtTime(bCr ? 0.5 : 0.9, T + 0.002); G->Gain.ExponentialRampToValueAtTime(0.001, T + Len);
	N->Connect(Bp); Bp->Connect(G); G->Connect(Dest); N->Start(T); N->Stop(T + Len + 0.02);
	auto O = Ctx->CreateOscillator(); O->Frequency.SetValueAtTime(bCr ? 180 : 420, T); O->Frequency.ExponentialRampToValueAtTime(bCr ? 90 : 260, T + 0.03);
	auto Og = Ctx->CreateGain(); Og->Gain.SetValueAtTime(0, T); Og->Gain.LinearRampToValueAtTime(bCr ? 0.12 : 0.07, T + 0.002); Og->Gain.ExponentialRampToValueAtTime(0.001, T + (bCr ? 0.12 : 0.04));
	O->Connect(Og); Og->Connect(Dest); O->Start(T); O->Stop(T + 0.14);
	Ctx->SetTimeout(0.6, [Dest] { Dest->Disconnect(); });
}

// The valve receiver in the STATION 01 hut: a weak carrier that fades in and out, with
// static, from a small speaker. `voice` lays a voice-shaped band of noise under it for
// a few seconds (the fragment is captioned; there is no recorded actor).
void US47Audio::Radio(TOptional<FVector> At, float Level)
{
	if (!Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	if (!At)
	{
		if (!RadioNodes.Out.IsValid()) return;
		const FRadioNodes R = RadioNodes;
		RadioNodes = FRadioNodes();
		R.Out->Gain.SetTargetAtTime(0, Ctx->CurrentTime(), 0.15);
		Ctx->SetTimeout(1.2, [R] { R.Stop(); });
		return;
	}
	if (RadioNodes.Out.IsValid()) return;
	auto Out = Ctx->CreateGain(); Out->Gain.SetValue(0);
	auto Bp = Ctx->CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Frequency.SetValue(1100); Bp->Q.SetValue(0.6);
	Out->Connect(Bp); Bp->Connect(Panner(*At, 1.0));
	auto Osc = Ctx->CreateOscillator(); Osc->Frequency.SetValue(760);
	auto Og = Ctx->CreateGain(); Og->Gain.SetValue(0.45); Osc->Connect(Og); Og->Connect(Out);
	auto Lfo = Ctx->CreateOscillator(); Lfo->Frequency.SetValue(0.21);
	auto Lg = Ctx->CreateGain(); Lg->Gain.SetValue(0.3); Lfo->Connect(Lg); Lg->Connect(Og->Gain);
	const FS47StaticSrc N = StaticSrc().Get(FS47StaticSrc()); auto Ng = Ctx->CreateGain(); Ng->Gain.SetValue(0.3); N.Out->Connect(Ng); Ng->Connect(Out);
	// the voice: noise through a speech band, chopped at a syllable rate
	auto Vn = NoiseSrc(true); auto Vb = Ctx->CreateBiquadFilter(); Vb->SetType(TEXT("bandpass")); Vb->Frequency.SetValue(650); Vb->Q.SetValue(1.8);
	auto Voice = Ctx->CreateGain(); Voice->Gain.SetValue(0);
	auto Syl = Ctx->CreateOscillator(); Syl->SetType(TEXT("square")); Syl->Frequency.SetValue(4.3);
	auto Sg = Ctx->CreateGain(); Sg->Gain.SetValue(0.5); Syl->Connect(Sg);
	auto Chop = Ctx->CreateGain(); Chop->Gain.SetValue(0.5); Sg->Connect(Chop->Gain);
	Vn->Connect(Vb); Vb->Connect(Chop); Chop->Connect(Voice); Voice->Connect(Out);
	Osc->Start(); Lfo->Start(); Vn->Start(); Syl->Start();
	Out->Gain.SetTargetAtTime(Level, Ctx->CurrentTime(), 0.5);
	const TArray<TSharedPtr<FS47ScheduledSourceNode>> Sources = { Osc, Lfo, N.Src, Vn, Syl };
	TSharedPtr<FS47GainNode> O = Out;
	RadioNodes.Out = Out; RadioNodes.Voice = Voice;
	RadioNodes.Stop = [Sources, O] { for (const TSharedPtr<FS47ScheduledSourceNode>& X : Sources) if (X.IsValid()) X->Stop(); O->Disconnect(); };
}

void US47Audio::RadioVoice(float Secs, float When)
{
	if (!Ctx.IsValid() || !RadioNodes.Out.IsValid()) return;
	FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime() + When;
	RadioNodes.Voice->Gain.SetTargetAtTime(2.2, T, 0.08);
	RadioNodes.Voice->Gain.SetTargetAtTime(0, T + Secs, 0.12);
}

// The radio in the truck's dash on the old road (chapter six): not placed in the world,
// a small speaker in front of the driver. 'talk' is the morning programme from Roswell,
// a mumbling horn too low to follow (the captions say what it says);
// 'carrier' is the bare carrier when the night takes the station; null fades it out.
// radioIn() is where the fragments of the night are played through the same speaker.
void US47Audio::CabRadio(const FString& Mode)
{
	if (!Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	if (Mode.IsEmpty())
	{
		if (!Cab.Out.IsValid()) return;
		const FCab R = Cab;
		Cab = FCab();
		R.Out->Gain.SetTargetAtTime(0, Ctx->CurrentTime(), 0.05);
		Ctx->SetTimeout(0.7, [R] { R.Stop(); });
		return;
	}
	if (!Cab.Out.IsValid())
	{
		auto Out = Ctx->CreateGain(); Out->Gain.SetValue(0);
		auto Bp = Ctx->CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Frequency.SetValue(1250); Bp->Q.SetValue(0.8);
		auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(3400);
		Out->Connect(Bp); Bp->Connect(Lp); Lp->Connect(SfxBus);
		// talk: the morning man in Roswell as a muted horn that mumbles like the grown-ups in
		// Peanuts (Tom, 16 October; core/radio.ts has the same voice): the mute opens and closes on
		// every syllable ("wah"), the pitch wanders, and there are pauses between phrases
		auto Horn = Ctx->CreateOscillator(); Horn->SetType(TEXT("sawtooth")); Horn->Frequency.SetValue(124);
		auto P1 = Ctx->CreateOscillator(); P1->Frequency.SetValue(0.73);
		auto P1g = Ctx->CreateGain(); P1g->Gain.SetValue(16); P1->Connect(P1g); P1g->Connect(Horn->Frequency);
		auto P2 = Ctx->CreateOscillator(); P2->Frequency.SetValue(1.9);
		auto P2g = Ctx->CreateGain(); P2g->Gain.SetValue(7); P2->Connect(P2g); P2g->Connect(Horn->Frequency);
		auto Mute = Ctx->CreateBiquadFilter(); Mute->SetType(TEXT("lowpass")); Mute->Frequency.SetValue(800); Mute->Q.SetValue(6.5);
		auto Syl = Ctx->CreateOscillator(); Syl->SetType(TEXT("triangle")); Syl->Frequency.SetValue(4.3);
		auto Sw = Ctx->CreateGain(); Sw->Gain.SetValue(520); Syl->Connect(Sw); Sw->Connect(Mute->Frequency);
		auto Sg = Ctx->CreateGain(); Sg->Gain.SetValue(0.5); Syl->Connect(Sg);
		auto Phr = Ctx->CreateOscillator(); Phr->SetType(TEXT("square")); Phr->Frequency.SetValue(0.31);
		auto Pg = Ctx->CreateGain(); Pg->Gain.SetValue(0.5); Phr->Connect(Pg);
		auto Chop = Ctx->CreateGain(); Chop->Gain.SetValue(0.5); Sg->Connect(Chop->Gain);
		auto Pause = Ctx->CreateGain(); Pause->Gain.SetValue(0.5); Pg->Connect(Pause->Gain);
		auto Talk = Ctx->CreateGain(); Talk->Gain.SetValue(0);
		Horn->Connect(Mute); Mute->Connect(Chop); Chop->Connect(Pause); Pause->Connect(Talk); Talk->Connect(Out);
		auto Car = Ctx->CreateGain(); Car->Gain.SetValue(0);
		auto Osc = Ctx->CreateOscillator(); Osc->Frequency.SetValue(760); Osc->Connect(Car); Car->Connect(Out);
		const FS47StaticSrc N = StaticSrc().Get(FS47StaticSrc());
		auto Hiss = Ctx->CreateGain(); Hiss->Gain.SetValue(0.25); N.Out->Connect(Hiss); Hiss->Connect(Out);
		// now and then the static swells over the talk and the talk sinks under it (Tom, 16 October):
		// three slow waves that only now and then add up past a threshold, so it comes irregularly
		auto Fz = Ctx->CreateGain(); Fz->Gain.SetValue(0);
		TArray<TSharedPtr<FS47ScheduledSourceNode>> Waves;
		const double WaveF[3] = { 0.071, 0.113, 0.29 }, WaveG[3] = { 0.45, 0.35, 0.25 };
		for (int32 I = 0; I < 3; ++I) { auto O = Ctx->CreateOscillator(); O->Frequency.SetValue(WaveF[I]); auto G = Ctx->CreateGain(); G->Gain.SetValue(WaveG[I]); O->Connect(G); G->Connect(Fz); Waves.Add(O); }
		auto Over = Ctx->CreateWaveShaper();
		TArray<float> Curve; Curve.SetNum(512);
		for (int32 I = 0; I < 512; ++I) { const double X = (I / 511.0) * 2.1 - 1.05; Curve[I] = float(FMath::Pow(FMath::Max(0.0, (X - 0.55) / 0.5), 1.4)); }
		Over->Curve = Curve;
		Fz->Connect(Over);
		auto Swell = Ctx->CreateGain(); Swell->Gain.SetValue(0); Over->Connect(Swell); Swell->Connect(Hiss->Gain);
		auto DuckAmt = Ctx->CreateGain(); DuckAmt->Gain.SetValue(-0.8); Over->Connect(DuckAmt);
		auto Duck = Ctx->CreateGain(); Duck->Gain.SetValue(1); DuckAmt->Connect(Duck->Gain);
		Talk->Disconnect(); Talk->Connect(Duck); Duck->Connect(Out);
		TArray<TSharedPtr<FS47ScheduledSourceNode>> Sources = { Horn, P1, P2, Syl, Phr, Osc };
		Sources.Append(Waves);
		for (const TSharedPtr<FS47ScheduledSourceNode>& X : Sources) X->Start();
		Sources.Add(N.Src);
		TSharedPtr<FS47GainNode> O = Out;
		Cab.Out = Out; Cab.Spk = Bp; Cab.Talk = Talk; Cab.Car = Car; Cab.Hiss = Hiss; Cab.Swell = Swell;
		Cab.Stop = [Sources, O] { for (const TSharedPtr<FS47ScheduledSourceNode>& X : Sources) if (X.IsValid()) X->Stop(); O->Disconnect(); };
	}
	const double T = Ctx->CurrentTime();
	const FCabMix Mix = CabMix(Mode);
	Cab.Out->Gain.SetTargetAtTime(0.09, T, 0.2);
	Cab.Talk->Gain.SetTargetAtTime(Mix.Talk, T, Mix.Talk > 0 ? 0.4 : 0.01);
	Cab.Car->Gain.SetTargetAtTime(Mix.Car, T, 0.01);
	Cab.Hiss->Gain.SetTargetAtTime(Mix.Hiss, T, 0.02);
	Cab.Swell->Gain.SetTargetAtTime(Mix.Swell, T, 0.05);   // the swells only under the morning talk, not in THE EVENT
}

US47Audio::FCabMix US47Audio::CabMix(const FString& Mode)
{
	FCabMix X;
	if (Mode == TEXT("talk")) { X.Talk = 0.55; X.Hiss = 0.22; X.Swell = 0.5; }
	else if (Mode == TEXT("carrier")) { X.Car = 0.22; X.Hiss = 0.08; }
	else if (Mode == TEXT("line")) { X.Talk = 0.55; } // LOOP-R7B-20261116: words only, under their caption
	else if (!Mode.IsEmpty()) X.Hiss = 0.35;
	return X;
}

/** The cab speaker's input (unset when the radio is off): sounds played here come out of it. */
TSharedPtr<FS47AudioNode> US47Audio::RadioIn() const { return Cab.Spk; }

/** The cab radio's level against its own (1), for a while: down under the CB when it opens by itself
 *  on the old road (story/Chapter6.ts). cabRadio() puts it back. */
void US47Audio::CabLevel(float K)
{
	if (!Ctx.IsValid() || !Cab.Out.IsValid()) return;
	Cab.Out->Gain.SetTargetAtTime(0.09 * K, Ctx->CurrentTime(), 0.35);
}

/** A voice on the cab radio, as noise in a speech band (no recorded actor; it is captioned).
 *  formant: lower for a man (about 520 Hz), higher for a woman (about 820 Hz). */
void US47Audio::CabVoice(float Secs, float Formant)
{
	if (!Ctx.IsValid() || !Cab.Out.IsValid()) return;
	FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime();
	auto Vn = NoiseSrc(true, true); auto Vb = Ctx->CreateBiquadFilter(); Vb->SetType(TEXT("bandpass")); Vb->Frequency.SetValue(Formant); Vb->Q.SetValue(2.2);
	auto Vb2 = Ctx->CreateBiquadFilter(); Vb2->SetType(TEXT("peaking")); Vb2->Frequency.SetValue(Formant * 2.6); Vb2->Gain.SetValue(8);
	auto Syl = Ctx->CreateOscillator(); Syl->SetType(TEXT("triangle")); Syl->Frequency.SetValue(3.9 + (Formant > 700 ? 0.8 : 0));
	auto Sg = Ctx->CreateGain(); Sg->Gain.SetValue(0.55); Syl->Connect(Sg);
	auto Chop = Ctx->CreateGain(); Chop->Gain.SetValue(0.5); Sg->Connect(Chop->Gain);
	auto G = Ctx->CreateGain(); G->Gain.SetValue(0);
	Vn->Connect(Vb); Vb->Connect(Vb2); Vb2->Connect(Chop); Chop->Connect(G); G->Connect(Cab.Spk);
	G->Gain.SetTargetAtTime(3.2, T, 0.05); G->Gain.SetTargetAtTime(0, T + Secs, 0.08);
	Vn->Start(T); Syl->Start(T); Vn->Stop(T + Secs + 0.6); Syl->Stop(T + Secs + 0.6);
}

/** A cup set down on a saucer: two short bright rings. dest: where it plays (the cab radio). */
void US47Audio::CupDown(TSharedPtr<FS47AudioNode> Dest)
{
	if (!Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime();
	const TSharedPtr<FS47AudioNode> Out = Node(Dest, SfxBus);
	const double Rings[4][3] = { { 0, 2380, 0.22 }, { 0.012, 3710, 0.12 }, { 0.09, 2390, 0.07 }, { 0.1, 5120, 0.05 } };
	for (const auto& R : Rings)
	{
		const double Dt = R[0], F = R[1], A = R[2];
		auto O = Ctx->CreateOscillator(); O->Frequency.SetValue(F);
		auto G = Ctx->CreateGain(); G->Gain.SetValue(0);
		G->Gain.SetValueAtTime(0, T + Dt); G->Gain.LinearRampToValueAtTime(A, T + Dt + 0.002); G->Gain.ExponentialRampToValueAtTime(0.0005, T + Dt + 0.35);
		O->Connect(G); G->Connect(Out); O->Start(T + Dt); O->Stop(T + Dt + 0.4);
	}
	auto N = NoiseSrc(false, false); auto Ng = Ctx->CreateGain(); auto Hp = Ctx->CreateBiquadFilter(); Hp->SetType(TEXT("highpass")); Hp->Frequency.SetValue(2500);
	Ng->Gain.SetValueAtTime(0.18, T); Ng->Gain.ExponentialRampToValueAtTime(0.0005, T + 0.04);
	N->Connect(Hp); Hp->Connect(Ng); Ng->Connect(Out); N->Start(T); N->Stop(T + 0.06);
}

/** Total silence (THE EVENT): every sound and the ambience off; music is left alone. */
void US47Audio::Silence(bool bOn)
{
	if (!Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime();
	bSilenced = bOn; // (SOUND-SPACE-20261202: a vacuum's end restores to this)
	if (!bOn && InVacuum()) return; // the vacuum lets them back at its end
	SfxBus->Gain.SetTargetAtTime(bOn ? 0 : 1, T, bOn ? 0.04 : 0.3);
	Amb->Gain.SetTargetAtTime(bOn ? 0 : 1, T, bOn ? 0.08 : 0.5);
}

// Where the listener is. Out in the yard the wind and the crickets take over from the
// room tone; the photo lab is small and closed, with its own ventilation hum.
void US47Audio::SetSpace(const FString& InSpace)
{
	Space = InSpace;
	if (!Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime();
	// (SOUND-SPACE-20261202: the cab has no hum of SARO's in it: only the engine, or nothing)
	if (RoomTone.IsValid()) RoomTone->Gain.SetTargetAtTime(Space == TEXT("room") ? 0.5 : Space == TEXT("lab") ? 0.3 : Space == TEXT("cab") ? 0.0 : 0.1, T, 0.7);
	if (Night.IsValid()) Night->SetSpace(Space);
}

// The desert outside (core/ambience.ts): wind, crickets and far-off things, never quite
// the same, through one outdoor level that setSpace() turns down indoors and in the cab.
void US47Audio::StartNight()
{
	if (!Ctx.IsValid() || Night.IsValid()) return;
	Night = MakeShared<FS47Ambience>(Ctx.ToSharedRef(), Amb, Buf, Noise, Brown);
	Night->SetSpace(Space);
	// SOUND-SPACE-20261202 (s47.audio.HushIndoors): a deep hush of the night reaches the safety bed indoors too
	TWeakObjectPtr<US47Audio> Self(this);
	Night->OnHush = [Self](double Secs, double Level, double Tau, double BackTau) { if (Self.IsValid()) Self->SafetyHush(Secs, Level, Tau, BackTau); };
}

/** A step's recording and level for a surface, without playing it (story/nightEvents.ts). */
US47Audio::FStepPick US47Audio::StepPick(const FString& Surface) const
{
	const FSteps& S = STEPS(Surface);
	FStepPick P;
	P.Name = S.Names[FMath::Min(S.Names.Num() - 1, int32(FMath::FRand() * S.Names.Num()))];
	P.Gain = S.Gain;
	return P;
}

/** One step on a surface (Player.onStep). */
void US47Audio::Step(const FString& Surface)
{
	const FSteps& S = STEPS(Surface);
	// D45-20261110: Tom's Cosmos footsteps (eight walk takes per surface, levelled to the old set's peak) when they are
	// in this build; tile has no take of its own and uses concrete a little brighter, as before.
	const FString Kind = Surface == TEXT("tile") || Surface == TEXT("vinyl") ? TEXT("concrete") : Surface;
	TArray<FString> Bought;
	for (int32 I = 0; I < 8; ++I) { const FString Take = FString::Printf(TEXT("lic:step_%s_%d"), *Kind, I); if (Buf.Contains(Take)) Bought.Add(Take); }
	const bool bBought = Bought.Num() > 1;
	const TArray<FString>& Names = bBought ? Bought : S.Names;
	const int32 Len = Names.Num();
	FString Name = Names[FMath::Min(Len - 1, int32(FMath::FRand() * Len))];
	if (Name == LastStep) Name = Names[(Names.IndexOfByKey(Name) + 1 + int32(FMath::FRand() * (Len - 1))) % Len];
	LastStep = Name;
	FS47Sound O; O.Gain = S.Gain * (0.8f + FMath::FRand() * 0.3f) * FMath::Clamp(StepScale, 0.f, 1.f); O.Rate = (bBought ? (Surface == TEXT("tile") ? 1.08f : 1.f) : S.Rate) * (0.95f + FMath::FRand() * 0.1f); O.Lp = S.Lp;
	Sfx(Name, O);
}

/** Every frame while a night runs: the desert outside moves on (clock: the night's clock). */
void US47Audio::NightLife(float Dt, const FVector& At, double Clock) { if (Night.IsValid()) Night->Update(Dt, At, Clock); }
/** A recording far off in a random direction (an owl, a dog): through the desert outside. */
void US47Audio::Far(const FString& Name, const FVector& At, float Gain, float Rate) { if (Night.IsValid()) Night->Far(Name, At, Gain, Rate); }

void US47Audio::DuckAll(float Seconds)
{
	if (!Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime();
	SfxBus->Gain.SetTargetAtTime(0, T, 0.3); Amb->Gain.SetTargetAtTime(0, T, 0.6);
	DuckUntil = FMath::Max(DuckUntil, T + Seconds);
	TWeakObjectPtr<US47Audio> Self(this);
	Ctx->SetTimeout(Seconds, [Self]
	{
		if (!Self.IsValid() || !Self->Ctx.IsValid()) return;
		if (Self->InVacuum()) return; // (SOUND-SPACE-20261202: the vacuum's end lets them back)
		FBatch Later(*Self->Ctx);
		const double T2 = Self->Ctx->CurrentTime();
		Self->SfxBus->Gain.SetTargetAtTime(1, T2, 0.2); Self->Amb->Gain.SetTargetAtTime(1, T2, 0.5);
	});
}

// ---------- SOUND-SPACE-20261202: the vacuum before a scare, the safety bed's hush ----------

float US47Audio::VacuumSeconds(float Asked) { return FMath::Clamp(FMath::IsFinite(Asked) ? Asked : 1.6f, 1.2f, 2.5f); }

bool US47Audio::InVacuum() const { return Ctx.IsValid() && VacuumUntil > Ctx->CurrentTime(); }

double US47Audio::BusWant(int32 Bus) const
{
	// what the effects (0) and the ambience (1) are held at by Silence and DuckAll now; the music (2) at its own level
	if (Bus == 2) return MusicLevel;
	const bool bDucked = Ctx.IsValid() && DuckUntil > Ctx->CurrentTime();
	return bSilenced || bDucked ? 0.0 : 1.0;
}

float US47Audio::Vacuum(float Seconds, TFunction<void()> Hit)
{
	if (!Ctx.IsValid() || !SfxBus.IsValid() || !Amb.IsValid() || !Music.IsValid() || !PreScareVacuumOn()) { if (Hit) Hit(); return 0.f; }
	const float S = VacuumSeconds(Seconds);
	const double Low = FMath::Pow(10.0, VacuumDb / 20.0);
	const double T = Ctx->CurrentTime();
	// a vacuum asked for during one extends it: one restore, and every hit asked for lands in the silence at its end
	const bool bAlready = InVacuum();
	const double End = bAlready ? FMath::Max(VacuumUntil, T + S) : T + S;
	if (!bAlready)
	{
		// in: fast but not a click (the ear hears the air go out of the room); held until the end
		FBatch Batch(*Ctx);
		FS47GainNode* Buses[3] = { SfxBus.Get(), Amb.Get(), Music.Get() };
		for (int32 K = 0; K < 3; ++K)
		{
			FS47AudioParam& P = Buses[K]->Gain;
			P.CancelAndHoldAtTime(T);
			P.SetTargetAtTime(BusWant(K) * Low, T, 0.12);
		}
	}
	VacuumUntil = End;
	if (Hit) VacuumHits.Add(MoveTemp(Hit));
	const uint32 Serial = ++VacuumSerial;
	TWeakObjectPtr<US47Audio> Self(this);
	Ctx->SetTimeout(End - T, [Self, Serial] { if (Self.IsValid()) Self->EndVacuum(Serial); });
	return float(End - T);
}

void US47Audio::EndVacuum(uint32 Serial)
{
	if (Serial != VacuumSerial) return; // (extended: the later one ends it)
	VacuumUntil = -1.0;
	TArray<TFunction<void()>> Hits = MoveTemp(VacuumHits);
	VacuumHits.Reset();
	if (Ctx.IsValid() && SfxBus.IsValid() && Amb.IsValid() && Music.IsValid())
	{
		// out: to what Silence and DuckAll want now and the music's level now; the effects at once for the hit, the ambience and
		// the music slowly after it (the silence lingers round the scare)
		FBatch Batch(*Ctx);
		const double T = Ctx->CurrentTime();
		struct FBack { FS47GainNode* G; double Want, Delay, Tau; };
		const FBack Buses[3] = { { SfxBus.Get(), BusWant(0), 0.0, 0.006 }, { Amb.Get(), BusWant(1), 0.4, 1.4 }, { Music.Get(), BusWant(2), 0.8, 1.8 } };
		for (const FBack& B : Buses) { B.G->Gain.CancelAndHoldAtTime(T); B.G->Gain.SetTargetAtTime(B.Want, T + B.Delay, B.Tau); }
	}
	for (TFunction<void()>& H : Hits) if (H) H();
}

bool US47Audio::SafetyHushWanted(double Secs, double Level, bool bOn)
{
	if (!bOn) return false;
	if (Secs <= 0 && Level >= 1) return true; // the release: always let the bed back
	return FMath::IsFinite(Level) && Level <= SafetyDeep && Secs > 0;
}

void US47Audio::SafetyHush(double Secs, double Level, double Tau, double BackTau)
{
	if (!Ctx.IsValid() || !SafeAmb.IsValid() || !SafeSfx.IsValid() || !SafetyHushWanted(Secs, Level, HushIndoorsOn())) return;
	FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime();
	const double L = FMath::Clamp(Level, 0.0, 1.0), Down = FMath::Clamp(FMath::IsFinite(Tau) ? Tau : 0.1, 0.005, 5.0), Up = FMath::Clamp(FMath::IsFinite(BackTau) ? BackTau : 2.0, 0.05, 10.0);
	for (FS47GainNode* G : { SafeAmb.Get(), SafeSfx.Get() })
	{
		G->Gain.CancelAndHoldAtTime(T);
		G->Gain.SetTargetAtTime(L, T, Down);
		// the bed comes back a little slower than the night (a fridge's compressor does not restart at once)
		if (Secs > 0) G->Gain.SetTargetAtTime(1.0, T + Secs + 0.6, Up * 1.3);
	}
}

bool US47Audio::CabMuffles(const FString& InSpace, bool bOn, bool bPlaced, bool bDefaultDest, double DistToEar)
{
	return bOn && bPlaced && bDefaultDest && InSpace == TEXT("cab") && FMath::IsFinite(DistToEar) && DistToEar > CabNear;
}

// Rangefinder shutter: two dry clicks, then the film advance lever. The same shutter can be
// heard somewhere else, later (dest, when: the office line plays one back, story/officePhone.ts).
void US47Audio::Shutter(TSharedPtr<FS47AudioNode> Dest, float When)
{
	if (!Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime() + When;
	const TSharedPtr<FS47AudioNode> Out = Node(Dest, SfxBus);
	// FREE-SFX-20261117: a film camera's two curtains, recorded (Freesound 338219, CC0: Raw/night/shutter0), at the made shutter's level
	if (const TSharedPtr<FS47AudioBuffer> Rec = FS47Ambience::NightClip(TEXT("shutter"))) { PlayRec(*Ctx, Rec, Out, 0.32, 1, When); return; }
	auto Click = [this, T, &Out](double W, double F, double G)
	{
		auto N = NoiseSrc(false, false); auto Bp = Ctx->CreateBiquadFilter(); Bp->SetType(TEXT("bandpass")); Bp->Frequency.SetValue(F); Bp->Q.SetValue(2.5);
		auto Gn = Ctx->CreateGain(); Gn->Gain.SetValueAtTime(0, T + W); Gn->Gain.LinearRampToValueAtTime(G, T + W + 0.002); Gn->Gain.ExponentialRampToValueAtTime(0.001, T + W + 0.04);
		N->Connect(Bp); Bp->Connect(Gn); Gn->Connect(Out); N->Start(T + W); N->Stop(T + W + 0.06);
	};
	Click(0, 3400, 0.8); Click(0.05, 2200, 0.55);
	auto Osc = Ctx->CreateOscillator(); Osc->SetType(TEXT("sawtooth")); Osc->Frequency.SetValueAtTime(150, T + 0.16); Osc->Frequency.LinearRampToValueAtTime(95, T + 0.42);
	auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(1100);
	auto G = Ctx->CreateGain(); G->Gain.SetValueAtTime(0, T + 0.16); G->Gain.LinearRampToValueAtTime(0.07, T + 0.19); G->Gain.LinearRampToValueAtTime(0, T + 0.44);
	Osc->Connect(Lp); Lp->Connect(G); G->Connect(Out); Osc->Start(T + 0.16); Osc->Stop(T + 0.46);
}

// A small geared motor running for `secs` (the B-12 reference drive).
void US47Audio::Servo(float Secs, TOptional<FVector> At)
{
	if (!Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	const double T = Ctx->CurrentTime();
	auto O = Ctx->CreateOscillator(); O->SetType(TEXT("sawtooth")); O->Frequency.SetValueAtTime(210, T); O->Frequency.LinearRampToValueAtTime(260, T + Secs * 0.5); O->Frequency.LinearRampToValueAtTime(190, T + Secs);
	auto Lp = Ctx->CreateBiquadFilter(); Lp->SetType(TEXT("lowpass")); Lp->Frequency.SetValue(700);
	auto G = Ctx->CreateGain(); G->Gain.SetValueAtTime(0, T); G->Gain.LinearRampToValueAtTime(0.18, T + 0.08); G->Gain.SetValueAtTime(0.18, T + Secs - 0.1); G->Gain.LinearRampToValueAtTime(0, T + Secs);
	O->Connect(Lp); Lp->Connect(G); G->Connect(At ? TSharedPtr<FS47AudioNode>(Panner(*At, 1.5)) : TSharedPtr<FS47AudioNode>(SfxBus)); O->Start(T); O->Stop(T + Secs + 0.05);
	FS47Sound S; S.Gain = 0.5f; S.When = Secs; S.At = At;
	Sfx(TEXT("switch"), S);
}

// Clicks in the 4 / 7 grouping of the signal.
void US47Audio::Signature(float Gain)
{
	if (!Ctx.IsValid()) return;
	TArray<double> Times;
	for (int32 I = 0; I < 4; ++I) Times.Add(I * 0.22);
	for (int32 I = 0; I < 7; ++I) Times.Add(1.4 + I * 0.22);
	for (const double W : Times) { FS47Sound O; O.Gain = Gain; O.When = float(W); O.Rate = 0.9f; Sfx(TEXT("click"), O); }
}

void US47Audio::Suspend(bool bOn) { if (Ctx.IsValid()) Ctx->Suspend(bOn); }

// ---------- drive/engineSound.ts ----------

void US47Audio::LoopLevel(const FString& Key, float Gain, float Rate, float LowPass)
{
	// the engine's recordings, mixed by rpm each frame (EngineSound): their gain and playback rate
	FS47Play* P = Loops.Find(Key);
	if (!P || !*P || !Ctx.IsValid()) return;
	FBatch Batch(*Ctx);
	if (P->Gain.IsValid()) P->Gain->Gain.SetValue(FMath::Max(0.f, Gain));
	P->Src->PlaybackRate.SetValue(FMath::Max(0.01f, Rate));
	if (P->Filter.IsValid() && LowPass > 0.f) P->Filter->Frequency.SetValue(LowPass);
}

TOptional<FS47LoopState> US47Audio::InspectLoop(const FString& Key) const
{
	const FS47Play* P = Loops.Find(Key);
	if (!P || !*P || !Ctx.IsValid()) return {};
	FBatch Batch(*Ctx);
	FS47LoopState State;
	State.bPlaying = P->Src->Started() && !P->Src->Ended();
	State.bLoop = P->Src->bLoop;
	State.Gain = P->Gain.IsValid() ? P->Gain->Gain.Value() : 0;
	State.Rate = P->Src->PlaybackRate.Value();
	State.LowPass = P->Filter.IsValid() ? P->Filter->Frequency.Value() : 0;
	State.Buffer = P->Src->Buffer;
	return State;
}

float US47Audio::Duration(const FString& Name)
{
	if (const TSharedPtr<FS47AudioBuffer>* B = Buf.Find(Name); B && B->IsValid()) return float((*B)->Duration());
	USoundBase* S = Find(Name);
	return S ? S->GetDuration() : 0.f;
}

// The truck's sounds made with Web Audio nodes in the web version (engineSound.ts): silent until
// they are built on the context here, as the other graphs in this file are.
static void NotYet(const TCHAR* What)
{
	static TSet<FString> Told;
	if (!Told.Contains(What)) { Told.Add(What); UE_LOG(LogTemp, Display, TEXT("S47: audio %s is not ported yet"), What); }
}
void US47Audio::EngineBus(float, float, float) {}
void US47Audio::EngineTyres(const FString&, float) { NotYet(TEXT("engine tyres")); }
void US47Audio::EngineCough(float) { NotYet(TEXT("engine cough")); }
void US47Audio::EngineCrank(float) { NotYet(TEXT("engine crank")); }
void US47Audio::EngineRattle(float) { NotYet(TEXT("engine rattle")); }
void US47Audio::EngineThump(float) { NotYet(TEXT("engine thump")); }
void US47Audio::EngineStop(float) {}

// ---------- SOUND-SPACE-20261202: the self test (offline renders) ----------

bool US47Audio::SpaceSelfTest(TArray<FString>& Lines)
{
	bool bAll = true;
	const auto Check = [&](bool bPass, const FString& Why) { Lines.Add(FString::Printf(TEXT("%s sound space: %s"), bPass ? TEXT("PASS") : TEXT("FAIL"), *Why)); bAll &= bPass; };
	const auto Db = [](double A, double B) { return 20.0 * FMath::LogX(10.0, FMath::Max(A, 1e-12) / FMath::Max(B, 1e-12)); };
	const auto White = [](FS47AudioContext& C, double Secs)
	{
		TSharedRef<FS47AudioBuffer> B = C.CreateBuffer(1, int32(Secs * C.SampleRate), C.SampleRate);
		FRandomStream R(4711);
		float* D = B->GetChannelData(0);
		for (int32 I = 0; I < B->Length(); ++I) D[I] = R.FRandRange(-1.f, 1.f);
		return TSharedPtr<FS47AudioBuffer>(B);
	};
	// ---- 3: the rear shade ----
	{
		Check(ShadeCutOk(), TEXT("rear shade: open ahead and near, 2.5 kHz straight behind, the air dulls far sounds"));
		// white noise from 3 m ahead and from 3 m behind; the top octaves' energy (first difference) compared
		const auto Hf = [&](const FVector& At, bool bShade)
		{
			TSharedRef<FS47AudioContext> C = FS47AudioContext::Make(48000.f);
			auto Src = C->CreateBufferSource(); Src->Buffer = White(*C, 1.0); Src->bLoop = true;
			auto P = C->CreatePanner(); P->bShade = bShade; P->DistanceModel = ES47DistanceModel::Inverse; P->RefDistance = 1.2; P->RolloffFactor = 1.2; P->MaxDistance = 60;
			P->SetPosition(At.X, At.Y, At.Z);
			Src->Connect(P); P->Connect(C->Destination); Src->Start(0);
			TArray<float> Pcm; Pcm.SetNumZeroed(9600 * 2);
			C->Render(Pcm.GetData(), 9600, 2);
			double E = 0;
			for (int32 J = 2400; J < 9600; ++J) { const double D = double(Pcm[J * 2]) - Pcm[(J - 1) * 2]; E += D * D; }
			C->Close();
			return FMath::Sqrt(E);
		};
		const double Front = Hf(FVector(0, 0, -3), true), Back = Hf(FVector(0, 0, 3), true);
		const double FrontOld = Hf(FVector(0, 0, -3), false), BackOld = Hf(FVector(0, 0, 3), false);
		Check(Db(Front, Back) >= 6.0, FString::Printf(TEXT("rear shade: a source behind has %.1f dB less top than the same ahead (at least 6)"), Db(Front, Back)));
		Check(FMath::Abs(Db(FrontOld, BackOld)) < 0.1 && FMath::Abs(Db(Front, FrontOld)) < 0.5, TEXT("rear shade: off, behind sounds as ahead (the plain panner); on, ahead is untouched"));
	}
	US47Audio* A = NewObject<US47Audio>(GetTransientPackage());
	A->Unlock(false, false);
	if (!A->Ctx.IsValid()) { Check(false, TEXT("an offline audio")); return bAll; }
	FS47AudioContext& C = *A->Ctx;
	TArray<float> Pcm; Pcm.SetNumZeroed(4800 * 2);
	// renders Secs in steps of 0.1 s (the timeouts run as the game's would); Keep: the left channel of it
	const auto Run = [&](double Secs, TArray<float>* Keep)
	{
		for (double T = 0; T < Secs - 1e-9; T += 0.1)
		{
			C.Render(Pcm.GetData(), 4800, 2); C.Tick(0.1);
			if (Keep) for (int32 J = 0; J < 4800; ++J) Keep->Add(Pcm[J * 2]);
		}
	};
	const auto Rms = [&](double Secs) { TArray<float> K; Run(Secs, &K); double E = 0; for (float V : K) E += double(V) * V; return FMath::Sqrt(E / FMath::Max(1, K.Num())); };
	A->Listener(FVector::ZeroVector, FVector(0, 0, -1), FVector(0, 1, 0));
	// ---- 9: the low beep's body ----
	{
		Check(BeepBody(46.f, TEXT("sine"), true) && BeepBody(52.f, TEXT(""), true) && !BeepBody(46.f, TEXT("square"), true) && !BeepBody(120.f, TEXT("sine"), true) && !BeepBody(46.f, TEXT("sine"), false),
			TEXT("low beep body: only a sine under 80 Hz, only with s47.audio.LowBeepBody"));
		// the energy above 85 Hz (two second-order high-passes) of a 46 Hz heartbeat, with and without its body
		const auto Above = [&](bool bBody)
		{
			A->BeepBodyTest = bBody ? 1 : 0;
			Run(0.3, nullptr);
			A->Beep(46.f, 0.18f, 0.3f, 0.f, TEXT("sine"));
			TArray<float> K; Run(0.4, &K);
			double Co[5]; FS47BiquadFilterNode::Coefficients(ES47BiquadType::Highpass, C.SampleRate, 85.0, 0.0, 0.0, 0.0, Co);
			double E = 0;
			for (int32 Pass = 0; Pass < 2; ++Pass)
			{
				double X1 = 0, X2 = 0, Y1 = 0, Y2 = 0;
				for (float& V : K) { const double X = V, Y = Co[0] * X + Co[1] * X1 + Co[2] * X2 - Co[3] * Y1 - Co[4] * Y2; X2 = X1; X1 = X; Y2 = Y1; Y1 = Y; V = float(Y); }
			}
			for (float V : K) E += double(V) * V;
			return FMath::Sqrt(E);
		};
		const double Bare = Above(false), Body = Above(true);
		A->BeepBodyTest = -1;
		Check(Db(Body, Bare) >= 10.0, FString::Printf(TEXT("low beep body: a 46 Hz heartbeat carries %.1f dB more above 85 Hz with its harmonics and thump (at least 10)"), Db(Body, Bare)));
	}
	// ---- 2: the vacuum ----
	{
		Check(FMath::IsNearlyEqual(VacuumSeconds(0.3f), 1.2f) && FMath::IsNearlyEqual(VacuumSeconds(9.f), 2.5f) && FMath::IsNearlyEqual(VacuumSeconds(1.8f), 1.8f), TEXT("vacuum: held to 1.2..2.5 s"));
		// a tone on the effects bus and one on the ambience
		TArray<TSharedPtr<FS47OscillatorNode>> Tones;
		{
			FBatch Batch(C);
			for (int32 K = 0; K < 2; ++K)
			{
				auto O = C.CreateOscillator(); O->Frequency.SetValue(K ? 220.0 : 330.0); auto G = C.CreateGain(); G->Gain.SetValue(0.2);
				O->Connect(G); G->Connect(K ? TSharedPtr<FS47AudioNode>(A->Amb) : TSharedPtr<FS47AudioNode>(A->SfxBus)); O->Start(C.CurrentTime());
				Tones.Add(O);
			}
		}
		const double Before = Rms(0.5);
		int32 Hits = 0;
		const float S = A->Vacuum(1.6f, [&Hits] { ++Hits; });
		if (PreScareVacuumOn())
		{
			Run(0.8, nullptr);
			const double During = Rms(0.6);
			const bool bHeld = Hits == 0 && A->InVacuum();
			Run(0.4, nullptr);
			const double AfterSfx = A->SfxBus->Gain.Value();
			Check(FMath::IsNearlyEqual(S, 1.6f) && Db(Before, During) >= 24.0, FString::Printf(TEXT("vacuum: the mix falls %.1f dB before the hit (at least 24)"), Db(Before, During)));
			Check(bHeld && Hits == 1 && AfterSfx > 0.95 && !A->InVacuum(), TEXT("vacuum: the hit comes once at its end, into effects already back at full"));
			Run(8.0, nullptr);
			Check(A->Amb->Gain.Value() > 0.95 && FMath::IsNearlyEqual(A->Music->Gain.Value(), double(A->MusicLevel), 0.03), TEXT("vacuum: the ambience and the music come back after it"));
			// a second vacuum during the first extends it: one end, both hits into the silence there
			int32 H2 = 0;
			A->Vacuum(1.5f, [&H2] { ++H2; }); Run(0.5, nullptr);
			const float S2 = A->Vacuum(1.5f, [&H2] { ++H2; });
			Run(1.2, nullptr); const int32 Mid = H2; const bool bStill = A->InVacuum(); Run(0.6, nullptr);
			Check(FMath::IsNearlyEqual(S2, 1.5f, 0.02f) && Mid == 0 && bStill && H2 == 2 && !A->InVacuum(), TEXT("vacuum: a second one during the first extends it; both hits land once, at the one end"));
			// Silence asked for in a vacuum holds after it; let go, everything comes back
			Run(3.0, nullptr);
			A->Vacuum(1.3f); Run(0.3, nullptr); A->Silence(true); Run(1.4, nullptr);
			const double Held = A->SfxBus->Gain.Value();
			A->Silence(false); Run(1.5, nullptr);
			A->MusicLevel = 0.5f; A->Vacuum(1.2f); Run(0.4, nullptr); A->SetMusic(0.4f); Run(7.0, nullptr);
			Check(Held < 0.01 && A->SfxBus->Gain.Value() > 0.9 && FMath::IsNearlyEqual(A->Music->Gain.Value(), 0.4, 0.03),
				TEXT("vacuum: ends where Silence wants the buses, and the music at the level set during it"));
		}
		else Check(S == 0.f && Hits == 1, TEXT("vacuum off: the hit at once, nothing pulled (as before)"));
		{ FBatch Batch(C); for (const TSharedPtr<FS47OscillatorNode>& O : Tones) O->Stop(C.CurrentTime()); }
		Run(0.5, nullptr);
	}
	// ---- 1: the safety bed's hush ----
	{
		Check(SafetyHushWanted(4, 0.0, true) && SafetyHushWanted(180, 0.02, true) && !SafetyHushWanted(10, 0.08, true) && !SafetyHushWanted(4, 0.22, true) && SafetyHushWanted(0, 1, true) && !SafetyHushWanted(4, 0.0, false),
			TEXT("hush indoors: only a deep hush (0.05 or less) or its release takes the safety bed; a phone call's 0.08 or the tape's 0.22 does not; off: never"));
		A->StartRoomTone();
		Run(5.0, nullptr);
		const double Bed = Rms(0.5);
		A->SafetyHush(4, 0.0, 0.07, 4);
		Run(0.6, nullptr);
		const double Hushed = Rms(0.5);
		if (HushIndoorsOn())
		{
			Check(Bed > 1e-3 && Db(Bed, Hushed) >= 24.0, FString::Printf(TEXT("hush indoors: the room tone drops %.1f dB (at least 24)"), Db(Bed, Hushed)));
			Run(25.0, nullptr);
			const double Back = Rms(0.5);
			Check(Db(Bed, Back) < 1.5, TEXT("hush indoors: the bed is back after the hush"));
			A->StartNight();
			A->Night->Hush(3, 0.0, 0.05, 2);
			Run(0.5, nullptr);
			const float Lv = A->SafetyLevel();
			A->Night->Hush(0, 1, 0.1, 0.5);
			Run(2.0, nullptr);
			Check(Lv < 0.02 && A->SafetyLevel() > 0.9, TEXT("hush indoors: the night's own deep hush takes the bed (FS47Ambience::OnHush), its release lets it back"));
		}
		else Check(Db(Bed, Hushed) < 0.5, TEXT("hush indoors off: the room tone never moves (as before)"));
	}
	// ---- 7: the rooms' echoes ----
	{
		const FRoomVerb T = RoomVerbFor(TEXT("toilet")), Rc = RoomVerbFor(TEXT("records")), Br = RoomVerbFor(TEXT("barn")), Co = RoomVerbFor(TEXT("corridor")), No = RoomVerbFor(TEXT("street"));
		Check(T.Short > Rc.Short && T.Bright > Rc.Bright && Br.Long > Co.Long && Co.Long > RoomVerbFor(TEXT("control")).Long && No.Short == 0.f && No.Long == 0.f,
			TEXT("room verb: the tiled toilet rings bright, the records room is dead, the barn's tail is the longest, the corridor's longer than the control room's; elsewhere none"));
		// the tail of a short click from 60 to 400 ms after it, in no room, the records room and the toilet
		const auto Tail = [&](const TCHAR* Room)
		{
			A->VerbRoomName = TEXT("-"); A->SetRoomVerbFor(Room, 0.01f, true);
			Run(1.0, nullptr);
			A->Beep(2400.f, 0.004f, 0.5f, 0.f, TEXT("square"));
			TArray<float> K; Run(0.5, &K);
			double E = 0; for (int32 J = 2880; J < 19200 && J < K.Num(); ++J) E += double(K[J]) * K[J];
			return FMath::Sqrt(E);
		};
		if (A->Night.IsValid()) { A->Night->Hush(60, 0.0, 0.01, 1); Run(0.3, nullptr); } // (the night's own sounds out of the tails)
		FS47AudioParam& RoomGain = A->RoomTone->Gain; RoomGain.CancelAndHoldAtTime(C.CurrentTime()); RoomGain.SetValueAtTime(0, C.CurrentTime());
		const double None = Tail(TEXT("")), Records = Tail(TEXT("records")), Toilet = Tail(TEXT("toilet"));
		if (RoomVerbOn())
		{
			Check(Toilet > Records * 1.5 && Toilet > None * 3, FString::Printf(TEXT("room verb: the toilet's tail (%.3g) rings over the records room's (%.3g) and no room's (%.3g)"), Toilet, Records, None));
			A->SetRoomVerb(0.1f, 0.5f); Run(0.6, nullptr);
			Check(FMath::IsNearlyEqual(A->VerbApplied[0], T.Short) && FMath::IsNearlyEqual(A->VerbApplied[1], 0.5f), TEXT("room verb: the east wing's sends and the room's: the larger of each is heard"));
			A->SetRoomVerb(0.f, 0.f); A->SetRoomVerbFor(TEXT(""), 0.4f, true); Run(0.6, nullptr);
			Check(A->VerbApplied[0] == 0.f && A->VerbApplied[1] == 0.f && !A->bVerbSwapping, TEXT("room verb: out of every room, no echo"));
			// a doorway walked along does not flip the echo: a room is taken after RoomDwell in it
			A->SetRoomVerbFor(TEXT("corridor")); Run(0.2, nullptr); A->SetRoomVerbFor(TEXT("corridor"));
			const bool bWaited = A->RoomVerbRoom().IsEmpty();
			A->SetRoomVerbFor(TEXT("")); A->SetRoomVerbFor(TEXT("corridor")); Run(0.3, nullptr); A->SetRoomVerbFor(TEXT("corridor"));
			const bool bRestarted = A->RoomVerbRoom().IsEmpty();
			Run(0.3, nullptr); A->SetRoomVerbFor(TEXT("corridor"));
			Check(bWaited && bRestarted && A->RoomVerbRoom() == TEXT("corridor"), TEXT("room verb: a room is taken only after half a second in it; stepping back out starts the wait again"));
			// the new shape: the delays are set while the loops are empty, never glided in them
			Run(0.1, nullptr);
			const bool bQuietSwap = A->bVerbSwapping && A->VerbSend[0]->Gain.Value() < 0.05 && A->VerbFeed[1][0]->Gain.Value() < 0.05;
			Run(0.5, nullptr);
			Check(bQuietSwap && !A->bVerbSwapping && FMath::IsNearlyEqual(A->VerbDelay[1][3]->DelayTime.Value(), FMath::Min(0.19, 0.0673 * RoomVerbFor(TEXT("corridor")).Size), 1e-6)
				&& A->VerbApplied[1] == RoomVerbFor(TEXT("corridor")).Long, TEXT("room verb: a new room's size is taken with the sends and the feedback at nothing, then the echo comes back"));
			A->SetRoomVerbFor(TEXT(""), 0.4f, true); Run(0.6, nullptr);
		}
		else Check(A->VerbApplied[0] == 0.f && A->VerbApplied[1] == 0.f, TEXT("room verb off: no room gets an echo (as before)"));
	}
	// ---- 8: the cab ----
	{
		Check(CabMuffles(TEXT("cab"), true, true, true, 10) && !CabMuffles(TEXT("cab"), true, true, true, 1.2) && !CabMuffles(TEXT("lab"), true, true, true, 10)
			&& !CabMuffles(TEXT("cab"), false, true, true, 10) && !CabMuffles(TEXT("cab"), true, false, true, 10) && !CabMuffles(TEXT("cab"), true, true, false, 10),
			TEXT("cab: a placed sound outside the cab is muffled; a knock on the roof, an unplaced sound, a named bus or the cvar off is not"));
		{
			double Lc = 0, Cc = 0, Ll = 0, Cl = 0;
			FS47Ambience::Through(TEXT("cab"), 0, Lc, Cc); FS47Ambience::Through(TEXT("lab"), 0, Ll, Cl);
			Check(!FS47Ambience::FarLifeIn(TEXT("cab")) && !FS47Ambience::FarLifeIn(TEXT("lab")) && FS47Ambience::FarLifeIn(TEXT("yard")) && FS47Ambience::FarLifeIn(TEXT("room"))
				&& Lc > Ll && Cc > Cl && Cc <= 1000.0, TEXT("cab: no far-off life while driving (cab as lab); the desert through the body duller than outside, less shut than the lab"));
		}
		A->Buf.Add(TEXT("t:white"), White(C, 1.0));
		{
			FBatch Batch(C);
			A->OutdoorBus->Gain.SetValue(1.0 - CabInterior); A->OutdoorLp->Frequency.SetValue(20000.0 * FMath::Pow(380.0 / 20000.0, CabInterior));
		}
		const auto Heard = [&](const FString& Sp, const FVector& At)
		{
			A->Space = Sp;
			Run(0.2, nullptr);
			FS47Sound O; O.At = At; O.Gain = 0.4f; O.Dur = 0.4f;
			A->Sfx(TEXT("t:white"), O);
			return Rms(0.4);
		};
		const double YardFar = Heard(TEXT("yard"), FVector(0, 0, -9)), CabFar = Heard(TEXT("cab"), FVector(0, 0, -9));
		const double YardRoof = Heard(TEXT("yard"), FVector(0, 0.9, 0.2)), CabRoof = Heard(TEXT("cab"), FVector(0, 0.9, 0.2));
		// the tailgate, 4.6 m behind the ears but 2.6 m from the cab's middle: the truck's own body, clean
		A->SetCabCentre(FVector(0, 0.3, 2.0));
		const double YardGate = Heard(TEXT("yard"), FVector(0, 0.3, 4.6)), CabGate = Heard(TEXT("cab"), FVector(0, 0.3, 4.6)), CabFar2 = Heard(TEXT("cab"), FVector(0, 0, -9));
		A->SetCabCentre({});
		if (CabSpaceOn())
		{
			Check(Db(YardFar, CabFar) >= 10.0 && FMath::Abs(Db(YardRoof, CabRoof)) < 1.0, FString::Printf(TEXT("cab: a sound 9 m off is %.1f dB down through the body; the knock on the roof as loud as outside"), Db(YardFar, CabFar)));
			Check(FMath::Abs(Db(YardGate, CabGate)) < 1.0 && Db(YardFar, CabFar2) >= 10.0, TEXT("cab: measured from the cab's middle, the tailgate is the truck's own (clean); 9 m out is still through the body"));
		}
		else Check(FMath::Abs(Db(YardFar, CabFar)) < 1.0, TEXT("cab off: nothing placed is muffled (as before)"));
		A->Space = TEXT("room");
	}
	A->StopHums();
	A->Ctx->Close();
	return bAll;
}

bool US47Audio::ShadeCutOk()
{
	return FS47PannerNode::ShadeCut(0, 1) >= FS47PannerNode::OpenCut && FMath::IsNearlyEqual(FS47PannerNode::ShadeCut(1, 1), FS47PannerNode::RearCut, 1.0)
		&& FS47PannerNode::ShadeCut(0.5, 1) < FS47PannerNode::ShadeCut(0.2, 1) && FS47PannerNode::ShadeCut(0, 200) < 3000.0 && FS47PannerNode::ShadeCut(0, 60) < FS47PannerNode::ShadeCut(0, 10)
		&& FS47PannerNode::Behind(FVector(0, 0, 3), FVector::ZeroVector, FVector(0, 0, -1)) == 1.0 && FS47PannerNode::Behind(FVector(3, 0, 0), FVector::ZeroVector, FVector(0, 0, -1)) == 0.0;
}
