#pragma once

#include "CoreMinimal.h"
#include "S47WebAudio.h"

// web/src/core/ambience.ts. The desert outside, low and never the same for long (Tom, 5 October:
// the sounds outside should vary a little, quietly, so it is not the same sound all the time).
//
//   wind      the recording, its level and pitch wandering, under a synthesised wind whose
//             colour wanders too, with gusts now and then and calm spells
//   crickets  the recording, faint, and a few single crickets around the listener, each
//             with its own pitch, place and pace. They chirp slower as the night cools
//             (about 13 C at midnight, 6 C at dawn) and fall silent towards dawn.
//   events    far off and rare: an owl, a dog at a ranch, a gust in the scrub (recordings);
//             a poorwill, coyotes, a freight train's horn on the line to Roswell, a truck on
//             the highway, and birds when the sky greys (made here).
//   mood      how much is going on: it wanders every minute or two, and now and then the
//             night goes almost quiet for a while.
//   breath    once, the first time out into the yard in chapter one (02:16; FORSLAG.md, 20
//             October, small change 1, "the yard holds its breath"): nothing at all, not the
//             wind, not a cricket; then the crickets come back one at a time and the wind under
//             them, over 47 s. It is the plain night's (story/curve.ts), not one of the night's
//             events: nothing waits for it, and the curve's thinning takes over where it ends.
//   still     the morning holds its breath (story/morningHolds.ts): everything out here stops at
//             once, birds and all, and back() lets it come again, a bird first.
//   window    in the diner at dawn the birds come in through the glass (0..1): above the walls'
//             low-pass, faint, the rest of the desert as it is indoors.
//
// Everything goes through one outdoor level and a low-pass: indoors the walls take the top
// off and most of the level, in the cab the engine covers it. Nothing here answers the player.
// Positions are three.js metres.

class SIGNAL47_API FS47Ambience
{
public:
	FS47Ambience(const TSharedRef<FS47AudioContext>& InCtx, const TSharedPtr<FS47AudioNode>& Dest, const TMap<FString, TSharedPtr<FS47AudioBuffer>>& InBuf,
		const TSharedPtr<FS47AudioBuffer>& InNoise, const TSharedPtr<FS47AudioBuffer>& InBrown);

	/** The birds through the diner's windows, 0..1 (main.ts: in the diner, indoors). */
	double Window = 0;
	/** How far the night has thinned out, 0..1 (story/curve.ts, its build): the crickets drop out one
	 *  by one and the far-off life comes less often, as if something were listening. Back at 0 they
	 *  come back the same way. */
	double Thin = 0;

	/** The night goes quiet for a few seconds, the crickets and the wind together, and comes back
	 *  slowly (core/calls.ts: before something out in the dark). tau and back: how fast it goes to
	 *  level and comes back (about a third of each in seconds: story/abduction.ts starts the
	 *  crickets again all at once). */
	void Hush(double Secs, double Level = 0.08, double Tau = 0.35, double BackTau = 2.2);
	/** N1110 (pace, pure): a new hush while one is held only extends it: the later end, the lower level. Remaining: seconds left of the held
	 *  hush (0 or less: none held). */
	static void MergeHush(double Remaining, double HeldLevel, double Secs, double Level, double& OutSecs, double& OutLevel);
	/** SOUND-SPACE-20261202 (s47.audio.HushIndoors): told of every hush as merged (seconds, level, tau, back tau; 0 and 1: let go), so the
	 *  indoor safety bed can go with it (US47Audio::SafetyHush). */
	TFunction<void(double Secs, double Level, double Tau, double BackTau)> OnHush;
	/** SOUND-SPACE-20261202 (pure): whether the far-off life (owls, dogs, gusts far off) plays in this space: not while driving ("lab", "cab"). */
	static bool FarLifeIn(const FString& InSpace);
	/** The yard holds its breath (the first time out, chapter one): at once nothing at all; then the
	 *  crickets one at a time, the wind coming up under them, and the crickets' bed last, all back by
	 *  `secs`. Then the night as it was, thinned as the curve has it (`thin`). */
	void Breath(double Secs = 47);
	/** PASS-CURVE-20261203 (s47.night.PassCurve, S47PassCurve.h): the insects alone (the crickets' bed and the single crickets, not
	 *  the wind or the far-off life) at this level, 0..1, gliding there with time constant Tau; Level 1 with Tau 0 puts the gain back at
	 *  exactly 1, with nothing left scheduled. At 1 (as it is built) the path is as before. */
	void SetInsects(double Level, double Tau);
	double InsectLevel() const;
	/** The morning holds its breath (story/morningHolds.ts): at once nothing at all out here, no
	 *  bird, no wind, nothing far off, until back(). */
	void Still();
	/** And it lets go: the desert back over a few seconds, and a bird `bird` seconds from now, the
	 *  first one; the others as before. */
	void Back(double Bird = 0.4);
	/** Held still now (tests). */
	bool IsStill() const { return bStilled; }
	/** How many birds have called so far (tests). */
	int32 Birds = 0;
	/** The breath is held now (tests): how far into it, and how many crickets are back. */
	struct FBreathing { double T = 0, Len = 0; int32 Back = 0, Of = 0; };
	TOptional<FBreathing> Breathing() const;
	/** Single crickets chirping now, near the listener (tests). */
	/** Circadian regression checks for the extended evening and restored daily clocks. */
	static bool SelfTest(TArray<FString>& Lines);

