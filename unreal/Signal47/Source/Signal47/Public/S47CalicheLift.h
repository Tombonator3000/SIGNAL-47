#pragma once

#include "CoreMinimal.h"

class AActor;
class UStaticMesh;
class UStaticMeshComponent;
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
namespace S47CalicheLift
{
	enum class EObject : uint8 { Checkout, Counter, Gondola, Cooler, Tubes, YardBin, Count };

	/** The switch's suffix (s47.look.GasModels.<Name>), the config's file name (Config/Props/caliche_lift/<Config>.json), the uasset folder. */
	const TCHAR* Name(EObject O);
	const TCHAR* ConfigName(EObject O);
	const TCHAR* Folder(EObject O);
	/** Counter, Gondola, Cooler and Tubes: baked into the station mesh, switched through the strip pass. */
	bool IsBaked(EObject O);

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
	/** S47MidnightBackrooms' choice of station mesh: the stripped variant when the master and at least one baked switch are on and
	 *  /Game/CalicheService/<Name>_Lift loads; otherwise Name unchanged. */
	FString StationMeshFor(const FString& Name);

	/** A lift uasset of the object's folder (/Game/CalicheService/Lift/<Folder>/<MeshName>), null when it is not imported */
	UStaticMesh* Mesh(EObject O, const TCHAR* MeshName);
	/** A code-made lift part: the mesh at its own pivot, at World (Unreal cm), no collision, its own materials; null when absent. */
	UStaticMeshComponent* MakePart(AActor* Owner, EObject O, const TCHAR* MeshName, const FTransform& World);
	/** Register an old part (shown while the object's lift is not) or a lift part (shown while it is); applied at once and whenever
	 *  that changes. For a baked object the code-made parts follow its stripped-station lift (the L-11 tags on the gondolas).
	 *  CounterRestY (three metres, 0: none): a Checkout lift part standing on the old counter top at that height, lowered onto the
	 *  modelled counter's top while Counter shows too. */
	void RegisterOld(EObject O, USceneComponent* C);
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

	/** S47StationLook::StepExposure's cooler glow factor (1: the material as imported), for the lift cooler's M_CoolerLit and the old part's */
	void SetCoolerGlow(float Factor);

	/** The tube yaw: the fixture's +X (its wire stub) toward "+x", "-x", "+z" or "-z" (three metres) as Unreal degrees */
	double TubeYaw(const FString& Along, const FString& Stub);

	void Step(US47Main* M);
	/** LooksDev: the master on (1) or off (0); returns whether it is now on */
	bool Toggle();
	bool SelfTest(TArray<FString>& Lines);
}
