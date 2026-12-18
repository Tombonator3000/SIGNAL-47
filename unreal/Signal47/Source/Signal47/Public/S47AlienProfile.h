#pragma once

#include "CoreMinimal.h"
#include "S47AlienAI.h"
#include "S47AlienKinds.h"
#include "S47FieldChase.h"

// ALIEN-PROFILE-20261123 (TODO ALIEN-AI, «Deretter: én beslutningseier per figur; profiler som skiller seg på mål, ikke bare på
// aggresjon»; Codex' FELLES_AI_ARKITEKTUR, «Profiler og signaturer», and the cards in ALIENPROFILER). The step after the decision owners
// (FS47TallOne, FS47PaleOne, FS47SmallOne): one card a figure, in one table for all of them. «Profilen eier mål, temperament og
// signaturhandling»: a card says what the figure wants (its goal), the act the player knows it by (its signature), its four leans as
// the cards have them (curious, aggressive, cautious, persistent: low, middle or high; aggression counts only where the scene allows
// the act), and the numbers it acts by, which its owner and its legs read here instead of keeping their own:
//   Legs    its senses and its speeds at a site or field visit, the chase it walks on (FS47FieldChase::Temper reads them here): how far
//           and how wide it sees, how well it hears, how soon it notices, how long it hunts blind and searches, how fast it goes.
//   Visit   its waits and reaches at a visit (its owner reads them here: FS47TallOne::Numbers, FS47PaleOne::Numbers): how long it
//           stands or gathers itself before its legs go or its light comes, how near it must know the player to bring its light over
//           a roof, its reach to take; and its signature's own numbers (the Tall One's seat, finger, long turns and lights; the Pale
//           One's listen).
//   Brain   as Freeform's watcher and in INVASION: the shared brain's numbers for its kind, S47AlienAI::Profile(Kind), which were one
//           table for every figure already (its speed Pace, its senses SightM and HearM, its courage RushM, Ambush, Cover, Flank, Group,
//           Low). The card points there; nothing of it moved.
// The small ones' brain where their group moves them (FS47RoswellBrain, their owner's Roswell role) keeps its own numbers (its sight,
// its door unstick, its sneak fear, its stare): only a visit's hunt takes its search from their card's legs (FS47FarmSite and
// S47CameraKit read FS47FieldChase::Temper(0)), and the self-test holds that their hunt paces on the card are their brain's.
// The card is the figure's profile, not its body (a kind-1 visit's crab body plays the Pale One's card), its scene's role (what a
// meeting allows: FS47Taken::Gate, the night's one dangerous meeting, no takings in week 1) or its evidence (what the archive files it
// as): LAERDOM, «profil, møterolle, kropp og bevis hver for seg». The figures staged by a script (the Shadow Man, the farm's scares,
// S47Observe::Owners' old path) have no card: they decide nothing. AGENDA2-20261124 (Tom: «krabben og crawleren er egentlig samme
// romvesen»): the crawler on the road is the crab seen at work, staged on its fixed path (S47RoadGlimpse): the crab's card is its card
// (OfFigure), no second one; what it wants and shows are the card's words.
//
// Today the cards are the owners' and the legs' own numbers of 23 November to the bit (FS47TallOne's and FS47PaleOne's constants,
// FS47FieldChase::OwnTemper), which stay where they were as the old path. The self-test (lines "alien-ai-profile:") holds them the same,
// so that changing a card is a decision; holds that the owners and the legs do the same tick for tick on the cards as on their own
// numbers (and part, the control, on a card tuned for the test); holds each lean to the numbers it describes and each signature to its
// figure alone; and holds that the six cards want six different things, the three aggressive ones among them.
// s47.alien.Profiles (1), read every step: 1 the owners and the legs read their figures' cards; 0 their own numbers, as before. The same
// numbers either way today: 0 is the way back to the numbers of 23 November once a card is tuned.
// Pure: static data, no world, no allocation, nothing saved.
namespace S47AlienProfile
{
	enum class ELean : uint8 { Low, Mid, High };
	// What it wants (the card's goal): investigate the unexpected from a safe distance (the small ones); find again someone it sensed
	// (the Pale One); hold its place and wait for a sure opening (the Tall One); press a sure target in short low runs (the crab, which
	// is also the crawler on the road);
	// keep its distance and observe (the Nordic); show its light and go (the Cosmic one).
	enum class EGoal : uint8 { Investigate, Refind, Hold, Press, Observe, Show, Num };
	// The act the player knows it by: from cover to cover it peeks; it stops and listens where it lost the player; it stops dead in
	// the first lamp; it comes in low and weaving; they close round in a ring; looked at, it is somewhere else.
	enum class ESign : uint8 { Peek, Listen, Freeze, LowRush, CloseRound, Blink, Num };
	struct FLeans { ELean Curious = ELean::Mid, Aggressive = ELean::Mid, Cautious = ELean::Mid, Persistent = ELean::Mid; };