	/** Where the listener is: outside, indoors (muffled) or in the cab (under the engine). */
	void SetSpace(const FString& InSpace);
	/** EASTWING-SOUND-20261120: a building the listener stands in while the space is still the yard's (the east wing: its doors stand
	 *  open or shut by degrees). Shut 0: the open air; 1: every door shut, the desert as through SARO's walls. Tau: the crossfade. */
	void SetEnclosure(double Shut, double Tau = 0.35);
	double Enclosure() const { return Shut; }
	/** The desert's level and its low-pass for a space and an enclosure (pure; SetSpace and SetEnclosure go by it). */
	static void Through(const FString& InSpace, double InShut, double& Level, double& Cut);
	/** Every frame while a night runs. clock: the night's clock in seconds (it may run past 24 h). */
	void Update(double Dt, const FVector& At, double Clock);
	/** A recording far off in a random direction: panned, quiet and dull with distance. */
	void Far(const FString& Name, const FVector& At, double Gain, double Rate = 1);

	// ---------- Freeform: sounds from real places (SOUNDSCAPE-20261108, FS47Soundscape and FS47Animals) ----------
	/** The night's own deep quiet spells (a mood of 0.08 now and then). Freeform keeps them too since the M2 critic (FS47Soundscape::Hook):
	 *  a lull in the crickets is ordinary out here, so a silence is never a sure sign. Kept as a switch for a mode that wants them out. */
	bool bQuietSpells = true;
	// ---------- WEATHER-20261108: the day's weather (S47Weather::Live, Freeform only; read each frame in Update) ----------
	// A strong wind roars under the night's own and gusts more often, sand hisses in it, a shower ticks a few drops; under a strong wind
	// the crickets go quiet and the far-off ones come less often and are harder to hear (it covers what would warn you).
	// M5 critic 3: indoors and in the cab the weather has its own sounds, not the desert's through the wall: the building's low roar and
	// a window pane rattling in the gusts, a rush against the cab, sand ticking on the glass, a shower on the roof (the shelter bus, past
	// the wall's low-pass). Nothing of it in the open, where the desert's own is all there.
	/** Drops ticked so far, panes rattled, grains on the glass (tests, F10). */
	int32 Drops = 0, Rattles = 0, Grains = 0;
	double StormLevel() const { return StormWant; }
	// ---------- WIND-REAL-20261127 (Tom 27 Nov: the wind's hiss too loud and too constant; s47.audio.WindReal, 0 the old) ----------
	// A desert night's wind is mostly still: long lulls where the wind all but stops and the small sounds carry, a breeze well under
	// the old steady bed, and the wind arriving in gusts that swell and die over 5 to 20 s and carry the hiss. The recorded and the made
	// wind go through one bus (Breeze) that keeps these spells; the storm's roar and the sand's hiss are not on it, and a windy day holds
	// the breeze up and has no lulls. Indoors and in the cab all of it goes through the walls as before.
	enum class EWindSpell : uint8 { Lull, Breeze, Gust };
	/** The Breeze bus's level for a spell (Gust: its crest) at a storm of 0 to 1; 1 is the old steady wind (pure). */
	static double WindSpellLevel(EWindSpell Spell, double Storm);
	/** How likely a breeze dies away to a lull when it ends: often on a still night, hardly at all in a strong wind (pure). */
	static double LullChance(double Storm);
	/** The Breeze bus's level now (1 with s47.audio.WindReal 0): what else out there that follows the wind goes by (the farm's wind). */
	double WindBreeze() const;
	EWindSpell WindSpell() const { return Spell; }
	/** The shelter bus's steady level for a storm (0 to 1) indoors (bCab: the cab or the photo lab, a rush against the body as well). */
	static double ShelterStorm(double Storm, bool bCab);
	/** Where the far-off ones come from, asked as each falls due ("coyote", "dog", "owl", "train"). Unset: from anywhere, as in the
	 *  Story. Set and false: none of that kind can be heard from here now, and it is left out. OutAt is three-space. */
	TFunction<bool(const FString& Kind, const FVector& Listener, FVector& OutAt)> PlaceFor;
	/** A recording from a place out in the desert, through everything the night's own sounds go through (the hush, the walls'
	 *  low-pass, the morning's stillness). Gain is as heard Near metres off; further away it falls off and grows duller as it goes.
	 *  The source, to cut it short (a dog that stops in the middle of a bark); null when there is no such recording. */
	TSharedPtr<FS47BufferSourceNode> PlayAt(const FString& Name, const FVector& Listener, const FVector& Where, double Gain, double Pitch = 1, double Near = 40, double When = 0);
	TSharedPtr<FS47BufferSourceNode> PlayBufferAt(const TSharedPtr<FS47AudioBuffer>& Rec, const FVector& Listener, const FVector& Where, double Gain, double Pitch = 1, double Near = 40, double When = 0);
	/** Made here, from a place: coyotes; the windmill's slow creak and the pump rod's knock; a covey of quail going up; a dog's whine. */
	void CoyotesFrom(const FVector& Listener, const FVector& Where);
	/** WORLD-LIFE-20261114: where the last coyotes from a place were heard from (three-space; zero: none yet). S47WildLife's eyes look that way. */
	FVector CoyotesLastAt = FVector::ZeroVector;
	void TrainAt(const FVector& Listener, const FVector& Where);
	void MillCreak(const FVector& Listener, const FVector& Where, double Strength);
	void Whirr(const FVector& Listener, const FVector& Where, double Strength);
	void Whine(const FVector& Listener, const FVector& Where);
	/** The wind in the wires, at the nearest point of a line: a held loop, Level 0 to 1 (0: none). Every frame while it is wanted. */
	void Wires(const FVector& Where, double Level);
	double WiresLevel() const { return WireWant; }
	/** INDOOR-QUIET-20261120: how far inside a building the listener is, 0..1 (S47IndoorAudio): the whole outdoor path goes down
	 *  to silence and loses its top, the storm's wind on the building with it; Tau the time constant in seconds. */
	void SetIndoor(double Interior, double Tau = 0.03);
	double Interior() const { return Indoor; }
	/** The building's level on the outdoor path now (1 out .. 0 shut in), and the whole outdoor path's level (tests, F10). */
	double IndoorGain() const;
	double ThroughLevel() const;
	/** 1 while the night is open, near 0 under a hush (the animals, the tests). */
	double Openness() const;
	/** Freeform's recorded night (Tools/nightsounds, CC0 from Freesound, KILDER.md there): one of Content/Audio/Raw/night/
	 *  <Prefix>0.wav, <Prefix>1.wav ... at random ("coyote", "train", "mill", "wires", "flush"). Null when this build has none:
	 *  the sound is then made here, as before. Read once and kept. */
	static TSharedPtr<FS47AudioBuffer> NightClip(const FString& Prefix);
	/** NOYT-HUM-20261127 (s47.audio.NoYtHum, default 1): the bank's "electrical_hum" was made from a YouTube reference, so it is not played; the CC0 hum is used (orbhum0, Freesound 534846; Hum(): the transformer hum0, Freesound 453445). 0 = the old bank hum. */
	static bool NoYtHum();
	/** The same, that one of them (Index modulo how many there are): FREE-SFX-20261117, the Geiger counter's four counts. */
	static TSharedPtr<FS47AudioBuffer> NightClipAt(const FString& Prefix, int32 Index);
	/** How many of the far-off ones have been heard, by kind, since the night began (tests, F10). */
	int32 FarHeard(const FString& Kind) const { return FarCounts.FindRef(Kind); }
	/** N-59 DUSK-TRAIL-20261205: a gust now, as the wind's own (Gust), from outside (the wind taking the claw prints at the rock). */
	void GustNow();

private:
	/** A value that wanders: now and then it picks a new target and an AudioParam drifts there. */
	struct FDrift
	{
		FDrift(FS47AudioParam& InParam, double InLo, double InHi, double Every0, double Every1, double Tau0, double Tau1);
		void Step(double Dt, double Now, double Scale = 1);
		double Next = 0, Value = 0;
		FS47AudioParam* Param = nullptr;
		double Lo = 0, Hi = 0, Every[2] = { 0, 0 }, Tau[2] = { 0, 0 };
	};
	/** One cricket in the grass: a pure tone in short pulses, three or four to a chirp. */
	struct FCricket
	{
		FCricket(const TSharedRef<FS47AudioContext>& InCtx, const TSharedPtr<FS47AudioNode>& Dest, const FVector& At);
		/** Chirps for the next half second, at `rate` chirps a second. */
		void Schedule(double Rate);
		void Fade(double Secs);
		TSharedRef<FS47AudioContext> Ctx;
		TSharedPtr<FS47OscillatorNode> Osc;
		TSharedPtr<FS47GainNode> Env, Vol;
		TSharedPtr<FS47PannerNode> Pan;
		double Next = 0;
		int32 Pulses = 3;
		double Pace = 1;
		FVector Pos = FVector::ZeroVector;
		double Level = 1;
		bool bDying = false;
		TSharedRef<bool> bGone = MakeShared<bool>(false);
	};

