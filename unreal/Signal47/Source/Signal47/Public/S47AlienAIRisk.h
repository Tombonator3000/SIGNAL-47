#pragma once

#include "CoreMinimal.h"

// ALIEN-AI-RISK-20261120 (TODO ALIEN-AI, first step; Codex' review of 19 November, Docs/Design/World/AlienAI/LAERDOM.md): three risk
// tests of whether the figures decide from something they cannot know. Run by -S47SelfTest, lines "alien-ai-risk:".
//
//   1  a hidden player: the same seed and the same things seen and heard, only where the unseen, silent player stands (and looks)
//      differs. Every decision must be the same, tick for tick; if not, the line names the input field that carried it.
//   2  two sounds at once: a weak one it can hear and a loud one behind a wall. After the ears' own rules (reach, wind, what stands
//      between) it goes by the one it hears best, not the one that was loudest where it was made.
//   3  two hidden routes: the player breaks sight and takes one way or the other, unseen and unheard. What the figure then does must
//      not depend on which; with the main door shut, the way round is found, both ways, and a put-off route search is not a shut one.
//
// Each test has a control that feeds it the hidden value as something perceived (a wall of glass, a sound from where the player is,
// the old rule): the control must tell the runs apart, or the test proves nothing.
//
// ALIEN-AI-CONTRACT-20261122 (S47Observe.h), lines "alien-ai-risk: C...": the same three through the observation contract. The senses
// give the same clues (seen, heard, held, told: a place, an age, a source) whatever is hidden; the clues alone (FS47RoswellBrain::Decide,
// no FInput) give the same decisions tick for tick; a small one leaves from what it knows (west or east, the same way) where the old
// read (Leave from the true feet) parted; of a loud sound behind a wall and two in the open, the louder in the open is the clue; the
// field chase never needs the player's feet; a rumour is taken as old as told; one decision owner per figure, INVASION the one named
// exception (S47AlienAI::InvasionTrueReading), the figures not yet behind the contract listed (S47Observe::Owners).
//
// ALIEN-OWNER-20261123 (S47TallOne.h), lines "alien-ai-risk: O...": one decision owner per figure, the Tall One first. At a visit its
// owner (FS47TallOne) does the same tick for tick wherever the unseen, silent player stands, granted its light and its reach: a planned
// sitter stays down, a visit's own gets up only when its wait is over; the old read of the true distance parts (the control). Seen
// within its rise distance it gets up, a step heard stirs it but gives no place to light or take by; in the lamp it freezes, then the
// finger; its light and reach go by the sighting. Fed the true reading it decides as the site's old reads did (the old path's answers).
// As Freeform's watcher and in INVASION it is the shared brain's own call, tick for tick (INVASION keeps the true reading), and the
// owners' list has the Tall One under FS47TallOne in each of its three roles, its staged scenes on the old path.
//
// ALIEN-OWNER-20261123 (S47PaleOne.h), lines "alien-ai-risk: P...": the Pale One's owner (FS47PaleOne), its legs a real chase. At a visit,
// unseen and unheard wherever the player stands, it does the same tick for tick: to where it was drawn, a listen there (still, its head
// turning both ways), the search, giving up, and no light over a roof or reach though granted; the old read of the true distance parts
// (the control), and with its listen off it searches at once at its legs' pace. Seen it may bring the light over a roof within 14 m and
// take within 1.9 m only when the scene lets it; a lamp held on it is the player's place; a step heard is no place to light, take or rush
// by. Its listen begins where it finds nobody and ends at once when it sees or hears the player; twice a visit at most; a flash holds it
// and lets it go. Fed the true reading it decides as the site's old reads did. As Freeform's watcher and in INVASION it is the shared
// brain's own call (INVASION keeps the true reading); the owners' list has the Pale One under FS47PaleOne in its three roles, the feed
// store's on the old path, and the stillness rule's break still its own named exception.
//
// ALIEN-OWNER-20261123 (S47SmallOne.h), lines "alien-ai-risk: S...": the small ones' owner (FS47SmallOne). Its Roswell role through it is
// the brain's own step, tick for tick (test 1's wall run); as Freeform's watcher and in INVASION it is the shared brain's own call
// (INVASION keeps the true reading); a visit's lesson "lamp off and still, they pass" is taught only while none of them sees the player;
// the owners' list has the small ones under FS47SmallOne in their three roles, their staged scenes on the old path.
//
// ALIEN-GOALS-20261124 (S47AlienProfile.h, NextGoal), lines "alien-ai-risk: G...": each figure's owner picks its next intent from its
// card's goals. G1 the same clues give each figure its own choice (lost from sight: the small ones show themselves, the Pale One searches
// past its sighting the way the player went, the Tall One holds, beside the idling truck when it is near; a newer sound: the Pale One
// investigates it; in sight: the Tall One presses on). G2 no goal reads the hidden player: the Pale One's and the Tall One's visits, and
// the small ones through their owner, with their goals on, do the same tick for tick wherever the unseen player is, and the controls
// (the hidden place fed in) part. G3 s47.alien.Goals 0 is the old choice, tick for tick, and with the goals on the same visits part.
//
// Kept on purpose, and pinned here so that changing them is a decision: a figure knows when it is looked at though it does not see
// the player (FS47RoswellBrain::bPlayerSeesMe: «they run when they are seen», S47Stare), and INVASION's figures know where the player
// is (S47AlienAI::Begin: they came for him).
namespace S47AlienAIRisk
{
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
