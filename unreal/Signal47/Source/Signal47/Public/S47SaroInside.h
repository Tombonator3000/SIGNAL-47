#pragma once

#include "CoreMinimal.h"

class US47Main;

/**
 * SARO-INSIDE-20261201 (TOM-1127-05, the interior part; Tom 26 Nov: one area at a time, one style, the look upgrades on by default).
 * The station's rooms (control room, corridor, Records, the operations office, the restroom) as a 1986 photograph would have them:
 * every ceiling tube one kind (cool-white fluorescent as daylight film saw it, a little green), the tubes' light kept under the fittings
 * (pools on the floor, scallops on the walls, the ceiling's corners darker), wear where people touch and sweep (the walls' feet, the floor
 * along them, the corners under the ceiling), and a little dust in the air the windows' light lies in. Nothing here touches the sky,
 * the stars, the global fog, the exposure, the yard (s47.look.SaroHero) or the Records bleed guard (s47.look.RecordsBleed).
 *
 * s47.look.SaroInside 1 (default; 0: the rooms exactly as before). s47.look.SaroInside.Dev "Name=value,..." tries the table's values
 * without a rebuild (the names of FS47SaroInside::FTable).
 */
struct SIGNAL47_API FS47SaroInside
{
	struct FTable
	{
		// the tubes: their colour (linear) and how much of it replaces each room's own (0: as they were)
		float TubeR = .86f, TubeG = 1.f, TubeB = .80f, TubeMix = 1.f;
		// each room's tubes times this in the dark (by day it falls to 1 with the sky's daylight) (the control room's fittings lit almost nothing round them; a one-tube room is held by the exposure, so 1 there)
		float GainControl = 3.f, GainCorridor = 1.f, GainRecords = 1.f;
		// the tubes' barn doors in the control room, the corridor and Records (degrees, cm): narrower keeps the light under the fitting (0: as they were)
		float BarnAngle = 48.f, BarnLength = 22.f;
		// contact shadows on every interior tube (cm in the world; 0: as they were)
		float Contact = 18.f;
		// wear decals' opacity: the walls' feet, the floor's dust along them, the corners under the ceiling, scuffs by the doors (0: none)
		float WallFoot = 1.f, FloorDust = .35f, CeilCorner = .5f, Scuffs = .8f; // (round 5: FloorDust .75 stood as brown board strips along the corridor)
		// round 4: the corridor's east tube times this as well (a pool under each fitting instead of one even wash; 1: as the west one)
		float CorridorAlt = .3f;
		// round 4: the Records room's painted block (M_Rec_Block's Tint): 1986 institutional pale green-grey instead of the cyan; its grime (MacroStrength)
		float RecR = 2.4f, RecG = 1.55f, RecB = .92f, RecMacro = 1.4f;
		// round 4: the web export's floor dirt films in the control room and the annex hidden (1) and a traffic path drawn instead (its opacity; 0 none)
		float HideDirt = 1.f, Traffic = .35f; // (round 5: .55 laid a pale powder round the chairs by day)
		// the dust in the air (local fog in the control room, the corridor and the office) in the dark (round 4: none by day), its density (0: none) and albedo
		float Haze = .06f, HazeAlbedo = .8f;
	};
	static const FTable& Table(); // (parsed again only when s47.look.SaroInside.Dev changes; the string read once a frame)
	static bool On();
	static void SetForTest(bool bEnabled);
	static void Update(US47Main* M, double Dt);
	// The tubes' owners ask these where they write a tube (no second writer): AS47Web::UpdateFixtureLighting (control room, corridor,
	// Records), S47Office (the operations office) and S47SaroToilet (the restroom). TubeColor: the one 1986 tube colour (its own when off);
	// TubeGain: a FixtureLights tube's gain for its room, "control", "corridor" or "records", and its x (Unreal cm) (1 when off).
	static FLinearColor TubeColor(const FLinearColor& Own);
	static float TubeGain(const TCHAR* Room, double XUE);
	// (integration review 1 Dec, perf: a room's name read once, no string built per call) Pure: "control", "corridor", "records", else None.
	enum class ETubeRoom : uint8 { None, Control, Corridor, Records };
	static ETubeRoom TubeRoomOf(const TCHAR* Room);
	static float TubeGain(ETubeRoom Room, double XUE);
	// Integration review 1 Dec: the floor bounce under a room's tubes follows the room's gain (s47.look.SaroInsideBounceGain; 0: clamped
	// at the tube's own lumens as before), and the office fitting's lens glows the tube's colour (s47.look.SaroInsideLensTint; 0: warm as before)
	static bool BounceGainOn();
	static bool LensTintOn();
	// S47RecordsRoom lays this on its block walls: the tinted copy of M_Rec_Block while the look is on, else the material itself
	static class UMaterialInterface* RecordsBlock(class UMaterialInterface* Block);
};
