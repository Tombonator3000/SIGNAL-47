#pragma once
#include "CoreMinimal.h"

// TEXT-CRITIC1-20261127 (story-analysis-20261127/TEKST_KRITIKK.md): player-facing wording fixes in one place.
//   s47.text.Critic1127  1 (default): the new words (no "taken" in game text, plain verbs for RETAIN, shorter toasts, US spelling,
//                           no CE5, photo pay at the wet bench); 0: the old texts, kept at each call site as the second argument.
// Nothing here is saved; only the text on screen changes.
namespace S47TextCritic
{
 SIGNAL47_API bool On();
 // The new text, or the old one with the variable at 0.
 inline const TCHAR* T(const TCHAR* New,const TCHAR* Old){return On()?New:Old;}
 // US spelling for text read from data files (events.json): bonnet -> hood.
 SIGNAL47_API FString Us(const FString& S);
}
