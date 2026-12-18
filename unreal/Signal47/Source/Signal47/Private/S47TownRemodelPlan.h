#pragma once
// TOWN-REMODEL-20261118: a building's contract as read (Config/TownRemodel/<id>.json) and the rules it is held to. No world, no
// components: S47TownRemodel.cpp stands it up, S47TownRemodelViews.cpp photographs it. The same rules, in the same order, are in
// Tools/townremodel/check_contract.py for the modellers; a rule changed here is changed there.
#include "CoreMinimal.h"

namespace S47TownRemodelPlan
{
 constexpr double WalkR = .27;   // the walker's radius
 constexpr double Cell = .10;    // the flood's grid
 constexpr double Rise = .30;    // the highest step between two neighbouring cells

 // A rectangle in the contract's frame B: x east, y north of the root, metres.
 struct FBox4
 {
  double X0 = 0, X1 = 0, Y0 = 0, Y1 = 0;
  bool Ok() const { return X0 < X1 && Y0 < Y1; }
  bool In(double X, double Y, double Pad = 0) const { return X >= X0 - Pad && X <= X1 + Pad && Y >= Y0 - Pad && Y <= Y1 + Pad; }
  bool Meets(const FBox4& O, double Eps = .005) const { return FMath::Min(X1, O.X1) - FMath::Max(X0, O.X0) > Eps && FMath::Min(Y1, O.Y1) - FMath::Max(Y0, O.Y0) > Eps; }
  FBox4 Grown(double By) const { return { X0 - By, X1 + By, Y0 - By, Y1 + By }; }
 };
 // What is decided for each of the four (CONTRACT_SCHEMA.md part 1): where it stands, and what of the old town it takes the place of.
 struct FDecided
 {
  const TCHAR* Id; const TCHAR* Access; const TCHAR* Use;
  FVector Root; double Front; FBox4 Foot;
  double OldX0, OldX1, OldZ0, OldZ1; // the old building's rectangle, world three-space (its solid box in the walk and for the truck)
  double OldDoorZ, OldDoorW;         // the old street door's middle (world z) and width: its stoop's walk boxes lie across it; width 0: none
  int32 Hides;
  double Open0, Open1;               // business hours when the contract gives none
 };
 const FDecided* Decided(const FString& Id);

 struct FPart { FString Name, Role; TArray<FString> Materials; };
 // (look lift, 18 Nov: Lux and NightLux are the room's target light level in the game's scale, rooms[].lux / night_lux; negative: not given)
 struct FRoom { FString Id, Name, Kind; FBox4 R; double Floor = 0, Ceiling = 3, Lux = -1, NightLux = -1; bool bDeadEnd = false; };
 struct FWall { FString Id; FBox4 R; double Z0 = -.5, Z1 = 2; };
 struct FDoorLeaf { FString Part; double HX = 0, HY = 0, Swing = 90; };
 struct FDoor
 {
  FString Id, Use, Start, RoomA, RoomB;
  bool bExterior = false, bAxisX = false;
  double X = 0, Y = 0, Width = 1, Height = 2.2, Floor = 0;
  TArray<FDoorLeaf> Leaves;
  bool Locked() const { return Start == TEXT("locked"); }
  // The opening's floor: its width along the wall, Reach to each side of it.
  FBox4 Passage(double Reach = .6) const { const double W = Width / 2; return bAxisX ? FBox4{ X - W, X + W, Y - Reach, Y + Reach } : FBox4{ X - Reach, X + Reach, Y - W, Y + W }; }
  // Shut: a wall across the opening.
  FBox4 Blocker() const { const double W = Width / 2; return bAxisX ? FBox4{ X - W, X + W, Y - .08, Y + .08 } : FBox4{ X - .08, X + .08, Y - W, Y + W }; }
 };
 struct FFurniture { FString Id; FBox4 R; double Floor = 0; bool bSeat = false, bTall = false; };
 struct FPlatform { FString Id; FBox4 R; double Z = 0; };
 struct FFlight { FString Stair; FBox4 R; bool bAxisX = true; double Za = 0, Zb = 0; }; // Za at the rectangle's low end of the axis, Zb at its high end
 struct FLanding { FString Stair; FBox4 R; double Z = 0; };
 struct FSpot { FString Id, Room; double X = 0, Y = 0; FVector Look = FVector::ZeroVector; bool bNpc = false, bSit = false; };
 struct FAnchor { FString Id, Kind; FVector At = FVector::ZeroVector; double NX = 1, NY = 0, W = 1, H = 1; };
 // (look lift: the fixture's shape. SourceW/H metres (rect), Radius metres (point/spot source), ConeIn/Out degrees, Kelvin (0: the colour
 // alone), ShadowRank (0 always shadowed, higher dropped first over the room's budget; -1 not given), Flicker "tube"|"dying"|"neon"|"hum",
 // Fixture the kind of lamp (troffer, desk, globe, gooseneck, ...), GlowSlot the lens slot that flickers with it)
 struct FLight
 {
  FString Id, Room, Type, On, Flicker, Fixture, GlowSlot; FVector At = FVector::ZeroVector, Aim = FVector::ZeroVector; FLinearColor Color = FLinearColor::White;
  double Lumens = 0, Reach = 8, SourceW = 0, SourceH = 0, Radius = -1, ConeIn = -1, ConeOut = -1, Kelvin = 0; int32 ShadowRank = -1; bool bShadow = false, bAim = false;
  // (look4: a practical, _look.json practicals: a lamp left burning (desk lamp, night light, exit spill) at its own level, not
  // calibrated with its room's lamps and not counted in the room's level)
  bool bPractical = false;
 };
 struct FGlow { FString Part, Slot, Group; double Max = 4; };
 struct FLink { FString Id, Door, Dir, Material; FBox4 Top; double Width = 1.5, Run = 0; bool bRamp = false; }; // Material: the slot the generated steps wear (look2)
 struct FWindow { FString Id, PeekTarget; bool bPeek = false; double PX = 0, PY = 0; };
 struct FView { FString Name; FVector At = FVector::ZeroVector, Look = FVector::ZeroVector; };
 struct FRoute { FString Id; bool bEscape = false; TArray<FString> Path; };
 struct FHide { FString Id, Room; double X = 0, Y = 0; };
 // A part the runtime seats on the measured ground (a tank, drums, a lean-to): its own pivot at its base, where, turned, what it holds.
 struct FGroundProp { FString Id, Part; double X = 0, Y = 0, Yaw = 0; FBox4 R; bool bRect = false; };
 // (look lift, NIAGARA.md 2: an effect the contract asks for. Light: a contract light it hangs at and follows; else At in B metres)
 struct FFx { FString Id, Kind, Light, Room, From, To; FVector At = FVector::ZeroVector, Extent = FVector(-1); bool bAt = false; };

