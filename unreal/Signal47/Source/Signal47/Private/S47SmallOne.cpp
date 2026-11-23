#include "S47SmallOne.h"
#include "HAL/IConsoleManager.h"

// ALIEN-OWNER-20261123: see the header. Held by S47AlienAIRisk's self-test (lines "alien-ai-risk: S...").
namespace S47SmallOneLocal
{
	TAutoConsoleVariable<int32> CvOwner(TEXT("s47.alien.SmallOwner"), 1, TEXT("ALIEN-OWNER-20261123 (TODO ALIEN-AI: one decision owner per figure; after s47.alien.TallOwner and s47.alien.PaleOwner): 1 the small one's one decision owner (FS47SmallOne) decides for it in each of its roles: its Roswell brain where FS47RoswellGroup moves it (the door unstick and the sneak fear as before), the shared brain as Freeform's watcher and in INVASION (INVASION keeps its named exception, the true reading), the same answers as before; and at a small ones' site visit the lesson \"lamp off and still, and they pass\" (the thought and rule-still-held) is taught only while none of them sees the player with its own eyes. 0 the old path: the group and FS47DevWaves call the brains themselves, and the lesson goes by the player's stillness alone. Read every step."));
}

bool FS47SmallOne::On() { return S47SmallOneLocal::CvOwner.GetValueOnGameThread() != 0; }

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
