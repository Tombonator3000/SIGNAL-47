#pragma once

#include "CoreMinimal.h"

// ALIEN-AI-CONTRACT-20261122 (TODO ALIEN-AI, the step after S47AlienAIRisk; Codex' review of 19 November, Docs/Design/World/AlienAI):
// what a figure's brain may know of the player. It is given observations and only those, each with a place, an age and a source:
//   seen   a sight line from its own eye to the player's (its eyes' rules: reach, the night, how low the player keeps, where it looks)
//   heard  a sound it could hear where it stands (its ears' rules: reach, the wind, what stands between): the feet, the walkie, a can
//   told   what it was given: the visit's attention (a lamp on it, a sound the visit measured), a radio or scanner rumour, a door left
//          open
// The senses read the world and the player to make them (FS47RoswellBrain::Sense, FS47FieldChase::Sees, Hears and Observe,
// S47AlienAI::Observed); the brain decides from them alone and never reads where the player truly is. It may feel that it is looked at
// (FS47Observed::bWatched: «they run when they are seen», S47Stare), which gives it no place. The named exceptions are INVASION,
// whose figures came for the player and are given where he is, seen or not, through S47AlienAI::InvasionTrueReading and nowhere else,
// and (A17, Tom 22 November) the stillness rule's break, FS47RuleBreak: standing still in the dark is not enough against the one that
// breaks the rule, which goes by the true distance (fair: within 6 m something notices you).
// One decision owner per figure: Owners lists who decides for each figure, and which are not behind the contract yet. ALIEN-OWNER-20261123:
// the Tall One is the first with one owner in all its roles (FS47TallOne, S47TallOne.h: a site visit, Freeform's watcher, INVASION).
// s47.alien.Contract (1): 0 the old reads (a leaving small one goes away from the player's true feet; the field chase is handed them;
// the arroyo's low one, coming on within 6 m after its rule break, Spots the chase by the true distance alone, not by its own sight;
// the Tall One's owner at a visit is given the true reading, FS47TallOne::TrueReading).
// Plain data: no world, no allocation; the observations live on the stack for one step.

// What the player is known by: the three kinds of knowing.
enum class ES47Knew : uint8 { Seen, Heard, Told };
// Where a clue came from. Sight: a sight line. Feet: the player's steps. Own: a sound of the player's own body or hands (the walkie,
// breath, a flash). Thing: a thing that fell somewhere (a can, a stone): a lure, not the player. Sound: a sound whose maker it cannot
// tell. Lamp: a lit lamp on it. Visit: a sound the visit's attention measured for it. Radio, Scanner: a rumour. Door: a door left
// open. Invasion: the named exception, the true place.
enum class ES47From : uint8 { Sight, Feet, Own, Thing, Sound, Lamp, Visit, Radio, Scanner, Door, Invasion, Num };

struct FS47Clue
{
	FVector At = FVector::ZeroVector;  // where (three-space metres, Y up): a sighting's feet, a sound where it was made, the place told
	FVector Eye = FVector::ZeroVector; // a sighting: the player's eye as seen; else over At (S47Observe::Clue)
	double Age = 0;                    // seconds since it was so (0: this step)
	ES47From From = ES47From::Sight;
	ES47Knew Knew() const;
	bool Lure() const { return From == ES47From::Thing; } // heard: a thing somewhere, not the player
};

// One step's knowing, for one figure. Unset: nothing of that kind now.
struct FS47Observed
{
	TOptional<FS47Clue> Seen;   // the player in sight this step (Age 0)
	TOptional<FS47Clue> Heard;  // the sound heard best this step (Age 0)
	TOptional<FS47Clue> Held;   // the visit's attention: a lamp on it (Lamp) or a sound (Visit) that stops it and turns it to face that
	TOptional<FS47Clue> Told;   // a rumour with a place (Radio, Scanner, Door), its age as told
	bool bWatched = false;      // it feels the player's look on it (no place)
	bool bLampOnMe = false;     // looked at with a lit lamp
};

namespace S47Observe
{
	SIGNAL47_API bool Contract(); // s47.alien.Contract
	SIGNAL47_API const TCHAR* FromName(ES47From From);
	SIGNAL47_API ES47Knew KnewOf(ES47From From);
	// A clue at At (finite), Age seconds old; its eye is Eye if given, else a man's height over At.
	SIGNAL47_API FS47Clue Clue(ES47From From, const FVector& At, double Age = 0, const FVector* Eye = nullptr);
	// The same to the last bit (the risk tests compare runs by it).
	SIGNAL47_API bool Same(const FS47Observed& A, const FS47Observed& B);

	// Who decides for each figure, and how it knows the player.
	//   Contract  its brain gets observations only
	//   Named     a named exception (INVASION; the stillness rule's break, A17): the true place or distance, through one function that says so
	//   Old       not behind the contract yet: it reads the player's true place or distance (a scripted figure staged by where the
	//             player is, or a rule that knows on purpose); listed so that moving it is a decision
	enum class EPath : uint8 { Contract, Named, Old };
	struct FOwner { const TCHAR* Figure; const TCHAR* Owner; EPath Path; const TCHAR* Note; };
	SIGNAL47_API TConstArrayView<FOwner> Owners();
	SIGNAL47_API const TCHAR* PathName(EPath Path);
}

inline ES47Knew FS47Clue::Knew() const { return S47Observe::KnewOf(From); }
