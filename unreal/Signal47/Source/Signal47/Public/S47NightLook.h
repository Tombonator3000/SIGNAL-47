#pragma once

#include "CoreMinimal.h"

class AS47Web;

// LIGHT-EYE-20261203 (light/shadow audit 2 Dec; the owner: light and shadow must carry the horror). Rendering only, no game rule.
// One post-process volume of its own (unbound, priority .25: over the game's global volume, under Photo86, Look86, the gas station's
// and the town's room volumes, which win wherever they are), drawing M_StationLook after the tone pass with SkyKeep 1000, so the sky
// dome (the stars, the moon) passes through exactly as it came in. The global volume, its exposure and its tone pass are not touched.
//  - s47.look.EyeAdapt (item 2): the eyes' adaptation (S47EyeAdapt.h) as a gain on the scene: out of a lit room into the dark the
//    scene starts about 1.5 EV darker and comes back over about 6 s; into a lit room out of the dark it is dazzled toward white
//    (through the gain alone) for about a second. Night only; indoors the room counts as lit when its lamps are.
//  - s47.look.DarkGrain (item 8): at night only, a fine film grain (none on pure black) and a light vignette, so the dark "boils" a
//    little. No bloom by default: the engine's bloom comes before SkyKeep and haloes the moon and the stars (s47.look.DarkGrain.Bloom).
//  Where another look on M_StationLook is drawn at the eye (the gas station, a town room's trim, Look86) or the day grade (Photo86),
//  the night's material steps aside by that look's weight: nothing stacks on the signed-off looks.
//  - s47.look.HorrorPockets (item 6): S47Atmos::StepHorrorPocket, driven from here (the room the player is in decides).
// Each 0: exactly as before (nothing spawned, or the volume disabled with its entries removed). All three default 1.
namespace S47NightLook
{
	/** N-85: the eyes' scar now, 0 to 1 (s47.body.LightEyes). */
	SIGNAL47_API double ScarNow();

	/** The night's share, 0 by day to 1 in full dark, from the lighting's daylight (as the haze and the pockets: .45 to .05). */
	SIGNAL47_API double NightOf(double Daylight);

	/** What the volume draws: the scene's gain after the tone pass (1 none), M_StationLook's grain and vignette, the engine's bloom. */
	struct FLook
	{
		double Gain = 1, Grain = 0, Vignette = 0, Bloom = 0;
		bool IsNeutral() const { return Gain == 1 && Grain == 0 && Vignette == 0 && Bloom == 0; }
	};
	/** The look (pure): Ev the eyes' offset now (S47EyeAdapt, 0 with the switch off), GlareEv its most toward white; bGrain the switch,
	 *  Night the night's share and the grain, vignette and bloom at full night. */
	SIGNAL47_API FLook LookFor(double Ev, double GlareEv, bool bGrain, double Night, double Grain, double Vignette, double Bloom);

	/** A room's light as the eyes take it: 0 dark to 1 lit, from the summed illuminance of the lamps near the eye (lux, estimated). */
	SIGNAL47_API double RoomLitFrom(double Lux);

	/** The places where the air may hold the flashlight's beam (item 6): the barn, the church, the cinema, the old house, the farm's
	 *  sheds (S47IndoorAudio's probe room) and SARO's records room and the east wing (VerbRoom / probe). Never outside, never the
	 *  gas station, the diner or the motel. */
	SIGNAL47_API bool HorrorRoom(const FString& ProbeRoom, const FString& VerbRoom);

	/** s47.night.FloorDip (Tom 2 Dec 22:30; audit item 9): the night floor's dip toward FS47Sky::FloorDipTo while something real is near.
	 *  The danger wanted (pure): FS47Omen::LevelReal (0 to 1, already by how near) through a soft knee; 0 with the switch off, outside
	 *  Freeform or by day (Night 0). */
	SIGNAL47_API double DipWanted(bool bOn, bool bFreeform, double Night, double LevelReal);
	/** One step (pure): K follows Want at an even pace, in over InSecs (about 4 s) and back over OutSecs (about 10 s); the eased
	 *  result (0 to 1) is what the floor takes. A bad or jumping Dt (over half a second) leaves it where it is. This is light, not
	 *  exposure: the eyes (EyeAdapt) never adapt it away, and the one exposure path stays this module's gain after the tone pass. */
	SIGNAL47_API double DipStep(double& K, double Want, double Dt, double InSecs, double OutSecs);
	SIGNAL47_API double DipNow();

	/** FLOORDIP-LIES-20261203 s47.night.FloorDipLies (Tom 3 Dec 08:45: «FloorDip lies»): the dark also dips now and then with nothing
	 *  there, so dark never surely means an enemy. A false dip is a window of the night drawn from the game's seed and the night (the
	 *  same night plays the same): none in week one, one a night in week two, two in week three, two or three in week four and after;
	 *  only from 22:00 (FS47Happenings::NightHour 22.25 to 28.75), each 8 to 25 s, at a depth a real one has at a middling distance
	 *  (Level goes through DipWanted as LevelReal does) and with DipStep's ease: by the dark alone it cannot be told from a real one.
	 *  Never during a real dip (nor its way back), a cryptid's quiet (S47Cryptid::Hush), INVASION, on night 29 in the cinema refuge, nor
	 *  under SARO's roofs (out in the open or away from SARO only). The Omen, the breath and the sound never hear of it: it only adds
	 *  to the want S47NightLook::Step gives FS47Sky::FloorDipNow, which only the moonlight's floor reads. 0: exactly as before.
	 *  A window is not moved: one that falls while blocked (a real dip at its start, a quiet, a panel open or the game paused,
	 *  FS47FreeformSession::Held) is skipped or shortened (a real dip at a window's start can take the whole window), so the count a night is the most, not a promise. */
	struct FFalseDip { double FromHour = 0, Secs = 0, Level = 0; };
	SIGNAL47_API int32 FalseDipCount(int32 Seed, int32 Night);
	SIGNAL47_API void FalseDips(int32 Seed, int32 Night, TArray<FFalseDip>& Out);
	/** The false dip's want now (pure): 0 with the switch off, outside Freeform, by day, before 22:00, out of a window, or bBlocked. */
	SIGNAL47_API double FalseDipWanted(bool bLies, bool bFreeform, double Night, int32 Seed, int32 NightNo, double NightHour, bool bBlocked);
	/** The same from a night's windows already drawn (FalseDips), so Step draws them once a night. */
	SIGNAL47_API double FalseDipWantedIn(bool bLies, bool bFreeform, double Night, const TArray<FFalseDip>& Dips, double NightHour, bool bBlocked);
	/** What holds a false dip off (pure): a real dip or its way back, a cryptid's quiet (S47Cryptid::Hush), INVASION, under SARO's
	 *  roofs, night 29 in the cinema refuge. */
	SIGNAL47_API bool FalseDipBlocked(bool bRealDip, bool bHush, bool bInvasion, bool bUnderSaro, bool bCinema29);

	/** Every frame from the sky lighting (S47Atmos::StepHeatHaze, AS47Web::SetSkyLighting). */
	SIGNAL47_API void Step(AS47Web* W, double Daylight);

	/** Now (F10, logs, tests): the eyes' EV offset, the look drawn, the room's light. */
	SIGNAL47_API double EvNow();
	SIGNAL47_API FLook LookNow();
	SIGNAL47_API double RoomLitNow();

	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
