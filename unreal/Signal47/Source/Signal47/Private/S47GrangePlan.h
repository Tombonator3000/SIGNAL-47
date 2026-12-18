#pragma once
// GRANGE-SITE-20261123: the Caliche Grange hall's plan as the game uses it (Tom 23 Nov: "skolen og Grange må få runder i blender").
// The numbers are the plan's (~/Assets/signal47-free/own/caliche_grange/src/grange_plan.py and room_graph.json; PLAN.md in
// ~/scratch-bm/refs/school-grange-20261123/grange): centimetres, X east (the front gable faces the highway), Y north, the hall's
// south-west outer corner at its floor. The site "grange" (S47TownSites.cpp) stands the model from /Game/Free/Town/caliche_grange
// when that is imported and s47.place.GrangeV2 is 1; its walker tables are the plan's (grange_plan.py --cpp). The self test
// (S47TownSites::SelfTest) and F10's "Grange hall (M4)" (S47TownDev.cpp) read the rooms, openings, hides and shots here.
// Data only: no world, nothing allocated.
#include "CoreMinimal.h"

namespace S47GrangePlan
{
	// A plan point (cm) in the site's metres (x east, z south): grange_plan.site_xz (the front wall, plan X 2100, at site x 12; the
	// door's axis, plan Y 390, on site z 0; round 3, 23 Nov: the hall grew 3 m backward and is 7.8 m wide, the front stays put).
	inline FVector2D SiteXZ(double PlanX, double PlanY) { return FVector2D(PlanX * .01 - 9.0, 3.9 - PlanY * .01); }
	constexpr double Yard = -.75;   // the land at the steps' feet, metres over the hall floor (Z_GRADE)

	// A room: its box (plan cm) and its floor (metres over the hall floor). Every one is a room to investigate with two ways out.
	struct FRoom { const TCHAR* Id; const TCHAR* Label; double X0, X1, Y0, Y1, Floor; };
	// An opening between two rooms or a room and the yard (room_graph.json's edges): its middle on its wall's centre line (plan cm),
	// the floor it opens from, its clear width (m); bAlongY: its wall runs along the plan's Y (stands at an X); a stair (S1, S2) is
	// the flight's middle (the flight runs along X from 400 to 540).
	enum class EOpen : uint8 { Door, Exit, Stair };
	struct FOpening { const TCHAR* Id; const TCHAR* A; const TCHAR* B; double X, Y, Floor, Width; bool bAlongY; EOpen Kind; };
	// A place to hide or break sight (room_graph.json's hides): plan cm, its floor (m), how one keeps there.
	struct FHide { const TCHAR* Id; const TCHAR* Room; double X, Y, Floor; const TCHAR* How; const TCHAR* What; };
	// A critic shot (grange_plan.SHOTS, PLAN.md section 6): the eye and what it looks at in the plan's metres, the eye's height over
	// the hall floor (0.85: a player standing on the land; 2.5: on the stage). bInside: in a room of the model.
	struct FShot { const TCHAR* Id; double EyeX, EyeY, EyeZ, AtX, AtY, AtZ; bool bInside; const TCHAR* What; };

	TConstArrayView<FRoom> Rooms();
	TConstArrayView<FOpening> Openings();
	TConstArrayView<FHide> Hides();
	TConstArrayView<FShot> Shots();
	// Where each exit's way out ends on the land (plan cm): E1's steps, E2's steps, E3's stair, E4's steps; and the ramp's foot.
	struct FFoot { const TCHAR* Id; double X, Y; };
	TConstArrayView<FFoot> Feet();
	// The building's own ground (the hall and the kitchen wing, plan cm): the yard's level is never reached inside it.
	struct FPlanBox { double X0, X1, Y0, Y1; };
	TConstArrayView<FPlanBox> Envelope();

	// The model's object path, and whether its package is in this build (FPackageName::DoesPackageExist).
	const TCHAR* ModelPath();
	bool ModelHere();
	// s47.place.GrangeV2: 1 the model where it is imported, 0 the box as before. Read once, when the town sites are first built.
	bool On();
	// Whether the site "grange" stands as its model this run (On() and ModelHere() when the sites were built).
	bool Chosen();
}
