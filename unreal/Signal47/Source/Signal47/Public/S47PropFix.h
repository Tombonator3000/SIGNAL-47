#pragma once

#include "CoreMinimal.h"

class US47Main;

// PROP-FIX-20261124 (Tom's pictures of 0.9.203: "things that go into each other"). The control room's west wall and console, put
// right without a new model: s47.look.PropFix 1 (the default); 0 is the placement of 0.9.203. What and why: S47PropFix.cpp.
// The same file walks the props of SARO's rooms for boxes that go into each other and for things that stand in the air
// (s47.dev.PropClash 1 once, or -S47PropFixShots): log lines "S47: prop clash: A x B overlap ... cm".
namespace S47PropFix
{
 SIGNAL47_API bool On();
 SIGNAL47_API void SetForTest(bool bEnabled);
 void Update(US47Main* M, double Dt);
 // Whether the room stands as the switch says (every part moved or put back, or told in the log why not).
 bool Settled(US47Main* M);
 // The walk: every drawn prop under SARO's control room and annex. Lines as they go to the log; the number of findings.
 int32 Walk(US47Main* M, TArray<FString>& Lines);
 // The rules on the west wall's measured boxes: 0.9.203's placement must be found out, the fixed one must be clean.
 bool SelfTest(TArray<FString>& Lines);
}
