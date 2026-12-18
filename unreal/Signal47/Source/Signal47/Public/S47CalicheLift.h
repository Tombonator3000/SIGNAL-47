#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

class AActor;
class UStaticMesh;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class USceneComponent;
class US47Main;

// MODEL-LIFT-20261207 (MODEL-PLAN.md, Tom 7 Dec: "for mye lav poly objekter"): six better models for the Caliche shop and yard, one
// switch each under the master s47.look.GasModels (default 1, live; the effect is the master times the object's switch, as GasPhoto).
// What each object is in the game decides how it can be switched:
//   code-made   Checkout (the pad, the scanner beam, the card reader, the cashier display, the pistol tray) and YardBin (the hopper and
//               its hinged lid) are cubes Prop() makes in S47MidnightStation.cpp. The hooks there make the lift meshes beside them and
//               register both; this module hides one or the other (SetHiddenInGame, so the game's own SetVisibility, the scanner beam
//               at a power cut, keeps working). A lift part is made only when its uasset loads.
//   baked       Counter, Gondola, Cooler and Tubes are part of the station mesh. They can go only through the strip pass
//               (prepare_backyard.py --lift: SM_CalicheBackyard_Lift / _NoRegularPump_Lift without them, and each removed part as
//               SM_CalicheOld_<Name> in the station's own frame). S47MidnightBackrooms asks StationMeshFor() which mesh to open the
//               night with. On that stripped mesh this module places the new meshes from Config/Props/caliche_lift/<name>.json, and at
//               switch 0 shows SM_CalicheOld_<Name> instead (the same faces, the station's own materials by slot name, its collision).
//               On the full mesh (no strip, or the master 0 when the night opened) the baked four do nothing and say why, once:
//               "S47: caliche lift: <name> not active: <reason>". So the new mesh never stands inside the old one.
// Every asset may be absent: then nothing is made and the game is exactly as before the import.
// MODEL-LIFT wave 2 (8 Dec): Canopy, Doors, Goods and Pumps, baked too (their parts of the station leave it in the same strip pass as
// SM_CalicheOld_<Name>), but a wave-2 object counts the stripped station as stripped of it only when its own old part is imported, so a
// station stripped before wave 2 keeps its canopy, door frame, pumps and goods and these four say why they wait. Canopy: deck, columns,
// fixtures and lamps (the lamps on gasCanopyTubes' own glow instances by slot name, its own mesh hidden, its lights kept; the sign boxes
// follow its flood level). Doors: the front door's leaf on gasDoor's own hinge motion and its frame, and the seven back-room doors
// (S47MidnightBackrooms hides the cubes, keeps every block, hinge, prompt and brace). Goods: the stocked sections' real counts as
// instanced units (FGoodsDrawer, S47MidnightStation), only while the modelled gondolas and cooler show too. Pumps: the island, the
// dispensers (the second DIESEL), hoses, nozzles and the island's kit; the REGULAR pump only on a station that has it (not on
// _NoRegularPump, where Freeform's own pump stands), its stowed hose and nozzle hidden on the side being filled.
namespace S47CalicheLift
{
	// MODELS5 (wave 5, 8 Dec; every mode: the station is one model in Freeform/SARO, Dead Air County, County Desk, Invasion and Night
	// Shift): CarLift (the service bay's two-post lift, out of the station mesh by the strip pass as SM_CalicheOld_CarLift), SodaMachine
	// (the forecourt's soda box, SM_CalicheOld_SodaMachine), ShopKit (the shop's extinguisher, FIRE sign and mop bucket by the stair,
	// SM_CalicheOld_ShopKit) are baked as wave 2's (each only where its own old part is imported); IceBox is new (no old part: at 0 there
	// is no ice box, as before), placed on every station. The staff room's lockers and clock and the janitor closet are code cubes:
	// S47MidnightDressing's .Lockers, .TimeClock and .Janitor swap those. BayKit (the service bay's loose kit: drums, pump, caddy, rack of
	// tyres, balancer, jack stands, creeper, the pegboards' dress, and the EastWing bench, pegboards, tool chest, compressor and the rest
	// in place of the station's bench, boards, chest, tyres and drum, SM_CalicheOld_BayKit) is baked as the three above.
	// SIGNS-20261208 (wave 6, every mode alike): NeonSigns is new as the ice box (seven neon signs, the clock, the lit sign, the price
	// list, the door decals, the I.D. notice and the height strip; nothing leaves the station; the four window signs hang only while
	// StoreFront shows, in the reveal behind its frame). StoreFront (the aluminium shop front in the window's opening, the pay sash, the
	// door's transom and guard) and StationSigns (the pole sign with its prices and letter board, the fascia name board and its four
	// gooseneck lamps, the small signs; the old pole sign's faces gasSignFaces hidden) are baked as wave 2's: their old parts
	// (SM_CalicheOld_StoreFront, SM_CalicheOld_StationSigns) come from the strip pass.
	enum class EObject : uint8 { Checkout, Counter, Gondola, Cooler, Tubes, YardBin, Canopy, Doors, Goods, Pumps, CarLift, SodaMachine, ShopKit, IceBox, BayKit,
		NeonSigns, StoreFront, StationSigns, Count };