	// The Tall One's signature at a visit: its seat far off, its long turns, the finger to its mouth, its lights.
	struct FTallWait
	{
		double SitBeyond = 0;        // a sitter stays down while it knows the player no nearer (just past a lamp's 25 m)
		double SitChance = 0;        // the visits it sits
		double ShhWithin = 0;        // the finger to its mouth, in a lamp this near
		double ShhChance = 0;        // of those that could, the ones that do
		double LookTurn = 0;         // its long turns when it stands: it observes, looks about, then idles, round again
		double ObserveSeconds = 0, LookAboutSeconds = 0;
		double LightReach = 0, LightReachLamp = 0, LightReachAgain = 0; // its first light; the first with the player's lamp on before its freeze; the next
		int32 MaxRounds = 0;         // lights a visit
	};
	// The Pale One's signature at a visit: its listen where it lost the player.
	struct FPaleListen
	{
		double ListenSeconds = 0, Sweep = 0, SweepRate = 0; // still this long, its head swept Sweep radians off its body at SweepRate
		int32 PerVisit = 0;
	};
	struct FVisit
	{
		double WaitSeconds = 0;      // out this long before its legs go or its light comes (the Tall One stands to be found, the Pale One gathers itself)
		double RoofWithin = 0;       // its light over a roof, the player known this near
		double TakeReach = 0;        // its reach to take (only where the scene lets it: FS47FieldChase::MayTake, FS47Taken::Gate)
		FTallWait Tall;              // zero but on the Tall One's card
		FPaleListen Pale;            // zero but on the Pale One's card
	};

	// ALIEN-GOALS-20261124 (TODO ALIEN-AI, «profiler som skiller seg på mål ... mål per figur gjenstår»): how it pursues. Its owner picks
	// its next intent from its card's goals (NextGoal) and maps it onto a state its legs or brain already have; no new mechanic:
	//   Investigate  a sound it took for the player, newer than its last sighting: it goes to that place (its chase's or brain's own way)
	//   Refind       lost from sight: it searches where the player most likely went, past its last sighting the way they were going
	//   Hold         lost from sight: it does not ring the place; it stands where it lost them, or beside the truck left idling near
	//                there (a place the scene gives, never the player), and watches, for its search's time
	//   Press        in sight: it comes on at its own pace (the Tall One's slow one)
	//   Observe      from cover, at a distance it keeps (further than a plain curious look)
	//   Show         now and then, unwatched, at its cover: upright and plain to see a moment, then it slips away (its flight)
	// Act is the state it maps onto. Every input is a clue (seen, heard, felt looked at) or the scene's (the anchor), never where the
	// player truly is: FGoalIn has no such field. s47.alien.Goals (1): 0 the owners act as before, the same answers tick for tick.
	enum class EAct : uint8 { None, Search, Approach, Hold, Peek, Withdraw, Num };
	struct FPursuit
	{
		EGoal Order[3] = { EGoal::Num, EGoal::Num, EGoal::Num }; // its goals, the first that applies wins (Num: none)
		double InvestigateFor = 0;   // Investigate: a sound this fresh at most (s)
		double KnownFor = 0;         // Refind and Show: a sighting (Show: any clue) this fresh at most (s)
		double RefindAheadM = 0;     // Refind: this far past its last sighting, the way the player was going
		double HoldAnchorM = 0;      // Hold: the anchor this near where it lost the player is where it holds; else where it lost them
		double HoldShortM = 0;       // Hold at an anchor without a hull: this far out from it, toward where it lost the player
		double HoldClearM = 0;       // Hold at an anchor with a hull (the truck): this far outside it (its body's radius and a margin),
		                             // off the face nearest where it lost the player
		double ObserveM = 0;         // Observe: the distance it keeps from where it knows the player
		double ShowEvery = 0, ShowSeconds = 0; // Show: once in so long at most, upright this long
	};
	struct FGoalIn
	{
		FVector Body = FVector::ZeroVector;
		bool bSeen = false;                          // in sight this step (or the lamp held on it: the player's own light)
		double SeenAge = 1e9;                        // since its last sighting (1e9: none)
		FVector SeenAt = FVector::ZeroVector;
		bool bHasBefore = false;                     // a sighting before that one, apart from it: the way the player was going
		FVector SeenBefore = FVector::ZeroVector;
		double HeardAge = 1e9;                       // since the last sound it took for the player (1e9: none)
		FVector HeardAt = FVector::ZeroVector;
		bool bWatched = false;                       // it feels looked at (no place)
		bool bAtCover = false;                       // stands at cover or a window it went to
		double SinceShow = 1e9;
		bool bHasAnchor = false;                     // the scene's place to hold (the truck left idling): never the player
		FVector Anchor = FVector::ZeroVector;
		FVector AnchorFwd = FVector::ZeroVector;     // its hull, if it has one: the long axis (three-space, Y up), and its half extents
		double AnchorHalfLength = 0, AnchorHalfWidth = 0;
	};
	// A place the scene gives to hold (the truck left idling): where, and its hull (HalfLength along Fwd, HalfWidth across; 0 none).
	struct FAnchor { FVector At = FVector::ZeroVector, Fwd = FVector::ZeroVector; double HalfLength = 0, HalfWidth = 0; };
	struct FGoalDo
	{
		EGoal Goal = EGoal::Num;                     // Num: no goal applies (as before)
		EAct Act = EAct::None;
		FVector Where = FVector::ZeroVector;         // where it goes, searches, holds; or looks, peeking
		bool bShow = false;
	};

