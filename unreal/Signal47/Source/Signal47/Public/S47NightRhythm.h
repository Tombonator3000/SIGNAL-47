#pragma once
#include "CoreMinimal.h"
#include "S47NightTiers.h"

// Freeform only (Tom, 7 November): the evening is work, the small hours are theirs. When they come is its own thing each
// night: drawn from the game's seed, so a Continue never rerolls it, and growing with the nights played. Pure: no world,
// no global dice. Numbers chosen for feel, for Tom to judge at the wheel.
struct SIGNAL47_API FS47NightRhythm
{
 static constexpr double EarliestHour=1,LatestHour=3,EndHour=6;
 static uint32 Mix(uint32 V){V^=V>>16;V*=0x7feb352du;V^=V>>15;V*=0x846ca68bu;return V^(V>>16);}
 // 0 to 1, always the same for this game, night and purpose.
 static float Roll(int32 Seed,int32 Night,uint32 Salt){return float(Mix(uint32(Seed)^Mix(uint32(Night)+0x4e495445u)^Mix(Salt))%100000u)/100000.f;}
 // 0 on the first night, about .33 on the third, .75 on the eighth. It only ever grows.
 static double Growth(int32 Night){return 1.-FMath::Exp(-FMath::Max(0,Night-1)/5.);}
 // Fully calm: no bodies, no lights, no second calls that lead anywhere. Never two running, none before the third night.
 // TOM-1127-23 (review): a fixed big night (s47.story.BigNightFixed: 13, 16, 25) is never calm (BigFixedNotCalm, S47BigNight.cpp).
 static bool Quiet(int32 Seed,int32 Night){return RawQuiet(Seed,Night)&&!RawQuiet(Seed,Night-1)&&!BigFixedNotCalm(Night);}
 static bool BigFixedNotCalm(int32 Night);
 // Hours past midnight when bodies can start: late at first, earlier as the nights go on, and earlier for someone already taken.
 // Never before the night's full tier (S47NightTiers, Tom 9 November): two in the morning, one in the fourth week.
 static double StartHour(int32 Seed,int32 Night,int32 TimesTaken=0)
 {
  const double Base=FMath::Lerp(3.,1.25,Growth(Night))+(Roll(Seed,Night,0x53544152u)-.5)*1.;
  return FMath::Clamp(Base-FMath::Min(1.,.25*FMath::Max(0,TimesTaken)),FMath::Max(EarliestHour,S47NightTiers::FullClockHour(Night)),LatestHour);
 }
 static bool BodyHours(int32 Seed,int32 Night,double HourOfDay,int32 TimesTaken=0)
 {return !Quiet(Seed,Night)&&HourOfDay>=StartHour(Seed,Night,TimesTaken)&&HourOfDay<EndHour;}
 // Whatever comes to marks left behind, and to someone on foot in the open: these grow too, slowly.
 static float VisitChance(int32 Night){return float(FMath::Lerp(.45,.8,Growth(Night)));}
 // Out on foot in the open (FS47FarmSite::FieldChanceFor adds to it for each night out there that came to nothing): from about
 // three in ten on the second night. Tom, 8 November: about every second or third night out there, never the first.
 static float FieldChance(int32 Night){return float(FMath::Lerp(.25,.5,Growth(Night)));}
 static double Threat(int32 Night){return FMath::Lerp(.75,1.25,Growth(Night));}
 // A day the array's ordinary service need comes up: no longer every third. About one day in three, one in seven with the
 // relay reserve; never two running, never the first day. The hour is its own draw, from ten until four.
 static bool FaultDay(int32 Seed,int32 Day,bool bReserve){return RawFault(Seed,Day,bReserve)&&!RawFault(Seed,Day-1,bReserve);}
 static double FaultHour(int32 Seed,int32 Day){return 10.+6.*Roll(Seed,Day,0x48524c59u);}
 // The share of nights the seed's roll makes calm (before the never-two-running rule): .3 falling to .15; HORROR-MORE-20261130
 // (s47.horror.Calm 1, Tom 30 Nov: too boring) .15 falling to .10. Pure with bFewer; QuietShare reads the switch.
 static double QuietShareWith(bool bFewer,int32 Night){return bFewer?FMath::Lerp(.15,.10,Growth(Night)):FMath::Lerp(.3,.15,Growth(Night));}
 static bool FewerCalm();
 static double QuietShare(int32 Night){return QuietShareWith(FewerCalm(),Night);}
 static bool RawQuietWith(bool bFewer,int32 Seed,int32 Night){return Night>=3&&Roll(Seed,Night,0x51554945u)<float(QuietShareWith(bFewer,Night));}
 static bool SelfTest(TArray<FString>& Lines);
private:
 static bool RawQuiet(int32 Seed,int32 Night){return RawQuietWith(FewerCalm(),Seed,Night);}
 static bool RawFault(int32 Seed,int32 Day,bool bReserve){return Day>=2&&Roll(Seed,Day,0x4641554cu)<(bReserve?.18f:.42f);}
};