	/** The switch's suffix (s47.look.GasModels.<Name>), the config's file name (Config/Props/caliche_lift/<Config>.json), the uasset folder. */
	const TCHAR* Name(EObject O);
	const TCHAR* ConfigName(EObject O);
	const TCHAR* Folder(EObject O);
	/** Counter, Gondola, Cooler and Tubes: baked into the station mesh, switched through the strip pass. */
	bool IsBaked(EObject O);
	/** Canopy, Doors, Goods, Pumps: stripped only where their own old part is imported (see above) */
	bool IsWave2(EObject O);
	/** SIGNS review: StoreFront and StationSigns, whose old parts the stripped station may lack (stripped before wave 6): the station
	 *  opens without them, and Step traces the stripped mesh where their old faces stood (UnstrippedAt) before it builds them */
	bool OptionalOld(EObject O);
	/** What the stripped station of StationMesh waits for (Has: whether an asset path loads): the _Lift mesh, each baked object's old part
	 *  but the OptionalOld ones, SM_CalicheOld_PumpRegular on a station with the REGULAR pump. Empty: it opens. Pure with Has. */
	void StripMissing(const FString& StationMesh, TFunctionRef<bool(const FString&)> Has, TArray<FString>& Missing);
	/** the same with the assets as loaded now (what StationMeshFor asks) */
	void StripMissing(const FString& StationMesh, TArray<FString>& Missing);
	/** Step's guard for a baked object on the stripped station: true leaves it unbuilt (the station's own faces stay). Trace: the
	 *  stripped mesh traced where the old faces stood (1 hit: still there, 0 clear, -1 not traced). Pure. */
	bool WaitsForOld(EObject O, bool bOldPart, int32 Trace);
	/** The stripped station still has this OptionalOld object's own faces (the trace hit): it is left as the station draws it */
	bool Unstripped(EObject O);

	/** master x switch, each clamped to 0..1 (NaN 0) */
	double StrengthOf(float Master, float Switch);
	/** a model is a swap, not a blend: on from half strength */
	bool OnAt(double Strength);
	/** the object's switch as now set (not whether its assets are there) */
	bool Wanted(EObject O);

	/** "SM_CalicheBackyard" -> "SM_CalicheBackyard_Lift" */
	FString LiftNameOf(const FString& StationMesh);
	/** Name is Base or Base's lift variant */
	bool IsStationNamed(const FString& Name, const FString& Base);
	/** S47MidnightBackrooms' choice of station mesh: the stripped variant when the look layer runs in M's mode (LookDrawn), the master
	 *  and at least one baked switch are on, /Game/CalicheService/<Name>_Lift loads and every baked object's old part is imported (plus
	 *  SM_CalicheOld_PumpRegular for a station with the REGULAR pump); otherwise Name unchanged. */
	FString StationMeshFor(const FString& Name, US47Main* M);
	/** The modes whose Step draws the look layer on the station: S47OneStation::LookDrawn (every mode with s47.look.OneStation.Gate) */
	bool LookDrawn(US47Main* M);

