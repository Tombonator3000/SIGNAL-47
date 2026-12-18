#pragma once

#include "CoreMinimal.h"
#include "S47Observe.h"
#include "S47AlienAI.h"
#include "S47AlienProfile.h"

// ALIEN-OWNER-20261123 (TODO ALIEN-AI, «Deretter: én beslutningseier per figur»; Codex' FELLES_AI_ARKITEKTUR, step 1; the observation
// contract, S47Observe.h). The Tall One's one decision owner. Every use of the figure where it acts on its own asks FS47TallOne what it
// does, and it decides from what the figure knows, in the role the scene gives it (its task and what it may do):
//   Visit     a site or field visit (FS47FarmSite kind 2). Its waits and holds: it stands its first seconds to be found, sits far off
//             on some visits, stops dead the first time a lamp finds it, may put a finger to its mouth in a lamp close by, keeps a
//             planned seat (SCEN-WATERTANK). When its light (FS47Taken::Begin) may come and when its reach takes. Its legs are its
//             chase (FS47FieldChase, stepped by the site on the same clues): where it walks, how fast, the hunt, the search, giving up.
//   Watch     Freeform's watcher in normal play (s47.alien.InPlay) or F10's (-S47AlienAI), FS47DevWaves's body: the shared brain
//             (S47AlienAI::Think, Freeform use) on S47AlienAI::Observed: what it saw and heard, never where the player is.
//   Invasion  INVASION's wave, FS47DevWaves's body: the same brain, INVASION use, through S47AlienAI::Observed, which gives INVASION
//             its named exception, S47AlienAI::InvasionTrueReading (they came for the player and know where he is).
// What it knows (Know): the player where it sees them this step, or where the lamp held on it shines from (a lamp is the player's);
// else not where the player is now. A sound it heard stirs it (gets a sitter up), and is where its chase goes, but is never a reach to
// light or take by. The site measures the senses (FS47FarmSite::ChaseSees, FS47VisitAttention) and carries out what it decides.
// Staged scenes that play its body by a script (the farm's scares, the SARO screen, the director's beats) are not its decisions: they
// stand in S47Observe::Owners as the old path, so that moving one is a decision.
//
// s47.alien.TallOwner (1): 0 the old path, as it was: the site decides the Tall One's waits, holds, light and reach in FS47FarmSite by
// the player's true distance, the body walks unaware to where the player stood when it came out, and FS47DevWaves calls the shared
// brain itself. Chosen as each visit begins. With s47.alien.Contract 0 the owner decides on the true reading (TrueReading), as the
// contract's own old read does. s47.alien.TallOwnerSay (1): the player's thought when a sitter has not noticed them near it, and when
// one gets up because it has (with its weight shifting: the water tank's low synthesised sound, no new file); 0 silent.
// ALIEN-PROFILE-20261123 (S47AlienProfile.h): the numbers it acts by at a visit are its card's (Numbers: the Tall One's card in the
// figures' one table, with its legs, FS47FieldChase::Temper(2)); the constants below are its own of 23 November, the old path
// (s47.alien.Profiles 0), and the cards are held to them by the self-test.
// Pure: no world, no allocation; the owner's visit state lives one a visit, and nothing of it is saved (a saved visit is over on Continue).
class SIGNAL47_API FS47TallOne
{
public:
	static bool On();     // s47.alien.TallOwner
	static bool SayOn();  // s47.alien.TallOwnerSay
	enum class ERole : uint8 { Visit, Watch, Invasion };
	static const TCHAR* RoleName(ERole Role);
	static ERole RoleOf(S47AlienAI::EUse Use) { return Use == S47AlienAI::EUse::Invasion ? ERole::Invasion : ERole::Watch; }

