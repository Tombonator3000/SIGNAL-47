#pragma once
#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"
// PLAY-1127-B / TOM-1127-14 / TOM-1127-20 (playtest 27 Nov): one switch for the text and F10 fixes. 1 (default) = fixed, 0 = the old behaviour.
inline bool S47TextFixOn()
{
 static TAutoConsoleVariable<int32> CVar(TEXT("s47.text.Fix1127"),1,TEXT("1 (default): playtest 27 Nov text fixes (template fills, duplicate lines, developer text out of toasts, task note place first, F10 developer entries checked before moving). 0: the old text."),ECVF_Default);
 return CVar.GetValueOnAnyThread()!=0;
}
