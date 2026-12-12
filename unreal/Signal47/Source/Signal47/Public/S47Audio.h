#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "S47WebAudio.h"
#include "S47SoundMixer.h"
#include "S47Audio.generated.h"

class AActor;
class AS47Web;
class UAudioComponent;
class USoundBase;
class US47Synth;
class FS47SignalVoice;
class FS47Ambience;
class FS47Rx;
struct FS47Profile;

// audio.play's options (core/Audio.ts), positions in the web version's terms (three.js metres)
struct FS47Sound
{
	float Gain = 1.f;
	float Rate = 1.f;
	TOptional<FVector> At;   // three.js world position; unset: not placed (2D)
	float When = 0.f;        // seconds from now
	FString Dest;            // 'radio': through the truck's radio speaker (radioIn); 'music', 'amb', 'radioBus', 'master', 'sfx': that bus
	bool bLoop = false;
	float Lp = 0.f;          // lp: a low-pass at this frequency (0: none)
	float From = 0.f;        // from: seconds into the recording
	TOptional<float> Dur;    // dur: only this long of it
	TSharedPtr<FS47AudioNode> DestNode; // dest: a node of the graph (wins over Dest)
};

// what audio.play returns: the source and its gain (both unset when nothing played)
struct FS47Play
{
	TSharedPtr<FS47BufferSourceNode> Src;
	TSharedPtr<FS47GainNode> Gain;
	TSharedPtr<FS47BiquadFilterNode> Filter;
	bool IsValid() const { return Src.IsValid(); }
	explicit operator bool() const { return Src.IsValid(); }
};

/** Read-only snapshot of a recording loop's actual audio graph (not an asset/component estimate). */
struct FS47LoopState
{
	bool bPlaying = false, bLoop = false;
	double Gain = 0, Rate = 0, LowPass = 0;
	TSharedPtr<const FS47AudioBuffer> Buffer;
};

// a line of a telephone call (core/phoneScripts.ts PhoneCue) and the timeline audio.phoneCall gives
struct FS47PhoneCue { FString Text; FString By; bool bAside = false; TOptional<float> Pause; };
struct FS47CallCue { float At = 0, Duration = 0; FString Text, By; bool bAside = false; };
struct FS47CallTimeline { float Duration = 0; TArray<FS47CallCue> Cues; };

// audio.phoneLine(): the handset's band, its input, its output gain and every node in it
struct FS47PhoneLine { TSharedPtr<FS47AudioNode> Input; TSharedPtr<FS47GainNode> Gain; TArray<TSharedPtr<FS47AudioNode>> Nodes; };
// audio.staticSrc(): the static of an AM set at night, looping and started; Out has the radios' level
struct FS47StaticSrc { TSharedPtr<FS47BufferSourceNode> Src; TSharedPtr<FS47AudioNode> Out; };
// audio.pressure(): the bought low bed, at gain 0 for the caller to raise; Stop(fade), 0 at once
struct FS47Pressure
{
	TSharedPtr<FS47GainNode> Gain;
	TFunction<void(float)> StopFn;
	void Stop(float Fade = 0.f) const { if (StopFn) StopFn(Fade); }
	explicit operator bool() const { return Gain.IsValid(); }
};

// The game's sounds: web/src/core/Audio.ts (AudioSys), ported onto the Web Audio of
// S47WebAudio.h and played through one synth component. Recordings are decoded into the context
// by their web names (phoneRing, thudSoft, stepConcrete0, lic:door_heavy, character:<id> ...) from the
// WAVE files Scripts/import-audio.sh writes to Content/Audio/Raw and Content/Licensed/Raw (with
// their index.json); the synthesised sounds are the same graphs as the web version's.
//
// Two sets of names: the first block takes Unreal positions (cm) and file names (thud_soft), as
// the prologue was written against; the rest is core/Audio.ts by its own names with positions in
// three.js terms. The first block now goes through the same graphs where the web version has the
// sound, and falls back to the imported sound assets (/Game/Licensed/Sfx, /Game/Audio/Sfx, Synth,
// Music, Radio) for names it does not have.
UCLASS()
class SIGNAL47_API US47Audio : public UObject
{
	GENERATED_BODY()

public:
	void Init(UWorld* InWorld);
	void Tick(float DeltaSeconds);
	virtual void BeginDestroy() override;

