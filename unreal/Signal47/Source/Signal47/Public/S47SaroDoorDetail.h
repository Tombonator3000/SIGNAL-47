#pragma once

#include "CoreMinimal.h"

class AS47Web;

// Visual children only. The exported doors retain their pivots, proxies and state.
namespace S47SaroDoorDetail
{
 bool Build(AS47Web* World);
 bool Audit(AS47Web* World, TArray<FString>& Lines);
 // DOORFIT2-20261125: the visitor entrance's and the service door's export leaves fitted to their frames with a stop (s47.look.DoorFit;
 // 0 the export's own transform), and the pure check of the numbers
 bool BuildFit(AS47Web* World);
 bool FitSelfTest(TArray<FString>& Lines);
}
