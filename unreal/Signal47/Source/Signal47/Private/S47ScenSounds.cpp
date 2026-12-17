#include "S47ScenSounds.h"
#include "S47Audio.h"

bool S47ScenSounds::Enabled(){return true;}

FString S47ScenSounds::Own(const US47Audio* A,const TCHAR* Key)
{
 if(!A||!Enabled()||!A->Buf.Contains(FString(Key)))return FString();
 return FString(Key);
}
