#pragma once
#include "CoreMinimal.h"

class US47Main;
namespace S47TownSites { struct FSite; }

// CHURCH-CEMETERY-20261113, V2 (s47.place.CemeteryV2; 0: the plain boxes as before). Freeform only. San Isidro's cemetery behind the
// church in Caliche (S47TownSites' "cemetery" row, the Cosmos stones of Config/Props/church_cosmos.json) gets its own fence, gate and
// lamp, built from code-made parts as the trailer park's lived-in props are (S47TownSites FPart: boxes and cylinders seated on the land):
//
//   the front    a low adobe wall on the church side (tapia: 0.95 m of mud plaster on 0.40 m of adobe, a stucco cap, the foot
//                eroded dark, bricks showing where the plaster fell), broken by two adobe pillars 0.6 m square with a cap and a
//                cement pot each, an iron arch between them with a sheet-iron sign, SAN ISIDRO (DESCANSEN EN PAZ on its inside).
//   the gate     wrought iron, two leaves of 1.05 m between the pillars: square pickets under an arched top with spear points, a
//                zig-zag band, flat bottom rails gone to rust, rust creeping up the pickets' feet and the hinges. A drop latch on
//                the south leaf falls into a keeper on the north one; a cane bolt and a loose chain with no lock on it. E: "Open the
//                gate" / "Close the gate": the latch lifts, the leaves swing in (93 and 91 degrees, the south a beat behind),
//                knock on their stop and bounce; shut, they clang and the latch drops. It is one of the town's doors: an FS47Rect
//                walk lock while shut (cemetery:gate:shut) and one along each open leaf, "Step clear of the gateway" as the town's
//                doors say it, the town's door sounds, an autosave, saved with Caliche's doors (S47CalicheAccess, "cemeteryGate";
//                shut in a new game and in an older save), and S47CalicheAccess::MoveNearestDoor's "nearest shut door comes open"
//                (being taken in town) may swing it open by itself, slowly (s47.place.CemeteryGateByItself).
//   the fence    the other three sides: juniper posts every 3 m at most, 1.1 m tall, three strands of wire and a twisted stay
//                in each bay (the middle strand holds the walker), heavier posts at the corners.
//   the lamp     a dusk-to-dawn mercury yard light by the gate, as the co-op hung them: a creosoted wood pole north of the gate,
//                the street lamps' wood arm and cobra head (S47StreetLamps' meshes and lens glow; boxes without them) over the
//                arch. It trips with the farm's yard lamp (S47FarmLights::YardOn), strikes blue and dim and warms to blue-green
//                white over four game minutes, drops out and restrikes when something comes near (FS47Omen, the lamp's channel)
//                or the town's power goes (S47CalicheAccess::TownLampLevel), stays dark the night something big came to the
//                cemetery (S47Visitors::Big), and now and then sags for a moment. It hums (US47Audio::Hum, the equipment hum
//                at 120 Hz, the ballast), louder while it strikes or sags, outdoors within about 40 m.
//   the detail   plastic flowers in coffee cans and jars by five stones (sun-bleached, the only bright colour there), a faded
//                Memorial Day flag on a dowel by a veteran's upright stone, the gravel path lined with fieldstones and stepping
//                stones through the gate. E on the flowers, the flag and the lamp says what they are.
//
// The rule of routes (AGENTS.md; spillbare-bygg): in at the gate from the church's back door (2 m) or round the church; out again at
// the gate, or over the low fence at three places, each a step over for the walker: the east side where cattle pushed the wire
// down to knee height (to the open land), the north side where a panel was cut away (the footpath the waitress's story speaks of,
// S47Townsfolk), and the south side by the waitress's yard, where a rotted post broke and flat stones on both sides make a stile.
// With the gate shut the three low places still let one out; with all three blocked the gate does. Sight breaks: crouched
// outside the adobe wall (0.95 m) between the church and the graves, behind the lying slab in the north-east, behind the two
// upright stones in the south-east; the lamp's pool reaches the gate and the first rows, the east half of the plot is dark.
//
// No new sound files: the gate uses doorCreak0/1, doorClose, door_latch, doorMetal and metalTap; the lamp the equipment hum.
// Wanted, if one is ever made: a wrought-iron gate's long dry squeal (two takes), a drop latch's clack, a mercury ballast's buzz.
//
// SHOT LIST for Claude (F10, group "Cemetery (M4)"; -S47DevSweep=<dir> "-S47DevSweepGroup=Cemetery (M4)" takes a picture of each):
//   cem-gate-day       15:30, north-west of the gate by the church's back: the adobe wall, the pillars, the arch and its sign,
//                      the shut gate, the pole and the cobra head (is the gate seated level, the rust readable, the sign straight?)
//   cem-gate-open      15:30, at the gate from the church's side: E's swing as the player sees it (picture 3 s after: both
//                      leaves open against the inside, the path between them clear)
//   cem-lamp-night     23:00, the same corner after dark: the blue-green pool on the gate and the path, the lens and its halo
//                      (does it read as a cold light against the warm town? the star sky as it always is)
//   cem-inside-night   23:00, inside on the path looking back at the gate: the pickets' shadows across the path, the lamp past it
//   cem-flowers-day    16:00, inside: the flowers by the stones and the faded flag (do they read from 3 m? bright, not toy-like?)
//   cem-east-day       16:00, outside the east side: the wire pushed down, the path's end (does the low place read as a way out?)
//   cem-south-day      16:00, outside the south side: the broken post and the stile stones
//   Cemetery walk      (no picture) the walker against the shut gate, through it open, over the east low place and held by
//                      the wire: PASS or FAIL in the log (LogS47TownDev) and on the screen.
namespace S47CemeteryV2
{
	// s47.place.CemeteryV2, read once (with the town sites' table, so the parts and the gate always agree).
	bool On();