	// ---------- the prologue's names (Unreal positions, file names) ----------
	void Play(const FString& Name, float Gain = 1.f, const FVector& At = FVector::ZeroVector, float Rate = 1.f);
	// PLAY-31-34: whether a recording by this file name (radio_crackle_short) was found on disk, bought ones included
	bool HasRecording(const FString& Name) const { return ByFile.Contains(Name); }
	void Loop(const FString& Key, const FString& Name, float Gain = 1.f, const FVector& At = FVector::ZeroVector);
	void Stop(const FString& Key, float Fade = 0.05f); // stop(key, fade)
	void Pour(const FVector& At);
	void StartCarrier();
	void MonitorReceiver(const FS47Rx& Rx, const FS47Profile& Profile, const FString& SourceId=TEXT("receiver"), double Reception=1.,int32 TextureVersion=2);
	void MonitorReceiverRecording(const FString& SourceId,double Gain,double Bandwidth,double Quality,double Cursor,int32 TextureVersion=1);
	void ReceiverRecordingOff();
	void ReceiverMonitorOff();
	bool ReceiverMonitorOn() const { return bReceiverMonitor; }
	static bool ReceiverMonitorSelfTest(TArray<FString>& Lines);
	void SetCarrier(float Level, float PitchOffset, float StaticLevel);
	void SignalFrame(float Clarity, float Level); // the time is main.ts's t (US47Main::T)
	void SignalOff();
	// PT-DISHMOTOR-20261117: the made motor (a 58 Hz saw at 0.16 times Level) is asked for by name: Who's level, the loudest heard,
	// stopped when nobody wants it (StopMotors(nullptr): a reset, everyone's). MotorScene: the scenes' level, about the generator's
	// near level (0.032 RMS against its 0.033; at 1 it was 0.0845). MotorWanted and MotorStepWorth are pure (Freeform's SelfTest).
	static constexpr double MotorScene = 0.38, MotorStep = 0.01;
	void StartMotors(const TCHAR* Who, double Level = MotorScene);
	void MotorLevel(const TCHAR* Who, double Level);
	void StopMotors(const TCHAR* Who = nullptr);
	static double MotorWanted(const TMap<FString, double>& Want);
	static bool MotorStepWorth(double From, double To);
	void Boom(float Strength = 1.f, TSharedPtr<FS47AudioNode> Dest = nullptr, float When = 0.f);
	void HoldRoomTone(float Level, float Tau = 0.1f);
	void StartRoomTone();
	double FutureCall(); // the call from the future: its sounds in order, returns how long it is
	void AmRadio(bool bOn, const FVector& At);
	void AmRadioJam(bool bOn);

	// ---------- core/Audio.ts by its own names, positions in three.js terms ----------
	TSharedPtr<FS47AudioContext> Ctx;
	TSharedPtr<FS47GainNode> Master, SfxBus, Music, Amb, RadioBus; // master, sfx, music, amb, radioBus
	// INDOOR-QUIET-20261120: the outdoor bus (Dest "outdoor", into sfx through its own low-pass) and thunder's level, both turned down
	// by the building the listener is in (S47IndoorAudio::Apply)
	TSharedPtr<FS47GainNode> OutdoorBus, ThunderIndoor;
	TSharedPtr<FS47BiquadFilterNode> OutdoorLp;
	TMap<FString, TSharedPtr<FS47AudioBuffer>> Buf;
	float Volume = 0.8f;
	bool bReady = false;
	bool bCharacterVoices = true; // characterVoices (main.ts sets it from the settings). (KINSKI-READ-OUT: no kinskiCalls; the
	                              // old Kinski phone bank is retired, so a line without a character voice is a caption)
	TFunction<void()> OnPhoneCall;

	/** The bought sounds are in this build (the credits name them only then): BOUGHT_SFX. */
	bool BoughtSfx() const;
	// carrier: the receiver's tone once startCarrier() made it (the prologue's update asks for it)
	struct FCarrier { TSharedPtr<FS47OscillatorNode> Osc; TSharedPtr<FS47GainNode> Gain, Stat; TSharedPtr<FS47BiquadFilterNode> Filter; } Carrier;
	TSharedPtr<FS47AudioBuffer> CharacterBuffer(const FString& Voice, const FString& Text) const;
	bool PhonePlaying() const { return PhoneSession.IsValid(); }
	void SetVolume(float V);
	/** N1110 (dev, -S47ExportSounds): a shadow of Live for offline rendering: a fresh context at time zero with its own buses at Live's levels and Live's recordings. */
	static US47Audio* MakeOffline(const US47Audio& Live);
	float MusicLevel = 0.7f; // the music's own level (the pause menu), 0..1
	void SetMusic(float V);
	float RadioLevel = 1.f;  // the radios' own level (the pause menu), 0..1
	void SetRadio(float V);
	void Listener(const FVector& Pos, const FVector& Forward, const FVector& Up); // listener(cam)