	/** A lift uasset of the object's folder (/Game/CalicheService/Lift/<Folder>/<MeshName>), null when it is not imported */
	UStaticMesh* Mesh(EObject O, const TCHAR* MeshName);
	/** A code-made lift part: the mesh at its own pivot, at World (Unreal cm), no collision, its own materials; null when absent. */
	UStaticMeshComponent* MakePart(AActor* Owner, EObject O, const TCHAR* MeshName, const FTransform& World);
	/** Register an old part (shown while the object's lift is not) or a lift part (shown while it is); applied at once and whenever
	 *  that changes. For a baked object the code-made parts follow its stripped-station lift (the L-11 tags on the gondolas).
	 *  CounterRestY (three metres, 0: none): a Checkout lift part standing on the old counter top at that height, lowered onto the
	 *  modelled counter's top while Counter shows too. */
	void RegisterOld(EObject O, USceneComponent* C);
	/** D320: the tag an old part carries while its lift hides it in game. The old part keeps its collision and the lift parts have
	 *  none, so FS47MidnightStation::VisibleSurface (sight, shots, prompts) stops on a hidden part with this tag: as with the lift off. */
	FName HiddenOldTag();
	void RegisterNew(EObject O, USceneComponent* C, double CounterRestY = 0.0);
	/** A component that stands differently with the lift (a label on the reader's sloped lid, the pistol in the tray, a stock mark on a
	 *  modelled deck): moved only when the lift's state changes and only while it still stands where it was last put (the game may
	 *  have moved it since; Repose puts it back). */
	void RegisterPose(EObject O, USceneComponent* C, const FTransform& OldPose, const FTransform& NewPose, double CounterRestY = 0.0);
	/** A posed component the game has put back at a pose it saved earlier (the pistol to its tray): where the lift's state says now */
	void Repose(USceneComponent* C);
	/** Whether the object's lift is shown now: a code-made object's switch on with a lift part registered; a baked object built on the
	 *  stripped station with its switch on */
	bool Shows(EObject O);
	/** Whether a baked object's lift could be shown tonight (its plan reads and its meshes are imported); false before the import, so
	 *  nothing is registered and the marks stay exactly as d312 */
	bool Imported(EObject O);

	/** MODEL-LIFT marks: where a Night Shift stock mark goes on a modelled shelf, from the configs (all in three metres, x toward the
	 *  aisle on the east-facing caps and the cooler) */
	struct FShelfFit
	{
		double DeckUp = 0.0;  // the deck's (wire shelf's) top over the shop floor
		double Across = 0.0;  // the mark's offset across the section from its aim
		double FrontX = 0.0;  // the facing line: the goods' fronts
		double HolderX = 0.0; // the price holder's centre (1.3 cm deep, its back on the deck's price strip or the wire shelf's front)
		double AlongFacings = 0.0, DeckFacings = 0.0; // gondola caps: the mark's centre in facings from the deck's left edge, and the deck's facings
		FString Deck;         // the deck's id or the shelf's door and level, for the log
		// wave 2 (the goods' grid): the deck's first facing's front-left corner on its top, the way out to the aisle (or the glass) and
		// along the facings (three, unit vectors), the facing width (the cooler's cell), the usable depth, the facings (columns), the
		// cooler's wire level (-1 on a gondola) and whether a gondola deck is the base
		FVector Origin3 = FVector::ZeroVector, Out3 = FVector::ZeroVector, Along3 = FVector::ZeroVector;
		double Pitch = 0.0, Depth = 0.0;
		int32 Columns = 0, Level = -1;
		bool bBase = false;
	};
	/** A mark on a gondola's east cap: the cap whose facings cover AimZ, the deck nearest OldDeckUp (within 15 cm, else false), a
	 *  half-width tag (Across not 0) on its nearest facing's centre, kept on the deck */
	bool FitGondolaCap(double AimZ, double Across, double OldDeckUp, double HalfWidth, FShelfFit& Out);
	/** The cooler's mark: the wire-shelf level nearest OldDeckUp, on the door's shelf nearest AimZ + Across (the lower z at a tie),
	 *  centred on it, the holder on the shelf's front inside the glass (clear of the door handles) */
	bool FitCooler(double AimZ, double Across, double OldDeckUp, FShelfFit& Out);
	/** The modelled counter's top (three metres, counter.json top_y); NaN when it does not read */
	double CounterTopY();
	/** How far a part standing at RestY sinks onto a counter top at TopY: RestY - TopY when that is over 0 and under 3 cm, else 0 */
	double CounterDrop(double RestY, double TopY);
	/** A gas_shop_photo.json channel (station-local metres, A to B) on one of the modelled gondolas (gondola.json walk rects) */
	bool OnGondola(const FVector& A, const FVector& B);