	// ---- what it knows of the player, this step ----
	static constexpr double Nowhere = 1e9;
	struct FKnow
	{
		bool bHas = false;               // where the player is now: seen this step, or the lamp held on it
		FVector At = FVector::ZeroVector;
		double Near = Nowhere;           // from its feet to there (Nowhere: it does not know where the player is now)
		double Stir = Nowhere;           // the nearest it perceives of the player now: that, or a sound it heard (what gets a sitter up)
		ES47From From = ES47From::Sight;
		bool bHeard = false;             // ALIEN-GOALS-20261124: a sound it heard this step, and where (never a reach to light or take by)
		FVector HeardAt = FVector::ZeroVector;
	};
	// From the clues alone: Seen, else Held when it is a lamp; Heard only stirs it.
	static FKnow Know(const FS47Observed& Obs, const FVector& BodyFeet);
	// The old read (s47.alien.Contract 0): the player's true feet, as if always seen.
	static FKnow TrueReading(const FVector& PlayerFeet, const FVector& BodyFeet);

	// ---- the visit (FS47FarmSite kind 2): its numbers, as the site had them (its own, s47.alien.Profiles 0) ----
	static constexpr double StandsSeconds = 12;  // it stands this long, to be found: not walking, not its light
	static constexpr double SitBeyond = 26;      // a sitter stays down while it knows the player no nearer (just past a lamp's 25 m)
	static constexpr double ShhWithin = 12;      // the finger to its mouth, in a lamp this near
	static constexpr double SitChance = .5;      // the visits it sits
	static constexpr double ShhChance = .4;      // of those that could, the ones that do
	static constexpr double LookTurn = 34;       // its long turns when it stands: observe 13 s, look about 13 s, idle
	static constexpr double ObserveSeconds = 13, LookAboutSeconds = 13;
	static constexpr double LightReach = 26, LightReachLamp = 14, LightReachAgain = 10, TakeReach = 1.5;
	static constexpr int32 MaxRounds = 2;        // lights a visit
	// What it reads: its card's (S47AlienProfile::Card(EKind::Tall).Visit), or, with s47.alien.Profiles 0, the numbers above (its
	// WaitSeconds StandsSeconds, its RoofWithin SitBeyond).
	static const S47AlienProfile::FVisit& Numbers();
	struct FBodyIn
	{
		double Clock = 0;            // seconds it has been out, this step's
		double Pace = 0;             // what its legs want this step (its chase's pace and the site's rules), before its own holds
		bool bLampOnIt = false;      // the visit's attention holds a lamp on it (FS47VisitAttention::EDo::Watch)
		bool bDrawn = false;         // drawn on the player's screen: its acts are for the player to see
		bool bFreezeClip = false, bShhClip = false;
		double FreezeSeconds = 0, ShhSeconds = 0;
		bool bPlannedSit = false;    // a planned sitter's seat (FS47FarmSite::FPlan::bSits): it rises nearer than RiseM, not SitBeyond
		double RiseM = SitBeyond;
		float ShhRoll = -1;          // the finger's dice, 0 to 1 (under ShhChance it does); under 0 drawn only when it could
	};
	struct FBodyDo
	{
		ES47Clip Stand = ES47Clip::Observe, Act = ES47Clip::Num;
		double Pace = 0;             // the legs' pace, or 0 held (the freeze, the finger)
		bool bSits = false;          // sitting now
		bool bRose = false;          // got up this step
		bool bRoseKnowing = false;   // got up because it perceived the player within its rise distance, not because its legs went
		bool bFroze = false, bShh = false; // began its freeze, or its finger, this step
	};
	void BeginVisit(bool bSitsFirst);
	FBodyDo StepBody(double Dt, const FKnow& K, const FBodyIn& In);
	// The site's hold before the legs: a planned sitter keeps its seat while it does not perceive the player within RiseM.
	bool KeepsSeat(const FKnow& K, double RiseM) const { return bSits && K.Stir > RiseM; }
	struct FReachIn
	{
		double Clock = 0;
		int32 Rounds = 0;            // lights so far this visit
		bool bMayLight = false;      // the scene allows it now: on foot, the taking free, no rule break on, its chase lets it (a real
		                             // sighting, FS47FieldChase::MayTake) or a test says it has the player
		bool bLampOn = false;        // the player's lamp is on: before its first freeze, its first light waits nearer
	};
	bool Lights(const FKnow& K, const FReachIn& R) const;
	// bMayTake: on foot, and its chase lets it (FS47FieldChase::MayTake), or a test says it has the player.
	bool Takes(const FKnow& K, bool bMayTake) const { return bMayTake && K.Near < Numbers().TakeReach; }
	// Near enough to bring its light over a roof (the site asks this once it has stood its first seconds).
	static bool RoofNear(const FKnow& K) { return K.Near < Numbers().RoofWithin; }
	// The camera's flash holds it a moment (FS47FarmSite::FlashSeen): its freeze, at least that long.
	void Hold(double Seconds) { if (FMath::IsFinite(Seconds) && Seconds > 0) FreezeLeft = FMath::Max(FreezeLeft, Seconds); }
	bool Sitting() const { return bSits; }
	bool TriedFreeze() const { return bFreezeTried; }
	double FreezeSecondsLeft() const { return FreezeLeft; }
	double ShhSecondsLeft() const { return ShhLeft; }