	FS47Play Sfx(const FString& Name, const FS47Sound& O = FS47Sound());   // play(name, o)
	// (Unreal only) A microphone: told of every recording Sfx plays, with its options, while it is set (FS47Tape records with it).
	TFunction<void(const FString&, const FS47Sound&)> Tap;
	FString Or(const FString& Name, const FString& Old = FString()) const; // or(name, old)
	TSharedPtr<FS47AudioBuffer> Lic(const FString& Name) const;            // lic(name)
	/** FREE-SFX-20261117: a CC0 recording staged as Content/Audio/Raw/night/<Prefix><n>.wav (FS47Ambience::NightClip, one of them at random),
	 *  kept as night:<Prefix> and named for Sfx/LoopSfx; Old when this build has none (the public repository has no audio). */
	FString Recorded(const FString& Prefix, const FString& Old = FString());
	FS47Play LoopSfx(const FString& Key, const FString& Name, const FS47Sound& O = FS47Sound()); // loop(key, name, o)

	TOptional<FS47StaticSrc> StaticSrc();
	FS47Pressure Pressure();
	void Pressure(bool bOn); // (the framework's stand-in: a bed of its own raised to 1, or let go)
	float RoomToneHeld() const;
	void SignalFrame(float Clarity, float Level, double T);
	TSharedPtr<FS47AudioBuffer> NoiseBuffer() const { return Ctx.IsValid() ? Noise : nullptr; }
	// Unstarted shared noise source for spatial environmental electrical sound.
	TSharedRef<FS47BufferSourceNode> NoiseSrc(bool bBrown = false, bool bLoop = true);
	TSharedPtr<FS47AudioNode> Spatial(const FVector& At, float Ref = 1.f, TSharedPtr<FS47AudioNode> Dest = nullptr); // spatial(at, ref, dest)
	void Spatial(const FString& Name, const FVector& At, float Ref = 1.f); // a recording played there

	void AmRadioThree(TOptional<FVector> At); // amRadio(at | null)
	bool RadioOn() const { return Am.Out.IsValid(); }
	FVector AmRadioPosition() const { return Am.At; }
	void Beep(float Freq = 1200.f, float Dur = 0.08f, float Gain = 0.12f, float When = 0.f, const FString& Type = TEXT("square"), TSharedPtr<FS47AudioNode> Dest = nullptr); // FIRSTHOUR-20261122: Dest (the truck radio's speaker, RadioIn); unset: the effects bus as before
	void HoldThunder(float Level);
	void Thunder(float Strength = 0.6f);
	void Gasp(float When = 0.f);
	void Gasp(TSharedPtr<FS47AudioNode> Dest, float When = 0.f);
	void PourThree(TOptional<FVector> At = {});
	void TvHiss(TOptional<FVector> At);
	FS47PhoneLine PhoneLine();
	void CallLine(float Secs);
	TOptional<FS47CallTimeline> PhoneCall(const TArray<FS47PhoneCue>& Lines, float Lead = 0.3f, float Gap = 0.45f);
	TSharedPtr<FS47AudioBuffer> LineBuffer(const FString& By, const FString& Text) const;
	void StopPhoneCalls();
	// NUMBER-CALL-20261117: Dest (default the effects bus) and Made (the oscillators, so that a hang-up can stop them) for a call on the handset
	float Dial(const FString& Number, float Start = 0.f, TSharedPtr<FS47AudioNode> Dest = nullptr, TArray<TSharedPtr<FS47ScheduledSourceNode>>* Made = nullptr); // seconds the dialling takes (from now, Start included)
	float Ringback(int32 Times, float Start = 0.f, TSharedPtr<FS47AudioNode> Dest = nullptr, TArray<TSharedPtr<FS47ScheduledSourceNode>>* Made = nullptr); // seconds
	void Hum(const FString& Key, const FVector& At, float Gain = 0.05f, float Base = 60.f);
	void StopHums();
	void HumLevel(float K, float Tau = 0.08f);
	// EASTWING-SOUND-20261120: one hum's own level (a tube's hum follows its flicker level K; a fridge's compressor cycles), under HumLevel's K.
	void HumGainTo(const FString& Key, float Gain, float Tau = 0.08f);
	float HumGainOf(const FString& Key) const { const float* G = HumGain.Find(Key); return G ? *G : -1.f; }
	// The yard's building (the east wing): how far shut in the listener is (FS47Ambience::SetEnclosure), and the room's own sound: two
	// small tanks of echoes off the walls on everything the effects bus carries (steps, doors, switches, whatever is in the room),
	// a short hard one and a longer one, each at its send. Both 0: the open air, as before.
	void SetEnclosure(float Shut, float Tau = 0.35f);
	void SetRoomVerb(float Short, float Long, float Tau = 0.25f);
	float RoomVerbShort() const { return VerbWant[0]; }
	float RoomVerbLong() const { return VerbWant[1]; }
	float HumHeld() const { return HumK; }
	void RelayClack(const FVector& At, bool bThrough);
	void Contactor(const FVector& At, float Gain = 1.f);
	void PowerDown(const FVector& At);
	void PowerUp(const FVector& At);
	void TelexMotor(TOptional<FVector> At);
	void TypeBar(const FVector& At, bool bCr = false, float Flat = 0.f); // Flat > 0: not placed, at this level (the HUD's location card)
	void Radio(TOptional<FVector> At, float Level = 0.06f);
	void RadioVoice(float Secs, float When = 0.f);
	void CabRadio(const FString& Mode);      // 'talk' | 'carrier' | 'hiss' | 'line' | '' (null: off)
	// LOOP-R7B-20261116: what each mode mixes (talk, carrier, hiss, swell), so a test can read it. 'line' (Freeform's far channel
	// in the truck, FS47RadioTips::StepCab): the talk under its caption, no static and no swells (Tom 15 Nov: no white noise).
	struct FCabMix { double Talk = 0, Car = 0, Hiss = 0, Swell = 0; };
	static FCabMix CabMix(const FString& Mode);
	TSharedPtr<FS47AudioNode> RadioIn() const; // the cab speaker's input (null when the radio is off)
	void CabLevel(float K);
	void CabVoice(float Secs, float Formant);
	void CupDown(bool bThroughRadio = false);
	void CupDown(TSharedPtr<FS47AudioNode> Dest);
	void Silence(bool bOn);
	void SetSpace(const FString& InSpace);   // 'room' | 'yard' | 'lab'
	TSharedPtr<FS47Ambience> Night;          // night (core/ambience.ts), after StartNight
	void StartNight();
	struct FStepPick { FString Name; float Gain = 0.f; };
	FStepPick StepPick(const FString& Surface) const;
	void Step(const FString& Surface);       // a footstep on a surface ('tile' | 'concrete' | 'dirt' | 'wood' | 'carpet')
	float StepScale = 1.f;                   // SNEAK-20261108: softer while the player keeps low (AS47Walker::StepLoudness)
	void NightLife(float Dt, const FVector& At, double Clock = 0.0);
	void Far(const FString& Name, const FVector& At, float Gain, float Rate = 1.f);
	void DuckAll(float Seconds);

