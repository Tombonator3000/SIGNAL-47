#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"
#include "S47Observe.h"

// FIELD-CHASE-20261114 (Tom, 14 November: «Jakt i feltet», FORBEDRINGSFORSLAG and DECISIONS «Tom 14. november»). A body at a visit
// out in the field knows only what it saw or heard: it hunts the player while it sees them, goes to where it last saw or heard them
// when it does not, looks round there in a short ring, and gives up if it does not find them again. Sight is a real line of sight
// (the owner's traces on ECC_Visibility: walls, ground, buildings, the truck), cut by distance and by the night (S47Weather::
// SightScale: the moon, blowing sand), and made longer by a lit lamp, running or the truck; a player low, still and dark is seen from
// least far (S47Sneak). Hearing is the feet (S47Sneak::StepReach), the truck starting and things that fall (S47Noise), muffled by
// what stands between beyond a few metres.
//
// Each kind keeps its own temper (Temper): the small ones curious and quick to give up (their moving is FS47RoswellBrain's, which
// takes SearchSeconds and SearchRadius from here), the low one patient, with good ears and a long search, the tall one seeing far,
// slow to notice and freezing in a lamp (the owner's FS47FarmSite holds it still while the beam is on it).
//
// The night's limit (Tom: at most one dangerous meeting a night) is the owner's: with AllowHunt false the body may look at the player
// but does not hunt them (ECue::Passed). No taking without a sign first: MayTake is only true in a hunt whose start was shown (the
// thought, the sound) at least TakeAfterSign seconds ago, with the player in sight. Positions are the game's three.js metres, Y up.
// ALIEN-AI-CONTRACT-20261122 (S47Observe.h): the chase decides on clues (Step on FS47Observed): the player where it saw them, a sound
// or a lamp where it heard or saw it go up. Sees and Hears are its senses and Observe packs their answers; the chase itself is never
// handed where the player is. s47.alien.Contract 0: the owner hands the player's feet to the old Step, as before (the same answers).
class SIGNAL47_API FS47FieldChase
{
public:
	enum class EPhase : uint8 { Unaware, Hunt, Search, Lost };
	enum class ECue : uint8 { None, Began, Searching, Found, GaveUp, Passed };
	enum class EBy : uint8 { Sight, Sound, Light };
	struct FTemper
	{
		double SeeReach = 24;        // metres, a player standing, walking, lamp off, on a half-moon night
		double ViewDot = .34;        // how far round it looks while it is not alert (cosine off its facing)
		double HearK = 1;            // times S47Sneak's reach of the feet
		double NoticeSeconds = .6;   // in sight this long before it hunts
		double MemorySeconds = 6;    // hunting blind this long (a way it cannot take) before it searches where it is
		double SearchSeconds = 12;   // the ring round the last place, before it gives up
		double SearchRadius = 4;
		double WalkSpeed = 1;        // unaware, to where it was drawn; and going away
		double HuntSpeed = 1.8;      // seeing the player, further than NearWithin
		double NearSpeed = 3.2;      // seeing the player, within NearWithin (0: none)
		double NearWithin = 13;
		double BlindSpeed = 2;       // hunting where it last saw or heard them
		double SearchSpeed = 1;
		double ReacquireK = .5;      // NoticeSeconds times this to find them again while it searches
		bool bFreezesInLamp = false;
	};
	/** 0 the small ones, 1 the low one (the crab), 2 the tall one; anything else the small ones. ALIEN-PROFILE-20261123: the figure's
	 *  card's legs (S47AlienProfile::OfVisit(Who).Legs); with s47.alien.Profiles 0 its own, OwnTemper (the same numbers today). */
	static const FTemper& Temper(int32 Who);
	/** The tempers as they stood on 23 November, kept here: the old path (s47.alien.Profiles 0), and what the cards are held to. */
	static const FTemper& OwnTemper(int32 Who);

	struct FSense
	{
		FVector BodyEye = FVector::ZeroVector, BodyForward = FVector(1,0,0);
		FVector PlayerEye = FVector::ZeroVector, PlayerFeet = FVector::ZeroVector;
		double PlayerSpeed = 0, Lowness = 0; // measured m/s; AS47Walker::Sneak (0 standing, 1 crouched, 2 hidden)
		bool bLampOn = false, bLampRaised = false, bDriving = false, bDriveStarted = false;
		double SightScale = 1, HearScale = 1;
		// Things that fell just now (S47Noise::Fresh), every one: Hears takes each through its own rules (reach, the wind, what
		// stands between) and goes by the one heard best, as the small ones do (FS47RoswellBrain::Offer). None is picked beforehand.
		struct FFell { FVector At = FVector::ZeroVector; double Loud = 0; };
		TArray<FFell, TInlineAllocator<4>> Noises;
	};
	/** True: nothing in the way from the first point to the second. */
	using FClear = TFunctionRef<bool(const FVector&, const FVector&)>;
	static double SightReach(int32 Who, const FSense& S);
	static bool Sees(int32 Who, const FSense& S, FClear Clear, bool bAlert);
	static TOptional<FVector> Hears(int32 Who, const FSense& S, FClear Clear, EBy& OutBy);

