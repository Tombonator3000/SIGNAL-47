#include "S47TextCritic.h"
#include "HAL/IConsoleManager.h"

// S47: text.Critic1127 burned in (always enabled)

namespace S47TextCritic
{
bool On(){return true;}
FString Us(const FString& S){return S.Replace(TEXT("bonnet"),TEXT("hood"));}
}
