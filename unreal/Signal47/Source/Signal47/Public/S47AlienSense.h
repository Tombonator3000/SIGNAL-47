#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"
#include "S47Observe.h"
#include "S47AlienAI.h"
#include "S47FieldChase.h"
#include "S47RoswellBrain.h"

// ALIEN-SENSE-20261123 (TODO ALIEN-AI, the step after the observation contract S47Observe, the decision owners FS47TallOne, FS47PaleOne
// and FS47SmallOne, and the profile table S47AlienProfile; Codex' FELLES_AI_ARKITEKTUR, «Sansing og kunnskap» and «felles budsjett for
// kostbare sanse- og rutekall»). The shared perception tick: one place that works out, for each live figure, what it can see and hear of
// the player (the line of sight, the lamp, the noise, the distance, by its profile's senses), and feeds S47Observe once. Its owner and its
// legs read that result; they no longer sense for themselves. Three ways of perceiving stand in the game today, one for each kind of
// body, and each is kept to the bit here:
//   Legs     a visit's body (FS47FarmSite kinds 1 and 2: the low one in the crab's body and the Tall One), its chase and its owner:
//            its card's senses (FS47FieldChase::Temper: SeeReach, ViewDot, HearK) by the legs' rules (FLegsEyes, the ears' FEars), once
//            a frame while its chase is on. The arroyo asks twice in the frame its spot turns it alert.
//   Small    every small one FS47RoswellGroup moves (SARO's shy ones, the director's watcher and yard hunt, a site visit's kind 0, F10's),
//            in its owner FS47SmallOne's Roswell role: the small ones' eyes (FSmallEyes: their brain's own numbers, which their card
//            leaves to it, S47AlienProfile.h) and the ears, at every step of its brain (each step .05 s at most). FS47RoswellBrain::Sense
//            asks here.
//   Watcher  Freeform's watchers and INVASION's figures (FS47DevWaves, the owners' Watch and Invasion roles): how squarely the player
//            looks, the lamp on it, the shot, every frame; its line of sight from .9 of its height (S47AlienAI::Profile) to the player's
//            eye, a few times a second (every .2 to .3 s, the next look drawn at random as before). The shared brain goes on what this
//            finds, through S47AlienAI::Observed as before (INVASION's named exception there, untouched).
// Each figure keeps the timing it had, so that no owner can tell: the senses run where and when they ran, from where the body stands
// then, with the same lines traced in the same order (none more), the same random draws, and the same answers. Lowering the per-frame
// eyes to a few times a second changes when a figure notices, and is left as a later decision.
//
// The table (Live): one row a live figure, 32 at most, with what it knows of the player now (FS47Observed: its clues, never the
// player's true place), the lines it traced for it this frame, and the frame. A figure not sensed for StaleFrames has left the tick.
// It counts the lines traced in each frame and the most in any one. Log lines "S47: alien sense:" when a figure joins (and once a
// minute while any is live): who, how many are live, the lines traced last frame and the most in a frame.
// Not here: the visit's attention (FS47VisitAttention: the lamp held on a body, the told clue, Held), the staged scenes on the old path
// (S47Observe::Owners: the feed store's Pale One, the door, the errand round SARO, the window, the farm's scares, J to N), INVASION's
// named exception (S47AlienAI::InvasionTrueReading) and the stillness rule's break (FS47RuleBreak, the true distance, A17).
//
// s47.alien.SharedSense (1), read at every sense step: 0 the owners sense as before (FS47FarmSite::ChaseSees by FS47FieldChase::Sees
// and Hears, FS47RoswellBrain::Sense by its own Seen, Watched and Heard, FS47DevWaves by its own look and its line-of-sight timer), and
// nothing is written to the table. The same answers either way, held by the self-test (lines "alien-sense:") on fixtures and on runs
// tick for tick. Positions are the game's three.js metres, Y up. No allocation: the table is fixed, the senses run on the stack and
// their adapters are TFunctionRef. Nothing is saved.
namespace S47AlienSense
{
	SIGNAL47_API bool On(); // s47.alien.SharedSense

	enum class EEyes : uint8 { Legs, Small, Watcher, Num };
	SIGNAL47_API const TCHAR* EyesName(EEyes Eyes);

	/** True: nothing in the way from the first point to the second (the owner's line traced in the world). */
	using FClear = TFunctionRef<bool(const FVector&, const FVector&)>;