	// ---------- SOUND-SPACE-20261202: space and silence (sound audit, slice A) ----------
	// s47.audio.PreScareVacuum: the breath before a scare. The effects, the ambience and the music are pulled to VacuumDb (-30 dB)
	// for Seconds (held to 1.2..2.5 s), then the effects are back at once and Hit is called (it plays the scare into the silence);
	// the ambience and the music come back slowly after it. Returns the seconds until Hit. Off: no vacuum, Hit at once, 0 returned.
	// A scare's hit is the caller's (S47EncounterSound, the night's scenes): call this instead of DuckAll, or before the hit.
	float Vacuum(float Seconds, TFunction<void()> Hit = nullptr);
	static float VacuumSeconds(float Asked);
	static constexpr float VacuumDb = -30.f;
	bool InVacuum() const;
	// s47.audio.HushIndoors: the safety bed. Room tone (SARO's and each building's, S47RoomTone), the hums (the cabinets, the east
	// wing's tubes and fridge) pass through SafeAmb / SafeSfx (unity gain while nothing is near). A deep hush of the night
	// (FS47Ambience::Hush at or under SafetyDeep, the soundscape's "something is near", a visit at the door, the tape's hole) takes
	// them down with it: indoors the room's hum stops dead, which is the warning. Off: they never move (as before).
	TSharedPtr<FS47GainNode> SafeAmb, SafeSfx;
	static constexpr double SafetyDeep = 0.05;
	static bool SafetyHushWanted(double Secs, double Level, bool bOn);
	void SafetyHush(double Secs, double Level, double Tau, double BackTau);
	float SafetyLevel() const { return SafeAmb.IsValid() ? float(SafeAmb->Gain.Value()) : 1.f; }
	// s47.audio.RoomVerb: each of SARO's rooms (and the farm's barn) its own tail on the same two tanks SetRoomVerb has: the sends,
	// the tanks' size (delay lengths) and how bright the walls are. The larger of this and the east wing's SetRoomVerb is heard.
	struct FRoomVerb { float Short = 0.f, Long = 0.f, Size = 1.f, Bright = 1.f; };
	static FRoomVerb RoomVerbFor(const FString& Room); // "control", "corridor", "toilet", "records", "office", "lab", "motel", "barn", "saro"; else none
	// (taken once the listener has been in the room RoomDwell seconds; bNow: at once)
	void SetRoomVerbFor(const FString& Room, float Tau = 0.4f, bool bNow = false);
	static constexpr double RoomDwell = 0.5, VerbSwapSeconds = 0.3;
	const FString& RoomVerbRoom() const { return VerbRoomName; }
	// s47.audio.LowBeepBody: a sine beep under 80 Hz (a heartbeat) gets its 2nd and 3rd harmonics and a short low thump, so small
	// speakers (a TV, a laptop) carry it. Pure: whether this beep gets the body.
	static bool BeepBody(float Freq, const FString& Type, bool bOn);
	// s47.audio.CabSpace: the truck's cab is its own muffled space ("cab", S47Main): placed sounds further than CabNear from the ears
	// go through the outdoor bus at CabInterior (S47IndoorAudio); what is on or in the truck (a knock on the roof) stays clean.
	static constexpr double CabInterior = 0.75, CabNear = 3.5;
	static bool CabMuffles(const FString& InSpace, bool bOn, bool bPlaced, bool bDefaultDest, double DistToEar);
	// the cab's middle (three-space), set each frame while driving (S47IndoorAudio); unset: the distance is from the ears
	void SetCabCentre(TOptional<FVector> At) { CabCentre = At; }
	// the cvars (game thread)
	static bool HushIndoorsOn();
	static bool PreScareVacuumOn();
	static bool RearShadeOn();
	static bool RoomVerbOn();
	static bool CabSpaceOn();
	static bool LowBeepBodyOn();
	const FString& SpaceNow() const { return Space; }
	FVector EarAt() const { return Ear; }
	static bool SpaceSelfTest(TArray<FString>& Lines);

