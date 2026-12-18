#pragma once

#include "CoreMinimal.h"

class US47Main;
struct FS47OmenSource;

// PROXIMITY-ONE-20261203 (NattForNatt PLAN.md item 5, LAERDOM_ANDRE_SPILL.md «Nærhet styrer bilde og lyd med samme verdi», after They
// Are Here): one nearness value a frame, Near 0 to 1, from the nearest real threat body to the player's eyes, so that the receiver's
// static, the lamp's flicker and SIDEBAND rise and fall together and the player learns to read them as one.
//
//   a body (the Pale One, the small ones, a figure, a cryptid): 0 at BodyFar (20 m), 1 at BodyFull (3 m), smoothstep between
//   a close craft (the close pass, the highway light, the craft up close, a landing, being taken): 0 at CraftFar (150 m), 1 at CraftFull (30 m)
//
// Read from FS47Omen's sources (what the systems that really put something there say, KindOf: a whitelist of ids) and the cryptids'
// bodies (S47Cryptid::Bodies). Never from a sign before the body (bComing), what one left (bResidual), a hush, the felt cues other
// systems post ("script:", "dread:"), F10's made-up presence ("dev"), nor anything of the night floor's lies (s47.night.FloorDipLies
// never reaches the omen): 0 when nothing real is near. Each is weighed by how dangerous it is (Weight: severity over SevFull, so the steps
// on the roof are not the Pale One at the door). Eased: up in AttackTau, down in ReleaseTau (frame-rate independent). The sources are
// classified when the omen reads them (4 a second), not each frame.
//
// Who reads it (each through its own curve and caps; max-combined with what it had):
//   FS47GearFlicker  the lamp's flicker and sag (LampFlicker/LampSag) and the receivers' static (RadioBreak -> FieldRadio's gear noise:
//                    the walkie, the receiver monitor, the AM set), from Gear(): Near less the cryptids' quiet (nothing reads there)
//   FS47Sideband     the drive's Presence (BROKEN and the stems' tension under the tier's caps), from Sideband(): the bodies as Near,
//                    a craft only past CraftSideband (within about 100 m), so a light 140 m off does not raise the music
// s47.presence.OneNear 1; 0: exactly as before (Value() and Gear() are 0, nothing is combined).
//
// NEAR-ONE-20261204 (PLAN items 5 and 6 together; both switches 1, each 0 exactly as before at its sites, and both need OneNear on):
//   s47.near.One            the same value hears more of what is near: the craft's lights over a place (the Director's farm, town and
//                           response lights, the flyover, the dusk orbs: a craft, 150 m to 30 m) and the anchors' acts while shown (the
//                           station's and road's, S47AnchorActs, and Caliche's, S47TownAnchors: a figure as a body, a light as a craft,
//                           a mark, a bell or a handset as nothing). One line "S47: nearness <band> ..." each time Near changes band
//                           (none, faint, near, close; with a margin, BandOf).
//   s47.near.LampsCrickets  the lamps and the crickets (S47PassCurve) read this provider instead of their own look at the omen: their
//                           curve's target is the larger of Pass() (the strongest craft passing over a place, PassesOver, by its
//                           horizontal distance on S47PassCurve's own 400 m to 60 m, a coming one too, as the curve had it) and what is
//                           near: Gear() for the lamps (steady in a cryptid's quiet), Value() for the crickets.
//                           S47PassCurve keeps its own shaping (up in 1 s, down in 3 s, the 20 % floor, the brownout, the taper).
namespace S47OneNear
{
	enum class EKind : uint8 { None, Body, Craft };
	inline constexpr double BodyFar = 20, BodyFull = 3, CraftFar = 150, CraftFull = 30;
	inline constexpr double AttackTau = .25, ReleaseTau = 1.2;
	// Severity at which a source counts in full (a figure 0.65, the Pale One 0.85 to 1); the roof's steps (0.25) count 0.42.
	inline constexpr double SevFull = .6;
	// SIDEBAND hears a craft only above this share of its Near, rescaled from 0 there to 1 at the full (no step).
	inline constexpr double CraftSideband = .3;
	// Classified again this often (the omen's own reading rate).
	inline constexpr double ClassifyEvery = .25;
	// The log line: up at LogUp, down again under LogDown (no chatter at the edge), at most one line every LogGap seconds.
	inline constexpr double LogUp = .5, LogDown = .45, LogGap = 3;

