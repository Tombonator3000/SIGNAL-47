#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
class US47Main;
class AS47Web;
class UStaticMeshComponent;

// TOWN-REMODEL-20261118 (Tom, 18 November: the Plaza cinema, 1420 AM, the Feed & Seed and the sheriff's substation rebuilt after the
// build specs of 12 November as real buildings of several rooms). One module for all four, driven by each building's contract
// (Config/TownRemodel/<id>.json, written by its modeller; the schema is ~/scratch-bm/town-remodel-20261118/CONTRACT_SCHEMA.md and
// Tools/townremodel/check_contract.py runs the same rules without the engine). Nothing of a building is typed in here but where it
// stands (the decided root, front and footprint) and which old things it takes the place of.
//
//   always   all four stand (REFACTOR-C-20261119, Tom 19 Nov: the old buildings, their TB2 parts and -S47TownRemodelOff are gone).
//            A building whose contract or meshes are missing, or whose contract fails the rules, does not stand and says so once;
//            its room is then S47CalicheAccess's plain one (-S47TownRemodelForce stands it up in spite of failed rules, for pictures).
//   stands   its parts at the root (the contract's frame B: world = root + (bx, bz, -by)), each door's leaves on their hinges.
//   walk     the contract's walls and furniture as the walk's colliders with the heights they hold at (FS47Rect::MinY/MaxY), the
//            rooms, platforms, door openings, flights and landings as floors over one another (AS47Props::AddFloor: the walker asks
//            them first, the one not more than a metre over its feet), a descent to the measured ground at every ground link.
//   old      S47CalicheAccess leaves its own shell, walls, furniture, steps and lamp out for a room this module has taken (as it does
//            for the mission church) and keeps the room's id, door key, lamp switch and place for events; the radio station's props
//            are retired. Old colliders and the truck's old box inside the lot are taken out.
//   doors    the main street door is the room's door in S47CalicheAccess (its state, its save, the door visits); every other door
//            is this module's, saved as townRemodelDoors.
namespace S47TownRemodel
{
 // The four: "cinema", "radio", "feed", "sheriff".
 const TArray<FString>& Ids();
 // One of the four (all are asked for).
 bool Wanted(const FString& Id);
 // Standing in this world (asked for, contract read and passed, every part loaded). By a building's id or its room's in
 // S47CalicheAccess ("Cinema", "Feed", "Sheriff", "Radio").
 bool On(const FString& Id);
 // Whether Init has run for this world (FS47TownUse waits for it: its boards hang where a standing building's contract has them).
 bool InitDone(const AS47Web* Web);
 // S47CalicheAccess::Init, first thing: reads the contracts, loads the parts, stands the buildings up. Safe to call for each new world.
 void Init(US47Main* Main);

 // ASYNC-TOWN-20261123 (startup: Init's synchronous loads of the four buildings' parts, the materials and textures they bring and the
 // shared M_TR_* parents took 7 s of the start, the cinema's 64 parts 4.8 s of it, under the start tape): S47Startup's PreLoadMap
 // arms it; when that map's world is initialised (after LoadMap's own FlushAsyncLoading, so it is not forced to finish there) every
 // asset Init loads by name is asked for with LoadPackageAsync, the building Init stands first at the highest priority, and kept.
 // Init, before it stands a building, waits only for what of it has not come in yet; what it builds and in which order is unchanged
 // (it still loads each by name, now finding it in memory), and it lets the preload go when the four stand. "S47: async town: N
 // packages preloaded in X s, Init waited Y s". s47.startup.AsyncTown 1 (default); 0 or -S47NoAsyncTown: exactly as before (nothing
 // asked for early, nothing waited for). Game thread only; never in the editor. EndPreload: module shutdown.
 void ArmPreload();
 void EndPreload();
 void Update(US47Main* Main);

