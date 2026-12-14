#pragma once
#include "CoreMinimal.h"
#include "S47Drive.h"
#include "S47EventPlaces.h"
#include "UObject/StrongObjectPtr.h"
class US47Main;
class AS47Web;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class USceneComponent;
class UPointLightComponent;
class UMaterialInterface;

// M4, NEW-PLACES-20261108 (Tom, 8 November: "Når M4, plasser temp-boks der du mener de forskjellige bygningene bør stå"). Freeform
// only: grey boxes the size the buildings will be, each with its name on a board or a wall and "(TEMP)" after it, so that Tom can
// walk up to them, drive round them and see them on the survey sheet before real models are made. They stop the walker and the
// truck, they are on the place catalogue (S47EventPlaces) so that a night's event can come there, and the sheet draws and names them.
//
// Where they stand is the one table in S47TownSites.cpp (Spots): a row a building, its middle in road-local metres (x east, z south)
// and how far it is turned, degrees clockwise seen from above with north up. Moving a box is changing its row; everything else (the
// walls, the colliders, the place for events, the sheet) follows from it.
namespace S47TownSites
{
	// TRAILERPARK-TEXTURES-20261122 (Codex's nine material sets, Docs/Design/World/TrailerPark; imported by Tools/trailerpark_textures): which
	// set a box or cylinder wears in place of its flat Colour, where that set's instance (/Game/TrailerPark/Materials/MI_TP_<Set>) is in this
	// build and s47.town.TrailerTextures is 1. None: its Colour, as always. A Tripo shell keeps its own texture.
	enum class ETrailerTex : uint8 { None, Siding, Trim, Door, Skirting, Roof, TankSteel, TowerSteel, Concrete, Caliche };
	// One set: its kind, its name (Codex's folder, the asset names), and the metres one tile of it covers across the texture's U and V.
	struct FTrailerTexSet { ETrailerTex Kind; const TCHAR* Name; double TileU, TileV; };
	// The nine in ETrailerTex order (the same table as Tools/trailerpark_textures/trailerpark_sets.py, which checks the two against Codex's manifest).
	TConstArrayView<FTrailerTexSet> TrailerTexSets();
	// The set's material instance as an object path ("/Game/TrailerPark/Materials/MI_TP_TankSteel.MI_TP_TankSteel"); empty for None.
	FString TrailerTexPath(ETrailerTex Kind);
	// One box: its middle on the site's own ground (x east, z south before the site is turned), its size, its colour.
	struct FPart
	{
		double X = 0, Z = 0, W = 1, D = 1, H = 1;   // metres: W across x, D across z, H tall
		double Lift = 0;                            // standing this high off the ground (a water tower's tank)
		int32 LiftFrom = -1;                        // >= 0: Lift counts from the LOWEST ground of that part (a roof item on a shell seated there), not from this box's highest
		uint32 Colour = 0xa8a49b;
		bool bSolid = true;                         // stops the walker and the truck, and is drawn on the sheet
		bool bRound = false;                        // a cylinder (the tank, a pole) instead of a box
		FString Use;                                // N1110: what a look at it picks (an interactable's id, FS47Breather's); empty: none
		bool bKeep = false;                         // stays up beside the site's real model (a flagpole); the others are its stand-in
		bool bGround = false;                       // CHURCH: gravel laid on the land (a decal that follows it) where the lot gravel is here; the flat box otherwise
		FString Group;                              // "merry": the piece of the outside it belongs to; a bought piece that replaces the group hides it (FDress)
		// TRIPO-1115: a model that stands in this box's place when this build has it (S47Tripo1115::Load), its pivot the middle of
		// its base on the box's lowest ground, turned ShellYaw degrees on top of the site's, unscaled, its panel in the box's Colour.
		// The box's footprint still holds the walker and the truck (the trailers' doors are shut). Without the model, the box.
		FString Shell; double ShellYaw = 0;
		FVector ShellScale = FVector::OneVector;
		// TRAILERS-SPREAD-20261122: the box turned this many degrees about its own middle, clockwise seen from above (the same sign as
		// the site's Yaw), on top of the site's. Footprint(), the stand-in box, the shell, the sheet and the ground height all follow it.
		double Yaw = 0;
		// TRAILERS-LIVED-20261122: a Shell that is a prop, not a house. bFoot: the model is seated by the middle of the foot of its own
		// bounds (the packs' pivots are not in the middle), tipped Pitch degrees (a tyre laid flat; a dish's tilt) and lifted by Lift.
		// bShellOnly: nothing is drawn where the model is missing (a pack not cooked): no box in its place.
		// Pitch also tips a box or cylinder about its middle (the satellite dish, a chair's back); 0: as before.
		double Pitch = 0; bool bFoot = false; bool bShellOnly = false;
		// TRAILERS-STRINGLIGHTS-20261122: a festoon bulb (a 7 cm sphere): dull glass by day, drawn emissive while the court's string lamps are on
		// (FS47TownSites::StepLamps). Never solid.
		bool bBulb = false;
		// TRAILERPARK-TEXTURES-20261122: the material set it wears where it is here (ETrailerTex above); None: its Colour.
		ETrailerTex Tex = ETrailerTex::None;
		// PHOTO-LOOP-20261122 (S47PhotoLoop.h): one of the trailer court's water tower (its legs, its tank): a known landmark for a photograph
		// (FS47TownSites::TowerPhotoBody, FS47FreeformDirector::TagPhoto). Nothing else changes for it.
		bool bTower = false;
		// CHURCH-CEMETERY-20261113 (S47CemeteryV2): small lived detail drawn only within this many metres (a flower, a stone, a strand of
		// wire); 0: always, as before.
		float Cull = 0;
		bool bLot = false; // Grange roadside furniture stays on its lot when the hall turns.
	};
	// TRAILERPARK-TEXTURES-20261122: how many tiles of its set a part shows across the engine shape's 0..1 UVs, at the size it is drawn
	// (metres: x across, y along, z tall, as the stand-in is scaled): a cylinder once round its side and up it, a slab (lower than half its
	// narrow side) across its top, anything else along its broad side and up it. (1, 1) for None.
	FVector2D TrailerTexTiles(const FPart& P, const FVector& Size);
	// The trailer court's one table (S47TownSites.cpp): eight single-wide lots on a gravel lane (along x, z = 0), two cars, the water
	// tower. Site-local metres. Shape(), the porch lights and the S47Tripo1115 self-test read it. s47.town.TrailerSpread 0 gives the
	// old straight rows (yaw 0), 1 the grown-lot-by-lot layout; read once, when Sites() is first built.
	struct FTrailerLot
	{
		double X = 0, Z = 0;      // the middle of the trailer (4.3 by L)
		double L = 0;             // its length, along z
		double Yaw = 0;           // degrees, the trailer's own turn (before the shell's 0 / 180)
		double Setback = 6;       // from the lane's middle to the trailer's lane end, on the trailer's axis
		bool bSouth = false;      // south of the lane: its lane end faces north, its shell is turned 180
		bool bPorch = false;      // a porch light at its lane end
		uint32 Colour = 0;        // its panel's faded paint (S47Tripo1115::TintPanel); 0: the old grey alternation
		double ShellYaw() const { return bSouth ? 180. : 0.; }
	};
	struct FTrailerCar { double X = 0, Z = 0, Yaw = 0; };
	struct FTrailerCourt { TArray<FTrailerLot> Lots; FTrailerCar Cars[2]; double TowerX = -40, TowerZ = 0; uint32 TankColour = 0, LegColour = 0; }; // 0: the old colours
	const FTrailerCourt& TrailerCourt();
	const TArray<FTrailerLot>& TrailerLots();
	FVector2D TrailerPorch(const FTrailerLot& Lot);   // the porch light's place, site-local
	// TRAILERS-STRINGLIGHTS-20261122 (Tom 22 Nov, the dusk photo with festoon bulbs on sagging wires): three strings on the spread court, A to B
	// site-local, ends HA and HB metres over the ground there (2.6 to 2.9: a roof edge at the door side, or a 3 m wooden pole), sagging Sag
	// metres at the middle (a parabola). Two between neighbouring homes (north row, south row), one from a home across its yard to a pole.
	// LotA: the home at A. Empty with s47.town.TrailerLights 0 and on the old straight court; read once, when the sites are first built.
	struct FTrailerString { FVector2D A = FVector2D::ZeroVector, B = FVector2D::ZeroVector; double HA = 2.8, HB = 2.8, Sag = .5; int32 LotA = -1; bool bPole = false; };
	const TArray<FTrailerString>& TrailerStrings();
	FVector TrailerStringAt(const FTrailerString& S, double T);   // T 0 to 1 from A: x, z site-local and the wire's height over the ground in .Z
	inline double TrailerStringLen(const FTrailerString& S) { return FVector2D::Distance(S.A, S.B); }
	double TrailerStringTop();   // the highest end of any string over its ground, metres; 0 with none (the night haze's pocket tops out half a metre over it)
	// TRAILERS-LIFE-20261122: a TV's light through a window at T seconds, as a part of its lumens (0.41 to 0.99): three slow sines, the
	// fastest 1.3 Hz times the home's .92 to 1.08 (Flick, .15 to .95, picks its own phase and pace): never more than about 1.4 swells a
	// second, the game's strobe rule. The trailer court's TVs (StepLife) and Caliche's TV home (S47CalicheNewHomes, CALICHE-HOMELIFE).
	SIGNAL47_API double TvFlicker(double T, float Flick);