	SIGNAL47_API bool On(); // s47.presence.OneNear
	SIGNAL47_API bool Wide();          // NEAR-ONE: s47.near.One (and On())
	SIGNAL47_API bool LampsCrickets(); // NEAR-ONE: s47.near.LampsCrickets (and On())
	// NEAR-ONE: the bands of the log line (a band is left only past its edge by BandMargin, so no chatter at an edge).
	inline constexpr double BandFaint = .05, BandNear = .3, BandClose = .7, BandMargin = .03;
	SIGNAL47_API int32 BandOf(int32 Was, double V); // pure: 0 none, 1 faint, 2 near, 3 close
	SIGNAL47_API const TCHAR* BandName(int32 Band);
	// NEAR-ONE (pure): KindOf, and with s47.near.One the craft's lights over a place too (farm_lights, town_lights, response_lights,
	// flyover, orb:N).
	SIGNAL47_API EKind KindOfWide(const FString& OmenId);
	// NEAR-ONE (pure): what an anchor's act up now counts as: a figure a body, a light a craft, else nothing.
	SIGNAL47_API EKind AnchorKind(bool bFigure, bool bLight);
	// NEAR-ONE (pure): the lamps' and crickets' target from the two readings (the larger, 0 to 1). The lamps are given Gear()
	// (steady in a cryptid's quiet), the crickets Value().
	SIGNAL47_API double LampsTarget(double Pass, double Near);
	// NEAR-ONE (pure): an omen id that is a craft really passing over a place, the only ones Pass() hears: S47PassCurve::IsCraftSource's
	// four and the Director's farm_lights, town_lights and flyover (not the dusk orbs, a landing, the window flood, the car's light, the
	// dying car, the big night, being taken, the mission's craft nor the response lights). The anchors' lights are marked so by their act.
	SIGNAL47_API bool PassesOver(const FString& OmenId);
	// Pure: what kind of threat an omen source's id is (None: not a body nor a craft, never read).
	SIGNAL47_API EKind KindOf(const FString& OmenId);
	SIGNAL47_API const TCHAR* KindName(EKind Kind);
	// Pure: the mapping for one body or craft this many metres from the eyes.
	SIGNAL47_API double Map(double Metres, EKind Kind);
	// Pure: a source's weight by its severity (0 to 1).
	SIGNAL47_API double Weight(double Severity);
	// Pure: what SIDEBAND takes of one source's contribution (Map times Weight).
	SIGNAL47_API double SidebandOf(double Contribution, EKind Kind);
	// Pure: the next eased value (up in AttackTau, down in ReleaseTau).
	SIGNAL47_API double Ease(double Was, double Want, double Dt);
	// What counts of the omen's sources and the cryptids' bodies (pure), classified once per omen reading.
	// bPassOnly (NEAR-ONE): a passing craft only coming (its first sign), kept for Pass() and never for Near. bPasses: Pass() hears it.
	struct FCandidate { FString Id; FVector At = FVector::ZeroVector; EKind Kind = EKind::None; double Weight = 0; bool bPassOnly = false, bPasses = false; };
	// bWide: KindOfWide for KindOf; bPass: a coming craft is kept as bPassOnly. Both false: exactly as before.
	SIGNAL47_API void Classify(const TArray<FS47OmenSource>& Sources, const TArray<FVector>& Cryptids, TArray<FCandidate>& Out, bool bWide = false, bool bPass = false);
	// NEAR-ONE (pure): the strongest passing craft (bPasses) among the candidates by its horizontal distance from the eye, on
	// S47PassCurve::TargetFor (unweighted, as the curve had it), and which (INDEX_NONE: none).
	SIGNAL47_API double PassOf(const FVector& Eye, const TArray<FCandidate>& Cands, int32& OutIndex);
	// Pure: the strongest weighted mapping at the eyes (three-space metres); SIDEBAND's share of the strongest (OutSideband), which
	// candidate (INDEX_NONE: none) and how far.
	SIGNAL47_API double Best(const FVector& Eye, const TArray<FCandidate>& Cands, double& OutSideband, int32& OutIndex, double& OutMetres);
	// Pure: Classify and Best in one (the tests').
	SIGNAL47_API double Target(const FVector& Eye, const TArray<FS47OmenSource>& Sources, const TArray<FVector>& Cryptids,
		FString* OutFrom = nullptr, double* OutMetres = nullptr, EKind* OutKind = nullptr, double* OutSideband = nullptr);

	// Each frame of play, after FS47Omen (FS47GearFlicker::Step). M null or not in Freeform play: 0, and reset. Held only while the pause
	// menu is up (a paper or a panel open: it goes on, so SIDEBAND does not hang on an old value). A new session or a Continue: reset.
	SIGNAL47_API void Frame(US47Main* M, double Dt);
	SIGNAL47_API void Reset(); // (FS47Omen::Reset too)
	// Near now (0 with the switch off, or when the last Frame did not see Freeform play).
	SIGNAL47_API double Value();
	// SIDEBAND's share (the same, with a far craft left out).
	SIGNAL47_API double Sideband();
	// NEAR-ONE: the last Frame saw Freeform play with the switch on (else the lamps' curve looks for itself, as before).
	SIGNAL47_API bool Live();
	// NEAR-ONE: the craft's pass reading (PassOf, unsmoothed: S47PassCurve eases it) and what it comes from; 0 and empty unless
	// LampsCrickets() and Live().
	SIGNAL47_API double Pass();
	SIGNAL47_API FString PassSource();
	// NEAR-ONE: the band Near is in now (BandOf; 0 unless Wide() and Live()).
	SIGNAL47_API int32 Band();
	// Near as the gear may read it: less the cryptids' quiet at the player (S47Cryptid::Here), so the lamp stays steady and the radio
	// clean in it, as before. 0 with the switch off.
	SIGNAL47_API double Gear();
	// What it comes from (an omen id or "cryptid"; empty: nothing), and how far it was when last seen.
	SIGNAL47_API FString Source();
	SIGNAL47_API double SourceMetres();
	// F10's line.
	SIGNAL47_API FString Describe();

	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);

	// For the self-tests only: while one lives, On() reads this (-1: the cvar).
	struct SIGNAL47_API FTestHold
	{
		explicit FTestHold(int32 bOn);
		~FTestHold();
		int32 Was;
	};
}
