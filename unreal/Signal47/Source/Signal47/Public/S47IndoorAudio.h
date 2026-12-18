#pragma once
#include "CoreMinimal.h"
class US47Main;
class US47Audio;
class UWorld;
class AActor;

// INDOOR-QUIET-20261120 (Tom, 20 November: «sørg for at ingen ute-lyder (wind, animals etc) høres inne i noen bygninger i Caliche
// eller generelt inni bygninger»): one cheap answer to "how far inside a building is the listener", 0 out in the open .. 1 shut in,
// and the outdoor sounds turned down and low-passed by it.
//
// Where the answer comes from, the first that knows:
//   driving          0: the cab is not a building (it keeps its own "lab" treatment in FS47Ambience)
//   SARO's rooms     the space Main already finds ("room", the photo lab): 1
//   the east wing    FS47EastWingSound's enclosure (Shut, its doors as they stand): an open door lets in up to DoorLeakMax
//   Caliche's rooms  S47CalicheAccess::RoomAt (every room the town has, rebuilt ones too): 1 with the door shut, an open door lets
//                    in DoorLeak by how far the listener is from it
//   Story's rooms    US47World::Indoors (room 6, the diner, STATION 01's hut): 1
//   the old house    the Alderete house (V2) by its footprint (its shell has no collision a ray meets) and its outer doors: as a room
//   the farm         the barn and the machine shed (their plots, 0.8 m in): inside, their big doors standing open (9 %); the feed
//                    shed by its own door
//   anything else    a roof straight overhead and walls round about: one ray up (14 m), and twelve level rays (9 m, at the knee
//                    and at the eyes; a direction counts as walled when either is stopped). A canopy or a carport has a roof and
//                    hardly any walls, so it is outdoors; a room has walls nearly all round; an open door is the rays that get out.
// The answer is looked at ten times a second and followed with a time constant of 0.13 s (settled in about 0.4 s).
//
// What it turns down: FS47Ambience's whole outdoor path (wind, crickets, far-off life, coyotes, train, truck, birds, owls, dogs,
// cattle, wires, the mill, rain on the ground) and the wind in its shelter bus; US47Audio's outdoor bus (Dest "outdoor"): the
// soundscape's gust, the power line's hum, the farm's wind and yard noises and its cattle, the dust devils' and the big night's
// gusts, the cairn's wind, the stuck truck's sand and the radiator's hiss. Thunder stays, faint (ThunderOf). Under a building's
// roof the weather on it is heard as in SARO's rooms (FS47Ambience's shelter bus: rain and sand on the roof, a rattling pane).
// Scripted things meant to come through walls (knocks, visits, the generator, alien sounds, the radio, the phone) are not
// ambience and are left alone. s47.audio.IndoorQuiet 0 puts back the old behaviour.
namespace S47IndoorAudio
{
 // ---- the rules (pure) ----
 constexpr double DoorLeakMax=.12;   // what of the outdoor level an open door lets in, at most (Tom's order: 10-15 %)
 constexpr double RayLen=9.,RoofLen=14.;
 constexpr int32 Rays=12;
 double FromRays(bool bRoof,int32 Walled,int32 Of);       // the roof and the walls the rays met: 0..1
 double DoorLeak(double DistToDoor);                       // a room's open door: 0.03 .. DoorLeakMax of the outdoor level
 double EastWing(double Shut);                             // FS47EastWingSound's Shut (0 out .. 1 all shut) as an interior
 double GainOf(double Interior);                           // the outdoor level's multiplier: 1 out .. 0 in
 double CutOf(double Interior);                            // the low-pass over the outdoor sounds, Hz: 20 kHz out .. 380 Hz in
 double ThunderOf(double Interior);                        // thunder's multiplier: still heard, faint, indoors
 double ShelterWindOf(double Interior);                    // the storm's own wind on the building, heard indoors at about -30 dB
 bool Enabled();                                           // s47.audio.IndoorQuiet
 // PT159-INDOOR-HOLD-20261121 (the d159 playtest: at SARO's visitor entrance the rays read 8 then 7 of 12 walled every look, so the
 // interior flipped 0.59 / 0.00 ten times a second). A look is taken only once it has held: the last HoldLooks looks (0.3 s at ten
 // a second) all within HoldTol of each other; while they disagree the interior already taken stays. Recent: the raw looks, oldest
 // first (the first looks of all are taken as they come).
 constexpr int32 HoldLooks=3;
 constexpr double HoldTol=.15;
 double Settled(double Accepted,const TArray<double>& Recent);

 // ---- the world ----
 // Room (ROOMTONE-20261120): which room it is, for its own tone (S47RoomTone::ForRoom): a Caliche room's id, "diner", "gas_shop",
 // "motel_office", "alderete", the farm's "barn", "shedA", "shedB"; "saro", "eastwing" or Story's area; "" in the open or unknown.
 struct FProbe { double Interior=0; FString Why; bool bRoof=false; int32 Walled=0; FString Room; };
 // Where the listener's feet are (three-space metres, the area the player is in). Unsmoothed.
 FProbe Interior01(US47Main* M,const FVector& Feet);
 // The rays alone (the last of the list above), for a world and three-space feet.
 FProbe Traced(UWorld* World,const FVector& Feet,const AActor* Ignore=nullptr);
 // Every frame, after Main has its space: looks again when due, follows, and sets the outdoor sounds' level.
 void Step(US47Main* M,double Dt);
 double Current();        // the smoothed interior, 0..1 (0 while s47.audio.IndoorQuiet is 0)
 double OutdoorGain();    // GainOf(Current())
 const FProbe& LastProbe(); // the last look
 // OutdoorInterior (SOUND-SPACE-20261202, >= 0): the outdoor bus at this interior instead (the cab's body while driving)
 void Apply(US47Audio* A,double Interior,double Tau,double OutdoorInterior=-1.);
 // SOUND-SPACE-20261202 (s47.audio.RoomVerb): the room whose echo is heard where the player stands: SARO's "control", "corridor",
 // "toilet", "records", "office", "motel", the photo "lab", other SARO rooms "saro", the farm's "barn"; "" outdoors, driving, elsewhere
 FString VerbRoom(US47Main* M,const FProbe& Probe);
 void ForgetApplied();     // Apply sends the next level whatever it is (an offline render on another audio, ROOMTONE's walk)
 US47Audio* NewTestAudio(); // an audio with no speaker, unlocked, for a self test (ROOMTONE-20261120)

 bool SelfTest(TArray<FString>& Lines);
 // -S47Freeform -S47IndoorQuietTest: stands the player at known points (every Caliche room with its door shut and open, SARO's
 // rooms, the east wing's lab, the motel's office, the old house, the street in front of each, under the gas station's canopy),
 // waits for the level to settle, and logs "S47 IndoorQuiet <point> PASS/FAIL" with the interior and what each outdoor path is
 // at, then "S47 IndoorQuiet PASS/FAIL n/m" and quits. Called from Step.
 void LiveTest(US47Main* M,double Dt);
 // -S47IndoorQuietWavs=<dir> (-S47IndoorQuietWavsQuit): the same 12 s of the night at 23:00 from the street, the sheriff's office
 // shut and open, under the canopy and with the cvar off, offline, as WAVs with an A/B file and order.txt (Step does it once).
}
