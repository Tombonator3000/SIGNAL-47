#pragma once
#include "CoreMinimal.h"
#include "S47AlienAI.h"

// ALIEN-PATH-20261124: ONE module for how a figure finds its way, for INVASION and for Freeform's figures alike (Tom 24 Nov: «Will the
// improved alien pathfinding be incorporated into the ordinary alien AI?»). INVASION: s47.invasion.Pathing. Freeform (the brain's
// watchers and night-5 encounters in FS47DevWaves, the Roswell bodies' routes in FS47RoswellWorld): s47.alien.SharedPathing; there
// only the way from A to B changes: goals, timing, speeds, reveal rules and danger tiers are the owners', untouched, and nothing
// here takes a body out or puts one in. The grid of the place they are in is kept by FS47AlienPathWorld (S47AlienPathWorld.h).
//
// INVASION-PATH-20261124 (Tom 24 Nov, playing 0.9.203: «Did you check the pathfinding of the aliens? It seems they get stuck now and
// then inside the building. Can the AI get better?»). The way INVASION's figures find through the arena, apart from any body or world.
//
// Until now (s47.invasion.Pathing 0 keeps it): eight room boxes and the doors between them (S47AlienAI::Route), a straight line with
// one probe ahead in the player's room, and through whatever holds it after 1.2 s. The boxes do not cover the thresholds (the control
// room ends at z 4.22, the corridor begins at 5.05), the office and the toilet are no rooms at all, and nothing but the probe keeps a
// body out of a wall.
//
// Now: one grid of the ground round the buildings, read off what the player's own walk reads (every walk zone, a door's too, open or
// shut; the open land; the walk's colliders), so it has the connectivity the building really has, thresholds, furniture and rooms
// built in code alike. A cell is Free (the walk can stand there), Soft (ground the walk refuses out of doors: a fence line, a bank;
// crossed at a cost, as they always came over the fence) or Hard (a collider, or unwalkable ground within HullM of a room under a
// roof: a wall). A body may stand where the nearest Hard cell is AgentM off or more. Over that: the shortest way (A*, pulled
// straight), a step that slides along walls and never enters one, room kept between bodies, a wait at a narrow place another is
// passing, and a rule for one that is held (StepStuck).
//
// Fair: nothing here lets a figure do what it could not (they walked through shut doors and walls before; now only through doors).
namespace S47AlienPath
{
 SIGNAL47_API bool On();       // s47.invasion.Pathing (1; 0: as it was)
 SIGNAL47_API bool SharedOn(); // s47.alien.SharedPathing (1; 0: Freeform's figures move as they did)
 SIGNAL47_API bool DebugOn();  // s47.invasion.PathDebug (0; 1: each one's state every 2 s in the log, its way drawn)
 SIGNAL47_API bool TilesOn();  // s47.alien.PathTiles (1; 0: every change of a collider works the whole grid out again, as before)
 // REVIEW4-20261125: s47.alien.PathSettleSafe (1; 0 as before): while the connected parts are being worked out again after a change by
 // tiles (Settle), Path does not refuse on the old parts and Same says yes for two open places (DevWaves puts nobody back on stale
 // parts); a fill under way goes on through a change that cannot have touched what it has read, and a short rest is finished at once
 SIGNAL47_API bool SettleSafeOn();
 // REVIEW4-20261125: s47.alien.PathFirmParts (1; 0 as before): a firm Path (bFirm) is refused at once when its ends are in different
 // firm parts (the parts over ground the walk may stand on), or its goal is on Soft ground, instead of looking at MaxExpandFirm cells
 SIGNAL47_API bool FirmPartsOn();
 // REVIEW4-20261125: s47.alien.PathRoomAnchor (1; 0 as before): outside SARO the rooms are taken round the nearest room under a roof to
 // the player (whole: a room any part of which is in reach, and every room of its building), not round where the player stood; with
 // none in reach, looked for again once the player has gone ReanchorM on
 SIGNAL47_API bool RoomAnchorOn();
 // PATH-TEST2-20261125: s47.alien.PathOpenLeaves (1; 0 as before): the leaf of a door that stands open is no wall in the grid, as a
 // named leaf already was not (the toilet's, the office's: "not a door's lock or leaf: the door's own zone says whether it is a way
 // through"). The web doors' open leaves have no id and so were read as colliders: SARO's corridor door, open, stands .82 m into the
 // corridor, and with the service cabinet (PT-HALL, x -1.70..-1.02) 0.40 m off its end the corridor east of it (the passing bay, the
 // Operations office, the restroom) was cut off from every way in. KEY-DRESSER-20261125 (s47.saro.KeyInDresser 1): the cabinet and its
 // foot collider (office:serviceCabinetFoot) are no longer built, so the grid has the corridor's full width there.
 SIGNAL47_API bool OpenLeavesOn();
 // ROSWELL-HITS-20261125: s47.alien.PathStepEdges (1 at SARO, 2 everywhere; 0 as before): where the walk's own floor height (In.Ground)
 // steps by more than In.EdgeM between two cells side by side (a raised walk's kerb, a stair's side, a plinth), the ground within
 // EdgeBandM of the step is Soft (crossed at a cost; a firm way, the Roswell bodies', goes round it), but not in a door's zone
 SIGNAL47_API int32 StepEdgesMode();
 // ROSWELL-HITS-20261125: s47.alien.PathSaroProps (1; 0 as before): SARO's solid things the walk has no rect for are solids of the grid
 // (FS47AlienPathWorld: the array steps' handrails, the south fence's end posts, the staff lot's wheel stops, a table, a post base)
 SIGNAL47_API bool SaroPropsOn();
 SIGNAL47_API bool TestFlag(); // -S47InvasionPathTest: the developer's run (FS47DevWaves: bodies sent from every way in to four rooms)
 SIGNAL47_API bool TestRoswellStrict(); // D211: -S47InvasionPathTestRoswell makes the Roswell routes a pass condition (the shared way is refused by the sweep at SARO, a known open finding)

