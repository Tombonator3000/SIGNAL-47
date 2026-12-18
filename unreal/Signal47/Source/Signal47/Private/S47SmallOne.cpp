#include "S47SmallOne.h"

// ALIEN-OWNER-20261123: see the header. Held by S47AlienAIRisk's self-test (lines "alien-ai-risk: S...").
bool FS47SmallOne::On() { return true; }

const TCHAR* FS47SmallOne::RoleName(ERole Role)
{
	switch (Role) { case ERole::Roswell: return TEXT("Roswell"); case ERole::Watch: return TEXT("watcher"); default: return TEXT("INVASION"); }
}

S47AlienAI::FIntent FS47SmallOne::Think(S47AlienAI::FBrain& B, S47AlienAI::FKnown& Mem, const S47AlienAI::FSense& Real, const FVector2D& Body,
	const FVector2D& Player, double BodyYaw, S47AlienAI::EUse Use, double Dt)
{
	// What its role lets it know (S47AlienAI::Observed: in INVASION the named exception, InvasionTrueReading; as a watcher what it saw
	// and heard), and the shared brain's Small on that. The same answers as FS47DevWaves's own call, held tick for tick.
	using namespace S47AlienAI;
	return S47AlienAI::Think(B, EKind::Small, Observed(Mem, EKind::Small, Real, Body, Player, BodyYaw, Use), Use, Dt);
}