	// ---- ALIEN-GOALS-20261124 (S47AlienProfile.h, its card's goals: press, then hold) ----
	// Once a frame at a visit, after its chase's step (FS47FarmSite::StepVisit): it keeps what it knows (its last sighting, from K alone)
	// and picks where its legs go. Seen, it presses: its chase's goal and pace, as before. Its chase searching (it has lost the player),
	// it holds: in place of the ring round the last place, it goes to where it lost them, or (an anchor the scene gives: the truck
	// left idling, never the player; null none) beside the anchor near there, at its blind pace, and stands there facing where it lost
	// them for what is left of its search, which ends as its chase's does. bMay: the scene lets it (not a planned visit, the truck's lure,
	// a lamp or sound holding it). With s47.alien.Goals 0, or none of that, it is its chase's goal and pace, exactly as before.
	struct FLegs
	{
		FVector Goal = FVector::ZeroVector;  // where it walks
		FVector Face = FVector::ZeroVector;  // what it faces (its goal, but where it lost the player once it stands at its hold)
		double Pace = 0;                     // its legs' pace before its own holds (the caller's, unless it holds)
		bool bHolds = false;
		S47AlienProfile::FGoalDo Do;         // its choice this frame (Goal Num: none)
	};
	FLegs Pursue(double Dt, const FKnow& K, const FS47FieldChase& Chase, const FVector& BodyFeet, const S47AlienProfile::FAnchor* Anchor, double ChasePace, bool bMay);
	// What it knows for its goals now: no field of it is where the player truly is.
	S47AlienProfile::FGoalIn GoalIn(const FVector& BodyFeet, const S47AlienProfile::FAnchor* Anchor, bool bSeenNow) const;

	// ---- Watch and Invasion (FS47DevWaves): the shared brain for the Tall One, on what its role lets it know ----
	static S47AlienAI::FIntent Think(S47AlienAI::FBrain& B, S47AlienAI::FKnown& Mem, const S47AlienAI::FSense& Real, const FVector2D& Body,
		const FVector2D& Player, double BodyYaw, S47AlienAI::EUse Use, double Dt);

private:
	bool bSits = false, bFreezeTried = false, bShhTried = false;
	double FreezeLeft = 0, ShhLeft = 0;
	// ALIEN-GOALS-20261124: its last sighting and its age; its hold, chosen once a search (bHoldChosen), and where.
	FVector SeenAt = FVector::ZeroVector, HoldAt = FVector::ZeroVector, HoldFace = FVector::ZeroVector;
	double SeenAge = 1e9;
	bool bHoldChosen = false, bHolding = false;
};
