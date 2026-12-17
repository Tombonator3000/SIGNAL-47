#pragma once
#include "CoreMinimal.h"
// S47: text.Burst1201, text.Fix1127, text.Manus1 burned in (always enabled)
inline bool S47BurstOn(){return true;}
inline bool S47TextFixOn(){return true;}
inline bool S47Manus1On(){return true;}
inline const TCHAR* S47Manus1(const TCHAR* New,const TCHAR* Old){return New;}
