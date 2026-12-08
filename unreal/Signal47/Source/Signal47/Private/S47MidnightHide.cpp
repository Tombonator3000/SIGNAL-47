#include "S47MidnightHide.h"
#include "S47MidnightBackrooms.h"
#include "HAL/IConsoleManager.h"

namespace
{
	TAutoConsoleVariable<int32> CVarCalicheHideRooms(TEXT("s47.caliche.HideRooms"),1,
		TEXT("Night Shift hunt: the washrooms latch, the hunter opens back-room doors, searches the hiding rooms and knocks at a latch (1). 0: d316."));
}

bool FS47MidnightHide::On() { return CVarCalicheHideRooms.GetValueOnGameThread()!=0; }

double FS47MidnightHide::TryChance(bool bInside,bool bQuiet,bool bSeenGoingIn)
{
	if(bSeenGoingIn) return SeenTry;
	if(!bInside) return EmptyTry;
	return bQuiet ? QuietTry : LoudTry;
}

double FS47MidnightHide::BreakChance(int32 Knocks,bool bInside,bool bQuiet,bool bSeenGoingIn)
{
	if(Knocks<KnocksBeforeBreak || !bInside) return 0.;
	if(bSeenGoingIn) return SeenBreak;
	return bQuiet ? QuietBreak : LoudBreak;
}

double FS47MidnightHide::QuietLatchedRisk()
{
	double Holds=1.;
	for(int32 K=1;K<=MaxKnocks;++K) Holds*=1.-BreakChance(K,true,true,false);
	return TryChance(true,true,false)*(1.-Holds);
}

void FS47MidnightHide::SelfTest(TFunctionRef<void(bool,const FString&)> Check)
{
	Check(TryChance(true,true,false)<TryChance(true,false,false) && TryChance(true,true,false)>0.,
		TEXT("hide rooms: crouched and still lowers the chance it tries the door, never to zero"));
	Check(TryChance(true,true,true)==1. && BreakChance(KnocksBeforeBreak,true,true,true)==1.,
		TEXT("hide rooms: running in while seen is no hiding (it tries, the latch gives at the third knock)"));
	Check(TryChance(false,true,false)>0. && TryChance(false,true,false)<1. && BreakChance(MaxKnocks,false,false,false)==0.,
		TEXT("hide rooms: empty rooms are sometimes searched, never forced"));
	Check(BreakChance(KnocksBeforeBreak-1,true,false,true)==0. && BreakChance(1,true,false,false)==0.,
		TEXT("hide rooms: the first knocks only knock (at least one knock is always heard first)"));
	Check(BreakChance(KnocksBeforeBreak,true,true,false)<BreakChance(KnocksBeforeBreak,true,false,false),
		TEXT("hide rooms: a still clerk holds the latch better than a moving one"));
	const double Risk=QuietLatchedRisk();
	Check(Risk>.05 && Risk<.5,FString::Printf(TEXT("hide rooms: a still clerk behind a latch is reached %.0f%% of visits (no guaranteed win, no guaranteed loss)"),100.*Risk));
	Check(GivesUp(MaxKnocks) && !GivesUp(MaxKnocks-1) && LongestHold()<18.,
		TEXT("hide rooms: a latch holds the hunter at most 8.5 s, shorter than the shortest hunt (18 s), so the timer still ends it"));
	Check(BreakStun>=1. && MaxChecksPerRoom>=1,TEXT("hide rooms: a forced latch gives the clerk a moment before it moves"));
	// The rooms themselves (S47MidnightBackrooms): who is inside, and the hunter's stands on either side of each door.
	using B=FS47MidnightBackrooms;
	FVector2D Out, In;
	bool Rooms=true;
	for(int32 Door:{0,1,6})
	{
		B::HunterStands(Door,Out,In);
		Rooms&=B::HideRoomAt(In)==Door && B::HideRoomAt(Out)==INDEX_NONE && IsHideRoom(Door) && B::Latchable(Door)==(Door!=6);
	}
	B::HunterStands(3,Out,In);
	Rooms&=B::HideRoomAt(Out)==INDEX_NONE && B::HideRoomAt(In)==INDEX_NONE && !IsHideRoom(3);
	Rooms&=B::HideRoomAt(FVector2D(7978.,2070.))==INDEX_NONE && B::HideRoomAt(FVector2D(7969.6,2068.9))==INDEX_NONE;
	Check(Rooms,TEXT("hide rooms: washroom 1, washroom 2 and the janitor closet hold their inside stands; hall, shop and the wall between do not"));
}
