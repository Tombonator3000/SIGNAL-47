#pragma once

#include "CoreMinimal.h"
#include "S47TownMap.h"

class AS47Web;
namespace S47TownKit { struct FKitDraw; }

// PCG-CALICHE-20261123, the facade grammar tool (Docs/Design/World/PCG_Caliche/PLAN.md, stage S47TownMap::Facade). Each map building's
// footprint edges, floor by floor, are filled from a grammar such as "[Corner][Wall|Win]*[Door][Wall|Win]*[Corner]" (the idea of
// PCGSubdivideSpline and PCGSelectGrammar, in C++): a [..] is one module, "|" a choice, "*" as many as fit. The map's doors on an edge
// are placed where the map says ("at" along the edge) and the repeating modules between them fill the rest, stretched to whole ones.
// Upper floors put windows where the ground floor has doors. A fixed seed per building id picks the windows and the wear.
//   adobe   (style kind "adobe"): thick walls, vigas (beam ends) under the roof, canales (spouts) through the parapet, a stepped parapet.
//   stucco  (style kind "stucco"): thinner walls, plaster panels a shade apart, a cornice and a base band.
// Modules: Corner, Wall, Win (Window), Door, Buttress. A Buttress is an end module like Corner, ButtressW wide (style "buttress_w"),
// with a battered mass stood out of the face ButtressOut metres (style "buttress_out") up to most of the wall's height: the adobe
// church's buttress. Its mass is a collider (it holds the walker) and is drawn as boxes, or SM_TK_Buttress where the build has it.
// Every building stands on its level (LevelY of "on", or the highest ground under it), on a plinth; its inside floor, its walls (with
// the doorways open) and its doors go into the plan: each door a plan door with a door-state collider (S47TownKit::SetOpen), a link to
// its front and the place's hides ("hides": inside_back, inside_corner, behind; else the middle). A building with "remodel" draws
// nothing of its own and hands its inside to that existing TownRemodel contract (Config/TownRemodel/<id>.json): no standing building
// is changed (the fixed rule). Boxes always; a module's own mesh /Game/Free/TownKit/SM_TK_<Module> only where this build has it.
namespace S47TownFacade
{
	enum class EModule : uint8 { Corner, Wall, Win, Door, Buttress };
	SIGNAL47_API const TCHAR* ModuleName(EModule M);

	/** One grammar term: one module of these choices, or as many as fit (bRepeat). */
	struct FTerm
	{
		TArray<EModule, TInlineAllocator<4>> Choices;
		bool bRepeat = false;
		bool HasDoor() const { return Choices.Contains(EModule::Door); }
	};
	/** "[Corner][Wall|Win]*[Door][Wall|Win]*[Corner]" into terms (spaces ignored, names any case, "Window" = "Win"; the modules
	 *  Corner, Wall, Win, Door, Buttress; Tools/townmap/check_map.py knows the same names). False and Err
	 *  on an unknown name, an unclosed bracket, an empty term or a stray character. */
	SIGNAL47_API bool Parse(const FString& Grammar, TArray<FTerm>& Out, FString& Err);
	/** The default grammar ("[Corner][Wall|Win]*[Door][Wall|Win]*[Corner]"). */
	SIGNAL47_API const TCHAR* DefaultGrammar();

	/** What one edge of one floor is filled with. */
	struct FEdgeIn
	{
		double Length = 0;
		double ModuleW = 1.6, CornerW = 0.6;
		double ButtressW = 0;            // a [Buttress]'s width (0: CornerW)
		TArray<double> DoorAt;           // metres along the edge to each door's middle (any order)
		TArray<double> DoorW;            // each door's slot width (the opening plus its frame)
		bool bDoorsAsWindows = false;    // an upper floor: a window where the door is below
		double WinShare = 0.5;           // the chance a [Wall|Win] choice is a window
		uint32 Seed = 0;
	};
	struct FSlot
	{
		EModule Kind = EModule::Wall;
		double S0 = 0, S1 = 0;
		int32 Door = -1;                 // the index into FEdgeIn::DoorAt for a door (or the window over it)
	};
	/** The expansion: the slots cover [0, Length] in order, without gaps or overlaps. Doors: the map's, at their places (a door term
	 *  with no door left is dropped; more doors than door terms repeat the repeating terms after the last door term between them; a
	 *  grammar without a door term gets one after its first repeating term). False and Err when it cannot (a door off the edge or on
	 *  another door; it is left out and the rest still fills). Fixed modules shrink to fit a short edge. */
	SIGNAL47_API bool Expand(const TArray<FTerm>& Terms, const FEdgeIn& In, TArray<FSlot>& Out, FString& Err);

	/** A building style's measures (styles.json "buildings/<style>" overrides them by name). */
	struct FStyle
	{
		FString Id = TEXT("adobe_flat"), Kind = TEXT("adobe"), Grammar;
		double FloorH = 3.0, WallT = 0.45, ModuleW = 1.6, CornerW = 0.6, WinW = 0.9, WinH = 1.1, Sill = 0.9, DoorH = 2.15;
		double Parapet = 0.6, Plinth = 0.25, WinShare = 0.55, VigaStep = 0.9;
		double ButtressW = 1.0, ButtressOut = 0.9;   // a [Buttress]: its width along the wall and how far its foot stands out of the face
		double BellGable = 0;   // PCG-LOOK2-20261124: styles.json "bell_gable" 1: an adobe bell gable (espadana) over the front parapet, its bell in the opening
		uint32 Wall = 0xb08a68, Trim = 0x5a4632, Glass = 0x1c2226, Plinth_ = 0x8d7357, Roof = 0x7c6a58, Door = 0x5d4a37;
		bool Adobe() const { return Kind == TEXT("adobe"); }
	};
	SIGNAL47_API FStyle Style(const FS47TownPlan& Plan, const FString& StyleId);

	/** One building into the plan (floors, colliders, zones, doors, links, hides) and its modules into Draw (may be null). False: the
	 *  building fails (a footprint of fewer than three points or crossing itself, a bad grammar, a remodel contract not there). */
	SIGNAL47_API bool BuildBuilding(FS47TownPlan& Plan, const FS47MapBuilding& B, S47TownKit::FKitDraw* Draw);
	/** PCG-LOOK-20261123: the parts BuildBuilding added to Draw (Boxes[From..], Leaves[LeafFrom..]) dressed in the style's world-aligned
	 *  surfaces (S47TownKit::SurfaceOf): "surface" on the walls, corners, buttresses, parapets, plinth and stoops (one tint per building,
	 *  a little apart per id; the splash band from where it stands), "roof_surface" (else "surface") on the roof, "trim_surface" on the
	 *  lintels, sills, vigas, canales, cornice, boards and door leaves. Glass and the inside floor keep their colours. Returns how many. */
	SIGNAL47_API int32 DressBuilding(const FS47TownPlan& Plan, const FS47MapBuilding& B, S47TownKit::FKitDraw& Draw, int32 From, int32 LeafFrom);
	/** The tool (registered at S47TownMap::Facade): every map building, then the draw. */
	SIGNAL47_API bool Run(FS47TownPlan& Plan, AS47Web* Web);

	/** Self-test: the grammar parser, the expansion (doors placed, slots contiguous, the seed fixed), a building on a sloped test
	 *  ground. Lines "PASS townfacade: ..." / "FAIL ...". Needs neither the switch, meshes nor a world. Console
	 *  s47.townmap.SelfTestFacade; automation S47.TownMap.Facade. */
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
