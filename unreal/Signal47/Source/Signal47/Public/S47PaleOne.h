#pragma once

#include "CoreMinimal.h"
#include "S47Observe.h"
#include "S47AlienAI.h"
#include "S47AlienProfile.h"

// ALIEN-OWNER-20261123 (TODO ALIEN-AI, «Deretter: én beslutningseier per figur»; the Tall One's was first, S47TallOne.h). The Pale One's
// one decision owner. The Pale One is the figure Docs/Design/World/AlienAI/ALIENPROFILER.md cards as «prøv å gjenfinne en sanset
// person»: it follows the last place it was sure of the player, and listens there before it chooses. Every use of the figure where it
// acts on its own asks FS47PaleOne what it does, from what the figure knows, in the role the scene gives it:
//   Visit     a site or field visit's low one (FS47FarmSite kind 1: the rule logic's Pale One, in the crab's body). Its light over a
//             roof (FS47Taken::Begin with the player indoors) and its reach to take, the distance its chase's rush reads, the place
//             the visit drew it to, the camera flash's hold on it, and its listen: come to the place it last knew of the player (or
//             was drawn to) and finding nobody there, it stops dead, holds its breath and turns its head one way and the other before
//             its search. Its legs are its chase (FS47FieldChase, stepped by the site on the same clues): where it walks, how fast, the
//             hunt, the search, giving up.
//   Watch     Freeform's watcher (F10's -S47AlienAI, and the stand-in FS47DevWaves puts out when a figure's own body is not there):
//             the shared brain (S47AlienAI::Think, Freeform use) on S47AlienAI::Observed: what it saw and heard, never where the
//             player is.
//   Invasion  INVASION's Pale (FS47DevWaves): the same brain, INVASION use, through S47AlienAI::Observed, which gives INVASION its
//             named exception, S47AlienAI::InvasionTrueReading (they came for the player and know where he is).
// What it knows (Know): the player where it sees them this step, or where the lamp held on it shines from (a lamp is the player's);
// else not where the player is now. A sound it heard is where its chase goes and ends a listen, but never a reach to take by, nor a
// place to bring the light over a roof to. The site measures the senses (FS47FarmSite::ChaseSees, FS47VisitAttention) and carries out
// what it decides. Not its decisions (S47Observe::Owners lists them): the stillness rule's break (FS47RuleBreak, the named exception,
// A17), the arroyo's settling pace and its stop below a player up high (lenient: it holds back), its slower approach while the player
// keeps low (lenient), where it comes out (PutBody), the music's being come at (heard only); and the feed store's upright Pale One
// (FS47MissionFeed: a mission's own hunt, room by room), on the old path until moving it is decided.
//
// s47.alien.PaleOwner (1): 0 the old path, as it was: the site decides the low one's light over a roof, its reach and its rush by the
// player's true distance, the body walks unaware to where the player stands as it comes out, a flash's hold on it is the site's (which
// never let it go: its attention stayed still for the rest of the visit), and FS47DevWaves calls the shared brain itself. Chosen as each
// visit begins. With s47.alien.Contract 0 the owner decides on the true reading (TrueReading), as the contract's own old read does.
// s47.alien.PaleListen (1): the listen (the stop, the held breath, the head turning); 0 it searches at once, as before.
// s47.alien.PaleOwnerSay (1): the player's thought, once a visit, when it is seen to stop and listen where they were; 0 the chase's own
// line, as before.
// ALIEN-PROFILE-20261123 (S47AlienProfile.h): the numbers it acts by at a visit are its card's (Numbers: the Pale One's card in the
// figures' one table, with its legs, FS47FieldChase::Temper(1)); the constants below are its own of 23 November, the old path
// (s47.alien.Profiles 0), and the cards are held to them by the self-test.
// Pure: no world, no allocation; the owner's visit state lives one a visit, and nothing of it is saved (a saved visit is over on Continue).
class SIGNAL47_API FS47PaleOne
{
public:
	static bool On();       // s47.alien.PaleOwner
	static bool ListenOn(); // s47.alien.PaleListen
	static bool SayOn();    // s47.alien.PaleOwnerSay
	enum class ERole : uint8 { Visit, Watch, Invasion };
	static const TCHAR* RoleName(ERole Role);
	static ERole RoleOf(S47AlienAI::EUse Use) { return Use == S47AlienAI::EUse::Invasion ? ERole::Invasion : ERole::Watch; }
	// The shared brain's figure this owner decides for in FS47DevWaves.
	static bool Owns(S47AlienAI::EKind Kind) { return Kind == S47AlienAI::EKind::Pale; }

	// ---- what it knows of the player, this step ----
	static constexpr double Nowhere = 1e9;
	struct FKnow
	{
		bool bHas = false;               // where the player is now: seen this step, or the lamp held on it
		FVector At = FVector::ZeroVector;
		double Near = Nowhere;           // from its feet to there (Nowhere: it does not know where the player is now)
		bool bHeard = false;             // a sound it heard this step (its chase goes there; a listen ends)
		FVector HeardAt = FVector::ZeroVector; // where (ALIEN-GOALS-20261124: the sound it may investigate)
		ES47From From = ES47From::Sight;
	};
	// From the clues alone: Seen, else Held when it is a lamp; Heard only sends it, and ends a listen.
	static FKnow Know(const FS47Observed& Obs, const FVector& BodyFeet);
	// The old read (s47.alien.Contract 0): the player's true feet, as if always seen.
	static FKnow TrueReading(const FVector& PlayerFeet, const FVector& BodyFeet);