	// Words on a board or a wall: where, which way they face (degrees clockwise from north, before the site is turned), how big.
	struct FWords { FString Text; double X = 0, Z = 0, Up = 2, Facing = 90, Size = 1; bool bLight = false; bool bKeep = false; bool bLot = false; }; // bLight: pale paint on a dark board; bKeep: as FPart's
	struct FSite
	{
		FString Id;        // "trailers": the place catalogue's id, the colliders' and components' names
		FString Sign;      // "TRAILER PARK (TEMP)"
		FString Title;     // "the trailer park by the highway": for the radio, the log and the catalogue
		FString MapName;   // "Trailer Park (temp)": printed on the survey sheet
		double X = 0, Z = 0, Yaw = 0; // from Spots
		double PlaceX = 0, PlaceZ = 0, EntryX = 0, EntryZ = 0; // road-local, turned with the site: in front of it, and its way in
		int32 NameSide = 1;            // the sheet's name goes east (1) or west (-1) of it
		ES47PlaceTrait Traits = ES47PlaceTrait::None;
		double Radius = 20, Up = 24;
		TArray<FPart> Parts;
		TArray<FWords> Words;
		// N1110: a landmark that is there for good (the Breather), not a temporary box: no "(TEMP)", and not a place for events.
		bool bLandmark = false;
		// Permanently named site that remains an event place (e.g. Trailer Park without "(TEMP)" signage).
		bool bNamedFinal = false;
		// SCHOOL-V2 stage 2: the site's real model (a static mesh from Tools/freemodels, /Game/Free; Content/Free is not in Git), stood
		// up when the asset is there. The parts and words without bKeep are hidden while it stands (their footprints still hold the
		// walker and the truck); without the asset the boxes stay as they were. ModelX/Z: the mesh's pivot (the middle of its base) in
		// the site's metres; ModelYaw: turned on top of the site's; ModelLift: how far the pivot goes under the ground (a basement).
		FString Model; double ModelX = 0, ModelZ = 0, ModelYaw = 0, ModelLift = 0;
		// SCHOOL-V2 stage 3: what the walker meets inside the model, in the site's metres (x east, z south, before the site is turned;
		// only sites standing square use them). Walls: thin rectangles with the doors as gaps; they take the stand-in boxes' place in the
		// walker's list while the model stands, and the model's own footprint (ModelFoot) the boxes' place for the truck and the plants.
		// Lo, Hi: the heights of the walker's feet over the ground floor the wall holds at (a basement wall, a rail on the floor above).
		struct FWall { double MinX = 0, MaxX = 0, MinZ = 0, MaxZ = 0, Lo = -1e9, Hi = 1e9; };
		TArray<FWall> Walls;
		FWall ModelFoot;
		TArray<FWall> Yards; // more ground kept clear of plants and of the truck (the playground), beside ModelFoot
		// TRUCK-FOOT-20261125 (Looks M6, Main Street "drive road#1702": the Grange's whole ModelFoot, 25.9 x 16.3 m, held the truck,
		// 86 % of its edge bare): what the model itself stands on, in ModelFoot's place in the truck's list (s47.town.TruckFoot 1).
		// Empty: ModelFoot, as before. Plants, visitors and the survey sheet keep ModelFoot (SolidFootprints).
		TArray<FWall> TruckFoot;
		// Floors: where the walker's feet go (AS47Props::AddFloor): Y0 and Y1 are over the ground floor, which stands ModelFloorUp over the
		// pivot; a ramp when they differ, Y0 at the rectangle's low end of Axis ("x" or "z"); bToLand: Y1 is the land at the far end instead.
		struct FFloorPad { double MinX = 0, MaxX = 0, MinZ = 0, MaxZ = 0, Y0 = 0, Y1 = 0; FString Axis = TEXT("x"); bool bToLand = false; };
		TArray<FFloorPad> Floors;
		double ModelFloorUp = 0;
		// Lights inside (fluorescent fixtures under the ceiling) and outside, at the given height over the ground floor; lumens and reach.
		struct FLight { double X = 0, Z = 0, Up = 3.3; float Lumens = 400; double Reach = 8; bool bOutside = false; };
		TArray<FLight> Lights;
		// Stage 3 (Tom): the building's pad, built up level with the yard at its front door (ModelLift - ModelFloorUp under the ground
		// floor), with banks sloping down to the land on the sides where it falls away (the east), so nothing floats and no tall
		// foundation shows. Site metres; a pad when PadX1 > PadX0. The walker gets the pad and its banks as floors.
		double PadX0 = 0, PadX1 = 0, PadZ0 = 0, PadZ1 = 0, PadBank = 5; uint32 PadColour = 0xb7a98c;
		// The pad's top as drawn, in pieces (a ring that leaves the model's own apron, light wells and areaway open); empty: the whole rectangle.
		TArray<FWall> PadTops;
		// CALICHE-GROUND: where the land is taken away (S47GroundEdits::FCut), down to GroundCutY over the ground floor.
		TArray<FWall> GroundCuts; double GroundCutY = 0;
		// SCHOOL-PLAYGROUND (Tom, 12 November): bought Cosmos pieces on the site (Tools/cosmosplayground, /Game/Licensed/CosmosPlayground,
		// Git-ignored, loaded only if present), from Config/Props/<DressFile>: where the bottom centre of each piece's turned bounds goes
		// in the site's metres, its yaw on top of the site's, a walk block, and the group of boxes it stands in for. Without the asset
		// the boxes stay.
		// CHURCH (the cemetery): BoxW, BoxD, BoxH: a plain grey box that size (metres, before the yaw) stands there while the asset is not here.
		struct FDress { FString Id, Asset, Replaces; double X = 0, Z = 0, Yaw = 0, Scale = 1; bool bCollide = false; double BoxW = 0, BoxD = 0, BoxH = 0; };
		FString DressFile; TArray<FDress> Dress;
	};
	// SCHOOL-V2 stage 3: the sites whose real model stands (set by Build; the walls, floors and footprint above count only then).
	const TSet<FString>& ModelsUp();
	// A box of the truck's list (world terms) that is a standing model's own ground or yard: the truck keeps off it, one on foot walks it
	// (US47World::OnLand; d60: the school's pad stopped the walker all round as an invisible wall).
	bool WalkOver(double MinX, double MaxX, double MinZ, double MaxZ, const AS47Web* Web = nullptr);
	// Without a Web, return the immutable design table (e.g. for self-tests).
	const TArray<FSite>& Sites(const AS47Web* Web = nullptr);
	const FSite* Find(const FString& Id, const AS47Web* Web = nullptr);
	// A local point of a site (x east, z south before it is turned) on the land, road-local.
	FVector2D ToRoad(const FSite& S, double LocalX, double LocalZ);
	// What stops a walker and the truck, road-local, as boxes square to the land: a part turned at an angle is cut into strips a
	// metre and a half wide that cover it (no gap between them), so the boxes need not stand square. Exact for 0, 90, 180, 270.
	TArray<FBox2D> Footprint(const FSite& S, const FPart& P);
	// How wide the strips of Footprint() are for this part: 0 when it is one exact box, else the strip width (the most the strips stand out of the part).
	double FootprintStrip(const FSite& S, const FPart& P);
	// SCHOOL-V2 stage 3: a rectangle of a model site's metres (a wall, a floor, its footprint) as a box in the road's metres.
	FBox2D ModelRect(const FSite& S, const FSite::FWall& R);
	// All of them, for the survey sheet.
	TArray<FBox2D> SolidFootprints(const AS47Web* Web = nullptr);
	// Road-local 2D footprints holding the walker (active non-dressed solid parts and, for standing ModelsUp() sites, S.Walls).
	TArray<FBox2D> WalkFootprints(const TSet<FString>* DressedGroups = nullptr);
	// TRUCK-FOOT-20261125: what holds the truck (FS47TownSites::SetDrive): active non-dressed solid parts, with a standing model's
	// TruckFoot in its ModelFoot's place while s47.town.TruckFoot is 1 (and Yards only while it is 0).
	TArray<FBox2D> DriveFootprints(const TSet<FString>* DressedGroups = nullptr);
	/** PCG-TOWN-BARE: a late site (S47TownMap's roads, lots, terraces, stairs) has registered bare ground (S47GroundEdits::SetBare): the plants
	 *  already standing there are to be hidden again, on the next Step. */
	void PlantsStale();
	// The catalogue's entries for these sites (S47EventPlaces appends them to its own list); a landmark is not one.
	TArray<FS47EventPlace> EventPlaces(const AS47Web* Web = nullptr);
	/** A site's DressFile read (Config/Props): false when it is there and does not read. */
	bool ReadDress(const FString& File, TArray<FSite::FDress>& Out, FString* Error = nullptr);
	bool SelfTest(TArray<FString>& Lines);
}

