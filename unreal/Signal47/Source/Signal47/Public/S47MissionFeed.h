#pragma once
#include "CoreMinimal.h"
#include "S47Sneak.h"
#include "S47Json.h"
#include "S47Mission.h"
class US47Main;
class UPointLightComponent;
class UPrimitiveComponent;
class FS47AlienVoices;
class FS47FeedStoreTest;
struct FS47PaleBody;

// SCEN-FEEDSTORE-20261121 (ALIEN_SCENARIOS_20261121, scenario G «Fôrlageret»; Tom 21 November: «Ja til alt»: Pale One upright comes into
// Freeform, C, F and G are planned missions). «The feed store after dark», a planned mission on the frame in S47Mission.h with the water
// tank's steps (S47MissionTank.h): a signal, a place, a wait (here INSIDE the building, from 01:00), a report. Owned, stepped and saved by
// FS47Missions ("missions" -> "feed"). The Pale One's own: nights 18 to 24. Its place is the seed's: the Feed & Seed in town in most
// games (a rebuilt house with a shop, an office, a packing room, a feed store and a loading bay, S47TownRemodel's «feed»), else the
// sheriff's substation. (The old house on the Alderete place, the doc's third, is not built: it has no walk graph yet.)
//
//  opens   on night 18 to 20 by the seed (OpenNight), from 20:00: the SARO log says the lock on the loading door was broken from the
//          inside (a toast, three low beeps), Dale on the walkie when he is heard. From then the loading door stands open (SetDoor).
//  signal  near the place (FollowM) the walkie catches a dry rasp of breath on the carrier and the fix closes on it; or the SARO log
//          gives it, from 23:00 the night it opened, from 21:00 after.
//  place   at the loading door (DockM), any hour: prints on all fours in the spilled meal on the floor, the traps tripped and empty, the
//          sacks that smell scorched (the mice are gone). Then the wait.
//  wait    inside the building from 01:00 (from 00:00 on night 22 and later: the town's hours creep an hour), on foot: the forewarning
//          (the shop's tube lights come on by themselves and flicker in time with a breath behind the wall, a buzz, the smell of
//          scorched feed), then the visit.
//  visit   the Pale One, upright, comes in through the open loading door, into the lit bay, and follows the last place it was sure of
//          the player to a door or a break in the sight, and LISTENS there before it chooses (S47AlienAI's Pale profile: «Prøv å
//          gjenfinne en sanset person»). A shut door gives time (it tries the handle, listens, then opens it). It sees a lit player
//          from 16 m and a dark one only from 5 m, and a player behind a wall or a shut door not at all. It does not care about the
//          lamp (the lamp on it does not stop it: the file's LAMP box). A hidden player it passes. It walks (never runs), so a player
//          who keeps moving gets out by the back door, the front door or the loading door: nothing follows outside the roof. Only a
//          player it has seen and holds within reach is taken, and only through FS47Taken::Gate (TakeNow asks it).
//  report  at SARO: complete (pays ReportPay once) with a photograph of it, or with it seen and a way out found (escaped, or hid and
//          it passed); provisional with only a sight of it or a taking. By daylight after a visit, the prints in the meal.
// It never breaks the month's rules: the visit asks the rhythm as every field visit does (one danger a night, near contact rare before
// 22, nothing before night 5: it is not open before 18), and any taking is FS47Taken's, through its gate.
// s47.scen.FeedStore (1): 0 never opens it; one already open lies still (no rows, no mark, no scene) and is kept in the save as it was.
class FS47MissionFeed
{
public:
 explicit FS47MissionFeed(US47Main* Main);
 ~FS47MissionFeed();
 void Begin(const S47J::FObj& Saved);
 void Stop();
 void Step(double Dt);
 S47J::FObj Save() const{return St.Save();}
 bool HoldsSlot() const;
 void EndForRest();
 TArray<TPair<FString,bool>> Rows() const;
 // ERRAND-AGES-20261124 (S47Mission::HandOver): Dr. Ward's office takes it over (S47LoopDirection.cpp says it); false while under way; bDo false only asks.
 bool HandOver(int32 Night,bool bDo=true){return bOn&&!bVisit&&!HoldsSlot()&&S47Mission::HandOver(St,Def(),Night,bDo);}
 FString Gives() const;
 bool Mark(double& OutX,double& OutZ,FString& OutText) const;
 TArray<FString> HeldPlaces(int32 Night) const;
 const FS47MissionState& State() const{return St;}

