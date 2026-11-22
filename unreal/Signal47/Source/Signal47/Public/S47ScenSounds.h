#pragma once
#include "CoreMinimal.h"

class US47Audio;

// SCEN-SOUNDS-20261122 (Tom 22 Nov 20:50, "resten ok"): the scenarios' own synthesised cues (unreal/AudioSource/sfx/scen_*.wav, made by
// unreal/AudioSource/provenance/scenario-pack/gen_scenario_pack.py, cut by cut_scenario_cues.py), played in place of the stand-ins the
// scenarios used (gravel steps, metalTap, sine beeps, radio clicks). The names are the keys audio-raw.py gives them (camel of the file):
//   scenRoofScrape, scenTinScrape  scenario L (S47SiegePlay; the haul road's claws on the hood as well)
//   scenHeartbeatPair, scenWarningRise  scenario M (S47RedHillPlay)
//   scenCbKeyup  scenario N (S47HaulroadPlay)
// s47.scen.OwnSounds 0 keeps the stand-ins; a build without the files (the public repository has no audio) keeps them too.
namespace S47ScenSounds
{
 bool Enabled();
 // The key to play when s47.scen.OwnSounds is on and this build has the cue; empty otherwise (then play the stand-in).
 FString Own(const US47Audio* A,const TCHAR* Key);
}
