#pragma once
#include "CoreMinimal.h"

class AS47Web;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UStaticMeshComponent;
class UTexture;

// NATURE-20261201 (Tom 1 Dec: «Fix all this and don't give up»; his mood pictures RealBiomes' Desert Cliffs, which we do not buy):
// one palette for the range, the mesas and the plain, shadow on the range and the mesas without any on the ground the player walks,
// and air that fades the far ranges to a warm blue-violet instead of painting them a cold white.
// - the range and the mesas draw with /Game/Nature's M_S47_NatureRange and M_S47_NatureMesa (Tools/nature/import_nature.py): the same
//   graphs as their own, with the palette terms, a march toward the sun through T_Nature_Height (Tools/nature/bake_height.py) and the
//   haze as the air's own light. Their own MIDs stay as they were and keep being toned by everyone who tones them; these copy from them.
// - the plain's day tint (S47MesaRock::ApplyFreeformGround) takes GroundGain.
// s47.look.Nature 1 (default); 0 is exactly as before: the old materials go back, nothing is multiplied. Tuning without a build:
// s47.nature.Set "Name=v;Name=r,g,b;R:Name=v;M:Name=v" over the defaults (R: the range only, M: the mesas only).
namespace S47Nature
{
	bool On();
	/** Every frame from S47FreeformTerrain::Reconcile, after the mesas. Range: the component with SM_FF_Range (null: none). */
	void Reconcile(AS47Web* W, UStaticMeshComponent* Range, UMaterialInstanceDynamic* RangeMid);
	/** What the range should draw with: the nature MID while on and made, else null (the caller keeps its own). */
	UMaterialInterface* RangeMaterial(const AS47Web* W);
	/** What the mesas should draw with: the nature mesa MID while on and made, else null. */
	UMaterialInterface* MesaMaterial(const AS47Web* W);
	/** The sharpened range (SM_S47_NatureRange) S47Nature has put on the range's component: it is the range all the same. */
	bool IsNatureMesh(const UStaticMesh* Mesh);
	/** The range's nature MID while on (its NHazeLight, NHazeAbsorb for whatever stands in the same air), else null. */
	UMaterialInstanceDynamic* AirSource();
	/** The plain's day tint is multiplied by this (white while off). Day: 1 by day, 0 at night (S47MesaRock DayAt). */
	FLinearColor GroundGain(float Day);
	/** SARO's corridor ground (the yard's flat sand, S47FreeformTerrain::CorridorMid) by day, over GroundGain (white while off). */
	FLinearColor YardGain(float Day);
	/** The station sand's underfoot (S47MesaRock TickUnderfoot) by day (white while off): round 21 split it from YardGain, so the yard's gain does not reach the gas station; StationGain keeps round 20's value. */
	FLinearColor StationGain(float Day);
	/** The plain's pale crust (caliche) by day is multiplied by this (white while off): the far flats read as a white lake. */
	FLinearColor CrustGain(float Day);
	/** SARO's yard ochre (S47SaroHeroDress, OchreTone) is multiplied by this (1 while off): its orange sand toward the plain. */
	float SaroOchre();
	/** Round 21 (Tom, 2 Dec: the yard read as an orange rectangle on the desert): SARO's ochre decals' colour is multiplied by this by day
	 *  (white while off, and at dusk and night), so the yard's sand is the desert's own hue; and their edges' Soft by SaroSoft (1 while off). */
	FLinearColor SaroTint();
	float SaroSoft();
	/** The yard's dust decals take only SaroDustK of SaroTint (white while off): the full tint on the paler dust read pink-grey. */
	FLinearColor SaroDustTint();
	/** By day the yard's dust decals' opacity times SaroDustOp (1 while off, and at dusk and night). */
	float SaroDustOpacity();
	/** Round 32: a SARO yard value from s47.nature.Set's built-in values or the cvar (SaroJit, SaroFollow, SaroVeil...) while on; Off while off
	 *  (each caller's Off is its old behaviour). */
	float SaroYard(const TCHAR* Name, float Off);
	/** The plain's creosote colour (S47Flora, per copy, linear) is multiplied by this (1,1,1 while off): its fresh green toward a dry olive grey. */
	FVector BushTint();
	/** Round 8: the creosote's dusty olive-grey atlas (/Game/Nature/T_Nature_CreosoteDusty, Tools/nature/make_creosote_dusty.py) for its
	 *  MID's Map while on; null while off or not imported (the creosote's own atlas then). */
	UTexture* CreosoteMap();
	/** Changes when BushTint does (S47Flora makes its cells again). */
	uint32 BushStamp();
	/** Round 12: the cholla's tint (ChollaTint in s47.nature.Set), white while off; in BushStamp too. */
	FVector ChollaTint();
	/** Changes whenever anything GroundGain reads changes, so the tint is written again. */
	uint32 GroundStamp();
	void Report(const AS47Web* W, TArray<FString>& Lines);
}
