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
// Kept on purpose, and pinned here so that changing them is a decision: a figure knows when it is looked at though it does not see
// the player (FS47RoswellBrain::bPlayerSeesMe: «they run when they are seen», S47Stare), and INVASION's figures know where the player
// is (S47AlienAI::Begin: they came for him).
namespace S47AlienAIRisk
{
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
