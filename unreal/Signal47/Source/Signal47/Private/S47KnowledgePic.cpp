#include "S47KnowledgePic.h"

namespace S47KnowledgePic
{
	bool On() { return true; }

	FPick Pick(const TArray<FCand>& Prints, int32 SketchShape)
	{
		FPick Out;
		int32 Best = INDEX_NONE;
		for (int32 I = 0; I < Prints.Num(); ++I)
			if (!Prints[I].Url.IsEmpty() && (Best == INDEX_NONE || Prints[I].Grade >= Prints[Best].Grade)) Best = I;
		if (Best != INDEX_NONE) { Out.Url = Prints[Best].Url; return Out; }
		if (SketchShape > 0) Out.Sketch = SketchShape;
		return Out;
	}
}
