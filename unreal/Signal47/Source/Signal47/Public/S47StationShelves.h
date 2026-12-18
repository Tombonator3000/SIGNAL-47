#pragma once

#include "CoreMinimal.h"

class US47Main;

// GAS-PHOTO-20261207, LOOK-PLAN L-11 (the shelves look used, Tom's target_room against kjoel/reol-gang): the Caliche shop's sales
// floor stops looking sterile. What is on the shelves is baked into the station mesh (gas_station_Station, and in Night Shift
// SM_CalicheBackyard from Tools/calicheservice/prepare_backyard.py): about 2,400 isolated M_Goods boxes plus cans and packs on the
// M_ShelfCream decks, one static mesh, so no baked package can be moved, turned or taken away at run time. What can be done without
// touching gameplay is added here, decoration only, with no collision and nothing any system counts or picks:
//   tags     small paper price tags along the decks' price channels (M_Channel), each a little crooked: a seeded roll, yaw and drop,
//            some missing, one in twenty hanging by a corner, one in eight a yellow sale tag; two instanced cubes for all of them;
//   loose    single packages from the game's own sale products (SM_CalicheGoods_*, the printed SKU) left in the gaps the bake already
//            has: knocked over, on their side, leaning on the neighbour, pulled to the edge and turned; never the three stock lines
//            (cola, chile crackers, AA batteries) and never at the stock display;
//   cartons  overstock: closed taped cartons on the gondola tops beside the baked ones (instanced cubes, M_Cardboard and M_Tape).
// Every position comes from the station's glTF (decks, channels and the goods' gaps), in the model's own metres, in
// Config/Props/gas_shop_photo.json "shelves"; nothing is placed within keep_clear of the Night Shift marks (the stock display, the
// tokens, the litter, the reserve bin, the fleet case). A per-package jitter, gaps and pulled facings in the baked rows need a
// re-bake (see the report of 7 Dec and prepare_backyard.py).
//
// Switch: s47.look.GasPhoto (the plan's master) times s47.look.GasPhoto.Shelves, live. Built the first time it is on (never while
// it has only been 0: the shop exactly as d312), hidden at 0. Freeform and Night Shift. Called every frame after the station look.
namespace S47StationShelves
{
	/** A price channel at a deck's front: from A to B (model metres: x, height, z; the tags' centre line), N its outward normal (x, z). */
	struct FRun { FVector A = FVector::ZeroVector, B = FVector::ZeroVector; FVector2D N = FVector2D(0, -1); };
	/** A loose package: the sale product's name (S47Products), At the deck's front edge at the gap's centre (model metres, the deck's
	 *  top as height), N the deck's outward normal; Yaw turns it on the deck, Tilt tips it back (90: lying on its back, the print up),
	 *  Lean against a neighbour (degrees); its box's front Inset metres behind the edge; RoomCm the gap's width along the deck. */
	struct FLoose
	{
		FString Product;
		FVector At = FVector::ZeroVector;
		FVector2D N = FVector2D(0, -1);
		double Yaw = 0, Tilt = 0, Lean = 0, Inset = .005, RoomCm = 0;
	};
	/** An overstock carton: its bottom centre (model metres), its size (cm: along x, along z, height) and yaw (degrees). */
	struct FCarton { FVector At = FVector::ZeroVector; FVector SizeCm = FVector(30, 30, 20); double Yaw = 0; };
	/** A Night Shift mark to keep clear: world metres (x, z) and a radius. */
	struct FKeep { FString Name; FVector2D At = FVector2D::ZeroVector; double R = .45; };
	struct FTagLook
	{
		FVector SizeCm = FVector(3.8, 2.4, .15);   // width, height, thickness
		double Spacing = .22, SpacingJitter = .35, Skip = .14, RollDeg = 4, YawDeg = 2.5, HangShare = .05, HangDeg = 13, DropCm = .3, YellowShare = .12;
		FString Paper = TEXT("/Game/ArchiveProps/Materials/M_ArchiveProps_Paper");
		FString Yellow = TEXT("/Game/Free/Town/gas_station/Materials/M_NewsYellow");
	};
	struct FConfig
	{
		FVector Pivot = FVector(7983.3441, 3.94, 2064.9075); // town.json gasStation "at"
		int32 Seed = 1986;
		FTagLook Tags;
		TArray<FRun> Runs;
		TArray<FLoose> Loose;
		FString CartonMaterial = TEXT("/Game/Free/Town/gas_station/Materials/M_Cardboard");
		FString TapeMaterial = TEXT("/Game/Free/Town/gas_station/Materials/M_Tape");
		TArray<FCarton> Cartons;
		TArray<FKeep> Keep;
		/** The marks only (the placements are the file's: without it nothing is placed). */
		static FConfig Defaults();
	};
	/** Config/Props/gas_shop_photo.json "shelves" (and "pivot") over the defaults; false (Out the defaults) when missing or broken. */
	bool ReadFile(FConfig& Out, FString* Error = nullptr);

	/** The drawn strength from the two switches' values (NaN or out of range clamped to 0..1). */
	double StrengthOf(float Master, float Shelves);
	double Strength();

	/** One tag along a run: its distance from A (m), roll and yaw (degrees), drop (m, down), how far off the channel (m), colour. */
	struct FTag { double T = 0, Roll = 0, Yaw = 0, Drop = 0, Out = 0; bool bYellow = false; };
	/** The tags along run RunIndex of length Length (m): the same every run of the game for the same seed; none nearer an end than
	 *  half a tag. */
	void TagsAlong(const FConfig& C, int32 RunIndex, double Length, TArray<FTag>& Out);
	/** A package's rotation: its print (the sale meshes face local -Y) toward N (x, z) turned by Yaw, tipped back by Tilt (its top
	 *  away from the aisle), leaning sideways by Lean (degrees). */
	FQuat PoseOf(const FVector2D& N, double Yaw, double Tilt, double Lean);
	/** Where a component goes (cm) so that its rotated box (LocalCentre and LocalHalf: the mesh's box after the component's scale)
	 *  stands on the deck: its world box's bottom at Front.Z, centred on Front along the deck, its face toward NUE (axis-aligned)
	 *  InsetCm behind Front. HalfOut: the world box's half extents. */
	FVector PlaceOnDeck(const FQuat& Q, const FVector& LocalCentre, const FVector& LocalHalf, const FVector& Front, const FVector& NUE, double InsetCm, FVector* HalfOut = nullptr);

	void Step(US47Main* M);
	/** F10: s47.look.GasPhoto.Shelves 1 <-> 0; true when now on. */
	bool Toggle();
	/** The pure parts: the switches, the tags' jitter (deterministic, in its bounds), the poses, the placement on a deck, and the
	 *  file: every run, package and carton clear of the Night Shift marks, every package one of the sale products other than the
	 *  three stock lines and fitting its gap. */
	bool SelfTest(TArray<FString>& Lines);
}
