#pragma once
#include "CoreMinimal.h"

// WALKIE-NOISE-20261124 (Tom, 24 November, outside the farm: «kanskje legg inn noe hvis spilleren kontakter Dale på walkien når
// aliens er i nærheten? En effekt (spilleren lager lyd)»). Keying the set is a noise, and so is Dale's voice squawking out of it:
// both go on the world's own noise channel (S47Noise::Make, as the camera's flash does, own: it tells where the player is), which
// the small ones' ears (FS47RoswellGroup -> FS47RoswellBrain::Offer), a visit at a place (FS47FarmSite: it stops and turns to the
// sound, and its chase sense) already hear by their own rules; nothing new decides anything, and no taking, tier or cap is touched.
// Only when a body or a visit is within Range (the channel's own furthest listener, a visit at Reach x ListenK; through walls less):
// the set's hiss breaks open, the night's small life goes still for a few seconds, a little attention (CallAttention: a photograph's
// base, a sixth of a close one), the first time a thought, one log line "S47: walkie noise: ...", and Dale, reached later that
// night, warns (DaleIds, in the walkie table). The quiet way: off channel 1 (Y) Dale's voice does not come. s47.walkie.Noise 0: as before.
namespace S47WalkieNoise
{
 SIGNAL47_API bool On();
 constexpr double CallLoud=2.,ReplyLoud=1.5;   // S47Noise loudness: the flash is 2 (heard to 20 m by the small ones)
 constexpr double ListenK=1.5,WallK=.5;        // a visit at a place hears out to Reach x 1.5 (FS47FarmSite); shut in, half
 constexpr double CallAttention=1.,ReplyAttention=.5;
 SIGNAL47_API double Range(double Loud,bool bIndoors);
 SIGNAL47_API bool Heard(double Dist,double Loud,bool bIndoors,bool bOn);
 SIGNAL47_API const TCHAR* Thought();
 SIGNAL47_API TArrayView<const TCHAR* const> DaleIds();
 SIGNAL47_API int32 PickDale(int32 Last,uint32 Roll);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
