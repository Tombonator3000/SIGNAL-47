#pragma once
#include "CoreMinimal.h"

class AS47Web;

// YARD-READABLE-20261121 (playtest N1 on 0.9.159): at night the raised truck pad behind SARO's east door (ServiceYard.ts: the slab
// x 6.6..13.0, z 3.4..12.4, its top 0.6 m over the ground, a pipe railing down both long sides) read as flat ground. The player was
// held three times: in the generator's pocket under the pad's west side, in the pad's north-east corner (x 11..13, z 2.7..3.4, no
// railing and no way down), and on the pad behind its east railing. Here: three short concrete flights down off the pad (north-east
// corner, east side, west side into the pocket) with real openings in the railings, a painted safety-yellow edge along the pad's
// sides and every stair nosing, a lit cap on one railing post at each opening and one small step light per flight. Small warm
// lights, no shadows and no volumetric scattering: the night sky is not lifted.
// s47.saro.YardReadable 0 puts it back as it was: the flights, zones, paint and lights go and the railings close again.
namespace S47SaroYard
{
 /** s47.saro.YardReadable (default 1). Read at build for the railing cut; everything else follows it live. */
 bool Enabled();
 /** The flights, paint and lights, and their walk zones (after the export's walks are loaded). */
 void Build(AS47Web* W);
 /** The pad's two railing lines in the yard's steel batch (g234, Three metres) and the triangles in each (measured on the export). */
 TArray<FBox> RailCutBoxes();
 constexpr int32 RailCutTriangles = 192;
 /** S47ExteriorFixtures cut RailCutBoxes out of g234 with its own trim: rebuild those two lines natively with their openings. */
 void RailsCut(AS47Web* W);
 /** PT160-DARK-20261121 (playtest d160: the step lights went dark with SARO's power in a cut, the stairs lost): pure; the lights'
  *  level from the night (0..1), SARO's power (0..1) and the battery's floor (s47.saro.YardBattery, default .35): never under the
  *  battery's floor at night, as emergency lighting. */
 float LightLevel(float Night, float SaroPower, float Battery);
 /** Per frame: the cvar, the area, the night and SARO's power. */
 void Update(AS47Web* W);
 /** The flights' and the ground strip's floor, for US47Night::SaroFloorAt (false where this has nothing to say, or it is off). */
 bool FloorAt(const AS47Web* W, double X, double Z, double& OutY);
 /** Geometry only: every trap spot reaches the open yard over steps no higher than a stride's, through openings wider than a body. */
 bool SelfTest(TArray<FString>& Lines);
}