 inline constexpr double CellM=.1, AgentM=.25, HullM=.8, MarginM=10., NarrowM=.55, SoftTimes=3., GapM=.05, EdgeBandM=.2;
 inline constexpr double StuckSeconds=2., StuckMoveM=.3, StuckFreeM=2.;
 inline constexpr int32 StuckReplans=3, MaxCells=700000, MaxExpand=MaxCells, MaxExpandFirm=120000;

 enum class ECell : uint8 { Free, Soft, Hard };
 using FBoxId=S47AlienAI::FRoom; // a box in the ground plane (three metres, x and z) and its name

 // What the grid is read off. Walk: every rect the walk may stand in (a door's zone whether open or shut). Solid: what stands in the
 // way. Hull: the walk rects under a roof (unwalkable ground within HullM of one is wall). Rooms: the named rooms (for the log and
 // the audit; may overlap Hull). Doors: the rects that are a way through (for the audit). Land: the walk's own answer for ground in
 // no rect (unset: none).
 struct FInput
 {
  TArray<FBoxId> Walk, Solid, Hull, Rooms, Doors;
  // PATH-TEST2-20261125: the zones of doors that are shut (no walk: no cell of them is Free by them). For the audit only: a room
  // reached only through one is behind a shut door (said, not a finding), as the door rules have it while it is shut.
  TArray<FBoxId> Shut;
  TFunction<bool(double X,double Z)> Land;
  // ROSWELL-HITS-20261125 (StepEdgesMode): the walk's own floor height (NaN: none known), read once a cell where a body may stand,
  // and the step between two cells over which the ground round it is Soft (0: none, as before)
  TFunction<double(double X,double Z)> Ground;
  double EdgeM=0;
 };
 // A place a held body goes round for a while.
 struct FAvoid { FVector2D At=FVector2D::ZeroVector; double Radius=1.5; };

