#pragma once
#include "CoreMinimal.h"

// s47.caliche.HideRooms (8 Dec): the washrooms, the janitor closet and the back rooms become places to hide from the hunt.
// The hunter (FState in S47MidnightStation.cpp) walks to their doors, opens shut doors, looks in, and at a latched washroom
// does what it does at a braced front door on a smaller scale: knocks, waits, tries again, and may force the latch.
// These are the pure decisions and every number. 0 keeps d316: closed back doors stop the hunter and nothing latches.
struct FS47MidnightHide
{
	// A latched washroom: knocks this far apart; the latch can give from the third knock; after the fifth it moves on.
	static constexpr double KnockGap=1.7;
	static constexpr int32 KnocksBeforeBreak=3, MaxKnocks=5;
	// Chance that it tries a shut hiding-room door: the clerk moving or standing inside, crouched and still inside, nobody inside.
	// Seen going in: it always tries, and a latch gives at the third knock ("running in while seen is no hiding at all").
	static constexpr double LoudTry=1., QuietTry=.40, EmptyTry=.55, SeenTry=1.;
	// Chance per knock (from the third) that the latch gives, with the clerk inside.
	static constexpr double LoudBreak=.60, QuietBreak=.22, SeenBreak=1.;
	// Crouched and slower than this (m/s) counts as still. Seen within SeenMemory seconds and this near the door counts as seen going in.
	static constexpr double StillPace=.30, SeenMemory=8., SeenNear=3.;
	// It stands at a door it passes by this long; after forcing a latch it needs BreakStun before it moves (the clerk's moment).
	static constexpr double ListenSeconds=1.2, BreakStun=1.8;
	// Each room is checked at most this often per hunt, and a blocked route asks for a door at most this often.
	static constexpr int32 MaxChecksPerRoom=2;
	static constexpr double WayRest=1.5;
	static bool On();
	static double TryChance(bool bInside,bool bQuiet,bool bSeenGoingIn);
	// 0 before KnocksBeforeBreak and with nobody inside.
	static double BreakChance(int32 Knocks,bool bInside,bool bQuiet,bool bSeenGoingIn);
	static bool GivesUp(int32 Knocks) { return Knocks>=MaxKnocks; }
	// The chance that a clerk who stays crouched and still behind a latch is reached at one visit (try, then any of the breaking knocks).
	static double QuietLatchedRisk();
	// The longest the hunter can be held at one latched door.
	static double LongestHold() { return MaxKnocks*KnockGap; }
	// The hiding rooms and the passages to them, in the order the patrol looks after reaching the till and the stockroom.
	static bool IsHideRoom(int32 Door) { return Door==0 || Door==1 || Door==6; }
	static void SelfTest(TFunctionRef<void(bool,const FString&)> Check);
};
