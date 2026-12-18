#pragma once

#include "CoreMinimal.h"

class US47Main;

// GAS-PHOTO-20261207 L-10 (LOOK-PLAN, night shift 7-8 Dec 2026; Tom's target_room and target_counter, the GPT 1986 pairs in
// scratch-bm/night-20261207/look/gpt): wear and grime at the Caliche gas station, each mark where a cause explains it. Inside: a
// traffic lane from the door along the front to the cooler and to the till, a worn spot where customers pay and where the clerk
// stands, dirt at the door threshold, dust along the skirting and under the gondolas' feet, mop water and kicks at the foot of the
// panelling, shoe scuffs on the counter's kick plinth, hand grime on the frame by the door, a water stain round the ceiling vent.
// Outside: sand on the step, refuse juice in front of the yard hopper, oil drips where cars stand at the pumps and at the island's
// foot, tyre darkening in the pump lanes.
//
// Nothing is imported. Floor, ground and ceiling marks are M_Fab1123_SurfaceDecal (the FAB pack's PBR deferred decal already in the
// package and used from code by S47FarmSite: colour x Tint x AO, roughness from its ORH map, a soft torn elliptical Region in world
// metres) fed with maps made here at run time (UTexture2D::CreateTransient: periodic value noise, scuff dashes and grit, a tiling
// 128 px tile; the placeholder rule: procedural code graphics); its region gives each mark its shape and its own soft, torn edge.
// Wall-foot dust, panelling grime and scuffs are the EastWing photo pass's decals (M_EW_FloorEdgeDust, M_EW_GrimeWallBase,
// M_EW_GrimeScuff, in Git and always cooked), placed with the same rotations as FS47EastWing::Grime. Every surface is found by a
// short trace at build (the floor, the ceiling, the wall's face) within a window round the authored height; no hit: the authored
// place. No mark is laid over a place where the Night Shift puts something on the floor to be picked up (cups, tokens, cartons,
// the parcel, the spill, the bin) or over the shop's light switch, and the outdoor oil keeps clear of the shift's own oil spill
// (KeepOuts; the self test checks every spot). The decals are shallow (10 to 15 cm), sort under other decals (-5), and NPC bodies
// do not take decals (s47.npc.NoDecals).
//
// Strength: s47.look.GasPhoto (the master, 0..1) times s47.look.GasPhoto.Grime (default 1), live: each decal's Opacity is its own
// times the strength; at 0 they are hidden, and nothing is made until the strength is first above 0 (0 from the start: exactly d314).
// Freeform and the Night Shift only; leaving either, or going from one to the other, or a new world or station, tears them down.
//
// The values are Config/Props/gas_grime.json (staged with Config/Props/*.json; every key optional: the code's defaults are the file's
// values), read once per world.
namespace S47StationGrime
{
	enum class EKind : uint8
	{
		Traffic,    // floor: feet wearing the wax off and greying the tiles (Fab1123 decal)
		Threshold,  // floor: heavier, browner grime inside the door
		Sand,       // ground: desert sand tracked onto the step
		Oil,        // ground: old oil soaked in, dark, a dull sheen
		Tyre,       // ground: tyre darkening in the pump lanes
		Water,      // ceiling: a water stain's tide ring (projected upward)
		Dust,       // floor strip along a wall or a gondola's foot (M_EW_FloorEdgeDust)
		WallBase,   // the panelling's foot (M_EW_GrimeWallBase)
		Scuff,      // a vertical face: shoe scuffs, hand grime (M_EW_GrimeScuff)
		Count
	};
	enum class EFace : uint8 { PosX, NegX, PosZ, NegZ, Count }; // toward the surface (three space: +Z is the engine's +Y)

