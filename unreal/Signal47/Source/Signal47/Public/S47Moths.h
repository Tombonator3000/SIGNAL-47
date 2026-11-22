#pragma once

#include "CoreMinimal.h"
#include "S47StationInsects.h"

class AS47Web;
class USceneComponent;
class UNiagaraComponent;

// MOTHS-SAME-20261115 (Tom, 15 November: «alle lys skal ha samme møll-fx som bensinstasjonen»): the one moth swarm of the game.
// The gas station's NS_S47_Insects (Tools/fx/import_station.py: small pale specks, 1.4 to 3.6 cm, orbiting 12 to 34 cm round a
// home in a box hung under the light) with the same tint, gain (s47.insects.Gain) and population rule (FS47StationInsects::InsectRate:
// the hour's moths, none in rain, a strong wind, the hush or the dark; half on Low). The canopy uses it with the whole tube field;
// the night life's lamps (S47NightLife: SARO's yard lamps, Caliche's street lamps and porch lights, the station's) with a small box
// each and a share of the canopy's count by the lamp's size, times its glow. The moths are never made bigger, only fewer.
//
// The system is in Git (made by Tools/fx); S47Fx::Make returns nullptr when it is absent or with -S47FxOff, and then the night
// life's old moth cloud (M_WebMoths) stays as the reserve.
namespace S47Moths
{
	extern const TCHAR* const System;
	/** A deactivated swarm at AtUE (world, cm) under Parent, its box Extent (half-size, cm: x, y across, z down from AtUE). */
	UNiagaraComponent* Attach(AS47Web* W, USceneComponent* Parent, const FVector& AtUE, const FVector& Extent, const TCHAR* Name);
	/** Every frame while on: the count (InsectRate times Share), the motes, the live wind in the component's terms and the tint. */
	void Drive(UNiagaraComponent* C, const FS47StationInsects::FIn& In, double Share);
	/** MOTHS-SAME-20261115 (Tom: the moths are too small at a distance): the flashlight's state, noted every frame by S47Night, so that a few moths
	 *  near the lit beam drift into it. s47.look.MothsSeen 0 = the swarms as they were (no distance growth, no extra density, no beam). */
	void NoteBeam(bool bOn);
	/** A lamp's swarm: its box and its share of the canopy's count (bBig: a sodium yard or street lamp; else a porch light). */
	FVector LampExtent(bool bBig);
	double LampShare(bool bBig);
	/** Tests: the lamp swarm keeps the canopy's rule, and a lamp has fewer than the canopy, a porch light fewer than a street lamp. */
	bool SelfTest(TArray<FString>& Lines);
}