	struct FCard
	{
		const TCHAR* Id = TEXT("");
		S47AlienAI::EKind Kind = S47AlienAI::EKind::Small;   // the shared brain's figure
		int32 VisitWho = -1;                                  // a site visit's kind (FS47FarmSite: 0 the small ones, 1 the low one, 2 the Tall One); -1 none
		ES47AlienKind Night = ES47AlienKind::Num;             // the night's lean it is (S47AlienKinds: its temper word, its signal); Num none
		EGoal Goal = EGoal::Investigate;
		ESign Sign = ESign::Peek;
		FLeans Leans;
		const TCHAR* Wants = TEXT("");                        // its goal, as the card has it
		const TCHAR* Shows = TEXT("");                        // its signature, as the player sees it
		const TCHAR* Owner = TEXT("");                        // its one decision owner
		FS47FieldChase::FTemper Legs;                         // only with a visit (VisitWho 0 to 2)
		FVisit Visit;                                         // zero for the small ones: their visit is their group's
		FPursuit Pursuit;                                     // ALIEN-GOALS-20261124: how it pursues (NextGoal)
		bool HasLegs() const { return VisitWho >= 0; }
		const S47AlienAI::FProfile& Brain() const { return S47AlienAI::Profile(Kind); }
	};

	SIGNAL47_API bool On(); // s47.alien.Profiles
	// The six cards, in S47AlienAI::EKind's order.
	SIGNAL47_API TConstArrayView<FCard> Cards();
	SIGNAL47_API const FCard& Card(S47AlienAI::EKind Kind);
	// A site visit's figure: 1 the low one (the Pale One's card), 2 the Tall One's, anything else the small ones' (as FS47FieldChase::Temper).
	SIGNAL47_API const FCard& OfVisit(int32 Who);
	// AGENDA2-20261124: a figure's card by the id the game shows it under (S47AlienAgenda::CrewAlias first): "crab", "crawler" and
	// "glimpse_crawler" the crab's one card; "small"/"roswell", "pale", "tall", "nordic", "cosmic" theirs; nullptr for a cryptid or anything else.
	SIGNAL47_API const FCard* OfFigure(const FString& Id);
	SIGNAL47_API const TCHAR* GoalName(EGoal Goal);
	SIGNAL47_API const TCHAR* SignName(ESign Sign);
	SIGNAL47_API const TCHAR* LeanName(ELean Lean);
	// One line for the log, with the numbers in use now (the card's, or its owner's own with s47.alien.Profiles 0).
	SIGNAL47_API FString Describe(const FCard& C);

	// For the self-test only, on the game thread: while one lives, On() is bCards (whatever s47.alien.Profiles says) and, given InTuned
	// (one card a figure, EKind's order), the cards are those.
	class SIGNAL47_API FTestHold
	{
	public:
		explicit FTestHold(bool bCards, TConstArrayView<FCard> InTuned = TConstArrayView<FCard>());
		~FTestHold();
		FTestHold(const FTestHold&) = delete;
		FTestHold& operator=(const FTestHold&) = delete;
	private:
		int32 WasForce = -1;
		const FCard* WasTuned = nullptr;
	};

	// ---- ALIEN-GOALS-20261124 ----
	SIGNAL47_API bool GoalsOn(); // s47.alien.Goals
	// Its next intent from its card's goals, in their order, on what it knows (In): pure, no world, no allocation, the same answer for
	// the same clues. It does not read s47.alien.Goals: its owners ask it only with GoalsOn().
	SIGNAL47_API FGoalDo NextGoal(const FCard& C, const FGoalIn& In);
	SIGNAL47_API const TCHAR* ActName(EAct Act);
	// For the self-test only, on the game thread: while one lives, GoalsOn() is bOn (whatever s47.alien.Goals says).
	class SIGNAL47_API FGoalsHold
	{
	public:
		explicit FGoalsHold(bool bOn);
		~FGoalsHold();
		FGoalsHold(const FGoalsHold&) = delete;
		FGoalsHold& operator=(const FGoalsHold&) = delete;
	private:
		int32 Was = -1;
	};

	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