	// ---------- SOUND-MOOD-20261203: walls, dead air, the mix (sound audit items 1, 5, 10; S47Obstruct.cpp) ----------
	// s47.audio.Obstruct: every placed sound (a panner made by Panner/Spatial, not the outdoor bus) gets a low-pass and a gain after its
	// panner. Two line traces from the ears to it (straight, and 35 cm higher, over the furniture but under a door's lintel), re-tested every
	// ObstructRetest seconds, at most ObstructTracesPerTick traces a frame, cached per source: both blocked, it is behind a wall (800 Hz,
	// -8 dB); one blocked, something is in the way (3.5 kHz, -3 dB); none, open (no filter). Glided, never a click. A door shut has its
	// collision in the way; an open one has swung out of it. Off: no chain at all (the old graph).
	struct FObstructLook { float Cut = 24000.f; float Gain = 1.f; };
	static FObstructLook ObstructFor(int32 RaysBlocked); // 0 open, 1 partly, 2 behind a wall
	static constexpr int32 ObstructTracesPerTick = 8;
	static constexpr double ObstructRetest = 0.2, ObstructReach = 40.0, ObstructNear = 1.0, ObstructEndSlack = 0.6, ObstructRise = 0.35, ObstructTau = 0.07;
	int32 ObstructLive() const { return Obs.Num(); }
	// s47.audio.DeadAir: the world's beds (ambience, room tone, hums, tubes, the outdoor bus, music; never the radio bus: speech) through two gates
	// (AirAmb, AirSfx) that a dead air pulls to nothing for Seconds; the player's own steps and breath (the effects bus) stay.
	// FS47Soundscape plans and asks for it (S47Soundscape.cpp). Off: the gates never move (unity: the old mix).
	TSharedPtr<FS47GainNode> AirAmb, AirSfx;
	void DeadAir(double Seconds);
	void EndDeadAir(double Tau = 0.4);
	bool InDeadAir() const;
	static constexpr double DeadAirMin = 6.0, DeadAirMax = 15.0, DeadAirDown = 0.05, DeadAirBack = 1.2;
	// speech now (a phone call, the truck's radio talking, the radio voice): no dead air, and the mix keeps the ambience under it
	bool SpeechNow() const;
	// s47.audio.DynMix: the ambience ducked by loud effects (a sidechain from the levels Sfx and Boom already know) and held a little
	// under speech. (The master has no compressor; the workshop beds' one, -12 dB 8:1 with a 30 dB knee, hardly acts under 0 dBFS
	// and is left as it is: the self test shows its curve.)
	TSharedPtr<FS47GainNode> AmbDuck;
	static double DuckDbFor(double PeakAtEar); // 0 under DuckFrom, then down to -DuckMost dB
	static constexpr double DuckFrom = 0.25, DuckMost = 6.0, DuckSpeechDb = -3.0;
	void DuckAmb(double Db, double Hold);
	static bool ObstructOn();
	static bool DeadAirOn();
	static bool DynMixOn();
	static bool MoodSelfTest(TArray<FString>& Lines);
	static bool ShadeCutOk(); // the rear shade's rules (pure)
	void Shutter(const FString& Dest = FString(), float When = 0.f); // Dest: '' or 'radio'
	void Shutter(TSharedPtr<FS47AudioNode> Dest, float When = 0.f);
	void Servo(float Secs, TOptional<FVector> At = {});
	void Signature(float Gain = 0.5f);
	void Suspend(bool bOn);