	// ---- the table: what each live figure knows of the player now ----
	inline constexpr int32 MaxRows = 32;
	inline constexpr uint64 StaleFrames = 120; // unsensed this many frames, it has left the tick
	struct FRow
	{
		const void* Key = nullptr;   // the figure: its owner's body or brain, a name only (never read through)
		EEyes Eyes = EEyes::Legs;
		int32 Kind = 0;              // Legs: the visit's who (FS47FarmSite: 1 the low one, 2 the Tall One); Small: 0; Watcher: S47AlienAI::EKind
		FS47Observed Obs;            // what it knows, its senses' clues
		int32 Traces = 0;            // lines traced for it this frame
		uint64 Frame = 0;            // the frame it was last sensed in
		bool LiveAt(uint64 Now) const { return Key != nullptr && Frame + StaleFrames >= Now; }
	};
	class SIGNAL47_API FTable
	{
	public:
		explicit FTable(bool bInSay = false) : bSay(bInSay) {}
		/** Key's sense step in Frame: what it knows now and the lines it traced. True: it joined (new, or back after StaleFrames). */
		bool Record(const void* Key, EEyes Eyes, int32 Kind, const FS47Observed& Obs, int32 InTraces, uint64 Frame);
		/** Key's row, while it is live at Frame; null else. */
		const FRow* Find(const void* Key, uint64 Frame) const;
		int32 LiveCount(uint64 Frame) const;
		int32 LiveCount(uint64 Frame, EEyes Eyes) const;
		uint64 Latest() const { return Now; }          // the last frame it was written in
		int32 FrameTraces() const { return Traces; }       // this frame's lines, so far
		int32 LastFrameTraces() const { return LastTraces; }
		int32 PeakTraces() const { return Peak; }          // the most in one frame since it began
		int32 Overflow() const { return Full; }            // sense steps it had no row for (their answers stood; only the table missed them)
		void Clear();
	private:
		FRow Rows[MaxRows];
		uint64 Now = 0;
		int32 Traces = 0, LastTraces = 0, Peak = 0, PeakSince = 0, Full = 0;
		double SaidAt = -1e9;
		bool bSay = false;
		void NewFrame(uint64 Frame);
		void Say(const FRow& Row) const;
	};
	/** The game's table (it logs). */
	SIGNAL47_API FTable& Live();
	/** While one lives (FS47RoswellGroup, round its bodies' steps), the small ones' senses are written into Live(): their brain senses
	 *  inside its own step (FS47RoswellBrain::Sense), which a test's brain calls too, and those are not the game's figures. */
	class SIGNAL47_API FLiveScope
	{
	public:
		FLiveScope();
		~FLiveScope();
		FLiveScope(const FLiveScope&) = delete;
		FLiveScope& operator=(const FLiveScope&) = delete;
	};
	/** Live() while an FLiveScope lives; else null. */
	SIGNAL47_API FTable* Recording();

	// ---- the senses' numbers: each figure's profile (the legs' card: FS47FieldChase::Temper), and the rules they are read by ----
	// The legs' rules, the same for every card (FS47FieldChase::Sees and Hears): its reach is FS47FieldChase::SightReach on its card.
	struct FLegsEyes
	{
		double AllRoundWithin = 1.5; // nearer than this it sees all round (no facing)
		double AlertWider = .6;      // looking for someone, it looks this much wider (off its ViewDot)
		double LampSideOf = .6;      // a lit lamp off to the side is seen within this share of its reach
		double Shoulders = .55;      // the second line: to the shoulders, this far under the eye
		double LampUpK = 1.6;        // a lamp switched on is seen going up from its SeeReach times this
		double DriveStartM = 60;     // the truck starting is heard from this far
	};
	// The small ones' eyes, as their brain has them (FS47RoswellBrain::Seen and Watched); their reach is S47Sneak::SightReach.
	struct FSmallEyes
	{
		double HeadTurn = .65;          // its eyes follow its head, this far off its body (radians)
		double ViewDot = .34;           // what is in front of where it looks (cosine)
		double FieldRunK = 1.2;         // in a visit's field chase, running catches its eye: its reach times this
		double FieldLampM = 24. * 1.2;  // ... and a lit lamp shows the player from this far
		double WatchedM = 32;           // it feels a look on it from this near
		double WatchedDot = .819;       // ... looked at this squarely (cosine off the player's look)
		double HearAbove = 6;           // it hears nothing more than this above or below its feet
	};
	// The ears, the legs' and the small ones' alike: of everything offered, the one heard best where it stands (the most of its reach to
	// spare); near, through anything; further off than Muffle of its reach, a wall or a rise between stops it (asked at Low over where
	// it was made, and round a kerb at Round over it). A sound carries its loudness (to LoudMax) times LoudM; the feet, S47Sneak::StepReach.
	struct FEars
	{
		double LoudM = 10, LoudMax = 2, Muffle = .42, Low = .3, Round = 1.;
	};
	// A watcher's (FS47DevWaves): the look, the lamp and the line of sight.
	struct FWatchEyes
	{
		double EyeAt = .9;           // its eye, this share of its height (S47AlienAI::Profile) over its feet
		double LookEvery = .2, LookSpread = .1; // its line of sight is looked again every LookEvery and up to LookSpread more (at random)
		double LampCos = .927, LampSoft = .06, LampM = 48; // the lamp's cone on it (22 degrees, soft at its edge) and its reach
		double DarkLit = .35;        // how plain the player is with no lamp on (1 lit)
		double LookedAtCos = .93;    // the table's: looked at this squarely, it feels the look (S47AlienAI::Think's stare)
	};
	SIGNAL47_API const FLegsEyes& LegsEyes();
	SIGNAL47_API const FSmallEyes& SmallEyes();
	SIGNAL47_API const FEars& Ears();
	SIGNAL47_API const FWatchEyes& WatchEyes();