	/** MODEL-LIFT wave 2, stock slice 2: one unit on a shelf (its pivot, bottom centre, in three metres; its Unreal yaw) */
	struct FGoodsSlot { FVector Three = FVector::ZeroVector; double YawUE = 0.0; };
	/** goods.json's unit for a game product (S47Products' name: "Peanuts", "Orange soda" ...); the cooler takes the bottle where a
	 *  product has two shapes. Empty when goods.json has none. */
	FString GoodsUnitFor(const FString& GameName, bool bCooler);
	/** The slots of Capacity units of Unit on a facing (pure, from goods.json and the fit): bHalf takes the half of the deck the mark is
	 *  on, else the whole deck (the cooler: the whole shelf). The used columns are contiguous and centred, the front row first, stacked
	 *  where the unit stacks and the clear height allows, then the next row back; the order is a seeded shuffle of those places, so
	 *  drawing the first N of them leaves the holes where a customer took one. Each slot has a small seeded yaw (round units more) and
	 *  offset, kept inside its column and row. False and Why when the unit, its fit or the deck does not read, or not one unit fits. */
	bool GoodsSlots(const FString& Unit, bool bCooler, const FShelfFit& Fit, bool bHalf, int32 Capacity, uint32 Seed, TArray<FGoodsSlot>& Out, FString& Why);
	/** A section's carton mesh (SM_CalicheLift_Goods_Carton_<Label as Snacks>) */
	FString GoodsCartonFor(const FString& SectionLabel);
	/** The units the game's counts say, one instanced component per unit mesh (not one per item); registered as Goods lift parts, so
	 *  they show only while Goods does. Owned by whoever draws the stock (S47MidnightStation's shift state). */
	class FGoodsDrawer
	{
	public:
		/** A facing's slots drawn with Unit's mesh on Owner; its handle, INDEX_NONE when the mesh is not imported. A new instanced
		 *  component goes to Made (the caller destroys it with its fixtures). Nothing is drawn until SetCount. */
		int32 Add(AActor* Owner, const FString& Unit, const TArray<FGoodsSlot>& Slots, TArray<USceneComponent*>& Made);
		/** The facing's first Count slots drawn (clamped to its slots); redraws only that mesh's instances, only when it changed */
		void SetCount(int32 Handle, int32 Count);
		int32 Drawn(int32 Handle) const;
		int32 Num() const { return Facings.Num(); }
	private:
		struct FSet { FString Unit; TWeakObjectPtr<UInstancedStaticMeshComponent> C; };
		struct FFacing { int32 Set = INDEX_NONE; TArray<FTransform> Slots; int32 Count = 0; };
		TArray<FSet> Sets;
		TArray<FFacing> Facings;
		void Redraw(int32 Set);
	};

	/** Doors: the back-room door's lift leaf and frame (doors.json instances by the code's index); false when it has none */
	bool DoorMeshes(int32 Index, FString& Leaf, FString& Frame);
	/** A back-room door's yaw (Unreal degrees) from the code's own numbers (doors.json instance_rule) */
	double DoorYaw(bool bAlongX, int32 Hinge, int32 Swing, bool bOpen);
	/** Pumps: the side of the REGULAR pump being filled (+1 east, -1 west, 0 none): its stowed hose and nozzle hide while the code's
	 *  hose shows */
	void SetPumpFilling(int32 Side);
	/** Goods: whether the night's drawer stands for every shelf the strip pass took the baked goods from (each stocked facing on the
	 *  snack and motor caps and the cooler shelf drawn). Only then do the baked goods (SM_CalicheOld_Goods) go: with
	 *  s47.caliche.WholeShop 0, or a facing that did not fit, they stay, and so do the code's packages. False again when the night stops. */
	void SetGoodsCovered(bool bCovered);

	/** MODELS5: an object with no old part (IceBox): placed on any station, nothing at its switch's 0 */
	bool IsNew(EObject O);

	/** MODELS5 CarLift: the carriage's raise (metres, 0..1.80) and the car standing on it, as the code wants it now. Night Shift sets
	 *  it for its night, the other modes for their day (CarLiftPlan); 0 and no car by default. */
	struct FCarLiftPlan { double Raise = 0.0; int32 Car = INDEX_NONE; bool bTurned = false; };
	/** Which nights (Night Shift) or days (the other modes) a car stands raised, and which car (pure: the same night the same car) */
	FCarLiftPlan CarLiftPlan(int32 NightOrDay, bool bNightShift);
	void SetCarLift(const FCarLiftPlan& Plan);
	/** MODELS5 review: a co-op guest's night (the host's, from the floor snapshot), so host and guest plan the same car */
	void SetHostNight(int32 Night);
	/** MODELS5 review: the raised car's footprint (three X and Z) while one stands on the lift: Night Shift's figures path around it
	 *  (a tall figure does not walk through its belly); the clerk walks under it */
	bool CarLiftFigureBlock(FBox2D& Out);
	/** The car set the lift draws from (package paths, all from the game's existing vehicles) */
	TConstArrayView<const TCHAR*> CarLiftCars();
	/** A car's lift points measured from its mesh: its bounds and wheel sockets (if any) give the wheels' bottom and the axles, a trace
	 *  up from under it (its own collision) gives the sill height at each lift point. Lengths in metres in the car's frame (X along). */
	struct FCarFit { double Length = 0, Width = 0, Height = 0, WheelBottom = 0, SillOverWheels = 0, PointAlong = 0, PointAcross = 0; bool bSockets = false, bTraced = false, bAlongY = false; int32 Hits = 0, Points = 0; FString How; };
	/** The arm's reach to a lift point (a along the car, b across, from the lift's origin, metres): hypot(a - .19, 1.725 - b) (car_lift.json rule) */
	double CarLiftReach(double Along, double Across);