	// ---------- the measures, the cemetery site's own metres (x east, z south from its spot, road x 49, z 2095.5) ----------
	// The gate: hinges just inside the pillars' inner faces (the pillars x -11.3 to -10.7, z 1.1 to 1.7 each side), two leaves.
	inline constexpr double HingeX = -10.75, HingeZ = 1.06, LeafLen = 1.05, OpenNorth = 93, OpenSouth = 91, Swing = 1.3, Clear = .05;
	// The lamp's pole (north of the gate, outside the wall) and the height its arm is fixed at.
	inline constexpr double PoleX = -11.85, PoleZ = -2.75, PoleH = 6.0, MountUp = 5.2;
	// The fence's three low places (step-over points) and the gate's middle, for the routes' test.
	inline constexpr double EastLowZ0 = -1.1, EastLowZ1 = 1.1, NorthGapX0 = 3.0, NorthGapX1 = 4.8, SouthLowX0 = 6.4, SouthLowX1 = 8.4;

	// The parts of the wall, the pillars and the arch, the wire fence, the lamp's pole and the lived detail, added to the cemetery's
	// site (S47TownSites::Shape, with V2 on; the plot's yard, the paths and the stones' file are the site's as before).
	void Shape(S47TownSites::FSite& S);

	// ---------- the pure rules (self-tested) ----------
	// One bar of a leaf, in the leaf's own metres: u along it from the hinge, v across it (+v the leaf's outer face, toward the church,
	// when shut), w up from its foot; its size along u, v, w; tipped Pitch degrees about v (+: its +u end up), turned Yaw about w.
	// Latch: a bar of the drop latch (it turns on its own pin, at LatchU, LatchW); Use: none on the gate's interactable is left out.
	struct FBar { double U = 0, V = 0, W = 0, SU = .02, SV = .02, SW = .1, Pitch = 0, Yaw = 0; uint32 Colour = 0; bool bRound = false, bLatch = false, bSmall = false; };
	inline constexpr double LatchU = LeafLen - .07, LatchW = .97, LatchLift = 40;
	TArray<FBar> LeafBars(int32 Leaf);   // 0 north (keeper, chain, cane bolt), 1 south (the drop latch)
	// The top rail's height over the leaf's foot at U (higher toward the meeting stiles: the two leaves make one arch).
	double TopAt(double U);
	// The degrees a leaf stands open at K (0 shut, 1 open): eased, the south leaf a beat behind the north.
	double LeafAngle(int32 Leaf, double K);
	// The rebound off the stop, degrees taken off (opening) or added (shutting), Since seconds after it got there.
	double Bounce(double Since, bool bOpened);
	// The walk's rectangles, site-local (x, z): the gateway while shut (pillar to pillar), each leaf's while open.
	FBox2D ShutRect();
	FBox2D OpenRect(int32 Leaf);
	// The lamp: how much of it is lit at Cold (0 just struck, 1 warm), and a sag's shape over its Sag seconds (1 outside it).
	double Strike(double Cold);
	double Sag(double Since);
	inline constexpr double SagSecs = .9, WarmSeconds = 240, RestrikeSeconds = 90;   // (the last two: game clock seconds, as the farm's yard lamp)
	// How loud the hum is set (before the panner's fall-off): Metres from the head, Lit 0 to 1, bStrain while it strikes or sags.
	double HumLevel(double Metres, double Lit, bool bStrain, double Gain);

	// ---------- in the world (FS47TownSites drives it) ----------
	// The site is built (FS47TownSites::Begin): the leaves, the lamp's head and light, the uses. Uses: each FPart use's first node.
	void Begin(US47Main* M, const TMap<FString, int32>& Uses);
	// The site seated (FS47TownSites::Seat): the leaves on a level line over the ground at their hinges and their open tips, the
	// lamp's head on the pole. GroundAt(road x, road z): the world height the site's parts stand on there.
	void Seat(TFunctionRef<double(double, double)> GroundAt);
	// Every frame: the swing, the walk, the lamp and its hum (the lamp four times a second, its light every frame while it moves).
	void Step(US47Main* M, double Dt);
	void Stop(US47Main* M);
	bool Built();
	bool GateOpen();
	/** bQuiet: put there at once, no sound (a load). Before the gate is built, kept for it. */
	void SetGateOpen(bool bOpen, bool bQuiet);
	/** For S47CalicheAccess::MoveNearestDoor: the gate stands shut (and may move by itself): its middle at a metre up, three-space. */
	bool GateShut(FVector& OutThree);
	/** Something at the gate with nobody there: the latch lifts and the leaves swing in, slowly. */
	void OpenByItself();
	/** F10: the lamp's state in a line. */
	FString DevState();
	bool SelfTest(TArray<FString>& Lines);
}