 static constexpr int32 FirstNight=18,LastNight=24;
 static constexpr double OpenHour=20,UntilHour=29.8; // night hours (24 is midnight): opens at 20:00, the wait to dawn
 static constexpr double LogFirstNight=23,LogLater=21;
 static constexpr double FollowM=260,DockM=9,WatchM=30;
 static constexpr double ForewarnSeconds=11;
 static constexpr double SightLitM=16,SightDarkM=5,HearM=11,ReachM=1.7; // what it sees of a lit and of a dark player, hears of a runner, reaches
 static constexpr double WalkMps=1.15,HuntMps=1.55; // it never runs
 static constexpr double DoorSearchSeconds=4.5,DoorHuntSeconds=2.4,ScanSeconds=3.2,NoticeSeconds=1.15,GiveUpSeconds=26,VisitMaxSeconds=170;
 static constexpr int32 MaxRooms=5;
 static constexpr int32 ReportPay=25;
 static constexpr int32 PlaceCount=2;
 static const TCHAR* const Places[PlaceCount];
 static bool Enabled(); // s47.scen.FeedStore
 static const FS47MissionDef& Def();
 static FString PlaceFor(int32 Seed);
 static int32 OpenNight(int32 Seed){return FirstNight+((Seed%3)+3)%3;}
 static bool Opens(int32 Seed,int32 Night,double NightHour){return Night>=OpenNight(Seed)&&Night<=LastNight&&NightHour>=OpenHour&&NightHour<30;}
 // The wait: from 01:00, from midnight on night 22 and later (the town's hours creep an hour: Tom, 21 November), to dawn.
 static double FromHour(int32 Night){return Night>=22?24.:25.;}
 static bool WaitHour(double NightHour,int32 Night){return NightHour>=FromHour(Night)&&NightHour<UntilHour;}
 static bool LogGate(double NightHour,int32 Night,int32 OpenedNight){return NightHour>=(Night<=OpenedNight?LogFirstNight:LogLater);}
 // What the report files (pure): 2 complete (a photograph, or seen and a way out found), 1 provisional (seen, or taken), 0 nothing.
 static int32 FileAs(bool bPhoto,bool bSeen,bool bGotOut,bool bTaken){return bPhoto||(bSeen&&bGotOut)?2:bSeen||bTaken?1:0;}
 // The light's breath: how the tube stands at T seconds of the visit (0 out .. 1), a breath of 0.84 s with a drop-out now and then. Pure.
 static double TubeAt(double T);
 // How far a player is seen from (pure): lit by the lamp or a lit room, or dark; within Reach always.
 static double SightM(bool bLit){return bLit?SightLitM:SightDarkM;}
 // SCEN-SNEAK-20261201 (s47.scen.Sneak): its sight and hearing by the shared eyes' and ears' share (S47Sneak::ScenSeen, ScenHeard): a
 // dark player crouched at a creep is seen from 3 m (5), the feet heard from 1.3 m (3.2); lit, standing or the rule off: as before.
 static double SightFor(bool bLit,double SeenK){return S47Sneak::ScenNearM(SightM(bLit),SeenK);}
 static double HearFor(double Metres,double HeardK){return S47Sneak::ScenNearM(Metres,HeardK);}
 static constexpr double StepHearM=3.2,StepHearMps=.9;      // a walk is heard this near, faster than this
 static bool SelfTest(TArray<FString>& Lines);
 // Tests: open it now on this night at this place (empty: the seed's), past the dice and the cvar; and the visit's rhythm forced. bNoTake:
 // a reach ends in a scare and nobody is taken (the game test places the player by hand).
 void DevOpen(const FString& InPlace){DevPlace=InPlace;bDevForced=true;St.Reset();}
 void DevNoTake(bool bSet){bNoTake=bSet;}
 FString PlaceId() const;
 bool PlaceAt(FVector2D& Out) const{return AnchorAt(TEXT("place"),Out);}
 bool VisitOn() const{return bVisit;}
 int32 StageNow() const{return int32(Stage);}
 FString StageName() const;
 bool BodyShown() const;
 double BodyMetres() const; // from the player, -1 with none
 bool GotOut() const{return St.Has(TEXT("gotout"));}
 bool SawIt() const{return St.Has(TEXT("seen"));}
 bool TookPlayer() const{return St.Has(TEXT("taken"));}
 // The body's head and mesh while it is drawn (the camera's claim; FS47FreeformDirector::PhotoSubjects), else false.
 bool PhotoBody(FVector& OutEye,const UPrimitiveComponent*& OutMesh) const;
 // Where things are, three-space (the game test places the player by them). False: the building does not stand.
 bool DockPoint(FVector& Out) const;        // just inside the loading door
 bool DockOutside(FVector& Out) const;      // three metres outside it
 bool RoomMid(const FString& Room,FVector& Out) const;
 bool BackDoor(FVector& OutOutside) const;  // another way out: two metres outside the back door of the place
 bool InBuilding() const;
 bool BodyEyeNow(FVector& Out) const;
 // The body is drawn and nothing stands between the player's eye and its chest (the game test shoots only then).
 bool BodyClearLine() const;
 // Where to stand to watch it come in (the main room's middle) and what to look at (a door of that room); the game test's.
 bool WatchSpot(FVector& Stand,FVector& Look) const;
private:
 enum class EStage : uint8 { None, Entering, Search, AtDoor, Notice, Hunt, Leaving, Gone };
 struct FNode{FString Id,Door;FVector2D P=FVector2D::ZeroVector;bool bDoor=false,bMid=false;FString Room;};
 US47Main* M=nullptr;
 FS47MissionState St;
 bool bOn=false,bReportArmed=false,bDevForced=false,bNoTake=false;
 FString DevPlace;
 int32 Beat=0;
 double SigAt=0;bool bSig=false;
 // The visit the wait began (not saved: a visit is over on Continue, as every visit is).
 bool bVisit=false,bTaped=false,bSeenNow=false,bLampTold=false,bNoticed=false,bTookNow=false;
 int32 VisitNight=0,PendingVisitNight=0;
 EStage Stage=EStage::None;
 double VisitT=0,StageT=0,LastSensed=0,DoorHold=0,DockIn=0,LostFor=0,OutsideFor=0,ScanLeft=0,RepathIn=0,FlareK=0;
 EStage StageBeforeDoor=EStage::Search;
 bool bEdgeChecked=false,bLeaveSet=false,bDoorTold=false;
 TSharedPtr<FS47PaleBody> Body;
 FVector BodyAt=FVector::ZeroVector;
 double BodyYaw=0,HeadYaw=0,Speed=0,Walked=0;
 bool bBodyOut=false;
 FVector2D LastKnown=FVector2D::ZeroVector;
 FVector PlayerWas=FVector::ZeroVector;bool bPlayerWas=false;double PlayerSpeed=0;
 // The building's walk, from S47TownRemodel::DayGraph (read when the visit begins).
 TArray<FNode> Nodes;
 TArray<TArray<int32>> Adj;
 TArray<int32> Path;int32 PathAt=0;
 TSet<FString> Visited;
 int32 RoomsLooked=0;
 FString DoorHeld;       // the door id it stands at, shut, or has just opened
 bool bDoorOpened=false;
 FVector2D WarnAt=FVector2D::ZeroVector;
 // The light: two tubes in the building's two main rooms, and the buzz.
 TWeakObjectPtr<UPointLightComponent> Tube[2];
 double TubeK=0,TubeT=0,BuzzIn=0;
 bool bLights=false;
 TUniquePtr<FS47AlienVoices> Voices;
 bool bVoiceOn=false;
 TUniquePtr<FS47FeedStoreTest> Test;

