#pragma once
#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"
// PLAY-1127-B / TOM-1127-14 / TOM-1127-20 (playtest 27 Nov): one switch for the text and F10 fixes. 1 (default) = fixed, 0 = the old behaviour.
// PLAY-1127-B (7): s47.text.Burst1201 (default 1; 0 = as before): important lines keep ImportantSpacing apart in the message queue.
inline bool S47BurstOn()
{
 static TAutoConsoleVariable<int32> CVar(TEXT("s47.text.Burst1201"),1,TEXT("1 (default): important toast lines (danger, Dale, pay) keep 1.5 s apart and exact duplicates within 10 s are dropped (Dale's walkie lines are only delayed). 0: as before."),ECVF_Default);
 return CVar.GetValueOnAnyThread()!=0;
}
inline bool S47TextFixOn()
{
 static TAutoConsoleVariable<int32> CVar(TEXT("s47.text.Fix1127"),1,TEXT("1 (default): playtest 27 Nov text fixes (template fills, duplicate lines, developer text out of toasts, task note place first, F10 developer entries checked before moving). 0: the old text."),ECVF_Default);
 return CVar.GetValueOnAnyThread()!=0;
}
// MANUS-20261129 (first slice, nights 1 to 3): s47.text.Manus1 (default 1; 0 = the old text). Written player text only, never a recorded
// line. Tables built at start-up read it once. List of changes: ~/scratch-bm/night-20261130/MANUS_N13.md.
inline bool S47Manus1On()
{
 static TAutoConsoleVariable<int32> CVar(TEXT("s47.text.Manus1"),1,TEXT("1 (default): the revised written text for nights 1 to 3 (Ward's letter and sheet, Reyes's locker notes, the keys, the array's turn, the night log, the big night's prompts and morning sheet). 0: the old text. Tables built at start-up read it once."),ECVF_Default);
 return CVar.GetValueOnAnyThread()!=0;
}
inline const TCHAR* S47Manus1(const TCHAR* New,const TCHAR* Old){return S47Manus1On()?New:Old;}
