#pragma once
#include "CoreMinimal.h"
class US47Main;
class FS47FreeformSession;
struct FS47Truck;

// ECON-FOLLOW-20261122 (TODO ECON-FOLLOW-20261109 points 3, 4 and 5; Tom «kjør på» 21 November; MASTER_PLAN_20261122 lane A1). Freeform
// only. Three of the economy's open questions, built as the recommended defaults (Tom confirms them on his question sheet), each behind
// its own switch back to the old behaviour, and woven into what is there:
//   the winch        s47.econ.FollowWinch. An electric winch on the front bumper, a dear truck upgrade at OPS from week 3 (the county's
//                    surplus sale, "truck_winch", $95: a careful week's whole saldo, two county tows). Stuck in sand or mud, the cargo
//                    rack's menu runs it: the cable out to a fence post or a rock, and the truck drags itself out in WinchMinutes, with no
//                    spade and no tow (FS47TruckCare::WinchOut; the dig's own grace after it). It is loud: heard out there as a crate set
//                    down hard is (S47Noise), and in the dark it adds to their attention. With the switch on, the stock tank on the old
//                    grade and the salt lick's trough (scenario K's water, FS47Pump) have churned mud round them that bogs the truck as the
//                    wash's sand does, drawn dark and wet (FS47TruckCare::MudAt).
//   the work lights  s47.econ.FollowWorkLights. Four flood lamps on the roll bar, a truck upgrade at OPS from week 2 ("truck_worklights",
//                    $35), switched in the cab (the work-lights key, S47Keys "worklights"). They light the ground all round the truck
//                    where it stands, driven or parked (FS47Truck::SetWorkLamps), and they count as being seen: in the dark their
//                    attention rises while they burn (WorkLightsPerSec, as the generator heard), the night's draws lean toward the lit truck
//                    as for the roof spotlight lit (RoofLitTonight), and a player standing in them is as plain to a visit's eyes as one
//                    with the lamp on (StandsLit).
//   the card's time  s47.econ.FollowCardTime. Each card's write-up at the desk takes CardMinutes of the night's clock besides the take
//                    itself (FS47FreeformSession::DeskWork), so that an evening at the desk is time not spent out on the land. Never the
//                    first shift's training card.
// Nothing new is saved: the kit is the session's by name (an older save has none, and one bought is kept with its switch off); the work
// lights' switch starts off in a new session.
namespace S47EconFollow
{
 inline constexpr int32 DefaultOn=1; // the three switches' default (the recommended answer; Tom's question sheet confirms it)
 SIGNAL47_API bool Winch();
 SIGNAL47_API bool WorkLights();
 SIGNAL47_API bool CardTime();
 struct SIGNAL47_API FTestHold{bool bW=true,bL=true,bC=true;explicit FTestHold(bool bWinch,bool bLights,bool bCard=true);~FTestHold();};
 // The winch: minutes of the clock it takes, how loud it is out there (S47Noise: heard ten metres times this), and their attention when
 // it is run in the dark.
 inline constexpr double WinchMinutes=6,WinchLoud=1.8,WinchAttention=2;
 // The work lights: their attention a second while they burn in the dark (the generator heard is .03), how far round the truck's middle
 // the ground is lit (a player within it stands plain to see), and how long they burn in the dark before the word is said, once a night.
 inline constexpr double WorkLightsPerSec=.02,WorkReach=9,WorkWordAfter=20;
 // The card's write-up at the desk.
 inline constexpr int32 CardMinutes=20;
 // The clock seconds a card's write-up takes (0: the switch off, or the first shift's training card or the tutorial's).
 SIGNAL47_API double CardDeskSeconds(bool bOn,bool bTraining);
 // The desk line's sentence for it (" Writing it up took 20 minutes at the desk; the clock says 23:40."), empty for none.
 SIGNAL47_API FString CardTimeLine(double Seconds,double ClockAfter);
 // The roof spotlight or the work lights were lit in the dark that night: the draws that lean toward a lit truck (FS47FarmSite's field
 // visit, the highway's light) read this.
 SIGNAL47_API bool RoofLitTonight(const FS47FreeformSession& F,int32 Night);
 // Feet (three-space) within WorkReach of where the lit truck stands (pure), and the same for the player's truck now.
 SIGNAL47_API bool InRing(const FVector& Truck,const FVector& Feet);
 SIGNAL47_API bool StandsLit(const US47Main* M,const FVector& Feet);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}

// The work lights' switch and what they do (S47EconFollow above). The session's (FS47FreeformSession::WorkLights).
class SIGNAL47_API FS47WorkLights
{
public:
 explicit FS47WorkLights(US47Main* Main):M(Main){}
 void Begin();
 void Stop();
 void Step(double Dt);
 // Bought, and the switch is on.
 bool Owned() const;
 // The work-lights key in the cab: on or off. False (and nothing done) out of the cab or without them.
 bool Toggle();
 bool On() const{return bOn;}
 bool Lit() const{return bOn&&Owned();}
 // They burned in the dark that night (FS47FreeformSession::NightOf): a lamp lit where the truck stood (LitAt), not the switch alone.
 bool LitTonight(int32 Night) const{return LitNight==Night;}
 // Where the truck whose lamps burn stands (three-space): false when none is lit here.
 bool LitAt(FVector& Out) const;
private:
 US47Main* M=nullptr;
 bool bOn=false,bTold=false;
 int32 LitNight=0,WordNight=0;
 double LitFor=0;
 FS47Truck* Active() const;
 void Fit(bool bLit);
};