 bool AnchorAt(const FString& Anchor,FVector2D& Out) const;
 bool RoadPos(FVector2D& Out) const;
 bool Near(const FString& Anchor,double Radius) const;
 bool InSaroRoom() const;
 bool Daylight() const;
 bool Standing() const; // the building stands in this world and the player is in its area
 FString Building() const; // the S47TownRemodel id of the place
 void Begun(const FString& Scene);
 void Ended(const FString& Scene,bool bWhole);
 void Forewarn(double Dt);
 void Signature(bool bOnNow,double Dt,float Level);
 void KeepDockOpen(double Dt);
 void StartVisit();
 void StepVisit(double Dt);
 void VisitOver(bool bTaken);
 void Signs();
 bool Photographed(int32 FromNight) const;
 void Report();
 // the walk
 bool BuildGraph();
 int32 NearestNode(const FVector2D& P,bool bMidOnly=false) const;
 bool Route(int32 From,int32 To,TArray<int32>& Out) const;
 void RepathTo(int32 ToNode);
 int32 NextRoomTarget() const;
 bool DoorBetween(int32 A,int32 B,FString& DoorId) const;
 bool Clear(const FVector& A,const FVector& B) const;
 bool Sees(double& OutDist) const;
 bool Hears() const;
 double FloorAtXZ(double X,double Z) const;
 void SetStage(EStage S);
 static const TCHAR* NameOf(EStage S);
 void Walk(double Dt,double Mps);
 void Face(double Dt,const FVector2D& Toward,double Rate);
 void Apply(double Dt);
 bool BuildBody();
 void Lights(bool bOnNow,double Dt);
 void Flare();
 void HideBody();
 void Voice(double Dt,bool bBodies);
 void Toast(const FString& Text,double Secs=6) const;
 void Thought(const FString& Text,double Secs=4.5,bool bOnce=false) const; // bOnce: US47UI::Thought's
 bool Record(const FString& Key,const FString& Text) const;
 void Note(const TCHAR* Id,const TCHAR* Kind,const FString& Where=FString());
 void Sound(const TCHAR* Id,const TCHAR* Old,const FVector& At,float Gain) const;
};