	TSharedRef<FS47AudioContext> Ctx;
	const TMap<FString, TSharedPtr<FS47AudioBuffer>>* Buf = nullptr;
	TSharedPtr<FS47AudioBuffer> Noise, Brown;
	TSharedPtr<FS47GainNode> Out, Quiet;
	TSharedPtr<FS47BiquadFilterNode> Lp;
	struct FWindRec { TSharedPtr<FS47BufferSourceNode> Src; TSharedPtr<FS47GainNode> Gain; TUniquePtr<FDrift> Level; double Rate = 1, RateNext = 0; };
	TOptional<FWindRec> WindRec;
	struct FWind { TSharedPtr<FS47GainNode> Gain; TSharedPtr<FS47BiquadFilterNode> Bp; TUniquePtr<FDrift> Level, Colour; } Wind;
	struct FBugRec { TSharedPtr<FS47BufferSourceNode> Src; TSharedPtr<FS47GainNode> Gain; TUniquePtr<FDrift> Level; };
	TOptional<FBugRec> BugRec;
	TArray<TSharedPtr<FCricket>> Crickets;
	// the breath (breath()): the wind and the crickets' bed each on a gate of their own, so the
	// single crickets can come back one by one over the quiet
	TSharedPtr<FS47GainNode> WindIn, BedIn;
	// PASS-CURVE-20261203: the insects' own level (the bed and the single crickets go through it into Out; 1 unless a pass is over)
	TSharedPtr<FS47GainNode> Insects;
	struct FHeld { double T = 0, Len = 0; TArray<double> Cues; int32 N = 0; };
	TOptional<FHeld> Held;
	double HushUntil = 0, HushLevel = 1; // N1110 (pace): the audio clock the held hush ends, and its level
	// still() and the window: a gate after everything, and the birds on a bus of their own that also
	// goes past the walls' low-pass, through the glass
	TSharedPtr<FS47GainNode> Gate, BirdBus, Win;
	// INDOOR-QUIET-20261120: the building the listener is in, on the outdoor path and on the storm's wind in the shelter bus
	TSharedPtr<FS47GainNode> IndoorG, ShelterWind;
	TSharedPtr<FS47BiquadFilterNode> IndoorLp;
	double Indoor = 0;
	bool bIndoorOn = true;
	static double WinLevel();
	double ShelterWant() const;
	bool UnderRoof() const;
	double WinK = -1;
	bool bStilled = false;
	struct FTimes { double Gust, Life, Poorwill, Coyote, Train, Truck, Birds, Mood, Bugs; } T;
	double Mood = 0.7;
	FString Space = TEXT("room");
	double Shut = 0;

