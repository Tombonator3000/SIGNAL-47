#include "S47TextCritic.h"
#include "HAL/IConsoleManager.h"

namespace
{
 // Function-local so a text table built at static-initialisation time in another file can ask safely (such a table reads the setting once, at start-up).
 TAutoConsoleVariable<int32>& Cv()
 {
  static TAutoConsoleVariable<int32> C(TEXT("s47.text.Critic1127"),1,TEXT("TEXT-CRITIC1-20261127: 1 the text critic's wording (no \"taken\", plain verbs, shorter toasts, US spelling, photo pay at the wet bench); 0 the old texts. Tables built at start-up read it once."));
  return C;
 }
}

namespace S47TextCritic
{
bool On(){return Cv().GetValueOnAnyThread()!=0;}
FString Us(const FString& S){return On()?S.Replace(TEXT("bonnet"),TEXT("hood")):S;}
}