 // What S47CalicheAccess needs of a room this module has taken. Footprint in the contract's frame (x east, y north of the root).
 struct FAccessRoom { FString Id, Use; FVector Root = FVector::ZeroVector; double X0 = 0, X1 = 0, Y0 = 0, Y1 = 0, Front = 1, DoorY = 0, Width = 1, Height = 2.2; bool bOpen = true; int32 DoorNode = -1; };
 bool AccessRoom(const FString& AccessId, FAccessRoom& Out);
 // The radio station has no room in the assembly: its room's id when the remodel stands ("Radio"), else empty.
 FString ExtraAccessRoom();
 // The main door's leaves: K of the full swing (1 open, 0 shut; a hand on it from the other side in between).
 void PoseMainDoor(const FString& AccessId, double K);
 // Whether the main street door is locked to the one who stands at it now (outside the house's hours, from outside, and it is not
 // the contract's closed_entry). False for a room that is not a rebuilt building's.
 bool MainDoorLocked(const FString& AccessId);
 // Where someone outside can look in (the contract's windows with a peek): three-space metres at floor height. Empty: none listed.
 TArray<FVector> PeekSpots(const FString& AccessId);
 // The floor under a point (three-space): the one not more than a metre over RefY, or the first there when RefY is NaN.
 bool FloorAt(double X, double Z, double RefY, double& OutY);

 // A named point of a standing building, three-space metres: a use spot's stand, an NPC spot, an anchor. OutFace: the point it
 // looks at (use spot, NPC spot) or the point one metre out along the anchor's normal.
 bool Point(const FString& Building, const FString& PointId, FVector& Out, FVector* OutFace = nullptr);

 // An anchor of a standing building (a sign, a board, a poster case): its middle and the way it faces, three-space.
 bool Anchor(const FString& Building, const FString& AnchorId, FVector& OutAt, FVector& OutNormal);

 // Whether a point on the ground storey of a standing building (three-space x, z) is in one of its walls, its furniture or a locked
 // door, grown by Pad; Which: what. The same rectangles the walk's colliders are made of.
 bool Held(double X, double Z, double Pad, FString* Which = nullptr);
 // The middle of a standing building's main street door, three-space x and z.
 bool MainDoorAt(const FString& Building, double& X, double& Z);
 // SCEN-FEEDSTORE-20261121: a door of a standing building by the contract's own id ("E2", "D4"): whether it stands open (the main street door is
 // S47CalicheAccess's: read here, never moved here), its middle (three-space, the floor's height) and putting another door open or shut (a door
 // with no leaf stays as it is; the walk box follows). False: no such building or door.
 bool DoorOpen(const FString& Building, const FString& DoorId, bool& bOpen);
 bool DoorMiddle(const FString& Building, const FString& DoorId, FVector& OutAt);
 // D164: a clear spot in a room, as near its middle as the furniture lets it be (the walk graph's own middle is dropped where a counter stands on it).
 bool RoomSpot(const FString& Building, const FString& RoomId, FVector& OutAt);
 bool SetDoor(const FString& Building, const FString& DoorId, bool bOpen);

 // S47TownDay: the day's paths inside a standing building. Ground storey only: nobody of the day is sent up a stair. A node at each side of each door, joined through the door and across
 // each room where a straight walk is clear; MainIn is the node just inside the main door.
 struct FDayNode { FString Id; double X = 0, Z = 0; };
 struct FDayEdge { FString A, B; };
 bool DayGraph(const FString& Building, TArray<FDayNode>& Nodes, TArray<FDayEdge>& Edges, FString& MainIn);
 // An NPC spot for the day: where, facing (the day's yaw: atan2(dx, dz)), seated, and the node it is walked to from.
 struct FDaySpot { double X = 0, Z = 0, Yaw = 0; bool bSit = false; FString Via; };
 bool DaySpot(const FString& Building, const FString& NpcSpot, FDaySpot& Out);

 // The other doors' state, in the save beside calicheAccessDoors.
 void Save(const S47J::FObj& State);
 void Restore(const S47J::FObj& State);

 // The picture tour's views of every standing building (S47TownRemodelViews): where the feet stand (three-space, Y the floor's
 // height), what is looked at, the hour. By day first, then at night (the clock only goes forward).
 struct FTourView { FString Name; FVector Feet = FVector::ZeroVector, Look = FVector::ZeroVector; double Hour = 12; };
 TArray<FTourView> TourViews();
 // CALICHE-GROUND-20261112 (s47.town.GroundFeedSheriff): the before/after views of a standing building's footing (the street, the front
 // and the back corner, on the land, 11:00; "<id>-ground-street" etc.), and what the land is there now: under the floor at each corner
 // of the footprint and 1 m out from each exterior door (or its platform). bOk: no corner more than the skirt's 2 m over the land, no
 // corner or door under it. Empty / a "does not stand" line for a building not standing.
 TArray<FTourView> GroundViews(const FString& Building);
 FString GroundReport(const FString& Building, bool& bOk);