// The boxes in the world: built in the road's area when Freeform begins, seated on the ground the walker stands on when the player
// comes near, taken out of the walker's and the truck's way again (and hidden) when Freeform stops.
class FS47TownSites
{
public:
	explicit FS47TownSites(US47Main* Main) : M(Main) {}
	void Begin();
	void Stop();
	void Step(double Dt);
	bool Built() const { return bBuilt; }
	// Tests and F10: how many parts and colliders are up, and plants hidden under the boxes.
	int32 PartCount() const { return Parts.Num(); }
	int32 ColliderCount() const;
	int32 HiddenPlants() const { return Hidden.Num(); }
	bool Seated(const FString& Id) const;
	// M4 only: a registered hall in this Web, with a matching walkable floor. NaN on failure.
	double GrangeFloorForAudit(bool bRequireVisible) const;
	// World-space 2D boxes expected to hold the walker (CollidersMutable("road")) and the truck (LegArea("road")->Obstacles):
	// active non-dressed solid parts (or baked ShellRockStrips), colliding Dress pieces, and ModelsUp() walls/drive footprints.
	void ExpectedCollisionBoxes(TArray<FBox2D>& OutWalk, TArray<FBox2D>& OutDrive) const;
	// N1110: the Breather's draft, words and night (S47Breather.h), on the pieces of its row.
	class FS47Breather* Breather() const { return BreatherPart.Get(); }
	// PHOTO-LOOP-20261122 (S47PhotoLoop.h, s47.photo.Coherence): the trailer court's water tower as it is drawn (its bTower parts, shown),
	// the box round them (UE) and the parts, for the photograph's frame test. False before the sites are built, or with none shown.
	bool TowerPhotoBody(FBox& OutBox, TArray<const class UPrimitiveComponent*>& OutParts) const;
private:
	TSharedPtr<class FS47Breather> BreatherPart;
	TMap<FString, int32> UseNodes; // a use's id to the first node of a part that carries it
	US47Main* M = nullptr;
	TWeakObjectPtr<AS47Web> Scene;
	// bModel: the site's real model; bByModel: a stand-in hidden for good while the model stands.
	// PadSide: the pad's top (-1) or one of its banks (0 east, 1 west, 2 south, 3 north); -2: not the pad.
	// bShell: the part stands as its Shell model (TRIPO-1115), not as a box.
	struct FBuiltPart { FString Site; int32 Part = -1; bool bWords = false; int32 Words = -1; bool bModel = false, bByModel = false, bShell = false; int32 PadSide = -2, PadPiece = 0, Dress = -1; bool bBulb = false; TWeakObjectPtr<USceneComponent> Comp; };
	TArray<FBuiltPart> Parts;
	TSet<FString> SeatedSites;
	TSet<FString> DressedGroups; // "school:merry": the boxes a bought piece stands in for
	TArray<FS47Obstacle> Obstacles; // as added to the road's drive area, world terms
	bool bBuilt = false, bActive = false, bDriveAdded = false;
	double SeatIn = 0;
	// The plants may come into the world after the boxes: looked for again a few times while none have been found.
	double PlantIn = 5; int32 PlantTries = 0;
	// Plants (Caliche's own and the route's) that stood where a box now stands: shrunk to nothing, and their transforms kept so that
	// Stop puts them back.
	struct FHidden { TWeakObjectPtr<UInstancedStaticMeshComponent> Comp; int32 Index = -1; FTransform Was; };
	TArray<FHidden> Hidden;
	// The places at night (critics, round 3: the boxes were dead after dark): a porch light at the trailers until midnight, the court's
	// yard light on its water tower and the school's over its door all night; out on a night something big came there (S47Visitors::Big).
	// Day: the part of its lumens kept outside its hours (a school's tubes left on by day, so its rooms read); 0: off.
	struct FLamp { FString Site; TWeakObjectPtr<UPointLightComponent> L; double From = 19, To = 24; float Lumens = 0, Day = 0; bool bString = false; float Flick = 0; bool bLife = false; TArray<TWeakObjectPtr<USceneComponent>> Halo; TArray<TWeakObjectPtr<USceneComponent>> Card; };   // bString: one of a festoon string's (its bulbs glow with these)
	TArray<FLamp> Lamps;
	// TRAILERS-HALOS-20261122 (s47.town.TrailerHalos): the soft glow sprites along the festoon strings (the lamps' own halos and ground glows are in FLamp::Halo); made once, switched with the strings
	TArray<TWeakObjectPtr<USceneComponent>> StringHalos;
	// TRAILERS-STRINGLIGHTS-20261122: the bulbs' two looks (Build) and which is on them now (-1: none set yet); swapped once per change, from StepLamps
	TStrongObjectPtr<UMaterialInterface> BulbOn, BulbOff;   int32 BulbLit = -1;   // (strong: the dynamic materials have no other owner, and a GC would null them)
	void SetBulbs(bool bLit);
	// TRAILERPARK-TEXTURES-20261122 (s47.town.TrailerTextures, read at each Build): each set's instance looked up once (weak: the parts'
	// materials hold it; a bit in TexMissing: not in this build, never asked again), and one dynamic instance per set and tiling, shared by
	// the parts of that size and made only when a part is seated (Seat), never per frame. Wear: false where the set is not here (the
	// part keeps its flat colour).
	bool bTrailerTex = false;
	TWeakObjectPtr<UMaterialInterface> TexSet[16];
	uint32 TexMissing = 0;
	TMap<uint64, TWeakObjectPtr<UMaterialInterface>> TexTiled;
	UMaterialInterface* TrailerSet(S47TownSites::ETrailerTex Kind);
	bool Wear(UStaticMeshComponent* C, const S47TownSites::FPart& P, const FVector& Size);
	// TRAILERS-LIFE-20261122 (s47.town.TrailerLife): a TV's flicker in some homes' windows (FLamp::Flick, every frame), a radio low in one yard
	// (19:00 to 00:30, heard within about 25 m) and a dog that barks now and then (within about 60 m, quiet through the night ambience's hush).
	void StepLife(double Dt);
	double LifeT = 0, DogNext = 0;   // the flicker's own clock; the game clock of the dog's next burst (0: not set)
	double LifeTick = 0;             // TRAILERS-LIFE: the radio and the dog are looked at four times a second, not every frame
	FVector2D DogRoad = FVector2D::ZeroVector, RadioRoad = FVector2D::ZeroVector;   // road terms, set once the court is known
	bool bLifeSet = false, bRadioOn = false;
	TMap<FString, double> ModelFloorY; // SCHOOL-V2 stage 3: a seated model's ground floor, world Y (its lights and floors stand on it)
	// -S47SchoolWalkTest: the walker goes through the school by itself (in at E1, the rooms, S1 down and up, out E2, in by S2 and E4, out E3 and E1).
	TSharedPtr<struct FS47SchoolWalk> SchoolWalk;
	void StepSchoolWalk(double Dt);
	void WallLevels(const S47TownSites::FSite& S);
	void CollectActiveWorldBoxes(const S47TownSites::FSite& S, TFunctionRef<void(const FBox2D&, const FString&)> Emit) const;
	void BuildLamps();
	void StepLamps();
	bool Build();
	void Seat(const FString& Site, bool bWithFloor);
	void SetColliders(bool bOn);
	void SetDrive(bool bOn);
	void HidePlants(bool bHide);
	void ShowAll(bool bShow);
	double Ground(double RoadX, double RoadZ, bool bWithFloor) const;
};