	// text as the recordings are keyed (readAloud.ts normalizeReadingText)
	static FString NormalizeReadingText(const FString& Text);
	static bool SelfTest(TArray<FString>& Lines);
	// -S47AudioTour=<file.wav>: every sound in turn, rendered offline into a WAVE file (S47AudioTour.cpp)
	static void Tour(const FString& Path);
	// -S47AudioCompare=<dir>: graphs with known input rendered offline, to hold against a browser's (S47AudioTour.cpp)
	static void Compare(const FString& Dir);
	// Unreal sound workshop: reusable recording layers on the existing audio graph.
	// Banks can be prepared privately in Saved/AudioWorkshop; no automatic asset import.
	bool LoadSoundBank(const FString& Path, TArray<FString>& Errors);
	bool HasSoundRecipe(const FString& Name) const { return SoundRecipes.Contains(Name); }
	bool SoundMixPlaying(const FString& Key) const { return SoundMixes.Contains(Key); }
	TSharedPtr<FS47AudioBuffer> SoundSource(const FString& Name) const
	{ const FS47MixAsset* A = SoundBank.Find(Name); return A ? A->Buffer : nullptr; }
	// NOYT-ALL-20261130 (s47.audio.NoYtAll, default 1): the bank's YouTube-made sources are never loaded or played; CC0/public-domain
	// clips stand in (hum0, contactor0, nasa_saturn_bizarre), the title tape uses its synthetic fallback and the modem is made in code.
	static bool NoYtAll();
	static bool IsYtBankName(const FString& Name);                          // the one table of YouTube-made bank sources
	static const TArray<FString>& YtBankNames();
	static void NoYtSubstitute(TMap<FString, FS47MixAsset>& Bank);          // replaces contact/fluorescent_* with CC0 clips (or removes them)
	static bool NoYtDropsRecipe(const FS47MixRecipe& Recipe, const TMap<FString, FS47MixAsset>& Bank);
	static void NoYtFixRecipe(FS47MixRecipe& Recipe);
	static bool NoYtSelfTest(TArray<FString>& Lines);
	bool PlaySoundMix(const FString& Key, const FString& Recipe, ES47SoundUse Use,
		TArray<FString>& Errors, TSharedPtr<FS47AudioNode> Destination = nullptr);
	void SoundMixFrame(const FString& Key, double Clarity, double Interference, double Activity, double T);
	void StopSoundMix(const FString& Key, float Fade = 0.1f);
	// The modem sits at a place (the OPS PC): positioned there, and held down by the walls once the listener is out of that room.
	// Without a place it is the old room-less sound.
	void PcTransfer(double Seconds = 2.2, TOptional<FVector> At = TOptional<FVector>());
	void PcTransferAtOps(AS47Web* Web, double Seconds = 2.2);
	// T16-09: the modem stays in its room (walls when the listener is out, and stopped once well out). Offline.
	static bool TransferSelfTest(TArray<FString>& Lines);
	static bool RenderSoundWorkshop(const FString& BankPath);
	// Menu tape texture is independent of music and follows the SFX/menu level.
	void TitleTexture(bool bOn);
	void TitleTextureFrame(double T);
	bool TitleTextureOn() const { return bTitleTexture; }
	static bool TitleTextureSelfTest(TArray<FString>& Lines);

