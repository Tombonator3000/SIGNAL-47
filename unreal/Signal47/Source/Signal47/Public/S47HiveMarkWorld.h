#pragma once
#include "CoreMinimal.h"

class US47Main;

// HIVE-MARK2-20261203 (s47.hive.MarkWorld; TOTAL-PAKKE.md 2.4 F, week 4: «tegningen er kartet»): the one channel of the mark that needs a
// step of its own. Once in a game, in week 4 (nights 22-27), from 23:00 while the player is out on the land, four pencil marks are on the
// notebook's map in the player's own hand (FS47Places' own marks, numbered as theirs are): three at places of the land they stood at in
// the last seven nights (S47Hive's place ledger), the fourth at tonight's lure place, else where the player stands now. Nothing says it;
// they can rub them out as their own. Kept once a game in the save (FS47Attention's said key "hivemark:map").
namespace S47HiveMarkWorld
{
	// Every frame in Freeform (S47UfoTropes::Step calls it).
	SIGNAL47_API void Step(US47Main* M, double Dt);
	// Pure: of candidate places (road-local, the night last there), the three most recent within Week nights of Night (none before
	// Night - 6), each at least ApartM from the others and from the fourth (Fourth). False: fewer than three.
	inline constexpr double ApartM = 120.;
	struct FPlace { FVector2D At = FVector2D::ZeroVector; int32 Night = 0; };
	SIGNAL47_API bool Pick(const TArray<FPlace>& In, int32 Night, const FVector2D& Fourth, FVector2D (&Out)[3]);
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
