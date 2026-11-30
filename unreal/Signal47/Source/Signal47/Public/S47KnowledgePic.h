#pragma once
#include "CoreMinimal.h"

// KNOWLEDGE-PIC-20261201 (Tom, PLAY-1126-12: "burde det automatisk komme skisse og/eller bilde hvis tatt"): a Knowledge sheet shows the best
// photograph taken of its subject (highest grade, the newest of equals); with none, the pencil sketch the unknown's file holds (S47Dossier::ESketch);
// with neither, nothing. s47.ui.KnowledgePic 1 (default); 0: no picture on the sheet, as before.
namespace S47KnowledgePic
{
	SIGNAL47_API bool On();
	struct FCand { FString Url; int32 Grade = -1; }; // a developed print of the subject, in the order the album keeps them (oldest first)
	struct FPick { FString Url; int32 Sketch = 0; };  // Url set: the photograph; else Sketch > 0: the pencil sketch; else nothing
	SIGNAL47_API FPick Pick(const TArray<FCand>& Prints, int32 SketchShape);
}
