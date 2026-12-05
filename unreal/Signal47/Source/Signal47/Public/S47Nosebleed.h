#pragma once
#include "CoreMinimal.h"

// N-73 (s47.body.Nosebleed, on): the body remembers the meeting. For three nights after being taken the nose bleeds again, once a night,
// when something really comes near: a figure seen within 25 m (S47Gaze, verdict seen), or strange lights within their ReactRange
// (FS47StrangeSound::React). It is a field record of its own ("bleed-<day>-<clock>", the taking's own blood line, nothing new said), the
// blood can be sampled for an hour (S47Samples::BleedFor) and read at the bench, and it pays under the taking's own evidence key, so
// never twice. The notebook shows small rust drops on the open page for two nights (S47NbUnease). It only reads what already comes
// near; it makes nothing come near, so near contact stays as rare as it was (before 22:00, before night 5). 0: nothing is kept or drawn.
namespace S47Nosebleed
{
	SIGNAL47_API bool On();
	inline constexpr int32 NightsAfter = 3;       // the nights after the taking's own that it bleeds
	inline constexpr double NearM = 25.;          // a seen figure this close
	inline constexpr double BleedFor = 3600.;     // how long after the bleed the blood is still under the nose
	inline const TCHAR* Prefix() { return TEXT("bleed-"); }
	inline FString Key(int32 Day, double Clock) { return FString::Printf(TEXT("bleed-%d-%d"), Day, int32(Clock)); }
	inline bool IsKey(const FString& Key) { return Key.StartsWith(TEXT("bleed-")); }
	// The clock a key was made at (-1: not a key).
	SIGNAL47_API double ClockOf(const FString& Key);
	// The taking's own blood line, kept as it is (FS47Taken's mark): the sample system finds the blood by it.
	SIGNAL47_API FString Line();
	// Pure: a bleed is due on Night, taken on TakenNight (0 never), something near now, none yet tonight.
	inline bool BleedDue(int32 TakenNight, int32 Night, bool bNearNow, bool bBledTonight)
	{
		return TakenNight > 0 && Night > TakenNight && Night <= TakenNight + NightsAfter && bNearNow && !bBledTonight;
	}
	// Pure: a watched thing that counts as a figure near (kind as S47Gaze names it, seen, metres).
	inline bool NearFigure(const FString& Kind, bool bSeen, double DistM)
	{
		return bSeen && (Kind == TEXT("figure") || Kind == TEXT("cryptid")) && DistM >= 0. && DistM <= NearM;
	}
	// Pure: the notebook shows drops for the bleed nights of tonight and last night only.
	inline bool Shown(int32 BleedNight, int32 NightNow) { return BleedNight > 0 && BleedNight <= NightNow && BleedNight >= NightNow - 1; }
	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