	// ---- Legs: a visit's body (FS47FarmSite::ChaseSees) ----
	struct FLegsSensed
	{
		bool bSeen = false;                                    // in its sight now
		TOptional<FVector> Heard;                              // the sound heard best, or a lamp seen go up (By Light)
		FS47FieldChase::EBy By = FS47FieldChase::EBy::Sound;   // as the site reads it: Light for a lamp gone up, else Sight while seen
		FS47Observed Obs;                                      // the same as clues (FS47FieldChase::Observe): what its chase and its owner know
		int32 Traces = 0;
	};
	/** What Who's body senses (S: the world and the player as the site measured them; Clear: the site's line), written to Into as Key's
	 *  row. bAlert: its chase hunts or searches (it looks wider). */
	SIGNAL47_API FLegsSensed Legs(int32 Who, const FS47FieldChase::FSense& S, FClear Clear, bool bAlert, FTable* Into = nullptr, const void* Key = nullptr);

	// ---- Small: a small one's step (FS47RoswellBrain::Sense asks here) ----
	/** Its clues from where it stands and looks now (seen, watched, heard, held by the visit, told); OutTraces: the lines it asked of
	 *  World.Sight. Written to Recording() as the brain's row. */
	SIGNAL47_API FS47Observed Small(const FS47RoswellBrain& Brain, const FS47RoswellBrain::FInput& In, const FS47RoswellBrain::FWorld& World, int32* OutTraces = nullptr);

	// ---- Watcher: Freeform's watchers and INVASION's figures (FS47DevWaves) ----
	struct FWatchIn
	{
		S47AlienAI::EKind Kind = S47AlienAI::EKind::Small;
		FVector Feet = FVector::ZeroVector;                    // its feet
		FVector PlayerFeet = FVector::ZeroVector;              // the player's (for its clues only)
		FVector PlayerEye = FVector::ZeroVector;               // the far end of its line of sight (the adapter's trace may use its own)
		FVector2D To = FVector2D::ZeroVector;                  // from its feet to the player's, on the ground
		double Dist = 0;                                       // To's length
		FVector2D PlayerAhead = FVector2D(0, -1);              // where the player looks, on the ground (unit)
		bool bLamp = false;                                    // the gun's lamp or the night's flashlight is on
		bool bShot = false;                                    // a shot just now
	};
	/** The perception in S (PlayerLook, Light, PlayerLit, Noise, bCanSee; Dist, Face and the rest are its owner's), its line of sight
	 *  looked again when SeeWait runs out (Roll: a draw 0 to 1, asked only then), bSee its last answer. Returns the lines traced; writes
	 *  its clues to Into as Key's row. */
	SIGNAL47_API int32 Watcher(S47AlienAI::FSense& S, double& SeeWait, bool& bSee, double Dt, const FWatchIn& In, FClear Clear, TFunctionRef<float()> Roll,
		FTable* Into = nullptr, const void* Key = nullptr);
	/** What a watcher's senses found, as clues, as the shared brain perceives (S47AlienAI::Perceives): seen (the lamp makes the player
	 *  plain, the dark hides them), the shot heard. For the table: its brain goes on S. Unseen and unheard, no place. */
	SIGNAL47_API FS47Observed WatcherClues(const S47AlienAI::FSense& S, const FWatchIn& In);

	// For the self-test only, on the game thread: while one lives, On() is bShared, whatever s47.alien.SharedSense says.
	class SIGNAL47_API FTestHold
	{
	public:
		explicit FTestHold(bool bShared);
		~FTestHold();
		FTestHold(const FTestHold&) = delete;
		FTestHold& operator=(const FTestHold&) = delete;
	private:
		int32 Was = -1;
	};

	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
