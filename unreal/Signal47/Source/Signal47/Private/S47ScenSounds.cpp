#include "S47ScenSounds.h"
#include "S47Audio.h"
#include "HAL/IConsoleManager.h"

namespace S47ScenSoundsLocal
{
 TAutoConsoleVariable<int32> CvOwn(TEXT("s47.scen.OwnSounds"),1,TEXT("SCEN-SOUNDS-20261122: 1 the scenarios L, M and N play their own synthesised cues (the claws on roof and tin, the heartbeat and the warning rise, the CB's keying); 0 the stand-ins as before."),ECVF_Default);
}

bool S47ScenSounds::Enabled(){return S47ScenSoundsLocal::CvOwn.GetValueOnGameThread()!=0;}

FString S47ScenSounds::Own(const US47Audio* A,const TCHAR* Key)
{
 if(!A||!Enabled()||!A->Buf.Contains(FString(Key)))return FString();
 return FString(Key);
}