 struct FPlan
 {
  const FDecided* D = nullptr;
  FString Id, Revision;
  bool bSide = false; // read from -S47TownRemodelContractDir (a forced, rule-breaking contract): its meshes are in /Game/TownRemodel/_Forced_<Id>
  FVector Root = FVector::ZeroVector;
  double Front = 1, Height = 4;
  FBox4 Foot;
  bool bHours = false; double Open0 = 0, Open1 = 24;
  TSet<int32> OpenDays;        // 0 Monday to 6 Sunday; empty: every day
  bool bOnAirOpens = false;    // hours has "onair": the house also counts as open while the show is on the air (1420 AM)
  FString ClosedEntry;         // closed_entry: outside the hours every other exterior door is locked from outside; empty: nothing locks
  bool bSignToClosing = false; // sign_until "closing": sign lights go out at closing; else at dawn
  TArray<FGroundProp> Ground;
  TArray<FFx> Fx;
  TArray<FPart> Parts; TArray<FRoom> Rooms; TArray<FWall> Walls; TArray<FDoor> Doors; TArray<FFurniture> Furniture;
  TArray<FPlatform> Platforms; TArray<FFlight> Flights; TArray<FLanding> Landings; TArray<FSpot> Spots; TArray<FAnchor> Anchors;
  TArray<FLight> Lights; TArray<FGlow> Glows; TArray<FLink> Links; TArray<FWindow> Windows; TArray<FView> Views; TArray<FRoute> Routes;
  TArray<FHide> Hides;
  FVector2D StreetView = FVector2D::ZeroVector, YardView = FVector2D::ZeroVector;
  bool bStreetView = false, bYardView = false;

  // Reads Config/TownRemodel/<Id>.json. False with Why: no such file (bMissing) or it does not read. bForced (the game started
  // with -S47TownRemodelForce, for pictures only): a contract in -S47TownRemodelContractDir=<dir> is read before the project's own.
  // Rule-breaking contracts live only there (Tools/townremodel/import_assets.py), never in Config: the self test and the package
  // never see them.
  bool Load(const FString& InId, FString& Why, bool& bMissing, bool bForced = false);
  // The rules. Each failure a line; empty: passed.
  void Check(TArray<FString>& Fails) const;

  const FRoom* Room(const FString& RoomId) const { return Rooms.FindByPredicate([&](const FRoom& R) { return R.Id == RoomId; }); }
  const FDoor* Door(const FString& DoorId) const { return Doors.FindByPredicate([&](const FDoor& Dr) { return Dr.Id == DoorId; }); }
  const FDoor* MainDoor() const { return Doors.FindByPredicate([](const FDoor& Dr) { return !Dr.Use.IsEmpty(); }); }
  // Frame B to three-space metres.
  FVector World(double BX, double BY, double BZ) const { return FVector(Root.X + BX, Root.Y + BZ, Root.Z - BY); }
  // Whether a straight walk between two points of one floor is clear of walls, furniture and locked doors (grown by Pad).
  bool Clear(double AX, double AY, double BX, double BY, double FloorZ, double Pad = .2) const;
  // Whether a point of one floor is in a wall, furniture or a locked door (grown by Pad); Which: its id.
  bool HeldAt(double BX, double BY, double FloorZ, double Pad, FString* Which = nullptr) const;
 };
}