	/** How a kind is drawn. Fab1123 kinds: Colour is the linear colour wanted (BaseColor x Tint x AO comes out at it on average);
	 *  EastWing kinds: Colour is a factor over the material's own Tint. Fade and Tear are fractions of the spot's smaller radius. */
	struct FKindLook
	{
		FLinearColor Colour = FLinearColor(.05f, .045f, .035f);
		double Opacity = 1, RoughScale = 1, RoughAdd = 0, Fade = .4, Tear = .2, SpanM = 1.6;
	};
	/** One mark. Three space, metres: At is (X, Z); Y the floor (or ceiling) height. Floor kinds: R = (along, across) radii of the
	 *  ellipse, Turn its angle in degrees from +X toward +Z. Wall kinds: At is a point on the surface's face, R = (half length, half
	 *  width) for Dust (the strip from the face into the room) or (half length, half height) for WallBase and Scuff, whose lower edge is
	 *  Lift above the floor; Face points toward the surface. Window: how far a trace may move the surface; bMustSnap: skip without one. */
	struct FSpot
	{
		FString Id;
		EKind Kind = EKind::Traffic;
		FVector2D At = FVector2D::ZeroVector;
		double Y = 0;
		FVector2D R = FVector2D(.5, .5);
		double Turn = 0;
		EFace Face = EFace::PosX;
		double Lift = 0, Opacity = .5;
		bool bOutside = false;
		double Window = .12;
		bool bMustSnap = false;
		FString Cause;
	};
	struct FConfig
	{
		FKindLook Kinds[int32(EKind::Count)];
		TArray<FSpot> Spots;
		static FConfig Defaults();
	};
	/** Something the Night Shift puts where a player picks it up or uses it (three space X, Y, Z) and how far a mark keeps from it. */
	struct FKeep { const TCHAR* Name; FVector At; double Radius; };
	TArrayView<const FKeep> KeepOuts();

	/** Every frame (after S47StationExterior::Step): build, show, hide or tear down. */
	void Step(US47Main* M);

	/** gas_grime.json over the defaults. False when the file does not read (Out: the defaults). */
	bool ReadFile(FConfig& Out, FString* Error = nullptr);

	/** Strength now, 0..1: s47.look.GasPhoto times s47.look.GasPhoto.Grime. Pure form for the self test (NaN, out of range: clamped). */
	double Strength();
	double StrengthOf(float Master, float Grime);
	/** F10: .Grime flipped between 0 and 1; true when now on. Nothing saved. */
	bool Toggle();

	/** Pure names. */
	const TCHAR* KindName(EKind K);
	const TCHAR* FaceName(EFace F);
	bool IsFab(EKind K);       // drawn with M_Fab1123_SurfaceDecal
	bool IsWall(EKind K);      // placed against a vertical face (WallBase, Scuff) or along one (Dust)

	/** Pure: does the spot's footprint (its ellipse or strip and its decal box's depth, Tear added) come within Keep.Radius of Keep.At? */
	bool Conflicts(const FSpot& S, const FKindLook& L, const FKeep& Keep);
	/** Pure: the spot's decal box: centre (engine cm), rotation, half size (cm). bSnapped: the surface was found (shallower box). */
	void Box(const FSpot& S, const FKindLook& L, bool bSnapped, FVector& OutCentre, FRotator& OutRotation, FVector& OutHalf);
	/** Pure: Fab1123's Origin (a corner of the map's tile under the spot, world metres) and Region (the centre from Origin, the radii). */
	void Region(const FSpot& S, const FKindLook& L, FLinearColor& OutOrigin, FLinearColor& OutRegion);
	/** Pure: the grime maps, N x N, tiling: colour (sRGB, alpha the dirt) and ORH (AO, roughness, 0). Deterministic for a seed. */
	void GrimeMaps(int32 N, uint32 Seed, TArray<FColor>& OutColour, TArray<FColor>& OutOrh);
	/** Pure: the colour map's mean linear colour and the ORH map's mean AO. */
	void MapMeans(const TArray<FColor>& Colour, const TArray<FColor>& Orh, FLinearColor& OutColour, double& OutAO);
	/** Pure: the Tint that brings a map of these means to Want (per channel Want / (Mean x AO)), clamped 0..12. */
	FLinearColor TintFor(const FLinearColor& Want, const FLinearColor& Mean, double MeanAO);

	/** Defaults and file in range and clear of every keep-out; the pure mappings; the maps tile and never go black. */
	bool SelfTest(TArray<FString>& Lines);
}
