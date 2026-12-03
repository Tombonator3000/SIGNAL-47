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
	struct FCandidate { FString Id; FVector At = FVector::ZeroVector; EKind Kind = EKind::None; double Weight = 0; };
	SIGNAL47_API void Classify(const TArray<FS47OmenSource>& Sources, const TArray<FVector>& Cryptids, TArray<FCandidate>& Out);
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
