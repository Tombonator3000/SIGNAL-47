#pragma once

#include "CoreMinimal.h"

class US47Main;
class FS47TripoNpcs;

// NPC-TALK-20261124 (Tom, 0.9.203 at the Mesa at 19:50: "The waitress stands far away from where you can press to talk to her... it
// must be on her and follow her around"). The talk prompt was a fixed box (the diner's waitress proxy behind the hatch, the gas
// station's night window, the substation's door, the souvenir shop's stoop) while the people walk their day (S47TownDay). Now each
// one who walks has a use box round the body itself (the torso and head, on the same use trace as everything else) that goes where
// the body goes, answers from talking distance (2.5 m) and only while the body is drawn there. Using it holds their walk: they stop
// and turn to the player for the talk, and go on with their day when it closes. At their post the talk is the post's own, as before;
// met elsewhere it is the same talk without the post's narration (FS47Predecessor::TalkAbroad); the cook's own, short.
// The fixed spots stay only where the talk is across a counter and only while someone is there: the Mesa's hatch (the waitress on
// her shift, the cook pouring through it: S47DinerProps). While a band (S47NpcPanel) is open with a speaker whose body is near, the
// view turns gently to that body. s47.npc.TalkOnBody (default 1; 0: as before, the fixed spots only, nobody stops or turns).
namespace S47NpcTalk
{
	SIGNAL47_API bool On();
	// The people who walk (FS47TripoNpcs' role, FS47Townsfolk's key, the prompt, the speaker as their talks name them).
	struct FMover { const TCHAR* Role; const TCHAR* Folk; const TCHAR* Label; const TCHAR* Speaker; };
	SIGNAL47_API const TArray<FMover>& Movers();
	// "npc:deputy": the use id of a mover's body box.
	SIGNAL47_API FString UseId(const FString& Role);
	// Pure: the use box round a body whose feet are at Feet (any space, centimetres, Z up) and that is Sit seated (0 standing to 1):
	// its centre and half sizes. The centre is over the feet; the box holds the torso and the head.
	SIGNAL47_API void BoxAt(const FVector& Feet, double Sit, FVector& OutCentre, FVector& OutHalf);
	constexpr double TalkRange = 2.5; // metres from the eye to the box
	// The Mesa's hatch (diner:waitress, S47DinerProps): its prompt only while somebody is behind it (S47TownDay::Counter: the waitress
	// on her shift, the cook pouring through it); Label as it was with the switch off or no day running.
	SIGNAL47_API FString HatchLabel(const US47Main* M, const FString& Label);
	// Pure: the hatch's prompt by who is behind the counter (S47TownDay::Counter): "The waitress", "The hatch" (the cook, unseen), none.
	SIGNAL47_API FString HatchLabelOf(const FString& Behind, bool bNight);
	// A post's own talk (the gas station's night window) with its person somewhere else by the day: true while the switch is on, a day
	// runs and Role is not at the post (the window then has nobody behind it).
	SIGNAL47_API bool AwayFromPost(const FString& Role);
	// Each frame, after FS47TripoNpcs has placed its bodies: the boxes follow them, the held walk lets go when the talk closes, and the
	// view turns toward an open band's speaker.
	SIGNAL47_API void Step(US47Main* M, const FS47TripoNpcs& Npcs, double Dt);
	// The self-test lines: for each mover with a day, at hours through its plan, the box sits on the body (within .3 m).
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
