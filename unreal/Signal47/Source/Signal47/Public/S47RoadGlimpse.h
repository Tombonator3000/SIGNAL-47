#pragma once
#include "CoreMinimal.h"

// GLIMPSE-ROAD-20261109 (Tom, 9 November; the glimpse tier of S47NightTiers, midnight to two, from eleven in the fourth week): at the
// wheel at night, something crosses the highway far ahead in the lights, 60 to 120 m off, and is gone before the truck comes up: a
// tall thin figure, or something low that goes on four. Never near, never contact. Some nights it leaves prints on the shoulder, there
// to be found the next day. Rare: director.json's "road_glimpse" (tier glimpse, min_nights_between 7: at most once a week), and every
// choice from the game's seed. FS47Happenings draws it and moves it; this is the pure part: the plan, the crossing, the words.
//
// The bodies are the ones there are (Tom: reuse first): his Cosmic and Nordic (S47TripoNew) when this build has them, else the tall
// TripoNPC figure that stands in for them; on four, the TripoNPC crawler. Zet is humour and stays in the humorous events. Neither the
// Nordic (a man's eyes) nor the Cosmic (no face) has the eye's dot (S47EyeGlint), until Tom says otherwise.
// AGENDA2-20261124 (Tom: «krabben og crawleren er egentlig samme romvesen»): the crawler is the crab, the crew's tool, seen at work: its
// card is the crab's (S47AlienProfile::OfFigure), the agenda's phase weights its crossing with the crew's (S47AlienAgenda::CrabLowShare),
// and once the crew has gone (nights 31-35) the crossing is the shade's, a cryptid's. s47.alien.Agenda 0: as before.
namespace S47RoadGlimpse
{
 enum class EBody : uint8 { Tall, Low };
 struct FPlan
 {
  FString Id;            // the body: cosmic, nordic, tall (the stand-in), shadow, crawler (PathOf); empty: none in this build
  EBody Body=EBody::Tall;
  double AheadM=90;      // how far ahead of the truck it crosses, FromM to ToM
  double Side=1;         // the shoulder it comes from as the driver sees it: +1 the right, -1 the left
  bool bLooks=false;     // the tall one stops a moment on the crown of the road, turned to the lights
  bool bTracks=false;    // it leaves prints on the far shoulder
  // SCEN-CATTLEGUARD-20261121 (S47CattleGuard.h): its crossing's time against its usual (1: as before). The scenario at the cattle
  // guard has the low one cross slower and stop low on the crown (bLooks), so that it is long enough in the lights for a photograph.
  double Slow=1;
 // SCEN-READABLE-20261121 (Tom, 21 November: the crossing was a faint shape far off, «A deer. It was a deer.»): the cattle guard's
 // runs out keeping pace with the truck PaceM ahead (0: it does not), in the near throw of the lights, to the crown; there it stops
 // and turns to the truck for Look seconds (below 0: LookSeconds), and goes off the far shoulder Bolt times as fast as it came.
 double PaceM=0,Look=-1,Bolt=1;
 };
 inline constexpr double FromM=60,ToM=120;
 // Gone once the truck is this near, wherever it is in its crossing: never near.
 inline constexpr double GoneWithinM=45;
 // From this far out on one side of the centre line to as far on the other (road-local metres).
 inline constexpr double EdgeM=12;
 // The truck's lights at their far reach, narrow (the near throw is FS47Happenings::LitBy's, 80 m and 24 degrees).
 inline constexpr double BeamFarM=125,BeamFarDeg=14;
 // The asset of a body id; null for one that is not a body here.
 SIGNAL47_API const TCHAR* PathOf(const FString& Id);
 // SHADE-NEW-20261203 (s47.cryptid.NewShade, 1 by default): the shade's body (the shade prop and the shadow crossing) is Tom's V2
 // Shadow Man (Docs/Design/World/ShadowMan, Tools/shadenew), matte charcoal of its own; 0, or a build without it, the old TripoNPC
 // figure painted near black as before. The hairy one's stand-in (S47Hap::HairyStandIn) keeps the old figure either way.
 inline const TCHAR* const OldShadePath=TEXT("/Game/Licensed/TripoNPC/SM_Tripo_shadow_man.SM_Tripo_shadow_man");
 inline const TCHAR* const NewShadePath=TEXT("/Game/Licensed/TripoNPC/SM_Tripo_shadow_man_v2.SM_Tripo_shadow_man_v2");
 SIGNAL47_API bool NewShadeOn();
 // The pure choice: the new body when wanted and Have it, else the old one (whether or not Have it: the caller asks Have again).
 SIGNAL47_API const TCHAR* ShadePathFor(bool bWantNew,TFunctionRef<bool(const TCHAR*)> Have);
 // The shade's body in this build and by the cvar (PathOf("shadow")).
 SIGNAL47_API const TCHAR* ShadePath();
 // Whether a body path is the old painted one (it takes the near-black paint; the new one keeps its own material).
 inline bool IsOldShade(const TCHAR* Path){return Path&&FCString::Strcmp(Path,OldShadePath)==0;}
 // From the seed and the night (and the truck's speed, so that it is off the road before the truck can come up): which body, from
 // which side, how far ahead. Want: "tall" or "low" or a body id (F10); empty: the seed's. Have: whether an asset is in this build.
 SIGNAL47_API FPlan PlanFor(int32 Seed,int32 Night,double TruckSpeed,TFunctionRef<bool(const TCHAR*)> Have,const FString& Want=FString());
 // Seconds from one side to the other, with the stop on the crown when it looks.
 SIGNAL47_API double CrossSeconds(const FPlan& P);
 // Seconds from its start to its stop on the crown (the run out), and the stop's own length.
 SIGNAL47_API double RunOutSeconds(const FPlan& P);
 SIGNAL47_API double LookOf(const FPlan& P);
 // Keeping pace with the truck at Age: on its run out (PaceM above 0), not in its stop nor on its way off.
 SIGNAL47_API bool Pacing(const FPlan& P,double Age);
 // Where across the road it is at Age: road-local metres from the centre line toward the driver's right (+), and whether it is still
 // on its way (false once it is off the far side). bStanding: in its stop on the crown.
 SIGNAL47_API double CrossX(const FPlan& P,double Age,bool* bOn=nullptr,bool* bStanding=nullptr);
 // A little rise and fall to its gait, metres: it does not glide.
 SIGNAL47_API double Bob(const FPlan& P,double Age);
 // In the truck's lights: their near throw, or the narrow far reach.
 SIGNAL47_API bool InBeam(double Metres,double Degrees);
 // Horizon figures and the figure on foot (FS47Happenings): the shade as before, or Tom's Nordic or Cosmic when this build has them,
 // from the seed ("", "nordic" or "cosmic"). Want: one of those, or "shade" (F10); empty: the seed's.
 SIGNAL47_API FString FigureFor(int32 Seed,int32 Night,uint32 Salt,TFunctionRef<bool(const TCHAR*)> Have,const FString& Want=FString());
 // F10-NORDIC-COSMIC-20261109 (Tom, 9 November: «Nordic og Cosmic alien må inn i F10-dev-menyen også»): the F10 lines that ask for
 // each of his two by name, in each event that may have them (horizon_figure, figure_near, road_glimpse: Want above), and the two
 // close by in "Tripo new" (close: the Nordic by day and by night, the Cosmic one's glow by night). S47HappeningsDev and
 // S47TripoNewDev make their lines from this table; the self-test asks that every event has both and that each line's ask is the
 // body it gets. Hour: the clock the line is set to (.5 is 00:30, 23 is 23:00).
 struct FDevBody{const TCHAR* Event;const TCHAR* Body;const TCHAR* Label;const TCHAR* Note;double Hour;};
 SIGNAL47_API const TArray<FDevBody>& DevBodies();
 // Its label's name for a body: "the Nordic", "the Cosmic one".
 SIGNAL47_API const TCHAR* DevBodyName(const FString& Body);
 // What the player keeps: the crossing, when it was seen (Clock as "00:40"); the prints, when found.
 SIGNAL47_API FString Record(const FPlan& P,const FString& Clock);
 SIGNAL47_API FString TracksRecord(bool bLow,const FString& Clock,bool bDay);
 SIGNAL47_API FString Deed(const FPlan& P);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