	/** MODELS5 ShopKit: the mop water's dirt (0 clean .. 1 dirty) for M_MopWater's Color (Night Shift's mop water; other modes clean) */
	void SetMopWater(float Dirt);

	/** MODELS5 IceBox: its two doors as the back rooms' fixtures (every mode uses those hooks): the door looked at (0 left, 1 right) within
	 *  reach, INDEX_NONE else; its prompt; open or shut it. IceFixtureBase + door is the fixture index the back rooms hand out. */
	inline constexpr int32 IceFixtureBase = 900;
	int32 IceDoorAtView(const FVector& EyeUE, const FVector& ForwardUE);
	FString IceDoorPrompt(int32 Door);
	bool UseIceDoor(int32 Door);

	/** S47StationLook::StepExposure's cooler glow factor (1: the material as imported), for the lift cooler's M_CoolerLit and the old part's */
	void SetCoolerGlow(float Factor);

	// ---- SIGNS-20261208 (wave 6) ----
	/** The pole sign's three prices (REGULAR, UNLEADED, DIESEL) in whole cents (the painted 9/10 follows), 1986, for a day
	 *  (Freeform, INVASION, Dead Air, County Desk: the world's day) or a night (Night Shift); the spring's slide, a step a week */
	void PoleSignPrices(int32 DayOrNight, bool bNightShift, int32 (&Cents)[3]);
	/** The price board's tiles for those cents: three rows of three characters (blank first under a dollar) */
	void PriceTiles(const int32 (&Cents)[3], FString (&Tiles)[3]);
	/** Whether a grid of rows (each row its places left to right) never reads 4 then 7 in a row nor 4 over 7 in a column */
	bool DigitsOk(const TArray<FString>& Grid);
	/** The letter board's three lines for a day or night (deadpan, English, 15 places each, centred) */
	void ReaderBoard(int32 DayOrNight, bool bNightShift, FString (&Lines)[3]);
	/** The board's lines as they stand in their 15 places (centred: (15 - length + 1) / 2 blanks first) */
	FString Centred(const FString& Line);
	/** The words the game says about the pole sign (the use and the look); the old sign's when StationSigns does not show */
	FString PoleSignUse();
	FString PoleSignLook();
	/** The pumps' use line: REGULAR's price as the pole sign has it today (89.9 before the import or with StationSigns off) */
	FString PumpsUse();
	/** The night window's pay sash: a knock raises it a hand's width for Seconds (Freeform's attendant); shut otherwise */
	void OpenPaySash(double Seconds);
	/** The sash's raise now (metres; 0 shut) */
	double PaySashRaise();
	/** The StoreFront parts with an M_StoreGlass slot as built now, and its old part when its M_GlassNight pane has no slot on the
	 *  stripped station to follow (L-12 mirrors them at night with the station's own glass) */
	void StoreGlassParts(TArray<UStaticMeshComponent*>& Out);
	/** pure: a neon sign shows when NeonSigns shows and, for a window sign, StoreFront shows too */
	bool NeonSignShows(bool bNeon, bool bWindow, bool bStoreFront);
	/** pure: the old pole sign's faces (gasSignFaces) and its red lights show exactly when the new pole sign does not */
	bool OldPoleShows(bool bStationSigns);
	/** The clock hand's turn about its local X for clockwise degrees from twelve (the tip from +Z toward -Y, the viewer's right) */
	FQuat NeonHandQuat(double ClockwiseDeg);
	/** -S47OneStationCheck: what the three wave-6 sets show now (their counts, prices, board), and what is wrong with them */
	void CheckSigns(TArray<FString>& Parts, TArray<FString>& Missing);

	/** The tube yaw: the fixture's +X (its wire stub) toward "+x", "-x", "+z" or "-z" (three metres) as Unreal degrees */
	double TubeYaw(const FString& Along, const FString& Stub);

	void Step(US47Main* M);
	/** LooksDev: the master on (1) or off (0); returns whether it is now on */
	bool Toggle();
	/** LooksDev: one object's switch on or off; returns whether it is now on */
	bool ToggleObject(EObject O);
	bool SelfTest(TArray<FString>& Lines);
}
