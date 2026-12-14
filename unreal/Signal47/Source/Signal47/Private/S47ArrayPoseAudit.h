#pragma once
#include "CoreMinimal.h"

class AS47Web;

// Shared by receiver search and disk Continue. MixedPads expects the ARRAY5 fixture.
bool S47AuditArrayPose(AS47Web* Web, bool Shift998, bool MixedPads,
                       TFunctionRef<bool(bool, const FString&)> Check);