	// ---------- drive/engineSound.ts (FS47EngineSound) ----------
	// A loop's level now (the engine's recordings, mixed by rpm each frame): volume, playback rate,
	// and a low-pass in Hz (0: none).
	void LoopLevel(const FString& Key, float Gain, float Rate, float LowPass = 0.f);
	TOptional<FS47LoopState> InspectLoop(const FString& Key) const;
	float Duration(const FString& Name);     // a recording's length in seconds (0 when it is missing)
	// The truck's sounds made with Web Audio nodes in the web version, by EngineSound's own names
	// (silent stand-ins until the procedural sound is in, S47AudioWeb.cpp):
	void EngineBus(float Level, float Rumble, float RumbleFreq); // each frame: the truck's level, the band-passed rumble's gain and centre
	void EngineTyres(const FString& Surface, float Speed);       // each frame: rolling noise, gravel crunch, dirt rumble, wind (tyres)
	void EngineCough(float K);                                   // a misfire's dull pop in the exhaust (cough)
	void EngineCrank(float Secs);                                // the starter turning the dead engine over (crank)
	void EngineRattle(float Speed);                              // a cattle guard under both axles (rattle)
	void EngineThump(float Speed);                               // a knock against a post or a fence (thump)
	void EngineStop(float After);                                // the truck's own layers fade and stop (stop)

private:
	bool bReceiverMonitor = false;
 struct FReceiverTextureGraph
 {
  FString Id;
  TSharedPtr<FS47BufferSourceNode> Source, Noise;
  TSharedPtr<FS47GainNode> SignalGain, NoiseGain;
  TSharedPtr<FS47BiquadFilterNode> Filter;
  double Started=0, Offset=0;
  int32 Version=1;
 };
 FReceiverTextureGraph ReceiverTexture;
 FReceiverTextureGraph ReceiverTape;
 void ReceiverTextureFrame(FReceiverTextureGraph& Graph,const FString& Id,double Gain,double Bandwidth,double Quality,double Offset=-1,int32 TextureVersion=1,double SignalMul=1.,double NoiseMul=1.);
	int64 ReceiverStationSlot=-1;
 void ReceiverTextureStop(FReceiverTextureGraph& Graph);
 TMap<FString,TSharedPtr<FS47AudioBuffer>> ReceiverBuffers;
	bool bTitleTexture = false, bTitlePrivateMix = false;
	struct FTitleTexture
	{
		TSharedPtr<FS47GainNode> Out, Gate, Hiss;
		TArray<TSharedPtr<FS47ScheduledSourceNode>> Sources;
	} TitleTape;
	TMap<FString, FS47MixAsset> SoundBank;
	TMap<FString, FS47MixRecipe> SoundRecipes;
	TMap<FString, TSharedPtr<FS47SoundMixer>> SoundMixes;
	uint64 TransferSerial = 0;
	TSharedPtr<FS47GainNode> TransferWalls;        // quieter when the listener is not in the control room
	TSharedPtr<FS47BiquadFilterNode> TransferLp;   // and duller
	bool bTransferHere = false;
	TSharedPtr<FS47GainNode> TransferSynthOut;                       // NOYT-ALL-20261130: the made modem handshake (no bank recording)
	TArray<TSharedPtr<FS47ScheduledSourceNode>> TransferSynth;
	void StartTransferSynth(const TSharedPtr<FS47AudioNode>& Dest, double Seconds);
	void StopTransferSynth(float Fade);
	double TransferOutSince = -1;                  // T16-09: when the listener left the control room with the modem on
	void StepTransferWalls(const FVector& Eye);
public:
	static bool InControlRoom(const FVector& EyeThree); // (public: the calm night's tube wear asks the same question, S47Calm.cpp)
private:
	TWeakObjectPtr<UWorld> World;
	UPROPERTY() TObjectPtr<US47Synth> Synth;
	UPROPERTY() TObjectPtr<AActor> SynthHost;
	UPROPERTY() TMap<FString, TObjectPtr<USoundBase>> Cache;
	UPROPERTY() TMap<FString, TObjectPtr<UAudioComponent>> AssetLoops;
	TSet<FString> Missing;
	USoundBase* Find(const FString& Name);
	UAudioComponent* LoopComponent(const FString& Key, const FString& Name, float Gain, const FVector& At, bool b2D);

	// the recordings' index (Content/Audio/Raw/index.json, Content/Licensed/Raw/index.json)
	TMap<FString, FString> ByFile;           // file name (thud_soft) -> web name (thudSoft), the bought ones first
	TMap<FString, TMap<FString, FString>> CharacterKeys; // voice -> normalised text -> character:<id>
	void DecodeAll();
	void Unlock(bool bWithSynth, bool bDecode = true); // preload() and unlock(): the context, the buses, the noise, the recordings
	TSharedPtr<FS47AudioBuffer> MakeNoise(bool bBrown) const;
	TSharedRef<FS47PannerNode> Panner(const FVector& Pos, double Ref = 1.2, TSharedPtr<FS47AudioNode> Dest = nullptr);
	TSharedPtr<FS47AudioNode> BusNamed(const FString& Name) const;