	TSharedRef<FS47GainNode> Distant(const FVector& At, double D, double Gain, double Cut, TOptional<double> Bearing = {}, TSharedPtr<FS47AudioNode> Dest = nullptr);
	TSharedRef<FS47GainNode> Echo(const TSharedPtr<FS47AudioNode>& Into, double Delay = 0.22, double FbGain = 0.35);
	void Note(const TSharedPtr<FS47AudioNode>& Dest, double At, double Len, double F0, double F1, double Peak, double Harm = 0.12);
	void Gust();
	void Poorwill(const FVector& At);
	void Coyotes(const FVector& At, TOptional<double> Bearing = {}, TOptional<double> Dist = {});
	void Train(const FVector& At, TOptional<double> Bearing = {});
	/** Bearing and flat distance from the listener to a place, in Distant's terms. */
	static void Toward(const FVector& Listener, const FVector& Where, double& OutBearing, double& OutDist);
	/** A placed node into the night's own path: gain, a low-pass by distance, a panner at Where. */
	TSharedRef<FS47GainNode> Placed(const FVector& Listener, const FVector& Where, double Gain, double Near, double Life);
	TMap<FString, int32> FarCounts;
	// the wires' loop
	struct FWireLoop { TSharedPtr<FS47GainNode> Gain; TSharedPtr<FS47PannerNode> Pan; TArray<TSharedPtr<FS47OscillatorNode>> Tones; TArray<double> Base; TSharedPtr<FS47BiquadFilterNode> Whistle; TSharedPtr<FS47BufferSourceNode> Hiss; double Retune = 0; };
	TOptional<FWireLoop> WireLoop;
	double WireWant = 0;
	void Truck();
	void Meadowlark(const FVector& At);
	void Lark(const FVector& At);
	// the weather's: a low roar for a strong wind, a hiss for the sand in it, a drop now and then in a shower
	TSharedPtr<FS47GainNode> StormGain, SandGain;
	double StormWant = 0, SandWant = 0, DropIn = 0;
	// the shelter's: its own way out past the wall's low-pass (0 out in the open), the building's roar and the rush against the cab
	TSharedPtr<FS47GainNode> Shelter, ShelterRoar, ShelterRush;
	double RattleIn = 6, GrainIn = 0;
	FString ShelterSpace;
	void Rattle(double Now, double K);
	void Grain(double Now, double K);
	FVector LastAt = FVector::ZeroVector; // where the listener was last (Update)
	void StepWeather(double Dt, double Now);
	void Drop(double Now);
	// WIND-REAL-20261127: the wind's spells (WindSpellLevel), how long the one now has left, and the storm it was set for
	TSharedPtr<FS47GainNode> Breeze;
	EWindSpell Spell = EWindSpell::Breeze;
	double SpellLeft = 0, SpellStorm = 0;
	bool bWindReal = false;
	void StepSpell(double Dt, double Now);
	void SetSpell(EWindSpell InSpell, double Now, double Tau);
};