 // In the world, after the town is built (-S47TownRemodelTest, S47TownRemodelViews.cpp): every building asked for stands; the walker
 // put down in each room, on each landing and along each flight is on the floor the contract says and in no wall; each door opens
 // and shuts with its walk box; each use spot and standing NPC spot can be stood on. The player is moved about: a test run only.
 bool WorldTest(US47Main* Main, TArray<FString>& Lines);
 // -S47AccessAudit: include both leaves and retain a scripted partial swing.
 bool AuditMainLeaves(const FString& Id, TArray<UStaticMeshComponent*>& Leaves, double& Swing);
 // The picture tour's numbers (look lift, 18 Nov): of every standing building, the lights lit now, how many of them cast shadows,
 // and the glows driven; per building as "id lit/shadowed/glows".
 struct FLightCount { FString Id; int32 Lit = 0, Shadowed = 0, Glows = 0; };
 TArray<FLightCount> LightCounts();

 // TOWN-LOOK2-20261119, the horror hooks (LUMEN.md 7) for the game's own events: a light group of a standing building ("open",
 // "night", "sign", "show", "onair", "always", "room:<id>", or "*" for all) to a level 0..1 over FadeSeconds (1 restores it); a spell
 // of a flicker curve ("tube", "dying", "neon") on a group for Seconds; every group but "always" (exit signs, pilot lamps) out for
 // Seconds. Lights and their glows go together. The street's lamp wave (S47Town::LampWave, the event script's light beat "town")
 // already puts each standing building out as it passes its front. False: no such building standing.
 bool SetGroupLevel(const FString& Building, const FString& Group, double Level, double FadeSeconds = 0);
 bool SetGroupFlicker(const FString& Building, const FString& Group, const FString& Curve, double Seconds);
 bool Blackout(const FString& Building, double Seconds);
 // SCEN-SHADOWMAN-20261121: the projector runs by itself in a house that is shut (its "show" group lit, the screen white, the beam in the
 // hall: the contract's own hall_beam and projector_beam), until it is put out again. The film, if any, is the house's; with none the
 // screen is a blank white frame that SetGroupFlicker("show", ...) makes flicker. False: no such building standing.
 bool CameraView(const FString& Building,const FString& Id,FVector& Eye,FVector& Target);
 void SetRadioArchiveReading(bool bReading);
 bool SetShowForced(const FString& Building, bool bOn);
 bool ShowForced(const FString& Building);

 // LOOK-VOLUMES-20261123 (Tom 23 Nov: «ja»): each rebuilt building's exposure boxes (Config/TownRemodel/_look.json "exposure", EV per
 // room) drawn at last, one switch per place: s47.look.PPCinema, s47.look.PPFeed, s47.look.PPSheriff. 1 (the default): the box is
 // given a query-only body that answers no channel (UE 5.8 draws a bounded volume only through one, S47StationLook.h), and its EV is
 // drawn as a trim after the tone pass on M_StationLook with the star sky kept (SkyKeep), not as an exposure bias, which would move
 // the stars seen through the windows. 0: as before (no body: never drawn). What each box is now, for F10 and the tests (made only
 // when asked: no frame calls it). LookVolumeCvar: the switch's name for a building ("" for one without: the radio station).
 struct FLookVolume { FString Building, Room, Cvar; double Ev = 0, Gain = 1, Gamma = 1, SkyKeep = 0; bool bWanted = false, bAlive = false, bBody = false, bEyeIn = false, bBias = false; float Distance = -1; FVector Centre = FVector::ZeroVector; };
 TArray<FLookVolume> LookVolumes(const FVector& EyeUE);
 const TCHAR* LookVolumeCvar(const FString& Building);

 // Pure: each contract that is there read and run through the rules (no world needed); in a world, what stands against what was
 // asked. A missing contract is no failure (the building is not made yet).
 bool SelfTest(TArray<FString>& Lines);
}

// -S47TownRemodelViews -S47TownRemodelViewsDir=<dir>: the picture tour of every standing building (from the street by day and at
// night, the yard, each room, the contract's own views). Called from AS47Web's start beside the other tours.
void S47BeginTownRemodelViews(AS47Web* W);
// -S47TownRemodelTest: S47TownRemodel::WorldTest once the game is in play; prints "S47: town remodel test PASS (N checks)" or each
// failure, and ends the game (exit 1 on a failure). Run with -S47Freeform -S47Relaunched -S47TownRemodel=<ids> on an isolated -UserDir.
void S47BeginTownRemodelTest(AS47Web* W);
