#pragma once

#include "CoreMinimal.h"

class US47Main;
struct FS47Cam;

// VISIBLE-GEAR-20261114 (Tom, 14 November: «Ikke lag hender, bare bruker objekter som synes»). No hands and no arms: what the player is
// using shows in the picture by itself, low at the side of the view, and only while it is in use. One small table says where each thing
// stands, and one rule says which of them is shown now:
//
//   left:  the walkie (being talked on, listened to, or held up), else the lamp (lit).
//   right: the thing in the hand (S47Handling: a stone, the coffee can, the mug, a cigarette, a carton or a crate), else the counter.
//   the counter goes to the left when the right is taken and the left is free; with both taken it is out of the picture.
//   the field camera raised hides what is on the right for as long as it is up (the lamp and the walkie stay).
//   in the truck nothing is held in the picture (the counter as before, lower left: it may come up by itself as it climbs).
//
// The places are three.js terms in the camera's own frame (metres to the side, down and forward, and a small turn), so that the counter
// (S47Happenings' PoseGeiger), the walkie (S47FieldRadio), the lamp (S47Flashlight) and the things in the hand (S47Handling) all ask
// the same table and never stand in each other's place. Freeform only; Story's picture is as it was.
namespace S47HeldView
{
	enum class ESlot : uint8 { None, Left, Right };
	enum class EGear : uint8 { Walkie, Lamp, Geiger, Stone, Can, Box, Crate, Cup, Cigarette, Count };

	struct FSpot
	{
		double Side = .17;     // metres from the middle of the view, toward the slot's side
		double Down = .21;     // metres under the eye
		double Forward = .45;  // metres in front of the eye
		double Pitch = 0, Yaw = 0, Roll = 0; // radians, three's YXZ, Yaw toward the middle of the view (mirrored on the right)
	};
	/** Where this thing stands when it is in the picture (the left side's numbers for the walkie and the lamp). */
	SIGNAL47_API const FSpot& Spot(EGear G);
	/** Its own side: the walkie and the lamp the left, the rest the right (the counter moves when the right is taken). */
	SIGNAL47_API ESlot Home(EGear G);

	/** What the player is using now. HandGear: Count for nothing in the hand. */
	struct FWants
	{
		bool bWalkie = false, bLamp = false, bGeiger = false;
		EGear HandGear = EGear::Count;
		bool bCamera = false, bDriving = false;
		bool bFreeform = true; // outside Freeform the picture is as it was: only the counter, lower left
		bool bScene = false;   // a cinematic, being taken, or not in play: nothing held in the picture
	};
	/** What is shown this frame, and where the counter is (None: not in the picture). */
	struct FFrame
	{
		bool bWalkie = false, bLamp = false, bHand = false;
		ESlot Geiger = ESlot::None;
	};
	SIGNAL47_API FFrame Resolve(const FWants& W);
	/** The world (three) point and turn of a thing on that side. */
	SIGNAL47_API FVector At(const FS47Cam& Cam, EGear G, ESlot Side);
	SIGNAL47_API FQuat Turn(const FS47Cam& Cam, EGear G, ESlot Side);
	/** What the game says the player is using now (Freeform; outside it, nothing). The counter is given by its owner. */
	SIGNAL47_API FWants Gather(const US47Main* M, bool bGeiger = false);
	/** Near a wall: At (three) brought back toward the eye so that it stays a few centimetres this side of what is between them.
	 *  False: too little room left for it (it is not drawn). bPulled: it had to come back. */
	SIGNAL47_API bool Fit(const US47Main* M, const FS47Cam& Cam, FVector& At, bool* bPulled = nullptr);
	/** Pure, for the test: how far along the way it may stand, metres, with a hit (Hit < 0: none) this far off; the least room. */
	SIGNAL47_API double FitDistance(double Want, double Hit);
	static constexpr double MinRoom = .14, WallGap = .04;
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
