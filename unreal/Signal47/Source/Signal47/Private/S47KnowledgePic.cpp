#include "S47KnowledgePic.h"
#include "HAL/IConsoleManager.h"

namespace
{
	TAutoConsoleVariable<int32> CvKnowledgePic(TEXT("s47.ui.KnowledgePic"), 1,
		TEXT("KNOWLEDGE-PIC-20261201: a Knowledge sheet shows the best photograph of its subject, else the pencil sketch of its file, else none. 0: no picture, as before."), ECVF_Default);
}

namespace S47KnowledgePic
{
	bool On() { return CvKnowledgePic.GetValueOnAnyThread() != 0; }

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