	/** A new body out: it was drawn to Drawn (where the player stood) and knows nothing more yet. */
	void Reset(int32 InWho, const FVector& Drawn);
	/** It has the player now, at At (a test, or a visit whose player counts as noticed). bSigned: as if the sign was long since shown. */
	ECue Spot(const FVector& At, bool bSigned);
	/** LOOP-R3C-20261116: a chase already on (hunting or searching after a shown sign) learns where the player is now: it hunts At,
	 *  the sign's clock and everything else as they were (no new start, no new sign). False: no chase was on (use Spot). */
	bool Know(const FVector& At);
	/** ALIEN-GOALS-20261124 (S47AlienProfile::NextGoal, Refind): a search on now looks round At instead, from where the body stands
	 *  (its time left as it was; a new ring from there). False: not searching, or At not finite. Its owner's, on what it knows. */
	bool Recentre(const FVector& At, const FVector& BodyFeet);
	// The old read (s47.alien.Contract 0, and the older tests): the player's feet handed in, read only where it sees them.
	ECue Step(double Dt, bool bSeen, const TOptional<FVector>& Heard, EBy HeardBy, const FVector& PlayerFeet, const FVector& BodyFeet);
	/** ALIEN-AI-CONTRACT-20261122: the chase on what the body knows this step (Observe). It takes no rumours (FS47Observed::Told) yet. */
	ECue Step(double Dt, const FS47Observed& Obs, const FVector& BodyFeet);
	/** The senses' answers as clues: seen (SeenFeet, the player's feet, is read only then), a sound heard or a lamp seen go up (Heard). */
	static FS47Observed Observe(bool bSeen, const FVector& SeenFeet, const TOptional<FVector>& Heard, EBy HeardBy);
	void SetAllowHunt(bool bAllow) { bAllowHunt = bAllow; }

	EPhase Phase() const { return Now; }
	bool Alert() const { return Now == EPhase::Hunt || Now == EPhase::Search; }
	bool Hunted() const { return bBegan; }
	bool HasLast() const { return bLast; }
	FVector LastKnown() const { return Last; }
	FVector SearchCentre() const { return Centre; }
	double SearchLeft() const { return Left; }
	double SignAge() const { return SignAt; }
	bool SeenNow() const { return bSeenNow; }
	int32 Kind() const { return Who; }
	/** Where the body walks now, and how fast (ToPlayer: its distance to the player, for the low one's last rush). */
	FVector Goal() const;
	double Speed(double ToPlayer) const;
	static constexpr double TakeAfterSign = 3.0;
	bool MayTake() const { return Now == EPhase::Hunt && bSeenNow && bBegan && SignAt >= TakeAfterSign; }

	static const TCHAR* PhaseName(EPhase Value);
	static const TCHAR* CueName(ECue Value);
	/** The player's thought at a cue, in the game's English; empty for none. */
	static FString CueThought(ECue Cue, int32 Who, EBy By);
	/** True: the chase may begin tonight (one dangerous meeting a night; ChasedNight the night of the last one, 0 none). */
	static bool MayHuntTonight(int32 Night, int32 ChasedNight) { return Night > 0 && Night != ChasedNight; }
	static bool SelfTest(TArray<FString>& Lines);

private:
	int32 Who = 0;
	EPhase Now = EPhase::Unaware;
	FVector Drawn = FVector::ZeroVector, Last = FVector::ZeroVector, Centre = FVector::ZeroVector, Ring = FVector::ZeroVector, Away = FVector::ZeroVector;
	bool bLast = false, bBegan = false, bSeenNow = false, bAllowHunt = true;
	double Notice = 0, Unseen = 0, Left = 0, Turn = 0, RingAge = 0, SignAt = 1e6;
	ECue Begin(const FVector& At);
	// NotSeenAt: the place taken where nothing is seen and the chase still asks for one (no state reaches that: Unaware notices only
	// what it sees): the old Step's player feet, else where it was drawn.
	ECue StepOn(double Dt, const FS47Observed& Obs, const FVector& BodyFeet, const FVector& NotSeenAt);
	void StartSearch(const FVector& At, const FVector& BodyFeet);
	void GiveUp(const FVector& BodyFeet);
};
