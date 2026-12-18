#pragma once

#include "CoreMinimal.h"
#include "S47Observe.h"
#include "S47AlienAI.h"
#include "S47RoswellBrain.h"
#include "S47TownPeek.h"

// ALIEN-OWNER-20261123 (TODO ALIEN-AI, «Deretter: én beslutningseier per figur»; after FS47TallOne, S47TallOne.h, and FS47PaleOne,
// S47PaleOne.h). The small one's (Roswell's) one decision owner. Until now it had two: FS47RoswellBrain where FS47RoswellGroup moves it,
// and the shared brain where FS47DevWaves does. Every use of the figure where it acts on its own asks FS47SmallOne, in the role the
// scene gives it:
//   Roswell   every small one FS47RoswellGroup moves (SARO's shy ones, the director's watcher and yard hunt, a site visit's kind 0, F10's):
//             FS47RoswellBrain, its senses (Sense, the only reader of the player's true place) then its decision on their clues alone
//             (Decide), with the door unstick (PLAY-31-19) and the sneak fear (s47.alien.SneakFear) as the group sets them on it.
//   Watch     Freeform's watcher in normal play (s47.alien.InPlay: the small ones watch, S47AlienInPlay::KindFor) and F10's
//             (-S47AlienAI), FS47DevWaves's body: the shared brain (S47AlienAI::Think, Freeform use) on S47AlienAI::Observed.
//   Invasion  INVASION's small (FS47DevWaves): the same brain, INVASION use, through S47AlienAI::Observed, which gives INVASION its
//             named exception, S47AlienAI::InvasionTrueReading.
// The same answers in each role as before, tick for tick. What changes, at a site visit of the small ones (FS47FarmSite kind 0): the
// lesson «lamp off and still, and they pass» (the player's thought «It has lost me ... it is looking past me» and the field record
// rule-still-held) is taught only while none of them sees the player (FS47RoswellBrain::bSeesPlayer: its own eyes), not by the player's
// stillness alone; so the lesson is never taught while one of them is looking straight at them.
// Not its decisions (S47Observe::Owners): the light over a roof at a small ones' visit (the visit's: it comes over the roof the player is
// under, the ship's, not the small ones'), and the staged scenes it appears in (the door, the errand round SARO, the look in at a
// window), each on the old path until moving it is decided.
// s47.alien.SmallOwner (1), read every step: 0 the old path: FS47RoswellGroup ticks the brain itself, FS47DevWaves calls the shared brain
// itself (the same answers), and the visit teaches the lesson by the player's stillness alone, as before.
// Pure: no world, no allocation, nothing saved.
class SIGNAL47_API FS47SmallOne
{
public:
	static bool On(); // s47.alien.SmallOwner
	enum class ERole : uint8 { Roswell, Watch, Invasion };
	static const TCHAR* RoleName(ERole Role);
	static ERole RoleOf(S47AlienAI::EUse Use) { return Use == S47AlienAI::EUse::Invasion ? ERole::Invasion : ERole::Watch; }
	// The shared brain's figure this owner decides for in FS47DevWaves.
	static bool Owns(S47AlienAI::EKind Kind) { return Kind == S47AlienAI::EKind::Small; }

	// ---- Roswell: one step of its brain, as FS47RoswellGroup asks it (its senses read In; its decision only their clues) ----
	// ALIEN-GOALS-20261124: its card's goals (FS47RoswellBrain::bGoals, s47.alien.Goals), handed to it each step as the group hands it
	// its sneak; 0 the brain's own step, exactly as before.
	static void Tick(FS47RoswellBrain& Brain, double Dt, const FS47RoswellBrain::FInput& In, const FS47RoswellBrain::FWorld& World) { Brain.bGoals = S47AlienProfile::GoalsOn(); Brain.Tick(Dt, In, World); }

	// ---- ALIEN-GOALS-20261124 (review): its Show is a glimpse ----
	// It may stand up plain to see (FS47RoswellBrain::bMayShow, set by its group each step) only in the town peek's hours for a glimpse
	// (S47TownPeek::GlimpseHour: dark, and the glimpse tier where the player is), in a live Freeform night, and not on a night something
	// has already shown itself at that place, from the town peek's first night (S47TownPeek::FromNight) (ShownNight: at the town's four places the town peek's own night, FS47IndoorDread's
	// townPeekNight, which a show sets in turn; elsewhere the group's ShowNight). Outside that it observes without standing up.
	static bool MayShow(bool bLive, double Hour, int32 Night, bool bAwayOutdoors, int32 ShownNight)
	{ return bLive && Night >= S47TownPeek::FromNight && ShownNight != Night && S47TownPeek::GlimpseHour(Hour, Night, bAwayOutdoors); }

	// ---- the lesson at a small ones' visit: Out of them out now, Seeing of those that see the player with their own eyes ----
	// The player's stillness is passing them: someone is out, and none of them sees the player. (The old read: someone is out.)
	static bool PassesStill(int32 Out, int32 Seeing) { return Out > 0 && Seeing <= 0; }

	// ---- Watch and Invasion (FS47DevWaves): the shared brain for the small one, on what its role lets it know ----
	static S47AlienAI::FIntent Think(S47AlienAI::FBrain& B, S47AlienAI::FKnown& Mem, const S47AlienAI::FSense& Real, const FVector2D& Body,
		const FVector2D& Player, double BodyYaw, S47AlienAI::EUse Use, double Dt);
};
