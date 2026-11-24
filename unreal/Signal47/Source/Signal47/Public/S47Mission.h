#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"

// MISSION-ALDERETE-20261115 (→ M1, M3, M7; Tom 15. november: «planlagte stedsscenarier i tillegg til de tilfeldige, spesielt første natt»).
// A small, data-driven frame for planned scenes at a place, under the Freeform Director (Docs/Design/World/FreeformForsteNatt/OPPDRAG_ALDERETE.md,
// «Planlagte hendelser i Freeform»). A mission is data: phases (what the NOW list and the map say while it is in each) and scenes (where,
// in which phases, after and never with what, how long, whether it takes the Director's one event place). The state is what is saved:
// the phase, the scenes seen (and on which night), the evidence registered (first record of an id kept), and the event ids a photograph
// has been credited for (once each). What is under way (Active) and what waits (Pending) are never saved: a load never restarts a scene,
// it begins again only where its conditions hold again. Pure: no world access; the owner (S47MissionAlderete) gives the facts each step.
struct FS47MissionScene
{
 FString Id;
 TArray<FString> Phases;   // open in these phases (empty: any open phase)
 TArray<FString> Needs;    // every one of these seen, registered or set (FS47MissionState::Has)
 TArray<FString> NotWith;  // none of these
 FString Anchor;           // where the player must be (the owner's Near), empty: anywhere
 double Radius=0;          // within this of the anchor to start
 double Leave=0;           // further than this ends it (0: twice Radius, at least 40 m)
 double Seconds=10;        // how long it holds at most (the owner may end it sooner)
 bool bDramatic=true;      // takes the Director's event place, and waits while another dramatic event has it
 bool bNightOnly=true;     // starts only at night; dawn ends it
 bool bOnce=false;         // once in the mission
 bool bOncePerNight=true;  // once a night
 bool bSeenOnStart=false;  // counts as seen as soon as it starts (an interrupted house scene is not played whole again)
 FString Then;             // the phase after it ends whole (empty: unchanged)
 TArray<FString> ThenFrom; // and only from these phases (empty: any)
};
struct FS47MissionPhase { FString Id,Row,Mark,MarkText; };
// MISSION-PLACES-20261116 (Tom, d76: an array burst at 23:02 sent the player to the windmill the mission had just used): a place the
// mission owns. Id is an event place's (FS47EventPlaces) and FS47Places' id. Held from the first phase until the last: no random event
// is drawn there. FollowedBy: scenes seen or evidence registered there; once one is on a night, the place stays held the rest of that
// night even after the mission is over (nothing sends the player back to where the mission has just been).
struct FS47MissionPlace { FString Id; TArray<FString> FollowedBy; };
struct FS47MissionDef
{
 FString Id,Title,FirstPhase;
 FString LastPhase;               // the phase it is over in (empty: never over)
 TArray<FS47MissionPhase> Phases;
 TArray<FS47MissionScene> Scenes;
 TArray<FS47MissionPlace> Places;
 const FS47MissionPhase* Phase(const FString& Key) const{return Phases.FindByPredicate([&Key](const FS47MissionPhase& P){return P.Id==Key;});}
 const FS47MissionScene* Scene(const FString& Key) const{return Scenes.FindByPredicate([&Key](const FS47MissionScene& S){return S.Id==Key;});}
};
// One piece of evidence: Id is the mission's own name for it ("kitchen-note", "photo"); Event the incident it belongs to.
struct FS47MissionEvidence
{
 FString Id,Kind,Event,PhotoId,Where,Note;
 int32 Night=0;
 double Clock=-1,Quality=0;
 S47J::FObj Save() const;
 static bool Read(const S47J::FObj& O,FS47MissionEvidence& Out);
};
// What the world is now, for one step.
struct FS47MissionFacts
{
 bool bOpen=false;   // the mission may open (its first phase) now
 bool bNight=false;  // between 19:00 and 06:00
 bool bDriving=false;
 bool bBusy=false;   // another dramatic event has the event place
 int32 Night=0;
 double Clock=0;
 TFunction<bool(const FString& Anchor,double Radius)> Near; // the player within Radius of Anchor (unset: everywhere)
 TFunction<bool(const FS47MissionScene& Scene)> Gate;        // the owner's own condition for a scene (unset: none)
};
class FS47MissionState
{
public:
 FString Phase;                          // empty: not opened yet
 TMap<FString,int32> Seen;               // scene id: the night it was last seen
 TArray<FS47MissionEvidence> Evidence;
 TSet<FString> Credited;                 // event ids a photograph is credited for
 TMap<FString,double> Vars;              // the owner's flags and clocks
 int32 ReportLevel=0,ReportNight=0;      // 0 none, 1 provisional, 2 full
 FString Active,Pending;                 // not saved
 double ActiveAge=0;                     // not saved
 static constexpr int32 MaxEvidence=64;
 // A scene seen, an evidence id registered, or a var set (non-zero).
 bool Has(const FString& Id) const;
 const FS47MissionEvidence* Find(const FString& Id) const;
 // Registers E; the first record of an id is kept (a later one only fills a photograph it lacked). True when it is new.
 bool Note(const FS47MissionEvidence& E);
 // True the first time an event id is credited, false after.
 bool Credit(const FString& EventId);
 double Var(const FString& Key,double Default=0) const{const double* V=Vars.Find(Key);return V?*V:Default;}
 void Reset(){Phase.Empty();Seen.Reset();Evidence.Reset();Credited.Reset();Vars.Reset();ReportLevel=ReportNight=0;Active.Empty();Pending.Empty();ActiveAge=0;}
 S47J::FObj Save() const;
 // An unknown phase or scene (an older or edited save) is dropped, never invented.
 void Load(const S47J::FObj& O,const FS47MissionDef& Def);
};
enum class ES47MissionStep : uint8 { None, Waiting, Started, Ended, Interrupted };
namespace S47Mission
{
 // The scene may start now as far as the phase, what it needs and excludes, the night and the driving go (not its place or gate).
 SIGNAL47_API bool SceneOpen(const FS47MissionDef& Def,const FS47MissionState& S,const FS47MissionScene& Scene,const FS47MissionFacts& F);
 SIGNAL47_API double LeaveOf(const FS47MissionScene& Scene);
 // One step. Opens the first phase when the facts allow; an active scene is interrupted by driving, leaving its anchor or dawn, and ends
 // whole at its time; else the first open scene whose place and gate hold starts (or waits, Pending, while a dramatic one is busy).
 // OutScene: the scene the result is about.
 SIGNAL47_API ES47MissionStep Step(const FS47MissionDef& Def,FS47MissionState& S,const FS47MissionFacts& F,double Dt,FString& OutScene);
 // Ends what is active: bWhole counts it seen (as bSeenOnStart already has) and moves to Then.
 SIGNAL47_API void End(const FS47MissionDef& Def,FS47MissionState& S,bool bWhole,int32 Night);
 // The Director's event place is held: a dramatic scene under way, the player there and not driving.
 SIGNAL47_API bool HoldsSlot(const FS47MissionDef& Def,const FS47MissionState& S,const FS47MissionFacts& F);
 // MISSION-WAIT-PLACE-20261117 (Tom's d99 test: the dusk orb at SARO's array held the barn scene at the farm, ~575 m away, for its whole
 // visit): what makes a planned scene wait (FS47MissionFacts::bBusy). Something holding the player (a taking, the road's craft, a visit on
 // the ground, the week's case) holds it anywhere; the Director's own dramatic event only where it is known to be within RangeM of the
 // player (scenes start only at their anchor, so the player stands for the scene). An event elsewhere, or in another area, never does.
 inline constexpr double HoldRangeM=200;
 SIGNAL47_API bool EventHoldsScene(bool bHoldsPlayer,bool bOwnDramatic,bool bWhereKnown,double DistanceM,double RangeM=HoldRangeM);
 // MISSION-PLACES-20261116: the places random events keep away from on this night (FS47MissionPlace).
 SIGNAL47_API TArray<FString> HeldPlaces(const FS47MissionDef& Def,const FS47MissionState& S,int32 Night);
 // ERRAND-AGES-20261124 (s47.loop.ErrandAges, S47LoopDirection.cpp): Dr. Ward's office takes over a mission whose NOW row has stood
 // FS47FreeformSession::ErrandAgeNights nights without the player going: it is over (Def.LastPhase), filed by the office as provisional
 // (ReportLevel at least 1 and ReportNight, so what opens from this one's report still opens on a later night), "handedOver" the night,
 // nothing paid (its report is never filed by the player). False and unchanged when it is not open, already over, or a scene is under
 // way or waiting. bDo false: only whether it would. Pure.
 SIGNAL47_API bool HandOver(FS47MissionState& S,const FS47MissionDef& Def,int32 Night,bool bDo=true);
 // -S47SelfTest: phases, gates, waiting, interruptions, the save, one credit per photograph.
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