	// ---- the visit (FS47FarmSite kind 1): its numbers, as the site had them (its own, s47.alien.Profiles 0) ----
	static constexpr double GatherSeconds = 1.6;  // it gathers itself this long once out: not its legs, not its light over a roof
	static constexpr double RoofWithin = 14;      // its light over a roof, the player known this near
	static constexpr double TakeReach = 1.9;
	// Its listen: as long as the feed store's Pale One looks round a room, listening (FS47MissionFeed::ScanSeconds), its head swept as
	// that one's is (FS47MissionFeed: sin(t * 1.4) * .95 off its body); twice a visit at most.
	static constexpr double ListenSeconds = 3.2, ListenSweep = .95, ListenSweepRate = 1.4;
	static constexpr int32 ListensPerVisit = 2;
	// What it reads: its card's (S47AlienProfile::Card(EKind::Pale).Visit), or, with s47.alien.Profiles 0, the numbers above (its
	// WaitSeconds GatherSeconds).
	static const S47AlienProfile::FVisit& Numbers();

	void BeginVisit();
	// Near enough to bring its light over a roof (the site asks this once it has gathered itself; its chase lets it only in a hunt with
	// the player in sight).
	static bool RoofNear(const FKnow& K) { return K.Near < Numbers().RoofWithin; }
	// bMayTake: on foot, and its chase lets it (FS47FieldChase::MayTake), or a test says it has the player.
	bool Takes(const FKnow& K, bool bMayTake) const { return bMayTake && K.Near < Numbers().TakeReach; }
	// What its chase's rush reads (FS47FieldChase::Speed, within NearWithin only while it sees the player): where it knows them.
	static double RushFrom(const FKnow& K) { return K.Near; }
	// The camera's flash holds it a moment (FS47FarmSite::FlashSeen): still that long, then on (its attention too).
	void Hold(double Seconds) { if (FMath::IsFinite(Seconds) && Seconds > 0) HeldLeft = FMath::Max(HeldLeft, Seconds); }
	double HeldSecondsLeft() const { return HeldLeft; }

	struct FBodyIn
	{
		bool bArrived = false;   // its chase came to the place it went for and found nobody, this step (FS47FieldChase::ECue::Searching)
		bool bSearching = false; // its chase is searching now (FS47FieldChase::EPhase::Search): a listen lasts only while it is
		bool bMay = true;        // the scene lets it stop: not the stillness rule's break, not the truck's lure, not a lamp or a sound
		                         // holding it (FS47VisitAttention), not a planned visit (a mission keeps its own pace)
		bool bListenOn = true;   // s47.alien.PaleListen
	};
	struct FBodyDo
	{
		bool bListening = false;     // listening now: still, its breath held, its head turning
		bool bBegan = false;         // began a listen this step (Listens() counts them)
		bool bEnded = false, bEndedKnowing = false; // a listen ended this step; because it saw or heard the player (else its time was up)
		double HeadOff = 0;          // its head off its body's facing (radians), while it listens
	};
	FBodyDo StepBody(double Dt, const FKnow& K, const FBodyIn& In);
	// The legs' pace with its own holds: still while it listens or the flash holds it.
	double Pace(double Legs) const { return ListenLeft > 0 || HeldLeft > 0 ? 0. : Legs; }
	bool Listening() const { return ListenLeft > 0; }
	int32 Listens() const { return NListens; }

	// ---- ALIEN-GOALS-20261124 (S47AlienProfile.h, its card's goals: investigate, then find again) ----
	// Once a frame at a visit, after its chase's step and its listen (FS47FarmSite::StepVisit): it keeps what it knows (its last two
	// sightings, its last sound, from K alone) and, as its chase begins a search (Cue Searching) where the scene lets it (bMay: as its
	// listen's), picks its next intent: a sound newer than its last sighting it investigates, and its chase searches there as it
	// would; else it finds again: its chase's search looks round the place past its last sighting the way the player was going
	// (FS47FieldChase::Recentre). Returns that choice (Goal Num: none, as before). With s47.alien.Goals 0 it does nothing at all.
	S47AlienProfile::FGoalDo Pursue(double Dt, const FKnow& K, FS47FieldChase& Chase, FS47FieldChase::ECue Cue, const FVector& BodyFeet, bool bMay);
	// What it knows for its goals now (its memory, as Pursue keeps it): no field of it is where the player truly is.
	S47AlienProfile::FGoalIn GoalIn(const FVector& BodyFeet) const;

	// ---- Watch and Invasion (FS47DevWaves): the shared brain for the Pale One, on what its role lets it know ----
	static S47AlienAI::FIntent Think(S47AlienAI::FBrain& B, S47AlienAI::FKnown& Mem, const S47AlienAI::FSense& Real, const FVector2D& Body,
		const FVector2D& Player, double BodyYaw, S47AlienAI::EUse Use, double Dt);

private:
	double HeldLeft = 0, ListenLeft = 0, ListenClock = 0;
	int32 NListens = 0;
	// ALIEN-GOALS-20261124: its last sighting and a trail point 1.5 m behind its sightings (the way the player was going), its last sound, and their ages.
	FVector SeenAt = FVector::ZeroVector, SeenBefore = FVector::ZeroVector, HeardAt = FVector::ZeroVector;
	double SeenAge = 1e9, HeardAge = 1e9;
	bool bHasBefore = false;
};