 class SIGNAL47_API FGrid
 {
 public:
  // The bounds (the hull and the rooms, MarginM round them; a smaller margin if that is more than MaxCells) and the empty cells.
  void Begin(const FInput& In);
  // Only for AuditRoutes on a settled grid. No world callbacks or shared scratch space.
  FGrid RouteSnapshot() const;
  // Reads the land of up to Cells cells more (In.Land: the slow part, asked once a cell); true once all is read and the walls, the
  // room for a body and the connected parts are worked out.
  bool Build(int32 Cells);
  // The rects have changed (a door opened or shut, something moved): the same land, the rest worked out again at once when the
  // bounds are the same; else from the beginning (Build again). REVIEW3-20261125: with the same bounds and the land still being read,
  // only the rects are taken (the reading goes on where it was). True when it began again (Begin).
  //
  // PATH-TILES-20261125 (the Recast/Detour TileCache idea): the grid is cut in tiles of TileN x TileN cells, each with a signature
  // of the colliders that reach into it. When only colliders changed (the walk rects and the rooms under a roof the same; a cow of
  // S47Herd walking about at SARO), only the tiles whose signature changed are read again, the room for a body worked out on a
  // window round them (DistR cells more each way, so it is the very value the whole grid would give), and the connected parts
  // worked out again a slice a frame (Settle) while the grid stays in use. Tiles: -1 s47.alien.PathTiles, 0 as before, 1 by tiles.
  bool Refresh(const FInput& In,int32 Tiles=-1);
  // The connected parts after a change by tiles, up to Cells cells a call; true when they are worked out (nothing waiting).
  bool Settle(int32 Cells);
  bool Settling() const { return FillI>=0; }
  // REVIEW4-20261125: the parts (not the firm parts) still the old ones; about how many cells of work are left; how many times the
  // fill began again since it last finished
  bool PartsStale() const { return FillI>=0&&FillPhase==0; }
  int32 SettleLeft() const { return FillI<0?0:(W*H-FillI)+FillStack.Num()+(FillPhase==0?W*H:0); }
  int32 SettleRestarts() const { return FillRestarts; }
  int32 LastExpanded() const { return Expands; } // cells the last Path looked at (for the self test)
  bool FirmSame(const FVector2D& A,const FVector2D& B) const; // one could walk from A to B over firm ground only (the parts say so)
  int32 LastTiles() const { return TilesRead; } // tiles read again by the last Refresh (-1: the whole grid)
  int32 TileCount() const { return TW*TH; }
  // The same cells, room for a body and connected parts as O (for the self test).
  bool SameAs(const FGrid& O) const;
  static constexpr int32 TileN=32;
  static constexpr int32 SettleFinishWork=60000,SettleMaxRestarts=4; // REVIEW4-20261125 (FS47AlienPathWorld::Use)
  bool Ready() const { return bReady; }
  bool In(const FVector2D& P) const { return bReady&&P.X>=Min.X&&P.Y>=Min.Y&&P.X<Max.X&&P.Y<Max.Y; }
  ECell At(const FVector2D& P) const;      // (outside the bounds: Soft)
  bool Open(const FVector2D& P) const;     // a body may stand here (outside the bounds: yes)
  double Clear(const FVector2D& P) const;  // metres to the nearest wall (to 3 m; outside the bounds 3)
  bool Nearest(const FVector2D& P,double MaxM,FVector2D& Out) const; // the nearest place a body may stand
  bool Same(const FVector2D& A,const FVector2D& B) const;            // one can walk from A to B (both in the bounds and open)
  // A straight walk from A to B with room for a body (the first AgentM from A is not asked: it may stand against a wall).
  // STALL-ROUTES-20261125: bFirm, ground the walk refuses (Soft) is never crossed, not even where the walk begins or ends on it
  bool Line(const FVector2D& A,const FVector2D& B,const TArray<FAvoid>* Avoid=nullptr,bool bFirm=false) const;
  // A wall or something that stands there is between A and B (whatever room a body would need: for a reach, not a walk).
  bool Wall(const FVector2D& A,const FVector2D& B) const;
  // The way from From to To as points to walk to in turn (To's nearest open place last); false: none.
  // STALL-ROUTES-20261125: bFirm, only over ground the walk may stand on (no Soft cell: a body held to the walk, as the Roswell bodies'
  // physical test is, could never take a way across it), and at most MaxExpandFirm cells looked at (the parts count Soft as joined)
  bool Path(const FVector2D& From,const FVector2D& To,TArray<FVector2D>& Out,const TArray<FAvoid>* Avoid=nullptr,bool bFirm=false) const;
  // Where a step from From towards To ends: To, or along the wall, or From. A body in a wall may only move out of it.
  FVector2D Slide(const FVector2D& From,const FVector2D& To) const;
  int32 Room(const FVector2D& P) const;    // the named room here, -1: none
  const TCHAR* Where(const FVector2D& P) const; // its name, "yard" in none, "far" outside the bounds
  const FInput& Input() const { return Src; }
  FVector2D BoundsMin() const { return Min; }
  FVector2D BoundsMax() const { return Max; }
  int32 Parts() const { return PartCount; }
 private:
  FInput Src;
  FVector2D Min=FVector2D::ZeroVector,Max=FVector2D::ZeroVector;
  int32 W=0,H=0,Read=0,PartCount=0;
  bool bReady=false;
  TArray<uint8> Cell;    // ECell
  TArray<uint8> Land;    // the walk's own answer for the cell's middle, read once
  // ROSWELL-HITS-20261125: the walk's floor height of the cells (NaN: not read, none), read after the land (HeightRead of them),
  // only where a body may stand (Want); Edge: within EdgeBandM of a step over Src.EdgeM (made once, kept through every Refresh)
  TArray<float> Height;
  TArray<uint8> Edge,Want;
  int32 HeightRead=0;
  void Edges();
  TArray<uint16> Dist;   // to the nearest Hard cell, hundredths of a cell (chamfer), capped
  TArray<int32> Part;    // the connected part an open cell is in, -1: none
  TArray<int32> FirmPart; // REVIEW4-20261125: the same over cells not Soft, joined as a firm Path steps (corners as it cuts them)
  mutable int32 Expands=0;
  mutable TArray<float> Cost;
  mutable TArray<int32> Came;
  mutable TArray<uint32> Seen;
  mutable uint32 Stamp=0;
  int32 Ix(const FVector2D& P) const { return FMath::Clamp(int32((P.X-Min.X)/CellM),0,W-1)+FMath::Clamp(int32((P.Y-Min.Y)/CellM),0,H-1)*W; }
  FVector2D Mid(int32 I) const { return FVector2D(Min.X+(I%W+.5)*CellM,Min.Y+(I/W+.5)*CellM); }
  bool OpenI(int32 I) const { return Cell[I]!=uint8(ECell::Hard)&&Dist[I]>=uint16(AgentM/CellM*100.); }
  void Finish();
  // ---- PATH-TILES-20261125 ----
  struct FCells { int32 X0=0,X1=-1,Z0=0,Z1=-1; };
  int32 TW=0,TH=0,TilesRead=-1,FillI=-1,FillLabel=0;
  int32 FillPhase=0,FillRestarts=0,FirmCount=0; // REVIEW4-20261125: 0 the parts, 1 the firm parts
  bool OpenFirmI(int32 I) const { return OpenI(I)&&Cell[I]!=uint8(ECell::Soft); }
  void FillFirm(TArray<int32>& Out,int32& Count) const; // the firm parts, whole (Finish)
  TArray<uint32> TileSig,TileNew; // per tile: the colliders reaching into it (an order-free sum of their hashes)
  TArray<uint8> TileMark;
  TArray<int32> TileStack,PartNext,FillStack;
  TArray<FCells> Windows;
  TArray<uint16> Win;
  TArray<uint8> WasOpen; // REVIEW4-20261125: the windows' openness before a change by tiles
  void Raster(const FCells& R);       // the ground, walls and colliders of the cells in R (inclusive), as Finish reads them
  void Sigs(TArray<uint32>& Out) const;
  void LocalDist(const FCells& D);    // the room for a body round D, exact
  bool LocalRefresh(const FInput& In); // false: it could not (Finish instead)
 };
 SIGNAL47_API double Length(const TArray<FVector2D>& Path,int32 From,const FVector2D& At);