	TSharedPtr<FS47AudioBuffer> Noise, Brown;
	TMap<FString, FS47Play> Loops;
	TSharedPtr<FS47SignalVoice> Signal;
	TSharedPtr<FS47GainNode> RoomTone, ToneHold, ThunderBus;
	struct FMotor { TSharedPtr<FS47GainNode> Gain; TSharedPtr<FS47OscillatorNode> Osc; } Motor;
	TMap<FString, double> MotorWant; double MotorNow = -1; void ApplyMotors();
	struct FAm { FVector At=FVector::ZeroVector; TSharedPtr<FS47GainNode> Out, MusicGain, Hiss; TFunction<void()> Stop; } Am;
	struct FTv { TSharedPtr<FS47BufferSourceNode> Src; TSharedPtr<FS47GainNode> Gain; } Tv;
	struct FPhoneSession { TArray<TSharedPtr<FS47ScheduledSourceNode>> Sources; TArray<TSharedPtr<FS47AudioNode>> Nodes; };
	TSharedPtr<FPhoneSession> PhoneSession;
	TMap<FString, TSharedPtr<FS47GainNode>> Hums;
	TMap<FString, float> HumGain;
	TSharedPtr<FS47GainNode> VerbSend[2]; float VerbWant[2] = { 0.f, 0.f }; // EASTWING-SOUND-20261120
	// SOUND-SPACE-20261202: the tanks' parts (their size and brightness are the room's), the room's own sends, and what is applied
	TSharedPtr<FS47DelayNode> VerbDelay[2][4]; TSharedPtr<FS47BiquadFilterNode> VerbLp[2][4]; TSharedPtr<FS47GainNode> VerbFeed[2][4], VerbWet[2][4];
	double VerbSizeNow = 1.0, VerbBrightNow = 1.0, VerbPendingSince = 0.0; bool bVerbSwapping = false; FString VerbPendingRoom;
	void VerbShapeWanted(double& Size, double& Bright) const;
	void FinishVerbSwap();
	float VerbRoom[2] = { 0.f, 0.f }, VerbApplied[2] = { 0.f, 0.f }; FRoomVerb VerbShape; FString VerbRoomName;
	void BuildVerb();
	void ApplyVerb(float Tau);
	FVector Ear = FVector::ZeroVector;
	TOptional<FVector> CabCentre;
	double VacuumUntil = -1.0; uint32 VacuumSerial = 0;
	TArray<TFunction<void()>> VacuumHits;   // the hits waiting for the vacuum's end
	bool bSilenced = false; double DuckUntil = -1.0; // what Silence and DuckAll hold the buses at (a vacuum's end goes back to it)
	double BusWant(int32 Bus) const;         // 0 effects, 1 ambience, 2 music
	void EndVacuum(uint32 Serial);
	int8 BeepBodyTest = -1; // the self test's override of s47.audio.LowBeepBody (-1: the cvar)
	// SOUND-MOOD-20261203 (S47Obstruct.cpp): the placed sounds' wall chains, and how they are tested
	struct FObs
	{
		TWeakPtr<FS47PannerNode> P; TWeakPtr<FS47BiquadFilterNode> Lp; TWeakPtr<FS47GainNode> G;
		FVector At = FVector::ZeroVector; double Next = 0.0; int8 Rays = 0;
	};
	TArray<FObs> Obs;
	int32 ObsCursor = 0, ObsBudget = ObstructTracesPerTick;
	double ObsClock = 0.0;
	int8 ObstructTest = -1;                                             // the self test's override of s47.audio.Obstruct
	TFunction<int32(const FVector& Ear, const FVector& At)> ObstructProbe; // the self test's walls (unset: the world's traces)
	int32 ProbeRays(const FVector& At);                                 // 0..2 rays blocked; -1 not tested (no world, too near or far)
	void AttachObstruct(const TSharedRef<FS47PannerNode>& P, const FVector& At, TSharedPtr<FS47AudioNode>& Dest);
	void ApplyObstruct(FObs& O, int32 Rays, bool bNow);
	void StepObstruct(double Dt);
	double DeadUntil = -1.0, AmbDuckUntil = -1.0, AmbDuckDb = 0.0, SpeechDuckIn = 0.0;
	struct FPeak { TWeakPtr<FS47AudioBuffer> Buf; float Peak = 0.f; };
	TMap<const FS47AudioBuffer*, FPeak> PeakOf; // (checked against the weak pointer: an address reused is measured again)
	float BufferPeak(const TSharedPtr<FS47AudioBuffer>& B);
	void DuckForSfx(const TSharedPtr<FS47AudioBuffer>& B, const FS47Sound& O);
	friend class FS47EastWingSound;
	friend class FS47FreeformInWorldTest; // Inspect the live Freeform graph without changing the mix.
	friend struct FS47IndoorAudioTestAccess; // INDOOR-QUIET-20261120: its self test sounds an offline audio (S47IndoorAudio.cpp)
	TMap<FString, TArray<TSharedPtr<FS47OscillatorNode>>> HumSources;
	TArray<double> ThunderEnds; // FREE-SFX-20261117: when the recorded rolls sounding now end (at most two at once)
	TMap<FString, TSharedPtr<FS47BufferSourceNode>> HumRecorded; // FREE-SFX-20261117: Hum's recorded fallback (Raw/night/hum0)
	float HumK = 1.f;
	struct FTelex { TSharedPtr<FS47GainNode> G; TFunction<void()> Stop; } TelexRun;
	struct FRadioNodes { TSharedPtr<FS47GainNode> Out, Voice; TFunction<void()> Stop; } RadioNodes;
	struct FCab { TSharedPtr<FS47GainNode> Out; TSharedPtr<FS47AudioNode> Spk; TSharedPtr<FS47GainNode> Talk, Car, Hiss, Swell; TFunction<void()> Stop; } Cab;
	FString Space = TEXT("room");
	FString LastStep;
	FS47Pressure PressureBed;
};