 // ---- held ----
 // Trying to move and less than StuckMoveM on in StuckSeconds: a new way (Replan), StuckReplans times; then back off and round
 // another way (BackOff); then, as the last thing, to be taken out and put in again at a way in, out of the player's sight
 // (Respawn, asked again each StuckSeconds until the owner has done it and calls Free). StuckFreeM on from where it was last held,
 // it is free again.
 enum class EStuck : uint8 { None, Replan, BackOff, Respawn };
 struct FStuck { FVector2D Mark=FVector2D::ZeroVector, HeldAt=FVector2D::ZeroVector; double Since=0, Still=0; int32 Replans=0, Events=0; bool bBegun=false; };
 SIGNAL47_API EStuck StepStuck(FStuck& S,const FVector2D& At,bool bTrying,double Dt);
 SIGNAL47_API void Free(FStuck& S,const FVector2D& At);

 // ---- room between bodies ----
 // The push on a body at Me (radius R) off another at Other (radius Ro): nothing from R+Ro+.15 apart, growing to 1 as they close.
 SIGNAL47_API FVector2D Push(const FVector2D& Me,double R,const FVector2D& Other,double Ro,int32 Serial);
 // At a narrow place: it waits for another that is ahead of it within a metre and going the same way, or coming through first
 // (the lower serial goes first when they meet head on).
 SIGNAL47_API bool WaitsFor(const FVector2D& Me,const FVector2D& Dir,int32 Serial,const FVector2D& Other,const FVector2D& OtherDir,int32 OtherSerial);

 // ---- the audit (pure: over the grid and what it was read off) ----
 // Every named room can be reached from every way in (Spawns) and from every other room; every door is AgentM*2 wide or more at
 // its narrowest; every door touches two walk rects with no gap over GapM. A line for each finding; false if any fails.
 // PATH-TEST2-20261125: a room that is not reached, but would be were the shut doors (In.Shut) open, is behind a shut door: one line
 // that says so and which door (no finding: a locked office or a shut restroom is as the door rules say).
 struct FAuditCounts { int32 Paths=0,Same=0; };
 SIGNAL47_API bool AuditRoutes(const FGrid& G,const TArray<FVector2D>& Spawns,TArray<FString>& Lines,FAuditCounts& Counts);
 SIGNAL47_API bool AuditDoors(const FGrid& G,TArray<FString>& Lines);
 SIGNAL47_API bool Audit(const FGrid& G,const TArray<FVector2D>& Spawns,TArray<FString>& Lines);
 // A door's narrowest opening, metres, across the way through it (its long side).
 SIGNAL47_API double DoorWidth(const FGrid& G,const FBoxId& Door);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
